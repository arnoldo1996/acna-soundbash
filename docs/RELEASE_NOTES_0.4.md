# SOUNDBASH 0.4.0 — Effects, Polyphony & Sample State

Release date: 9 November 2026
Developer: ACNA AUDIO
Format: VST3 / Standalone (Windows x64)
Default install: `C:\Program Files\Common Files\VST3\SOUNDBASH.vst3`

---

## Summary

SOUNDBASH 0.4 completes the FX tab, adds polyphonic granular voices, embeds the loaded sample in plugin state, and adds a factory/user preset browser. The modulation matrix now routes to the FX parameters as well as the sound engine.

The build still installs automatically to the system VST3 folder.

---

## 1. FX rack

The FX rack runs **post-colour and pre-output** in this order:

```
DELAY → CHORUS → REVERB → STEREO WIDTH/PAN → OUTPUT
```

### Delay
- Free time: 1–2000 ms, or host-tempo-synced 1/1–1/32.
- Fractional delay reading with smoothed time changes.
- Feedback up to 95%.
- Wet mix.
- On/off and sync controls.
- 100 ms echo validated by the DSP suite.

### Chorus
- Rate, depth, wet mix.
- Uses JUCE's dsp::Chorus with a 7 ms centre delay.
- Processed on a copy so the wet mix is smoothed independently of the dry path.

### Reverb
- Room size, damping, wet mix.
- Processed on a copy with a smoothed wet mix.

### Stereo
- Mid/side width (0–200%) and balance.
- Width 0 collapses a side-only signal to silence; validated by the DSP suite.

### FX page
- Dedicated **FX** tab with Delay, Chorus, Reverb, Stereo and Output cards.
- Live signal-flow diagram.
- Stereo field visualisation.
- Source chips at the bottom for drag-and-drop modulation.
- FX knobs are `ModKnob`s with animated rings, right-click assignment and right-drag depth.
- All continuous FX parameters are matrix destinations.

---

## 2. Polyphonic granular voices

- **1–16 voices**, default 8.
- Voice-aware grain spawning: each grain is assigned to an active voice, taking that voice's note and velocity.
- Overlapping notes each contribute grains; the shared grain pool stays at 96 grains.
- Re-triggering a held note updates its velocity and age.
- Voice stealing uses the oldest active voice when all voices are busy.
- `allNotesOff` clears all voices.
- The header shows the active voice count; the **VOICES** control is in the GRAIN panel.
- The processor integration test sends two simultaneous notes and validates playback.

---

## 3. Embedded sample state

- `loadSample` now keeps the sample buffer and metadata on the processor.
- `getStateInformation` encodes the sample to 16-bit FLAC and stores it as base64 in the state XML.
- Embedding budget: **12 seconds** and **8 MB** encoded.
- Samples longer than the budget are relinked by stored path; if the file is missing, the sample is cleared.
- `setStateInformation` decodes the FLAC, restores the sample, and publishes the waveform/metadata to the UI.
- The processor integration test saves state, deletes the source WAV, restores into a new processor, and verifies sample playback. This proves the sample is embedded rather than relinked.
- A sample clear path (pending sample clear) stops any previously active sample when a state without a sample is loaded.

---

## 4. Preset browser

- New **BROWSER** tab.
- Factory presets and user presets in one list.
- User preset folder:
  `%APPDATA%\ACNA AUDIO\SOUNDBASH\Presets`
- Preset format: `.sbpreset` XML containing the full state base64.
- Actions: LOAD, SAVE AS, DELETE, REFRESH.
- Double-click a row to load.
- Factory rows are read-only; user rows can be deleted.
- Each user preset includes the embedded sample when it fits the state budget.
- The sample panel on the BROWSER page supports loading a new sample.

---

## 5. Modulation updates

- Matrix destinations increased from 24 to **35**:
  - new destinations: Delay Time, Delay Feedback, Delay Mix, Chorus Rate, Chorus Depth, Chorus Mix, Reverb Size, Reverb Damping, Reverb Mix, Stereo Width, Stereo Pan.
- The FX page uses modulation-aware knobs, so every FX destination supports:
  - animated modulation rings
  - right-click assignment
  - right-drag continuous depth
  - drag-and-drop from the FX source chips
- Existing sound destinations keep their indices and behaviour.

---

## 6. Interface

- Tab bar: **MAIN / MOD / MATRIX / FX / BROWSER**.
- MAIN now includes the **VOICES** control in the GRAIN panel.
- Header status: CPU load, voice count, sample rate and BPM.
- FX page: four effect cards, output, signal-flow diagram and source chips.
- BROWSER page: sample panel, factory/user preset list and preset actions.

---

## 7. Install

`COPY_PLUGIN_AFTER_BUILD` remains enabled. The Windows x64 VST3 copy target is:

```
C:\Program Files\Common Files\VST3\SOUNDBASH.vst3
```

The build output confirms the install. The build tree also keeps a copy under `build/SOUNDBASH_artefacts/Release/VST3/`.

Module version is **0.4.0** and `juce_vst3_helper -validate` passes.

---

## 8. Parameters

- **117 plugin parameters**
  - 25 sound parameters
  - 1 voice count
  - 16 FX parameters
  - 75 modulation parameters
- VST3 exposes **119 parameters**: 117 plugin + host bypass + program.
- MIDI-CC-as-parameter emulation remains disabled.

State from 0.3 loads with the new FX parameters and voice count at their defaults; the existing parameter IDs are unchanged.

---

## 9. Validation

### DSP tests — 31 / 31

Previous 26 checks plus:
- delay output finite
- 100 ms echo present
- width 0 collapses a side-only signal
- chorus/reverb finite
- chorus/reverb produces audio

### Processor integration tests — 22 / 22

Previous 17 checks plus:
- default polyphony is 8 voices
- state embeds sample audio
- state restores the sample without the source file
- restored sample playback is finite and audible

### VST3 host validation — all pass

- type discovery and instantiation
- 119 exposed parameters
- 2047-sample latency
- four factory programs
- finite processing
- state save/restore
- 1280 × 820 editor

### VST3 module validation

`juce_vst3_helper -validate` passes on the installed 0.4.0 bundle.

---

## 10. Known issues

- Sample embedding is limited to ~12 seconds / 8 MB encoded; longer samples relink by path.
- Polyphony uses a shared grain pool with voice-aware spawning, not a dedicated grain allocator per voice.
- Modulation is block-rate (~94 Hz).
- No oversampling for the colour or FX stages yet.
- Fixed 2047-sample STFT latency.
- Freeze during silence holds silence.
- Harmonic analysis uses the mid signal.
- Standalone window cropping at 150% Windows display scaling.
- Preset and sample-file I/O runs on the message thread.

---

## 11. Next: 0.5

- 2×/4× oversampling for colour and FX.
- Audio-rate modulation.
- Spectral phase-locking refinements.
- CPU profiling and Ableton Live / FL Studio validation.
- Installer packaging and factory preset bank.
