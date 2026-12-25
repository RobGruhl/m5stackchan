# What has been checked

December 25, 2026 · Apple Silicon Mac · [Tool versions and commands](BUILD.md)

**No physical robot was connected.** All device behavior in the guides is expected behavior. Native Windows, actual USB ports, factory contents, uploads, movement, touch accuracy, battery starts, radio delivery and factory restore still need hands-on checks.

## Factory backup

- `python3 tools/backup_factory.py --probe` found the bundled Espressif esptool 5.3.0. [Backup tests](../tests/test_backup.py) passed with Python 3.13 and 3.15. The tests use synthetic bytes and an exact list of permitted tool arguments. They cover identical reads, offline verification, corruption, short or differing reads, unexpected headers, a changed chip, protection, missing identification, wrong capacity, existing backups, duplicate labels and invalid ports.
- In an additional Mac integration test, the real esptool 5.3.0 executable talked to a simulated ESP32-S3 over a private virtual serial port. The input was a locally built 16 MiB Duet image. Two complete `read-flash` operations, the byte comparison, saved hash check, separate offline `--check` and direct comparison to the original file all passed. The tool reported that it stayed in the bootloader after each operation. No robot port was opened.
- The virtual port rejected a change to 460800 baud. The backup helper now keeps 115200 for both reads. This is separate from the Arduino IDE's upload speed. The simulator cannot verify a physical USB driver, real chip protection settings, the contents of factory flash or a future restore.

## Firmware compilation

[check_builds.py](../tests/check_builds.py) used Arduino CLI 1.6.1, M5Stack 3.3.10, M5StackChan 1.1.1, M5Unified 0.3.2 and M5GFX 0.3.2 with `m5stack:esp32:m5stack_cores3`. It compiled temporary copies. The shared configuration stayed at ID 1, radio off and motion off.

| Robot ID | Radio | Motion | Program bytes | Static RAM bytes | Result |
|---|---|---|---:|---:|---|
| 1 | Off | Off | 604,787 | 29,144 | Pass |
| 2 | Off | Off | 604,787 | 29,144 | Pass |
| 1 | On | Off | 1,167,935 | 51,360 | Pass |
| 2 | On | Off | 1,167,939 | 51,360 | Pass |
| 1 | Off | On | 606,671 | 29,144 | Compile only, pass |
| 1 | On | On | 1,169,835 | 51,360 | Compile only, pass |

The default sketch also compiled directly from the project folder. The application slot holds 3,145,728 bytes. The compiler's static RAM report excludes runtime allocations such as the 153,600 bytes of pixels for a 320×240 16-bit sprite. Actual PSRAM allocation, screen orientation, touch alignment and refresh rate need hardware confirmation.

The stock **M5StackChan → RGB_LED** example compiled with the same toolchain. With all warnings enabled the build logs included board pin macro redefinitions, ESP32 SDK initializer warnings and unused variables in vendor code. No warning pointed to Duet sketch source. These results apply to the versions above. Rebuild after changing code or libraries.

## Desktop behavior

[tests/run.py](../tests/run.py) passed with Apple Clang 21 in C++11 mode and warnings treated as errors. All suites also passed with AddressSanitizer and UndefinedBehaviorSanitizer using `DUET_SANITIZE=1 python3 tests/run.py` on the Mac.

- [Behavior](../tests/behavior_test.cpp) checks mood expiry, blink and gaze timing, every millisecond of a four-second animation sample, peak LED levels, bounded poses and start windows, both stages of the nod, overlap refusal, cancellation, timeouts, packet fields, wrong sender, message length, cooldown and unsigned clock wraparound.
- [Inputs](../tests/input_test.cpp) checks landscape dimensions, touches on both sides, all 11,200 coordinates in the STOP band, dragging into STOP, click suppression after swipes, long-release handling, line endings and invalid serial commands.
- [Sketch tests](../tests/simulated/sketch_test.cpp) run the actual `setup()` and `loop()` against simulated driver calls. They cover startup, invalid orientation, failed sprite allocation, touch, status, serial and screen stop, arm expiry, refusal after a failed position check, a single nod and the timeout latch. The stand-ins do not simulate real pixels, mechanics or radio.

These tests exercise shared logic. They cannot certify motor calibration, timing on a live board or a physical stop. Use [the supervised checklist](SAFETY.md) and record results in the ignored local copy of [the workshop log](DEVICE_LOG.md).

## Optional audio design

The [audio recipes](StackChan-Duet-Audio-Engine.md#5-ffmpeg-implementation) were rerun on a synthetic 2.5-second signal with FFmpeg 9.0.2. Both outputs contained 60,000 mono 24 kHz signed 16-bit PCM samples. FFprobe and a separate wave-file check agreed. The baseline and virtual-bass sample data differed. These are file-format checks only.

The M5Unified volume, tone and `playWav` calls compiled in an isolated M5CoreS3 sketch using a small in-memory WAV. No audio played. Duet has no audio integration, and no microphone, speech service or paid API was used.
