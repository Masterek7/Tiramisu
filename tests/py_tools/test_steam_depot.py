#!/usr/bin/env python3
"""Offline tests for tools/steam_depot.py (check + stage; no Steam access)."""

import os
import struct
import subprocess
import sys
import tempfile
import unittest

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TOOL = os.path.join(REPO, "tools", "steam_depot.py")


def write_pe(path, machine=0x8664, size=0x400):
    data = bytearray(size)
    data[0:2] = b"MZ"
    struct.pack_into("<I", data, 0x3C, 0x80)
    data[0x80:0x84] = b"PE\0\0"
    struct.pack_into("<HH", data, 0x84, machine, 1)
    struct.pack_into("<H", data, 0x98, 0x20B)
    with open(path, "wb") as handle:
        handle.write(bytes(data))


def run(*args):
    return subprocess.run([sys.executable, TOOL, *args],
                          capture_output=True, text=True, timeout=60)


class TestSteamDepot(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.mkdtemp(prefix="depot-")
        self.game = os.path.join(self.tmp, "Game")
        os.makedirs(self.game)

    def test_uppercase_exe_is_found(self):
        write_pe(os.path.join(self.game, "GAME.EXE"))
        result = run("check", self.game)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn("GAME.EXE", result.stdout)

    def test_x86_helper_exe_does_not_fail_the_check(self):
        """PE32 runs through the x86 JIT (as tools/game-stage.py stages it)."""
        write_pe(os.path.join(self.game, "game.exe"))
        write_pe(os.path.join(self.game, "UnityCrashHandler32.exe"), 0x014C)
        self.assertEqual(run("check", self.game).returncode, 0)

    def test_arm64_fails_the_check(self):
        write_pe(os.path.join(self.game, "game.exe"), 0xAA64)
        self.assertEqual(run("check", self.game).returncode, 1)

    def test_stage_refuses_destination_inside_source(self):
        write_pe(os.path.join(self.game, "game.exe"))
        result = run("stage", self.game, os.path.join(self.game, "staged"))
        self.assertEqual(result.returncode, 2)
        self.assertFalse(os.path.exists(os.path.join(self.game, "staged")))

    def test_stage_copies_and_writes_appid(self):
        write_pe(os.path.join(self.game, "game.exe"))
        dst = os.path.join(self.tmp, "out")
        result = run("stage", self.game, dst, "--app-id", "480")
        self.assertEqual(result.returncode, 0, result.stderr)
        with open(os.path.join(dst, "steam_appid.txt"), encoding="utf-8") as h:
            self.assertEqual(h.read().strip(), "480")


if __name__ == "__main__":
    unittest.main()
