# Controller support

The original GameCube C-stick drives the game's camera. SDL maps the handheld's
right stick to that C-stick. R2 does not change WW's camera/gameplay rules.

## Default behavior on every firmware

`WW_CONTROLLER_PROFILE=auto` has no BananaOS, RG DS or controller-GUID whitelist.
It opens the actual SDL controller, obtains its raw axis count and effective mapping,
and applies the same policy to any controller/firmware. Hotplug/reconnect uses the
same policy. The guest still uses controller slot 0 (one player).

A complete right-stick mapping is preserved, including swapped axes and inversions.
Automatic completion is deliberately limited to exactly four raw axes, left-stick
axes 0/1, digital trigger button bindings, and unused axes 2/3. It fills only missing
camera axes, refuses collisions with other controls (including half-axis bindings),
and does not infer a stick from axis count alone. This is a layout heuristic, not
proof of how many physical sticks a device has. Single-stick and ambiguous devices
are left unchanged and logged. It cannot fix a firmware driver that exposes no
right-stick motion at all.

The user's fresh R2 RG DS log confirms **four raw axes**, with left stick on 0/1
and digital triggers. It matches this rule. The failure was not a topology rejection:
SDL accepted a more-specific mapping while the already-open handle retained the old
one. R2.1 reopens the same controller by its instance ID and checks both effective
camera bindings. Diagnostic mode uses the same helper. No firmware/model check was
added. A legacy `rgds-banana` option remains an alias for `auto` for migration only.

## Explicit axes on another layout

In `ww-portmaster/options.conf`:

```ini
WW_CONTROLLER_PROFILE=auto
WW_RIGHTX=a2
WW_RIGHTY=a3
```

Use the actual SDL raw-axis numbers for that controller, not a universal assumption.
`a2~` inverts an axis. Six-axis controllers may use a different pair. Axis overrides
are applied only to the active mapped controller, must be in range and must not steal
a non-camera control. Conflicting layouts require a complete mapping instead.

An optional `WW_CONTROLLER_GUID=32_hex_digits` limits the overrides to that exact
SDL GUID. Copy it from the log, including CRC bytes if present. An empty GUID applies
to the active controller regardless of identity. Put no quotes or spaces around
options; this file is parsed as data, not shell code.

`WW_MODE=diagnose` now logs raw axis/button counts, evaluates the same policy, and
prints the effective mapping without requiring the disc. It checks graphics too;
it does not provide a visual axis-calibration screen.

## Full mappings

Put complete, verified SDL2 mapping lines in `ww-portmaster/controllerdb.txt`. They
are appended after the firmware's mappings and imported by the process before any
controllers are opened. A complete mapping is the way to support a joystick SDL does
not otherwise recognize, or to change buttons and axes together. Keep that file
backed up: it is user-owned and the installer does not replace it.

SDL environment mappings normally have higher priority than API edits. R2 imports
the supplied environment mappings at editable process-local API priority before
opening controllers. Built-in/database mappings still load, and full local overrides
come last. The firmware's files and other ports are not modified.

## Rollback

```ini
WW_CONTROLLER_PROFILE=system
```

This retains the system mapping and disables automatic repairs, explicit axis options
and the local controllerdb file. It does not erase settings. To restore automatic
support, use `auto`. No global driver or PortMaster database changes are needed.

## Verification

Check `WW input:` and `Controller 1:` in `log.txt`. A policy proposal is not proof
of activation. After a repair, R2.1 prints `camera bindings verified after reopen`
only after reading back the active mapping and SDL axis bindings. Failure prints
`camera mapping NOT verified`; do not treat it as a working camera. Both `rightx`
and `righty` must be bound in the final `Controller 1:` line. Test horizontal/vertical movement, direction, triggers and the stick-click
button in normal gameplay. A valid mapping alone cannot establish that the physical
stick moves; a stationary/disabled raw axis needs firmware/device diagnosis.

## Face buttons (R2.3)

`WW_FACE_BUTTONS=labels` is now the default, including with older options.conf
files lacking this setting. It maps SDL logical A/B/X/Y to GameCube A/B/X/Y. The
R2.2 frontend instead used SDL A -> GC A, SDL B -> GC X, SDL X -> GC B, SDL Y -> GC Y.
That is a GameCube-position choice, not an incorrect raw button detection.

`WW_FACE_BUTTONS=gamecube` restores that old layout. Only B and X change; A, Y,
sticks, triggers, shoulders, D-pad and Start do not. The camera's
`WW_CONTROLLER_PROFILE=system` opt-out does not select the old face layout: these
are independent settings. Keyboard and scripted inputs already name GC actions
and remain unchanged. This setting cannot infer plastic button labels if a
firmware's SDL mapping names the physical buttons differently.

The supplied R2.2 RG DS log has `a:b1,b:b0,x:b2,y:b3`. Combined with the runtime,
the raw-to-game path was b1 -> A, b0 -> X, b2 -> B, b3 -> Y. After the R2.3 default
it is b1 -> A, b0 -> B, b2 -> X, b3 -> Y. No raw numbers or device name are embedded
in the source correction.

**Remove the R2.2 B/X-compensating override before using R2.3 labels mode.** That
standalone workaround intentionally changes SDL's b/x assignments to cancel the
old code. Keeping both changes would swap the actions twice. Do not delete other
controllers' mappings or camera-only overrides. See R2_3_FACE_BUTTONS.md.

## Optional host menu (R2.4)

With WW_MENU=1, Select opens the small host menu; use Start to pause the game first.
The host menu itself does not pause gameplay and blocks game input while visible.
Settings include C-stick inversion and the face-label/legacy choice; these preferences
are in conf/menu.cfg and apply only while the menu feature is enabled. Existing
raw-axis and mapping-reopen behavior is unchanged. WW_MENU=0 restores the normal
options.conf path. See R2_4_STARLET_AND_MENU.md for hotkeys, settings precedence,
reset/quit safeguards, and the unsupported assumption of a Guide binding on RG DS.
