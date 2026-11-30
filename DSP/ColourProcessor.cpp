#include "ColourProcessor.h"

#include <algorithm>
#include <cmath>

namespace soundbash
{

namespace
{
    constexpr float twoPi = juce::MathConstants<float>::twoPi;
    constexpr float pi = juce::MathConstants<float>::pi;

    inline float saturate (float input, float amount) noexcept
    {
        const float drive = juce::jmax (1.0f, amount);
        return std::tanh (input * drive) / juce::jmax (1.0e-4f, std::tanh (drive));
    }
}

void ColourProcessor::prepare (double newSampleRate, int newChannelCount, int newMaxBlockSize)
{
    baseSampleRate = juce::jmax (8000.0, newSampleRate);
    channelCount = juce::jlimit (1, 2, newChannelCount);
    maxBlockSize = juce::jmax (1, newMaxBlockSize);

    oversampler2x = std::make_unique<juce::dsp::Oversampling<float>> (
        (size_t) channelCount, 1,
        juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
    oversampler2x->initProcessing ((size_t) maxBlockSize);

    oversampler4x = std::make_unique<juce::dsp::Oversampling<float>> (
        (size_t) channelCount, 2,
        juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
    oversampler4x->initProcessing ((size_t) maxBlockSize);

    prepareInternal (baseSampleRate * (double) oversamplingFactor);
}

void ColourProcessor::prepareInternal (double processingRate)
{
    sampleRate = juce::jmax (8000.0, processingRate);

    for (auto& channel : state)
        channel = {};

    if (oversampler2x != nullptr)
        oversampler2x->reset();

    if (oversampler4x != nullptr)
        oversampler4x->reset();

    driveSmoother.reset (sampleRate, 0.02);
    foldSmoother.reset (sampleRate, 0.02);
    exciterSmoother.reset (sampleRate, 0.02);
    toneSmoother.reset (sampleRate, 0.02);
    mixSmoother.reset (sampleRate, 0.02);

    driveSmoother.setCurrentAndTargetValue (drive);
    foldSmoother.setCurrentAndTargetValue (wavefold);
    exciterSmoother.setCurrentAndTargetValue (exciter);
    toneSmoother.setCurrentAndTargetValue (tone);
    mixSmoother.setCurrentAndTargetValue (wetMix);

    dcCoefficient = (float) std::exp (-2.0 * juce::MathConstants<double>::pi * 18.0 / sampleRate);
}

void ColourProcessor::reset()
{
    for (auto& channel : state)
        channel = {};

    if (oversampler2x != nullptr)
        oversampler2x->reset();

    if (oversampler4x != nullptr)
        oversampler4x->reset();

    driveSmoother.setCurrentAndTargetValue (drive);
    foldSmoother.setCurrentAndTargetValue (wavefold);
    exciterSmoother.setCurrentAndTargetValue (exciter);
    toneSmoother.setCurrentAndTargetValue (tone);
    mixSmoother.setCurrentAndTargetValue (wetMix);
}

void ColourProcessor::setOversamplingFactor (int factor)
{
    const int newFactor = factor >= 4 ? 4 : factor >= 2 ? 2 : 1;

    if (newFactor == oversamplingFactor)
        return;

    oversamplingFactor = newFactor;
    prepareInternal (baseSampleRate * (double) oversamplingFactor);
}

int ColourProcessor::getOversamplingLatency() const noexcept
{
    if (oversamplingFactor == 2 && oversampler2x != nullptr)
        return juce::roundToInt (oversampler2x->getLatencyInSamples());

    if (oversamplingFactor == 4 && oversampler4x != nullptr)
        return juce::roundToInt (oversampler4x->getLatencyInSamples());

    return 0;
}

void ColourProcessor::setParameters (float newDrive,
                                     float newWavefold,
                                     float newExciterAmount,
                                     float newExciterTone,
                                     float newMix)
{
    drive = juce::jlimit (1.0f, 20.0f, newDrive);
    wavefold = juce::jlimit (0.0f, 1.0f, newWavefold);
    exciter = juce::jlimit (0.0f, 1.0f, newExciterAmount);
    tone = juce::jlimit (0.0f, 1.0f, newExciterTone);
    wetMix = juce::jlimit (0.0f, 1.0f, newMix);

    driveSmoother.setTargetValue (drive);
    foldSmoother.setTargetValue (wavefold);
    exciterSmoother.setTargetValue (exciter);
    toneSmoother.setTargetValue (tone);
    mixSmoother.setTargetValue (wetMix);
}

void ColourProcessor::process (juce::AudioBuffer<float>& buffer)
{
    juce::ScopedNoDenormals noDenormals;

    if (channelCount <= 0 || buffer.getNumChannels() <= 0 || buffer.getNumSamples() <= 0)
        return;

    if (oversamplingFactor == 1)
    {
        processInternal (buffer);
        return;
    }

    auto* oversampler = oversamplingFactor == 4 ? oversampler4x.get() : oversampler2x.get();

    if (oversampler == nullptr)
    {
        processInternal (buffer);
        return;
    }

    juce::dsp::AudioBlock<float> block (buffer);
    auto upBlock = oversampler->processSamplesUp (block);
    const int upChannels = juce::jlimit (1, 2, (int) upBlock.getNumChannels());
    const int upSamples = (int) upBlock.getNumSamples();

    for (int ch = 0; ch < upChannels; ++ch)
        upPointers[(size_t) ch] = upBlock.getChannelPointer ((size_t) ch);

    juce::AudioBuffer<float> upBuffer (upPointers.data(), upChannels, 0, upSamples);
    processInternal (upBuffer);
    oversampler->processSamplesDown (block);
}

void ColourProcessor::processInternal (juce::AudioBuffer<float>& buffer)
{
    const int activeChannels = juce::jmin (channelCount, buffer.getNumChannels());
    const int samples = buffer.getNumSamples();

    if (activeChannels <= 0 || samples <= 0)
        return;

    for (int i = 0; i < samples; ++i)
    {
        const float driveValue = driveSmoother.getNextValue();
        const float foldValue = foldSmoother.getNextValue();
        const float exciterValue = exciterSmoother.getNextValue();
        const float toneValue = toneSmoother.getNextValue();
        const float mixValue = mixSmoother.getNextValue();

        const float lowDrive = 1.0f + (driveValue - 1.0f) * 0.35f;
        const float highDrive = 1.0f + (driveValue - 1.0f) * (0.60f + toneValue * 1.60f)
                                + exciterValue * 6.0f;

        const float crossoverHz = 350.0f * std::pow (2.0f, toneValue * 5.0f);
        const float lowpassCoefficient = 1.0f - std::exp (-twoPi * crossoverHz / (float) sampleRate);

        for (int ch = 0; ch < activeChannels; ++ch)
        {
            auto& channelState = state[(size_t) ch];
            const float dry = buffer.getSample (ch, i);

            channelState.lowpass += lowpassCoefficient * (dry - channelState.lowpass);
            const float low = channelState.lowpass;
            const float high = dry - low;

            const float saturatedLow = saturate (low, lowDrive);
            const float saturatedHigh = saturate (high, highDrive);
            const float harmonicResidual = saturatedHigh - high;

            float coloured = saturatedLow + high + harmonicResidual * (0.60f + exciterValue * 1.40f);

            if (foldValue > 0.001f)
            {
                const float foldAmount = 1.0f + foldValue * 7.0f;
                const float folded = std::sin (juce::jlimit (-2.0f, 2.0f, coloured)
                                               * foldAmount * pi * 0.5f);
                coloured = coloured * (1.0f - foldValue) + folded * foldValue;
            }

            const float dcBlocked = coloured - channelState.dcInput + dcCoefficient * channelState.dcOutput;
            channelState.dcInput = coloured;
            channelState.dcOutput = dcBlocked;

            float output = dry * (1.0f - mixValue) + dcBlocked * mixValue;

            if (! std::isfinite (output))
            {
                output = 0.0f;
                channelState = {};
            }

            buffer.setSample (ch, i, output);
        }
    }
}

} // namespace soundbash
