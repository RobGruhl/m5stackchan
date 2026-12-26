# StackChan Duet

*A father-and-son Christmas robotics lab · December 2026*

Give two [M5Stack StackChans](https://docs.m5stack.com/en/StackChan) different personalities. Tap one on the head for a smile. Stroke it from front to back to make it look around. Later, let one greet the other across the table.

**You already have all the robot hardware.** Each assembled K151 or K151-R contains a CoreS3 controller with an ESP32-S3 processor. One USB-C **data** cable is enough to program both, one at a time. There is no separate Arduino board to buy or plug in.

| Where | What happens |
|---|---|
| Windows PC or Mac | Git downloads the files. Claude Code can explain or edit them. Arduino IDE or its command-line tool compiles the C++ sketch for the ESP32-S3. |
| USB-C port on the base | Read the factory flash first. Later, **Upload** sends the compiled firmware to the robot. Serial Monitor lets you type commands and see replies. |
| Inside each robot | The saved program starts when powered on. After programming, the face, lights and touch controls can run on battery without a computer. Optional greetings use direct, short-range radio. |

“Arduino” here names the software framework this project uses. The [M5Stack board package](https://docs.m5stack.com/en/arduino/stackchan/program) supplies the compiler for the chip you have. The robot does not compile code itself.

## Start here

On Windows, open PowerShell in your projects folder. On a Mac, use Terminal. With Git installed, run these lines one at a time.

```sh
git clone https://github.com/RobGruhl/m5stackchan.git
cd m5stackchan
claude
```

Already cloned it? In the existing folder, run `git status`. If your working tree is clean, run `git pull --ff-only`. You can do every step below without Claude Code.

1. **[Set up the computer and verify the sketch](docs/FIRST-RUN.md#1-set-up-the-computer).** Use Arduino IDE 2 on Windows or [Arduino CLI on Mac](docs/BUILD.md#mac-with-arduino-cli). Verify works with both robots unplugged.
2. **[Back up the factory flash](docs/BACKUP.md)** on each robot before its first upload. The helper reads twice, compares all 16 MiB and saves a private copy. Also download the [official recovery firmware](docs/RECOVERY.md). Keep robot 2 on factory firmware while you try robot 1.
3. **[Upload, run and test robot 1](docs/FIRST-RUN.md#3-upload-to-one-robot).** Start with the face and lights. Motion and radio are off in the shared sketch. Check `status` and the red STOP strip.
4. **[Change a color and try two-way greetings](docs/FIRST-RUN.md#5-make-it-yours).** Each robot needs its own ID. Greetings work without a router, Internet access or credentials.

> **Before you press Upload**
>
> Upload replaces the factory app, including its AI and phone features. The board software can change saved settings and briefly power the servos at startup even with motion off. Leave the head clear and read [safety](docs/SAFETY.md) first. If a backup fails, keep the factory firmware in place. You can still edit and compile on the computer.

## First question for Claude Code

> Read CLAUDE.md. Show me how a tap becomes a smile. Then show me the one line I could change to give Happy amber lights. Leave the files and the robots alone for now.

## Project map

| File | What to explore |
|---|---|
| [StackChanDuet.ino](StackChanDuet/StackChanDuet.ino) | Startup, the face renderer, sensor events and serial commands |
| [Behavior.h](StackChanDuet/Behavior.h) · [Inputs.h](StackChanDuet/Inputs.h) | Colors, blink timing, moods, taps, swipes and STOP |
| [Mirror.h](StackChanDuet/Mirror.h) · [make_voice.py](tools/make_voice.py) | Live camera view on the robot's own screen, and robot 1's spoken greeting |
| [Claude as the brain](docs/BRAIN.md) | Tap the head and Claude describes a snapshot. Hold a button to ask it something. |
| [Config.h](StackChanDuet/Config.h) · [Radio.h](StackChanDuet/Radio.h) | Per-robot ID and optional ESP-NOW greeting |
| [Builds](docs/BUILD.md) · [Tests and results](docs/VALIDATION.md) | Exact software versions, desktop tests and six ESP32-S3 compile checks |
| [Workshop log](docs/DEVICE_LOG.md) · [Sources](docs/SOURCES.md) | Private notes template, manufacturer references and hands-on write-ups |
| [Original discussion](StackChan-Duet-Original-Project.md) · [Audio design](docs/StackChan-Duet-Audio-Engine.md) | Project history and ideas for future voices |

**Checked on macOS** · Desktop tests and all six firmware builds passed. Backup logic was tested with simulated data. Windows, physical backups, uploads, recovery and robot behavior still need hands-on checks.
