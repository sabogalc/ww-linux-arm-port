# The Legend of Zelda: The Wind Waker - Linux ARM

An unofficial Linux AArch64 port of The Legend of Zelda: The Wind Waker for GameCube, for handhelds that run [PortMaster](https://portmaster.games). It uses [Gekko](https://github.com/Producdevity/gekko-recomp) to translate the executable on **your own disc** into native AArch64 code, and [Starlet](https://github.com/Producdevity/starlet) to provide GameCube compatibility
services and draw through OpenGL ES 3.1. SDL2 connects the port to the handheld's controllers, display and audio. This project is not affiliated with Nintendo.

No game data or translated game code is distributed. You need your own unmodified USA disc, game ID **GZLE01**, disc 0, revision 0, as an **ISO or GCM**. RVZ works only with the compression methods supported by this Starlet snapshot; ISO/GCM is the recommended starting point. CISO, NKit, other regions and revisions are not supported by this application's validation. Player notes are in [packaging/ww-portmaster/README.md](packaging/ww-portmaster/README.md).

## Attributions

The difficult work of implementing the console, translating PowerPC instructions,
rendering GX commands and understanding the games belongs to the projects below.
This repository adds a WW application, handheld integration, targeted changes and
tests around that work; it is not a new game engine or an original console runtime.

- **[Gekko / gekko-recomp](https://github.com/Producdevity/gekko-recomp)**, by Producdevity and its contributors: the PowerPC-to-AArch64 translator runtime, dynamic REL support and shared SDL2 frontend. This is the execution foundation.
- **[Starlet](https://github.com/Producdevity/starlet)**, by Producdevity and its contributors: GX/GLES rendering, disc access, DSP/audio models and host input. Its Wind Waker-related work made this integration possible.
- **[Luigi's Mansion Linux ARM](https://github.com/Producdevity/lm-linux-arm-port)**: the small Gekko application and PortMaster packaging reference. Its game addresses, game data and second-screen implementation are not used here.
- **[SDL](https://www.libsdl.org)** and **[Zstandard](https://github.com/facebook/zstd)**: the platform/input library and compressed-disc decoder used by this build.
- **[PortMaster](https://portmaster.games)** and the handheld firmware communities: launch conventions, controller mappings, drivers and the environment in which the port runs. The GNU toolchain, Debian, Linux and Mesa also underpin the build/runtime.

Other projects informed the investigation, rather than being compiled into this port:
**[Dusklight Linux ARM](https://github.com/Producdevity/dusklight-linux-arm-port)**,
**[Animal Crossing Linux ARM](https://github.com/Producdevity/ac-linux-arm-port)**,
**[Bluewake](https://github.com/chrissotraidis/bluewake)** and
**[SwitchWaker](https://github.com/centollOS/SwitchWaker)**. They provided useful
examples of handheld integration, WW behavior and attribution. This port also heavily relies on the community's **[zeldaret/tww](https://github.com/zeldaret/tww)**
and **[snrubrm/tww](https://github.com/snrubrm/tww)** reverse-engineering work; this
Gekko application does **not** import their game source tree.

The actual component inventory, pins, notices and linkage are recorded in
[THIRD_PARTY.md](THIRD_PARTY.md). Acknowledgment does not imply affiliation or endorsement.

## Features

On top of the pinned Gekko/Starlet stack, this port adds:

- WW disc/revision validation and bounded `RELS.arc` discovery, including RARC and Yaz0-contained REL modules, plus synthetic parser tests.
- PortMaster launch integration, logs, diagnostics, separate saves caches and a Debian Bullseye build baseline. Podman on an x86 Linux host is documented first.
- **Device-independent camera controls.** Valid SDL right-stick mappings are kept. An incomplete four-axis/two-stick mapping with digital triggers can be repaired from its capabilities, without firmware/model/GUID whitelists. Ambiguous layouts are left alone, with explicit per-axis and full mapping overrides available. R2.1 reopens the same controller after a repair and verifies the effective camera bindings before logging success; diagnostic mode uses the same application path.
- **Label-oriented face buttons.** SDL A/B/X/Y map to GameCube A/B/X/Y by default; `WW_FACE_BUTTONS=gamecube` restores the previous positional B/X swap. This follows the active SDL mapping, not a guessed device/firmware model.
- Native-resolution and half-resolution rendering options, without intentionally removing game effects or changing game logic. Default: native resolution.
- Local calendar time at game boot for save dates, while retaining the existing monotonic timing clock and tick rate.
- Local `ww-portmaster/cover.png` artwork through `gameinfo.xml` image/thumbnail metadata. Updates preserve existing user artwork and custom gamelist choices.
- **Starlet 0.5.0**, including interrupted-write recovery and internal renderer shader caching. See [the R2.4 upgrade notes](docs/R2_4_STARLET_AND_MENU.md).
- An **experimental Settings / Restart / Quit menu**, enabled by default on Select. It does not pause gameplay: pause with Start first. It needs no extra UI dependency.
- A timed guest-thread profiler switch and a whole-session peak-memory diagnostic for investigating the remaining performance drops.

This is **not** a Bluewake or SwitchWaker source-port fork. It does not claim their quality-of-life features, widescreen patches, gyro aiming, in-game overlay, dual-screen map, HD textures, translations, or a complete playthrough.

## Status and requirements

**Revision 2.4.1 / 0.2.4-r2.4.1 is experimental.** Previous builds on x86 Linux with Podman and tested on an RG DS / BananaOS 0.7.0. R2.4 updates Starlet from the previous development snapshot to the supplied 0.5.0 release, preserves the controller/clock/title/cover work, and adds a small menu. R2.4.1 enables the Select menu by default and provides a checked replacement launcher.

Ten host CTest cases and 92 Python tests pass for R2.4.1. Sanitizers were not rerun for this launcher/default-only patch; earlier R2.4 results remain archived. The Python tests
include real SDL virtual-controller checks and three actual software-GLES menu checks. The menu rendered on x86-64 Mesa llvmpipe, not on the handheld. The full ARM64 game/frontend was not compiled or run here. See [validation/r2.4.1/RESULTS.md](validation/r2.4.1/RESULTS.md) and [the launcher/menu notes](docs/R2_4_1_LAUNCHER_AND_MENU.md) for exact boundaries.

AArch64 Linux userland, firmware SDL2 and working **OpenGL ES 3.1** are required. A firmware name such as ROCKNIX, ArkOS or BananaOS alone is not a compatibility guarantee. GLES2-only GPUs and 32-bit userland are outside this renderer/build's scope.

## Source layout

- `vendor/gekko`, `vendor/starlet`: included pinned source snapshots. They already contain our patches; **do not apply the patch files a second time**.
- `dependencies.json`: upstream revisions. `patches/`: cumulative reviewable diffs against those snapshots. `MODIFICATIONS.md`: change inventory and dates.
- `src`: WW startup, disc validation, controller policy/SDL setup, diagnostics and the original lightweight menu (`ww_menu*`).
- `packaging`: launcher, defaults, player notes and game metadata.
- `docker/Dockerfile`: the working archived-Bullseye recipe. No game data is copied into the image. `tools/build-container.sh`: Podman/Docker wrapper.
- `tools/build.sh`, `tools/package.py`, `tools/source_archive.py`: compilation, binary audit, install package and matching project-source archive.
- `tools/install.py`: data-preserving install and title-metadata migration.
- `tests`, `validation`: reproducible no-game-data tests and recorded results.
- `LICENSE`, `licenses`, `THIRD_PARTY.md`: license text and provenance.

## Build

Requirements: Linux with Podman or Docker, plus working AArch64 container emulation on an x86 host. Native AArch64 Linux also works as a build host. Extract this source archive and open a terminal in `ww-portmaster-r2.4.1`. The dependency snapshots are already included; build directly from the extracted tree without fetching submodules.

The user-tested Podman workflow from earlier revisions, with the R2.4 image tag:

```sh
podman build --platform linux/arm64 \
  -t localhost/ww-portmaster:r2.4.1 \
  -f docker/Dockerfile .

podman run --rm --pull=never --platform linux/arm64 \
  -e JOBS=2 \
  -v "$PWD:/src" \
  localhost/ww-portmaster:r2.4.1
```

Or use the wrapper:

```sh
CONTAINER_ENGINE=podman JOBS=2 tools/build-container.sh
# Docker alternative:
CONTAINER_ENGINE=docker JOBS=2 tools/build-container.sh
```

The build configures `build/arm64`, runs the synthetic C++ tests, audits architecture and imported library versions, and produces `dist/ww-portmaster-r2.4.1.zip` plus `dist/ww-portmaster-r2.4.1-source.zip`. The latter contains the project and vendored sources matching the build, not your disc or caches. See [BUILD.md](BUILD.md) for binfmt/QEMU, SELinux, native builds and troubleshooting.

## Install and update

Back up `ww-portmaster/saves`, exit the handheld frontend, and mount its SD card on the build computer. From the source directory:

```sh
python3 tools/install.py --ports "/path/to/your/mounted/roms/ports"
```

The installer uses `dist/ww-portmaster-r2.4.1.zip`, preserves game files, saves, caches and existing options, backs up the old launcher/gamelist, and merges the exact title **The Legend of Zelda: The Wind Waker**. It preserves other games' metadata. For firmware storing its gamelist elsewhere, supply `--gamelist /actual/path/gamelist.xml`. Restart/reload the frontend afterward.

The launcher filename is `The Legend of Zelda - The Wind Waker.sh`: a portable filename without a colon. The colon belongs in display metadata. A frontend that ignores metadata will show the hyphenated filename instead; changing that frontend's display entry is separate from renaming a file. Manual ZIP merging is supported, but do not replace the whole port directory or overwrite your options file. See [BUILD.md](BUILD.md).

Add your disc to `ww-portmaster/gamefiles` (exactly one image). The source download is not itself the installable game package. First launch after a runtime change can rebuild code/shader caches. Old cache directories and saves are not deleted.

## Save dates and library artwork

Set the handheld's date, time and timezone before launching. R2.2 samples its local clock when the guest boots, rather than beginning the CPU timebase at January 2000. The calendar then advances on the existing monotonic clock; relaunch after changing the system clock/timezone or suspending through a long period. No network or sudo is needed to read the clock. Existing save data is not rewritten by the update: load and save normally to update its date. Back up your saves first.

Put your own PNG at `ww-portmaster/cover.png`. The supplied `gameinfo.xml` points to it using paths relative to the ports root. Restart/rescan the frontend. A user's explicit image/thumbnail in `ports/gamelist.xml` takes priority in BananaOS; update only this game's entry if it points somewhere else. No cover image is supplied. See [docs/R2_2_CLOCK_AND_COVER.md](docs/R2_2_CLOCK_AND_COVER.md).

## Controls and testing

The right stick feeds the original GameCube C-stick; this is a mapping repair, not a rewrite of the game's camera. Existing game restrictions during cutscenes/dialogue still apply. Normal controllers with complete SDL mappings require no special setting. [docs/CONTROLS.md](docs/CONTROLS.md) explains auto repair, explicit raw axes, inversions, GUID scoping, full `controllerdb.txt` overrides and rollback.

[TESTING.md](TESTING.md) gives the hardware checklist, diagnostic modes and a short profiling run. [docs/LOG_REVIEW.md](docs/LOG_REVIEW.md) separates the supplied logs' observations from hypotheses. The camera/title changes do not claim to solve the CPU-side slowdowns.

## Select menu (enabled by default)

The defaults are Select and menu enabled. The R2.4.1 launcher enables these once on an existing installation too, backing up options.conf before changing only these two entries:

```ini
WW_MENU=1
WW_MENU_HOTKEY=select
```

**Pause in-game with Start, then press Select. The menu itself does not pause gameplay.** It offers Resume, Settings (volume, C-stick inversion, face layout, next-launch resolution), confirmed Restart Game, and confirmed Quit to Ports. Reset/quit flush existing memory-card writes, but do not save new gameplay progress. Settings live in `conf/menu.cfg`, separate from saves and options.conf.

The RG DS uses Select alone; no Anbernic/Home button is needed. F1 is an alternative. After the first upgraded launch, `WW_MENU=0` disables the menu; that later choice is respected. Select+R3 and mapped Guide+Select remain optional alternatives. [Launcher repair and current menu instructions](docs/R2_4_1_LAUNCHER_AND_MENU.md).

## Contributing and AI use

See [CONTRIBUTING.md](CONTRIBUTING.md). This port's application changes, scripts, tests and documentation were entirely developed by ChatGPT. I tested the builds on my RG DS and supplied logs for further iterations, but I do not claim a human line-by-line review, a full ARM validation, or the test coverage described in other projects' READMEs. Upstream Gekko/Starlet authorship is separate and retained. Bugs can remain despite the host tests.

## Licenses

This project's own additions are **GPL-3.0-only**, with the complete text in [LICENSE](LICENSE). Gekko and Starlet are GPLv3; their original notices remain in place. The static Zstandard dependency uses its BSD licensing option; the package copies the builder's notice. Compiler-runtime notices and their exceptions are also included. The RmlUi-derived files retained in Starlet's unused Aurora integration carry their MIT notices. SDL2 and graphics libraries are firmware-provided, not bundled.

**Do not replace the project's license with SwitchWaker's MIT license:** this is a different source/dependency tree. The game, Nintendo's assets and locally translated game code are not relicensed by this repository. No game files/caches are included. For publishing binaries, retain notices and provide the exact corresponding source
and required dependency source, not merely a link to an upstream branch. See [THIRD_PARTY.md](THIRD_PARTY.md) and [docs/RELEASING.md](docs/RELEASING.md).
