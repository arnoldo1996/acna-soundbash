# SOUNDBASH — Technical Specification v1.0

> **Implementation status — 0.8.1 (Spectrogram & Packaging Polish).**
> 0.8.1 adds a 128-band scrolling spectrogram with dB/frequency axes, peak-hold curve, strongest-band marker and palette-matched heat map, removes the stale installed binary, and makes ZIP packaging leave only the archive. 0.8 turned the FX rack into a user-orderable insert chain (Delay, Chorus, Reverb, Phaser, Crusher, Filter), added three new effects, stored chain order in state, and made modulation assignments editable from a clickable badge. 0.7 introduced the brushed-metal interface and six metal palettes. 0.6.1 made the editor resizable and fixed modulation read-back. 0.6 added the A/B/C/D spectral vector morph, selectable FFT, live input scope and snapshot persistence. The 0.5 spectral gate, colour oversampling, 12-program factory bank and ZIP packager remain. The matrix has 48 destinations. The build installs to `C:\Program Files\Common Files\VST3`. See `docs/RELEASE_NOTES_0.8.1.md`. This v1.0 document remains the long-term product reference.

## Product definition
SOUNDBASH is a hybrid VST3 instrument/effect from ACNA AUDIO. It accepts live DAW audio and loaded samples, supports MIDI-triggered granular playback, and processes the resulting signal through a spectral transformation engine and colour-synthesis stage. Its primary application is colour bass and adjacent experimental bass-music sound design.

## Platform and stack
- Framework: JUCE 8.0.6
- Language: C++17
- Build: CMake
- Initial target: Windows 10/11 x64, VST3 and Standalone
- Audio: mono/stereo, floating-point processing
- MIDI: note input, velocity and pitch mapping
- Sample formats: WAV, AIFF, FLAC, OGG via JUCE formats

## Signal flow
1. Input stage: live audio and/or loaded sample buffer.
2. Granular stage: grain size, density, position, pitch, spray, reverse probability, envelope and wet mix.
3. Spectral stage: STFT analysis/synthesis, spectral freeze, smear, frequency remapping/shift and spectral mix.
4. Colour stage: nonlinear saturation, wavefolding, resonant/formant emphasis and wet mix.
5. Output stage: future stereo width, effects, output gain and peak protection.

## Core parameter groups
### Granular
- Grain Size: 5–500 ms
- Density: 1–80 grains/s
- Position: normalized 0–1
- Pitch: -36 to +36 semitones
- Spray: 0–1
- Reverse: 0–1 probability
- Grain Mix: 0–1

### Spectral
- FFT size: selectable 512 / 1024 / 2048 / 4096 (75% overlap); 2048 default
- Window: periodic Hann
- Latency: FFT − 1 samples (511 / 1023 / 2047 / 4095), reported to the host
- Freeze: on/off spectral snapshot
- Smear: 0–1 frequency and temporal spectral blur
- Spectral Gate: 0–1 soft-knee gate around frame peaks
- Spectral Vector: four (A/B/C/D) captured 128-band spectral envelopes blended by X/Y; magnitude morph with live phase, state-persisted
- Transient Preserve: 0–1 morph ducking on spectral flux
- Morph: 0–1 depth of the vector blend (falls back to the freeze blend with no snapshots)
- Partial Shift: −2000…+2000 Hz constant-frequency partial movement
- Spectral Mix: 0–1
- Harmonic Reconstruction: amount, tilt (−12…+12 dB/oct), stretch (0.5–2.0)
- Formant Designer: amount, vowel (A/E/I/O/U morph), shift (−24…+24 st), Q (0.5–8)

### Colour
- Drive: 1–20
- Wavefold: 0–1
- Harmonic Exciter: 0–1
- Exciter Tone: 0–1 (crossover and high-band drive)
- Colour Mix: 0–1
- Future: vowel/formant bank in the colour stage, multiband distortion, resonator tuning and key-aware harmonic emphasis
- Output: −24…+24 dB trim and safety soft clipper

### Modulation
- LFO 1 / LFO 2: rate (0.01–20 Hz), shape (sine/triangle/saw/square/S&H), depth, phase, tempo sync, division (1/1–1/32)
- ENV 1 / ENV 2: attack, decay, sustain, release (1–5000 ms, 0–1)
- STEP 1: tempo-synced rate (1/4–1/32), swing, random, gate and 16 drawable step values
- RANDOM: rate (0.05–20 Hz) and smoothing
- XY X / XY Y: 0–1 macros
- 7 source enable switches
- 8 matrix slots: source, destination and bipolar depth (−1…+1)
- 48 destinations: every continuous sound and FX parameter, the spectral gate, the vector X/Y axes and the new FX modules
- Modulation is evaluated at block rate, applied in normalised parameter space, and published to the UI for animated rings and meters

### FX
- User-orderable insert chain: Delay, Chorus, Reverb, Phaser, Crusher, Filter
- Delay: on/off, 1–2000 ms or host-synced 1/1–1/32, feedback, mix
- Chorus: on/off, rate, depth, mix
- Reverb: on/off, size, damping, mix
- Phaser: on/off, rate, depth, feedback, mix (4-stage allpass)
- Crusher: on/off, bit depth 1–16, downsample 1–64, mix
- Filter: on/off, LP/BP/HP mode, cutoff 20–20 kHz, resonance, mix
- Stereo: fixed master width 0–2, pan −1…+1 after the inserts
- Chain order is stored in plugin state and is not a host parameter
- All continuous FX parameters are modulation destinations
- FX page with draggable chain tiles, eight metal module cards, stereo field and source chips

### Polyphony and input
- 1–16 granular voices (default 8)
- Shared grain pool with voice-aware pitch/velocity spawning
- Oldest-voice stealing
- MIDI note stack, velocity, pitch bend and all-notes-off

### Sample state and presets
- 16-bit FLAC sample embedding in plugin state
- Budget: ~12 seconds / 8 MB encoded; path relinking beyond the budget
- `.sbpreset` XML user presets with the full state and embedded sample
- Factory + user preset browser
- User preset folder: `Documents\ACNA Audio\SOUNDBASH\Presets`

### Interface and installation
- Resizable editor: 960 × 615 to 1920 × 1230, locked 1280:820 aspect, uniform scaling of the 1280 × 820 design canvas
- MAIN, MOD, MATRIX, FX and BROWSER pages
- 137 plugin parameters (+ host bypass/program = 139 VST3)
- 12 factory programs
- Colour-stage oversampling: Off / 2× / 4×
- Selectable FFT: 512 / 1024 / 2048 / 4096
- Six metal interface palettes (GUNMETAL, TITANIUM, COPPER, OXIDE, VERDANT, BLACKOUT), stored in plugin state
- Scrolling 128-band spectrogram with frequency/dB axes, peak-hold curve and output meter
- Sample waveform and live input scope with a view toggle
- Four-corner A/B/C/D spectral vector pad
- Tooltips on every control
- Drag-and-drop modulation assignment from source chips to knobs
- Right-click assignment menu and right-drag continuous depth (Shift = fine)
- Double-click knob reset
- Animated modulation range rings and live matrix meters
- CPU load, voice count, sample rate and BPM status
- Factory + user preset browser
- Automatic VST3 copy to `C:\Program Files\Common Files\VST3\SOUNDBASH.vst3`
- `package.ps1` distributable folder + ZIP

## Engineering requirements before 1.0
- Audio-thread safety: no allocation, file I/O, locks or UI calls in processBlock. **(0.2: satisfied except for rare sample-buffer retirement; retirement queue planned.)**
- Correct mono/stereo bus negotiation and channel mapping. **(0.2: implemented.)**
- Correct latency reporting for STFT processing and host delay compensation. **(0.6: FFT − 1 samples, 511–4095, plus active colour oversampling latency; dry paths aligned.)**
- Stable overlap-add reconstruction and phase-continuous spectral transformations. **(0.2: validated by DSP identity and partial-shift tests; 0.6: vector morph keeps live phase.)**
- Sample-rate and block-size robustness. **(0.2: 44.1–96 kHz, arbitrary block sizes.)**
- Parameter smoothing for discontinuity-sensitive controls. **(0.2/0.3: implemented for mix, drive, fold, exciter, tone and output; modulation offsets are block-rate.)**
- Modulation matrix, source animation and assignment UX. **(0.8: 2 LFOs, 2 envelopes, 16-step sequencer, random, XY, 8 slots, 48 destinations, drag/drop, clickable source badges, right-click menu, right-drag depth, double-click reset, range rings.)**
- Polyphonic granular playback. **(0.4: 1–16 voices with voice-aware grain spawning.)**
- Post-colour FX rack. **(0.8: reorderable Delay/Chorus/Reverb/Phaser/Crusher/Filter inserts, fixed stereo/Output master, order stored in state.)**
- Sample state persistence. **(0.4: 16-bit FLAC embedding up to 12 s / 8 MB, path relink beyond the budget.)**
- Preset management. **(0.4: factory + user browser, `.sbpreset` XML version 1.)**
- Oversampling and anti-aliasing for nonlinear stages. **(0.5: 2×/4× colour-stage oversampling with integer latency; FX not oversampled.)**
- CPU profiling and plugin validation in Ableton Live and FL Studio. **(VST3 host validation done; DAW validation pending.)**
- Preset versioning and backward-compatible state serialization. **(0.6: 12 factory programs; `.sbpreset` version 1; vector snapshots and palette stored in state; older state loads with new parameters at defaults.)**
