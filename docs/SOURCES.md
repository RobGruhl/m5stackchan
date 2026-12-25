# Research notes

Checked December 25, 2026 for the assembled K151/K151-R. The manufacturer's instructions govern the buttons, board selection and factory recovery. Driver references below match [the compiled versions](BUILD.md). Independent write-ups helped choose tests. They do not establish what either of our units will do.

## Hardware and setup

| Reference | How it affects Duet |
|---|---|
| [M5Stack StackChan](https://docs.m5stack.com/en/StackChan) · [revision history](https://docs.m5stack.com/en/StackChan#version-change) | Integrated CoreS3 and ESP32-S3, 16 MB flash, 8 MB PSRAM, 320×240 display, three touch zones, 12 LEDs, two servos and a battery. The August 7, 2026 change to ILI9342E requires M5GFX 0.2.27 or newer. |
| [StackChan programming](https://docs.m5stack.com/en/arduino/stackchan/program) · [M5Stack boards](https://docs.m5stack.com/en/arduino/arduino_board) · [libraries](https://docs.m5stack.com/en/arduino/arduino_library) | Use M5CoreS3 and M5StackChan. Install all dependencies. Verify the vendor RGB_LED example to isolate setup problems. Follow our backup steps before uploading any example. |
| [Arduino sketch build process](https://docs.arduino.cc/arduino-cli/sketch-build-process/) · [board and port](https://support.arduino.cc/hc/en-us/articles/4406856349970-Select-board-and-port-in-Arduino-IDE) | The selected board determines how C++ becomes firmware. The port identifies the connected device. A port is unnecessary for Verify. |
| [M5Stack download mode](https://docs.m5stack.com/en/StackChan#download-mode) · [Espressif serial setup](https://docs.espressif.com/projects/esp-idf/en/latest/esp32s3/get-started/establish-serial-connection.html) | Prefer base USB-C. Hold RST and release on green. Compare the port list before and after connection. |

## Saving the original firmware

- [Espressif basic commands](https://docs.espressif.com/projects/esptool/en/latest/esp32/esptool/basic-commands.html), [ESP32-S3 reset options](https://docs.espressif.com/projects/esptool/en/latest/esp32s3/esptool/advanced-options.html) and [v5.3.0 command source](https://github.com/espressif/esptool/blob/v5.3.0/esptool/cmds.py) document reading the entire detected flash, requesting no automatic reboot and querying protection status. [Secure download mode](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/security/flash-encryption.html) can restrict readout. Stop if protection is active or unknown.
- [ESP32-S3 startup](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-guides/startup.html), [image format](https://docs.espressif.com/projects/esptool/en/latest/esp32s3/advanced-topics/firmware-image-format.html) and the [partition parser](https://github.com/espressif/esp-idf/blob/v5.5.4/components/partition_table/gen_esp32part.py#L423-L425) explain the header checks in [backup_factory.py](../tools/backup_factory.py).
- The [published StackChan layout](https://github.com/m5stack/StackChan/blob/605b575fcc285aef6b7c7e58aac1e3464b961a06/firmware/partitions.csv) and the [Arduino layout](https://github.com/espressif/arduino-esp32/blob/3.3.10/tools/partitions/app3M_fat9M_16MB.csv) differ. The compiled `partitions.csv` and `flash_args` were checked locally. [Arduino's NVS initialization](https://github.com/espressif/arduino-esp32/blob/3.3.10/cores/esp32/esp32-hal-misc.c#L331-L343) can erase and reinitialize settings on certain errors. See [recovery](RECOVERY.md) and [M5Burner instructions](https://docs.m5stack.com/en/StackChan#restore-factory-firmware).

## Face, touch and motion

| Driver or example | Finding and check |
|---|---|
| [CoreS3 display and touch](https://github.com/m5stack/M5GFX/blob/0.3.2/src/M5GFX.cpp#L454-L510) · [ILI9342](https://github.com/m5stack/M5GFX/blob/0.3.2/src/lgfx/v1/panel/Panel_ILI9342.hpp#L28-L34) · [rotation](https://github.com/m5stack/M5GFX/blob/0.3.2/src/lgfx/v1/panel/Panel_LCD.inl#L128-L148) | Rotation 0 is landscape. Odd rotations exchange width and height. Duet checks 320×240 before drawing or starting the radio, and shares the STOP boundary between drawing and touch. |
| [Screen touch](https://docs.m5stack.com/en/arduino/stackchan/touch) · [RGB](https://docs.m5stack.com/en/arduino/stackchan/rgb) · [top touch](https://docs.m5stack.com/en/arduino/stackchan/touchsensor) | Use the display coordinates for screen actions and the separate top sensor for a tap or stroke. |
| [Zone definitions](https://github.com/m5stack/StackChan-BSP/blob/1.1.1/src/utils/touch_sensor/touch_sensor.h#L18-L53) · [gesture recognition](https://github.com/m5stack/StackChan-BSP/blob/1.1.1/src/utils/touch_sensor/touch_sensor.cpp#L29-L105) · [click on release](https://github.com/m5stack/M5Unified/blob/0.3.2/src/utility/Button_Class.inl#L44-L85) | The BSP calls front-to-back “forward.” A stroke may also end with a click. Suppress that click to keep the intended expression. Check front/middle/back levels with `status`. |
| [M5StackChan startup](https://github.com/m5stack/StackChan-BSP/blob/1.1.1/src/M5StackChan.cpp) · [saved settings](https://github.com/m5stack/StackChan-BSP/blob/1.1.1/src/utils/settings/settings.cpp) | Servo power can come on before setup completes. Missing or invalid `servo/zero_pos_1` and `zero_pos_2` values can be replaced with defaults. Keep the head clear even for a face-only sketch. |
| [Servo example](https://docs.m5stack.com/en/arduino/stackchan/servo) · [motion task](https://github.com/m5stack/StackChan-BSP/blob/1.1.1/src/utils/motion/motion.cpp) · [servo driver](https://github.com/m5stack/StackChan-BSP/blob/1.1.1/src/utils/motion/servo.cpp) · [invalid reads](https://github.com/m5stack/StackChan-BSP/blob/1.1.1/src/M5StackChan.cpp#L185-L201) | The driver works in tenths of degrees, can fall back to estimated angles, and has an asynchronous update task. Home at (0, 0) falls outside the optional nod's starting window. Neither software stop nor reported idle proves physical safety. |

## Wireless greetings

[Espressif's ESP-NOW reference](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/network/esp_now.html) explains matching channels, registering the broadcast peer and keeping Wi-Fi callbacks brief. The [3.3.10 broadcast example](https://github.com/espressif/arduino-esp32/blob/3.3.10/libraries/ESP_NOW/examples/ESP_NOW_Broadcast_Master/ESP_NOW_Broadcast_Master.ino) waits for station startup. Duet bounds the wait and shows UNAVAILABLE on setup failure.

The greeting is eight bytes. It includes `SC`, protocol version 1, sender ID and the public 32-bit tag in little-endian order. A validated callback queues a single event without waiting. The main loop changes the face and lights. A busy queue can drop greetings. Check the receiver for delivery. The public tag cannot authenticate a sender.

## Independent technical write-ups

| Reading | Practical lesson |
|---|---|
| [Adafruit Learning System · Native USB quirks](https://learn.adafruit.com/dude-where-s-my-com-port/dealing-with-native-usb-quirks) | Close Serial Monitor and Plotter before programming. Recheck the Windows COM port after a reset. Use M5Stack's own RST sequence for this robot. |
| [lilting channel · StackChan Body touch measurements](https://lilting.ch/en/articles/m5stack-cores3-stackchan-touch-servo-test) | A separate CoreS3 and body experiment distinguishes tap release from a stroke and reports unexpected touches around movement. Duet exposes the three sensor levels for diagnosis. The reader's hardware and calibration may differ. |
| [maruhana on Zenn · K151 battery boot debugging](https://zenn.dev/maruhana/articles/stackchan-battery-boot-debug?locale=en) | On a modified K151, disconnecting USB after boot and starting cold on battery produced different results. Test both. The article's register changes are specific to that project. |
| [Random Nerd Tutorials · ESP-NOW on ESP32](https://randomnerdtutorials.com/esp-now-esp32-arduino-ide/) | A practical sender/receiver introduction. Use the actual installed headers for callback signatures and test reception in each direction. |
| [Bald Engineer · millis() rollover](https://www.baldengineer.com/arduino-how-do-you-reset-millis.html) | Use unsigned elapsed-time subtraction. Exercise wraparound in mood, nod and radio tests. |

## Optional sound

The [speaker example](https://docs.m5stack.com/en/arduino/stackchan/speaker) and [M5Unified WAV reader](https://github.com/m5stack/M5Unified/blob/0.3.2/src/utility/Speaker_Class.inl#L1452-L1529) support the proposed PCM approach. [FFmpeg loudnorm](https://ffmpeg.org/ffmpeg-filters.html#loudnorm) documents loudness and peak processing. The [audio design](StackChan-Duet-Audio-Engine.md) remains an optional experiment. No microphone, audio service or paid account is needed for Duet.
