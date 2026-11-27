#include "PluginEditor.h"
#include <cstdint>

using namespace audrey;
using namespace SeyStyle;
using Kind = SeySwitch::Kind;

namespace
{
    constexpr float kPi = juce::MathConstants<float>::pi;

    // Rows (panel units)
    constexpr float kRowA = 52.5f, kRowB = 214.5f, kRowC = 432.5f;
    constexpr float kKnobA = kRowA + 58.0f, kKnobC = kRowC + 58.0f;
    constexpr float kBigY = kRowB + 92.0f;           // Body, Feedback Gain, Echo Time
    constexpr float kBigR = 42.0f, kR = 31.0f;       // arc radius of the big and the standard knobs
    constexpr float kBodyX = 105.0f, kGainX = 262.0f, kTimeX = 711.0f;
    constexpr float kLink1 = kRowA + 30.0f, kLink2 = kRowB + 30.0f;   // heights of the side-by-side links

    const juce::Font& capsFont() { static const juce::Font f = font (capsSize, false, capsSpacing); return f; }

    // A path with softly rounded corners through the given points.
    juce::Path run (std::initializer_list<juce::Point<float>> pts)
    {
        juce::Path p;
        std::vector<juce::Point<float>> v (pts);
        p.startNewSubPath (v[0]);
        for (size_t i = 1; i < v.size(); ++i) p.lineTo (v[i]);
        return p.createPathWithRoundedCorners (4.0f);
    }

    void stroke (juce::Graphics& g, const juce::Path& p, float w = 0.9f)
    {
        g.setColour (gold());
        g.strokePath (p, juce::PathStrokeType (w));
    }

    void node (juce::Graphics& g, float x, float y)
    {
        g.setColour (panel());
        g.fillEllipse (x - 2.6f, y - 2.6f, 5.2f, 5.2f);
        g.setColour (gold());
        g.drawEllipse (x - 2.6f, y - 2.6f, 5.2f, 5.2f, 0.9f);
    }

    // The ring patterns: arcs of random length at growing radii (fixed seed, so the panel looks the same every time).
    struct Lcg
    {
        uint32_t s = 20241031u;
        float next() { s = (uint32_t) (((uint64_t) s * 1103515245u + 12345u) & 0x7fffffffu); return (float) s / 2147483648.0f; }
    };
    void rings (juce::Graphics& g, Lcg& rnd, float cx, float cy, float r0, float r1, float step, float centre, float halfSpan,
                juce::Rectangle<float> clip)
    {
        juce::Path p;
        for (float r = r0; r <= r1; r += step * (0.7f + 0.6f * rnd.next()))
        {
            const float span = halfSpan * (0.65f + 0.35f * rnd.next());
            const float a0 = centre - span + (rnd.next() - 0.5f) * 0.5f;
            const float a1 = centre + span + (rnd.next() - 0.5f) * 0.5f;
            p.addCentredArc (cx, cy, r, r, 0.0f, a0, a1, true);
        }
        juce::Graphics::ScopedSaveState s (g);
        juce::Path c;
        c.addRoundedRectangle (clip, 8.0f);
        g.reduceClipRegion (c);
        g.setColour (gold().withAlpha (ringAlpha));
        g.strokePath (p, juce::PathStrokeType (0.8f));
    }

    juce::Rectangle<float> inner (const SeyPanel::FrameSpec& f) { return { f.x + 2.0f, f.y + 2.0f, f.w - 4.0f, f.h - 4.0f }; }

    // the widest value a knob can show, in panel units (measured once)
    float widestValue (int id)
    {
        static float cache[kNumParams] = {};
        if (cache[id] <= 0.0f)
            for (int i = 0; i <= 1000; ++i)
                cache[id] = juce::jmax (cache[id], widthOf (formatValue (id, toReal (id, (float) i / 1000.0f)), font (valueSize)));
        return cache[id];
    }
}

// ================================================================================================ layout

const std::vector<SeyPanel::FrameSpec>& SeyPanel::frames()
{
    static const std::vector<FrameSpec> f = {
        { 14.5f,  kRowA, 271.0f, 140.0f, "STRING  \xc2\xb7  MIDI NOTE" },   // 0
        { 295.5f, kRowA, 271.0f, 140.0f, "FILTERS" },                       // 1
        { 14.5f,  kRowB, 342.0f, 196.0f, "LOOP" },                          // 2
        { 366.5f, kRowB, 200.0f, 196.0f, "REVERB" },                        // 3
        { 14.5f,  kRowC, 342.0f, 140.0f, "LFO" },                           // 4
        { 366.5f, kRowC, 200.0f, 140.0f, "ENVELOPE" },                      // 5
        { 576.5f, kRowA, 269.0f, 358.0f, "ECHO" },                          // 6
        { 576.5f, kRowC, 269.0f, 140.0f, "OUTPUT" },                        // 7
    };
    return f;
}

const std::vector<SeyPanel::KnobSpec>& SeyPanel::knobSpecs()
{
    static const std::vector<KnobSpec> k = {
        { kPitchOffset,     89.5f,  kKnobA, kR,    "FREQUENCY OFFSET", 0 },
        { kInputVolume,     213.5f, kKnobA, kR,    "INPUT",            0 },
        { kLpfCutoff,       375.5f, kKnobA, kR,    "LOWPASS",          1 },
        { kHpfCutoff,       491.5f, kKnobA, kR,    "HIGHPASS",         1 },
        { kBody,            kBodyX, kBigY,  kBigR, "BODY",             2 },
        { kFeedbackGain,    kGainX, kBigY,  kBigR, "FEEDBACK GAIN",    2 },
        { kReverbMix,       416.5f, kRowB + 88.0f, kR, "MIX",          3 },
        { kReverbDecay,     516.5f, kRowB + 88.0f, kR, "DECAY",        3 },
        { kLfoFrequency,    84.5f,  kKnobC, kR,    "RATE",             4 },
        { kLfoDistribution, 206.5f, kKnobC, kR,    "DISTRIBUTION",     4 },
        { kEnvelopeShape,   422.5f, kKnobC, kR,    "SHAPE",            5 },
        { kEchoSend,        640.0f, kKnobA, kR,    "SEND",             6 },
        { kEchoFeedback,    782.0f, kKnobA, kR,    "FEEDBACK",         6 },
        { kEchoTime,        kTimeX, kBigY,  kBigR, "TIME",             6 },
        { kOutputVolume,    711.0f, kKnobC, kR,    "VOLUME",           7 },
    };
    return k;
}

const std::vector<SeyPanel::SwitchSpec>& SeyPanel::switchSpecs()
{
    static const std::vector<SwitchSpec> s = {
        { kBodyTune, Kind::Option, 154.0f, kRowB + 32.0f, "BODY TUNE", 2 },
        { kLfoOn,    Kind::Round,  268.0f, kKnobC,        "LFO",       4 },
        { kDroneOn,  Kind::Round,  468.0f, kKnobC,        "DRONE",     5 },
    };
    return s;
}

std::vector<SeyPanel::TextBox> SeyPanel::textBoxes()
{
    std::vector<TextBox> t;
    auto add = [&] (const juce::String& what, float x, float baseline, float w, int frame, juce::Justification j)
    {
        const float left = j == juce::Justification::centred ? x - w * 0.5f : (j == juce::Justification::centredRight ? x - w : x);
        t.push_back ({ what, { left, baseline - 9.0f, w, 12.0f }, frame });
    };
    // header and footer
    add ("PARTICLEDOTS", 22.0f, 29.0f, widthOf ("PARTICLEDOTS", font (11.0f, false, 2.5f)), -1, juce::Justification::centredLeft);
    t.push_back ({ "title", { titleLeft, titleBaseline - 19.0f, titleRight - titleLeft, 24.0f }, -1 });
    const juce::String cc ("CC 7 12 70 72 74 75 76 77 81 91 123");
    add (cc, 838.0f, 29.0f, widthOf (cc, font (10.0f, false, 0.6f)), -1, juce::Justification::centredRight);
    const juce::String credit ("Based on the open-source Audrey firmware (Infrasonic Audio / Synthux Academy, MIT). Not a Synthux Academy product.");
    add ("credit", 22.0f, 591.0f, widthOf (credit, font (10.0f)), -1, juce::Justification::centredLeft);
    // frame titles (set into the top line)
    for (const auto& f : frames())
        add (juce::String::fromUTF8 (f.title), f.x + 18.0f, f.y + 4.0f, widthOf (juce::String::fromUTF8 (f.title), capsFont()), -1,
             juce::Justification::centredLeft);
    // knob names and values
    for (const auto& k : knobSpecs())
    {
        add (k.name, k.cx, k.cy + SeyKnob::nameBaseline (k.r), widthOf (k.name, capsFont()), k.frame, juce::Justification::centred);
        add (juce::String ("value of ") + k.name, k.cx, k.cy + SeyKnob::valueBaseline (k.r), SeyKnob::valueRoom, k.frame, juce::Justification::centred);
    }
    // switch labels
    for (const auto& s : switchSpecs())
    {
        const float lx = s.kind == Kind::Round ? s.x + 20.0f + SeySwitch::roundR + SeySwitch::roundTextGap : s.x + 17.0f;
        const auto f = font (SeySwitch::labelSize, false, s.kind == Kind::Round ? SeySwitch::roundSpacing : SeySwitch::optionSpacing);
        add (s.label, lx, s.cy + 4.0f, widthOf (s.label, f), s.frame, juce::Justification::centredLeft);
    }
    return t;
}

// ================================================================================================ panel

SeyPanel::SeyPanel (AudreyProcessor& p)
{
    setLookAndFeel (&lnf);
    setSize (panelW, panelH);

    // The fixed artwork, drawn once into a stored picture
    backdrop.setBounds (0, 0, panelW, panelH);
    backdrop.setInterceptsMouseClicks (false, false);
    backdrop.setBufferedToImage (true);
    addAndMakeVisible (backdrop);

    for (const auto& k : knobSpecs())
    {
        knobs.push_back (std::make_unique<SeyKnob> (p.apvts, k.id, k.r));
        auto& kn = *knobs.back();
        kn.setComponentID (paramInfo (k.id).id);
        addAndMakeVisible (kn);   // first, so the knob is laid out with this panel's look (getSliderLayout)
        const float w = SeyKnob::boundsWidth (k.r);
        kn.setBounds (juce::Rectangle<float> (k.cx - w * 0.5f, k.cy - k.r, w, SeyKnob::boundsHeight (k.r)).toNearestInt());
    }
    for (const auto& s : switchSpecs())
    {
        auto* prm = dynamic_cast<juce::RangedAudioParameter*> (p.apvts.getParameter (paramInfo (s.id).id));
        jassert (prm != nullptr);
        switches.push_back (std::make_unique<SeySwitch> (*prm, s.label, s.kind));
        auto& sw = *switches.back();
        sw.setBounds (juce::Rectangle<float> (s.x, s.cy - SeySwitch::height * 0.5f, SeySwitch::naturalWidth (s.label, s.kind),
                                              SeySwitch::height).toNearestInt());
        sw.setComponentID (paramInfo (s.id).id);
        addAndMakeVisible (sw);
    }
}

SeyPanel::~SeyPanel()
{
    setLookAndFeel (nullptr);
}

void SeyPanel::paintBackdrop (juce::Graphics& g)
{
    g.setColour (panel());
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 12.0f);
    const auto& F = frames();

    // ---- header
    textIn (g, titleText, titleFont(), (titleLeft + titleRight) * 0.5f, titleBaseline, goldText(), juce::Justification::centred);
    g.setColour (gold());
    g.fillRect (ornamentLeftStart, 24.6f, ornamentLeftEnd - ornamentLeftStart, 0.8f);
    g.fillRect (ornamentRightStart, 24.6f, ornamentRightEnd - ornamentRightStart, 0.8f);
    g.fillEllipse (ornamentLeftStart - 1.8f, 23.2f, 3.6f, 3.6f);
    g.fillEllipse (ornamentRightEnd - 1.8f, 23.2f, 3.6f, 3.6f);
    textIn (g, "PARTICLEDOTS", font (11.0f, false, 2.5f), 22.0f, 29.0f, muted(), juce::Justification::centredLeft);
    textIn (g, "CC 7 12 70 72 74 75 76 77 81 91 123", font (10.0f, false, 0.6f), 838.0f, 29.0f, muted(), juce::Justification::centredRight);

    // ---- the ring patterns (kept from the earlier panel), each inside its section
    {
        Lcg rnd;
        rings (g, rnd, kGainX, kBigY, 47.0f, 100.0f, 3.2f, kPi, kPi * 0.999f, inner (F[2]));   // Feedback Gain: almost full circles
        rings (g, rnd, kBodyX, kBigY, 47.0f, 92.0f, 3.9f, kPi, kPi * 0.62f, inner (F[2]));     // Body: lower arcs
        rings (g, rnd, kTimeX, kBigY, 47.0f, 93.0f, 4.3f, kPi * 0.85f, kPi * 0.5f, inner (F[6])); // Echo Time: lower right arcs
    }
    // dark backing behind the texts that sit on the rings
    g.setColour (panel());
    for (const auto& k : knobSpecs())
    {
        if (k.r < kBigR) continue;
        const float w = juce::jmax (widthOf (k.name, capsFont()), widestValue (k.id)) + 18.0f;
        g.fillRoundedRectangle (k.cx - w * 0.5f, k.cy + k.r + 10.0f, w, 31.0f, 6.0f);
    }
    for (const auto& s : switchSpecs())
        if (s.kind == Kind::Option)
            g.fillRoundedRectangle (s.x - 4.0f, s.cy - 12.0f, SeySwitch::naturalWidth (s.label, s.kind) + 6.0f, 24.0f, 6.0f);

    // ---- section frames, each with its title set into the top line
    for (const auto& f : F)
    {
        g.setColour (gold());
        g.drawRoundedRectangle (f.x, f.y, f.w, f.h, 10.0f, 0.9f);
        const juce::String t = juce::String::fromUTF8 (f.title);
        const float tw = widthOf (t, capsFont());
        const float tx = f.x + 18.0f;
        g.setColour (panel());
        g.fillRect (tx - 6.0f, f.y - 5.0f, tw + 12.0f, 10.0f);
        textIn (g, t, capsFont(), tx, f.y + 4.0f, goldText(), juce::Justification::centredLeft);
    }

    // ---- flow lines. The feedback loop: String -> Filters -> Reverb -> Loop (Feedback Gain, Body) -> back to String.
    // Out of the loop: Reverb -> Echo -> Output. The LFO moves Body; the envelope opens and closes Feedback Gain.
    const float aBottom = kRowA + 140.0f, bBottom = kRowB + 196.0f;
    stroke (g, run ({ { 285.5f, kLink1 }, { 295.5f, kLink1 } }));          // String -> Filters
    stroke (g, run ({ { 540.0f, aBottom }, { 540.0f, kRowB } }));          // Filters -> Reverb
    stroke (g, run ({ { 356.5f, kLink2 }, { 366.5f, kLink2 } }));          // Reverb -> Loop
    stroke (g, run ({ { 170.0f, aBottom }, { 170.0f, kRowB } }));          // Loop -> String
    stroke (g, run ({ { 566.5f, kLink2 }, { 576.5f, kLink2 } }));          // Reverb -> Echo
    stroke (g, run ({ { 820.0f, bBottom }, { 820.0f, kRowC } }));          // Echo -> Output
    stroke (g, run ({ { 14.5f, kKnobC }, { 7.0f, kKnobC }, { 7.0f, kBigY }, { 14.5f, kBigY } }));        // LFO -> Body
    stroke (g, run ({ { 14.5f, kBigY }, { kBodyX - kBigR - 1.0f, kBigY } }));
    stroke (g, run ({ { 366.5f, kKnobC }, { 361.5f, kKnobC }, { 361.5f, kBigY }, { 356.5f, kBigY } }));  // Envelope -> Feedback Gain
    stroke (g, run ({ { 356.5f, kBigY }, { kGainX + kBigR + 1.0f, kBigY } }));
    for (auto pt : { juce::Point<float> { 285.5f, kLink1 }, { 295.5f, kLink1 }, { 540.0f, aBottom }, { 540.0f, kRowB },
                     { 356.5f, kLink2 }, { 366.5f, kLink2 }, { 170.0f, aBottom }, { 170.0f, kRowB },
                     { 566.5f, kLink2 }, { 576.5f, kLink2 }, { 820.0f, bBottom }, { 820.0f, kRowC },
                     { 14.5f, kKnobC }, { 14.5f, kBigY }, { 366.5f, kKnobC }, { 356.5f, kBigY } })
        node (g, pt.x, pt.y);

    // ---- the knobs' range arcs (7:30 round to 4:30) with a dot at each end, and their names
    for (const auto& k : knobSpecs())
    {
        juce::Path arc;
        arc.addCentredArc (k.cx, k.cy, k.r, k.r, 0.0f, juce::degreesToRadians (-135.0f), juce::degreesToRadians (135.0f), true);
        g.setColour (gold());
        g.strokePath (arc, juce::PathStrokeType (0.9f));
        const float d = k.r * 0.70710678f;
        g.fillEllipse (k.cx - d - 1.8f, k.cy + d - 1.8f, 3.6f, 3.6f);
        g.fillEllipse (k.cx + d - 1.8f, k.cy + d - 1.8f, 3.6f, 3.6f);
        textIn (g, k.name, capsFont(), k.cx, k.cy + SeyKnob::nameBaseline (k.r), text(), juce::Justification::centred);
    }

    // ---- footer
    textIn (g, "Based on the open-source Audrey firmware (Infrasonic Audio / Synthux Academy, MIT). Not a Synthux Academy product.",
            font (10.0f), 22.0f, 591.0f, muted(), juce::Justification::centredLeft);
}

// ================================================================================================ editor

int AudreyEditor::heightFor (int width)
{
    return (int) std::lround ((double) width * (double) panelH / (double) panelW);
}

AudreyEditor::AudreyEditor (AudreyProcessor& p) : juce::AudioProcessorEditor (p), proc (p), panel (p)
{
    setLookAndFeel (&lnf);   // the resize corner
    addAndMakeVisible (panel);
    panel.setBounds (0, 0, panelW, panelH);

    // resizable, keeping the panel's proportions; the last size is kept in the saved state
    constrainer.setFixedAspectRatio ((double) panelW / (double) panelH);
    constrainer.setSizeLimits (kMinWidth, heightFor (kMinWidth), kMaxWidth, heightFor (kMaxWidth));
    setConstrainer (&constrainer);
    setResizable (true, true);

    int w = kDefaultWidth;
    // A saved project brings the width back as text (the state is stored as XML), a live session as a number.
    const juce::var saved = p.apvts.state.getProperty ("editorWidth");
    const int savedWidth = saved.isString() ? saved.toString().getIntValue() : (saved.isVoid() ? 0 : (int) saved);
    if (savedWidth > 0) w = juce::jlimit (kMinWidth, kMaxWidth, savedWidth);
    setSize (w, heightFor (w));
}

AudreyEditor::~AudreyEditor()
{
    setLookAndFeel (nullptr);
}

void AudreyEditor::paint (juce::Graphics& g)
{
    g.fillAll (SeyStyle::panel());   // behind the panel's rounded corners
}

void AudreyEditor::resized()
{
    if (getWidth() > 0) proc.apvts.state.setProperty ("editorWidth", getWidth(), nullptr);
    panel.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) panelW));
}
