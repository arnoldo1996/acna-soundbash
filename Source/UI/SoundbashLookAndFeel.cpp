#include "SoundbashLookAndFeel.h"

#include "ModKnob.h"
#include "SoundbashTheme.h"

#include <cmath>

SoundbashLookAndFeel::SoundbashLookAndFeel()
{
    refreshColours();
}

void SoundbashLookAndFeel::refreshColours()
{
    setColour (juce::Slider::rotarySliderFillColourId, soundbash::theme::purple);
    setColour (juce::Slider::rotarySliderOutlineColourId, soundbash::theme::panelEdge);
    setColour (juce::Slider::thumbColourId, soundbash::theme::metalLight());
    setColour (juce::Slider::textBoxTextColourId, soundbash::theme::text.withAlpha (0.86f));
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::trackColourId, soundbash::theme::purple.withAlpha (0.70f));
    setColour (juce::Slider::backgroundColourId, soundbash::theme::wellTop());

    setColour (juce::Label::textColourId, soundbash::theme::text);
    setColour (juce::TextButton::buttonColourId, soundbash::theme::panelTop);
    setColour (juce::TextButton::buttonOnColourId, soundbash::theme::purple.withAlpha (0.26f));
    setColour (juce::TextButton::textColourOffId, soundbash::theme::text.withAlpha (0.82f));
    setColour (juce::TextButton::textColourOnId, soundbash::theme::purple.brighter (0.18f));

    setColour (juce::ComboBox::backgroundColourId, soundbash::theme::panelBottom);
    setColour (juce::ComboBox::outlineColourId, soundbash::theme::panelEdge);
    setColour (juce::ComboBox::textColourId, soundbash::theme::text.withAlpha (0.90f));
    setColour (juce::ComboBox::arrowColourId, soundbash::theme::muted);
    setColour (juce::ComboBox::focusedOutlineColourId, soundbash::theme::purple.withAlpha (0.65f));

    setColour (juce::PopupMenu::backgroundColourId, soundbash::theme::panelTop);
    setColour (juce::PopupMenu::textColourId, soundbash::theme::text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId,
               soundbash::theme::purple.withAlpha (0.20f));
    setColour (juce::PopupMenu::highlightedTextColourId, soundbash::theme::text);

    setColour (juce::TooltipWindow::backgroundColourId,
               soundbash::theme::panelTop.darker (0.15f));
    setColour (juce::TooltipWindow::textColourId, soundbash::theme::text);
    setColour (juce::TooltipWindow::outlineColourId,
               soundbash::theme::panelEdge.withAlpha (0.9f));

    setColour (juce::ListBox::backgroundColourId, soundbash::theme::wellTop());
}

juce::Font SoundbashLookAndFeel::getTextButtonFont (juce::TextButton&, int buttonHeight)
{
    return soundbash::theme::font (buttonHeight >= 24 ? 10.5f : 9.5f, true);
}

juce::Font SoundbashLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return soundbash::theme::font (10.5f);
}

juce::Font SoundbashLookAndFeel::getLabelFont (juce::Label&)
{
    return soundbash::theme::font (10.0f);
}

juce::Font SoundbashLookAndFeel::getSliderPopupFont (juce::Slider&)
{
    return soundbash::theme::monoFont (11.0f, true);
}

juce::Label* SoundbashLookAndFeel::createSliderTextBox (juce::Slider& slider)
{
    auto* label = LookAndFeel_V4::createSliderTextBox (slider);
    label->setFont (soundbash::theme::monoFont (10.0f, true));
    label->setJustificationType (juce::Justification::centred);
    label->setMinimumHorizontalScale (0.65f);
    return label;
}

void SoundbashLookAndFeel::drawRotarySlider (juce::Graphics& g,
                                             int x, int y, int width, int height,
                                             float sliderPosProportional,
                                             float rotaryStartAngle,
                                             float rotaryEndAngle,
                                             juce::Slider& slider)
{
    using namespace soundbash;

    const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat().reduced (5.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;

    if (radius <= 2.0f)
        return;

    const float centreX = bounds.getCentreX();
    const float centreY = bounds.getCentreY() - 1.0f;
    const float startAngle = rotaryStartAngle + 0.14f;
    const float endAngle = rotaryEndAngle - 0.14f;
    const float valuePosition = juce::jlimit (0.0f, 1.0f, sliderPosProportional);
    const float angle = startAngle + valuePosition * (endAngle - startAngle);
    const float arcRadius = radius - 4.5f;
    const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);

    // Outer machined arc track.
    juce::Path track;
    track.addCentredArc (centreX, centreY, arcRadius, arcRadius, 0.0f,
                         startAngle, endAngle, true);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.strokePath (track, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::butt));
    g.setColour (juce::Colours::white.withAlpha (0.055f));
    g.strokePath (track, juce::PathStrokeType (1.0f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::butt));

    // Tick marks.
    for (int tick = 0; tick <= 10; ++tick)
    {
        const float tickAngle = startAngle + (endAngle - startAngle) * (float) tick / 10.0f;
        const float inner = arcRadius + 2.8f;
        const float outer = inner + (tick % 5 == 0 ? 3.8f : 2.4f);
        g.setColour (juce::Colours::white.withAlpha (tick % 5 == 0 ? 0.20f : 0.11f));
        g.drawLine (centreX + std::sin (tickAngle) * inner,
                    centreY - std::cos (tickAngle) * inner,
                    centreX + std::sin (tickAngle) * outer,
                    centreY - std::cos (tickAngle) * outer,
                    0.8f);
    }

    // Value arc.
    juce::Path valueArc;
    valueArc.addCentredArc (centreX, centreY, arcRadius, arcRadius, 0.0f,
                            startAngle, angle, true);

    g.setColour (accent.withAlpha (0.20f));
    g.strokePath (valueArc, juce::PathStrokeType (4.4f, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::butt));
    g.setColour (accent.withAlpha (0.95f));
    g.strokePath (valueArc, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));

    // Machined knob body.
    const float knobRadius = radius * 0.66f;

    g.setColour (juce::Colours::black.withAlpha (0.50f));
    g.fillEllipse (centreX - knobRadius - 1.5f, centreY - knobRadius + 0.8f,
                   (knobRadius + 1.5f) * 2.0f, (knobRadius + 1.5f) * 2.0f);

    juce::ColourGradient body (theme::metalLight().brighter (0.12f),
                               centreX - knobRadius * 0.42f,
                               centreY - knobRadius * 0.52f,
                               theme::metalDark().darker (0.10f),
                               centreX + knobRadius * 0.55f,
                               centreY + knobRadius * 0.85f, true);
    g.setGradientFill (body);
    g.fillEllipse (centreX - knobRadius, centreY - knobRadius,
                   knobRadius * 2.0f, knobRadius * 2.0f);

    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.drawEllipse (centreX - knobRadius, centreY - knobRadius,
                   knobRadius * 2.0f, knobRadius * 2.0f, 1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.60f));
    g.drawEllipse (centreX - knobRadius + 1.0f, centreY - knobRadius + 1.0f,
                   (knobRadius - 1.0f) * 2.0f, (knobRadius - 1.0f) * 2.0f, 1.0f);

    // Machined rim highlight and shadow.
    {
        const float rimRadius = knobRadius - 0.7f;
        juce::Path rimHighlight;
        rimHighlight.addCentredArc (centreX, centreY, rimRadius, rimRadius, 0.0f,
                                    -2.65f, -0.50f, true);
        g.setColour (juce::Colours::white.withAlpha (0.16f));
        g.strokePath (rimHighlight, juce::PathStrokeType (1.3f, juce::PathStrokeType::curved,
                                                           juce::PathStrokeType::butt));

        juce::Path rimShadow;
        rimShadow.addCentredArc (centreX, centreY, rimRadius, rimRadius, 0.0f,
                                 0.50f, 2.65f, true);
        g.setColour (juce::Colours::black.withAlpha (0.42f));
        g.strokePath (rimShadow, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved,
                                                        juce::PathStrokeType::butt));
    }

    // Recessed face with fine machining rings.
    const float faceRadius = knobRadius * 0.76f;
    g.setGradientFill (juce::ColourGradient (theme::metalDark().darker (0.35f),
                                             centreX, centreY - faceRadius,
                                             theme::metalMid().darker (0.22f),
                                             centreX, centreY + faceRadius, false));
    g.fillEllipse (centreX - faceRadius, centreY - faceRadius,
                   faceRadius * 2.0f, faceRadius * 2.0f);

    for (int ring = 1; ring <= 3; ++ring)
    {
        const float ringRadius = faceRadius * (0.35f + 0.18f * (float) ring);
        g.setColour (juce::Colours::white.withAlpha (0.030f));
        g.drawEllipse (centreX - ringRadius, centreY - ringRadius,
                       ringRadius * 2.0f, ringRadius * 2.0f, 0.7f);
    }

    // Indicator.
    const float pointerLength = faceRadius * 0.92f;
    const float pointerX = centreX + std::sin (angle) * pointerLength;
    const float pointerY = centreY - std::cos (angle) * pointerLength;
    const float innerX = centreX + std::sin (angle) * faceRadius * 0.22f;
    const float innerY = centreY - std::cos (angle) * faceRadius * 0.22f;

    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawLine (innerX, innerY + 1.0f, pointerX, pointerY + 1.0f, 3.2f);
    g.setColour (theme::text.withAlpha (0.80f));
    g.drawLine (innerX, innerY, pointerX, pointerY, 1.8f);
    g.setColour (accent);
    g.fillEllipse (pointerX - 1.8f, pointerY - 1.8f, 3.6f, 3.6f);

    // Modulation range and live dot.
    if (auto* modKnob = dynamic_cast<ModKnob*> (&slider))
    {
        const int source = modKnob->getModulationSource();

        if (source >= 0)
        {
            const auto colour = theme::sourceColour (source);
            const float depth = juce::jlimit (-1.0f, 1.0f, modKnob->getCurrentDepth());
            const float modulation = juce::jlimit (-1.0f, 1.0f,
                                                   modKnob->getSmoothedModulationOffset());
            const float modulatedPosition = juce::jlimit (0.0f, 1.0f,
                                                          valuePosition + modulation);
            const float rangeLow = juce::jlimit (0.0f, 1.0f,
                                                 valuePosition - std::abs (depth));
            const float rangeHigh = juce::jlimit (0.0f, 1.0f,
                                                  valuePosition + std::abs (depth));
            const float modStart = startAngle + valuePosition * (endAngle - startAngle);
            const float modEnd = startAngle + modulatedPosition * (endAngle - startAngle);
            const float modRadius = arcRadius + 4.2f;

            if (rangeHigh - rangeLow > 0.001f)
            {
                juce::Path rangeArc;
                rangeArc.addCentredArc (centreX, centreY, modRadius, modRadius, 0.0f,
                                        startAngle + rangeLow * (endAngle - startAngle),
                                        startAngle + rangeHigh * (endAngle - startAngle),
                                        true);
                g.setColour (colour.withAlpha (0.20f));
                g.strokePath (rangeArc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved,
                                                              juce::PathStrokeType::butt));
            }

            if (std::abs (modEnd - modStart) > 0.001f)
            {
                juce::Path modArc;
                modArc.addCentredArc (centreX, centreY, modRadius, modRadius, 0.0f,
                                      juce::jmin (modStart, modEnd),
                                      juce::jmax (modStart, modEnd), true);
                g.setColour (colour.withAlpha (0.80f));
                g.strokePath (modArc, juce::PathStrokeType (1.3f, juce::PathStrokeType::curved,
                                                             juce::PathStrokeType::rounded));
            }

            const float dotX = centreX + std::sin (modEnd) * modRadius;
            const float dotY = centreY - std::cos (modEnd) * modRadius;
            const float intensity = std::abs (depth) > 1.0e-4f
                                        ? juce::jlimit (0.0f, 1.0f, std::abs (modulation / depth))
                                        : 0.0f;

            g.setColour (colour.withAlpha (0.16f + 0.16f * intensity));
            g.fillEllipse (dotX - 5.0f, dotY - 5.0f, 10.0f, 10.0f);
            g.setColour (colour);
            g.fillEllipse (dotX - 2.4f, dotY - 2.4f, 4.8f, 4.8f);

            const float baseX = centreX + std::sin (modStart) * modRadius;
            const float baseY = centreY - std::cos (modStart) * modRadius;
            g.setColour (colour.withAlpha (0.45f));
            g.fillEllipse (baseX - 1.4f, baseY - 1.4f, 2.8f, 2.8f);
        }
    }
}

void SoundbashLookAndFeel::drawButtonBackground (juce::Graphics& g,
                                                 juce::Button& button,
                                                 const juce::Colour& backgroundColour,
                                                 bool shouldDrawButtonAsHighlighted,
                                                 bool shouldDrawButtonAsDown)
{
    using namespace soundbash;

    auto bounds = button.getLocalBounds().toFloat().reduced (0.5f);
    const bool toggle = button.getToggleState();
    const bool tab = button.getRadioGroupId() != 0;
    const float corner = tab ? 3.0f : 4.0f;

    auto base = backgroundColour;

    if (shouldDrawButtonAsHighlighted)
        base = base.brighter (0.07f);
    if (shouldDrawButtonAsDown)
        base = base.darker (0.15f);

    if (toggle)
        base = base.brighter (0.04f);

    juce::Graphics::ScopedSaveState save (g);
    g.setGradientFill (juce::ColourGradient (base.brighter (0.10f), bounds.getX(), bounds.getY(),
                                             base.darker (0.18f), bounds.getX(), bounds.getBottom(),
                                             false));
    g.fillRoundedRectangle (bounds, corner);

    g.setTiledImageFill (theme::brushedImage(), 0, 0, 1.0f);
    g.fillRoundedRectangle (bounds, corner);

    if (shouldDrawButtonAsDown)
    {
        g.setColour (juce::Colours::black.withAlpha (0.30f));
        g.fillRoundedRectangle (bounds.reduced (1.0f), corner);
    }

    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.drawHorizontalLine ((int) bounds.getY() + 1,
                          bounds.getX() + corner,
                          bounds.getRight() - corner);

    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawRoundedRectangle (bounds.reduced (0.5f), corner, 1.0f);

    if (toggle && tab)
    {
        g.setColour (theme::purple.withAlpha (0.95f));
        g.fillRoundedRectangle (bounds.getX() + 6.0f, bounds.getBottom() - 2.2f,
                                bounds.getWidth() - 12.0f, 2.0f, 1.0f);
    }
    else if (toggle)
    {
        g.setColour (button.findColour (juce::TextButton::buttonOnColourId).withAlpha (0.70f));
        g.drawRoundedRectangle (bounds.reduced (0.8f), corner, 1.0f);
    }
}

void SoundbashLookAndFeel::drawComboBox (juce::Graphics& g,
                                         int width, int height,
                                         bool isButtonDown,
                                         int buttonX, int buttonY, int buttonW, int buttonH,
                                         juce::ComboBox& box)
{
    using namespace soundbash;

    const auto bounds = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height)
                            .reduced (0.5f);

    theme::drawWell (g, bounds, 4.0f);

    if (isButtonDown)
    {
        g.setColour (theme::purple.withAlpha (0.55f));
        g.drawRoundedRectangle (bounds.reduced (0.5f), 4.0f, 1.0f);
    }

    juce::Path arrow;
    const float cx = (float) buttonX + (float) buttonW * 0.5f;
    const float cy = (float) buttonY + (float) buttonH * 0.5f;
    arrow.startNewSubPath (cx - 4.0f, cy - 2.0f);
    arrow.lineTo (cx, cy + 3.0f);
    arrow.lineTo (cx + 4.0f, cy - 2.0f);

    g.setColour (box.findColour (juce::ComboBox::arrowColourId));
    g.strokePath (arrow, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));
}

void SoundbashLookAndFeel::drawLinearSlider (juce::Graphics& g,
                                             int x, int y, int width, int height,
                                             float sliderPos, float minSliderPos, float maxSliderPos,
                                             juce::Slider::SliderStyle style,
                                             juce::Slider& slider)
{
    using namespace soundbash;

    if (style == juce::Slider::LinearHorizontal
        || style == juce::Slider::LinearBar
        || style == juce::Slider::LinearBarVertical)
    {
        const bool vertical = style == juce::Slider::LinearBarVertical;
        const auto accent = slider.findColour (juce::Slider::trackColourId);

        if (! vertical)
        {
            const float centreY = (float) y + (float) height * 0.5f;
            const auto track = juce::Rectangle<float> ((float) x + 4.0f, centreY - 3.0f,
                                                      (float) width - 8.0f, 6.0f);

            g.setColour (theme::wellTop().brighter (0.05f));
            g.fillRoundedRectangle (track, 3.0f);
            g.setColour (juce::Colours::black.withAlpha (0.60f));
            g.drawRoundedRectangle (track.reduced (0.5f), 3.0f, 1.0f);
            g.setColour (juce::Colours::white.withAlpha (0.04f));
            g.drawHorizontalLine ((int) track.getBottom() - 1,
                                  track.getX() + 3.0f, track.getRight() - 3.0f);

            const float zeroX = (float) x + 4.0f + ((float) width - 8.0f) * 0.5f;
            const float startX = juce::jmin (zeroX, sliderPos);
            const float endX = juce::jmax (zeroX, sliderPos);

            if (endX - startX > 0.5f)
            {
                g.setColour (accent.withAlpha (0.85f));
                g.fillRoundedRectangle (startX, centreY - 2.2f, endX - startX, 4.4f, 2.2f);
            }

            g.setColour (theme::muted.withAlpha (0.75f));
            g.drawVerticalLine ((int) zeroX, centreY - 7.0f, centreY + 7.0f);

            const auto thumb = juce::Rectangle<float> (sliderPos - 4.5f, centreY - 8.0f,
                                                       9.0f, 16.0f);
            g.setGradientFill (juce::ColourGradient (theme::metalLight().brighter (0.16f),
                                                     thumb.getX(), thumb.getY(),
                                                     theme::metalDark(), thumb.getX(),
                                                     thumb.getBottom(), false));
            g.fillRoundedRectangle (thumb, 2.0f);
            g.setColour (theme::purple.withAlpha (0.65f));
            g.drawRoundedRectangle (thumb.reduced (0.5f), 2.0f, 1.0f);
            g.setColour (juce::Colours::black.withAlpha (0.55f));
            g.drawVerticalLine ((int) thumb.getCentreX(), thumb.getY() + 2.0f,
                                thumb.getBottom() - 2.0f);
        }

        return;
    }

    LookAndFeel_V4::drawLinearSlider (g, x, y, width, height, sliderPos,
                                      minSliderPos, maxSliderPos, style, slider);
}
