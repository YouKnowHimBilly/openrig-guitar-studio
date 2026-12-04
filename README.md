# OpenRig Guitar Studio

**Feel Free to Play** — A clean-room, DRM-free **macOS (Universal arm64 + x86_64 VST3 / AU / Standalone)** and **Windows (Universal x86 + x64 VST3 / Standalone)** guitar rig studio built with C++20, JUCE 8, and `NeuralAmpModelerCore`.

- **Author:** Brian DiMaria & Gemini 4 Neon (`youknowhim@gmail.com`)
- **GitHub:** https://github.com/YouKnowHimBilly/openrig-guitar-studio

---

## Features & Signal Chain

1. **Input & Gate**: Input Trim (-24 to +24 dB), smooth hysteresis Noise Gate, and live lock-free YIN Chromatic Tuner.
2. **Pre-FX 1 — Comp / Boost / Wah**: Optical Comp, Studio FET, Clean Boost, Auto-Wah Filter, and **1776** (1176-style ultra-fast FET limiting amp).
3. **Pre-FX 2 — Drive / Fuzz**: Green OD, Blues Drive, Rodent Dist, Vintage Fuzz, **Unicorn** (Klon Centaur-style dual-path transparent germanium overdrive), and **Octave Fuzz** (Octavia full-wave octave-up + touch-sensitive Fuzz Face).
4. **Amplifier (11 Built-in 4x-Oversampled Voicings + Neural Amp Modeler `.nam` Loader)**:
   - Built-in amps: *Blackface Clean*, *Showstage Clean*, *Tweed Deluxe*, *British Chime*, *Boutique ODS*, *Plexi Super Lead*, *Hot-Rod 80s Lead*, *Modern High-Gain*, *Tight Metal 100*, *Studio Console DI*, and *Prophesy EL34*.
   - **Load NAM**: Load any `.nam` neural capture (WaveNet, A2 fast-path, LSTM, ConvNet, Linear) with automatic sample-rate resampling, -18 dB loudness normalization, and interactive Gain/Bright/EQ/Master tone shaping.
5. **Cabinet & Mic Simulator (8 Built-in IRs + Custom IR Loader)**:
   - *1x12 Open Vintage*, *1x12 Boutique EVM*, *2x12 British Blue*, *2x12 Stage Twin*, *4x10 Tweed Combo*, *4x12 Classic Green*, *4x12 Modern V30*, *Studio Direct*, plus `.wav`/`.aif`/`.flac` user IR loading.
   - Off-Axis mic tone, Low/High Cut, and Stereo Room ambience.
6. **Post-FX 1 — Modulation**: Stereo Chorus, Vintage Tremolo, Analog Phaser, Rotary Speaker, and **Optical Vibe** (4-stage asymmetric photocell Uni-Vibe swirl).
7. **Post-FX 2 — Delay**: Tape Echo (with wow/flutter + tape saturation), Analog BBD, and Stereo Ping-Pong with DAW tempo sync.
8. **Post-FX 3 — Reverb**: Spring Tank, Studio Plate, and Ambient Hall.
9. **Output**: Master Output level, -0.3 dBFS Brickwall Limiter, and stereo LED meters.

Includes **40 searchable factory presets** across 9 categories plus **`[User]` presets** saved automatically to `~/Documents/OpenRig Presets` (selectable via the preset dropdown, `<`/`>` arrows, `"User"` category filter, and keyword search), and a live interactive signal-chain bar (double-click any group to toggle).

---

## Building from Source

### macOS (Universal `arm64` + `x86_64`)

```sh
git clone --recursive https://github.com/YouKnowHimBilly/openrig-guitar-studio.git
cd openrig-guitar-studio

cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DOPENRIG_UNIVERSAL=ON
cmake --build build
```

### Windows (Universal `x64` + `x86`)

```powershell
git clone --recursive https://github.com/YouKnowHimBilly/openrig-guitar-studio.git
cd openrig-guitar-studio

# 64-bit x64 build
cmake -B build-x64 -G "Visual Studio 17 2022" -A x64 -DOPENRIG_COPY_PLUGIN=OFF
cmake --build build-x64 --config Release --parallel

# 32-bit x86 build
cmake -B build-x86 -G "Visual Studio 17 2022" -A Win32 -DOPENRIG_COPY_PLUGIN=OFF
cmake --build build-x86 --config Release --parallel
```

Prebuilt **macOS Universal** and **Windows Universal (`x86` + `x64`)** releases are also built automatically by GitHub Actions on every tagged release.

The build automatically installs the plugins locally to:
- `~/Library/Audio/Plug-Ins/VST3/OpenRig Guitar Studio.vst3`
- `~/Library/Audio/Plug-Ins/Components/OpenRig Guitar Studio.component`

## Testing & Release Packaging

```sh
# DSP & processor unit tests
./build/OpenRigDspTests_artefacts/Release/OpenRigDspTests

# Real VST3 host smoke test (loads the compiled .vst3 binary)
./build/OpenRigVst3HostTest_artefacts/Release/OpenRigVst3HostTest \
  "$HOME/Library/Audio/Plug-Ins/VST3/OpenRig Guitar Studio.vst3"

# Apple Audio Unit validation
auval -v aufx Orgs Oprg

# Build Universal Binary, run tests, and package dist/*.zip + .sha256
./scripts/package_release.sh

# Push source, tag, and upload release to GitHub (requires `gh auth login`)
./scripts/publish_github.sh
```

---

## License & Brand Notice

- Original source code in this repository is licensed under the **MIT License** — see [`LICENSE`](LICENSE).
- Third-party dependencies (`JUCE 8` and `NeuralAmpModelerCore`) are documented in [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md).
- **"OpenRig"**, **"OpenRig Guitar Studio"**, **"OpenRig Audio"**, **"Feel Free to Play"**, and the OpenRig logo artwork are copyrighted and reserved exclusively by **Brian DiMaria**.
- For all licensing, trademark, or legal requests, contact **Brian DiMaria** at `youknowhim@gmail.com`.
