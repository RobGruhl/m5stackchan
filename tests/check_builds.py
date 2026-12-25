"""Compile Duet variants in temporary copies, without a port or an upload."""

import argparse
from pathlib import Path
import re
import shutil
import subprocess
import tempfile


SKETCH = Path(__file__).resolve().parents[1] / "StackChanDuet"
BOARD = "m5stack:esp32:m5stack_cores3"
# Robot ID, radio, motion. The final two are compile checks only.
BUILDS = [(1, 0, 0), (2, 0, 0), (1, 1, 0), (2, 1, 0), (1, 0, 1), (1, 1, 1)]


def configure(source, robot, radio, motion):
    for prefix, value in (
        ("constexpr unsigned ROBOT_ID = ", robot),
        ("#define DUET_ENABLE_RADIO ", radio),
        ("#define DUET_ENABLE_MOTION ", motion),
    ):
        source, count = re.subn(
            "^" + re.escape(prefix) + r"[0-9]+\b", prefix + str(value), source,
            flags=re.MULTILINE,
        )
        if count != 1:
            raise SystemExit(f"Expected one '{prefix.strip()}' in Config.h, found {count}")
    return source


def copy_sketch(tmp):
    sketch = Path(tmp) / SKETCH.name
    sketch.mkdir()
    for path in SKETCH.iterdir():
        if path.suffix in (".ino", ".h", ".hpp", ".c", ".cpp"):
            shutil.copyfile(path, sketch / path.name)
    return sketch


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--config-file", type=Path, help="Existing Arduino CLI configuration")
    parser.add_argument("--jobs", type=int, default=4, help="Concurrent compiler processes")
    args = parser.parse_args()
    cli = shutil.which("arduino-cli")
    if not cli:
        raise SystemExit("Install Arduino CLI and the packages in docs/BUILD.md first.")
    if args.jobs < 1:
        parser.error("--jobs must be positive")
    command = [cli]
    if args.config_file:
        command.extend(["--config-file", str(args.config_file.resolve())])
    command.extend(["compile", "--fqbn", BOARD, "--jobs", str(args.jobs), "--warnings", "all"])
    with tempfile.TemporaryDirectory(prefix="duet-") as tmp:
        # Keep the same staging path so the CLI can reuse compiled libraries.
        sketch = copy_sketch(tmp)
        config = sketch / "Config.h"
        original = config.read_text(encoding="utf-8")
        for robot, radio, motion in BUILDS:
            print(f"Checking ID={robot} radio={radio} motion={motion}", flush=True)
            config.write_text(configure(original, robot, radio, motion), encoding="utf-8")
            result = subprocess.run(
                [*command, "--build-path", str(Path(tmp) / "out"), str(sketch)],
                stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace",
            )
            if result.returncode:
                print(result.stdout)
                raise SystemExit(result.returncode)
            for line in result.stdout.splitlines():
                if line.startswith(("Sketch uses", "Global variables")) or (
                    "warning:" in line and SKETCH.name in line
                ):
                    print(line)
    print(f"PASS: {len(BUILDS)} CoreS3 builds. No upload.")


if __name__ == "__main__":
    main()
