"""Exercise the laptop side of the USB link with a pretend robot. No port, camera or Claude call."""

import base64
import json
from pathlib import Path
import sys
import unittest
from unittest.mock import patch
import zlib

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import claude_brain as brain

JPEG = b"\xff\xd8" + bytes(range(256)) * 3


class FakePort:
    def __init__(self, lines=()):
        self.lines, self.written = [l.encode() + b"\r\n" for l in lines], []

    def readline(self):
        return self.lines.pop(0) if self.lines else b""

    def write(self, data):
        self.written.append(bytes(data))


def picture_lines(data):
    return ["=" + base64.b64encode(data[i:i + 57]).decode() for i in range(0, len(data), 57)] + ["@END"]


class BrainTests(unittest.TestCase):
    def header(self, data):
        return f"@LOOK {len(data)} {zlib.crc32(data):08x}"

    def test_picture_round_trip(self):
        robot = brain.Robot(FakePort(picture_lines(JPEG)))
        self.assertEqual(robot.picture(self.header(JPEG)), JPEG)

    def test_damaged_pictures_are_refused(self):
        lines = picture_lines(JPEG)
        for header, body in (
            (self.header(JPEG), lines[1:]), (self.header(JPEG), lines[:3]),
            (self.header(JPEG), ["log text"] + lines), (self.header(JPEG), ["=***"] + lines),
            ("@LOOK 999999 00000000", lines), ("@LOOK x", lines),
            (self.header(b"not a jpeg"), picture_lines(b"not a jpeg")),
        ):
            with self.subTest(header=header, first=body[0]):
                self.assertIsNone(brain.Robot(FakePort(body)).picture(header))

    def test_say_sends_blocks_only_when_asked(self):
        pcm = bytes(2500)
        port = FakePort(["@READY", "@MORE", "Top tap -> Happy", "@MORE", "@PLAY"])
        self.assertTrue(brain.Robot(port).say(pcm))
        self.assertEqual(port.written[0], b"say 2500 %08x\n" % zlib.crc32(pcm))
        self.assertLessEqual(len(port.written[0]), 24)
        self.assertEqual([len(b) for b in port.written[1:]], [1024, 1024, 452])
        for replies in (["@NO"], ["@READY", "@BAD"]):
            self.assertFalse(brain.Robot(FakePort(replies)).say(pcm))

    def test_reconnects_after_a_restart(self):
        class DroppingPort(FakePort):
            def __enter__(self):
                return self

            def __exit__(self, *error):
                return False

            def readline(self):
                if not self.lines:
                    raise OSError("unplugged")
                return super().readline()

        ports = [DroppingPort(["DUET 1 radio OFF. Type status."]), None, DroppingPort(["@LOOK 1 2"])]
        opened = []

        def connect():
            if not ports:
                raise KeyboardInterrupt
            opened.append(ports.pop(0))
            if opened[-1] is None:
                raise OSError("port missing")
            return opened[-1]

        with patch.object(brain, "respond") as respond, patch("builtins.print") as shown:
            with self.assertRaises(KeyboardInterrupt):
                brain.keep_serving(connect, "claude", pause=0)
        self.assertEqual(respond.call_args.args[1], "@LOOK 1 2")
        self.assertEqual([p.written[0] for p in opened if p], [b"brain\n"] * 2)
        self.assertIn("robot: DUET 1 radio OFF. Type status.", [c.args[0] for c in shown.call_args_list])

    def test_claude_gets_no_tools_and_answers_are_plain_words(self):
        command = brain.claude_command("claude")
        self.assertEqual(command[command.index("--tools") + 1], "")
        self.assertIn("--no-session-persistence", command)
        content = json.loads(brain.request(JPEG))["message"]["content"]
        self.assertEqual(base64.b64decode(content[0]["source"]["data"]), JPEG)
        output = 'noise\n{"type":"system"}\n' + json.dumps(
            {"type": "result", "is_error": False, "result": "**Hi!** <b>" + "word " * 99})
        self.assertTrue(brain.answer(output).startswith("Hi! b word"))
        self.assertEqual(len(brain.answer(output).split()), brain.MAX_WORDS)
        self.assertEqual(brain.answer('{"type":"result","is_error":true,"result":"no"}'), "")


if __name__ == "__main__":
    unittest.main()
