#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include "AcnaBrandTheme.h"

#include <array>
#include <cmath>

namespace soundbash::theme
{
    /** Semantic accent slots used by the palette remapper. */
    enum PaletteSlot
    {
        slotBackgroundTop = 0,
        slotBackgroundBottom,
        slotPanelTop,
        slotPanelBottom,
        slotPanelEdge,
        slotText,
        slotMuted,
        slotPurple,
        slotViolet,
        slotMagenta,
        slotCyan,
        slotAmber,
        slotLime,
        slotOrange,
        slotPink,
        slotRed,
        numPaletteSlots
    };

    struct Palette
    {
        const char* name;
        std::array<juce::uint32, numPaletteSlots> argb;
    };

    inline const std::array<Palette, 6> palettes
    {{
        { "GUNMETAL", {{
            0xff191c21, 0xff090a0c, 0xff343a43, 0xff1b1e23, 0xff525b68,
            0xffdfe3e8, 0xff8a919c,
            0xffc08a4e, 0xff8d98a8, 0xffa86a4a, 0xff7fa6bf, 0xffd6a24a,
            0xff8fa58a, 0xffc98246, 0xffb98a7a, 0xffb85445
        }} },
        { "TITANIUM", {{
            0xff20252c, 0xff0c0e12, 0xff3d4550, 0xff222831, 0xff606b78,
            0xffe4e8ee, 0xff939ba6,
            0xff9db6cc, 0xff6f8ba3, 0xffb0a58f, 0xff8fc6d8, 0xffd8b56a,
            0xff9fb89a, 0xffcda06a, 0xffc6a8a8, 0xffb85f55
        }} },
        { "COPPER", {{
            0xff221814, 0xff0c0908, 0xff45322a, 0xff241a16, 0xff745544,
            0xffeee3d6, 0xffa08b7c,
            0xffcf8f5a, 0xffa86f45, 0xffb56a52, 0xff7f9aa6, 0xffd8b273,
            0xff9aa884, 0xffc47a3e, 0xffc79585, 0xffb3543f
        }} },
        { "OXIDE", {{
            0xff1d1c1a, 0xff0b0b0a, 0xff39352f, 0xff1d1a18, 0xff5d5750,
            0xffe6e2dc, 0xff96908a,
            0xffc1764f, 0xff8f6a52, 0xffa85e44, 0xff7d8f95, 0xffd2a563,
            0xff9aa07e, 0xffbf7540, 0xffb98f80, 0xffb04a3a
        }} },
        { "VERDANT", {{
            0xff171e1a, 0xff080c0a, 0xff2e3f37, 0xff171f1b, 0xff556d61,
            0xffe2eae4, 0xff8fa197,
            0xff7fae96, 0xff5f8a76, 0xffa98f67, 0xff7fadb5, 0xffc8ab6b,
            0xff94ad80, 0xffc0955e, 0xffb39c94, 0xffa85a4a
        }} },
        { "BLACKOUT", {{
            0xff111113, 0xff060607, 0xff262629, 0xff141417, 0xff424248,
            0xffe9e9ec, 0xff8f8f96,
            0xffc4c7cc, 0xff9a9da3, 0xffb08f7f, 0xffa8bcc7, 0xffd0c09a,
            0xffa7ad9a, 0xffc9a279, 0xffc0aaa6, 0xffb85a52
        }} }
    }};

    inline constexpr int numPalettes = (int) palettes.size();

    inline int currentPalette = 0;
    inline int paletteRevision = 0;
    inline bool brandModeActive = false;
    inline std::array<juce::Colour, numPaletteSlots> previousColours {};
    inline bool hasPreviousColours = false;

    inline juce::Colour backgroundTop    { 0xff16181c };
    inline juce::Colour backgroundBottom { 0xff08090b };
    inline juce::Colour panelTop         { 0xff262a30 };
    inline juce::Colour panelBottom      { 0xff14161a };
    inline juce::Colour panelEdge        { 0xff3c424b };
    inline juce::Colour text             { 0xffdfe3e8 };
    inline juce::Colour muted            { 0xff8a919c };
    inline juce::Colour purple           { 0xffc08a4e };
    inline juce::Colour violet           { 0xff8d98a8 };
    inline juce::Colour magenta          { 0xffa86a4a };
    inline juce::Colour cyan             { 0xff7fa6bf };
    inline juce::Colour amber            { 0xffd6a24a };
    inline juce::Colour lime             { 0xff8fa58a };
    inline juce::Colour orange           { 0xffc98246 };
    inline juce::Colour pink             { 0xffb98a7a };
    inline juce::Colour red              { 0xffb85445 };

    /** Material shades derived from the current palette. */
    inline juce::Colour metalLight()  { return panelTop.brighter (0.34f); }
    inline juce::Colour metalMid()    { return panelTop.brighter (0.10f); }
    inline juce::Colour metalDark()   { return panelBottom.darker (0.18f); }
    inline juce::Colour wellTop()     { return panelBottom.darker (0.55f); }
    inline juce::Colour wellBottom()  { return panelBottom.darker (0.12f); }
    inline juce::Colour highlight()   { return juce::Colours::white.withAlpha (0.07f); }
    inline juce::Colour shadow()      { return juce::Colours::black.withAlpha (0.48f); }

    inline std::array<juce::Colour, numPaletteSlots> currentColours()
    {
        return {{ backgroundTop, backgroundBottom, panelTop, panelBottom, panelEdge,
                  text, muted, purple, violet, magenta, cyan, amber, lime, orange,
                  pink, red }};
    }

    inline void applyPalette (int index)
    {
        const int clamped = juce::jlimit (0, numPalettes - 1, index);
        const auto before = currentColours();
        const auto& definition = palettes[(size_t) clamped];

        backgroundTop    = juce::Colour (definition.argb[(size_t) slotBackgroundTop]);
        backgroundBottom = juce::Colour (definition.argb[(size_t) slotBackgroundBottom]);
        panelTop         = juce::Colour (definition.argb[(size_t) slotPanelTop]);
        panelBottom      = juce::Colour (definition.argb[(size_t) slotPanelBottom]);
        panelEdge        = juce::Colour (definition.argb[(size_t) slotPanelEdge]);
        text             = juce::Colour (definition.argb[(size_t) slotText]);
        muted            = juce::Colour (definition.argb[(size_t) slotMuted]);
        purple           = juce::Colour (definition.argb[(size_t) slotPurple]);
        violet           = juce::Colour (definition.argb[(size_t) slotViolet]);
        magenta          = juce::Colour (definition.argb[(size_t) slotMagenta]);
        cyan             = juce::Colour (definition.argb[(size_t) slotCyan]);
        amber            = juce::Colour (definition.argb[(size_t) slotAmber]);
        lime             = juce::Colour (definition.argb[(size_t) slotLime]);
        orange           = juce::Colour (definition.argb[(size_t) slotOrange]);
        pink             = juce::Colour (definition.argb[(size_t) slotPink]);
        red              = juce::Colour (definition.argb[(size_t) slotRed]);

        previousColours = before;
        hasPreviousColours = true;
        currentPalette = clamped;
        brandModeActive = false;
        ++paletteRevision;
    }

    /** Brand System V1 slots for the active brand mode. */
    inline std::array<juce::uint32, numPaletteSlots> brandSlots (acna::brandtheme::Mode mode)
    {
        const auto p = acna::brandtheme::makePalette (mode, acna::brandtheme::Product::Soundbash);
        return {{
            p.background.getARGB(), p.backgroundAlt.getARGB(),
            p.surfaceAlt.getARGB(), p.surface.getARGB(), p.border.getARGB(),
            p.text.getARGB(), p.textMuted.getARGB(),
            p.accent.getARGB(), p.secondary.getARGB(), p.secondaryDim.getARGB(),
            p.secondarySoft.getARGB(), p.warning.getARGB(), p.success.getARGB(),
            p.accentSoft.getARGB(), juce::Colour (0xffb98a7a).getARGB(), p.danger.getARGB()
        }};
    }

    inline void applyBrandPalette (acna::brandtheme::Mode mode)
    {
        const auto before = currentColours();
        const auto slots = brandSlots (mode);

        backgroundTop    = juce::Colour (slots[(size_t) slotBackgroundTop]);
        backgroundBottom = juce::Colour (slots[(size_t) slotBackgroundBottom]);
        panelTop         = juce::Colour (slots[(size_t) slotPanelTop]);
        panelBottom      = juce::Colour (slots[(size_t) slotPanelBottom]);
        panelEdge        = juce::Colour (slots[(size_t) slotPanelEdge]);
        text             = juce::Colour (slots[(size_t) slotText]);
        muted            = juce::Colour (slots[(size_t) slotMuted]);
        purple           = juce::Colour (slots[(size_t) slotPurple]);
        violet           = juce::Colour (slots[(size_t) slotViolet]);
        magenta          = juce::Colour (slots[(size_t) slotMagenta]);
        cyan             = juce::Colour (slots[(size_t) slotCyan]);
        amber            = juce::Colour (slots[(size_t) slotAmber]);
        lime             = juce::Colour (slots[(size_t) slotLime]);
        orange           = juce::Colour (slots[(size_t) slotOrange]);
        pink             = juce::Colour (slots[(size_t) slotPink]);
        red              = juce::Colour (slots[(size_t) slotRed]);

        previousColours = before;
        hasPreviousColours = true;
        currentPalette = -1;
        brandModeActive = true;
        ++paletteRevision;
    }

    /** Maps a colour cached from any palette onto the current one. */
    inline juce::Colour remapCachedColour (juce::Colour colour)
    {
        const auto now = currentColours();
        int bestIndex = -1;
        int bestDistance = 1 << 30;

        for (const auto& palette : palettes)
        {
            for (int i = 0; i < numPaletteSlots; ++i)
            {
                const juce::Colour candidate (palette.argb[(size_t) i]);
                const int dr = std::abs ((int) candidate.getRed() - (int) colour.getRed());
                const int dg = std::abs ((int) candidate.getGreen() - (int) colour.getGreen());
                const int db = std::abs ((int) candidate.getBlue() - (int) colour.getBlue());
                const int distance = dr * dr + dg * dg + db * db;

                if (distance < bestDistance)
                {
                    bestDistance = distance;
                    bestIndex = i;
                }
            }
        }

        if (brandModeActive)
        {
            const auto slots = brandSlots (acna::brandtheme::currentMode);
            for (int i = 0; i < numPaletteSlots; ++i)
            {
                const juce::Colour candidate (slots[(size_t) i]);
                const int dr = std::abs ((int) candidate.getRed() - (int) colour.getRed());
                const int dg = std::abs ((int) candidate.getGreen() - (int) colour.getGreen());
                const int db = std::abs ((int) candidate.getBlue() - (int) colour.getBlue());
                const int distance = dr * dr + dg * dg + db * db;

                if (distance < bestDistance)
                {
                    bestDistance = distance;
                    bestIndex = i;
                }
            }
        }

        if (bestIndex >= 0 && bestDistance <= 12000)
        {
            auto mapped = now[(size_t) bestIndex];
            return mapped.withAlpha (colour.getFloatAlpha());
        }

        return colour;
    }

    inline juce::Colour sourceColour (int source)
    {
        switch (source)
        {
            case 0: return purple;
            case 1: return magenta;
            case 2: return orange;
            case 3: return amber;
            case 4: return pink;
            case 5: return lime;
            case 6: return cyan;
            case 7: return cyan.brighter (0.25f);
            default: return muted;
        }
    }

    /** Clean interface face. */
    inline juce::Font font (float size, bool bold = false)
    {
        return juce::Font (juce::FontOptions ("Segoe UI", size,
                                              bold ? juce::Font::bold : juce::Font::plain));
    }

    /** Technical face for values, frequencies and timing. */
    inline juce::Font monoFont (float size, bool bold = false)
    {
        return juce::Font (juce::FontOptions ("Consolas", size,
                                              bold ? juce::Font::bold : juce::Font::plain));
    }

    /** A tiled brushed-metal grain, generated once. */
    inline const juce::Image& brushedImage()
    {
        static const juce::Image image = []
        {
            juce::Image result (juce::Image::ARGB, 256, 256, true);
            juce::Graphics g (result);
            juce::Random random (0x51b0a5);

            for (int y = 0; y < 256; ++y)
            {
                const float alpha = 0.008f + random.nextFloat() * 0.028f;
                g.setColour (juce::Colours::white.withAlpha (alpha));
                g.drawHorizontalLine (y, 0.0f, 256.0f);

                if ((y % 4) == 0)
                {
                    g.setColour (juce::Colours::black.withAlpha (0.024f));
                    g.drawHorizontalLine (y, 0.0f, 256.0f);
                }
            }

            for (int i = 0; i < 700; ++i)
            {
                g.setColour (juce::Colours::white.withAlpha (0.010f + random.nextFloat() * 0.024f));
                g.fillRect ((float) random.nextInt (256), (float) random.nextInt (256), 1.0f, 1.0f);
            }

            return result;
        }();

        return image;
    }

    inline void fillBrushed (juce::Graphics& g,
                             juce::Rectangle<float> bounds,
                             juce::Colour top,
                             juce::Colour bottom,
                             float corner)
    {
        juce::Graphics::ScopedSaveState save (g);

        g.setGradientFill (juce::ColourGradient (top, bounds.getX(), bounds.getY(),
                                                 bottom, bounds.getX(), bounds.getBottom(),
                                                 false));
        g.fillRoundedRectangle (bounds, corner);

        g.setTiledImageFill (brushedImage(), 0, 0, 1.0f);
        g.fillRoundedRectangle (bounds, corner);

        // Faint top sheen, like light across a machined plate.
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.035f),
                                                 bounds.getX(), bounds.getY(),
                                                 juce::Colours::transparentWhite,
                                                 bounds.getX(), bounds.getY() + 24.0f,
                                                 false));
        g.fillRoundedRectangle (bounds, corner);
    }

    inline void drawWell (juce::Graphics& g, juce::Rectangle<float> bounds, float corner = 5.0f)
    {
        juce::Graphics::ScopedSaveState save (g);
        g.setGradientFill (juce::ColourGradient (wellTop(), bounds.getX(), bounds.getY(),
                                                 wellBottom(), bounds.getX(), bounds.getBottom(),
                                                 false));
        g.fillRoundedRectangle (bounds, corner);

        g.setColour (juce::Colours::white.withAlpha (0.035f));
        g.drawHorizontalLine ((int) bounds.getBottom() - 1,
                              bounds.getX() + corner,
                              bounds.getRight() - corner);
        g.drawVerticalLine ((int) bounds.getRight() - 1,
                            bounds.getY() + corner,
                            bounds.getBottom() - corner);

        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.drawRoundedRectangle (bounds.reduced (0.5f), corner, 1.0f);
        g.drawHorizontalLine ((int) bounds.getY() + 1,
                              bounds.getX() + corner,
                              bounds.getRight() - corner);
    }

    inline void drawScrew (juce::Graphics& g, float x, float y, float radius = 2.5f)
    {
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillEllipse (x - radius + 0.4f, y - radius + 0.7f, radius * 2.0f, radius * 2.0f);

        g.setGradientFill (juce::ColourGradient (metalLight(), x - radius, y - radius,
                                                 metalDark(), x + radius, y + radius, false));
        g.fillEllipse (x - radius, y - radius, radius * 2.0f, radius * 2.0f);

        g.setColour (juce::Colours::black.withAlpha (0.60f));
        g.drawLine (x - radius * 0.55f, y - radius * 0.55f,
                    x + radius * 0.55f, y + radius * 0.55f, 0.8f);
        g.setColour (juce::Colours::white.withAlpha (0.16f));
        g.drawEllipse (x - radius + 0.5f, y - radius + 0.5f,
                       (radius - 0.5f) * 2.0f, (radius - 0.5f) * 2.0f, 0.7f);
    }

    inline void drawPanel (juce::Graphics& g,
                           juce::Rectangle<float> bounds,
                           juce::Colour accent,
                           const juce::String& title,
                           const juce::String& number = {},
                           bool dimmed = false)
    {
        // Recessed shadow under the plate.
        g.setColour (juce::Colours::black.withAlpha (0.38f));
        g.fillRoundedRectangle (bounds.translated (0.0f, 2.0f).reduced (1.0f), 6.0f);

        fillBrushed (g, bounds, panelTop, panelBottom, 6.0f);

        // Machined edge: light above, shadow below.
        g.setColour (juce::Colours::white.withAlpha (0.055f));
        g.drawHorizontalLine ((int) bounds.getY() + 1,
                              bounds.getX() + 6.0f,
                              bounds.getRight() - 6.0f);
        g.setColour (juce::Colours::black.withAlpha (0.50f));
        g.drawHorizontalLine ((int) bounds.getBottom() - 2,
                              bounds.getX() + 6.0f,
                              bounds.getRight() - 6.0f);
        g.setColour (panelEdge.withAlpha (0.85f));
        g.drawRoundedRectangle (bounds.reduced (0.5f), 6.0f, 1.0f);

        // Screws at the panel shoulders.
        drawScrew (g, bounds.getX() + 7.0f, bounds.getY() + 7.0f);
        drawScrew (g, bounds.getRight() - 7.0f, bounds.getY() + 7.0f);

        auto titleArea = bounds.reduced (16.0f, 7.0f).removeFromTop (17.0f);

        // Small status LED instead of a colour stripe.
        const auto led = juce::Rectangle<float> (titleArea.getX(), titleArea.getCentreY() - 1.5f,
                                                 3.0f, 3.0f);
        g.setColour ((dimmed ? muted : accent).withAlpha (0.95f));
        g.fillRect (led);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.drawRect (led.expanded (0.6f), 1.0f);

        titleArea.removeFromLeft (9.0f);

        if (number.isNotEmpty())
        {
            g.setFont (monoFont (8.0f, true));
            g.setColour ((dimmed ? muted : muted).withAlpha (0.85f));
            g.drawText (number, titleArea.removeFromLeft (24.0f),
                        juce::Justification::centredLeft);
        }

        g.setFont (font (9.5f, true));
        g.setColour ((dimmed ? muted : text).withAlpha (0.90f));
        g.drawText (title.toUpperCase(), titleArea, juce::Justification::centredLeft);
    }

    inline void drawLogo (juce::Graphics& g, juce::Rectangle<float> bounds)
    {
        const auto centreX = bounds.getCentreX();
        const auto top = bounds.getY() + 2.0f;
        const auto bottom = bounds.getBottom() - 2.0f;

        juce::Path left;
        left.startNewSubPath (centreX, top);
        left.lineTo (bounds.getX() + 2.0f, bottom);
        left.lineTo (bounds.getX() + bounds.getWidth() * 0.33f, bottom);
        left.closeSubPath();

        juce::Path right;
        right.startNewSubPath (centreX, top);
        right.lineTo (bounds.getRight() - 2.0f, bottom);
        right.lineTo (bounds.getRight() - bounds.getWidth() * 0.33f, bottom);
        right.closeSubPath();

        juce::Path crossbar;
        crossbar.startNewSubPath (bounds.getX() + bounds.getWidth() * 0.25f,
                                  bottom - bounds.getHeight() * 0.30f);
        crossbar.lineTo (bounds.getRight() - bounds.getWidth() * 0.25f,
                         bottom - bounds.getHeight() * 0.30f);
        crossbar.lineTo (bounds.getRight() - bounds.getWidth() * 0.33f,
                         bottom - bounds.getHeight() * 0.12f);
        crossbar.lineTo (bounds.getX() + bounds.getWidth() * 0.33f,
                         bottom - bounds.getHeight() * 0.12f);
        crossbar.closeSubPath();

        juce::ColourGradient logoGradient (metalLight(), bounds.getX(), top,
                                           panelEdge, bounds.getRight(), bottom, false);
        g.setGradientFill (logoGradient);

        juce::Path mark;
        mark.addPath (left);
        mark.addPath (right);
        mark.setUsingNonZeroWinding (true);

        g.fillPath (mark);
        g.setColour (backgroundBottom);
        g.fillPath (crossbar);

        g.setColour (juce::Colours::white.withAlpha (0.22f));
        g.strokePath (mark, juce::PathStrokeType (0.7f));
    }

    inline void drawGrip (juce::Graphics& g, juce::Rectangle<float> area, juce::Colour colour)
    {
        g.setColour (colour.withAlpha (0.45f));

        for (int i = 0; i < 3; ++i)
        {
            const float y = area.getY() + 3.0f + (float) i * 4.0f;
            g.fillEllipse (area.getX(), y, 1.6f, 1.6f);
            g.fillEllipse (area.getX() + 4.0f, y, 1.6f, 1.6f);
        }
    }
}
