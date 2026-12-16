#pragma once
#include "framebuffer.h"
#include "assets.h"
#include "input.h"
#include "value.h"
#include <functional>
#include <string>
#include <vector>

namespace bravo {

// Host interface implemented by the runtime/app and called by the VM's
// built-in functions (docs/02_SPECYFIKACJA_BRAVO.md sections 4-6).
// All built-ins live in game_api.cpp and only touch this interface.
struct GameHost {
  Framebuffer* fb = nullptr;
  const InputState* input = nullptr;
  const SpriteSheet* sprites = nullptr;
  const std::map<std::string, TileMap>* maps = nullptr;
  int camX = 0, camY = 0;
  std::vector<std::string> logs;
  virtual ~GameHost() = default;
  virtual bool playSound(const std::string& id) { (void)id; return false; }
  virtual void stopAudio() {}
  virtual double random01() = 0; // in [0,1)
  virtual bool randomSeed(double seed) { (void)seed; return true; }
  // Names of the sounds registered with the host, used for typo hints in
  // play() errors. Default: none (no hint).
  virtual std::vector<std::string> soundNames() const { return {}; }
  // Save storage (optional host feature). Default: no storage.
  virtual Value saveGet(const std::string& key, const Value& fallback) { (void)key; return fallback; }
  virtual bool saveSet(const std::string& key, const Value& v) { (void)key; (void)v; return false; }
  // UI language chosen by the player ("en" / "pl"). Games built on top of Bravo
  // use it to show their own text in the same language as the launcher.
  virtual std::string language() const { return "en"; }
};

struct RuntimeError { std::string message; int line = 1, col = 1; bool hasLoc = false; };

// Returns true on success. On API error returns false and fills err.
bool callBuiltin(const std::string& name, const std::vector<Value>& args,
                 GameHost& host, Value& out, RuntimeError& err);

// One entry per built-in function. This is the single list used by
// isBuiltinName(), the generated reference (docs/EASYSCRIPT_REFERENCE.md) and
// the naming audit (docs/BUILTIN_AUDIT.md).
struct BuiltinSpec {
  const char* name;
  const char* signature;  // e.g. "rect(x, y, w, h, color)"
  const char* returns;
  const char* category;
  const char* summary;
  const char* auditNote;  // empty = naming consistent; otherwise the finding
};
const std::vector<BuiltinSpec>& easyScriptBuiltins();

bool isBuiltinName(const std::string& name);

// E33: deprecated built-in aliases. Old names keep working during the
// transition period; `--check` warns about them (warning, not error) and the
// policy is documented in docs/EASYSCRIPT_DEPRECATION.md.
struct DeprecatedBuiltin {
  const char* oldName;
  const char* replacement;
  const char* since;     // version that deprecated it
  const char* removal;   // version when the old name stops working ("TBD" if open)
};
const std::vector<DeprecatedBuiltin>& deprecatedBuiltins();
// Returns the canonical replacement for a deprecated alias, or nullptr.
const char* deprecatedBuiltinReplacement(const std::string& name);

} // namespace bravo
