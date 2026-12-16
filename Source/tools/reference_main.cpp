// bravo_reference - generates the EasyScript reference and built-in naming
// audit from the runtime's own tables, and checks that the committed docs in
// Source/docs are not stale.
//
//   bravo_reference                    print EASYSCRIPT_REFERENCE.md to stdout
//   bravo_reference --audit            print BUILTIN_AUDIT.md to stdout
//   bravo_reference --grammar          print EASYSCRIPT_GRAMMAR.md to stdout
//   bravo_reference --write <docsDir>  write all generated docs
//   bravo_reference --check <docsDir>  exit 1 when a committed doc is stale
#include "easyscript_docs.h"
#include <iostream>
#include <string>

#ifndef BRAVO_VERSION
#define BRAVO_VERSION "0.0.0"
#endif

int main(int argc, char** argv) {
  const std::string version = BRAVO_VERSION;
  if (argc == 1) {
    std::cout << bravo::easyScriptReferenceMarkdown(version);
    return 0;
  }
  const std::string arg = argv[1];
  if (arg == "--audit") {
    std::cout << bravo::builtinAuditMarkdown();
    return 0;
  }
  if (arg == "--grammar") {
    std::cout << bravo::easyScriptGrammarMarkdown(version);
    return 0;
  }
  if (arg == "--version" || arg == "-v") {
    std::cout << "bravo_reference " << version << "\n";
    return 0;
  }
  if ((arg == "--write" || arg == "--check") && argc >= 3) {
    const std::string docsDir = argv[2];
    std::string err;
    if (arg == "--write") {
      if (!bravo::writeEasyScriptDocs(docsDir, version, err)) {
        std::cerr << "bravo_reference: " << err << "\n";
        return 1;
      }
      std::cout << "wrote EASYSCRIPT_REFERENCE.md, BUILTIN_AUDIT.md and EASYSCRIPT_GRAMMAR.md in "
                << docsDir << "\n";
      return 0;
    }
    if (!bravo::checkEasyScriptDocs(docsDir, version, err)) {
      std::cerr << err;
      return 1;
    }
    std::cout << "generated docs are up to date\n";
    return 0;
  }
  std::cerr << "usage: bravo_reference [--audit | --grammar | --write <docsDir> | --check <docsDir> | --version]\n";
  return 2;
}
