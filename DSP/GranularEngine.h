#pragma once

#include <juce_audio_basics/juce_audio_basics.h>

#include <array>
#include <atomic>
#include <memory>

namespace soundbash
{

class GranularEngine
{
public:
    void prepare (double sampleRate, int maxBlockSize, int channels);
    void reset();

    void setSample (std::shared_ptr<const juce::AudioBuffer<float>> newSample,
                    double sourceSampleRate);

    void setParameters (float grainMilliseconds,
                        float grainsPerSecond,
                        float position,
                        float pitchSemitones,
                        float spray,
                        float reverseProbability,
                        float mix);

    void setPitchBend (float normalisedBend);
    void setVoiceCount (int count);
    void noteOn (int midiNote, float velocity);
    void noteOff (int midiNote);
    void allNotesOff();

    void process (juce::AudioBuffer<float>& audio);

    bool hasSample() const noexcept;

private:
    struct Grain
    {
        double position = 0.0;
        double increment = 1.0;
        int age = 0;
        int length = 1;
        float amplitude = 0.0f;
        bool active = false;
    };

    struct Voice
    {
        int note = -1;
        float velocity = 0.0f;
        int age = 0;
        bool active = false;
    };

    static constexpr int maxGrains = 96;
    static constexpr int maxChannels = 2;
    static constexpr int maxVoices = 16;

    void spawnGrain();
    float readSample (const juce::AudioBuffer<float>& source, int channel, double position) const;

    double sr = 44100.0;
    int channelCount = 2;
    int bufferSize = 0;
    int writeHead = 0;
    double captureSeconds = 4.0;

    juce::AudioBuffer<float> capture;
    std::shared_ptr<const juce::AudioBuffer<float>> activeSample;
    double sourceSampleRate = 44100.0;

    juce::SpinLock sampleLock;
    std::shared_ptr<const juce::AudioBuffer<float>> pendingSample;
    double pendingSourceSampleRate = 44100.0;
    std::atomic<bool> pendingSampleClear { false };
    std::atomic<bool> sampleAvailable { false };

    std::array<Grain, maxGrains> grains {};
    std::array<Voice, maxVoices> voices {};
    int voiceCount = 8;
    int voiceAgeCounter = 0;
    float pitchBendSemitones = 0.0f;

    float grainMilliseconds = 80.0f;
    float density = 12.0f;
    float position = 0.5f;
    float pitchSemitones = 0.0f;
    float spray = 0.15f;
    float reverseProbability = 0.0f;
    float wetMix = 0.5f;

    juce::SmoothedValue<float> mixSmoother;
    double spawnPhase = 0.0;
    juce::Random random;
};

} // namespace soundbash
