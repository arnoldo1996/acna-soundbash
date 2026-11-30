# SOUNDBASH 0.6.1 — Resizable UI & Modulation Fixes

Release date: 18 November 2026
Developer: ACNA AUDIO
Format: VST3 / Standalone (Windows x64)
Default install: `C:\Program Files\Common Files\VST3\SOUNDBASH.vst3`

---

## Summary

0.6.1 makes the editor resizable and fixes modulation adjustment read-back.

The full 0.6 spectral vector, selectable FFT, palettes, live input scope,
spectral gate, colour oversampling, factory bank and FX rack are unchanged.

---

## 1. Resizable editor

- The VST3 editor and Standalone window are now resizable.
- Range: **960 × 615** minimum to **1920 × 1230** maximum.
- A fixed **1280:820** aspect ratio is enforced while dragging the corner.
- The entire interface — header, tabs, all five pages, dialogs, meters and the
  vector pad — is laid out on the original 1280 × 820 design canvas and scaled
  uniformly.
- Hosts that open a different size are letterboxed and centred rather than
  clipping the layout.
- Resizing uses vector transforms, so text and paths stay sharp at larger sizes.

Recommended sizes: 1280 × 820 (100%), 1600 × 1025 (125%), 1920 × 1230 (150%).

---

## 2. Modulation adjustment fixes

The root cause was that the UI read modulation source/depth from the audio-thread
cache, which only updates inside `processBlock`. When the transport was stopped,
or between a depth edit and the next block, the knob could show stale depth and
right-drag could start from the wrong value.

Fixes:

- `getModulationSource()` and `getModulationDepth()` now read the parameter state
  directly on the message thread, choosing the strongest slot for a destination.
- Right-drag depth editing starts from the true current depth, so the first drag
  frame no longer jumps to a different value.
- Depth edits are wrapped in `beginChangeGesture` / `endChangeGesture` for clean
  host automation recording and undo.
- The MATRIX depth sliders reset to 0% on double-click and document the gesture.
- Ring range, ring dot, tooltip percentage and assignment checkmarks now agree
  immediately after an edit, with or without audio running.

---

## 3. Validation

### DSP tests — 62 / 62

Unchanged from 0.6.0: STFT identity, all FFT sizes, gate, vector snapshots,
oversampling, FX, modulation and granular playback.

### Processor integration tests — 35 / 35

Adds:
- modulation source reads back immediately after assignment
- modulation depth reads back before the next audio block

### VST3 host validation — all pass

Includes the previous checks plus:
- editor resizes to 1600 × 1025
- editor resizes to 960 × 615

### VST3 module validation

`juce_vst3_helper -validate` passes on the installed 0.6.1 bundle.

---

## 4. Packaging

```powershell
.\package.ps1
```

Outputs:

```
dist\SOUNDBASH_0.6.1_Windows_x64\
  VST3\SOUNDBASH.vst3
  SOUNDBASH.exe
  README.md
  docs\
dist\SOUNDBASH_0.6.1_Windows_x64.zip
```
