# R2.4.1: clean launcher and Select menu default

## What is known about the launch error

Reported symptom: the game did not open and the shell reported
`line 2: rcS:: command not found`.

We reopened the exact R2.4 source ZIP: its ZIP CRC and all 603 manifest entries
match. The launcher begins with a Bash shebang and a comment on line 2, and contains
no `rcS:` command. The installed failing launcher/full R2.4 failure log was not
provided. Therefore we have NOT established a Starlet failure or identified the
exact file that produced the reported command.

A changed/incorrect launcher, one of the firmware helpers it sources, or a text
file copied in place of an executable are possible explanations, not conclusions.
Do not install an `rcS:` command, edit /etc/init.d/rcS, or suppress the message globally.

This update supplies a clean replacement and logs the launcher path and each
important startup phase. It checks that the game file begins with ELF magic before
running it, so a text/log/error-page file is not interpreted by Bash as game code.
This is a lightweight file-type check; build-time ELF/architecture checks remain
in the packager. It cannot fix a separate damaged firmware helper automatically.

## Installed R2.4: no rebuild required

1. Fully exit the port. Back up the existing launcher by renaming it with a `.bak`
   suffix, not another name ending in `.sh`.
2. Extract `ww-portmaster-r2.4.1-launcher-fix.zip` into the handheld's **ports**
   directory. Replace `The Legend of Zelda - The Wind Waker.sh`. Do not delete or
   replace the entire `ww-portmaster` data directory. The ZIP contains a launcher
   and these instructions, not an executable or full game installation.
3. Keep your already built R2.4 `ww-portmaster/ww-port.aarch64` and its companion
   files. Start the game again. No disc preparation or cache deletion is needed.

On the reported installation, the replacement launcher belongs at:

```text
/data/roms/ports/The Legend of Zelda - The Wind Waker.sh
```

The logs remain at `ww-portmaster/log.txt` and `ww-portmaster/logs/run-*.txt`.
The launcher prints `WW launcher r2.4.1: starting`; an unrecompiled executable still
identifies itself as 0.2.4-r2.4. This mixed label is intentional and supported.

## Menu on by default, Select alone

On the first R2.4.1 launch only, the launcher ensures:

```ini
WW_MENU=1
WW_MENU_HOTKEY=select
```

If old menu settings require changing, it backs up options.conf to a unique
`options.conf.pre-r2.4.1.*` file and changes only those two keys atomically.
A `conf/menu-defaults-r2.4.1.applied` marker prevents repeated changes. Saves,
controller mappings, artwork, caches, game files, other options and menu.cfg stay
untouched. If the migration cannot be written safely it stops with a diagnostic.

After this first launch, editing WW_MENU=0 disables the menu and stays disabled.
A later explicit different hotkey also remains supported. Missing options continue
to use menu-on/Select defaults. No Home/Anbernic input is required.

**Pause in-game with Start first, then press Select. The host menu still does not
pause the guest runtime.** Select closes it again; D-pad navigates, A confirms and
B goes back. Settings, confirmed Restart Game and confirmed Quit to Ports are
available. Restart/Quit flush existing memory-card writes but do NOT perform an
in-game save. Save normally before quitting or restarting.

## Full source

The complete source is `ww-portmaster-r2.4.1-source.zip`. The original Dockerfile
and vendor snapshots are unchanged. From the extracted source directory:

```sh
podman build --platform linux/arm64 \
  -t localhost/ww-portmaster:r2.4.1 -f docker/Dockerfile .
podman run --rm --pull=never --platform linux/arm64 \
  -e JOBS=2 -v "$PWD:/src" localhost/ww-portmaster:r2.4.1
```

Expected successful-build package: `dist/ww-portmaster-r2.4.1.zip`.
A compatible existing R2.4 builder image can be reused from the new source directory.
The full game has NOT been built for ARM or run on the handheld in this update's
validation. The launcher-only route avoids rebuilding/retranslating for these changes.

## If launch still fails

Send the actual installed `.sh` file plus the fresh log. If no `WW launcher r2.4.1:
starting` line appears, include the full error including its file path, and the
frontend's launch log. An older successful R2.2 log does not establish the cause
of this R2.4 startup failure. Never include the disc image or game caches.
