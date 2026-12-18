# SPDX-License-Identifier: GPL-3.0-only
from pathlib import Path
import importlib.util
import os
import subprocess
import tempfile
import unittest
import xml.etree.ElementTree as ET
import zipfile
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('installer',ROOT/'tools/install.py')
installer=importlib.util.module_from_spec(spec);spec.loader.exec_module(installer)
class InstallTests(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory();self.root=Path(self.tmp.name)
        self.ports=self.root/'ports with spaces';self.ports.mkdir()
        self.port=self.ports/'ww-portmaster';self.port.mkdir()
        (self.port/'saves').mkdir();(self.port/'saves/memcard-a.raw').write_bytes(b'SAVE')
        (self.port/'cache').mkdir();(self.port/'cache/keep').write_bytes(b'CACHE')
        (self.port/'gamefiles').mkdir();(self.port/'gamefiles/user.iso').write_bytes(b'PRIVATE')
        (self.port/'options.conf').write_text('WW_RENDER_DIVISOR=2\n')
        (self.ports/installer.OLD_LAUNCHER).write_text('ww-portmaster WW_PORT_DIR')
        self.gamelist=self.ports/'gamelist.xml'
        self.gamelist.write_text('<gameList><!--keep--><game><path>./Other.sh</path><name>Other</name></game><game><path>./Wind Waker R1.sh</path><name>Old</name><playcount>7</playcount><favorite>true</favorite></game></gameList>')
        self.package=self.root/'port.zip'
        with zipfile.ZipFile(self.package,'w') as z:
            z.writestr(installer.LAUNCHER,'#!/bin/sh\n')
            z.writestr('ww-portmaster/ww-port.aarch64',b'TEST ONLY, NOT A BINARY')
            z.writestr('ww-portmaster/options.conf','WW_RENDER_DIVISOR=1\n')
    def tearDown(self):self.tmp.cleanup()
    def test_install_preserves_data_and_merges_title(self):
        installer.install(self.package,self.ports)
        root=ET.parse(self.gamelist).getroot()
        games=root.findall('game');self.assertEqual(len(games),2)
        self.assertEqual(games[0].findtext('name'),'Other')
        self.assertEqual(games[1].findtext('name'),installer.TITLE)
        self.assertEqual(games[1].findtext('playcount'),'7')
        self.assertEqual(games[1].findtext('favorite'),'true')
        self.assertIn('<!--keep-->',self.gamelist.read_text())
        self.assertEqual((self.port/'saves/memcard-a.raw').read_bytes(),b'SAVE')
        self.assertEqual((self.port/'cache/keep').read_bytes(),b'CACHE')
        self.assertEqual((self.port/'gamefiles/user.iso').read_bytes(),b'PRIVATE')
        self.assertEqual((self.port/'options.conf').read_text(),'WW_RENDER_DIVISOR=2\n')
        self.assertTrue((self.port/'options.conf.r2-default').is_file())
        self.assertFalse((self.ports/installer.OLD_LAUNCHER).exists())
        self.assertEqual(len(list(self.ports.glob('gamelist.xml.ww-r2-backup-*'))),1)
    def test_reinstall_no_duplicate_entry(self):
        installer.install(self.package,self.ports);installer.install(self.package,self.ports)
        self.assertEqual(len(ET.parse(self.gamelist).getroot().findall('game')),2)
    def test_bad_xml_changes_nothing(self):
        self.gamelist.write_text('not xml')
        with self.assertRaises(ET.ParseError):installer.install(self.package,self.ports)
        self.assertFalse((self.ports/installer.LAUNCHER).exists())
    def test_reject_traversal(self):
        with zipfile.ZipFile(self.package,'a') as z:z.writestr('../bad','BAD')
        with self.assertRaises(ValueError):installer.install(self.package,self.ports)
        self.assertFalse((self.root/'bad').exists())
    def test_reject_game_content(self):
        with zipfile.ZipFile(self.package,'a') as z:z.writestr('ww-portmaster/gamefiles/not-allowed.iso','BAD')
        with self.assertRaises(ValueError):installer.install(self.package,self.ports)
    def test_reject_save_content(self):
        with zipfile.ZipFile(self.package,'a') as z:z.writestr('ww-portmaster/saves/memcard-a.raw','BAD')
        with self.assertRaises(ValueError):installer.install(self.package,self.ports)
    def test_no_old_metadata_creates_entry(self):
        self.gamelist.unlink();installer.install(self.package,self.ports)
        self.assertEqual(ET.parse(self.gamelist).getroot().findtext('game/name'),installer.TITLE)
    def test_gamelist_alternate_location(self):
        alternate=self.root/'settings/gamelist.xml'
        installer.install(self.package,self.ports,alternate)
        self.assertEqual(ET.parse(alternate).getroot().findtext('game/name'),installer.TITLE)
    def test_xml_entity_rejected(self):
        self.gamelist.write_text('<!DOCTYPE x [<!ENTITY x "bad">]><gameList/>')
        with self.assertRaises(ValueError):installer.install(self.package,self.ports)
    def test_symlink_destination_rejected(self):
        outside=self.root/'outside';outside.mkdir()
        (self.port/'licenses').symlink_to(outside,target_is_directory=True)
        with zipfile.ZipFile(self.package,'a') as z:z.writestr('ww-portmaster/licenses/test','BAD')
        with self.assertRaises(ValueError):installer.install(self.package,self.ports)
class ContainerTests(unittest.TestCase):
    def test_podman_commands(self):
        with tempfile.TemporaryDirectory() as tmp:
            d=Path(tmp);log=d/'commands'
            script=d/'podman';script.write_text('#!/bin/sh\nprintf "%s\\n" "$@" >> "$CMD_LOG"\nprintf "END\\n" >> "$CMD_LOG"\n');script.chmod(0o755)
            env=dict(os.environ,PATH=str(d)+os.pathsep+os.environ['PATH'],CMD_LOG=str(log),CONTAINER_ENGINE='podman',JOBS='2')
            subprocess.run(['bash',str(ROOT/'tools/build-container.sh'),'--no-cache'],env=env,check=True)
            entries=log.read_text().split('END\n');build=entries[0].splitlines();run=entries[1].splitlines()
            self.assertIn('--no-cache',build);self.assertIn('linux/arm64',build)
            self.assertIn('--pull=never',run);self.assertIn('localhost/ww-portmaster:r2.4.1',run)
            self.assertIn(str(ROOT)+':/src',run);self.assertIn('JOBS=2',run)
    def test_invalid_engine(self):
        result=subprocess.run(['bash',str(ROOT/'tools/build-container.sh')],env=dict(os.environ,CONTAINER_ENGINE='invalid'),capture_output=True)
        self.assertNotEqual(result.returncode,0)
if __name__=='__main__':unittest.main()
