#pragma once
#include <string>

namespace bravo {

// Runs a .brv (or a loose .es) until the player quits. Returns process-style
// exit code: 0 = clean, 1 = load/runtime error.
int runGame(const std::string& path);

} // namespace bravo
