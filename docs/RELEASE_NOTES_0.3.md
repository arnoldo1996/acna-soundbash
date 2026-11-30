# SOUNDBASH 0.3.0 — Modulation & Performance

Release date: 8 November 2026
Developer: ACNA AUDIO
Format: VST3 / Standalone (Windows x64)
Default install: `C:\Program Files\Common Files\VST3\SOUNDBASH.vst3`

---

## Summary

SOUNDBASH 0.3 adds the modulation system and the new modular interface. The five spectral-colour features from 0.2 remain, now with a full modulation layer and a much deeper control surface.

The build now installs the VST3 to the system VST3 folder automatically, matching the requested default install point.

---

## 1. Modulation system

### Sources

| Source | Controls | Behaviour |
| --- | --- | --- |
| LFO 1 | rate, shape, depth, phase, sync, division | Bipolar, free or tempo-synced; sine, triangle, saw, square, S&H |
| LFO 2 | same | Independent second LFO |
| ENV 1 | attack, decay, sustain, release | Unipolar ADSR, triggered by MIDI note-on/off |
| ENV 2 | same | Independent second envelope |
| STEP 1 | rate, swing, random, gate, 16 values | Tempo-synced 1/4–1/32, drawable 16-step sequence, randomisation and gate |
| RANDOM | rate, smooth | Bipolar sample-and-hold with smoothing |
| XY X / XY Y | XY pad | Two user-controlled bipolar macros |

### Matrix

- **8 slots**
- Each slot: source, destination, bipolar depth (−100%…+100%)
- **24 destinations:** all continuous plugin parameters
- Multiple slots can target the same destination; offsets are summed and clamped
- Modulation is applied in normalised parameter space, so skewed ranges behave musically
- Evaluated once per audio block (~94 Hz at 48 kHz / 512 samples)

### Modulation feedback

- Per-destination offset atomics feed the UI
- Source values, LFO phase, step position and envelope level are exposed for animation
- The matrix meter shows the live offset for each slot

---

## 2. Interaction model

All of these are implemented:

### Tooltips
Every control has a tooltip. Knob tooltips include the current modulation source and depth, plus the gesture hints.

### Drag and drop
- Source chips on MAIN and the source cards on MOD are drag handles.
- Drag a chip onto any `ModKnob`.
- The knob highlights on drag-over and assigns the source on drop.
- If all eight slots are occupied, the plugin shows a clear message.

### Right-click
Right-click a knob for:
- Assign LFO 1 / LFO 2 / ENV 1 / ENV 2 / STEP 1 / RANDOM / XY X / XY Y
- Clear modulation
- Depth +50% / −50% / 0%
- A tick marks the currently assigned source

### Right-drag continuous depth
- Right-click and drag vertically on an assigned knob.
- 120 px of travel covers the full −100%…+100% depth range.
- The live percentage is drawn above the knob while dragging.
- This is the continuous modulation-depth gesture.

### Animated modulation ring
- Assigned knobs draw a ring in the source colour.
- The ring starts at the base value and ends at the current modulated value.
- A moving dot marks the live position.
- A small source-colour dot marks the knob as modulated even at zero instantaneous offset.
- The Spectral Morph control has the same animated ring.

### Matrix summary and MATRIX page
- MAIN shows a compact list of active assignments and an **OPEN MATRIX** button.
- The MATRIX page provides the full 8-row table with source, destination, depth and a live modulation meter.
- A source monitor shows all eight source values in real time.
- The page includes an in-app gesture guide.

---

## 3. Interface

- New 1280 × 820 layout with a custom dark neon theme.
- Header: ACNA mark, SOUNDBASH wordmark, preset selector, previous/next, sample-rate/BPM status, hybrid badge.
- Tabs: **MAIN**, **MOD**, **MATRIX**, **FX**.
- MAIN:
  - Sample panel with waveform, read position and load button.
  - Grain, Harmonic, Spectral, Colour, Formant and Output panels.
  - Waterfall spectrum with a live curve and output meter.
  - Large interactive Spectral Morph control.
  - Compact modulation source chips for drag and drop.
  - Modulation matrix summary.
- MOD:
  - LFO 1/2 cards with animated waveform, shape, sync, division, rate/depth/phase knobs and power.
  - ENV 1/2 cards with animated ADSR display and A/D/S/R knobs.
  - STEP 1 card with a drawable 16-step editor, rate, swing, random and gate.
  - RANDOM card with noise display, rate and smooth.
  - XY card with an interactive XY pad.
  - Matrix summary and OPEN MATRIX.
- MATRIX:
  - Full matrix table.
  - Source monitor.
  - Gesture guide.
- FX:
  - Real output trim and meter.
  - Styled placeholders for Delay, Chorus, Reverb and Stereo Width (0.4).

---

## 4. Install

`CMakeLists.txt` now sets `COPY_PLUGIN_AFTER_BUILD TRUE`. JUCE's Windows x64 VST3 copy target is the system common folder:

```
C:\Program Files\Common Files\VST3\SOUNDBASH.vst3
```

The build output confirms the install:

```
-- Installing: C:\Program Files\Common Files\VST3\SOUNDBASH.vst3
```

The build tree keeps its own copy at `build\SOUNDBASH_artefacts\Release\VST3\SOUNDBASH.vst3`. If the common folder is not writable, run the build from an elevated shell or copy the bundle manually.

---

## 5. Parameters

- **100 plugin parameters**
  - 25 sound parameters (unchanged IDs from 0.2)
  - 75 modulation parameters
- VST3 exposes **102 parameters**: the 100 plugin parameters + host bypass + program.
- JUCE's MIDI-CC-as-parameter emulation remains disabled, so hosts do not receive 2000+ extra automation entries.
- MIDI note, velocity, pitch bend and all-notes-off still work.

State from 0.2 loads with the new modulation parameters at their defaults; the existing 25 sound parameters retain their IDs.

---

## 6. Validation

### DSP tests — 26 / 26

The previous 19 spectral/granular/colour checks plus:
- LFO output and quarter-cycle phase
- matrix routing to Spectral Morph
- envelope sustain and release
- step clocking and step source output

### Processor integration tests — 17 / 17

The previous sample/playback/state checks plus:
- assigning LFO 1 to Morph
- the matrix reporting the assigned source
- the default 50% depth
- continuous depth updates
- clearing assignments

### VST3 host validation — all pass

- type discovery and instance creation
- 102 exposed parameters
- 2047-sample latency
- four factory programs
- finite process output
- state save/restore
- editor creation at 1280 × 820

### VST3 module validation

`juce_vst3_helper -validate` passes on the installed bundle.

---

## 7. Known issues

- Sample audio is not embedded in plugin state.
- The FX tab is a placeholder; its four modules arrive in 0.4.
- Modulation is block-rate (~94 Hz), not audio-rate.
- No oversampling yet for the nonlinear colour stage.
- Fixed STFT latency of 2047 samples.
- Freeze during silence holds silence.
- Harmonic analysis is monophonic-aware.
- The JUCE Standalone window can be cropped at 150% Windows display scaling; the VST3 editor is correct in DAWs.
- Sample replacement can free the previous buffer on the audio thread; a retirement queue is planned.
- Granular playback is a single note stack, not a polyphonic voice allocator.

---

## 8. Next: 0.4

- Delay, Chorus, Reverb and Stereo Width DSP + FX page controls.
- Embedded sample state, preset browser and versioned state migration.
- Polyphonic grain voices.
- Audio-rate modulation and per-sample smoothing where needed.
- 2×/4× oversampling.
- Ableton Live / FL Studio validation and installer packaging.
