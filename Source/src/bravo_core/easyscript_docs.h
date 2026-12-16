#pragma once
#include <string>

namespace bravo {

// Generates the EasyScript reference and the built-in naming audit from the
// runtime's own tables (lexer.cpp keyword table, game_api.cpp built-in table,
// input.h button names). The generated files live in Source/docs and a test
// (reference_test) fails when they are stale.
std::string easyScriptReferenceMarkdown(const std::string& version);
std::string builtinAuditMarkdown();
// E11: grammar + operator precedence + parser limits, printed from the same
// tables parser.cpp uses.
std::string easyScriptGrammarMarkdown(const std::string& version);

// Writes docs/EASYSCRIPT_REFERENCE.md, docs/BUILTIN_AUDIT.md and
// docs/EASYSCRIPT_GRAMMAR.md under docsDir.
bool writeEasyScriptDocs(const std::string& docsDir, const std::string& version,
                         std::string& err);
// Compares the committed files with freshly generated ones. Returns false and
// fills err when missing or stale (E1 staleness test).
bool checkEasyScriptDocs(const std::string& docsDir, const std::string& version,
                         std::string& err);

} // namespace bravo
