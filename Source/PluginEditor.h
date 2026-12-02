#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>

#include "PluginProcessor.h"
#include "UI/Components.h"
#include "UI/ModKnob.h"
#include "UI/SoundbashLookAndFeel.h"

#include <array>
#include <functional>
#include <memory>

class MainPage final : public juce::Component
{
public:
    MainPage (SOUNDBASHAudioProcessor&, std::function<void(int)> switchTab);

    void paint (juce::Graphics&) override;
    void resized() override;
    void tick();

    std::function<void()> onLoadSample;

private:
    void createKnob (int destination, const juce::String& parameterID,
                     const juce::String& name, const juce::String& suffix,
                     const juce::String& tooltip, juce::Colour accent);

    SOUNDBASHAudioProcessor& processor;
    std::function<void(int)> onSwitchTab;

    SpectrumDisplay spectrum;
    SampleWaveformDisplay sampleWaveform;
    MorphVisual morph;
    LevelMeter outputMeter;
    MatrixSummary matrixSummary;

    std::array<std::unique_ptr<KnobCell>, 24> knobs;
    std::array<std::unique_ptr<ModSourceChip>, 5> chips;
    std::unique_ptr<LabeledKnob> voices;
    std::unique_ptr<KnobCell> gateKnob;

    juce::TextButton loadButton { "LOAD SAMPLE" };
    juce::TextButton sourceViewButton { "VIEW INPUT" };
    juce::TextButton freezeButton { "FREEZE" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> freezeAttachment;
    juce::ComboBox fftSize;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> fftAttachment;
};

class ModPage final : public juce::Component
{
public:
    ModPage (SOUNDBASHAudioProcessor&, std::function<void()> openMatrix);

    void paint (juce::Graphics&) override;
    void resized() override;
    void tick();

private:
    void createLfoCard (int index, int cardX, juce::Colour colour);
    void createEnvCard (int index, int cardX, juce::Colour colour);
    void createStepCard (int cardX);
    void createRandomCard (int cardX);
    void createXyCard (int cardX);

    SOUNDBASHAudioProcessor& processor;

    std::array<std::unique_ptr<ModSourceChip>, 7> chips;
    std::array<std::unique_ptr<LabeledKnob>, 19> knobs;
    std::array<std::unique_ptr<juce::ComboBox>, 5> combos;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>, 5> comboAttachments;
    std::array<std::unique_ptr<juce::TextButton>, 9> buttons;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>, 9> buttonAttachments;

    std::unique_ptr<StepEditor> stepEditor;
    std::unique_ptr<XYPad> xyPad;
    MatrixSummary matrixSummary;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ModPage)
};

class MatrixPage final : public juce::Component,
                         private juce::Timer
{
public:
    explicit MatrixPage (SOUNDBASHAudioProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    SOUNDBASHAudioProcessor& processor;
    ModMatrixComponent matrix;
};

class FxPage final : public juce::Component
{
public:
    explicit FxPage (SOUNDBASHAudioProcessor&);

    void paint (juce::Graphics&) override;
    void resized() override;
    void tick();

private:
    SOUNDBASHAudioProcessor& processor;
    std::array<std::unique_ptr<KnobCell>, 22> knobs;
    std::array<std::unique_ptr<ModSourceChip>, 5> chips;

    juce::TextButton delayOn;
    juce::TextButton chorusOn;
    juce::TextButton reverbOn;
    juce::TextButton delaySync;
    juce::TextButton phaserOn;
    juce::TextButton crusherOn;
    juce::TextButton filterOn;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>, 7> buttonAttachments;

    juce::ComboBox delayDivision;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> divisionAttachment;
    juce::ComboBox filterMode;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> filterModeAttachment;
    juce::ComboBox oversampling;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> oversamplingAttachment;

    FxChainEditor chainEditor;
    LevelMeter meter;
};

class SOUNDBASHAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                            public juce::DragAndDropContainer,
                                            private juce::Timer
{
public:
    explicit SOUNDBASHAudioProcessorEditor (SOUNDBASHAudioProcessor&);
    ~SOUNDBASHAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;

    void showPageForPreview (int index) { showPage (index); }
    void applyPaletteForPreview (int index) { applyPalette (index); }

private:
    void timerCallback() override;
    void showPage (int index);
    void loadSampleFile();
    void updatePrograms();
    void applyPalette (int index);
    void applyBrandPalette();
    void remapComponentColours (juce::Component& component);
    void updateDesignScale();
    void applyDesignTransform (juce::Component& component);

    SOUNDBASHAudioProcessor& processor;
    SoundbashLookAndFeel lookAndFeel;

    MainPage mainPage;
    ModPage modPage;
    MatrixPage matrixPage;
    FxPage fxPage;
    PresetBrowserPage browserPage;

    std::array<juce::TextButton, 5> tabButtons;
    juce::ComboBox presetBox;
    juce::ComboBox paletteBox;
    juce::TextButton previousProgram { "<" };
    juce::TextButton nextProgram { ">" };
    juce::Label statusLabel;
    juce::TooltipWindow tooltipWindow;

    std::unique_ptr<juce::FileChooser> chooser;

    int currentPage = 0;
    int lastProgram = -1;
    std::uint32_t lastProcessCounter = 0;
    int idleTicks = 0;
    float uiScale = 1.0f;
    float uiOffsetX = 0.0f;
    float uiOffsetY = 0.0f;

    static constexpr int designWidth = 1280;
    static constexpr int designHeight = 820;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SOUNDBASHAudioProcessorEditor)
};
