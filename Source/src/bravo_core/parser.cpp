#include "ast.h"
#include "grammar.h"
#include "lexer.h"
#include <algorithm>
#include <utility>

namespace bravo {

const std::vector<std::vector<Tok>>& binaryOperatorLevels() {
  static const std::vector<std::vector<Tok>> levels = {
      {Tok::Or},
      {Tok::And},
      {Tok::EqEq, Tok::NotEq, Tok::Lt, Tok::Le, Tok::Gt, Tok::Ge},
      {Tok::Plus, Tok::Minus},
      {Tok::Star, Tok::Slash, Tok::Percent},
  };
  return levels;
}

const std::vector<Tok>& unaryOperatorTokens() {
  static const std::vector<Tok> ops = {Tok::Minus, Tok::Not};
  return ops;
}

const std::vector<Tok>& compoundAssignTokens() {
  static const std::vector<Tok> ops = {Tok::PlusEq, Tok::MinusEq, Tok::StarEq, Tok::SlashEq};
  return ops;
}

std::string operatorSpelling(Tok t) { return tokenName(t); }

namespace {
using E = std::shared_ptr<Expr>;
using S = std::shared_ptr<Stmt>;

bool contains(const std::vector<Tok>& list, Tok t) {
  return std::find(list.begin(), list.end(), t) != list.end();
}

E mkE(Expr::Kind k, const Token& t) { auto e = std::make_shared<Expr>(); e->kind = k; e->line = t.line; e->col = t.col; return e; }
S mkS(Stmt::Kind k, const Token& t) { auto s = std::make_shared<Stmt>(); s->kind = k; s->line = t.line; s->col = t.col; return s; }

struct Parser {
  const std::vector<Token>& t;
  size_t p = 0;
  ParseError& err;
  bool failed = false;
  int exprDepth_ = 0;  // expression nesting (E10)
  int blockDepth_ = 0; // block nesting (E10)
  Parser(const std::vector<Token>& toks, ParseError& e) : t(toks), err(e) {}
  const Token& cur() const { return t[p]; }
  const Token& peek(size_t off = 1) const { return t[std::min(p + off, t.size() - 1)]; }
  bool at(Tok k) const { return cur().type == k; }
  Token take() { Token x = cur(); if (p + 1 < t.size()) p++; return x; }
  bool eat(Tok k) { if (at(k)) { take(); return true; } return false; }
  void fail(const std::string& m) { if (!failed) { err = {m, cur().line, cur().col}; } failed = true; }
  void skipSeps() { while (at(Tok::Newline) || at(Tok::Semi)) take(); }
  bool expect(Tok k, const char* what) {
    if (eat(k)) return true;
    fail(std::string("oczekiwano ") + what + ", jest " + tokenName(cur().type));
    return false;
  }

  E parseBinary(int level) {
    if (level >= static_cast<int>(binaryOperatorLevels().size())) return parseUnary();
    E l = parseBinary(level + 1);
    const auto& ops = binaryOperatorLevels()[static_cast<size_t>(level)];
    while (!failed && contains(ops, cur().type)) {
      Token op = take();
      auto r = parseBinary(level + 1);
      auto e = mkE(Expr::Binary, op);
      e->str = operatorSpelling(op.type);
      e->kids = {l, r};
      l = e;
    }
    return l;
  }

  E parseExpr() {
    if (exprDepth_ >= kMaxParseDepth) {
      fail("zbyt glebokie zagniezdzenie wyrazenia (limit " +
           std::to_string(kMaxParseDepth) + ")");
      return mkE(Expr::NilE, cur());
    }
    exprDepth_++;
    E e = parseBinary(0);
    exprDepth_--;
    return e;
  }

  E parseUnary() {
    // Unary operators nest recursively; guard the chain too so a long run of
    // "not not not ..." is a parse error, not a stack overflow (E10).
    if (exprDepth_ >= kMaxParseDepth) {
      fail("zbyt glebokie zagniezdzenie wyrazenia (limit " +
           std::to_string(kMaxParseDepth) + ")");
      return mkE(Expr::NilE, cur());
    }
    if (contains(unaryOperatorTokens(), cur().type)) {
      Token op = take();
      exprDepth_++;
      auto operand = parseUnary();
      exprDepth_--;
      auto e = mkE(Expr::Unary, op);
      e->str = operatorSpelling(op.type);
      e->kids = {operand};
      return e;
    }
    return parsePostfix();
  }

  E parsePostfix() {
    auto e = parsePrimary();
    while (!failed && at(Tok::LBracket)) {
      Token tk = take();
      auto idx = parseExpr();
      expect(Tok::RBracket, "']'");
      auto n = mkE(Expr::Index, tk); n->kids = {e, idx}; e = n;
    }
    return e;
  }

  E parsePrimary() {
    Token tk = cur();
    if (eat(Tok::Number)) { auto e = mkE(Expr::Num, tk); e->num = tk.number; return e; }
    if (eat(Tok::String)) { auto e = mkE(Expr::Str, tk); e->str = tk.text; return e; }
    if (eat(Tok::True)) { auto e = mkE(Expr::Bool, tk); e->boolean = true; return e; }
    if (eat(Tok::False)) { auto e = mkE(Expr::Bool, tk); e->boolean = false; return e; }
    if (eat(Tok::NilTok)) { return mkE(Expr::NilE, tk); }
    if (at(Tok::LParen)) { take(); auto e = parseExpr(); expect(Tok::RParen, "')'"); return e; }
    if (at(Tok::LBracket)) {
      take(); auto e = mkE(Expr::ArrayLit, tk);
      if (!at(Tok::RBracket)) {
        e->kids.push_back(parseExpr());
        while (!failed && eat(Tok::Comma)) {
          if (e->kids.size() >= kMaxArrayLiteralItems) {
            fail("za duzo elementow tablicy w kodzie (limit " +
                 std::to_string(kMaxArrayLiteralItems) + ")");
            break;
          }
          e->kids.push_back(parseExpr());
        }
      }
      expect(Tok::RBracket, "']'");
      return e;
    }
    if (at(Tok::Ident)) {
      Token name = take();
      if (at(Tok::LParen)) {
        take();
        auto e = mkE(Expr::Call, name); e->str = name.text;
        if (!at(Tok::RParen)) {
          e->kids.push_back(parseExpr());
          while (!failed && eat(Tok::Comma)) {
            if (e->kids.size() >= kMaxCallArgs) {
              fail("zbyt wiele argumentow wywolania (limit " +
                   std::to_string(kMaxCallArgs) + ")");
              break;
            }
            e->kids.push_back(parseExpr());
          }
        }
        expect(Tok::RParen, "')'");
        return e;
      }
      auto e = mkE(Expr::Var, name); e->str = name.text; return e;
    }
    fail(std::string("oczekiwano wyrazenia, jest ") + tokenName(tk.type));
    take();
    return mkE(Expr::NilE, tk);
  }

  std::vector<S> parseBlock() {
    std::vector<S> body;
    if (blockDepth_ >= kMaxParseDepth) {
      fail("zbyt glebokie zagniezdzenie blokow (limit " +
           std::to_string(kMaxParseDepth) + ")");
      return body;
    }
    blockDepth_++;
    expect(Tok::LBrace, "'{'");
    skipSeps();
    while (!failed && !at(Tok::RBrace) && !at(Tok::End)) {
      auto s = parseStmt();
      if (s) body.push_back(s);
      skipSeps();
    }
    expect(Tok::RBrace, "'}'");
    blockDepth_--;
    return body;
  }

  S parseStmt() {
    Token tk = cur();
    if (eat(Tok::Let)) {
      if (!at(Tok::Ident)) { fail("oczekiwano nazwy zmiennej po let"); return nullptr; }
      Token n = take();
      auto s = mkS(Stmt::Let, tk); s->name = n.text;
      if (eat(Tok::Assign)) s->expr = parseExpr();
      return s;
    }
    if (at(Tok::Function)) {
      take();
      if (!at(Tok::Ident)) { fail("oczekiwano nazwy funkcji"); return nullptr; }
      Token n = take();
      auto s = mkS(Stmt::FuncDef, tk); s->name = n.text;
      expect(Tok::LParen, "'('");
      if (!at(Tok::RParen)) {
        s->params.push_back(take().text);
        while (!failed && eat(Tok::Comma)) {
          if (s->params.size() >= kMaxParams) {
            fail("zbyt wielu parametrow funkcji (limit " + std::to_string(kMaxParams) + ")");
            break;
          }
          if (at(Tok::Ident)) s->params.push_back(take().text); else fail("oczekiwano nazwy parametru");
        }
      }
      expect(Tok::RParen, "')'");
      s->body = parseBlock();
      return s;
    }
    if (eat(Tok::If)) {
      auto s = mkS(Stmt::If, tk);
      s->expr = parseExpr();
      s->body = parseBlock();
      skipSeps();
      // else may be on next line after '}' -- peek through newlines carefully:
      // only accept if next non-sep token is Else and we're directly after block.
      size_t save = p;
      skipSeps();
      if (eat(Tok::Else)) {
        s->hasElse = true;
        if (at(Tok::If)) { auto nested = parseStmt(); if (nested) s->elseBody = {nested}; }
        else s->elseBody = parseBlock();
      } else p = save;
      return s;
    }
    if (eat(Tok::While)) {
      auto s = mkS(Stmt::While, tk); s->expr = parseExpr(); s->body = parseBlock(); return s;
    }
    if (eat(Tok::For)) {
      auto s = mkS(Stmt::For, tk);
      if (!at(Tok::Ident)) { fail("oczekiwano zmiennej po for"); return nullptr; }
      s->name = take().text;
      expect(Tok::In, "'in'");
      s->expr = parseExpr();
      s->body = parseBlock();
      return s;
    }
    if (eat(Tok::Return)) {
      auto s = mkS(Stmt::Return, tk);
      if (!at(Tok::Newline) && !at(Tok::Semi) && !at(Tok::RBrace) && !at(Tok::End)) s->expr = parseExpr();
      return s;
    }
    if (at(Tok::Ident)) {
      // assignment? lookahead: Ident ('[' expr ']')? ( '=' | '+=' ...)
      Token name = cur();
      size_t save = p;
      take();
      E indexExpr;
      if (at(Tok::LBracket)) {
        take(); indexExpr = parseExpr(); expect(Tok::RBracket, "']'");
      }
      if (at(Tok::Assign)) {
        take(); auto s = mkS(Stmt::Assign, name); s->name = name.text; s->expr2 = indexExpr; s->expr = parseExpr(); return s;
      }
      Tok copTok{};
      bool isCompound = false;
      for (Tok c : compoundAssignTokens()) {
        if (at(c)) { copTok = c; isCompound = true; break; }
      }
      if (isCompound) {
        take(); auto s = mkS(Stmt::Compound, name); s->name = name.text;
        s->op = operatorSpelling(copTok); s->expr2 = indexExpr; s->expr = parseExpr(); return s;
      }
      p = save; // not assignment: expression statement
    }
    auto s = mkS(Stmt::ExprStmt, tk);
    s->expr = parseExpr();
    return s;
  }
};
} // namespace

bool parseProgram(const std::vector<Token>& tokens, Program& out, ParseError& err) {
  Parser ps(tokens, err);
  ps.skipSeps();
  while (!ps.at(Tok::End) && !ps.failed) {
    auto s = ps.parseStmt();
    if (s) out.stmts.push_back(s);
    ps.skipSeps();
  }
  if (ps.failed) return false;
  if (!ps.at(Tok::End)) { err = {"nieoczekiwany koniec programu", ps.cur().line, ps.cur().col}; return false; }
  return true;
}

} // namespace bravo
