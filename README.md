# StackChan Duet

A father-and-son project for two M5Stack StackChan robots. One asks “Are you awake?” The other opens its eyes and replies “Unfortunately.” Each robot keeps its own voice clips and expression cues so the exchange can run offline.

## Start here

[Voice, Sound & Character Performance Engine](docs/StackChan-Duet-Audio-Engine.md) is the original ChatGPT export from December 25, 2026. It covers speaker tuning, timing mouth movements to audio, and the two-robot dialogue.

The export refers to an earlier Duet project. It includes the audio design and example snippets, but no base firmware, board configuration, or calibration records.

## What works on the Mac

Both FFmpeg recipes in [section 5](docs/StackChan-Duet-Audio-Engine.md#5-ffmpeg-implementation) ran with FFmpeg 9.0.2 on a 2.5-second synthetic test signal. FFprobe confirmed that each WAV contained 60,000 mono samples at 24 kHz in signed 16-bit PCM. Speech quality and speaker playback still need listening tests.

## First hardware milestone

Check for an existing Duet sketch and confirm the board and speaker settings. The first test in [section 10](docs/StackChan-Duet-Audio-Engine.md#10-a-voice-asset-compiler-for-claude-code) is a short, low-volume tone triggered by a local touch. Keep radio and motion off. Verify that playback can stop before trying a voice clip.

Keep recordings and generated clips local. Ask before installing software, spending voice credits, uploading firmware, changing calibration, or enabling movement.
