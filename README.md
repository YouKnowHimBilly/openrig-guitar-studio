# OpenRig Guitar Studio

**Feel Free to Play** — A clean-room, DRM-free **Microsoft Windows** (Universal `x86` + `x64` VST3 / Standalone) and **macOS** (Universal `arm64` + `x86_64` VST3 / AU / Standalone) guitar rig studio built with C++20, JUCE 8, and `NeuralAmpModelerCore`.

- **Author:** Brian DiMaria & Gemini 4 Neon (`youknowhim@gmail.com`)
- **GitHub:** https://github.com/YouKnowHimBilly/openrig-guitar-studio

---

## Supported Platforms & Installation

Prebuilt releases for **Microsoft Windows** and **macOS** are published on the [GitHub Releases](https://github.com/YouKnowHimBilly/openrig-guitar-studio/releases) page:

### Microsoft Windows (`x86` + `x64` Universal)
Download `OpenRig-Guitar-Studio-vX.Y.Z-Windows-x86-x64.zip`:
- **VST3 (Universal 32-bit & 64-bit bundle):** Copy `OpenRig Guitar Studio.vst3` (contains both `Contents/x86_64-win` and `Contents/x86-win`) to:
  ```text
  C:\Program Files\Common Files\VST3\
  ```
- **Standalone Apps:** Run `OpenRig Guitar Studio (x64).exe` (64-bit Microsoft Windows) or `OpenRig Guitar Studio (x86).exe` (32-bit Microsoft Windows).
- **User Presets Folder:** `%USERPROFILE%\Documents\OpenRig Presets\`

### macOS (`arm64` + `x86_64` Universal)
Download `OpenRig-Guitar-Studio-vX.Y.Z-macOS-Universal.zip`:
- **VST3:** Copy `OpenRig Guitar Studio.vst3` to `~/Library/Audio/Plug-Ins/VST3/`
- **Audio Unit (AU):** Copy `OpenRig Guitar Studio.component` to `~/Library/Audio/Plug-Ins/Components/`
- **Standalone App:** Copy `OpenRig Guitar Studio.app` to `/Applications/`
- **User Presets Folder:** `~/Documents/OpenRig Presets/`

---

## Features & Signal Chain

![OpenRig Guitar Studio UI](docs/openrig-guitar-studio.png)

1. **Input & Gate**: Input Trim (-24 to +24 dB), smooth hysteresis Noise Gate, and live lock-free YIN Chromatic Tuner.
2. **Pre-FX 1 — Comp / Boost / Wah**: Optical Comp, Studio FET, Clean Boost, Auto-Wah Filter, and **1776** (1176-style ultra-fast FET limiting amp).
3. **Pre-FX 2 — Drive / Fuzz**: Green OD, Blues Drive, Rodent Dist, Vintage Fuzz, **Unicorn** (Klon Centaur-style dual-path transparent germanium overdrive), and **Octave Fuzz** (Octavia full-wave octave-up + touch-sensitive Fuzz Face).
4. **Amplifier (13 Built-in 4x-Oversampled Voicings + Neural Amp Modeler `.nam` Loader)**:
   - Built-in amps: *Blackface Clean*, *Showstage Clean*, *Tweed Deluxe*, *British Chime*, *Boutique ODS*, *Plexi Super Lead*, *Hot-Rod 80s Lead*, *Modern High-Gain*, *Tight Metal 100*, *Studio Console DI*, *Prophesy EL34*, *EV-5149*, and **Dumbbell** (Dumble Steel String Singer / ODS clean-push with ultra-fast zero-sag transient response, piano-like lows, and vocal midrange bloom).
   - Circuit-inspired 12AX7 triode modeling with dynamic grid-conduction bias shift, inter-stage Miller capacitance filtering, and speaker-impedance resonance for organic, fizz-free tube saturation.
   - **Load NAM**: Load any `.nam` neural capture (WaveNet, A2 fast-path, LSTM, ConvNet, Linear) with automatic sample-rate resampling, -18 dB loudness normalization, and interactive Gain/Bright/EQ/Master tone shaping.
5. **Cabinet & Mic Simulator (8 Built-in IRs + Custom IR Loader)**:
   - *1x12 Open Vintage*, *1x12 Boutique EVM*, *2x12 British Blue*, *2x12 Stage Twin*, *4x10 Tweed Combo*, *4x12 Classic Green*, *4x12 Modern V30*, *Studio Direct*, plus `.wav`/`.aif`/`.flac` user IR loading.
   - Steep 36 dB/oct speaker cone rolloff, cone-fizz notch, Off-Axis mic tone, Low/High Cut, and tight dry Studio Room ambience.
6. **Post-FX 1 — Modulation**: Stereo Chorus, Vintage Tremolo, Analog Phaser, Rotary Speaker, **Optical Vibe** (4-stage asymmetric photocell Uni-Vibe swirl), and **Micro** (Eventide H3000-style MicroPitch stereo Wet/Dry/Wet detuner).
7. **Post-FX 2 — Delay**: Tape Echo (with wow/flutter + tape saturation), Analog BBD, and Stereo Ping-Pong with DAW tempo sync.
8. **Post-FX 3 — Reverb**: Studio pre-delayed Spring Tank, Studio Plate, and Ambient Hall with clean low-cut and smooth console-send mix taper.
9. **Output**: Master Output level, -0.3 dBFS Brickwall Limiter, and stereo LED meters.

Includes **42 searchable factory presets** (including **`Not John`**, **`Its True They Sad`**, **`My Pal Ed`**, **`Rust in Thrash (EL34)`**, and **`Gypsy Haze (Plexi Vibe)`**) across 9 categories plus **`[User]` presets** saved automatically to your `Documents\OpenRig Presets` folder on Microsoft Windows or `~/Documents/OpenRig Presets` on macOS (selectable via the preset dropdown, `<`/`>` arrows, `"User"` category filter, and keyword search), and a live interactive signal-chain bar (double-click any group to toggle).

---

## AI Tone & Preset Generator (Gemini)

Want to describe any tone in plain English and generate a ready-to-load `.openrig` preset?

1. Download [`docs/OpenRig-AI-Preset-Prompt.txt`](docs/OpenRig-AI-Preset-Prompt.txt) and upload it to **Gemini** (or any AI assistant).
2. Describe the guitar tone, artist, song, or vibe you want (e.g., *"Give me a David Gilmour Comfortably Numb solo tone"* or *"Warm Stevie Ray Vaughan Texas blues crunch"*).
3. Copy the `.openrig` XML code block Gemini generates and save it as `<PresetName>.openrig` inside:
   - **Microsoft Windows:** `%USERPROFILE%\Documents\OpenRig Presets\`
   - **macOS:** `~/Documents/OpenRig Presets/`
4. Select **`[User] <PresetName>`** directly from OpenRig Guitar Studio's preset dropdown or `<` / `>` arrows!

---

## Building from Source

### Microsoft Windows (Universal `x64` + `x86` via MSVC)

```powershell
git clone --recursive https://github.com/YouKnowHimBilly/openrig-guitar-studio.git
cd openrig-guitar-studio

# 64-bit x64 build & tests
cmake -B build-x64 -A x64 -DOPENRIG_COPY_PLUGIN=OFF
cmake --build build-x64 --config Release --parallel
.\build-x64\OpenRigDspTests_artefacts\Release\OpenRigDspTests.exe
.\build-x64\OpenRigVst3HostTest_artefacts\Release\OpenRigVst3HostTest.exe `
  ".\build-x64\OpenRigGuitarStudio_artefacts\Release\VST3\OpenRig Guitar Studio.vst3"

# 32-bit x86 build & tests
cmake -B build-x86 -A Win32 -DOPENRIG_COPY_PLUGIN=OFF
cmake --build build-x86 --config Release --parallel
.\build-x86\OpenRigDspTests_artefacts\Release\OpenRigDspTests.exe
.\build-x86\OpenRigVst3HostTest_artefacts\Release\OpenRigVst3HostTest.exe `
  ".\build-x86\OpenRigGuitarStudio_artefacts\Release\VST3\OpenRig Guitar Studio.vst3"
```

### macOS (Universal `arm64` + `x86_64`)

```sh
git clone --recursive https://github.com/YouKnowHimBilly/openrig-guitar-studio.git
cd openrig-guitar-studio

cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DOPENRIG_UNIVERSAL=ON
cmake --build build

# DSP & processor unit tests
./build/OpenRigDspTests_artefacts/Release/OpenRigDspTests

# Real VST3 host smoke test (loads the compiled .vst3 binary)
./build/OpenRigVst3HostTest_artefacts/Release/OpenRigVst3HostTest \
  "$HOME/Library/Audio/Plug-Ins/VST3/OpenRig Guitar Studio.vst3"

# Apple Audio Unit validation
auval -v aufx Orgs Oprg

# Build Universal Binary, run tests, and package dist/*.zip + .sha256
./scripts/package_release.sh

# Push source, tag, and trigger Microsoft Windows + macOS GitHub Release builds
./scripts/publish_github.sh
```

Prebuilt **Microsoft Windows Universal (`x86` + `x64`)** and **macOS Universal (`arm64` + `x86_64`)** releases are built automatically by GitHub Actions on every tagged release.

---

## License & Brand Notice

- Original source code in this repository is licensed under the **MIT License** — see [`LICENSE`](LICENSE).
- Third-party dependencies (`JUCE 8` and `NeuralAmpModelerCore`) are documented in [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md).
- **"OpenRig"**, **"OpenRig Guitar Studio"**, **"OpenRig Audio"**, **"Feel Free to Play"**, and the OpenRig logo artwork are copyrighted and reserved exclusively by **Brian DiMaria**.
- For all licensing, trademark, or legal requests, contact **Brian DiMaria** at `youknowhim@gmail.com`.
