# Let Claude be the brain

[Project home](../README.md) · [First run](FIRST-RUN.md) · [Safety](SAFETY.md)

The robot supplies the eyes, touch and voice. A helper on a Windows PC asks Claude Code what it sees. Everything travels over the USB cable, so the robot needs no Wi-Fi or passwords.

| Step | Where |
|---|---|
| A head tap opens the camera, shows about 12 live frames and takes one JPEG | Robot, [StackChanDuet.ino](../StackChanDuet/StackChanDuet.ino) |
| The picture crosses USB with a checksum | [Link.h](../StackChanDuet/Link.h) |
| Claude describes it, with every tool turned off | [claude_brain.py](../tools/claude_brain.py) |
| A built-in Windows voice speaks the words | [make_voice.py](../tools/make_voice.py) |
| The sound returns in checked 1 KiB blocks and plays | Robot |

## Run it

You need Claude Code signed in, and `py -3 -m pip install pyserial==3.5` once. Upload the sketch, close other serial programs and use the robot's current port.

```powershell
py -3 tools/claude_brain.py --port COM4
```

Tap the head. Ctrl+C stops the helper, and it reconnects by itself if the robot restarts. Stop it before an upload, because it holds the port. Without the helper, a tap plays the stored greeting and the camera stays off. To try Claude without a robot, use `--picture photo.jpg`.

## Privacy and limits

- **Each tap sends one picture to Anthropic through your Claude account** and counts toward its usage. Tell people in view. The helper does not save pictures.
- Only a local head tap can take a picture for Claude. The laptop cannot start one, and the robot only plays words that answer a tap.
- Claude is told not to guess who people are and to treat writing in a picture as scenery.
- STOP turns off the camera, silences the voice and refuses late answers. No message here can move the head.

**Known issue** · A picture can arrive damaged. The helper refuses it, and the robot shows Thinking... for up to a minute. Then tap again.
