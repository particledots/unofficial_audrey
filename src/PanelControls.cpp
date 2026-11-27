#include "PanelControls.h"
#include "AudreyParams.h"
#include <SeyFontData.h>

using namespace SeyStyle;

// ------------------------------------------------------------------------------------------------ fonts

namespace
{
    juce::Typeface::Ptr load (const char* data, int size)
    {
        return juce::Typeface::createSystemTypefaceFor (data, (size_t) size);
    }
    struct Faces
    {
        juce::Typeface::Ptr regular = load (SeyFontData::SpaceGroteskRegular_ttf, SeyFontData::SpaceGroteskRegular_ttfSize);
        juce::Typeface::Ptr medium  = load (SeyFontData::SpaceGroteskMedium_ttf, SeyFontData::SpaceGroteskMedium_ttfSize);
        juce::Typeface::Ptr title   = load (SeyFontData::MarcellusRegular_ttf, SeyFontData::MarcellusRegular_ttfSize);
    };
    Faces& faces() { static Faces f; return f; }

    juce::Font make (juce::Typeface::Ptr face, float size, float spacing)
    {
        // If a font could not be read for any reason, fall back to the system font rather than draw nothing.
        juce::FontOptions o = face != nullptr ? juce::FontOptions (face) : juce::FontOptions();
        juce::Font f (o.withPointHeight (size));
        if (spacing > 0.0f)
            f = f.withExtraKerningFactor (spacing / f.getHeight());
        return f;
    }
}

juce::Font SeyStyle::font (float size, bool medium, float spacing)
{
    return make (medium ? faces().medium : faces().regular, size, spacing);
}

juce::Font SeyStyle::titleFont()
{
    return make (faces().title, titleSize, 8.0f);
}

// ------------------------------------------------------------------------------------------------ look

SeyLookAndFeel::SeyLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, muted());
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId, lamp().withAlpha (0.35f));
    setColour (juce::Label::textColourId, muted());
    setColour (juce::Label::outlineWhenEditingColourId, gold());
    setColour (juce::TextEditor::backgroundColourId, editBox());
    setColour (juce::TextEditor::textColourId, text());
    setColour (juce::TextEditor::highlightColourId, lampFill());
    setColour (juce::TextEditor::highlightedTextColourId, text());
    setColour (juce::TextEditor::outlineColourId, gold());
    setColour (juce::TextEditor::focusedOutlineColourId, gold());
    setColour (juce::CaretComponent::caretColourId, goldText());
    setColour (juce::PopupMenu::backgroundColourId, editBox());
    setColour (juce::PopupMenu::textColourId, text());
    setColour (juce::PopupMenu::highlightedBackgroundColourId, lampFill());
    setColour (juce::PopupMenu::highlightedTextColourId, text());
}

void SeyLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end,
                                       juce::Slider&)
{
    const auto r = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    const float u = juce::jmin (r.getWidth(), r.getHeight()) / 62.0f;     // one unit of a standard (62-unit) knob
    const auto c = r.getCentre();
    auto disc = [&] (float radius, juce::Colour fill, juce::Colour line, float lw)
    {
        g.setColour (fill);
        g.fillEllipse (c.x - radius, c.y - radius, radius * 2.0f, radius * 2.0f);
        g.setColour (line);
        g.drawEllipse (c.x - radius, c.y - radius, radius * 2.0f, radius * 2.0f, lw);
    };
    disc (22.0f * u, skirt(), skirtLine(), 1.2f);
    disc (16.0f * u, cap(), capLine(), 0.8f);

    const float a = start + pos * (end - start);
    const float sx = std::sin (a), sy = -std::cos (a);
    juce::Path p;
    p.startNewSubPath (c.x + 5.0f * u * sx, c.y + 5.0f * u * sy);
    p.lineTo (c.x + 15.0f * u * sx, c.y + 15.0f * u * sy);
    g.setColour (pointer());
    g.strokePath (p, juce::PathStrokeType (2.0f * u, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

juce::Slider::SliderLayout SeyLookAndFeel::getSliderLayout (juce::Slider& s)
{
    juce::Slider::SliderLayout layout;
    const float r = (float) s.getProperties().getWithDefault ("arcRadius", 31.0);
    const float w = (float) s.getWidth();
    layout.sliderBounds = juce::Rectangle<float> (w * 0.5f - r, 0.0f, 2.0f * r, 2.0f * r).toNearestInt();
    // the value line: its text's baseline sits SeyKnob::valueBaseline below the knob's centre
    const float top = r + SeyKnob::valueBaseline (r) - 11.0f;
    layout.textBoxBounds = juce::Rectangle<float> (0.0f, top, w, 15.0f).toNearestInt();
    return layout;
}

juce::Label* SeyLookAndFeel::createSliderTextBox (juce::Slider& slider)
{
    auto* l = juce::LookAndFeel_V4::createSliderTextBox (slider);
    l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
    l->setColour (juce::Label::textColourId, muted());
    l->setColour (juce::Label::outlineWhenEditingColourId, gold());
    l->setFont (font (valueSize));
    l->setJustificationType (juce::Justification::centred);
    l->setBorderSize (juce::BorderSize<int> (0));
    return l;
}

void SeyLookAndFeel::drawLabel (juce::Graphics& g, juce::Label& label)
{
    if (label.isBeingEdited()) return;   // the text editor draws itself
    // baseline 11 units below the line's top (see getSliderLayout)
    textIn (g, label.getText(), font (valueSize), (float) label.getWidth() * 0.5f, 11.0f,
            label.findColour (juce::Label::textColourId), juce::Justification::centred);
}

void SeyLookAndFeel::fillTextEditorBackground (juce::Graphics& g, int w, int h, juce::TextEditor&)
{
    g.setColour (editBox());
    g.fillRoundedRectangle (0.0f, 0.0f, (float) w, (float) h, 3.0f);
}

void SeyLookAndFeel::drawTextEditorOutline (juce::Graphics& g, int w, int h, juce::TextEditor&)
{
    g.setColour (gold());
    g.drawRoundedRectangle (0.5f, 0.5f, (float) w - 1.0f, (float) h - 1.0f, 3.0f, 0.8f);
}

void SeyLookAndFeel::drawCornerResizer (juce::Graphics& g, int w, int h, bool over, bool dragging)
{
    g.setColour (gold().withAlpha (over || dragging ? 0.9f : 0.6f));
    const float s = (float) juce::jmin (w, h);
    for (int i = 0; i < 3; ++i)
    {
        const float o = s * (0.25f + 0.25f * (float) i);
        g.drawLine ((float) w - o, (float) h - 1.0f, (float) w - 1.0f, (float) h - o, 1.0f);
    }
}

// ------------------------------------------------------------------------------------------------ knob

SeyKnob::SeyKnob (juce::AudioProcessorValueTreeState& state, int paramId, float arcRadius)
    : juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow), id (paramId), radius (arcRadius)
{
    getProperties().set ("arcRadius", (double) arcRadius);
    // same feel as before 0.2.0: 7:30 to 4:30, drag sensitivity 180, the value can be typed
    setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    setTextBoxStyle (juce::Slider::TextBoxBelow, false, (int) valueRoom, 15);
    setTextBoxIsEditable (true);
    setMouseDragSensitivity (180);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, audrey::paramInfo (paramId).id, *this);
    // Show the same text as the host ("1.00 ms", "8.00 kHz"); the attachment already parses typed text.
    textFromValueFunction = [paramId] (double v) { return juce::String (audrey::formatValue (paramId, (float) v)); };
    updateText();
}

// ------------------------------------------------------------------------------------------------ switches

SeySwitch::SeySwitch (juce::RangedAudioParameter& p, juce::String l, Kind k)
    : label (std::move (l)), kind (k),
      attachment (p, [this] (float v) { on = v >= 0.5f; repaint(); }, nullptr)
{
    attachment.sendInitialUpdate();
}

float SeySwitch::naturalWidth (const juce::String& label, Kind k)
{
    if (k == Kind::Round)
        return 20.0f + roundR + roundTextGap + widthOf (label, font (labelSize, false, roundSpacing)) + 4.0f;
    return 17.0f + widthOf (label, font (labelSize, false, optionSpacing)) + 4.0f;
}

void SeySwitch::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const float cy = b.getCentreY();
    if (kind == Kind::Round)
    {
        const float cx = b.getX() + 20.0f;
        if (on)
        {
            g.setColour (lamp().withAlpha (0.18f));
            g.fillEllipse (cx - 19.0f, cy - 19.0f, 38.0f, 38.0f);
            g.setColour (lampFill());
            g.fillEllipse (cx - roundR, cy - roundR, roundR * 2.0f, roundR * 2.0f);
            g.setColour (lamp());
            g.drawEllipse (cx - roundR, cy - roundR, roundR * 2.0f, roundR * 2.0f, 1.4f);
        }
        else
        {
            g.setColour (skirt());
            g.fillEllipse (cx - roundR, cy - roundR, roundR * 2.0f, roundR * 2.0f);
            g.setColour (gold());
            g.drawEllipse (cx - roundR, cy - roundR, roundR * 2.0f, roundR * 2.0f, 1.1f);
        }
        textIn (g, label, font (labelSize, false, roundSpacing), cx + roundR + roundTextGap, cy + 4.0f,
                text(), juce::Justification::centredLeft);
        return;
    }
    drawLamp (g, b.getX() + 8.0f, cy, on, on ? 3.2f : 3.0f);
    textIn (g, label, font (labelSize, false, optionSpacing), b.getX() + 17.0f, cy + 4.0f,
            on ? text() : soft(), juce::Justification::centredLeft);
}

void SeySwitch::mouseDown (const juce::MouseEvent&)
{
    if (! isEnabled()) return;
    attachment.setValueAsCompleteGesture (on ? 0.0f : 1.0f);
}
