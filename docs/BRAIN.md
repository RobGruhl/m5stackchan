# Let Claude be the brain

[Project home](../README.md) · [First run](FIRST-RUN.md) · [Safety](SAFETY.md)

The robot supplies the eyes, ears, touch and voice. A helper on a Windows PC asks Claude Code what to say. Everything travels over the USB cable, so the robot needs no Wi-Fi or passwords.

| Step | Where |
|---|---|
| A head tap opens the camera, shows about 12 live frames and takes one JPEG | Robot, [StackChanDuet.ino](../StackChanDuet/StackChanDuet.ino) |
| Holding **HOLD TO TALK** on the right of the screen records up to 10 seconds | Robot |
| The picture or recording crosses USB in small pieces. Missing pieces are requested again. | [Link.h](../StackChanDuet/Link.h) |
| A small Whisper model turns speech into text on the PC | [claude_brain.py](../tools/claude_brain.py) |
| Claude answers, with every tool turned off | [claude_brain.py](../tools/claude_brain.py) |
| A built-in Windows voice speaks the words | [make_voice.py](../tools/make_voice.py) |
| The sound returns in checked 1 KiB blocks and plays | Robot |

## Run it

You need Claude Code signed in. Set up a private Python folder once. Talking also downloads a speech model the first time. Looking works with `pyserial` alone.

```powershell
py -3 -m venv .venv
.venv\Scripts\python -m pip install pyserial==3.5 faster-whisper==1.2.1
```

Upload the sketch, close other serial programs and use the robot's current port.

```powershell
.venv\Scripts\python tools/claude_brain.py --port COM4
```

Tap the head to look. Hold **HOLD TO TALK** while you speak, then let go. Ctrl+C stops the helper, and it reconnects by itself if the robot restarts. Stop it before an upload, because it holds the port. Without the helper, a tap plays the stored greeting and the camera stays off. To try Claude without a robot, use `--picture photo.jpg`.

## Privacy and limits

- **Each tap sends one picture to Anthropic through your Claude account** and counts toward its usage. Tell people in view. The helper does not save pictures.
- **Recordings stay on the PC.** Only the recognized text goes to Claude, with the last six exchanges so it can follow the conversation. Nothing is saved.
- Only a local touch can take a picture or open the microphone. The laptop cannot start either one, and the robot only plays words that answer a touch.
- Claude is told not to guess who people are and to treat writing in a picture as scenery.
- STOP turns off the camera and microphone, silences the voice and refuses late answers. No message here can move the head.

If a picture or recording still arrives damaged after four tries, the helper refuses it and tells the robot to stop waiting.
