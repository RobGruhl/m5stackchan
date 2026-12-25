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
