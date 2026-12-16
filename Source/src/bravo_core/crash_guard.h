#pragma once
#include <functional>

namespace bravo {

// Crash barrier (B14): keeps the launcher alive when a game dies. The function
// runs normally, returns true, and sets crashCode = 0. If it would crash
// (access violation / segfault / divide by zero / illegal instruction / abort)
// or throws a C++ exception, control returns here with true/false = false and a
// small non-zero crash code; the process keeps running.
//
// Implemented with a vectored exception handler on Windows and signal handlers
// on POSIX. Not re-entrant: one guarded call at a time.
bool runGuarded(const std::function<void()>& fn, int& crashCode);

} // namespace bravo
