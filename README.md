# ACNA SOUNDBASH — ACNA Audio

**Hybrid granular / spectral colour instrument and effect.**
SOUNDBASH combines granular source movement, deep STFT manipulation, harmonic reconstruction, formant shaping, a split-band harmonic exciter, a modulation matrix and a post-colour FX rack.

![SOUNDBASH 0.6 MAIN page](docs/soundbash_main.png)

| | |
| --- | --- |
| Product | SOUNDBASH |
| Developer | ACNA AUDIO |
| Current version | **0.8.1 — Spectrogram & Packaging Polish** |
| Plugin format | VST3 (Standalone also builds) |
| Framework | JUCE 8.0.6 |
| Language | C++17 |
| Build | CMake 3.22+ / Visual Studio 2022 |
| Platform | Windows 10/11 x64 |
| Supported rates | 44.1, 48, 88.2, 96 kHz |
| Channels | Mono / stereo |
| Default install | `C:\Program Files\Common Files\VST3\SOUNDBASH.vst3` |

---

## 0.8.1 spectrogram and packaging

### New spectrogram
- The spectral display is now a proper scrolling spectrogram with 128 frequency bands.
- Palette-matched heat map from near-black through deep accent and copper/steel to warm amber.
- Frequency grid from 20 Hz to 20 kHz with labels.
- dB grid and labels from −80 dB to 0 dB.
- Smoothed live spectrum curve with a filled body, peak-hold trace and strongest-band marker.
- Live output meter along the right edge, FFT size and LIVE status in the header.
- Two-pixel scroll for roughly 10 seconds of visible history.

### Cleaner packaging
- `package.ps1` now removes the staging folder after creating the ZIP, so only the distributable archive remains in `dist`.
- The playlist/VST3 folder no longer keeps the stale `.old` binary.
- Old 0.5–0.7 distribution folders and ZIPs were removed from `dist`.
- Use `package.ps1 -KeepStaging` when the expanded folder is wanted.

## 0.8 modular FX and modulation editing

### Reorderable FX chain
- The FX rack is now an ordered insert chain: **Delay → Chorus → Reverb → Phaser → Crusher → Filter** by default.
- Drag the numbered module tiles in the **FX CHAIN** strip to reorder them; processing follows the new order on the next block.
- Card headers show each module's current chain position.
- The order is stored in plugin state and restored with presets/sessions.
- Stereo width/pan remain a fixed master stage after the inserts; Output follows.

### New effects
- **Phaser** — 4-stage allpass phaser with rate, depth, feedback and mix.
- **Crusher** — bit-depth and sample-rate reduction with wet mix.
- **Filter** — state-variable low/band/high-pass filter with cutoff, resonance and mix.

All new continuous parameters are modulation destinations (48 total).

### Clearer modulation editing
- Dropping a source chip on a knob now shows an **ASSIGN** target state.
- Assigned knobs carry a clickable source badge in the top-right corner.
- Click the badge (or right-click the knob) to change the source, set ±50%/0% depth, or clear it.
- Right-drag still adjusts depth continuously; Shift gives fine depth. Depth/source read-back is immediate even when audio is stopped.

## 0.7 interface redesign

The neon/glow treatment has been replaced with a restrained brushed-metal hardware aesthetic.

- **Brushed-metal surfaces** with a procedural grain, machined bevels, recessed wells, corner screws and engraved panel headers.
- **Machined rotary controls** with metal bodies, rim highlights, tick marks, engraved tracks and slim accent value arcs.
- **Technical typography**: Segoe UI for labels, Consolas for values, frequencies and status text.
- **Screws and inset displays** replace bright borders and neon bars.
- **Six metal palettes** selectable in the header:

| Palette | Character |
| --- | --- |
| GUNMETAL | Graphite steel with copper accents |
| TITANIUM | Cool silver with ice-blue accents |
| COPPER | Warm copper and brass |
| OXIDE | Charcoal with rust and warm steel |
| VERDANT | Dark patinated green with brass |
| BLACKOUT | Near-black with silver and a single amber accent |

- Highlights are used sparingly for LEDs, active tabs, value arcs and meters.
- All previous functionality, resizing and modulation behaviour are unchanged.

## 0.6.1 fixes

### Resizable editor
- The editor is now resizable from **960 × 615** up to **1920 × 1230**, with a locked 1280:820 aspect ratio.
- The complete 1280 × 820 interface scales as one canvas, so the layout, typography and hit targets stay proportional at every size.
- The Standalone window is resizable too.

### Modulation adjustment fixes
- Modulation source and depth read-outs now come directly from the parameters rather than the audio-thread cache.
- Right-drag depth editing therefore starts from the real depth and no longer jumps when the host has not processed a block yet.
- Depth edits are wrapped in host automation gestures for cleaner recording/undo.
- Matrix depth sliders reset to 0% on double-click, and their tooltip explains the gesture.

## 0.6 feature set

### Spectral vector morph (new)
The morph engine is now a four-corner spectral vector rather than a single freeze blend.

- **A / B / C / D** snapshot slots capture the current transformed spectrum as a 128-band spectral envelope.
- Drag the vector puck to blend all four slots bilinearly; click a slot to capture, right-click to clear.
- Snapshots are stored in plugin state and restored with the preset.
- The vector position can be modulated (**Vector X**, **Vector Y** destinations), so LFOs can orbit the pad.
- **Transient Preserve** ducks the morph on attacks, keeping the source punch intact.
- Snapshot morphing is phase-coherent: magnitudes follow the vector, phase stays locked to the live signal.
- **MORPH** depth remains a continuous blend, controllable with the strip or the mouse wheel.

### Selectable FFT size (new)
- **FFT 512 / 1024 / 2048 / 4096** from the SPECTRAL panel.
- Smaller sizes give tighter timing and lower latency; larger sizes resolve more low-frequency detail.
- Latency follows the FFT size (`FFT − 1` samples) and is reported to the host automatically.
- All buffers are preallocated for the largest size, so switching never allocates on the audio thread.

### Live input scope (new)
- The SAMPLE panel now shows the **live input** as a moving scope when no sample is loaded.
- **VIEW INPUT / VIEW SAMPLE** toggles between the loaded sample waveform and the input monitor at any time.
- Input level is shown with a peak readout.

### Interface palettes
Six curated palettes selectable from the header:

`GUNMETAL`, `TITANIUM`, `COPPER`, `OXIDE`, `VERDANT`, `BLACKOUT`

- Palette choice is saved in plugin state.
- Panel, accent, control and text colours update live, including cached knob colours and buttons.
- Panels, knobs and buttons use the shared brushed-metal material from the 0.7 redesign.

### Modulation UX fixes (new)
- Modulation rings now show the full assigned depth range plus a smoothed live dot, so the movement is visible even at a zero crossing.
- Rings keep animating when the host transport is stopped or the Standalone is idle.
- Knobs use a finer drag curve; **double-click resets** a knob to its default.
- Right-drag depth supports **Shift** for fine adjustment.
- Tooltips include the current value and the available gestures.

### Spectral gate
- Attenuates low-level bins around the frame peaks with a soft knee.
- Part of the spectral path, after the formant designer and before smear.
- Full modulation destination and a dedicated **GATE** knob in the SPECTRAL panel.

### 2× / 4× oversampling
- Selectable colour-stage oversampling: **Off, 2×, 4×**.
- Uses JUCE polyphase IIR half-band filters with integer latency.
- Oversampling latency is added to the reported plugin latency automatically.
- Control lives in the OUTPUT card on the FX page.

### Factory preset bank
The factory bank has **12 programs** with full FX, polyphony and modulation overrides:

`INIT`, `SUB WEIGHT`, `FORMANT BASS`, `FROZEN TEXTURE`, `GROWL BASS`, `VOWEL MELT`, `SPECTRAL BLOOM`, `PRISM GROWL`, `NEON FORMANT`, `GHOST GRAIN`, `DUB RIFT`, `HARMONIC TEAR`.

Program changes reset the full parameter set to defaults and then apply the program overrides, so every factory sound is reproducible.

### Distribution packaging
- `package.ps1` builds and stages a distributable folder and ZIP containing the VST3 bundle, Standalone, README and documentation.
- Output: `dist\SOUNDBASH_0.8.1_Windows_x64.zip`.

### FX rack
Post-colour, pre-output, with a user-orderable insert chain:

- **Delay** — free time in ms or host-tempo-synced (1/1–1/32), feedback, wet mix.
- **Chorus** — rate, depth, wet mix.
- **Reverb** — size, damping, wet mix.
- **Phaser** — 4-stage allpass sweep, rate, depth, feedback, wet mix.
- **Crusher** — bit-depth reduction, sample-rate reduction, wet mix.
- **Filter** — LP/BP/HP state-variable filter, cutoff, resonance, wet mix.
- **Stereo** — fixed mid/side width and balance master stage.
- Drag the FX CHAIN tiles to reorder inserts; order is saved in state.
- Smooth parameter changes, metal depth sliders and a dedicated FX page.

### Polyphonic granular voices
- **1–16 voices**, default 8.
- Voice-aware grain spawning: overlapping notes each contribute grains at their own pitch and velocity.
- MIDI note stack, velocity, ±2-semitone pitch bend and all-notes-off.
- The header shows the active voice count; the **VOICES** control lives in the GRAIN panel.

### Embedded sample state
- Loaded samples are encoded as 16-bit FLAC and embedded in plugin state when they fit the budget.
- Budget: up to ~12 seconds and 8 MB of encoded data.
- Longer or oversized samples fall back to a stored path and are relinked when the file exists.
- Presets saved through the browser include the sample when it fits.

### Preset browser
- **BROWSER** tab with factory programs and user presets.
- User presets are stored in:
  `Documents\ACNA Audio\SOUNDBASH\Presets`
- Save, load, delete and refresh `.sbpreset` files.
- Each preset contains the full plugin state, including the embedded sample when applicable.
- Double-click a preset to load it; the 12 factory programs remain available in the header.

### Modulation system
- 2 LFOs, 2 ADSR envelopes, 16-step sequencer, random, XY macros.
- 8-slot matrix with 48 destinations, now including the FX parameters, the spectral gate, the vector axes and the new FX modules.
- Tooltips, drag-and-drop assignment, right-click assignment and right-drag continuous depth.
- Animated modulation rings show the assigned range and a smoothed live dot.
- Rings keep moving while the host is stopped or the Standalone is idle.
- Live matrix meters and a source monitor.

### Spectral engine
A phase-coherent STFT with selectable 512 / 1024 / 2048 / 4096-point FFT and 75% overlap.

- A/B/C/D spectral vector morph with transient preservation and state-persisted snapshots.
- Harmonic Reconstruction, Spectral Gate, Spectral Morph/Freeze, Formant Designer, constant-Hz Partial Shift and Spectral Smear.

### Interface
- Resizable 1280 × 820 design canvas (960 × 615 to 1920 × 1230) with locked aspect ratio.
- **MAIN / MOD / MATRIX / FX / BROWSER** tabs.
- Scrolling spectrogram with dB/frequency axes, peak-hold curve and output meter; sample waveform / live input scope; four-corner spectral vector; level meters, CPU load and voice count.
- Six interface palettes: GUNMETAL, TITANIUM, COPPER, OXIDE, VERDANT, BLACKOUT.
- Selectable FFT size in the SPECTRAL panel.
- 12 factory programs: INIT, SUB WEIGHT, FORMANT BASS, FROZEN TEXTURE, GROWL BASS, VOWEL MELT, SPECTRAL BLOOM, PRISM GROWL, NEON FORMANT, GHOST GRAIN, DUB RIFT, HARMONIC TEAR.

---

## Screens

**Modulation page**

![SOUNDBASH MOD page](docs/soundbash_modulation.png)

**FX rack**

![SOUNDBASH FX page](docs/soundbash_fx.png)

**Matrix page**

![SOUNDBASH MATRIX page](docs/soundbash_matrix.png)

**Preset browser**

![SOUNDBASH BROWSER page](docs/soundbash_browser.png)

**Palette examples**

![SOUNDBASH TITANIUM palette](docs/soundbash_palette_titanium.png)

![SOUNDBASH COPPER palette](docs/soundbash_palette_copper.png)

![SOUNDBASH VERDANT palette](docs/soundbash_palette_verdant.png)

![SOUNDBASH BLACKOUT palette](docs/soundbash_palette_blackout.png)

**Resizable editor (1600 × 1025)**

![SOUNDBASH resized large](docs/soundbash_resized_large.png)

**Modulation rings**

![SOUNDBASH modulation rings](docs/soundbash_modulation_rings.png)

---

## Signal flow

```
LIVE AUDIO / MIDI
        │
        ▼
 POLYPHONIC GRANULAR ENGINE
 voices · size · density · position · pitch · spray · reverse · mix
        │
        ▼
 SPECTRAL ENGINE
 harmonic reconstruction → formant designer → spectral gate → smear
        → A/B/C/D vector morph / freeze → partial Hz shift
        │
        ▼
 COLOUR ENGINE
 split-band saturation · harmonic exciter · wavefold
        │
        ▼
 FX RACK
 delay → chorus → reverb → stereo width/pan
        │
        ▼
 OUTPUT
 trim · safety soft clip


MODULATION ENGINE
 LFO 1/2 · ENV 1/2 · STEP 1 · RANDOM · XY X/Y
        │
        ▼
 8-slot MATRIX → normalised offsets → 48 destinations
```

The STFT engine reports **2047 samples** of latency (42.6 ms at 48 kHz) and delays its dry path by the same amount. Modulation is evaluated at block rate (~94 Hz at 48 kHz / 512 samples). The FX rack has no extra reported latency.

---

## Default install

The build is configured with `COPY_PLUGIN_AFTER_BUILD`, and JUCE's Windows x64 target is:

```
C:\Program Files\Common Files\VST3\SOUNDBASH.vst3
```

The build copies the bundle there automatically. The build tree also keeps:

```
build\SOUNDBASH_artefacts\Release\VST3\SOUNDBASH.vst3
```

Writing to the common VST3 folder requires appropriate permissions; run the build from an elevated shell if needed.

---

## Build

Requirements:
- Windows 10/11 x64
- Visual Studio 2022 with **Desktop development with C++**
- CMake 3.22+
- Git
- Internet access on first configure if JUCE is not already present

Quick build, install and test:

```powershell
.\build.ps1
```

Manual build:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DSOUNDBASH_BUILD_TESTS=ON
cmake --build build --config Release --target SOUNDBASH_VST3 SOUNDBASH_Standalone -- /m
cmake --build build --config Release --target SOUNDBASH_DSP_TESTS SOUNDBASH_PROCESSOR_TEST SOUNDBASH_VST3_HOST_TEST -- /m
```

### Distribution package

```powershell
.\package.ps1
```

This builds, stages and zips a distributable package at `dist\SOUNDBASH_0.8.1_Windows_x64.zip` containing the VST3 bundle, Standalone, README and docs. The staging folder is removed after zipping; add `-KeepStaging` to retain it.

The build tracks the project version and forces a VST3 wrapper recompile when it changes, so the binary, `moduleinfo.json` and CMake version always match.

### Local JUCE checkout

If a `JUCE/` folder exists beside `CMakeLists.txt`, CMake uses it. Otherwise it fetches JUCE 8.0.6 with `FetchContent`. The bundled `JUCE/` checkout is git-ignored.

---

## Tests

### DSP tests — 71 / 71

```
build/SOUNDBASH_DSP_TESTS_artefacts/Release/SOUNDBASH_DSP_TESTS.exe
```

Covers STFT identity at 44.1/48/88.2/96 kHz, all four FFT sizes, freeze, harmonic reconstruction, formant designer, spectral gate, A/B/C/D vector snapshots and serialisation, transient-aware morphing, partial shift, exciter, 2×/4× colour oversampling, delay echo, stereo width, chorus/reverb, reordered FX chain, phaser, crusher, filter, modulation sources/matrix routing, and granular playback.

### Processor integration tests — 37 / 37

```
build/SOUNDBASH_PROCESSOR_TEST_artefacts/Release/SOUNDBASH_PROCESSOR_TEST.exe
```

Covers sample loading, two-note polyphonic playback, FFT size/latency switching, immediate modulation source/depth read-back, modulation assignment/depth/clear, palette/snapshot/FX-order state, embedded sample encoding/restoration without the source file, and restored sample playback.

### VST3 host test

```
build/SOUNDBASH_VST3_HOST_TEST_artefacts/Release/SOUNDBASH_VST3_HOST_TEST.exe
```

Checks type discovery, **139 exposed parameters** (137 plugin + host bypass/program), 2047-sample latency, twelve programs, finite processing, state save/restore, the 1280 × 820 initial layout and resizing to larger/smaller windows.

### VST3 module validation

```powershell
build\Release\juce_vst3_helper.exe -validate `
  -path build\SOUNDBASH_artefacts\Release\VST3\SOUNDBASH.vst3 `
  -infopath build\SOUNDBASH_artefacts\Release\VST3\SOUNDBASH.vst3\Contents\Resources\moduleinfo.json
```

### Developer preview

```powershell
cmake --build build --config Release --target SOUNDBASH_EDITOR_WINDOW -- /m
"build\SOUNDBASH_EDITOR_WINDOW_artefacts\Release\SOUNDBASH Editor.exe"          # MAIN
"build\SOUNDBASH_EDITOR_WINDOW_artefacts\Release\SOUNDBASH Editor.exe" mod      # MOD
"build\SOUNDBASH_EDITOR_WINDOW_artefacts\Release\SOUNDBASH Editor.exe" matrix   # MATRIX
"build\SOUNDBASH_EDITOR_WINDOW_artefacts\Release\SOUNDBASH Editor.exe" fx       # FX
"build\SOUNDBASH_EDITOR_WINDOW_artefacts\Release\SOUNDBASH Editor.exe" browser  # BROWSER
"build\SOUNDBASH_EDITOR_WINDOW_artefacts\Release\SOUNDBASH Editor.exe" vector   # capture A-D and morph
"build\SOUNDBASH_EDITOR_WINDOW_artefacts\Release\SOUNDBASH Editor.exe" palette3 # OXIDE palette
"build\SOUNDBASH_EDITOR_WINDOW_artefacts\Release\SOUNDBASH Editor.exe" large    # 1600x1025 window
"build\SOUNDBASH_EDITOR_WINDOW_artefacts\Release\SOUNDBASH Editor.exe" small    # 960x615 window
"build\SOUNDBASH_EDITOR_WINDOW_artefacts\Release\SOUNDBASH Editor.exe" assign   # MAIN with demo modulation
```

---

## Parameter reference

### Main sound parameters (30)

| Group | Parameter | Range |
| --- | --- | --- |
| Granular | Grain Size | 5–500 ms |
| | Density | 1–80 grains/s |
| | Position | 0–1 |
| | Pitch | −36…+36 st |
| | Spray | 0–1 |
| | Reverse | 0–1 |
| | Grain Mix | 0–1 |
| Spectral | Freeze | on/off |
| | Smear | 0–1 |
| | Morph | 0–1 |
| | Partial Shift | −2000…+2000 Hz |
| | Spectral Mix | 0–1 |
| | Spectral Gate | 0–1 |
| | Vector X / Vector Y | 0–1 |
| | Transient Preserve | 0–1 |
| | FFT Size | 512 / 1024 / 2048 / 4096 |
| Harmonic | Reconstruct | 0–1 |
| | Tilt | −12…+12 dB/oct |
| | Stretch | 0.5–2.0 |
| Formant | Amount | 0–1 |
| | Vowel | 0–1 (A→E→I→O→U) |
| | Shift | −24…+24 st |
| | Q | 0.5–8 |
| Colour | Drive | 1–20 |
| | Wavefold | 0–1 |
| | Exciter | 0–1 |
| | Tone | 0–1 |
| | Colour Mix | 0–1 |
| Output | Output | −24…+24 dB |

### Performance and FX (32)

| Group | Parameters |
| --- | --- |
| Voices | 1–16 |
| Oversampling | Off / 2× / 4× |
| Delay | on/off, time, feedback, mix, sync, division |
| Chorus | on/off, rate, depth, mix |
| Reverb | on/off, size, damping, mix |
| Phaser | on/off, rate, depth, feedback, mix |
| Crusher | on/off, bits, downsample, mix |
| Filter | on/off, mode (LP/BP/HP), cutoff, resonance, mix |
| Stereo | width, pan |

### Modulation (75)

| Group | Parameters |
| --- | --- |
| LFO 1 / LFO 2 | rate, shape, depth, phase, sync, division |
| ENV 1 / ENV 2 | attack, decay, sustain, release |
| STEP 1 | rate, swing, random, gate, 16 step values |
| Random | rate, smooth |
| XY | X, Y |
| Source enables | 7 on/off switches |
| Matrix | 8 × (source, destination, depth) |

Total: **137 plugin parameters** (+ host bypass and program, 139 exposed in VST3).

---

## Using SOUNDBASH in a DAW

- **Live-input mode:** load SOUNDBASH on an audio track. With no sample loaded, the granular engine scans the most recent ~2 seconds of incoming audio.
- **Sample mode:** press **LOAD SAMPLE**, then send MIDI notes. Note 60 plays the sample at its original pitch; up to 16 voices overlap.
- **Presets:** the BROWSER tab saves the complete state, including the sample when it fits the 8 MB / 12 s budget. Longer samples are relinked by path.
- **Modulation:** drag a source chip onto a knob to assign it; click the source badge (or right-click the knob) to change the source, set ±50%/0%, or clear. Right-drag for continuous depth; Shift for fine depth.
- **FX:** drag the numbered FX CHAIN tiles to reorder Delay, Chorus, Reverb, Phaser, Crusher and Filter. Stereo width/pan and Output stay fixed at the end. The delay can sync to host tempo.
- **Latency:** enable host delay compensation. The plugin reports `FFT − 1` samples (2047 by default, 4095 at 4096 FFT), plus colour oversampling latency when enabled.

---

## Known limitations (0.8)

- Sample embedding is limited to ~12 seconds / 8 MB encoded; longer samples are relinked by path.
- Polyphony uses a shared grain pool with voice-aware spawning, not a dedicated grain allocator per voice.
- Modulation is block-rate (~94 Hz), not audio-rate.
- 2×/4× oversampling is available for the colour stage; the FX rack is not oversampled.
- FX chain order is a processor setting, not a host-automatable parameter; it is saved in state.
- Changing FFT size re-prepares the STFT and can produce a brief discontinuity.
- Spectral vector snapshots capture the post-transform spectrum at the moment of capture; they are not continuously re-analysed.
- The Standalone does not compensate its own monitor path for STFT latency.
- Freeze captures the first complete frame after engagement; freezing during silence holds silence.
- Harmonic analysis uses the mid signal for fundamental detection.
- The JUCE Standalone window can be cropped at 150% Windows display scaling; the VST3 editor is correct in DAWs.
- Sample/file I/O runs on the message thread; preset saves can take a moment for large embedded samples.

---

## Roadmap

1. **1.0 — Release:** DAW validation in Ableton Live and FL Studio, audio-rate modulation, final visual pass, factory bank curation and a signed ACNA AUDIO installer.

---

## Project layout

```
Source/                 PluginProcessor, PluginEditor
Source/UI/              Theme, look-and-feel, ModKnob, components, preset browser
DSP/                    GranularEngine, SpectralProcessor, ColourProcessor,
                        FXProcessor, ModulationEngine, ParameterIDs
Tests/                  DSPTests, ProcessorTest, VST3HostTest, EditorWindow preview
docs/                   Technical specification, release notes, screenshots
CMakeLists.txt          Plugin + test targets + system VST3 install
build.ps1               Windows build/test helper
package.ps1             Distribution folder + ZIP packager
```

---

## Credits

SOUNDBASH is developed by **ACNA AUDIO**. Built with [JUCE](https://juce.com).
