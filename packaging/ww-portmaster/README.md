# The Legend of Zelda: The Wind Waker

Unofficial Linux ARM handheld port using Gekko and Starlet. Not affiliated with Nintendo.
Requires 64-bit AArch64 Linux, working OpenGL ES 3.1 and firmware SDL2.

Add exactly one unmodified USA GZLE01 disc 0 revision 0 ISO/GCM to `gamefiles`.
Supported RVZ methods also work; ISO/GCM is recommended for initial testing.
No disc, translated game code, save or shader cache is supplied.

Launch `The Legend of Zelda - The Wind Waker.sh`. The display metadata uses the full
colon-containing title. Keep saves backed up in `saves`; the installer preserves
that directory, `cache`, game files and existing `options.conf`.

Controls use the firmware's SDL mapping. The left stick moves Link; the right stick
feeds the GameCube C-stick/camera. R2.1 repairs clear missing-axis layouts across
firmwares. In ambiguous cases use explicit WW_RIGHTX/WW_RIGHTY in options.conf or a
verified controllerdb.txt. `WW_CONTROLLER_PROFILE=system` disables local repairs.
After an automatic repair, the log must confirm `camera bindings verified after
reopen`, and the final `Controller 1:` entry must contain rightx/righty bindings.
A proposal alone is not a successful repair. See docs/R2_1_INPUT_FIX.md.

`WW_MODE=diagnose` checks graphics and reports controllers without a disc.
`WW_MODE=check-disc` validates the disc/module archive. Restore `WW_MODE=game` to play.
Keep native resolution for the first upgrade test. First launch can rebuild caches.

Read TESTING.md, BUILD.md and THIRD_PARTY.md for testing, updates and licenses.
The project is GPLv3 with retained component notices in licenses/. The game itself
and game-derived caches are not covered by that license and are not distributed.

## Save dates and cover artwork (R2.2)

The game now starts its calendar from the handheld's local date/time. Set the
system clock and timezone correctly before launch. An existing January 2000 save
date changes when you load and save normally; do not delete the save. No internet
or administrator access is needed for the port to read the clock. Relaunch after
changing the system time/timezone or resuming from a long suspend.

Keep your own PNG at `ww-portmaster/cover.png`, alongside `gameinfo.xml`. The XML
references `./ww-portmaster/cover.png` because its paths are relative to the ports
root. Restart/rescan the library after adding it. A custom image/thumbnail in the
ports-root gamelist.xml takes precedence in BananaOS; correct only this game's
entry if it is stale. No artwork is bundled. Installing with tools/install.py
preserves an existing user cover and custom image/thumbnail choices.

Face buttons now default to SDL A/B/X/Y -> GameCube A/B/X/Y. Set
WW_FACE_BUTTONS=gamecube for the old B/X swap. Remove the R2.2 B/X compensating
controllerdb override when using the new default; leave camera-only entries alone.

## Starlet 0.5.0 and Select menu (R2.4.1)

The runtime uses the pinned Starlet 0.5.0 renderer/save services. Save location and
format stay the same. New build caches can be cold; no manual cache deletion needed.
The menu is ON by default. Select alone opens it. The first R2.4.1 launch enables
WW_MENU=1 and WW_MENU_HOTKEY=select once, preserving a backup of old options first.
Later WW_MENU=0 disables the menu without being changed back. Pause with Start BEFORE opening with Select: the menu
itself does not pause gameplay. Settings, confirmed Restart and Quit are available.
Neither reset nor quit saves new progress; save normally in-game first. Settings
are kept in conf/menu.cfg. Full instructions: docs/R2_4_1_LAUNCHER_AND_MENU.md.
