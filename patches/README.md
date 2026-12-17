# Upstream modifications

The vendored files **already contain these changes**. Do not apply patches again.
No source is fetched at build time; dependency pins remain in dependencies.json.

Current cumulative patches against the original uploaded ZIPs:

- `gekko-r2.3.patch`: R1 archive/module-discovery, cache identity,
  GLES checks, render-divisor and compiler-compatibility work, then R2's controller
  policy callback and Linux whole-session peak-RSS exit message, plus R2.2 host-local
  calendar initialization and checked EXI RTC conversion, plus R2.3's opt-in SDL-name
  face-button policy and shared frontend mapping helper.
- `starlet-r2.1.patch`: R1 system-static-zstd build option, R2 controller mapping
  callback, and R2.1 remap/reopen/readback verification shared with diagnose mode.

These two patches reconstruct the current vendor trees byte for byte. Original
LICENSE files are unchanged. See validation/r2.3/patch-verification.json.

`r2-to-r2.1-input-review.patch` isolates the actual input correction across the
port and Starlet sources, relative to R2, for review. It is also already applied.
It does not include release versioning/docs/tests. Historical r1/r2 diffs remain
for review; do not stack cumulative patches. MODIFICATIONS.md records changes.

`r2.2-to-r2.3-face-review.patch` isolates the face-button implementation change
from the R2.2 tree. It is already applied; release docs/options/tests are separate.
