# SPDX-License-Identifier: GPL-3.0-only
"""Installed-artwork contract tests; not an execution of the BananaOS frontend."""
from pathlib import Path
import importlib.util
import tempfile
import unittest
import xml.etree.ElementTree as ET
import zipfile

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('art_installer', ROOT/'tools/install.py')
installer = importlib.util.module_from_spec(spec); spec.loader.exec_module(installer)

class ArtworkTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name)
        self.ports = self.root/'ports'; self.ports.mkdir()
        self.port = self.ports/'ww-portmaster'; self.port.mkdir()
        self.cover = self.port/'cover.png'
        self.cover.write_bytes(b'USER COVER FIXTURE')
        self.package = self.root/'package.zip'
        with zipfile.ZipFile(self.package, 'w') as z:
            z.writestr(installer.LAUNCHER, '#!/bin/sh\n')
            z.writestr('ww-portmaster/ww-port.aarch64', b'TEST ONLY, NOT AN EXECUTABLE')
            z.write(ROOT/'packaging/ww-portmaster/gameinfo.xml', 'ww-portmaster/gameinfo.xml')
        self.gamelist = self.ports/'gamelist.xml'
    def tearDown(self): self.tmp.cleanup()
    def target(self): return ET.parse(self.gamelist).getroot().find('game')
    def test_shipped_metadata_links_both_artwork_fields(self):
        game = ET.parse(ROOT/'packaging/ww-portmaster/gameinfo.xml').getroot().find('game')
        self.assertEqual(game.findtext('path'), './'+installer.LAUNCHER)
        self.assertEqual(game.findtext('name'), installer.TITLE)
        for field in ('image', 'thumbnail'):
            self.assertEqual(game.findtext(field), './ww-portmaster/cover.png')
    def test_artwork_resolves_from_ports_not_metadata_subfolder(self):
        installer.install(self.package, self.ports)
        game = ET.parse(self.port/'gameinfo.xml').getroot().find('game')
        self.assertEqual((self.ports/game.findtext('image')).resolve(), self.cover.resolve())
        self.assertTrue((self.ports/game.findtext('image')).is_file())
    def test_existing_user_cover_untouched(self):
        installer.install(self.package, self.ports)
        self.assertEqual(self.cover.read_bytes(), b'USER COVER FIXTURE')
        self.assertEqual(self.target().findtext('image'), './ww-portmaster/cover.png')
    def test_existing_cover_preserved_even_when_package_has_one(self):
        with zipfile.ZipFile(self.package,'a') as z: z.writestr('ww-portmaster/cover.png',b'PACKAGED COVER')
        installer.install(self.package,self.ports)
        self.assertEqual(self.cover.read_bytes(),b'USER COVER FIXTURE')
    def test_new_cover_installed_when_absent(self):
        self.cover.unlink()
        with zipfile.ZipFile(self.package,'a') as z: z.writestr('ww-portmaster/cover.png',b'PACKAGED COVER')
        installer.install(self.package,self.ports)
        self.assertEqual(self.cover.read_bytes(),b'PACKAGED COVER')
    def test_custom_global_artwork_preserved(self):
        self.gamelist.write_text('<gameList><game><path>./'+installer.LAUNCHER+'</path>'
                                '<image>./custom/my-picture.png</image><favorite>true</favorite></game></gameList>')
        installer.install(self.package,self.ports)
        self.assertEqual(self.target().findtext('image'),'./custom/my-picture.png')
        self.assertEqual(self.target().findtext('favorite'),'true')
        self.assertIsNone(self.target().find('thumbnail'))
    def test_thumbnail_only_custom_selection_preserved(self):
        self.gamelist.write_text('<gameList><game><path>./'+installer.LAUNCHER+'</path>'
                                '<thumbnail>./custom.png</thumbnail></game></gameList>')
        installer.install(self.package,self.ports)
        self.assertEqual(self.target().findtext('thumbnail'),'./custom.png')
        self.assertIsNone(self.target().find('image'))
    def test_empty_existing_fields_filled_without_duplicates(self):
        self.gamelist.write_text('<gameList><game><path>./'+installer.LAUNCHER+'</path>'
                                '<image/><thumbnail> </thumbnail><playcount>3</playcount></game></gameList>')
        installer.install(self.package,self.ports); installer.install(self.package,self.ports)
        game=self.target()
        self.assertEqual(len(game.findall('image')),1)
        self.assertEqual(len(game.findall('thumbnail')),1)
        self.assertEqual(game.findtext('playcount'),'3')
        self.assertEqual(game.findtext('image'),'./ww-portmaster/cover.png')

if __name__=='__main__':unittest.main()
