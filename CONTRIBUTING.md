# Contributing

Keep a reproducible source revision, describe why a change is needed, and separate
correctness changes from performance experiments. Preserve the GPLv3 and component
notices, mark modified upstream files, and update THIRD_PARTY.md when adding code.

Use synthetic tests without commercial game bytes. Run tools/test-host.sh, sanitizer
tests and a complete ARM64 build. Hardware reports should name the device, firmware,
GPU/SDL version, settings and scene. Label user reports separately from reproduced
results. Do not commit discs, translated code, saves, copyrighted screenshots taken
from someone else, or private logs. Include only screenshots you are entitled to share.

Controller changes must preserve valid mappings and not steal analog triggers.
Test four-axis, six-axis, single-stick and partially mapped devices, process-local
mapping priority, reconnect, explicit overrides and rollback. Do not maintain a
firmware/model whitelist when capabilities or an explicit user mapping suffice.

This project's port-layer work is AI-assisted. Disclose assistance honestly; upstream
work keeps its authorship. Report limitations of a test rather than presenting a
mock process or a virtual controller as physical-hardware gameplay validation.
