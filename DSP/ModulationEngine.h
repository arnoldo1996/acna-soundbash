#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <atomic>
#include <juce_core/juce_core.h>

namespace soundbash
{

/**
    Block-rate modulation engine for SOUNDBASH.

    Sources:
      LFO 1/2, ENV 1/2, STEP 1, RANDOM, XY X/Y

    The eight matrix slots route a source to one of the 24 continuous plugin
    destinations. Offsets are expressed in normalised parameter units so the
    audio processor can add them directly to APVTS values. The UI reads the
    atomics for modulation rings, source animation and matrix meters.
*/
class ModulationEngine
{
public:
    static constexpr int numSources = 8;
    static constexpr int numDestinations = 48;
    static constexpr int numSlots = 8;
    static constexpr int numSteps = 16;

    enum Source
    {
        lfo1 = 0,
        lfo2,
        env1,
        env2,
        step1,
        randomSource,
        xyX,
        xyY
    };

    enum Destination
    {
        grainSize = 0,
        density,
        position,
        pitch,
        spray,
        reverse,
        grainMix,
        smear,
        morph,
        freqShift,
        spectralMix,
        harmAmount,
        harmTilt,
        harmStretch,
        formantAmount,
        vowel,
        formantShift,
        formantQ,
        drive,
        fold,
        exciter,
        exciterTone,
        colourMix,
        outputGain,
        delayTime,
        delayFeedback,
        delayMix,
        chorusRate,
        chorusDepth,
        chorusMix,
        reverbSize,
        reverbDamping,
        reverbMix,
        stereoWidth,
        stereoPan,
        spectralGate,
        spectralVectorX,
        spectralVectorY,
        phaserRate,
        phaserDepth,
        phaserFeedback,
        phaserMix,
        crusherBits,
        crusherDownsample,
        crusherMix,
        filterCutoff,
        filterResonance,
        filterMix
    };

    struct LfoSettings
    {
        float rateHz = 1.0f;
        int shape = 0;
        float depth = 0.5f;
        float phase = 0.0f;
        bool sync = false;
        int division = 2;
    };

    struct EnvSettings
    {
        float attackMs = 5.0f;
        float decayMs = 120.0f;
        float sustain = 0.7f;
        float releaseMs = 480.0f;
    };

    struct StepSettings
    {
        int rate = 2; // 0=1/4, 1=1/8, 2=1/16, 3=1/32
        float swing = 0.0f;
        float random = 0.0f;
        float gate = 1.0f;
        std::array<float, numSteps> values {};
    };

    struct Slot
    {
        int source = 0;
        int destination = 0;
        float depth = 0.0f;
    };

    struct Parameters
    {
        std::array<LfoSettings, 2> lfo;
        std::array<EnvSettings, 2> envelopes;
        StepSettings step;
        float randomRate = 4.0f;
        float randomSmooth = 0.2f;
        float xyX = 0.5f;
        float xyY = 0.5f;
        std::array<Slot, numSlots> slots;
        std::array<bool, numSources> enabled {};
    };

    ModulationEngine();

    void prepare (double sampleRate);
    void reset();

    void setParameters (const Parameters& newParameters);
    void noteOn (int midiNote, float velocity);
    void noteOff (int midiNote);
    void allNotesOff();

    void update (int numSamples, double bpm);

    float getSourceValue (int source) const noexcept;
    float getModulationOffset (int destination) const noexcept;
    float getModulationDepth (int destination) const noexcept;
    int getModulationSource (int destination) const noexcept;

    int getCurrentStep() const noexcept;
    float getStepValue (int index) const noexcept;
    float getLfoPhase (int index) const noexcept;

    static const char* getSourceName (int index) noexcept;
    static const char* getDestinationName (int index) noexcept;

private:
    static float shapeValue (int shape, float phase, float sampleAndHold) noexcept;

    double sampleRate = 48000.0;
    Parameters parameters;

    std::array<juce::ADSR, 2> envelopes;
    std::array<double, 2> lfoPhases {};
    std::array<float, 2> lfoSampleAndHold {};
    std::array<float, 2> lfoValues {};

    double stepPhase = 0.0;
    int currentStep = 0;
    int previousStep = -1;
    float stepRandomValue = 0.0f;
    float stepSmoothed = 0.0f;

    double randomPhase = 0.0;
    float randomTarget = 0.0f;
    float randomSmoothed = 0.0f;

    std::array<std::atomic<float>, numSources> sourceValues;
    std::array<std::atomic<float>, numDestinations> offsets;
    std::array<std::atomic<float>, numDestinations> destinationDepths;
    std::array<std::atomic<int>, numDestinations> destinationSources;
    std::array<std::atomic<float>, 2> lfoPhaseDisplay;
    std::array<std::atomic<float>, numSteps> stepDisplayValues;
    std::atomic<int> currentStepDisplay { 0 };

    juce::Random random;
    juce::SpinLock updateLock;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ModulationEngine)
};

} // namespace soundbash
