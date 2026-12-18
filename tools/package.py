#!/usr/bin/env python3
"""Package explicit build outputs only; never copy a working installation's game or saves."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import tempfile
import zipfile
from elf_audit import audit, version_tuple
from source_archive import create_source_archive
from launcher_check import validate_launcher

def package(build: Path, output: Path) -> Path:
    root = Path(__file__).resolve().parents[1]
    build, output = build.resolve(), output.resolve()
    launcher_sha256 = validate_launcher(root / "packaging/The Legend of Zelda - The Wind Waker.sh")
    required = [build / "ww-port", build / "ww-disc-check"]
    for p in required:
        if not p.is_file():
            raise ValueError(f"Missing {p}; build the ARM64 game target first")
    audits = [audit(p) for p in required]
    build_id = (build / "BUILD-ID.txt").read_text().strip()
    if len(build_id) != 24 or not all(c in "0123456789abcdef" for c in build_id):
        raise ValueError("Missing/invalid source build identity")
    output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="ww-package-", dir=output) as tmp:
        stage = Path(tmp)
        shutil.copy2(root / "packaging/The Legend of Zelda - The Wind Waker.sh", stage / "The Legend of Zelda - The Wind Waker.sh")
        port = stage / "ww-portmaster"
        shutil.copytree(root / "packaging/ww-portmaster", port)
        for p in required:
            destination = port / (p.name + ".aarch64")
            shutil.copy2(p, destination)
            destination.chmod(0o755)
        (stage / "The Legend of Zelda - The Wind Waker.sh").chmod(0o755)
        # Retain symbols in this revision to make crash addresses more useful. No strip-at-all-costs release optimization.
        licenses = port / "licenses"; licenses.mkdir()
        shutil.copy2(root / "LICENSE", licenses / "LICENSE.ww-portmaster.txt")
        for dependency in ("gekko", "starlet"):
            shutil.copy2(root / "vendor" / dependency / "LICENSE", licenses / f"LICENSE.{dependency}.txt")
        zstd_notice = Path("/usr/share/doc/libzstd-dev/copyright")
        if not zstd_notice.is_file():
            raise ValueError("Static zstd license record missing; package inside the documented Debian ARM64 builder")
        shutil.copy2(zstd_notice, licenses / "COPYRIGHT.system-zstd.txt")
        shutil.copytree(root / "licenses", licenses / "additional")
        compiler_major = subprocess.check_output(["g++", "-dumpversion"], text=True).strip().split(".")[0]
        gcc_notice = Path(f"/usr/share/doc/gcc-{compiler_major}-base/copyright")
        if not gcc_notice.is_file():
            raise ValueError("Compiler runtime copyright record missing: " + str(gcc_notice))
        shutil.copy2(gcc_notice, licenses / "COPYRIGHT.compiler-runtime.txt")
        for name in ("TESTING.md", "THIRD_PARTY.md", "BUILD.md", "CHANGELOG.md"):
            shutil.copy2(root / name, port / name)
        shutil.copytree(root / "docs", port / "docs")
        (port / "VERSION").write_text(f"The Legend of Zelda: The Wind Waker - Linux ARM 0.2.4-r2.4.1 / {build_id}\n")
        try:
            packages = subprocess.run(["dpkg-query", "-W", "-f=${Package}\t${Version}\t${Architecture}\n",
                                       "libc6", "g++", "libsdl2-dev", "libgles2-mesa-dev", "libzstd-dev"],
                                      check=True, capture_output=True, text=True).stdout
        except (OSError, subprocess.SubprocessError) as exc:
            raise ValueError(f"Could not record builder dependency versions: {exc}") from exc
        manifest = {"revision": "0.2.4-r2.4.1", "launcher_revision": "r2.4.1", "build_id": build_id,
                    "dependencies": json.loads((root / "dependencies.json").read_text()),
                    "launcher_sha256": launcher_sha256, "elf_audits": audits, "builder_packages": packages,
                    "this_build_hardware_tested": False, "prior_r1_hardware_report": "RG DS / BananaOS; user reported working camera after r1.1", "prior_r2_hardware_report": "RG DS / BananaOS; fresh R2 camera mapping activation failed; user confirmed r2.1 camera fix on RG DS / BananaOS", "minimum_gles": "3.1", "license": "GPL-3.0-only (project); retained component licenses in licenses/", "project_source_archive": "ww-portmaster-r2.4.1-source.zip", "files": {}}
        for p in sorted(port.rglob("*")):
            if p.is_file():
                manifest["files"][p.relative_to(port).as_posix()] = hashlib.sha256(p.read_bytes()).hexdigest()
        (port / "BUILD-MANIFEST.json").write_text(json.dumps(manifest, indent=2) + "\n")
        minimum = max((a["minimum_glibc"] for a in audits), key=version_tuple)
        metadata = {"version": 4, "name": "ww-portmaster-r2.4.1.zip",
                    "items": ["The Legend of Zelda - The Wind Waker.sh", "ww-portmaster"], "items_opt": [],
                    "attr": {"title": "The Legend of Zelda: The Wind Waker", "porter": ["WW prototype contributors"],
                             "desc": "Unofficial Linux ARM Gekko/Starlet port with device-independent controller support. Requires AArch64 Linux and GLES 3.1. This build needs device testing.",
                             "inst": "Copy your own original USA GZLE01 rev 0 ISO/GCM/RVZ into ww-portmaster/gamefiles; read TESTING.md.",
                             "genres": ["action", "adventure"], "rtr": False, "exp": True, "runtime": [],
                             "store": [], "availability": "paid", "reqs": [], "arch": ["aarch64"],
                             "min_glibc": minimum}}
        (port / "port.json").write_text(json.dumps(metadata, indent=2) + "\n")
        archive = output / "ww-portmaster-r2.4.1.zip"
        temporary_archive = stage / "output.zip"
        with zipfile.ZipFile(temporary_archive, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=9) as z:
            for p in sorted(stage.rglob("*")):
                if p.is_file() and p != temporary_archive:
                    z.write(p, p.relative_to(stage).as_posix())
        temporary_archive.replace(archive)
    create_source_archive(root, output / "ww-portmaster-r2.4.1-source.zip")
    return archive

if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("build", type=Path)
    p.add_argument("output", type=Path, nargs="?", default=Path("dist"))
    a = p.parse_args()
    try:
        print(package(a.build, a.output))
    except (OSError, ValueError, subprocess.SubprocessError) as exc:
        p.exit(1, f"Packaging failed: {exc}\n")
