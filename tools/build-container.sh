#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-only
# Match the tested x86 Linux/Podman workflow; Docker is also supported.
set -euo pipefail
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
engine=${CONTAINER_ENGINE:-}
if [[ -z "$engine" ]]; then
  if command -v podman >/dev/null; then engine=podman; else engine=docker; fi
fi
case "$engine" in podman|docker) ;; *) echo 'CONTAINER_ENGINE must be podman or docker' >&2; exit 2;; esac
command -v "$engine" >/dev/null || { echo "Missing $engine" >&2; exit 2; }
image=${IMAGE:-localhost/ww-portmaster:r2.4.1}
case "${JOBS:-2}" in ''|*[!0-9]*|0) echo 'JOBS must be positive' >&2;exit 2;; esac
build_args=()
if [[ "${1:-}" == --no-cache ]]; then build_args+=(--no-cache);shift;fi
if [[ $# != 0 ]]; then echo 'Usage: tools/build-container.sh [--no-cache]' >&2;exit 2;fi
volume="$root:/src"
# Opt in for SELinux systems; never disable host labeling globally.
[[ "${SELINUX_LABEL:-0}" == 0 ]] || volume+=:Z
"$engine" build "${build_args[@]}" --platform linux/arm64 -t "$image" -f "$root/docker/Dockerfile" "$root"
if [[ "$engine" == podman ]]; then
  "$engine" run --rm --pull=never --platform linux/arm64 -e "JOBS=${JOBS:-2}" -v "$volume" "$image"
else
  "$engine" run --rm --pull=never --platform linux/arm64 --user "$(id -u):$(id -g)" -e "JOBS=${JOBS:-2}" -v "$volume" "$image"
fi
