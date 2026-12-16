#!/bin/sh
# Bravo Virtual Console - R36S installer / updater (POSIX sh, busybox ash safe).
#
# Usage (on the R36S, over SSH or from a terminal):
#   sh install_bravo_r36s.sh install     fresh install into /roms/ports
#   sh install_bravo_r36s.sh upgrade     replace program files, keep saves/settings
#   sh install_bravo_r36s.sh verify      check installed files against SHA256SUMS
#   sh install_bravo_r36s.sh rollback    restore the previous version from backup
#   sh install_bravo_r36s.sh status      show what is installed
#   sh install_bravo_r36s.sh uninstall   remove program files, keep saves and own games
#
# Options:
#   --source DIR   release folder (default: the folder containing this script)
#   --root DIR     filesystem root to install into (default: /; for testing:
#                  --root /tmp/r36s_root installs to /tmp/r36s_root/roms/ports)
#   --ports DIR    override the ports folder (default: <root>/roms/ports)
#   -h, --help     this text
#
# What it manages (from the release folder):
#   bravo, Bravo.sh, games/*.brv (shipped games), assets/branding/*,
#   gamecontrollerdb.txt, INSTALL_R36S.md, README_R36S.md, launcher_preview.png
# as listed in SHA256SUMS. Everything else in /roms/ports/BRAVO (bravo_saves/,
# bravo_data/ with collections and settings, conf/, your own .brv files) is
# never deleted or overwritten by upgrade/uninstall/rollback.
#
# Install layout:
#   /roms/ports/Bravo.sh              launcher for EmulationStation / PortMaster
#   /roms/ports/BRAVO/bravo           ARM64 runtime
#   /roms/ports/BRAVO/games/*.brv     shipped games
#   /roms/ports/BRAVO/assets/...      logo
#   /roms/ports/BRAVO/.bravo-install/ manifest, backups, state
#
# Upgrade stages the new files inside /roms/ports/BRAVO/.bravo-install/staging,
# verifies SHA-256 again after the copy (catches a bad SD card), backs up the
# files it is about to replace, then moves them into place. Any failure restores
# the backup. The last three upgrades keep a backup for `rollback`.

set -u

PROG="install_bravo_r36s.sh"
ROOT="/"
SOURCE=""
PORTS=""
COMMAND=""

say()  { printf '%s\n' "$*"; }
warn() { printf '%s: %s\n' "$PROG" "$*" >&2; }
die()  { warn "$*"; exit 1; }

usage() {
  cat <<'USAGE_EOF'
Bravo Virtual Console - R36S installer / updater

  install_bravo_r36s.sh [options] <command>

Commands:
  install     fresh install into /roms/ports (refuses if already installed)
  upgrade     replace program files, keep saves, collections, settings, own .brv
  verify      check installed files against the installed SHA256SUMS
  rollback    restore the previous version from the last backup
  status      show what is installed (version, saves, own games, backups)
  uninstall   remove program files, keep saves, collections, settings, own .brv

Options:
  --source DIR   release folder (default: the folder containing this script)
  --root DIR     filesystem root to install into (default: /; for testing)
  --ports DIR    override the ports folder (default: <root>/roms/ports)
  -h, --help     this text

Layout after install:
  /roms/ports/Bravo.sh              launcher for EmulationStation / PortMaster
  /roms/ports/BRAVO/bravo           ARM64 runtime
  /roms/ports/BRAVO/games/*.brv     shipped games
  /roms/ports/BRAVO/assets/...      logo
  /roms/ports/BRAVO/.bravo-install/ manifest, backups, state

Every file is verified with SHA-256 before and after copying. Upgrade backs up
the files it replaces; the last three backups are kept for rollback. Saves
(bravo_saves/, conf/), collections/settings (bravo_data/) and your own .brv
files are never deleted or overwritten. Restart EmulationStation after install
or upgrade (Options -> Quit -> Restart Emulation System).
USAGE_EOF
}

# --- arguments ----------------------------------------------------------------
while [ $# -gt 0 ]; do
  case "$1" in
    --source)
      [ $# -ge 2 ] || die "--source wymaga katalogu"
      SOURCE="$2"; shift 2 ;;
    --source=*) SOURCE="${1#--source=}"; shift ;;
    --root)
      [ $# -ge 2 ] || die "--root wymaga katalogu"
      ROOT="$2"; shift 2 ;;
    --root=*) ROOT="${1#--root=}"; shift ;;
    --ports)
      [ $# -ge 2 ] || die "--ports wymaga katalogu"
      PORTS="$2"; shift 2 ;;
    --ports=*) PORTS="${1#--ports=}"; shift ;;
    -h|--help) usage; exit 0 ;;
    install|upgrade|verify|rollback|status|uninstall)
      [ -z "$COMMAND" ] || die "podaj tylko jedno polecenie (jest: $COMMAND i $1)"
      COMMAND="$1"; shift ;;
    *) warn "nieznana opcja: $1"; usage >&2; exit 2 ;;
  esac
done

[ -n "$COMMAND" ] || { usage >&2; exit 2; }

# Where this script lives = default release folder.
if [ -z "$SOURCE" ]; then
  SOURCE=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd) || die "nie moge ustalic katalogu skryptu"
fi
SOURCE=${SOURCE%/}
[ -n "$SOURCE" ] || SOURCE="/"

if [ -z "$PORTS" ]; then
  case "$ROOT" in
    /) PORTS="/roms/ports" ;;
    */) PORTS="${ROOT%/}/roms/ports" ;;
    *) PORTS="$ROOT/roms/ports" ;;
  esac
fi
PORTS=${PORTS%/}
[ -n "$PORTS" ] || die "nieprawidlowy katalog ports"

GAMEDIR="$PORTS/BRAVO"
SH_PATH="$PORTS/Bravo.sh"
STATE="$GAMEDIR/.bravo-install"
MANIFEST_SRC="$SOURCE/SHA256SUMS"
MANIFEST_INSTALLED="$STATE/SHA256SUMS"

# Release folder may be either the flat package (bravo, Bravo.sh, games/...) or
# the older two-level layout (BRAVO/bravo + Bravo.sh + SHA256SUMS).
if [ ! -f "$SOURCE/SHA256SUMS" ] && [ -f "$SOURCE/BRAVO/bravo" ] && [ -d "$SOURCE/BRAVO" ]; then
  if [ -f "$SOURCE/BRAVO/SHA256SUMS" ]; then
    SOURCE="$SOURCE/BRAVO"
    MANIFEST_SRC="$SOURCE/SHA256SUMS"
  fi
fi

# --- small helpers ------------------------------------------------------------
hash_file() {
  if command -v sha256sum >/dev/null 2>&1; then
    set -- $(sha256sum "$1") || return 1
    printf '%s\n' "$1"
  elif command -v shasum >/dev/null 2>&1; then
    set -- $(shasum -a 256 "$1") || return 1
    printf '%s\n' "$1"
  elif command -v openssl >/dev/null 2>&1; then
    _h=$(openssl dgst -sha256 "$1") || return 1
    printf '%s\n' "${_h##* }"
  else
    return 1
  fi
}

need_hash_tool() {
  if command -v sha256sum >/dev/null 2>&1 || command -v shasum >/dev/null 2>&1 ||
     command -v openssl >/dev/null 2>&1; then
    return 0
  fi
  die "brak sha256sum / shasum / openssl - nie moge sprawdzic sum SHA-256"
}

# safe relative path from SHA256SUMS (no absolute paths, no "..").
safe_rel() {
  case "$1" in
    ""|/*|*..*|*\\*) return 1 ;;
    *) return 0 ;;
  esac
}

# target path of a manifest entry inside the installation.
target_of() {
  _rel="$1"
  if [ "$_rel" = "Bravo.sh" ]; then
    printf '%s\n' "$SH_PATH"
  else
    printf '%s\n' "$GAMEDIR/$_rel"
  fi
}

release_version() {
  if [ -f "$SOURCE/VERSION" ]; then
    tr -d '\r\n' < "$SOURCE/VERSION"
  else
    printf '%s\n' "unknown"
  fi
}

installed_version() {
  if [ -f "$STATE/installed.txt" ]; then
    _v=$(sed -n 's/^version=//p' "$STATE/installed.txt" 2>/dev/null | head -n 1)
    [ -n "$_v" ] && { printf '%s\n' "$_v"; return; }
  fi
  printf '%s\n' "unknown"
}

# Validates a manifest file: format + safe paths. Prints problem count.
check_manifest_format() {
  _mf="$1"
  _bad=0
  _n=0
  while IFS= read -r _line || [ -n "$_line" ]; do
    case "$_line" in ''|'#'*) continue ;; esac
    _hash=${_line%% *}
    _rel=${_line#* }
    _rel=${_rel# }
    _rel=${_rel#\*}
    _rel=${_rel# }
    case "$_hash" in
      [0-9a-f][0-9a-f][0-9a-f][0-9a-f]*) ;;
      *) warn "zly wpis w manifestie: $_line"; _bad=$((_bad + 1)); continue ;;
    esac
    [ "${#_hash}" -eq 64 ] || { warn "zla dlugosc hasha w manifestie: $_rel"; _bad=$((_bad + 1)); continue; }
    if ! safe_rel "$_rel"; then
      warn "niebezpieczna sciezka w manifestie: $_rel"
      _bad=$((_bad + 1)); continue
    fi
    _n=$((_n + 1))
  done < "$_mf"
  [ "$_n" -gt 0 ] || { warn "manifest jest pusty: $_mf"; _bad=$((_bad + 1)); }
  printf '%s\n' "$_bad"
}

# Verifies every entry of a manifest against files under a base folder.
# For Bravo.sh the file lives next to $base in the release folder, so for the
# source check we pass the source folder itself (Bravo.sh is in it). Prints the
# number of failures.
verify_files() {
  _mf="$1"; _srcbase="$2"
  _bad=0
  _ok=0
  while IFS= read -r _line || [ -n "$_line" ]; do
    case "$_line" in ''|'#'*) continue ;; esac
    _hash=${_line%% *}
    _rel=${_line#* }
    _rel=${_rel# }
    _rel=${_rel#\*}
    _rel=${_rel# }
    safe_rel "$_rel" || { warn "pominieto niebezpieczna sciezke: $_rel"; _bad=$((_bad + 1)); continue; }
    _file="$_srcbase/$_rel"
    if [ ! -f "$_file" ]; then
      warn "brak pliku: $_file"
      _bad=$((_bad + 1)); continue
    fi
    _got=$(hash_file "$_file") || { warn "nie moge policzyc SHA-256: $_file"; _bad=$((_bad + 1)); continue; }
    if [ "$_got" = "$_hash" ]; then
      _ok=$((_ok + 1))
    else
      warn "zla suma SHA-256: $_file"
      warn "  oczekiwano: $_hash"
      warn "  jest:       $_got"
      _bad=$((_bad + 1))
    fi
  done < "$_mf"
  printf '%s %s\n' "$_ok" "$_bad"
}

verify_installed_manifest() {
  _bad=0
  _ok=0
  _mf="$1"
  while IFS= read -r _line || [ -n "$_line" ]; do
    case "$_line" in ''|'#'*) continue ;; esac
    _hash=${_line%% *}
    _rel=${_line#* }
    _rel=${_rel# }
    _rel=${_rel#\*}
    _rel=${_rel# }
    safe_rel "$_rel" || { warn "pominieto niebezpieczna sciezke: $_rel"; _bad=$((_bad + 1)); continue; }
    _target=$(target_of "$_rel")
    if [ ! -f "$_target" ]; then
      say "BRAK      $_rel"
      _bad=$((_bad + 1)); continue
    fi
    _got=$(hash_file "$_target") || { say "BLAD      $_rel"; _bad=$((_bad + 1)); continue; }
    if [ "$_got" = "$_hash" ]; then
      say "OK        $_rel"
      _ok=$((_ok + 1))
    else
      say "NIEZGODNY $_rel"
      _bad=$((_bad + 1))
    fi
  done < "$_mf"
  say "Sprawdzone: $_ok ok, $_bad bledow"
  [ "$_bad" -eq 0 ]
}

# Copies this release's files into the staging folder and verifies the copies.
stage_release() {
  rm -rf "$STATE/staging"
  mkdir -p "$STATE/staging" || die "nie moge utworzyc katalogu roboczego: $STATE/staging"
  _stage="$STATE/staging"
  while IFS= read -r _line || [ -n "$_line" ]; do
    case "$_line" in ''|'#'*) continue ;; esac
    _hash=${_line%% *}
    _rel=${_line#* }
    _rel=${_rel# }
    _rel=${_rel#\*}
    _rel=${_rel# }
    if [ "$_rel" = "Bravo.sh" ]; then
      _from="$SOURCE/Bravo.sh"
      _to="$_stage/Bravo.sh"
    else
      _from="$SOURCE/$_rel"
      _to="$_stage/$_rel"
    fi
    [ -f "$_from" ] || die "brak pliku w paczce: $_from"
    mkdir -p "$(dirname "$_to")" || die "nie moge utworzyc katalogu: $(dirname "$_to")"
    cp "$_from" "$_to" || die "blad kopiowania: $_from"
    _got=$(hash_file "$_to") || die "nie moge sprawdzic kopii: $_to"
    if [ "$_got" != "$_hash" ]; then
      rm -rf "$STATE/staging"
      die "kopia nie zgadza sie z SHA-256 (uszkodzona karta?): $_rel"
    fi
  done < "$MANIFEST_SRC"
  say "Skopiowano i sprawdzono SHA-256: $(manifest_count "$MANIFEST_SRC") plikow"
}

manifest_count() {
  _c=0
  while IFS= read -r _line || [ -n "$_line" ]; do
    case "$_line" in ''|'#'*) continue ;; esac
    _c=$((_c + 1))
  done < "$1"
  printf '%s\n' "$_c"
}

# Backs up every managed file the release is about to touch. Returns backup dir
# on stdout.
make_backup() {
  _ts=$(date +%Y%m%d-%H%M%S 2>/dev/null || printf '%s' "backup-$$")
  _bk="$STATE/backups/$_ts"
  _suffix=1
  while [ -d "$_bk" ]; do
    _bk="$STATE/backups/$_ts-$_suffix"
    _suffix=$((_suffix + 1))
  done
  mkdir -p "$_bk/files" || die "nie moge utworzyc kopii zapasowej: $_bk"
  : > "$_bk/present.txt"
  : > "$_bk/absent.txt"
  while IFS= read -r _line || [ -n "$_line" ]; do
    case "$_line" in ''|'#'*) continue ;; esac
    _rel=${_line#* }
    _rel=${_rel# }
    _rel=${_rel#\*}
    _rel=${_rel# }
    _target=$(target_of "$_rel")
    if [ -f "$_target" ]; then
      mkdir -p "$_bk/files/$(dirname "$_rel")"
      if [ "$_rel" = "Bravo.sh" ]; then
        cp -p "$_target" "$_bk/files/Bravo.sh" || die "blad kopii zapasowej: $_target"
      else
        cp -p "$_target" "$_bk/files/$_rel" || die "blad kopii zapasowej: $_target"
      fi
      printf '%s\n' "$_rel" >> "$_bk/present.txt"
    else
      printf '%s\n' "$_rel" >> "$_bk/absent.txt"
    fi
  done < "$MANIFEST_SRC"
  [ -f "$MANIFEST_INSTALLED" ] && cp "$MANIFEST_INSTALLED" "$_bk/SHA256SUMS.prev"
  [ -f "$STATE/installed.txt" ] && cp "$STATE/installed.txt" "$_bk/installed.txt.prev"
  printf '%s\n' "$(basename "$_bk")" > "$STATE/last_backup"
  printf '%s\n' "$_bk"
}

prune_backups() {
  _n=0
  for _d in $(ls -1 "$STATE/backups" 2>/dev/null | sort -r); do
    _n=$((_n + 1))
    if [ "$_n" -gt 3 ]; then
      rm -rf "$STATE/backups/$_d"
    fi
  done
}

# Moves staged files into the installation and writes the new manifest/state.
apply_stage() {
  _stage="$STATE/staging"
  _version="$1"
  while IFS= read -r _line || [ -n "$_line" ]; do
    case "$_line" in ''|'#'*) continue ;; esac
    _rel=${_line#* }
    _rel=${_rel# }
    _rel=${_rel#\*}
    _rel=${_rel# }
    if [ "$_rel" = "Bravo.sh" ]; then
      cp "$_stage/Bravo.sh" "$SH_PATH.new" || return 1
      chmod 755 "$SH_PATH.new" || return 1
      mv -f "$SH_PATH.new" "$SH_PATH" || return 1
    else
      _target="$GAMEDIR/$_rel"
      mkdir -p "$(dirname "$_target")" || return 1
      mv -f "$_stage/$_rel" "$_target" || return 1
    fi
  done < "$MANIFEST_SRC"
  cp "$MANIFEST_SRC" "$MANIFEST_INSTALLED" || return 1
  {
    printf 'version=%s\n' "$_version"
    printf 'installed=%s\n' "$(date '+%Y-%m-%d %H:%M:%S' 2>/dev/null || date)"
    printf 'files=%s\n' "$(manifest_count "$MANIFEST_SRC")"
  } > "$STATE/installed.txt" || return 1
  rm -rf "$_stage"
  return 0
}

# Restores one backup directory (managed files only). Never touches saves,
# collections, settings or user .brv files.
restore_backup() {
  _bk="$1"
  [ -d "$_bk" ] || die "brak kopii zapasowej: $_bk"
  [ -f "$_bk/present.txt" ] || die "nieprawidlowa kopia zapasowa (brak present.txt): $_bk"
  while IFS= read -r _rel || [ -n "$_rel" ]; do
    [ -n "$_rel" ] || continue
    safe_rel "$_rel" || continue
    _target=$(target_of "$_rel")
    mkdir -p "$(dirname "$_target")" || die "nie moge utworzyc katalogu: $(dirname "$_target")"
    cp "$_bk/files/$_rel" "$_target" || die "blad przywracania: $_target"
    case "$_rel" in Bravo.sh|bravo) chmod 755 "$_target" ;; esac
  done < "$_bk/present.txt"
  # Files that did not exist before the upgrade are removed again.
  if [ -f "$_bk/absent.txt" ]; then
    while IFS= read -r _rel || [ -n "$_rel" ]; do
      [ -n "$_rel" ] || continue
      safe_rel "$_rel" || continue
      _target=$(target_of "$_rel")
      rm -f "$_target"
    done < "$_bk/absent.txt"
  fi
  if [ -f "$_bk/SHA256SUMS.prev" ]; then
    cp "$_bk/SHA256SUMS.prev" "$MANIFEST_INSTALLED" || die "nie moge przywrocic manifestu"
  else
    rm -f "$MANIFEST_INSTALLED"
  fi
  if [ -f "$_bk/installed.txt.prev" ]; then
    cp "$_bk/installed.txt.prev" "$STATE/installed.txt" || true
  else
    rm -f "$STATE/installed.txt"
  fi
}

require_source() {
  need_hash_tool
  [ -f "$MANIFEST_SRC" ] || die "brak manifestu SHA256SUMS w paczce: $MANIFEST_SRC"
  [ -f "$SOURCE/bravo" ] || die "brak binarki bravo w paczce: $SOURCE/bravo"
  [ -f "$SOURCE/Bravo.sh" ] || die "brak Bravo.sh w paczce: $SOURCE/Bravo.sh"
  _mf_bad=$(check_manifest_format "$MANIFEST_SRC")
  [ "$_mf_bad" -eq 0 ] || die "manifest SHA256SUMS ma bledy ($_mf_bad) - przerwij"
  _res=$(verify_files "$MANIFEST_SRC" "$SOURCE")
  _ok=${_res%% *}; _bad=${_res##* }
  [ "$_bad" -eq 0 ] || die "pliki w paczce nie zgadzaja sie z SHA256SUMS ($_bad bledow) - nie instaluje"
  say "Paczka Bravo $(release_version): SHA-256 OK ($_ok plikow)"
}

# --- commands -----------------------------------------------------------------
cmd_install() {
  require_source
  if [ -f "$GAMEDIR/bravo" ] || [ -f "$SH_PATH" ]; then
    die "Bravo jest juz zainstalowany w $GAMEDIR - uzyj: $PROG upgrade"
  fi
  if [ ! -d "$PORTS" ]; then
    mkdir -p "$PORTS" || die "nie moge utworzyc katalogu: $PORTS"
  fi
  [ -w "$PORTS" ] || die "katalog $PORTS nie jest zapisywalny (uruchom jako root / sprawdz karte)"
  mkdir -p "$GAMEDIR" || die "nie moge utworzyc katalogu: $GAMEDIR"
  mkdir -p "$STATE/backups" || die "nie moge utworzyc katalogu: $STATE"
  stage_release
  if ! apply_stage "$(release_version)"; then
    rm -rf "$STATE/staging"
    die "instalacja nie powiodla sie - pliki programu nie zostaly zmienione"
  fi
  say "Zainstalowano Bravo $(installed_version) w $GAMEDIR"
  say "  launcher: $SH_PATH"
  say "  zapisy/ustawienia beda w: $GAMEDIR/bravo_saves, $GAMEDIR/bravo_data"
  say "Zrestartuj EmulationStation (Options -> Quit -> Restart Emulation System) i uruchom Ports -> Bravo."
}

cmd_upgrade() {
  require_source
  [ -d "$GAMEDIR" ] || die "brak instalacji w $GAMEDIR - najpierw uruchom: $PROG install"
  [ -w "$GAMEDIR" ] || die "katalog $GAMEDIR nie jest zapisywalny"
  [ -w "$PORTS" ] || die "katalog $PORTS nie jest zapisywalny"
  mkdir -p "$STATE/backups" || die "nie moge utworzyc katalogu: $STATE"
  _before=$(installed_version)
  # Stage + verify first: nothing live is touched until the new copy is proven.
  stage_release
  _bk=$(make_backup) || die "nie moge wykonac kopii zapasowej - przerywam"
  say "Kopia zapasowa: $_bk"
  if ! apply_stage "$(release_version)"; then
    warn "aktualizacja nie powiodla sie - przywracam kope zapasowa"
    restore_backup "$_bk"
    rm -rf "$STATE/staging"
    die "przywrocono poprzednia wersje ($_before)"
  fi
  prune_backups
  say "Zaktualizowano Bravo: $_before -> $(installed_version)"
  say "Zachowano zapisy, kolekcje, ustawienia i wlasne pliki .brv."
  say "Zrestartuj EmulationStation i uruchom Ports -> Bravo."
}

cmd_verify() {
  need_hash_tool
  [ -d "$GAMEDIR" ] || die "brak instalacji w $GAMEDIR"
  if [ ! -f "$MANIFEST_INSTALLED" ]; then
    die "brak manifestu instalacji ($MANIFEST_INSTALLED) - zainstaluj przez: $PROG install"
  fi
  say "Bravo $(installed_version) w $GAMEDIR"
  if verify_installed_manifest "$MANIFEST_INSTALLED"; then
    say "Weryfikacja OK"
    return 0
  fi
  say "Weryfikacja NIEUDANA - pliki roznia sie od manifestu. Uzyj: $PROG upgrade (przywroci pliki programu)."
  exit 1
}

cmd_rollback() {
  need_hash_tool
  [ -d "$STATE/backups" ] || die "brak kopii zapasowych w $STATE/backups"
  _name=""
  [ -f "$STATE/last_backup" ] && _name=$(tr -d '\r\n' < "$STATE/last_backup")
  if [ -z "$_name" ] || [ ! -d "$STATE/backups/$_name" ]; then
    # Fall back to the newest backup folder that is still present.
    _name=$(ls -1 "$STATE/backups" 2>/dev/null | sort -r | head -n 1)
  fi
  [ -n "$_name" ] && [ -d "$STATE/backups/$_name" ] || die "nie ma kopii zapasowej do przywrocenia"
  _bk="$STATE/backups/$_name"
  _before=$(installed_version)
  restore_backup "$_bk"
  say "Przywrocono kopie zapasowa: $_name"
  say "Bravo: $_before -> $(installed_version)"
  say "Zapisy, kolekcje, ustawienia i wlasne pliki .brv pozostaly nietkniete."
}

cmd_status() {
  say "Bravo R36S - status"
  say "  katalog portu: $GAMEDIR"
  if [ -f "$GAMEDIR/bravo" ]; then
    say "  binarka:       jest ($GAMEDIR/bravo)"
  else
    say "  binarka:       BRAK"
  fi
  if [ -f "$SH_PATH" ]; then
    say "  launcher:      jest ($SH_PATH)"
  else
    say "  launcher:      BRAK ($SH_PATH)"
  fi
  if [ -f "$MANIFEST_INSTALLED" ]; then
    say "  wersja:        $(installed_version)"
    say "  pliki w manifescie: $(manifest_count "$MANIFEST_INSTALLED")"
    _inst=$(sed -n 's/^installed=//p' "$STATE/installed.txt" 2>/dev/null | head -n 1)
    [ -n "$_inst" ] && say "  zainstalowano: $_inst"
  else
    say "  wersja:        nie zainstalowano przez ten instalator"
  fi
  if [ -d "$GAMEDIR/bravo_saves" ]; then
    _saves=$(ls -1 "$GAMEDIR/bravo_saves" 2>/dev/null | wc -l | tr -d ' ')
    say "  zapisy:        jest (bravo_saves, $_saves slotow)"
  elif [ -d "$GAMEDIR/conf" ]; then
    say "  zapisy:        conf/ istnieje"
  else
    say "  zapisy:        brak (gra jeszcze nie zapisywala)"
  fi
  if [ -f "$GAMEDIR/bravo_data/launcher_state.json" ]; then
    say "  ustawienia:    bravo_data/launcher_state.json jest (jezyk, kolekcje, ostatnio grane)"
  else
    say "  ustawienia:    bravo_data/launcher_state.json jeszcze nie powstal"
  fi
  _user_games=0
  _shipped_games=0
  if [ -d "$GAMEDIR/games" ]; then
    for _f in "$GAMEDIR/games"/*.brv; do
      [ -e "$_f" ] || continue
      _b=$(basename "$_f")
      if [ -f "$MANIFEST_INSTALLED" ] && grep -q " games/$_b\$" "$MANIFEST_INSTALLED" 2>/dev/null; then
        _shipped_games=$((_shipped_games + 1))
      else
        _user_games=$((_user_games + 1))
      fi
    done
  fi
  say "  gry z paczki:  $_shipped_games"
  say "  wlasne .brv:   $_user_games"
  if [ -d "$STATE/backups" ]; then
    _bk=$(ls -1 "$STATE/backups" 2>/dev/null | wc -l | tr -d ' ')
    say "  kopie zapasowe: $_bk"
    if [ -f "$STATE/last_backup" ]; then
      say "  ostatnia kopia: $(tr -d '\r\n' < "$STATE/last_backup")"
    fi
  fi
}

cmd_uninstall() {
  [ -d "$GAMEDIR" ] || die "brak instalacji w $GAMEDIR"
  if [ ! -f "$MANIFEST_INSTALLED" ]; then
    die "brak manifestu instalacji - nie wiem, ktore pliki usunac (usun recznie bravo i Bravo.sh)"
  fi
  _removed=0
  while IFS= read -r _line || [ -n "$_line" ]; do
    case "$_line" in ''|'#'*) continue ;; esac
    _rel=${_line#* }
    _rel=${_rel# }
    _rel=${_rel#\*}
    _rel=${_rel# }
    safe_rel "$_rel" || continue
    _target=$(target_of "$_rel")
    if [ -f "$_target" ]; then
      rm -f "$_target" && _removed=$((_removed + 1))
    fi
  done < "$MANIFEST_INSTALLED"
  # Remove only our state folder and empty directories; saves/settings/user
  # games stay where they are.
  rm -rf "$STATE"
  [ -d "$GAMEDIR/games" ] && rmdir "$GAMEDIR/games" 2>/dev/null || true
  [ -d "$GAMEDIR/assets/branding" ] && rmdir "$GAMEDIR/assets/branding" 2>/dev/null || true
  [ -d "$GAMEDIR/assets" ] && rmdir "$GAMEDIR/assets" 2>/dev/null || true
  [ -d "$GAMEDIR" ] && rmdir "$GAMEDIR" 2>/dev/null || true
  say "Odinstalowano Bravo (usuniete pliki programu: $_removed)"
  if [ -d "$GAMEDIR" ]; then
    say "Zachowano w $GAMEDIR: zapisy, kolekcje, ustawienia i wlasne pliki .brv."
  else
    say "Katalog $GAMEDIR byl pusty i zostal usuniety."
  fi
}

case "$COMMAND" in
  install)   cmd_install ;;
  upgrade)   cmd_upgrade ;;
  verify)    cmd_verify ;;
  rollback)  cmd_rollback ;;
  status)    cmd_status ;;
  uninstall) cmd_uninstall ;;
esac
