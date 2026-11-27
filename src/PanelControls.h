// The Seymour panel's controls: knobs (with their value text, which can be typed into), and the on/off switches
// (round buttons and option lamps). Drawing taken from the Anamnesis plugin 0.3.1.

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PanelStyle.h"

class SeyLookAndFeel : public juce::LookAndFeel_V4
{
public:
    SeyLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    juce::Slider::SliderLayout getSliderLayout (juce::Slider&) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
    void drawLabel (juce::Graphics&, juce::Label&) override;
    juce::Font getLabelFont (juce::Label&) override { return SeyStyle::font (SeyStyle::valueSize); }
    void fillTextEditorBackground (juce::Graphics&, int w, int h, juce::TextEditor&) override;
    void drawTextEditorOutline (juce::Graphics&, int w, int h, juce::TextEditor&) override;
    void drawCornerResizer (juce::Graphics&, int w, int h, bool isMouseOver, bool isMouseDragging) override;
};

// A knob bound to one parameter: a black skirt with a cream cap and a dark pointer line, and its value below
// (click the value to type one). The gold range arc and the name are part of the panel's fixed artwork.
// Bounds (panel units): the arc's square (2R) at the top, the name's room, then the value's line.
class SeyKnob : public juce::Slider
{
public:
    SeyKnob (juce::AudioProcessorValueTreeState&, int paramId, float arcRadius);
    float arcRadius() const { return radius; }
    int paramId() const { return id; }

    static constexpr float valueRoom = 88.0f;              // the value line's width
    static float boundsWidth (float r) { return juce::jmax (2.0f * r, valueRoom); }
    static float boundsHeight (float r) { return 2.0f * r + 40.0f; }
    static float nameBaseline (float r) { return r + 21.0f; }   // below the knob's centre
    static float valueBaseline (float r) { return r + 36.0f; }  // below the knob's centre

private:
    int id;
    float radius;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

// An on/off switch bound to one parameter.
//   Round:  a round button with its label to the right (LFO, Drone); lit blue when on.
//   Option: a lamp with its label (Body Tune).
class SeySwitch : public juce::Component
{
public:
    enum class Kind { Round, Option };
    SeySwitch (juce::RangedAudioParameter&, juce::String label, Kind);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    bool isOn() const { return on; }
    const juce::String& getLabel() const { return label; }
    Kind getKind() const { return kind; }

    // The width this switch needs for its label, in panel units, and where its label's text sits.
    static float naturalWidth (const juce::String& label, Kind);
    static constexpr float height = 40.0f;
    static constexpr float roundR = 13.0f, roundTextGap = 9.0f;
    static constexpr float labelSize = 11.0f, roundSpacing = 1.6f, optionSpacing = 1.3f;

private:
    juce::String label;
    Kind kind;
    bool on = false;
    juce::ParameterAttachment attachment;
};
