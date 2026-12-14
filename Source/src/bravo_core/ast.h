#pragma once
#include "value.h"
#include <memory>
#include <string>
#include <vector>

namespace bravo {

struct Expr {
  enum Kind { Num, Str, Bool, NilE, Var, ArrayLit, Index, Call, Unary, Binary } kind = NilE;
  double num = 0;
  bool boolean = false;
  std::string str;          // string literal / var name / op / callee name
  int line = 1, col = 1;
  std::vector<std::shared_ptr<Expr>> kids; // operands/args/elements; Index: [base, idx]
};

struct Stmt {
  enum Kind { Let, Assign, Compound, ExprStmt, If, While, For, Return, Block, FuncDef } kind = Block;
  std::string name;         // var / func name / for-variable
  std::string op;           // compound op (+= ...)
  int line = 1, col = 1;
  std::shared_ptr<Expr> expr;   // value / condition / iterable
  std::shared_ptr<Expr> expr2;  // index expr for Assign to array element
  std::vector<std::string> params;
  std::vector<std::shared_ptr<Stmt>> body;       // block / then-branch
  std::vector<std::shared_ptr<Stmt>> elseBody;
  bool hasElse = false;
};

struct Program {
  std::vector<std::shared_ptr<Stmt>> stmts; // top-level (lets + funcdefs)
};

struct ParseError { std::string message; int line = 1, col = 1; };

bool parseProgram(const std::vector<struct Token>& tokens, Program& out, ParseError& err);

} // namespace bravo
