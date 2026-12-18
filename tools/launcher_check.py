#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Reject damaged launcher inputs before building an install ZIP."""
from pathlib import Path
import subprocess

def validate_launcher(path: Path) -> str:
    import hashlib
    raw = path.read_bytes()
    if not raw.startswith(b"#!/usr/bin/env bash\n# WW launcher r2.4.1;"):
        raise ValueError("Launcher header does not match the r2.4.1 source: " + str(path))
    if b"\r" in raw or b"\x00" in raw:
        raise ValueError("Launcher must be LF text without NUL bytes: " + str(path))
    if any(line.lstrip().startswith(b"rcS:") for line in raw.splitlines()):
        raise ValueError("Launcher contains boot-log text (rcS:): " + str(path))
    subprocess.run(["bash", "-n", str(path)], check=True, capture_output=True)
    return hashlib.sha256(raw).hexdigest()
