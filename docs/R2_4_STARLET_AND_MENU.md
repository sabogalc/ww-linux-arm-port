> Historical R2.4 notes. R2.4.1 changes the default to menu ON, Select alone.
> See [R2.4.1 launcher notes](R2_4_1_LAUNCHER_AND_MENU.md) for current installation behavior.

# R2.4: Starlet 0.5.0 and an optional host menu

Revision 0.2.4-r2.4, 2026-12-17. This continues the Gekko-based WW port, not the
separate native-source tww-linux-arm-port. It needs a complete rebuild. This is
source, not a prebuilt ARM64 release or a claim of handheld validation.

## What was updated

Starlet moves from `96c9ace3cea56646011f64ddef3d9e9fcb9e0e5c` to the uploaded
**0.5.0 / `9235dd0307e2fc8b15b2158cf40b4738e4c00417`**. The ZIP's commit comment
matches the public release tag. Gekko remains at its existing pin. The three local
Starlet changes (system-static Zstandard, controller policy, reopen/readback) were
rebased onto that exact tree, rather than discarded by a directory replacement.

The raw upstream comparison changes **19 files**, with no added/deleted source
paths. The complete inventory/hashes are in
`validation/r2.4/starlet-change-summary.json`. This is a much narrower comparison
than the release notes' v0.4.2-to-v0.5.0 list: our old development snapshot already
contained many of those release-wide features.

### Meaningful differences for this port

| Change | Effect and limits |
| --- | --- |
| Interrupted GCI-file write recovery | Complete temporary writes carry a CRC in the filename. On the next card-folder open, valid complete writes are finished and invalid/partial ones discarded. This improves recovery of an interrupted filesystem write; it does NOT save unsaved gameplay, recover arbitrary SD corruption, or guarantee survival of every power failure. Existing GCI save format/path remains compatible. |
| Internal renderer shader caching | Copy, clear, palette and strip programs now participate in binary caching/prebuilding, instead of recompiling at first use each session. The new cache includes `internal/` and special internal-program list records. It can reduce first-use work; it does not guarantee all shaders are warm or improve CPU-limited gameplay. |
| Grouping eligible small draw/copy tiles | The renderer batches suitable narrow-scissor tiles (up to eight) and schedules clears with their draws to reduce render-pass overhead. The published gains are for other games; there is no WW/RG DS benchmark here. |
| Texture-coordinate register validation | Reserved/unused texgen bits are no longer treated as a fatal invalid configuration; valid identity post-matrix cases are covered. This is graphics-command correctness, not a gameplay feature. |
| Slow GL-task diagnostics | Long submission tasks can report timing/CPU/page-fault/cache/driver details, useful for separating stalls. Our frontend also reports internal shaders separately and logs strip tiles only when used. |

Wii IOS/AX support, half-resolution rendering, the GL queue-depth option, and much
of the Aurora/RmlUi/texture work were already in our prior snapshot. This update
does not suddenly make our GameCube-only WW application a Wii runner. It retains
GLES 3.1; it adds no GLES2 fallback, widescreen, 60 fps game patch, or Gekko CPU
optimization. No queue-depth/input-latency increase is made by this port update.

Primary upstream records:
- https://github.com/Producdevity/starlet/releases/tag/v0.5.0
- https://raw.githubusercontent.com/Producdevity/starlet/9235dd0307e2fc8b15b2158cf40b4738e4c00417/docs/Discs-and-memory-cards.md
- https://raw.githubusercontent.com/Producdevity/starlet/9235dd0307e2fc8b15b2158cf40b4738e4c00417/docs/GLES-renderer.md
- `vendor/starlet/src/card/card.cpp`, `src/gx/gles/{direct,renderer,program_builder,program_cache}.cpp`, and `src/gx/transform.cpp`

## What is preserved

The right-stick repair/reopen, R2.3 SDL-name A/B/X/Y policy, host-local calendar
initialization, full title and cover metadata remain. Clock and input implementation
files were compared byte for byte where not intentionally integrated in the
frontend. The disc, save directory and user artwork are not replaced. The Dockerfile
and its archived-Bullseye/GCC 10 baseline are unchanged.

Remove only an old **R2.2 B/X-compensating** controllerdb entry before using R2.3+
labels mode; otherwise two swaps cancel the correction. Camera-only custom mappings
can remain. This warning is unchanged from R2.3.

## Build and install

From a fresh R2.4 source directory:

```sh
podman build --platform linux/arm64 \
  -t localhost/ww-portmaster:r2.4 -f docker/Dockerfile .
podman run --rm --pull=never --platform linux/arm64 \
  -e JOBS=2 -v "$PWD:/src" localhost/ww-portmaster:r2.4
```

A compatible existing builder image can be reused with the new source mounted at
`/src`. No `--no-cache` is required for this source update. Do not copy an old
CMake build directory into the new source tree. After success, use
`dist/ww-portmaster-r2.4.zip`, not the source ZIP, on the handheld.

Back up saves, exit the frontend, and use `python3 tools/install.py --ports PATH`
with the card mounted on the computer, or carefully merge the install ZIP. Existing
options are preserved by the installer; new defaults go to `options.conf.r2-default`.
Your existing `programs.list`, saves, disc, cover and caches can remain. New source
identity means the first launch can translate and build shaders again. Compare
performance only after warming the same scene/route, not across a cold and warm run.
Do not manually combine old shader binaries with the new build's cache directory.

## Optional menu: deliberately experimental and OFF by default

Edit/add these keys in the installed `ww-portmaster/options.conf`:

```ini
WW_MENU=1
WW_MENU_HOTKEY=select
```

Restart the application. Press **Start to pause the game first**, then **Select**
to open the host menu. **The host menu does not pause the game or its clocks.** It
captures gameplay input while visible; without the game's own pause screen, Link
could be hurt or events could progress underneath it. Do not use it during a save.

This is a small original GLES menu, not a port of Dusklight's RmlUi interface and
not sbc-port-overlay. No extra UI library, downloaded font or game assets are needed.
Its purpose is modest controller-operated settings and clean lifecycle actions.

- Resume closes only the host menu. If you paused with Start, press Start afterward
  to resume the game's own pause screen.
- Settings: game audio volume (not system volume), C-stick horizontal/vertical
  inversion, SDL-label or legacy GameCube face-button layout, and next-launch
  full/half render resolution. Camera inversion affects C-stick input generally,
  including views where the game assigns it another function.
- Restart Game requires confirmation, flushes existing memory-card writes using
  the normal exit callbacks, exits with reserved status 75, and the launcher starts
  a fresh process. This is not an in-process console reset or a save state.
- Quit to Ports also requires confirmation and follows the normal flush/exit path.
  **Neither Restart nor Quit creates a new in-game save. Unsaved progress is lost.**

Use the D-pad to navigate/change values, logical SDL A to confirm and B to go back.
Buttons are consumed while the menu is open; held buttons are drained on close.
Settings are persisted on close/confirmation in `ww-portmaster/conf/menu.cfg`.
This file is a bounded key/value format, not shell code; options.conf is not rewritten.
Menu settings override only the listed settings while `WW_MENU=1`; resolution takes
effect next launch, not live. Remove/rename this one file with the game closed to
reset menu preferences. Setting `WW_MENU=0` restores the ordinary options.conf path.

### Opening keys and the Anbernic button

Allowed `WW_MENU_HOTKEY` values:

| Value | Opening input |
| --- | --- |
| `select` (default) | SDL Back/Select alone |
| `select-r3` | Select + right-stick click |
| `guide-select` | SDL Guide/Home + Select, when both are exposed by firmware |
| `f1` | Keyboard F1 only |

Keyboard F1 also works with any of the controller modes. The RG DS mapping in the
provided log includes Select (`back:b8`) but **does not expose `guide`**. Therefore
we cannot promise the same Anbernic+Select chord Dusklight receives, and we do not
guess a raw Anbernic button index. Start with Select; guide-select is available for
a verified complete mapping or another firmware/controller. Some firmware hotkeys
are intercepted outside SDL. This revision does not change system-wide hotkeys.

The menu is presented on game redraws, so a stalled/loading game may not show it
immediately. Host settings are not a crash-recovery UI. No achievements, mods,
second-screen display, savestates or automatic pause are implemented.

## Validation boundaries

See `validation/r2.4/RESULTS.md`. The production menu renderer was compiled and
run on a real **x86-64 Mesa llvmpipe GLES 3.2** context at 640x480, its shaders
compiled, visible pixels and state restoration checked. Those preview images are
software-renderer test captures, not screenshots of the game on a handheld.
The actual complete ARM64 SDL/GLES frontend and WW have not been built/run here.
The menu and helper tests cannot establish handheld timing, physical hotkeys,
whole-game rendering or save compatibility through a complete playthrough.
