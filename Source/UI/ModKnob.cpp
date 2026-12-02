#include "ModKnob.h"

#include "PluginProcessor.h"
#include "SoundbashTheme.h"

#include <cmath>
#include <utility>

ModKnob::ModKnob (SOUNDBASHAudioProcessor& processorToUse,
                  int destinationIndex,
                  juce::String name,
                  juce::String suffix,
                  juce::Colour accentColour)
    : processor (processorToUse),
      destination (destinationIndex),
      knobName (std::move (name)),
      accent (accentColour)
{
    setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    setTextBoxStyle (juce::Slider::TextBoxBelow, false, 68, 16);
    setColour (juce::Slider::rotarySliderFillColourId, accent);
    setColour (juce::Slider::rotarySliderOutlineColourId, soundbash::theme::panelEdge);
    setColour (juce::Slider::thumbColourId, accent.brighter (0.5f));
    setColour (juce::Slider::textBoxTextColourId, soundbash::theme::text.withAlpha (0.88f));
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setTextValueSuffix (suffix);
    setPopupDisplayEnabled (true, true, this);
    setKnobTooltip (knobName);
    setRepaintsOnMouseActivity (true);
    setMouseDragSensitivity (300);
    setScrollWheelEnabled (true);
    setVelocityBasedMode (false);
}

void ModKnob::refreshPalette()
{
    accent = soundbash::theme::remapCachedColour (accent);
    setColour (juce::Slider::rotarySliderFillColourId, accent);
    setColour (juce::Slider::rotarySliderOutlineColourId, soundbash::theme::panelEdge);
    setColour (juce::Slider::thumbColourId, accent.brighter (0.5f));
    setColour (juce::Slider::textBoxTextColourId, soundbash::theme::text.withAlpha (0.88f));
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    repaint();
}

void ModKnob::setKnobTooltip (const juce::String& text)
{
    baseTooltip = text;
    setTooltip (text);
}

juce::String ModKnob::getTooltip()
{
    juce::String text = baseTooltip;

    text << "\nValue: " << getTextFromValue (getValue());

    const int source = getModulationSource();

    if (source >= 0)
    {
        text << "\nModulated by "
             << soundbash::ModulationEngine::getSourceName (source)
             << " ("
             << juce::String (juce::roundToInt (getCurrentDepth() * 100.0f))
             << "%)";
    }

    text << "\nDrag to adjust  |  Double-click: reset  |  Shift-drag right button: fine depth"
            "\nRight-click or click the source badge: assign / edit modulation"
            "\nRight-drag: set depth  |  Drag a MOD source chip here to assign";

    return text;
}

float ModKnob::getModulationOffset() const noexcept
{
    return processor.getModulationOffset (destination);
}

float ModKnob::getBaseProportion() noexcept
{
    return (float) valueToProportionOfLength (getValue());
}

int ModKnob::getModulationSource() const noexcept
{
    return processor.getModulationSource (destination);
}

float ModKnob::getCurrentDepth() const noexcept
{
    return processor.getModulationDepth (destination);
}

void ModKnob::paint (juce::Graphics& g)
{
    const float targetOffset = processor.getModulationOffset (destination);
    displayOffset += (targetOffset - displayOffset) * 0.35f;

    Slider::paint (g);

    auto bounds = getLocalBounds().toFloat();

    const int source = getModulationSource();

    if (source >= 0)
    {
        const auto badge = juce::Rectangle<float> ((float) getWidth() - 13.0f, 4.0f, 8.0f, 8.0f);
        const auto colour = soundbash::theme::sourceColour (source);

        g.setColour (juce::Colours::black.withAlpha (0.60f));
        g.fillEllipse (badge.expanded (1.2f));
        g.setColour (colour);
        g.fillEllipse (badge);
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.fillEllipse (badge.reduced (2.4f));
    }

    if (dragOver)
    {
        g.setColour (soundbash::theme::cyan.withAlpha (0.9f));
        g.drawRoundedRectangle (bounds.reduced (2.0f), 6.0f, 2.0f);
        g.setColour (soundbash::theme::cyan.withAlpha (0.10f));
        g.fillRoundedRectangle (bounds.reduced (3.0f), 5.0f);

        g.setFont (soundbash::theme::monoFont (7.0f, true));
        g.setColour (soundbash::theme::cyan);
        g.drawText ("ASSIGN", bounds.removeFromTop (13.0f), juce::Justification::centred);
    }

    if (rightDragActive)
    {
        const auto text = juce::String (juce::roundToInt (getCurrentDepth() * 100.0f)) + "%";
        auto pill = juce::Rectangle<float> (bounds.getCentreX() - 28.0f,
                                            bounds.getY() - 2.0f,
                                            56.0f, 18.0f);

        g.setColour (soundbash::theme::panelTop.darker (0.25f));
        g.fillRoundedRectangle (pill, 4.0f);
        g.setColour (accent);
        g.drawRoundedRectangle (pill, 4.0f, 1.0f);
        g.setFont (soundbash::theme::monoFont (10.0f, true));
        g.setColour (accent.brighter (0.3f));
        g.drawText (text, pill, juce::Justification::centred);
    }
}

void ModKnob::mouseDown (const juce::MouseEvent& event)
{
    if (event.mods.isLeftButtonDown()
        && getModulationSource() >= 0
        && juce::Rectangle<int> (getWidth() - 17, 0, 17, 18).contains (event.getPosition()))
    {
        showAssignMenu();
        return;
    }

    if (event.mods.isRightButtonDown())
    {
        rightDragActive = true;
        rightDragMoved = false;
        rightDragStartY = event.y;
        rightDragStartDepth = getCurrentDepth();

        if (getModulationSource() >= 0)
        {
            processor.beginModulationDepthGesture (destination);
            rightGestureActive = true;
        }

        repaint();
        return;
    }

    Slider::mouseDown (event);
}

void ModKnob::mouseDrag (const juce::MouseEvent& event)
{
    if (rightDragActive)
    {
        if (std::abs (event.y - rightDragStartY) > 2)
            rightDragMoved = true;

        if (rightDragMoved && rightGestureActive)
        {
            const float fine = event.mods.isShiftDown() ? 0.2f : 1.0f;
            const float delta = (float) (rightDragStartY - event.y) / 120.0f * fine;
            processor.setModulationDepth (destination,
                                          juce::jlimit (-1.0f, 1.0f, rightDragStartDepth + delta));
            repaint();
        }

        return;
    }

    Slider::mouseDrag (event);
}

void ModKnob::mouseUp (const juce::MouseEvent& event)
{
    if (rightDragActive)
    {
        const bool shouldShowMenu = ! rightDragMoved;
        rightDragActive = false;

        if (rightGestureActive)
        {
            processor.endModulationDepthGesture (destination);
            rightGestureActive = false;
        }

        repaint();

        if (shouldShowMenu)
            showAssignMenu();

        return;
    }

    Slider::mouseUp (event);
}

bool ModKnob::isInterestedInDragSource (const SourceDetails& details)
{
    return details.description.toString().startsWith ("modsource:");
}

void ModKnob::itemDragEnter (const SourceDetails&)
{
    dragOver = true;
    repaint();
}

void ModKnob::itemDragExit (const SourceDetails&)
{
    dragOver = false;
    repaint();
}

void ModKnob::itemDropped (const SourceDetails& details)
{
    dragOver = false;

    const int source = details.description.toString()
                           .fromFirstOccurrenceOf ("modsource:", false, false)
                           .getIntValue();

    if (source >= 0 && source < soundbash::ModulationEngine::numSources)
    {
        if (! processor.assignModulation (destination, source))
        {
            juce::AlertWindow::showMessageBoxAsync (
                juce::MessageBoxIconType::WarningIcon,
                "ACNA SOUNDBASH",
                "All eight modulation slots are in use. Clear a slot in the MATRIX tab first.");
        }
    }

    repaint();
}

void ModKnob::showAssignMenu()
{
    juce::PopupMenu menu;
    menu.addSectionHeader (knobName.toUpperCase());

    const int currentSource = getModulationSource();

    for (int source = 0; source < soundbash::ModulationEngine::numSources; ++source)
        menu.addItem (100 + source,
                      soundbash::ModulationEngine::getSourceName (source),
                      true,
                      currentSource == source);

    menu.addSeparator();
    menu.addItem (1, "Clear modulation", currentSource >= 0);
    menu.addSeparator();
    menu.addItem (2, "Depth  +50%", currentSource >= 0);
    menu.addItem (3, "Depth  -50%", currentSource >= 0);
    menu.addItem (4, "Depth   0%", currentSource >= 0);

    juce::Component::SafePointer<ModKnob> safeThis (this);

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
                        [safeThis] (int result)
                        {
                            if (auto* knob = safeThis.getComponent())
                            {
                                if (result >= 100)
                                    knob->processor.assignModulation (knob->destination, result - 100);
                                else if (result == 1)
                                    knob->processor.clearModulation (knob->destination);
                                else if (result == 2)
                                    knob->processor.setModulationDepth (knob->destination, 0.5f);
                                else if (result == 3)
                                    knob->processor.setModulationDepth (knob->destination, -0.5f);
                                else if (result == 4)
                                    knob->processor.setModulationDepth (knob->destination, 0.0f);

                                knob->repaint();
                            }
                        });
}
