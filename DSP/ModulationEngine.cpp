#include "ModulationEngine.h"

#include <algorithm>
#include <cmath>

namespace soundbash
{

namespace
{
    constexpr float twoPi = juce::MathConstants<float>::twoPi;
    constexpr double syncMultipliers[6] = { 0.25, 0.5, 1.0, 2.0, 4.0, 8.0 };
    constexpr double stepsPerBeat[4] = { 1.0, 2.0, 4.0, 8.0 };
}

ModulationEngine::ModulationEngine()
{
    for (auto& value : sourceValues)
        value.store (0.0f, std::memory_order_relaxed);

    for (auto& value : offsets)
        value.store (0.0f, std::memory_order_relaxed);

    for (auto& value : destinationDepths)
        value.store (0.0f, std::memory_order_relaxed);

    for (auto& value : destinationSources)
        value.store (-1, std::memory_order_relaxed);

    for (auto& value : lfoPhaseDisplay)
        value.store (0.0f, std::memory_order_relaxed);

    for (auto& value : stepDisplayValues)
        value.store (0.0f, std::memory_order_relaxed);
}

void ModulationEngine::prepare (double newSampleRate)
{
    sampleRate = juce::jmax (8000.0, newSampleRate);

    for (auto& envelope : envelopes)
        envelope.setSampleRate (sampleRate);

    reset();
}

void ModulationEngine::reset()
{
    lfoPhases.fill (0.0);
    stepPhase = 0.0;
    currentStep = 0;
    previousStep = -1;
    stepRandomValue = 0.0f;
    stepSmoothed = 0.0f;
    randomPhase = 0.0;
    randomTarget = 0.0f;
    randomSmoothed = 0.0f;

    for (auto& envelope : envelopes)
        envelope.reset();

    for (int i = 0; i < 2; ++i)
    {
        lfoSampleAndHold[(size_t) i] = random.nextFloat() * 2.0f - 1.0f;
        lfoValues[(size_t) i] = 0.0f;
    }

    for (auto& value : sourceValues)
        value.store (0.0f, std::memory_order_relaxed);

    for (auto& value : offsets)
        value.store (0.0f, std::memory_order_relaxed);

    for (auto& value : destinationDepths)
        value.store (0.0f, std::memory_order_relaxed);

    for (auto& value : destinationSources)
        value.store (-1, std::memory_order_relaxed);

    for (auto& value : lfoPhaseDisplay)
        value.store (0.0f, std::memory_order_relaxed);

    for (int i = 0; i < numSteps; ++i)
        stepDisplayValues[(size_t) i].store (parameters.step.values[(size_t) i],
                                             std::memory_order_relaxed);

    currentStepDisplay.store (0, std::memory_order_relaxed);
}

void ModulationEngine::setParameters (const Parameters& newParameters)
{
    const juce::SpinLock::ScopedTryLockType lock (updateLock);

    if (! lock.isLocked())
        return;

    parameters = newParameters;

    for (int i = 0; i < 2; ++i)
    {
        auto& lfo = parameters.lfo[(size_t) i];
        lfo.rateHz = juce::jlimit (0.01f, 20.0f, lfo.rateHz);
        lfo.shape = juce::jlimit (0, 4, lfo.shape);
        lfo.depth = juce::jlimit (0.0f, 1.0f, lfo.depth);
        lfo.phase = juce::jlimit (0.0f, 1.0f, lfo.phase);
        lfo.division = juce::jlimit (0, 5, lfo.division);

        auto& env = parameters.envelopes[(size_t) i];
        env.attackMs = juce::jlimit (1.0f, 5000.0f, env.attackMs);
        env.decayMs = juce::jlimit (1.0f, 5000.0f, env.decayMs);
        env.sustain = juce::jlimit (0.0f, 1.0f, env.sustain);
        env.releaseMs = juce::jlimit (1.0f, 5000.0f, env.releaseMs);

        envelopes[(size_t) i].setParameters ({
            env.attackMs * 0.001f,
            env.decayMs * 0.001f,
            env.sustain,
            env.releaseMs * 0.001f
        });
    }

    parameters.step.rate = juce::jlimit (0, 3, parameters.step.rate);
    parameters.step.swing = juce::jlimit (0.0f, 1.0f, parameters.step.swing);
    parameters.step.random = juce::jlimit (0.0f, 1.0f, parameters.step.random);
    parameters.step.gate = juce::jlimit (0.02f, 1.0f, parameters.step.gate);
    parameters.randomRate = juce::jlimit (0.05f, 20.0f, parameters.randomRate);
    parameters.randomSmooth = juce::jlimit (0.0f, 1.0f, parameters.randomSmooth);
    parameters.xyX = juce::jlimit (0.0f, 1.0f, parameters.xyX);
    parameters.xyY = juce::jlimit (0.0f, 1.0f, parameters.xyY);

    for (int i = 0; i < numSteps; ++i)
        stepDisplayValues[(size_t) i].store (parameters.step.values[(size_t) i],
                                             std::memory_order_relaxed);
}

void ModulationEngine::noteOn (int, float)
{
    const juce::SpinLock::ScopedLockType lock (updateLock);

    for (auto& envelope : envelopes)
        envelope.noteOn();
}

void ModulationEngine::noteOff (int)
{
    const juce::SpinLock::ScopedLockType lock (updateLock);

    for (auto& envelope : envelopes)
        envelope.noteOff();
}

void ModulationEngine::allNotesOff()
{
    const juce::SpinLock::ScopedLockType lock (updateLock);

    for (auto& envelope : envelopes)
        envelope.reset();
}

float ModulationEngine::shapeValue (int shape, float phase, float sampleAndHold) noexcept
{
    switch (shape)
    {
        case 1: return 1.0f - 4.0f * std::abs (phase - 0.5f);          // triangle
        case 2: return 2.0f * phase - 1.0f;                             // saw
        case 3: return phase < 0.5f ? 1.0f : -1.0f;                     // square
        case 4: return sampleAndHold;                                   // S&H
        case 0:
        default: return std::sin (twoPi * phase);                       // sine
    }
}

void ModulationEngine::update (int numSamples, double bpm)
{
    // The audio thread and the idle UI pump can both call update(); a try-lock
    // keeps the shared phase/envelope state consistent without blocking audio.
    const juce::SpinLock::ScopedTryLockType lock (updateLock);

    if (! lock.isLocked())
        return;

    const double seconds = sampleRate > 0.0 ? (double) numSamples / sampleRate : 0.0;
    const double tempo = bpm > 1.0 ? bpm : 120.0;

    // ---------------------------------------------------------------
    // LFOs
    // ---------------------------------------------------------------
    for (int i = 0; i < 2; ++i)
    {
        const auto& lfo = parameters.lfo[(size_t) i];
        double rate = (double) lfo.rateHz;

        if (lfo.sync)
            rate = (tempo / 60.0) * syncMultipliers[(size_t) juce::jlimit (0, 5, lfo.division)];

        lfoPhases[(size_t) i] += rate * seconds;

        if (lfoPhases[(size_t) i] >= 1.0)
        {
            lfoPhases[(size_t) i] -= std::floor (lfoPhases[(size_t) i]);
            lfoSampleAndHold[(size_t) i] = random.nextFloat() * 2.0f - 1.0f;
        }

        const float phase = (float) std::fmod (lfoPhases[(size_t) i] + (double) lfo.phase, 1.0);
        float value = shapeValue (lfo.shape, phase, lfoSampleAndHold[(size_t) i]) * lfo.depth;

        if (! parameters.enabled[(size_t) (lfo1 + i)])
            value = 0.0f;

        lfoValues[(size_t) i] = value;
        sourceValues[(size_t) (lfo1 + i)].store (value, std::memory_order_relaxed);
        lfoPhaseDisplay[(size_t) i].store ((float) lfoPhases[(size_t) i],
                                           std::memory_order_relaxed);
    }

    // ---------------------------------------------------------------
    // Envelopes (advanced sample-accurately, sampled at block boundary)
    // ---------------------------------------------------------------
    for (int i = 0; i < 2; ++i)
    {
        float value = 0.0f;

        for (int sample = 0; sample < numSamples; ++sample)
            value = envelopes[(size_t) i].getNextSample();

        if (! parameters.enabled[(size_t) (env1 + i)])
            value = 0.0f;

        sourceValues[(size_t) (env1 + i)].store (value, std::memory_order_relaxed);
    }

    // ---------------------------------------------------------------
    // Step sequencer
    // ---------------------------------------------------------------
    {
        const double stepDuration = 60.0 / (tempo * stepsPerBeat[(size_t) juce::jlimit (0, 3, parameters.step.rate)]);
        stepPhase += seconds / juce::jmax (1.0e-6, stepDuration);

        const int step = ((int) std::floor (stepPhase)) % numSteps;

        if (step != previousStep)
        {
            previousStep = step;
            currentStep = step;
            stepRandomValue = random.nextFloat() * 2.0f - 1.0f;
            currentStepDisplay.store (step, std::memory_order_relaxed);
        }

        double fraction = stepPhase - std::floor (stepPhase);

        if ((step & 1) != 0)
            fraction = std::fmod (fraction + (double) parameters.step.swing * 0.25, 1.0);

        float target = 0.0f;

        if (fraction <= (double) parameters.step.gate)
        {
            target = parameters.step.values[(size_t) step] * 2.0f - 1.0f;

            if (parameters.step.random > 0.001f
                && random.nextFloat() < parameters.step.random)
                target = stepRandomValue;
        }

        const float coefficient = 1.0f - std::exp (-(float) seconds / 0.003f);
        stepSmoothed += (target - stepSmoothed) * coefficient;

        if (! parameters.enabled[step1])
            stepSmoothed = 0.0f;

        sourceValues[step1].store (stepSmoothed, std::memory_order_relaxed);
    }

    // ---------------------------------------------------------------
    // Random source
    // ---------------------------------------------------------------
    {
        randomPhase += (double) parameters.randomRate * seconds;

        if (randomPhase >= 1.0)
        {
            randomPhase -= std::floor (randomPhase);
            randomTarget = random.nextFloat() * 2.0f - 1.0f;
        }

        const float smoothTime = 0.001f + parameters.randomSmooth * 0.5f;
        const float coefficient = 1.0f - std::exp (-(float) seconds / smoothTime);
        randomSmoothed += (randomTarget - randomSmoothed) * coefficient;

        sourceValues[randomSource].store (parameters.enabled[randomSource] ? randomSmoothed : 0.0f,
                                          std::memory_order_relaxed);
    }

    // ---------------------------------------------------------------
    // XY macros
    // ---------------------------------------------------------------
    sourceValues[xyX].store (parameters.enabled[xyX] ? parameters.xyX * 2.0f - 1.0f : 0.0f,
                             std::memory_order_relaxed);
    sourceValues[xyY].store (parameters.enabled[xyY] ? parameters.xyY * 2.0f - 1.0f : 0.0f,
                             std::memory_order_relaxed);

    // ---------------------------------------------------------------
    // Matrix
    // ---------------------------------------------------------------
    std::array<float, numDestinations> newOffsets {};
    std::array<float, numDestinations> newDepths {};
    std::array<int, numDestinations> newSources;
    newSources.fill (-1);

    for (const auto& slot : parameters.slots)
    {
        if (slot.source < 0 || slot.source >= numSources
            || slot.destination < 0 || slot.destination >= numDestinations
            || std::abs (slot.depth) < 1.0e-5f)
            continue;

        const float value = sourceValues[(size_t) slot.source].load (std::memory_order_relaxed);
        const int destination = slot.destination;

        newOffsets[(size_t) destination] += slot.depth * value;

        if (std::abs (slot.depth) > std::abs (newDepths[(size_t) destination]))
        {
            newDepths[(size_t) destination] = slot.depth;
            newSources[(size_t) destination] = slot.source;
        }
    }

    for (int destination = 0; destination < numDestinations; ++destination)
    {
        offsets[(size_t) destination].store (
            juce::jlimit (-1.0f, 1.0f, newOffsets[(size_t) destination]),
            std::memory_order_relaxed);
        destinationDepths[(size_t) destination].store (newDepths[(size_t) destination],
                                                       std::memory_order_relaxed);
        destinationSources[(size_t) destination].store (newSources[(size_t) destination],
                                                        std::memory_order_relaxed);
    }
}

float ModulationEngine::getSourceValue (int source) const noexcept
{
    if (source < 0 || source >= numSources)
        return 0.0f;

    return sourceValues[(size_t) source].load (std::memory_order_relaxed);
}

float ModulationEngine::getModulationOffset (int destination) const noexcept
{
    if (destination < 0 || destination >= numDestinations)
        return 0.0f;

    return offsets[(size_t) destination].load (std::memory_order_relaxed);
}

float ModulationEngine::getModulationDepth (int destination) const noexcept
{
    if (destination < 0 || destination >= numDestinations)
        return 0.0f;

    return destinationDepths[(size_t) destination].load (std::memory_order_relaxed);
}

int ModulationEngine::getModulationSource (int destination) const noexcept
{
    if (destination < 0 || destination >= numDestinations)
        return -1;

    return destinationSources[(size_t) destination].load (std::memory_order_relaxed);
}

int ModulationEngine::getCurrentStep() const noexcept
{
    return currentStepDisplay.load (std::memory_order_relaxed);
}

float ModulationEngine::getStepValue (int index) const noexcept
{
    if (index < 0 || index >= numSteps)
        return 0.0f;

    return stepDisplayValues[(size_t) index].load (std::memory_order_relaxed);
}

float ModulationEngine::getLfoPhase (int index) const noexcept
{
    if (index < 0 || index >= 2)
        return 0.0f;

    return lfoPhaseDisplay[(size_t) index].load (std::memory_order_relaxed);
}

const char* ModulationEngine::getSourceName (int index) noexcept
{
    static constexpr const char* names[numSources] =
    {
        "LFO 1", "LFO 2", "ENV 1", "ENV 2", "STEP 1", "RANDOM", "XY X", "XY Y"
    };

    return index >= 0 && index < numSources ? names[index] : "";
}

const char* ModulationEngine::getDestinationName (int index) noexcept
{
    static constexpr const char* names[numDestinations] =
    {
        "Grain Size", "Density", "Position", "Pitch", "Spray", "Reverse",
        "Grain Mix", "Smear", "Morph", "Partial Shift", "Spectral Mix",
        "Harmonic Amount", "Harmonic Tilt", "Harmonic Stretch",
        "Formant Amount", "Vowel", "Formant Shift", "Formant Q",
        "Drive", "Wavefold", "Exciter", "Exciter Tone", "Colour Mix", "Output",
        "Delay Time", "Delay Feedback", "Delay Mix",
        "Chorus Rate", "Chorus Depth", "Chorus Mix",
        "Reverb Size", "Reverb Damping", "Reverb Mix",
        "Stereo Width", "Stereo Pan", "Spectral Gate",
        "Vector X", "Vector Y",
        "Phaser Rate", "Phaser Depth", "Phaser Feedback", "Phaser Mix",
        "Crusher Bits", "Crusher Downsample", "Crusher Mix",
        "Filter Cutoff", "Filter Resonance", "Filter Mix"
    };

    return index >= 0 && index < numDestinations ? names[index] : "";
}

} // namespace soundbash
