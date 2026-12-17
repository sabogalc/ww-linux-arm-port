# R2.3 face-button validation - 2026-12-16

## Results actually obtained in this environment

- Full host CTest suite: **7/7 passed** (ctest-host.log).
- AddressSanitizer + UndefinedBehaviorSanitizer CTest: **7/7 passed**
  (ctest-sanitize.log).
- Standalone production-layout checks: **78 checks, zero failures** (face-unit.log).
- Full Python suite: **75/75 passed** (python-tests.log), including **24**
  production input integration tests using the real SDL 2.32.4 runtime and named
  virtual controllers. An additional ten pre-existing SDL policy tests also pass.
- Same four-face-button regression with the original R2.2 mapping body extracted
  from its actual frontend.cpp: **fails exactly for raw b0 and b2**, returning
  GC X instead of B, and GC B instead of X (r22-regression.log). A and Y pass.
- The exact supplied R2.2 no-rebuild mapping file, with only its GUID substituted
  for a virtual device, passes through the legacy production layout. Camera
  samples remain nonzero and unchanged. No duplicate b/x fields are used.
- Cumulative patches apply to the original Gekko/Starlet uploads and reproduce
  the current vendor trees exactly; both original LICENSE files unchanged.
- Entire Starlet tree, entire Gekko runtime tree, camera policy and SDL import,
  Dockerfile, cover metadata and project license match R2.2 byte-for-byte.
- Bash syntax checks passed for the launcher/build scripts. Launcher tests use
  mock processes; those are not game execution or container-build tests.

## Input tests cover

Each face button and release; all simultaneous face combinations; default mode
with old options; explicit legacy mode; invalid mode rejection; different SDL
raw assignments; the independent system-camera profile; reconnection; movement
and C-stick while face buttons are pressed; shoulders, trigger axes/digital bits,
D-pad and Start; all prior CRC/generic remap/reopen/verification tests. The shared
gcrt/pad_layout.hpp is called by the actual frontend and by tests, avoiding the
old test adapter's separate (face-unconfigured) layout.

The real-SDL test build uses the existing test-only public ABI declarations when
SDL development headers are absent. Those declarations do not implement SDL.

## Limits

No physical RG DS or another handheld was available. No complete ARM64 executable,
GLES frontend build, game boot or end-to-end WW button test was performed here.
Host tests do not prove the labels on every handheld's physical buttons. Labels
mode follows the active SDL mapping; custom firmware mappings remain respected.
No speed or rendering improvements are claimed. No Nintendo game data is used.
The regression is a source/input-pipeline test, not instrumentation of the user's
running binary. The current user log records mapping/setup, not individual presses.

## Reproduce

```sh
JOBS=2 bash tools/test-host.sh
SANITIZERS=ON JOBS=2 bash tools/test-host.sh build/host-sanitize
```

See docs/R2_3_FACE_BUTTONS.md for the no-rebuild option, source-build instructions
and the mandatory warning not to combine both B/X corrections. Old validation
folders refer to their historical revisions, not this release.
