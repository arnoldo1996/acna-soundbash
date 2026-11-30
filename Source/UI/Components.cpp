#include "Components.h"

#include "ModulationEngine.h"
#include "PluginProcessor.h"
#include "SoundbashTheme.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace
{
    using namespace soundbash;

    float rawValue (SOUNDBASHAudioProcessor& processor, const char* id)
    {
        if (auto* value = processor.parameters.getRawParameterValue (id))
            return value->load (std::memory_order_relaxed);

        return 0.0f;
    }

    int rawChoice (SOUNDBASHAudioProcessor& processor, const char* id)
    {
        return juce::roundToInt (rawValue (processor, id));
    }

    bool sourceEnabled (SOUNDBASHAudioProcessor& processor, int source)
    {
        switch (source)
        {
            case 0: return rawValue (processor, params::enableLfo1) > 0.5f;
            case 1: return rawValue (processor, params::enableLfo2) > 0.5f;
            case 2: return rawValue (processor, params::enableEnv1) > 0.5f;
            case 3: return rawValue (processor, params::enableEnv2) > 0.5f;
            case 4: return rawValue (processor, params::enableStep) > 0.5f;
            case 5: return rawValue (processor, params::enableRandom) > 0.5f;
            case 6:
            case 7: return rawValue (processor, params::enableXY) > 0.5f;
            default: return false;
        }
    }

    juce::Colour heatColour (float level)
    {
        level = juce::jlimit (0.0f, 1.0f, std::pow (level, 1.80f));

        const auto floorColour = theme::wellTop();
        const auto deep = theme::purple.darker (0.72f);
        const auto mid = theme::purple;
        const auto warm = theme::amber;
        const auto hot = theme::amber.brighter (0.16f);

        if (level < 0.20f)
            return floorColour;
        if (level < 0.46f)
            return floorColour.interpolatedWith (deep, (level - 0.20f) / 0.26f);
        if (level < 0.68f)
            return deep.interpolatedWith (mid, (level - 0.46f) / 0.22f);
        if (level < 0.86f)
            return mid.interpolatedWith (warm, (level - 0.68f) / 0.18f);

        return warm.interpolatedWith (hot, (level - 0.86f) / 0.14f);
    }

    float lfoShapeValue (int shape, float phase)
    {
        switch (shape)
        {
            case 1: return 1.0f - 4.0f * std::abs (phase - 0.5f);
            case 2: return 2.0f * phase - 1.0f;
            case 3: return phase < 0.5f ? 1.0f : -1.0f;
            case 4:
            {
                const int step = juce::jlimit (0, 7, (int) (phase * 8.0f));
                const float noise = std::sin ((float) step * 12.9898f) * 43758.5453f;
                return (noise - std::floor (noise)) * 2.0f - 1.0f;
            }
            case 0:
            default: return std::sin (juce::MathConstants<float>::twoPi * phase);
        }
    }

    juce::Rectangle<float> plotAreaFor (juce::Rectangle<int> localBounds)
    {
        auto plot = localBounds.toFloat().reduced (10.0f, 6.0f);
        plot.removeFromTop (22.0f);
        plot.removeFromLeft (28.0f);
        plot.removeFromBottom (13.0f);
        return plot;
    }

    juce::String frequencyLabel (float frequency)
    {
        if (frequency >= 1000.0f)
            return juce::String (frequency / 1000.0f, frequency >= 10000.0f ? 0 : 0) + "k";

        return juce::String (juce::roundToInt (frequency));
    }
}

//==============================================================================
KnobCell::KnobCell (SOUNDBASHAudioProcessor& processor,
                    int destination,
                    const juce::String& name,
                    const juce::String& suffix,
                    const juce::String& tooltip,
                    juce::Colour accent,
                    const juce::String& parameterID)
    : knob (processor, destination, name, suffix, accent)
{
    label.setText (name, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (theme::font (8.8f, true));
    label.setColour (juce::Label::textColourId, theme::muted);
    label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (label);

    knob.setKnobTooltip (tooltip);
    addAndMakeVisible (knob);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.parameters, parameterID, knob);

    knob.textFromValueFunction = [] (double value)
    {
        return juce::String (value, 2);
    };

    knob.valueFromTextFunction = [] (const juce::String& text)
    {
        return text.getDoubleValue();
    };

    knob.setNumDecimalPlacesToDisplay (2);
    knob.setMouseDragSensitivity (300);

    if (auto* parameter = processor.parameters.getParameter (parameterID))
        knob.setDoubleClickReturnValue (true,
                                        parameter->convertFrom0to1 (parameter->getDefaultValue()));
}

void KnobCell::resized()
{
    auto bounds = getLocalBounds();
    label.setBounds (bounds.removeFromTop (13));
    knob.setBounds (bounds);
}

//==============================================================================
LabeledKnob::LabeledKnob (SOUNDBASHAudioProcessor& processor,
                          const juce::String& parameterID,
                          const juce::String& name,
                          const juce::String& suffix,
                          const juce::String& tooltip,
                          juce::Colour accent)
{
    label.setText (name, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (theme::font (8.5f, true));
    label.setColour (juce::Label::textColourId, theme::muted);
    label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (label);

    knob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    knob.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 15);
    knob.setColour (juce::Slider::rotarySliderFillColourId, accent);
    knob.setColour (juce::Slider::rotarySliderOutlineColourId, theme::panelEdge);
    knob.setColour (juce::Slider::thumbColourId, accent.brighter (0.5f));
    knob.setColour (juce::Slider::textBoxTextColourId, theme::text.withAlpha (0.88f));
    knob.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    knob.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    knob.setTextValueSuffix (suffix);
    knob.setTooltip (tooltip);
    knob.setPopupDisplayEnabled (true, true, this);
    addAndMakeVisible (knob);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.parameters, parameterID, knob);

    knob.textFromValueFunction = [] (double value)
    {
        return juce::String (value, 2);
    };

    knob.valueFromTextFunction = [] (const juce::String& text)
    {
        return text.getDoubleValue();
    };

    knob.setNumDecimalPlacesToDisplay (2);
    knob.setMouseDragSensitivity (300);

    if (auto* parameter = processor.parameters.getParameter (parameterID))
        knob.setDoubleClickReturnValue (true,
                                        parameter->convertFrom0to1 (parameter->getDefaultValue()));
}

void LabeledKnob::resized()
{
    auto bounds = getLocalBounds();
    label.setBounds (bounds.removeFromTop (11));
    knob.setBounds (bounds);
}

//==============================================================================
StepEditor::StepEditor (SOUNDBASHAudioProcessor& processorToUse)
    : processor (processorToUse)
{
    setTooltip ("Click and drag to draw the 16-step modulation sequence.");
    startTimerHz (30);
}

StepEditor::~StepEditor()
{
    stopTimer();
}

void StepEditor::timerCallback()
{
    repaint();
}

void StepEditor::setFromMouse (juce::Point<float> position)
{
    auto area = getLocalBounds().toFloat().reduced (4.0f, 6.0f);

    if (area.getWidth() <= 0.0f || area.getHeight() <= 0.0f)
        return;

    const int index = juce::jlimit (0, 15, (int) (((position.x - area.getX()) / area.getWidth()) * 16.0f));
    const float value = juce::jlimit (0.0f, 1.0f,
                                      1.0f - (position.y - area.getY()) / area.getHeight());

    if (auto* parameter = processor.parameters.getParameter (params::stepValue[index]))
        parameter->setValueNotifyingHost (value);

    repaint();
}

void StepEditor::mouseDown (const juce::MouseEvent& event)
{
    setFromMouse (event.position);
}

void StepEditor::mouseDrag (const juce::MouseEvent& event)
{
    setFromMouse (event.position);
}

void StepEditor::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced (1.0f);
    theme::drawWell (g, bounds, 5.0f);

    auto area = getLocalBounds().toFloat().reduced (4.0f, 6.0f);
    const float barWidth = area.getWidth() / 16.0f;
    const int currentStep = processor.getModulationEngine().getCurrentStep();

    for (int i = 0; i < 16; ++i)
    {
        const float value = processor.getModulationEngine().getStepValue (i);
        auto bar = juce::Rectangle<float> (area.getX() + (float) i * barWidth + 1.0f,
                                           area.getY(),
                                           juce::jmax (1.0f, barWidth - 2.0f),
                                           area.getHeight());

        g.setColour (theme::text.withAlpha (i == currentStep ? 0.12f : 0.045f));
        g.fillRoundedRectangle (bar, 2.0f);

        auto fill = bar.withTop (bar.getBottom() - bar.getHeight() * (0.08f + 0.92f * value));
        g.setColour (theme::sourceColour (4).withAlpha (i == currentStep ? 0.98f : 0.58f));
        g.fillRoundedRectangle (fill, 2.0f);

        if (i == currentStep)
        {
            g.setColour (theme::pink.withAlpha (0.55f));
            g.drawRoundedRectangle (bar.reduced (0.5f), 2.0f, 1.0f);
        }

        g.setFont (theme::font (6.5f, true));
        g.setColour (i == currentStep ? theme::text : theme::muted.withAlpha (0.6f));
        g.drawText (juce::String (i + 1),
                    (int) bar.getX() - 1, (int) bar.getBottom() - 9,
                    (int) bar.getWidth() + 2, 9, juce::Justification::centred);
    }
}

//==============================================================================
XYPad::XYPad (SOUNDBASHAudioProcessor& processorToUse)
    : processor (processorToUse)
{
    setTooltip ("XY macro pad. Drag to set the X and Y modulation sources.");
    startTimerHz (30);
}

XYPad::~XYPad()
{
    stopTimer();
}

void XYPad::timerCallback()
{
    repaint();
}

void XYPad::setFromMouse (juce::Point<float> position)
{
    auto area = getLocalBounds().toFloat().reduced (6.0f);

    if (area.getWidth() <= 0.0f || area.getHeight() <= 0.0f)
        return;

    const float x = juce::jlimit (0.0f, 1.0f, (position.x - area.getX()) / area.getWidth());
    const float y = juce::jlimit (0.0f, 1.0f, 1.0f - (position.y - area.getY()) / area.getHeight());

    if (auto* parameter = processor.parameters.getParameter (params::xyX))
        parameter->setValueNotifyingHost (x);

    if (auto* parameter = processor.parameters.getParameter (params::xyY))
        parameter->setValueNotifyingHost (y);

    repaint();
}

void XYPad::mouseDown (const juce::MouseEvent& event)
{
    setFromMouse (event.position);
}

void XYPad::mouseDrag (const juce::MouseEvent& event)
{
    setFromMouse (event.position);
}

void XYPad::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced (1.0f);
    theme::drawWell (g, bounds, 5.0f);

    auto area = getLocalBounds().toFloat().reduced (6.0f);

    for (int i = 1; i < 4; ++i)
    {
        g.setColour (theme::text.withAlpha (0.05f));
        g.drawVerticalLine ((int) (area.getX() + area.getWidth() * i / 4.0f),
                            area.getY(), area.getBottom());
        g.drawHorizontalLine ((int) (area.getY() + area.getHeight() * i / 4.0f),
                              area.getX(), area.getRight());
    }

    const float x = juce::jlimit (0.0f, 1.0f, rawValue (processor, params::xyX));
    const float y = juce::jlimit (0.0f, 1.0f, rawValue (processor, params::xyY));
    const float dotX = area.getX() + x * area.getWidth();
    const float dotY = area.getBottom() - y * area.getHeight();

    g.setColour (theme::cyan.withAlpha (0.18f));
    g.fillEllipse (dotX - 11.0f, dotY - 11.0f, 22.0f, 22.0f);
    g.setColour (theme::cyan);
    g.fillEllipse (dotX - 3.0f, dotY - 3.0f, 6.0f, 6.0f);
    g.setColour (theme::cyan.withAlpha (0.35f));
    g.drawVerticalLine ((int) dotX, area.getY(), area.getBottom());
    g.drawHorizontalLine ((int) dotY, area.getX(), area.getRight());

    g.setFont (theme::font (8.0f, true));
    g.setColour (theme::text.withAlpha (0.8f));
    g.drawText ("X " + juce::String (juce::roundToInt (x * 100.0f)) + "%",
                (int) area.getX(), (int) area.getBottom() + 2,
                70, 10, juce::Justification::left);
    g.drawText ("Y " + juce::String (juce::roundToInt (y * 100.0f)) + "%",
                (int) area.getRight() - 70, (int) area.getBottom() + 2,
                70, 10, juce::Justification::right);
}

//==============================================================================
LevelMeter::LevelMeter (SOUNDBASHAudioProcessor& processorToUse)
    : processor (processorToUse)
{
    setInterceptsMouseClicks (false, false);
    startTimerHz (30);
}

LevelMeter::~LevelMeter()
{
    stopTimer();
}

void LevelMeter::timerCallback()
{
    level = juce::jmax (processor.getOutputPeak(), level * 0.86f);
    repaint();
}

void LevelMeter::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (theme::panelEdge.withAlpha (0.55f));
    g.fillRoundedRectangle (bounds, 3.0f);

    const int segments = 24;
    const float gap = 1.0f;
    const float segmentWidth = (bounds.getWidth() - gap * (segments - 1)) / segments;
    const int lit = juce::jlimit (0, segments, (int) std::round (level * segments));

    for (int i = 0; i < segments; ++i)
    {
        const float x = bounds.getX() + (float) i * (segmentWidth + gap);
        const auto colour = i < 15 ? theme::lime
                          : i < 20 ? theme::amber
                                   : theme::red;
        g.setColour (i < lit ? colour : theme::panelEdge.withAlpha (0.35f));
        g.fillRoundedRectangle (x, bounds.getY(), segmentWidth, bounds.getHeight(), 1.0f);
    }
}


//==============================================================================
SpectrumDisplay::SpectrumDisplay (SOUNDBASHAudioProcessor& processorToUse)
    : processor (processorToUse)
{
    startTimerHz (30);
}

SpectrumDisplay::~SpectrumDisplay()
{
    stopTimer();
}

void SpectrumDisplay::resized()
{
    const auto plot = plotAreaFor (getLocalBounds());
    imageWidth = juce::jmax (1, (int) plot.getWidth());
    imageHeight = juce::jmax (1, (int) plot.getHeight());
    waterfallA = juce::Image (juce::Image::ARGB, imageWidth, imageHeight, true);
    waterfallB = juce::Image (juce::Image::ARGB, imageWidth, imageHeight, true);
}

void SpectrumDisplay::timerCallback()
{
    const int count = (int) bands.size();
    std::array<float, soundbash::SpectralProcessor::numDisplayBands> raw {};

    for (int i = 0; i < count; ++i)
        raw[(size_t) i] = juce::jlimit (0.0f, 1.0f, processor.getDisplayBand (i));

    for (int i = 0; i < count; ++i)
    {
        const float left = raw[(size_t) juce::jmax (0, i - 1)];
        const float right = raw[(size_t) juce::jmin (count - 1, i + 1)];
        const float target = 0.25f * left + 0.50f * raw[(size_t) i] + 0.25f * right;

        bands[(size_t) i] = juce::jmax (target, bands[(size_t) i] * 0.86f);
        peakBands[(size_t) i] = juce::jmax (bands[(size_t) i],
                                            peakBands[(size_t) i] * 0.986f);
    }

    outputPeak = juce::jmax (processor.getOutputPeak(), outputPeak * 0.82f);
    updateWaterfall();
    repaint();
}

void SpectrumDisplay::updateWaterfall()
{
    if (imageWidth <= 0 || imageHeight <= 0
        || waterfallA.isNull() || waterfallB.isNull())
        return;

    juce::Graphics g (waterfallB);
    g.fillAll (theme::wellTop());
    g.drawImageAt (waterfallA, -2, 0);

    const float cellHeight = (float) imageHeight / (float) bands.size();

    for (int band = 0; band < (int) bands.size(); ++band)
    {
        const float y = (float) imageHeight - (float) (band + 1) * cellHeight;
        g.setColour (heatColour (bands[(size_t) band]));
        g.fillRect ((float) imageWidth - 2.0f, y, 2.0f, cellHeight + 1.0f);
    }

    std::swap (waterfallA, waterfallB);
}

void SpectrumDisplay::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    theme::drawPanel (g, bounds, theme::cyan, "SPECTROGRAM");

    const auto plot = plotAreaFor (getLocalBounds());

    g.setColour (theme::wellTop());
    g.fillRect (plot);
    g.drawImage (waterfallA, plot, juce::RectanglePlacement::stretchToFit, false);

    auto xForFrequency = [&] (float frequency)
    {
        return plot.getX() + plot.getWidth()
               * std::log (frequency / 20.0f) / std::log (1000.0f);
    };

    // Frequency grid and labels.
    const float frequencies[] = { 20.0f, 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f,
                                  2000.0f, 5000.0f, 10000.0f, 20000.0f };

    g.setFont (theme::monoFont (6.5f, true));

    for (float frequency : frequencies)
    {
        const float x = xForFrequency (frequency);
        g.setColour (theme::text.withAlpha (0.075f));
        g.drawVerticalLine ((int) x, plot.getY(), plot.getBottom());
        g.setColour (theme::muted.withAlpha (0.72f));
        g.drawText (frequencyLabel (frequency),
                    (int) x - 15, (int) plot.getBottom() + 1, 30, 10,
                    juce::Justification::centred);
    }

    // dB grid and labels.
    const int dbLines[] = { 0, -20, -40, -60, -80 };

    for (int db : dbLines)
    {
        const float normalised = (float) (db + 80) / 80.0f;
        const float y = plot.getBottom() - normalised * plot.getHeight();

        g.setColour (theme::text.withAlpha (db == 0 ? 0.12f : 0.055f));
        g.drawHorizontalLine ((int) y, plot.getX(), plot.getRight());
        g.setColour (theme::muted.withAlpha (0.62f));
        g.drawText (juce::String (db),
                    (int) plot.getX() - 26, (int) y - 5, 22, 10,
                    juce::Justification::right);
    }

    g.setFont (theme::monoFont (6.5f, true));
    g.setColour (theme::muted.withAlpha (0.75f));
    g.drawText ("dB", (int) plot.getX() - 26, (int) plot.getY() - 11, 22, 10,
                juce::Justification::right);

    // Soft frame.
    g.setColour (juce::Colours::white.withAlpha (0.04f));
    g.drawHorizontalLine ((int) plot.getBottom() - 1, plot.getX(), plot.getRight());
    g.drawVerticalLine ((int) plot.getRight() - 1, plot.getY(), plot.getBottom());
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawRect (plot.expanded (0.5f), 1.0f);

    // Spectrum curve and filled body.
    juce::Path curve;
    juce::Path peakCurve;
    juce::Path body;

    for (int i = 0; i < (int) bands.size(); ++i)
    {
        const float x = plot.getX() + plot.getWidth() * (float) i
                                          / (float) (bands.size() - 1);
        const float y = plot.getBottom() - juce::jlimit (0.0f, 1.0f, bands[(size_t) i])
                                             * plot.getHeight();
        const float peakY = plot.getBottom()
                            - juce::jlimit (0.0f, 1.0f, peakBands[(size_t) i])
                                  * plot.getHeight();

        if (i == 0)
        {
            curve.startNewSubPath (x, y);
            peakCurve.startNewSubPath (x, peakY);
            body.startNewSubPath (x, plot.getBottom());
            body.lineTo (x, y);
        }
        else
        {
            curve.lineTo (x, y);
            peakCurve.lineTo (x, peakY);
            body.lineTo (x, y);
        }
    }

    body.lineTo (plot.getRight(), plot.getBottom());
    body.closeSubPath();

    g.setGradientFill (juce::ColourGradient (theme::cyan.withAlpha (0.20f),
                                             plot.getX(), plot.getY(),
                                             theme::cyan.withAlpha (0.015f),
                                             plot.getX(), plot.getBottom(), false));
    g.fillPath (body);

    g.setColour (theme::text.withAlpha (0.28f));
    g.strokePath (peakCurve, juce::PathStrokeType (0.9f, juce::PathStrokeType::curved,
                                                    juce::PathStrokeType::rounded));

    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.strokePath (curve, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));
    g.setColour (theme::text.withAlpha (0.92f));
    g.strokePath (curve, juce::PathStrokeType (1.25f, juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));

    // Strongest-band marker.
    int strongest = 0;
    float strongestLevel = 0.0f;

    for (int i = 0; i < (int) bands.size(); ++i)
        if (bands[(size_t) i] > strongestLevel)
        {
            strongestLevel = bands[(size_t) i];
            strongest = i;
        }

    if (strongestLevel > 0.08f)
    {
        const float x = plot.getX() + plot.getWidth() * (float) strongest
                                          / (float) (bands.size() - 1);
        g.setColour (theme::cyan.withAlpha (0.80f));
        juce::Path marker;
        marker.startNewSubPath (x - 3.5f, plot.getY() + 1.0f);
        marker.lineTo (x + 3.5f, plot.getY() + 1.0f);
        marker.lineTo (x, plot.getY() + 6.0f);
        marker.closeSubPath();
        g.fillPath (marker);
    }

    // Output peak meter along the right edge.
    const auto meter = juce::Rectangle<float> (plot.getRight() - 3.0f, plot.getY(),
                                               3.0f, plot.getHeight());
    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillRect (meter);
    g.setColour (theme::amber.withAlpha (0.80f));
    g.fillRect (meter.withTop (meter.getBottom()
                               - meter.getHeight() * juce::jlimit (0.0f, 1.0f, outputPeak)));

    // Header status.
    g.setFont (theme::monoFont (7.5f, true));
    g.setColour (theme::lime);
    g.fillEllipse (bounds.getRight() - 200.0f, bounds.getY() + 12.0f, 4.0f, 4.0f);
    g.drawText ("LIVE", (int) bounds.getRight() - 192, (int) bounds.getY() + 8,
                32, 11, juce::Justification::centredLeft);

    g.setColour (theme::muted);
    g.drawText ("FFT " + juce::String (processor.getFftSize()),
                (int) bounds.getRight() - 150, (int) bounds.getY() + 8,
                66, 11, juce::Justification::centredRight);
}

//==============================================================================
SampleWaveformDisplay::SampleWaveformDisplay (SOUNDBASHAudioProcessor& processorToUse)
    : processor (processorToUse)
{
    startTimerHz (20);
}

SampleWaveformDisplay::~SampleWaveformDisplay()
{
    stopTimer();
}

void SampleWaveformDisplay::timerCallback()
{
    repaint();
}

void SampleWaveformDisplay::paint (juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat().reduced (2.0f);
    theme::drawWell (g, area, 6.0f);

    auto wave = area.reduced (8.0f, 8.0f);

    for (int i = 1; i < 8; ++i)
    {
        const float x = wave.getX() + wave.getWidth() * (float) i / 8.0f;
        g.setColour (theme::text.withAlpha (0.05f));
        g.drawVerticalLine ((int) x, wave.getY(), wave.getBottom());
    }

    const float centreY = wave.getCentreY();
    const bool inputMode = showInput || ! processor.hasLoadedSample();

    if (inputMode)
    {
        g.setColour (theme::panelEdge);
        g.drawHorizontalLine ((int) centreY, wave.getX(), wave.getRight());

        const int points = SOUNDBASHAudioProcessor::inputScopeSize;
        juce::Path scope;
        juce::Path filled;
        float peak = 0.0f;

        for (int i = 0; i < points; ++i)
        {
            const float value = juce::jlimit (-1.0f, 1.0f, processor.getInputScope (i));
            const float x = wave.getX() + wave.getWidth() * (float) i / (float) (points - 1);
            const float amplitude = value * wave.getHeight() * 0.46f;

            peak = juce::jmax (peak, std::abs (value));

            if (i == 0)
            {
                scope.startNewSubPath (x, centreY - amplitude);
                filled.startNewSubPath (x, centreY);
                filled.lineTo (x, centreY - amplitude);
            }
            else
            {
                scope.lineTo (x, centreY - amplitude);
                filled.lineTo (x, centreY - amplitude);
            }
        }

        filled.lineTo (wave.getRight(), centreY);
        filled.closeSubPath();

        g.setGradientFill (juce::ColourGradient (theme::cyan.withAlpha (0.30f),
                                                 wave.getX(), wave.getY(),
                                                 theme::cyan.withAlpha (0.04f),
                                                 wave.getX(), wave.getBottom(), false));
        g.fillPath (filled);

        g.setColour (theme::cyan.withAlpha (0.28f));
        g.strokePath (scope, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
        g.setColour (theme::cyan.brighter (0.3f));
        g.strokePath (scope, juce::PathStrokeType (1.1f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));

        g.setFont (theme::font (9.0f, true));
        g.setColour (theme::cyan);
        g.drawText ("LIVE INPUT", (int) wave.getX(), (int) wave.getY() - 1,
                    (int) wave.getWidth(), 12, juce::Justification::topLeft);

        g.setFont (theme::font (8.0f));
        g.setColour (theme::muted);
        g.drawText (juce::String (juce::roundToInt (peak * 100.0f)) + "%  /  IN MONITOR",
                    (int) wave.getX(), (int) wave.getBottom() - 11,
                    (int) wave.getWidth(), 10, juce::Justification::bottomRight);
        return;
    }

    const int points = SOUNDBASHAudioProcessor::sampleWaveformPoints;
    juce::Path filled;
    filled.startNewSubPath (wave.getX(), centreY);

    for (int i = 0; i < points; ++i)
    {
        const float x = wave.getX() + wave.getWidth() * (float) i / (float) (points - 1);
        const float amplitude = processor.getSampleWaveform (i) * wave.getHeight() * 0.46f;
        filled.lineTo (x, centreY - amplitude);
    }

    for (int i = points - 1; i >= 0; --i)
    {
        const float x = wave.getX() + wave.getWidth() * (float) i / (float) (points - 1);
        const float amplitude = processor.getSampleWaveform (i) * wave.getHeight() * 0.46f;
        filled.lineTo (x, centreY + amplitude);
    }

    filled.closeSubPath();

    g.setGradientFill (juce::ColourGradient (theme::purple.withAlpha (0.75f),
                                             wave.getX(), wave.getY(),
                                             theme::magenta.withAlpha (0.6f),
                                             wave.getRight(), wave.getBottom(), false));
    g.fillPath (filled);

    g.setColour (theme::magenta.withAlpha (0.8f));
    g.strokePath (filled, juce::PathStrokeType (0.8f));

    const float position = juce::jlimit (0.0f, 1.0f,
                                         rawValue (processor, params::position));
    const float playheadX = wave.getX() + wave.getWidth() * position;
    g.setColour (theme::amber);
    g.drawVerticalLine ((int) playheadX, wave.getY(), wave.getBottom());
    g.fillEllipse (playheadX - 2.5f, wave.getY() - 1.5f, 5.0f, 5.0f);

    g.setFont (theme::font (9.0f, true));
    g.setColour (theme::text.withAlpha (0.9f));
    g.drawFittedText (processor.getLoadedSampleName(),
                      (int) wave.getX(), (int) wave.getY() - 1,
                      (int) wave.getWidth(), 12, juce::Justification::topLeft, 1);

    g.setFont (theme::font (8.0f));
    g.setColour (theme::muted);
    const auto rate = processor.getSampleSourceRate();
    const auto length = processor.getSampleLengthSeconds();
    const auto info = juce::String (rate > 0.0 ? rate / 1000.0 : 0.0, 1) + " kHz  /  "
                    + juce::String (length, 2) + " s";
    g.drawText (info, (int) wave.getX(), (int) wave.getBottom() - 11,
                (int) wave.getWidth(), 10, juce::Justification::bottomLeft);
}

//==============================================================================
SourceVisual::SourceVisual (SOUNDBASHAudioProcessor& processorToUse, int sourceIndex)
    : processor (processorToUse), source (sourceIndex)
{
    setInterceptsMouseClicks (false, false);
}

void SourceVisual::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced (1.0f);

    if (bounds.getWidth() < 4.0f || bounds.getHeight() < 4.0f)
        return;

    theme::drawWell (g, bounds, 5.0f);

    auto plot = bounds.reduced (6.0f, 5.0f);
    const auto colour = theme::sourceColour (source);
    const float centreY = plot.getCentreY();

    for (int i = 1; i < 4; ++i)
    {
        const float x = plot.getX() + plot.getWidth() * (float) i / 4.0f;
        g.setColour (theme::text.withAlpha (0.045f));
        g.drawVerticalLine ((int) x, plot.getY(), plot.getBottom());
    }

    if (source <= 1)
    {
        const int lfoIndex = source;
        const int shape = rawChoice (processor, lfoIndex == 0 ? params::lfo1Shape
                                                              : params::lfo2Shape);
        const float depth = rawValue (processor, lfoIndex == 0 ? params::lfo1Depth
                                                               : params::lfo2Depth);
        const float phase = processor.getModulationEngine().getLfoPhase (lfoIndex);

        juce::Path path;

        for (int i = 0; i < 96; ++i)
        {
            const float p = (float) i / 95.0f;
            const float value = lfoShapeValue (shape, p) * depth;
            const float x = plot.getX() + p * plot.getWidth();
            const float y = centreY - value * plot.getHeight() * 0.42f;

            if (i == 0)
                path.startNewSubPath (x, y);
            else
                path.lineTo (x, y);
        }

        g.setColour (colour.withAlpha (0.35f));
        g.strokePath (path, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));
        g.setColour (colour.withAlpha (0.85f));
        g.strokePath (path, juce::PathStrokeType (1.2f, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));

        const float phaseX = plot.getX() + phase * plot.getWidth();
        const float value = processor.getModSourceValue (source);
        const float dotY = centreY - value * plot.getHeight() * 0.42f;

        g.setColour (colour.withAlpha (0.18f));
        g.fillEllipse (phaseX - 7.0f, dotY - 7.0f, 14.0f, 14.0f);
        g.setColour (colour.brighter (0.4f));
        g.fillEllipse (phaseX - 2.5f, dotY - 2.5f, 5.0f, 5.0f);
        return;
    }

    if (source <= 3)
    {
        const int envIndex = source - 2;
        const float attack = rawValue (processor, envIndex == 0 ? params::env1Attack
                                                                : params::env2Attack);
        const float decay = rawValue (processor, envIndex == 0 ? params::env1Decay
                                                               : params::env2Decay);
        const float sustain = rawValue (processor, envIndex == 0 ? params::env1Sustain
                                                                : params::env2Sustain);
        const float release = rawValue (processor, envIndex == 0 ? params::env1Release
                                                                : params::env2Release);

        auto timeWidth = [] (float ms, float maxWidth)
        {
            return maxWidth * (0.04f + 0.26f * std::log10 (1.0f + ms) / std::log10 (5001.0f));
        };

        float attackW = timeWidth (attack, plot.getWidth() * 0.30f);
        float decayW = timeWidth (decay, plot.getWidth() * 0.30f);
        float releaseW = timeWidth (release, plot.getWidth() * 0.35f);
        float sustainW = plot.getWidth() - attackW - decayW - releaseW;

        if (sustainW < 0.0f)
        {
            const float total = attackW + decayW + releaseW;
            const float scale = total > 0.0f ? plot.getWidth() / total : 0.0f;
            attackW *= scale;
            decayW *= scale;
            releaseW = 0.0f;
            sustainW = 0.0f;
        }

        const float sustainY = plot.getBottom() - juce::jlimit (0.0f, 1.0f, sustain)
                                                 * plot.getHeight();

        juce::Path env;
        env.startNewSubPath (plot.getX(), plot.getBottom());
        env.lineTo (plot.getX() + attackW, plot.getY());
        env.lineTo (plot.getX() + attackW + decayW, sustainY);
        env.lineTo (plot.getX() + attackW + decayW + sustainW, sustainY);
        env.lineTo (plot.getX() + plot.getWidth(), plot.getBottom());

        juce::Path filled = env;
        filled.lineTo (plot.getX(), plot.getBottom());
        filled.closeSubPath();

        g.setGradientFill (juce::ColourGradient (colour.withAlpha (0.35f),
                                                 plot.getX(), plot.getY(),
                                                 colour.withAlpha (0.02f),
                                                 plot.getX(), plot.getBottom(), false));
        g.fillPath (filled);
        g.setColour (colour.withAlpha (0.85f));
        g.strokePath (env, juce::PathStrokeType (1.2f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));

        const float level = juce::jlimit (0.0f, 1.0f, processor.getModSourceValue (source));
        const float levelY = plot.getBottom() - level * plot.getHeight();
        g.setColour (colour.withAlpha (0.35f));
        g.drawHorizontalLine ((int) levelY, plot.getX(), plot.getRight());
        g.setColour (colour);
        g.fillEllipse (plot.getRight() - 3.0f, levelY - 3.0f, 6.0f, 6.0f);
        return;
    }

    if (source == 4)
    {
        const float barWidth = plot.getWidth() / 16.0f;
        const int currentStep = processor.getModulationEngine().getCurrentStep();

        for (int i = 0; i < 16; ++i)
        {
            const float value = processor.getModulationEngine().getStepValue (i);
            auto bar = juce::Rectangle<float> (plot.getX() + (float) i * barWidth + 1.0f,
                                               plot.getY() + 1.0f,
                                               juce::jmax (1.0f, barWidth - 2.0f),
                                               plot.getHeight() - 2.0f);

            g.setColour (theme::text.withAlpha (i == currentStep ? 0.12f : 0.045f));
            g.fillRoundedRectangle (bar, 1.5f);

            auto fill = bar.withTop (bar.getBottom() - bar.getHeight() * (0.1f + 0.9f * value));
            g.setColour (colour.withAlpha (i == currentStep ? 0.95f : 0.45f));
            g.fillRoundedRectangle (fill, 1.5f);
        }

        return;
    }

    if (source == 5)
    {
        juce::Path noise;

        for (int i = 0; i < 72; ++i)
        {
            const float noiseValue = std::sin ((float) i * 12.9898f) * 43758.5453f;
            const float n = (noiseValue - std::floor (noiseValue)) * 2.0f - 1.0f;
            const float x = plot.getX() + plot.getWidth() * (float) i / 71.0f;
            const float y = centreY - n * plot.getHeight() * 0.36f;

            if (i == 0)
                noise.startNewSubPath (x, y);
            else
                noise.lineTo (x, y);
        }

        g.setColour (colour.withAlpha (0.4f));
        g.strokePath (noise, juce::PathStrokeType (1.0f));

        const float value = (processor.getModSourceValue (source) + 1.0f) * 0.5f;
        const float levelY = plot.getBottom() - value * plot.getHeight();
        g.setColour (colour.withAlpha (0.35f));
        g.drawHorizontalLine ((int) levelY, plot.getX(), plot.getRight());
        g.setColour (colour);
        g.fillEllipse (plot.getRight() - 3.0f, levelY - 3.0f, 6.0f, 6.0f);
        return;
    }

    // XY pad
    const float xValue = juce::jlimit (0.0f, 1.0f, rawValue (processor, params::xyX));
    const float yValue = juce::jlimit (0.0f, 1.0f, rawValue (processor, params::xyY));
    const float dotX = plot.getX() + xValue * plot.getWidth();
    const float dotY = plot.getBottom() - yValue * plot.getHeight();

    g.setColour (theme::text.withAlpha (0.05f));
    g.drawVerticalLine ((int) dotX, plot.getY(), plot.getBottom());
    g.drawHorizontalLine ((int) dotY, plot.getX(), plot.getRight());

    g.setColour (colour.withAlpha (0.15f));
    g.fillEllipse (dotX - 10.0f, dotY - 10.0f, 20.0f, 20.0f);
    g.setColour (colour);
    g.fillEllipse (dotX - 3.0f, dotY - 3.0f, 6.0f, 6.0f);
}

//==============================================================================
ModSourceChip::ModSourceChip (SOUNDBASHAudioProcessor& processorToUse,
                              int sourceIndex,
                              bool compactChip,
                              std::function<void()> onOpenCallback)
    : processor (processorToUse),
      source (sourceIndex),
      compact (compactChip),
      onOpen (std::move (onOpenCallback)),
      visual (processorToUse, sourceIndex)
{
    visual.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (visual);
    setTooltip (getTooltip());
}

void ModSourceChip::resized()
{
    auto bounds = getLocalBounds();
    bounds.removeFromTop (24);
    bounds.reduce (7, 4);
    bounds.removeFromBottom (compact ? 4 : 2);
    visual.setBounds (bounds);
}

void ModSourceChip::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    const auto colour = theme::sourceColour (source);
    const bool enabled = sourceEnabled (processor, source);

    if (compact)
    {
        theme::fillBrushed (g, bounds, theme::panelTop, theme::panelBottom, 6.0f);
        g.setColour (theme::panelEdge);
        g.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        g.drawHorizontalLine ((int) bounds.getY() + 1,
                              bounds.getX() + 6.0f, bounds.getRight() - 6.0f);
        g.setColour ((enabled ? colour : theme::muted).withAlpha (0.80f));
        g.fillRoundedRectangle (bounds.getX() + 1.0f, bounds.getY() + 1.0f,
                                2.0f, bounds.getHeight() - 2.0f, 1.0f);
    }
    else
    {
        auto header = bounds.removeFromTop (24.0f);
        theme::fillBrushed (g, header, theme::metalMid(), theme::panelBottom, 5.0f);
        g.setColour (theme::panelEdge.withAlpha (0.8f));
        g.drawRoundedRectangle (header.reduced (0.5f), 5.0f, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        g.drawHorizontalLine ((int) header.getY() + 1,
                              header.getX() + 5.0f, header.getRight() - 5.0f);
    }

    auto header = getLocalBounds().toFloat().removeFromTop (24.0f);
    const auto dot = juce::Rectangle<float> (header.getX() + 9.0f, header.getY() + 9.0f, 6.0f, 6.0f);
    g.setColour (enabled ? colour : theme::muted.withAlpha (0.5f));
    g.fillEllipse (dot);

    g.setFont (theme::font (9.5f, true));
    g.setColour (enabled ? theme::text : theme::muted);
    g.drawText (soundbash::ModulationEngine::getSourceName (source),
                (int) header.getX() + 20, (int) header.getY() + 4,
                (int) header.getWidth() - 52, 14, juce::Justification::centredLeft);

    theme::drawGrip (g, juce::Rectangle<float> (header.getRight() - 18.0f,
                                                header.getY() + 7.0f, 8.0f, 12.0f),
                     enabled ? colour : theme::muted);

    const float value = (processor.getModSourceValue (source) + 1.0f) * 0.5f;
    auto meter = juce::Rectangle<float> (header.getX() + 20.0f,
                                          header.getBottom() - 6.0f,
                                          header.getWidth() - 42.0f, 3.0f);
    g.setColour (theme::panelEdge);
    g.fillRoundedRectangle (meter, 1.5f);
    g.setColour ((enabled ? colour : theme::muted).withAlpha (0.85f));
    g.fillRoundedRectangle (meter.withWidth (meter.getWidth() * juce::jlimit (0.0f, 1.0f, value)), 1.5f);
}

juce::String ModSourceChip::getTooltip()
{
    juce::String text = soundbash::ModulationEngine::getSourceName (source);
    text << " modulation source.\nDrag onto any knob to assign it.";
    text << "\nClick to open the MOD page.";

    if (! sourceEnabled (processor, source))
        text << "\n(source is currently disabled)";

    return text;
}

void ModSourceChip::mouseDown (const juce::MouseEvent&)
{
    dragging = false;
}

void ModSourceChip::mouseDrag (const juce::MouseEvent& event)
{    if (dragging || event.getDistanceFromDragStart() < 4)
        return;

    if (auto* container = juce::DragAndDropContainer::findParentDragContainerFor (this))
    {
        dragging = true;
        container->startDragging ("modsource:" + juce::String (source), this);
    }
}

void ModSourceChip::mouseUp (const juce::MouseEvent&)
{
    if (! dragging && onOpen != nullptr)
        onOpen();

    dragging = false;
}

//==============================================================================
MorphVisual::MorphVisual (SOUNDBASHAudioProcessor& processorToUse)
    : processor (processorToUse)
{
    setInterceptsMouseClicks (true, false);
    setTooltip ("Spectral vector. Drag the puck to blend four captured spectra. "
                "Click A-D to capture, right-click a slot to clear. "
                "Drag the M strip to set morph depth.");
    startTimerHz (30);
}

MorphVisual::~MorphVisual()
{
    stopTimer();
}

juce::Rectangle<float> MorphVisual::padArea() const
{
    return { 14.0f, 34.0f, 232.0f, 68.0f };
}

juce::Rectangle<float> MorphVisual::depthArea() const
{
    return { 252.0f, 34.0f, 14.0f, 68.0f };
}

juce::Rectangle<float> MorphVisual::slotArea (int slot) const
{
    return { 276.0f + (float) slot * 94.0f, 34.0f, 86.0f, 68.0f };
}

float MorphVisual::getMorph() const
{
    if (auto* parameter = processor.parameters.getParameter (soundbash::params::morph))
        return juce::jlimit (0.0f, 1.0f, parameter->getValue());

    return 0.0f;
}

void MorphVisual::setMorph (float value)
{
    if (auto* parameter = processor.parameters.getParameter (soundbash::params::morph))
        parameter->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, value));
}

float MorphVisual::getVectorX() const
{
    if (auto* value = processor.parameters.getRawParameterValue (soundbash::params::spectralVectorX))
        return juce::jlimit (0.0f, 1.0f, value->load (std::memory_order_relaxed));

    return 0.5f;
}

float MorphVisual::getVectorY() const
{
    if (auto* value = processor.parameters.getRawParameterValue (soundbash::params::spectralVectorY))
        return juce::jlimit (0.0f, 1.0f, value->load (std::memory_order_relaxed));

    return 0.5f;
}

void MorphVisual::setVector (float x, float y)
{
    if (auto* parameter = processor.parameters.getParameter (soundbash::params::spectralVectorX))
        parameter->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, x));

    if (auto* parameter = processor.parameters.getParameter (soundbash::params::spectralVectorY))
        parameter->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, y));
}

void MorphVisual::setFromPad (juce::Point<float> position)
{
    const auto pad = padArea();
    setVector ((position.x - pad.getX()) / juce::jmax (1.0f, pad.getWidth()),
               1.0f - (position.y - pad.getY()) / juce::jmax (1.0f, pad.getHeight()));
}

void MorphVisual::mouseDown (const juce::MouseEvent& event)
{
    const auto position = event.position;

    if (padArea().contains (position))
    {
        draggingPad = true;
        setFromPad (position);
        return;
    }

    if (depthArea().expanded (4.0f, 4.0f).contains (position))
    {
        draggingDepth = true;
        setMorph ((depthArea().getBottom() - position.y) / depthArea().getHeight());
        return;
    }

    for (int slot = 0; slot < soundbash::SpectralProcessor::numSnapshots; ++slot)
    {
        if (! slotArea (slot).contains (position))
            continue;

        if (event.mods.isRightButtonDown())
        {
            processor.clearSpectralSnapshot (slot);
        }
        else
        {
            processor.captureSpectralSnapshot (slot);
            flashSlot = slot;
            flashTicks = 20;
        }

        repaint();
        return;
    }
}

void MorphVisual::mouseDrag (const juce::MouseEvent& event)
{
    if (draggingPad)
        setFromPad (event.position);
    else if (draggingDepth)
        setMorph ((depthArea().getBottom() - event.position.y) / depthArea().getHeight());

    repaint();
}

void MorphVisual::mouseUp (const juce::MouseEvent&)
{
    draggingPad = false;
    draggingDepth = false;
}

void MorphVisual::mouseWheelMove (const juce::MouseEvent& event,
                                  const juce::MouseWheelDetails& wheel)
{
    juce::ignoreUnused (event);
    setMorph (getMorph() + wheel.deltaY * 0.8f);
    repaint();
}

juce::String MorphVisual::getTooltip()
{
    return "Spectral vector: drag the puck to blend the four captured spectra (A-D). "
           "Click a slot to capture the current spectrum, right-click to clear. "
           "Drag M for morph depth, or use the mouse wheel.";
}

void MorphVisual::timerCallback()
{
    if (flashTicks > 0)
        --flashTicks;
    else
        flashSlot = -1;

    repaint();
}
void MorphVisual::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    theme::drawPanel (g, bounds, theme::magenta, "SPECTRAL VECTOR");

    const auto pad = padArea();
    const auto depth = depthArea();
    const float vectorXValue = getVectorX();
    const float vectorYValue = getVectorY();
    const float morph = getMorph();

    g.setFont (theme::font (8.0f, true));
    g.setColour (theme::magenta.withAlpha (0.85f));
    g.drawText ("MORPH " + juce::String (juce::roundToInt (morph * 100.0f)) + "%",
                (int) bounds.getRight() - 116, (int) bounds.getY() + 8, 104, 12,
                juce::Justification::centredRight);

    theme::drawWell (g, pad, 6.0f);

    for (int i = 1; i < 4; ++i)
    {
        const float gx = pad.getX() + pad.getWidth() * (float) i / 4.0f;
        const float gy = pad.getY() + pad.getHeight() * (float) i / 4.0f;
        g.setColour (theme::text.withAlpha (0.05f));
        g.drawVerticalLine ((int) gx, pad.getY(), pad.getBottom());
        g.drawHorizontalLine ((int) gy, pad.getX(), pad.getRight());
    }

    const juce::Colour cornerColours[4] =
    {
        theme::sourceColour (0), theme::sourceColour (1),
        theme::sourceColour (2), theme::sourceColour (3)
    };

    const char* cornerNames[4] = { "A", "B", "C", "D" };
    const juce::Point<float> corners[4] =
    {
        { pad.getX() + 8.0f, pad.getY() + 8.0f },
        { pad.getRight() - 8.0f, pad.getY() + 8.0f },
        { pad.getX() + 8.0f, pad.getBottom() - 8.0f },
        { pad.getRight() - 8.0f, pad.getBottom() - 8.0f }
    };

    const float weights[4] =
    {
        (1.0f - vectorXValue) * (1.0f - vectorYValue),
        vectorXValue * (1.0f - vectorYValue),
        (1.0f - vectorXValue) * vectorYValue,
        vectorXValue * vectorYValue
    };

    const float puckX = pad.getX() + vectorXValue * pad.getWidth();
    const float puckY = pad.getY() + (1.0f - vectorYValue) * pad.getHeight();

    for (int slot = 0; slot < 4; ++slot)
    {
        const bool valid = processor.hasSpectralSnapshot (slot);
        const float weight = weights[slot];
        const auto colour = cornerColours[slot];

        g.setColour (colour.withAlpha ((valid ? 0.10f : 0.035f) + 0.30f * weight));
        g.drawLine (puckX, puckY, corners[slot].x, corners[slot].y, 0.8f + 2.2f * weight);

        g.setColour (colour.withAlpha (valid ? 0.22f + 0.20f * weight : 0.10f));
        g.fillEllipse (corners[slot].x - 5.0f, corners[slot].y - 5.0f, 10.0f, 10.0f);
        g.setColour (colour.withAlpha (valid ? 0.95f : 0.35f));
        g.drawEllipse (corners[slot].x - 5.0f, corners[slot].y - 5.0f, 10.0f, 10.0f, 1.2f);

        g.setFont (theme::font (7.0f, true));
        g.setColour (valid ? theme::text : theme::muted);
        g.drawText (cornerNames[slot],
                    (int) corners[slot].x - 5, (int) corners[slot].y - 5,
                    10, 10, juce::Justification::centred);
    }

    const float modX = processor.getModulationOffset (soundbash::ModulationEngine::spectralVectorX);
    const float modY = processor.getModulationOffset (soundbash::ModulationEngine::spectralVectorY);

    if (std::abs (modX) + std::abs (modY) > 1.0e-4f)
    {
        const float ghostX = pad.getX()
                             + juce::jlimit (0.0f, 1.0f, vectorXValue + modX) * pad.getWidth();
        const float ghostY = pad.getY()
                             + (1.0f - juce::jlimit (0.0f, 1.0f, vectorYValue + modY)) * pad.getHeight();

        g.setColour (theme::cyan.withAlpha (0.45f));
        g.drawEllipse (ghostX - 5.0f, ghostY - 5.0f, 10.0f, 10.0f, 1.4f);
        g.setColour (theme::cyan.withAlpha (0.12f));
        g.fillEllipse (ghostX - 8.0f, ghostY - 8.0f, 16.0f, 16.0f);
    }

    g.setColour (theme::purple.withAlpha (0.12f));
    g.fillEllipse (puckX - 10.0f, puckY - 10.0f, 20.0f, 20.0f);
    g.setGradientFill (juce::ColourGradient (theme::metalLight(), puckX - 6.0f, puckY - 6.0f,
                                             theme::metalDark(), puckX + 6.0f, puckY + 6.0f,
                                             false));
    g.fillEllipse (puckX - 7.0f, puckY - 7.0f, 14.0f, 14.0f);
    g.setColour (theme::purple.withAlpha (0.90f));
    g.drawEllipse (puckX - 7.0f, puckY - 7.0f, 14.0f, 14.0f, 1.0f);
    g.setColour (theme::text.withAlpha (0.85f));
    g.fillEllipse (puckX - 2.0f, puckY - 2.0f, 4.0f, 4.0f);

    // Morph depth strip
    theme::drawWell (g, depth, 4.0f);
    g.setColour (theme::text.withAlpha (0.05f));
    g.drawVerticalLine ((int) depth.getCentreX(), depth.getY(), depth.getBottom());

    const float depthFill = depth.getHeight() * morph;
    auto fillArea = depth.withTop (depth.getBottom() - depthFill).reduced (2.0f, 0.0f);

    if (depthFill > 1.0f)
    {
        g.setGradientFill (juce::ColourGradient (theme::cyan.withAlpha (0.55f),
                                                 depth.getX(), depth.getBottom(),
                                                 theme::purple.withAlpha (0.90f),
                                                 depth.getX(), depth.getY(), false));
        g.fillRoundedRectangle (fillArea, 2.0f);
    }

    const float handleY = depth.getBottom() - depthFill;
    g.setColour (theme::text.withAlpha (0.75f));
    g.drawHorizontalLine ((int) handleY, depth.getX() + 1.0f, depth.getRight() - 1.0f);

    g.setFont (theme::monoFont (7.0f, true));
    g.setColour (theme::muted);
    g.drawText (juce::String (juce::roundToInt (morph * 100.0f)) + "%",
                (int) depth.getX() - 14, (int) depth.getBottom() + 1, 42, 9,
                juce::Justification::centred);

    // Four snapshot cards with mini spectra
    for (int slot = 0; slot < 4; ++slot)
    {
        const auto card = slotArea (slot);
        const auto colour = cornerColours[slot];
        const bool valid = processor.hasSpectralSnapshot (slot);

        theme::drawWell (g, card, 5.0f);
        g.setColour (colour.withAlpha (flashSlot == slot ? 1.0f : valid ? 0.55f : 0.22f));
        g.drawRoundedRectangle (card, 5.0f, flashSlot == slot ? 1.8f : 1.0f);

        g.setFont (theme::font (8.5f, true));
        g.setColour (valid ? colour : theme::muted.withAlpha (0.7f));
        g.drawText (juce::String (cornerNames[slot]),
                    (int) card.getX() + 5, (int) card.getY() + 3, 14, 11,
                    juce::Justification::centredLeft);

        g.setFont (theme::font (6.5f, true));
        g.setColour (valid ? theme::muted : theme::muted.withAlpha (0.6f));
        g.drawText (valid ? "SPECTRUM" : "CAPTURE",
                    (int) card.getX() + 18, (int) card.getY() + 4,
                    (int) card.getWidth() - 34, 10,
                    juce::Justification::centredRight);

        if (valid)
        {
            juce::Path spectrumPath;
            juce::Path filled;
            const int points = 32;

            for (int i = 0; i < points; ++i)
            {
                const int band = juce::jlimit (0, soundbash::SpectralProcessor::numSnapshotBands - 1,
                                               i * (soundbash::SpectralProcessor::numSnapshotBands - 1)
                                                   / (points - 1));
                const float magnitude = processor.getSpectralSnapshotBand (slot, band);
                const float decibels = 20.0f * std::log10 (magnitude + 1.0e-7f);
                const float normalised = juce::jlimit (0.0f, 1.0f, (decibels + 72.0f) / 72.0f);
                const float px = card.getX() + 6.0f
                                 + (card.getWidth() - 12.0f) * (float) i / (float) (points - 1);
                const float py = card.getBottom() - 6.0f
                                 - normalised * (card.getHeight() - 24.0f);

                if (i == 0)
                {
                    spectrumPath.startNewSubPath (px, py);
                    filled.startNewSubPath (px, card.getBottom() - 5.0f);
                    filled.lineTo (px, py);
                }
                else
                {
                    spectrumPath.lineTo (px, py);
                    filled.lineTo (px, py);
                }
            }

            filled.lineTo (card.getRight() - 6.0f, card.getBottom() - 5.0f);
            filled.closeSubPath();

            g.setGradientFill (juce::ColourGradient (colour.withAlpha (0.42f),
                                                     card.getX(), card.getY(),
                                                     colour.withAlpha (0.04f),
                                                     card.getX(), card.getBottom(), false));
            g.fillPath (filled);
            g.setColour (colour.withAlpha (0.9f));
            g.strokePath (spectrumPath, juce::PathStrokeType (1.0f));
        }
        else
        {
            g.setFont (theme::font (7.0f));
            g.setColour (theme::muted.withAlpha (0.55f));
            g.drawText ("click to set",
                        card.toNearestInt().reduced (4).withTrimmedTop (18),
                        juce::Justification::centred);
        }
    }

    if (flashSlot >= 0)
    {
        g.setFont (theme::font (7.5f, true));
        g.setColour (cornerColours[flashSlot].brighter (0.4f));
        g.drawText ("CAPTURED",
                    (int) bounds.getRight() - 62, (int) bounds.getY() + 8, 54, 10,
                    juce::Justification::centredRight);
    }
}
//==============================================================================
ModMatrixComponent::ModMatrixComponent (SOUNDBASHAudioProcessor& processorToUse)
    : processor (processorToUse)
{
    juce::StringArray sourceNames;

    for (int i = 0; i < soundbash::ModulationEngine::numSources; ++i)
        sourceNames.add (soundbash::ModulationEngine::getSourceName (i));

    juce::StringArray destinationNames;

    for (int i = 0; i < soundbash::ModulationEngine::numDestinations; ++i)
        destinationNames.add (soundbash::ModulationEngine::getDestinationName (i));

    for (int i = 0; i < soundbash::ModulationEngine::numSlots; ++i)
    {
        auto row = std::make_unique<Row>();

        row->number.setText (juce::String (i + 1), juce::dontSendNotification);
        row->number.setFont (theme::font (9.5f, true));
        row->number.setJustificationType (juce::Justification::centred);
        row->number.setColour (juce::Label::textColourId, theme::muted);
        row->number.setInterceptsMouseClicks (false, false);

        row->source.addItemList (sourceNames, 1);
        row->source.setJustificationType (juce::Justification::centredLeft);
        row->source.setTooltip ("Choose the modulation source for this matrix slot.");
        row->sourceAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
            processor.parameters, soundbash::params::modSource[i], row->source);

        row->destination.addItemList (destinationNames, 1);
        row->destination.setJustificationType (juce::Justification::centredLeft);
        row->destination.setTooltip ("Choose the destination parameter for this matrix slot.");
        row->destinationAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
            processor.parameters, soundbash::params::modDestination[i], row->destination);

        row->depth.setSliderStyle (juce::Slider::LinearHorizontal);
        row->depth.setTextBoxStyle (juce::Slider::TextBoxRight, false, 52, 18);
        row->depth.setColour (juce::Slider::trackColourId, theme::purple);
        row->depth.setColour (juce::Slider::backgroundColourId, theme::panelEdge);
        row->depth.setColour (juce::Slider::thumbColourId, theme::purple.brighter (0.4f));
        row->depth.setColour (juce::Slider::textBoxTextColourId, theme::text.withAlpha (0.9f));
        row->depth.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        row->depth.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        row->depth.setTooltip ("Continuous modulation depth. Double-click to reset to 0%.");
        row->depth.setDoubleClickReturnValue (true, 0.0);
        row->depthAttachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            processor.parameters, soundbash::params::modDepth[i], row->depth);

        row->depth.textFromValueFunction = [] (double value)
        {
            return juce::String (juce::roundToInt (value * 100.0)) + "%";
        };

        row->depth.valueFromTextFunction = [] (const juce::String& text)
        {
            return text.getDoubleValue() / 100.0;
        };

        row->depth.setNumDecimalPlacesToDisplay (0);

        addAndMakeVisible (row->number);
        addAndMakeVisible (row->source);
        addAndMakeVisible (row->destination);
        addAndMakeVisible (row->depth);

        rows[(size_t) i] = std::move (row);
    }

    startTimerHz (30);
}

ModMatrixComponent::~ModMatrixComponent()
{
    stopTimer();
}

void ModMatrixComponent::resized()
{
    constexpr int margin = 8;
    constexpr int numberWidth = 22;
    constexpr int sourceWidth = 190;
    constexpr int destinationWidth = 240;
    constexpr int depthWidth = 190;
    const int rowHeight = juce::jmax (22, (getHeight() - 28) / soundbash::ModulationEngine::numSlots);

    for (int i = 0; i < (int) rows.size(); ++i)
    {
        auto& row = *rows[(size_t) i];
        auto area = juce::Rectangle<int> (margin,
                                          26 + i * rowHeight,
                                          getWidth() - margin * 2,
                                          rowHeight - 2);

        row.number.setBounds (area.removeFromLeft (numberWidth).reduced (0, 2));
        row.source.setBounds (area.removeFromLeft (sourceWidth).reduced (2, 2));
        row.destination.setBounds (area.removeFromLeft (destinationWidth).reduced (2, 2));
        row.depth.setBounds (area.removeFromLeft (depthWidth).reduced (2, 2));
    }
}

void ModMatrixComponent::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    theme::drawWell (g, bounds.reduced (1.0f), 6.0f);

    g.setFont (theme::font (8.0f, true));
    g.setColour (theme::muted);
    g.drawText ("#", 10, 7, 20, 12, juce::Justification::centredLeft);
    g.drawText ("SOURCE", 38, 7, 180, 12, juce::Justification::centredLeft);
    g.drawText ("DESTINATION", 228, 7, 230, 12, juce::Justification::centredLeft);
    g.drawText ("AMOUNT", 468, 7, 180, 12, juce::Justification::centredLeft);
    g.drawText ("LIVE MOD", 664, 7, 180, 12, juce::Justification::centredLeft);

    constexpr int margin = 8;
    constexpr int numberWidth = 22;
    constexpr int sourceWidth = 190;
    constexpr int destinationWidth = 240;
    constexpr int depthWidth = 190;
    const int liveX = margin + numberWidth + sourceWidth + destinationWidth + depthWidth + 8;
    const int liveWidth = getWidth() - liveX - margin;
    const int rowHeight = juce::jmax (22, (getHeight() - 28) / soundbash::ModulationEngine::numSlots);

    for (int i = 0; i < (int) rows.size(); ++i)
    {
        const int rowY = 26 + i * rowHeight;
        const int rowH = rowHeight - 2;

        g.setColour (theme::panelEdge.withAlpha (0.35f));
        g.drawHorizontalLine (rowY + rowH, 8.0f, (float) getWidth() - 8.0f);

        const int source = rawChoice (processor, soundbash::params::modSource[i]);
        const int destination = rawChoice (processor, soundbash::params::modDestination[i]);
        const float depth = rawValue (processor, soundbash::params::modDepth[i]);

        if (std::abs (depth) > 1.0e-5f && liveWidth > 20)
        {
            const auto colour = theme::sourceColour (source);
            const float offset = processor.getModulationOffset (destination);
            const float centre = (float) liveX + (float) liveWidth * 0.5f;
            const float barY = (float) rowY + (float) rowH * 0.5f - 2.0f;
            const float barWidth = (float) liveWidth - 8.0f;

            g.setColour (theme::panelEdge.withAlpha (0.65f));
            g.fillRoundedRectangle (centre - barWidth * 0.5f, barY, barWidth, 4.0f, 2.0f);
            g.setColour (theme::text.withAlpha (0.18f));
            g.drawVerticalLine ((int) centre, barY - 2.0f, barY + 6.0f);

            const float amount = offset * barWidth * 0.5f;
            if (amount >= 0.0f)
                g.setColour (colour.withAlpha (0.85f));
            else
                g.setColour (colour.darker (0.15f).withAlpha (0.85f));

            g.fillRoundedRectangle (juce::jmin (centre, centre + amount), barY,
                                    std::abs (amount), 4.0f, 2.0f);

            g.setFont (theme::font (8.0f));
            g.setColour (colour.withAlpha (0.9f));
            g.drawText (juce::String (juce::roundToInt (offset * 100.0f)) + "%",
                        liveX + liveWidth - 44, rowY + 2, 40, 12,
                        juce::Justification::centredRight);
        }
    }
}

void ModMatrixComponent::timerCallback()
{
    repaint();
}

//==============================================================================
MatrixSummary::MatrixSummary (SOUNDBASHAudioProcessor& processorToUse,
                              std::function<void()> openMatrix)
    : processor (processorToUse), onOpen (std::move (openMatrix))
{
    openButton.setTooltip ("Open the full modulation matrix.");
    openButton.setColour (juce::TextButton::buttonColourId, theme::purple.withAlpha (0.18f));
    openButton.setColour (juce::TextButton::textColourOffId, theme::purple.brighter (0.3f));
    openButton.onClick = [this]
    {
        if (onOpen != nullptr)
            onOpen();
    };
    addAndMakeVisible (openButton);
    startTimerHz (10);
}

void MatrixSummary::resized()
{
    openButton.setBounds (getWidth() - 120, getHeight() - 30, 110, 22);
}

void MatrixSummary::timerCallback()
{
    repaint();
}

void MatrixSummary::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    theme::drawPanel (g, bounds, theme::purple, "MOD MATRIX", "M");

    auto area = getLocalBounds();
    area.removeFromTop (32);
    area.setBottom (getHeight() - 36);
    area.reduce (12, 0);

    int active = 0;
    int row = 0;

    for (int i = 0; i < soundbash::ModulationEngine::numSlots; ++i)
    {
        const float depth = rawValue (processor, soundbash::params::modDepth[i]);

        if (std::abs (depth) <= 1.0e-5f)
            continue;

        ++active;

        if (row >= 4)
            continue;

        const int source = rawChoice (processor, soundbash::params::modSource[i]);
        const int destination = rawChoice (processor, soundbash::params::modDestination[i]);
        const auto colour = theme::sourceColour (source);
        const auto y = area.getY() + row * 18;

        g.setColour (colour);
        g.fillEllipse ((float) area.getX(), (float) y + 4.0f, 5.0f, 5.0f);

        g.setFont (theme::font (9.0f, true));
        g.setColour (theme::text.withAlpha (0.9f));
        const auto text = juce::String (soundbash::ModulationEngine::getSourceName (source))
                        + "  >  "
                        + soundbash::ModulationEngine::getDestinationName (destination);
        g.drawFittedText (text, area.getX() + 10, y, area.getWidth() - 58, 16,
                          juce::Justification::centredLeft, 1);

        g.setFont (theme::font (8.5f, true));
        g.setColour (colour.withAlpha (0.9f));
        g.drawText (juce::String (juce::roundToInt (depth * 100.0f)) + "%",
                    area.getRight() - 46, y, 46, 16,
                    juce::Justification::centredRight);

        ++row;
    }

    if (active == 0)
    {
        g.setFont (theme::font (9.0f));
        g.setColour (theme::muted);
        g.drawFittedText ("DRAG A SOURCE CHIP ONTO A KNOB",
                          area, juce::Justification::centred, 2);
    }
    else if (active > 4)
    {
        g.setFont (theme::font (8.0f));
        g.setColour (theme::muted);
        g.drawText ("+" + juce::String (active - 4) + " more",
                    area.getX(), area.getBottom() - 14, area.getWidth(), 12,
                    juce::Justification::bottomLeft);
    }
}

//==============================================================================
FxChainEditor::FxChainEditor (SOUNDBASHAudioProcessor& processorToUse)
    : processor (processorToUse)
{
    setInterceptsMouseClicks (true, false);
    setTooltip ("Drag effect tiles left or right to reorder the FX chain.");
    order = processor.getFxOrder();
    startTimerHz (10);
}

juce::Colour FxChainEditor::moduleColour (int module)
{
    switch (module)
    {
        case 0: return theme::purple;
        case 1: return theme::cyan;
        case 2: return theme::magenta;
        case 3: return theme::amber;
        case 4: return theme::orange;
        case 5: return theme::lime;
        default: return theme::muted;
    }
}

bool FxChainEditor::moduleEnabled (int module) const
{
    using namespace soundbash;

    const char* id = nullptr;

    switch (module)
    {
        case 0: id = params::delayOn; break;
        case 1: id = params::chorusOn; break;
        case 2: id = params::reverbOn; break;
        case 3: id = params::phaserOn; break;
        case 4: id = params::crusherOn; break;
        case 5: id = params::filterOn; break;
        default: break;
    }

    return id != nullptr && rawValue (processor, id) > 0.5f;
}

juce::Rectangle<float> FxChainEditor::tileBounds (int index) const
{
    constexpr float gap = 10.0f;
    const float width = ((float) getWidth() - gap * 5.0f) / 6.0f;
    return { (float) index * (width + gap), 0.0f, width, (float) getHeight() };
}

int FxChainEditor::tileAt (juce::Point<float> position) const
{
    for (int i = 0; i < 6; ++i)
        if (tileBounds (i).contains (position))
            return i;

    return -1;
}

void FxChainEditor::timerCallback()
{
    const auto current = processor.getFxOrder();

    if (current != order)
    {
        order = current;
        repaint();

        if (auto* parent = getParentComponent())
            parent->repaint();
    }
    else
    {
        repaint();
    }
}

void FxChainEditor::paint (juce::Graphics& g)
{
    using namespace soundbash;

    static const char* names[6] =
    {
        "DELAY", "CHORUS", "REVERB", "PHASER", "CRUSHER", "FILTER"
    };

    const bool moving = draggingIndex >= 0;

    for (int slot = 0; slot < 6; ++slot)
    {
        const auto tile = tileBounds (slot).reduced (0.5f);
        const int module = order[(size_t) slot];
        const auto accent = moduleColour (module);
        const bool enabled = moduleEnabled (module);
        const bool isTarget = moving && dropIndex == slot;

        theme::fillBrushed (g, tile,
                            isTarget ? theme::panelTop.brighter (0.10f) : theme::panelTop,
                            theme::panelBottom, 4.0f);

        g.setColour (isTarget ? accent.withAlpha (0.95f)
                              : theme::panelEdge.withAlpha (0.85f));
        g.drawRoundedRectangle (tile, 4.0f, isTarget ? 1.6f : 1.0f);

        if (moving && slot == draggingIndex)
        {
            g.setColour (juce::Colours::black.withAlpha (0.30f));
            g.fillRoundedRectangle (tile.reduced (1.0f), 4.0f);
        }

        g.setFont (theme::monoFont (7.0f, true));
        g.setColour (theme::muted.withAlpha (0.80f));
        g.drawText (juce::String (slot + 1),
                    (int) tile.getX() + 7, (int) tile.getY() + 5, 14, 10,
                    juce::Justification::centredLeft);

        g.setFont (theme::font (9.5f, true));
        g.setColour (enabled ? theme::text : theme::muted.withAlpha (0.75f));
        g.drawText (names[module],
                    (int) tile.getX() + 22, (int) tile.getY() + 4,
                    (int) tile.getWidth() - 40, 12,
                    juce::Justification::centredLeft);

        g.setColour (enabled ? accent : theme::muted.withAlpha (0.35f));
        g.fillEllipse (tile.getRight() - 14.0f, tile.getY() + 7.0f, 4.0f, 4.0f);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawEllipse (tile.getRight() - 14.0f, tile.getY() + 7.0f, 4.0f, 4.0f, 0.7f);

        g.setColour (accent.withAlpha (enabled ? 0.80f : 0.30f));
        g.fillRoundedRectangle (tile.getX() + 7.0f, tile.getBottom() - 4.0f,
                                tile.getWidth() - 14.0f, 2.0f, 1.0f);

        g.setFont (theme::monoFont (6.5f, true));
        g.setColour (theme::muted.withAlpha (0.55f));
        g.drawText ("DRAG", (int) tile.getX() + 22, (int) tile.getBottom() - 17,
                    36, 9, juce::Justification::centredLeft);

        if (slot < 5)
        {
            const float centreY = tile.getCentreY();
            const float x = tile.getRight() + 2.0f;
            juce::Path arrow;
            arrow.startNewSubPath (x, centreY - 3.0f);
            arrow.lineTo (x + 4.0f, centreY);
            arrow.lineTo (x, centreY + 3.0f);
            g.setColour (theme::muted.withAlpha (0.45f));
            g.strokePath (arrow, juce::PathStrokeType (1.2f, juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));
        }
    }
}

void FxChainEditor::mouseDown (const juce::MouseEvent& event)
{
    const int slot = tileAt (event.position);
    draggingIndex = slot;
    dropIndex = slot;
    repaint();
}

void FxChainEditor::mouseDrag (const juce::MouseEvent& event)
{
    if (draggingIndex < 0)
        return;

    const auto tile = tileBounds (0);
    const float slotWidth = tile.getWidth() + 10.0f;
    dropIndex = juce::jlimit (0, 5, (int) std::floor (event.position.x / juce::jmax (1.0f, slotWidth)));
    repaint();
}

void FxChainEditor::mouseUp (const juce::MouseEvent&)
{
    if (draggingIndex >= 0 && dropIndex >= 0 && dropIndex != draggingIndex)
    {
        auto newOrder = order;
        const int module = newOrder[(size_t) draggingIndex];

        if (draggingIndex < dropIndex)
        {
            for (int i = draggingIndex; i < dropIndex; ++i)
                newOrder[(size_t) i] = newOrder[(size_t) (i + 1)];
        }
        else
        {
            for (int i = draggingIndex; i > dropIndex; --i)
                newOrder[(size_t) i] = newOrder[(size_t) (i - 1)];
        }

        newOrder[(size_t) dropIndex] = module;
        processor.setFxOrder (newOrder);
        order = newOrder;

        if (auto* parent = getParentComponent())
            parent->repaint();
    }

    draggingIndex = -1;
    dropIndex = -1;
    repaint();
}

void FxChainEditor::mouseMove (const juce::MouseEvent& event)
{
    setMouseCursor (tileAt (event.position) >= 0 ? juce::MouseCursor::DraggingHandCursor
                                                  : juce::MouseCursor::NormalCursor);
}

juce::String FxChainEditor::getTooltip()
{
    return "FX chain order. Drag a module tile left or right to reorder the insert chain. "
           "Stereo width/pan remain fixed after the inserts.";
}

//==============================================================================
PresetBrowserPage::PresetBrowserPage (SOUNDBASHAudioProcessor& processorToUse)
    : processor (processorToUse),
      model (*this),
      sampleWaveform (processorToUse)
{
    list.setRowHeight (26);
    list.setOutlineThickness (1);
    list.setColour (juce::ListBox::backgroundColourId,
                    theme::panelBottom.darker (0.18f));
    list.setColour (juce::ListBox::outlineColourId, theme::panelEdge.withAlpha (0.85f));
    list.setColour (juce::ListBox::textColourId, theme::text.withAlpha (0.90f));
    addAndMakeVisible (list);

    loadButton.setTooltip ("Load the selected preset.");
    loadButton.onClick = [this] { loadSelected(); };
    addAndMakeVisible (loadButton);

    saveButton.setTooltip ("Save the current state as a user preset, including the sample when it fits the state budget.");
    saveButton.onClick = [this] { savePreset(); };
    addAndMakeVisible (saveButton);

    deleteButton.setTooltip ("Delete the selected user preset.");
    deleteButton.onClick = [this] { deleteSelected(); };
    addAndMakeVisible (deleteButton);

    refreshButton.setTooltip ("Rescan the user preset folder.");
    refreshButton.onClick = [this] { refresh(); };
    addAndMakeVisible (refreshButton);

    loadSampleButton.setTooltip ("Load a WAV, AIFF, FLAC, OGG or MP3 sample. It is embedded in presets when possible.");
    loadSampleButton.onClick = [this]
    {
        if (onLoadSample != nullptr)
            onLoadSample();
    };
    addAndMakeVisible (loadSampleButton);

    info.setFont (theme::font (9.0f));
    info.setColour (juce::Label::textColourId, theme::muted);
    info.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (info);

    sampleInfo.setFont (theme::font (8.5f));
    sampleInfo.setColour (juce::Label::textColourId, theme::muted);
    sampleInfo.setJustificationType (juce::Justification::topLeft);
    sampleInfo.setText ("Samples are embedded in presets when they fit the 8 MB state budget. "
                        "Longer samples are relinked by path.",
                        juce::dontSendNotification);
    addAndMakeVisible (sampleInfo);

    addAndMakeVisible (sampleWaveform);
    refresh();
}

PresetBrowserPage::~PresetBrowserPage() = default;

juce::File PresetBrowserPage::presetDirectory() const
{
    auto directory = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                         .getChildFile ("ACNA AUDIO")
                         .getChildFile ("SOUNDBASH")
                         .getChildFile ("Presets");
    directory.createDirectory();
    return directory;
}

void PresetBrowserPage::refresh()
{
    entries.clear();

    for (int i = 0; i < processor.getNumPrograms(); ++i)
        entries.push_back ({ true, i, {}, processor.getProgramName (i), "FACTORY" });

    auto files = presetDirectory().findChildFiles (juce::File::findFiles, false, "*.sbpreset");
    std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b)
    {
        return a.getFileName().compareIgnoreCase (b.getFileName()) < 0;
    });

    for (const auto& file : files)
        entries.push_back ({ false, 0, file, file.getFileNameWithoutExtension(), "USER" });

    selectedRow = -1;
    list.deselectAllRows();
    list.updateContent();
    list.repaint();

    info.setText ("FACTORY + USER PRESETS   /   DOUBLE-CLICK TO LOAD",
                  juce::dontSendNotification);
}

void PresetBrowserPage::loadSelected()
{
    if (selectedRow < 0 || selectedRow >= (int) entries.size())
        return;

    const auto& entry = entries[(size_t) selectedRow];

    if (entry.factory)
    {
        processor.setCurrentProgram (entry.program);
        info.setText ("LOADED FACTORY: " + entry.name, juce::dontSendNotification);
    }
    else
    {
        loadPresetFile (entry.file);
    }
}

void PresetBrowserPage::savePreset()
{
    chooser = std::make_unique<juce::FileChooser> (
        "Save SOUNDBASH preset",
        presetDirectory().getChildFile ("New Preset.sbpreset"),
        "*.sbpreset");

    chooser->launchAsync (juce::FileBrowserComponent::saveMode
                              | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
        [this] (const juce::FileChooser& fileChooser)
        {
            auto file = fileChooser.getResult();

            if (file == juce::File())
                return;

            if (! file.hasFileExtension ("sbpreset"))
                file = file.withFileExtension ("sbpreset");

            savePresetToFile (file);
        });
}

bool PresetBrowserPage::savePresetToFile (const juce::File& file)
{
    juce::MemoryBlock state;
    processor.getStateInformation (state);

    juce::XmlElement preset ("SOUNDBASH_PRESET");
    preset.setAttribute ("version", 1);
    preset.setAttribute ("name", file.getFileNameWithoutExtension());
    preset.setAttribute ("author", "ACNA AUDIO");

    auto* stateElement = preset.createNewChildElement ("STATE");
    stateElement->addTextElement (state.toBase64Encoding());

    if (preset.writeTo (file))
    {
        refresh();
        info.setText ("SAVED: " + file.getFileName(), juce::dontSendNotification);
        return true;
    }

    info.setText ("COULD NOT SAVE: " + file.getFileName(), juce::dontSendNotification);
    return false;
}

bool PresetBrowserPage::loadPresetFile (const juce::File& file)
{
    auto xml = juce::XmlDocument::parse (file);

    if (xml == nullptr || ! xml->hasTagName ("SOUNDBASH_PRESET"))
        return false;

    auto* stateElement = xml->getChildByName ("STATE");

    if (stateElement == nullptr)
        return false;

    juce::MemoryBlock state;

    if (! state.fromBase64Encoding (stateElement->getAllSubText().trim()))
        return false;

    processor.setStateInformation (state.getData(), (int) state.getSize());
    info.setText ("LOADED USER: " + file.getFileNameWithoutExtension(), juce::dontSendNotification);
    return true;
}

void PresetBrowserPage::deleteSelected()
{
    if (selectedRow < 0 || selectedRow >= (int) entries.size())
        return;

    const auto& entry = entries[(size_t) selectedRow];

    if (entry.factory)
    {
        info.setText ("FACTORY PRESETS CANNOT BE DELETED", juce::dontSendNotification);
        return;
    }

    const auto file = entry.file;

    if (file.deleteFile())
    {
        refresh();
        info.setText ("DELETED: " + file.getFileName(), juce::dontSendNotification);
    }
}

void PresetBrowserPage::paint (juce::Graphics& g)
{
    theme::drawPanel (g, { 12.0f, 8.0f, 400.0f, 300.0f }, theme::purple, "SAMPLE", "S");
    theme::drawPanel (g, { 424.0f, 8.0f, 844.0f, 718.0f }, theme::purple, "PRESET BROWSER", "P");

    g.setFont (theme::font (8.0f, true));
    g.setColour (theme::purple);
    g.drawText ("FACTORY", 444, 34, 60, 12, juce::Justification::left);
    g.setColour (theme::cyan);
    g.drawText ("USER", 512, 34, 60, 12, juce::Justification::left);

    g.setFont (theme::font (8.0f));
    g.setColour (theme::muted);
    g.drawFittedText ("USER PRESETS: " + presetDirectory().getFullPathName(),
                      444, 686, 804, 14, juce::Justification::centredLeft, 1);
}

void PresetBrowserPage::resized()
{
    sampleWaveform.setBounds (24, 40, 376, 160);
    loadSampleButton.setBounds (24, 210, 120, 26);
    sampleInfo.setBounds (24, 246, 376, 40);

    list.setBounds (444, 56, 804, 540);

    loadButton.setBounds (444, 608, 90, 26);
    saveButton.setBounds (544, 608, 110, 26);
    deleteButton.setBounds (664, 608, 90, 26);
    refreshButton.setBounds (764, 608, 90, 26);

    info.setBounds (444, 644, 804, 18);
}

//==============================================================================
int PresetBrowserPage::Model::getNumRows()
{
    return (int) owner.entries.size();
}

void PresetBrowserPage::Model::paintListBoxItem (int row, juce::Graphics& g,
                                                 int width, int height, bool selected)
{
    if (row < 0 || row >= (int) owner.entries.size())
        return;

    const auto& entry = owner.entries[(size_t) row];

    if (selected)
        g.fillAll (theme::purple.withAlpha (0.22f));
    else if ((row & 1) == 0)
        g.fillAll (juce::Colour (0x08ffffff));

    g.setColour (entry.factory ? theme::purple : theme::cyan);
    g.fillEllipse (10.0f, (float) height * 0.5f - 3.0f, 6.0f, 6.0f);

    g.setFont (theme::font (10.0f, true));
    g.setColour (selected ? theme::text : theme::text.withAlpha (0.85f));
    g.drawFittedText (entry.name, 24, 0, width - 134, height,
                      juce::Justification::centredLeft, 1);

    g.setFont (theme::font (8.0f, true));
    g.setColour (entry.factory ? theme::purple : theme::cyan);
    g.drawText (entry.category, width - 110, 0, 100, height,
                juce::Justification::centredRight);

    g.setColour (theme::panelEdge.withAlpha (0.25f));
    g.drawHorizontalLine (height - 1, 0.0f, (float) width);
}

void PresetBrowserPage::Model::listBoxItemDoubleClicked (int row, const juce::MouseEvent&)
{
    owner.selectedRow = row;
    owner.loadSelected();
}

void PresetBrowserPage::Model::selectedRowsChanged (int row)
{
    owner.selectedRow = row;

    if (row >= 0 && row < (int) owner.entries.size())
        owner.info.setText ("SELECTED: " + owner.entries[(size_t) row].name,
                            juce::dontSendNotification);
}

juce::String PresetBrowserPage::Model::getTooltipForRow (int row)
{
    if (row < 0 || row >= (int) owner.entries.size())
        return {};

    return "Double-click to load " + owner.entries[(size_t) row].name;
}
