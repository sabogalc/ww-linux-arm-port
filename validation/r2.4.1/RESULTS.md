# R2.4.1 validation

## Tests run in this environment

- Original R2.4 ZIP: CRC clean; all 603 source-manifest entries matched.
- Source launcher inspection: line 2 was a comment; no literal `rcS:` command.
  The failing installed file was not supplied. Exact device failure is unconfirmed.
- `bash -n` passed for the replacement launcher. Packaging validates its header,
  LF line endings, syntax and absence of raw boot-log command lines.
- 28 launcher/ELF utility tests passed (`launcher-tests.txt`). These include a
  one-time old-config migration, exact backup, unrelated data preservation, later
  opt-out, Select default, safe restart, non-ELF rejection and stage diagnostics.
- Complete Python suite: **92/92 passed** (`python-tests.txt`). Includes real SDL2
  virtual-controller tests and three actual Mesa software-GLES rendering tests.
- Complete host C++ CTest suite: **10/10 passed** (`ctest.txt`).
- Production menu/settings/audio policy: **50 checks passed** (`menu-policy.txt`).
  Added explicit tests for absent-environment defaults, Select open/close and opt-out.
- **453 vendor/selected implementation files** byte-identical to R2.4. Recorded in
  `preserved-implementation.json`: all Gekko/Starlet code, application controller
  policy, SDL repair, Dockerfile and artwork metadata are unchanged.

## Boundaries

The shell tests use real host ELF dispatchers which run test-only scripts. They do
not run AArch64 game code. The full ARM64 SDL/GLES application and Podman image were
not built here. No handheld, physical controller, save/reload or menu-on-gameplay
validation was performed. The exact `rcS:: command not found` report was not
reproduced from the original source launcher; we cannot identify its installed-file
cause without the failing script or full failure log.

The menu GL tests use x86-64 Mesa llvmpipe, not Panfrost on the RG DS. The original
non-pausing behavior remains. Sanitizers were not rerun for this small patch;
historical R2.4 sanitizer records are retained but are not new R2.4.1 results.

The no-rebuild ZIP supplies only the replacement launcher and instructions. It
requires the already built R2.4 executable and installed companion files. Its
first run deliberately changes only the two menu options when necessary, with a
backup. This does not claim to repair a damaged firmware helper or missing game
binary. A future rebuilt R2.4.1 binary changes the no-environment menu default only;
normal launcher operation already exports the same settings to the R2.4 binary.
