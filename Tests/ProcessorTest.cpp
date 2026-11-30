#include "PluginProcessor.h"

#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_gui_extra/juce_gui_extra.h>

#include <array>
#include <cmath>
#include <iostream>
#include <memory>
#include <string>

namespace
{
    int failures = 0;

    void check (bool condition, const std::string& message)
    {
        if (condition)
        {
            std::cout << "PASS  " << message << '\n';
        }
        else
        {
            ++failures;
            std::cout << "FAIL  " << message << '\n';
        }
    }

    void setParameter (SOUNDBASHAudioProcessor& processor, const char* id, float value)
    {
        if (auto* parameter = processor.parameters.getParameter (id))
            parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
    }

    double rms (const juce::AudioBuffer<float>& buffer, int start, int length)
    {
        double sum = 0.0;
        int count = 0;

        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            for (int i = start; i < start + length; ++i)
            {
                const double value = buffer.getSample (ch, i);
                sum += value * value;
                ++count;
            }
        }

        return count > 0 ? std::sqrt (sum / (double) count) : 0.0;
    }

    bool allFinite (const juce::AudioBuffer<float>& buffer)
    {
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            for (int i = 0; i < buffer.getNumSamples(); ++i)
                if (! std::isfinite (buffer.getSample (ch, i)))
                    return false;

        return true;
    }

    juce::File writeTestSample (double sampleRate)
    {
        const int length = (int) sampleRate;
        juce::AudioBuffer<float> sample (2, length);
        sample.clear();

        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < length; ++i)
                sample.setSample (ch, i, 0.45f * (float) std::sin (juce::MathConstants<double>::twoPi
                                                                   * 220.0 * (double) i / sampleRate));

        const auto file = juce::File::getSpecialLocation (juce::File::tempDirectory)
                              .getChildFile ("soundbash_processor_test.wav");
        file.deleteFile();

        juce::WavAudioFormat wav;
        auto stream = std::unique_ptr<juce::FileOutputStream> (file.createOutputStream());

        if (stream == nullptr)
            return {};

        std::unique_ptr<juce::AudioFormatWriter> writer (
            wav.createWriterFor (stream.get(), sampleRate, 2, 24, {}, 0));

        if (writer == nullptr)
            return {};

        stream.release(); // the writer owns the stream on success
        writer->writeFromAudioSampleBuffer (sample, 0, sample.getNumSamples());
        writer.reset();

        return file;
    }
}

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;

    SOUNDBASHAudioProcessor processor;
    processor.prepareToPlay (48000.0, 512);

    check (processor.getLatencySamples() == 2047, "processor reports 2047 samples of latency");
    check (processor.getFftSize() == 2048, "processor uses the 2048 FFT by default");
    check (processor.getPaletteIndex() == 0, "processor starts on the first palette");

    const auto sampleFile = writeTestSample (48000.0);
    check (sampleFile.existsAsFile(), "test WAV written");

    if (! sampleFile.existsAsFile())
        return 1;

    check (processor.loadSample (sampleFile), "processor loads a WAV sample");
    check (processor.hasLoadedSample(), "processor reports a loaded sample");
    check (processor.getLoadedSampleName() == sampleFile.getFileName(), "loaded sample name is exposed to the UI");

    const auto voiceParameter = processor.parameters.getRawParameterValue (soundbash::params::voices);
    check (voiceParameter != nullptr && juce::roundToInt (voiceParameter->load()) == 8,
           "default granular polyphony is 8 voices");

    setParameter (processor, soundbash::params::grainMix, 1.0f);
    setParameter (processor, soundbash::params::spectralMix, 0.0f);
    setParameter (processor, soundbash::params::colourMix, 0.0f);
    setParameter (processor, soundbash::params::grainSize, 80.0f);
    setParameter (processor, soundbash::params::density, 20.0f);
    setParameter (processor, soundbash::params::position, 0.1f);
    setParameter (processor, soundbash::params::pitch, 0.0f);
    setParameter (processor, soundbash::params::spray, 0.0f);
    setParameter (processor, soundbash::params::reverse, 0.0f);

    constexpr int blockSize = 512;
    constexpr int totalSamples = 48000;
    juce::AudioBuffer<float> buffer (2, totalSamples);
    buffer.clear();

    bool finite = true;

    for (int start = 0; start < totalSamples; start += blockSize)
    {
        const int length = juce::jmin (blockSize, totalSamples - start);
        juce::AudioBuffer<float> block (buffer.getArrayOfWritePointers(), 2, start, length);
        juce::MidiBuffer midi;

        if (start == 0)
        {
            midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.9f), 0);
            midi.addEvent (juce::MidiMessage::noteOn (1, 67, 0.8f), 0);
        }

        processor.processBlock (block, midi);
        finite = finite && allFinite (block);
    }

    const double level = rms (buffer, 4000, totalSamples - 8000);

    check (finite, "processor sample playback is finite");
    check (level > 1.0e-4, "processor sample playback produces audio after MIDI note-on");

    setParameter (processor, soundbash::params::fftSize, 3.0f);
    juce::AudioBuffer<float> fftBlock (2, blockSize);
    fftBlock.clear();
    juce::MidiBuffer fftMidi;
    processor.processBlock (fftBlock, fftMidi);
    check (processor.getFftSize() == 4096, "processor applies the selected FFT size");
    check (processor.getLatencySamples() == 4095,
           "processor reports latency for the selected FFT size");

    setParameter (processor, soundbash::params::fftSize, 2.0f);
    fftBlock.clear();
    processor.processBlock (fftBlock, fftMidi);
    check (processor.getLatencySamples() == 2047, "processor restores default FFT latency");

    juce::AudioBuffer<float> releaseBlock (2, blockSize);
    releaseBlock.clear();
    juce::MidiBuffer releaseMidi;
    releaseMidi.addEvent (juce::MidiMessage::noteOff (1, 60), 0);
    processor.processBlock (releaseBlock, releaseMidi);
    check (allFinite (releaseBlock), "processor handles note-off without instability");

    const int morphDestination = soundbash::ModulationEngine::morph;
    check (processor.assignModulation (morphDestination, soundbash::ModulationEngine::lfo1),
           "processor assigns a modulation source to a destination");
    check (processor.getModulationSource (morphDestination) == soundbash::ModulationEngine::lfo1,
           "modulation source reads back immediately");

    juce::AudioBuffer<float> modBlock (2, blockSize);
    modBlock.clear();
    juce::MidiBuffer modMidi;
    processor.processBlock (modBlock, modMidi);

    check (processor.getModulationSource (morphDestination) == soundbash::ModulationEngine::lfo1,
           "modulation matrix reports the assigned source");
    check (std::abs (processor.getModulationDepth (morphDestination) - 0.5f) < 0.01f,
           "modulation assignment starts at 50% depth");

    check (processor.setModulationDepth (morphDestination, 0.8f),
           "processor accepts continuous modulation depth");
    check (std::abs (processor.getModulationDepth (morphDestination) - 0.8f) < 0.01f,
           "modulation depth reads back before the next audio block");
    processor.processBlock (modBlock, modMidi);
    check (std::abs (processor.getModulationDepth (morphDestination) - 0.8f) < 0.01f,
           "modulation depth updates continuously");

    check (processor.clearModulation (morphDestination),
           "processor clears modulation assignments");
    processor.processBlock (modBlock, modMidi);
    check (processor.getModulationSource (morphDestination) < 0,
           "cleared destination no longer reports a source");

    processor.setPaletteIndex (3);
    check (processor.getPaletteIndex() == 3, "processor stores the selected palette");

    check (processor.captureSpectralSnapshot (2), "processor requests a spectral snapshot");
    processor.processBlock (modBlock, modMidi);
    check (processor.hasSpectralSnapshot (2), "processor captures the requested snapshot");

    const std::array<int, SOUNDBASHAudioProcessor::numFxModules> fxOrder { 3, 0, 5, 1, 2, 4 };
    processor.setFxOrder (fxOrder);
    check (processor.getFxOrder() == fxOrder, "processor stores a custom FX chain order");

    juce::MemoryBlock state;
    processor.getStateInformation (state);
    check (state.getSize() > 0, "processor state serialises");

    auto stateXml = juce::AudioProcessor::getXmlFromBinary (state.getData(), (int) state.getSize());
    check (stateXml != nullptr && stateXml->getStringAttribute ("sampleData").isNotEmpty(),
           "state embeds the loaded sample audio");

    processor.setStateInformation (state.getData(), (int) state.getSize());
    check (processor.hasLoadedSample(), "processor restores its state and sample");

    sampleFile.deleteFile();

    SOUNDBASHAudioProcessor restored;
    restored.prepareToPlay (48000.0, 512);
    restored.setStateInformation (state.getData(), (int) state.getSize());

    check (restored.hasLoadedSample(),
           "state restores the embedded sample without the source file");
    check (restored.getPaletteIndex() == 3, "state restores the interface palette");
    check (restored.hasSpectralSnapshot (2), "state restores spectral vector snapshots");
    check (restored.getFxOrder() == fxOrder, "state restores the FX chain order");

    juce::AudioBuffer<float> restoredBuffer (2, totalSamples);
    restoredBuffer.clear();
    bool restoredFinite = true;

    for (int start = 0; start < totalSamples; start += blockSize)
    {
        const int length = juce::jmin (blockSize, totalSamples - start);
        juce::AudioBuffer<float> block (restoredBuffer.getArrayOfWritePointers(), 2, start, length);
        juce::MidiBuffer midi;

        if (start == 0)
            midi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.9f), 0);

        restored.processBlock (block, midi);
        restoredFinite = restoredFinite && allFinite (block);
    }

    check (restoredFinite, "restored sample playback is finite");
    check (rms (restoredBuffer, 4000, totalSamples - 8000) > 1.0e-4,
           "restored embedded sample produces audio");

    std::cout << "-------------------\n";

    if (failures > 0)
    {
        std::cout << failures << " FAILURE(S)\n";
        return 1;
    }

    std::cout << "Processor integration tests passed.\n";
    return 0;
}
