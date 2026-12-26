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

JPEG = b"\xff\xd8" + bytes(range(256)) * 20


class FakePort:
    def __init__(self, lines=()):
        self.lines, self.written = [l.encode() + b"\r\n" for l in lines], []

    def readline(self):
        return self.lines.pop(0) if self.lines else b""

    def write(self, data):
        self.written.append(bytes(data))


class PicturePort(FakePort):
    """Answers 'get' like the robot. Each fault damages one reply, then clears."""

    def __init__(self, data, faults=()):
        super().__init__()
        self.data, self.faults = data, list(faults)

    def write(self, data):
        super().write(data)
        start = int(data.split()[1])
        reply = []
        for at in range(start, min(start + brain.PIECE, len(self.data)), brain.LINE):
            reply.append(b"=%d %s\r\n" % (at, base64.b64encode(self.data[at:at + brain.LINE])))
        fault = self.faults.pop(0) if self.faults else None
        if fault == "silent":
            reply = []
        elif fault == "lost line":
            del reply[1]
        elif fault == "cut line":
            reply[1] = reply[1][:20] + reply.pop(2)
        elif fault == "log line":
            reply.insert(1, b"Top tap -> Happy\r\n")
        self.lines += reply


class BrainTests(unittest.TestCase):
    def header(self, data):
        return f"@LOOK {len(data)} {zlib.crc32(data):08x}"

    def test_missing_pieces_are_asked_for_again(self):
        for faults, repeats in (([], 0), (["silent"], 1), (["lost line"], 1), (["cut line"], 1),
                                (["log line"], 0), ([None, "silent", "lost line", "silent"], 3)):
            with self.subTest(faults=faults):
                robot = brain.Robot(PicturePort(JPEG, faults))
                self.assertEqual(robot.fetch(self.header(JPEG)), JPEG)
                self.assertEqual(robot.repeats, repeats)

    def test_hopeless_pictures_are_refused(self):
        for header, data, faults in (
            (self.header(JPEG), JPEG, ["silent"] * 4),
            (f"@LOOK {len(JPEG)} 00000000", JPEG, []),
            (self.header(b"not a jpeg"), b"not a jpeg", []),
            ("@LOOK 999999 00000000", JPEG, []), ("@LOOK x", JPEG, []),
        ):
            with self.subTest(header=header):
                self.assertIsNone(brain.Robot(PicturePort(data, faults)).fetch(header))
        port = FakePort(["@NO"])
        with patch("builtins.print"):
            brain.respond(brain.Robot(port), "@LOOK 5 00000000", "claude", brain.Ears())
        self.assertEqual(port.written[-1], b"skip\n")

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
                brain.keep_serving(connect, "claude", brain.Ears(), pause=0)
        self.assertEqual(respond.call_args.args[1], "@LOOK 1 2")
        self.assertEqual([p.written[0] for p in opened if p], [b"brain\n"] * 2)
        self.assertIn("robot: DUET 1 radio OFF. Type status.", [c.args[0] for c in shown.call_args_list])

    def test_questions_become_answers_and_are_remembered(self):
        class FakeEars:
            model, words = True, "How are you?"

            def text(self, pcm):
                return self.words

        sound = bytes(range(200)) * 40
        header = f"@HEAR {len(sound)} {zlib.crc32(sound):08x}"
        ears, robot = FakeEars(), brain.Robot(PicturePort(sound))
        with patch.object(brain, "ask", return_value="Wobbly!") as ask, patch("builtins.print"), \
                patch.object(brain.make_voice, "speak", return_value=memoryview(b"xx")) as speak, \
                patch.object(brain.Robot, "say", return_value=True) as say:
            brain.respond(robot, header, "claude", ears)
            self.assertIn("How are you?", ask.call_args.args[0])
            self.assertEqual(speak.call_args.args[0], "Wobbly!")
            brain.respond(robot, header, "claude", ears)
            self.assertIn("Earlier, you: Wobbly!", ask.call_args.args[0])
            ears.words = ""  # Silence never reaches Claude.
            brain.respond(robot, header, "claude", ears)
            self.assertEqual((ask.call_count, say.call_count), (2, 3))
        for _ in range(20):
            robot.remember("a", "b")
        self.assertEqual(len(robot.turns), 2 * brain.MAX_TURNS)

    def test_claude_gets_no_tools_and_answers_are_plain_words(self):
        command = brain.claude_command("claude")
        self.assertEqual(command[command.index("--tools") + 1], "")
        self.assertIn("--no-session-persistence", command)
        content = json.loads(brain.request(jpeg=JPEG))["message"]["content"]
        self.assertEqual(base64.b64decode(content[0]["source"]["data"]), JPEG)
        output = 'noise\n{"type":"system"}\n' + json.dumps(
            {"type": "result", "is_error": False, "result": "**Hi!** <b>" + "word " * 99})
        self.assertTrue(brain.answer(output).startswith("Hi! b word"))
        self.assertEqual(len(brain.answer(output).split()), brain.MAX_WORDS)
        self.assertEqual(brain.answer('{"type":"result","is_error":true,"result":"no"}'), "")


if __name__ == "__main__":
    unittest.main()
