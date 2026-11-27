// Panel check (needs JUCE): opens the Seymour panel without a host and checks it, so the panel is checked before it is
// tested in Logic. Built and run by CI on macOS (the same drawing as in Logic). Exit code 0 = pass.
//   1. Every control is on the panel, bound to its own parameter (18 of 18), and follows the parameter.
//   2. The title "SEYMOUR" fits its area: measured with the panel's font, and in the drawn pixels at five window widths
//      (smallest, 860, default, 1530, largest).
//   3. Every text fits: inside the panel, inside its own section, no two texts overlap, and every knob's widest
//      possible value fits its value line.
//   4. Window size: default width, a saved width comes back, sizes outside the limits are brought inside them.
//   5. Drawing cost: the fixed artwork is a stored picture, and redrawing what changes (one knob, or every control at
//      once) is much lighter than drawing the whole panel.
// "--pictures <folder>" also writes pictures of the panel.
#include <juce_audio_processors/juce_audio_processors.h>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <set>
#include "PluginEditor.h"

static int checks = 0, failures = 0;
#define CHECK(cond, ...) do { ++checks; if (!(cond)) { std::printf ("FAIL: " __VA_ARGS__); std::printf ("\n"); ++failures; } } while (0)

using namespace audrey;
using namespace SeyStyle;

static void setNormalised (AudreyProcessor& p, int id, float n) { p.apvts.getParameter (paramInfo (id).id)->setValueNotifyingHost (n); }

static std::unique_ptr<AudreyEditor> openAt (AudreyProcessor& p, int width)
{
    p.apvts.state.setProperty ("editorWidth", width, nullptr);
    return std::unique_ptr<AudreyEditor> (dynamic_cast<AudreyEditor*> (p.createEditor()));
}

static juce::Image draw (AudreyEditor& ed) { return ed.createComponentSnapshot (ed.getLocalBounds(), true, 1.0f); }

// ------------------------------------------------------------------------------------------------ 1. controls

static void testControls()
{
    AudreyProcessor p;
    auto ed = openAt (p, AudreyEditor::kDefaultWidth);
    CHECK (ed != nullptr, "the panel opens");
    if (ed == nullptr) return;
    auto& panel = ed->getPanel();
    std::set<juce::String> ids;
    for (auto& k : panel.getKnobs()) ids.insert (k->getComponentID());
    for (auto& s : panel.getSwitches()) ids.insert (s->getComponentID());
    CHECK (panel.getKnobs().size() == 15 && panel.getSwitches().size() == 3, "15 knobs and 3 switches (%d, %d)",
           (int) panel.getKnobs().size(), (int) panel.getSwitches().size());
    int missing = 0;
    for (int i = 0; i < kNumParams; ++i)
        if (ids.count (paramInfo (i).id) == 0) { ++missing; std::printf ("  not on the panel: %s\n", paramInfo (i).id); }
    CHECK (missing == 0 && (int) ids.size() == kNumParams, "every parameter is on the panel once (%d of %d)", (int) ids.size() - missing, kNumParams);
    std::printf ("controls: %d of %d parameters on the panel\n", (int) ids.size() - missing, kNumParams);

    // the knobs and switches follow the parameters (as when Logic automation or a CC moves them)
    setNormalised (p, kLpfCutoff, 0.0f);
    setNormalised (p, kLfoOn, 1.0f);
    setNormalised (p, kBodyTune, 0.0f);
    juce::MessageManager::getInstance()->runDispatchLoopUntil (100);
    for (auto& k : panel.getKnobs())
        if (k->paramId() == kLpfCutoff)
            CHECK (std::abs (k->getValue() - 100.0) < 0.05 && k->getTextFromValue (k->getValue()) == "100 Hz",
                   "Lowpass knob follows its parameter (%g, %s)", k->getValue(), k->getTextFromValue (k->getValue()).toRawUTF8());
    for (auto& s : panel.getSwitches())
    {
        if (s->getComponentID() == "lfo_on")    CHECK (s->isOn(), "LFO switch follows its parameter");
        if (s->getComponentID() == "body_tune") CHECK (! s->isOn(), "Body Tune switch follows its parameter");
        if (s->getComponentID() == "drone_on")  CHECK (! s->isOn(), "Drone switch shows off");
    }
    // a typed value reaches the parameter
    for (auto& k : panel.getKnobs())
        if (k->paramId() == kEchoTime)
        {
            k->setValue (k->getValueFromText ("250 ms"), juce::sendNotificationSync);
            const float v = p.apvts.getRawParameterValue ("echo_time")->load();
            CHECK (std::abs (v - 0.25f) < 1e-3f, "typing 250 ms into Echo Time sets %g s", v);
        }
}

// ------------------------------------------------------------------------------------------------ 2. title

static void testTitle()
{
    const float w = titleWidth();
    CHECK (w > 60.0f && w <= titleRight - titleLeft, "title width %.1f fits the title area (%.0f)", w, titleRight - titleLeft);
    std::printf ("title \"%s\": %.1f of %.0f panel units\n", titleText, w, titleRight - titleLeft);

    for (int width : { AudreyEditor::kMinWidth, 860, AudreyEditor::kDefaultWidth, 1530, AudreyEditor::kMaxWidth })
    {
        AudreyProcessor p;
        auto ed = openAt (p, width);
        CHECK (ed != nullptr && ed->getWidth() == width && ed->getHeight() == AudreyEditor::heightFor (width),
               "width %d: window %d x %d", width, ed ? ed->getWidth() : 0, ed ? ed->getHeight() : 0);
        if (ed == nullptr) continue;
        const float s = (float) width / (float) panelW;
        const auto img = draw (*ed);
        CHECK (img.isValid() && img.getWidth() == width, "width %d: the panel draws", width);
        // in the drawn pixels: the title's gold stays inside its area, and nothing bright sits in the gaps between
        // the title area and the two ornament lines
        int spill = 0, inside = 0;
        for (int y = (int) (8 * s); y < (int) (42 * s); ++y)
        {
            for (int x = (int) std::ceil (titleLeft * s); x < (int) (titleRight * s); ++x)
                if (img.getPixelAt (x, y).getBrightness() > 0.6f) ++inside;
            for (int x = (int) std::ceil ((ornamentLeftEnd + 1.5f) * s); x < (int) ((titleLeft - 0.5f) * s); ++x)
                if (img.getPixelAt (x, y).getBrightness() > 0.6f) ++spill;
            for (int x = (int) std::ceil ((titleRight + 0.5f) * s); x < (int) ((ornamentRightStart - 1.5f) * s); ++x)
                if (img.getPixelAt (x, y).getBrightness() > 0.6f) ++spill;
        }
        CHECK (inside > 60 && spill == 0, "width %d: title drawn inside its area (%d lit pixels inside, %d outside)", width, inside, spill);
        std::printf ("title at width %d: %d lit pixels inside its area, %d outside\n", width, inside, spill);
    }
}

// ------------------------------------------------------------------------------------------------ 3. texts

static void testTexts()
{
    const auto boxes = SeyPanel::textBoxes();
    const auto& frames = SeyPanel::frames();
    const juce::Rectangle<float> whole (0.0f, 0.0f, (float) panelW, (float) panelH);
    int outside = 0, outOfFrame = 0, overlaps = 0;
    for (const auto& b : boxes)
    {
        if (! whole.reduced (4.0f).contains (b.box)) { ++outside; std::printf ("  outside the panel: %s\n", b.what.toRawUTF8()); }
        if (b.frame >= 0)
        {
            const auto& f = frames[(size_t) b.frame];
            if (! juce::Rectangle<float> (f.x, f.y, f.w, f.h).reduced (3.0f).contains (b.box))
            { ++outOfFrame; std::printf ("  outside its section (%s): %s\n", f.title, b.what.toRawUTF8()); }
        }
    }
    for (size_t i = 0; i < boxes.size(); ++i)
        for (size_t j = i + 1; j < boxes.size(); ++j)
            if (boxes[i].box.intersects (boxes[j].box))
            { ++overlaps; std::printf ("  overlap: %s / %s\n", boxes[i].what.toRawUTF8(), boxes[j].what.toRawUTF8()); }
    CHECK (outside == 0 && outOfFrame == 0 && overlaps == 0, "texts fit: %d outside the panel, %d outside their section, %d overlaps (%d texts)",
           outside, outOfFrame, overlaps, (int) boxes.size());
    std::printf ("texts: %d checked, %d outside the panel, %d outside their section, %d overlaps\n", (int) boxes.size(), outside, outOfFrame, overlaps);

    // every knob's widest value fits its value line
    float widest = 0.0f; juce::String widestText;
    int tooWide = 0;
    for (const auto& k : SeyPanel::knobSpecs())
        for (int i = 0; i <= 2000; ++i)
        {
            const juce::String t (formatValue (k.id, toReal (k.id, (float) i / 2000.0f)));
            const float w = widthOf (t, font (valueSize));
            if (w > widest) { widest = w; widestText = t; }
            if (w > SeyKnob::valueRoom - 6.0f) ++tooWide;
        }
    CHECK (tooWide == 0, "every value fits its line (widest %.1f of %.0f units: %s)", widest, SeyKnob::valueRoom, widestText.toRawUTF8());
    std::printf ("values: widest %.1f of %.0f units (\"%s\")\n", widest, SeyKnob::valueRoom, widestText.toRawUTF8());
}

// ------------------------------------------------------------------------------------------------ 4. window size

static void testWindowSize()
{
    {
        AudreyProcessor p;
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        CHECK (ed->getWidth() == AudreyEditor::kDefaultWidth && ed->getHeight() == AudreyEditor::heightFor (AudreyEditor::kDefaultWidth),
               "a new plugin opens at %d x %d", ed->getWidth(), ed->getHeight());
        ed->setSize (1500, AudreyEditor::heightFor (1500));
        juce::MemoryBlock state;
        p.getStateInformation (state);
        AudreyProcessor q;
        q.setStateInformation (state.getData(), (int) state.getSize());
        std::unique_ptr<juce::AudioProcessorEditor> ed2 (q.createEditor());
        CHECK (ed2->getWidth() == 1500, "a saved width of 1500 comes back (%d)", ed2->getWidth());
    }
    {
        // A project saved by 0.1.0 (Unofficial Audrey): same state layout, its window width comes back, settings too.
        const char* old = "<AudreyState editorWidth=\"1200\" audreyStateVersion=\"1\">"
                          "<PARAM id=\"fb_gain\" value=\"-9.3\"/><PARAM id=\"lfo_on\" value=\"1.0\"/></AudreyState>";
        juce::MemoryBlock state;
        juce::AudioProcessor::copyXmlToBinary (*juce::parseXML (old), state);
        AudreyProcessor p;
        p.setStateInformation (state.getData(), (int) state.getSize());
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        CHECK (ed->getWidth() == 1200, "a 0.1.0 project's window width of 1200 comes back (%d)", ed->getWidth());
        const float g = p.apvts.getRawParameterValue ("fb_gain")->load();
        CHECK (std::abs (g + 9.3f) < 1e-3f && p.apvts.getRawParameterValue ("lfo_on")->load() > 0.5f,
               "a 0.1.0 project's settings come back (Feedback Gain %g dB)", g);
        std::printf ("saved projects: 0.1.0 state opens at width %d, Feedback Gain %g dB\n", ed->getWidth(), g);
    }
    {
        AudreyProcessor p;
        auto small = openAt (p, 612);   // the smallest width before 0.2.0
        CHECK (small->getWidth() == AudreyEditor::kMinWidth, "a saved width of 612 opens at %d", small->getWidth());
        small.reset();
        auto big = openAt (p, 5000);
        CHECK (big->getWidth() == AudreyEditor::kMaxWidth, "a saved width of 5000 opens at %d", big->getWidth());
    }
}

// ------------------------------------------------------------------------------------------------ 5. drawing cost

static void testDrawingCost()
{
    for (int width : { AudreyEditor::kDefaultWidth, AudreyEditor::kMaxWidth })
    {
        AudreyProcessor p;
        auto ed = openAt (p, width);
        auto& panel = ed->getPanel();
        draw (*ed);   // opens the stored picture
        CHECK (panel.getBackdrop().getCachedComponentImage() != nullptr, "the fixed artwork is stored as a picture");
        const float s = (float) width / (float) panelW;
        juce::Image img (juce::Image::ARGB, ed->getWidth(), ed->getHeight(), true);
        juce::RectangleList<int> one, all;
        one.add (panel.getKnobs()[5]->getBounds().toFloat().transformedBy (juce::AffineTransform::scale (s)).getSmallestIntegerContainer());   // Feedback Gain
        for (auto& k : panel.getKnobs()) all.add (k->getBounds().toFloat().transformedBy (juce::AffineTransform::scale (s)).getSmallestIntegerContainer());
        for (auto& sw : panel.getSwitches()) all.add (sw->getBounds().toFloat().transformedBy (juce::AffineTransform::scale (s)).getSmallestIntegerContainer());
        auto timeIt = [&] (const juce::RectangleList<int>* clip, int n)
        {
            const auto t0 = std::chrono::steady_clock::now();
            for (int i = 0; i < n; ++i)
            {
                juce::Graphics g (img);
                if (clip != nullptr) g.reduceClipRegion (*clip);
                ed->paintEntireComponent (g, true);
            }
            return std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count() / n;
        };
        auto& backdrop = panel.getBackdrop();
        backdrop.setBufferedToImage (false);
        timeIt (nullptr, 3);
        const double whole = timeIt (nullptr, 20);
        backdrop.setBufferedToImage (true);
        timeIt (&all, 3);
        const double oneKnob = timeIt (&one, 60);
        const double everything = timeIt (&all, 30);
        std::printf ("drawing at width %d: whole panel %.2f ms, one knob changed %.2f ms, every control changed %.2f ms\n",
                     width, whole, oneKnob, everything);
        CHECK (oneKnob < 0.25 * whole, "width %d: redrawing one knob (%.2f ms) is much lighter than the whole panel (%.2f ms)", width, oneKnob, whole);
        CHECK (everything < 0.6 * whole, "width %d: redrawing every control (%.2f ms) is lighter than the whole panel (%.2f ms)", width, everything, whole);
    }
}

// ------------------------------------------------------------------------------------------------ pictures

static void writePictures (const juce::File& dir)
{
    dir.createDirectory();
    auto shoot = [&] (AudreyProcessor& p, int width, const char* name)
    {
        auto ed = openAt (p, width);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (50);
        const auto image = draw (*ed);
        juce::File f = dir.getChildFile (name);
        f.deleteFile();
        juce::FileOutputStream out (f);
        juce::PNGImageFormat().writeImageToStream (image, out);
    };
    {
        AudreyProcessor p;
        shoot (p, AudreyEditor::kDefaultWidth, "panel-defaults-1020.png");
        shoot (p, AudreyEditor::kMinWidth, "panel-smallest-720.png");
        shoot (p, AudreyEditor::kMaxWidth, "panel-largest-2040.png");
    }
    {
        // the widest texts, switches the other way round
        AudreyProcessor p;
        setNormalised (p, kPitchOffset, 0.0f);    // -36.0 st
        setNormalised (p, kFeedbackGain, 0.0f);   // -60.0 dB
        setNormalised (p, kBody, 1.0f);           // 100.0 ms
        setNormalised (p, kLpfCutoff, 1.0f);      // 18.00 kHz
        setNormalised (p, kHpfCutoff, 1.0f);      // 4.00 kHz
        setNormalised (p, kLfoFrequency, 0.0f);   // 0.010 Hz
        setNormalised (p, kEchoTime, 1.0f);
        setNormalised (p, kEchoFeedback, 1.0f);
        setNormalised (p, kInputVolume, 1.0f);
        setNormalised (p, kLfoOn, 1.0f);
        setNormalised (p, kDroneOn, 1.0f);
        setNormalised (p, kBodyTune, 0.0f);
        shoot (p, AudreyEditor::kDefaultWidth, "panel-widest-values-switches-flipped-1020.png");
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    if (argc >= 3 && juce::String (argv[1]) == "--pictures")
    {
        writePictures (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
        std::printf ("pictures written to %s\n", argv[2]);
        return 0;
    }
    testControls();
    testTitle();
    testTexts();
    testWindowSize();
    testDrawingCost();
    std::printf ("panel checks: %d of %d passed\n", checks - failures, checks);
    return failures == 0 ? 0 : 1;
}
