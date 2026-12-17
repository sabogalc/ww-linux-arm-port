# Changelog

## 0.2.3-r2.3 (2026-12-16)

- WW now opts in to SDL-name face mapping: A/B/X/Y -> GameCube A/B/X/Y.
  R2.2's inherited GameCube-position layout interchanged logical B and X.
- Add WW_FACE_BUTTONS=labels (default) / gamecube (old behavior), startup
  logging, data-only launcher parsing and preserved-options migration defaults.
- Extract Gekko's frontend layout into a shared production helper. Other Gekko
  clients retain their old default unless they explicitly opt in.
- Test all four buttons, combinations, release, reconnect, custom mappings,
  triggers and camera simultaneously through real SDL and production code.
- Provide a separately documented, GUID-scoped R2.2 no-rebuild workaround.
  It must not be combined with R2.3's default face layout.
- No camera lifecycle/policy, clock, save, renderer or performance changes.


## 0.2.2-r2.2 - 2026-12-16

- Seed the normal GameCube CPU timebase from host local calendar time at boot.
  WW saves call OSGetTime directly, so updating only EXI RTC/system-time adjustment
  was not sufficient. Keep monotonic elapsed timing and its 40.5 MHz rate intact;
  leave Wii and deterministic virtual-time initial values unchanged.
- Share checked host-local epoch conversion with EXI RTC; warn and fall back safely
  for an unset/unrepresentable host date. Log host local date/time and timezone.
- Declare cover.png in gameinfo.xml image/thumbnail paths relative to the ports
  root. Preserve user cover files and custom gamelist artwork when installing.
- Add tests linked against actual cpu.cpp, including mock and real host clocks,
  local offsets/DST, leap day, post-2038 dates, overflow, monotonic continuity and
  unchanged virtual-time behavior. Add artwork/installer contract regressions.
- Preserve R2.1 camera implementation byte for byte. No renderer, translated
  instruction, save-format or game-data changes. No images or game content added.

## 0.2.1-r2.1 - 2026-12-16

- Fixed R2 camera regression where SDL added a CRC-specific controller mapping but
  the already-open handle continued using the generic firmware mapping. Reopen
  the same device by instance ID, refresh the owned slot, and verify active camera
  fields and SDL bindings rather than trusting AddMapping success.
- Share the remap/reopen helper with graphics-diagnostic mode. Log the SDL runtime
  version and distinguish proposed, verified and unverified repairs.
- Add real-SDL tests compiling the production input sources, reproducing R2 and
  checking C-stick output, reconnects, mapping preservation and priority refusal.
- Keep hardware-independent policy, title, Docker recipe, saves/settings, rendering
  and CPU translation behavior unchanged. New build identity selects new caches.

## 0.2.0-r2 - 2026-12-15

- Replaced the BananaOS/original-RG-DS whitelist with a native, capability-based
  controller policy, preserving good bindings and adding explicit axis/GUID overrides.
- Imported supplied SDL mappings at editable process-local priority so runtime
  repairs are not silently ignored; applies on controller attach/reconnect.
- Full game title in application/metadata; portable launcher filename. Added a
  data-preserving installer that merges titles, retains other metadata and backs up
  the recognized R1 launcher without leaving a duplicate game entry.
- Kept the user's archived-Bullseye Docker fix and added the tested Podman-style
  wrapper/commands, local image tag and --pull=never.
- Added timed guest profiling options and whole-session peak RSS on normal quit.
  No changes to game timing, CPU translation semantics or rendering quality defaults.
- Rewrote the README with a prominent credits section, architecture/status accuracy,
  AI-use disclosure, component license inventory and public release/source guidance.
- Added controller/SDL priority, installer, metadata and container-wrapper tests.

## R1.1

Launcher-only right-stick completion for the original RG DS on BananaOS, confirmed
working by the user. Incorporated the user's Docker archive-repository correction.

## R1

Initial Gekko/Starlet WW application; bounded RARC/Yaz0 module discovery, disc checker,
source/profile-based caches, graphics probe, PortMaster launcher and ARM64 builder.
