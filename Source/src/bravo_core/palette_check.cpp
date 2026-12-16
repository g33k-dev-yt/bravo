#include "palette_check.h"
#include "game_api.h"
#include "lexer.h"
#include <cmath>
#include <cstdlib>

namespace bravo {
namespace {
struct FnSpec { const char* name; int colorArg; int argc; };
// Drawing built-ins and the (0-based) index of their colour argument.
const FnSpec kDrawFns[] = {
    {"clear", 0, 1},
    {"pixel", 2, 3},
    {"rect", 4, 5},
    {"outline", 4, 5},
    {"line", 4, 5},
    {"text", 3, 4},
};

bool isFn(const std::string& s) {
  for (const auto& f : kDrawFns) if (s == f.name) return true;
  return false;
}

FnSpec specFor(const std::string& s) {
  for (const auto& f : kDrawFns) if (s == f.name) return f;
  return {"", -1, 0};
}
} // namespace

std::vector<PaletteIssue> checkScriptPalette(const std::string& source,
                                             const std::string& fileName,
                                             int paletteSize) {
  std::vector<PaletteIssue> issues;
  if (paletteSize <= 0) paletteSize = 256;
  std::vector<Token> toks;
  LexError lexErr;
  if (!lexSource(source, fileName, toks, lexErr)) return issues; // syntax error reported elsewhere

  for (size_t i = 0; i + 1 < toks.size(); ++i) {
    if (toks[i].type != Tok::Ident) continue;
    const std::string fn = toks[i].text;
    if (!isFn(fn)) continue;
    if (toks[i + 1].type != Tok::LParen) continue;
    const FnSpec spec = specFor(fn);

    // Split top-level arguments until the matching ')'.
    int depth = 0;
    int argIndex = 0;
    std::vector<Token> current;
    std::vector<std::vector<Token>> args;
    bool closed = false;
    for (size_t j = i + 1; j < toks.size(); ++j) {
      const Token& t = toks[j];
      if (t.type == Tok::LParen || t.type == Tok::LBracket || t.type == Tok::LBrace) {
        ++depth;
        if (depth > 1) current.push_back(t);
        continue;
      }
      if (t.type == Tok::RParen || t.type == Tok::RBracket || t.type == Tok::RBrace) {
        --depth;
        if (depth == 0 && t.type == Tok::RParen) {
          args.push_back(current);
          closed = true;
          break;
        }
        if (depth < 0) break;
        current.push_back(t);
        continue;
      }
      if (depth == 1 && t.type == Tok::Comma) {
        args.push_back(current);
        current.clear();
        ++argIndex;
        continue;
      }
      if (depth >= 1) current.push_back(t);
    }
    if (!closed) continue;
    if (argIndex + 1 != spec.argc) continue; // wrong arity: the runtime reports it
    (void)spec;
    if (spec.colorArg < 0 || spec.colorArg >= static_cast<int>(args.size())) continue;
    const std::vector<Token>& arg = args[static_cast<size_t>(spec.colorArg)];
    if (arg.empty()) continue;
    bool neg = false;
    size_t ni = 0;
    if (arg[0].type == Tok::Minus) { neg = true; ni = 1; }
    if (ni >= arg.size() || arg[ni].type != Tok::Number) continue;
    // Only a pure literal (optionally unary minus) is checked; variables and
    // expressions are validated at run time by colorIdx().
    if (ni + 1 != arg.size()) continue;
    const double raw = arg[ni].number;
    if (!std::isfinite(raw)) continue;
    long long iv = static_cast<long long>(std::llround(raw));
    if (neg) iv = -iv;
    if (iv >= 0 && iv < paletteSize) continue;
    PaletteIssue issue;
    issue.function = fn;
    issue.file = fileName;
    issue.line = arg[ni].line;
    issue.col = arg[ni].col;
    if (neg) issue.col = arg[0].col;
    issue.color = iv;
    issue.message = "kolor " + std::to_string(iv) + " poza paleta 0.." +
                    std::to_string(paletteSize - 1) + " (" + fn + ")";
    issues.push_back(std::move(issue));
  }
  return issues;
}

std::vector<DeprecatedUse> checkScriptDeprecated(const std::string& source,
                                                 const std::string& fileName) {
  std::vector<DeprecatedUse> uses;
  std::vector<Token> toks;
  LexError lexErr;
  if (!lexSource(source, fileName, toks, lexErr)) return uses;
  for (size_t i = 0; i + 1 < toks.size(); ++i) {
    if (toks[i].type != Tok::Ident) continue;
    const char* repl = deprecatedBuiltinReplacement(toks[i].text);
    if (!repl) continue;
    if (toks[i + 1].type != Tok::LParen) continue;
    DeprecatedUse u;
    u.name = toks[i].text;
    u.replacement = repl;
    u.file = fileName;
    u.line = toks[i].line;
    u.col = toks[i].col;
    u.message = "funkcja \"" + u.name + "\" jest przestarzala - uzyj \"" + u.replacement + "\"";
    uses.push_back(std::move(u));
  }
  return uses;
}

} // namespace bravo
