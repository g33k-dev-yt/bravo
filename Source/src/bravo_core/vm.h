#pragma once
#include "ast.h"
#include "game_api.h"
#include <random>
#include <string>
#include <unordered_map>

namespace bravo {

// Tree-walking VM for EasyScript (spec: docs/03_EASYSCRIPT.md).
// Instruction + recursion limits keep infinite loops from hanging Bravo.
class VM {
public:
  VM(Program prog, std::string fileName, GameHost& host);
  bool runTopLevel(std::string& errorOut);          // executes top-level lets
  bool callFunction(const std::string& name, const std::vector<Value>& args,
                    Value& out, std::string& errorOut);
  bool hasFunction(const std::string& name) const;
  void setInstructionLimit(long long n) { instrLimit_ = n; }
  void setRecursionLimit(int n) { depthLimit_ = n; }
  long long instructionsUsed() const { return instrUsed_; }

  // E9: always-on, cheap counters (a handful of integer increments per
  // instruction). Printed by the runtime when BRAVO_PROFILE=1.
  struct ProfileStats {
    long long instructions = 0;  // VM ticks (statements + expressions)
    long long evals = 0;         // expression evaluations
    long long stmts = 0;         // statement executions
    long long calls = 0;         // user function calls
    long long builtinCalls = 0;  // built-in function calls
    int maxDepth = 0;            // deepest user call stack
  };
  const ProfileStats& profile() const { return profile_; }
  // "instr=... evals=... stmts=... calls=... builtins=... max_depth=..."
  std::string profileLine() const;

private:
  struct ReturnSignal { Value value; };
  struct Frame {
    std::unordered_map<std::string, Value> locals;
  };

  Program prog_;
  std::string file_;
  GameHost& host_;
  std::unordered_map<std::string, Value> globals_;
  std::unordered_map<std::string, const Stmt*> functions_;
  long long instrLimit_ = 1000000;
  int curLine_ = 0; // statement location for limit errors raised in eval
  int curCol_ = 0;
  long long instrUsed_ = 0;
  int depthLimit_ = 256;
  int depth_ = 0;
  ProfileStats profile_;

  bool tick(int line, int col, std::string& err);
  std::string loc(int line, int col) const;
  // Candidate names for typo suggestions (E2/E3).
  std::vector<std::string> variableNames(const Frame* frame) const;
  std::vector<std::string> functionNames() const;

  // name resolution: local frame -> globals. Returns nullptr if unknown.
  Value* lookup(const std::string& name, Frame* frame);
  bool eval(const Expr& e, Frame* frame, Value& out, std::string& err);
  // returns: 0 normal, 1 return-signal (value in ret)
  int execBlock(const std::vector<std::shared_ptr<Stmt>>& body, Frame* frame,
                Value& ret, std::string& err);
  int execStmt(const Stmt& s, Frame* frame, Value& ret, std::string& err);
  bool callUserFunction(const Stmt& fn, const std::vector<Value>& args,
                        Value& out, std::string& err);
};

// Convenience: parse + run top-level + call init/update/draw in tests/tools.
struct LoadedScript {
  VM* vm = nullptr;
  bool ok = false;
  std::string error;
};

LoadedScript loadScript(const std::string& source, const std::string& fileName, GameHost& host);

// E2: turns a VM error "<file>:<line>:<col> — <message>" into the frame
// callback form "<file>:<line>:<col> — blad wykonania w <fn>(): <message>".
// Used by the game runner and the headless shot path so both print the same.
std::string formatCallbackError(const std::string& fn, const std::string& err);

} // namespace bravo
