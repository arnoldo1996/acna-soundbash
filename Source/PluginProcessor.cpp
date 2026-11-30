#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <juce_audio_formats/juce_audio_formats.h>

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <memory>
#include <utility>

namespace
{
    struct ProgramDefinition
    {
        const char* name;
        std::initializer_list<std::pair<const char*, float>> values;
    };

    constexpr int numberOfPrograms = 12;

    const ProgramDefinition programs[numberOfPrograms] =
    {
        { "INIT", {
            { soundbash::params::grainSize, 80.0f },
            { soundbash::params::density, 12.0f },
            { soundbash::params::position, 0.50f },
            { soundbash::params::pitch, 0.0f },
            { soundbash::params::spray, 0.15f },
            { soundbash::params::reverse, 0.0f },
            { soundbash::params::grainMix, 0.40f },
            { soundbash::params::freeze, 0.0f },
            { soundbash::params::smear, 0.05f },
            { soundbash::params::morph, 0.0f },
            { soundbash::params::freqShift, 0.0f },
            { soundbash::params::spectralMix, 0.50f },
            { soundbash::params::harmAmount, 0.0f },
            { soundbash::params::harmTilt, 0.0f },
            { soundbash::params::harmStretch, 1.0f },
            { soundbash::params::formantAmount, 0.0f },
            { soundbash::params::vowel, 0.20f },
            { soundbash::params::formantShift, 0.0f },
            { soundbash::params::formantQ, 2.0f },
            { soundbash::params::drive, 1.5f },
            { soundbash::params::fold, 0.0f },
            { soundbash::params::exciter, 0.20f },
            { soundbash::params::exciterTone, 0.50f },
            { soundbash::params::colourMix, 0.30f },
            { soundbash::params::outputGain, 0.0f }
        } },
        { "SUB WEIGHT", {
            { soundbash::params::grainSize, 140.0f },
            { soundbash::params::density, 8.0f },
            { soundbash::params::position, 0.35f },
            { soundbash::params::pitch, -12.0f },
            { soundbash::params::spray, 0.10f },
            { soundbash::params::reverse, 0.0f },
            { soundbash::params::grainMix, 0.65f },
            { soundbash::params::freeze, 0.0f },
            { soundbash::params::smear, 0.15f },
            { soundbash::params::morph, 0.0f },
            { soundbash::params::freqShift, 0.0f },
            { soundbash::params::spectralMix, 0.70f },
            { soundbash::params::harmAmount, 0.45f },
            { soundbash::params::harmTilt, -3.0f },
            { soundbash::params::harmStretch, 1.0f },
            { soundbash::params::formantAmount, 0.25f },
            { soundbash::params::vowel, 0.10f },
            { soundbash::params::formantShift, -5.0f },
            { soundbash::params::formantQ, 1.2f },
            { soundbash::params::drive, 5.0f },
            { soundbash::params::fold, 0.05f },
            { soundbash::params::exciter, 0.45f },
            { soundbash::params::exciterTone, 0.30f },
            { soundbash::params::colourMix, 0.65f },
            { soundbash::params::outputGain, -1.0f }
        } },
        { "FORMANT BASS", {
            { soundbash::params::grainSize, 90.0f },
            { soundbash::params::density, 14.0f },
            { soundbash::params::position, 0.40f },
            { soundbash::params::pitch, 0.0f },
            { soundbash::params::spray, 0.20f },
            { soundbash::params::reverse, 0.05f },
            { soundbash::params::grainMix, 0.50f },
            { soundbash::params::freeze, 0.0f },
            { soundbash::params::smear, 0.20f },
            { soundbash::params::morph, 0.10f },
            { soundbash::params::freqShift, 0.0f },
            { soundbash::params::spectralMix, 0.80f },
            { soundbash::params::harmAmount, 0.35f },
            { soundbash::params::harmTilt, -2.0f },
            { soundbash::params::harmStretch, 1.0f },
            { soundbash::params::formantAmount, 0.80f },
            { soundbash::params::vowel, 0.50f },
            { soundbash::params::formantShift, -7.0f },
            { soundbash::params::formantQ, 4.5f },
            { soundbash::params::drive, 3.5f },
            { soundbash::params::fold, 0.10f },
            { soundbash::params::exciter, 0.35f },
            { soundbash::params::exciterTone, 0.55f },
            { soundbash::params::colourMix, 0.55f },
            { soundbash::params::outputGain, -1.0f }
        } },
        { "FROZEN TEXTURE", {
            { soundbash::params::grainSize, 220.0f },
            { soundbash::params::density, 22.0f },
            { soundbash::params::position, 0.55f },
            { soundbash::params::pitch, 0.0f },
            { soundbash::params::spray, 0.35f },
            { soundbash::params::reverse, 0.20f },
            { soundbash::params::grainMix, 0.55f },
            { soundbash::params::freeze, 1.0f },
            { soundbash::params::smear, 0.65f },
            { soundbash::params::morph, 0.70f },
            { soundbash::params::freqShift, 30.0f },
            { soundbash::params::spectralMix, 0.90f },
            { soundbash::params::harmAmount, 0.25f },
            { soundbash::params::harmTilt, 2.0f },
            { soundbash::params::harmStretch, 1.05f },
            { soundbash::params::formantAmount, 0.50f },
            { soundbash::params::vowel, 0.75f },
            { soundbash::params::formantShift, -3.0f },
            { soundbash::params::formantQ, 3.0f },
            { soundbash::params::drive, 2.5f },
            { soundbash::params::fold, 0.20f },
            { soundbash::params::exciter, 0.50f },
            { soundbash::params::exciterTone, 0.70f },
            { soundbash::params::colourMix, 0.50f },
            { soundbash::params::outputGain, -2.0f }
        } },
        { "GROWL BASS", {
            { soundbash::params::grainSize, 110.0f },
            { soundbash::params::density, 10.0f },
            { soundbash::params::position, 0.45f },
            { soundbash::params::pitch, -14.0f },
            { soundbash::params::grainMix, 0.70f },
            { soundbash::params::spectralMix, 0.80f },
            { soundbash::params::harmAmount, 0.50f },
            { soundbash::params::harmTilt, 3.0f },
            { soundbash::params::formantAmount, 0.40f },
            { soundbash::params::vowel, 0.20f },
            { soundbash::params::formantShift, -8.0f },
            { soundbash::params::formantQ, 2.5f },
            { soundbash::params::drive, 9.0f },
            { soundbash::params::fold, 0.35f },
            { soundbash::params::exciter, 0.60f },
            { soundbash::params::exciterTone, 0.35f },
            { soundbash::params::colourMix, 0.80f },
            { soundbash::params::outputGain, -2.0f }
        } },
        { "VOWEL MELT", {
            { soundbash::params::grainSize, 160.0f },
            { soundbash::params::density, 18.0f },
            { soundbash::params::position, 0.50f },
            { soundbash::params::grainMix, 0.60f },
            { soundbash::params::smear, 0.30f },
            { soundbash::params::morph, 0.20f },
            { soundbash::params::spectralMix, 0.90f },
            { soundbash::params::harmAmount, 0.40f },
            { soundbash::params::formantAmount, 1.0f },
            { soundbash::params::vowel, 0.50f },
            { soundbash::params::formantShift, -5.0f },
            { soundbash::params::formantQ, 6.0f },
            { soundbash::params::drive, 3.0f },
            { soundbash::params::fold, 0.05f },
            { soundbash::params::exciter, 0.30f },
            { soundbash::params::colourMix, 0.55f },
            { soundbash::params::reverbOn, 1.0f },
            { soundbash::params::reverbSize, 0.65f },
            { soundbash::params::reverbMix, 0.35f },
            { soundbash::params::outputGain, -2.0f },
            { soundbash::params::modSource[0], 0.0f },
            { soundbash::params::modDestination[0], 14.0f },
            { soundbash::params::modDepth[0], 0.40f }
        } },
        { "SPECTRAL BLOOM", {
            { soundbash::params::grainSize, 240.0f },
            { soundbash::params::density, 30.0f },
            { soundbash::params::position, 0.60f },
            { soundbash::params::spray, 0.40f },
            { soundbash::params::grainMix, 0.60f },
            { soundbash::params::smear, 0.80f },
            { soundbash::params::morph, 0.35f },
            { soundbash::params::spectralMix, 1.0f },
            { soundbash::params::harmAmount, 0.20f },
            { soundbash::params::formantAmount, 0.50f },
            { soundbash::params::vowel, 0.70f },
            { soundbash::params::formantQ, 2.5f },
            { soundbash::params::drive, 2.0f },
            { soundbash::params::fold, 0.10f },
            { soundbash::params::exciter, 0.30f },
            { soundbash::params::colourMix, 0.45f },
            { soundbash::params::reverbOn, 1.0f },
            { soundbash::params::reverbSize, 0.75f },
            { soundbash::params::reverbMix, 0.45f },
            { soundbash::params::outputGain, -3.0f },
            { soundbash::params::modSource[0], 0.0f },
            { soundbash::params::modDestination[0], 7.0f },
            { soundbash::params::modDepth[0], 0.50f },
            { soundbash::params::modSource[1], 2.0f },
            { soundbash::params::modDestination[1], 8.0f },
            { soundbash::params::modDepth[1], 0.30f }
        } },
        { "PRISM GROWL", {
            { soundbash::params::grainSize, 70.0f },
            { soundbash::params::density, 16.0f },
            { soundbash::params::pitch, -7.0f },
            { soundbash::params::grainMix, 0.55f },
            { soundbash::params::spectralMix, 0.75f },
            { soundbash::params::harmAmount, 0.70f },
            { soundbash::params::harmTilt, 5.0f },
            { soundbash::params::harmStretch, 1.05f },
            { soundbash::params::formantAmount, 0.30f },
            { soundbash::params::vowel, 0.30f },
            { soundbash::params::formantShift, -4.0f },
            { soundbash::params::formantQ, 3.0f },
            { soundbash::params::drive, 7.0f },
            { soundbash::params::fold, 0.45f },
            { soundbash::params::exciter, 0.65f },
            { soundbash::params::exciterTone, 0.60f },
            { soundbash::params::colourMix, 0.70f },
            { soundbash::params::delayOn, 1.0f },
            { soundbash::params::delaySync, 1.0f },
            { soundbash::params::delayDivision, 3.0f },
            { soundbash::params::delayFeedback, 0.40f },
            { soundbash::params::delayMix, 0.30f },
            { soundbash::params::outputGain, -2.0f },
            { soundbash::params::modSource[0], 4.0f },
            { soundbash::params::modDestination[0], 2.0f },
            { soundbash::params::modDepth[0], 0.40f }
        } },
        { "NEON FORMANT", {
            { soundbash::params::grainSize, 120.0f },
            { soundbash::params::density, 12.0f },
            { soundbash::params::spectralMix, 0.85f },
            { soundbash::params::harmAmount, 0.60f },
            { soundbash::params::harmTilt, 2.0f },
            { soundbash::params::formantAmount, 0.75f },
            { soundbash::params::vowel, 0.80f },
            { soundbash::params::formantShift, -3.0f },
            { soundbash::params::formantQ, 5.0f },
            { soundbash::params::drive, 4.0f },
            { soundbash::params::fold, 0.15f },
            { soundbash::params::exciter, 0.50f },
            { soundbash::params::exciterTone, 0.65f },
            { soundbash::params::colourMix, 0.60f },
            { soundbash::params::chorusOn, 1.0f },
            { soundbash::params::chorusRate, 0.80f },
            { soundbash::params::chorusDepth, 0.50f },
            { soundbash::params::chorusMix, 0.30f },
            { soundbash::params::outputGain, -2.0f },
            { soundbash::params::modSource[0], 0.0f },
            { soundbash::params::modDestination[0], 15.0f },
            { soundbash::params::modDepth[0], 0.25f },
            { soundbash::params::modSource[1], 2.0f },
            { soundbash::params::modDestination[1], 14.0f },
            { soundbash::params::modDepth[1], 0.40f }
        } },
        { "GHOST GRAIN", {
            { soundbash::params::grainSize, 220.0f },
            { soundbash::params::density, 28.0f },
            { soundbash::params::position, 0.65f },
            { soundbash::params::spray, 0.55f },
            { soundbash::params::reverse, 0.35f },
            { soundbash::params::grainMix, 0.70f },
            { soundbash::params::smear, 0.45f },
            { soundbash::params::morph, 0.20f },
            { soundbash::params::spectralMix, 0.85f },
            { soundbash::params::harmAmount, 0.20f },
            { soundbash::params::formantAmount, 0.40f },
            { soundbash::params::vowel, 0.60f },
            { soundbash::params::formantQ, 2.0f },
            { soundbash::params::drive, 2.0f },
            { soundbash::params::fold, 0.10f },
            { soundbash::params::exciter, 0.25f },
            { soundbash::params::colourMix, 0.40f },
            { soundbash::params::reverbOn, 1.0f },
            { soundbash::params::reverbSize, 0.80f },
            { soundbash::params::reverbDamping, 0.60f },
            { soundbash::params::reverbMix, 0.50f },
            { soundbash::params::outputGain, -3.0f },
            { soundbash::params::voices, 12.0f },
            { soundbash::params::modSource[0], 1.0f },
            { soundbash::params::modDestination[0], 2.0f },
            { soundbash::params::modDepth[0], 0.30f },
            { soundbash::params::modSource[1], 3.0f },
            { soundbash::params::modDestination[1], 6.0f },
            { soundbash::params::modDepth[1], 0.30f }
        } },
        { "DUB RIFT", {
            { soundbash::params::grainSize, 150.0f },
            { soundbash::params::density, 9.0f },
            { soundbash::params::position, 0.40f },
            { soundbash::params::pitch, -12.0f },
            { soundbash::params::grainMix, 0.60f },
            { soundbash::params::spectralMix, 0.70f },
            { soundbash::params::harmAmount, 0.30f },
            { soundbash::params::harmTilt, -2.0f },
            { soundbash::params::formantAmount, 0.30f },
            { soundbash::params::vowel, 0.15f },
            { soundbash::params::formantShift, -6.0f },
            { soundbash::params::formantQ, 1.5f },
            { soundbash::params::drive, 6.0f },
            { soundbash::params::fold, 0.20f },
            { soundbash::params::exciter, 0.40f },
            { soundbash::params::exciterTone, 0.30f },
            { soundbash::params::colourMix, 0.65f },
            { soundbash::params::delayOn, 1.0f },
            { soundbash::params::delaySync, 1.0f },
            { soundbash::params::delayDivision, 3.0f },
            { soundbash::params::delayFeedback, 0.55f },
            { soundbash::params::delayMix, 0.40f },
            { soundbash::params::reverbOn, 1.0f },
            { soundbash::params::reverbSize, 0.60f },
            { soundbash::params::reverbMix, 0.35f },
            { soundbash::params::outputGain, -3.0f },
            { soundbash::params::modSource[0], 1.0f },
            { soundbash::params::modDestination[0], 26.0f },
            { soundbash::params::modDepth[0], 0.25f }
        } },
        { "HARMONIC TEAR", {
            { soundbash::params::grainSize, 60.0f },
            { soundbash::params::density, 24.0f },
            { soundbash::params::grainMix, 0.50f },
            { soundbash::params::spectralMix, 0.90f },
            { soundbash::params::harmAmount, 0.95f },
            { soundbash::params::harmTilt, 6.0f },
            { soundbash::params::harmStretch, 1.15f },
            { soundbash::params::formantAmount, 0.40f },
            { soundbash::params::vowel, 0.40f },
            { soundbash::params::formantShift, -2.0f },
            { soundbash::params::formantQ, 3.5f },
            { soundbash::params::drive, 5.0f },
            { soundbash::params::fold, 0.30f },
            { soundbash::params::exciter, 0.60f },
            { soundbash::params::exciterTone, 0.55f },
            { soundbash::params::colourMix, 0.65f },
            { soundbash::params::outputGain, -2.0f },
            { soundbash::params::modSource[0], 2.0f },
            { soundbash::params::modDestination[0], 11.0f },
            { soundbash::params::modDepth[0], 0.40f },
            { soundbash::params::modSource[1], 0.0f },
            { soundbash::params::modDestination[1], 12.0f },
            { soundbash::params::modDepth[1], 0.20f }
        } }
    };
}

SOUNDBASHAudioProcessor::SOUNDBASHAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "SOUNDBASH_STATE", createParameterLayout())
{
    formatManager.registerBasicFormats();
    cacheParameterPointers();

    for (auto& value : sampleWaveform)
        value.store (0.0f, std::memory_order_relaxed);

    for (auto& value : inputScope)
        value.store (0.0f, std::memory_order_relaxed);

    outputGainSmoother.reset (48000.0, 0.02);
    outputGainSmoother.setCurrentAndTargetValue (1.0f);
}

juce::AudioProcessorValueTreeState::ParameterLayout SOUNDBASHAudioProcessor::createParameterLayout()
{
    using Float = juce::AudioParameterFloat;

    std::vector<std::unique_ptr<juce::RangedAudioParameter>> parametersList;

    auto addFloat = [&parametersList] (const char* id,
                                       const char* name,
                                       juce::NormalisableRange<float> range,
                                       float defaultValue,
                                       const char* label = "")
    {
        parametersList.push_back (std::make_unique<Float> (
            juce::ParameterID { id, 1 },
            name,
            range,
            defaultValue,
            juce::AudioParameterFloatAttributes().withLabel (label)));
    };

    addFloat (soundbash::params::grainSize, "Grain Size",
              juce::NormalisableRange<float> (5.0f, 500.0f, 0.0f, 0.5f), 80.0f, "ms");
    addFloat (soundbash::params::density, "Density",
              juce::NormalisableRange<float> (1.0f, 80.0f, 0.0f, 0.5f), 12.0f, "/s");
    addFloat (soundbash::params::position, "Position",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.5f);
    addFloat (soundbash::params::pitch, "Pitch",
              juce::NormalisableRange<float> (-36.0f, 36.0f), 0.0f, "st");
    addFloat (soundbash::params::spray, "Spray",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.15f);
    addFloat (soundbash::params::reverse, "Reverse",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f);
    addFloat (soundbash::params::grainMix, "Grain Mix",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.40f);

    parametersList.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { soundbash::params::freeze, 1 },
        "Spectral Freeze",
        false));

    addFloat (soundbash::params::smear, "Spectral Smear",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.05f);
    addFloat (soundbash::params::morph, "Spectral Morph",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f);
    addFloat (soundbash::params::freqShift, "Partial Shift",
              juce::NormalisableRange<float> (-2000.0f, 2000.0f), 0.0f, "Hz");
    addFloat (soundbash::params::spectralMix, "Spectral Mix",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.50f);
    addFloat (soundbash::params::spectralGate, "Spectral Gate",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f);
    addFloat (soundbash::params::spectralVectorX, "Vector X",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.5f);
    addFloat (soundbash::params::spectralVectorY, "Vector Y",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.5f);
    addFloat (soundbash::params::spectralTransient, "Transient Preserve",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f);

    addFloat (soundbash::params::harmAmount, "Harmonic Reconstruct",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f);
    addFloat (soundbash::params::harmTilt, "Harmonic Tilt",
              juce::NormalisableRange<float> (-12.0f, 12.0f), 0.0f, "dB/oct");
    addFloat (soundbash::params::harmStretch, "Harmonic Stretch",
              juce::NormalisableRange<float> (0.5f, 2.0f), 1.0f);

    addFloat (soundbash::params::formantAmount, "Formant Amount",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f);
    addFloat (soundbash::params::vowel, "Vowel",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.20f);
    addFloat (soundbash::params::formantShift, "Formant Shift",
              juce::NormalisableRange<float> (-24.0f, 24.0f), 0.0f, "st");
    addFloat (soundbash::params::formantQ, "Formant Q",
              juce::NormalisableRange<float> (0.5f, 8.0f, 0.0f, 0.6f), 2.0f);

    addFloat (soundbash::params::drive, "Drive",
              juce::NormalisableRange<float> (1.0f, 20.0f, 0.0f, 0.5f), 1.5f);
    addFloat (soundbash::params::fold, "Wavefold",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f);
    addFloat (soundbash::params::exciter, "Harmonic Exciter",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.20f);
    addFloat (soundbash::params::exciterTone, "Exciter Tone",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.50f);
    addFloat (soundbash::params::colourMix, "Colour Mix",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.30f);

    addFloat (soundbash::params::outputGain, "Output",
              juce::NormalisableRange<float> (-24.0f, 24.0f), 0.0f, "dB");

    auto addBool = [&parametersList] (const char* id, const char* name, bool defaultValue)
    {
        parametersList.push_back (std::make_unique<juce::AudioParameterBool> (
            juce::ParameterID { id, 1 }, name, defaultValue));
    };

    auto addChoice = [&parametersList] (const char* id,
                                        const char* name,
                                        juce::StringArray choices,
                                        int defaultIndex)
    {
        parametersList.push_back (std::make_unique<juce::AudioParameterChoice> (
            juce::ParameterID { id, 1 }, name, std::move (choices), defaultIndex));
    };

    const juce::StringArray lfoShapes { "Sine", "Triangle", "Saw", "Square", "S&H" };
    const juce::StringArray syncDivisions { "1/1", "1/2", "1/4", "1/8", "1/16", "1/32" };
    const juce::StringArray stepRates { "1/4", "1/8", "1/16", "1/32" };

    addFloat (soundbash::params::lfo1Rate, "LFO 1 Rate",
              juce::NormalisableRange<float> (0.01f, 20.0f, 0.0f, 0.3f), 1.0f, "Hz");
    addChoice (soundbash::params::lfo1Shape, "LFO 1 Shape", lfoShapes, 0);
    addFloat (soundbash::params::lfo1Depth, "LFO 1 Depth",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.5f);
    addFloat (soundbash::params::lfo1Phase, "LFO 1 Phase",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f);
    addBool (soundbash::params::lfo1Sync, "LFO 1 Sync", false);
    addChoice (soundbash::params::lfo1Division, "LFO 1 Division", syncDivisions, 2);

    addFloat (soundbash::params::lfo2Rate, "LFO 2 Rate",
              juce::NormalisableRange<float> (0.01f, 20.0f, 0.0f, 0.3f), 0.25f, "Hz");
    addChoice (soundbash::params::lfo2Shape, "LFO 2 Shape", lfoShapes, 1);
    addFloat (soundbash::params::lfo2Depth, "LFO 2 Depth",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.4f);
    addFloat (soundbash::params::lfo2Phase, "LFO 2 Phase",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.25f);
    addBool (soundbash::params::lfo2Sync, "LFO 2 Sync", false);
    addChoice (soundbash::params::lfo2Division, "LFO 2 Division", syncDivisions, 2);

    addFloat (soundbash::params::env1Attack, "ENV 1 Attack",
              juce::NormalisableRange<float> (1.0f, 5000.0f, 0.0f, 0.3f), 5.0f, "ms");
    addFloat (soundbash::params::env1Decay, "ENV 1 Decay",
              juce::NormalisableRange<float> (1.0f, 5000.0f, 0.0f, 0.3f), 120.0f, "ms");
    addFloat (soundbash::params::env1Sustain, "ENV 1 Sustain",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.70f);
    addFloat (soundbash::params::env1Release, "ENV 1 Release",
              juce::NormalisableRange<float> (1.0f, 5000.0f, 0.0f, 0.3f), 480.0f, "ms");

    addFloat (soundbash::params::env2Attack, "ENV 2 Attack",
              juce::NormalisableRange<float> (1.0f, 5000.0f, 0.0f, 0.3f), 20.0f, "ms");
    addFloat (soundbash::params::env2Decay, "ENV 2 Decay",
              juce::NormalisableRange<float> (1.0f, 5000.0f, 0.0f, 0.3f), 300.0f, "ms");
    addFloat (soundbash::params::env2Sustain, "ENV 2 Sustain",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.40f);
    addFloat (soundbash::params::env2Release, "ENV 2 Release",
              juce::NormalisableRange<float> (1.0f, 5000.0f, 0.0f, 0.3f), 800.0f, "ms");

    addChoice (soundbash::params::stepRate, "Step Rate", stepRates, 2);
    addFloat (soundbash::params::stepSwing, "Step Swing",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f);
    addFloat (soundbash::params::stepRandom, "Step Random",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.0f);
    addFloat (soundbash::params::stepGate, "Step Gate",
              juce::NormalisableRange<float> (0.02f, 1.0f), 1.0f);

    static constexpr float defaultSteps[16] =
    {
        0.20f, 0.80f, 0.40f, 0.90f, 0.30f, 0.70f, 0.50f, 1.00f,
        0.25f, 0.85f, 0.45f, 0.95f, 0.35f, 0.75f, 0.55f, 0.65f
    };

    for (int i = 0; i < 16; ++i)
    {
        const juce::String stepName = "Step " + juce::String (i + 1);
        addFloat (soundbash::params::stepValue[i], stepName.toRawUTF8(),
                  juce::NormalisableRange<float> (0.0f, 1.0f), defaultSteps[i]);
    }

    addFloat (soundbash::params::randomRate, "Random Rate",
              juce::NormalisableRange<float> (0.05f, 20.0f, 0.0f, 0.3f), 4.0f, "Hz");
    addFloat (soundbash::params::randomSmooth, "Random Smooth",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.2f);
    addFloat (soundbash::params::xyX, "XY X",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.5f);
    addFloat (soundbash::params::xyY, "XY Y",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.5f);

    addBool (soundbash::params::enableLfo1, "Enable LFO 1", true);
    addBool (soundbash::params::enableLfo2, "Enable LFO 2", true);
    addBool (soundbash::params::enableEnv1, "Enable ENV 1", true);
    addBool (soundbash::params::enableEnv2, "Enable ENV 2", true);
    addBool (soundbash::params::enableStep, "Enable Step", true);
    addBool (soundbash::params::enableRandom, "Enable Random", true);
    addBool (soundbash::params::enableXY, "Enable XY", true);

    juce::StringArray sourceChoices;
    for (int i = 0; i < soundbash::ModulationEngine::numSources; ++i)
        sourceChoices.add (soundbash::ModulationEngine::getSourceName (i));

    juce::StringArray destinationChoices;
    for (int i = 0; i < soundbash::ModulationEngine::numDestinations; ++i)
        destinationChoices.add (soundbash::ModulationEngine::getDestinationName (i));

    static constexpr int defaultSources[8] = { 0, 1, 2, 4, 0, 0, 0, 0 };
    static constexpr int defaultDestinations[8] = { 8, 0, 14, 2, 0, 0, 0, 0 };

    for (int i = 0; i < 8; ++i)
    {
        const juce::String sourceName = "Matrix " + juce::String (i + 1) + " Source";
        const juce::String destinationName = "Matrix " + juce::String (i + 1) + " Destination";
        const juce::String depthName = "Matrix " + juce::String (i + 1) + " Depth";

        addChoice (soundbash::params::modSource[i], sourceName.toRawUTF8(), sourceChoices, defaultSources[i]);
        addChoice (soundbash::params::modDestination[i], destinationName.toRawUTF8(), destinationChoices, defaultDestinations[i]);
        addFloat (soundbash::params::modDepth[i], depthName.toRawUTF8(),
                  juce::NormalisableRange<float> (-1.0f, 1.0f), 0.0f);
    }

    parametersList.push_back (std::make_unique<juce::AudioParameterInt> (
        juce::ParameterID { soundbash::params::voices, 1 }, "Voices", 1, 16, 8));

    const juce::StringArray oversamplingChoices { "Off", "2x", "4x" };
    addChoice (soundbash::params::oversampling, "Oversampling", oversamplingChoices, 0);

    const juce::StringArray fftChoices { "512", "1024", "2048", "4096" };
    addChoice (soundbash::params::fftSize, "FFT Size", fftChoices, 2);

    addBool (soundbash::params::delayOn, "Delay On", false);
    addFloat (soundbash::params::delayTime, "Delay Time",
              juce::NormalisableRange<float> (1.0f, 2000.0f, 0.0f, 0.35f), 250.0f, "ms");
    addFloat (soundbash::params::delayFeedback, "Delay Feedback",
              juce::NormalisableRange<float> (0.0f, 0.95f), 0.35f);
    addFloat (soundbash::params::delayMix, "Delay Mix",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.25f);
    addBool (soundbash::params::delaySync, "Delay Sync", false);
    const juce::StringArray delayDivisions { "1/1", "1/2", "1/4", "1/8", "1/16", "1/32" };
    addChoice (soundbash::params::delayDivision, "Delay Division", delayDivisions, 2);

    addBool (soundbash::params::chorusOn, "Chorus On", false);
    addFloat (soundbash::params::chorusRate, "Chorus Rate",
              juce::NormalisableRange<float> (0.01f, 10.0f, 0.0f, 0.4f), 0.40f, "Hz");
    addFloat (soundbash::params::chorusDepth, "Chorus Depth",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.35f);
    addFloat (soundbash::params::chorusMix, "Chorus Mix",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.20f);

    addBool (soundbash::params::reverbOn, "Reverb On", false);
    addFloat (soundbash::params::reverbSize, "Reverb Size",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.50f);
    addFloat (soundbash::params::reverbDamping, "Reverb Damping",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.50f);
    addFloat (soundbash::params::reverbMix, "Reverb Mix",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.20f);

    addFloat (soundbash::params::stereoWidth, "Stereo Width",
              juce::NormalisableRange<float> (0.0f, 2.0f), 1.0f);
    addFloat (soundbash::params::stereoPan, "Stereo Pan",
              juce::NormalisableRange<float> (-1.0f, 1.0f), 0.0f);

    addBool (soundbash::params::phaserOn, "Phaser On", false);
    addFloat (soundbash::params::phaserRate, "Phaser Rate",
              juce::NormalisableRange<float> (0.01f, 8.0f, 0.0f, 0.35f), 0.35f, "Hz");
    addFloat (soundbash::params::phaserDepth, "Phaser Depth",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.60f);
    addFloat (soundbash::params::phaserFeedback, "Phaser Feedback",
              juce::NormalisableRange<float> (0.0f, 0.90f), 0.25f);
    addFloat (soundbash::params::phaserMix, "Phaser Mix",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.35f);

    addBool (soundbash::params::crusherOn, "Crusher On", false);
    addFloat (soundbash::params::crusherBits, "Crusher Bits",
              juce::NormalisableRange<float> (1.0f, 16.0f, 1.0f), 8.0f, "bit");
    addFloat (soundbash::params::crusherDownsample, "Crusher Downsample",
              juce::NormalisableRange<float> (1.0f, 64.0f, 1.0f), 4.0f, "x");
    addFloat (soundbash::params::crusherMix, "Crusher Mix",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.50f);

    addBool (soundbash::params::filterOn, "Filter On", false);
    const juce::StringArray filterModes { "LP", "BP", "HP" };
    addChoice (soundbash::params::filterMode, "Filter Mode", filterModes, 0);
    addFloat (soundbash::params::filterCutoff, "Filter Cutoff",
              juce::NormalisableRange<float> (20.0f, 20000.0f, 0.0f, 0.25f), 1200.0f, "Hz");
    addFloat (soundbash::params::filterResonance, "Filter Resonance",
              juce::NormalisableRange<float> (0.1f, 8.0f, 0.0f, 0.6f), 1.2f);
    addFloat (soundbash::params::filterMix, "Filter Mix",
              juce::NormalisableRange<float> (0.0f, 1.0f), 0.70f);

    return { parametersList.begin(), parametersList.end() };
}

void SOUNDBASHAudioProcessor::cacheParameterPointers()
{
    param.grainSize     = parameters.getRawParameterValue (soundbash::params::grainSize);
    param.density       = parameters.getRawParameterValue (soundbash::params::density);
    param.position      = parameters.getRawParameterValue (soundbash::params::position);
    param.pitch         = parameters.getRawParameterValue (soundbash::params::pitch);
    param.spray         = parameters.getRawParameterValue (soundbash::params::spray);
    param.reverse       = parameters.getRawParameterValue (soundbash::params::reverse);
    param.grainMix      = parameters.getRawParameterValue (soundbash::params::grainMix);
    param.freeze        = parameters.getRawParameterValue (soundbash::params::freeze);
    param.smear         = parameters.getRawParameterValue (soundbash::params::smear);
    param.morph         = parameters.getRawParameterValue (soundbash::params::morph);
    param.freqShift     = parameters.getRawParameterValue (soundbash::params::freqShift);
    param.spectralMix   = parameters.getRawParameterValue (soundbash::params::spectralMix);
    param.spectralGate  = parameters.getRawParameterValue (soundbash::params::spectralGate);
    param.spectralVectorX = parameters.getRawParameterValue (soundbash::params::spectralVectorX);
    param.spectralVectorY = parameters.getRawParameterValue (soundbash::params::spectralVectorY);
    param.spectralTransient = parameters.getRawParameterValue (soundbash::params::spectralTransient);
    param.fftSize       = parameters.getRawParameterValue (soundbash::params::fftSize);
    param.harmAmount    = parameters.getRawParameterValue (soundbash::params::harmAmount);
    param.harmTilt      = parameters.getRawParameterValue (soundbash::params::harmTilt);
    param.harmStretch   = parameters.getRawParameterValue (soundbash::params::harmStretch);
    param.formantAmount = parameters.getRawParameterValue (soundbash::params::formantAmount);
    param.vowel         = parameters.getRawParameterValue (soundbash::params::vowel);
    param.formantShift  = parameters.getRawParameterValue (soundbash::params::formantShift);
    param.formantQ      = parameters.getRawParameterValue (soundbash::params::formantQ);
    param.drive         = parameters.getRawParameterValue (soundbash::params::drive);
    param.fold          = parameters.getRawParameterValue (soundbash::params::fold);
    param.exciter       = parameters.getRawParameterValue (soundbash::params::exciter);
    param.exciterTone   = parameters.getRawParameterValue (soundbash::params::exciterTone);
    param.colourMix     = parameters.getRawParameterValue (soundbash::params::colourMix);
    param.outputGain    = parameters.getRawParameterValue (soundbash::params::outputGain);
}

void SOUNDBASHAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 48000.0;
    const int channels = juce::jmax (1, getTotalNumOutputChannels());

    granular.prepare (sampleRate, samplesPerBlock, channels);
    spectral.prepare (sampleRate, channels, samplesPerBlock);

    const int fftChoice = juce::jlimit (0, 3, juce::roundToInt (
        parameters.getRawParameterValue (soundbash::params::fftSize)->load()));
    lastFftSize = 512 << fftChoice;
    spectral.setFftSize (lastFftSize);

    colour.prepare (sampleRate, channels, samplesPerBlock);
    fx.prepare (sampleRate, samplesPerBlock, channels);
    modulation.prepare (sampleRate);

    const int oversamplingIndex = juce::roundToInt (
        parameters.getRawParameterValue (soundbash::params::oversampling)->load());
    lastOversamplingFactor = oversamplingIndex == 1 ? 2 : oversamplingIndex == 2 ? 4 : 1;
    colour.setOversamplingFactor (lastOversamplingFactor);

    granular.setVoiceCount (juce::jlimit (1, 16, (int) std::round (parameters.getRawParameterValue (soundbash::params::voices)->load())));

    outputGainSmoother.reset (sampleRate, 0.02);
    outputGainSmoother.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (param.outputGain->load()));

    setLatencySamples (spectral.getLatencySamples()
                       + colour.getOversamplingLatency());
}

void SOUNDBASHAudioProcessor::releaseResources()
{
}

bool SOUNDBASHAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    const auto input = layouts.getMainInputChannelSet();

    if (output != juce::AudioChannelSet::mono() && output != juce::AudioChannelSet::stereo())
        return false;

    return input == output || input.isDisabled();
}

void SOUNDBASHAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    const auto blockStartTicks = juce::Time::getHighResolutionTicks();

    const int totalOutputChannels = getTotalNumOutputChannels();
    const int totalInputChannels = getTotalNumInputChannels();
    const int samples = buffer.getNumSamples();

    for (int ch = totalInputChannels; ch < totalOutputChannels; ++ch)
        buffer.clear (ch, 0, samples);

    if (totalOutputChannels <= 0 || samples <= 0)
    {
        midi.clear();
        return;
    }

    // ---------------------------------------------------------------
    // Live input scope (8 peaks per block, lock-free ring)
    // ---------------------------------------------------------------
    if (totalInputChannels > 0)
    {
        const int scopeCount = juce::jmin (8, samples);
        const int scopeStep = juce::jmax (1, samples / juce::jmax (1, scopeCount));
        int scopeWrite = inputScopeWrite.load (std::memory_order_relaxed);

        for (int segment = 0; segment < scopeCount; ++segment)
        {
            const int start = segment * scopeStep;
            const int end = segment == scopeCount - 1
                                ? samples
                                : juce::jmin (samples, start + scopeStep);
            float peak = 0.0f;

            for (int ch = 0; ch < totalInputChannels; ++ch)
            {
                const auto* data = buffer.getReadPointer (ch);

                for (int i = start; i < end; ++i)
                    peak = juce::jmax (peak, std::abs (data[i]));
            }

            inputScope[(size_t) scopeWrite].store (peak, std::memory_order_relaxed);
            scopeWrite = (scopeWrite + 1) % inputScopeSize;
        }

        inputScopeWrite.store (scopeWrite, std::memory_order_relaxed);
    }

    processCounter.fetch_add (1, std::memory_order_relaxed);

    for (const auto metadata : midi)
    {
        const auto message = metadata.getMessage();

        if (message.isNoteOn() && message.getVelocity() > 0)
        {
            granular.noteOn (message.getNoteNumber(), message.getFloatVelocity());
            modulation.noteOn (message.getNoteNumber(), message.getFloatVelocity());
        }
        else if (message.isNoteOff())
        {
            granular.noteOff (message.getNoteNumber());
            modulation.noteOff (message.getNoteNumber());
        }
        else if (message.isPitchWheel())
        {
            pitchBendNormalised = ((float) message.getPitchWheelValue() - 8192.0f) / 8192.0f;
        }
        else if (message.isAllNotesOff() || message.isAllSoundOff())
        {
            granular.allNotesOff();
            modulation.allNotesOff();
        }
        else if (message.isController() && (message.getControllerNumber() == 120
                                            || message.getControllerNumber() == 123))
        {
            granular.allNotesOff();
            modulation.allNotesOff();
        }
    }

    granular.setPitchBend (pitchBendNormalised);

    // ---------------------------------------------------------------
    // Modulation sources and matrix
    // ---------------------------------------------------------------
    auto rawValue = [this] (const char* id)
    {
        if (auto* value = parameters.getRawParameterValue (id))
            return value->load (std::memory_order_relaxed);
        return 0.0f;
    };

    auto rawBool = [&rawValue] (const char* id) { return rawValue (id) > 0.5f; };
    auto rawInt = [&rawValue] (const char* id) { return (int) std::round (rawValue (id)); };

    const int wantedFftSize = 512 << juce::jlimit (0, 3, rawInt (soundbash::params::fftSize));

    if (wantedFftSize != lastFftSize)
    {
        lastFftSize = wantedFftSize;
        spectral.setFftSize (wantedFftSize);
        setLatencySamples (spectral.getLatencySamples()
                           + colour.getOversamplingLatency());
    }

    const char* lfoRateIds[2] = { soundbash::params::lfo1Rate, soundbash::params::lfo2Rate };
    const char* lfoShapeIds[2] = { soundbash::params::lfo1Shape, soundbash::params::lfo2Shape };
    const char* lfoDepthIds[2] = { soundbash::params::lfo1Depth, soundbash::params::lfo2Depth };
    const char* lfoPhaseIds[2] = { soundbash::params::lfo1Phase, soundbash::params::lfo2Phase };
    const char* lfoSyncIds[2] = { soundbash::params::lfo1Sync, soundbash::params::lfo2Sync };
    const char* lfoDivisionIds[2] = { soundbash::params::lfo1Division, soundbash::params::lfo2Division };
    const char* envAttackIds[2] = { soundbash::params::env1Attack, soundbash::params::env2Attack };
    const char* envDecayIds[2] = { soundbash::params::env1Decay, soundbash::params::env2Decay };
    const char* envSustainIds[2] = { soundbash::params::env1Sustain, soundbash::params::env2Sustain };
    const char* envReleaseIds[2] = { soundbash::params::env1Release, soundbash::params::env2Release };

    soundbash::ModulationEngine::Parameters modParams;

    for (int i = 0; i < 2; ++i)
    {
        modParams.lfo[(size_t) i] = {
            rawValue (lfoRateIds[i]),
            rawInt (lfoShapeIds[i]),
            rawValue (lfoDepthIds[i]),
            rawValue (lfoPhaseIds[i]),
            rawBool (lfoSyncIds[i]),
            rawInt (lfoDivisionIds[i])
        };

        modParams.envelopes[(size_t) i] = {
            rawValue (envAttackIds[i]),
            rawValue (envDecayIds[i]),
            rawValue (envSustainIds[i]),
            rawValue (envReleaseIds[i])
        };
    }

    modParams.step.rate = rawInt (soundbash::params::stepRate);
    modParams.step.swing = rawValue (soundbash::params::stepSwing);
    modParams.step.random = rawValue (soundbash::params::stepRandom);
    modParams.step.gate = rawValue (soundbash::params::stepGate);

    for (int i = 0; i < 16; ++i)
        modParams.step.values[(size_t) i] = rawValue (soundbash::params::stepValue[i]);

    modParams.randomRate = rawValue (soundbash::params::randomRate);
    modParams.randomSmooth = rawValue (soundbash::params::randomSmooth);
    modParams.xyX = rawValue (soundbash::params::xyX);
    modParams.xyY = rawValue (soundbash::params::xyY);

    const bool xyEnabled = rawBool (soundbash::params::enableXY);

    modParams.enabled =
    {
        rawBool (soundbash::params::enableLfo1),
        rawBool (soundbash::params::enableLfo2),
        rawBool (soundbash::params::enableEnv1),
        rawBool (soundbash::params::enableEnv2),
        rawBool (soundbash::params::enableStep),
        rawBool (soundbash::params::enableRandom),
        xyEnabled,
        xyEnabled
    };

    for (int i = 0; i < soundbash::ModulationEngine::numSlots; ++i)
    {
        modParams.slots[(size_t) i] = {
            rawInt (soundbash::params::modSource[i]),
            rawInt (soundbash::params::modDestination[i]),
            rawValue (soundbash::params::modDepth[i])
        };
    }

    modulation.setParameters (modParams);

    double bpm = 120.0;

    if (auto* hostPlayHead = getPlayHead())
    {
        if (auto position = hostPlayHead->getPosition())
        {
            if (auto bpmFromHost = position->getBpm())
                bpm = *bpmFromHost;
        }
    }

    currentBpm.store (bpm, std::memory_order_relaxed);
    modulation.update (samples, bpm);

    using Mod = soundbash::ModulationEngine;

    granular.setVoiceCount (juce::jlimit (1, 16, rawInt (soundbash::params::voices)));

    const int oversamplingIndex = rawInt (soundbash::params::oversampling);
    const int oversamplingFactor = oversamplingIndex == 1 ? 2 : oversamplingIndex == 2 ? 4 : 1;

    if (oversamplingFactor != lastOversamplingFactor)
    {
        lastOversamplingFactor = oversamplingFactor;
        colour.setOversamplingFactor (oversamplingFactor);
        setLatencySamples (spectral.getLatencySamples()
                           + colour.getOversamplingLatency());
    }

    auto modulated = [this] (const char* id, int destination)
    {
        if (auto* parameter = parameters.getParameter (id))
        {
            const float base = parameter->getValue();
            const float offset = modulation.getModulationOffset (destination);
            return parameter->convertFrom0to1 (juce::jlimit (0.0f, 1.0f, base + offset));
        }

        return 0.0f;
    };

    granular.setParameters (modulated (soundbash::params::grainSize, Mod::grainSize),
                            modulated (soundbash::params::density, Mod::density),
                            modulated (soundbash::params::position, Mod::position),
                            modulated (soundbash::params::pitch, Mod::pitch),
                            modulated (soundbash::params::spray, Mod::spray),
                            modulated (soundbash::params::reverse, Mod::reverse),
                            modulated (soundbash::params::grainMix, Mod::grainMix));

    spectral.setParameters (param.freeze->load (std::memory_order_relaxed),
                            modulated (soundbash::params::smear, Mod::smear),
                            modulated (soundbash::params::morph, Mod::morph),
                            modulated (soundbash::params::freqShift, Mod::freqShift),
                            modulated (soundbash::params::harmAmount, Mod::harmAmount),
                            modulated (soundbash::params::harmTilt, Mod::harmTilt),
                            modulated (soundbash::params::harmStretch, Mod::harmStretch),
                            modulated (soundbash::params::formantAmount, Mod::formantAmount),
                            modulated (soundbash::params::vowel, Mod::vowel),
                            modulated (soundbash::params::formantShift, Mod::formantShift),
                            modulated (soundbash::params::formantQ, Mod::formantQ),
                            modulated (soundbash::params::spectralMix, Mod::spectralMix),
                            modulated (soundbash::params::spectralGate, Mod::spectralGate),
                            modulated (soundbash::params::spectralVectorX, Mod::spectralVectorX),
                            modulated (soundbash::params::spectralVectorY, Mod::spectralVectorY),
                            rawValue (soundbash::params::spectralTransient));

    colour.setParameters (modulated (soundbash::params::drive, Mod::drive),
                          modulated (soundbash::params::fold, Mod::fold),
                          modulated (soundbash::params::exciter, Mod::exciter),
                          modulated (soundbash::params::exciterTone, Mod::exciterTone),
                          modulated (soundbash::params::colourMix, Mod::colourMix));

    fx.setOrder (getFxOrder());

    fx.setParameters (modulated (soundbash::params::delayTime, Mod::delayTime),
                      modulated (soundbash::params::delayFeedback, Mod::delayFeedback),
                      modulated (soundbash::params::delayMix, Mod::delayMix),
                      rawBool (soundbash::params::delaySync),
                      rawInt (soundbash::params::delayDivision),
                      modulated (soundbash::params::chorusRate, Mod::chorusRate),
                      modulated (soundbash::params::chorusDepth, Mod::chorusDepth),
                      modulated (soundbash::params::chorusMix, Mod::chorusMix),
                      modulated (soundbash::params::reverbSize, Mod::reverbSize),
                      modulated (soundbash::params::reverbDamping, Mod::reverbDamping),
                      modulated (soundbash::params::reverbMix, Mod::reverbMix),
                      modulated (soundbash::params::stereoWidth, Mod::stereoWidth),
                      modulated (soundbash::params::stereoPan, Mod::stereoPan),
                      rawBool (soundbash::params::delayOn),
                      rawBool (soundbash::params::chorusOn),
                      rawBool (soundbash::params::reverbOn),
                      modulated (soundbash::params::phaserRate, Mod::phaserRate),
                      modulated (soundbash::params::phaserDepth, Mod::phaserDepth),
                      modulated (soundbash::params::phaserFeedback, Mod::phaserFeedback),
                      modulated (soundbash::params::phaserMix, Mod::phaserMix),
                      rawBool (soundbash::params::phaserOn),
                      modulated (soundbash::params::crusherBits, Mod::crusherBits),
                      juce::roundToInt (modulated (soundbash::params::crusherDownsample,
                                                    Mod::crusherDownsample)),
                      modulated (soundbash::params::crusherMix, Mod::crusherMix),
                      rawBool (soundbash::params::crusherOn),
                      rawInt (soundbash::params::filterMode),
                      modulated (soundbash::params::filterCutoff, Mod::filterCutoff),
                      modulated (soundbash::params::filterResonance, Mod::filterResonance),
                      modulated (soundbash::params::filterMix, Mod::filterMix),
                      rawBool (soundbash::params::filterOn));

    granular.process (buffer);
    spectral.process (buffer);
    colour.process (buffer);
    fx.process (buffer, bpm);

    const float targetGain = juce::Decibels::decibelsToGain (
        modulated (soundbash::params::outputGain, Mod::outputGain));
    outputGainSmoother.setTargetValue (targetGain);

    float peak = 0.0f;

    for (int i = 0; i < samples; ++i)
    {
        const float gain = outputGainSmoother.getNextValue();

        for (int ch = 0; ch < totalOutputChannels; ++ch)
        {
            float value = buffer.getSample (ch, i) * gain;
            value = softClip (value);

            buffer.setSample (ch, i, value);
            peak = juce::jmax (peak, std::abs (value));
        }
    }

    outputPeak.store (peak, std::memory_order_relaxed);
    midi.clear();

    const auto elapsedSeconds = juce::Time::highResolutionTicksToSeconds (
        juce::Time::getHighResolutionTicks() - blockStartTicks);
    const double availableSeconds = currentSampleRate > 0.0
        ? (double) samples / currentSampleRate
        : 0.0;

    if (availableSeconds > 0.0)
    {
        const float instantaneous = (float) (elapsedSeconds / availableSeconds);
        cpuLoad.store (cpuLoad.load (std::memory_order_relaxed) * 0.90f
                           + instantaneous * 0.10f,
                       std::memory_order_relaxed);
    }
}

float SOUNDBASHAudioProcessor::softClip (float sample) noexcept
{
    constexpr float threshold = 0.90f;
    const float magnitude = std::abs (sample);

    if (magnitude <= threshold)
        return sample;

    const float shaped = threshold
        + (1.0f - threshold) * std::tanh ((magnitude - threshold) / (1.0f - threshold));

    return std::copysign (shaped, sample);
}

void SOUNDBASHAudioProcessor::setCurrentProgram (int index)
{
    if (index >= 0 && index < numberOfPrograms)
    {
        currentProgram = index;
        applyProgram (index);
    }
}

const juce::String SOUNDBASHAudioProcessor::getProgramName (int index)
{
    if (index >= 0 && index < numberOfPrograms)
        return programs[index].name;

    return {};
}

void SOUNDBASHAudioProcessor::applyProgram (int index)
{
    if (index < 0 || index >= numberOfPrograms)
        return;

    for (auto* parameter : getParameters())
        if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (parameter))
            ranged->setValueNotifyingHost (ranged->getDefaultValue());

    for (const auto& entry : programs[index].values)
    {
        if (auto* parameter = parameters.getParameter (entry.first))
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (entry.second));
    }
}

bool SOUNDBASHAudioProcessor::loadSample (const juce::File& file)
{
    std::unique_ptr<juce::AudioFormatReader> reader (formatManager.createReaderFor (file));

    if (reader == nullptr || reader->lengthInSamples <= 0)
        return false;

    const double hostRate = juce::jmax (48000.0, getSampleRate());
    const int maximumLength = (int) (hostRate * 120.0);
    const int length = (int) juce::jmin<juce::int64> (reader->lengthInSamples, (juce::int64) maximumLength);
    const int channels = (int) juce::jlimit (1, 2, (int) reader->numChannels);

    juce::AudioBuffer<float> newSample (channels, length);
    newSample.clear();
    reader->read (&newSample, 0, length, 0, true, true);

    const float peak = newSample.getMagnitude (0, length);
    if (peak > 0.0001f)
        newSample.applyGain (0.90f / peak);

    auto sharedSample = std::make_shared<juce::AudioBuffer<float>> (std::move (newSample));
    setLoadedSample (sharedSample, reader->sampleRate, file.getFileName(), file.getFullPathName());
    return true;
}

void SOUNDBASHAudioProcessor::setLoadedSample (std::shared_ptr<const juce::AudioBuffer<float>> sample,
                                               double sourceRate,
                                               const juce::String& name,
                                               const juce::String& path)
{
    loadedSampleBuffer = std::move (sample);
    loadedSampleSourceRate = sourceRate > 0.0 ? sourceRate : currentSampleRate;
    loadedSampleChannels = loadedSampleBuffer != nullptr ? loadedSampleBuffer->getNumChannels() : 0;
    loadedSampleName = name.isNotEmpty() ? name : juce::String ("LIVE INPUT");
    loadedSamplePath = path;

    if (loadedSampleBuffer != nullptr)
    {
        updateSampleWaveform (*loadedSampleBuffer);
        sampleLengthSeconds.store ((double) loadedSampleBuffer->getNumSamples()
                                       / juce::jmax (1.0, loadedSampleSourceRate),
                                   std::memory_order_relaxed);
        sampleSourceRate.store (loadedSampleSourceRate, std::memory_order_relaxed);
        granular.setSample (loadedSampleBuffer, loadedSampleSourceRate);
    }
    else
    {
        clearLoadedSample();
    }
}

void SOUNDBASHAudioProcessor::clearLoadedSample()
{
    loadedSampleBuffer.reset();
    loadedSampleSourceRate = 0.0;
    loadedSampleChannels = 0;
    loadedSamplePath.clear();
    loadedSampleName = "LIVE INPUT";

    sampleLengthSeconds.store (0.0, std::memory_order_relaxed);
    sampleSourceRate.store (0.0, std::memory_order_relaxed);

    for (auto& value : sampleWaveform)
        value.store (0.0f, std::memory_order_relaxed);

    granular.setSample ({}, 0.0);
}

void SOUNDBASHAudioProcessor::updateSampleWaveform (const juce::AudioBuffer<float>& sample)
{
    const int length = sample.getNumSamples();
    const int channels = sample.getNumChannels();

    if (length <= 0 || channels <= 0)
    {
        for (auto& value : sampleWaveform)
            value.store (0.0f, std::memory_order_relaxed);
        return;
    }

    for (int i = 0; i < sampleWaveformPoints; ++i)
    {
        const int start = (int) ((juce::int64) i * length / sampleWaveformPoints);
        const int end = juce::jmin (length, juce::jmax (start + 1,
                                                        (int) ((juce::int64) (i + 1) * length / sampleWaveformPoints)));
        float bucketPeak = 0.0f;

        for (int channel = 0; channel < channels; ++channel)
            bucketPeak = juce::jmax (bucketPeak, sample.getMagnitude (channel, start, end - start));

        sampleWaveform[(size_t) i].store (bucketPeak, std::memory_order_relaxed);
    }
}

bool SOUNDBASHAudioProcessor::encodeSampleToFlac (const juce::AudioBuffer<float>& sample,
                                                  double sourceRate,
                                                  juce::MemoryBlock& destination) const
{
    if (sample.getNumSamples() <= 0 || sample.getNumChannels() <= 0 || sourceRate <= 0.0)
        return false;

    const auto file = juce::File::getSpecialLocation (juce::File::tempDirectory)
                          .getChildFile ("soundbash_state_sample.flac");
    file.deleteFile();

    {
        auto stream = std::unique_ptr<juce::FileOutputStream> (file.createOutputStream());

        if (stream == nullptr)
            return false;

        juce::FlacAudioFormat flac;
        std::unique_ptr<juce::AudioFormatWriter> writer (
            flac.createWriterFor (stream.get(),
                                  sourceRate,
                                  (unsigned int) sample.getNumChannels(),
                                  16,
                                  {},
                                  0));

        if (writer == nullptr)
            return false;

        stream.release();
        writer->writeFromAudioSampleBuffer (sample, 0, sample.getNumSamples());
        writer.reset();
    }

    const bool success = file.loadFileAsData (destination);
    file.deleteFile();
    return success;
}

float SOUNDBASHAudioProcessor::getDisplayBand (int index) const
{
    return spectral.getDisplayBand (index);
}

float SOUNDBASHAudioProcessor::getSampleWaveform (int index) const noexcept
{
    if (index < 0 || index >= sampleWaveformPoints)
        return 0.0f;

    return sampleWaveform[(size_t) index].load (std::memory_order_relaxed);
}

double SOUNDBASHAudioProcessor::getLatencyMilliseconds() const
{
    const auto rate = currentSampleRate > 0.0 ? currentSampleRate : getSampleRate();
    return rate > 0.0 ? 1000.0 * (double) getLatencySamples() / rate : 0.0;
}

bool SOUNDBASHAudioProcessor::assignModulation (int destination, int source)
{
    using Mod = soundbash::ModulationEngine;

    if (destination < 0 || destination >= Mod::numDestinations
        || source < 0 || source >= Mod::numSources)
        return false;

    auto rawValue = [this] (const char* id)
    {
        if (auto* value = parameters.getRawParameterValue (id))
            return value->load (std::memory_order_relaxed);
        return 0.0f;
    };

    int slot = -1;

    // Reuse the slot already targeting this destination if possible.
    for (int i = 0; i < Mod::numSlots; ++i)
    {
        if ((int) std::round (rawValue (soundbash::params::modDestination[i])) == destination
            && std::abs (rawValue (soundbash::params::modDepth[i])) > 1.0e-5f)
        {
            slot = i;
            break;
        }
    }

    // Otherwise use the first empty slot.
    if (slot < 0)
    {
        for (int i = 0; i < Mod::numSlots; ++i)
        {
            if (std::abs (rawValue (soundbash::params::modDepth[i])) <= 1.0e-5f)
            {
                slot = i;
                break;
            }
        }
    }

    if (slot < 0)
        return false;

    auto setValue = [this] (const char* id, float value)
    {
        if (auto* parameter = parameters.getParameter (id))
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
    };

    setValue (soundbash::params::modSource[slot], (float) source);
    setValue (soundbash::params::modDestination[slot], (float) destination);

    if (std::abs (rawValue (soundbash::params::modDepth[slot])) < 1.0e-5f)
        setValue (soundbash::params::modDepth[slot], 0.5f);

    return true;
}

bool SOUNDBASHAudioProcessor::clearModulation (int destination)
{
    using Mod = soundbash::ModulationEngine;

    if (destination < 0 || destination >= Mod::numDestinations)
        return false;

    bool cleared = false;

    for (int i = 0; i < Mod::numSlots; ++i)
    {
        if (auto* destinationParameter = parameters.getParameter (soundbash::params::modDestination[i]))
        {
            const int currentDestination = (int) std::round (
                destinationParameter->convertFrom0to1 (destinationParameter->getValue()));

            if (currentDestination == destination)
            {
                if (auto* depthParameter = parameters.getParameter (soundbash::params::modDepth[i]))
                {
                    depthParameter->setValueNotifyingHost (depthParameter->convertTo0to1 (0.0f));
                    cleared = true;
                }
            }
        }
    }

    return cleared;
}

bool SOUNDBASHAudioProcessor::setModulationDepth (int destination, float depth)
{
    const int slot = findModulationSlot (destination);

    if (slot < 0)
        return false;

    if (auto* depthParameter = parameters.getParameter (soundbash::params::modDepth[slot]))
    {
        depthParameter->setValueNotifyingHost (
            depthParameter->convertTo0to1 (juce::jlimit (-1.0f, 1.0f, depth)));
        return true;
    }

    return false;
}

void SOUNDBASHAudioProcessor::beginModulationDepthGesture (int destination)
{
    const int slot = findModulationSlot (destination);

    if (slot >= 0)
        if (auto* depthParameter = parameters.getParameter (soundbash::params::modDepth[slot]))
            depthParameter->beginChangeGesture();
}

void SOUNDBASHAudioProcessor::endModulationDepthGesture (int destination)
{
    const int slot = findModulationSlot (destination);

    if (slot >= 0)
        if (auto* depthParameter = parameters.getParameter (soundbash::params::modDepth[slot]))
            depthParameter->endChangeGesture();
}

int SOUNDBASHAudioProcessor::findModulationSlot (int destination) const
{
    using Mod = soundbash::ModulationEngine;

    if (destination < 0 || destination >= Mod::numDestinations)
        return -1;

    int bestSlot = -1;
    float bestMagnitude = -1.0f;

    for (int i = 0; i < Mod::numSlots; ++i)
    {
        auto* destinationParameter = parameters.getParameter (soundbash::params::modDestination[i]);
        auto* depthParameter = parameters.getParameter (soundbash::params::modDepth[i]);

        if (destinationParameter == nullptr || depthParameter == nullptr)
            continue;

        const int currentDestination = (int) std::round (
            destinationParameter->convertFrom0to1 (destinationParameter->getValue()));

        if (currentDestination != destination)
            continue;

        const float magnitude = std::abs (
            depthParameter->convertFrom0to1 (depthParameter->getValue()));

        if (bestSlot < 0 || magnitude > bestMagnitude)
        {
            bestSlot = i;
            bestMagnitude = magnitude;
        }
    }

    return bestSlot;
}

float SOUNDBASHAudioProcessor::getModulationDepth (int destination) const
{
    const int slot = findModulationSlot (destination);

    if (slot < 0)
        return 0.0f;

    if (auto* depthParameter = parameters.getParameter (soundbash::params::modDepth[slot]))
        return juce::jlimit (-1.0f, 1.0f,
                             depthParameter->convertFrom0to1 (depthParameter->getValue()));

    return 0.0f;
}

int SOUNDBASHAudioProcessor::getModulationSource (int destination) const
{
    const int slot = findModulationSlot (destination);

    if (slot < 0 || std::abs (getModulationDepth (destination)) <= 1.0e-5f)
        return -1;

    if (auto* sourceParameter = parameters.getParameter (soundbash::params::modSource[slot]))
        return (int) std::round (sourceParameter->convertFrom0to1 (sourceParameter->getValue()));

    return -1;
}

float SOUNDBASHAudioProcessor::getModulationOffset (int destination) const
{
    return modulation.getModulationOffset (destination);
}

float SOUNDBASHAudioProcessor::getModSourceValue (int source) const
{
    return modulation.getSourceValue (source);
}

float SOUNDBASHAudioProcessor::getInputScope (int index) const noexcept
{
    if (index < 0 || index >= inputScopeSize)
        return 0.0f;

    const int write = inputScopeWrite.load (std::memory_order_relaxed);
    const int position = (write + index) % inputScopeSize;
    return inputScope[(size_t) position].load (std::memory_order_relaxed);
}

bool SOUNDBASHAudioProcessor::captureSpectralSnapshot (int slot)
{
    if (slot < 0 || slot >= soundbash::SpectralProcessor::numSnapshots)
        return false;

    spectral.requestSnapshotCapture (slot);
    return true;
}

void SOUNDBASHAudioProcessor::clearSpectralSnapshot (int slot)
{
    spectral.clearSnapshot (slot);
}

bool SOUNDBASHAudioProcessor::hasSpectralSnapshot (int slot) const
{
    return spectral.hasSnapshot (slot);
}

float SOUNDBASHAudioProcessor::getSpectralSnapshotBand (int slot, int band) const
{
    return spectral.getSnapshotBand (slot, band);
}

void SOUNDBASHAudioProcessor::setPaletteIndex (int index) noexcept
{
    paletteIndex.store (juce::jlimit (0, 5, index), std::memory_order_relaxed);
}

void SOUNDBASHAudioProcessor::setFxOrder (const std::array<int, numFxModules>& newOrder)
{
    std::array<bool, numFxModules> seen {};

    for (int value : newOrder)
    {
        if (value < 0 || value >= numFxModules || seen[(size_t) value])
            return;

        seen[(size_t) value] = true;
    }

    std::uint32_t packed = 0;

    for (int i = 0; i < numFxModules; ++i)
        packed |= ((std::uint32_t) (newOrder[(size_t) i] & 0xF)) << (4 * i);

    fxOrderPacked.store (packed, std::memory_order_relaxed);
}

std::array<int, SOUNDBASHAudioProcessor::numFxModules> SOUNDBASHAudioProcessor::getFxOrder() const
{
    const std::uint32_t packed = fxOrderPacked.load (std::memory_order_relaxed);
    std::array<int, numFxModules> order {};

    for (int i = 0; i < numFxModules; ++i)
        order[(size_t) i] = (int) ((packed >> (4 * i)) & 0xF);

    return order;
}

void SOUNDBASHAudioProcessor::pumpIdleModulation (double seconds)
{
    if (seconds <= 0.0)
        return;

    const int samples = juce::jmax (1, juce::roundToInt (seconds * currentSampleRate));
    modulation.update (samples, currentBpm.load (std::memory_order_relaxed));
}

void SOUNDBASHAudioProcessor::getStateInformation (juce::MemoryBlock& destination)
{
    auto state = parameters.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    state.setProperty ("sampleName", loadedSampleName, nullptr);
    state.setProperty ("samplePath", loadedSamplePath, nullptr);
    state.setProperty ("palette", getPaletteIndex(), nullptr);
    state.setProperty ("fxOrder", (int) fxOrderPacked.load (std::memory_order_relaxed), nullptr);

    {
        juce::MemoryBlock snapshotData;
        spectral.getSnapshotData (snapshotData);

        if (snapshotData.getSize() > 0)
            state.setProperty ("spectralSnapshots", snapshotData.toBase64Encoding(), nullptr);
    }

    if (loadedSampleBuffer != nullptr && loadedSampleSourceRate > 0.0)
    {
        state.setProperty ("sampleSourceRate", loadedSampleSourceRate, nullptr);
        state.setProperty ("sampleChannels", loadedSampleChannels, nullptr);

        const int maximumEmbeddedSamples = (int) (loadedSampleSourceRate * 12.0);

        if (loadedSampleBuffer->getNumSamples() <= maximumEmbeddedSamples)
        {
            juce::MemoryBlock encoded;

            if (encodeSampleToFlac (*loadedSampleBuffer, loadedSampleSourceRate, encoded)
                && encoded.getSize() <= 8 * 1024 * 1024)
                state.setProperty ("sampleData", encoded.toBase64Encoding(), nullptr);
        }
    }

    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destination);
}

void SOUNDBASHAudioProcessor::setStateInformation (const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, size));

    if (xml != nullptr && xml->hasTagName (parameters.state.getType()))
    {
        parameters.replaceState (juce::ValueTree::fromXml (*xml));
        currentProgram = xml->getIntAttribute ("program", 0);
        setPaletteIndex (xml->getIntAttribute ("palette", 0));

        if (xml->hasAttribute ("fxOrder"))
        {
            const int packed = xml->getIntAttribute ("fxOrder", 0x543210);
            std::array<int, numFxModules> restoredOrder {};

            for (int i = 0; i < numFxModules; ++i)
                restoredOrder[(size_t) i] = (packed >> (4 * i)) & 0xF;

            setFxOrder (restoredOrder);
        }

        const auto snapshotData = xml->getStringAttribute ("spectralSnapshots");

        if (snapshotData.isNotEmpty())
        {
            juce::MemoryBlock encoded;

            if (encoded.fromBase64Encoding (snapshotData) && encoded.getSize() > 0)
                spectral.setSnapshotData (encoded);
        }
        else
        {
            for (int slot = 0; slot < soundbash::SpectralProcessor::numSnapshots; ++slot)
                spectral.clearSnapshot (slot);
        }

        const auto sampleName = xml->getStringAttribute ("sampleName");
        const auto samplePath = xml->getStringAttribute ("samplePath");
        const auto storedSampleRate = xml->getDoubleAttribute ("sampleSourceRate", 0.0);
        const auto sampleData = xml->getStringAttribute ("sampleData");

        bool restored = false;

        if (sampleData.isNotEmpty())
        {
            juce::MemoryBlock encoded;

            if (encoded.fromBase64Encoding (sampleData) && encoded.getSize() > 0)
            {
                const auto temp = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                      .getChildFile ("soundbash_state_sample_restore.flac");

                if (temp.replaceWithData (encoded.getData(), encoded.getSize()))
                {
                    juce::FlacAudioFormat flac;
                    auto stream = std::unique_ptr<juce::FileInputStream> (temp.createInputStream());

                    if (stream != nullptr)
                    {
                        auto* readerRaw = flac.createReaderFor (stream.get(), false);

                        if (readerRaw != nullptr)
                        {
                            stream.release();
                            std::unique_ptr<juce::AudioFormatReader> reader (readerRaw);

                            if (reader->lengthInSamples > 0)
                            {
                                const int channels = juce::jlimit (1, 2, (int) reader->numChannels);
                                juce::AudioBuffer<float> buffer (channels, (int) reader->lengthInSamples);
                                reader->read (&buffer, 0, (int) reader->lengthInSamples, 0, true, true);

                                auto sharedSample = std::make_shared<juce::AudioBuffer<float>> (std::move (buffer));
                                setLoadedSample (sharedSample,
                                                 reader->sampleRate > 0.0 ? reader->sampleRate : storedSampleRate,
                                                 sampleName,
                                                 samplePath);
                                restored = true;
                            }
                        }
                    }

                    temp.deleteFile();
                }
            }
        }

        if (! restored && samplePath.isNotEmpty())
        {
            const juce::File file (samplePath);

            if (file.existsAsFile())
                restored = loadSample (file);
        }

        if (! restored)
            clearLoadedSample();
    }
}

juce::AudioProcessorEditor* SOUNDBASHAudioProcessor::createEditor()
{
    return new SOUNDBASHAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SOUNDBASHAudioProcessor();
}
