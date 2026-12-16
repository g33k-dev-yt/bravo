#include "vm.h"
#include "lexer.h"
#include "suggest.h"
#include <cmath>

namespace bravo {

namespace {
// E10: runtime limit for string concatenation.
constexpr size_t kMaxStringLength = 1000000;
} // namespace

VM::VM(Program prog, std::string fileName, GameHost& host)
    : prog_(std::move(prog)), file_(std::move(fileName)), host_(host) {
  for (auto& s : prog_.stmts)
    if (s->kind == Stmt::FuncDef) functions_[s->name] = s.get();
}

std::string VM::loc(int line, int col) const {
  return file_ + ":" + std::to_string(line) + ":" + std::to_string(col);
}

std::string VM::profileLine() const {
  return "instr=" + std::to_string(profile_.instructions) +
         " evals=" + std::to_string(profile_.evals) +
         " stmts=" + std::to_string(profile_.stmts) +
         " calls=" + std::to_string(profile_.calls) +
         " builtins=" + std::to_string(profile_.builtinCalls) +
         " max_depth=" + std::to_string(profile_.maxDepth);
}

std::vector<std::string> VM::variableNames(const Frame* frame) const {
  std::vector<std::string> names;
  names.reserve(globals_.size() + (frame ? frame->locals.size() : 0));
  for (const auto& entry : globals_) names.push_back(entry.first);
  if (frame)
    for (const auto& entry : frame->locals) names.push_back(entry.first);
  return names;
}

std::vector<std::string> VM::functionNames() const {
  std::vector<std::string> names;
  names.reserve(functions_.size() + easyScriptBuiltins().size() + easyScriptKeywords().size());
  for (const auto& entry : functions_) names.push_back(entry.first);
  for (const auto& b : easyScriptBuiltins()) names.push_back(b.name);
  for (const auto& k : easyScriptKeywords()) names.push_back(k.word);
  return names;
}

bool VM::tick(int line, int col, std::string& err) {
  profile_.instructions++;
  if (++instrUsed_ > instrLimit_) {
    err = loc(line, col) + " — przekroczono limit instrukcji (" +
          std::to_string(instrLimit_) + "); mozliwa nieskonczona petla";
    return false;
  }
  return true;
}

bool VM::hasFunction(const std::string& name) const { return functions_.count(name) != 0; }

Value* VM::lookup(const std::string& name, Frame* frame) {
  if (frame) {
    auto it = frame->locals.find(name);
    if (it != frame->locals.end()) return &it->second;
  }
  auto it = globals_.find(name);
  if (it != globals_.end()) return &it->second;
  return nullptr;
}

bool VM::runTopLevel(std::string& errorOut) {
  // Top-level `let` declares globals (docs/03: let at file top level =
  // global), so execute with no frame: Let goes to globals_.
  for (auto& s : prog_.stmts) {
    if (s->kind == Stmt::FuncDef) continue;
    Value ret;
    if (execStmt(*s, nullptr, ret, errorOut) < 0) return false;
  }
  return true;
}

bool VM::callFunction(const std::string& name, const std::vector<Value>& args,
                      Value& out, std::string& errorOut) {
  auto it = functions_.find(name);
  if (it == functions_.end()) {
    errorOut = "brak funkcji \"" + name + "\"" + suggestionSuffix(name, functionNames());
    return false;
  }
  // The instruction budget guards one call (one frame step), not the whole
  // session: a cumulative counter killed every game after ~1M instructions.
  instrUsed_ = 0;
  return callUserFunction(*it->second, args, out, errorOut);
}

bool VM::callUserFunction(const Stmt& fn, const std::vector<Value>& args,
                          Value& out, std::string& err) {
  if (depth_ >= depthLimit_) {
    err = loc(fn.line, fn.col) + " — przekroczono limit rekurencji (" +
          std::to_string(depthLimit_) + ")";
    return false;
  }
  if (args.size() != fn.params.size()) {
    err = loc(fn.line, fn.col) + " — funkcja \"" + fn.name + "\" oczekuje " +
          std::to_string(fn.params.size()) + " argumentow, otrzymala " +
          std::to_string(args.size());
    return false;
  }
  profile_.calls++;
  depth_++;
  if (depth_ > profile_.maxDepth) profile_.maxDepth = depth_;
  Frame frame;
  for (size_t i = 0; i < args.size(); ++i) frame.locals[fn.params[i]] = args[i];
  Value ret = Value::nil();
  int r = execBlock(fn.body, &frame, ret, err);
  depth_--;
  if (r < 0) return false;
  out = ret;
  return true;
}

int VM::execBlock(const std::vector<std::shared_ptr<Stmt>>& body, Frame* frame,
                  Value& ret, std::string& err) {
  for (auto& s : body) {
    int r = execStmt(*s, frame, ret, err);
    if (r != 0) return r;
  }
  return 0;
}

namespace {
bool numOp(const Value& a, const Value& b, const std::string& op, Value& out,
           const std::string& where, std::string& err) {
  if (a.type != Value::Number || b.type != Value::Number) {
    err = where + " — operator '" + op + "' wymaga liczb, jest " +
          a.typeName() + " i " + b.typeName();
    return false;
  }
  if (op == "+") out = Value::number(a.num + b.num);
  else if (op == "-") out = Value::number(a.num - b.num);
  else if (op == "*") out = Value::number(a.num * b.num);
  else if (op == "/") {
    if (b.num == 0) { err = where + " — dzielenie przez zero"; return false; }
    out = Value::number(a.num / b.num);
  } else if (op == "%") {
    if (b.num == 0) { err = where + " — modulo przez zero"; return false; }
    out = Value::number(std::fmod(a.num, b.num));
  }
  return true;
}
} // namespace

int VM::execStmt(const Stmt& s, Frame* frame, Value& ret, std::string& err) {
  profile_.stmts++;
  curLine_ = s.line;
  curCol_ = s.col;
  if (!tick(s.line, s.col, err)) return -1;
  auto where = [this, &s] { return loc(s.line, s.col); };
  switch (s.kind) {
    case Stmt::Let: {
      Value v = Value::nil();
      if (s.expr && !eval(*s.expr, frame, v, err)) return -1;
      if (frame) frame->locals[s.name] = v; else globals_[s.name] = v;
      return 0;
    }
    case Stmt::Assign: {
      Value v;
      if (!eval(*s.expr, frame, v, err)) return -1;
      if (s.expr2) { // index assignment: arr[i] = v
        Value* base = lookup(s.name, frame);
        if (!base) {
          err = where() + " — nieznana nazwa \"" + s.name + "\"" +
                suggestionSuffix(s.name, variableNames(frame));
          return -1;
        }
        if (base->type != Value::Array) { err = where() + " — \"" + s.name + "\" nie jest tablica"; return -1; }
        Value idx;
        if (!eval(*s.expr2, frame, idx, err)) return -1;
        if (idx.type != Value::Number) { err = where() + " — indeks musi byc liczba"; return -1; }
        long long i = static_cast<long long>(idx.num);
        if (i < 0 || i >= static_cast<long long>(base->arr->size())) {
          err = where() + " — indeks poza zakresem tablicy"; return -1;
        }
        (*base->arr)[static_cast<size_t>(i)] = v;
        return 0;
      }
      Value* slot = lookup(s.name, frame);
      if (!slot) {
        err = where() + " — przypisanie do nieznanej nazwy \"" + s.name + "\"" +
              suggestionSuffix(s.name, variableNames(frame));
        return -1;
      }
      *slot = v;
      return 0;
    }
    case Stmt::Compound: {
      Value rhs;
      if (!eval(*s.expr, frame, rhs, err)) return -1;
      std::string op = s.op.substr(0, 1);
      if (s.expr2) { // compound index assignment: arr[i] += v
        Value* base = lookup(s.name, frame);
        if (!base) {
          err = where() + " — nieznana nazwa \"" + s.name + "\"" +
                suggestionSuffix(s.name, variableNames(frame));
          return -1;
        }
        if (base->type != Value::Array) { err = where() + " — \"" + s.name + "\" nie jest tablica"; return -1; }
        Value idx;
        if (!eval(*s.expr2, frame, idx, err)) return -1;
        if (idx.type != Value::Number) { err = where() + " — indeks musi byc liczba"; return -1; }
        long long i = static_cast<long long>(idx.num);
        if (i < 0 || i >= static_cast<long long>(base->arr->size())) {
          err = where() + " — indeks poza zakresem tablicy"; return -1;
        }
        Value out;
        if (!numOp((*base->arr)[static_cast<size_t>(i)], rhs, op, out, where(), err)) return -1;
        (*base->arr)[static_cast<size_t>(i)] = out;
        return 0;
      }
      Value* slot = lookup(s.name, frame);
      if (!slot) {
        err = where() + " — nieznana nazwa \"" + s.name + "\"" +
              suggestionSuffix(s.name, variableNames(frame));
        return -1;
      }
      Value out;
      if (!numOp(*slot, rhs, op, out, where(), err)) return -1;
      *slot = out;
      return 0;
    }
    case Stmt::ExprStmt: {
      Value v;
      if (!eval(*s.expr, frame, v, err)) return -1;
      return 0;
    }
    case Stmt::If: {
      Value c;
      if (!eval(*s.expr, frame, c, err)) return -1;
      if (c.truthy()) return execBlock(s.body, frame, ret, err);
      if (s.hasElse) return execBlock(s.elseBody, frame, ret, err);
      return 0;
    }
    case Stmt::While: {
      for (;;) {
        if (!tick(s.line, s.col, err)) return -1;
        Value c;
        if (!eval(*s.expr, frame, c, err)) return -1;
        if (!c.truthy()) break;
        int r = execBlock(s.body, frame, ret, err);
        if (r != 0) return r;
      }
      return 0;
    }
    case Stmt::For: {
      Value list;
      if (!eval(*s.expr, frame, list, err)) return -1;
      if (list.type != Value::Array) { err = where() + " — for..in wymaga tablicy"; return -1; }
      // copy items (body may mutate the array)
      std::vector<Value> items = *list.arr;
      for (auto& item : items) {
        if (frame) frame->locals[s.name] = item; else globals_[s.name] = item;
        int r = execBlock(s.body, frame, ret, err);
        if (r != 0) return r;
      }
      return 0;
    }
    case Stmt::Return: {
      ret = Value::nil();
      if (s.expr && !eval(*s.expr, frame, ret, err)) return -1;
      return 1;
    }
    case Stmt::FuncDef:
      globals_[s.name] = Value::nil(); // registration happens in ctor; harmless
      return 0;
    case Stmt::Block:
      return execBlock(s.body, frame, ret, err);
  }
  return 0;
}

bool VM::eval(const Expr& e, Frame* frame, Value& out, std::string& err) {
  profile_.evals++;
  // Count every expression toward the budget, but report the statement that
  // ran out of instructions rather than whichever token happened to trip it.
  if (!tick(curLine_ ? curLine_ : e.line, curLine_ ? curCol_ : e.col, err)) return false;
  auto where = [this, &e] { return loc(e.line, e.col); };
  switch (e.kind) {
    case Expr::Num: out = Value::number(e.num); return true;
    case Expr::Str: out = Value::string_(e.str); return true;
    case Expr::Bool: out = Value::boolean_(e.boolean); return true;
    case Expr::NilE: out = Value::nil(); return true;
    case Expr::Var: {
      Value* v = lookup(e.str, frame);
      if (!v) {
        err = where() + " — nieznana nazwa \"" + e.str + "\"" +
              suggestionSuffix(e.str, variableNames(frame));
        return false;
      }
      out = *v; return true;
    }
    case Expr::ArrayLit: {
      std::vector<Value> items;
      for (auto& k : e.kids) { Value v; if (!eval(*k, frame, v, err)) return false; items.push_back(v); }
      out = Value::array_(items); return true;
    }
    case Expr::Index: {
      Value base, idx;
      if (!eval(*e.kids[0], frame, base, err)) return false;
      if (!eval(*e.kids[1], frame, idx, err)) return false;
      if (base.type != Value::Array) { err = where() + " — indeksowanie wymaga tablicy"; return false; }
      if (idx.type != Value::Number) { err = where() + " — indeks musi byc liczba"; return false; }
      long long i = static_cast<long long>(idx.num);
      if (i < 0 || i >= static_cast<long long>(base.arr->size())) {
        err = where() + " — indeks poza zakresem tablicy"; return false;
      }
      out = (*base.arr)[static_cast<size_t>(i)]; return true;
    }
    case Expr::Unary: {
      Value v;
      if (!eval(*e.kids[0], frame, v, err)) return false;
      if (e.str == "-") {
        if (v.type != Value::Number) { err = where() + " — operator - wymaga liczby"; return false; }
        out = Value::number(-v.num);
      } else {
        out = Value::boolean_(!v.truthy());
      }
      return true;
    }
    case Expr::Binary: {
      if (e.str == "and") {
        Value l; if (!eval(*e.kids[0], frame, l, err)) return false;
        if (!l.truthy()) { out = Value::boolean_(false); return true; }
        Value r; if (!eval(*e.kids[1], frame, r, err)) return false;
        out = Value::boolean_(r.truthy()); return true;
      }
      if (e.str == "or") {
        Value l; if (!eval(*e.kids[0], frame, l, err)) return false;
        if (l.truthy()) { out = Value::boolean_(true); return true; }
        Value r; if (!eval(*e.kids[1], frame, r, err)) return false;
        out = Value::boolean_(r.truthy()); return true;
      }
      Value l, r;
      if (!eval(*e.kids[0], frame, l, err)) return false;
      if (!eval(*e.kids[1], frame, r, err)) return false;
      if (e.str == "==") { out = Value::boolean_(valuesEqual(l, r)); return true; }
      if (e.str == "!=") { out = Value::boolean_(!valuesEqual(l, r)); return true; }
      if (e.str == "<" || e.str == "<=" || e.str == ">" || e.str == ">=") {
        if (l.type == Value::String && r.type == Value::String) {
          int cmp = l.str.compare(r.str);
          bool v = e.str == "<" ? cmp < 0 : e.str == "<=" ? cmp <= 0
                   : e.str == ">" ? cmp > 0 : cmp >= 0;
          out = Value::boolean_(v); return true;
        }
        if (l.type != Value::Number || r.type != Value::Number) {
          err = where() + " — porownanie wymaga liczb albo tekstow"; return false;
        }
        bool v = e.str == "<" ? l.num < r.num : e.str == "<=" ? l.num <= r.num
                 : e.str == ">" ? l.num > r.num : l.num >= r.num;
        out = Value::boolean_(v); return true;
      }
      if (e.str == "+" && l.type == Value::String && r.type == Value::String) {
        // E10: a loop that keeps appending can exhaust memory; refuse a
        // string larger than the limit instead of crashing.
        if (l.str.size() + r.str.size() > kMaxStringLength) {
          err = where() + " — zbyt dlugi tekst (limit " +
                std::to_string(kMaxStringLength) + " znakow)";
          return false;
        }
        out = Value::string_(l.str + r.str); return true;
      }
      return numOp(l, r, e.str, out, where(), err);
    }
    case Expr::Call: {
      std::vector<Value> args;
      args.reserve(e.kids.size());
      for (auto& k : e.kids) { Value v; if (!eval(*k, frame, v, err)) return false; args.push_back(v); }
      if (isBuiltinName(e.str)) {
        profile_.builtinCalls++;
        RuntimeError rerr;
        if (!callBuiltin(e.str, args, host_, out, rerr)) {
          err = where() + " — " + rerr.message; return false;
        }
        return true;
      }
      auto it = functions_.find(e.str);
      if (it == functions_.end()) {
        err = where() + " — nieznana funkcja \"" + e.str + "\"" +
              suggestionSuffix(e.str, functionNames());
        return false;
      }
      return callUserFunction(*it->second, args, out, err);
    }
  }
  return false;
}

LoadedScript loadScript(const std::string& source, const std::string& fileName, GameHost& host) {
  LoadedScript ls;
  std::vector<Token> toks;
  LexError lerr;
  if (!lexSource(source, fileName, toks, lerr)) {
    ls.error = fileName + ":" + std::to_string(lerr.line) + ":" + std::to_string(lerr.col) +
               " — " + lerr.message;
    return ls;
  }
  Program prog;
  ParseError perr;
  if (!parseProgram(toks, prog, perr)) {
    ls.error = fileName + ":" + std::to_string(perr.line) + ":" + std::to_string(perr.col) +
               " — " + perr.message;
    return ls;
  }
  ls.vm = new VM(std::move(prog), fileName, host);
  std::string err;
  if (!ls.vm->runTopLevel(err)) { ls.error = err; return ls; }
  ls.ok = true;
  return ls;
}

std::string formatCallbackError(const std::string& fn, const std::string& err) {
  const size_t sep = err.find(" — ");
  if (sep == std::string::npos) return "blad wykonania w " + fn + "(): " + err;
  return err.substr(0, sep) + " — blad wykonania w " + fn + "(): " + err.substr(sep + 5);
}

} // namespace bravo
