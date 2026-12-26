# Save each robot before its first upload

[First run](FIRST-RUN.md) · [Factory recovery](RECOVERY.md) · [Backup tool](../tools/backup_factory.py)

Do this once per robot while it still runs the factory software. A backup captures **whatever is currently on that unit**, including saved settings. It cannot recover a version you already overwrote. Keep the folder private. It may contain Wi-Fi credentials, account data and calibration.

The helper uses Python 3 and the copy of Espressif's `esptool` installed with M5Stack 3.3.10. It sends only identification and read commands. The normal fast reader runs temporarily in RAM. There is no flash write, erase, restore, pairing or calibration command.

## 1. Check the computer with USB unplugged

Finish [computer setup](FIRST-RUN.md#1-set-up-the-computer) first. In the cloned `m5stackchan` folder, run the command for your computer.

**Windows PowerShell**

```powershell
py -3 tools/backup_factory.py --probe
```

**Mac Terminal**

```sh
python3 tools/backup_factory.py --probe
```

Expect `esptool 5.3.0` and the executable path. The helper checks the [standard Arduino15 folder](https://support.arduino.cc/hc/en-us/articles/360018448279-Open-the-Arduino15-folder) and this project's isolated Mac setup. An existing trusted Espressif v5 installation in a different location can be selected by adding `--esptool "full path to executable"` to the probe and read commands. If the probe fails, fix setup first. No Python packages are required.

## 2. Identify one robot and its download port

1. Label the two bases **1** and **2**. Agree on the numbers even if you are using different computers. Plug in just the one you are reading. Set it on a stable surface with the head free to move and the cable slack.
2. Leave Serial Monitor, Serial Plotter, M5Burner and any other serial tools closed. Use a known data cable from the computer to the **base USB-C port**. Power on with a short press of the left power button if necessary.
3. Find **RST** underneath, beside the microSD slot. Hold for about three seconds. **Release when the adjacent LED turns green.** It goes out in [M5Stack download mode](https://docs.m5stack.com/en/StackChan#download-mode). No upload is needed to read flash.
4. On Windows, open **Device Manager → Ports (COM & LPT)** or **Arduino IDE → Tools → Port**. On a Mac, use **Tools → Port** or run `ls /dev/cu.usbmodem*`. Compare with the unplugged list if necessary, then re-enter download mode. Use the port present **in download mode**. A port number can change after a reboot.

## 3. Read twice

Replace the sample port with the one you just identified. For the other robot, change `--robot 1` to `--robot 2` and identify its port separately. Do not swap cables during a read. The command can take several minutes.

**Windows PowerShell**

```powershell
py -3 tools/backup_factory.py --robot 1 --port COM7
```

**Mac Terminal**

```sh
python3 tools/backup_factory.py --robot 1 --port /dev/cu.usbmodem101
```

Look for **both** lines below. The script requests that the chip stay in the bootloader between reads. After the command has finished, keep the head clear and briefly press RST to resume the factory app.

```text
Both reads match byte for byte.
PASS: robot 1, 16,777,216 bytes. SHA-256 matches the manifest.
```

| Computer | Private folder for the first robot |
|---|---|
| Windows | `%USERPROFILE%\StackChan-Backups\robot-1\` |
| Mac | `~/StackChan-Backups/robot-1/` |

You should see `factory.bin` plus `manifest.json`. The second robot gets `robot-2`. Keep both files together. Make a second private copy on encrypted storage if available. Never put the files in the public project or paste them into chat. A second run will refuse to replace an existing folder. The tool also checks for the same chip under the other label on this computer.

## 4. Recheck the saved file offline

Disconnect USB after the read finishes. This check uses only the saved files and will detect a changed image or a swapped folder label.

```powershell
# Windows
py -3 tools/backup_factory.py --robot 1 --check
```

```sh
# Mac
python3 tools/backup_factory.py --robot 1 --check
```

Record the PASS and date in your [private log](DEVICE_LOG.md). Keep robot 2 on stock firmware. Before the first upload to robot 1, [download an official recovery image](RECOVERY.md) and return to [first run](FIRST-RUN.md#3-upload-to-one-robot).

## If anything fails

- **No port or connection failed** — Confirm the cable supports data, close all serial tools, check the new port after holding RST and retry from step 2. If both robots are connected, disconnect one first.
- **Transfer stalled** — On Windows, some 4 KiB blocks can stall every time over USB. The helper reads those blocks in halves and continues. Both full copies must still match. If it stops anyway, repeat the RST sequence before retrying.
- **Folder already exists** — Use `--check`. If that fails, preserve the existing files and investigate. Never overwrite the only copy.
- **Protection, unexpected flash size, missing identification, wrong headers, changed chip or unequal reads** — Stop before uploading. Check the exact model and cable. For a protected device or repeated failure, contact M5Stack. Leave security settings and firmware untouched.
- **Interrupted read** — Wait for the tool to exit. A partial or temporary file is unusable as a verified backup. Keep it private. Retry only with the correct unit and port.

## What a PASS means

The tool checks for an ESP32-S3, disabled secure boot and flash encryption, the same chip throughout, 16 MiB of detected flash, two identical full reads, expected boot and partition header bytes and a matching saved SHA-256 digest. A fingerprint of the chip address in the local manifest helps distinguish the robots. It checks the bytes without authenticating the firmware version or proving the image can be restored.

This covers external SPI flash. It excludes eFuses, separate peripheral memory, microSD contents and cloud accounts. A private copy belongs to the original device. **Use [M5Stack's documented recovery](RECOVERY.md) for normal restoration.** There is no automatic raw-image restore. Consult the vendor before attempting one.

[Espressif flash reads](https://docs.espressif.com/projects/esptool/en/latest/esp32/esptool/basic-commands.html#read-flash-contents-read-flash) · [Bootloader reset options](https://docs.espressif.com/projects/esptool/en/latest/esp32s3/esptool/advanced-options.html) · [ESP32-S3 protection limits](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/security/flash-encryption.html)
