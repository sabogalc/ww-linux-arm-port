# R1.1 validation results

## Changes tested

- Launcher-only, original BananaOS RG DS mapping repair after PortMaster helpers.
- Existing axis/button preservation; existing R1 options; safe save/cache retention.
- Plus/other-device exclusion; explicit rollback; optional local SDL mapping data.
- Dockerfile updated to the repository strategy the user supplied and reported working.

## Actual local results (x86-64 Linux)

- `python3 -m unittest discover -s tests -p 'test_*.py' -v`: **32/32 passed**.
  Includes 4 tests using the real installed SDL2 runtime with a virtual controller,
  not a mocked SDL function. Only the device GUID is substituted to match the
  virtual device; binding data comes from the logged mapping and the shell fix.
- Original map: left axes `(12000, -15000)`, right axes `(0, 0)`, stick click `1`.
- Fixed map: left axes `(12000, -15000)`, right axes `(26000, -23000)`, stick click `1`.
- Corrected environment mappings supersede an incomplete SDL database-file mapping.
- `bash tools/test-host.sh`: **4/4 CTest tests passed**, plus the 32 Python tests.
- Archive/parser test: **924 assertions and 2,000 malformed-input probes passed**.
- Bash syntax checks passed for both hotfix scripts.
- Every runtime file under `src/` and `vendor/`, root `CMakeLists.txt`,
  `dependencies.json` and `tools/build_id.py` is byte-identical to R1.
  Source identity remains `be866b02abac19ccd441f455`; the final executable build
  identity also incorporates compiler/settings and is not that source-only hash.

## Not tested here

No physical RG DS input, game camera behavior, complete ARM64 link, Docker build,
real-GPU test, save/reload round trip or gameplay/performance retest. No Nintendo
files were used for local tests. There is no new game binary in the hotfix.

The user's original log provides device evidence for R1, not proof that the R1.1
fix has worked on hardware. Existing R1 validation files are historical records.

Logs: `python-tests.txt`, `host-tests.txt`, `runtime-identity.json`.
