#include "PluginEditor.h"

#include "AcnaBrand.h"
#include "UI/SoundbashTheme.h"

#include <atomic>
#include <cmath>

namespace
{
    using namespace soundbash;

    struct KnobSpec
    {
        const char* id;
        const char* name;
        const char* suffix;
        const char* tooltip;
    };

    const KnobSpec knobSpecs[24] =
    {
        { params::grainSize,     "GRAIN SIZE",  " ms",     "Grain length. Drag vertically. Right-click or drop a source to modulate." },
        { params::density,       "DENSITY",     " /s",     "Grain spawn rate." },
        { params::position,      "POSITION",    "",        "Source read position." },
        { params::pitch,         "PITCH",       " st",     "Grain transposition." },
        { params::spray,         "SPRAY",       "",        "Randomises grain start positions." },
        { params::reverse,       "REVERSE",     "",        "Reverse-grain probability." },
        { params::grainMix,      "GRAIN MIX",   "",        "Dry / granular blend." },
        { params::smear,         "SMEAR",       "",        "Spectral blur across frequency and time." },
        { params::morph,         "MORPH",       "",        "Blend into the frozen spectrum." },
        { params::freqShift,     "PARTIAL SHIFT"," Hz",    "Move every partial by a constant frequency." },
        { params::spectralMix,   "SPECTRAL MIX", "",        "Dry / STFT blend." },
        { params::harmAmount,    "RECONSTRUCT", "",        "Rebuild and reshape the harmonic series." },
        { params::harmTilt,      "TILT",        " dB/oct", "Tilt energy across harmonics." },
        { params::harmStretch,   "STRETCH",     "",        "Compress or stretch harmonic ratios." },
        { params::formantAmount, "AMOUNT",      "",        "Spectral formant depth." },
        { params::vowel,         "VOWEL",       "",        "A/E/I/O/U formant morph." },
        { params::formantShift,  "SHIFT",       " st",     "Formant bank transposition." },
        { params::formantQ,      "Q",           "",        "Formant resonance." },
        { params::drive,         "DRIVE",       "",        "Split-band saturation drive." },
        { params::fold,          "WAVEFOLD",    "",        "Wavefolding amount." },
        { params::exciter,       "EXCITER",     "",        "High-band harmonic residual." },
        { params::exciterTone,   "TONE",        "",        "Exciter crossover and high-band drive." },
        { params::colourMix,     "COLOUR MIX",  "",        "Dry / colour blend." },
        { params::outputGain,    "OUTPUT",      " dB",     "Final output trim." }
    };

    juce::Colour accentForIndex (int index)
    {
        if (index <= 6) return theme::violet;
        if (index <= 10) return theme::cyan;
        if (index <= 13) return theme::amber;
        if (index <= 17) return theme::pink;
        if (index <= 22) return theme::lime;
        return theme::orange;
    }

    void stylePowerButton (juce::TextButton& button, juce::Colour colour)
    {
        button.setClickingTogglesState (true);
        button.setButtonText ("ON");
        button.setColour (juce::TextButton::buttonColourId, theme::panelBottom);
        button.setColour (juce::TextButton::buttonOnColourId, colour.withAlpha (0.24f));
        button.setColour (juce::TextButton::textColourOffId, theme::muted);
        button.setColour (juce::TextButton::textColourOnId, colour.brighter (0.3f));
        button.setTooltip ("Enable or disable this modulation source.");
    }

    void styleCombo (juce::ComboBox& combo)
    {
        combo.setJustificationType (juce::Justification::centredLeft);
        combo.setColour (juce::ComboBox::backgroundColourId, theme::panelBottom);
        combo.setColour (juce::ComboBox::outlineColourId, theme::panelEdge);
        combo.setColour (juce::ComboBox::textColourId, theme::text);
        combo.setColour (juce::ComboBox::arrowColourId, theme::muted);
    }

    float rawValue (SOUNDBASHAudioProcessor& processor, const char* id)
    {
        if (auto* value = processor.parameters.getRawParameterValue (id))
            return value->load (std::memory_order_relaxed);

        return 0.0f;
    }
}

//==============================================================================
MainPage::MainPage (SOUNDBASHAudioProcessor& processorToUse,
                    std::function<void(int)> switchTab)
    : processor (processorToUse),
      onSwitchTab (std::move (switchTab)),
      spectrum (processorToUse),
      sampleWaveform (processorToUse),
      morph (processorToUse),
      outputMeter (processorToUse),
      matrixSummary (processorToUse, [this]
      {
          if (onSwitchTab != nullptr)
              onSwitchTab (2);
      })
{
    addAndMakeVisible (spectrum);
    addAndMakeVisible (sampleWaveform);
    addAndMakeVisible (morph);
    addAndMakeVisible (outputMeter);
    addAndMakeVisible (matrixSummary);

    for (int i = 0; i < 24; ++i)
    {
        if (i == 8)
            continue;

        createKnob (i, knobSpecs[i].id, knobSpecs[i].name,
                   knobSpecs[i].suffix, knobSpecs[i].tooltip,
                   accentForIndex (i));
    }

    const int chipSources[5] = { 0, 2, 4, 5, 6 };

    for (int i = 0; i < 5; ++i)
    {
        chips[(size_t) i] = std::make_unique<ModSourceChip> (
            processor, chipSources[i], true, [this]
            {
                if (onSwitchTab != nullptr)
                    onSwitchTab (1);
            });
        addAndMakeVisible (*chips[(size_t) i]);
    }

    voices = std::make_unique<LabeledKnob> (processor, params::voices, "VOICES", "",
                                             "Polyphonic granular voices (1-16).",
                                             theme::purple);
    voices->getSlider().textFromValueFunction = [] (double value)
    {
        return juce::String (juce::roundToInt (value));
    };
    voices->getSlider().setNumDecimalPlacesToDisplay (0);
    addAndMakeVisible (*voices);

    gateKnob = std::make_unique<KnobCell> (
        processor,
        soundbash::ModulationEngine::spectralGate,
        "GATE", "",
        "Spectral gate. Attenuates low-level bins around the peaks.",
        theme::cyan,
        params::spectralGate);
    addAndMakeVisible (*gateKnob);

    loadButton.setTooltip ("Load a WAV, AIFF, FLAC, OGG or MP3 sample into the granular engine.");
    loadButton.onClick = [this]
    {
        if (onLoadSample != nullptr)
            onLoadSample();
    };
    addAndMakeVisible (loadButton);

    sourceViewButton.setTooltip ("Switch the sample panel between the loaded sample and the live input scope.");
    sourceViewButton.onClick = [this]
    {
        const bool showInput = ! sampleWaveform.isShowingInput();
        sampleWaveform.setShowInput (showInput);
        sourceViewButton.setButtonText (showInput ? "VIEW SAMPLE" : "VIEW INPUT");
    };
    addAndMakeVisible (sourceViewButton);

    fftSize.addItemList ({ "512", "1024", "2048", "4096" }, 1);
    styleCombo (fftSize);
    fftSize.setTooltip ("STFT size. Smaller is tighter and faster; larger resolves more detail and adds latency.");
    addAndMakeVisible (fftSize);
    fftAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        processor.parameters, params::fftSize, fftSize);

    freezeButton.setClickingTogglesState (true);
    freezeButton.setTooltip ("Hold the current spectrum. Morph blends into it.");
    freezeButton.setColour (juce::TextButton::buttonColourId, theme::panelBottom);
    freezeButton.setColour (juce::TextButton::buttonOnColourId, theme::cyan.withAlpha (0.28f));
    freezeButton.setColour (juce::TextButton::textColourOffId, theme::muted);
    freezeButton.setColour (juce::TextButton::textColourOnId, theme::cyan.brighter (0.4f));
    addAndMakeVisible (freezeButton);

    freezeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.parameters, params::freeze, freezeButton);
}

void MainPage::createKnob (int destination, const juce::String& parameterID,
                           const juce::String& name, const juce::String& suffix,
                           const juce::String& tooltip, juce::Colour accent)
{
    auto knob = std::make_unique<KnobCell> (processor, destination, name, suffix,
                                            tooltip, accent, parameterID);
    addAndMakeVisible (*knob);
    knobs[(size_t) destination] = std::move (knob);
}

void MainPage::paint (juce::Graphics& g)
{
    theme::drawPanel (g, { 12.0f, 8.0f, 268.0f, 142.0f }, theme::purple, "SAMPLE", "S");
    theme::drawPanel (g, { 12.0f, 158.0f, 268.0f, 222.0f }, theme::violet, "GRAIN", "01");
    theme::drawPanel (g, { 12.0f, 388.0f, 268.0f, 152.0f }, theme::amber, "HARMONIC", "03");
    theme::drawPanel (g, { 292.0f, 374.0f, 660.0f, 166.0f }, theme::cyan, "SPECTRAL", "02");
    theme::drawPanel (g, { 964.0f, 8.0f, 304.0f, 190.0f }, theme::lime, "COLOUR", "04");
    theme::drawPanel (g, { 964.0f, 206.0f, 304.0f, 176.0f }, theme::cyan, "FORMANT", "05");
    theme::drawPanel (g, { 964.0f, 390.0f, 304.0f, 150.0f }, theme::orange, "OUTPUT", "06");

    g.setFont (theme::font (9.0f, true));
    g.setColour (theme::muted);
    g.drawText ("MODULATION", 12, 534, 220, 12, juce::Justification::left);
    g.setColour (theme::panelEdge);
    g.drawLine (110.0f, 540.0f, 1268.0f, 540.0f, 1.0f);

    g.setFont (theme::font (8.0f, true));
    g.setColour (theme::muted.withAlpha (0.8f));
    g.drawText ("OUT", 1130, 414, 130, 12, juce::Justification::left);

    g.setFont (theme::font (8.0f, true));
    g.setColour (theme::muted);
    g.drawText ("FFT", 668, 390, 28, 14, juce::Justification::centredRight);
}

void MainPage::resized()
{
    sampleWaveform.setBounds (20, 34, 252, 72);
    loadButton.setBounds (20, 114, 120, 24);
    sourceViewButton.setBounds (148, 114, 120, 24);
    fftSize.setBounds (700, 384, 112, 26);

    for (int i = 0; i < 7; ++i)
    {
        const int col = i % 3;
        const int row = i / 3;
        knobs[(size_t) i]->setBounds (20 + col * 84, 186 + row * 62, 84, 62);
    }

    voices->setBounds (104, 310, 84, 62);

    for (int i = 0; i < 3; ++i)
        knobs[(size_t) (11 + i)]->setBounds (20 + i * 84, 416, 84, 112);

    spectrum.setBounds (292, 8, 660, 238);
    morph.setBounds (292, 254, 660, 112);

    freezeButton.setBounds (830, 384, 110, 26);
    const int spectralIndices[3] = { 7, 9, 10 };
    for (int i = 0; i < 3; ++i)
        knobs[(size_t) spectralIndices[i]]->setBounds (304 + i * 159, 416, 159, 118);

    gateKnob->setBounds (781, 416, 159, 118);

    for (int i = 0; i < 3; ++i)
        knobs[(size_t) (18 + i)]->setBounds (972 + i * 96, 36, 96, 77);

    knobs[21]->setBounds (972, 113, 144, 77);
    knobs[22]->setBounds (1116, 113, 144, 77);

    for (int i = 0; i < 4; ++i)
        knobs[(size_t) (14 + i)]->setBounds (972 + (i % 2) * 144, 234 + (i / 2) * 70, 144, 70);

    knobs[23]->setBounds (978, 416, 140, 116);
    outputMeter.setBounds (1130, 430, 130, 16);

    chips[0]->setBounds (12, 548, 220, 170);
    chips[1]->setBounds (240, 548, 220, 170);
    chips[2]->setBounds (468, 548, 250, 170);
    chips[3]->setBounds (726, 548, 150, 170);
    chips[4]->setBounds (884, 548, 150, 170);
    matrixSummary.setBounds (1042, 548, 226, 170);
}

void MainPage::tick()
{
    for (auto& knob : knobs)
        if (knob != nullptr)
            knob->getKnob().repaint();

    for (auto& chip : chips)
        if (chip != nullptr)
            chip->repaint();

    if (gateKnob != nullptr)
        gateKnob->getKnob().repaint();

    matrixSummary.repaint();
}

//==============================================================================
ModPage::ModPage (SOUNDBASHAudioProcessor& processorToUse, std::function<void()> openMatrix)
    : processor (processorToUse),
      matrixSummary (processorToUse, std::move (openMatrix))
{
    createLfoCard (0, 12, theme::sourceColour (0));
    createLfoCard (1, 320, theme::sourceColour (1));
    createEnvCard (2, 628, theme::sourceColour (2));
    createEnvCard (3, 936, theme::sourceColour (3));
    createStepCard (12);
    createRandomCard (624);
    createXyCard (932);

    addAndMakeVisible (matrixSummary);
}

void ModPage::createLfoCard (int index, int cardX, juce::Colour colour)
{
    juce::ignoreUnused (cardX);
    const int knobBase = index * 3;
    const char* rateIds[2] = { params::lfo1Rate, params::lfo2Rate };
    const char* depthIds[2] = { params::lfo1Depth, params::lfo2Depth };
    const char* phaseIds[2] = { params::lfo1Phase, params::lfo2Phase };
    const char* shapeIds[2] = { params::lfo1Shape, params::lfo2Shape };
    const char* divisionIds[2] = { params::lfo1Division, params::lfo2Division };
    const char* syncIds[2] = { params::lfo1Sync, params::lfo2Sync };
    const char* enableIds[2] = { params::enableLfo1, params::enableLfo2 };

    chips[(size_t) index] = std::make_unique<ModSourceChip> (processor, index, false);
    addAndMakeVisible (*chips[(size_t) index]);

    auto addKnob = [&] (int slot, const char* id, const char* name, const char* suffix,
                        const char* tooltip)
    {
        knobs[(size_t) slot] = std::make_unique<LabeledKnob> (processor, id, name, suffix,
                                                              tooltip, colour);
        addAndMakeVisible (*knobs[(size_t) slot]);
    };

    addKnob (knobBase, rateIds[index], "RATE", " Hz", "Free-running LFO rate.");
    addKnob (knobBase + 1, depthIds[index], "DEPTH", "", "LFO output depth.");
    addKnob (knobBase + 2, phaseIds[index], "PHASE", "", "LFO phase offset.");

    const int comboBase = index * 2;
    combos[(size_t) comboBase] = std::make_unique<juce::ComboBox>();
    combos[(size_t) comboBase]->addItemList ({ "Sine", "Triangle", "Saw", "Square", "S&H" }, 1);
    styleCombo (*combos[(size_t) comboBase]);
    combos[(size_t) comboBase]->setTooltip ("LFO waveform.");
    addAndMakeVisible (*combos[(size_t) comboBase]);
    comboAttachments[(size_t) comboBase] = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        processor.parameters, shapeIds[index], *combos[(size_t) comboBase]);

    combos[(size_t) comboBase + 1] = std::make_unique<juce::ComboBox>();
    combos[(size_t) comboBase + 1]->addItemList ({ "1/1", "1/2", "1/4", "1/8", "1/16", "1/32" }, 1);
    styleCombo (*combos[(size_t) comboBase + 1]);
    combos[(size_t) comboBase + 1]->setTooltip ("Tempo-sync division (when SYNC is on).");
    addAndMakeVisible (*combos[(size_t) comboBase + 1]);
    comboAttachments[(size_t) comboBase + 1] = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        processor.parameters, divisionIds[index], *combos[(size_t) comboBase + 1]);

    buttons[(size_t) index] = std::make_unique<juce::TextButton> ("SYNC");
    buttons[(size_t) index]->setClickingTogglesState (true);
    buttons[(size_t) index]->setTooltip ("Sync this LFO to the host tempo.");
    buttons[(size_t) index]->setColour (juce::TextButton::buttonOnColourId, colour.withAlpha (0.25f));
    buttons[(size_t) index]->setColour (juce::TextButton::textColourOnId, colour.brighter (0.3f));
    addAndMakeVisible (*buttons[(size_t) index]);
    buttonAttachments[(size_t) index] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.parameters, syncIds[index], *buttons[(size_t) index]);

    const int powerIndex = 2 + index;
    buttons[(size_t) powerIndex] = std::make_unique<juce::TextButton>();
    stylePowerButton (*buttons[(size_t) powerIndex], colour);
    addAndMakeVisible (*buttons[(size_t) powerIndex]);
    buttonAttachments[(size_t) powerIndex] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.parameters, enableIds[index], *buttons[(size_t) powerIndex]);
}

void ModPage::createEnvCard (int index, int cardX, juce::Colour colour)
{
    juce::ignoreUnused (cardX);
    const int knobBase = 6 + (index - 2) * 4;
    const char* attackIds[2] = { params::env1Attack, params::env2Attack };
    const char* decayIds[2] = { params::env1Decay, params::env2Decay };
    const char* sustainIds[2] = { params::env1Sustain, params::env2Sustain };
    const char* releaseIds[2] = { params::env1Release, params::env2Release };
    const char* enableIds[2] = { params::enableEnv1, params::enableEnv2 };

    chips[(size_t) index] = std::make_unique<ModSourceChip> (processor, index, false);
    addAndMakeVisible (*chips[(size_t) index]);

    const int envIndex = index - 2;
    knobs[(size_t) knobBase] = std::make_unique<LabeledKnob> (processor, attackIds[envIndex],
                                                              "ATTACK", " ms", "Envelope attack.", colour);
    knobs[(size_t) knobBase + 1] = std::make_unique<LabeledKnob> (processor, decayIds[envIndex],
                                                                  "DECAY", " ms", "Envelope decay.", colour);
    knobs[(size_t) knobBase + 2] = std::make_unique<LabeledKnob> (processor, sustainIds[envIndex],
                                                                  "SUSTAIN", "", "Envelope sustain.", colour);
    knobs[(size_t) knobBase + 3] = std::make_unique<LabeledKnob> (processor, releaseIds[envIndex],
                                                                  "RELEASE", " ms", "Envelope release.", colour);

    for (int i = 0; i < 4; ++i)
        addAndMakeVisible (*knobs[(size_t) knobBase + i]);

    buttons[(size_t) (4 + envIndex)] = std::make_unique<juce::TextButton>();
    stylePowerButton (*buttons[(size_t) (4 + envIndex)], colour);
    addAndMakeVisible (*buttons[(size_t) (4 + envIndex)]);
    buttonAttachments[(size_t) (4 + envIndex)] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.parameters, enableIds[envIndex], *buttons[(size_t) (4 + envIndex)]);
}

void ModPage::createStepCard (int cardX)
{
    juce::ignoreUnused (cardX);
    chips[4] = std::make_unique<ModSourceChip> (processor, 4, false);
    addAndMakeVisible (*chips[4]);

    stepEditor = std::make_unique<StepEditor> (processor);
    addAndMakeVisible (*stepEditor);

    knobs[14] = std::make_unique<LabeledKnob> (processor, params::stepSwing, "SWING", "", "Step swing.", theme::pink);
    knobs[15] = std::make_unique<LabeledKnob> (processor, params::stepRandom, "RANDOM", "", "Probability of a random step.", theme::pink);
    knobs[16] = std::make_unique<LabeledKnob> (processor, params::stepGate, "GATE", "", "Step gate length.", theme::pink);

    for (int i = 14; i <= 16; ++i)
        addAndMakeVisible (*knobs[(size_t) i]);

    combos[4] = std::make_unique<juce::ComboBox>();
    combos[4]->addItemList ({ "1/4", "1/8", "1/16", "1/32" }, 1);
    styleCombo (*combos[4]);
    combos[4]->setTooltip ("Step rate, synced to the host tempo.");
    addAndMakeVisible (*combos[4]);
    comboAttachments[4] = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        processor.parameters, params::stepRate, *combos[4]);

    buttons[6] = std::make_unique<juce::TextButton>();
    stylePowerButton (*buttons[6], theme::pink);
    addAndMakeVisible (*buttons[6]);
    buttonAttachments[6] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.parameters, params::enableStep, *buttons[6]);
}

void ModPage::createRandomCard (int cardX)
{
    juce::ignoreUnused (cardX);
    chips[5] = std::make_unique<ModSourceChip> (processor, 5, false);
    addAndMakeVisible (*chips[5]);

    knobs[17] = std::make_unique<LabeledKnob> (processor, params::randomRate, "RATE", " Hz", "Random sample-and-hold rate.", theme::lime);
    knobs[18] = std::make_unique<LabeledKnob> (processor, params::randomSmooth, "SMOOTH", "", "Smooths the random source.", theme::lime);
    addAndMakeVisible (*knobs[17]);
    addAndMakeVisible (*knobs[18]);

    buttons[7] = std::make_unique<juce::TextButton>();
    stylePowerButton (*buttons[7], theme::lime);
    addAndMakeVisible (*buttons[7]);
    buttonAttachments[7] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.parameters, params::enableRandom, *buttons[7]);
}

void ModPage::createXyCard (int cardX)
{
    juce::ignoreUnused (cardX);
    chips[6] = std::make_unique<ModSourceChip> (processor, 6, false);
    addAndMakeVisible (*chips[6]);

    xyPad = std::make_unique<XYPad> (processor);
    addAndMakeVisible (*xyPad);

    buttons[8] = std::make_unique<juce::TextButton>();
    stylePowerButton (*buttons[8], theme::cyan);
    addAndMakeVisible (*buttons[8]);
    buttonAttachments[8] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.parameters, params::enableXY, *buttons[8]);
}

void ModPage::paint (juce::Graphics& g)
{
    theme::drawPanel (g, { 12.0f, 8.0f, 296.0f, 250.0f }, theme::sourceColour (0), "", "");
    theme::drawPanel (g, { 320.0f, 8.0f, 296.0f, 250.0f }, theme::sourceColour (1), "", "");
    theme::drawPanel (g, { 628.0f, 8.0f, 296.0f, 250.0f }, theme::sourceColour (2), "", "");
    theme::drawPanel (g, { 936.0f, 8.0f, 296.0f, 250.0f }, theme::sourceColour (3), "", "");
    theme::drawPanel (g, { 12.0f, 266.0f, 600.0f, 282.0f }, theme::sourceColour (4), "", "");
    theme::drawPanel (g, { 624.0f, 266.0f, 296.0f, 282.0f }, theme::sourceColour (5), "", "");
    theme::drawPanel (g, { 932.0f, 266.0f, 300.0f, 282.0f }, theme::sourceColour (6), "", "");

    g.setFont (theme::font (8.0f, true));
    g.setColour (theme::muted);

    for (int i = 0; i < 2; ++i)
    {
        const int x = i == 0 ? 12 : 320;
        g.drawText ("SHAPE", x + 10, 192, 80, 10, juce::Justification::left);
        g.drawText ("DIV", x + 202, 192, 80, 10, juce::Justification::left);
    }

    g.drawText ("RATE", 28, 394, 80, 10, juce::Justification::left);
    g.drawText ("DRAG TO SET X / Y", 948, 498, 240, 12, juce::Justification::left);
}

void ModPage::resized()
{
    for (int i = 0; i < 2; ++i)
    {
        const int x = i == 0 ? 12 : 320;
        chips[(size_t) i]->setBounds (x + 8, 16, 296 - 88, 100);
        buttons[(size_t) (2 + i)]->setBounds (x + 296 - 72, 20, 60, 20);

        const int knobBase = i * 3;
        for (int k = 0; k < 3; ++k)
            knobs[(size_t) (knobBase + k)]->setBounds (x + 10 + k * 92, 124, 92, 70);

        combos[(size_t) (i * 2)]->setBounds (x + 10, 204, 130, 24);
        buttons[(size_t) i]->setBounds (x + 148, 204, 48, 24);
        combos[(size_t) (i * 2 + 1)]->setBounds (x + 202, 204, 84, 24);
    }

    for (int i = 0; i < 2; ++i)
    {
        const int x = i == 0 ? 628 : 936;
        chips[(size_t) (2 + i)]->setBounds (x + 8, 16, 296 - 88, 100);
        buttons[(size_t) (4 + i)]->setBounds (x + 296 - 72, 20, 60, 20);

        const int knobBase = 6 + i * 4;
        for (int k = 0; k < 4; ++k)
            knobs[(size_t) (knobBase + k)]->setBounds (x + 10 + k * 69, 124, 69, 100);
    }

    chips[4]->setBounds (20, 274, 600 - 88, 28);
    buttons[6]->setBounds (12 + 600 - 72, 278, 60, 20);
    stepEditor->setBounds (28, 310, 568, 90);
    combos[4]->setBounds (28, 408, 120, 24);

    for (int i = 14; i <= 16; ++i)
        knobs[(size_t) i]->setBounds (162 + (i - 14) * 86, 402, 80, 80);

    chips[5]->setBounds (632, 274, 296 - 88, 100);
    buttons[7]->setBounds (624 + 296 - 72, 278, 60, 20);
    knobs[17]->setBounds (660, 382, 80, 90);
    knobs[18]->setBounds (756, 382, 80, 90);

    chips[6]->setBounds (940, 274, 300 - 88, 28);
    buttons[8]->setBounds (932 + 300 - 72, 278, 60, 20);
    xyPad->setBounds (948, 310, 268, 180);

    matrixSummary.setBounds (12, 556, 1256, 162);
}

void ModPage::tick()
{
    for (auto& chip : chips)
        if (chip != nullptr)
            chip->repaint();

    if (stepEditor != nullptr)
        stepEditor->repaint();

    if (xyPad != nullptr)
        xyPad->repaint();

    matrixSummary.repaint();
}

//==============================================================================
MatrixPage::MatrixPage (SOUNDBASHAudioProcessor& processorToUse)
    : processor (processorToUse),
      matrix (processorToUse)
{
    addAndMakeVisible (matrix);
    startTimerHz (30);
}

void MatrixPage::resized()
{
    matrix.setBounds (24, 40, 1232, 300);
}

void MatrixPage::timerCallback()
{
    repaint();
}

void MatrixPage::paint (juce::Graphics& g)
{
    theme::drawPanel (g, { 12.0f, 8.0f, 1256.0f, 340.0f }, theme::purple, "MODULATION MATRIX", "M");
    theme::drawPanel (g, { 12.0f, 356.0f, 1256.0f, 140.0f }, theme::cyan, "SOURCE MONITOR", "S");
    theme::drawPanel (g, { 12.0f, 504.0f, 1256.0f, 214.0f }, theme::amber, "HOW TO MODULATE", "?");

    for (int i = 0; i < soundbash::ModulationEngine::numSources; ++i)
    {
        const int x = 28 + i * 154;
        const auto colour = theme::sourceColour (i);
        const float value = (processor.getModSourceValue (i) + 1.0f) * 0.5f;

        g.setFont (theme::font (9.0f, true));
        g.setColour (colour);
        g.drawText (soundbash::ModulationEngine::getSourceName (i),
                    x, 384, 140, 12, juce::Justification::left);

        g.setColour (theme::panelEdge.withAlpha (0.7f));
        g.fillRoundedRectangle ((float) x, 404.0f, 140.0f, 6.0f, 3.0f);
        g.setColour (colour.withAlpha (0.9f));
        g.fillRoundedRectangle ((float) x, 404.0f,
                                140.0f * juce::jlimit (0.0f, 1.0f, value), 6.0f, 3.0f);

        g.setFont (theme::font (7.5f));
        g.setColour (theme::muted);
        g.drawText (juce::String (juce::roundToInt (processor.getModSourceValue (i) * 100.0f)) + "%",
                    x, 414, 140, 10, juce::Justification::left);
    }

    g.setFont (theme::font (10.0f, true));
    g.setColour (theme::text);
    g.drawText ("1   DRAG a source chip from MAIN or MOD onto any knob.",
                30, 536, 1200, 18, juce::Justification::left);
    g.setColour (theme::muted);
    g.drawText ("2   RIGHT-CLICK a knob to assign a source, clear it or set a fixed depth.",
                30, 560, 1200, 18, juce::Justification::left);
    g.drawText ("3   RIGHT-DRAG a knob up or down for continuous modulation depth.",
                30, 584, 1200, 18, juce::Justification::left);
    g.drawText ("4   The coloured ring around a knob is the live modulated value.",
                30, 608, 1200, 18, juce::Justification::left);
    g.drawText ("5   Use the matrix above for precise source, destination and depth.",
                30, 632, 1200, 18, juce::Justification::left);
    g.setColour (theme::purple);
    g.drawText ("TIP   The same parameter can be driven by multiple matrix slots.",
                30, 664, 1200, 18, juce::Justification::left);
}

//==============================================================================
FxPage::FxPage (SOUNDBASHAudioProcessor& processorToUse)
    : processor (processorToUse),
      chainEditor (processorToUse),
      meter (processorToUse)
{
    using Mod = soundbash::ModulationEngine;

    auto addKnob = [this] (int index, int destination, const char* parameterID,
                           const char* name, const char* suffix, const char* tooltip,
                           juce::Colour accent)
    {
        knobs[(size_t) index] = std::make_unique<KnobCell> (
            processor, destination, name, suffix, tooltip, accent, parameterID);
        addAndMakeVisible (*knobs[(size_t) index]);
    };

    addKnob (0, Mod::delayTime, params::delayTime, "TIME", " ms",
             "Delay time. Sync to host tempo or set freely.", theme::purple);
    addKnob (1, Mod::delayFeedback, params::delayFeedback, "FEEDBACK", "",
             "Delay feedback.", theme::purple);
    addKnob (2, Mod::delayMix, params::delayMix, "MIX", "",
             "Delay wet mix.", theme::purple);

    addKnob (3, Mod::chorusRate, params::chorusRate, "RATE", " Hz",
             "Chorus modulation rate.", theme::cyan);
    addKnob (4, Mod::chorusDepth, params::chorusDepth, "DEPTH", "",
             "Chorus modulation depth.", theme::cyan);
    addKnob (5, Mod::chorusMix, params::chorusMix, "MIX", "",
             "Chorus wet mix.", theme::cyan);

    addKnob (6, Mod::reverbSize, params::reverbSize, "SIZE", "",
             "Reverb room size.", theme::magenta);
    addKnob (7, Mod::reverbDamping, params::reverbDamping, "DAMPING", "",
             "Reverb damping.", theme::magenta);
    addKnob (8, Mod::reverbMix, params::reverbMix, "MIX", "",
             "Reverb wet mix.", theme::magenta);

    addKnob (9, Mod::phaserRate, params::phaserRate, "RATE", " Hz",
             "Phaser sweep rate.", theme::amber);
    addKnob (10, Mod::phaserDepth, params::phaserDepth, "DEPTH", "",
             "Phaser sweep depth.", theme::amber);
    addKnob (11, Mod::phaserFeedback, params::phaserFeedback, "FEEDBACK", "",
             "Phaser allpass feedback.", theme::amber);
    addKnob (12, Mod::phaserMix, params::phaserMix, "MIX", "",
             "Phaser wet mix.", theme::amber);

    addKnob (13, Mod::crusherBits, params::crusherBits, "BITS", " bit",
             "Bit depth reduction.", theme::orange);
    addKnob (14, Mod::crusherDownsample, params::crusherDownsample, "RATE", " x",
             "Sample-rate reduction.", theme::orange);
    addKnob (15, Mod::crusherMix, params::crusherMix, "MIX", "",
             "Crusher wet mix.", theme::orange);

    addKnob (16, Mod::filterCutoff, params::filterCutoff, "CUTOFF", " Hz",
             "Filter cutoff frequency.", theme::lime);
    addKnob (17, Mod::filterResonance, params::filterResonance, "RES", "",
             "Filter resonance.", theme::lime);
    addKnob (18, Mod::filterMix, params::filterMix, "MIX", "",
             "Filter wet mix.", theme::lime);

    addKnob (19, Mod::stereoWidth, params::stereoWidth, "WIDTH", "",
             "Stereo mid/side width.", theme::lime);
    addKnob (20, Mod::stereoPan, params::stereoPan, "PAN", "",
             "Stereo balance.", theme::lime);
    addKnob (21, Mod::outputGain, params::outputGain, "OUTPUT", " dB",
             "Final output trim.", theme::orange);

    auto setupPower = [this] (juce::TextButton& button, const char* parameterID,
                              juce::Colour colour, int attachmentIndex)
    {
        stylePowerButton (button, colour);
        addAndMakeVisible (button);
        buttonAttachments[(size_t) attachmentIndex] =
            std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
                processor.parameters, parameterID, button);
    };

    setupPower (delayOn, params::delayOn, theme::purple, 0);
    setupPower (chorusOn, params::chorusOn, theme::cyan, 1);
    setupPower (reverbOn, params::reverbOn, theme::magenta, 2);
    setupPower (phaserOn, params::phaserOn, theme::amber, 4);
    setupPower (crusherOn, params::crusherOn, theme::orange, 5);
    setupPower (filterOn, params::filterOn, theme::lime, 6);

    delaySync.setButtonText ("SYNC");
    delaySync.setClickingTogglesState (true);
    delaySync.setTooltip ("Sync the delay time to the host tempo.");
    delaySync.setColour (juce::TextButton::buttonOnColourId, theme::purple.withAlpha (0.25f));
    delaySync.setColour (juce::TextButton::textColourOnId, theme::purple.brighter (0.3f));
    addAndMakeVisible (delaySync);
    buttonAttachments[3] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
        processor.parameters, params::delaySync, delaySync);

    delayDivision.addItemList ({ "1/1", "1/2", "1/4", "1/8", "1/16", "1/32" }, 1);
    styleCombo (delayDivision);
    delayDivision.setTooltip ("Delay division when SYNC is on.");
    addAndMakeVisible (delayDivision);
    divisionAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        processor.parameters, params::delayDivision, delayDivision);

    filterMode.addItemList ({ "Low Pass", "Band Pass", "High Pass" }, 1);
    styleCombo (filterMode);
    filterMode.setTooltip ("Filter response: low-pass, band-pass or high-pass.");
    addAndMakeVisible (filterMode);
    filterModeAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        processor.parameters, params::filterMode, filterMode);

    oversampling.addItemList ({ "Off", "2x", "4x" }, 1);
    styleCombo (oversampling);
    oversampling.setTooltip ("Colour-stage oversampling. 2x/4x reduces aliasing and adds latency.");
    addAndMakeVisible (oversampling);
    oversamplingAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        processor.parameters, params::oversampling, oversampling);

    addAndMakeVisible (chainEditor);

    const int chipSources[5] = { 0, 2, 4, 5, 6 };

    for (int i = 0; i < 5; ++i)
    {
        chips[(size_t) i] = std::make_unique<ModSourceChip> (processor, chipSources[i], true);
        addAndMakeVisible (*chips[(size_t) i]);
    }

    addAndMakeVisible (meter);
}

void FxPage::resized()
{
    chainEditor.setBounds (24, 36, 1232, 56);

    const int cardW = 302;
    const int cardH = 250;
    const int cardX[4] = { 12, 328, 644, 960 };
    const int rowY[2] = { 104, 372 };

    auto setPower = [cardW] (juce::TextButton& button, int x, int y)
    {
        button.setBounds (x + cardW - 70, y + 8, 58, 20);
    };

    setPower (delayOn, cardX[0], rowY[0]);
    setPower (chorusOn, cardX[1], rowY[0]);
    setPower (reverbOn, cardX[2], rowY[0]);
    setPower (phaserOn, cardX[3], rowY[0]);
    setPower (crusherOn, cardX[0], rowY[1]);
    setPower (filterOn, cardX[1], rowY[1]);

    auto setThreeKnobs = [this] (int firstIndex, int x, int y)
    {
        for (int i = 0; i < 3; ++i)
            knobs[(size_t) (firstIndex + i)]->setBounds (x + 8 + i * 97, y + 38, 92, 100);
    };

    setThreeKnobs (0, cardX[0], rowY[0]);
    delaySync.setBounds (cardX[0] + 12, rowY[0] + 152, 62, 22);
    delayDivision.setBounds (cardX[0] + 84, rowY[0] + 152, 120, 22);

    setThreeKnobs (3, cardX[1], rowY[0]);
    setThreeKnobs (6, cardX[2], rowY[0]);

    for (int i = 0; i < 4; ++i)
    {
        const int col = i % 2;
        const int row = i / 2;
        knobs[(size_t) (9 + i)]->setBounds (cardX[3] + 8 + col * 150,
                                            rowY[0] + 36 + row * 76, 142, 74);
    }

    setThreeKnobs (13, cardX[0], rowY[1]);
    setThreeKnobs (16, cardX[1], rowY[1]);
    filterMode.setBounds (cardX[1] + 12, rowY[1] + 152, 140, 22);

    knobs[19]->setBounds (cardX[2] + 10, rowY[1] + 44, 138, 92);
    knobs[20]->setBounds (cardX[2] + 154, rowY[1] + 44, 138, 92);

    knobs[21]->setBounds (cardX[3] + 12, rowY[1] + 44, 140, 140);
    meter.setBounds (cardX[3] + 162, rowY[1] + 82, 118, 16);
    oversampling.setBounds (cardX[3] + 162, rowY[1] + 126, 118, 22);

    const int chipWidth = 140;
    const int chipGap = 10;
    const int chipsTotal = 5 * chipWidth + 4 * chipGap;
    const int chipsStart = (1280 - chipsTotal) / 2;

    for (int i = 0; i < 5; ++i)
        chips[(size_t) i]->setBounds (chipsStart + i * (chipWidth + chipGap), 640,
                                      chipWidth, 78);
}

void FxPage::tick()
{
    for (auto& knob : knobs)
        if (knob != nullptr)
            knob->getKnob().repaint();

    for (auto& chip : chips)
        if (chip != nullptr)
            chip->repaint();
}

void FxPage::paint (juce::Graphics& g)
{
    const int cardW = 302;
    const int cardH = 250;
    const int cardX[4] = { 12, 328, 644, 960 };
    const int rowY[2] = { 104, 372 };
    const auto chainOrder = processor.getFxOrder();

    auto chainPosition = [&chainOrder] (int module)
    {
        for (int i = 0; i < (int) chainOrder.size(); ++i)
            if (chainOrder[(size_t) i] == module)
                return juce::String (i + 1);

        return juce::String ("-");
    };

    theme::drawPanel (g, { 12.0f, 8.0f, 1256.0f, 90.0f }, theme::purple,
                      "FX CHAIN", "CH");

    g.setFont (theme::monoFont (7.0f, true));
    g.setColour (theme::muted);
    g.drawText ("DRAG TILES TO REORDER INSERTS  /  STEREO + OUTPUT FIXED",
                760, 16, 492, 12, juce::Justification::centredRight);

    theme::drawPanel (g, { (float) cardX[0], (float) rowY[0], (float) cardW, (float) cardH },
                      theme::purple, "DELAY", chainPosition (0));
    theme::drawPanel (g, { (float) cardX[1], (float) rowY[0], (float) cardW, (float) cardH },
                      theme::cyan, "CHORUS", chainPosition (1));
    theme::drawPanel (g, { (float) cardX[2], (float) rowY[0], (float) cardW, (float) cardH },
                      theme::magenta, "REVERB", chainPosition (2));
    theme::drawPanel (g, { (float) cardX[3], (float) rowY[0], (float) cardW, (float) cardH },
                      theme::amber, "PHASER", chainPosition (3));

    theme::drawPanel (g, { (float) cardX[0], (float) rowY[1], (float) cardW, (float) cardH },
                      theme::orange, "CRUSHER", chainPosition (4));
    theme::drawPanel (g, { (float) cardX[1], (float) rowY[1], (float) cardW, (float) cardH },
                      theme::lime, "FILTER", chainPosition (5));
    theme::drawPanel (g, { (float) cardX[2], (float) rowY[1], (float) cardW, (float) cardH },
                      theme::lime, "STEREO", "S");
    theme::drawPanel (g, { (float) cardX[3], (float) rowY[1], (float) cardW, (float) cardH },
                      theme::orange, "OUTPUT", "O");

    g.setFont (theme::font (7.5f));
    g.setColour (theme::muted);

    g.drawFittedText ("HOST-SYNCED STEREO DELAY", cardX[0] + 14, rowY[0] + 190,
                      cardW - 28, 12, juce::Justification::centredLeft, 1);
    g.drawFittedText ("MODULATED DUPLICATION", cardX[1] + 14, rowY[0] + 190,
                      cardW - 28, 12, juce::Justification::centredLeft, 1);
    g.drawFittedText ("SPACE / DAMPING", cardX[2] + 14, rowY[0] + 190,
                      cardW - 28, 12, juce::Justification::centredLeft, 1);
    g.drawFittedText ("4-STAGE ALLPASS / LFO", cardX[3] + 14, rowY[0] + 204,
                      cardW - 28, 12, juce::Justification::centredLeft, 1);

    g.drawFittedText ("BIT / RATE REDUCTION", cardX[0] + 14, rowY[1] + 190,
                      cardW - 28, 12, juce::Justification::centredLeft, 1);
    g.drawFittedText ("STATE-VARIABLE FILTER", cardX[1] + 14, rowY[1] + 190,
                      cardW - 28, 12, juce::Justification::centredLeft, 1);

    // Stereo field visual.
    {
        auto field = juce::Rectangle<float> ((float) cardX[2] + 14.0f,
                                            (float) rowY[1] + 146.0f,
                                            (float) cardW - 28.0f, 66.0f);
        theme::drawWell (g, field, 5.0f);

        const float width = rawValue (processor, params::stereoWidth);
        const float pan = rawValue (processor, params::stereoPan);
        const float centre = field.getCentreX() + pan * field.getWidth() * 0.16f;
        const float spread = juce::jlimit (0.0f, 0.44f, width * 0.22f) * field.getWidth();
        const float dotY = field.getCentreY();

        g.setColour (theme::text.withAlpha (0.06f));
        g.drawVerticalLine ((int) field.getCentreX(), field.getY(), field.getBottom());

        g.setColour (theme::lime.withAlpha (0.7f));
        g.drawLine (centre - spread, dotY, centre + spread, dotY, 1.5f);
        g.fillEllipse (centre - spread - 3.0f, dotY - 3.0f, 6.0f, 6.0f);
        g.fillEllipse (centre + spread - 3.0f, dotY - 3.0f, 6.0f, 6.0f);

        g.setFont (theme::monoFont (7.0f, true));
        g.setColour (theme::muted);
        g.drawText ("L", (int) field.getX() + 3, (int) field.getBottom() - 11,
                    12, 10, juce::Justification::left);
        g.drawText ("R", (int) field.getRight() - 15, (int) field.getBottom() - 11,
                    12, 10, juce::Justification::right);
    }

    g.setFont (theme::font (7.5f));
    g.setColour (theme::muted);
    g.drawFittedText ("OUTPUT TRIM", cardX[3] + 16, rowY[1] + 190,
                      cardW - 32, 12, juce::Justification::centredLeft, 1);
    g.drawFittedText ("SAFETY SOFT CLIP / LEVEL", cardX[3] + 160, rowY[1] + 102,
                      136, 10, juce::Justification::centredLeft, 1);
    g.setFont (theme::font (7.5f, true));
    g.drawText ("OVERSAMPLING", cardX[3] + 162, rowY[1] + 114, 118, 10,
                juce::Justification::left);

    g.setFont (theme::monoFont (7.0f, true));
    g.setColour (theme::muted);
    g.drawText ("MOD SOURCES  /  DRAG ONTO ANY FX KNOB", 24, 624, 1230, 14,
                juce::Justification::centredLeft);
}

//==============================================================================
SOUNDBASHAudioProcessorEditor::SOUNDBASHAudioProcessorEditor (SOUNDBASHAudioProcessor& processorToUse)
    : AudioProcessorEditor (&processorToUse),
      processor (processorToUse),
      mainPage (processorToUse, [this] (int page) { showPage (page); }),
      modPage (processorToUse, [this] { showPage (2); }),
      matrixPage (processorToUse),
      fxPage (processorToUse),
      browserPage (processorToUse),
      tooltipWindow (this, 700)
{
    setLookAndFeel (&lookAndFeel);
    setOpaque (true);
    setResizable (true, true);
    setResizeLimits (960, 615, 1920, 1230);

    if (auto* constrainer = getConstrainer())
        constrainer->setFixedAspectRatio ((double) designWidth / (double) designHeight);

    addAndMakeVisible (mainPage);
    addChildComponent (modPage);
    addChildComponent (matrixPage);
    addChildComponent (fxPage);
    addChildComponent (browserPage);

    mainPage.onLoadSample = [this] { loadSampleFile(); };
    browserPage.onLoadSample = [this] { loadSampleFile(); };

    const char* tabNames[5] = { "MAIN", "MOD", "MATRIX", "FX", "BROWSER" };
    const char* tabTips[5] =
    {
        "Main sound, sample, spectral, colour and output controls.",
        "Edit LFOs, envelopes, step sequencer, random and XY modulation sources.",
        "Route modulation sources to sound parameters with the 8-slot matrix.",
        "Delay, chorus, reverb, stereo width and output.",
        "Factory and user presets, sample browser and preset save/load."
    };

    for (int i = 0; i < 5; ++i)
    {
        auto& button = tabButtons[(size_t) i];
        button.setButtonText (tabNames[i]);
        button.setTooltip (tabTips[i]);
        button.setClickingTogglesState (true);
        button.setRadioGroupId (300);
        button.setColour (juce::TextButton::buttonOnColourId, theme::purple.withAlpha (0.30f));
        button.setColour (juce::TextButton::textColourOnId, theme::text);
        button.onClick = [this, i] { showPage (i); };
        addAndMakeVisible (button);
    }

    presetBox.setColour (juce::ComboBox::backgroundColourId, theme::panelTop);
    presetBox.setColour (juce::ComboBox::outlineColourId, theme::panelEdge);
    presetBox.setColour (juce::ComboBox::textColourId, theme::text);
    presetBox.setColour (juce::ComboBox::arrowColourId, theme::purple);
    presetBox.setTooltip ("Factory preset.");
    presetBox.onChange = [this]
    {
        const int index = presetBox.getSelectedItemIndex();

        if (index >= 0)
        {
            processor.setCurrentProgram (index);
            lastProgram = index;
        }
    };
    addAndMakeVisible (presetBox);

    previousProgram.setTooltip ("Previous preset.");
    previousProgram.onClick = [this]
    {
        const int next = (processor.getCurrentProgram() + processor.getNumPrograms() - 1)
                         % processor.getNumPrograms();
        processor.setCurrentProgram (next);
    };
    addAndMakeVisible (previousProgram);

    nextProgram.setTooltip ("Next preset.");
    nextProgram.onClick = [this]
    {
        const int next = (processor.getCurrentProgram() + 1) % processor.getNumPrograms();
        processor.setCurrentProgram (next);
    };
    addAndMakeVisible (nextProgram);

    statusLabel.setJustificationType (juce::Justification::centredRight);
    statusLabel.setFont (theme::monoFont (8.0f, true));
    statusLabel.setColour (juce::Label::textColourId, theme::muted);
    addAndMakeVisible (statusLabel);

    for (int i = 0; i < theme::numPalettes; ++i)
        paletteBox.addItem (theme::palettes[(size_t) i].name, i + 1);

    paletteBox.setSelectedItemIndex (juce::jlimit (0, theme::numPalettes - 1, processor.getPaletteIndex()),
                                     juce::dontSendNotification);
    styleCombo (paletteBox);
    paletteBox.setTooltip ("Interface colour palette.");
    paletteBox.onChange = [this]
    {
        const int index = juce::jlimit (0, theme::numPalettes - 1,
                                        paletteBox.getSelectedItemIndex());
        processor.setPaletteIndex (index);
        applyPalette (index);
    };
    addAndMakeVisible (paletteBox);

    applyBrandPalette();

    updatePrograms();
    showPage (0);
    setSize (1280, 820);
    startTimerHz (30);
}

SOUNDBASHAudioProcessorEditor::~SOUNDBASHAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void SOUNDBASHAudioProcessorEditor::updatePrograms()
{
    presetBox.clear (juce::dontSendNotification);

    for (int i = 0; i < processor.getNumPrograms(); ++i)
        presetBox.addItem (processor.getProgramName (i), i + 1);

    presetBox.setSelectedItemIndex (processor.getCurrentProgram(), juce::dontSendNotification);
    lastProgram = processor.getCurrentProgram();
}

void SOUNDBASHAudioProcessorEditor::showPage (int index)
{
    currentPage = juce::jlimit (0, 4, index);

    mainPage.setVisible (currentPage == 0);
    modPage.setVisible (currentPage == 1);
    matrixPage.setVisible (currentPage == 2);
    fxPage.setVisible (currentPage == 3);
    browserPage.setVisible (currentPage == 4);

    for (int i = 0; i < 5; ++i)
        tabButtons[(size_t) i].setToggleState (i == currentPage, juce::dontSendNotification);

    repaint();
}

void SOUNDBASHAudioProcessorEditor::resized()
{
    const auto pageBounds = juce::Rectangle<int> (0, 94, 1280, 726);
    mainPage.setBounds (pageBounds);
    modPage.setBounds (pageBounds);
    matrixPage.setBounds (pageBounds);
    fxPage.setBounds (pageBounds);
    browserPage.setBounds (pageBounds);

    for (int i = 0; i < 5; ++i)
        tabButtons[(size_t) i].setBounds (349 + i * 118, 67, 110, 24);

    previousProgram.setBounds (468, 18, 26, 26);
    presetBox.setBounds (500, 18, 240, 26);
    nextProgram.setBounds (744, 18, 26, 26);
    paletteBox.setBounds (780, 18, 112, 26);
    statusLabel.setBounds (900, 20, 360, 18);

    updateDesignScale();
}

void SOUNDBASHAudioProcessorEditor::applyDesignTransform (juce::Component& component)
{
    component.setTransform (juce::AffineTransform::scale (uiScale)
                                .translated (uiOffsetX, uiOffsetY));
}

void SOUNDBASHAudioProcessorEditor::updateDesignScale()
{
    const double availableWidth = juce::jmax (1, getWidth());
    const double availableHeight = juce::jmax (1, getHeight());
    const double scale = juce::jmin (availableWidth / (double) designWidth,
                                     availableHeight / (double) designHeight);

    uiScale = juce::jmax (0.1f, (float) scale);
    uiOffsetX = (float) ((availableWidth - (double) designWidth * scale) * 0.5);
    uiOffsetY = (float) ((availableHeight - (double) designHeight * scale) * 0.5);

    applyDesignTransform (mainPage);
    applyDesignTransform (modPage);
    applyDesignTransform (matrixPage);
    applyDesignTransform (fxPage);
    applyDesignTransform (browserPage);

    for (auto& button : tabButtons)
        applyDesignTransform (button);

    applyDesignTransform (presetBox);
    applyDesignTransform (paletteBox);
    applyDesignTransform (previousProgram);
    applyDesignTransform (nextProgram);
    applyDesignTransform (statusLabel);
}

void SOUNDBASHAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (theme::backgroundBottom);
    g.addTransform (juce::AffineTransform::scale (uiScale)
                        .translated (uiOffsetX, uiOffsetY));

    juce::ColourGradient background (theme::backgroundTop, 0.0f, 0.0f,
                                     theme::backgroundBottom, 0.0f, (float) designHeight, false);
    g.setGradientFill (background);
    g.fillRect (0, 0, designWidth, designHeight);

    {
        juce::Graphics::ScopedSaveState save (g);
        g.setTiledImageFill (theme::brushedImage(), 0, 0, 0.65f);
        g.fillRect (0, 0, designWidth, designHeight);
    }

    // Soft corner vignette.
    g.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack,
                                             (float) designWidth * 0.5f,
                                             (float) designHeight * 0.45f,
                                             juce::Colours::black.withAlpha (0.40f),
                                             (float) designWidth * 0.02f,
                                             (float) designHeight * 0.02f, true));
    g.fillRect (0, 0, designWidth, designHeight);

    // Header plate.
    theme::fillBrushed (g, { 0.0f, 0.0f, (float) designWidth, 62.0f },
                        theme::panelTop.darker (0.10f),
                        theme::panelBottom.darker (0.05f), 0.0f);
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.drawHorizontalLine (1, 0.0f, (float) designWidth);
    g.setColour (juce::Colours::black.withAlpha (0.65f));
    g.drawHorizontalLine (61, 0.0f, (float) designWidth);

    acna::brand::drawMark (g, { 20.0f, 13.0f, 30.0f, 37.0f }, theme::text, theme::purple);

    g.setFont (theme::font (23.0f, true));
    g.setColour (theme::text);
    g.drawText ("SOUND", 56, 19, 120, 30, juce::Justification::left);
    g.setColour (theme::purple.withAlpha (0.92f));
    g.drawText ("BASH", 166, 19, 140, 30, juce::Justification::left);

    g.setFont (theme::monoFont (6.5f, true));
    g.setColour (theme::muted.withAlpha (0.85f));
    g.drawText ("GRANULAR  /  SPECTRAL  /  COLOUR", 58, 49, 300, 9,
                juce::Justification::left);

    theme::drawWell (g, { 341.0f, 64.0f, 598.0f, 30.0f }, 6.0f);

    g.setFont (theme::monoFont (7.0f, true));
    g.setColour (theme::muted.withAlpha (0.8f));
    g.drawText ("HYBRID  INST + FX", 1110, 70, 158, 16, juce::Justification::centredRight);
}

void SOUNDBASHAudioProcessorEditor::timerCallback()
{
    const auto cpu = juce::jlimit (0, 999, juce::roundToInt (processor.getCpuLoad() * 100.0f));
    const auto rate = processor.getSampleRate() / 1000.0;
    const auto bpm = processor.getCurrentBpm();
    const auto voices = juce::jlimit (1, 16, juce::roundToInt (rawValue (processor, params::voices)));
    statusLabel.setText ("CPU " + juce::String (cpu) + "%    VOICES " + juce::String (voices)
                         + "    " + juce::String (rate, 1) + " kHz    "
                         + juce::String (bpm, 0) + " BPM",
                         juce::dontSendNotification);

    if (processor.getCurrentProgram() != lastProgram)
    {
        lastProgram = processor.getCurrentProgram();
        presetBox.setSelectedItemIndex (lastProgram, juce::dontSendNotification);
    }

    if (currentPage == 0)
        mainPage.tick();
    else if (currentPage == 1)
        modPage.tick();
    else if (currentPage == 3)
        fxPage.tick();

    // Keep LFO/source animation moving when the host is not processing audio
    // (Standalone idle, preview window, DAW transport stopped).
    const auto processCounter = processor.getProcessCounter();

    if (processCounter != lastProcessCounter)
    {
        lastProcessCounter = processCounter;
        idleTicks = 0;
    }
    else if (++idleTicks >= 3)
    {
        processor.pumpIdleModulation (1.0 / 30.0);
    }
}

void SOUNDBASHAudioProcessorEditor::remapComponentColours (juce::Component& component)
{
    auto remap = [] (juce::Colour colour) { return theme::remapCachedColour (colour); };

    if (auto* modKnob = dynamic_cast<ModKnob*> (&component))
    {
        modKnob->refreshPalette();
    }
    else if (auto* slider = dynamic_cast<juce::Slider*> (&component))
    {
        slider->setColour (juce::Slider::rotarySliderFillColourId,
                           remap (slider->findColour (juce::Slider::rotarySliderFillColourId)));
        slider->setColour (juce::Slider::rotarySliderOutlineColourId,
                           remap (slider->findColour (juce::Slider::rotarySliderOutlineColourId)));
        slider->setColour (juce::Slider::thumbColourId,
                           remap (slider->findColour (juce::Slider::thumbColourId)));
        slider->setColour (juce::Slider::textBoxTextColourId,
                           remap (slider->findColour (juce::Slider::textBoxTextColourId)));
    }

    if (auto* button = dynamic_cast<juce::TextButton*> (&component))
    {
        button->setColour (juce::TextButton::buttonColourId,
                           remap (button->findColour (juce::TextButton::buttonColourId)));
        button->setColour (juce::TextButton::buttonOnColourId,
                           remap (button->findColour (juce::TextButton::buttonOnColourId)));
        button->setColour (juce::TextButton::textColourOffId,
                           remap (button->findColour (juce::TextButton::textColourOffId)));
        button->setColour (juce::TextButton::textColourOnId,
                           remap (button->findColour (juce::TextButton::textColourOnId)));
    }

    if (auto* label = dynamic_cast<juce::Label*> (&component))
        label->setColour (juce::Label::textColourId,
                          remap (label->findColour (juce::Label::textColourId)));

    if (auto* combo = dynamic_cast<juce::ComboBox*> (&component))
    {
        combo->setColour (juce::ComboBox::backgroundColourId,
                          remap (combo->findColour (juce::ComboBox::backgroundColourId)));
        combo->setColour (juce::ComboBox::outlineColourId,
                          remap (combo->findColour (juce::ComboBox::outlineColourId)));
        combo->setColour (juce::ComboBox::textColourId,
                          remap (combo->findColour (juce::ComboBox::textColourId)));
        combo->setColour (juce::ComboBox::arrowColourId,
                          remap (combo->findColour (juce::ComboBox::arrowColourId)));
    }

    if (auto* list = dynamic_cast<juce::ListBox*> (&component))
    {
        list->setColour (juce::ListBox::backgroundColourId,
                         remap (list->findColour (juce::ListBox::backgroundColourId)));
        list->setColour (juce::ListBox::outlineColourId,
                         remap (list->findColour (juce::ListBox::outlineColourId)));
        list->setColour (juce::ListBox::textColourId,
                         remap (list->findColour (juce::ListBox::textColourId)));
    }

    for (int i = 0; i < component.getNumChildComponents(); ++i)
        if (auto* child = component.getChildComponent (i))
            remapComponentColours (*child);

    component.repaint();
}

bool SOUNDBASHAudioProcessorEditor::keyPressed (const juce::KeyPress& key)
{
    if (acna::brandtheme::handleThemeKey (key))
    {
        applyBrandPalette();
        return true;
    }
    return false;
}

void SOUNDBASHAudioProcessorEditor::applyPalette (int index)
{
    theme::applyPalette (index);
    lookAndFeel.refreshColours();
    remapComponentColours (*this);

    if (paletteBox.getSelectedItemIndex() != theme::currentPalette)
        paletteBox.setSelectedItemIndex (theme::currentPalette, juce::dontSendNotification);

    repaint();
}

void SOUNDBASHAudioProcessorEditor::applyBrandPalette()
{
    theme::applyBrandPalette (acna::brandtheme::currentMode);
    lookAndFeel.refreshColours();
    remapComponentColours (*this);

    if (paletteBox.getSelectedItemIndex() != theme::currentPalette)
        paletteBox.setSelectedItemIndex (theme::currentPalette, juce::dontSendNotification);

    repaint();
}

void SOUNDBASHAudioProcessorEditor::loadSampleFile()
{
    chooser = std::make_unique<juce::FileChooser> (
        "Load audio sample",
        juce::File(),
        "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");

    chooser->launchAsync (juce::FileBrowserComponent::openMode
                              | juce::FileBrowserComponent::canSelectFiles,
        [this] (const juce::FileChooser& fileChooser)
        {
            const auto file = fileChooser.getResult();

            if (! file.existsAsFile())
                return;

            if (! processor.loadSample (file))
            {
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon,
                                                        "ACNA SOUNDBASH",
                                                        "Could not read " + file.getFileName());
            }
        });
}
