# SOUNDBASH 0.8.1 — Spectrogram & Packaging Polish

Release date: 19 November 2026
Developer: ACNA AUDIO
Format: VST3 / Standalone (Windows x64)
Default install: `C:\Program Files\Common Files\VST3\SOUNDBASH.vst3`

---

## Summary

0.8.1 replaces the old spectral display with a proper scrolling spectrogram,
removes the stale installed binary, and trims redundant distribution output.
Audio processing, parameters and presets are unchanged from 0.8.0.

---

## 1. New spectrogram

- **128 frequency bands** (up from 96) for smoother detail.
- Scrolling heat map with a palette-matched ramp:
  near-black → deep accent → copper/steel → amber.
- **Frequency axis** 20 Hz–20 kHz with labels and log grid.
- **dB axis** from −80 dB to 0 dB with grid lines and labels.
- Smoothed live spectrum curve with a soft filled body.
- **Peak-hold trace** that decays slowly over the spectrogram.
- Strongest-band marker in the header of the plot.
- Output peak meter along the right edge.
- LIVE indicator and active FFT size in the panel header.
- Two-pixel scroll (about 10 seconds of visible history).
- Spatial and temporal smoothing removes blocky banding.

---

## 2. Folder cleanup

- Removed the stale `SOUNDBASH.vst3.old` from the installed VST3 bundle.
- Removed the old 0.5–0.7 distribution folders and ZIPs from `dist`.
- `package.ps1` now deletes the staging folder after creating the ZIP, so
  `dist` contains only the distributable archive.
- Use `package.ps1 -KeepStaging` if the expanded folder is needed.

---

## 3. Validation

- DSP tests: **71 / 71**
- Processor integration tests: **37 / 37**
- VST3 host validation: all pass (139 parameters, 2047-sample default latency,
  12 programs, editor create/resize)
- `juce_vst3_helper -validate`: passes on the installed 0.8.1 bundle

---

## 4. Packaging

```powershell
.\package.ps1
```

Outputs only:

```
dist\SOUNDBASH_0.8.1_Windows_x64.zip
```

The archive contains:

```
VST3\SOUNDBASH.vst3
SOUNDBASH.exe
README.md
docs\
```
