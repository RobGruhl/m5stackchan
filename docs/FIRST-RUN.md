# From a fresh clone to a smiling robot

[Project home](../README.md) · [Backup](BACKUP.md) · [Recovery](RECOVERY.md) · [Safety](SAFETY.md)

Start with both robots disconnected. The first milestone is a face that reacts to touch and a STOP control you have tested. Save the second unit for comparison.

## 1. Set up the computer

**Windows** · Use native Windows PowerShell and [Arduino IDE 2](https://www.arduino.cc/en/software). You need [Git for Windows](https://git-scm.com/install/windows) to clone, and [Python 3](https://docs.python.org/3/using/windows.html) for the backup helper. Check `git --version` and `py -3 --version` first. If Python is missing, the Python install manager from python.org can install the current Python 3 release. Reopen PowerShell after installation. [Claude Code](https://code.claude.com/docs/en/quickstart) can edit the project in that same folder. Keep the USB steps in Windows even if you use WSL for coding.

**Mac** · With the [Homebrew and Arduino CLI setup](BUILD.md#mac-with-arduino-cli), use the commands in that guide for Verify, Upload and Monitor. The rest of this page applies to both computers. If you prefer the IDE, use its macOS download and the steps below. The IDE maintains its own packages separately from our isolated CLI setup.

### Arduino IDE setup

1. In **File → Preferences** on Windows or **Arduino IDE → Settings** on Mac, add this URL under **Additional boards manager URLs**. Preserve any other entries.

   ```text
   https://static-cdn.m5stack.com/resource/arduino/package_m5stack_index.json
   ```

2. In **Boards Manager**, search for **M5Stack** and install version **3.3.10**. Under **Tools → Board**, choose **M5CoreS3**. That selects the processor inside the robot. You can select it before a USB port exists.
3. In **Library Manager**, search for **M5StackChan** by M5Stack, choose **1.1.1**, and accept **Install All** for dependencies. Check **M5GFX** and **M5Unified** against our [build record](BUILD.md#versions-and-board-options). Both were **0.3.2** in the tested build. [Newer displays require M5GFX 0.2.27 or later](https://docs.m5stack.com/en/StackChan#version-change).
4. Open **File → Open → `StackChanDuet/StackChanDuet.ino`** in the cloned folder. Keep the neighboring headers in that folder. Check [Config.h](../StackChanDuet/Config.h) for `ROBOT_ID = 1`, `DUET_ENABLE_MOTION 0` and `DUET_ENABLE_RADIO 0`. Use the [board defaults](BUILD.md#versions-and-board-options), especially **Erase All Flash Before Sketch Upload → Disabled**.
5. Click the **✓ Verify** button. This builds the firmware on the computer. A successful build reports sketch size and memory use. If it fails, see [build troubleshooting](BUILD.md#when-a-build-fails). Leave both robots alone until it passes.

[M5Stack's board setup](https://docs.m5stack.com/en/arduino/arduino_board) · [StackChan programming guide](https://docs.m5stack.com/en/arduino/stackchan/program) · [Arduino board and port selection](https://support.arduino.cc/hc/en-us/articles/4406856349970-Select-board-and-port-in-Arduino-IDE)

## 2. Save the original software

1. Read [Safety](SAFETY.md). Make a private copy of [DEVICE_LOG.md](DEVICE_LOG.md) named `docs/DEVICE_LOG.local.md`. Record the physical labels **1** and **2** and their versions where available.
2. Make [two matching reads of each robot's flash](BACKUP.md) before its first upload. Check each saved copy offline. This is the first operation on the connected unit. Skip even the vendor example upload until you have the backup.
3. [Download the official StackChan recovery firmware](RECOVERY.md). Keep robot 2 on the factory software. Observe the factory face, lights and resting position on robot 1. On the welcome screen, a second **Start** launches the factory servo test. Keep clear of the head and joints. Skip calibration changes.
4. If the backup or recovery download fails, pause here. The [desktop tests](BUILD.md#desktop-checks) and code experiments work offline once the tools are installed.

## 3. Upload to one robot

**Upload replaces the factory app.** It can also change settings. Work on robot **1** only, on a stable table with clear space around its head. Keep the cable slack and the power button accessible.

1. Close the backup tool, M5Burner, Serial Monitor and Plotter. Connect the **base USB-C** port to the computer with a data cable. Briefly press the power button on the left if needed.
2. Hold **RST** on the underside next to the microSD slot for about three seconds. **Release as soon as the adjacent light turns green.** Select the port that appears in download mode under **Tools → Port**. Confirm **M5CoreS3** is still selected, even if the port shows an unknown board.
3. Recheck the robot ID and both flags. Click **→ Upload** once. Wait for successful completion before touching the cable. If the screen stays in download mode, briefly click RST once.
4. Look for **DUET 1**, **MOTION OFF**, **RADIO OFF**, a face and a red **STOP** strip along the bottom. Recheck **Tools → Port** after reboot. Open **Tools → Serial Monitor**, select **115200** and **Newline** or **Both NL & CR**. Send `status` in lowercase.

```text
DUET 1 display=320x240 armed=0 locked=0 motion_build=0 radio_build=0 radio=OFF channel=6
Top touch front/middle/back=0/0/0
```

These are expected example lines with no finger on the sensor. `channel=6` is a configuration value. `radio=OFF` means the sketch did not start ESP-NOW. The controls work without Serial Monitor.

[M5Stack buttons and USB](https://docs.m5stack.com/en/StackChan#download-mode) · [Arduino upload guide](https://support.arduino.cc/hc/en-us/articles/4733418441116-Upload-a-sketch-in-Arduino-IDE)

## 4. Play and check

| Try this | Watch for |
|---|---|
| Wait for a few seconds | Calm face, blinking eyes, a gentle bob and teal lights |
| Tap and release the top | Happy face, warm cheeks and mint-green lights. Robot 1 also says its greeting. With the [Claude helper](BRAIN.md) running, it describes what it sees instead. |
| Stroke the top from the screen side through the middle to the rear | Curious eyes look left and right, with purple lights |
| Stroke from rear to screen | Sleepy face with blue lights |
| Tap the left half of the display above STOP | Toggle sleep and wake |
| Tap the right half above STOP | Local Hello face and green lights, even with radio off. With the [Claude helper](BRAIN.md) running, hold it to talk instead. |
| Tap **MIRROR** in the top right corner | Live, mirrored camera picture. Tap **CAMERA OFF** or STOP to end it. Frames are never saved or sent. |
| Send `happy`, `sleep` or `hello` | Same expressions as the controls |
| Touch the red strip or slide a finger down into it | STOPPED, red lights and no further reactions. `status` should report `locked=1`. |
| With the head clear, briefly click RST and send `stop` | The same stop should latch again. Reset to resume only when safe. |

Sleepy lasts ten seconds. Other reactions return to Calm after 3.5 seconds. A touch on either half counts once until release. The bottom 35 rows are reserved for STOP. If the robot moves unexpectedly, **hold the physical power button to turn it off** and confirm it has stopped. USB removal alone can leave it on battery.

**Try a real battery start.** After a successful USB test, close Serial Monitor, disconnect USB and check that touches work. Then power down completely and briefly press the power button to start again on battery. Record both results separately. A robot that keeps running after USB removal may still have a startup problem.

## 5. Make it yours

In [Behavior.h](../StackChanDuet/Behavior.h), find `palette()` and try changing only Happy's `{8, 40, 29}` to `{45, 19, 5}` for an amber smile. Save, reload the file in the IDE if Claude edited it elsewhere, Verify, then upload to the same robot. Tap the top and compare. No new upload is needed for a normal reboot.

To change what robot 1 says, run `py -3 tools/make_voice.py "Hello, my name is ..."` on Windows. Listen to the preview it names, then Verify and upload. It uses a free voice built into Windows and works offline. Lower `voiceVolume` in the sketch if the speaker rattles.

To prepare robot **2**, first check its own backup, recovery plan and baseline. Change only `ROBOT_ID` to `2` in [Config.h](../StackChanDuet/Config.h), keeping both flags at zero. Verify and repeat the first run with robot 2 as the only connected unit. Confirm **DUET 2**. The ID is compiled into each robot. Editing the file on a computer leaves the already programmed robot alone.

### Optional greetings across the table

Only after both work independently, prepare these builds one at a time.

| Physical unit | `ROBOT_ID` | `DUET_ENABLE_RADIO` | `DUET_ENABLE_MOTION` |
|---|---:|---:|---:|
| 1 | 1 | 1 | 0 |
| 2 | 2 | 1 | 0 |

Keep `PAIR_TAG` and `RADIO_CHANNEL` identical. Verify and upload separately, with only the intended unit connected. Both should say **RADIO READY**. Put them near each other. Tap **HELLO** on 1 and look for the greeting on **2**. Wait two seconds and try the reverse. ESP-NOW is local radio. It needs no router, passwords, server or phone pairing. The two robots must be within radio range of each other.

The sender's `HELLO send enqueue: OK` means the send request was accepted locally. Only the other robot's reaction or `HELLO received` log confirms reception. Each direction has a 1.5-second cooldown. No automatic replies are sent. The public tag filters other greetings and provides no authentication or privacy. Received greetings affect only the face and LEDs. For a quiet build, return the radio flag to zero and upload again. Restore the shared source to ID 1 with both flags zero before sharing your changes.

[Optional supervised motion lab](SAFETY.md#optional-supervised-nod) · [ESP-NOW notes](SOURCES.md#wireless-greetings)

## If something looks wrong

| Symptom | First check |
|---|---|
| No COM port, or upload waits for connection | Try a known data cable, a direct USB port and the RST sequence again. Close other programs using the port. Compare the port list with and without the robot. |
| Upload succeeded but no serial reply | Reselect the runtime port. Check USB CDC On Boot, 115200 and the line ending. A charge-only cable cannot carry data. |
| Wrong screen orientation, missing STOP strip or display error | Stop testing. Check board, M5GFX version and PSRAM. Capture the display dimensions printed on serial. Keep motion disabled. |
| Tap works but swipes do not | Send `status` while touching each zone separately. Look for levels 1–3. Sweep all three zones smoothly without lifting, then release. The driver expects neighboring zones more than 30 and less than 400 ms apart. |
| Radio unavailable or missing greeting | Check both IDs, flags, tag, channel, distance and STOP state. Capture the radio startup message. Wait at least 1.5 seconds between attempts. |
| Reboots, repeated bus errors or a hot, noisy or moving head | Power off. Keep the other unit stock. See [Safety](SAFETY.md) and [Recovery](RECOVERY.md). Avoid trial-and-error changes to power and motion settings. |

[Why Windows COM numbers change](https://support.arduino.cc/hc/en-us/articles/360016420140-COM-port-number-changes-when-connecting-board-on-different-ports-or-in-bootloader-mode) · [Adafruit's native USB guide](https://learn.adafruit.com/dude-where-s-my-com-port/dealing-with-native-usb-quirks)
