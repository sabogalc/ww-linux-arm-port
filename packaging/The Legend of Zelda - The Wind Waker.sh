#!/usr/bin/env bash
# WW launcher r2.4.1; compatible with the r2.4 game executable. Select opens the menu.
# SPDX-License-Identifier: GPL-3.0-only
# Do not enable nounset/errexit across control.txt: firmware scripts may use unset vars.
scriptdir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
GAMEDIR=${WW_PORT_DIR:-"$scriptdir/ww-portmaster"}
if [[ ! -d "$GAMEDIR" ]]; then
  echo "Missing port directory: $GAMEDIR" >&2
  exit 1
fi
GAMEDIR=$(cd -- "$GAMEDIR" && pwd)
mkdir -p "$GAMEDIR/logs" || exit 1
runlog="$GAMEDIR/logs/run-$(date -u +%Y%m%dT%H%M%SZ)-$$.txt"
exec > >(tee "$runlog" "$GAMEDIR/log.txt") 2>&1
printf 'WW launcher r2.4.1: starting
Launcher file: %s
Port directory: %s
' "${BASH_SOURCE[0]}" "$GAMEDIR"
export XDG_DATA_HOME=${XDG_DATA_HOME:-"$HOME/.local/share"}
controlfolder=""
for candidate in "${WW_CONTROL_DIR:-}" /opt/system/Tools/PortMaster /opt/tools/PortMaster \
    "$XDG_DATA_HOME/PortMaster" "$scriptdir/PortMaster" /roms/ports/PortMaster; do
  if [[ -n "$candidate" && -f "$candidate/control.txt" ]]; then controlfolder=$candidate; break; fi
done
helper_pid=""
cleanup() {
  local status=$?
  trap - EXIT
  if [[ -n "$helper_pid" ]]; then kill "$helper_pid" 2>/dev/null || true; wait "$helper_pid" 2>/dev/null || true; fi
  if declare -F pm_finish >/dev/null; then pm_finish; fi
  exit "$status"
}
trap cleanup EXIT
fail() {
  echo "ERROR: $*"
  if declare -F pm_message >/dev/null; then pm_message "$* See ww-portmaster/log.txt"; sleep 4; fi
  exit 1
}
[[ -n "$controlfolder" ]] || fail "PortMaster control.txt not found. Install/update PortMaster, or set WW_CONTROL_DIR."
export controlfolder
# shellcheck disable=SC1090
printf 'Launcher stage: loading %s/control.txt
' "$controlfolder"
source "$controlfolder/control.txt" || fail "Could not load PortMaster controls."
if [[ -f "$controlfolder/mod_${CFW_NAME}.txt" ]]; then
  printf 'Launcher stage: loading %s/mod_%s.txt
' "$controlfolder" "$CFW_NAME"
  source "$controlfolder/mod_${CFW_NAME}.txt"
fi
if declare -F get_controls >/dev/null; then get_controls; fi
cd -- "$GAMEDIR" || exit 1
printf 'The Legend of Zelda: The Wind Waker - Linux ARM r2.4.1\nFirmware: %s %s\nDevice: %s / %s / %s\n' "${CFW_NAME:-unknown}" "${CFW_VERSION:-unknown}" "${DEVICE_NAME:-unknown}" "${DEVICE_CPU:-unknown}" "${DEVICE_ARCH:-unknown}"
uname -a
date '+Host local clock: %Y-%m-%d %H:%M:%S %Z (%z)'
getconf GNU_LIBC_VERSION 2>/dev/null || true
[[ ! -r /etc/os-release ]] || cat /etc/os-release
case $(uname -m) in aarch64|arm64) ;; *) fail "This build needs an AArch64 kernel and 64-bit Linux userland.";; esac
bits=$(getconf LONG_BIT 2>/dev/null)
[[ -z "$bits" || "$bits" == 64 ]] || fail "This firmware has 32-bit userland; this port needs 64-bit userland."

# Parse only known settings. This file is data, not executable shell code.
WW_MODE=game
WW_MENU=1
WW_MENU_HOTKEY=select
WW_RENDER_DIVISOR=1
WW_SECONDS=0
WW_VERBOSE=0
WW_SERIAL_GL=0
WW_WINDOWED=0
WW_CONTROLLER_PROFILE=auto
WW_FACE_BUTTONS=labels
WW_RIGHTX=auto
WW_RIGHTY=auto
WW_CONTROLLER_GUID=
WW_PROFILE=0
WW_PROFILE_FROM=0
[[ -r "$GAMEDIR/options.conf" ]] || fail "Missing options.conf"
while IFS='=' read -r key value || [[ -n "$key" ]]; do
  value=${value%$'\r'}
  case "$key" in
    ''|'#'*) continue;;
    WW_MENU) case "$value" in 0|1) WW_MENU=$value;; *) fail "Bad WW_MENU";; esac;;
    WW_MENU_HOTKEY) case "$value" in select|select-r3|guide-select|f1) WW_MENU_HOTKEY=$value;; *) fail "Bad WW_MENU_HOTKEY";; esac;;
    WW_MODE) case "$value" in game|diagnose|check-disc) WW_MODE=$value;; *) fail "Bad WW_MODE";; esac;;
    WW_FACE_BUTTONS) case "$value" in labels|gamecube) WW_FACE_BUTTONS=$value;; *) fail "Bad WW_FACE_BUTTONS (use labels or gamecube)";; esac;;
    WW_CONTROLLER_PROFILE) case "$value" in auto|system|rgds-banana) WW_CONTROLLER_PROFILE=$value;; *) fail "Bad WW_CONTROLLER_PROFILE";; esac;;
    WW_RIGHTX|WW_RIGHTY)
      [[ "$value" == auto || "$value" =~ ^a[0-9]{1,2}~?$ ]] || fail "Bad $key (use auto, aN, or aN~)"
      printf -v "$key" '%s' "$value";;
    WW_CONTROLLER_GUID)
      [[ -z "$value" || "$value" =~ ^[[:xdigit:]]{32}$ ]] || fail "Bad controller GUID"
      WW_CONTROLLER_GUID=$value;;
    WW_PROFILE) case "$value" in 0|1) WW_PROFILE=$value;; *) fail "Bad WW_PROFILE";; esac;;
    WW_RENDER_DIVISOR) case "$value" in 1|2) WW_RENDER_DIVISOR=$value;; *) fail "Bad render divisor";; esac;;
    WW_SECONDS|WW_PROFILE_FROM) [[ "$value" =~ ^[0-9]+$ ]] && [[ ${#value} -le 7 ]] || fail "Bad $key"; printf -v "$key" '%s' "$value";;
    WW_VERBOSE) case "$value" in 0|1|2) WW_VERBOSE=$value;; *) fail "Bad WW_VERBOSE";; esac;;
    WW_SERIAL_GL|WW_WINDOWED) case "$value" in 0|1) printf -v "$key" '%s' "$value";; *) fail "Bad $key";; esac;;
    SDL_VIDEODRIVER|SDL_AUDIODRIVER)
      [[ "$value" =~ ^[A-Za-z0-9_,.-]*$ ]] || fail "Invalid SDL driver name"
      [[ -z "$value" ]] || export "$key=$value";;
    *) fail "Unknown option: $key";;
  esac
done < "$GAMEDIR/options.conf"

# This release intentionally enables Select once on existing installations too.
# Keep every unrelated option, and allow WW_MENU=0 again after the migration.
# The marker and configuration are plain data, never sourced as shell code.
ww_enable_select_once() {
  local marker="$GAMEDIR/conf/menu-defaults-r2.4.1.applied"
  local temp backup marktemp
  [[ ! -L "$GAMEDIR/conf" && ! -L "$marker" && ! -L "$GAMEDIR/options.conf" ]] ||
    fail "Menu migration refuses symlinked conf/options; use real files in the port directory."
  [[ ! -e "$marker" ]] || return 0
  mkdir -p "$GAMEDIR/conf" || fail "Cannot create menu configuration directory."
  if [[ "$WW_MENU" != 1 || "$WW_MENU_HOTKEY" != select ]]; then
    temp=$(mktemp "$GAMEDIR/.options-r2.4.1.XXXXXX") || fail "Cannot prepare menu option update."
    if ! awk '
      /^WW_MENU=/ { print "WW_MENU=1"; menu=1; next }
      /^WW_MENU_HOTKEY=/ { print "WW_MENU_HOTKEY=select"; hotkey=1; next }
      { print }
      END { if (!menu) print "WW_MENU=1"; if (!hotkey) print "WW_MENU_HOTKEY=select" }
    ' "$GAMEDIR/options.conf" > "$temp"; then
      rm -f "$temp"; fail "Cannot update menu options."
    fi
    backup=$(mktemp "$GAMEDIR/options.conf.pre-r2.4.1.XXXXXX") || {
      rm -f "$temp"; fail "Cannot create options backup."
    }
    if ! cp "$GAMEDIR/options.conf" "$backup"; then
      rm -f "$temp" "$backup"; fail "Cannot back up options.conf; no settings changed."
    fi
    if ! mv -f "$temp" "$GAMEDIR/options.conf"; then
      rm -f "$temp"; fail "Cannot install updated options; backup is $backup"
    fi
    printf 'WW menu: enabled Select for this upgrade; previous options: %s\n' "$backup"
  fi
  marktemp=$(mktemp "$GAMEDIR/conf/.menu-defaults-r2.4.1.XXXXXX") || fail "Cannot prepare menu migration marker."
  if ! printf 'Menu enabled with Select once by launcher r2.4.1.\nLater options.conf changes are respected.\n' > "$marktemp" ||
     ! mv -f "$marktemp" "$marker"; then
    rm -f "$marktemp"; fail "Cannot record menu defaults migration."
  fi
  WW_MENU=1
  WW_MENU_HOTKEY=select
}
ww_enable_select_once
printf 'Launcher menu: WW_MENU=%s; WW_MENU_HOTKEY=%s\n' "$WW_MENU" "$WW_MENU_HOTKEY"

export WW_FACE_BUTTONS WW_MENU WW_MENU_HOTKEY
export SDL_GAMECONTROLLERCONFIG="${sdl_controllerconfig:-${SDL_GAMECONTROLLERCONFIG:-}}"
if [[ "$WW_PROFILE" == 1 && "$WW_SECONDS" == 0 ]]; then
  fail "WW_PROFILE needs WW_SECONDS>0; the sampler reports on timed exit, not the firmware kill chord."
fi
if [[ "$WW_PROFILE" == 1 ]] && ((10#$WW_PROFILE_FROM >= 10#$WW_SECONDS)); then
  fail "WW_PROFILE_FROM must be less than WW_SECONDS."
fi
export GCRT_RENDER_DIVISOR="$WW_RENDER_DIVISOR" GCRT_VERBOSE="$WW_VERBOSE"
unset GCRT_GL_INLINE GCRT_GX_INLINE
if [[ "$WW_SERIAL_GL" == 1 ]]; then export GCRT_GL_INLINE=1 GCRT_GX_INLINE=1; fi
# No generic SDL/GPU libraries are prepended: the firmware/PortMaster supplies its drivers.
binary="$GAMEDIR/ww-port.aarch64"
if [[ "$WW_MODE" == check-disc ]]; then binary="$GAMEDIR/ww-disc-check.aarch64"; fi
[[ -f "$binary" ]] || fail "Missing executable; build/package the source before installing."
# A downloaded/copied text file must never fall back to shell execution as a game.
# Packager audits AArch64/ABI; this lightweight device check rejects non-ELF files.
ww_magic=""
LC_ALL=C IFS= read -r -N 4 ww_magic < "$binary" || true
[[ "$ww_magic" == $'\177ELF' ]] ||
  fail "$binary is not an ELF executable (possibly text, an error page, or an incomplete copy). Recopy it from your built dist ZIP."
printf 'Launcher stage: executable header verified: %s\n' "$binary"
chmod +x "$binary" "$GAMEDIR/ww-disc-check.aarch64" 2>/dev/null || true
if declare -F pm_platform_helper >/dev/null; then pm_platform_helper "$binary"; fi
# Apply local controller corrections after any firmware helper changes the environment.
[[ -r "$GAMEDIR/controller-support.sh" ]] || fail "Missing controller-support.sh; install the complete r2 package."
# shellcheck disable=SC1091
source "$GAMEDIR/controller-support.sh" || fail "Cannot load controller support."
ww_apply_controller_fix || fail "Controller mapping configuration failed."
if command -v ldd >/dev/null; then ldd "$binary"; fi
if [[ "$WW_MODE" != check-disc ]]; then
  "$binary" --version || fail "The executable cannot load; check architecture, libc, SDL2, and GLES libraries."
fi
args=()
if [[ "$WW_MODE" == diagnose ]]; then
  args=(--diagnose)
  [[ "$WW_WINDOWED" == 0 ]] || args+=(--windowed)
else
  shopt -s nullglob nocaseglob
  discs=("$GAMEDIR"/gamefiles/*.iso "$GAMEDIR"/gamefiles/*.gcm "$GAMEDIR"/gamefiles/*.rvz)
  shopt -u nullglob nocaseglob
  [[ ${#discs[@]} == 1 ]] || fail "Place exactly one original GZLE01 rev 0 ISO/GCM/RVZ in ww-portmaster/gamefiles."
  echo "Disc: ${discs[0]}"
  if [[ "$WW_MODE" == check-disc ]]; then
    "$GAMEDIR/ww-disc-check.aarch64" "${discs[0]}"
    status=$?
    [[ "$status" == 0 ]] || fail "Disc/module check failed."
    exit 0
  fi
  mkdir -p saves cache || fail "Cannot create saves/cache directories."
  args=("${discs[0]}" "$GAMEDIR/saves" "$GAMEDIR/cache")
  [[ "$WW_PROFILE" == 0 ]] || args+=(--profile --profile-from "$WW_PROFILE_FROM")
  [[ "$WW_SECONDS" == 0 ]] || args+=(--seconds "$WW_SECONDS")
  [[ "$WW_WINDOWED" == 0 ]] || args+=(--windowed)
fi
while :; do
  if [[ -n "${GPTOKEYB:-}" ]]; then
    # Start a fresh helper after an explicit menu restart; the previous process ended.
    $GPTOKEYB "ww-port.aarch64" &
    helper_pid=$!
  fi
  printf 'Launcher stage: starting game executable (%s)\n' "$WW_MODE"
  "$binary" "${args[@]}"
  status=$?
  if [[ -n "$helper_pid" ]]; then
    kill "$helper_pid" 2>/dev/null || true
    wait "$helper_pid" 2>/dev/null || true
    helper_pid=""
  fi
  echo "Exit status: $status"
  if [[ "$status" == 75 && "$WW_MODE" == game && "$WW_MENU" == 1 ]]; then
    echo "WW menu: restarting application after clean memory-card flush."
    continue
  fi
  break
done
if [[ "$status" != 0 && "$status" != 143 ]]; then
  if declare -F pm_message >/dev/null; then pm_message "WW exited ($status). See ww-portmaster/log.txt"; sleep 4; fi
fi
exit "$status"
