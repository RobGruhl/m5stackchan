# StackChan Duet

*A father-and-son Christmas robotics lab · December 2026*

[Arduino sketch](StackChanDuet/StackChanDuet.ino) · [Build flags](StackChanDuet/Config.h) · [Original project discussion](StackChan-Duet-Original-Project.md) · [Audio design](docs/StackChan-Duet-Audio-Engine.md)

Tap the top of a StackChan and it smiles. Swipe forward and it looks around. Give each robot its own personality, then try sending a greeting from one to the other. The Duet sketch runs locally on the assembled M5Stack StackChan (K151/K151-R). You can program both robots one at a time with one computer and one USB-C **data** cable.

**Do we need an Arduino board?** No. Each StackChan already has an ESP32-S3 chip inside. The [Arduino IDE](https://docs.m5stack.com/en/arduino/stackchan/program) is software that runs on Windows or macOS. It turns the `.ino` sketch into a program for that chip.

## First session on Windows

Leave the robots unplugged. Open PowerShell in the folder where you keep projects. With Git and Claude Code available, run these commands one at a time.

```powershell
git clone https://github.com/RobGruhl/m5stackchan.git
Set-Location .\m5stackchan
claude
```

If you already cloned the project, open the folder containing [CLAUDE.md](CLAUDE.md) and start Claude Code there. Try this prompt before installing Arduino software.

> Follow a tap on the top sensor from `wasClicked()` in `StackChanDuet.ino` to the smiling eyes in `drawFace()` and the amber lights in `Behavior.h`. How long does the smile last? Show me the lines and suggest one way to make my robot look bashful. Leave the files and devices unchanged.

The optional desktop tests need Python 3 and a C++ compiler. If you have the Windows Python launcher and MinGW `g++` on your path, run `py tests/run.py` from the project folder. The first conversation works without either tool.

## Desktop checks

On a Mac with Homebrew Python and the Xcode Command Line Tools, run the tests from the project folder.

```sh
/opt/homebrew/bin/python3 tests/run.py
```

The C++ behavior tests passed on macOS on December 25, 2026. Windows, the Arduino build and hardware checks remain untested. Motion and radio are both disabled in the supplied configuration. Read [Safety and acceptance](docs/SAFETY.md) and [Factory recovery](docs/RECOVERY.md) before flashing. Copy the [workshop log](docs/DEVICE_LOG.md) to `docs/DEVICE_LOG.local.md` for private notes. Git ignores that copy.

**Audio is a future extension.** Both [FFmpeg recipes](docs/StackChan-Duet-Audio-Engine.md#5-ffmpeg-implementation) ran on macOS with FFmpeg 9.0.2. Each produced a 2.5-second, 24 kHz mono WAV with 60,000 signed 16-bit PCM samples from a synthetic signal. The sketch has no audio playback yet. Speech quality and speaker response remain untested.

## 0 · Meet your robots

The official assembled StackChan uses CoreS3 (ESP32-S3), a 320×240 touch display, three-zone top touch sensor, two servos and 12 body RGB LEDs. This is not the original DIY Stack-chan or a generic bare CoreS3. The horizontal motor can rotate continuously, but we deliberately do not use that capability. Camera, microphones, NFC, IR and speaker remain unused. [Official hardware](https://docs.m5stack.com/en/StackChan) · [Arduino BSP](https://github.com/m5stack/StackChan-BSP).

Before uploading: keep one robot factory-stock as a reference, confirm its face, touch, LEDs and normal movement using available factory functions, record SKU, firmware version and any calibration/settings, and download the official recovery image using M5Burner. The vendor's mobile app/account may be necessary for some factory features, but not this sketch. Photograph the normal resting position. If the factory image is unavailable, postpone overwriting that robot. Read RECOVERY.md for backup cautions.

## 1 · Set up the workshop

1. Open the project root in your editor or terminal. The [workshop instructions](CLAUDE.md) explain the development workflow. If you use Claude Code, run `claude` from this directory.
2. Install [Arduino IDE 2](https://www.arduino.cc/en/software). Follow the [official StackChan Arduino quick start](https://docs.m5stack.com/en/arduino/stackchan/program), including the linked M5Stack Board Manager setup. Select **M5CoreS3** (not a random ESP32-S3 target). In Library Manager install **M5StackChan** and all offered dependencies. The inspected upstream manifest was version 1.1.1, with M5Unified, IRremoteESP8266 and M5Unit-NFC; use 1.1.1 if available and record the actual versions (including board core and M5GFX) in `docs/DEVICE_LOG.local.md`. The APIs here were checked against upstream main and docs, not a locked release build. Prefer an ESP32 Arduino 3.x-compatible M5 board package; follow vendor defaults instead of guessing flash/PSRAM/USB options. If using a newer version, check changes with Claude before flashing.
3. Open `StackChanDuet/StackChanDuet.ino` in Arduino IDE. In `Config.h` both optional features must be `0`. Verify (compile) before connecting the device. If verification fails, copy the entire compiler output to Claude Code. Do not resolve it by changing pins, motor limits, flash layout or disabling safety checks. If library search fails, download the official BSP ZIP from GitHub and use Sketch > Include Library > Add .ZIP Library; install its dependencies separately. Avoid duplicate installed copies.
4. Optional baseline for diagnostics: verify the vendor RGB LED example (no need to upload it yet). It uses the same BSP and board. If a library or board issue occurs, this separates upstream setup problems from our sketch.
5. Place robot on a stable surface with ample head clearance, cable in the **base** USB-C port, no fingers near joints. The BSP powers servos briefly during initialization, even with our motion feature disabled. Connect only one robot. Enter download mode by holding RST until green indicator lights (about 3 seconds), then release. Choose the port that appears; upload the sketch. If it fails, close Serial Monitor, reconnect, enter download mode again, and check cable/port. Do not enable full flash erase.
6. If needed reset/power cycle. Open Serial Monitor at **115200 baud** with Newline or Both NL & CR. Send `status`. If serial is absent, check board USB CDC settings against official configuration and reselect the port after reboot. The robot should display DUET 1 and NO MOTION.

## 2 · Give it a personality

| Interaction | Expected result |
|---|---|
| Idle | Calm face, gentle blinking and bobbing, low-brightness teal breathing LEDs |
| Tap top sensor | Happy eyes, warm cheeks, amber breathing LEDs |
| Swipe forward on top | Curious eyes that look side to side, purple LEDs |
| Swipe backward on top | Sleepy eyes, blue LEDs; wakes after 10 seconds |
| Tap left half of display above bottom strip | Toggle sleepy/calm |
| Tap right half above bottom strip | Hello expression, green LEDs (radio off by default) |
| Tap bottom 35 pixels, or serial `stop` | Latching STOPPED state, red LEDs, reset to clear |

Serial commands: `status`, `happy`, `sleep`, `hello`, `stop`. Commands are case-sensitive. Non-sleepy reactions return to calm after 3.5 seconds. The screen is buffered (RGB565 sprite) and updated about 20 times/s; LEDs update in the same loop. Timing, touch event recognition and refresh performance are hardware-dependent. If sprite allocation fails, sketch locks motion and prints a message; see serial. If servo power-off causes BSP read timeouts/log spam, do not simply re-enable motion: investigate with the BSP source first.

Experiment: ask Claude to change only the Happy expression (eyes, cheeks, mouth and color). Edit the face renderer in the `.ino` and the palette in `Behavior.h`. Verify, run desktop tests, upload and compare. Give each robot a different personality by changing colors or idle timing; keep the shared safety envelope unchanged.

## 3 · Optional: the smallest possible nod

Leave motion off until the face and STOP behavior work reliably. This lab requires a human to confirm known-good calibration and a physically safe start position, plus serial opt-in. It will not automatically home, move on touch, or move on received packets. See SAFETY.md for the full sequence and stop conditions.

Set `DUET_ENABLE_MOTION` to `1`, keep radio `0`, verify/upload. Expect a motion-capable build, but no requested move on boot. Send `status`; the BSP-reported angles are **estimates**, not independently validated measurements. Only proceed if you know from the factory setup that calibration is correct, head is facing forward and physically near mid-pitch, and the estimates are within yaw ±15° / pitch 35–55°. If not, stop; do not force the head or change calibration/limits to pass this check. With clear space, type `arm`, then within 10 seconds `nod`. The intended target sequence is (0°, 50°) then (0°, 45°), speed parameter 150. Each step waits for the BSP to report idle and a minimum 500 ms; 2.5 s per step triggers a latching stop. It disarms after the nod; no repeat queue. Tap bottom or send `stop` to cancel, and physically power off if anything is unsafe. Head can settle when torque is released. These values are conservative targets, not proof of mechanical safety or a guarantee of bounded actual velocity.

## 4 · Optional: two robots say hello

This experiment uses ESP-NOW on 2.4 GHz directly, no Wi-Fi router, Internet, credentials, server or paid service. Start with **motion disabled on both**. In Config.h enable radio (`DUET_ENABLE_RADIO 1`), set `ROBOT_ID` to 1 for the first and 2 for the second; choose the same `PAIR_TAG` (a shared arbitrary 32-bit hex number) and channel for both. Verify and upload each separately. Record configurations in `docs/DEVICE_LOG.local.md`. Serial should say `radio ready` (otherwise troubleshoot board/core and radio init). Keep the robots near each other on a stable surface.

Tap right half of A's display above STOP (or send `hello`). A shows Hello immediately; B should show Hello and green breathing lights. B does not echo a reply; tap B to reverse the exchange. Observe `HELLO received` on the receiver. `HELLO send enqueue: OK` is only a local send submission, not delivery confirmation. Try again after 1.5 s; traffic and visual reactions are rate-limited. If it fails, check same channel/tag, different IDs, both radio-ready, nearby distance, not stopped, and ESP32 core version. The eight-byte packet is validated for magic, version, tag and opposite ID. It is unencrypted and unauthenticated; another nearby device could spoof it. No network command can move a motor; received messages never send a reply. This is deliberately not a secure protocol or guaranteed-delivery transport. Disable radio when finished.

## 5 · Develop together

On a computer with Python 3 and g++ (macOS: Xcode command line tools, Linux: distro compiler, Windows: MSYS2/MinGW g++ or WSL), run `python3 tests/run.py` (Windows `py tests/run.py`). Set environment variable `CXX` to `clang++` if preferred. The runner compiles the actual shared header and uses assertions to test mood timing, blink/bob palette bounds, clock rollover, target limits, nod stages, cancel/timeout, message checks and cooldown. No Arduino or robot needed. This does NOT compile the Arduino adapter or exercise real touch, motors, pixels or radio. See docs/VALIDATION.md.

Suggested next challenges: invent a shy robot and a mischievous robot; make a touch rhythm game; add a non-moving “wave” light pattern; build a two-robot call-and-response protocol with message IDs and a bounded retry timer; add a local serial log viewer. Leave camera/mic and AI services out until you explicitly decide to explore them.

## Project map

- `StackChanDuet/StackChanDuet.ino` — hardware adapter, avatar renderer, touch/serial controls and optional motion gate
- `StackChanDuet/Behavior.h` — pure C++ mood, animation and motion scheduler, protocol helpers
- `StackChanDuet/Config.h` — build flags, IDs and pairing tag
- `StackChanDuet/Radio.h` — optional ESP-NOW, queued receive events
- `tests/` — desktop tests, no third-party packages
- `CLAUDE.md` — repository instructions for your coding companion
- `docs/` — safety, recovery, source evidence, verification log

Enjoy making them your own. The first milestone is a little robot that feels alive before it ever moves its head.
