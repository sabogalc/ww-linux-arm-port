# Upstream modifications

The vendored files **already contain these changes**. Do not apply patches again.
No source is fetched at build time; exact dependency pins are in dependencies.json.

The current cumulative patches are:

- `gekko-r2.4.patch`, against Gekko `9b487ec4915cb4ff54101834b9f447209d6c1dbc`:
  module discovery, build compatibility, cache identity, controller callback,
  diagnostic/profiling work, host-local clock, face-button helper and optional
  host-menu integration. Gekko's pin is unchanged.
- `starlet-v0.5.0-ww.patch`, against Starlet **0.5.0 / 9235dd0**: system-static zstd
  and our controller callback/reopen/readback changes. Do not apply this to the old
  96c9ace snapshot and assume it upgrades the renderer; the complete 0.5.0 source
  is included separately in vendor/starlet.

These reconstruct the vendor trees byte for byte; see
`validation/r2.4/patch-verification.json`. Original license texts remain unchanged.
The new original menu implementation lives in `src/ww_menu*`, not inside Starlet;
the Gekko patch calls it only when WW_HOST_MENU is defined by the WW CMake target.

Older cumulative patches remain solely for historical review. Do not stack them
on top of one another. R2.1/R2.3 review diffs describe historical input fixes.
MODIFICATIONS.md and THIRD_PARTY.md retain provenance, scope and licensing details.
