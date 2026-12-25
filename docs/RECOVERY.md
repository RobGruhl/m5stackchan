# Restoring factory firmware

Authoritative instructions: https://docs.m5stack.com/en/StackChan (section “Restore Factory Firmware”). This is for the assembled StackChan, **not** a generic CoreS3 factory image.

## Before flashing custom code

- Keep one unit untouched until the other is working. Note SKU, factory firmware version, relevant settings and account/pairing information. Record existing head calibration where available. Do not change factory calibration just to prepare this project.
- Obtain the official StackChan firmware in the free M5Burner tool before any upload. Download M5Burner via the links on the official product page for your OS; on Apple Silicon the linked x64 build may need Rosetta. Follow vendor installation instructions. Sign-in may be needed for vendor tools/features; there is no such dependency in the custom sketch.
- Flashing replaces the application and may affect partitions or saved settings. The upstream BSP uses NVS for servo zero positions. Avoid full-chip erase; a factory image is not necessarily a backup of per-device calibration, pairing or user data. Do not promise settings will survive. If preserving the exact original state is important, first investigate a read-only full flash backup with the installed Espressif esptool version, verified port and actual flash size; store it privately (it may contain credentials). Flash encryption/security settings can prevent meaningful restoration. Do not blindly restore dumps to another device. The project does not include an automated backup or recovery script.

## Official restore workflow

1. Open M5Burner, search **StackChan**, filter **Only Official**, select the firmware appropriate to your exact hardware, and Download. Do not select unrelated CoreS3/DIY firmware.
2. Connect just that robot by a USB-C data cable at its base, with the head clear. Turn it on. Grant OS USB/serial permission if requested. Close Arduino Serial Monitor and any other port users.
3. Select Burn and the correct serial port. To identify it, compare the list with robot connected and disconnected. If missing, hold RST around 3 seconds until the adjacent indicator turns green, then release; select the newly enumerated port.
4. Select Start and let the burn complete. Do not unplug or interrupt power. Reset or power-cycle as needed; observe the factory screen with head clearance.
5. Recheck baseline functions and calibration. If factory setup needs the StackChan World app or pairing, follow the official product guide. Do not force the head or overwrite zero positions to fix unexpected movement. Contact M5Stack support for hardware/calibration issues.

If burn fails, check a known data cable, the correct download-mode port, permissions, and power. Try a supported computer/tool version rather than erasing flash or changing addresses. Follow vendor guidance if it requests an erase, after considering loss of settings. Factory restoration is documented but was not performed for this project.
