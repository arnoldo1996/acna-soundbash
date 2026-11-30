#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "ModKnob.h"
#include "ModulationEngine.h"
#include "SpectralProcessor.h"

#include <array>
#include <functional>
#include <memory>
#include <vector>

class SOUNDBASHAudioProcessor;

class KnobCell final : public juce::Component
{public:
    KnobCell (SOUNDBASHAudioProcessor& processor,
              int destination,
              const juce::String& name,
              const juce::String& suffix,
              const juce::String& tooltip,
              juce::Colour accent,
              const juce::String& parameterID);

    void resized() override;
    ModKnob& getKnob() noexcept { return knob; }

private:
    juce::Label label;
    ModKnob knob;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

class LabeledKnob final : public juce::Component
{
public:
    LabeledKnob (SOUNDBASHAudioProcessor& processor,
                 const juce::String& parameterID,
                 const juce::String& name,
                 const juce::String& suffix,
                 const juce::String& tooltip,
                 juce::Colour accent);

    void resized() override;
    juce::Slider& getSlider() noexcept { return knob; }

private:
    juce::Label label;
    juce::Slider knob;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

class StepEditor final : public juce::Component,
                         public juce::SettableTooltipClient,
                         private juce::Timer
{
public:
    explicit StepEditor (SOUNDBASHAudioProcessor&);
    ~StepEditor() override;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void setFromMouse (juce::Point<float> position);

    SOUNDBASHAudioProcessor& processor;
};

class XYPad final : public juce::Component,
                    public juce::SettableTooltipClient,
                    private juce::Timer
{
public:
    explicit XYPad (SOUNDBASHAudioProcessor&);
    ~XYPad() override;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void setFromMouse (juce::Point<float> position);

    SOUNDBASHAudioProcessor& processor;
};

class LevelMeter final : public juce::Component,
                         private juce::Timer
{
public:
    explicit LevelMeter (SOUNDBASHAudioProcessor&);
    ~LevelMeter() override;

    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;

    SOUNDBASHAudioProcessor& processor;
    float level = 0.0f;
};

class SpectrumDisplay final : public juce::Component,
                              private juce::Timer
{
public:
    explicit SpectrumDisplay (SOUNDBASHAudioProcessor&);
    ~SpectrumDisplay() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void updateWaterfall();

    SOUNDBASHAudioProcessor& processor;
    std::array<float, soundbash::SpectralProcessor::numDisplayBands> bands {};
    std::array<float, soundbash::SpectralProcessor::numDisplayBands> peakBands {};
    juce::Image waterfallA;
    juce::Image waterfallB;
    float outputPeak = 0.0f;
    int imageWidth = 0;
    int imageHeight = 0;
};

class SampleWaveformDisplay final : public juce::Component,
                                    private juce::Timer
{
public:
    explicit SampleWaveformDisplay (SOUNDBASHAudioProcessor&);
    ~SampleWaveformDisplay() override;

    void paint (juce::Graphics&) override;
    void setShowInput (bool shouldShowInput) { showInput = shouldShowInput; repaint(); }
    bool isShowingInput() const noexcept { return showInput; }

private:
    void timerCallback() override;

    SOUNDBASHAudioProcessor& processor;
    juce::String lastName;
    bool showInput = false;
};

class SourceVisual final : public juce::Component
{
public:
    SourceVisual (SOUNDBASHAudioProcessor&, int sourceIndex);
    void paint (juce::Graphics&) override;

private:
    SOUNDBASHAudioProcessor& processor;
    int source;
};

class ModSourceChip final : public juce::Component,
                            public juce::SettableTooltipClient
{
public:
    ModSourceChip (SOUNDBASHAudioProcessor&,
                   int sourceIndex,
                   bool compact,
                   std::function<void()> onOpen = {});

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    juce::String getTooltip() override;

private:
    SOUNDBASHAudioProcessor& processor;
    int source;
    bool compact;
    bool dragging = false;
    std::function<void()> onOpen;
    SourceVisual visual;
};

class MorphVisual final : public juce::Component,
                          public juce::SettableTooltipClient,
                          private juce::Timer
{
public:
    explicit MorphVisual (SOUNDBASHAudioProcessor&);
    ~MorphVisual() override;

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&,
                         const juce::MouseWheelDetails&) override;
    juce::String getTooltip() override;

private:
    void timerCallback() override;
    float getMorph() const;
    void setMorph (float value);
    float getVectorX() const;
    float getVectorY() const;
    void setVector (float x, float y);
    void setFromPad (juce::Point<float> position);

    juce::Rectangle<float> padArea() const;
    juce::Rectangle<float> depthArea() const;
    juce::Rectangle<float> slotArea (int slot) const;

    SOUNDBASHAudioProcessor& processor;
    bool draggingPad = false;
    bool draggingDepth = false;
    int flashSlot = -1;
    int flashTicks = 0;
};

class ModMatrixComponent final : public juce::Component,
                                 private juce::Timer
{
public:
    explicit ModMatrixComponent (SOUNDBASHAudioProcessor&);
    ~ModMatrixComponent() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Row
    {
        juce::Label number;
        juce::ComboBox source;
        juce::ComboBox destination;
        juce::Slider depth;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> sourceAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> destinationAttachment;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> depthAttachment;
    };

    void timerCallback() override;

    SOUNDBASHAudioProcessor& processor;
    std::array<std::unique_ptr<Row>, soundbash::ModulationEngine::numSlots> rows;
};

class MatrixSummary final : public juce::Component,
                            private juce::Timer
{
public:
    MatrixSummary (SOUNDBASHAudioProcessor&, std::function<void()> openMatrix);

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    SOUNDBASHAudioProcessor& processor;
    juce::TextButton openButton { "OPEN MATRIX" };
    std::function<void()> onOpen;
};

class FxChainEditor final : public juce::Component,
                            public juce::SettableTooltipClient,
                            private juce::Timer
{
public:
    explicit FxChainEditor (SOUNDBASHAudioProcessor&);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    juce::String getTooltip() override;

private:
    void timerCallback() override;
    juce::Rectangle<float> tileBounds (int index) const;
    int tileAt (juce::Point<float> position) const;
    static juce::Colour moduleColour (int module);
    bool moduleEnabled (int module) const;

    SOUNDBASHAudioProcessor& processor;
    std::array<int, 6> order { 0, 1, 2, 3, 4, 5 };
    int draggingIndex = -1;
    int dropIndex = -1;
};

class PresetBrowserPage final : public juce::Component
{
public:
    explicit PresetBrowserPage (SOUNDBASHAudioProcessor&);
    ~PresetBrowserPage() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void tick() {}

    std::function<void()> onLoadSample;

private:
    struct Entry
    {
        bool factory = false;
        int program = 0;
        juce::File file;
        juce::String name;
        juce::String category;
    };

    class Model final : public juce::ListBoxModel
    {
    public:
        explicit Model (PresetBrowserPage& o) : owner (o) {}

        int getNumRows() override;
        void paintListBoxItem (int row, juce::Graphics&, int width, int height, bool selected) override;
        void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override;
        void selectedRowsChanged (int row) override;
        juce::String getTooltipForRow (int row) override;

    private:
        PresetBrowserPage& owner;
    };

    void refresh();
    void loadSelected();
    void savePreset();
    void deleteSelected();
    bool savePresetToFile (const juce::File&);
    bool loadPresetFile (const juce::File&);
    juce::File presetDirectory() const;

    SOUNDBASHAudioProcessor& processor;
    std::vector<Entry> entries;
    Model model;
    juce::ListBox list { "Presets", &model };
    juce::TextButton loadButton { "LOAD" };
    juce::TextButton saveButton { "SAVE AS" };
    juce::TextButton deleteButton { "DELETE" };
    juce::TextButton refreshButton { "REFRESH" };
    juce::TextButton loadSampleButton { "LOAD SAMPLE" };
    juce::Label info;
    juce::Label sampleInfo;
    SampleWaveformDisplay sampleWaveform;
    std::unique_ptr<juce::FileChooser> chooser;
    int selectedRow = -1;
};
