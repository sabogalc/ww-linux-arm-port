# Review of the supplied R1 and R1.1 hardware logs

Revision 2 engineering notes, 2026-12-15. Inputs: `log.txt` (467 lines) and
`log 2.txt` (504 lines), supplied by the tester. The machine identifies as an
Anbernic RG DS / RK3568, BananaOS 0.7.0, Mali-G52/Panfrost, GLES 3.1. These are
historical R1/R1.1 observations, not an R2 device test. Raw logs are deliberately
not republished in this source archive; the reproducible summary tool is included.

## Confirmed progress

- The second log's controller mapping includes `rightx:a2,righty:a3` (line 52),
  and the tester confirms the camera works. The first mapping omitted those axes.
- Translation-cache validation takes 72 ms (second log, line 48), compared with
  the first log's cold translation of 13,832 functions in 17.5 seconds (line 50).
  Those numbers describe different operations, not a translator speed improvement.
- The second run starts with 298 listed shaders, all cached (line 50). The first
  starts with zero listed shaders. The cache/prebuild path is operating.
- WW's JASystem DSP model and ALSA stereo output initialize (second log, 55-56).
- Both runs end with SIGTERM handled, a memory-card flush message and exit 0.
  That does not independently verify the save's contents or a later reload.

## Highest priority: profile the guest execution path

The second log's busy interval at lines 459-461 reports 23.8 fps, 41.69 ms of guest
thread CPU time per frame, 13.46 ms GX CPU time on its own thread, 15.39 ms GL-thread
CPU time and 0.07 ms guest idle. Other busy intervals are around 26-29 fps with
roughly 34-38 ms guest CPU per frame. At 30 fps the frame budget is about 33.3 ms.

This supports prioritizing guest execution/runtime profiling. It does **not**
prove which function is slow, that the GPU is never limiting, or that one compiler
flag will solve it. GL-thread CPU time is not GPU duration. The process CPU total
adds work from multiple threads; it must not be read as wall-clock frame duration.
The nearly 60 fields/s figure does not mean nearly 60 complete game frames/s.

R2 exposes the existing Gekko guest sampler through WW_PROFILE/WW_PROFILE_FROM,
with a mandatory timed exit so its report is actually emitted. See TESTING.md.
Collect a short, repeatable slow scene before considering optimizations. Preserve
normal guest timing, instruction semantics and game effects. Resolution scaling
can be an A/B diagnostic, but cannot be assumed to fix guest CPU work.

## Shader misses: much less reported, not completely gone

The summary script totals the explicit `unready` reports:

| Counter | First log | Second log |
| --- | ---: | ---: |
| Reported skipped draws while a shader built | 1,007 | 14 |
| Separate skipped-draw reports | 16 | 4 |
| Explicit GL-thread shader-link wait messages | 8 | 0 |

The second reports 1, 1, 10 and 2 skipped draws (lines 75, 79, 489 and 496).
This is consistent with a warmer shader cache, not a performance benefit from
repairing camera input. The runs do not establish identical routes or playtime.
New effects can still require shaders that earlier visits never encountered.
Do not wipe caches casually or copy GPU-specific binary caches between devices.
R2 changes the source/build identity, so its first launch can be cold again; old
cache directories remain intact. No cross-version binary-cache reuse is forced.

## Transition pauses: runtime module translation remains

The second log reports 52 module translations with rounded printed durations
summing to about 2.55 seconds (maximum reported individual duration 0.14 seconds).
The first reports 69, about 3.80 seconds and a maximum of 0.25 seconds. These are
sums of rounded log values, not precise measured total load time.

Lines 221-272 in the second log show translation bursts and a 21.0 fps interval;
that interval has very little drawing and substantial idle time. It should not be
classified as sustained gameplay solely from the fps number. Linked modules can
load at different guest addresses. A persistent REL-code cache would need correct
relocation, lifetime and invalidation handling, not simply reuse by module number.
R2 leaves these semantics unchanged rather than introducing an unvalidated shortcut.

## Other messages

**`Could not restore CRTC`** occurs once in each log. It concerns display state and
is nonfatal in these runs: boot and gameplay continue afterward. There is not enough
information to identify the originating process or prove a fix. Keep it visible;
investigate firmware/KMS/SDL teardown if display restoration is actually broken.
R2 does not suppress it or bundle replacement graphics drivers.

**DSP initialization fallback** is followed immediately by recognition of the
supported WW DSP microcode. This startup sequence alone is not evidence of broken
audio. Actual silence, crackles or drift need an audible symptom and matching logs.

**Memory**: the first log's 128 MiB is a translation-time high-water mark, not a
whole-session ceiling. Neither old log establishes a leak or long-session stability.
R2 adds a normal-exit process peak-RSS message (Linux ru_maxrss in KiB converted to
MiB). A peak is not current memory or a time series, and a hard SIGKILL cannot emit it.

**Initial 53-59 fps** intervals have approximately one GL draw per frame, before the
later 30 fps sections. They are not evidence of sustained 60 fps gameplay.

## Scope of this revision

Controller policy, naming/metadata, build/install tools, provenance/documentation,
a sampler option and one memory diagnostic changed. The CPU translator's instruction
semantics, rendering defaults, audio models, frame timing and module cache behavior
were not retuned. Performance fixes should follow measurements rather than being
mixed into an input/documentation update.

Reproduce the counters on your computer:

```sh
python3 tools/summarize_log.py /path/to/log.txt /path/to/'log 2.txt'
```

The sanitized numeric output used here is in validation/r2/log-summary.json. No
scene names, complete playthrough, Picto Box correctness, or performance on a second
device can be established from these logs alone.
