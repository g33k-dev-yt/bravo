#include "format_es.h"
#include "lexer.h"

#include <string>
#include <vector>

namespace bravo {
namespace {

enum class TokKind { Word, Number, String, Op, Punct, Comment };

struct FTok {
  TokKind kind = TokKind::Punct;
  std::string text;
};

bool isDigit(char c) { return c >= '0' && c <= '9'; }

bool isIdentStart(char c) {
  return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_';
}

bool isIdentPart(char c) { return isIdentStart(c) || isDigit(c); }

bool isKeywordWord(const std::string& w) {
  for (const auto& k : easyScriptKeywords())
    if (w == k.word) return true;
  return false;
}

bool isWordOperator(const FTok& t) {
  return t.kind == TokKind::Word && (t.text == "and" || t.text == "or" || t.text == "not");
}

std::vector<FTok> tokenizeLine(const std::string& line) {
  std::vector<FTok> out;
  const size_t n = line.size();
  size_t i = 0;
  while (i < n) {
    const char c = line[i];
    if (c == ' ' || c == '\t' || c == '\r') {
      ++i;
      continue;
    }
    if (c == '#') {
      // Trailing spaces of a comment are not significant for the format.
      size_t end = line.size();
      while (end > i && (line[end - 1] == ' ' || line[end - 1] == '\t' || line[end - 1] == '\r'))
        --end;
      out.push_back({TokKind::Comment, line.substr(i, end - i)});
      break;
    }
    if (c == '"') {
      size_t j = i + 1;
      while (j < n) {
        const char d = line[j];
        if (d == '\\' && j + 1 < n) {
          j += 2;
          continue;
        }
        if (d == '"') {
          ++j;
          break;
        }
        ++j;
      }
      out.push_back({TokKind::String, line.substr(i, j - i)});
      i = j;
      continue;
    }
    if (isIdentStart(c)) {
      size_t j = i + 1;
      while (j < n && isIdentPart(line[j])) ++j;
      out.push_back({TokKind::Word, line.substr(i, j - i)});
      i = j;
      continue;
    }
    if (isDigit(c)) {
      size_t j = i + 1;
      while (j < n && isDigit(line[j])) ++j;
      if (j + 1 < n && line[j] == '.' && isDigit(line[j + 1])) {
        ++j;
        while (j < n && isDigit(line[j])) ++j;
      }
      out.push_back({TokKind::Number, line.substr(i, j - i)});
      i = j;
      continue;
    }
    static const char* const twoChar[] = {"==", "!=", "<=", ">=", "+=", "-=", "*=", "/=",
                                          "%=", "&&", "||"};
    if (i + 1 < n) {
      const std::string pair = line.substr(i, 2);
      bool two = false;
      for (const char* tc : twoChar)
        if (pair == tc) { two = true; break; }
      if (two) {
        out.push_back({TokKind::Op, pair});
        i += 2;
        continue;
      }
    }
    const std::string single(1, c);
    if (std::string("+-*/%=<>!").find(c) != std::string::npos) {
      out.push_back({TokKind::Op, single});
      ++i;
      continue;
    }
    if (std::string("()[]{},;:").find(c) != std::string::npos) {
      out.push_back({TokKind::Punct, single});
      ++i;
      continue;
    }
    // Anything else (non-ASCII, stray symbol) is kept as one punct token so
    // the formatter never drops or merges characters.
    out.push_back({TokKind::Punct, single});
    ++i;
  }
  return out;
}

bool isSignOp(const FTok& t) {
  return t.kind == TokKind::Op &&
         (t.text == "-" || t.text == "+" || t.text == "!");
}

bool unaryContext(const std::vector<FTok>& toks, size_t idx) {
  if (idx == 0) return true;
  const FTok& prev = toks[idx - 1];
  if (prev.kind == TokKind::Op) return true;
  if (prev.kind == TokKind::Punct) {
    return prev.text == "(" || prev.text == "[" || prev.text == "," || prev.text == "{";
  }
  if (prev.kind == TokKind::Word) {
    const std::string& w = prev.text;
    return w == "return" || w == "and" || w == "or" || w == "not" || w == "in" ||
           w == "if" || w == "while" || w == "let" || w == "else";
  }
  return false;
}

std::string joinTokens(const std::vector<FTok>& toks) {
  if (toks.empty()) return "";
  if (toks[0].kind == TokKind::Comment) return toks[0].text;

  std::string out;
  for (size_t i = 0; i < toks.size(); ++i) {
    const FTok& cur = toks[i];
    if (cur.kind == TokKind::Comment) {
      if (!out.empty() && out.back() != ' ') out += ' ';
      out += cur.text;
      break;
    }
    if (i > 0) {
      const FTok& prev = toks[i - 1];
      const bool curUnary = isSignOp(cur) && unaryContext(toks, i);
      const bool prevUnary = isSignOp(prev) && unaryContext(toks, i - 1);

      bool space = true;

      // Closing brackets, commas and semicolons stick to what came before them.
      if (cur.kind == TokKind::Punct &&
          (cur.text == ")" || cur.text == "]" || cur.text == "," || cur.text == ";"))
        space = false;

      // Opening brackets: calls stay "name(", keywords get "if (".
      if (cur.kind == TokKind::Punct && (cur.text == "(" || cur.text == "[")) {
        if (prev.kind == TokKind::Word && !isKeywordWord(prev.text) && !isWordOperator(prev))
          space = false;
        else if (prev.kind == TokKind::Punct &&
                 (prev.text == "(" || prev.text == "[" || prev.text == "{"))
          space = false;
      }

      // Nothing directly inside an opening bracket.
      if (prev.kind == TokKind::Punct && (prev.text == "(" || prev.text == "["))
        space = false;

      // "{ }" stays tight, "{" is separated from the rest.
      if (prev.kind == TokKind::Punct && prev.text == "{")
        space = !(cur.kind == TokKind::Punct && cur.text == "}");
      if (cur.kind == TokKind::Punct && cur.text == "}" && prev.kind == TokKind::Punct &&
          prev.text == "{")
        space = false;

      // Unary sign: one space before it (except after an opening bracket),
      // none after it.
      if (curUnary)
        space = !(prev.kind == TokKind::Punct && (prev.text == "(" || prev.text == "["));
      if (prevUnary) space = false;

      if (prev.kind == TokKind::Punct && prev.text == ";") space = true;
      if (space) out += ' ';
    }
    out += cur.text;
  }
  return out;
}

} // namespace

std::string formatEasyScript(const std::string& source) {
  // Normalise CRLF / CR to LF first.
  std::string text;
  text.reserve(source.size());
  for (size_t i = 0; i < source.size(); ++i) {
    if (source[i] == '\r') {
      if (i + 1 < source.size() && source[i + 1] == '\n') continue;
      text += '\n';
    } else {
      text += source[i];
    }
  }

  std::vector<std::string> outLines;
  int depth = 0;
  bool lastBlank = false;
  size_t start = 0;
  for (;;) {
    const size_t nl = text.find('\n', start);
    const std::string raw =
        nl == std::string::npos ? text.substr(start) : text.substr(start, nl - start);
    if (nl == std::string::npos) {
      // trailing empty piece after the final newline is not a line
      if (raw.empty() && start == text.size() && !text.empty() && text.back() == '\n') break;
    }
    const std::vector<FTok> toks = tokenizeLine(raw);
    if (toks.empty()) {
      if (!outLines.empty() && !lastBlank) {
        outLines.push_back(std::string());
        lastBlank = true;
      }
    } else {
      lastBlank = false;
      int opens = 0, closes = 0, leadingClosers = 0;
      for (const FTok& t : toks) {
        if (t.kind == TokKind::Punct && t.text == "}")
          ++leadingClosers;
        else
          break;
      }
      for (const FTok& t : toks) {
        if (t.kind != TokKind::Punct) continue;
        if (t.text == "{")
          ++opens;
        else if (t.text == "}")
          ++closes;
      }
      int lineDepth = depth - leadingClosers;
      if (lineDepth < 0) lineDepth = 0;
      outLines.push_back(std::string(static_cast<size_t>(lineDepth * 4), ' ') + joinTokens(toks));
      depth = depth + opens - closes;
      if (depth < 0) depth = 0;
    }
    if (nl == std::string::npos) break;
    start = nl + 1;
  }

  while (!outLines.empty() && outLines.back().empty()) outLines.pop_back();
  if (outLines.empty()) return "";
  std::string out;
  for (size_t i = 0; i < outLines.size(); ++i) {
    if (i) out += '\n';
    out += outLines[i];
  }
  out += '\n';
  return out;
}

} // namespace bravo
