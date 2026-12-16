#include "crash_guard.h"
#include <csetjmp>
#include <exception>

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <signal.h>
#include <cstring>
#endif

namespace bravo {
namespace {

thread_local jmp_buf g_env;
thread_local volatile int g_active = 0;   // 0 = not inside runGuarded
thread_local volatile int g_crashCode = 0;

#if defined(_WIN32)

int mapExceptionCode(DWORD code) {
  switch (code) {
    case EXCEPTION_ACCESS_VIOLATION:
    case EXCEPTION_IN_PAGE_ERROR: return 11;
    case EXCEPTION_INT_DIVIDE_BY_ZERO:
    case EXCEPTION_FLT_DIVIDE_BY_ZERO: return 8;
    case EXCEPTION_ILLEGAL_INSTRUCTION:
    case EXCEPTION_PRIV_INSTRUCTION: return 4;
    case EXCEPTION_STACK_OVERFLOW: return 12;
    default: return 1;
  }
}

LONG CALLBACK vectoredHandler(PEXCEPTION_POINTERS info) {
  const DWORD code = info && info->ExceptionRecord ? info->ExceptionRecord->ExceptionCode : 0;
  // Only fatal hardware-style faults are swallowed. C++ exceptions are handled
  // by try/catch below and must pass through untouched.
  switch (code) {
    case EXCEPTION_ACCESS_VIOLATION:
    case EXCEPTION_IN_PAGE_ERROR:
    case EXCEPTION_INT_DIVIDE_BY_ZERO:
    case EXCEPTION_FLT_DIVIDE_BY_ZERO:
    case EXCEPTION_ILLEGAL_INSTRUCTION:
    case EXCEPTION_PRIV_INSTRUCTION:
    case EXCEPTION_STACK_OVERFLOW:
      break;
    default:
      return EXCEPTION_CONTINUE_SEARCH;
  }
  if (!g_active) return EXCEPTION_CONTINUE_SEARCH;
  g_crashCode = mapExceptionCode(code);
  g_active = 0;
  std::longjmp(g_env, 1);
  return EXCEPTION_EXECUTE_HANDLER; // not reached
}

void installHandlers() {
  static bool installed = false;
  if (installed) return;
  installed = true;
  AddVectoredExceptionHandler(1, vectoredHandler);
}

#else

void signalHandler(int sig) {
  if (!g_active) {
    ::signal(sig, SIG_DFL);
    ::raise(sig);
    return;
  }
  g_crashCode = sig > 0 ? sig : 1;
  g_active = 0;
  std::longjmp(g_env, 1);
}

void installHandlers() {
  static bool installed = false;
  if (installed) return;
  installed = true;
  const int sigs[] = {SIGSEGV, SIGBUS, SIGFPE, SIGILL, SIGABRT};
  for (int s : sigs) {
    struct sigaction sa;
    std::memset(&sa, 0, sizeof(sa));
    sa.sa_handler = signalHandler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_NODEFER;
    sigaction(s, &sa, nullptr);
  }
}

#endif

} // namespace

bool runGuarded(const std::function<void()>& fn, int& crashCode) {
  crashCode = 0;
  if (!fn) return true;
  installHandlers();
  // Reset the barrier before running; a nested call overwrites the single slot,
  // which is documented as unsupported.
  g_active = 1;
  g_crashCode = 0;
  if (setjmp(g_env) != 0) {
    g_active = 0;
    crashCode = g_crashCode ? g_crashCode : 1;
    return false;
  }
  try {
    fn();
  } catch (const std::exception&) {
    g_active = 0;
    crashCode = 70;
    return false;
  } catch (...) {
    g_active = 0;
    crashCode = 70;
    return false;
  }
  g_active = 0;
  return true;
}

} // namespace bravo
