#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# WW r2, 2026-12-15. Device/firmware-independent configuration, data only.
# Native runtime uses actual SDL axis counts; do not guess axes in the shell.
ww_apply_controller_fix() {
  local line overrides=0
  case "${WW_CONTROLLER_PROFILE:-auto}" in
    rgds-banana)
      echo 'WW input: legacy rgds-banana profile migrated to generic auto.'
      WW_CONTROLLER_PROFILE=auto;;
    auto|system) ;;
    *) echo 'ERROR: controller profile must be auto or system' >&2; return 1;;
  esac
  export WW_CONTROLLER_PROFILE WW_RIGHTX WW_RIGHTY WW_CONTROLLER_GUID
  if [[ "${WW_CONTROLLER_PROFILE:-auto}" == system ]]; then
    echo 'WW input: system mapping selected; repairs and local overrides disabled.'
    return 0
  fi
  if [[ -f "$GAMEDIR/controllerdb.txt" ]]; then
    [[ -r "$GAMEDIR/controllerdb.txt" ]] || { echo 'ERROR: cannot read controllerdb.txt' >&2; return 1; }
    while IFS= read -r line || [[ -n "$line" ]]; do
      line=${line%$'\r'}
      case "$line" in ''|'#'*) continue;; esac
      if [[ ! "$line" =~ ^[[:xdigit:]]{32},[^,]+, || ${#line} -gt 4096 ]]; then
        echo 'ERROR: invalid controllerdb.txt entry; expected GUID,name,bindings.' >&2; return 1
      fi
      export SDL_GAMECONTROLLERCONFIG="${SDL_GAMECONTROLLERCONFIG:-}${SDL_GAMECONTROLLERCONFIG:+$'\n'}$line"
      overrides=$((overrides+1))
    done < "$GAMEDIR/controllerdb.txt"
  fi
  echo "WW input: ${WW_CONTROLLER_PROFILE:-auto}; ${overrides} local mapping(s); repair uses controller capabilities, not firmware/model names."
}
