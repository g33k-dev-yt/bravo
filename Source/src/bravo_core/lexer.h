#pragma once
#include <string>
#include <vector>

namespace bravo {

enum class Tok {
  End, Newline, Number, String, Ident,
  Let, Function, If, Else, While, For, In, Return, True, False, NilTok,
  And, Or, Not,
  Plus, Minus, Star, Slash, Percent,
  EqEq, NotEq, Lt, Le, Gt, Ge,
  Assign, PlusEq, MinusEq, StarEq, SlashEq,
  LParen, RParen, LBrace, RBrace, LBracket, RBracket, Comma, Semi, Dot
};

struct Token {
  Tok type;
  std::string text;   // ident/string/number literal
  double number = 0;
  int line = 1, col = 1;
};

struct LexError { std::string message; int line = 1, col = 1; };

// One table drives both the lexer and the generated EasyScript reference
// (docs/EASYSCRIPT_REFERENCE.md), so the two can never drift apart.
struct KeywordSpec {
  const char* word;
  Tok token;
};
const std::vector<KeywordSpec>& easyScriptKeywords();
// Human-readable name of a token kind (used by the reference generator and
// error/diagnostic tooling).
const char* tokenName(Tok t);

bool lexSource(const std::string& src, const std::string& fileName,
               std::vector<Token>& out, LexError& err);

} // namespace bravo
