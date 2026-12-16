#pragma once
#include <cstddef>
#include <string>

namespace bravo {

// Working set (resident memory) of the current process in bytes (B11 memory
// numbers). Returns 0 when unavailable.
std::size_t processMemoryBytes();

// "48.2 MB" / "640 KB" style formatting used in the BRAVO_MEMORY report.
std::string formatMemoryBytes(std::size_t bytes);

} // namespace bravo
