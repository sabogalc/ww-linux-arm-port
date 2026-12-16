#!/usr/bin/env python3
"""Inspect, never execute, the built ELF. Fail instead of advertising a false ABI floor."""
from pathlib import Path
import argparse
import json
import re
import struct
import subprocess

def require_aarch64(path: Path) -> None:
    header = path.read_bytes()[:64]
    if len(header) < 64 or header[:4] != b"\x7fELF":
        raise ValueError(f"{path}: not an ELF executable")
    if header[4] != 2 or header[5] != 1 or struct.unpack_from("<H", header, 18)[0] != 183:
        raise ValueError(f"{path}: expected little-endian ELF64 AArch64")
    if struct.unpack_from("<H", header, 16)[0] not in (2, 3):
        raise ValueError(f"{path}: expected an executable or PIE")

def version_tuple(value: str):
    return tuple(int(p) for p in value.split("."))

def audit(path: Path, maximum: str = "2.31") -> dict:
    require_aarch64(path)
    def readelf(*args):
        return subprocess.run(["readelf", *args, str(path)], check=True, text=True,
                              stdout=subprocess.PIPE, stderr=subprocess.PIPE).stdout
    versions = readelf("--version-info")
    needed = re.findall(r"Shared library: \[([^\]]+)\]", readelf("-d"))
    glibc = sorted(set(re.findall(r"Name: GLIBC_([0-9.]+)", versions)), key=version_tuple)
    if not glibc:
        raise ValueError(f"{path}: no glibc requirements found; unexpected binary for this package")
    if version_tuple(glibc[-1]) > version_tuple(maximum):
        raise ValueError(f"{path}: requires glibc {glibc[-1]}, above {maximum}; rebuild in the documented older ARM64 builder")
    if any(n.startswith(("libstdc++.so", "libgcc_s.so", "libzstd.so")) for n in needed):
        raise ValueError(f"{path}: C++/GCC/zstd was not linked statically: {needed}")
    return {"file": path.name, "machine": "AArch64", "minimum_glibc": glibc[-1],
            "needed_shared_libraries": needed, "symbol_versions": glibc}

if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("binary", type=Path)
    p.add_argument("--maximum-glibc", default="2.31")
    a = p.parse_args()
    try:
        print(json.dumps(audit(a.binary, a.maximum_glibc), indent=2))
    except (OSError, ValueError, subprocess.SubprocessError) as e:
        p.exit(1, f"ELF audit failed: {e}\n")
