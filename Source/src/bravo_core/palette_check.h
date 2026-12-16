#pragma once
#include <string>
#include <vector>

namespace bravo {

// B24: static palette check used by `--check`. Every drawing built-in takes a
// palette index (0..255). When the colour argument is a literal number outside
// the palette (or a non-integer literal), report it with its source position
// and colour number. Games that stay inside the palette produce no issues.
struct PaletteIssue {
  std::string function;
  std::string file;
  int line = 1;
  int col = 1;
  long long color = 0;
  std::string message;
};

std::vector<PaletteIssue> checkScriptPalette(const std::string& source,
                                             const std::string& fileName,
                                             int paletteSize = 256);

// E33: ``--check`` warning when a script still calls a deprecated built-in
// alias (see deprecatedBuiltins() in game_api.h). Warnings do not fail the
// check unless ``--check --strict`` is used.
struct DeprecatedUse {
  std::string name;
  std::string replacement;
  std::string file;
  int line = 1;
  int col = 1;
  std::string message;
};

std::vector<DeprecatedUse> checkScriptDeprecated(const std::string& source,
                                                 const std::string& fileName);

} // namespace bravo
