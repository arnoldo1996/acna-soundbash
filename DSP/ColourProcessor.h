#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>

#include <array>
#include <memory>

namespace soundbash
{

/**
    Colour stage for SOUNDBASH.

    A split-band nonlinear processor:
      - the low band is saturated gently to keep weight and add harmonics
      - the high band is driven harder and mixed with a generated harmonic
        residual, which is the "harmonic exciter"
      - a wavefolder runs across the summed signal
      - a DC blocker removes offset produced by asymmetric processing

    0.5 adds selectable 2x / 4x oversampling around the nonlinear stage. The
    whole colour path (dry and wet) goes through the oversampler, so the
    reported latency is added to the plugin's STFT latency.
*/
class ColourProcessor
{
public:
    ColourProcessor() = default;
    ~ColourProcessor() = default;

    void prepare (double sampleRate, int channels, int maxBlockSize);
    void reset();

    void setOversamplingFactor (int factor);
    int getOversamplingFactor() const noexcept { return oversamplingFactor; }
    int getOversamplingLatency() const noexcept;

    void setParameters (float drive,
                        float wavefold,
                        float exciterAmount,
                        float exciterTone,
                        float mix);

    void process (juce::AudioBuffer<float>& buffer);

private:
    struct ChannelState
    {
        float lowpass = 0.0f;
        float dcInput = 0.0f;
        float dcOutput = 0.0f;
    };

    void prepareInternal (double processingRate);
    void processInternal (juce::AudioBuffer<float>& buffer);

    double baseSampleRate = 48000.0;
    double sampleRate = 48000.0;
    int channelCount = 2;
    int maxBlockSize = 512;
    int oversamplingFactor = 1;

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler2x;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampler4x;
    std::array<float*, 2> upPointers {};

    float drive = 1.0f;
    float wavefold = 0.0f;
    float exciter = 0.0f;
    float tone = 0.5f;
    float wetMix = 0.0f;
    float dcCoefficient = 0.9975f;

    juce::SmoothedValue<float> driveSmoother;
    juce::SmoothedValue<float> foldSmoother;
    juce::SmoothedValue<float> exciterSmoother;
    juce::SmoothedValue<float> toneSmoother;
    juce::SmoothedValue<float> mixSmoother;

    std::array<ChannelState, 2> state;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ColourProcessor)
};

} // namespace soundbash
