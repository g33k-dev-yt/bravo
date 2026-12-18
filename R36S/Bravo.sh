#!/bin/bash
# Bravo — PortMaster-style launcher for the R36S (ArkOS / ROCKNIX / dArkOSRE).
#
# Install:
#   1. Copy the whole "BRAVO" folder to  /roms/ports/BRAVO/
#      (inside it: bravo, *.brv, games/, assets/branding/).
#   2. Copy this file to  /roms/ports/Bravo.sh
#   3. Restart EmulationStation (Options -> Quit -> Restart Emulation System).
#   4. Start it from the "Ports" menu. Select+Start quits back to the menu.
#
# Or run install_bravo_r36s.sh install / upgrade from this folder (it installs
# the same layout, verifies SHA-256 and keeps saves/settings; see
# INSTALL_R36S.md). Bravo 0.1.1: F3 debug overlay (USB keyboard), L1+R1 takes
# a screenshot into bravo_data/screenshots/, bravo_data/input.json remaps keys.
#
# This script works with or without PortMaster installed: when PortMaster's
# control.txt is present it is used for controls/exit handling, otherwise the
# script falls back to plain environment setup.

XDG_DATA_HOME=${XDG_DATA_HOME:-$HOME/.local/share}

# --- locate PortMaster helpers (optional) -------------------------------------
controlfolder=""
if [ -d "/opt/system/Tools/PortMaster/" ]; then
  controlfolder="/opt/system/Tools/PortMaster"
elif [ -d "/opt/tools/PortMaster/" ]; then
  controlfolder="/opt/tools/PortMaster"
elif [ -d "$XDG_DATA_HOME/PortMaster/" ]; then
  controlfolder="$XDG_DATA_HOME/PortMaster"
elif [ -d "/roms/ports/PortMaster" ]; then
  controlfolder="/roms/ports/PortMaster"
fi

if [ -n "$controlfolder" ] && [ -f "$controlfolder/control.txt" ]; then
  # shellcheck disable=SC1090
  source "$controlfolder/control.txt"
  [ -f "${controlfolder}/mod_${CFW_NAME}.txt" ] && source "${controlfolder}/mod_${CFW_NAME}.txt"
  get_controls
fi

# --- game directory ----------------------------------------------------------
# Works both as /roms/ports/Bravo.sh (+ BRAVO folder) and as ports/BRAVO/Bravo.sh.
GAMEDIR="${directory:-/roms/ports}/BRAVO"
[ -d "$GAMEDIR" ] || GAMEDIR="$(cd "$(dirname "$0")" && pwd)"
cd "$GAMEDIR" || exit 1

# Log to a file so problems can be read over SSH afterwards.
> "$GAMEDIR/bravo-log.txt" && exec > >(tee "$GAMEDIR/bravo-log.txt") 2>&1

# --- environment -------------------------------------------------------------
# Bundled libraries (if any) win over system ones.
[ -d "$GAMEDIR/libs.${DEVICE_ARCH}" ] && export LD_LIBRARY_PATH="$GAMEDIR/libs.${DEVICE_ARCH}:$LD_LIBRARY_PATH"

# Keep saves/config inside the port folder (survives OS updates).
export XDG_CONFIG_HOME="$GAMEDIR/conf"
export XDG_DATA_HOME="$GAMEDIR/conf"
mkdir -p "$GAMEDIR/conf"

# Controller mapping: PortMaster normally provides $sdl_controllerconfig.
if [ -n "$sdl_controllerconfig" ]; then
  export SDL_GAMECONTROLLERCONFIG="$sdl_controllerconfig"
elif [ -f "$GAMEDIR/gamecontrollerdb.txt" ]; then
  export SDL_GAMECONTROLLERCONFIG="$(grep -v '^#' "$GAMEDIR/gamecontrollerdb.txt" | head -1)"
fi

# Video: KMS/DRM is what ArkOS and ROCKNIX expose at 640x480. The launcher
# picks the real screen size on its own, so no scaling flags are needed.
export SDL_VIDEODRIVER="${SDL_VIDEODRIVER:-kmsdrm}"

# Bravo looks for games in ./games next to the binary; create it on first run.
mkdir -p "$GAMEDIR/games" "$GAMEDIR/bravo_data/screenshots"
# Any .brv dropped next to the binary is picked up as well.
for f in "$GAMEDIR"/*.brv; do
  [ -e "$f" ] && [ ! -e "$GAMEDIR/games/$(basename "$f")" ] && cp -f "$f" "$GAMEDIR/games/"
done

chmod +x "$GAMEDIR/bravo" 2>/dev/null

# Import .brv packages copied anywhere onto the SD card (ports folder, roms,
# downloads, home) into the library; already-imported and broken files are
# skipped. The same scan is available in the launcher under I / pad X.
for d in "$GAMEDIR" /roms/ports /roms/roms /roms/downloads "$HOME"; do
  [ -d "$d" ] && ./bravo --import-scan "$d" 2>&1 | sed "s/^/bravo-import: /"
done

# --- run ---------------------------------------------------------------------
# Bravo reads the R36S pad directly and has a built-in exit combo (Select+Start
# held ~0.5 s), so gptokeyb is optional: only start it if a config ships with the
# port. pm_platform_helper is likewise optional.
if [ -f "$GAMEDIR/bravo.gptk" ] && command -v gptokeyb >/dev/null 2>&1; then
  $GPTOKEYB "bravo" -c "$GAMEDIR/bravo.gptk" &
fi
if command -v pm_platform_helper >/dev/null 2>&1; then
  pm_platform_helper "$GAMEDIR/bravo"
fi

./bravo
RET=$?

if command -v pm_finish >/dev/null 2>&1; then
  pm_finish
fi
exit $RET
