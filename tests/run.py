"""Compile and run the same hardware-independent C++ header used by the sketch."""
import os, pathlib, subprocess, tempfile
root = pathlib.Path(__file__).resolve().parent
with tempfile.TemporaryDirectory() as tmp:
    exe = pathlib.Path(tmp) / ('behavior.exe' if os.name == 'nt' else 'behavior')
    subprocess.run([os.environ.get('CXX','g++'), '-std=c++11','-Wall','-Wextra','-Werror','-pedantic',str(root/'behavior_test.cpp'),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
