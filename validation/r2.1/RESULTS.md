# Revision 2.1 validation record

Revision 0.2.1-r2.1; 2026-12-16; x86-64 Linux, GCC 14.2.0; SDL runtime 2.32.4.
No game data, physical controller, ARM64 execution or GPU context was used.

## Executed

| Check | Result | Evidence |
| --- | --- | --- |
| Negative regression with the original R2 production controller attachment source | Expected failure: (12000, -15000, 0, 0) instead of live right axes | r2-regression-expected-failure.log |
| Same regression with R2.1 production input sources | Pass; raw right axes reach GameCube substick conversion | r21-regression-pass.log |
| Complete mapping loaded before open, using R2 controller attachment source | Pass; temporary no-rebuild workaround mechanism | r2-workaround-test.log |
| Python suite | 52/52 passed; no skips | host-tests.log |
| Real SDL integration subset | 12 tests compile actual production setup/policy/Controllers/pad source; plus the original 10 SDL policy tests | tests/test_input_integration.py, tests/test_controllers.py |
| CMake host-tool build and CTest | 5/5 passed | host-tests.log |
| Pure controller policy | 27 checks passed | detailed-cpp-tests.log |
| Synthetic module/disc/cache/rotation tests | 924 assertions and 2,000 malformed-input probes passed | detailed-cpp-tests.log |
| Host C++ ASan/UBSan build and CTest | 5/5 passed | sanitizer-tests.log |
| Cumulative upstream patch replay | Exact byte-for-byte reconstruction; original upstream LICENSE files unchanged | patch-verification.json |

The negative test deliberately uses R2's original `vendor/starlet/src/host/controllers.cpp`
with the same mapping policy and startup fixture. It is not an entire R2 game build.
It must fail; a green result for it would mean this fixture did not reproduce the bug.

The new integration suite covers a generic CRC-free firmware entry plus a named
CRC-bearing device, specific-entry updates, actual SDL axis samples and GameCube
substick values, reconnects, repeated samples, valid swapped/inverted mappings,
partial mappings, ambiguous six-axis layouts, explicit overrides, single-stick
controllers, system opt-out and truthful failure reporting when user-priority
mappings prevent replacement. It calls the production input code rather than
recreating its controller-attachment logic in Python.

This host has the actual SDL2 runtime but no SDL development package. The isolated
input test therefore compiled against `tests/support/sdl2_abi/SDL.h`, a test-only
public C ABI declaration subset. No SDL behavior is mocked. It is not evidence
of compilation against the builder's complete official headers. A host with SDL
headers uses pkg-config instead. Named virtual-device fixtures require SDL 2.24+
and skip on Bullseye SDL 2.0.14; production changes use older APIs that exist there.
The game build never includes the test-only header.

Package/installer tests use mock executables and mocked audit/inventory output;
they do not establish that an installable ARM binary was built. Synthetic AArch64
translation tests emit code but do not execute it. The ASan/UBSan CTest run applies
to the C++ host targets; the separately compiled SDL integration bridge is not
sanitizer-instrumented in this record.

## Not verified

- Full ARM64 application/Docker/Podman build of R2.1.
- Complete SDL/GLES frontend compile or actual GPU/display/audio operation.
- Physical RG DS camera movement, other handhelds or firmware-specific behavior.
- WW gameplay, saves, transitions, long-session memory or performance changes.

The user's R2 log establishes successful boot/rendering and normal exit on that
handheld with a camera regression and 203.8 MiB reported whole-session peak RSS.
It does not establish any R2.1 hardware result. The next acceptance step is a full
R2.1 build and both-axis camera movement on the device, with the active mapping
printed after readback verification.

## Reproduce on an x86 Linux development host

```sh
bash tools/test-host.sh
SANITIZERS=ON bash tools/test-host.sh build/host-sanitizers
PYTHONPATH=tests python3 -m unittest test_input_integration -v
```

To demonstrate the negative test, extract the old R2 source separately and point
`WW_TEST_CONTROLLER_SOURCE` at its controller implementation:

```sh
WW_TEST_CONTROLLER_SOURCE=/absolute/path/to/r2/vendor/starlet/src/host/controllers.cpp \
  PYTHONPATH=tests python3 -m unittest \
  test_input_integration.ProductionInputTests.test_production_generic_crc_repair_and_gamecube_substick -v
```

Expected result: failure with both right axes still zero. With the R2.1 source
(no override), the identical test passes.
