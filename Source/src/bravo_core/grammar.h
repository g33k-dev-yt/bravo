#pragma once
#include "lexer.h"
#include <cstddef>
#include <string>
#include <vector>

namespace bravo {

// Operator tables shared by the parser (parser.cpp) and the generated grammar
// doc (docs/EASYSCRIPT_GRAMMAR.md): the doc is printed from exactly these
// tables, so adding an operator to the parser without updating the doc (or the
// other way round) fails the docs test.
const std::vector<std::vector<Tok>>& binaryOperatorLevels(); // lowest precedence first
const std::vector<Tok>& unaryOperatorTokens();
const std::vector<Tok>& compoundAssignTokens();
std::string operatorSpelling(Tok t);

// Parser limits (E10: limits instead of crashes) — enforced in parser.cpp and
// documented in the generated grammar doc.
constexpr int kMaxParseDepth = 128;
constexpr size_t kMaxArrayLiteralItems = 10000;
constexpr size_t kMaxCallArgs = 32;
constexpr size_t kMaxParams = 32;

} // namespace bravo
