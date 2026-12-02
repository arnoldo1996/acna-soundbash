#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "UI/SoundbashTheme.h"

#include <juce_gui_extra/juce_gui_extra.h>

#include <cmath>
#include <memory>

#if JUCE_WINDOWS
 #include <windows.h>

namespace
{
    struct DpiUnawareSetter
    {
        DpiUnawareSetter()
        {
            SetProcessDpiAwarenessContext (DPI_AWARENESS_CONTEXT_UNAWARE);
        }
    };

    [[maybe_unused]] const DpiUnawareSetter dpiUnawareSetter;
}
#endif

class SoundbashEditorWindow final : public juce::DocumentWindow
{
public:
    explicit SoundbashEditorWindow (std::unique_ptr<juce::AudioProcessorEditor> editor)
        : DocumentWindow ("ACNA SOUNDBASH", juce::Colour (0xff07080c),
                          juce::DocumentWindow::allButtons)
    {
        setUsingNativeTitleBar (true);
        setContentOwned (editor.release(), true);
        setResizable (true, true);
        centreWithSize (getWidth(), getHeight());
        setVisible (true);
    }

    void closeButtonPressed() override
    {
        juce::JUCEApplication::getInstance()->systemRequestedQuit();
    }
};

class SoundbashEditorApplication final : public juce::JUCEApplication,
                                         private juce::Timer
{
public:
    const juce::String getApplicationName() override    { return "SOUNDBASH Editor"; }
    const juce::String getApplicationVersion() override { return "0.8.1"; }

    void initialise (const juce::String& commandLine) override
    {
        processor = std::make_unique<SOUNDBASHAudioProcessor>();
        processor->setRateAndBufferSizeDetails (48000.0, 512);
        processor->prepareToPlay (48000.0, 512);

        auto editor = std::unique_ptr<juce::AudioProcessorEditor> (processor->createEditor());
        auto* soundbashEditor = dynamic_cast<SOUNDBASHAudioProcessorEditor*> (editor.get());

        window = std::make_unique<SoundbashEditorWindow> (std::move (editor));

        if (window != nullptr)
        {
            if (commandLine.containsIgnoreCase ("large"))
                window->setContentComponentSize (1600, 1025);
            else if (commandLine.containsIgnoreCase ("small"))
                window->setContentComponentSize (960, 615);
        }

        if (soundbashEditor != nullptr)
        {
            if (commandLine.containsIgnoreCase ("matrix"))
                soundbashEditor->showPageForPreview (2);
            else if (commandLine.containsIgnoreCase ("mod"))
                soundbashEditor->showPageForPreview (1);
            else if (commandLine.containsIgnoreCase ("fx"))
                soundbashEditor->showPageForPreview (3);
            else if (commandLine.containsIgnoreCase ("browser"))
                soundbashEditor->showPageForPreview (4);

            for (int palette = 0; palette < soundbash::theme::numPalettes; ++palette)
                if (commandLine.containsIgnoreCase ("palette" + juce::String (palette)))
                {
                    processor->setPaletteIndex (palette);
                    soundbashEditor->applyPaletteForPreview (palette);
                }
        }

        if (commandLine.containsIgnoreCase ("vector"))
        {
            auto set = [this] (const char* id, float value)
            {
                if (auto* parameter = processor->parameters.getParameter (id))
                    parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
            };

            set (soundbash::params::morph, 0.85f);
            set (soundbash::params::spectralVectorX, 0.32f);
            set (soundbash::params::spectralVectorY, 0.68f);
            set (soundbash::params::smear, 0.20f);
            set (soundbash::params::spectralMix, 0.90f);
            previewVector = true;
            sendPreviewNote = true;
        }

        if (commandLine.containsIgnoreCase ("assign"))
        {
            using Mod = soundbash::ModulationEngine;
            processor->assignModulation (Mod::morph, Mod::lfo1);
            processor->setModulationDepth (Mod::morph, 0.62f);
            processor->assignModulation (Mod::grainSize, Mod::env1);
            processor->setModulationDepth (Mod::grainSize, 0.35f);
            processor->assignModulation (Mod::formantAmount, Mod::step1);
            processor->setModulationDepth (Mod::formantAmount, 0.55f);
            processor->assignModulation (Mod::drive, Mod::lfo2);
            processor->setModulationDepth (Mod::drive, 0.28f);
            sendPreviewNote = true;
        }

        if (commandLine.containsIgnoreCase ("fx"))
        {
            auto set = [this] (const char* id, float value)
            {
                if (auto* parameter = processor->parameters.getParameter (id))
                    parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
            };

            set (soundbash::params::delayOn, 1.0f);
            set (soundbash::params::delaySync, 1.0f);
            set (soundbash::params::delayDivision, 3.0f);
            set (soundbash::params::delayMix, 0.35f);
            set (soundbash::params::delayFeedback, 0.40f);
            set (soundbash::params::chorusOn, 1.0f);
            set (soundbash::params::chorusMix, 0.30f);
            set (soundbash::params::reverbOn, 1.0f);
            set (soundbash::params::reverbMix, 0.35f);
            set (soundbash::params::phaserOn, 1.0f);
            set (soundbash::params::phaserRate, 0.42f);
            set (soundbash::params::phaserDepth, 0.65f);
            set (soundbash::params::phaserMix, 0.40f);
            set (soundbash::params::crusherOn, 1.0f);
            set (soundbash::params::crusherBits, 7.0f);
            set (soundbash::params::crusherDownsample, 3.0f);
            set (soundbash::params::crusherMix, 0.35f);
            set (soundbash::params::filterOn, 1.0f);
            set (soundbash::params::filterMode, 0.0f);
            set (soundbash::params::filterCutoff, 1800.0f);
            set (soundbash::params::filterResonance, 1.8f);
            set (soundbash::params::filterMix, 0.75f);

            processor->setFxOrder ({ 3, 0, 5, 1, 2, 4 });
        }

        startTimerHz (30);
    }

    void shutdown() override
    {
        stopTimer();
        window.reset();
        processor.reset();
    }

private:
    void timerCallback() override
    {
        juce::AudioBuffer<float> block (2, 512);
        juce::MidiBuffer midi;

        if (sendPreviewNote && previewBlock == 0)
            midi.addEvent (juce::MidiMessage::noteOn (1, 48, 0.9f), 0);

        ++previewBlock;

        for (int i = 0; i < block.getNumSamples(); ++i)
        {
            const double time = testPhase + (double) i / 48000.0;
            const float value = 0.16f * (float) std::sin (juce::MathConstants<double>::twoPi * 55.0 * time)
                              + 0.10f * (float) std::sin (juce::MathConstants<double>::twoPi * 220.0 * time)
                              + 0.06f * (float) std::sin (juce::MathConstants<double>::twoPi * 440.0 * time)
                              + 0.04f * (float) std::sin (juce::MathConstants<double>::twoPi * 880.0 * time);

            block.setSample (0, i, value);
            block.setSample (1, i, value);
        }

        testPhase += (double) block.getNumSamples() / 48000.0;
        processor->processBlock (block, midi);

        if (previewVector)
        {
            if (previewBlock == 30) processor->captureSpectralSnapshot (0);
            if (previewBlock == 45) processor->captureSpectralSnapshot (1);
            if (previewBlock == 60) processor->captureSpectralSnapshot (2);
            if (previewBlock == 75) processor->captureSpectralSnapshot (3);
        }
    }

    std::unique_ptr<SOUNDBASHAudioProcessor> processor;
    std::unique_ptr<SoundbashEditorWindow> window;
    double testPhase = 0.0;
    bool sendPreviewNote = false;
    bool previewVector = false;
    int previewBlock = 0;
};

START_JUCE_APPLICATION (SoundbashEditorApplication)
