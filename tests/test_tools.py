"""Launcher/build utility tests. Mock programs here are not gameplay tests."""
from pathlib import Path
import importlib.util
import os
import shutil
import struct
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location("elf_audit", ROOT / "tools/elf_audit.py")
elf = importlib.util.module_from_spec(spec)
spec.loader.exec_module(elf)

class ELFTests(unittest.TestCase):
    def test_aarch64_header(self):
        with tempfile.TemporaryDirectory() as d:
            p = Path(d) / "test"
            b = bytearray(64); b[:6] = b"\x7fELF\x02\x01"
            struct.pack_into("<HH", b, 16, 3, 183); p.write_bytes(b)
            elf.require_aarch64(p)
            struct.pack_into("<H", b, 18, 62); p.write_bytes(b)
            with self.assertRaises(ValueError): elf.require_aarch64(p)
    def test_versions_not_lexical(self):
        self.assertGreater(elf.version_tuple("2.31"), elf.version_tuple("2.9"))

class LauncherTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.root = Path(self.tmp.name) / "ports with spaces"; self.root.mkdir()
        self.port = self.root / "ww-portmaster"; self.port.mkdir()
        (self.port / "gamefiles").mkdir()
        (self.port / "saves").mkdir()
        (self.port / "saves/memcard-a.raw").write_bytes(b"do not touch")
        self.launcher = self.root / "The Legend of Zelda - The Wind Waker.sh"
        shutil.copy(ROOT / "packaging/The Legend of Zelda - The Wind Waker.sh", self.launcher)
        shutil.copy(ROOT / "packaging/ww-portmaster/controller-support.sh", self.port / "controller-support.sh")
        self.cfg = (ROOT / "packaging/ww-portmaster/options.conf").read_text()
        (self.port / "options.conf").write_text(self.cfg)
        self.control = self.root / "control"; self.control.mkdir()
        (self.control / "control.txt").write_text('''CFW_NAME=UnitTest
CFW_VERSION=1
DEVICE_ARCH=aarch64
GPTOKEYB=""
get_controls() { sdl_controllerconfig="test mapping"; }
pm_finish() { echo finished > "$WW_PORT_DIR/cleanup.txt"; }
pm_platform_helper() { :; }
''')
        self.bin = self.root / "mock-bin"; self.bin.mkdir()
        (self.bin / "uname").write_text('#!/bin/sh\nif [ "$1" = -m ]; then echo aarch64; else /usr/bin/uname "$@"; fi\n')
        (self.bin / "getconf").write_text('#!/bin/sh\ncase "$1" in LONG_BIT) echo 64;; *) echo "glibc 2.31";; esac\n')
        for p in self.bin.iterdir(): p.chmod(0o755)
        for name in ("ww-port.aarch64", "ww-disc-check.aarch64"):
            p = self.port / name
            p.write_text('#!/bin/bash\nprintf "<%s>\\n" "$@" >> "$WW_PORT_DIR/arguments.txt"\nprintf "%s" "${SDL_GAMECONTROLLERCONFIG:-}" > "$WW_PORT_DIR/controller-environment.txt"\nprintf "%s" "${WW_FACE_BUTTONS:-}" > "$WW_PORT_DIR/face-environment.txt"\nexit "${WW_STUB_STATUS:-0}"\n')
            p.chmod(0o755)
        self.env = dict(os.environ, WW_CONTROL_DIR=str(self.control), WW_PORT_DIR=str(self.port),
                        PATH=str(self.bin) + os.pathsep + os.environ["PATH"])
    def tearDown(self): self.tmp.cleanup()
    def run_launcher(self):
        return subprocess.run(["bash", str(self.launcher)], env=self.env, stdout=subprocess.PIPE,
                              stderr=subprocess.STDOUT, text=True, timeout=15)
    def test_missing_disc_fails(self):
        result = self.run_launcher()
        self.assertEqual(result.returncode, 1, result.stdout)
        self.assertIn("exactly one", result.stdout)
        self.assertTrue((self.port / "cleanup.txt").is_file())
    def test_spaces_and_uppercase_disc(self):
        (self.port / "gamefiles/My Wind Waker.ISO").write_bytes(b"fixture")
        result = self.run_launcher()
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertIn("My Wind Waker.ISO>", (self.port / "arguments.txt").read_text())
        self.assertEqual((self.port / "saves/memcard-a.raw").read_bytes(), b"do not touch")
        self.assertTrue((self.port / "log.txt").is_file())
    def test_multiple_discs_fail(self):
        for name in ("one.iso", "two.gcm"): (self.port / "gamefiles" / name).write_bytes(b"x")
        self.assertEqual(self.run_launcher().returncode, 1)
    def test_diagnose_without_disc(self):
        (self.port / "options.conf").write_text(self.cfg.replace("WW_MODE=game", "WW_MODE=diagnose"))
        result = self.run_launcher()
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertIn("<--diagnose>", (self.port / "arguments.txt").read_text())
    def test_invalid_config_not_evaluated(self):
        sentinel = self.root / "bad"
        (self.port / "options.conf").write_text(f'WW_MODE=$(touch "{sentinel}")\n')
        self.assertEqual(self.run_launcher().returncode, 1)
        self.assertFalse(sentinel.exists())
    def test_exit_status_not_swallowed(self):
        self.env["WW_STUB_STATUS"] = "17"
        result = self.run_launcher()
        self.assertEqual(result.returncode, 1)  # --version failed; launcher reports load failure
        self.assertIn("cannot load", result.stdout)

    def test_rgds_old_options_helper_order_and_data_preservation(self):
        from test_controllers import LOGGED
        (self.port / "gamefiles/My Wind Waker.ISO").write_bytes(b"fixture")
        (self.port / "cache").mkdir()
        (self.port / "cache/keep-me").write_bytes(b"existing code cache")
        # Simulate installation over R1: its options file has no profile setting.
        (self.port / "options.conf").write_text(self.cfg.replace("WW_CONTROLLER_PROFILE=auto\n", ""))
        control = (self.control / "control.txt").read_text()
        control = control.replace("CFW_NAME=UnitTest", "CFW_NAME=BananaOS\nDEVICE_NAME='Anbernic RG DS'")
        control = control.replace("pm_platform_helper() { :; }", 'pm_platform_helper() { export SDL_GAMECONTROLLERCONFIG="$WW_TEST_MAPPING"; }')
        (self.control / "control.txt").write_text(control)
        self.env["WW_TEST_MAPPING"] = LOGGED
        result = self.run_launcher()
        self.assertEqual(result.returncode, 0, result.stdout)
        self.assertEqual((self.port / "controller-environment.txt").read_text(), LOGGED)
        self.assertEqual((self.port / "saves/memcard-a.raw").read_bytes(), b"do not touch")
        self.assertEqual((self.port / "cache/keep-me").read_bytes(), b"existing code cache")
    def test_timed_profile_arguments(self):
        (self.port / "gamefiles/My Wind Waker.ISO").write_bytes(b"fixture")
        cfg=self.cfg.replace("WW_PROFILE=0", "WW_PROFILE=1").replace("WW_SECONDS=0", "WW_SECONDS=120").replace("WW_PROFILE_FROM=0", "WW_PROFILE_FROM=90")
        (self.port / "options.conf").write_text(cfg)
        result=self.run_launcher()
        self.assertEqual(result.returncode,0,result.stdout)
        args=(self.port / "arguments.txt").read_text()
        self.assertIn("<--profile>\n<--profile-from>\n<90>",args)
        self.assertIn("<--seconds>\n<120>",args)
    def test_profile_without_timer_rejected(self):
        (self.port / "options.conf").write_text(self.cfg.replace("WW_PROFILE=0", "WW_PROFILE=1"))
        result=self.run_launcher();self.assertEqual(result.returncode,1)
        self.assertIn("WW_PROFILE needs",result.stdout)
    def test_profile_after_exit_rejected(self):
        cfg=self.cfg.replace("WW_PROFILE=0", "WW_PROFILE=1").replace("WW_SECONDS=0", "WW_SECONDS=10").replace("WW_PROFILE_FROM=0", "WW_PROFILE_FROM=20")
        (self.port / "options.conf").write_text(cfg)
        result=self.run_launcher();self.assertEqual(result.returncode,1)
        self.assertIn("must be less",result.stdout)
    def test_generic_full_mapping_override(self):
        from test_controllers import LOGGED
        (self.port / "gamefiles/My Wind Waker.ISO").write_bytes(b"fixture")
        mapping=LOGGED+"rightx:a2,righty:a3~,"
        (self.port / "controllerdb.txt").write_text("# local map\n"+mapping+"\n")
        result=self.run_launcher();self.assertEqual(result.returncode,0,result.stdout)
        self.assertIn(mapping,(self.port / "controller-environment.txt").read_text())

    def test_missing_support_file_fails_before_game(self):
        (self.port / "controller-support.sh").unlink()
        result = self.run_launcher()
        self.assertEqual(result.returncode, 1)
        self.assertIn("install the complete r2 package", result.stdout)

    def test_face_default_for_preserved_r22_options(self):
        (self.port / "gamefiles/game.iso").write_bytes(b"fixture")
        (self.port / "options.conf").write_text(self.cfg.replace("WW_FACE_BUTTONS=labels\n", ""))
        result=self.run_launcher();self.assertEqual(result.returncode,0,result.stdout)
        self.assertEqual((self.port / "face-environment.txt").read_text(),"labels")

    def test_face_legacy_option_exported(self):
        (self.port / "gamefiles/game.iso").write_bytes(b"fixture")
        (self.port / "options.conf").write_text(self.cfg.replace("WW_FACE_BUTTONS=labels","WW_FACE_BUTTONS=gamecube"))
        result=self.run_launcher();self.assertEqual(result.returncode,0,result.stdout)
        self.assertEqual((self.port / "face-environment.txt").read_text(),"gamecube")

    def test_face_invalid_option_rejected_without_evaluation(self):
        (self.port / "options.conf").write_text(self.cfg.replace("WW_FACE_BUTTONS=labels","WW_FACE_BUTTONS=$(touch bad-file)"))
        result=self.run_launcher();self.assertEqual(result.returncode,1,result.stdout)
        self.assertIn("Bad WW_FACE_BUTTONS",result.stdout)
        self.assertFalse((self.port / "bad-file").exists())

if __name__ == "__main__": unittest.main()
