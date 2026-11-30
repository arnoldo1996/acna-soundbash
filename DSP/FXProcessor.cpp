#include "FXProcessor.h"

#include <algorithm>
#include <cmath>

namespace soundbash
{

namespace
{
    constexpr float pi = juce::MathConstants<float>::pi;
    constexpr float twoPi = juce::MathConstants<float>::twoPi;
    constexpr float rootTwo = 1.41421356237f;

    bool isPermutation (const std::array<int, FXProcessor::numModules>& candidate)
    {
        std::array<bool, FXProcessor::numModules> seen {};

        for (int value : candidate)
        {
            if (value < 0 || value >= FXProcessor::numModules || seen[(size_t) value])
                return false;

            seen[(size_t) value] = true;
        }

        return true;
    }
}

void FXProcessor::prepare (double newSampleRate, int maxBlockSize, int channels)
{
    sampleRate = juce::jmax (8000.0, newSampleRate);
    channelCount = juce::jlimit (1, 2, channels);
    delayBufferSize = (int) (sampleRate * 2.0) + 4;

    delayBuffer.setSize (channelCount, delayBufferSize);
    wetBuffer.setSize (channelCount, juce::jmax (1, maxBlockSize));

    juce::dsp::ProcessSpec spec
    {
        sampleRate,
        (juce::uint32) juce::jmax (1, maxBlockSize),
        (juce::uint32) channelCount
    };

    chorus.prepare (spec);
    chorus.setCentreDelay (7.0f);
    chorus.setFeedback (0.0f);
    chorus.setMix (1.0f);

    reverb.prepare (spec);
    filter.prepare (spec);

    delayTimeSmoother.reset (sampleRate, 0.08);
    delayFeedbackSmoother.reset (sampleRate, 0.02);
    delayMixSmoother.reset (sampleRate, 0.02);
    chorusMixSmoother.reset (sampleRate, 0.02);
    reverbMixSmoother.reset (sampleRate, 0.02);
    phaserMixSmoother.reset (sampleRate, 0.02);
    crusherMixSmoother.reset (sampleRate, 0.02);
    filterCutoffSmoother.reset (sampleRate, 0.06);
    filterMixSmoother.reset (sampleRate, 0.02);
    widthSmoother.reset (sampleRate, 0.02);
    panSmoother.reset (sampleRate, 0.02);

    reset();
}

void FXProcessor::reset()
{
    delayBuffer.clear();
    wetBuffer.clear();
    delayWrite = 0;

    chorus.reset();
    reverb.reset();
    filter.reset();

    for (auto& channel : phaserZ)
        channel.fill (0.0f);

    phaserFeedbackState.fill (0.0f);
    phaserPhase = 0.0f;

    crusherHeld.fill (0.0f);
    crusherCounter = 0;

    delayTimeSmoother.setCurrentAndTargetValue (delayTimeMs * 0.001f);
    delayFeedbackSmoother.setCurrentAndTargetValue (delayFeedback);
    delayMixSmoother.setCurrentAndTargetValue (delayMix);
    chorusMixSmoother.setCurrentAndTargetValue (chorusMix);
    reverbMixSmoother.setCurrentAndTargetValue (reverbMix);
    phaserMixSmoother.setCurrentAndTargetValue (phaserMix);
    crusherMixSmoother.setCurrentAndTargetValue (crusherMix);
    filterCutoffSmoother.setCurrentAndTargetValue (filterCutoff);
    filterMixSmoother.setCurrentAndTargetValue (filterMix);
    widthSmoother.setCurrentAndTargetValue (stereoWidth);
    panSmoother.setCurrentAndTargetValue (stereoPan);
}

void FXProcessor::setOrder (const std::array<int, numModules>& newOrder)
{
    if (isPermutation (newOrder))
        order = newOrder;
}

void FXProcessor::setParameters (float newDelayTimeMs,
                                 float newDelayFeedback,
                                 float newDelayMix,
                                 bool newDelaySync,
                                 int newDelayDivision,
                                 float newChorusRate,
                                 float newChorusDepth,
                                 float newChorusMix,
                                 float newReverbSize,
                                 float newReverbDamping,
                                 float newReverbMix,
                                 float newStereoWidth,
                                 float newStereoPan,
                                 bool newDelayEnabled,
                                 bool newChorusEnabled,
                                 bool newReverbEnabled,
                                 float newPhaserRate,
                                 float newPhaserDepth,
                                 float newPhaserFeedback,
                                 float newPhaserMix,
                                 bool newPhaserEnabled,
                                 float newCrusherBits,
                                 int newCrusherDownsample,
                                 float newCrusherMix,
                                 bool newCrusherEnabled,
                                 int newFilterMode,
                                 float newFilterCutoff,
                                 float newFilterResonance,
                                 float newFilterMix,
                                 bool newFilterEnabled)
{
    delayTimeMs = juce::jlimit (1.0f, 2000.0f, newDelayTimeMs);
    delayFeedback = juce::jlimit (0.0f, 0.95f, newDelayFeedback);
    delayMix = juce::jlimit (0.0f, 1.0f, newDelayMix);
    delaySync = newDelaySync;
    delayDivision = juce::jlimit (0, 5, newDelayDivision);

    chorusRate = juce::jlimit (0.01f, 10.0f, newChorusRate);
    chorusDepth = juce::jlimit (0.0f, 1.0f, newChorusDepth);
    chorusMix = juce::jlimit (0.0f, 1.0f, newChorusMix);

    reverbSize = juce::jlimit (0.0f, 1.0f, newReverbSize);
    reverbDamping = juce::jlimit (0.0f, 1.0f, newReverbDamping);
    reverbMix = juce::jlimit (0.0f, 1.0f, newReverbMix);

    phaserRate = juce::jlimit (0.01f, 8.0f, newPhaserRate);
    phaserDepth = juce::jlimit (0.0f, 1.0f, newPhaserDepth);
    phaserFeedback = juce::jlimit (0.0f, 0.90f, newPhaserFeedback);
    phaserMix = juce::jlimit (0.0f, 1.0f, newPhaserMix);

    crusherBits = juce::jlimit (1.0f, 16.0f, newCrusherBits);
    crusherDownsample = juce::jlimit (1, 64, newCrusherDownsample);
    crusherMix = juce::jlimit (0.0f, 1.0f, newCrusherMix);

    filterMode = juce::jlimit (0, 2, newFilterMode);
    filterCutoff = juce::jlimit (20.0f, 20000.0f, newFilterCutoff);
    filterResonance = juce::jlimit (0.1f, 8.0f, newFilterResonance);
    filterMix = juce::jlimit (0.0f, 1.0f, newFilterMix);

    stereoWidth = juce::jlimit (0.0f, 2.0f, newStereoWidth);
    stereoPan = juce::jlimit (-1.0f, 1.0f, newStereoPan);

    delayEnabled = newDelayEnabled;
    chorusEnabled = newChorusEnabled;
    reverbEnabled = newReverbEnabled;
    phaserEnabled = newPhaserEnabled;
    crusherEnabled = newCrusherEnabled;
    filterEnabled = newFilterEnabled;

    delayFeedbackSmoother.setTargetValue (delayFeedback);
    delayMixSmoother.setTargetValue (delayEnabled ? delayMix : 0.0f);
    chorusMixSmoother.setTargetValue (chorusEnabled ? chorusMix : 0.0f);
    reverbMixSmoother.setTargetValue (reverbEnabled ? reverbMix : 0.0f);
    phaserMixSmoother.setTargetValue (phaserEnabled ? phaserMix : 0.0f);
    crusherMixSmoother.setTargetValue (crusherEnabled ? crusherMix : 0.0f);
    filterCutoffSmoother.setTargetValue (filterCutoff);
    filterMixSmoother.setTargetValue (filterEnabled ? filterMix : 0.0f);
    widthSmoother.setTargetValue (stereoWidth);
    panSmoother.setTargetValue (stereoPan);

    chorus.setRate (chorusRate);
    chorus.setDepth (chorusDepth);

    reverb.setParameters ({
        reverbSize,
        reverbDamping,
        1.0f,
        0.0f,
        1.0f,
        0.0f
    });
}

bool FXProcessor::canSkip (bool enabled, const juce::SmoothedValue<float>& mix) const
{
    return ! enabled && ! mix.isSmoothing() && mix.getCurrentValue() < 1.0e-5f;
}

void FXProcessor::process (juce::AudioBuffer<float>& buffer, double bpm)
{
    const int activeChannels = juce::jmin (channelCount, buffer.getNumChannels());
    const int samples = buffer.getNumSamples();

    if (activeChannels <= 0 || samples <= 0 || delayBufferSize <= 0)
        return;

    for (int module : order)
    {
        switch (module)
        {
            case delayModule:  processDelay (buffer, samples, bpm); break;
            case chorusModule: processChorus (buffer, samples); break;
            case reverbModule: processReverb (buffer, samples); break;
            case phaserModule: processPhaser (buffer, samples); break;
            case crusherModule: processCrusher (buffer, samples); break;
            case filterModule: processFilter (buffer, samples); break;
            default: break;
        }
    }

    processStereo (buffer, samples);
}

void FXProcessor::processDelay (juce::AudioBuffer<float>& buffer, int samples, double bpm)
{
    if (canSkip (delayEnabled, delayMixSmoother))
        return;

    const int activeChannels = juce::jmin (channelCount, buffer.getNumChannels());
    static constexpr float beats[6] = { 4.0f, 2.0f, 1.0f, 0.5f, 0.25f, 0.125f };
    const double tempo = bpm > 20.0 ? bpm : 120.0;

    float delaySeconds = delayTimeMs * 0.001f;

    if (delaySync)
        delaySeconds = (float) (60.0 / tempo) * beats[(size_t) juce::jlimit (0, 5, delayDivision)];

    delaySeconds = juce::jlimit (0.001f,
                                 (float) (delayBufferSize - 4) / (float) sampleRate,
                                 delaySeconds);
    delayTimeSmoother.setTargetValue (delaySeconds);

    for (int i = 0; i < samples; ++i)
    {
        const float delaySamples = juce::jlimit (1.0f, (float) (delayBufferSize - 4),
                                                  delayTimeSmoother.getNextValue()
                                                      * (float) sampleRate);
        const int wholeDelay = (int) delaySamples;
        const float fraction = delaySamples - (float) wholeDelay;
        const float feedback = delayFeedbackSmoother.getNextValue();
        const float mix = delayMixSmoother.getNextValue();

        for (int ch = 0; ch < activeChannels; ++ch)
        {
            const float dry = buffer.getSample (ch, i);

            int readIndex = delayWrite - wholeDelay;
            while (readIndex < 0)
                readIndex += delayBufferSize;

            int previousIndex = readIndex - 1;
            if (previousIndex < 0)
                previousIndex += delayBufferSize;

            const float current = delayBuffer.getSample (ch, readIndex);
            const float previous = delayBuffer.getSample (ch, previousIndex);
            const float delayed = current + fraction * (previous - current);

            delayBuffer.setSample (ch, delayWrite, dry + delayed * feedback);
            buffer.setSample (ch, i, dry * (1.0f - mix) + delayed * mix);
        }

        delayWrite = (delayWrite + 1) % delayBufferSize;
    }
}

void FXProcessor::processChorus (juce::AudioBuffer<float>& buffer, int samples)
{
    if (canSkip (chorusEnabled, chorusMixSmoother)
        || wetBuffer.getNumSamples() < samples)
        return;

    const int activeChannels = juce::jmin (channelCount, buffer.getNumChannels());

    for (int ch = 0; ch < activeChannels; ++ch)
        wetBuffer.copyFrom (ch, 0, buffer, ch, 0, samples);

    juce::dsp::AudioBlock<float> wetBlock (wetBuffer.getArrayOfWritePointers(),
                                           (size_t) activeChannels, 0, (size_t) samples);
    juce::dsp::ProcessContextReplacing<float> context (wetBlock);
    chorus.process (context);

    for (int i = 0; i < samples; ++i)
    {
        const float mix = chorusMixSmoother.getNextValue();

        for (int ch = 0; ch < activeChannels; ++ch)
        {
            const float dry = buffer.getSample (ch, i);
            const float wet = wetBuffer.getSample (ch, i);
            buffer.setSample (ch, i, dry * (1.0f - mix) + wet * mix);
        }
    }
}

void FXProcessor::processReverb (juce::AudioBuffer<float>& buffer, int samples)
{
    if (canSkip (reverbEnabled, reverbMixSmoother)
        || wetBuffer.getNumSamples() < samples)
        return;

    const int activeChannels = juce::jmin (channelCount, buffer.getNumChannels());

    for (int ch = 0; ch < activeChannels; ++ch)
        wetBuffer.copyFrom (ch, 0, buffer, ch, 0, samples);

    juce::dsp::AudioBlock<float> wetBlock (wetBuffer.getArrayOfWritePointers(),
                                           (size_t) activeChannels, 0, (size_t) samples);
    juce::dsp::ProcessContextReplacing<float> context (wetBlock);
    reverb.process (context);

    for (int i = 0; i < samples; ++i)
    {
        const float mix = reverbMixSmoother.getNextValue();

        for (int ch = 0; ch < activeChannels; ++ch)
        {
            const float dry = buffer.getSample (ch, i);
            const float wet = wetBuffer.getSample (ch, i);
            buffer.setSample (ch, i, dry * (1.0f - mix) + wet * mix);
        }
    }
}

void FXProcessor::processPhaser (juce::AudioBuffer<float>& buffer, int samples)
{
    if (canSkip (phaserEnabled, phaserMixSmoother))
        return;

    const int activeChannels = juce::jmin (channelCount, buffer.getNumChannels());
    const float phaseIncrement = phaserRate / (float) sampleRate;

    for (int i = 0; i < samples; ++i)
    {
        const float lfo = 0.5f - 0.5f * std::cos (twoPi * phaserPhase);
        phaserPhase += phaseIncrement;

        if (phaserPhase >= 1.0f)
            phaserPhase -= std::floor (phaserPhase);

        const float coefficient = juce::jlimit (0.02f, 0.95f,
                                                0.05f + 0.90f * phaserDepth * lfo);
        const float mix = phaserMixSmoother.getNextValue();

        for (int ch = 0; ch < activeChannels; ++ch)
        {
            const float dry = buffer.getSample (ch, i);
            float value = dry + phaserFeedbackState[(size_t) ch] * phaserFeedback;

            for (int stage = 0; stage < 4; ++stage)
            {
                auto& state = phaserZ[(size_t) ch][(size_t) stage];
                const float output = -coefficient * value + state;
                state = value + coefficient * output;
                value = output;
            }

            phaserFeedbackState[(size_t) ch] = juce::jlimit (-4.0f, 4.0f, value);
            buffer.setSample (ch, i, dry * (1.0f - mix) + value * mix);
        }
    }
}

void FXProcessor::processCrusher (juce::AudioBuffer<float>& buffer, int samples)
{
    if (canSkip (crusherEnabled, crusherMixSmoother))
        return;

    const int activeChannels = juce::jmin (channelCount, buffer.getNumChannels());
    const float levels = std::pow (2.0f, juce::jlimit (1.0f, 15.9f, crusherBits) - 1.0f);

    for (int i = 0; i < samples; ++i)
    {
        if (crusherCounter <= 0)
        {
            for (int ch = 0; ch < activeChannels; ++ch)
            {
                const float dry = buffer.getSample (ch, i);
                crusherHeld[(size_t) ch] = std::round (dry * levels) / levels;
            }

            crusherCounter = crusherDownsample;
        }

        --crusherCounter;
        const float mix = crusherMixSmoother.getNextValue();

        for (int ch = 0; ch < activeChannels; ++ch)
        {
            const float dry = buffer.getSample (ch, i);
            const float wet = crusherHeld[(size_t) ch];
            buffer.setSample (ch, i, dry * (1.0f - mix) + wet * mix);
        }
    }
}

void FXProcessor::processFilter (juce::AudioBuffer<float>& buffer, int samples)
{
    if (canSkip (filterEnabled, filterMixSmoother)
        || wetBuffer.getNumSamples() < samples)
        return;

    const int activeChannels = juce::jmin (channelCount, buffer.getNumChannels());

    for (int ch = 0; ch < activeChannels; ++ch)
        wetBuffer.copyFrom (ch, 0, buffer, ch, 0, samples);

    filter.setType (filterMode == 1 ? juce::dsp::StateVariableTPTFilterType::bandpass
                     : filterMode == 2 ? juce::dsp::StateVariableTPTFilterType::highpass
                                       : juce::dsp::StateVariableTPTFilterType::lowpass);
    filter.setCutoffFrequency (juce::jlimit (20.0f,
                                             (float) sampleRate * 0.45f,
                                             filterCutoffSmoother.skip (samples)));
    filter.setResonance (filterResonance);

    juce::dsp::AudioBlock<float> wetBlock (wetBuffer.getArrayOfWritePointers(),
                                           (size_t) activeChannels, 0, (size_t) samples);
    juce::dsp::ProcessContextReplacing<float> context (wetBlock);
    filter.process (context);

    for (int i = 0; i < samples; ++i)
    {
        const float mix = filterMixSmoother.getNextValue();

        for (int ch = 0; ch < activeChannels; ++ch)
        {
            const float dry = buffer.getSample (ch, i);
            const float wet = wetBuffer.getSample (ch, i);
            buffer.setSample (ch, i, dry * (1.0f - mix) + wet * mix);
        }
    }
}

void FXProcessor::processStereo (juce::AudioBuffer<float>& buffer, int samples)
{
    const int activeChannels = juce::jmin (channelCount, buffer.getNumChannels());

    if (activeChannels < 2)
        return;

    for (int i = 0; i < samples; ++i)
    {
        const float width = widthSmoother.getNextValue();
        const float pan = panSmoother.getNextValue();

        const float left = buffer.getSample (0, i);
        const float right = buffer.getSample (1, i);
        const float mid = 0.5f * (left + right);
        const float side = 0.5f * (left - right) * width;

        const float panLeft = std::cos ((pan + 1.0f) * pi * 0.25f) * rootTwo;
        const float panRight = std::sin ((pan + 1.0f) * pi * 0.25f) * rootTwo;

        buffer.setSample (0, i, (mid + side) * panLeft);
        buffer.setSample (1, i, (mid - side) * panRight);
    }
}

} // namespace soundbash
