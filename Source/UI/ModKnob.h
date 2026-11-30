#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

class SOUNDBASHAudioProcessor;

/**
    Rotary control with SOUNDBASH modulation affordances:

      - animated modulation ring (drawn by SoundbashLookAndFeel)
      - right-click: assign a source / clear / set depth
      - right-drag: continuously adjust modulation depth
      - drag and drop: drop a mod source chip onto the knob
      - tooltip includes the current assignment and gestures
*/
class ModKnob final : public juce::Slider,
                      public juce::DragAndDropTarget
{
public:
    ModKnob (SOUNDBASHAudioProcessor& processorToUse,
             int destinationIndex,
             juce::String knobName,
             juce::String suffix,
             juce::Colour accentColour);

    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

    bool isInterestedInDragSource (const SourceDetails&) override;
    void itemDragEnter (const SourceDetails&) override;
    void itemDragExit (const SourceDetails&) override;
    void itemDropped (const SourceDetails&) override;

    juce::String getTooltip() override;
    void setKnobTooltip (const juce::String& text);
    void refreshPalette();
    float getSmoothedModulationOffset() const noexcept { return displayOffset; }

    int getDestination() const noexcept { return destination; }
    float getModulationOffset() const noexcept;
    float getBaseProportion() noexcept;
    int getModulationSource() const noexcept;
    float getCurrentDepth() const noexcept;
    juce::Colour getAccent() const noexcept { return accent; }
    juce::String getKnobName() const { return knobName; }

private:
    void showAssignMenu();

    SOUNDBASHAudioProcessor& processor;
    int destination;
    juce::String knobName;
    juce::String baseTooltip;
    juce::Colour accent;

    bool rightDragActive = false;
    bool rightDragMoved = false;
    bool rightGestureActive = false;
    int rightDragStartY = 0;
    float rightDragStartDepth = 0.0f;

    bool dragOver = false;
    float displayOffset = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ModKnob)
};
