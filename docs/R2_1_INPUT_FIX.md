# R2.1 camera input regression fix

## Observed failure

The fresh R2 log supplied by the tester reports four raw axes and a proposed
`rightx=a2, righty=a3` repair. The following `Controller 1:` mapping still has only
`leftx:a0,lefty:a1`, with no rightx/righty fields. The physical camera did not move.
The user's earlier R1.1 launch-time mapping had worked on this same device.

R2's success wording was premature: it reported a policy decision, not active SDL
bindings. This was an integration defect, not evidence of a wrong physical layout.

## Root cause and reproduction

SDL2 can keep a generic controller mapping and a CRC-specific mapping as separate
records. `SDL_GameControllerMapping()` reports the device's GUID (including its
CRC) even when its open handle is using a generic record. Passing that text back
with new axes can add a *new* specific record (`AddMapping` returns 1). SDL refreshes
open controllers referencing an updated record; it does not automatically reselect
that new record for a handle still using the generic one.

A named virtual device in SDL 2.32.4 reproduced the user's exact failure pattern:

```text
R2-style AddMapping result: 1 (new mapping)
Open handle: still no rightx/righty
Movement through open handle: (leftx, lefty, rightx, righty) = (12000, -15000, 0, 0)
After close/reopen: (12000, -15000, 26000, -23000)
GameCube conversion after the repair: substick_x=79, substick_y=70
```

The named fixture generates CRC `4d9b`, like the controller name in the tester's
log, but has a virtual-device bus identifier rather than the handheld's physical
identifier. No physical hardware or game data was used. The previous R2 tests
covered priority and mapping policy but missed generic-to-CRC-specific handle
activation and did not compile the production attachment path.

Primary SDL source used to confirm the mechanism:
[SDL 2.32.10 SDL_gamecontroller.c](https://github.com/libsdl-org/SDL/blob/release-2.32.10/src/joystick/SDL_gamecontroller.c),
`SDL_PrivateGameControllerRefreshMapping`, `SDL_PrivateAddMappingForGUID`,
`SDL_GameControllerMapping`, and `SDL_GameControllerOpen`.

## Source correction

After applying a mapping, reopen the **same instance ID**, update the owned pointer,
and read back the effective mapping plus SDL right-axis bindings. Do not clear the
CRC, alter a global controller database, or substitute a different device. Reopen
failure is logged and leaves no dangling owned handle. Mapping-priority rejection
is reported as NOT verified, not silently called success. Graphics-diagnostic mode
uses the same helper. Runtime SDL version is now printed on ordinary game launch.

The capability rule is unchanged and remains device/firmware-independent. Valid
mappings and inversions are kept; single-stick and ambiguous layouts remain alone;
explicit overrides, system opt-out and reconnects are covered by tests.

## Build and install

Rebuild the complete R2.1 source; do not mix the new launcher with an old executable.
The Dockerfile is unchanged. Reuse an existing R2 builder image from the extracted
R2.1 source directory:

```sh
podman run --rm --pull=never --platform linux/arm64 \
  -e JOBS=2 -v "$PWD:/src" localhost/ww-portmaster:r2
```

This writes `dist/ww-portmaster-r2.1.zip` after a successful build. The normal
R2.1 image-build commands are in BUILD.md. Back up saves, then install:

```sh
python3 tools/install.py --ports "/path/to/mounted/roms/ports"
```

Existing settings/disc/saves are preserved. The source/build ID changes, so a first
retranslation and colder shader run are expected. Do not delete caches to fix input.
For a clean automatic-repair test, move any local full-mapping workaround aside,
keep `WW_CONTROLLER_PROFILE=auto`, `WW_RIGHTX=auto`, `WW_RIGHTY=auto`, and require:

```text
Controller: camera bindings verified after reopen: rightx=a2, righty=a3
```

The final `Controller 1:` line must also contain the fields. Then verify physical
horizontal/vertical camera movement, button/trigger behavior, save/reload and exit.
Binding verification does not itself prove physical movement or gameplay.

## Optional workaround without rebuilding the existing R2 executable

R2 already loads `ww-portmaster/controllerdb.txt` before opening the controller.
A complete mapping there avoids the failed late-remapping path. For the exact
controller reported in the supplied RG DS log, add this ONE line to that file:

```text
19009b4d4b4800000111000000010000,retrogame_joypad,a:b1,b:b0,back:b8,dpdown:b14,dpleft:b15,dpright:b16,dpup:b13,leftshoulder:b4,leftstick:b11,lefttrigger:b6,leftx:a0,lefty:a1,rightshoulder:b5,rightstick:b12,righttrigger:b7,start:b9,x:b2,y:b3,platform:Linux,rightx:a2,righty:a3,
```

Retain existing mappings for other devices. Use `WW_CONTROLLER_PROFILE=auto` and
fully exit/relaunch. This is an explicit mapping for this controller only, not a
new whitelist in the general source. Do not assign these axis numbers universally.
The real-SDL test verifies a complete mapping loaded before open bypasses the R2
failure; applying it to the physical handheld still requires confirmation.
