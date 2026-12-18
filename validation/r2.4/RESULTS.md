# R2.4 validation - 2026-12-17

## Results actually obtained here

Host: x86-64 Debian 13; GCC 14 toolchain; real SDL2 2.32.4 runtime. The documented
ARM64 build continues to use Debian Bullseye/GCC 10, not this host's toolchain.

| Check | Result | Boundary |
| --- | --- | --- |
| Host CTest | 10/10 passed | Synthetic no-disc tests; AArch64 emitted, not executed |
| ASan + UBSan CTest | 10/10 passed | Host code/instrumented C++ tests, not the full game |
| Python unittest suite | 84/84 passed | Includes real SDL integration, three real software-GLES checks, and mocked launcher/package binaries |
| Original menu model/settings/audio | 46 checks passed | Production model used by UI; no guest running behind it |
| Starlet card tests | Passed | Includes the new complete/partial temporary write recovery cases; synthetic saves |
| Starlet transform tests | Passed | Actual 0.5.0 regression source, including valid texgen/post-matrix cases |
| Clock test | 37 checks passed | Production cpu.cpp with controlled clock inputs and real-clock checks |
| Existing archive/disc/cache test | 924 assertions + 2,000 malformed-input probes passed | Synthetic input, no Nintendo data |
| Actual menu shaders and pixels | Passed | Mesa llvmpipe OpenGL ES 3.2, 640x480 surfaceless EGL pbuffer |
| Menu draw-state restoration and disabled no-op | Passed | Actual GL state readback, no Starlet drawing concurrently |
| Launcher restart/quit policy | Passed | Status-75 restart, off-mode non-restart, normal quit, preserved options/saves; mocked game process |
| Shell syntax | Passed | All shipping tools/launcher/support shell scripts |
| Cumulative patches | Exact reconstruction | 11 modified/new Gekko files and 3 local Starlet files; original licenses unchanged |
| Preservation comparison | 11 files byte-identical to R2.3 | Controller repair, clock implementation, face-layout helper, cover metadata, Dockerfile |

The GLES checks compile the actual `src/ww_menu.cpp` / `src/ww_menu_gl.cpp` and
call them against the real host libEGL/libGL/Mesa runtime. This is NOT a recording
fake. The test-only header declares the small C ABI subset when development headers
are absent; it is never used by the game. The three tests inspect real shader
compilation, output pixels, GL errors, saved/restored state, and the disabled path.
The screenshots are isolated menu previews, not game screenshots or handheld tests.

`tests/test_menu_gl.py` skips explicitly on hosts without the required EGL/GL runtime;
it did not skip here. Python's embedded build/tests are not claimed to be ASan
instrumented merely because the same Python suite follows the sanitizer CTest run.
The suite was rerun after correcting the ARM script to build the three new CTest
targets before invoking CTest.

## Commands and evidence

```sh
bash tools/test-host.sh
SANITIZERS=ON bash tools/test-host.sh build/host-sanitizers
WW_MENU_SCREENSHOT_DIR="$PWD/validation/r2.4" \
  python3 -m unittest discover -s tests -p test_menu_gl.py -v
ctest --test-dir build/host-tests -V
```

- `host-tests.log`, `sanitizers.log`, `cpp-tests-verbose.log`: result logs.
- `menu-gl.log`, `menu-main.png`, `menu-settings.png`: actual software-GLES smoke.
- `launcher-tests.log`: focused launcher tests.
- `patch-verification.json`: changed vendor paths and successful reconstruction.
- `preserved-implementation.json`: exact preservation checks.
- `starlet-change-summary.json`: upstream old/new hashes and changed-path inventory.

## Not performed / limitations

- No complete ARM64 application link, Docker/Podman builder run or real WW execution.
- No RG DS/ROCKNIX/ArkOS/BananaOS physical controller/display/audio test of R2.4.
- The full SDL/GLES frontend integration is not compiled here; isolated input and
  menu components compile, but that is not a substitute for the user's ARM build.
- No new Starlet GPU-renderer playthrough, cold/warm game-cache benchmark, Picto Box
  test, or actual saved-game migration/roundtrip. The upstream release's 54/54 claim
  is not a claim that this environment ran those 54 tests.
- No measurement of WW speed gains. Much of the earlier slowdown was guest-thread
  work, which this renderer/library upgrade does not directly optimize.
- No true gameplay pause, universal Anbernic-button detection, or forced-power-cut
  test against real user saves. The menu remains off by default for this reason.

Do not distribute a binary as hardware-verified on the basis of these host results.
