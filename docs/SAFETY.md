# Safety and supervised checks

Keep the robot on a firm, stable table with plenty of clear space. Leave slack in the USB cable at the base. Keep fingers, hair, loose clothing, pets and objects away from the joints. Avoid unattended operation. Never force the head, twist it by hand or deliberately stall it.

**Unexpected motion, buzzing, heat, resistance or repeated jerks** — Hold the left-side power button next to USB-C and confirm the robot has powered off. Disconnect external power when safe. The internal battery can keep it running after USB removal. A short press of RST reboots and can start the motors' initialization sequence again. [M5Stack's button guide](https://docs.m5stack.com/en/StackChan#download-mode) · [Manufacturer cautions](https://github.com/m5stack/StackChan)

## What motion off and STOP mean

- In the shared build the Duet movement commands are compiled out. The [vendor library](https://github.com/m5stack/StackChan-BSP/blob/1.1.1/src/M5StackChan.cpp#L20-L85) still requests servo power and starts a background task during `begin()`. It can also [write default calibration values](RECOVERY.md#what-an-upload-can-change). After initialization Duet requests torque release and disables servo power. Neither request proves the hardware complied. Watch for unexpected motion, slow responses or repeated bus errors.
- **STOP** is the full-width red band at the bottom of the screen. Touch or drag into it, or send `stop` with a newline at 115200 baud. A working loop latches STOPPED and red LEDs until reset. `status` remains available. In a motion build, STOP cancels the gesture, disarms, requests driver stop, releases torque and requests servo power off. The head can settle as torque drops.
- A stopped screen cannot guarantee a mechanical stop. A stalled loop, driver, touch sensor or bus can delay or prevent a response. The [driver's stop request](https://github.com/m5stack/StackChan-BSP/blob/1.1.1/src/utils/motion/motion.cpp#L77-L89) uses the reported angles. There is no hardwired emergency stop. Power off if unsafe.
- Keep the second unit on factory software while checking the first. All hardware checks below still need to be performed on the actual units. Record observations in [your local log](DEVICE_LOG.md). Stop at a failed step.

## First session

| Step | Check | Expected result |
|---|---|---|
| A | Verify with both flags zero and USB disconnected | Build succeeds for M5CoreS3 |
| B | [Read factory flash](BACKUP.md) on the selected unit, confirm a recovery download and observe factory behavior | Two matching reads, offline check passes, correct image available and baseline documented |
| C | Upload the default build with head clear | No unexpected movement, landscape face, correct robot ID, MOTION OFF and RADIO OFF |
| D | Tap and swipe the top in both directions | Happy, Curious and Sleepy survive finger release |
| E | Touch both screen halves, try local serial controls and wait | Expected face, lights, timeouts and responsive `status` |
| F | Test screen STOP and serial `stop` on separate boots | STOPPED, red lights, `locked=1`, no further reactions until reset |
| G | Disconnect USB, then separately test a cold start on battery | Works after unplugging and also after powering on without USB |

## Optional greetings

After both units pass A–G, follow [the radio guide](FIRST-RUN.md#optional-greetings-across-the-table). Keep motion off on both. Check both directions and verify that each greeting produces only a face and lights, with no automatic reply. A stopped robot should stay stopped. Packet rejection and duplicate filtering have desktop tests. Leave the radios off if you do not need them.

## Optional supervised nod

Skip this lab unless you have separate human approval, confirmed calibration, a known physical starting pose and working stop controls. A successful face or radio experiment is a complete project. Neither requires the nod.

1. Use one robot. Keep radio at `0`. Change `DUET_ENABLE_MOTION` to `1` only for this local experiment. Verify the exact build, then follow the supervised [upload steps](FIRST-RUN.md#3-upload-to-one-robot). Expect **DISARMED** at startup. The servos now remain powered. Power off if the head moves unexpectedly.
2. Check `status`. The horizontal angle is yaw and the vertical angle is pitch. The serial values are in **tenths of a degree**. The starting gate is yaw −150 to +150 and pitch 350 to 550, or ±15° and 35–55°. The default vendor home at (0°, 0°) falls outside this window. A refusal can be correct. Never force the head, call `goHome()`, recalibrate or change limits to pass.
3. Independently confirm that the head is facing forward near mid-pitch and the factory calibration is known good. The [driver can fall back to an animation estimate](https://github.com/m5stack/StackChan-BSP/blob/1.1.1/src/M5StackChan.cpp#L185-L201) when a position read fails. A plausible number alone is insufficient. If in doubt, leave the robot disarmed and return to the default build.
4. With a human at the power button and all joints clear, check that an unarmed `nod` is refused. Send `arm` and let the full ten seconds expire. Confirm `armed=0` with `status`. If anything moved, power off.
5. Only when ready, send `arm` again, then `nod` within ten seconds. Expect a single finite gesture and automatic disarming. A failed starting-position recheck disarms the robot. Requests during an active nod are ignored. Use STOP to cancel. Power off immediately for any abnormal behavior. Do not repeat a timeout to see whether it happens again.

Duet requests yaw 0°, pitch 50° then 45°, speed parameter 150. The driver treats speed as a tuning value, in a vendor range of 0–1000. Each stage waits at least 500 ms and for reported idle. A 2.5-second stage timeout latches STOP. The project clamps requests to yaw ±15°, pitch 35–55° and speed 100–200. These targets are narrower than the [vendor's example pitch guidance](https://docs.m5stack.com/en/arduino/stackchan/servo) and have not been mechanically validated. They cannot guarantee actual position, velocity or stopping time.

Return to the shared configuration after the experiment. Changing source alone does not change the firmware on a robot. Verify and upload the motion-off build again when safe.
