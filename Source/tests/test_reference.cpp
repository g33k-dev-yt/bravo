// E1 / E11 / E14 tests: the EasyScript reference, the built-in naming audit
// and the grammar doc are generated from the runtime tables. The committed
// copies in Source/docs must match the generator byte for byte, and the
// generator must cover every keyword, built-in, button, operator and limit.
#include "easyscript_docs.h"
#include "game_api.h"
#include "grammar.h"
#include "input.h"
#include "lexer.h"

#include <cassert>
#include <cctype>
#include <iostream>
#include <string>
#include <vector>

#ifndef BRAVO_VERSION
#define BRAVO_VERSION "0.0.0"
#endif
#ifndef BRAVO_SOURCE_DIR
#define BRAVO_SOURCE_DIR "."
#endif

namespace {

bool contains(const std::string& text, const std::string& part) {
  return text.find(part) != std::string::npos;
}

// Counts the numbered rows of the "Audit table" (lines starting with "| <n> |").
int countAuditRows(const std::string& markdown) {
  int rows = 0;
  size_t start = 0;
  while (start <= markdown.size()) {
    size_t end = markdown.find('\n', start);
    const std::string line =
        markdown.substr(start, end == std::string::npos ? std::string::npos : end - start);
    if (line.size() > 3 && line[0] == '|' && line[1] == ' ' &&
        std::isdigit(static_cast<unsigned char>(line[2])))
      ++rows;
    if (end == std::string::npos) break;
    start = end + 1;
  }
  return rows;
}

} // namespace

int main() {
  using namespace bravo;

  // ---- E1: the committed docs are fresh (regenerate with
  //      `bravo_reference --write docs`; never edit them by hand).
  {
    std::string err;
    if (!checkEasyScriptDocs(std::string(BRAVO_SOURCE_DIR) + "/docs", BRAVO_VERSION, err)) {
      std::cerr << "reference_test: " << err << "\n";
      return 1;
    }
  }

  const std::string ref = easyScriptReferenceMarkdown(BRAVO_VERSION);
  const std::string audit = builtinAuditMarkdown();
  const std::string grammar = easyScriptGrammarMarkdown(BRAVO_VERSION);
  assert(contains(ref, std::string("Bravo ") + BRAVO_VERSION));
  assert(contains(grammar, std::string("Bravo ") + BRAVO_VERSION));

  // ---- E14: every built-in has a complete spec row, a reference row and one
  //      audit row with a naming verdict.
  {
    const auto& builtins = easyScriptBuiltins();
    assert(builtins.size() == 20);
    assert(countAuditRows(audit) == static_cast<int>(builtins.size()));
    for (const auto& b : builtins) {
      assert(b.name && *b.name);
      assert(b.signature && *b.signature);
      assert(b.returns && *b.returns);
      assert(b.category && *b.category);
      assert(b.summary && *b.summary);
      assert(b.auditNote != nullptr);
      const std::string quotedName = std::string("`") + b.name + "`";
      const std::string quotedSig = std::string("`") + b.signature + "`";
      assert(contains(ref, quotedSig));
      assert(contains(audit, quotedName));
      assert(contains(audit, quotedSig));
      // isBuiltinName() and the table can never disagree.
      assert(isBuiltinName(b.name));
    }
    assert(!isBuiltinName("not_a_builtin"));
    assert(contains(audit, "Findings"));
  }

  // ---- E1: keyword and button tables are the single source for the docs.
  {
    const auto& keywords = easyScriptKeywords();
    assert(keywords.size() == 14);
    for (const auto& k : keywords) {
      assert(contains(ref, std::string("`") + k.word + "`"));
    }
    const auto& buttons = easyScriptButtonNames();
    assert(buttons.size() == 8);
    const char* expected[] = {"up", "down", "left", "right", "a", "b", "start", "select"};
    for (int i = 0; i < 8; ++i) {
      assert(buttons[static_cast<size_t>(i)] == expected[i]);
      assert(std::string(buttonName(static_cast<Button>(i))) == expected[i]);
      assert(contains(ref, std::string("`") + expected[i] + "`"));
    }
    assert(kButtonCount == 8);
  }

  // ---- E11: the grammar doc is printed from the parser's operator tables and
  //      lists every parser limit.
  {
    for (const auto& level : binaryOperatorLevels())
      for (Tok t : level) assert(contains(grammar, "`" + operatorSpelling(t) + "`"));
    for (Tok t : unaryOperatorTokens()) assert(contains(grammar, "`" + operatorSpelling(t) + "`"));
    for (Tok t : compoundAssignTokens())
      assert(contains(grammar, "`" + operatorSpelling(t) + "`"));
    assert(contains(grammar, std::to_string(kMaxParseDepth)));
    assert(contains(grammar, std::to_string(kMaxArrayLiteralItems)));
    assert(contains(grammar, std::to_string(kMaxCallArgs)));
    assert(contains(grammar, std::to_string(kMaxParams)));
    assert(contains(grammar, "1,000,000"));
    assert(contains(grammar, "## Precedence"));
    assert(contains(grammar, "## Limits"));
    assert(contains(grammar, "## Tokens"));
  }

  std::cout << "reference_test: PASS\n";
  return 0;
}
