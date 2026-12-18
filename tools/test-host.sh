#!/usr/bin/env bash
# No game, graphics context, ARM machine, or SDL development package required.
set -euo pipefail
root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
cd "$root"
build=${1:-build/host-tests}
cmake -S . -B "$build" -G Ninja -DWW_HOST_TOOLS_ONLY=ON -DWW_SANITIZERS="${SANITIZERS:-OFF}" -DCMAKE_BUILD_TYPE=Debug
cmake --build "$build" --target ww-menu-tests ww-starlet-card-tests ww-starlet-transform-tests ww-face-button-tests ww-clock-tests ww-controller-tests ww-module-tests ww-upstream-discovery-tests ww-disc-check ww-gcbe ww-ppc-gen -j "${JOBS:-2}"
ctest --test-dir "$build" --output-on-failure
python3 -m unittest discover -s tests -p 'test_*.py' -v
