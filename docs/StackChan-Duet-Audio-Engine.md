# StackChan Duet — Voice, Sound & Character Performance Engine

> **Future experiment** · The current [Duet firmware](../README.md) only plays one short greeting on robot 1. Complete the [factory backup](BACKUP.md) and [first run](FIRST-RUN.md) first. The command examples here use Bash or a Mac shell. They are optional and do not belong in the Windows setup steps.

*An extension design for the father-and-son M5Stack StackChan robotics project · December 25, 2026*

## Executive summary

Give the two StackChan robots distinct voices and expressive sound effects, and synchronize those sounds with their faces, lights, and (optionally) carefully supervised mechanical gestures. Generate high-quality voice clips offline with ElevenLabs, master them specifically for the robots' small speakers using FFmpeg, and package them with animation metadata.

The guiding principle is **maximum intelligence and processing at authoring time, minimum computation at performance time**. Once the clips are created, both robots can perform and exchange greetings entirely offline without a subscription, API call, router, or cloud service at runtime. ElevenLabs generation is optional and may incur costs; local speech synthesis and procedural sounds remain free alternatives.

This is a design and implementation guide, not a claim that the existing StackChan Duet firmware already supports audio. The FFmpeg examples were tested on synthetic signals in the earlier discussion; the speaker response, firmware audio integration and perceived sound quality have not been validated on physical robots.

## 1. Hardware and basic playback

The official M5Stack StackChan uses an ESP32-S3-based controller with 16 MB flash and 8 MB PSRAM, a small 1 W speaker driven by an AW88298 digital amplifier, dual microphones, and a microSD slot. The exact available storage for embedded clips depends on the firmware partition layout, program size and other assets.

Official sources:

- [Assembled StackChan hardware and documentation](https://docs.m5stack.com/en/StackChan)
- [StackChan Core specifications](https://docs.m5stack.com/en/core/StackChan_Core)
- [StackChan-BSP Arduino library](https://github.com/m5stack/StackChan-BSP)
- [M5Unified library](https://github.com/m5stack/M5Unified)
- [M5Unified Speaker_Class header](https://github.com/m5stack/M5Unified/blob/master/src/utility/Speaker_Class.hpp)
- [M5Unified examples](https://github.com/m5stack/M5Unified/tree/master/examples)

The M5Unified speaker API includes tones, WAV playback, raw PCM playback, volume control and virtual audio channels. For example, after the correct BSP/M5Unified initialization:

```cpp
// Illustrative only. Call after the existing M5StackChan.begin() in a future experiment.
M5.Speaker.setVolume(16);
bool accepted = M5.Speaker.tone(880, 150); // Frequency in Hz, duration in ms.
```

For a prepared WAV clip compiled into a persistent byte array:

```cpp
bool accepted = M5.Speaker.playWav(hello_wav, sizeof(hello_wav));
```

Use either example in its own scope. Check the returned flag and keep the array alive until playback ends. [M5Unified 0.3.2](https://github.com/m5stack/M5Unified/blob/0.3.2/src/utility/Speaker_Class.inl#L1452-L1529) accepts ordinary mono or stereo PCM WAV files, including the 16-bit mono output below. Use a complete, validated WAV with a standard `fmt ` chunk before the audio. [M5StackChan.begin()](https://github.com/m5stack/StackChan-BSP/blob/1.1.1/src/M5StackChan.cpp#L20-L27) already calls `M5.begin()`. Check playback, volume and stop behavior on the actual device before adding audio to a routine. There is no tested speaker level yet.

Four possible sound sources:

| Approach | Possibilities | Internet required? |
|---|---|---|
| Procedural sound | Chirps, squeaks, whistles, emotional vocalizations | No |
| Recorded sound | Laughs, sighs, greetings, recordings of your own voices | No |
| Locally synthesized speech | Distinct synthetic character voices | No, once tools/models are installed |
| ElevenLabs or other external TTS | Highly expressive character performances | Only for generation |

A free, local TTS option is [Piper](https://github.com/OHF-Voice/piper1-gpl). On macOS, the built-in speech engine is another easy starting point:

```bash
say -v Daniel -o hello.aiff "Oh! You again."
ffmpeg -i hello.aiff -ar 44100 -ac 1 -c:a pcm_s16le master.wav
```

A procedural sound engine could use oscillators, pitch sweeps, vibrato, envelopes and randomized vocalizations. For microphone interaction, start with turn-taking rather than full-duplex conversation: the vendor's CoreS3 examples switch between microphone and speaker use. Confirm the specific hardware and driver behavior before designing simultaneous recording and playback.

## 2. ElevenLabs: create high-quality source assets

The example uses **Eleven v4** (API model ID `eleven_v4`) for pre-rendered speech. Recheck [model availability](https://elevenlabs.io/docs/overview/models), account access and pricing before spending credits.

- [ElevenLabs text-to-speech models](https://elevenlabs.io/docs/overview/capabilities/text-to-speech)
- [Eleven v4 and v4 Turbo](https://elevenlabs.io/v4)
- [Create speech API reference](https://elevenlabs.io/docs/api-reference/text-to-speech/convert)
- [ElevenLabs TTS API integration guide](https://elevenlabs.io/blog/text-to-speech-api-integration)

Prefer uncompressed 44.1 kHz PCM/WAV masters if the subscription supports them (the API documentation says 44.1 kHz PCM/WAV requires Pro or higher). Otherwise request a supported lower-rate uncompressed output, such as 24 kHz PCM, rather than lossy MP3. Do not upsample solely to pretend to increase original quality. Keep the original masters so that speaker-specific tuning can be repeated without regenerating speech.

Generate several takes per line when useful; choose the one with the best delivery, and keep different emotional variants of recurring phrases. Give one robot an enthusiastic voice and the other a dry, perpetually unimpressed voice.

### Example generation request

Set the API key in a local environment variable or secret manager, and select a voice ID you are authorized to use. This example requests raw 16-bit 24 kHz PCM, then places it in a WAV container. Verify the exact format supported by your account against the API documentation.

```bash
# Set ELEVENLABS_API_KEY and ELEVENLABS_VOICE_ID privately first.
curl --fail --silent --show-error \
  -X POST "https://api.elevenlabs.io/v1/text-to-speech/${ELEVENLABS_VOICE_ID}?output_format=pcm_24000" \
  -H "xi-api-key: ${ELEVENLABS_API_KEY}" \
  -H "Content-Type: application/json" \
  --data '{"text":"[sighs] Oh. It is you again.","model_id":"eleven_v4"}' \
  --output master.pcm &&
ffmpeg -f s16le -ar 24000 -ac 1 -i master.pcm \
  -c:a pcm_s16le master.wav
```

For a Pro-tier workflow, request an available 44.1 kHz lossless format instead and adjust the raw PCM input sample rate to match. Verify the response and resulting file before mastering. Do not put API keys on the robot, commit them to Git, or include them in asset metadata. Generation costs should be tracked, cached, and explicitly approved before batch jobs. No API calls were made while preparing this document.

## 3. Mastering for miniature speakers

Do not simply downsample a studio-quality voice recording. A miniature loudspeaker has limited excursion, power and low-frequency capability. Process the audio to spend its available headroom on audible, intelligible speech.

Although M5Stack publishes hardware specifications, we do not have a measured acoustic response for these assembled robots. These settings are starting hypotheses, not a calibrated curve.

### Processing sequence

```mermaid
flowchart TD
    A[ElevenLabs or local speech master] --> B[Mono conversion]
    B --> C[Optional virtual bass synthesis]
    C --> D[High-pass / resonance EQ / presence EQ]
    D --> E[Optional de-essing and low-pass]
    E --> F[Dynamic range compression]
    F --> G[Loudness normalization and peak control]
    G --> H[24 kHz mono 16-bit PCM WAV]
    H --> I[Animation analysis and asset packaging]
```

| Stage | Initial settings | Purpose |
|---|---|---|
| High-pass | 250 Hz, 12 dB/octave | Reduce inefficient low frequencies, excursion and wasted power |
| Virtual bass | Source band 80–220 Hz | Recover some perceived depth through audible harmonics |
| Presence EQ | +2.5 dB at 2.5 kHz, Q 0.9 | Increase speech intelligibility where appropriate |
| Resonance EQ | Determine experimentally | Attenuate enclosure rattles, harshness and boxiness |
| De-esser | Optional, focus on roughly 5–7 kHz | Tame excessively sharp consonants |
| Low-pass | 6.5 kHz | Reduce unnecessary high-frequency content |
| Compression | 3:1, approximately −18 dBFS threshold | Bring quieter details forward; control loud peaks |
| Attack/release | 8 ms / 100 ms | Retain articulation while smoothing dynamics |
| Loudness | Initially −19 LUFS integrated | Consistent perceived volume across clips |
| True peak ceiling | Initially −3 dBTP | Provide digital headroom |
| Final encoding | 24 kHz, mono, signed 16-bit little-endian PCM in WAV | Straightforward embedded playback |

The digital threshold and peak ceiling do not guarantee safe acoustic volume or prevent physical overload. Start with low device volume; back off if there is audible distortion, rattling, or unexpected heating. Choose the loudness target based on real listening tests rather than pursuing maximum loudness.

### Why these filters?

- Removing low-frequency content leaves more effective level for intelligible midrange speech.
- A modest presence boost may help articulation, but an enclosure with a strong resonance in this band could instead require attenuation.
- A low-pass filter below the final Nyquist frequency of 12 kHz is a conservative choice for this application; assess whether additional bandwidth sounds better.
- Compression is useful for making whispers and quieter syllables more audible, but exaggerated compression makes speech tiring and can raise background noise.
- Loudness normalization provides consistency across clips. A true-peak limit gives headroom for subsequent processing and playback. Check final resampled files, because resampling can change peak amplitude.

## 4. Psychoacoustic virtual bass

The neat technique here is the **missing fundamental** effect. The auditory system can infer pitch from a series of upper harmonics even when the fundamental is weak or absent.

For example, a voice with a 120 Hz fundamental may have energy at:

| Harmonic | Frequency | Role |
|---|---:|---|
| Fundamental | 120 Hz | May be poorly reproduced |
| Second | 240 Hz | Near the proposed high-pass transition |
| Third | 360 Hz | More likely to be audible |
| Fourth | 480 Hz | Additional pitch information |
| Fifth | 600 Hz | Additional pitch information |

The virtual-bass algorithm extracts the low-frequency band, synthesizes upper harmonics, removes residual low-frequency and DC content from the synthesized branch, and mixes a small amount back into the high-passed voice. It does not make the speaker physically reproduce deep bass. It may make a voice retain more of its apparent depth.

Relevant research: [Perceptual Quality Improvement and Assessment for Virtual Bass Systems — Audio Engineering Society](https://aes.org/publications/elibrary-page/?id=18050).

| Algorithm | Complexity | Character |
|---|---|---|
| Rectification | Low | Mostly even harmonics, potentially buzzy |
| Polynomial waveshaping | Low | Controllable even and odd harmonics |
| Saturation | Low | Warmth and harmonic density |
| Phase-vocoder methods | High | More explicit harmonic placement |
| Pitch-synchronous synthesis | High | Potentially more natural depth for voiced speech |

Speech already contains substantial upper-harmonic content. Virtual bass can also create intermodulation products, change vowel timbre, or make the voice sound buzzy. Use subtle settings and compare with a no-enhancement baseline at matched perceived loudness. A more sophisticated future implementation could use [NumPy](https://numpy.org/) and [SciPy](https://scipy.org/) to estimate voiced/unvoiced regions and synthesize pitch-synchronous harmonics.

## 5. FFmpeg implementation

- [Download FFmpeg](https://ffmpeg.org/download.html)
- [FFmpeg filter documentation](https://ffmpeg.org/ffmpeg-filters.html)
- [High-pass](https://ffmpeg.org/ffmpeg-filters.html#highpass), [low-pass](https://ffmpeg.org/ffmpeg-filters.html#lowpass), [equalizer](https://ffmpeg.org/ffmpeg-filters.html#equalizer)
- [Compressor](https://ffmpeg.org/ffmpeg-filters.html#acompressor), [loudness normalization](https://ffmpeg.org/ffmpeg-filters.html#loudnorm), [limiter](https://ffmpeg.org/ffmpeg-filters.html#alimiter)
- [Audio expression evaluator](https://ffmpeg.org/ffmpeg-filters.html#aeval), [mixer](https://ffmpeg.org/ffmpeg-filters.html#amix)
- [FFprobe documentation](https://ffmpeg.org/ffprobe.html)

### Baseline preset (no virtual bass)

```bash
ffmpeg -i master.wav \
  -af "aformat=channel_layouts=mono,\
highpass=f=250:p=2,\
equalizer=f=2500:t=q:w=0.9:g=2.5,\
lowpass=f=6500:p=2,\
acompressor=threshold=0.125:ratio=3:attack=8:release=100:knee=2.8:detection=rms,\
loudnorm=I=-19:TP=-3:LRA=5" \
  -ar 24000 \
  -ac 1 \
  -c:a pcm_s16le \
  robot.wav
```

### Experimental virtual-bass preset

```bash
ffmpeg -i master.wav \
  -filter_complex "
    [0:a]aformat=channel_layouts=mono,
         asplit=2[dry][bass];
    [dry]highpass=f=250:p=2[d];
    [bass]highpass=f=80,
          lowpass=f=220,
          aeval=exprs='4*val(0)*val(0)+4*val(0)*val(0)*val(0)',
          highpass=f=250,
          lowpass=f=1000[h];
    [d][h]amix=inputs=2:weights='1 0.2':normalize=0,
          equalizer=f=2500:t=q:w=0.9:g=2.5,
          lowpass=f=6500,
          acompressor=threshold=0.125:ratio=3:attack=8:release=100,
          loudnorm=I=-19:TP=-3:LRA=5[out]
  " \
  -map "[out]" \
  -ar 24000 -ac 1 -c:a pcm_s16le \
  robot_virtual_bass.wav
```

The polynomial combines second-order and third-order waveshaping. The wet branch is filtered and mixed at 20% weighting, as an experimental starting point; that weight is not a calibrated harmonic level. Try 0, 0.1, 0.2 and other small values. Because distortion products depend strongly on the input level, a more advanced design would account for the level of the extracted bass band. The post-mix compressor and normalization help control digital levels.

### Verify finished assets

```bash
ffprobe -v error -select_streams a:0 \
  -show_entries stream=codec_name,sample_rate,channels,duration \
  -of default=noprint_wrappers=1 robot.wav

ffmpeg -hide_banner -i robot.wav \
  -af "loudnorm=I=-19:TP=-3:LRA=5:print_format=json" -f null -
```

Inspect the measured input loudness and true peak in the second command. A robust build tool should enforce duration/size limits, verify PCM format, reject unexpected clipping, and handle silence and near-silence explicitly.

### Production refinements

- Use two-pass FFmpeg loudness normalization for ordinary spoken lines, feeding the measured values from the first pass into the second.
- For short laughs, chirps and other sub-second vocalizations, integrated LUFS can be unstable or not meaningful. Use an appropriate peak/RMS method and listen to them in context; don't blindly normalize every clip to the same target.
- Leave digital headroom and remeasure after final resampling. If required, apply final peak attenuation or a limiter with verified settings. Avoid auto-makeup gain that would undermine headroom.
- Compare both presets, not just louder versus quieter output. Preserve the unprocessed master.
- Batch processing should avoid excessive silence, abruptly clipped waveforms and clicks at clip boundaries. Short fades can help when needed; avoid cutting quiet phonemes or natural breaths.

Both main filter chains were executed successfully in the prior discussion on generated sine-wave inputs using FFmpeg 7.1.5 and produced 24 kHz mono PCM s16le WAVs. That is a syntax/encoding check, not proof that the result sounds better on actual speech or the physical speaker.

## 6. Calibrate the real speakers together

This is a particularly interesting project for Claude Code: use a computer with a microphone to measure the StackChan's actual output and iteratively improve an audio preset. A computer microphone is sufficient for comparative experiments; an optional calibrated measurement microphone would improve absolute measurements but is not required for the project.

1. Place the robot on a stable table in a quiet room. Keep a microphone in a fixed location and orientation.
2. With movement disabled and playback at low volume, play short, gentle swept-frequency or stepped-tone tests. Avoid attempting to force low bass out of the speaker.
3. Record the test signal and estimate relative frequency response.
4. Identify enclosure resonances, sharp peaks and regions where the speaker rolls off or distorts.
5. Assess harmonic distortion conservatively; discontinue tests if the device rattles, clips, or heats.
6. Generate a modest parametric EQ preset that cuts resonances rather than trying to boost frequencies the speaker cannot reproduce.
7. Master the same voice clips with multiple presets and compare them at matched perceived volume.
8. Repeat on the second robot to see whether the enclosures differ.

Room acoustics, microphone response, automatic gain control, and positioning can confound measurements. Treat uncalibrated measurements as relative comparisons. Digital headroom and a limiter alone cannot guarantee that the physical amplifier or speaker remains linear.

Useful optional tools:

- [Room EQ Wizard](https://www.roomeqwizard.com/) — acoustic measurement and response analysis
- [Audacity](https://www.audacityteam.org/) — recording, waveform and spectral inspection
- [SciPy signal processing](https://docs.scipy.org/doc/scipy/reference/signal.html) — programmatic measurements, analysis and filter design

## 7. From voice clip to character performance

The most interesting next step is a multimodal expression engine. Instead of treating sound, face, lights and movement as independent systems, define a common choreography format.

Example: a delighted greeting lasting 2.5 seconds.

| Time | Face | Voice | Lights | Optional gesture concept |
|---|---|---|---|---|
| 0.00–0.40 s | Gasp / wide eyes | Brief breath | Green pulse begins | No movement by default |
| 0.40–1.00 s | Smile | "Hey!" | Gentle pulse | Look up if separately authorized |
| 1.00–2.00 s | Big smile and animated mouth | "Great to see you!" | Brightens slightly | Small nod if separately authorized |
| 2.00–2.50 s | Relaxed smile / blink | Tail ends | Return to idle | Return to safe state |

The gesture ideas are artistic descriptions, not automatically executable motor commands. Preserve the original Duet motion gate: motion disabled by default, supervised local arming and calibrated starting pose, finite bounded gestures, timeout and latching stop. A remote message or audio timeline must never bypass those safeguards.

### Offline animation analysis

The audio processing pipeline should produce not just a mastered WAV, but a complete character performance asset.

```text
greeting_enthusiastic/
├── master.wav
├── speaker_optimized.wav
├── virtual_bass.wav
├── mouth_animation.json
├── performance.json
└── metadata.json
```

| Analysis | Robot behavior |
|---|---|
| Amplitude envelope at 50 Hz | Mouth opening and simple lip synchronization |
| Phoneme or viseme timing | Distinct mouth shapes |
| Pitch contour / voiced segments | Eyebrow, gaze and eye motion |
| Syllable onsets | Facial or light accents; optional gestures only through the local gate |
| Emotional annotation | Expression and color selection |
| Pauses | Blinks, breathing, resting mouth |
| Audio intensity | Gentle LED animation |

Start with simple amplitude-driven lip sync: compute a smoothed short-window RMS envelope from the selected mastered audio, compress it into 0–1 values and sample every 20 ms (50 Hz). Use a noise floor to close the mouth in pauses, with fast attack and slower release to avoid jitter. More elaborate phoneme/viseme animation can be introduced later. Use actual playback time or a carefully tested elapsed-time offset to keep the animation synchronized.

Example authoring metadata (proposed, not an implemented schema):

```json
{
  "id": "greeting_enthusiastic",
  "character": "enthusiastic",
  "emotion": "happy",
  "audio": "speaker_optimized.wav",
  "mouth": "mouth_animation.json",
  "duration_ms": 2500,
  "face": [
    {"at_ms": 0, "expression": "curious"},
    {"at_ms": 400, "expression": "happy"},
    {"at_ms": 2200, "expression": "calm"}
  ],
  "lights": [{"at_ms": 0, "preset": "gentle_green_pulse"}],
  "motion": "none"
}
```

Define and validate the schema before shipping it. A compiler can turn the human-editable JSON into compact arrays for the firmware. The runtime should use nonblocking scheduling, a single active clip or bounded queue, cancellation on STOP, and no dynamic Wi-Fi requests during playback. On failed audio playback, fall back gracefully to visual expression.

## 8. Robot-to-robot dialogue

The optional ESP-NOW feature in the existing Duet design can be extended to communicate **performance IDs**, while the actual sound is stored locally.

- Robot A: "Are you awake?"
- Robot B: Slowly opens its eyes. "Unfortunately."
- Robot A: Giggles and smiles excitedly.
- Robot B: Sighs and looks away on its display.

Only predefined, validated, rate-limited performance identifiers should be accepted remotely. No audio needs to traverse the radio. Use sequence IDs, duplicate suppression, fixed maximum turn count, timeout and explicit initiation to prevent indefinite exchanges. Do not add remotely accessible motor commands. A local STOP should terminate audio and prevent further scripted reactions as well as preserving existing movement-stop behavior.

- [ESP-NOW official documentation](https://docs.espressif.com/projects/esp-idf/en/latest/esp32/api-reference/network/esp_now.html)

## 9. Storage

Uncompressed 24 kHz, 16-bit mono PCM requires 48,000 bytes per second (48 kB/s or 2.88 MB/minute), excluding small WAV headers. At 16 kHz, it requires 32 kB/s or 1.92 MB/minute.

| Example | 24 kHz PCM | 16 kHz PCM | Approx. 24 kHz 4-bit IMA ADPCM |
|---|---:|---:|---:|
| 25 clips × 2.5 s | 3.0 MB | 2.0 MB | 0.75 MB |
| 100 clips × 2.5 s | 12.0 MB | 8.0 MB | 3.0 MB |
| 300 clips × 2.5 s | 36.0 MB | 24.0 MB | 9.0 MB |
| 1 minute | 2.88 MB | 1.92 MB | 0.72 MB |

ADPCM estimates exclude block headers and overhead; a compatible decoder would need to be implemented and tested rather than assuming the BSP accepts this WAV encoding. The entire flash device is not available for audio assets.

For the first lab, embed only a few very short PCM WAVs with the firmware, avoiding additional accessories. For larger libraries, investigate a dedicated flash filesystem, compressed assets, or an optional microSD card. Be mindful of flash layout, file I/O latency, PSRAM use and firmware update/recovery behavior.

## 10. A voice asset compiler for Claude Code

Proposed repository additions:

```text
stackchan-duet/
├── audio/
│   ├── voices/
│   ├── effects/
│   ├── presets/
│   │   ├── stackchan-baseline.json
│   │   └── stackchan-virtual-bass.json
│   └── generated/
├── expressions/
│   ├── delighted.json
│   ├── annoyed.json
│   └── sleepy.json
├── tools/
│   └── voice.py
├── StackChanDuet/
│   ├── AudioEngine.h
│   ├── SpeechAnimator.h
│   └── Choreography.h
├── tests/
└── CLAUDE.md
```

Proposed CLI (not yet implemented):

```bash
python tools/voice.py generate \
  --character grumpy \
  --text "[sighs] Oh. It's you again." \
  --model eleven_v4 \
  --takes 3 \
  --emotion annoyed \
  --preset stackchan \
  --virtual-bass \
  --animate
```

The tooling should:

1. Resolve a character to its configured, authorized voice and model.
2. Estimate generation budget; require explicit approval for billable batches.
3. Cache original lossless outputs using a content key covering model, voice ID, text, generation settings and take index.
4. Preserve the master. Apply the selected mastering preset and record FFmpeg version and filter parameters.
5. Verify the converted clip, duration, loudness/peak and storage usage.
6. Compute mouth and other animation metadata using the final audio.
7. Package selected assets into code or files the ESP32 can play.
8. Generate a manifest with IDs, versions, checksums, durations, source provenance and total asset size.
9. Support a fully offline `master` mode using user-supplied audio or local TTS; rerunning the pipeline must not require ElevenLabs credits.
10. Never include secrets in robot assets, logs, or version control.

### Suggested implementation sequence

- Phase 1: Add a low-volume tone triggered by a touch, with radio and movement disabled.
- Phase 2: Play one short embedded WAV; test playback completion and cancellation.
- Phase 3: Implement and test the offline mastering CLI with both presets.
- Phase 4: Generate two distinctly voiced clips and compare sound on each robot.
- Phase 5: Add amplitude-driven mouth animation and a synchronized face/light timeline.
- Phase 6: Add a small, finite wireless dialogue using preloaded performance IDs.
- Phase 7: Measure the speakers and refine the mastering preset.
- Phase 8: Explore larger character libraries, improved lip sync and more advanced procedural sounds.

### Starter prompt for Claude Code

> Read CLAUDE.md and this audio-engine design. Explain the proposed audio pipeline and inspect the installed StackChan-BSP and M5Unified APIs. First implement a very small, local, nonblocking audio test using a tone, leaving motion and radio off. Then build an offline FFmpeg voice asset compiler with the baseline and experimental virtual-bass presets and tests for the output format. Do not spend ElevenLabs credits, install software, upload firmware, change calibration or enable movement without our explicit approval. Keep API credentials local. Distinguish desktop validation, Arduino compilation and observed hardware behavior. Help us evaluate audio at low volume before adding the choreography engine.

## 11. Verification status and open questions

| Item | Status |
|---|---|
| Baseline and experimental virtual-bass chains | Both ran again on a synthetic input with FFmpeg 9.0.2 on Mac. See [validation](VALIDATION.md#optional-audio-design). |
| Output codec/sample rate/channels | FFprobe confirmed 24 kHz mono signed 16-bit PCM WAV on both outputs |
| ElevenLabs current model and API documentation | Official documentation checked; no generation performed |
| ElevenLabs account access, tier, voice selection and cost | To be determined by the user |
| Actual assembled StackChan acoustic response | Not measured |
| M5Unified API integration in Duet | Calls compiled in a separate M5CoreS3 check. Playback remains outside the Duet sketch. |
| Actual PCM WAV playback and volume | Not tested on hardware |
| Simultaneous speaker/microphone behavior | Hardware-/driver-dependent; verify |
| Mouth synchronization and choreography | Proposed |
| Robot-to-robot voice dialogue | Proposed |
| Embedded asset capacity | The [tested Arduino build](BUILD.md) allows 3 MiB for the entire application, including any compiled audio arrays. Recheck size after every asset change. |
| Mechanical gestures | Subject to the original project safety process; not authorized by the audio script |

The point is to create a reusable pipeline, then tune it with empirical measurements and listening tests. The first successful milestone is two little robots with distinct voices, locally stored clips, expressive faces and lights — no additional hardware and no online dependency during their performance.
