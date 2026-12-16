# R2.2: handheld calendar and local cover artwork

This is a full source update to R2.1. The user confirmed R2.1 camera controls work;
those controller files are unchanged. R2.2 has host test coverage but has not been
fully built for ARM64 or run on a handheld in this environment.

## Why the save date was January 1, 2000

In R2.1, `vendor/gekko/runtime/src/cpu.cpp` initialized the guest CPU timebase with
`set_timebase(0)`. The EXI real-time-clock device already consulted host local time,
but WW records save dates using `OSGetTime()`, which reads the CPU timebase directly.
The game's calendar conversion interprets zero as January 1, 2000. Patching only
the real-time-clock device or the OS system-time adjustment would miss this path.

R2.2 samples the handheld's CLOCK_REALTIME and local timezone at normal GameCube
boot, converts that local calendar to GameCube's epoch and tick rate, and seeds the
CPU timebase once. After that, the existing CLOCK_MONOTONIC elapsed clock and
40.5 MHz GameCube tick rate remain in use. A mid-session wall-clock correction does
not jump the guest timer. Wii and virtual-time headless defaults remain unchanged.
The shared epoch conversion checks unset/pre-2000 clocks and integer bounds.

This uses the handheld's current clock, not the build computer's clock, the ISO
file timestamp, the kernel build date, or a hardcoded date. No network request,
sudo command, firmware modification or memory-card rewrite is performed.

### Build and test

Build the new source with the existing Podman recipe in BUILD.md. The output is
`dist/ww-portmaster-r2.2.zip`. Install after backing up saves. The launcher and
runtime now log, respectively:

```text
Host local clock: <the handheld's date, time, timezone and offset>
clock: GameCube timebase seeded from host local time <local time>; RTC <seconds> seconds; 40500000 Hz
```

Check those values, load your save, make a normal in-game save, exit, and reload.
Already-written dates are not retroactively fixed just by installing a new binary.
You do not need to start a new game or erase saves/caches. A changed build identity
can still trigger normal code translation and shader warmup on the first run.

Set the system clock and timezone correctly before launch. The port cannot infer
a real date from an unset offline device. The timezone is Linux's configured local
timezone (including a valid inherited TZ variable); no location is hardcoded.
The sampled offset includes daylight saving at launch. Restart after changing the
clock/timezone, crossing a daylight-saving change, or a long suspend to resync.
It is a boot-time calendar initialization, not continuous wall-clock synchronization;
the existing monotonic clock does not include time spent in system suspend.

An invalid clock produces a warning and the epoch fallback rather than a wrapped
future date. That fallback is a diagnostic, not a substitute for setting the clock.

## Why cover.png was not displayed

R2.1's gameinfo.xml supplied a launcher path/title but no image/thumbnail fields.
BananaOS v0.7.0 reads these fields from the ports-root gamelist.xml and per-port
gameinfo.xml. Paths in both are relative to the ports root, including when the XML
itself resides inside ww-portmaster. Merely having a PNG there does not declare it.

R2.2's `packaging/ww-portmaster/gameinfo.xml` adds:

```xml
<image>./ww-portmaster/cover.png</image>
<thumbnail>./ww-portmaster/cover.png</thumbnail>
```

### Immediate artwork fix: no rebuild

Exit/restart the library frontend around this change. Back up your existing
`ports/ww-portmaster/gameinfo.xml`, then replace it with the supplied XML.
Keep your PNG at `ports/ww-portmaster/cover.png` (exact lowercase name).
On the user's reported install these files are:

```text
/data/roms/ports/ww-portmaster/gameinfo.xml
/data/roms/ports/ww-portmaster/cover.png
```

The launcher remains `ports/The Legend of Zelda - The Wind Waker.sh`.
Restart BananaUI or rescan its library. Do not replace the whole ports directory or
ports/gamelist.xml. No binary, settings, save or cache changes are needed for art.
Alternatively add the two fields inside this game's existing `<game>` block.

BananaOS preserves a user's explicit gamelist image/thumbnail instead of applying
the per-port fallback. If its ports-root gamelist.xml has an old image/thumbnail
for this launcher, back it up and update those fields to the path above, or remove
only those fields so the per-port fallback can apply. A title-only gamelist entry
is not a problem. Other frontends can require their own gamelist/rescan steps.

The new installer fills empty artwork fields without replacing custom choices and
preserves existing cover.png/cover.jpg/cover.jpeg files across updates. It does not
convert a JPEG into PNG or check the image decoder; use a genuine readable PNG.
No artwork was supplied with this request and none is bundled with the source.

## Files changed and tests

Runtime: `vendor/gekko/runtime/src/cpu.cpp`, `vendor/gekko/runtime/src/exi.cpp`,
and the new `runtime/include/gcrt/host_clock.hpp`. Packaging: gameinfo.xml,
installer preservation rules, launcher clock diagnostic, version/build metadata.
Tests: production CPU clock regression and artwork metadata/install contracts.
See validation/r2.2/RESULTS.md for exact results and limitations.

## Inspected external references

These are interface/behavior references; their game/frontend source is not copied
into the port. Existing source licenses and notices remain unchanged.

- WW saves: https://github.com/zeldaret/tww/blob/main/src/d/d_save.cpp
  (`dSv_info_c::memory_to_card`, `setDateIpl(OSGetTime())`).
- WW save header: https://github.com/zeldaret/tww/blob/main/src/m_Do/m_Do_MemCardRWmng.cpp
  (`mDoMemCdRWm_BuildHeader`, OSGetTime/OSTicksToCalendarTime).
- SDK timebase/calendar: https://github.com/zeldaret/tww/blob/main/libs/dolphin/src/os/OSTime.c
  (direct mftb, system-time adjustment and 2000 calendar bias).
- Matching BananaOS tag: https://github.com/Bananalinux/BananaLinux/blob/v0.7.0/ui/src/library.cpp
  (`readGamelistFile` / `readGamelist`, art paths and fallback precedence).
- Upstream metadata test: https://github.com/Bananalinux/BananaLinux/blob/v0.7.0/ui/tests/portmaster-art-test.cpp
  (port gameinfo cover resolution and user gamelist override cases).
