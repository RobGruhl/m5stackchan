# StackChan Duet — Original Firmware Project

> **Historical notes** · The setup, safety instructions and test status below describe the original export. Use the [current workshop guide](README.md) and [back up each robot](docs/BACKUP.md) before any upload.

*A father-and-son Christmas robotics laboratory · December 2026*

This document exports the original StackChan Duet project discussion, alongside the actual project documentation from the archived starter firmware. It is the companion to the later audio-engine design, not a new firmware release.

## Project files

- [Current workshop guide](README.md)
- [Arduino/C++ firmware](StackChanDuet/StackChanDuet.ino) and [desktop tests](tests/behavior_test.cpp)
- [Companion audio design](docs/StackChan-Duet-Audio-Engine.md)
- [Official StackChan documentation](https://docs.m5stack.com/en/StackChan)
- [Official StackChan-BSP repository](https://github.com/m5stack/StackChan-BSP)

### Project brief

Build a first programming project for two M5Stack StackChan ESP32-S3 robots that a father and son can explore together with Claude Code. Include expressive faces, lights, touch interaction, supervised motion experiments, an optional local greeting between robots, and a path back to factory firmware. Distinguish desktop tests from hardware observations and avoid paid services or extra accessories.

### The idea

Each of you creates a little robot with its own personality, and then you teach the two robots to interact. Claude Code is a development partner, not a runtime dependency. The introductory firmware requires neither paid APIs nor a cloud service, Wi-Fi router, expansion board or external servo.

The first milestone is a robot that feels alive before it ever moves its head. The larger opportunity is to develop a little character performance engine, and ultimately a continuing shared software and robotics laboratory.

## 1. What the starter project contains

The project targets the official assembled M5Stack StackChan K151/K151-R (not the DIY Stack-chan project or a generic bare CoreS3), with its ESP32-S3 controller, 320 × 240 touch display, three-zone top touch sensor, two servos and 12 RGB LEDs.

| Expression | Display animation | Light behavior | Interaction |
|---|---|---|---|
| Calm | Gentle breathing/bobbing and periodic blinking | Dim teal breathing | Idle state |
| Happy | Smiling eyes and warm cheeks | Amber breathing | Top sensor tap |
| Curious | Gaze shifts from side to side | Purple breathing | Forward swipe |
| Sleepy | Closed eyes and quiet expression | Blue breathing | Backward swipe / left screen |
| Hello | Animated greeting and cheeks | Green breathing | Right screen / optional peer greeting |
| Stopped | STOPPED status and current face | Constant red | Bottom screen or local serial stop |

Stopped is a latched control condition rather than a sixth emotional state. There are no requested mechanical movement commands at startup. Movement and radio are separate, disabled-by-default experiments.

## 2. Christmas programming adventure

1. **It's alive.** Compile and flash a first custom firmware with the motion and radio flags disabled. Observe expressions, blinking, breathing colors and touch reactions. Learn the edit/compile/upload cycle.
2. **Two personalities.** Give the robots distinctive palettes, expressions and timing. One can be enthusiastic and mischievous, the other sleepy, shy or skeptical.
3. **Physical interaction.** Explore top sensor gestures and display regions first. Optionally perform a single small supervised nod after confirming calibration and clear space. Keep motion opt-in.
4. **Robot telepathy.** Enable the optional ESP-NOW peer greeting, without requiring a router or internet connection.
5. **Invent something together.** Develop a shared language, a touch rhythm game, emotional state machine, robot theater or local debugging tools.

## 3. Firmware architecture

```mermaid
flowchart TD
    T[Top sensor + screen] --> H[Main loop]
    S[USB serial] --> H
    R[Optional ESP-NOW receive queue] --> H
    H --> B[Behavior engine: mood and timing]
    B --> F[Face renderer]
    B --> L[LED renderer]
    F --> BSP[Official M5StackChan BSP]
    L --> BSP
    S --> G[Separate local motion gate]
    G --> N[Bounded nod scheduler]
    N --> BSP
```

Remote input can change faces and lights, never motors. Touch can change expression or request stop, but cannot arm or initiate a movement. The separate local serial control path requires a finite explicit arm/nod sequence.

The shared pure C++ behavior header is separated from the Arduino adapter, so many logic tests can run on a normal desktop computer without flashing or connecting the devices.

```text
stackchan-duet/
├── README.md
├── CLAUDE.md
├── .gitignore
├── StackChanDuet/
│   ├── StackChanDuet.ino
│   ├── Behavior.h
│   ├── Config.h
│   └── Radio.h
├── tests/
│   ├── behavior_test.cpp
│   └── run.py
└── docs/
    ├── SAFETY.md
    ├── RECOVERY.md
    ├── SOURCES.md
    ├── VALIDATION.md
    └── DEVICE_LOG.md
```

| Component | Role |
|---|---|
| StackChanDuet.ino | Hardware adapter, buffered display, LED rendering, touch, serial commands, motion gate |
| Behavior.h | Mood state, blink/gaze/bob animation, color palettes, motion clamping and finite nod scheduler, radio packet validation, cooldown |
| Config.h | Build-time motion/radio flags, robot identity, common pairing tag and radio channel |
| Radio.h | Optional ESP-NOW sender and bounded receive queue; no motor commands |
| tests/ | Native C++ tests of the shared behavior header |
| CLAUDE.md | Coding companion workflow, guardrails and candidate prompts |
| docs/ | Provenance, recovery procedure, safety limits, acceptance tests and device log |

## 4. Local robot-to-robot communication

ESP-NOW provides direct wireless messaging between the two ESP32 devices. The starter experiment uses a fixed eight-byte versioned message with a magic identifier, version, robot ID and common pairing tag. Messages are validated, receive events queued, and transmissions/reactions rate-limited.

- Set a different robot ID on each unit.
- Set the same channel and pairing tag on both.
- Keep motion disabled during radio bring-up.
- Tap the right half of A's display to send a HELLO; B displays Hello and green lights. Tap B to reverse the exchange.
- Do not automatically reply to received greetings. This avoids runaway exchanges.
- This is unauthenticated, unencrypted, best-effort local broadcast. Pairing tag and ID checks are not cryptographic authentication, and a send submission is not proof of delivery.

[ESP-NOW official API guide](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/network/esp_now.html)

Potential future vocabulary (only HELLO is implemented in the archived starter):

| Message | Possible reaction |
|---|---|
| HELLO | Smile and glow green |
| JOKE | Laugh or show amused expression |
| BORED | Look impatient |
| GOODNIGHT | Sleepy expression |
| YOUR_TURN | Continue a finite shared game |
| SECRET | Display a designated expression; not a private/secure message |

## 5. Setting up Claude Code

Install [Arduino IDE](https://www.arduino.cc/en/software) and follow the [official StackChan Arduino guide](https://docs.m5stack.com/en/arduino/stackchan/program). The target described by the manufacturer is **M5CoreS3**. The original project inspected the M5StackChan BSP and its dependencies, including M5Unified, IRremoteESP8266 and M5Unit-NFC; record the actual matching installed versions.

Unzip the archive, open its root in Terminal, then run:

```bash
cd stackchan-duet
claude
```

An opening prompt from the original conversation:

> Read README.md and CLAUDE.md and familiarize yourself with our StackChan Duet project.
>
> You're our collaborative robotics programming partner. We have two official M5Stack StackChan robots and want to learn to program them together.
>
> First, explain the architecture and run the desktop tests. Then guide us through setting up the Arduino development environment and getting our first animated face running.
>
> Help us understand the code as we go. Make small, testable changes and explain the interesting engineering concepts behind them.
>
> Our first creative goal is to give the two robots distinctly different personalities.
>
> Don't enable movement, flash a device, change servo calibration or install additional software without our explicit approval. Follow the safety and verification instructions in the repository.

The detailed CLAUDE.md included in the ZIP is reproduced in Appendix B.

## 6. Movement restrictions and recovery

The original research identified two important details in the public BSP:

- The BSP enables servo power during initialization, even when no intentional gesture is requested.
- Its generic home function targets pitch zero, whereas the manufacturer servo example recommends a pitch operating range of 5°–85°. The project intentionally avoids that home function and continuous rotation.

See [BSP motion implementation](https://github.com/m5stack/StackChan-BSP/blob/main/src/utils/motion/motion.cpp), [BSP startup implementation](https://github.com/m5stack/StackChan-BSP/blob/main/src/M5StackChan.cpp), and the [manufacturer servo tutorial](https://docs.m5stack.com/en/arduino/stackchan/servo).

| Parameter | Original project choice |
|---|---|
| Motion feature | Disabled by default |
| Horizontal target | −15° to +15° |
| Vertical target | 35°–55° |
| BSP speed parameter | 100–200 of 1,000; not degrees/sec |
| Activation | Local serial arm; expires after 10 seconds |
| Gesture | One finite nod, no repeat queue |
| Timeout | 2.5 seconds per step |
| Software stop | Latching until reset |
| Wireless motor control | Not permitted |

These software targets are not independently validated physical safety limits. The software stop cannot guarantee physical cessation of motion. Use the manufacturer's power-off procedure if anything appears unsafe, accounting for the device's battery. Never force the head or bypass the start-pose check.

Before flashing, keep one robot on factory firmware as reference, document its normal operation and calibration, and download the appropriate official recovery image. The [official product documentation](https://docs.m5stack.com/en/StackChan) contains M5Burner restoration instructions. The original recovery guide in Appendix D covers downloading the official image, the base USB-C connection, entering download mode, selecting the port, burning, restarting, and rechecking calibration. Factory restoration may not preserve individual saved settings.

## 7. Testing: what was and wasn't verified

Previously executed and passed: native C++ compilation (warnings treated as errors), tests against the actual shared behavior header, and ZIP integrity checks. The archive was recovered and its ZIP integrity verified again during this export.

The native tests cover emotional state timing, blink phase, gaze changes, brightness bounds, rollover-safe timers, pose clamps, movement sequence/no-overlap logic, cancellation, timeout, packet validation and rate limiting.

Not yet verified in the original project: an ESP32 Arduino build against installed libraries, real LCD rendering, serial/USB configuration, top/display touch, servo calibration and actual motion, torque/power behavior and stop latency, physical ESP-NOW communication and factory restoration.

The source/API inspection was not a pinned dependency build. Do not confuse passing shared C++ logic tests with hardware validation. The archive is intact but has not been updated or recompiled in the course of this export.

## 8. Where we could take it next

The original vision was a **personality engine**: persistent emotional states, memories, preferences, curiosity, relationships and simple shared language. An eventual local MCP server might allow Claude Code to interact with the robots through a restricted interface.

The immediate follow-on project is the separately exported audio design:

- Procedural sounds, locally generated or prerecorded speech.
- Optional ElevenLabs high-quality voice generation during authoring.
- FFmpeg mastering tuned for the small speaker, including high-pass filtering, optional virtual bass, presence EQ, compression and loudness control.
- Embedded audio playback synchronized to expressions and lights.
- An offline performance asset compiler and eventually finite robot-to-robot dialogue.

These are follow-on ideas; the archived starter firmware does **not** implement the proposed audio engine. Preserve the original physical-motion gate and STOP behavior during extensions. Do not put API keys or paid service dependencies on the robots.

---

# Appendices — original project documentation

The following sections reproduce the documentation files inside the verified original ZIP. Their relative Markdown links and headings are preserved from the repository and refer to files after extracting that archive. The originals in the ZIP remain unchanged.


---

## Appendix A — `README.md`

# StackChan Duet
### A father-and-son Christmas robotics lab · December 2026

Two little robots, one shared codebase. Give each a personality, then teach them to say hello to each other. No LLM API, cloud backend, account, phone app, expansion board or external servo is needed by this project. Claude Code is an optional development partner using whatever access you already have; it is not a runtime dependency. You need the official assembled StackChan (K151/K151-R), a computer, and a USB-C **data** cable. A single cable/computer works for both robots sequentially; two are convenient, not required.

**Status:** shared C++ logic tested on a desktop; ESP32 sketch and radio not compiled against the actual Arduino libraries here, and no hardware was connected. Treat the first device run as a supervised bring-up, not validated firmware. Read [Safety and acceptance](docs/SAFETY.md) and [Factory recovery](docs/RECOVERY.md) before flashing. Do not skip the factory baseline. All code is editable.

## 0 · Meet your robots

The official assembled StackChan uses CoreS3 (ESP32-S3), a 320×240 touch display, three-zone top touch sensor, two servos and 12 body RGB LEDs. This is not the original DIY Stack-chan or a generic bare CoreS3. The horizontal motor can rotate continuously, but we deliberately do not use that capability. Camera, microphones, NFC, IR and speaker remain unused. [Official hardware](https://docs.m5stack.com/en/StackChan) · [Arduino BSP](https://github.com/m5stack/StackChan-BSP).

Before uploading: keep one robot factory-stock as a reference, confirm its face, touch, LEDs and normal movement using available factory functions, record SKU, firmware version and any calibration/settings, and download the official recovery image using M5Burner. The vendor's mobile app/account may be necessary for some factory features, but not this sketch. Photograph the normal resting position. If the factory image is unavailable, postpone overwriting that robot. Read RECOVERY.md for backup cautions.

## 1 · Set up the workshop

1. Unzip the project. Open this root folder in your editor or terminal; run `claude` there if installed. Read CLAUDE.md. You can do everything manually too.
2. Install [Arduino IDE 2](https://www.arduino.cc/en/software). Follow the [official StackChan Arduino quick start](https://docs.m5stack.com/en/arduino/stackchan/program), including the linked M5Stack Board Manager setup. Select **M5CoreS3** (not a random ESP32-S3 target). In Library Manager install **M5StackChan** and all offered dependencies. The inspected upstream manifest was version 1.1.1, with M5Unified, IRremoteESP8266 and M5Unit-NFC; use 1.1.1 if available and record the actual versions (including board core and M5GFX) in docs/DEVICE_LOG.md. The APIs here were checked against upstream main and docs, not a locked release build. Prefer an ESP32 Arduino 3.x-compatible M5 board package; follow vendor defaults instead of guessing flash/PSRAM/USB options. If using a newer version, check changes with Claude before flashing.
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

This experiment uses ESP-NOW on 2.4 GHz directly, no Wi-Fi router, Internet, credentials, server or paid service. Start with **motion disabled on both**. In Config.h enable radio (`DUET_ENABLE_RADIO 1`), set `ROBOT_ID` to 1 for the first and 2 for the second; choose the same `PAIR_TAG` (a shared arbitrary 32-bit hex number) and channel for both. Verify and upload each separately. Record configurations in DEVICE_LOG.md. Serial should say `radio ready` (otherwise troubleshoot board/core and radio init). Keep the robots near each other on a stable surface.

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


---

## Appendix B — `CLAUDE.md`

# StackChan Duet — Claude Code instructions

You are our collaborative robotics programming partner. Teach by making one small, reviewable change at a time. The two devices are official assembled M5Stack StackChan K151/K151-R (CoreS3/ESP32-S3), not generic DIY builds. Start by reading README.md, docs/SAFETY.md, docs/SOURCES.md and docs/VALIDATION.md. Ask us to observe behavior rather than guessing what the hardware did.

## Workflow

- First inspect git status and the current files. Explain the intended change briefly. Keep the first iteration to an expression or light animation. Preserve existing user edits. Use small commits only if asked, and no pushes without permission.
- Run `python3 tests/run.py` (or `py tests/run.py` on Windows). Add regression assertions for behavior changes. Distinguish successful native tests, Arduino compilation and real hardware observations; do not claim one proves another.
- If an Arduino CLI is installed, discover board IDs via `arduino-cli board listall` and ports via `arduino-cli board list`; use the actual M5CoreS3 FQBN and options verified from the official guide / IDE, not a guessed identifier. Example command shape: `arduino-cli compile --fqbn <verified-fqbn> StackChanDuet`. Otherwise use Arduino IDE Verify. Record installed core/library versions in docs/DEVICE_LOG.md. Do not silently update dependencies. Investigate compiler errors against the exact installed headers and examples before editing calls.
- Before any upload, ask which physical robot and port is connected and obtain explicit approval. Never automatically flash, erase, recalibrate, install software, run arbitrary downloaded scripts, or change firmware partitions. Do not touch the second factory reference until we have a working first robot and recovery plan.
- Use docs/DEVICE_LOG.md to write observations supplied by humans, not fabricated pass results. Keep motion and radio off by default; restore flags to 0 in shared baseline after experiments. Keep per-device configuration out of public repos if it contains personal data. No credentials needed.

## Nonnegotiable physical safety

- Read docs/SAFETY.md. The BSP starts servo power during begin(); the sketch is not a hardware interlock. Do not call goHome(), rotateX/rotateYaw, setCurrentPostionAsHome, raw servo drivers or broaden the target envelope. No continuous rotation, automatic motion on startup, or unattended motion.
- Any experiment that changes physical movement needs separate human approval. All requested poses go through `bounded()`; the first lab stays within yaw ±15°, pitch 35–55°, speed 100–200. Do not treat those as independently verified safe hardware limits. Never derive positions directly from a message or touch event.
- Require verified factory calibration, physical clearance, local serial arm, short arm expiry, a single finite gesture, a timeout per stage and a latching stop. Never bypass the start-pose check to get a demo working. The stop is not a safety-rated emergency stop; tell us to physically power off if movement is unsafe. Do not force the head by hand.
- Keep receive callbacks nonblocking and free of display/motor work. Only the main loop reacts to validated events. Radio is unauthenticated, unencrypted and best effort. Incoming packets may change only face and lights. Never add motor commands to the radio protocol.
- No paid APIs, cloud dependency, recording, camera/mic access, or additional hardware unless we request it. No web-facing listener.

## First prompt to try

“Read this repository and CLAUDE.md. Explain how the face animation and touch interactions work in a couple of minutes. Run the desktop tests. Then help us make the Happy face more expressive, without changing movement or radio. Show the diff and tell us what to check when we upload it.”

## Next prompts

“Give robot 2 a shy personality using only a new mood and LED palette. Add tests.”

“Guide us through the documented nod bring-up step by step. Do not upload or arm the robot yourself; ask us to confirm each physical observation.”

“Help us compile the ESP-NOW experiment using our installed Arduino version, and diagnose any issues without enabling motion.”


---

## Appendix C — `docs/SAFETY.md`

# Safety and supervised acceptance

This is a hobby experiment with moving machinery, not production or safety-certified firmware. Treat all outputs as requests, not proof of physical behavior. Keep children/pets, hair, fingers, loose clothes, cables and objects away from joints. Use a stable table with ample clearance. Keep the base cable slack and the power button accessible. Do not force or twist a powered or possibly powered head. Avoid unattended operation. If the head moves unexpectedly, buzzes, stalls, heats, jerks or encounters resistance, stop and power off; unplugging USB alone may not stop a battery-powered device. Follow the vendor's power-off procedure and confirm the robot is actually off.

## Why the conservative design

The vendor servo example gives pitch 5–85° as its recommended operating range, and warns against end stops. It expresses angles in 0.1° units and speed as 0–1000 (not degrees/s). This sketch requests only yaw -15–15° / pitch 35–55° / speed 100–200. The scripted gesture is yaw 0, pitch 50 then 45, speed 150. These are project choices; not mechanically validated on either unit. `goHome()` targets pitch 0 in the inspected BSP and is intentionally avoided. No recalibration, direct raw bus commands, or continuous rotation.

Upstream `begin()` turns on servo power and starts a motion task, with initialization reading positions and releasing torque. The default sketch explicitly releases torque and disables servo power after `begin()`; it cannot prevent upstream initialization effects. The BSP motion task may still poll unpowered servos; verify that it does not cause slowdowns or logging issues on your device. In the optional motion build servo power remains enabled and no movement is requested until a local arm/nod pair. The BSP may report animation estimates or fall back on invalid reads. Thus checking the angle window is only an additional guard, not a calibration check or reliable position sensor. The user must confirm the physical position and calibration from factory operation. Stop disarms and requests motion stop, disables torque and cuts servo power in a motion build; power cut may cause the head to settle. The stop is software-dependent, and cannot guarantee immediate motor cessation if the loop or bus is blocked. No mechanical emergency-stop circuit is provided.

## Acceptance checklist (all hardware items initially NOT RUN)

Perform on one unit first. Record results, board versions and observations in DEVICE_LOG.md. If any step fails, don't advance.

| Step | Action | Pass criterion |
|---|---|---|
| A | Factory baseline & restoration download | Correct SKU, available factory image, normal head operation, known calibration recorded |
| B | Compile defaults, no radio/motion | IDE Verify succeeds with real BSP |
| C | Flash default, observe startup | No unexpected sustained motion; idle face renders; power-off procedure available |
| D | Top click and both swipe directions | Expected happy/curious/sleepy reactions; no motion |
| E | Screen left/right, idle & serial commands | Correct expressions, smooth-enough display, modest lights, expected timeouts |
| F | Bottom STOP and serial stop (separate resets) | STOPPED / red, input no longer changes expression, reset clears latch; no movement |
| G | Radio-only builds on A/B | Both ready, bidirectional hello without automatic reply; movement remains off |
| H | Wrong tag or wrong ID, radio only | No remote reaction; stop still works |
| I | Optional motion build, safe start | Verify succeeds, no commanded movement at boot, status in range and physical pose confirmed independently |
| J | Unarmed nod, then arm without nod for 10s | No movement; arm expires |
| K | Local arm then single nod | Small finite gesture and disarm, no stall/jerk/heating; power off if unsafe |
| L | Optional cancel during supervised gesture | STOP latch, no further commanded moves; never deliberately obstruct the motors to test timeout |
| M | Restore one robot if desired | Official firmware boots and baseline functions return; calibration/settings may require vendor setup |

If the angle window fails or calibration is uncertain, skip K/L. Do not move the head by hand to satisfy the test. Do not try to simulate a jam. Host tests cover software timeout without hardware stress. A nonmoving lab is a complete first project in its own right.


---

## Appendix D — `docs/RECOVERY.md`

# Restoring factory firmware

Authoritative instructions: https://docs.m5stack.com/en/StackChan (section “Restore Factory Firmware”). This is for the assembled StackChan, **not** a generic CoreS3 factory image.

## Before flashing custom code

- Keep one unit untouched until the other is working. Note SKU, factory firmware version, relevant settings and account/pairing information. Record existing head calibration where available. Do not change factory calibration just to prepare this project.
- Obtain the official StackChan firmware in the free M5Burner tool before any upload. Download M5Burner via the links on the official product page for your OS; on Apple Silicon the linked x64 build may need Rosetta. Follow vendor installation instructions. Sign-in may be needed for vendor tools/features; there is no such dependency in the custom sketch.
- Flashing replaces the application and may affect partitions or saved settings. The upstream BSP uses NVS for servo zero positions. Avoid full-chip erase; a factory image is not necessarily a backup of per-device calibration, pairing or user data. Do not promise settings will survive. If preserving the exact original state is important, first investigate a read-only full flash backup with the installed Espressif esptool version, verified port and actual flash size; store it privately (it may contain credentials). Flash encryption/security settings can prevent meaningful restoration. Do not blindly restore dumps to another device. The project does not include an automated backup or recovery script.

## Official restore workflow

1. Open M5Burner, search **StackChan**, filter **Only Official**, select the firmware appropriate to your exact hardware, and Download. Do not select unrelated CoreS3/DIY firmware.
2. Connect just that robot by a USB-C data cable at its base, with the head clear. Turn it on. Grant OS USB/serial permission if requested. Close Arduino Serial Monitor and any other port users.
3. Select Burn and the correct serial port. To identify it, compare the list with robot connected and disconnected. If missing, hold RST around 3 seconds until the adjacent indicator turns green, then release; select the newly enumerated port.
4. Select Start and let the burn complete. Do not unplug or interrupt power. Reset or power-cycle as needed; observe the factory screen with head clearance.
5. Recheck baseline functions and calibration. If factory setup needs the StackChan World app or pairing, follow the official product guide. Do not force the head or overwrite zero positions to fix unexpected movement. Contact M5Stack support for hardware/calibration issues.

If burn fails, check a known data cable, the correct download-mode port, permissions, and power. Try a supported computer/tool version rather than erasing flash or changing addresses. Follow vendor guidance if it requests an erase, after considering loss of settings. Factory restoration is documented but was not performed for this project.


---

## Appendix E — `docs/SOURCES.md`

# Upstream evidence and assumptions

Reviewed December 4, 2026. Upstream pages and main branch may change; this is a source/API inspection, not a pinned dependency lock or successful firmware build. No upstream code is bundled; the project calls public APIs.

| Source | Evidence used |
|---|---|
| [Product page](https://docs.m5stack.com/en/StackChan) | K151/K151-R, hardware, restore factory firmware, ports and download mode |
| [BSP repository](https://github.com/m5stack/StackChan-BSP) | Official Arduino library; required dependencies, MIT license |
| [Library manifest](https://github.com/m5stack/StackChan-BSP/blob/main/library.properties) | Observed version 1.1.1, M5Unified, IRremoteESP8266, M5Unit-NFC |
| [Arduino quick start](https://docs.m5stack.com/en/arduino/stackchan/program) | M5CoreS3 board, M5StackChan install and upload procedure |
| [RGB example](https://docs.m5stack.com/en/arduino/stackchan/rgb) | 12 LEDs, setRgbColor/refreshRgb |
| [Top touch example](https://docs.m5stack.com/en/arduino/stackchan/touchsensor) | update(), wasClicked(), wasSwipedForward(), wasSwipedBackward() |
| [Screen touch](https://docs.m5stack.com/en/arduino/stackchan/touch) and [servo UI example](https://docs.m5stack.com/en/arduino/stackchan/servo) | Display().getTouch coordinates; pitch/angle/speed guidance |
| [BSP header](https://github.com/m5stack/StackChan-BSP/blob/main/src/M5StackChan.h) | Display(), showRgbColor(), setServoPowerEnabled(), Motion and TouchSensor |
| [BSP implementation](https://github.com/m5stack/StackChan-BSP/blob/main/src/M5StackChan.cpp) | Startup powers servos, NVS zero calibration, power control, LED helper |
| [Motion header](https://github.com/m5stack/StackChan-BSP/blob/main/src/utils/motion/motion.h) / [implementation](https://github.com/m5stack/StackChan-BSP/blob/main/src/utils/motion/motion.cpp) | move(x,y,speed), stop(), isMoving(), getCurrentX/YAngle(), torque API; goHome targets 0,0 |
| [Servo implementation](https://github.com/m5stack/StackChan-BSP/blob/main/src/utils/motion/servo.cpp) | Initialization, animation estimates, torque release, async updates |
| [Factory source](https://github.com/m5stack/StackChan) | Vendor warns against forcing motor-connected parts |
| [ESP-NOW](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/network/esp_now.html) | peer/channel setup and nonblocking receive callback; Arduino/IDF API version differences |

**Unverified integration:** M5Canvas allocation/rotation and coordinate alignment, actual board configuration, BSP behavior after motor power cut, serial CDC port, real servo response/stop and receiver callbacks on the installed ESP32 board package. The source targets the official APIs above. If they differ from your installed version, inspect and adapt narrowly; do not bypass safety. The radio code supports the usual ESP-IDF 4.x and 5.x receive callback signatures; only actual compilation can establish compatibility. The project avoids network dependencies and external assets after toolchain installation.


---

## Appendix F — `docs/VALIDATION.md`

# Validation record

## Executed in project preparation

`python3 tests/run.py` — PASS. This compiles `tests/behavior_test.cpp` with g++ using C++11, warnings as errors, and executes assertions against the exact shared Behavior.h used by the sketch. No external Python packages or mocking framework.

Test groups: mood expiry, blink timing, gaze movement, brightness bounds, unsigned clock rollover, clamp bounds and window, nod progression and overlapping-request refusal, cancellation, timeout and rollover, hello packet encoding and rejection (wrong length/tag/version/ID/null), cooldown and rollover.

## Source inspection (not compile tests)

Checked public BSP header/implementation, examples for RGB, touchscreen, top sensor, and motion, plus upstream servo power/startup and ESP-NOW callback guidance. See SOURCES.md.

## NOT RUN / outstanding

- Real Arduino/ESP32 build of any flag combination: Arduino CLI and ESP32 toolchain were not available in the preparation environment.
- Upload, serial, display sprite allocation/rotation, LED color and brightness, touch direction and event recognition.
- Startup, calibration, actual motor trajectories, torque/power behavior, stop latency, bus errors, and thermal/stall behavior.
- ESP-NOW initialization, transmission, packet reception, and interference handling on physical robots.
- Actual factory recovery and settings retention.

Native tests verify deterministic logic only. They cannot prove hardware safety, electrical behavior, radio compatibility or successful Arduino compilation. Use the supervised acceptance checklist in SAFETY.md. If you edit the firmware, re-run tests and compile the exact flag combination you intend to upload. Record actual results in DEVICE_LOG.md.


---

## Appendix G — `docs/DEVICE_LOG.md`

# Workshop log — fill in together

| Field | Robot 1 | Robot 2 |
|---|---|---|
| SKU / hardware revision | | |
| Factory version | | |
| Known-good factory calibration / resting pose | | |
| Recovery image downloaded | | |
| Arduino IDE / M5 board core | | |
| Exact board / USB settings | | |
| M5StackChan / M5Unified / M5GFX versions | | |
| IRremoteESP8266 / M5Unit-NFC versions | | |
| Port (local reference) | | |
| Motion enabled / Radio enabled | | |
| Robot ID / channel | | |
| Compile result | NOT RUN | NOT RUN |
| Hardware acceptance steps (A–M) | NOT RUN | NOT RUN |
| Factory recovery result | NOT RUN | NOT RUN |

## Experiment notes

Date / change / expected behavior / test command / observed result / next step:

-
