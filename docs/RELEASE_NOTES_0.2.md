# SOUNDBASH 0.2.0 — Spectral Colour Engine

Release date: 8 November 2026
Developer: ACNA AUDIO
Format: VST3 / Standalone (Windows x64)

---

## Summary

SOUNDBASH 0.2 turns the 0.1 scaffold into a working spectral colour instrument. The STFT prototype has been replaced with a validated phase-coherent engine, and the five planned 0.2 features are implemented:

1. Harmonic Reconstruction
2. Spectral Morph / Freeze
3. Formant Designer
4. Spectral Frequency Shifter (constant-Hz partial shift)
5. Harmonic Exciter

The UI, parameter set, factory programs, sample handling, tests and build have been rebuilt around those features.

---

## 1. Harmonic Reconstruction

The engine detects a monophonic fundamental using a YIN-style difference function on a decimated pitch history, then rebuilds a harmonic series in the spectral domain.

- Fundamental range: 25–1200 Hz
- Pitch analysis: mono mid signal, ~1024-sample window at ~12 kHz after decimation, refreshed every STFT hop
- Harmonic placement: `f_h = f0 · h^stretch`
- **Reconstruct** blends the rebuilt harmonic series with the original spectrum
- **Tilt** applies a dB/oct slope across the harmonic series
- **Stretch** moves the series away from exact integer ratios for inharmonic colour-bass tones
- Reconstructed energy is level-matched to the source harmonic energy before blending

## 2. Spectral Morph / Freeze

A frozen spectral snapshot is held in magnitude/phase form.

- **Freeze** captures the first complete analysis frame after engagement.
- While frozen, the phase advances by the bin-centre phase increment every hop, giving a stable frozen timbre instead of frame-rate beating.
- **Morph** blends the transformed live spectrum with the frozen (or current original) spectrum.
- With freeze off, Morph acts as a parallel clean-spectrum blend; with freeze on, it morphs between the live transformed sound and the held snapshot.

## 3. Formant Designer

A five-peak spectral envelope based on male vowel formant tables, morphed through A → E → I → O → U.

- **Amount** controls the depth of the formant bank (dips and peaks).
- **Vowel** continuously morphs between the five vowel shapes.
- **Shift** moves the formant bank in semitones (scaled for a bass-friendly range).
- **Q** controls formant bandwidth on a logarithmic frequency axis.
- Applied after harmonic reconstruction, so formants reshape the reconstructed harmonic anatomy.

## 4. Spectral Frequency Shifter

The previous ratio-based spectral shift has been replaced by a constant-Hz partial shift.

- **Partial Shift**: −2000…+2000 Hz
- Positive and negative bins are interpolated in the complex spectrum and mirrored back to a real signal.
- A frame-time phase rotation keeps successive STFT frames coherent.
- Unlike transposition, every partial moves by the same frequency, changing harmonic intervals and creating inharmonic colour-bass movement.

## 5. Harmonic Exciter

The colour stage now uses split-band nonlinear processing:

- One-pole low/high split with a tone-controlled crossover (~350 Hz to ~11 kHz).
- Low band: gentle saturation for weight and low-order harmonics.
- High band: higher drive plus a generated harmonic residual (the exciter).
- **Passive** wavefolding and a DC blocker follow the exciter.
- **Drive**, **Wavefold**, **Exciter**, **Tone** and **Colour Mix** are smoothed per sample.
- The plugin output is trimmed by **Output** and protected by a soft clipper at −0.9 dBFS.

---

## DSP architecture changes

| 0.1 prototype | 0.2 implementation |
| --- | --- |
| 2048 FFT, 25% overlap, incomplete OLA | 2048 FFT, 75% overlap, Hann analysis/synthesis, 2/3 WOLA normalisation |
| Spectral bins added to an uncleared spectrum | Fresh conjugate-symmetric spectrum built every frame |
| No latency reporting | 2047-sample latency reported; dry path delayed to match |
| Bin-shift spectral transpose | Fractional-bin constant-Hz partial shift with frame-coherent phase |
| Simple formant band-pass | Five-formant spectral envelope with vowel morph and Q |
| Saturation + wavefold | Split-band saturation + harmonic exciter + wavefold |
| Single held note | Note stack, velocity, pitch bend, all-notes-off |
| Whole-buffer live capture | Moving recent-history capture window |
| No tests | DSP suite + VST3 host validation |

### STFT details

- FFT: 2048 points (order 11)
- Hop: 512 samples (75% overlap)
- Window: periodic Hann
- Synthesis normalisation: 2/3 (sum of squared Hann at 4× overlap = 1.5)
- Latency: `fftSize − 1 = 2047` samples
- Freeze: phase advance per bin = `2π · k · hop / fftSize`
- Partial shift: `src = dest − (shiftHz / binHz)`, complex interpolation + frame-time rotation
- Display: 96 log-spaced bands, 20 Hz–20 kHz, atomic snapshots for the UI

---

## Parameter changes from 0.1

New parameters:

- `morph`
- `freqShift`
- `harmAmount`, `harmTilt`, `harmStretch`
- `formantAmount`, `vowel`, `formantShift`, `formantQ`
- `exciter`, `exciterTone`
- `outputGain`

Changed:

- `freeze` is now a boolean parameter.
- `spectralShift` (semitone ratio) was removed; `freqShift` (Hz) replaces it.
- `formant` moved from the colour stage to the spectral Formant Designer.
- Factory programs are now 4 instead of 1.

State from 0.1 is not parameter-compatible with 0.2. This is expected during pre-1.0 development.

JUCE's optional MIDI-CC-as-parameter emulation is disabled, so hosts see the 25 plugin parameters plus the host bypass/program parameters instead of 2000+ MIDI CC automation entries. MIDI note, velocity, pitch bend and all-notes-off are still handled normally.

---

## Validation

### DSP test suite

`SOUNDBASH_DSP_TESTS` — 19/19 checks:

- STFT identity, delay alignment and level
- STFT identity at 44.1, 88.2 and 96 kHz
- Freeze persistence
- Harmonic reconstruction
- Formant designer
- 440 Hz → 540 Hz partial shift
- Harmonic exciter high-band generation
- Granular sample playback

### Processor integration test

`SOUNDBASH_PROCESSOR_TEST` — 10/10 checks:

- Latency reporting
- WAV generation and sample loading through the real processor
- Loaded-sample UI metadata
- Full granular → spectral → colour sample playback after MIDI note-on
- Note-off stability
- State serialisation and restore

### VST3 host test

`SOUNDBASH_VST3_HOST_TEST` — all checks:

- VST3 type discovery and instantiation
- 27 parameters exposed (25 plugin controls + host bypass/program)
- 2047-sample latency
- 4 factory programs, first is INIT
- Finite `processBlock` output
- State save/restore
- Editor creation at 1200 × 770

### Build

- Visual Studio 2022 Build Tools, x64, Release
- VST3 bundle validation via `juce_vst3_helper -validate`
- VST3 and Standalone targets build cleanly

---

## Known issues

- Sample audio is not embedded in plugin state; reload the sample after reopening a project.
- No oversampling yet; extreme exciter/drive settings can alias.
- The Standalone window can be cropped at 150% Windows display scaling due to JUCE Standalone window sizing. Use the VST3 in a DAW or the editor preview app.
- Freeze engaged during silence holds silence until a full frame with signal is available.
- Fundamental detection is monophonic and shared across channels.
- Sample replacement can free the previous sample buffer on the audio thread; a retirement queue is planned.
- The granular engine is a single note stack, not a polyphonic voice allocator.

---

## Next milestone: 0.3

- Modulation matrix and macros
- LFOs / envelopes
- Tempo sync for grains and spectral movement
- Polyphonic grain voices
- Embedded sample state and preset browser
- 2×/4× oversampling for the colour stage
- Ableton Live / FL Studio validation and installer packaging
