#pragma once
#include "dev_project.h"
#include "game_api.h"
#include "sdl_audio.h"
#include <map>
#include <string>
#include <vector>

namespace bravo {

// Loads whatever Bravo was pointed at: a .brv package, a BravoGE project
// folder, a script inside a project, or a loose .es file.
bool loadGameSource(const std::string& path, GameSource& out, std::string& errorOut);

// Decodes the resources of a loaded game: sprite sheet (assets/sprites.png +
// assets/sprites.json) and tile maps (assets/maps/*.json). Sets host.sprites /
// host.maps to `sheet` / `maps`, which must outlive the host's use of them.
// Problems are appended to `problems` as readable lines (no "Bravo: " prefix).
void attachGameAssets(const GamePackage& pkg, GameHost& host, SpriteSheet& sheet,
                      std::map<std::string, TileMap>& maps,
                      std::vector<std::string>& problems);

// Registers every .wav member with the audio player (id = member name without
// ".wav", e.g. "assets/audio/bloom"). Works without an audio device. Returns
// the member names that were not valid WAV files.
std::vector<std::string> registerGameSounds(const GamePackage& pkg, SdlAudio& audio);

} // namespace bravo
