# R2.2 validation record

Date: 2026-12-16. Environment: x86-64 Linux, not an ARM handheld. No user disc,
translated game executable, save data or artwork is included in the tests/archive.

## Results actually obtained

| Check | Result | Evidence |
|---|---|---|
| Production CPU timebase and epoch conversion | 37 checks passed | clock-tests.log; tests/clock_tests.cpp |
| Same new regression linked to original R2.1 cpu.cpp | Fails at the expected unseeded-calendar assertion | regression-before.log |
| Complete host CTest suite | 6/6 passed | test-host-final.log |
| AddressSanitizer + UndefinedBehaviorSanitizer CTest suite | 6/6 passed | tests-sanitize.log |
| Python suite | 60/60 passed | test-host-final.log |
| New artwork/installer tests, part of Python total | 8/8 passed | tests/test_artwork.py |
| EXI compilation check | C++17 -Wall -Wextra syntax check passed | exi-syntax.log (empty on success) |
| Bash script syntax | Passed; launcher requires Bash, not Dash | shell-syntax.log |
| Vendor patch reconstruction | Both trees reconstruct exactly | patch-verification.json |
| Original upstream license files | Byte-identical | patch-verification.json |
| R2.1 camera source preservation | All six selected production input files unchanged | input-preservation.json |

The 37 clock assertions are within one of the six CTest cases, not 37 extra CTest
executables. They use actual `runtime/src/cpu.cpp`, including cpu_init, timebase,
gc_mftb and gc_mfspr. Linker section removal avoids unrelated runtime dependencies;
a controlled clock_gettime wrapper tests fixed dates/monotonic movement and a final
case uses the actual host clock. Checks cover local offsets, daylight saving,
leap day, post-2038, range/overflow/error cases, virtual-time and Wii preservation,
and no guest timer jump when host wall time changes mid-session.

The real-SDL input regressions from R2.1 still pass using the installed SDL 2.32.4
runtime, virtual controllers, and the existing test-only public-ABI declarations
when official SDL development headers are absent. They are not physical RG DS tests.
The artwork tests use temporary metadata, mock package executables, and marker
bytes for art-file preservation. They do not decode a PNG or run BananaUI. The
BananaOS v0.7.0 library implementation was inspected separately to confirm its
ports-relative paths and global-gamelist precedence.

## Not performed here

- A complete AArch64 application/frontend build or execution of the Podman image.
- Real WW boot, in-game save timestamp display, saving/reloading an actual card.
- BananaOS/ROCKNIX/ArkOS frontend execution or rendering of the user's cover.png.
- A hardware timing/performance benchmark or a whole-game regression playthrough.

No such result is inferred from the host tests. The user confirmed R2.1 camera
operation; that is prior hardware evidence, not an R2.2 hardware test. The
controller implementation is retained; only calendar initialization, shared RTC
conversion, metadata/install rules, logs, versioning/docs and tests change here.

## Reproduce

```sh
JOBS=2 bash tools/test-host.sh
SANITIZERS=ON JOBS=2 bash tools/test-host.sh build/host-sanitizers
```

The successful recorded sanitizer run was configured with WW_STATIC_CXX=OFF to
make instrumentation explicit. The recorded commands were:

```sh
cmake -S . -B build/host-sanitize -G Ninja \
  -DWW_HOST_TOOLS_ONLY=ON -DWW_SANITIZERS=ON -DWW_STATIC_CXX=OFF \
  -DCMAKE_BUILD_TYPE=Debug
cmake --build build/host-sanitize --target ww-clock-tests ww-controller-tests \
  ww-module-tests ww-upstream-discovery-tests ww-disc-check ww-gcbe ww-ppc-gen -j2
ctest --test-dir build/host-sanitize --output-on-failure
```

Test expectations for the handheld are in docs/R2_2_CLOCK_AND_COVER.md.
