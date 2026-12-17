# R2.3 - correct the inherited B/X layout

## Diagnosis

The supplied log2.2.txt identifies R2.2, an RG DS / BananaOS 0.7.0, and this
active SDL map (line 58):

```text
a:b1,b:b0,x:b2,y:b3,rightx:a2,righty:a3
```

The camera is verified after reopen (lines 56-58). Unlike that earlier problem,
the face inputs are bound. The second conversion, in R2.2's
vendor/gekko/frontend/src/frontend.cpp, Pads::mapping (lines 418-429), says:

```cpp
m.a = bit(Input::south);  // SDL A
m.b = bit(Input::west);   // SDL X, NOT SDL B
m.x = bit(Input::east);   // SDL B, NOT SDL X
m.y = bit(Input::north);  // SDL Y
```

Input's enum is in vendor/starlet/include/starlet/host/pad.hpp; controllers.cpp
samples SDL buttons in that order and pad.cpp converts to GameCube bitmasks.
The upstream mapping intentionally approximates GameCube button positions. We
inherited that policy when creating WW; it does not follow the firmware's labels.
This is NOT a Y/X pair reversal or an A/B reversal in our R2.2 build.

| Raw button | SDL name in the log | R2.2 GC action | R2.3 default GC action |
|---|---|---|---|
| b1 | A | A | A |
| b0 | B | X | B |
| b2 | X | B | X |
| b3 | Y | Y | Y |

The user's physical-X observation agrees with the b2 path. BananaOS v0.7.0's
RetroArch controller profile also assigns A=1, B=0, X=2, Y=3. The log does not
record individual physical button presses, so hardware verification remains a
separate check. We tested the exact logical path with virtual SDL controllers.

## Immediate R2.2 fix - no rebuild

The separate workaround file is docs/examples/r22-rgds-face-controllerdb.txt.
It is for this logged controller GUID, not a default for all controllers.
Fully exit the game. Back up any existing ww-portmaster/controllerdb.txt, then
place the file's mapping line in that file, after existing entries for this GUID.
With no existing file, copy the complete example and name it controllerdb.txt.
Leave other controllers' entries intact. Keep WW_CONTROLLER_PROFILE=auto.
No new launcher, options, save, shader list or executable is required.

The only changed fields relative to the supplied active map are:

```text
b:b2,x:b0
```

This compensates R2.2's SECOND B/X swap. Both camera axes and all other bindings
are retained. It is loaded before controller opening, so it does not rely on
late active-handle updates. Fully relaunch, then test all four face buttons.
Do not add WW_FACE_BUTTONS to an R2.2 options file: its launcher does not know it.

## Permanent R2.3 source fix

WW opts into name-following conversion through GameInfo::face_buttons_by_name.
The existing Gekko mapping moved into gcrt/pad_layout.hpp without otherwise
changing its controls, thresholds, stick response or trigger analog handling.
Other applications retain the legacy mapping unless they opt in.

```ini
WW_FACE_BUTTONS=labels
```

This is the default even with a preserved old options.conf. It follows the SDL
logical mapping, not device strings or guessed physical button positions.
`WW_FACE_BUTTONS=gamecube` restores R2.2's old layout. This setting is independent
of the camera repair profile. New startup output for the default is:

```text
WW input: face buttons labels; SDL A->GC A, B->GC B, X->GC X, Y->GC Y
```

**Choose ONE correction, not both. Remove the R2.2 face-compensation entry when
switching to R2.3 labels mode.** A camera-only entry with the original face fields
is fine. Keeping a compensation entry and R2.3 labels mode swaps B/X twice.
The installer preserves controllerdb.txt; it does not silently undo custom maps.

## Build and install

```sh
unzip ww-portmaster-r2.3-source.zip
cd ww-portmaster-r2.3
podman build --platform linux/arm64 -t localhost/ww-portmaster:r2.3 -f docker/Dockerfile .
podman run --rm --pull=never --platform linux/arm64 -e JOBS=2 -v "$PWD:/src" localhost/ww-portmaster:r2.3
```

A compatible R2.2 builder image can be reused from the NEW source folder;
the Dockerfile is unchanged. The result is dist/ww-portmaster-r2.3.zip.
Exit the handheld frontend and back up saves before installing the generated
package. The included tools/install.py preserves saves, gamefiles, options,
controllerdb and user artwork. Its build identity may cause a cold translation/
shader cache. No need to delete old caches or re-extract the disc.

## Scope and verification

Only gameplay face layout selection changes. The Starlet input lifecycle and
camera policy, CPU clock, save implementation, cover metadata and renderer are
unchanged. The source is not a prebuilt ARM executable and has not been run on
an RG DS here. validation/r2.3/RESULTS.md describes host tests and limits.

## Primary references inspected

- Exact uploaded ww-portmaster-r2.2-source.zip, including frontend, Controllers,
  pad conversion, launcher, tests and license/patch inventory.
- Exact uploaded log2.2.txt, lines 46-58 for SDL and runtime mapping.
- https://raw.githubusercontent.com/Bananalinux/BananaLinux/v0.7.0/buildroot/package/retroarch/retrogame_joypad.cfg
- https://raw.githubusercontent.com/Producdevity/gekko-recomp/9b487ec4915cb4ff54101834b9f447209d6c1dbc/frontend/src/frontend.cpp
- https://raw.githubusercontent.com/Producdevity/starlet/96c9ace3cea56646011f64ddef3d9e9fcb9e0e5c/include/starlet/host/pad.hpp
- https://wiki.libsdl.org/SDL2/SDL_GameControllerAddMapping
