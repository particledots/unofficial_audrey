// The Seymour panel (0.2.0): the "gold sections" look of the Anamnesis plugin 0.3.1 (black panel, gold hairline frames
// grouping the controls by what they do, gold flow lines showing how the sound moves, cream knob caps in gold range
// arcs, blue lamps as the only colour), with the ring patterns around Feedback Gain, Body and Echo Time kept from the
// earlier panel. Laid out at 860 x 602 units like the approved mock-up (26 Nov 2026) and scaled to the window.
//
// Drawing: the fixed artwork (frames, titles, names, arcs, rings, flow lines) is a child component drawn once into a
// stored picture (again only when the window opens or is resized). Nothing on the panel moves by itself, so there is
// no timer: when a value changes, only that knob or switch is redrawn over the stored picture.

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <memory>
#include <vector>
#include "PluginProcessor.h"
#include "PanelControls.h"

class SeyPanel : public juce::Component
{
public:
    explicit SeyPanel (AudreyProcessor&);
    ~SeyPanel() override;

    // ---- the layout (panel units), also read by the panel check
    struct FrameSpec { float x, y, w, h; const char* title; };
    struct KnobSpec { int id; float cx, cy, r; const char* name; int frame; };
    struct SwitchSpec { int id; SeySwitch::Kind kind; float x, cy; const char* label; int frame; };
    static const std::vector<FrameSpec>& frames();
    static const std::vector<KnobSpec>& knobSpecs();
    static const std::vector<SwitchSpec>& switchSpecs();

    // Every text the panel shows, with where it sits (panel units) and which frame it belongs to (-1 = none).
    // Values are given the full room of their line (SeyKnob::valueRoom).
    struct TextBox { juce::String what; juce::Rectangle<float> box; int frame; };
    static std::vector<TextBox> textBoxes();

    juce::Component& getBackdrop() { return backdrop; }
    const std::vector<std::unique_ptr<SeyKnob>>& getKnobs() const { return knobs; }
    const std::vector<std::unique_ptr<SeySwitch>>& getSwitches() const { return switches; }

private:
    struct Backdrop : public juce::Component
    {
        explicit Backdrop (SeyPanel& p) : owner (p) {}
        void paint (juce::Graphics& g) override { owner.paintBackdrop (g); }
        SeyPanel& owner;
    };
    void paintBackdrop (juce::Graphics&);

    SeyLookAndFeel lnf;
    Backdrop backdrop { *this };
    std::vector<std::unique_ptr<SeyKnob>> knobs;
    std::vector<std::unique_ptr<SeySwitch>> switches;
};

class AudreyEditor : public juce::AudioProcessorEditor
{
public:
    explicit AudreyEditor (AudreyProcessor&);
    ~AudreyEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    SeyPanel& getPanel() { return panel; }

    // Window sizes (pixels). The shape is fixed (the panel's 860 x 602); the last width is kept in the saved state.
    static constexpr int kDefaultWidth = 1020, kMinWidth = 720, kMaxWidth = 2040;
    static int heightFor (int width);

private:
    AudreyProcessor& proc;
    SeyLookAndFeel lnf;
    SeyPanel panel;
    juce::ComponentBoundsConstrainer constrainer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AudreyEditor)
};
