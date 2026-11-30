#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>

#include <array>
#include <atomic>
#include <complex>
#include <cstdint>
#include <memory>
#include <vector>

namespace soundbash
{

/**
    Streaming STFT engine for SOUNDBASH.

    Signal path inside the engine:
      analysis -> harmonic reconstruction -> formant designer -> spectral gate
      -> smear -> vector morph / freeze -> partial frequency shift -> resynthesis

    0.6 adds:
      - selectable FFT size (512, 1024, 2048, 4096) with matching latency
      - a four-corner spectral vector engine (A/B/C/D snapshot envelopes)
        with phase-coherent magnitude morphing
      - transient-aware morph depth so attacks stay intact

    Buffers are allocated for the maximum FFT size during prepare(), so changing
    the FFT size never allocates on the audio thread. The reported latency is
    currentFftSize - 1.
*/
class SpectralProcessor
{
public:
    static constexpr int minFftSize  = 512;
    static constexpr int maxFftSize  = 4096;
    static constexpr int defaultFftSize = 2048;
    static constexpr int maxFftOrder = 12;
    static constexpr int maxNumBins  = maxFftSize / 2 + 1;

    /** Default latency, kept for compatibility with older tests. */
    static constexpr int latencySamples = defaultFftSize - 1;

    static constexpr int numDisplayBands = 128;
    static constexpr int numSnapshots = 4;
    static constexpr int numSnapshotBands = 128;

    SpectralProcessor();

    void prepare (double sampleRate, int channels, int maxBlockSize);
    void reset();

    void setFftSize (int newSize);
    int getFftSize() const noexcept { return currentFftSize; }
    int getLatencySamples() const noexcept { return currentFftSize - 1; }

    void setParameters (float freeze,
                        float smear,
                        float morph,
                        float freqShiftHz,
                        float harmonicAmount,
                        float harmonicTilt,
                        float harmonicStretch,
                        float formantAmount,
                        float vowel,
                        float formantShift,
                        float formantQ,
                        float mix,
                        float gate = 0.0f,
                        float vectorX = 0.5f,
                        float vectorY = 0.5f,
                        float transientPreserve = 0.0f);

    void process (juce::AudioBuffer<float>& buffer);

    //==============================================================================
    // Spectral vector snapshots
    void requestSnapshotCapture (int slot);
    void clearSnapshot (int slot);
    bool hasSnapshot (int slot) const noexcept;
    float getSnapshotBand (int slot, int band) const noexcept;

    /** Serialises the four snapshot envelopes (linear band magnitudes). */
    void getSnapshotData (juce::MemoryBlock& destination) const;
    bool setSnapshotData (const juce::MemoryBlock& source);

    float getDisplayBand (int index) const noexcept;
    double getSampleRate() const noexcept { return sampleRate; }

private:
    struct ChannelState
    {
        std::vector<float> inputRing;
        std::vector<float> ola;
        std::vector<float> dryDelay;

        std::vector<juce::dsp::Complex<float>> timeData;
        std::vector<juce::dsp::Complex<float>> freqData;
        std::vector<juce::dsp::Complex<float>> ifftData;

        std::vector<float> magnitude;
        std::vector<float> phase;
        std::vector<float> frozenMagnitude;
        std::vector<float> frozenPhase;
        std::vector<float> smoothedMagnitude;
        std::vector<float> previousMagnitude;

        int writePos = 0;
        int dryWrite = 0;
        bool frozenValid = false;
    };

    void rebuildConfig (int newFftSize);
    juce::dsp::FFT* getFft() noexcept;

    void processFrame (std::int64_t frameStartAbsolute);
    void analyseChannel (int channel);
    void buildFormantGain();
    void updateDisplay();
    void detectFundamental();

    float wrapPhase (float value) const noexcept;
    float bandMagnitude (const std::vector<float>& magnitudes,
                         int channel,
                         int band) const noexcept;

    // Configuration
    double sampleRate = 48000.0;
    int channelCount = 2;
    float binHz = 23.4375f;
    float nyquist = 24000.0f;
    int decimationFactor = 4;

    int currentFftOrder = 11;
    int currentFftSize = defaultFftSize;
    int currentHopSize = defaultFftSize / 4;
    int currentNumBins = defaultFftSize / 2 + 1;

    // FFT + tables (sized for the maximum FFT)
    std::array<std::unique_ptr<juce::dsp::FFT>, 4> ffts;
    std::vector<float> window;
    std::vector<float> binPhaseAdvance;
    std::array<int, numSnapshotBands + 1> snapshotBinStart {};
    std::vector<int> binToSnapshotBand;

    // Per-channel state
    std::array<ChannelState, 2> channels;

    // Shared per-frame work buffers (sized for the maximum FFT)
    std::vector<float> displayMagnitude;
    std::vector<float> formantGain;
    std::vector<float> harmonicMagnitude;
    std::vector<float> blurScratch;
    std::vector<float> sourceReal;
    std::vector<float> sourceImag;
    std::vector<float> shiftedReal;
    std::vector<float> shiftedImag;
    std::vector<juce::dsp::Complex<float>> fullSpectrum;
    std::array<std::array<float, numSnapshotBands>, 2> liveBandMagnitude {};

    // Fundamental estimation (mono, decimated)
    std::vector<float> pitchRing;
    std::vector<float> pitchDecimated;
    std::vector<float> yinDifference;
    std::vector<float> yinCumulative;
    int pitchWritePos = 0;
    int pitchRingSize = 0;
    static constexpr int pitchWindow = 1024;
    float detectedF0 = 0.0f;
    int f0HoldFrames = 0;

    // Parameters (raw targets)
    float freezeAmount = 0.0f;
    float smearAmount = 0.0f;
    float morphAmount = 0.0f;
    float frequencyShiftHz = 0.0f;
    float harmonicAmount = 0.0f;
    float harmonicTiltDb = 0.0f;
    float harmonicStretch = 1.0f;
    float formantAmount = 0.0f;
    float vowelMorph = 0.0f;
    float formantShiftSemitones = 0.0f;
    float formantResonance = 2.0f;
    float wetMix = 0.0f;
    float spectralGateAmount = 0.0f;
    float vectorX = 0.5f;
    float vectorY = 0.5f;
    float transientPreserve = 0.0f;
    float currentVectorX = 0.5f;
    float currentVectorY = 0.5f;

    juce::SmoothedValue<float> mixSmoother;
    juce::SmoothedValue<float> vectorXSmoother;
    juce::SmoothedValue<float> vectorYSmoother;

    // Frame / timing state
    std::uint64_t absoluteSample = 0;
    int samplesSinceFrame = 0;
    bool freezeWasActive = false;

    // Display
    std::array<std::atomic<float>, numDisplayBands> displayBands;
    std::array<float, numDisplayBands> displaySmoothed {};

    // Spectral vector snapshots: [slot][channel][band], linear magnitude
    std::array<std::array<std::array<std::atomic<float>, numSnapshotBands>, 2>, numSnapshots>
        snapshotBands;
    std::array<std::atomic<bool>, numSnapshots> snapshotValid;
    std::atomic<int> snapshotRequest { -1 };
    std::atomic<int> snapshotVersion { 0 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpectralProcessor)
};

} // namespace soundbash
