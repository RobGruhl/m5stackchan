"""Exercise backup and refusal paths with synthetic data. Never open a port."""

import contextlib
import io
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import backup_factory as factory


class BackupTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory(prefix="duet backup ")
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.folder = self.root / "robot-1"
        self.chip = "Chip type:          ESP32-S3 (QFN56) (revision v0.2)\n"
        self.mac = "MAC:                02:00:00:00:00:01\n"
        self.security = "Secure Boot: Disabled\nFlash Encryption: Disabled\n"
        self.capacity = "Detected flash size: 16MB\n"
        self.calls = []
        self.error = None
        self.console = io.StringIO()
        for mock in (patch.object(factory, "run_tool", self.simulate),
                     contextlib.redirect_stdout(self.console)):
            mock.__enter__()
            self.addCleanup(mock.__exit__, None, None, None)

    def simulate(self, tool, *args):
        # An exact allowlist catches unintended resets, writes or extra operations.
        if args == ("version",):
            return "esptool v5.3.0\n5.3.0\n"
        self.assertEqual(args[:8], ("--chip", "esp32s3", "--port", self.port,
                                    "--before", "no-reset", "--after", "no-reset"))
        command = args[8:]
        self.calls.append(command)
        identity = self.chip + self.mac
        if command == ("--no-stub", "get-security-info"):
            return identity + self.security
        if command == ("--no-stub", "flash-id"):
            return identity + self.capacity
        self.assertEqual(command[:-1], ("--baud", "115200", "read-flash", "--no-progress", "0", "ALL"))
        path = Path(command[-1])
        if self.error == "disconnect":
            raise factory.BackupError("Connection failed.")
        with path.open("xb") as out:
            out.write(b"\xe9")
            out.seek(0x8000)
            out.write(b"\xaa\x50" if self.error != "header" else b"\xff\xff")
            if self.error != "truncated":
                out.seek(factory.SIZE - 1)
                out.write(bytes([int(self.error == "different" and path.name == "second.bin")]))
        if self.error == "swapped" and path.name == "second.bin":
            identity = identity.replace(":01\n", ":02\n")
        return identity

    def save(self, robot=1, port="COM7"):
        self.port = port
        factory.backup(self.root, robot, port, Path("fake"), "5.3.0")

    def test_matching_reads_and_offline_check(self):
        self.assertEqual(factory.tool_version(Path("fake")), "5.3.0")
        self.save()
        self.assertEqual(len(self.calls), 4)
        self.assertEqual({p.name for p in self.folder.iterdir()}, {"factory.bin", "manifest.json"})
        self.assertEqual((self.folder / "factory.bin").stat().st_size, 16777216)
        saved = (self.folder / "manifest.json").read_text()
        self.assertNotIn("02:00:00:00:00:01", saved + self.console.getvalue())
        self.assertEqual(json.loads(saved)["robot"], 1)
        factory.check_backup(self.folder, 1)
        with self.assertRaises(factory.BackupError):
            factory.check_backup(self.folder, 2)
        with (self.folder / "factory.bin").open("r+b") as out:
            out.seek(0x20000)
            out.write(b"X")
        with self.assertRaises(factory.BackupError):
            factory.check_backup(self.folder, 1)
        self.assertEqual(len(self.calls), 4)

    def test_no_overwrite_or_duplicate_robot(self):
        self.save(port="/dev/cu.usbmodem101")
        with self.assertRaises(factory.BackupError):
            self.save()
        self.assertEqual(len(self.calls), 4)
        with self.assertRaises(factory.BackupError):
            self.save(robot=2)
        self.assertEqual(len(self.calls), 5)
        self.mac = self.mac.replace(":01\n", ":02\n")
        self.save(robot=2)
        factory.check_backup(self.root / "robot-2", 2)
        factory.check_backup(self.folder, 1)

    def test_protection_unknown_chip_or_size(self):
        for name, value in [
            ("security", "Secure Boot: Enabled\nFlash Encryption: Disabled\n"),
            ("security", "Secure Boot: Disabled\nFlash Encryption: Enabled\n"),
            ("security", ""),
            ("chip", "Chip type: ESP32-S3 in Secure Download Mode\n"),
            ("chip", "Chip type: ESP32-C3\n"),
            ("mac", ""),
            ("capacity", "Detected flash size: 8MB\n"),
            ("capacity", "Detected flash size: Unknown\n"),
        ]:
            with self.subTest(name=name, value=value), patch.object(self, name, value):
                with self.assertRaises(factory.BackupError):
                    self.save()
                self.assertFalse(self.folder.exists())
        self.assertTrue(all(args[0] == "--no-stub" for args in self.calls))

    def test_bad_reads_leave_no_backup(self):
        for error in ("disconnect", "truncated", "header", "different", "swapped"):
            with self.subTest(error=error):
                self.error = error
                with self.assertRaises(factory.BackupError):
                    self.save()
                self.assertEqual(list(self.root.iterdir()), [])

    def test_only_local_usb_ports(self):
        for port in ("COM0", "COM7 --extra", "socket://host:9898", "/dev/cu.Bluetooth-Incoming-Port"):
            with self.subTest(port=port), self.assertRaises(factory.BackupError):
                self.save(port=port)
        self.assertFalse(self.calls)


if __name__ == "__main__":
    unittest.main()
