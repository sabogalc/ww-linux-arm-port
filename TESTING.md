# Revision 2.4 testing

Use the complete rebuilt R2.2 package, not the old executable with the new launcher.
Keep your disc, settings, saves and cache. The source/build fingerprint changes, so
R2.2 selects a fresh code/shader cache directory. An initial retranslation or colder
shader run after upgrading is expected; compare later runs fairly.

## First run

Start with `WW_MODE=diagnose`. The log should show GLES 3.1, the physical controller's
raw axis count and effective mapping. This is not gameplay validation. Then restore
`WW_MODE=game`, keep `WW_RENDER_DIVISOR=1`, and test movement, horizontal and vertical
camera motion, all face buttons, triggers, pause and the PortMaster exit chord.

A normal controller with complete rightx/righty mappings is kept as-is. An incomplete
four-axis/digital-trigger layout is completed. Ambiguous layouts log a warning and
can use WW_RIGHTX/WW_RIGHTY or controllerdb.txt; see docs/CONTROLS.md. These options
are not restricted to a firmware/device name.

Verify that the existing memory card loads, save in-game, quit normally, and reload.
A save-flush message alone is not a verified successful reload. Back up saves first.

## Camera regression acceptance

Keep `WW_CONTROLLER_PROFILE=auto` and `WW_RIGHTX=auto`, `WW_RIGHTY=auto` for the
automatic-policy regression test; temporarily move any complete `controllerdb.txt` workaround aside
to exercise automatic repair. Keep that file backed up. Your R2 log reports four
raw axes, so no RG DS-specific settings should be needed for this test.

For a repaired mapping, require **both** the readback-confirmed line:

```text
Controller: camera bindings verified after reopen: rightx=a2, righty=a3
```

and `rightx:a2,righty:a3` in the final `Controller 1:` mapping. The earlier
`proposed missing camera axes` line is not success. Move the physical stick in both
directions in controllable gameplay and confirm triggers, buttons and clean exit.
The verification line establishes bindings, not physical stick motion.

## Short performance profile

R1's later busy sections exceed a 30 fps guest-thread CPU budget. R2 exposes the
upstream sampler without modifying execution timing. To sample a later scene:

```ini
WW_PROFILE=1
WW_PROFILE_FROM=90
WW_SECONDS=120
WW_RENDER_DIVISOR=1
```

Reach the slow scene before 90 seconds after game boot and remain there until the
120-second automatic exit. Translation/shader preparation is not included in that
timer. The log should end with a sampler report and normal shutdown. This is runtime
sampling, not compiler profile-guided optimization. It changes performance and memory
use, so do not compare its fps directly to a normal run. The sampler has a finite
sample buffer; keep the active sample window short (about 20-40 seconds).

The current upstream sampler reports on the timed exit path, not on an arbitrary
firmware kill chord. Therefore the launcher requires WW_SECONDS>0 when profiling.
Restore `WW_PROFILE=0`, `WW_PROFILE_FROM=0`, `WW_SECONDS=0` for ordinary play.

R2 also logs `memory: process peak RSS ... MiB (whole session)` on normal quit.
This is a peak, not current resident memory and not a leak diagnosis. A forced
SIGKILL can prevent normal shutdown diagnostics/save flushing.

## Regression scenes

Confirm title/new game/Outset, save/reload, repeated island and indoor transitions,
sailing, projectile direction, Great Fairy deformation, Hyrule transitions, Picto Box
recognition, light effects and combat. Record the scene/save/camera/settings so repeat
runs are comparable. These are acceptance tests, not features already verified here.

Run the same route once cold and again warm. Keep shader and CPU stalls distinct;
do not infer a global fps improvement from two different play sessions. The large
60 fps readings at startup correspond to lightweight presented frames and do not
establish 60 fps gameplay.

## Evidence to retain

Keep log.txt (or the corresponding timestamped log), BUILD-MANIFEST.json,
options.conf, handheld/firmware versions and the exact scene/symptom. Exclude disc
images, translated code caches and private files from public reports. Neither the
installer nor normal controller repair edits system drivers or controller databases.

## Host validation

`bash tools/test-host.sh` and `SANITIZERS=ON bash tools/test-host.sh build/host-sanitizers`
exercise synthetic parsing/discovery/translation, controller policy and Python tools.
The Python controller suite loads the installed SDL2 library and uses virtual devices.
It cannot prove real-device stick direction, GPU output, audio or game correctness.
See validation/r2.4.1/RESULTS.md for the recorded run and skipped/untested boundaries.

## R2.2 clock and artwork acceptance

Back up saves before testing. Set the handheld clock/timezone and start the game.
The log should contain `Host local clock:` from the launcher and
`clock: GameCube timebase seeded from host local time` from the runtime. These must
show the handheld's current local date/time, not the build computer's date. The
`uname` timestamp is a kernel build timestamp and is not a running-clock check.

Load an existing save, make a normal in-game save, exit cleanly, and reload to check
the saved date. Existing untouched save slots retain their old dates. Check that
camera motion, sound, pacing and transitions still behave normally. Relaunch to
resync after system clock/timezone changes or a long suspend. Invalid pre-2000
host clocks should warn rather than wrap into a future date.

Keep a valid user-supplied `ww-portmaster/cover.png` and the new gameinfo.xml,
then restart/rescan BananaUI. Check the library cover without launching the game.
A global gamelist artwork override may need manual correction for this entry;
do not remove other games' metadata or a custom artwork selection unintentionally.
The host tests verify metadata/path/preservation contracts, not image decoding or
BananaUI rendering. See docs/R2_2_CLOCK_AND_COVER.md and validation/r2.4.1/RESULTS.md.

## R2.3 face-button checks

Before testing, remove the specific old-build B/X compensation from controllerdb,
if used. Verify A does the on-screen A action, B does B (sword/cancel), X uses the
item assigned to X, and Y uses the item assigned to Y. Equip distinct harmless
items to X and Y to disambiguate. Check press/release and combined inputs, both
sticks, target/trigger actions and reconnect. Do not infer this from the mapping
string alone: it lists SDL bindings, not the later GameCube conversion. The new
startup face-policy line makes the latter explicit.

## R2.4 hardware acceptance checks

1. Back up saves. R2.4.1 enables Select on the first launch. After that migration,
   WW_MENU=0 may be used for a separate Starlet-only test. Verify all four
   face buttons, both camera axes, trigger actions, a save/reload with correct date,
   and the cover. Compare a warmed identical route, not startup averages.
2. Check sea/indoor transitions, transparency, effects, arrows and Picto Box behavior.
   This upgrade is not a claim that those paths are exhaustively validated.
3. Enable the menu, pause the game with Start, then press Select. Check readable
   navigation, volume/inversion settings, close/reopen and persistence across exit.
   Resume the game's own pause screen separately afterward.
4. Use a disposable test run with no unsaved progress to cancel and then confirm
   Restart; verify a fresh launch, same saves and effective settings. Confirm Quit
   returns to the ports library. Neither action is an automatic save.
5. Native-menu reset/quit tests here are model/helper tests; physical key handling,
   SDL display restoration and integration timing still need handheld confirmation.

The existing card recovery tests simulate complete and partial temporary writes
without game data. Do not intentionally cut power while writing your real save.
