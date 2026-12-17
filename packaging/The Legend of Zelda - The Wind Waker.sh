#!/usr/bin/env bash
# Experimental WW application. Uses PortMaster's per-firmware helpers, not NextOS.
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
source "$controlfolder/control.txt" || fail "Could not load PortMaster controls."
[[ ! -f "$controlfolder/mod_${CFW_NAME}.txt" ]] || source "$controlfolder/mod_${CFW_NAME}.txt"
if declare -F get_controls >/dev/null; then get_controls; fi
cd -- "$GAMEDIR" || exit 1
printf 'The Legend of Zelda: The Wind Waker - Linux ARM r2.3\nFirmware: %s %s\nDevice: %s / %s / %s\n' "${CFW_NAME:-unknown}" "${CFW_VERSION:-unknown}" "${DEVICE_NAME:-unknown}" "${DEVICE_CPU:-unknown}" "${DEVICE_ARCH:-unknown}"
uname -a
date '+Host local clock: %Y-%m-%d %H:%M:%S %Z (%z)'
getconf GNU_LIBC_VERSION 2>/dev/null || true
[[ ! -r /etc/os-release ]] || cat /etc/os-release
case $(uname -m) in aarch64|arm64) ;; *) fail "This build needs an AArch64 kernel and 64-bit Linux userland.";; esac
bits=$(getconf LONG_BIT 2>/dev/null)
[[ -z "$bits" || "$bits" == 64 ]] || fail "This firmware has 32-bit userland; this port needs 64-bit userland."

# Parse only known settings. This file is data, not executable shell code.
WW_MODE=game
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
export WW_FACE_BUTTONS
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
if [[ -n "${GPTOKEYB:-}" ]]; then
  # PortMaster may include command arguments in GPTOKEYB; intentional splitting, as in its template.
  $GPTOKEYB "ww-port.aarch64" &
  helper_pid=$!
fi
"$binary" "${args[@]}"
status=$?
echo "Exit status: $status"
if [[ "$status" != 0 && "$status" != 143 ]]; then
  if declare -F pm_message >/dev/null; then pm_message "WW exited ($status). See ww-portmaster/log.txt"; sleep 4; fi
fi
exit "$status"
