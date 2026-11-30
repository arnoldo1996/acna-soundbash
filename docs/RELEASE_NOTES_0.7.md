# SOUNDBASH 0.7.0 — Metallic Interface

Release date: 18 November 2026
Developer: ACNA AUDIO
Format: VST3 / Standalone (Windows x64)
Default install: `C:\Program Files\Common Files\VST3\SOUNDBASH.vst3`

---

## Summary

0.7 is an interface release. The neon/glow styling has been replaced with a
brushed-metal hardware aesthetic, and the palette set now uses six metal
finishes. Audio, parameters, presets and the resizable editor behaviour from
0.6.1 are unchanged.

---

## 1. Metallic visual system

### Surfaces
- Procedural brushed-metal grain on the background, header and every panel.
- Machined panel bevels: light top edge, shadow below, corner screws and a
  status LED in each panel header.
- Recessed wells for displays, pads, lists and sliders.
- Lower corner radius and fewer pill shapes for a hardware-panel feel.

### Controls
- Rotary controls are now machined knobs: metal body, rim highlight/shadow,
  recessed face, fine machining rings, tick marks, engraved track and a slim
  accent value arc.
- Buttons use raised metal plates, engraved edges and a restrained accent outline
  or underline rather than neon fills.
- Combo boxes and matrix depth sliders are inset metal controls with bright
  metal thumbs.
- Technical typography: Segoe UI for labels, Consolas for values, frequencies and
  status text.

### Display
- Heat-map colours are palette-driven and toned down to a copper/brass ramp.
- Modulation rings keep the range arc, smoothed dot and palette-matched source
  colours, with reduced glow.

---

## 2. Metal palettes

| Palette | Character |
| --- | --- |
| GUNMETAL | Graphite steel with copper accents (default) |
| TITANIUM | Cool silver with ice-blue accents |
| COPPER | Warm copper and brass |
| OXIDE | Charcoal with rust and warm steel |
| VERDANT | Dark patinated green with brass |
| BLACKOUT | Near-black with silver and a single amber accent |

- Selectable from the header. The choice is stored in plugin state.
- Cached control colours are remapped by semantic slot, so repeated switching and
  state restoration stay consistent.
- Older sessions load with the same palette index mapped onto the new finishes.

---

## 3. Preserved behaviour

- Resizable editor: 960 × 615 to 1920 × 1230, locked 1280:820 aspect.
- A/B/C/D spectral vector morph, transient preservation and snapshot persistence.
- Selectable FFT 512 / 1024 / 2048 / 4096 and matching latency.
- Spectral gate, 2×/4× colour oversampling, 12 factory programs, FX rack,
  polyphonic granular voices, embedded sample state and preset browser.
- Modulation adjustment fixes from 0.6.1.

No parameters were added, removed or renamed.

---

## 4. Validation

- DSP tests: **62 / 62**
- Processor integration tests: **35 / 35**
- VST3 host validation: all pass (125 parameters, 2047-sample default latency,
  12 programs, editor creation and resizing)
- `juce_vst3_helper -validate`: passes on the installed 0.7.0 bundle

---

## 5. Packaging

```powershell
.\package.ps1
```

Outputs:

```
dist\SOUNDBASH_0.7.0_Windows_x64\
  VST3\SOUNDBASH.vst3
  SOUNDBASH.exe
  README.md
  docs\
dist\SOUNDBASH_0.7.0_Windows_x64.zip
```
