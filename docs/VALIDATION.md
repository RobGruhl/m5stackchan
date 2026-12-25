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

Native tests verify deterministic logic only. They cannot prove hardware safety, electrical behavior, radio compatibility or successful Arduino compilation. Use the supervised acceptance checklist in SAFETY.md. If you edit the firmware, re-run tests and compile the exact flag combination you intend to upload. Record actual results in `docs/DEVICE_LOG.local.md`.
