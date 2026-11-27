# AFTERROOM — Ryder Music

Original VST3 studio-room / chamber ambience project for Windows 11 and FL Studio.

## Version 0.1.1 changes
- Pre-delay is now a real delay line on the wet path (it was ignored before).
- The Decay knob now drives the main room size (it was unused before).
- Tone control is a real 3-band EQ (low shelf 200 Hz, mid peak 1.2 kHz, high shelf 6 kHz) instead of a broad gain approximation.
- Chamber is processed in parallel with the main room instead of in series.
- Input gain is applied to the dry signal too, so Mix stays consistent when Input changes.
- Bus layout is locked to stereo in and out (the reverb and compressor path assumes stereo).
- Editor knobs use owned Label/Slider members; the previous heap-allocated labels with pointers stored in properties are gone.
- COPY_PLUGIN_AFTER_BUILD is off, so CI builds do not try to write to Program Files.
- Artifact upload fails loudly if no VST3 bundle is produced.

## Current prototype scope
- Stereo VST3 effect, 64-bit.
- Reverb and Re-Mic operating modes.
- Four room-size voicings, close/mid/far contribution controls.
- Secondary chamber, stereo width, input/output, mix, tone and compression controls.
- Host parameter state serialization.

## Important audio note
This is an original algorithmic room/reverb prototype. It is not an acoustic clone of UAD Sound City Studios and does not include licensed impulse responses, room measurements, microphone models, or proprietary UAD processing.

## Requirements
- Windows 11 x64
- Visual Studio 2022 with Desktop development with C++
- CMake 3.22+
- Git
- Internet connection on first configure (CMake downloads JUCE 8.0.6)

## Build locally
Open a Developer PowerShell for VS 2022 in this folder:

```powershell
cmake -B build -S . -A x64
cmake --build build --config Release --target AFTERROOM_VST3
```

The VST3 bundle is created under `build/AFTERROOM_artefacts/Release/VST3/AFTERROOM.vst3`.

Copy the bundle to `C:\Program Files\Common Files\VST3`, then open FL Studio and run Plugin Manager > Find installed plugins.

## Publish to GitHub
1. Create an empty repository named `AFTERROOM`.
2. From inside this folder:

```powershell
git init
git add .
git commit -m "AFTERROOM v0.1.1"
git branch -M main
git remote add origin https://github.com/YOUR-USERNAME/AFTERROOM.git
git push -u origin main
```

3. Open Actions and inspect `Build AFTERROOM VST3 (Windows)`.
4. Download the `AFTERROOM-Windows-VST3` artifact from the completed run.

## Open engineering items
- Replace the algorithmic room with a stable stereo FDN and early-reflection network.
- Validate mono/stereo behaviour in other hosts, latency reporting, automation and preset recall.
- Measure CPU load and check for coefficient-update allocations at high automation rates.
- GUI polish based on the reference image.
