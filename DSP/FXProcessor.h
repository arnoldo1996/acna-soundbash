#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>

#include <array>

namespace soundbash
{

/**
    Post-colour effects rack with a user-orderable insert chain.

    Modules:
      0 Delay
      1 Chorus
      2 Reverb
      3 Phaser
      4 Crusher
      5 Filter

    The chain order is set by the processor/UI. Stereo width and pan remain a
    fixed master stage after the inserts. All wet effects use a shared scratch
    buffer and smoothed mix so process() performs no allocation.
*/
class FXProcessor
{
public:
    static constexpr int numModules = 6;

    enum Module
    {
        delayModule = 0,
        chorusModule,
        reverbModule,
        phaserModule,
        crusherModule,
        filterModule
    };

    FXProcessor() = default;
    ~FXProcessor() = default;

    void prepare (double sampleRate, int maxBlockSize, int channels);
    void reset();

    void setOrder (const std::array<int, numModules>& newOrder);
    std::array<int, numModules> getOrder() const noexcept { return order; }

    void setParameters (float delayTimeMilliseconds,
                        float delayFeedback,
                        float delayMix,
                        bool delaySync,
                        int delayDivision,
                        float chorusRate,
                        float chorusDepth,
                        float chorusMix,
                        float reverbSize,
                        float reverbDamping,
                        float reverbMix,
                        float stereoWidth,
                        float stereoPan,
                        bool delayEnabled,
                        bool chorusEnabled,
                        bool reverbEnabled,
                        float phaserRate = 0.35f,
                        float phaserDepth = 0.60f,
                        float phaserFeedback = 0.25f,
                        float phaserMix = 0.35f,
                        bool phaserEnabled = false,
                        float crusherBits = 8.0f,
                        int crusherDownsample = 4,
                        float crusherMix = 0.50f,
                        bool crusherEnabled = false,
                        int filterMode = 0,
                        float filterCutoff = 1200.0f,
                        float filterResonance = 1.2f,
                        float filterMix = 0.70f,
                        bool filterEnabled = false);

    void process (juce::AudioBuffer<float>& buffer, double bpm);

private:
    void processDelay (juce::AudioBuffer<float>& buffer, int samples, double bpm);
    void processChorus (juce::AudioBuffer<float>& buffer, int samples);
    void processReverb (juce::AudioBuffer<float>& buffer, int samples);
    void processPhaser (juce::AudioBuffer<float>& buffer, int samples);
    void processCrusher (juce::AudioBuffer<float>& buffer, int samples);
    void processFilter (juce::AudioBuffer<float>& buffer, int samples);
    void processStereo (juce::AudioBuffer<float>& buffer, int samples);
    bool canSkip (bool enabled, const juce::SmoothedValue<float>& mix) const;

    double sampleRate = 48000.0;
    int channelCount = 2;
    int delayBufferSize = 0;
    int delayWrite = 0;

    juce::AudioBuffer<float> delayBuffer;
    juce::AudioBuffer<float> wetBuffer;

    juce::dsp::Chorus<float> chorus;
    juce::dsp::Reverb reverb;
    juce::dsp::StateVariableTPTFilter<float> filter;

    std::array<int, numModules> order { 0, 1, 2, 3, 4, 5 };

    juce::SmoothedValue<float> delayTimeSmoother;
    juce::SmoothedValue<float> delayFeedbackSmoother;
    juce::SmoothedValue<float> delayMixSmoother;
    juce::SmoothedValue<float> chorusMixSmoother;
    juce::SmoothedValue<float> reverbMixSmoother;
    juce::SmoothedValue<float> phaserMixSmoother;
    juce::SmoothedValue<float> crusherMixSmoother;
    juce::SmoothedValue<float> filterCutoffSmoother;
    juce::SmoothedValue<float> filterMixSmoother;
    juce::SmoothedValue<float> widthSmoother;
    juce::SmoothedValue<float> panSmoother;

    // Delay
    float delayTimeMs = 250.0f;
    float delayFeedback = 0.35f;
    float delayMix = 0.25f;
    bool delaySync = false;
    int delayDivision = 2;
    bool delayEnabled = true;

    // Chorus
    float chorusRate = 0.4f;
    float chorusDepth = 0.35f;
    float chorusMix = 0.2f;
    bool chorusEnabled = true;

    // Reverb
    float reverbSize = 0.5f;
    float reverbDamping = 0.5f;
    float reverbMix = 0.2f;
    bool reverbEnabled = true;

    // Phaser
    float phaserRate = 0.35f;
    float phaserDepth = 0.60f;
    float phaserFeedback = 0.25f;
    float phaserMix = 0.35f;
    bool phaserEnabled = false;
    float phaserPhase = 0.0f;
    std::array<std::array<float, 4>, 2> phaserZ {};
    std::array<float, 2> phaserFeedbackState {};

    // Crusher
    float crusherBits = 8.0f;
    int crusherDownsample = 4;
    float crusherMix = 0.50f;
    bool crusherEnabled = false;
    std::array<float, 2> crusherHeld {};
    int crusherCounter = 0;

    // Filter
    int filterMode = 0;
    float filterCutoff = 1200.0f;
    float filterResonance = 1.2f;
    float filterMix = 0.70f;
    bool filterEnabled = false;

    // Stereo
    float stereoWidth = 1.0f;
    float stereoPan = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (FXProcessor)
};

} // namespace soundbash
