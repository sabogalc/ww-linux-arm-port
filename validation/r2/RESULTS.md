# Revision 2 validation record

Revision: 0.2.0-r2. Review date: 2026-12-15. Host: x86-64 Linux, GCC 14.2.0.
No Nintendo game data was used by these tests. The user's successful R1/R1.1 RG DS
run is historical hardware evidence, not an R2 execution result.

## Executed here

| Check | Result | Evidence |
| --- | --- | --- |
| CMake host-tool build and CTest | 5/5 passed | host-tests.log, detailed-cpp-tests.log |
| Pure C++ controller policy | 27 checks passed | detailed-cpp-tests.log |
| Existing synthetic archive/disc/cache/rotation tests | 924 assertions plus 2,000 deterministic malformed-input probes passed | detailed-cpp-tests.log |
| Upstream function discovery and synthetic translation | 21 functions / 121 instructions emitted to AArch64, zero invalid instructions reported | detailed-cpp-tests.log |
| AddressSanitizer + UndefinedBehaviorSanitizer CTest | 5/5 passed | sanitizer-tests.log |
| Python suite | 40/40 passed | python-tests.log |
| Cumulative upstream patch replay | Fresh original uploads + R2 patches equal vendor trees byte for byte; both original LICENSE files unchanged | patch-verification.json |

The 40 Python tests include 10 tests using the installed real SDL2 shared library
and virtual controllers, 12 installer/container-command tests, four packaging/source
archive tests and 14 ELF-header/launcher tests. The real-SDL tests exercise repaired
and unchanged mappings, inversions, ambiguous layouts, mapping-priority interactions
and the C++ policy compiled as a small shared library. They do not use real sticks.

Package tests deliberately use **mock executable files and mocked ELF/package
inventory results**. They test ZIP layout, notices, title metadata, hash records,
matching source generation, exclusions and installation preservation. They are not
ARM binary audits or game compilation. Installer tests preserve saves, settings,
cache, user-disc fixtures and other games' XML metadata; they reject malformed XML,
unsafe archive paths and selected symlink cases. These are not filesystem-transaction
or exhaustive adversarial security proofs.

Bash syntax checks cover the launcher, helper, container/build/test/release-source
scripts. Local link checks cover the new root/docs/player documentation (upstream
README links may refer to optional files/submodules not built by this application).
Final archive checks verify CRCs, source-manifest hashes and excluded game/build data.
The source manifests describe files; they are not a signed provenance guarantee.

## Important untested boundaries

- No complete AArch64 application compile/link or ARM instruction execution here.
- No Docker or Podman daemon/build executed here. Container wrapper tests use a mock
  command recorder; the documented underlying workflow comes from the user's report.
- No SDL2/GLES development headers were available in this environment. The complete
  graphics frontend, new SDL initialization bridge and vendored C++ hook integration
  were not compiled here. The mapping policy and actual SDL API behavior were tested
  separately. The user's next ARM build is needed to validate full integration.
- No real controller, GLES context, GPU output, sound, game boot, save reload, camera
  direction or performance validation for R2.
- No network execution of collect-dependency-sources.sh; it was syntax-checked only.
  Public binary distribution still needs exact static dependency source collection
  and review as documented in docs/RELEASING.md.
- The emitted synthetic AArch64 code was inspected by translator diagnostics only,
  not executed. Host sanitizers cover the exercised C++ host-test paths, not the
  game frontend or all upstream runtime paths.

## Reproduce

```sh
bash tools/test-host.sh
SANITIZERS=ON bash tools/test-host.sh build/host-sanitizers
python3 -m unittest discover -s tests -p 'test_*.py' -v
```

The Python virtual-controller suite needs an installed SDL2 runtime with virtual
joystick support (SDL 2.0.14+); it reports skipped tests when unavailable. The packaging
fixture test needs Debian compiler/zstd copyright records and can also skip. In the
recorded environment none of those 40 tests were skipped.

Use BUILD.md to build the actual ARM64 application, then TESTING.md for the device
regression. A passing synthetic suite is not a playable-release certification.
