#include "GranularEngine.h"

#include <algorithm>
#include <cmath>

namespace soundbash
{

void GranularEngine::prepare (double sampleRate, int, int channels)
{
    sr = juce::jmax (8000.0, sampleRate);
    channelCount = juce::jlimit (1, maxChannels, channels);
    bufferSize = juce::jmax (16384, (int) std::ceil (sr * captureSeconds));

    capture.setSize (channelCount, bufferSize);
    capture.clear();

    mixSmoother.reset (sr, 0.02);
    reset();
}

void GranularEngine::reset()
{
    writeHead = 0;
    spawnPhase = 0.0;
    pitchBendSemitones = 0.0f;
    voiceAgeCounter = 0;

    for (auto& grain : grains)
        grain = {};

    for (auto& voice : voices)
        voice = {};

    capture.clear();
    mixSmoother.setCurrentAndTargetValue (wetMix);
}

void GranularEngine::setSample (std::shared_ptr<const juce::AudioBuffer<float>> newSample,
                                double sourceRate)
{
    const juce::SpinLock::ScopedLockType lock (sampleLock);

    if (newSample == nullptr)
    {
        pendingSample.reset();
        pendingSampleClear.store (true, std::memory_order_relaxed);
        sampleAvailable.store (false, std::memory_order_relaxed);
        return;
    }

    pendingSample = std::move (newSample);
    pendingSourceSampleRate = sourceRate > 0.0 ? sourceRate : sr;
    pendingSampleClear.store (false, std::memory_order_relaxed);
    sampleAvailable.store (true, std::memory_order_relaxed);
}

void GranularEngine::setParameters (float newGrainMilliseconds,
                                    float newDensity,
                                    float newPosition,
                                    float newPitchSemitones,
                                    float newSpray,
                                    float newReverseProbability,
                                    float newMix)
{
    grainMilliseconds = juce::jlimit (5.0f, 500.0f, newGrainMilliseconds);
    density = juce::jlimit (1.0f, 80.0f, newDensity);
    position = juce::jlimit (0.0f, 1.0f, newPosition);
    pitchSemitones = juce::jlimit (-36.0f, 36.0f, newPitchSemitones);
    spray = juce::jlimit (0.0f, 1.0f, newSpray);
    reverseProbability = juce::jlimit (0.0f, 1.0f, newReverseProbability);
    wetMix = juce::jlimit (0.0f, 1.0f, newMix);

    mixSmoother.setTargetValue (wetMix);
}

void GranularEngine::setPitchBend (float normalisedBend)
{
    pitchBendSemitones = juce::jlimit (-1.0f, 1.0f, normalisedBend) * 2.0f;
}

void GranularEngine::setVoiceCount (int count)
{
    voiceCount = juce::jlimit (1, maxVoices, count);

    for (int i = voiceCount; i < maxVoices; ++i)
        voices[(size_t) i] = {};
}

void GranularEngine::noteOn (int midiNote, float velocity)
{
    const float clampedVelocity = juce::jlimit (0.0f, 1.0f, velocity);

    for (int i = 0; i < voiceCount; ++i)
    {
        if (voices[(size_t) i].active && voices[(size_t) i].note == midiNote)
        {
            voices[(size_t) i].velocity = clampedVelocity;
            voices[(size_t) i].age = ++voiceAgeCounter;
            return;
        }
    }

    int target = -1;
    int oldest = 0;

    for (int i = 0; i < voiceCount; ++i)
    {
        if (! voices[(size_t) i].active)
        {
            target = i;
            break;
        }

        if (voices[(size_t) i].age < voices[(size_t) oldest].age)
            oldest = i;
    }

    if (target < 0)
        target = oldest;

    voices[(size_t) target] = { midiNote, clampedVelocity, ++voiceAgeCounter, true };
}

void GranularEngine::noteOff (int midiNote)
{
    for (int i = 0; i < voiceCount; ++i)
    {
        if (voices[(size_t) i].active && voices[(size_t) i].note == midiNote)
            voices[(size_t) i] = {};
    }
}

void GranularEngine::allNotesOff()
{
    for (auto& voice : voices)
        voice = {};

    voiceAgeCounter = 0;
}

float GranularEngine::readSample (const juce::AudioBuffer<float>& source,
                                  int channelIndex,
                                  double samplePosition) const
{
    const int sourceChannels = source.getNumChannels();
    const int sourceLength = source.getNumSamples();

    if (sourceChannels <= 0 || sourceLength < 2)
        return 0.0f;

    double wrappedPosition = std::fmod (samplePosition, (double) sourceLength);
    if (wrappedPosition < 0.0)
        wrappedPosition += (double) sourceLength;

    const int index0 = (int) wrappedPosition;
    const int index1 = (index0 + 1) % sourceLength;
    const float fraction = (float) (wrappedPosition - (double) index0);
    const int readChannel = juce::jmin (channelIndex, sourceChannels - 1);
    const auto* data = source.getReadPointer (readChannel);

    return data[index0] + fraction * (data[index1] - data[index0]);
}

void GranularEngine::spawnGrain()
{
    auto grain = std::find_if (grains.begin(), grains.end(), [] (const Grain& candidate)
    {
        return ! candidate.active;
    });

    if (grain == grains.end())
        return;

    const bool useLoadedSample = activeSample != nullptr && activeSample->getNumSamples() > 1;

    int activeVoice = -1;
    int activeVoiceCount = 0;

    for (int i = 0; i < voiceCount; ++i)
        if (voices[(size_t) i].active)
            ++activeVoiceCount;

    if (useLoadedSample && activeVoiceCount == 0)
        return;

    if (activeVoiceCount > 0)
    {
        int pick = random.nextInt (activeVoiceCount);

        for (int i = 0; i < voiceCount; ++i)
        {
            if (! voices[(size_t) i].active)
                continue;

            if (pick == 0)
            {
                activeVoice = i;
                break;
            }

            --pick;
        }
    }

    const int note = activeVoice >= 0 ? voices[(size_t) activeVoice].note : -1;
    const float velocity = activeVoice >= 0 ? voices[(size_t) activeVoice].velocity : 1.0f;

    grain->age = 0;
    grain->length = juce::jmax (16, (int) (sr * grainMilliseconds * 0.001));
    grain->amplitude = juce::jmax (0.01f, velocity);
    grain->active = true;

    const float noteOffset = note >= 0 ? (float) (note - 60) : 0.0f;
    const double semitones = (double) pitchSemitones + (double) noteOffset + (double) pitchBendSemitones;
    const double sourceRateRatio = useLoadedSample
        ? (sourceSampleRate / sr)
        : 1.0;

    const double direction = random.nextFloat() < reverseProbability ? -1.0 : 1.0;
    grain->increment = std::pow (2.0, semitones / 12.0) * sourceRateRatio * direction;

    if (useLoadedSample)
    {
        const int length = activeSample->getNumSamples();
        const double base = (double) position * (double) (length - 1);
        const double jitter = (random.nextFloat() * 2.0 - 1.0) * (double) spray * (double) length * 0.25;
        grain->position = base + jitter;
    }
    else
    {
        const double historyLength = juce::jmin ((double) bufferSize - 1.0, sr * 2.0);
        const double windowStart = (double) writeHead - historyLength;
        const double base = windowStart + (double) position * historyLength;
        const double jitter = (random.nextFloat() * 2.0 - 1.0) * (double) spray * historyLength * 0.35;
        grain->position = base + jitter;
    }
}

void GranularEngine::process (juce::AudioBuffer<float>& audio)
{
    if (bufferSize <= 0 || capture.getNumSamples() <= 0 || audio.getNumChannels() <= 0)
        return;

    {
        const juce::SpinLock::ScopedTryLockType lock (sampleLock);

        if (lock.isLocked())
        {
            if (pendingSampleClear.load (std::memory_order_relaxed))
            {
                activeSample.reset();
                pendingSampleClear.store (false, std::memory_order_relaxed);
            }
            else if (pendingSample != nullptr)
            {
                activeSample = std::move (pendingSample);
                sourceSampleRate = pendingSourceSampleRate;
                pendingSample.reset();
            }
        }
    }

    const int activeChannels = juce::jmin (channelCount, audio.getNumChannels());
    const int samples = audio.getNumSamples();

    if (activeChannels <= 0 || samples <= 0)
        return;

    const double grainSeconds = (double) grainMilliseconds * 0.001;
    const double expectedOverlap = juce::jmax (1.0, (double) density * grainSeconds);
    const float overlapNormalisation = (float) (1.0 / std::sqrt (expectedOverlap));

    mixSmoother.setTargetValue (wetMix);

    for (int i = 0; i < samples; ++i)
    {
        for (int ch = 0; ch < activeChannels; ++ch)
            capture.setSample (ch, writeHead, audio.getSample (ch, i));

        writeHead = (writeHead + 1) % bufferSize;

        spawnPhase += (double) density / sr;
        if (spawnPhase >= 1.0)
        {
            spawnPhase -= 1.0;
            spawnGrain();
        }

        std::array<float, maxChannels> wet {};
        const auto& source = (activeSample != nullptr && activeSample->getNumSamples() > 1)
            ? *activeSample
            : capture;

        for (auto& grain : grains)
        {
            if (! grain.active)
                continue;

            const float phase = (float) grain.age / (float) grain.length;
            const float envelope = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * phase);

            for (int ch = 0; ch < activeChannels; ++ch)
                wet[(size_t) ch] += readSample (source, ch, grain.position) * envelope * grain.amplitude;

            grain.position += grain.increment;
            if (++grain.age >= grain.length)
                grain.active = false;
        }

        const float mix = mixSmoother.getNextValue();

        for (int ch = 0; ch < activeChannels; ++ch)
        {
            const float dry = audio.getSample (ch, i);
            const float granular = wet[(size_t) ch] * overlapNormalisation;
            audio.setSample (ch, i, dry * (1.0f - mix) + granular * mix);
        }
    }
}

bool GranularEngine::hasSample() const noexcept
{
    return sampleAvailable.load (std::memory_order_relaxed);
}

} // namespace soundbash
