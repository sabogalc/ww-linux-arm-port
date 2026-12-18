#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Create the matching source archive without game data, caches or build products."""
from pathlib import Path
import argparse
import hashlib
import zipfile

ROOT_FILES={'CMakeLists.txt','LICENSE','dependencies.json','.gitignore','.dockerignore','SOURCE-MANIFEST.sha256'}
DIRECTORIES={'src','vendor','tools','tests','docker','packaging','patches','docs','licenses','validation','dependency-sources'}
BLOCKED_DIRS={'build','dist','.git','__pycache__','saves','cache','logs','gamefiles'}
BLOCKED_SUFFIXES={'.dol','.rel','.elf','.iso','.gcm','.rvz','.ciso','.wia','.gcbe','.raw','.so','.a','.o','.pyc','.profraw','.profdata','.aarch64'}
def source_files(root):
    for p in sorted(root.rglob('*')):
        if not p.is_file():continue
        rel=p.relative_to(root)
        if p.is_symlink():raise ValueError('Source archive does not accept symlinks: '+str(rel))
        if any(x in BLOCKED_DIRS for x in rel.parts):
            if rel.as_posix()!='packaging/ww-portmaster/gamefiles/README.txt':continue
        if p.suffix.lower() in BLOCKED_SUFFIXES:continue
        if len(rel.parts)==1:
            if p.name not in ROOT_FILES and p.suffix!='.md':continue
        elif rel.parts[0] not in DIRECTORIES:continue
        yield p

def create_source_archive(root:Path,output:Path)->Path:
    root=root.resolve();output=output.resolve();output.parent.mkdir(parents=True,exist_ok=True)
    # Refresh the manifest on every build/release-source collection. The manifest
    # excludes itself; hashes cover the exact source bytes in this archive.
    entries=[p for p in source_files(root) if p.name!='SOURCE-MANIFEST.sha256']
    manifest=''.join(hashlib.sha256(p.read_bytes()).hexdigest()+'  '+p.relative_to(root).as_posix()+'\n' for p in entries)
    (root/'SOURCE-MANIFEST.sha256').write_text(manifest)
    temporary=output.with_suffix('.tmp')
    with zipfile.ZipFile(temporary,'w',zipfile.ZIP_DEFLATED,compresslevel=9) as z:
        for p in source_files(root):z.write(p,'ww-portmaster-r2.4.1/'+p.relative_to(root).as_posix())
    temporary.replace(output);return output
if __name__=='__main__':
    ap=argparse.ArgumentParser(description=__doc__);ap.add_argument('output',type=Path,nargs='?',default=Path('dist/ww-portmaster-r2.4.1-source.zip'))
    args=ap.parse_args();print(create_source_archive(Path(__file__).resolve().parents[1],args.output))
