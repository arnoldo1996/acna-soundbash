#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>

#include <cmath>
#include <iostream>
#include <memory>
#include <string>

namespace
{
    int failures = 0;

    void check (bool condition, const juce::String& message)
    {
        if (condition)
        {
            std::cout << "PASS  " << message.toStdString() << '\n';
        }
        else
        {
            ++failures;
            std::cout << "FAIL  " << message.toStdString() << '\n';
        }
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;

    juce::AudioPluginFormatManager formatManager;
    formatManager.addDefaultFormats();

    juce::File pluginFile;

    if (argc > 1)
    {
        pluginFile = juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]);
    }
    else
    {
        pluginFile = juce::File::getCurrentWorkingDirectory()
                         .getChildFile ("build/SOUNDBASH_artefacts/Release/VST3/ACNA SOUNDBASH.vst3");
    }

    check (pluginFile.exists(), "VST3 bundle exists: " + pluginFile.getFullPathName());

    juce::OwnedArray<juce::PluginDescription> descriptions;
    juce::String formatError;

    for (int i = 0; i < formatManager.getNumFormats(); ++i)
    {
        auto* format = formatManager.getFormat (i);

        if (format->getName() == "VST3")
        {
            format->findAllTypesForFile (descriptions, pluginFile.getFullPathName());

            if (descriptions.isEmpty())
                format->findAllTypesForFile (descriptions, pluginFile.getChildFile ("Contents/x86_64-win/ACNA SOUNDBASH.vst3").getFullPathName());
        }
    }

    check (! descriptions.isEmpty(), "VST3 type discovered");

    if (descriptions.isEmpty())
        return 1;

    const auto& description = *descriptions[0];

    std::unique_ptr<juce::AudioPluginInstance> instance (
        formatManager.createPluginInstance (description, 48000.0, 512, formatError));

    check (instance != nullptr, "VST3 instance created" + (formatError.isNotEmpty() ? ": " + formatError : juce::String()));

    if (instance == nullptr)
        return 1;

    instance->enableAllBuses();
    instance->prepareToPlay (48000.0, 512);

    const int parameterCount = instance->getParameters().size();
    std::cout << "Parameters exposed: " << parameterCount << " (137 plugin + host bypass/program)\n";

    check (parameterCount >= 110 && parameterCount <= 150,
           "VST3 exposes the full SOUNDBASH parameter set without MIDI CC parameter bloat");
    check (instance->getLatencySamples() == 2047, "VST3 reports STFT latency of 2047 samples");
    check (instance->getNumPrograms() == 12, "VST3 exposes twelve factory programs");
    check (instance->getProgramName (0) == "INIT", "First program is INIT");

    juce::AudioBuffer<float> buffer (2, 512);
    buffer.clear();
    juce::MidiBuffer midi;
    midi.addEvent (juce::MidiMessage::noteOn (1, 36, 0.9f), 0);

    instance->processBlock (buffer, midi);

    bool finite = true;
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            finite = finite && std::isfinite (buffer.getSample (ch, i));

    check (finite, "VST3 processBlock produces finite output");

    juce::MemoryBlock state;
    instance->getStateInformation (state);
    check (state.getSize() > 0, "VST3 serialises parameter state");

    instance->setStateInformation (state.getData(), (int) state.getSize());

    juce::MemoryBlock restoredState;
    instance->getStateInformation (restoredState);
    check (restoredState.getSize() > 0, "VST3 restores parameter state without crashing");

    if (instance->hasEditor())
    {
        std::unique_ptr<juce::AudioProcessorEditor> editor (instance->createEditorIfNeeded());
        check (editor != nullptr, "VST3 editor created");

        if (editor != nullptr)
        {
            check (editor->getWidth() == 1280 && editor->getHeight() == 820,
                   "VST3 editor uses the 1280x820 layout");

            editor->setSize (1600, 1025);
            check (editor->getWidth() == 1600 && editor->getHeight() == 1025,
                   "VST3 editor can resize to a larger window");

            editor->setSize (960, 615);
            check (editor->getWidth() == 960 && editor->getHeight() == 615,
                   "VST3 editor can resize to a smaller window");
        }
    }

    std::cout << "-------------------\n";

    if (failures > 0)
    {
        std::cout << failures << " FAILURE(S)\n";
        return 1;
    }

    std::cout << "VST3 host validation passed.\n";
    return 0;
}
