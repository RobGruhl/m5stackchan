"""Run Duet's portable C++ tests without Arduino tools or a connected robot."""
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

from check_builds import configure, copy_sketch

root = Path(__file__).resolve().parent
compiler = os.environ.get("CXX") or shutil.which("g++") or shutil.which("clang++")
if not compiler or not shutil.which(compiler):
    raise SystemExit(
        "Desktop tests need g++ or clang++ on PATH, or CXX set to the compiler path. "
        "Arduino IDE Verify is a separate build and does not need these tests."
    )

flags = ["-std=c++11", "-Wall", "-Wextra", "-Werror", "-pedantic"]
if os.environ.get("DUET_SANITIZE") == "1":
    flags.extend(["-fsanitize=address,undefined", "-fno-omit-frame-pointer"])
suffix = ".exe" if os.name == "nt" else ""
with tempfile.TemporaryDirectory(prefix="duet-") as tmp:
    for source in sorted(root.glob("*_test.cpp")):
        exe = Path(tmp) / (source.stem + suffix)
        subprocess.run([compiler, *flags, str(source), "-o", str(exe)], check=True)
        subprocess.run([str(exe)], check=True)

    simulated = root / "simulated"
    sketch = copy_sketch(tmp)
    config = sketch / "Config.h"
    original = config.read_text(encoding="utf-8")
    for motion in (0, 1):
        config.write_text(configure(original, 1, 0, motion), encoding="utf-8")
        exe = Path(tmp) / (f"sketch_{motion}" + suffix)
        subprocess.run(
            [compiler, *flags, "-I", str(simulated), "-I", str(sketch),
             str(simulated / "sketch_test.cpp"), "-o", str(exe)], check=True,
        )
        for case in ("portrait", "allocation", "touch", "mirror", "look", "talk", "motion" if motion else "serial"):
            subprocess.run([str(exe), case], check=True)
    print("PASS: simulated startup, display failures, touch, voice, mirror, look, talk, serial, motion gate and STOP latch")
