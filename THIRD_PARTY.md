# Third-party components and source provenance

Inventory for revision 2.4, 2026-12-17. This describes the included source and default
build, not every optional feature in every upstream repository. The application is
independent and not endorsed by Nintendo, PortMaster or the credited projects.

## Included and linked

| Component | Pin/source | Role and license |
| --- | --- | --- |
| Gekko | `9b487ec4915cb4ff54101834b9f447209d6c1dbc`, `vendor/gekko` | Translator, runtime and shared frontend. Upstream GPLv3; original LICENSE retained. |
| Starlet | 0.5.0 / `9235dd0307e2fc8b15b2158cf40b4738e4c00417`, `vendor/starlet` | Compatibility/rendering/disc/DSP/host services. Upstream GPLv3; original LICENSE retained. |
| WW port additions | Root src/tools/tests/packaging and the documented upstream changes | GPL-3.0-only. Full text in LICENSE. Modified-file inventory/date in MODIFICATIONS.md. |
| Zstandard | Debian builder's installed `libzstd-dev`; exact package version in BUILD-MANIFEST.json | Statically linked decoder. Select the BSD license option; the package copies the exact Debian copyright/license record. |
| GNU compiler runtime | Builder's GCC/libstdc++ | Static `-static-libstdc++ -static-libgcc`. GPLv3 with applicable GCC Runtime Library Exception; builder copyright/exception notice copied into the package. This does not relicense GCC or the compiler. |

The pinned repositories were supplied as ZIPs, not full Git histories. They are
recorded in dependencies.json and retain upstream notices. The vendored files are
already patched. Cumulative diffs against the original uploads are in patches/.
This fork does not attribute those modifications to the upstream authors.

## Included but not linked by this WW application

Starlet's `integrations/aurora/starlet_backend/rmlui_gl.cpp`, `rmlui_shaders.hpp` and
`ui_blur.hpp` retain their RmlUi-related MIT notices. The notice names CodePoint Ltd,
Shift Technology Ltd, the RmlUi Team and contributors. It is reproduced in
licenses/RmlUi-MIT.txt. Those files are carried as part of the supplied upstream tree,
not compiled by this Gekko frontend. The broader GPL license does not remove their
original notices or permissions.

## Firmware-provided, not bundled

SDL2 (zlib license), libc, the GLES loader and graphics/display/audio driver stack
are loaded from the firmware. No replacement SDL/GPU `.so` files are shipped.
PortMaster's control scripts and optional gptokeyb helper are invoked from the
user's installed PortMaster; they are not redistributed here. The default build
uses neither the sbc-port-overlay checkout nor the optional Dolphin DSP replay tool.
Do not infer their licenses/obligations as linked dependencies merely from a credit.

## Structural references and acknowledgments

The supplied Luigi's Mansion Linux ARM application at
`4529552b6af9908eae2fa37879d0a877670b1a5a` informed the application and packaging structure.
Its GPLv3 license is retained in licenses/Luigis-Mansion-reference-LICENSE.txt. No LM
symbols, game addresses, second-screen source, screenshots or game content are imported.

Dusklight, Animal Crossing Linux ARM, Bluewake and SwitchWaker were investigation or
documentation references. Their complete runtimes/game code are not present in this
application. The SwitchWaker README's credit-section style does not make this project
MIT-licensed. The zeldaret/tww and snrubrm/tww projects are acknowledged for community
research, not falsely listed as this application's imported game source. Nintendo
retains its rights in the original game. The proprietary NextOS executable is not
included or linked, and this application is not a patch of that executable.

## Distribution

Keep the complete GPLv3 text, original component notices and modification notices.
The build emits a matching project-source archive next to the binary package. Publish
it with the actual binary revision; an upstream branch URL alone is not the source
of this modified build. Capture the exact static zstd dependency source too when
publishing a combined binary; tools/collect-dependency-sources.sh supports the documented
Debian builder. See docs/RELEASING.md for the workflow and remaining checks.

No blanket license or legal clearance is asserted for Nintendo content or future
libraries/assets. A library substitution, copied code, artwork or new feature needs
its own provenance/license review. This inventory is an engineering record, not a
legal opinion on a particular public distribution.

## Input regression tests

`tests/support/sdl2_abi/SDL.h` is a test-only declaration subset of the public SDL2
ABI, used only when host development headers are unavailable. It contains no SDL
implementation and is never on the game target's include path. The tests load the
real firmware/host SDL2 shared library. Full game builds use the SDL2 development
headers supplied by the builder. No SDL library is bundled by this revision.

## R2.2 calendar and artwork changes

The host-clock conversion, tests and metadata changes are original port additions
under GPL-3.0-only. There is no new linked dependency. Public zeldaret/tww save/time
code and BananaLinux v0.7.0 library code were consulted to understand interfaces;
no Nintendo/decompilation implementation or BananaUI code was imported. Reference
URLs and exact inspected paths are in docs/R2_2_CLOCK_AND_COVER.md. The production
controller files are unchanged from R2.1, and the original vendor license texts
are retained byte for byte.

## R2.4 optional host menu

The small ww_menu implementation and geometric glyphs are original port additions,
GPL-3.0-only. They do not import Dusklight/RmlUi, sbc-port-overlay, external font
files, images or Nintendo assets. No new linked library is introduced. Starlet
0.5.0 retains its original license text and the same component notices.

`tests/support/gles_abi/GLES3/gl31.h` is only a test declaration subset; the GL
smoke test links the host's real GL/EGL/Mesa runtime. The game build instead uses
its builder's GLES development headers/library. Neither test ABI header is an
alternative platform implementation or bundled driver. Software-rendered menu
previews in validation contain only this port's UI, not game content.
