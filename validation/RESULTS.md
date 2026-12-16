# Revision 1 validation - 2026-12-15

## Scope

This is a source-only experimental application, not a tested playable WW port.
Tests ran on x86-64 Linux with GCC 14.2, CMake/Ninja, Python 3.13 and the installed
static libzstd. There was no ARM64 development toolchain/sysroot, Docker engine,
physical handheld, SDL/GLES development stack or user game disc available for a
complete game build/run. Network access in the build container was unavailable.

## Results actually obtained

| Check | Result | What it establishes |
|---|---|---|
| Host CMake configuration and named tool/test targets | PASS | The new scanner, common disc code, tests and portable translator compile/link on this host |
| Normal CTest run | 4/4 PASS | Archive/disc/cache tests, upstream discovery test, synthetic PPC generation and AArch64 emission |
| Archive/disc/cache/rotate unit suite | 924 assertions PASS | Includes 256 rotate input/count combinations and synthetic disc integration |
| Deterministic malformed-input probes | 2,000 completed | Bounded parser exercised on generated malformed buffers; not an exhaustive fuzzing claim |
| AddressSanitizer + UndefinedBehaviorSanitizer CTest | 4/4 PASS | Same synthetic cases, with no reported sanitizer finding in this run |
| Portable translator synthetic fixture | 21 functions / 121 instructions, invalid 0 | AArch64 output was EMITTED, not executed |
| Python ELF-header/launcher tests | 8/8 PASS | Mocked frontend/firmware: missing/multiple discs, spaces/uppercase extensions, diagnostic mode, config handling, exit status |
| Bash syntax | PASS | Launcher and tools shell scripts parse with bash -n |
| src/main.cpp C++17 syntax-only check | PASS | Uses real supplied interface headers and a temporary build-version header; not a linked frontend |
| Gekko AArch64 fiber assembly | Assembled successfully with clang --target=aarch64-linux-gnu | One assembly object only; no ARM runtime link/execution |
| Upstream patch verification | PASS | git apply --check, apply to pristine copies, compare changed file bytes |

`tests-host.log`, `tests-sanitize.log`, `tests-python.log` and
`patch-verification.json` retain the results. Log paths are normalized for distribution.
The synthetic PPC fixtures contain no game instructions copied from a disc.

The GCC checks exposed a missing <cstdint> include in backend/loader.cpp and a
Clang-only rotate builtin in runtime/include/gcrt/recomp.h. Both were replaced/fixed;
the rotation now has explicit coverage including zero and counts greater than 31.

## NOT established

- The Docker image/ARM64 build recipe was not executed. Build or link failures may remain.
- Neither a final ARM64 ww-port executable nor an installable binary ZIP was produced here.
- The SDL/GLES frontend, new graphics probe and full runtime were not compiled/linked here.
- No actual Wind Waker disc was parsed or translated, and no emitted game code ran.
- No title-screen, Outset, audio, input, transitions, Picto Box, save round-trip or FPS result.
- No ROCKNIX, ArkOS, BananaOS or other physical device/firmware compatibility result.
- The real-ELF packager was not exercised end to end with a final ARM64 application.
  Its ELF-header/version helpers and launcher paths have the tests stated above.
- No public PortMaster catalog submission or GPL/source-distribution legal review.

Passing host tests does not imply any of the unverified items above. The first real
build/device log should drive the next revision, rather than bypassing checks or
inventing WW-specific addresses.

## Reproduce the host tests

From the extracted source root, with the dependencies in BUILD.md installed:

```bash
bash tools/test-host.sh build/host-tests
SANITIZERS=ON bash tools/test-host.sh build/host-sanitizers
bash -n 'packaging/Wind Waker R1.sh'
```

These commands do not need a game dump. The full ARM64 build and device procedure
are in BUILD.md and TESTING.md respectively.
