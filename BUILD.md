# Building and installing revision 2.4

## Podman on x86 Linux

Extract the source and work from its root. These commands preserve the user's
successful workflow, using a local image name and refusing an unintended image pull
when running it:

```sh
unzip ww-portmaster-r2.4.1-source.zip
cd ww-portmaster-r2.4.1
podman build --platform linux/arm64 \
  -t localhost/ww-portmaster:r2.4.1 -f docker/Dockerfile .
podman run --rm --pull=never --platform linux/arm64 \
  -e JOBS=2 -v "$PWD:/src" localhost/ww-portmaster:r2.4.1
```

`--no-cache` is not required for this change; the Dockerfile is unchanged. The mounted `build/arm64` directory retains compiled object files.
Start with this clean R2.4 source tree rather than copying an old CMake build directory.
An existing CMake cache contains absolute paths and may refer to R1.

The Dockerfile keeps the user's working Bullseye archive and security archive
configuration. It disables historical Release expiry checks for update, **not package
signature validation**. The old update-only fallback is gone. GCC 10 and glibc 2.31
are retained; CMake 3.31.6 is installed for Starlet's minimum CMake requirement.

An x86 host needs working binfmt/QEMU support for ARM64 container RUN instructions.
`--platform` alone does not implement emulation. Since the user already built R1,
their environment has this configured. On a new machine use that distribution's
QEMU user-static/binfmt setup; test an ARM64 shell first:

```sh
podman run --rm --pull=never --platform linux/arm64 \
  localhost/ww-portmaster:r2.4.1 uname -m
```

An exec-format error points to emulation/platform setup, not game source. A package
404 or repository signature error should be investigated as such; do not disable
signature checks. On SELinux hosts a bind mount may need `-v "$PWD:/src:Z"`, or use
`SELINUX_LABEL=1` with the wrapper. Do not apply recursive ownership changes to a
whole SD card to solve build-directory permissions.

## Wrapper and Docker alternative

```sh
CONTAINER_ENGINE=podman JOBS=2 tools/build-container.sh
CONTAINER_ENGINE=docker JOBS=2 tools/build-container.sh
```

The wrapper chooses Podman when available, otherwise Docker. `IMAGE` overrides the
local tag. Podman uses its normal rootless mapping; Docker runs with the host UID/GID.
Both set `--platform linux/arm64` and `--pull=never` for the run. The image contains no
game data. The source tree is bind-mounted during compilation, so keep private discs
and saves outside it even though the packaging tools exclude them.

## Outputs

After a successful build:

- `dist/ww-portmaster-r2.4.1.zip`: installable local-testing package.
- `dist/ww-portmaster-r2.4.1-source.zip`: matching project/vendor source, no game content.
- `build/arm64/ww-port`, `ww-disc-check`: unstripped runtime/checker.
- `build/arm64/gekko/gcbe`, `gc-headless-gcbe`: developer translation/headless tools.
- `BUILD-MANIFEST.json` in the install package: source ID, dependencies, binary audit,
  actual builder package versions and hardware-validation status.

These are expected build outputs, not prebuilt binaries in the source download.
The packager fails on the wrong binary architecture, an incompatible imported glibc
version, missing outputs or missing required license records.

## Install with the exact library title

Exit EmulationStation/the launcher frontend before editing its gamelist. Back up
`ww-portmaster/saves`. Mount the SD card on the build machine and run:

```sh
python3 tools/install.py --ports "/path/to/mounted/roms/ports"
# Optional different metadata location:
python3 tools/install.py --ports "/path/to/mounted/roms/ports" \
  --gamelist "/path/to/the/actual/gamelist.xml"
```

The installer merges `The Legend of Zelda: The Wind Waker`, backs up the previous XML,
preserves favorites/play counts and unrelated games, and backs up the recognized
`Wind Waker R1.sh` without leaving a duplicate `.sh` entry. Existing options are kept;
new defaults are written to `options.conf.r2-default`. Old R1/R1.1 options remain valid.
It does not erase or migrate saves/caches/discs. Malformed XML aborts before files
are installed. The update is not a whole-directory transaction; keep the backup and
sufficient free space in case the filesystem fails mid-copy.

`gameinfo.xml` and `port.json` contain the exact title. The filesystem launcher is
`The Legend of Zelda - The Wind Waker.sh`, avoiding the colon that FAT/exFAT cards
cannot represent. A frontend ignoring metadata will show that filename. A firmware
with its own non-XML database needs its own title editor; this installer does not
pretend to update every frontend format. Refresh/restart the frontend afterward.

Manual installation: merge the built ZIP into `ports`, preserving `options.conf`,
`controllerdb.txt`, `gamefiles`, `saves`, `cache` and `logs`. After verifying the new
launcher works, remove or rename only the old `Wind Waker R1.sh`. Do not copy a
standalone sample `gameinfo.xml` over your full gamelist.

## Native AArch64 Linux build

Use a development environment with CMake >=3.21, Ninja, GCC/G++, Python >=3.9,
SDL2 and GLES/EGL development headers, and static zstd. On the documented Debian
builder these are installed by the Dockerfile. Then:

```sh
bash tools/build.sh
```

A newer native system can produce a higher glibc requirement. Keep the compatibility
audit enabled. The Debian package/notice collection in the packager is intentional;
other build distributions need an equivalent audited notice/provenance collector.

## Host validation (x86 works)

```sh
bash tools/test-host.sh
SANITIZERS=ON bash tools/test-host.sh build/host-sanitizers
```

These build the parser/discovery/translation and pure controller-policy tests. Python
tests exercise the launcher/installer and use a real installed SDL2 runtime with
virtual controllers. SDL tests explicitly skip when that runtime is unavailable.
They do not execute the translated game. The ARM build runs the C++ tests; the Python
suite can also be run inside the container with `python3 -m unittest discover -s tests -v`.

## Public release source

The project source archive is automatically emitted next to the binary package.
For public distribution, also collect the exact static dependency source and publish
it with the matching project source; see `docs/RELEASING.md`. This revision is a local
prototype, not a completed public PortMaster catalog submission.

## Reusing the R2 build image

The Dockerfile and dependency pins are unchanged from R2. From the freshly extracted
R2.1 source directory, an existing `localhost/ww-portmaster:r2` image can build this
revision without another image build:

```sh
podman run --rm --pull=never --platform linux/arm64 \
  -e JOBS=2 -v "$PWD:/src" localhost/ww-portmaster:r2
```

The bind-mounted source determines the application revision; this writes
`dist/ww-portmaster-r2.4.1.zip`. Do not reuse an old CMake build directory at a new path.

The new CRC/controller-lifecycle regression fixture needs SDL 2.24+ on the host for
named virtual controllers. It skips on Bullseye SDL 2.0.14; the production input fix
uses APIs available on that older runtime. With no SDL development headers, the
isolated host input test uses test-only public ABI declarations and the actual SDL2
shared library, not a mocked SDL implementation. Full application builds always use
the real SDL development headers installed by the Dockerfile.

## R2.2 save-clock and artwork update

The Dockerfile is unchanged from the working archived-Bullseye recipe. You can reuse
a compatible older builder image with the new source directory mounted at /src.
No --no-cache is necessary for this source correction. Do not reuse an old CMake
build directory inside a fresh source extraction.

The calendar change requires rebuilding the executable. The artwork declaration
is only packaging metadata and can be replaced without a build. See
[docs/R2_2_CLOCK_AND_COVER.md](docs/R2_2_CLOCK_AND_COVER.md). This revision preserves
user cover files during installation. Check the device's local date/time before
starting and save again in-game to refresh a previously written January 2000 date.

## R2.3 face-button upgrade

Remove only the B/X-compensating R2.2 controllerdb entry, if installed, before
using the new default layout. A pre-existing camera-only mapping is not the same
workaround. Older options.conf files default to WW_FACE_BUTTONS=labels without
being overwritten. Read docs/R2_3_FACE_BUTTONS.md for the exact before/after map.

## R2.4 upgrade and menu

Starlet 0.5.0 is vendored and already patched. No submodule fetch, new font or UI
library is required. The full game build now builds the new menu, card recovery and
texgen test executables before CTest. R2.4.1 enables the menu on Select by default,
including a one-time, backed-up migration of old menu options on first launch.
Pause the game with Start first; the host menu itself does not pause gameplay.
See [upgrade/menu notes](docs/R2_4_STARLET_AND_MENU.md).

## R2.4.1 launcher-only update

An already built R2.4 executable supports the Select menu. Replacing the launcher
with the R2.4.1 launcher enables it, adds startup-stage logs and rejects text files
masquerading as the executable, with no rebuild. Rebuild only to incorporate the
changed native no-environment default and version label. The Dockerfile, Gekko and
Starlet sources are unchanged. See docs/R2_4_1_LAUNCHER_AND_MENU.md.
