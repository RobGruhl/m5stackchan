# Returning to the factory app

[Back up first](BACKUP.md) · [First run](FIRST-RUN.md) · [M5Stack's official instructions](https://docs.m5stack.com/en/StackChan#restore-factory-firmware)

A **private backup** preserves the bytes from one unit. An **official firmware download** gives you a supported way to reinstall the vendor app. Prepare both before the first upload. Keep the second robot running factory software until the first works.

## Download before changing anything

1. Follow the operating-system download links in [Restore Factory Firmware](https://docs.m5stack.com/en/StackChan#restore-factory-firmware) for **M5Burner**. The vendor may require sign-in for some tools or features.
2. In M5Burner search for **StackChan**, enable **Only Official** and identify the image for your assembled StackChan. Avoid images for a bare CoreS3 or the handheld remote. Click **Download** only. Leave **Burn** alone during preparation.
3. Record your SKU, original version, available recovery version, baseline behavior, settings and resting position in [the local log](DEVICE_LOG.md). The downloaded version may be newer than the one that shipped. Preserve each unit's verified backup separately. If you cannot get the right image, wait to replace the app.

## What an upload can change

A normal Arduino upload writes a bootloader, partition table, boot selection data and program. Leaving **Erase All Flash** disabled reduces unnecessary erasure. It cannot guarantee saved settings will survive.

| Region | [Published StackChan factory source](https://github.com/m5stack/StackChan/blob/605b575fcc285aef6b7c7e58aac1e3464b961a06/firmware/partitions.csv) | [M5CoreS3 default used in this build](https://github.com/espressif/arduino-esp32/blob/3.3.10/tools/partitions/app3M_fat9M_16MB.csv) |
|---|---|---|
| Nonvolatile settings (NVS) | Starts at `0x9000`, 16 KiB | Starts at `0x9000`, 20 KiB |
| Boot selection data | `0xd000` | `0xe000` |
| First program slot | `0x20000` | `0x10000` |

These are reference layouts for comparison. We have not read your robots' individual layouts. Do not use these addresses as flashing instructions.

The [ESP32 Arduino startup code](https://github.com/espressif/arduino-esp32/blob/3.3.10/cores/esp32/esp32-hal-misc.c#L331-L343) can reformat NVS if it encounters an incompatible version or runs out of free pages at initialization. [M5StackChan 1.1.1](https://github.com/m5stack/StackChan-BSP/blob/1.1.1/src/M5StackChan.cpp#L145-L171) also saves default servo zero positions if existing values are missing or outside the expected range. These operations can occur before Duet shows its face, including with motion off. A successful factory reinstall may still require setup or vendor help with calibration.

## Restore only when you want the factory app back

1. Preserve any data you still need. Close Arduino Serial Monitor, Plotter, backup helpers and any other applications using the port. Place one robot on a stable surface, head clear. Connect a USB-C **data** cable at its base and press power once if needed.
2. In M5Burner select the official **StackChan** image, click **Burn** and choose this robot's port. If the port is missing, hold underside **RST** for about three seconds until the light turns green, release and reselect the port. Grant USB access if the OS prompts.
3. Confirm the unit and image before clicking **Start**. Keep power and cable stable until completion. Follow the current vendor guide if its interface differs. Pause if prompted for an unexpected erase or different firmware.
4. Reset if needed. Watch for the welcome or factory screen and compare the baseline with the second unit. Keep clear during the factory servo test. Follow [M5Stack's setup guide](https://docs.m5stack.com/en/StackChan) for any required account, StackChan World app or pairing steps. Stop and contact M5Stack if calibration or movement looks wrong.

If the tool cannot connect, try a known data cable, a direct USB port and download mode again. Avoid changing offsets, erasing the chip or forcing the head. Never copy one robot's raw flash to the other. There is no raw restore function in this project. Factory recovery has not been performed on either unit.
