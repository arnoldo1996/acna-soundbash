#include "SpectralProcessor.h"

#include <algorithm>
#include <cmath>

namespace soundbash
{

namespace
{
    constexpr float twoPi = juce::MathConstants<float>::twoPi;
    constexpr float pi = juce::MathConstants<float>::pi;

    inline float clampUnit (float value) noexcept
    {
        return juce::jlimit (0.0f, 1.0f, value);
    }

    inline float clampGain (float value) noexcept
    {
        return juce::jlimit (0.02f, 8.0f, value);
    }

    inline int fftOrderForSize (int size) noexcept
    {
        int order = 0;

        while ((1 << order) < size && order < 20)
            ++order;

        return order;
    }
}

SpectralProcessor::SpectralProcessor()
{
    for (auto& band : displayBands)
        band.store (0.0f, std::memory_order_relaxed);

    for (auto& slot : snapshotBands)
        for (auto& channel : slot)
            for (auto& band : channel)
                band.store (0.0f, std::memory_order_relaxed);

    for (auto& valid : snapshotValid)
        valid.store (false, std::memory_order_relaxed);
}

void SpectralProcessor::prepare (double newSampleRate, int newChannelCount, int)
{
    sampleRate = juce::jmax (8000.0, newSampleRate);
    channelCount = juce::jlimit (1, 2, newChannelCount);

    decimationFactor = juce::jlimit (1, 16, juce::roundToInt (sampleRate / 12000.0));
    pitchRingSize = juce::jmax (8192, pitchWindow * decimationFactor + 8);

    // Allocate everything for the largest supported FFT so runtime size
    // changes never allocate on the audio thread.
    for (auto& fft : ffts)
        fft.reset();

    for (int order = 9; order <= maxFftOrder; ++order)
        ffts[(size_t) (order - 9)] = std::make_unique<juce::dsp::FFT> (order);

    window.assign ((size_t) maxFftSize, 0.0f);
    binPhaseAdvance.assign ((size_t) maxNumBins, 0.0f);
    binToSnapshotBand.assign ((size_t) maxNumBins, 0);

    for (auto& channel : channels)
    {
        channel.inputRing.assign ((size_t) maxFftSize, 0.0f);
        channel.ola.assign ((size_t) maxFftSize, 0.0f);
        channel.dryDelay.assign ((size_t) maxFftSize, 0.0f);
        channel.timeData.assign ((size_t) maxFftSize, {});
        channel.freqData.assign ((size_t) maxFftSize, {});
        channel.ifftData.assign ((size_t) maxFftSize, {});
        channel.magnitude.assign ((size_t) maxNumBins, 0.0f);
        channel.phase.assign ((size_t) maxNumBins, 0.0f);
        channel.frozenMagnitude.assign ((size_t) maxNumBins, 0.0f);
        channel.frozenPhase.assign ((size_t) maxNumBins, 0.0f);
        channel.smoothedMagnitude.assign ((size_t) maxNumBins, 0.0f);
        channel.previousMagnitude.assign ((size_t) maxNumBins, 0.0f);
    }

    displayMagnitude.assign ((size_t) maxNumBins, 0.0f);
    formantGain.assign ((size_t) maxNumBins, 1.0f);
    harmonicMagnitude.assign ((size_t) maxNumBins, 0.0f);
    blurScratch.assign ((size_t) maxNumBins, 0.0f);
    sourceReal.assign ((size_t) maxNumBins, 0.0f);
    sourceImag.assign ((size_t) maxNumBins, 0.0f);
    shiftedReal.assign ((size_t) maxNumBins, 0.0f);
    shiftedImag.assign ((size_t) maxNumBins, 0.0f);
    fullSpectrum.assign ((size_t) maxFftSize, {});

    pitchRing.assign ((size_t) pitchRingSize, 0.0f);
    pitchDecimated.assign ((size_t) pitchWindow, 0.0f);
    yinDifference.assign ((size_t) (pitchWindow / 2 + 2), 0.0f);
    yinCumulative.assign ((size_t) (pitchWindow / 2 + 2), 0.0f);

    mixSmoother.reset (sampleRate, 0.04);
    vectorXSmoother.reset (sampleRate, 0.06);
    vectorYSmoother.reset (sampleRate, 0.06);

    rebuildConfig (currentFftSize);
}

void SpectralProcessor::rebuildConfig (int newFftSize)
{
    const int size = juce::jlimit (minFftSize, maxFftSize, newFftSize);

    currentFftSize = size;
    currentFftOrder = fftOrderForSize (size);
    currentHopSize = size / 4;
    currentNumBins = size / 2 + 1;

    binHz = (float) (sampleRate / (double) currentFftSize);
    nyquist = (float) (sampleRate * 0.5);

    std::fill (window.begin(), window.end(), 0.0f);

    for (int i = 0; i < currentFftSize; ++i)
        window[(size_t) i] = 0.5f - 0.5f * std::cos (twoPi * (float) i / (float) currentFftSize);

    std::fill (binPhaseAdvance.begin(), binPhaseAdvance.end(), 0.0f);

    for (int k = 0; k < currentNumBins; ++k)
        binPhaseAdvance[(size_t) k] = twoPi * (float) k * (float) currentHopSize
                                      / (float) currentFftSize;

    // Map the 128 log-spaced snapshot bands onto the current FFT bins.
    const float minFrequency = 20.0f;
    const float maxFrequency = juce::jmax (minFrequency * 2.0f,
                                           juce::jmin (20000.0f, nyquist * 0.98f));
    const float logRange = std::log (maxFrequency / minFrequency);

    for (int band = 0; band < numSnapshotBands; ++band)
    {
        const float f0 = minFrequency * std::exp (logRange * (float) band
                                                  / (float) numSnapshotBands);
        snapshotBinStart[(size_t) band] =
            juce::jlimit (0, currentNumBins - 1, (int) std::floor (f0 / binHz));
    }

    snapshotBinStart[(size_t) numSnapshotBands] = currentNumBins - 1;

    std::fill (binToSnapshotBand.begin(), binToSnapshotBand.end(), 0);

    for (int band = 0; band < numSnapshotBands - 1; ++band)
    {
        const int start = snapshotBinStart[(size_t) band];
        const int end = juce::jmax (start + 1,
                                    snapshotBinStart[(size_t) (band + 1)]);

        for (int k = start; k < juce::jmin (maxNumBins, end); ++k)
            binToSnapshotBand[(size_t) k] = band;
    }

    // The last band owns the top bins.
    for (int k = snapshotBinStart[(size_t) (numSnapshotBands - 1)];
         k < currentNumBins; ++k)
        binToSnapshotBand[(size_t) k] = numSnapshotBands - 1;

    reset();
}

void SpectralProcessor::setFftSize (int newSize)
{
    const int size = juce::jlimit (minFftSize, maxFftSize, newSize);

    if (size == currentFftSize)
        return;

    currentFftSize = size;

    if (! window.empty())
        rebuildConfig (size);
}

juce::dsp::FFT* SpectralProcessor::getFft() noexcept
{
    const int index = juce::jlimit (0, 3, currentFftOrder - 9);
    auto& fft = ffts[(size_t) index];
    return fft != nullptr ? fft.get() : nullptr;
}

void SpectralProcessor::reset()
{
    absoluteSample = 0;
    samplesSinceFrame = 0;
    freezeWasActive = false;
    detectedF0 = 0.0f;
    f0HoldFrames = 0;
    pitchWritePos = 0;

    for (auto& channel : channels)
    {
        std::fill (channel.inputRing.begin(), channel.inputRing.end(), 0.0f);
        std::fill (channel.ola.begin(), channel.ola.end(), 0.0f);
        std::fill (channel.dryDelay.begin(), channel.dryDelay.end(), 0.0f);
        std::fill (channel.timeData.begin(), channel.timeData.end(), juce::dsp::Complex<float> {});
        std::fill (channel.freqData.begin(), channel.freqData.end(), juce::dsp::Complex<float> {});
        std::fill (channel.ifftData.begin(), channel.ifftData.end(), juce::dsp::Complex<float> {});
        std::fill (channel.magnitude.begin(), channel.magnitude.end(), 0.0f);
        std::fill (channel.phase.begin(), channel.phase.end(), 0.0f);
        std::fill (channel.frozenMagnitude.begin(), channel.frozenMagnitude.end(), 0.0f);
        std::fill (channel.frozenPhase.begin(), channel.frozenPhase.end(), 0.0f);
        std::fill (channel.smoothedMagnitude.begin(), channel.smoothedMagnitude.end(), 0.0f);
        std::fill (channel.previousMagnitude.begin(), channel.previousMagnitude.end(), 0.0f);
        channel.writePos = 0;
        channel.dryWrite = 0;
        channel.frozenValid = false;
    }

    std::fill (pitchRing.begin(), pitchRing.end(), 0.0f);
    std::fill (pitchDecimated.begin(), pitchDecimated.end(), 0.0f);
    std::fill (yinDifference.begin(), yinDifference.end(), 0.0f);
    std::fill (yinCumulative.begin(), yinCumulative.end(), 0.0f);
    std::fill (displayMagnitude.begin(), displayMagnitude.end(), 0.0f);
    std::fill (formantGain.begin(), formantGain.end(), 1.0f);
    std::fill (harmonicMagnitude.begin(), harmonicMagnitude.end(), 0.0f);
    std::fill (blurScratch.begin(), blurScratch.end(), 0.0f);
    std::fill (fullSpectrum.begin(), fullSpectrum.end(), juce::dsp::Complex<float> {});

    for (auto& channelBands : liveBandMagnitude)
        channelBands.fill (0.0f);

    for (int i = 0; i < numDisplayBands; ++i)
    {
        displaySmoothed[(size_t) i] = 0.0f;
        displayBands[(size_t) i].store (0.0f, std::memory_order_relaxed);
    }

    mixSmoother.setCurrentAndTargetValue (wetMix);
    vectorXSmoother.setCurrentAndTargetValue (vectorX);
    vectorYSmoother.setCurrentAndTargetValue (vectorY);
    currentVectorX = vectorX;
    currentVectorY = vectorY;
}

void SpectralProcessor::setParameters (float freeze,
                                       float smear,
                                       float morph,
                                       float freqShiftHz,
                                       float harmonic,
                                       float harmonicTilt,
                                       float harmonicStretchAmount,
                                       float formant,
                                       float vowel,
                                       float formantShift,
                                       float formantQ,
                                       float mix,
                                       float gate,
                                       float newVectorX,
                                       float newVectorY,
                                       float transient)
{
    freezeAmount = clampUnit (freeze);
    smearAmount = clampUnit (smear);
    morphAmount = clampUnit (morph);
    frequencyShiftHz = juce::jlimit (-4000.0f, 4000.0f, freqShiftHz);
    harmonicAmount = clampUnit (harmonic);
    harmonicTiltDb = juce::jlimit (-12.0f, 12.0f, harmonicTilt);
    harmonicStretch = juce::jlimit (0.5f, 2.0f, harmonicStretchAmount);
    formantAmount = clampUnit (formant);
    vowelMorph = clampUnit (vowel);
    formantShiftSemitones = juce::jlimit (-24.0f, 24.0f, formantShift);
    formantResonance = juce::jlimit (0.5f, 8.0f, formantQ);
    wetMix = clampUnit (mix);
    spectralGateAmount = clampUnit (gate);
    vectorX = clampUnit (newVectorX);
    vectorY = clampUnit (newVectorY);
    transientPreserve = clampUnit (transient);

    mixSmoother.setTargetValue (wetMix);
    vectorXSmoother.setTargetValue (vectorX);
    vectorYSmoother.setTargetValue (vectorY);
}

float SpectralProcessor::wrapPhase (float value) const noexcept
{
    return value - twoPi * std::floor ((value + pi) / twoPi);
}

void SpectralProcessor::analyseChannel (int channelIndex)
{
    auto& channel = channels[(size_t) channelIndex];
    auto* fft = getFft();

    if (fft == nullptr)
        return;

    for (int i = 0; i < currentFftSize; ++i)
    {
        const auto source = channel.inputRing[(size_t) ((channel.writePos + i)
                                                        & (currentFftSize - 1))];
        channel.timeData[(size_t) i] = { source * window[(size_t) i], 0.0f };
    }

    fft->perform (channel.timeData.data(), channel.freqData.data(), false);

    for (int k = 0; k < currentNumBins; ++k)
    {
        const auto value = channel.freqData[(size_t) k];
        channel.magnitude[(size_t) k] = std::sqrt (value.real() * value.real()
                                                   + value.imag() * value.imag());
        channel.phase[(size_t) k] = std::atan2 (value.imag(), value.real());
    }
}

void SpectralProcessor::detectFundamental()
{
    if (pitchRingSize <= 0 || decimationFactor <= 0)
        return;

    const int needed = pitchWindow * decimationFactor;
    if (needed > pitchRingSize)
        return;

    int start = pitchWritePos - needed;
    while (start < 0)
        start += pitchRingSize;

    for (int i = 0; i < pitchWindow; ++i)
    {
        float sum = 0.0f;
        for (int j = 0; j < decimationFactor; ++j)
            sum += pitchRing[(size_t) ((start + i * decimationFactor + j) % pitchRingSize)];

        pitchDecimated[(size_t) i] = sum / (float) decimationFactor;
    }

    double mean = 0.0;
    for (int i = 0; i < pitchWindow; ++i)
        mean += pitchDecimated[(size_t) i];
    mean /= (double) pitchWindow;

    double energy = 0.0;
    for (int i = 0; i < pitchWindow; ++i)
    {
        auto& value = pitchDecimated[(size_t) i];
        value = (float) (value - mean);
        value *= 0.5f - 0.5f * std::cos (twoPi * (float) i / (float) (pitchWindow - 1));
        energy += (double) value * (double) value;
    }

    if (energy < 1.0e-7)
    {
        detectedF0 = 0.0f;
        return;
    }

    const float pitchSampleRate = (float) sampleRate / (float) decimationFactor;
    const int minLag = juce::jmax (2, (int) std::floor (pitchSampleRate / 1200.0f));
    const int maxLag = juce::jmin (pitchWindow / 2, (int) std::ceil (pitchSampleRate / 28.0f));

    if (maxLag <= minLag + 2)
        return;

    const int comparisonLength = pitchWindow - maxLag;

    for (int tau = 0; tau <= maxLag; ++tau)
        yinDifference[(size_t) tau] = 0.0f;

    for (int tau = minLag; tau <= maxLag; ++tau)
    {
        double sum = 0.0;
        for (int j = 0; j < comparisonLength; ++j)
        {
            const double delta = (double) pitchDecimated[(size_t) j]
                               - (double) pitchDecimated[(size_t) (j + tau)];
            sum += delta * delta;
        }
        yinDifference[(size_t) tau] = (float) sum;
    }

    double runningSum = 0.0;
    for (int tau = 1; tau <= maxLag; ++tau)
    {
        runningSum += (double) yinDifference[(size_t) tau];
        yinCumulative[(size_t) tau] = runningSum > 1.0e-12
            ? (float) ((double) yinDifference[(size_t) tau] * (double) tau / runningSum)
            : 1.0f;
    }

    int bestTau = -1;

    for (int tau = minLag; tau <= maxLag; ++tau)
    {
        if (yinCumulative[(size_t) tau] < 0.18f)
        {
            while (tau + 1 <= maxLag
                   && yinCumulative[(size_t) (tau + 1)] < yinCumulative[(size_t) tau])
                ++tau;

            bestTau = tau;
            break;
        }
    }

    if (bestTau < 0)
    {
        float bestValue = 1.0e9f;
        for (int tau = minLag; tau <= maxLag; ++tau)
        {
            const auto value = yinCumulative[(size_t) tau];
            if (value < bestValue)
            {
                bestValue = value;
                bestTau = tau;
            }
        }

        if (bestTau < 0 || bestValue > 0.45f)
            return;
    }

    float refinedTau = (float) bestTau;
    if (bestTau > minLag && bestTau < maxLag)
    {
        const float y0 = yinCumulative[(size_t) (bestTau - 1)];
        const float y1 = yinCumulative[(size_t) bestTau];
        const float y2 = yinCumulative[(size_t) (bestTau + 1)];
        const float denominator = y0 - 2.0f * y1 + y2;

        if (std::abs (denominator) > 1.0e-9f)
            refinedTau += juce::jlimit (-0.5f, 0.5f, 0.5f * (y0 - y2) / denominator);
    }

    const float f0 = pitchSampleRate / juce::jmax (1.0f, refinedTau);

    if (f0 < 25.0f || f0 > 1200.0f)
        return;

    if (detectedF0 > 0.0f && std::abs (f0 - detectedF0) / detectedF0 < 0.08f)
    {
        detectedF0 = 0.65f * detectedF0 + 0.35f * f0;
        f0HoldFrames = 0;
    }
    else
    {
        if (detectedF0 <= 0.0f || ++f0HoldFrames > 2)
        {
            detectedF0 = f0;
            f0HoldFrames = 0;
        }
    }
}

void SpectralProcessor::buildFormantGain()
{
    static constexpr float formantTable[5][5] =
    {
        { 650.0f, 1080.0f, 2650.0f, 2900.0f, 3250.0f }, // A
        { 400.0f, 1700.0f, 2600.0f, 3200.0f, 3580.0f }, // E
        { 290.0f, 1870.0f, 2800.0f, 3250.0f, 3540.0f }, // I
        { 400.0f,  800.0f, 2600.0f, 2800.0f, 3000.0f }, // O
        { 350.0f,  600.0f, 2700.0f, 2900.0f, 3300.0f }  // U
    };

    static constexpr float weights[5] = { 1.0f, 0.85f, 0.62f, 0.48f, 0.36f };
    static constexpr float weightSum = 3.31f;

    const float vowelPosition = clampUnit (vowelMorph) * 4.0f;
    const int vowelA = juce::jlimit (0, 4, (int) std::floor (vowelPosition));
    const int vowelB = juce::jlimit (0, 4, vowelA + 1);
    const float vowelMix = vowelPosition - (float) vowelA;
    const float shift = std::pow (2.0f, formantShiftSemitones / 12.0f) * 0.85f;
    const float bandwidthOctaves = 1.0f / juce::jmax (0.5f, formantResonance);

    for (int k = 0; k < currentNumBins; ++k)
    {
        const float frequency = juce::jmax (20.0f, (float) k * binHz);
        float envelope = 0.0f;

        for (int i = 0; i < 5; ++i)
        {
            const float f0 = formantTable[vowelA][i];
            const float f1 = formantTable[vowelB][i];
            const float centre = (f0 + (f1 - f0) * vowelMix) * shift;

            if (centre < 20.0f)
                continue;

            const float distance = std::log2 (frequency / centre) / bandwidthOctaves;
            envelope += weights[i] * std::exp (-0.5f * distance * distance);
        }

        envelope /= weightSum;
        const float gain = 1.0f - formantAmount * 0.72f + formantAmount * 2.40f * envelope;
        formantGain[(size_t) k] = clampGain (gain);
    }
}

float SpectralProcessor::bandMagnitude (const std::vector<float>& magnitudes,
                                        int,
                                        int band) const noexcept
{
    const int clampedBand = juce::jlimit (0, numSnapshotBands - 1, band);
    int start = juce::jlimit (0, currentNumBins - 1,
                              snapshotBinStart[(size_t) clampedBand]);
    int end = juce::jlimit (start + 1, currentNumBins,
                            snapshotBinStart[(size_t) (clampedBand + 1)]);

    if (end <= start)
        end = juce::jmin (currentNumBins, start + 1);

    float sum = 0.0f;

    for (int k = start; k < end; ++k)
        sum += magnitudes[(size_t) k];

    return sum / (float) juce::jmax (1, end - start);
}

void SpectralProcessor::processFrame (std::int64_t frameStartAbsolute)
{
    const int activeChannels = channelCount;
    auto* fft = getFft();

    if (fft == nullptr)
        return;

    for (int ch = 0; ch < activeChannels; ++ch)
        analyseChannel (ch);

    if (harmonicAmount > 0.001f)
        detectFundamental();

    const bool freezeActive = freezeAmount > 0.5f;

    for (int ch = 0; ch < activeChannels; ++ch)
    {
        auto& channel = channels[(size_t) ch];

        if (freezeActive)
        {
            const bool canCaptureFrozenFrame = frameStartAbsolute >= 0;

            if (! canCaptureFrozenFrame)
            {
                // Wait until the analysis window contains a complete input frame.
            }
            else if (! freezeWasActive || ! channel.frozenValid)
            {
                std::copy (channel.magnitude.begin(), channel.magnitude.end(),
                           channel.frozenMagnitude.begin());
                std::copy (channel.phase.begin(), channel.phase.end(),
                           channel.frozenPhase.begin());
                channel.frozenValid = true;
            }
            else
            {
                for (int k = 0; k < currentNumBins; ++k)
                    channel.frozenPhase[(size_t) k] = wrapPhase (channel.frozenPhase[(size_t) k]
                                                                 + binPhaseAdvance[(size_t) k]);
            }
        }
        else
        {
            std::copy (channel.magnitude.begin(), channel.magnitude.end(),
                       channel.frozenMagnitude.begin());
            std::copy (channel.phase.begin(), channel.phase.end(),
                       channel.frozenPhase.begin());
            channel.frozenValid = true;
        }
    }

    freezeWasActive = freezeActive;

    const bool useFormant = formantAmount > 0.001f;
    if (useFormant)
        buildFormantGain();

    // Vector weights (bilinear across A/B/C/D), ignoring empty slots.
    std::array<float, numSnapshots> vectorWeights {};
    float vectorWeightSum = 0.0f;

    for (int slot = 0; slot < numSnapshots; ++slot)
    {
        if (! snapshotValid[(size_t) slot].load (std::memory_order_relaxed))
            continue;

        const float wx = (slot & 1) != 0 ? currentVectorX : 1.0f - currentVectorX;
        const float wy = (slot & 2) != 0 ? currentVectorY : 1.0f - currentVectorY;
        vectorWeights[(size_t) slot] = wx * wy;
        vectorWeightSum += vectorWeights[(size_t) slot];
    }

    const bool vectorActive = vectorWeightSum > 1.0e-4f && morphAmount > 0.001f;

    const int captureSlot = snapshotRequest.load (std::memory_order_relaxed);
    const bool captureNow = captureSlot >= 0 && captureSlot < numSnapshots;

    for (int ch = 0; ch < activeChannels; ++ch)
    {
        auto& channel = channels[(size_t) ch];

        std::copy (channel.magnitude.begin(), channel.magnitude.end(), displayMagnitude.begin());

        // ---------------------------------------------------------------
        // 0. Transient analysis (drives transient-aware morph depth)
        // ---------------------------------------------------------------
        float flux = 0.0f;
        float energy = 0.0f;

        for (int k = 0; k < currentNumBins; ++k)
        {
            const float current = channel.magnitude[(size_t) k];
            const float previous = channel.previousMagnitude[(size_t) k];
            const float difference = current - previous;

            if (difference > 0.0f)
                flux += difference;

            energy += std::abs (current);
            channel.previousMagnitude[(size_t) k] = current;
        }

        const float fluxRatio = energy > 1.0e-9f ? flux / energy : 0.0f;
        const float transientDuck = juce::jlimit (0.0f, 1.0f, fluxRatio * 4.0f);
        const float effectiveMorph = morphAmount
                                     * (1.0f - transientPreserve * transientDuck);

        // ---------------------------------------------------------------
        // 1. Harmonic reconstruction
        // ---------------------------------------------------------------
        if (harmonicAmount > 0.001f && detectedF0 > 20.0f && detectedF0 < nyquist * 0.48f)
        {
            std::fill (harmonicMagnitude.begin(), harmonicMagnitude.end(), 0.0f);

            const int maxHarmonic = juce::jlimit (1, 128, (int) (nyquist * 0.98f / detectedF0));
            float sourceHarmonicEnergy = 0.0f;
            float reconstructedEnergy = 0.0f;

            for (int harmonic = 1; harmonic <= maxHarmonic; ++harmonic)
            {
                const float frequency = detectedF0 * std::pow ((float) harmonic, harmonicStretch);
                if (frequency >= nyquist * 0.98f)
                    break;

                const float binPosition = frequency / binHz;
                const int binA = juce::jlimit (0, currentNumBins - 1, (int) std::floor (binPosition));
                const int binB = juce::jlimit (0, currentNumBins - 1, binA + 1);
                const float fraction = juce::jlimit (0.0f, 1.0f, binPosition - (float) binA);

                float amplitude = channel.magnitude[(size_t) binA] * (1.0f - fraction)
                                + channel.magnitude[(size_t) binB] * fraction;

                const int left = juce::jmax (0, binA - 1);
                const int right = juce::jmin (currentNumBins - 1, binB + 1);
                amplitude = juce::jmax (amplitude,
                                        0.5f * juce::jmax (channel.magnitude[(size_t) left],
                                                           channel.magnitude[(size_t) right]));

                sourceHarmonicEnergy += amplitude;

                const float tiltGain = juce::jlimit (0.02f, 12.0f,
                    std::pow (10.0f, harmonicTiltDb * std::log2 ((float) harmonic) / 20.0f));
                amplitude *= tiltGain;
                reconstructedEnergy += amplitude;

                const int centreBin = juce::jlimit (0, currentNumBins - 1,
                                                    (int) std::round (binPosition));
                for (int offset = -2; offset <= 2; ++offset)
                {
                    const int destination = centreBin + offset;
                    if (destination < 0 || destination >= currentNumBins)
                        continue;

                    const float distance = ((float) destination - binPosition) / 0.9f;
                    const float gaussian = std::exp (-0.5f * distance * distance);
                    harmonicMagnitude[(size_t) destination] =
                        juce::jmax (harmonicMagnitude[(size_t) destination], amplitude * gaussian);
                }
            }

            if (reconstructedEnergy > 1.0e-9f)
            {
                const float levelMatch = sourceHarmonicEnergy / reconstructedEnergy;
                for (int k = 0; k < currentNumBins; ++k)
                {
                    const float reconstructed = harmonicMagnitude[(size_t) k] * levelMatch;
                    const float original = channel.magnitude[(size_t) k];
                    channel.magnitude[(size_t) k] = original + (reconstructed - original)
                                                                 * harmonicAmount;
                }
            }
        }

        // ---------------------------------------------------------------
        // 2. Formant designer
        // ---------------------------------------------------------------
        if (useFormant)
        {
            for (int k = 0; k < currentNumBins; ++k)
                channel.magnitude[(size_t) k] *= formantGain[(size_t) k];
        }

        // ---------------------------------------------------------------
        // 2b. Spectral gate
        // ---------------------------------------------------------------
        if (spectralGateAmount > 0.001f)
        {
            float peak = 0.0f;

            for (int k = 0; k < currentNumBins; ++k)
                peak = juce::jmax (peak, channel.magnitude[(size_t) k]);

            if (peak > 1.0e-9f)
            {
                const float thresholdDb = -60.0f + 40.0f * spectralGateAmount;
                const float threshold = peak * std::pow (10.0f, thresholdDb / 20.0f);
                const float floorGain = 1.0f - spectralGateAmount * 0.95f;

                for (int k = 0; k < currentNumBins; ++k)
                {
                    const float ratio = channel.magnitude[(size_t) k] / threshold;
                    const float soft = (ratio * ratio) / (1.0f + ratio * ratio);
                    const float gate = floorGain + (1.0f - floorGain) * soft;
                    channel.magnitude[(size_t) k] *= gate;
                }
            }
        }

        // ---------------------------------------------------------------
        // 3. Spectral smear (temporal + frequency)
        // ---------------------------------------------------------------
        if (smearAmount > 0.001f)
        {
            const float smearTime = 0.004f + smearAmount * 0.25f;
            const float coefficient = 1.0f - std::exp (-(float) currentHopSize
                                                       / ((float) sampleRate * smearTime));

            for (int k = 0; k < currentNumBins; ++k)
            {
                auto& smoothed = channel.smoothedMagnitude[(size_t) k];
                const float current = channel.magnitude[(size_t) k];
                smoothed += (current - smoothed) * coefficient;
            }

            const float temporalBlend = smearAmount * 0.55f;
            for (int k = 0; k < currentNumBins; ++k)
            {
                const float current = channel.magnitude[(size_t) k];
                const float smoothed = channel.smoothedMagnitude[(size_t) k];
                channel.magnitude[(size_t) k] = current + (smoothed - current) * temporalBlend;
            }

            const int radius = 1 + (int) (smearAmount * 10.0f);
            std::copy (channel.magnitude.begin(), channel.magnitude.end(), blurScratch.begin());

            for (int k = 0; k < currentNumBins; ++k)
            {
                float weightedSum = 0.0f;
                float weightSum = 0.0f;

                for (int offset = -radius; offset <= radius; ++offset)
                {
                    const int sourceBin = juce::jlimit (0, currentNumBins - 1, k + offset);
                    const float normalisedOffset = (float) offset
                                                   / juce::jmax (1.0f, (float) radius * 0.62f);
                    const float weight = std::exp (-0.5f * normalisedOffset * normalisedOffset);
                    weightedSum += blurScratch[(size_t) sourceBin] * weight;
                    weightSum += weight;
                }

                const float blurred = weightedSum / juce::jmax (1.0e-6f, weightSum);
                const float current = channel.magnitude[(size_t) k];
                channel.magnitude[(size_t) k] = current + (blurred - current) * (smearAmount * 0.45f);
            }
        }
        else
        {
            std::copy (channel.magnitude.begin(), channel.magnitude.end(),
                       channel.smoothedMagnitude.begin());
        }

        // Capture the transformed spectrum as band magnitudes if requested.
        for (int band = 0; band < numSnapshotBands; ++band)
            liveBandMagnitude[(size_t) ch][(size_t) band] =
                bandMagnitude (channel.magnitude, ch, band);

        if (captureNow)
            for (int band = 0; band < numSnapshotBands; ++band)
                snapshotBands[(size_t) captureSlot][(size_t) ch][(size_t) band].store (
                    liveBandMagnitude[(size_t) ch][(size_t) band],
                    std::memory_order_relaxed);

        // ---------------------------------------------------------------
        // 4. Vector morph / freeze, then build the positive spectrum
        // ---------------------------------------------------------------
        for (int k = 0; k < currentNumBins; ++k)
        {
            const float liveMagnitude = channel.magnitude[(size_t) k];
            float targetMagnitude = channel.frozenMagnitude[(size_t) k];
            float phaseBlend = effectiveMorph;

            if (vectorActive)
            {
                const int band = juce::jlimit (0, numSnapshotBands - 1,
                                               binToSnapshotBand[(size_t) k]);
                const float liveBand = juce::jmax (1.0e-9f,
                                                   liveBandMagnitude[(size_t) ch][(size_t) band]);
                float gainSum = 0.0f;

                for (int slot = 0; slot < numSnapshots; ++slot)
                {
                    const float weight = vectorWeights[(size_t) slot];
                    if (weight <= 0.0f)
                        continue;

                    const float snapshotBand = snapshotBands[(size_t) slot][(size_t) ch][(size_t) band]
                                                   .load (std::memory_order_relaxed);
                    gainSum += weight * snapshotBand / liveBand;
                }

                const float gain = juce::jlimit (0.02f, 32.0f, gainSum / vectorWeightSum);
                targetMagnitude = liveMagnitude * gain;
                phaseBlend = 0.0f;
            }

            const float finalMagnitude = liveMagnitude
                                         + (targetMagnitude - liveMagnitude) * effectiveMorph;

            const float phaseDifference = wrapPhase (channel.frozenPhase[(size_t) k]
                                                     - channel.phase[(size_t) k]);
            const float finalPhase = channel.phase[(size_t) k] + phaseDifference * phaseBlend;

            sourceReal[(size_t) k] = finalMagnitude * std::cos (finalPhase);
            sourceImag[(size_t) k] = finalMagnitude * std::sin (finalPhase);

            if (ch == 0)
                displayMagnitude[(size_t) k] = finalMagnitude;
        }

        // ---------------------------------------------------------------
        // 5. Partial frequency shift (constant Hz, not a transposition)
        // ---------------------------------------------------------------
        if (std::abs (frequencyShiftHz) < 0.01f)
        {
            std::copy (sourceReal.begin(), sourceReal.end(), shiftedReal.begin());
            std::copy (sourceImag.begin(), sourceImag.end(), shiftedImag.begin());
        }
        else
        {
            const float binDelta = frequencyShiftHz / binHz;
            const double frameTime = std::fmod ((double) frameStartAbsolute / sampleRate, 10.0);
            const float rotation = (float) (twoPi * (double) frequencyShiftHz * frameTime);
            const float rotationCos = std::cos (rotation);
            const float rotationSin = std::sin (rotation);

            std::fill (shiftedReal.begin(), shiftedReal.end(), 0.0f);
            std::fill (shiftedImag.begin(), shiftedImag.end(), 0.0f);

            for (int destination = 0; destination < currentNumBins; ++destination)
            {
                const float sourcePosition = (float) destination - binDelta;
                if (sourcePosition < 0.0f || sourcePosition > (float) (currentNumBins - 1))
                    continue;

                const int sourceA = juce::jlimit (0, currentNumBins - 1,
                                                  (int) std::floor (sourcePosition));
                const int sourceB = juce::jlimit (0, currentNumBins - 1, sourceA + 1);
                const float fraction = sourcePosition - (float) sourceA;

                const float real = sourceReal[(size_t) sourceA] * (1.0f - fraction)
                                 + sourceReal[(size_t) sourceB] * fraction;
                const float imag = sourceImag[(size_t) sourceA] * (1.0f - fraction)
                                 + sourceImag[(size_t) sourceB] * fraction;

                shiftedReal[(size_t) destination] = real * rotationCos - imag * rotationSin;
                shiftedImag[(size_t) destination] = real * rotationSin + imag * rotationCos;
            }
        }

        shiftedImag[0] = 0.0f;
        shiftedImag[(size_t) (currentNumBins - 1)] = 0.0f;

        // ---------------------------------------------------------------
        // 6. Conjugate mirror, inverse FFT and overlap-add
        // ---------------------------------------------------------------
        fullSpectrum[0] = { shiftedReal[0], 0.0f };

        for (int k = 1; k < currentNumBins - 1; ++k)
        {
            const juce::dsp::Complex<float> value { shiftedReal[(size_t) k],
                                                    shiftedImag[(size_t) k] };
            fullSpectrum[(size_t) k] = value;
            fullSpectrum[(size_t) (currentFftSize - k)] = std::conj (value);
        }

        fullSpectrum[(size_t) (currentNumBins - 1)] = {
            shiftedReal[(size_t) (currentNumBins - 1)], 0.0f
        };

        fft->perform (fullSpectrum.data(), channel.ifftData.data(), true);

        const int frameStartIndex = (int) ((std::uint64_t) frameStartAbsolute
                                           & (std::uint64_t) (currentFftSize - 1));
        constexpr float overlapNormalisation = 2.0f / 3.0f;

        for (int i = 0; i < currentFftSize; ++i)
        {
            const int index = (frameStartIndex + i) & (currentFftSize - 1);
            channel.ola[(size_t) index] += channel.ifftData[(size_t) i].real()
                                           * window[(size_t) i] * overlapNormalisation;
        }
    }

    if (captureNow)
    {
        snapshotValid[(size_t) captureSlot].store (true, std::memory_order_relaxed);
        snapshotVersion.fetch_add (1, std::memory_order_relaxed);
        snapshotRequest.store (-1, std::memory_order_relaxed);
    }

    updateDisplay();
}

void SpectralProcessor::updateDisplay()
{
    const float minFrequency = 20.0f;
    const float maxFrequency = juce::jmin (20000.0f, nyquist * 0.98f);
    const float logRange = std::log (maxFrequency / minFrequency);

    for (int band = 0; band < numDisplayBands; ++band)
    {
        const float f0 = minFrequency * std::exp (logRange * (float) band / (float) numDisplayBands);
        const float f1 = minFrequency * std::exp (logRange * (float) (band + 1)
                                                  / (float) numDisplayBands);

        const int bin0 = juce::jlimit (0, currentNumBins - 1, (int) std::floor (f0 / binHz));
        const int bin1 = juce::jlimit (0, currentNumBins - 1, (int) std::ceil (f1 / binHz));

        float sum = 0.0f;
        int count = 0;

        for (int k = bin0; k <= bin1; ++k)
        {
            sum += displayMagnitude[(size_t) k];
            ++count;
        }

        const float average = count > 0 ? sum / (float) count : displayMagnitude[(size_t) bin0];
        const float centreFrequency = std::sqrt (f0 * f1);
        const float displayTiltDb = 1.5f * std::log2 (centreFrequency / 500.0f);

        // Normalise the FFT magnitudes so a full-scale sine reads near 0 dBFS.
        // The Hann window has a coherent gain of N/4 for the positive spectrum.
        const float magnitudeScale = 4.0f / (float) currentFftSize;
        const float decibels = 20.0f * std::log10 (average * magnitudeScale + 1.0e-9f)
                               + displayTiltDb;
        const float normalised = juce::jlimit (0.0f, 1.0f, (decibels + 80.0f) / 80.0f);

        auto& smoothed = displaySmoothed[(size_t) band];
        smoothed = normalised > smoothed ? normalised : smoothed * 0.90f + normalised * 0.10f;
        displayBands[(size_t) band].store (smoothed, std::memory_order_relaxed);
    }
}

void SpectralProcessor::process (juce::AudioBuffer<float>& buffer)
{
    juce::ScopedNoDenormals noDenormals;

    if (pitchRingSize <= 0 || window.empty() || channelCount <= 0)
        return;

    const int activeChannels = juce::jmin (channelCount, buffer.getNumChannels());
    const int samples = buffer.getNumSamples();

    if (activeChannels <= 0 || samples <= 0)
        return;

    mixSmoother.setTargetValue (wetMix);
    vectorXSmoother.setTargetValue (vectorX);
    vectorYSmoother.setTargetValue (vectorY);

    for (int i = 0; i < samples; ++i)
    {
        currentVectorX = vectorXSmoother.getNextValue();
        currentVectorY = vectorYSmoother.getNextValue();

        float mid = 0.0f;

        for (int ch = 0; ch < activeChannels; ++ch)
        {
            auto& channel = channels[(size_t) ch];
            const float input = buffer.getSample (ch, i);

            channel.inputRing[(size_t) channel.writePos] = input;
            channel.writePos = (channel.writePos + 1) & (currentFftSize - 1);

            if (ch == 0)
                mid = input;
            else
                mid = 0.5f * (mid + input);
        }

        pitchRing[(size_t) pitchWritePos] = mid;
        pitchWritePos = (pitchWritePos + 1) % pitchRingSize;

        if (++samplesSinceFrame >= currentHopSize)
        {
            processFrame ((std::int64_t) absoluteSample - currentFftSize + 1);
            samplesSinceFrame = 0;
        }

        const float mix = mixSmoother.getNextValue();
        const std::int64_t wetSample = (std::int64_t) absoluteSample - getLatencySamples();

        for (int ch = 0; ch < activeChannels; ++ch)
        {
            auto& channel = channels[(size_t) ch];

            const int wetIndex = (int) (((wetSample % (std::int64_t) currentFftSize
                                          + currentFftSize) % (std::int64_t) currentFftSize));
            const float wetValue = channel.ola[(size_t) wetIndex];
            channel.ola[(size_t) wetIndex] = 0.0f;
            const float wet = wetSample >= 0 ? wetValue : 0.0f;

            const int dryWrite = channel.dryWrite;
            const int dryRead = (dryWrite + 1) & (currentFftSize - 1);
            const float dry = channel.dryDelay[(size_t) dryRead];

            channel.dryDelay[(size_t) dryWrite] = buffer.getSample (ch, i);
            channel.dryWrite = dryRead;

            buffer.setSample (ch, i, dry * (1.0f - mix) + wet * mix);
        }

        ++absoluteSample;
    }
}

void SpectralProcessor::requestSnapshotCapture (int slot)
{
    if (slot >= 0 && slot < numSnapshots)
        snapshotRequest.store (slot, std::memory_order_relaxed);
}

void SpectralProcessor::clearSnapshot (int slot)
{
    if (slot < 0 || slot >= numSnapshots)
        return;

    for (auto& channel : snapshotBands[(size_t) slot])
        for (auto& band : channel)
            band.store (0.0f, std::memory_order_relaxed);

    snapshotValid[(size_t) slot].store (false, std::memory_order_relaxed);
    snapshotVersion.fetch_add (1, std::memory_order_relaxed);
}

bool SpectralProcessor::hasSnapshot (int slot) const noexcept
{
    if (slot < 0 || slot >= numSnapshots)
        return false;

    return snapshotValid[(size_t) slot].load (std::memory_order_relaxed);
}

float SpectralProcessor::getSnapshotBand (int slot, int band) const noexcept
{
    if (slot < 0 || slot >= numSnapshots || band < 0 || band >= numSnapshotBands)
        return 0.0f;

    return snapshotBands[(size_t) slot][0][(size_t) band].load (std::memory_order_relaxed);
}

void SpectralProcessor::getSnapshotData (juce::MemoryBlock& destination) const
{
    juce::MemoryOutputStream out (destination, false);

    out.writeInt (0x53425356); // 'SBSV'
    out.writeInt (1);
    out.writeInt (numSnapshots);
    out.writeInt (numSnapshotBands);

    int validMask = 0;
    for (int slot = 0; slot < numSnapshots; ++slot)
        if (snapshotValid[(size_t) slot].load (std::memory_order_relaxed))
            validMask |= 1 << slot;

    out.writeInt (validMask);

    for (int slot = 0; slot < numSnapshots; ++slot)
        for (int ch = 0; ch < 2; ++ch)
            for (int band = 0; band < numSnapshotBands; ++band)
                out.writeFloat (snapshotBands[(size_t) slot][(size_t) ch][(size_t) band]
                                    .load (std::memory_order_relaxed));
}

bool SpectralProcessor::setSnapshotData (const juce::MemoryBlock& source)
{
    if (source.getSize() < 20)
        return false;

    juce::MemoryInputStream in (source, false);

    if (in.readInt() != 0x53425356 || in.readInt() != 1)
        return false;

    const int slots = in.readInt();
    const int bands = in.readInt();
    const int validMask = in.readInt();

    if (slots != numSnapshots || bands != numSnapshotBands)
        return false;

    for (int slot = 0; slot < numSnapshots; ++slot)
    {
        for (int ch = 0; ch < 2; ++ch)
            for (int band = 0; band < numSnapshotBands; ++band)
                snapshotBands[(size_t) slot][(size_t) ch][(size_t) band].store (
                    juce::jmax (0.0f, in.readFloat()), std::memory_order_relaxed);

        snapshotValid[(size_t) slot].store ((validMask & (1 << slot)) != 0,
                                            std::memory_order_relaxed);
    }

    snapshotVersion.fetch_add (1, std::memory_order_relaxed);
    return true;
}

float SpectralProcessor::getDisplayBand (int index) const noexcept
{
    if (index < 0 || index >= numDisplayBands)
        return 0.0f;

    return displayBands[(size_t) index].load (std::memory_order_relaxed);
}

} // namespace soundbash
