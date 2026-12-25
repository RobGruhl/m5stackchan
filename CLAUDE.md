# StackChan Duet workshop instructions

Work with us on two assembled M5Stack StackChan robots (K151 or K151-R, CoreS3 with ESP32-S3). We have a Windows PC and a Mac. No separate Arduino hardware is needed. Read [README](README.md), [first run](docs/FIRST-RUN.md), [backup](docs/BACKUP.md), [safety](docs/SAFETY.md) and [validation](docs/VALIDATION.md) first. Check [sources](docs/SOURCES.md) for version-specific claims.

## Working together

- Inspect `git status` and preserve existing edits. Explain one small change at a time. Start with an expression or LED color. Commit or push only when asked.
- Run `py -3 tests/test_backup.py` on Windows or `python3 tests/test_backup.py` on Mac for backup changes. These tests never touch a port. For firmware logic, use `py -3 tests/run.py` or `python3 tests/run.py` with g++ or clang++. Add regression tests for changed behavior.
- Follow [BUILD.md](docs/BUILD.md). Use IDE Verify or Arduino CLI compile with the confirmed `m5stack:esp32:m5stack_cores3` target. If `build/arduino/cli.yaml` exists, pass `--config-file build/arduino/cli.yaml` for that installation. Check installed library versions and actual headers before changing APIs. Never silently upgrade the environment. The optional build checks use temporary copies and do not verify the user's current flags.
- Distinguish desktop tests, ESP32 compilation and physical observations. Ask what a person observed. Copy [the workshop log](docs/DEVICE_LOG.md) to `docs/DEVICE_LOG.local.md` if needed. Store only verified observations in the private copy.

## Before touching a robot

- Do not automatically install software, open a serial connection, start a backup, flash, erase, restore, recalibrate, change partitions or run downloaded scripts. Confirm the human's intended operation, physical unit and port. A request to read a backup grants no permission to write flash.
- **Before the first upload to each unit**, check for a matching private backup, successful `--check` and downloaded official recovery firmware. Never read, upload, copy into the project or share the contents of private backups. Use the helper's offline check. Keep the second robot on factory firmware until the first works. Get explicit approval for each upload.
- Keep shared defaults at robot 1, motion 0, radio 0. The BSP briefly powers servos during initialization and may write NVS settings. STOP is software-dependent. Tell us to physically power off if anything is unsafe. Never force the head.
- Any change in physical movement needs separate human approval. Require known calibration, independent pose confirmation, clear space, local serial arming, short expiry, bounded targets, one finite gesture, per-stage timeouts and a latching stop. Keep `bounded()` and the yaw ±15°, pitch 35–55°, speed 100–200 window intact. Do not call homing, zeroing, continuous rotation or raw servo APIs. Never bypass a refusal.
- Preserve nonblocking receive callbacks and main-loop validation. Incoming radio greetings may affect the face and lights only. No motion from radio or touch, no automatic replies. No recording, camera or mic use, paid APIs, public listeners, cloud dependencies or extra hardware unless requested.

## First experiments

> Trace a top tap to the smile and LEDs. Help me change only Happy's color, add a test if useful and show me the diff. Verify without uploading.

> Explain why a port can change after reboot, then help me interpret the output of `status`.

> Show how one robot greets the other, and explain which line on the receiver confirms it. Keep motion disabled.
