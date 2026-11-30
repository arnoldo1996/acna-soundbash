# SOUNDBASH 0.8.0 — Modular FX & Chain Editing

Release date: 18 November 2026
Developer: ACNA AUDIO
Format: VST3 / Standalone (Windows x64)
Default install: `C:\Program Files\Common Files\VST3\SOUNDBASH.vst3`

---

## Summary

0.8 makes the FX rack modular: inserts are reorderable by dragging chain
tiles, and three new effects join the rack. Modulation assignments become
directly editable from a badge on each modulated knob.

The metallic interface, vector spectral engine, selectable FFT, resizable
editor and preset system from 0.7/0.6 are unchanged.

---

## 1. Reorderable FX chain

Default order:

```
DELAY → CHORUS → REVERB → PHASER → CRUSHER → FILTER → STEREO → OUTPUT
```

- The FX page opens with an **FX CHAIN** strip showing six numbered module tiles.
- Drag a tile left or right to reorder the insert chain.
- The card headers show each module's current chain position.
- Processing follows the new order on the next audio block.
- Order is stored in plugin state and restored with presets/sessions.
- Stereo width/pan and Output remain a fixed master stage after the inserts.
- Order changes are lock-free (packed atomic read by the audio thread).

---

## 2. New effects

### Phaser
- 4-stage allpass phaser with LFO modulation.
- Rate 0.01–8 Hz, depth, feedback and wet mix.
- Feedback is bounded to keep the allpass chain stable.

### Crusher
- Bit-depth reduction (1–16 bits) and sample-rate reduction (1–64×).
- Wet mix.
- Shared sample-and-hold counter keeps both channels aligned.

### Filter
- State-variable TPT filter: low-pass, band-pass, high-pass.
- Cutoff 20 Hz–20 kHz with a smoothed cutoff, resonance 0.1–8, wet mix.
- Mode selector in the Filter card.

All new continuous parameters are modulation destinations (11 new destinations,
**48 total**).

---

## 3. Modulation editing fixes

- Dragging a source chip onto a knob now shows an **ASSIGN** drop state.
- Every modulated knob draws a clickable source badge in its top-right corner.
- Clicking the badge (or right-clicking the knob) opens the source/depth menu:
  change source, set ±50% or 0%, or clear.
- Right-drag continues to set depth continuously; Shift gives fine depth.
- Source/depth read-back is immediate, independent of the audio thread.
- Modulation gestures are labelled in the knob tooltip.

---

## 4. Parameters

- **137 plugin parameters** (was 123)
  - 14 new FX parameters: Phaser 5, Crusher 4, Filter 5
  - New modulation destinations: 11, total **48**
- VST3 exposes **139 parameters**: 137 plugin + host bypass + program.
- No parameter IDs were renamed or removed.
- FX chain order is stored as state metadata, not a host-automatable parameter.
- Older saved sessions load with the default FX order and new effects bypassed.

---

## 5. UI

- FX page redesigned into eight metal cards:
  - Row 1: Delay, Chorus, Reverb, Phaser
  - Row 2: Crusher, Filter, Stereo, Output
- New chain strip with draggable tiles and live enabled LEDs.
- Module cards show chain position numbers, ON buttons, knobs, mode selectors and
  the existing metal styling.
- Source chips remain on the FX page for drag/drop assignment.

---

## 6. Validation

### DSP tests — 71 / 71

Adds:
- chain order round-trip
- reordered chain output finite and audible
- phaser finite/audible
- crusher finite/audible
- low-pass attenuation at high frequency

### Processor integration tests — 37 / 37

Adds:
- custom FX chain order stored
- FX chain order restored from state

### VST3 host validation — all pass

- **139 exposed parameters** (137 plugin + bypass/program)
- 2047-sample default latency, 12 programs
- finite processing, state save/restore, editor create/resize

### VST3 module validation

`juce_vst3_helper -validate` passes on the installed 0.8.0 bundle.

---

## 7. Packaging

```powershell
.\package.ps1
```

Outputs:

```
dist\SOUNDBASH_0.8.0_Windows_x64\
  VST3\SOUNDBASH.vst3
  SOUNDBASH.exe
  README.md
  docs\
dist\SOUNDBASH_0.8.0_Windows_x64.zip
```
