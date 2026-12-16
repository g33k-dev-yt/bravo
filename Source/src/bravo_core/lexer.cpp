#include "lexer.h"
#include <cctype>
#include <cstdlib>
#include <unordered_map>

namespace bravo {

const std::vector<KeywordSpec>& easyScriptKeywords() {
  static const std::vector<KeywordSpec> kw = {
      {"let", Tok::Let},         {"function", Tok::Function},
      {"if", Tok::If},           {"else", Tok::Else},
      {"while", Tok::While},     {"for", Tok::For},
      {"in", Tok::In},           {"return", Tok::Return},
      {"true", Tok::True},       {"false", Tok::False},
      {"nil", Tok::NilTok},      {"and", Tok::And},
      {"or", Tok::Or},           {"not", Tok::Not}};
  return kw;
}

const char* tokenName(Tok t) {
  switch (t) {
    case Tok::End: return "end of file";
    case Tok::Newline: return "newline";
    case Tok::Number: return "number";
    case Tok::String: return "string";
    case Tok::Ident: return "identifier";
    case Tok::Let: return "let";
    case Tok::Function: return "function";
    case Tok::If: return "if";
    case Tok::Else: return "else";
    case Tok::While: return "while";
    case Tok::For: return "for";
    case Tok::In: return "in";
    case Tok::Return: return "return";
    case Tok::True: return "true";
    case Tok::False: return "false";
    case Tok::NilTok: return "nil";
    case Tok::And: return "and";
    case Tok::Or: return "or";
    case Tok::Not: return "not";
    case Tok::Plus: return "+";
    case Tok::Minus: return "-";
    case Tok::Star: return "*";
    case Tok::Slash: return "/";
    case Tok::Percent: return "%";
    case Tok::EqEq: return "==";
    case Tok::NotEq: return "!=";
    case Tok::Lt: return "<";
    case Tok::Le: return "<=";
    case Tok::Gt: return ">";
    case Tok::Ge: return ">=";
    case Tok::Assign: return "=";
    case Tok::PlusEq: return "+=";
    case Tok::MinusEq: return "-=";
    case Tok::StarEq: return "*=";
    case Tok::SlashEq: return "/=";
    case Tok::LParen: return "(";
    case Tok::RParen: return ")";
    case Tok::LBrace: return "{";
    case Tok::RBrace: return "}";
    case Tok::LBracket: return "[";
    case Tok::RBracket: return "]";
    case Tok::Comma: return ",";
    case Tok::Semi: return ";";
    case Tok::Dot: return ".";
  }
  return "?";
}

bool lexSource(const std::string& src, const std::string& fileName,
               std::vector<Token>& out, LexError& err) {
  (void)fileName;
  // Built once from the single keyword table above.
  static const std::unordered_map<std::string, Tok> kw = [] {
    std::unordered_map<std::string, Tok> m;
    for (const auto& k : easyScriptKeywords()) m.emplace(k.word, k.token);
    return m;
  }();
  size_t i = 0;
  int line = 1, col = 1;
  auto adv = [&]() {
    char c = src[i++];
    if (c == '\n') { line++; col = 1; } else col++;
    return c;
  };
  while (i < src.size()) {
    char c = src[i];
    if (c == ' ' || c == '\t' || c == '\r') { adv(); continue; }
    if (c == '\n') { Token t{Tok::Newline, "\n", 0, line, col}; adv(); out.push_back(t); continue; }
    if (c == '#') { while (i < src.size() && src[i] != '\n') adv(); continue; }
    int sl = line, sc = col;
    if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
      std::string s;
      while (i < src.size() && (std::isalnum(static_cast<unsigned char>(src[i])) || src[i] == '_'))
        s += adv();
      auto it = kw.find(s);
      out.push_back(Token{it == kw.end() ? Tok::Ident : it->second, s, 0, sl, sc});
      continue;
    }
    if (std::isdigit(static_cast<unsigned char>(c))) {
      std::string s;
      while (i < src.size() && std::isdigit(static_cast<unsigned char>(src[i]))) s += adv();
      if (i < src.size() && src[i] == '.' && i + 1 < src.size() &&
          std::isdigit(static_cast<unsigned char>(src[i + 1]))) {
        s += adv();
        while (i < src.size() && std::isdigit(static_cast<unsigned char>(src[i]))) s += adv();
      }
      out.push_back(Token{Tok::Number, s, std::atof(s.c_str()), sl, sc});
      continue;
    }
    if (c == '"') {
      adv();
      std::string s;
      bool closed = false;
      while (i < src.size()) {
        char d = src[i];
        if (d == '"') { adv(); closed = true; break; }
        if (d == '\n') break;
        if (d == '\\') {
          // A backslash at the end of the line cannot continue the string.
          if (i + 1 >= src.size() || src[i + 1] == '\n') break;
          adv();
          char e = adv();
          if (e == 'n') s += '\n'; else if (e == 't') s += '\t'; else s += e;
        } else s += adv();
      }
      if (!closed) { err = {"niezamkniety tekst", sl, sc}; return false; }
      out.push_back(Token{Tok::String, s, 0, sl, sc});
      continue;
    }
    auto push = [&](Tok t, const char* txt, int n) {
      for (int k = 0; k < n; ++k) adv();
      out.push_back(Token{t, txt, 0, sl, sc});
    };
    if (c == '=' && i + 1 < src.size() && src[i + 1] == '=') { push(Tok::EqEq, "==", 2); continue; }
    if (c == '!' && i + 1 < src.size() && src[i + 1] == '=') { push(Tok::NotEq, "!=", 2); continue; }
    if (c == '<' && i + 1 < src.size() && src[i + 1] == '=') { push(Tok::Le, "<=", 2); continue; }
    if (c == '>' && i + 1 < src.size() && src[i + 1] == '=') { push(Tok::Ge, ">=", 2); continue; }
    if (c == '+' && i + 1 < src.size() && src[i + 1] == '=') { push(Tok::PlusEq, "+=", 2); continue; }
    if (c == '-' && i + 1 < src.size() && src[i + 1] == '=') { push(Tok::MinusEq, "-=", 2); continue; }
    if (c == '*' && i + 1 < src.size() && src[i + 1] == '=') { push(Tok::StarEq, "*=", 2); continue; }
    if (c == '/' && i + 1 < src.size() && src[i + 1] == '=') { push(Tok::SlashEq, "/=", 2); continue; }
    switch (c) {
      case '+': push(Tok::Plus, "+", 1); break;
      case '-': push(Tok::Minus, "-", 1); break;
      case '*': push(Tok::Star, "*", 1); break;
      case '/': push(Tok::Slash, "/", 1); break;
      case '%': push(Tok::Percent, "%", 1); break;
      case '<': push(Tok::Lt, "<", 1); break;
      case '>': push(Tok::Gt, ">", 1); break;
      case '=': push(Tok::Assign, "=", 1); break;
      case '(': push(Tok::LParen, "(", 1); break;
      case ')': push(Tok::RParen, ")", 1); break;
      case '{': push(Tok::LBrace, "{", 1); break;
      case '}': push(Tok::RBrace, "}", 1); break;
      case '[': push(Tok::LBracket, "[", 1); break;
      case ']': push(Tok::RBracket, "]", 1); break;
      case ',': push(Tok::Comma, ",", 1); break;
      case ';': push(Tok::Semi, ";", 1); break;
      case '.': push(Tok::Dot, ".", 1); break;
      default: {
        const unsigned char u = static_cast<unsigned char>(c);
        if (u >= 128) {
          err = {"nieznany znak: dozwolone jest tylko ASCII (kod " +
                     std::to_string(u) + ")", sl, sc};
        } else {
          err = {std::string("nieznany znak '") + c + "'", sl, sc};
        }
        return false;
      }
    }
  }
  out.push_back(Token{Tok::End, "", 0, line, col});
  return true;
}

} // namespace bravo
