# SOUNDBASH 0.5.0 — Quality, Presets & Packaging

Release date: 9 November 2026
Developer: ACNA AUDIO
Format: VST3 / Standalone (Windows x64)
Default install: `C:\Program Files\Common Files\VST3\SOUNDBASH.vst3`

---

## Summary

SOUNDBASH 0.5 adds the spectral gate, selectable 2×/4× colour-stage oversampling, a 12-program factory preset bank, and a distribution packaging script. The 0.4 FX rack, polyphonic granular voices, embedded sample state, preset browser and modulation matrix remain.

The build installs automatically to the system VST3 folder and `package.ps1` produces a distributable ZIP.

---

## 1. Spectral gate

- New **Spectral Gate** parameter, 0–1.
- Applied per STFT frame after the formant designer and before spectral smear.
- Finds the frame peak, derives a threshold from `-60 dB + 40 × gate`, and applies a soft-knee attenuation:
  - bins well above the threshold pass
  - bins below the threshold fade toward a floor gain of 5%
- Removes low-level noise between partials while preserving the harmonic peaks.
- Full modulation destination (**Spectral Gate**, destination 36).
- Dedicated **GATE** knob in the SPECTRAL panel.
- DSP test verifies finite output and tone preservation.

---

## 2. 2× / 4× oversampling

- New **Oversampling** parameter: Off / 2× / 4×.
- Wraps the whole colour stage (dry and wet) in a JUCE polyphase IIR half-band oversampler.
- Uses maximum quality with integer latency.
- The colour stage is re-prepared at 1×, 2× or 4× the host rate; smoothing, crossover and DC-block coefficients follow the processing rate.
- The oversampling latency is added to the reported plugin latency:
  `latency = 2047 (STFT) + colour oversampling latency`.
- Changing the mode updates the reported latency for host delay compensation.
- UI control in the OUTPUT card on the FX page.
- DSP tests verify finite 2×/4× processing and latency reporting.

Note: the FX rack is not oversampled; it is primarily linear, and the nonlinear colour stage is the primary aliasing source.

---

## 3. Factory preset bank

The factory bank is expanded from 4 to **12 programs**:

| # | Name |
| --- | --- |
| 1 | INIT |
| 2 | SUB WEIGHT |
| 3 | FORMANT BASS |
| 4 | FROZEN TEXTURE |
| 5 | GROWL BASS |
| 6 | VOWEL MELT |
| 7 | SPECTRAL BLOOM |
| 8 | PRISM GROWL |
| 9 | NEON FORMANT |
| 10 | GHOST GRAIN |
| 11 | DUB RIFT |
| 12 | HARMONIC TEAR |

- Program changes now reset the full parameter set to defaults and then apply the program overrides.
- Overrides include FX, voice count, and modulation matrix assignments for selected programs.
- The header preset selector and BROWSER page both list all 12 programs.

---

## 4. Distribution packaging

New `package.ps1`:

```powershell
.\package.ps1
```

It builds (unless `-SkipBuild` is used), stages and ZIPs:

```
dist\SOUNDBASH_0.5.0_Windows_x64\
  VST3\SOUNDBASH.vst3
  SOUNDBASH.exe
  README.md
  docs\
dist\SOUNDBASH_0.5.0_Windows_x64.zip
```

The VST3 can be copied to `C:\Program Files\Common Files\VST3`.

`build.ps1` now tracks the project version and forces the VST3 wrapper to recompile whenever it changes, so the plugin binary and `moduleinfo.json` cannot drift from `CMakeLists.txt`.

---

## 5. Parameters

- **119 plugin parameters**
  - 26 sound parameters (spectral gate added)
  - 1 voice count
  - 1 oversampling mode
  - 16 FX parameters
  - 75 modulation parameters
- VST3 exposes **121 parameters**: 119 plugin + host bypass + program.
- Modulation destinations increased from 35 to **36**.
- MIDI-CC parameter emulation remains disabled.

Older state loads with the new parameters at their defaults; existing parameter IDs are unchanged.

---

## 6. Validation

### DSP tests — 37 / 37

Previous 31 checks plus:
- spectral gate finite output
- spectral gate preserves the tone
- 2× oversampling finite output
- 2× oversampling reports latency
- 4× oversampling finite output
- oversampling off reports zero latency

### Processor integration tests — 22 / 22

Unchanged from 0.4; sample state, polyphony, modulation assignment and restoration still pass.

### VST3 host validation — all pass

- 121 exposed parameters
- 2047-sample latency with oversampling off
- 12 factory programs
- finite processing, state save/restore
- 1280 × 820 editor

### VST3 module validation

`juce_vst3_helper -validate` passes on the installed 0.5.0 bundle.

---

## 7. Known issues

- Sample embedding is limited to ~12 seconds / 8 MB encoded.
- Polyphony uses a shared grain pool with voice-aware spawning.
- Modulation remains block-rate (~94 Hz).
- Oversampling applies to the colour stage; the FX rack is not oversampled.
- Switching oversampling mode re-prepares the colour stage and can produce a brief transient.
- The STFT latency is fixed at 2047 samples and rises with oversampling.
- Freeze during silence holds silence.
- Harmonic analysis uses the mid signal.
- Standalone window cropping at 150% display scaling.
- Preset/sample file I/O runs on the message thread.

---

## 8. Next: 1.0

- Ableton Live and FL Studio validation.
- Audio-rate modulation.
- Final visual pass and factory bank curation.
- Signed ACNA AUDIO installer and release documentation.
