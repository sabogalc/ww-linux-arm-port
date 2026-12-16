# SPDX-License-Identifier: GPL-3.0-only
"""Packaging/source-manifest tests; fake executables do not validate an ARM build."""
from pathlib import Path
import hashlib
import json
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch
import zipfile
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'tools'))
import package as packager
from source_archive import create_source_archive

class SourceArchiveTests(unittest.TestCase):
    def test_manifest_and_exclusion(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp)/'source';root.mkdir()
            for name,data in [('src/app.cpp','source'),('README.md','docs'),('build/output','no'),('src/private.iso','no'),('src/private.dol','no'),('saves/card.raw','no'),('src/cache/secret','no'),('dependency-sources/zstd/example.dsc','source record')]:
                p=root/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_text(data)
            out=Path(tmp)/'source.zip';create_source_archive(root,out)
            with zipfile.ZipFile(out) as z:
                names=z.namelist()
                self.assertIn('ww-portmaster-r2.2/src/app.cpp',names)
                self.assertIn('ww-portmaster-r2.2/dependency-sources/zstd/example.dsc',names)
                self.assertFalse(any('private' in name or 'saves/' in name or 'build/' in name or 'cache/' in name for name in names))
                manifest=z.read('ww-portmaster-r2.2/SOURCE-MANIFEST.sha256').decode()
                self.assertIn(hashlib.sha256(b'source').hexdigest()+'  src/app.cpp',manifest)
                self.assertNotIn('SOURCE-MANIFEST.sha256',manifest)
                self.assertIsNone(z.testzip())
    def test_reject_file_symlink(self):
        with tempfile.TemporaryDirectory() as tmp:
            root=Path(tmp)/'source';(root/'src').mkdir(parents=True)
            f=Path(tmp)/'outside';f.write_text('private')
            (root/'src/file.cpp').symlink_to(f)
            with self.assertRaises(ValueError):create_source_archive(root,Path(tmp)/'source.zip')

class PackageTests(unittest.TestCase):
    def test_mock_build_outputs_package_and_source(self):
        major=subprocess.check_output(['g++','-dumpversion'],text=True).strip().split('.')[0]
        if not Path('/usr/share/doc/libzstd-dev/copyright').is_file() or not Path('/usr/share/doc/gcc-'+major+'-base/copyright').is_file():
            self.skipTest('Debian copyright records unavailable')
        with tempfile.TemporaryDirectory() as tmp:
            d=Path(tmp);build=d/'build';build.mkdir()
            for name in ('ww-port','ww-disc-check'):(build/name).write_bytes(b'NOT A BINARY - MOCK TEST')
            (build/'BUILD-ID.txt').write_text('a'*24+'\n')
            with patch.object(packager,'audit',return_value={'minimum_glibc':'2.31','fixture':True}),patch.object(packager.subprocess,'check_output',return_value=major),patch.object(packager.subprocess,'run',return_value=subprocess.CompletedProcess([],0,'MOCK PACKAGE INVENTORY\n','')):
                out=packager.package(build,d/'dist')
            with zipfile.ZipFile(out) as z:
                self.assertIsNone(z.testzip())
                names=z.namelist()
                self.assertIn('The Legend of Zelda - The Wind Waker.sh',names)
                self.assertNotIn('Wind Waker R1.sh',names)
                meta=json.loads(z.read('ww-portmaster/port.json'))
                self.assertEqual(meta['attr']['title'],'The Legend of Zelda: The Wind Waker')
                manifest=json.loads(z.read('ww-portmaster/BUILD-MANIFEST.json'))
                self.assertFalse(manifest['this_build_hardware_tested'])
                for name,sha in manifest['files'].items():self.assertEqual(hashlib.sha256(z.read('ww-portmaster/'+name)).hexdigest(),sha)
                self.assertIn('ww-portmaster/licenses/COPYRIGHT.system-zstd.txt',names)
                self.assertIn('ww-portmaster/licenses/COPYRIGHT.compiler-runtime.txt',names)
                self.assertIn('ww-portmaster/docs/CONTROLS.md',names)
                self.assertNotIn('ww-portmaster/saves/',names)
            self.assertTrue((d/'dist/ww-portmaster-r2.2-source.zip').is_file())
    def test_missing_build_fails(self):
        with tempfile.TemporaryDirectory() as tmp:
            with self.assertRaises(ValueError):packager.package(Path(tmp),Path(tmp)/'out')

if __name__=='__main__':unittest.main()
