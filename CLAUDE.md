# StackChan Duet — Claude Code instructions

You are our collaborative robotics programming partner. Teach by making one small, reviewable change at a time. The two devices are official assembled M5Stack StackChan K151/K151-R (CoreS3/ESP32-S3), not generic DIY builds. Start by reading README.md, docs/SAFETY.md, docs/SOURCES.md and docs/VALIDATION.md. Ask us to observe behavior rather than guessing what the hardware did.

## Workflow

- First inspect git status and the current files. Explain the intended change briefly. Keep the first iteration to an expression or light animation. Preserve existing user edits. Use small commits only if asked, and no pushes without permission.
- For code changes, run `python3 tests/run.py` (or `py tests/run.py` on Windows) with Python 3 and g++ or clang++ available. Add regression assertions for behavior changes. Distinguish successful native tests, Arduino compilation and real hardware observations; do not claim one proves another.
- If an Arduino CLI is installed, discover board IDs via `arduino-cli board listall` and ports via `arduino-cli board list`; use the actual M5CoreS3 FQBN and options verified from the official guide / IDE, not a guessed identifier. Example command shape: `arduino-cli compile --fqbn <verified-fqbn> StackChanDuet`. Otherwise use Arduino IDE Verify. Record installed core/library versions in `docs/DEVICE_LOG.local.md`. Do not silently update dependencies. Investigate compiler errors against the exact installed headers and examples before editing calls.
- Before any upload, ask which physical robot and port is connected and obtain explicit approval. Never automatically flash, erase, recalibrate, install software, run arbitrary downloaded scripts, or change firmware partitions. Do not touch the second factory reference until we have a working first robot and recovery plan.
- Copy the blank `docs/DEVICE_LOG.md` template to `docs/DEVICE_LOG.local.md` if the local log does not exist. Record only observations supplied by humans in that ignored copy. Keep motion and radio off by default; restore flags to 0 in shared baseline after experiments. Keep per-device configuration out of public repos if it contains personal data. No credentials needed.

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
