#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>

#include "ColourProcessor.h"
#include "FXProcessor.h"
#include "GranularEngine.h"
#include "ModulationEngine.h"
#include "ParameterIDs.h"
#include "SpectralProcessor.h"

#include <atomic>
#include <cstdint>

class SOUNDBASHAudioProcessor final : public juce::AudioProcessor
{
public:
    SOUNDBASHAudioProcessor();
    ~SOUNDBASHAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "SOUNDBASH"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return 12; }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;

    bool loadSample (const juce::File& file);
    juce::String getLoadedSampleName() const { return loadedSampleName; }
    bool hasLoadedSample() const { return granular.hasSample(); }

    static constexpr int sampleWaveformPoints = 256;
    float getSampleWaveform (int index) const noexcept;
    double getSampleLengthSeconds() const noexcept { return sampleLengthSeconds.load (std::memory_order_relaxed); }
    double getSampleSourceRate() const noexcept { return sampleSourceRate.load (std::memory_order_relaxed); }
    juce::String getLoadedSamplePath() const { return loadedSamplePath; }

    float getDisplayBand (int index) const;
    float getOutputPeak() const noexcept { return outputPeak.load (std::memory_order_relaxed); }
    double getLatencyMilliseconds() const;
    double getCurrentBpm() const noexcept { return currentBpm.load (std::memory_order_relaxed); }
    float getCpuLoad() const noexcept { return cpuLoad.load (std::memory_order_relaxed); }

    static constexpr int inputScopeSize = 256;
    float getInputScope (int index) const noexcept;

    int getFftSize() const noexcept { return spectral.getFftSize(); }

    bool captureSpectralSnapshot (int slot);
    void clearSpectralSnapshot (int slot);
    bool hasSpectralSnapshot (int slot) const;
    float getSpectralSnapshotBand (int slot, int band) const;

    int getPaletteIndex() const noexcept { return paletteIndex.load (std::memory_order_relaxed); }
    void setPaletteIndex (int index) noexcept;

    static constexpr int numFxModules = 6;
    void setFxOrder (const std::array<int, numFxModules>& order);
    std::array<int, numFxModules> getFxOrder() const;

    /** Advances modulation when the host is not processing audio (preview UI). */
    std::uint32_t getProcessCounter() const noexcept { return processCounter.load (std::memory_order_relaxed); }
    void pumpIdleModulation (double seconds);

    bool assignModulation (int destination, int source);
    bool clearModulation (int destination);
    bool setModulationDepth (int destination, float depth);
    void beginModulationDepthGesture (int destination);
    void endModulationDepthGesture (int destination);
    float getModulationDepth (int destination) const;
    int getModulationSource (int destination) const;
    float getModulationOffset (int destination) const;
    float getModSourceValue (int source) const;
    const soundbash::ModulationEngine& getModulationEngine() const noexcept { return modulation; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void cacheParameterPointers();
    int findModulationSlot (int destination) const;
    void applyProgram (int index);
    static float softClip (float sample) noexcept;

    void setLoadedSample (std::shared_ptr<const juce::AudioBuffer<float>> sample,
                          double sourceRate,
                          const juce::String& name,
                          const juce::String& path);
    void clearLoadedSample();
    void updateSampleWaveform (const juce::AudioBuffer<float>& sample);
    bool encodeSampleToFlac (const juce::AudioBuffer<float>& sample,
                             double sourceRate,
                             juce::MemoryBlock& destination) const;

    struct ParamPointers
    {
        std::atomic<float>* grainSize = nullptr;
        std::atomic<float>* density = nullptr;
        std::atomic<float>* position = nullptr;
        std::atomic<float>* pitch = nullptr;
        std::atomic<float>* spray = nullptr;
        std::atomic<float>* reverse = nullptr;
        std::atomic<float>* grainMix = nullptr;
        std::atomic<float>* freeze = nullptr;
        std::atomic<float>* smear = nullptr;
        std::atomic<float>* morph = nullptr;
        std::atomic<float>* freqShift = nullptr;
        std::atomic<float>* spectralMix = nullptr;
        std::atomic<float>* harmAmount = nullptr;
        std::atomic<float>* harmTilt = nullptr;
        std::atomic<float>* harmStretch = nullptr;
        std::atomic<float>* formantAmount = nullptr;
        std::atomic<float>* vowel = nullptr;
        std::atomic<float>* formantShift = nullptr;
        std::atomic<float>* formantQ = nullptr;
        std::atomic<float>* drive = nullptr;
        std::atomic<float>* fold = nullptr;
        std::atomic<float>* exciter = nullptr;
        std::atomic<float>* exciterTone = nullptr;
        std::atomic<float>* colourMix = nullptr;
        std::atomic<float>* outputGain = nullptr;
        std::atomic<float>* spectralGate = nullptr;
        std::atomic<float>* spectralVectorX = nullptr;
        std::atomic<float>* spectralVectorY = nullptr;
        std::atomic<float>* spectralTransient = nullptr;
        std::atomic<float>* fftSize = nullptr;
    };

    ParamPointers param;

    soundbash::GranularEngine granular;
    soundbash::SpectralProcessor spectral;
    soundbash::ColourProcessor colour;
    soundbash::FXProcessor fx;
    soundbash::ModulationEngine modulation;

    juce::AudioFormatManager formatManager;
    juce::String loadedSampleName { "LIVE INPUT" };
    juce::String loadedSamplePath;
    std::shared_ptr<const juce::AudioBuffer<float>> loadedSampleBuffer;
    double loadedSampleSourceRate = 0.0;
    int loadedSampleChannels = 0;
    int currentProgram = 0;

    juce::SmoothedValue<float> outputGainSmoother;
    std::atomic<float> outputPeak { 0.0f };
    std::atomic<float> cpuLoad { 0.0f };
    float pitchBendNormalised = 0.0f;
    double currentSampleRate = 48000.0;
    std::atomic<double> currentBpm { 120.0 };
    int lastOversamplingFactor = 1;
    int lastFftSize = soundbash::SpectralProcessor::defaultFftSize;
    std::array<std::atomic<float>, sampleWaveformPoints> sampleWaveform;
    std::atomic<double> sampleLengthSeconds { 0.0 };
    std::atomic<double> sampleSourceRate { 0.0 };
    std::array<std::atomic<float>, inputScopeSize> inputScope;
    std::atomic<int> inputScopeWrite { 0 };
    std::atomic<std::uint32_t> processCounter { 0 };
    std::atomic<int> paletteIndex { 0 };
    std::atomic<std::uint32_t> fxOrderPacked { 0x543210 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SOUNDBASHAudioProcessor)
};
