#!/usr/bin/env python3
"""Hash the shipped application/runtime sources; no disc, saves, or caches are inputs."""
from pathlib import Path
import hashlib
import sys

def source_id(root: Path) -> str:
    sha = hashlib.sha256()
    for prefix in ("src", "vendor/gekko", "vendor/starlet"):
        for p in sorted((root / prefix).rglob("*")):
            if p.is_file() and (p.suffix in (".cpp", ".hpp", ".h", ".c", ".S", ".cmake") or p.name == "CMakeLists.txt"):
                sha.update(p.relative_to(root).as_posix().encode() + b"\0")
                sha.update(p.read_bytes())
    for name in ("CMakeLists.txt", "dependencies.json", "tools/build_id.py"):
        sha.update(name.encode() + b"\0" + (root / name).read_bytes())
    return sha.hexdigest()[:24]

if __name__ == "__main__":
    print(source_id(Path(sys.argv[1]).resolve()))
