"""Read and verify a private, per-robot StackChan flash backup. No restore commands."""

import argparse
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys
import tempfile


ROOT = Path(__file__).resolve().parents[1]
SIZE = 16 * 1024 * 1024
BLOCK = 0x1000  # esptool sends flash in 4 KiB blocks
BUNDLED = "5.3.0"


class BackupError(Exception):
    pass


class TransferStalled(BackupError):
    def __init__(self, received):
        super().__init__("The USB transfer stalled repeatedly. Check the data cable and port.")
        self.received = received


def find_tool(explicit):
    if explicit:
        if not explicit.is_file():
            raise BackupError("Check the path supplied to --esptool.")
        return explicit.resolve()
    if os.name == "nt":
        data = Path(os.environ["LOCALAPPDATA"]) / "Arduino15"
        name = "esptool.exe"
    else:
        data = Path.home() / ("Library/Arduino15" if sys.platform == "darwin" else ".arduino15")
        name = "esptool"
    relative = Path("packages/m5stack/tools/esptool_py") / BUNDLED / name
    for base in (data, ROOT / "build/arduino/data"):
        path = base / relative
        if path.is_file():
            return path.resolve()
    raise BackupError("Install M5Stack 3.3.10 or give --esptool the path to Espressif's v5 executable.")


def run_tool(tool, *args):
    # Keep raw logs (which include the hardware address) out of terminal transcripts.
    operation = next(cmd for cmd in ("version", "get-security-info", "flash-id", "read-flash")
                     if cmd in args)
    timeout = 2400 if operation == "read-flash" else 60
    result = subprocess.run(
        [str(tool), *args], stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
        encoding="utf-8", errors="replace", timeout=timeout, env={**os.environ, "NO_COLOR": "1"},
    )
    if result.returncode:
        if "secure download mode" in result.stdout.lower():
            raise BackupError("Secure download mode. Leave this unit unchanged and contact M5Stack.")
        if operation == "read-flash" and "Packet content transfer stopped" in result.stdout:
            progress = re.findall(r"(\d+)/\d+ bytes", result.stdout)
            raise TransferStalled(int(progress[-1]) if progress else 0)
        raise BackupError(
            f"esptool {operation} failed. Check the data cable, port, download mode and port users."
        )
    return result.stdout


def tool_version(tool):
    match = re.search(r"\b(5\.\d+\.\d+)\b", run_tool(tool, "version"))
    if not match:
        raise BackupError("Expected esptool v5. See docs/BACKUP.md.")
    return match[1]


def device_id(output):
    if "in Secure Download Mode" in output:
        raise BackupError("Secure download mode. Leave this unit unchanged and contact M5Stack.")
    if not re.search(r"(?m)^Chip type:\s+ESP32-S3\b", output):
        raise BackupError("Could not confirm an ESP32-S3.")
    mac = re.search(r"(?im)^MAC:\s+((?:[0-9a-f]{2}:){5}[0-9a-f]{2})\s*$", output)
    if not mac:
        raise BackupError("Could not confirm which chip responded.")
    return hashlib.sha256(mac[1].lower().encode("ascii")).hexdigest()


def read_image(path):
    if path.stat().st_size != SIZE:
        raise BackupError("Expected exactly 16,777,216 bytes.")
    data = path.read_bytes()
    # Sanity checks for an unencrypted ESP32-S3 image with the standard table offset.
    if data[:1] != b"\xe9" or data[0x8000:0x8002] != b"\xaa\x50":
        raise BackupError("Unexpected boot or partition header. Confirm the firmware with M5Stack.")
    return data


def read_flash(read, path, pieces):
    """Read pieces in order into path. Return the pieces that worked.

    Some 4 KiB blocks stall every time over the ESP32-S3's USB port on Windows,
    yet the same bytes arrive intact as two halves. A stalled half is an error.
    """
    pending, done = list(pieces), []
    with path.open("xb") as out:
        while pending:
            start, size = pending.pop(0)
            part = path.with_name(f"{path.stem}-{start:06x}.bin")
            try:
                read("--baud", "115200", "read-flash", hex(start), hex(size), str(part))
            except TransferStalled as stall:
                good = stall.received // BLOCK * BLOCK
                if size <= BLOCK // 2 or good >= size:
                    raise
                print(f"Transfer stalled at {start + good:#08x}. Reading that block in halves.", flush=True)
                split = [(start, good), (start + good, BLOCK // 2),
                         (start + good + BLOCK // 2, BLOCK // 2),
                         (start + good + BLOCK, size - good - BLOCK)]
                pending[:0] = [piece for piece in split if piece[1] > 0]
                continue
            data = part.read_bytes()
            part.unlink()
            if len(data) != size:
                raise BackupError("A flash read returned the wrong length.")
            out.write(data)
            done.append((start, size))
    return done


def read_manifest(folder):
    info = json.loads((folder / "manifest.json").read_text(encoding="utf-8"))
    if not isinstance(info, dict) or not re.fullmatch(r"[0-9a-f]{64}", str(info.get("device_sha256"))):
        raise BackupError("Invalid backup manifest.")
    return info


def check_backup(folder, robot):
    info = read_manifest(folder)
    digest = hashlib.sha256(read_image(folder / "factory.bin")).hexdigest()
    if info.get("robot") != robot or info.get("bytes") != SIZE or info.get("sha256") != digest:
        raise BackupError("Backup label, length or SHA-256 mismatch.")
    print(f"PASS: robot {robot}, {SIZE:,} bytes. SHA-256 matches the manifest.")
    print(f"Keep this folder private: {folder}")


def backup(root, robot, port, tool, version):
    if not re.fullmatch(r"(?i:COM[1-9]\d*)|/dev/(?:cu\.usb(?:modem|serial)|tty(?:ACM|USB))[\w.-]+", port):
        raise BackupError("Give the local USB port, e.g. COM7 or /dev/cu.usbmodem1234.")
    folder = root / f"robot-{robot}"
    if folder.exists():
        raise BackupError("A folder already exists for this robot. Use --check. Nothing was replaced.")
    connection = ["--chip", "esp32s3", "--port", port, "--before", "no-reset", "--after", "no-reset"]
    print(f"Checking robot {robot} on {port}. Leave it connected in download mode.", flush=True)
    security = run_tool(tool, *connection, "--no-stub", "get-security-info")
    chip = device_id(security)
    if not all(re.search(rf"(?m)^{field}:\s+Disabled\s*$", security)
               for field in ("Secure Boot", "Flash Encryption")):
        raise BackupError("Protection enabled or unknown. Leave the robot unchanged and ask M5Stack.")
    other = root / f"robot-{3 - robot}"
    if other.exists() and read_manifest(other)["device_sha256"] == chip:
        raise BackupError("This chip is already backed up under the other robot number on this computer.")

    def same_chip(*args):
        result = run_tool(tool, *connection, *args)
        if device_id(result) != chip:
            raise BackupError("The chip changed between commands.")
        return result

    flash = same_chip("--no-stub", "flash-id")
    if not re.search(r"(?mi)^Detected flash size:\s*16\s*MB\s*$", flash):
        raise BackupError("Could not confirm 16 MB flash. Check the model and board package.")

    root.mkdir(mode=0o700, parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix=".reading-", dir=root) as tmp:
        first = Path(tmp) / "first.bin"
        pieces = [(0, SIZE)]
        for index, path in enumerate((first, Path(tmp) / "second.bin"), 1):
            print(f"Reading all flash, pass {index}/2. This can take several minutes.", flush=True)
            # Keep the standard serial rate so drivers need no mid-session change.
            pieces = read_flash(same_chip, path, pieces)
            data = read_image(path)
            if index == 2 and data != read_image(first):
                raise BackupError("The two flash reads differ. Do not upload.")

        info = {
            "robot": robot, "device_sha256": chip, "esptool": version,
            "recorded_utc": datetime.now(timezone.utc).isoformat(timespec="seconds"),
            "bytes": SIZE, "sha256": hashlib.sha256(data).hexdigest(),
        }
        # Exclusively create the destination only after the reads match.
        folder.mkdir(mode=0o700)
        first.rename(folder / "factory.bin")
        with (folder / "manifest.json").open("x", encoding="utf-8") as out:
            json.dump(info, out, indent=2)
            out.write("\n")
    print("Both reads match byte for byte.")
    check_backup(folder, robot)
    print("Use a short RST press to reboot. Keep the head clear.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--robot", type=int, choices=(1, 2), help="Physical robot label")
    parser.add_argument("--esptool", type=Path, help="Path to a trusted esptool v5 executable")
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--probe", action="store_true", help="Check the installed tool without a robot")
    mode.add_argument("--check", action="store_true", help="Check the saved backup offline")
    mode.add_argument("--port", help="Read one connected robot in download mode, e.g. COM7")
    args = parser.parse_args()
    if not args.probe and not args.robot:
        parser.error("--robot 1 or --robot 2 is required for a backup or check")
    root = (Path.home() / "StackChan-Backups").resolve()
    if root == ROOT or ROOT in root.parents:
        raise BackupError("The backup folder must be outside this repository.")
    if args.check:
        check_backup(root / f"robot-{args.robot}", args.robot)
        return
    tool = find_tool(args.esptool)
    version = tool_version(tool)
    print(f"esptool {version} at {tool}", flush=True)
    if not args.probe:
        backup(root, args.robot, args.port, tool, version)


if __name__ == "__main__":
    if os.name != "nt":
        os.umask(0o077)
    try:
        main()
    except (BackupError, OSError, ValueError, subprocess.TimeoutExpired, KeyboardInterrupt) as error:
        raise SystemExit(f"STOP: {error or 'Interrupted.'} Do not upload. See docs/BACKUP.md.") from None
