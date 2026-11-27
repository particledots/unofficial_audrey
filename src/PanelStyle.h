// Colours, fonts and text helpers of the Seymour panel.
// The "gold sections" look, taken from the Anamnesis plugin 0.3.1 (github.com/particledots/Anamnesis-): black panel,
// gold hairline frames and flow lines, cream knob caps on black skirts, blue lamps as the only colour (on / chosen).
// Seymour adds the ring patterns around Feedback Gain, Body and Echo Time (in gold), after the earlier Audrey panel.
// Approved mock-up: 26 Nov 2026 (gold rings).

#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace SeyStyle
{
    inline juce::Colour panel()       { return juce::Colour (0xFF0B0B0C); }
    inline juce::Colour gold()        { return juce::Colour (0xFFB08D57); }   // frames, lines, outlines, rings
    inline juce::Colour goldText()    { return juce::Colour (0xFFD4B27A); }   // the title, section titles
    inline juce::Colour text()        { return juce::Colour (0xFFE8E1D0); }   // labels
    inline juce::Colour soft()        { return juce::Colour (0xFFB5AC98); }   // labels of switches that are off
    inline juce::Colour muted()       { return juce::Colour (0xFFA39886); }   // values, small print
    inline juce::Colour lamp()        { return juce::Colour (0xFF4C9BFF); }   // lit lamps
    inline juce::Colour lampFill()    { return juce::Colour (0xFF1B3A66); }   // a lit round button
    inline juce::Colour skirt()       { return juce::Colour (0xFF121212); }   // knob skirts, round buttons
    inline juce::Colour skirtLine()   { return juce::Colour (0xFF2E2A22); }
    inline juce::Colour cap()         { return juce::Colour (0xFFE9E2D2); }   // knob caps
    inline juce::Colour capLine()     { return juce::Colour (0xFFBFB6A2); }
    inline juce::Colour pointer()     { return juce::Colour (0xFF161514); }
    inline juce::Colour editBox()     { return juce::Colour (0xFF16161A); }   // a value being typed in

    inline constexpr float ringAlpha = 0.55f;   // the ring patterns

    // The panel is designed at 860 x 602 units (10:7, the window's shape) and scaled to the window.
    inline constexpr int panelW = 860;
    inline constexpr int panelH = 602;

    // The title "SEYMOUR" is centred at x = 430 and must stay between these two x positions at every window size
    // (inside the two gold ornament lines; checked by the panel check, also in the drawn pixels).
    inline constexpr float titleLeft = 330.0f, titleRight = 530.0f, titleSize = 24.0f, titleBaseline = 33.0f;
    inline constexpr float ornamentLeftEnd = 320.0f, ornamentRightStart = 540.0f;
    inline constexpr float ornamentLeftStart = 250.0f, ornamentRightEnd = 610.0f;
    inline const char* const titleText = "SEYMOUR";

    // Space Grotesk (built in, so every Mac and the check measure the same). spacing = extra letter spacing in units.
    juce::Font font (float size, bool medium = false, float spacing = 0.0f);
    // Marcellus (built in): the title.
    juce::Font titleFont();

    // The small caps used for knob names and section titles, and the value text.
    inline constexpr float capsSize = 11.0f, capsSpacing = 2.0f, valueSize = 11.0f;

    inline void textIn (juce::Graphics& g, const juce::String& s, const juce::Font& f, float x, float y, juce::Colour c,
                        juce::Justification just)
    {
        g.setColour (c);
        g.setFont (f);
        const float asc = f.getAscent(), h = f.getHeight();
        const float w = 900.0f;
        juce::Rectangle<float> r;
        if (just == juce::Justification::centredLeft)       r = { x, y - asc, w, h };
        else if (just == juce::Justification::centredRight) r = { x - w, y - asc, w, h };
        else                                                 r = { x - w * 0.5f, y - asc, w, h };
        g.drawText (s, r, just, false);
    }

    inline float widthOf (const juce::String& s, const juce::Font& f)
    {
        juce::GlyphArrangement ga;
        ga.addLineOfText (f, s, 0.0f, 0.0f);
        return ga.getBoundingBox (0, -1, true).getWidth();
    }
    inline float titleWidth() { return widthOf (titleText, titleFont()); }

    // A lamp: lit = blue with a soft halo; off = a thin ring.
    inline void drawLamp (juce::Graphics& g, float cx, float cy, bool lit, float r = 3.2f)
    {
        if (lit)
        {
            g.setColour (lamp().withAlpha (0.22f));
            g.fillEllipse (cx - r * 2.2f, cy - r * 2.2f, r * 4.4f, r * 4.4f);
            g.setColour (lamp());
            g.fillEllipse (cx - r, cy - r, r * 2.0f, r * 2.0f);
        }
        else
        {
            g.setColour (muted());
            g.drawEllipse (cx - r + 0.3f, cy - r + 0.3f, r * 2.0f - 0.6f, r * 2.0f - 0.6f, 0.9f);
        }
    }
}
