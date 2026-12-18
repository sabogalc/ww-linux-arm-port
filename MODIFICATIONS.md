# Modification notices and provenance

Port revision 0.2.4-r2.4, dated 2026-12-17. These changes are this WW integration's
work, not an upstream release by the Gekko/Starlet authors. The retained source
snapshots have their original license and copyright notices. The port additions
are offered under GPL-3.0-only; component permissions remain as recorded in
THIRD_PARTY.md. No game data or decompiled Nintendo game source is included.

## Revision history

R1 added bounded RARC/Yaz0 module discovery, cache identity, an application and
launcher, compiler/build compatibility changes and synthetic tests. R1.1 amended
the launcher for the user's controller and retained the working Bullseye recipe.
R2 (2026-12-15) replaces that firmware/model-specific repair with a capability-based
native policy, adds explicit overrides and process-local mapping priority handling,
changes title metadata and packaging, documents Podman builds, adds installation
migration/tests, and records credit/licensing and performance observations.
The original provided R1/R1.1 artifacts did not establish distinct earlier calendar
dates; no invented dates are assigned here.

R2.1 (2026-12-16) fixes activation of newly added CRC-specific mappings by
reopening the same device, verifies camera bindings, uses that helper in diagnose
mode, adds SDL version logging and real production-input regression tests, and
updates release/package documentation. No new game/timing/renderer modifications.

R2.2 (2026-12-16) initializes the GameCube CPU timebase from checked host local
calendar time, shares that conversion with EXI RTC, logs the host calendar, adds
cover image/thumbnail metadata, preserves user art on update, and extends tests.
The R2.1 controller lifecycle implementation is unchanged.

R2.3 (2026-12-16) adds a WW opt-in SDL-name face layout and legacy option,
extracts the existing Gekko frontend layout into a production helper shared by
input tests, and tests face buttons end-to-end. No Starlet, clock, rendering or
translation changes. A standalone old-build SDL override is documentation only.

R2.4 (2026-12-17) updates Starlet to the exact supplied 0.5.0 release at 9235dd0,
rebases the three local Starlet changes, and adds an optional original host menu
and frontend lifecycle/audio/input hooks. The menu does not pause guest clocks
or gameplay and is off by default. It introduces no external UI/font dependency.
Gekko translation, calendar and controller-policy implementations are retained.

## Vendored files differing from the original supplied archives

The lists below are cumulative against Gekko 9b487ec and Starlet 0.5.0/9235dd0. The gekko-r2.4 and starlet-v0.5.0-ww patches reconstruct the vendored trees exactly.

### gekko

- `vendor/gekko/backend/loader.cpp`
- `vendor/gekko/frontend/include/gcrt/frontend.hpp`
- `vendor/gekko/frontend/include/gcrt/pad_layout.hpp` (new, extracted Gekko mapping with WW opt-in)
- `vendor/gekko/frontend/src/frontend.cpp`
- `vendor/gekko/recompiler/module_archive.hpp`
- `vendor/gekko/recompiler/module_entries.cpp`
- `vendor/gekko/recompiler/module_entries.hpp`
- `vendor/gekko/runtime/include/gcrt/recomp.h`
- `vendor/gekko/runtime/include/gcrt/host_clock.hpp` (new original GPL-3.0-only helper)
- `vendor/gekko/runtime/src/cpu.cpp`
- `vendor/gekko/runtime/src/exi.cpp`

### starlet

- `vendor/starlet/include/starlet/host/controllers.hpp`
- `vendor/starlet/src/disc/CMakeLists.txt`
- `vendor/starlet/src/host/controllers.cpp`

## Port-owned source and documents

`src/`, the root build files, `tools/`, `tests/`, `docker/`, `packaging/`, `docs/`
and root documentation contain the WW integration. Gekko/Starlet are the linked
foundations; Luigi's Mansion was a structural reference. Other acknowledged
projects are references unless explicitly listed as included in THIRD_PARTY.md.
This revision's code/documentation were developed with AI assistance and must be
reviewed and hardware-tested; no claim of an exhaustive human review is made.

`SOURCE-MANIFEST.sha256` records the final supplied source files. Build IDs are
computed by CMake from relevant runtime inputs; a changed build ID keeps generated
code/shader caches separate. This does not delete saves or old caches.

## R2.4.1

Launcher diagnostics, non-ELF guard, menu-on/Select default and one-time backed-up
menu-options migration. `src/ww_menu.cpp` changes only its absent-environment
default. No Gekko/Starlet vendor file changes in this revision.
