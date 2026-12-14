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
  long long instrUsed_ = 0;
  int depthLimit_ = 256;
  int depth_ = 0;

  bool tick(int line, int col, std::string& err);
  std::string loc(int line, int col) const;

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

} // namespace bravo
