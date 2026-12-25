# Safety and supervised acceptance

This is a hobby experiment with moving machinery, not production or safety-certified firmware. Treat all outputs as requests, not proof of physical behavior. Keep children/pets, hair, fingers, loose clothes, cables and objects away from joints. Use a stable table with ample clearance. Keep the base cable slack and the power button accessible. Do not force or twist a powered or possibly powered head. Avoid unattended operation. If the head moves unexpectedly, buzzes, stalls, heats, jerks or encounters resistance, stop and power off; unplugging USB alone may not stop a battery-powered device. Follow the vendor's power-off procedure and confirm the robot is actually off.

## Why the conservative design

The vendor servo example gives pitch 5–85° as its recommended operating range, and warns against end stops. It expresses angles in 0.1° units and speed as 0–1000 (not degrees/s). This sketch requests only yaw -15–15° / pitch 35–55° / speed 100–200. The scripted gesture is yaw 0, pitch 50 then 45, speed 150. These are project choices; not mechanically validated on either unit. `goHome()` targets pitch 0 in the inspected BSP and is intentionally avoided. No recalibration, direct raw bus commands, or continuous rotation.

Upstream `begin()` turns on servo power and starts a motion task, with initialization reading positions and releasing torque. The default sketch explicitly releases torque and disables servo power after `begin()`; it cannot prevent upstream initialization effects. The BSP motion task may still poll unpowered servos; verify that it does not cause slowdowns or logging issues on your device. In the optional motion build servo power remains enabled and no movement is requested until a local arm/nod pair. The BSP may report animation estimates or fall back on invalid reads. Thus checking the angle window is only an additional guard, not a calibration check or reliable position sensor. The user must confirm the physical position and calibration from factory operation. Stop disarms and requests motion stop, disables torque and cuts servo power in a motion build; power cut may cause the head to settle. The stop is software-dependent, and cannot guarantee immediate motor cessation if the loop or bus is blocked. No mechanical emergency-stop circuit is provided.

## Acceptance checklist (all hardware items initially NOT RUN)

Perform on one unit first. Record results, board versions and observations in `docs/DEVICE_LOG.local.md`. If any step fails, don't advance.

| Step | Action | Pass criterion |
|---|---|---|
| A | Factory baseline & restoration download | Correct SKU, available factory image, normal head operation, known calibration recorded |
| B | Compile defaults, no radio/motion | IDE Verify succeeds with real BSP |
| C | Flash default, observe startup | No unexpected sustained motion; idle face renders; power-off procedure available |
| D | Top click and both swipe directions | Expected happy/curious/sleepy reactions; no motion |
| E | Screen left/right, idle & serial commands | Correct expressions, smooth-enough display, modest lights, expected timeouts |
| F | Bottom STOP and serial stop (separate resets) | STOPPED / red, input no longer changes expression, reset clears latch; no movement |
| G | Radio-only builds on A/B | Both ready, bidirectional hello without automatic reply; movement remains off |
| H | Wrong tag or wrong ID, radio only | No remote reaction; stop still works |
| I | Optional motion build, safe start | Verify succeeds, no commanded movement at boot, status in range and physical pose confirmed independently |
| J | Unarmed nod, then arm without nod for 10s | No movement; arm expires |
| K | Local arm then single nod | Small finite gesture and disarm, no stall/jerk/heating; power off if unsafe |
| L | Optional cancel during supervised gesture | STOP latch, no further commanded moves; never deliberately obstruct the motors to test timeout |
| M | Restore one robot if desired | Official firmware boots and baseline functions return; calibration/settings may require vendor setup |

If the angle window fails or calibration is uncertain, skip K/L. Do not move the head by hand to satisfy the test. Do not try to simulate a jam. Host tests cover software timeout without hardware stress. A nonmoving lab is a complete first project in its own right.
