# Build the sketch

[Windows and Mac IDE guide](FIRST-RUN.md) · [Backup before upload](BACKUP.md) · [Results](VALIDATION.md)

The easiest Windows route is **Arduino IDE 2 → Verify**. This page also gives a reproducible command-line setup for Mac. A separate desktop C++ compiler is only needed for the optional C++ tests.

## Versions and board options

These are the versions that compiled together on December 25, 2026. Check **Boards Manager** and **Library Manager** in the IDE, or `core list` and `lib list` in Arduino CLI. Different versions need a fresh build check.

| Component | Tested version |
|---|---|
| Arduino CLI on Mac | 1.6.1 |
| M5Stack boards | 3.3.10 · `m5stack:esp32:m5stack_cores3` |
| Espressif esptool bundled with the board | 5.3.0 |
| M5StackChan | 1.1.1 |
| M5Unified and M5GFX | 0.3.2 each |
| IRremoteESP8266 and M5Unit-NFC | 2.9.0 and 0.2.0 |
| M5UnitUnified, M5HAL and M5Utility | 0.6.5, 0.1.4 and 0.3.2 |

For **M5CoreS3** the M5Stack 3.3.10 defaults gave the following settings. If you previously used another project, review the Tools menu for remembered overrides. Never enable a full erase for Duet.

| Option | Value |
|---|---|
| USB Mode · USB CDC On Boot | Hardware CDC and JTAG · Enabled |
| Upload Mode · Upload Speed | UART0 / Hardware CDC · 921600 |
| CPU Frequency · Flash Mode | 240MHz (WiFi) · QIO 80MHz |
| Flash Size · PSRAM | 16MB (128Mb) · QSPI PSRAM |
| Partition Scheme | 16M Flash (3MB APP/9.9MB FATFS) |
| Erase All Flash Before Sketch Upload | Disabled |

These are the Arduino build settings. The [factory firmware uses a different partition layout](RECOVERY.md#what-an-upload-can-change). Do not edit offsets to try to preserve the original app.

## Mac with Arduino CLI

Use Terminal from the root of the cloned project. If `build/arduino/cli.yaml` already exists in this checkout, **skip to Verify**. The local configuration uses absolute paths and belongs only to this checkout. It is excluded from Git. The IDE uses its own installation.

### Set up a fresh checkout once

Check `command -v arduino-cli` and `python3 --version`. For missing tools, use [Homebrew's Arduino CLI formula](https://formulae.brew.sh/formula/arduino-cli) with `brew install arduino-cli` and a Homebrew Python 3.13 or newer with `brew install python` as needed. Allow several GB for ESP32 board tools and downloads.

Run the following groups in order in the same terminal. Stop on any error. These commands install packages on the computer only.

```sh
mkdir -p build/arduino
cfg="$PWD/build/arduino/cli.yaml"
arduino-cli config init --dest-file "$cfg"
arduino-cli --config-file "$cfg" config set directories.data "$PWD/build/arduino/data"
arduino-cli --config-file "$cfg" config set directories.downloads "$PWD/build/arduino/downloads"
arduino-cli --config-file "$cfg" config set directories.user "$PWD/build/arduino/user"
arduino-cli --config-file "$cfg" config set build_cache.path "$PWD/build/arduino/cache"
arduino-cli --config-file "$cfg" config set board_manager.additional_urls https://static-cdn.m5stack.com/resource/arduino/package_m5stack_index.json
```

```sh
arduino-cli --config-file "$cfg" core update-index
arduino-cli --config-file "$cfg" core install m5stack:esp32@3.3.10 --skip-post-install --skip-pre-uninstall
arduino-cli --config-file "$cfg" lib update-index
arduino-cli --config-file "$cfg" lib install --no-deps --no-overwrite \
  M5GFX@0.3.2 M5Unified@0.3.2 M5Utility@0.3.2 M5HAL@0.1.4 \
  M5UnitUnified@0.6.5 M5Unit-NFC@0.2.0 IRremoteESP8266@2.9.0 M5StackChan@1.1.1
```

All eight libraries are listed explicitly to keep this build reproducible. [Arduino CLI configuration](https://docs.arduino.cc/arduino-cli/configuration) explains the separate data and user directories.

### Verify

These commands are safe with both robots unplugged. Check `Config.h` before building. Run the first two assignments again in any new terminal session.

```sh
cfg="$PWD/build/arduino/cli.yaml"
board=m5stack:esp32:m5stack_cores3
arduino-cli --config-file "$cfg" core list
arduino-cli --config-file "$cfg" lib list
arduino-cli --config-file "$cfg" board listall M5CoreS3
arduino-cli --config-file "$cfg" compile --fqbn "$board" --jobs 6 --build-path "$PWD/build/arduino/default" StackChanDuet
python3 tools/backup_factory.py --probe
```

Now [back up the factory flash](BACKUP.md), [download the recovery firmware](RECOVERY.md) and follow [the first-run safety and USB steps](FIRST-RUN.md#3-upload-to-one-robot). To identify the port, compare the output of this command before and after connecting the robot in download mode.

```sh
arduino-cli --config-file "$cfg" board list
```

### Upload only when ready to replace the app

Confirm which robot you have connected and review all three settings in [Config.h](../StackChanDuet/Config.h). Close other serial programs. Replace the sample port below with its **download-mode** port. The command rebuilds current source and writes flash if the build succeeds.

```sh
arduino-cli --config-file "$cfg" compile --fqbn "$board" --jobs 6 --upload --port /dev/cu.usbmodem101 StackChanDuet
```

After success, briefly press RST if needed. Run `board list` again and substitute the current **runtime** port below. Enter `status` and press Return. Use Ctrl+C to close the monitor before another upload.

```sh
arduino-cli --config-file "$cfg" monitor --port /dev/cu.usbmodem101 --config baudrate=115200
```

Continue with the [touch and STOP checks](FIRST-RUN.md#4-play-and-check). [Arduino CLI monitor reference](https://docs.arduino.cc/arduino-cli/commands-reference/arduino-cli_monitor).

## Desktop checks

The backup tests use Python's standard library and synthetic bytes. They never open a port. The behavior and input tests additionally need `g++` or `clang++` on PATH, or the executable path in `CXX`. On macOS the Xcode Command Line Tools supply Clang. On Windows an existing MinGW-w64 g++ works. You can build robot firmware using the IDE even if you have no desktop C++ compiler.

```powershell
# Windows PowerShell
py -3 tests/test_backup.py
py -3 tests/run.py
```

```sh
# Mac
python3 tests/test_backup.py
python3 tests/run.py
```

With Arduino CLI and the matching packages installed, [check_builds.py](../tests/check_builds.py) builds six temporary copies for both IDs and optional features. It never installs packages, opens a port, uploads or edits the shared sketch. It substitutes the flags in the copies. **Verify the actual file separately before uploading.**

```sh
python3 tests/check_builds.py --config-file build/arduino/cli.yaml
```

With a standard Windows CLI setup use `py -3 tests/check_builds.py`. Arduino IDE alone does not put `arduino-cli` on PATH.

## When a build fails

- **Unknown board** — Check the [M5Stack package URL](https://docs.m5stack.com/en/arduino/arduino_board) and `M5CoreS3`. Check which IDE or CLI installation is active.
- **Missing or conflicting headers** — Compare versions with the table above. Look for duplicate libraries in the IDE output. A similarly named DIY Stack-chan package targets different hardware.
- **Compiler errors** — Verify the M5StackChan **RGB_LED** example with the same board and libraries, without uploading. If that also fails, investigate the installation. If only Duet fails, save the first compiler error and the selected versions. Remove private paths before sharing logs.
- **Warnings** — See [validation](VALIDATION.md). Treat any sketch error or unsuccessful exit as a failed build. Avoid trying new pin mappings, partitions or servo settings to fix compiler errors.
