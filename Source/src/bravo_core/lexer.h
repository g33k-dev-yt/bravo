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

bool lexSource(const std::string& src, const std::string& fileName,
               std::vector<Token>& out, LexError& err);

} // namespace bravo
