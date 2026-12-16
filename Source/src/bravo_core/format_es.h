#pragma once
#include <string>

namespace bravo {

// Canonical EasyScript formatter (E6). Same rules as Easy-Code's
// "Format document" (easycode/core/format.cpp) so the editor and
// `bravo --format` produce identical output:
//   - 4 spaces per indentation level, tracked from real brace tokens only
//     (braces inside strings and comments are ignored);
//   - lines starting with "}" are dedented one level;
//   - runs of spaces/tabs outside strings and comments collapse to one;
//   - binary operators get one space on each side, unary "-" / "not" stays
//     attached to its operand;
//   - no space after "(" or "[", before ")" / "]" / ",", and one space after ",";
//     function calls stay "name(" while "if (...)" keeps its space;
//   - text inside double-quoted strings and comments is never changed;
//   - CRLF becomes LF, trailing whitespace goes, runs of blank lines collapse
//     to one, leading/trailing blank lines are removed and the file ends with
//     one newline (an empty file stays empty).
// The formatter is deterministic and idempotent: formatting twice changes
// nothing (`formatEasyScript(formatEasyScript(x)) == formatEasyScript(x)`).
std::string formatEasyScript(const std::string& source);

} // namespace bravo
