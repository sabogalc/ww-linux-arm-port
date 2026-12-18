#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Install to a mounted ports directory, preserving user data and merging game metadata.
Exit the handheld frontend first. --gamelist overrides its metadata path.
"""
import argparse
from datetime import datetime, timezone
from pathlib import Path, PurePosixPath
import os
import shutil
import stat
import tempfile
import xml.etree.ElementTree as ET
import zipfile
TITLE='The Legend of Zelda: The Wind Waker'
LAUNCHER='The Legend of Zelda - The Wind Waker.sh'
OLD_LAUNCHER='Wind Waker R1.sh'
PORT='ww-portmaster'

def merged_metadata(path:Path)->bytes:
    if path.exists():
        if path.stat().st_size>32*1024*1024:raise ValueError('gamelist is unexpectedly large; inspect it manually')
        raw=path.read_bytes()
        if b'<!DOCTYPE' in raw.upper() or b'<!ENTITY' in raw.upper():raise ValueError('Refusing XML with entity/doctype declarations')
        parser=ET.XMLParser(target=ET.TreeBuilder(insert_comments=True))
        root=ET.fromstring(raw,parser=parser)
        if root.tag!='gameList':raise ValueError('Expected <gameList> in '+str(path))
    else:root=ET.Element('gameList')
    matches=[]
    for game in root.findall('game'):
        value=(game.findtext('path') or '').replace('\\','/')
        # Match only the launchers in this ports directory, not similarly named games in other subfolders.
        if value in (LAUNCHER,'./'+LAUNCHER,OLD_LAUNCHER,'./'+OLD_LAUNCHER):matches.append(game)
    game=matches[0] if matches else ET.SubElement(root,'game')
    for duplicate in matches[1:]:
        for child in duplicate:
            if game.find(child.tag) is None:game.append(child)
        root.remove(duplicate)
    for key,value in [('path','./'+LAUNCHER),('name',TITLE)]:
        child=game.find(key)
        if child is None:child=ET.SubElement(game,key)
        child.text=value
    if game.find('desc') is None:ET.SubElement(game,'desc').text='Unofficial Linux ARM Gekko/Starlet port. Requires your own USA revision 0 disc.'
    # Artwork paths are relative to the ports root, not this port's directory.
    # Preserve a user's existing image/thumbnail selection; fill an empty pair.
    if not (game.findtext('image') or '').strip() and not (game.findtext('thumbnail') or '').strip():
        for key in ('image', 'thumbnail'):
            child = game.find(key)
            if child is None: child = ET.SubElement(game, key)
            child.text = './ww-portmaster/cover.png'
    ET.indent(root,space='  ')
    return ET.tostring(root,encoding='utf-8',xml_declaration=True)+b'\n'

def atomic_write(path:Path,data:bytes,mode=None):
    path.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=path.parent,delete=False,prefix='.'+path.name+'.') as f:
        temp=Path(f.name);f.write(data);f.flush();os.fsync(f.fileno())
    try:
        if mode is not None:temp.chmod(mode)
        temp.replace(path)
    finally:temp.unlink(missing_ok=True)

def install(package:Path,ports:Path,gamelist=None):
    ports=ports.resolve()
    if not ports.is_dir():raise ValueError('The selected ports directory does not exist')
    gamelist=Path(gamelist) if gamelist else ports/'gamelist.xml'
    if gamelist.is_symlink():raise ValueError('Select the real gamelist path, not a symlink')
    metadata=merged_metadata(gamelist) # Validate before changing any installed file.
    with zipfile.ZipFile(package) as z:
        entries=[]
        for info in z.infolist():
            if info.is_dir():continue
            p=PurePosixPath(info.filename)
            if p.is_absolute() or '..' in p.parts or '\\' in info.filename or not p.parts:raise ValueError('Unsafe archive path')
            if p.parts[0] not in (LAUNCHER,PORT):raise ValueError('Not a WW install package: '+info.filename)
            if stat.S_ISLNK(info.external_attr>>16):raise ValueError('Archive symlinks are not allowed')
            target=ports.joinpath(*p.parts)
            if target.is_symlink() or not target.resolve().is_relative_to(ports):raise ValueError('Target escapes ports directory')
            if info.file_size>256*1024*1024:raise ValueError('Unexpectedly large package file')
            if len(p.parts)>1 and p.parts[1] in ('saves','cache','logs','controllerdb.txt'):raise ValueError('Package includes user-owned data')
            if len(p.parts)>1 and p.parts[1]=='gamefiles' and p.name!='README.txt':raise ValueError('Package includes game data')
            entries.append((info,target))
        names={i.filename for i,_ in entries}
        if LAUNCHER not in names or PORT+'/ww-port.aarch64' not in names:raise ValueError('Incomplete game package')
        # Read all ZIP CRCs before writes (without loading all data into memory).
        bad=z.testzip()
        if bad:raise ValueError('Corrupt ZIP member: '+bad)
        stamp=datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%S.%fZ')
        if gamelist.exists():shutil.copy2(gamelist,gamelist.with_name(gamelist.name+'.ww-r2-backup-'+stamp))
        for info,target in entries:
            if target.parent == ports / PORT and target.name.lower() in ('cover.png', 'cover.jpg', 'cover.jpeg') and target.exists():
                continue # User artwork survives package updates.
            if target==ports/PORT/'options.conf' and target.exists():
                atomic_write(target.with_name('options.conf.r2-default'),z.read(info));continue
            atomic_write(target,z.read(info),0o755 if info.filename.endswith(('.sh','.aarch64')) else 0o644)
        old=ports/OLD_LAUNCHER
        if old.is_file() and not old.is_symlink():
            text=old.read_text(errors='replace')
            if 'ww-portmaster' in text and 'WW_PORT_DIR' in text:
                # Preserve it without a .sh suffix so it stops appearing as a second game.
                old.rename(old.with_name(old.name+'.ww-r2-backup-'+stamp))
        atomic_write(gamelist,metadata)
    return gamelist
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--ports',type=Path,required=True)
    p.add_argument('--package',type=Path,default=Path(__file__).resolve().parents[1]/'dist/ww-portmaster-r2.4.1.zip')
    p.add_argument('--gamelist',type=Path)
    a=p.parse_args()
    try:
        print('Installed; title metadata:',install(a.package,a.ports,a.gamelist))
        print('Restart/reload the frontend. Saves, caches, game files and existing options were preserved.')
    except (OSError,ValueError,zipfile.BadZipFile,ET.ParseError) as exc:p.exit(1,f'Install failed: {exc}\n')
