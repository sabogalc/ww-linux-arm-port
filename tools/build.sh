#!/usr/bin/env bash
# Run inside the ARM64 builder (or on a native ARM64 Linux development machine).
set -euo pipefail
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
cd "$root"
build=${1:-build/arm64}
if [[ $(uname -m) != aarch64 && $(uname -m) != arm64 ]]; then
  echo "Game builds require an ARM64 environment. See BUILD.md for the Podman or Docker commands." >&2
  echo "For x86 host tests use: bash tools/test-host.sh" >&2
  exit 2
fi
cmake -S . -B "$build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DWW_STATIC_CXX=ON -DWW_HOST_TOOLS_ONLY=OFF
cmake --build "$build" --target ww-menu-tests ww-starlet-card-tests ww-starlet-transform-tests ww-face-button-tests ww-clock-tests ww-controller-tests ww-port ww-disc-check ww-module-tests ww-upstream-discovery-tests ww-ppc-gen gcbe gc-headless-gcbe -j "${JOBS:-2}"
ctest --test-dir "$build" --output-on-failure
python3 tools/package.py "$build" dist
