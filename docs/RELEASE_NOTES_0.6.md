# SOUNDBASH 0.6.0 — Vector Spectral & Interface

Release date: 9 November 2026
Developer: ACNA AUDIO
Format: VST3 / Standalone (Windows x64)
Default install: `C:\Program Files\Common Files\VST3\SOUNDBASH.vst3`

---

## Summary

SOUNDBASH 0.6 turns the morph engine into a four-corner spectral vector, adds
selectable FFT sizes and a live input scope, and introduces six interface
palettes. Modulator animations and knob gestures were also reworked.

The 0.5 spectral gate, 2×/4× colour oversampling, 12 factory programs, FX rack,
polyphonic granular voices, embedded sample state and preset browser remain.

---

## 1. Spectral vector morph 2.0

The previous morph control blended between the live and frozen spectra. It is now
a vector engine across four captured spectral envelopes.

- Four slots: **A, B, C, D**.
- Click a slot card to capture the current transformed spectrum.
- Right-click a slot to clear it.
- Drag the puck in the X/Y pad to blend all four slots bilinearly.
- **MORPH** sets the overall depth; drag the M strip or use the mouse wheel.
- **Vector X** and **Vector Y** are modulation destinations, so an LFO or the XY
  source can orbit or scan the pad.
- **Transient Preserve** reduces morph depth on attacks, keeping the source
  punch when the vector is blending heavily.
- Snapshot morphing is phase-coherent: vector magnitudes are applied while phase
  stays locked to the live signal. When no slots are filled, morph falls back to
  the original freeze blend.

Snapshots are stored in plugin state (128 bands × 2 channels × 4 slots), so presets
and DAW sessions restore them.

Capture resolution is 128 log-spaced bands. Morph applies the snapshot envelope as
a gain over the live magnitude, which preserves live detail and suppresses the
phase cancellation that naive spectral interpolation can produce.

---

## 2. Selectable FFT size

- **512 / 1024 / 2048 / 4096** in the SPECTRAL panel.
- The STFT reconfigures at runtime and reports `FFT − 1` samples of latency:
  - 512 → 511
  - 1024 → 1023
  - 2048 → 2047 (default)
  - 4096 → 4095
- All buffers and FFT objects are allocated during `prepareToPlay` for the
  maximum size, so changing the size on the audio thread does not allocate.
- The spectrum display shows the active FFT size.
- Changing size resets the STFT, which can produce a brief discontinuity.

---

## 3. Live input scope

- When no sample is loaded, the SAMPLE panel shows the incoming audio as a moving
  oscilloscope instead of a text placeholder.
- **VIEW INPUT / VIEW SAMPLE** switches between the live input and the loaded
  sample waveform at any time.
- Input peak level is displayed.
- The scope is lock-free: eight block peaks are written to an atomic ring and
  read by the UI.

---

## 4. Interface palettes

Six palettes selectable from the header:

| Palette | Character |
| --- | --- |
| NEON | Original violet / cyan / magenta |
| EMBER | Warm orange, coral and gold |
| GLACIER | Ice blue and cool violet |
| BOTANIC | Deep green and mint |
| SUNSET | Purple, pink and orange |
| MONO | Graphite with an amber accent |

- Panel, accent, text, button, combo and list colours update live.
- Cached control colours are remapped by semantic slot, so repeated palette
  switches and state restores stay consistent.
- The selected palette is stored in plugin state.

---

## 5. Modulation and knob fixes

- Modulation rings now draw the full assigned range plus a smoothed live arc and
  dot, so movement is visible even when the source crosses zero.
- Ring motion is smoothed at display rate instead of stepping at block rate.
- The editor pumps modulation while the host is stopped or the Standalone is
  idle, so source visuals and rings keep animating.
- Knob drag sensitivity is finer (300 px full range).
- **Double-click** resets a knob to its parameter default.
- **Shift + right-drag** gives fine modulation-depth adjustment.
- Tooltips show the current value and the available gestures.

---

## 6. Parameters

- **123 plugin parameters**
  - 30 sound parameters (Vector X/Y, Transient and FFT added)
  - 1 voice count
  - 1 oversampling mode
  - 16 FX parameters
  - 75 modulation parameters
- VST3 exposes **125 parameters**: 123 plugin + host bypass + program.
- Modulation destinations increased from 36 to **38**.

Older state loads with the new parameters at their defaults; existing parameter
IDs are unchanged.

---

## 7. Validation

### DSP tests — 62 / 62

Includes the 37 previous checks plus:
- all four FFT sizes apply and report matching latency
- each FFT size reconstructs audio
- snapshot capture fills a slot and stores the expected frequency region
- snapshot serialisation, clear and restore
- vector morph produces finite audio

### Processor integration tests — 33 / 33

Includes palette and snapshot state, FFT size/latency switching, sample loading,
polyphony, modulation assignment and embedded-sample restoration.

### VST3 host validation — all pass

- 125 exposed parameters
- 2047-sample latency at the default FFT
- 12 factory programs
- finite processing and state save/restore
- 1280 × 820 editor

### VST3 module validation

`juce_vst3_helper -validate` passes on the installed 0.6.0 bundle.

---

## 8. Packaging

```powershell
.\package.ps1
```

Outputs:

```
dist\SOUNDBASH_0.6.0_Windows_x64\
  VST3\SOUNDBASH.vst3
  SOUNDBASH.exe
  README.md
  docs\
dist\SOUNDBASH_0.6.0_Windows_x64.zip
```

`build.ps1` tracks the project version and forces the VST3 wrapper to recompile
when it changes, so the binary and `moduleinfo.json` always match `CMakeLists.txt`.

---

## 9. Next: 1.0

- Ableton Live and FL Studio validation.
- Audio-rate modulation.
- Further snapshot workflows (interpolated capture, per-slot tilt).
- Final factory bank curation and signed ACNA AUDIO installer.
