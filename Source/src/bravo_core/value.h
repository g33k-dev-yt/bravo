#pragma once
#include <memory>
#include <string>
#include <vector>

namespace bravo {

struct Value {
  enum Type { Nil, Number, Bool, String, Array } type = Nil;
  double num = 0;
  bool boolean = false;
  std::string str;
  std::shared_ptr<std::vector<Value>> arr;

  static Value nil() { return Value{}; }
  static Value number(double v) { Value x; x.type = Number; x.num = v; return x; }
  static Value boolean_(bool v) { Value x; x.type = Bool; x.boolean = v; return x; }
  static Value string_(std::string v) { Value x; x.type = String; x.str = std::move(v); return x; }
  static Value array_(std::vector<Value> v) {
    Value x; x.type = Array; x.arr = std::make_shared<std::vector<Value>>(std::move(v)); return x;
  }
  bool truthy() const {
    if (type == Nil) return false;
    if (type == Bool) return boolean;
    if (type == Number) return num != 0;
    return true;
  }
  const char* typeName() const {
    switch (type) {
      case Nil: return "nil"; case Number: return "liczba"; case Bool: return "bool";
      case String: return "tekst"; case Array: return "tablica";
    }
    return "?";
  }
  // String coercion only for text() args / log(); arithmetic stays strict.
  std::string toString() const {
    if (type == String) return str;
    if (type == Number) {
      long long iv = static_cast<long long>(num);
      if (num == static_cast<double>(iv)) return std::to_string(iv);
      return std::to_string(num);
    }
    if (type == Bool) return boolean ? "true" : "false";
    return "nil";
  }
};

inline bool valuesEqual(const Value& a, const Value& b) {
  if (a.type != b.type) return false;
  switch (a.type) {
    case Value::Nil: return true;
    case Value::Number: return a.num == b.num;
    case Value::Bool: return a.boolean == b.boolean;
    case Value::String: return a.str == b.str;
    case Value::Array: return a.arr == b.arr;
  }
  return false;
}

} // namespace bravo
