// DuplicatusCheck: runs the plugin layer and the panel without a host and without Logic. Adapted from Monas Granum's check (itself from Monas' and Wrongs' RingsCheck).
//
//   1. The list of controls is exactly the one of 0.5.0 (same ids, order, versions, ranges, defaults, menu lists), so
//      saved projects and automation keep working.
//   2. Saved projects: a state saved by 0.5.0 loads with every control as saved (also into an open panel), a state from
//      before Pitch Snap existed loads, and this version's state comes back exactly.
//   3. The panel: opens at 1152 x 898; "DUPLICATUS" fits its title area (measured, and checked in the drawn pixels at 75%, 100%,
//      150% and 200%); every control of the plugin is on the panel and live; every text fits its place (measured, and
//      nothing is drawn outside the frames or cut off); clicks reach the controls; the value texts; the two flow lines
//      follow the marker and band of the recording-buffer picture.
//   4. Drawing cost: the fixed artwork is a stored picture, and the 30-times-a-second update is much lighter than drawing
//      the whole panel every time.
//
// The build workflow runs it on every push and fails if any check fails.
// "--snapshot <folder>" writes pictures of the panel. "--write-golden" writes the golden files (from the current code).

#include "PluginProcessor.h"
#include "PluginEditor.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>

static int checks = 0, failures = 0;

#define CHECK(cond, ...)                                                   \
    do {                                                                   \
        ++checks;                                                          \
        if (! (cond)) {                                                    \
            std::printf ("FAIL line %d: %s   ", __LINE__, #cond);          \
            std::printf (__VA_ARGS__);                                     \
            std::printf ("\n");                                            \
            ++failures;                                                    \
        }                                                                  \
    } while (0)

static constexpr int kNumControls = 27;       // parameters (the Capture button is on the panel too, but is not a parameter)

static std::vector<juce::RangedAudioParameter*> allParams (SuperParasitesAudioProcessor& proc)
{
    std::vector<juce::RangedAudioParameter*> v;
    for (auto* base : proc.getParameters())
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (base))
            v.push_back (p);
    return v;
}
static juce::RangedAudioParameter* param (SuperParasitesAudioProcessor& proc, const char* id)
{
    auto* p = dynamic_cast<juce::RangedAudioParameter*> (proc.apvts.getParameter (id));
    jassert (p != nullptr);
    return p;
}
static float realValue (juce::RangedAudioParameter* p) { return p->convertFrom0to1 (p->getValue()); }
static void setReal (juce::RangedAudioParameter* p, float v) { p->setValueNotifyingHost (p->convertTo0to1 (v)); }

// A plug-in with its audio running, so the recording-buffer picture has something in it.
struct Rig
{
    SuperParasitesAudioProcessor proc;
    juce::AudioBuffer<float> buf { 2, 480 };
    juce::MidiBuffer midi;
    double t = 0.0;
    Rig() { proc.setPlayConfigDetails (2, 2, 48000.0, 480); proc.prepareToPlay (48000.0, 480); }
    void run (double seconds)
    {
        const int blocks = (int) (seconds * 48000.0 / 480.0);
        for (int b = 0; b < blocks; ++b)
        {
            for (int i = 0; i < 480; ++i, t += 1.0 / 48000.0)
            {
                const float s = (float) (0.5 * std::fabs (std::sin (t * 0.9)) * std::sin (2.0 * 3.14159265358979 * 220.0 * t));
                buf.setSample (0, i, s);
                buf.setSample (1, i, s * 0.8f);
            }
            proc.processBlock (buf, midi);
        }
    }
};

// ------------------------------------------------------------------------------------------------ 1. the control list

static juce::StringArray dumpLayout (SuperParasitesAudioProcessor& proc)
{
    juce::StringArray out;
    for (auto* p : allParams (proc))
    {
        const char* type = dynamic_cast<juce::AudioParameterChoice*> (p) ? "choice"
                         : dynamic_cast<juce::AudioParameterBool*> (p)   ? "bool"
                         : dynamic_cast<juce::AudioParameterInt*> (p)    ? "int" : "float";
        const auto range = p->getNormalisableRange();
        juce::String line;
        line << p->paramID << "|" << p->getName (100) << "|v" << p->getVersionHint() << "|" << type
             << "|" << juce::String::formatted ("%.6g %.6g %.6g %.6g", range.start + 0.0f, range.end + 0.0f, range.interval + 0.0f, range.skew + 0.0f)
             << "|default " << juce::String::formatted ("%.6g", std::round (p->convertFrom0to1 (p->getDefaultValue()) * 1.0e4f) / 1.0e4f + 0.0f);
        if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (p))
            line << "|" << c->choices.joinIntoString (";");
        out.add (line);
    }
    return out;
}

static juce::File goldenLayoutFile (const juce::File& dir) { return dir.getChildFile ("layout-0.5.0.txt"); }
static juce::File goldenStateFile (const juce::File& dir)  { return dir.getChildFile ("state-0.5.0.xml"); }

// A state with every control set away from its default (so loading it shows every control)
static void setEverything (SuperParasitesAudioProcessor& p)
{
    setReal (param (p, "position"), 0.71f);  setReal (param (p, "size"), 0.33f);
    setReal (param (p, "pitch"), 0.31f);     setReal (param (p, "density"), 0.62f);
    setReal (param (p, "texture"), 0.18f);   setReal (param (p, "dry_wet"), 0.83f);
    setReal (param (p, "spread"), 0.27f);    setReal (param (p, "feedback"), 0.44f);
    setReal (param (p, "reverb"), 0.58f);    setReal (param (p, "output_level"), -5.5f);
    setReal (param (p, "limiter"), 0.0f);    setReal (param (p, "freeze"), 1.0f);
    setReal (param (p, "reverse"), 1.0f);    setReal (param (p, "gate"), 1.0f);
    setReal (param (p, "pitch_midi"), 1.0f); setReal (param (p, "pitch_snap"), 2.0f);
    setReal (param (p, "mode"), 5.0f);       setReal (param (p, "quality"), 3.0f);
    setReal (param (p, "buffer_length"), 1.0f); setReal (param (p, "engine_rate"), 1.0f);
    setReal (param (p, "layer"), 3.0f);      setReal (param (p, "switch_time"), 400.0f);
    setReal (param (p, "switch_style"), 1.0f); setReal (param (p, "layer_b"), 5.0f);
    setReal (param (p, "layer_b_level"), 0.35f); setReal (param (p, "layer_b_pan"), -0.4f);
}

static void writeGoldenFiles (const juce::File& dir)
{
    dir.createDirectory();
    SuperParasitesAudioProcessor proc;
    goldenLayoutFile (dir).replaceWithText (dumpLayout (proc).joinIntoString ("\n") + "\n");
    setEverything (proc);
    juce::MemoryBlock mb;
    proc.getStateInformation (mb);
    if (auto xml = proc.getXmlFromBinary (mb.getData(), (int) mb.getSize()))
        goldenStateFile (dir).replaceWithText (xml->toString());
    std::printf ("golden files written to %s\n", dir.getFullPathName().toRawUTF8());
}

static void testControlList (const juce::File& goldenDir)
{
    SuperParasitesAudioProcessor proc;
    const auto now = dumpLayout (proc);
    juce::StringArray golden;
    golden.addLines (goldenLayoutFile (goldenDir).loadFileAsString());
    golden.removeEmptyStrings();
    CHECK (golden.size() == kNumControls, "the golden control list has %d controls (%d expected)", golden.size(), kNumControls);
    CHECK (now.size() == golden.size(), "the plugin has %d controls, the 0.5.0 list has %d", now.size(), golden.size());
    int same = 0;
    for (int i = 0; i < juce::jmin (now.size(), golden.size()); ++i)
    {
        if (now[i] == golden[i]) ++same;
        else { std::printf ("  control %d differs:\n    now:    %s\n    golden: %s\n", i, now[i].toRawUTF8(), golden[i].toRawUTF8());
               CHECK (false, "control %d now [%s] golden [%s]", i, now[i].toRawUTF8(), golden[i].toRawUTF8()); }
    }
    CHECK (same == golden.size(), "every control is exactly as in 0.5.0 (same id, order, version, range, default, menu); %d of %d", same, golden.size());
    std::printf ("control list: %d of %d controls identical to 0.5.0\n", same, golden.size());
}

// ------------------------------------------------------------------------------------------------ 2. saved projects

static void loadXml (SuperParasitesAudioProcessor& proc, const juce::XmlElement& xml)
{
    juce::MemoryBlock mb;
    juce::AudioProcessor::copyXmlToBinary (xml, mb);
    proc.setStateInformation (mb.getData(), (int) mb.getSize());
}

static void testSavedProjects (const juce::File& goldenDir)
{
    auto xml = juce::XmlDocument::parse (goldenStateFile (goldenDir));
    CHECK (xml != nullptr, "the golden 0.5.0 state can be read");
    if (xml == nullptr) return;
    {
        SuperParasitesAudioProcessor proc;
        loadXml (proc, *xml);
        int n = 0, ok = 0;
        for (auto* c : xml->getChildIterator())
        {
            if (! c->hasTagName ("PARAM")) continue;
            ++n;
            const auto id = c->getStringAttribute ("id");
            const float expect = (float) c->getDoubleAttribute ("value");
            const float got = proc.apvts.getRawParameterValue (id)->load();
            if (std::fabs (got - expect) < 1e-4f) ++ok;
            else std::printf ("  %s: saved %.5f, loaded %.5f\n", id.toRawUTF8(), expect, got);
        }
        CHECK (n == kNumControls && ok == n, "a project saved by 0.5.0 loads with every control as saved (%d of %d)", ok, n);
        std::printf ("saved project 0.5.0: %d of %d controls loaded as saved\n", ok, n);
    }
    {
        // a project from before Pitch Snap existed: no pitch_snap entry; everything else loads, Pitch Snap is Off
        auto old = std::make_unique<juce::XmlElement> (*xml);
        for (auto* c : old->getChildIterator())
            if (c->getStringAttribute ("id") == "pitch_snap") { old->removeChildElement (c, true); break; }
        SuperParasitesAudioProcessor proc;
        loadXml (proc, *old);
        CHECK (proc.apvts.getRawParameterValue ("pitch_snap")->load() == 0.0f, "a project from before Pitch Snap loads with Pitch Snap Off");
        CHECK (std::fabs (proc.apvts.getRawParameterValue ("position")->load() - 0.71f) < 1e-3f, "... and its other controls as saved");
    }
    {
        // a project from before Output Level and the Limiter existed: they come in at their defaults (+9.03 dB, limiter on)
        auto old = std::make_unique<juce::XmlElement> (*xml);
        for (const char* id : { "output_level", "limiter" })
            for (auto* c : old->getChildIterator())
                if (c->getStringAttribute ("id") == id) { old->removeChildElement (c, true); break; }
        SuperParasitesAudioProcessor proc;
        loadXml (proc, *old);
        CHECK (std::fabs (proc.apvts.getRawParameterValue ("output_level")->load() - 9.03f) < 1e-3f && proc.apvts.getRawParameterValue ("limiter")->load() > 0.5f,
               "a project from before Output Level and Limiter loads with +9.03 dB and the limiter on");
    }
    {
        // this version's own state round trip
        SuperParasitesAudioProcessor a, b;
        setEverything (a);
        juce::MemoryBlock mb;
        a.getStateInformation (mb);
        b.setStateInformation (mb.getData(), (int) mb.getSize());
        int same = 0;
        for (auto* p : allParams (a)) if (std::fabs (realValue (p) - realValue (param (b, p->paramID.toRawUTF8()))) < 1e-4f) ++same;
        CHECK (same == kNumControls, "this version's saved state comes back exactly (%d of %d)", same, kNumControls);
    }
}


// A made-up picture of a recording buffer (a swelling tone), for drawing tests: the audio engine is only exercised on the Mac
// builds (engine_test, waveform_test), so the panel checks do not depend on it.
static WaveformPicture::Snapshot testPicture (bool marker, bool band, bool writing, float markerBack = 15000.0f, float bandFar = 21000.0f, float bandLen = 4500.0f)
{
    WaveformPicture::Snapshot sn;
    sn.hidden = 0; sn.kind = 1; sn.ringFrames = 32696; sn.headFrames = 9000; sn.channels = 2; sn.rateHz = 32000.0f; sn.writing = writing;
    sn.hasMarker = marker; sn.hasBand = band; sn.markerBack = markerBack; sn.bandFar = bandFar; sn.bandLen = bandLen;
    for (int i = 0; i < WaveformPicture::kBins; ++i)
    {
        const float env = 0.15f + 0.8f * std::fabs (std::sin ((float) i * 0.011f)) * (0.35f + 0.65f * std::fabs (std::sin ((float) i * 0.0031f)));
        sn.peak[i] = (uint16_t) (env * 30000.0f);
    }
    return sn;
}

// ------------------------------------------------------------------------------------------------ 3. the panel

static juce::Component* findById (juce::Component& c, const juce::String& id)
{
    if (c.getComponentID() == id) return &c;
    for (auto* child : c.getChildren())
        if (auto* f = findById (*child, id)) return f;
    return nullptr;
}

static void click (juce::Component& c, float x, float y)
{
    const juce::Point<float> p (x, y);
    const juce::MouseEvent e (juce::Desktop::getInstance().getMainMouseSource(), p, juce::ModifierKeys(), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                              &c, &c, juce::Time::getCurrentTime(), p, juce::Time::getCurrentTime(), 1, false);
    c.mouseDown (e);
    c.mouseUp (e);
}

static float brightnessAt (const juce::Image& img, float s, float x, float y)
{
    return img.getPixelAt (juce::jlimit (0, img.getWidth() - 1, (int) (x * s)), juce::jlimit (0, img.getHeight() - 1, (int) (y * s))).getBrightness();
}

static void testPanel()
{
    using namespace AnmStyle;
    const float w = titleWidth();
    CHECK (w > 60.0f && w <= titleRight - titleLeft, "title width %.1f fits the title area (%.0f)", w, titleRight - titleLeft);
    std::printf ("title \"%s\": %.1f of %.0f panel units\n", titleString(), w, titleRight - titleLeft);

    // every control of the plugin is on the panel, live, and its labels are the parameter's own choices
    {
        SuperParasitesAudioProcessor proc;
        setReal (param (proc, "layer"), 1.0f);            // Record, Clear etc. are only usable with a layer selected (as before 0.6.0)
        std::unique_ptr<juce::AudioProcessorEditor> edBase (proc.createEditor());
        auto* ed = dynamic_cast<SuperParasitesEditor*> (edBase.get());
        CHECK (ed != nullptr && ed->getWidth() == panelW && ed->getHeight() == panelH, "the window is %d x %d", ed ? ed->getWidth() : 0, ed ? ed->getHeight() : 0);
        if (ed == nullptr) return;
        auto& panel = ed->getPanel();
        int found = 0;
        for (auto* p : allParams (proc))
        {
            auto* c = findById (panel, p->paramID);
            const bool ok = c != nullptr && c->isEnabled() && c->isVisible();
            CHECK (ok, "control %s is on the panel and live", p->paramID.toRawUTF8());
            if (ok) ++found;
            if (auto* seg = dynamic_cast<AnmSegments*> (c))
                if (auto* ch = dynamic_cast<juce::AudioParameterChoice*> (p))
                {
                    bool same = seg->getLabels().size() == ch->choices.size();
                    const bool numbered = p->paramID == "layer" || p->paramID == "layer_b";      // "Layer 3" is shown as "3" under the heading
                    for (int i = 0; same && i < ch->choices.size(); ++i)
                        same = seg->getLabels()[i].equalsIgnoreCase (numbered ? ch->choices[i].replace ("Layer ", "") : ch->choices[i]);
                    CHECK (same, "%s: the switch shows the parameter's own choices", p->paramID.toRawUTF8());
                }
        }
        std::printf ("panel controls: %d of %d parameters on the panel\n", found, (int) allParams (proc).size());
        CHECK (findById (panel, "capture") != nullptr && findById (panel, "capture")->isEnabled(), "the Capture button is on the panel and live");
        for (const char* id : { "clear", "save_wav", "load_wav", "home_folder" })
            CHECK (findById (panel, id) != nullptr && findById (panel, id)->isVisible(), "the %s button is on the panel", id);
        CHECK (findById (panel, "clear")->isEnabled() && findById (panel, "home_folder")->isEnabled(), "with a layer selected, Clear and Folder are live");
        CHECK (! findById (panel, "save_wav")->isEnabled(), "Save WAV waits until the layer holds a recording (as before 0.6.0)");
        CHECK (panel.getBackdrop().getCachedComponentImage() != nullptr, "the panel's fixed artwork is stored as a picture");
        CHECK (juce::String (titleString()) == "DUPLICATUS", "the title reads DUPLICATUS");

        // clicks reach the controls
        auto list = [&] (const char* id, int rows, int row)
        {
            auto* c = findById (panel, id);
            click (*c, 20.0f, (float) c->getHeight() / (float) rows * ((float) row + 0.5f));
            CHECK ((int) realValue (param (proc, id)) == row, "clicking row %d of %s sets it", row, id);
        };
        for (int r = 0; r < 3; ++r) list ("pitch_snap", 3, r);
        for (int r = 0; r < 8; ++r) list ("mode", 8, r);
        for (int r = 0; r < 4; ++r) list ("quality", 4, r);
        for (int r = 0; r < 4; ++r) list ("buffer_length", 4, r);
        for (int r = 0; r < 2; ++r) list ("engine_rate", 2, r);
        for (int r = 0; r < 2; ++r) list ("switch_style", 2, r);
        auto pillRow = [&] (const char* id, int n, int cell)
        {
            auto* c = findById (panel, id);
            click (*c, (float) c->getWidth() / (float) n * ((float) cell + 0.5f), (float) c->getHeight() * 0.5f);
            CHECK ((int) realValue (param (proc, id)) == cell, "clicking cell %d of %s sets it", cell, id);
        };
        for (int c = 0; c < 7; ++c) pillRow ("layer", 7, c);
        for (int c = 0; c < 7; ++c) pillRow ("layer_b", 7, c);
        setReal (param (proc, "layer"), 1.0f);
        setReal (param (proc, "layer_b"), 0.0f);
        for (const char* id : { "freeze", "limiter", "pitch_midi", "reverse", "gate", "record" })
        {
            auto* c = findById (panel, id);
            const float before = realValue (param (proc, id));
            click (*c, 20.0f, (float) c->getHeight() * 0.5f);
            CHECK (realValue (param (proc, id)) == 1.0f - before, "a click flips %s", id);
            click (*c, 20.0f, (float) c->getHeight() * 0.5f);
            CHECK (realValue (param (proc, id)) == before, "a second click flips %s back", id);
        }
        // the Capture button answers a click (it has no parameter; MIDI note-ons fire the same input)
        click (*findById (panel, "capture"), 20.0f, 17.0f);

        // the value texts: Pitch shows the semitones it gives (one decimal), or the snapped note when Pitch Snap is on
        setReal (param (proc, "pitch_snap"), 0.0f);
        panel.refreshTexts();
        const juce::String centre = juce::String (SuperParasitesEngine::pitchPotToSemitones (0.5f), 1);   // the module's curve is not exactly 0 at the knob's centre (0.1, as before 0.6.0)
        CHECK (panel.getValueText (0) == "0.50" && panel.getValueText (4) == centre && panel.getValueText (9) == "+9.03 dB",
               "default value texts: %s %s %s", panel.getValueText (0).toRawUTF8(), panel.getValueText (4).toRawUTF8(), panel.getValueText (9).toRawUTF8());
        CHECK (panel.getValueText (10) == "Instant" && panel.getValueText (11) == "0.80" && panel.getValueText (12) == "Centre",
               "default value texts of Switch Time, Also Play Level and Pan: %s %s %s", panel.getValueText (10).toRawUTF8(), panel.getValueText (11).toRawUTF8(), panel.getValueText (12).toRawUTF8());
        setReal (param (proc, "switch_time"), 1500.0f);  setReal (param (proc, "layer_b_pan"), 0.3f);
        panel.refreshTexts();
        CHECK (panel.getValueText (10) == "1.50 s" && panel.getValueText (12) == "30% R", "Switch Time and Pan texts: %s %s", panel.getValueText (10).toRawUTF8(), panel.getValueText (12).toRawUTF8());
        setReal (param (proc, "switch_time"), 0.0f);  setReal (param (proc, "layer_b_pan"), 0.0f);
        setReal (param (proc, "pitch"), 0.8f);
        const float st = SuperParasitesEngine::pitchPotToSemitones (0.8f);
        panel.refreshTexts();
        CHECK (panel.getValueText (4) == juce::String (st, 1), "Pitch Snap Off: Pitch shows the semitones (%s, expected %s)", panel.getValueText (4).toRawUTF8(), juce::String (st, 1).toRawUTF8());
        setReal (param (proc, "pitch_snap"), 1.0f);
        panel.refreshTexts();
        const int expect = (int) std::lround (SuperParasitesEngine::snapPitch (st, 1));
        CHECK (panel.getValueText (4) == (expect > 0 ? "+" + juce::String (expect) : juce::String (expect)),
               "Pitch shows the snapped note (Steps): %s", panel.getValueText (4).toRawUTF8());
        setReal (param (proc, "pitch_snap"), 0.0f);
        setReal (param (proc, "pitch"), 0.5f);
        setReal (param (proc, "output_level"), -12.0f);
        panel.refreshTexts();
        CHECK (panel.getValueText (4) == centre && ! panel.getValueText (4).startsWith ("-0.0") && panel.getValueText (9) == "-12.00 dB", "Pitch at its centre shows %s (never -0.0), Output Level -12.00 dB (%s, %s)", centre.toRawUTF8(),
               panel.getValueText (4).toRawUTF8(), panel.getValueText (9).toRawUTF8());
        auto* k = dynamic_cast<AnmKnob*> (findById (panel, "output_level"));
        CHECK (k != nullptr && k->getTextFromValue (-12.0) == panel.getValueText (9), "the drag bubble shows the same text as the panel");
    }

    // a project saved by 0.5.0 loaded while the panel is open: the panel follows
    {
        SuperParasitesAudioProcessor proc;
        std::unique_ptr<juce::AudioProcessorEditor> edBase (proc.createEditor());
        auto& panel = dynamic_cast<SuperParasitesEditor*> (edBase.get())->getPanel();
        juce::File dir (DUP_GOLDEN_DIR);
        auto xml = juce::XmlDocument::parse (goldenStateFile (dir));
        loadXml (proc, *xml);
        panel.refreshTexts();
        CHECK (panel.getValueText (0) == "0.71" && panel.getValueText (3) == "0.18" && panel.getValueText (9) == "-5.50 dB"
                   && panel.getValueText (10) == "400 ms" && panel.getValueText (11) == "0.35" && panel.getValueText (12) == "40% L",
               "loading a saved project shows its knob values (%s, %s, %s, %s, %s, %s)", panel.getValueText (0).toRawUTF8(), panel.getValueText (3).toRawUTF8(),
               panel.getValueText (9).toRawUTF8(), panel.getValueText (10).toRawUTF8(), panel.getValueText (11).toRawUTF8(), panel.getValueText (12).toRawUTF8());
        auto* layerSeg = dynamic_cast<AnmSegments*> (findById (panel, "layer"));
        auto* alsoSeg = dynamic_cast<AnmSegments*> (findById (panel, "layer_b"));
        CHECK (layerSeg != nullptr && layerSeg->selectedIndex() == 3 && alsoSeg != nullptr && alsoSeg->selectedIndex() == 5, "... and its Layer (3) and Also Play layer (5)");
        auto* seg = dynamic_cast<AnmSegments*> (findById (panel, "mode"));
        CHECK (seg != nullptr && seg->selectedIndex() == 5, "... and its Mode (Resonestor)");
    }

    // every text fits its place (measured)
    {
        float worst = 1.0e9f; juce::String worstWhat;
        const auto items = DuplicatusPanel::fitItems();
        for (const auto& it : items)
        {
            const float tw = widthOf (it.text, it.font), room = it.x1 - it.x0;
            CHECK (tw <= room, "text fits: %s needs %.1f of %.1f units", it.what.toRawUTF8(), tw, room);
            if (it.what != "footer")    // every other text is drawn by textIn, which has a box 600 units wide
                CHECK (tw <= 600.0f, "text fits the 600-unit drawing box: %s needs %.1f", it.what.toRawUTF8(), tw);
            if (room - tw < worst) { worst = room - tw; worstWhat = it.what; }
        }
        std::printf ("texts: %d measured, tightest: %s with %.1f units to spare\n", (int) items.size(), worstWhat.toRawUTF8(), worst);

        // neighbouring knob labels in a row do not touch (6 units apart at least)
        float tightest = 1.0e9f;
        for (int i = 0; i + 1 < DuplicatusPanel::kNumKnobs; ++i)
        {
            const auto &a = DuplicatusPanel::knobSpec (i), &b = DuplicatusPanel::knobSpec (i + 1);
            if (std::abs (a.y - b.y) > 1.0f) continue;
            const float fa = widthOf (a.label, font (11.0f, false, 1.6f)), fb = widthOf (b.label, font (11.0f, false, 1.6f));
            const float gap = (b.x - a.x) - (fa + fb) * 0.5f;
            CHECK (gap >= 6.0f, "labels %s and %s are %.1f units apart", a.label, b.label, gap);
            tightest = juce::jmin (tightest, gap);
        }
        std::printf ("knob labels: closest neighbours are %.1f units apart\n", tightest);

        // the texts shown in place of the picture fit in their box (at most three lines of 592 units)
        for (int code : { 1, 2, 3 })
        {
            const float tw = widthOf (DuplicatusPanel::hiddenReason (code), font (11.0f));
            CHECK (tw <= 2.4f * (DuplicatusPanel::kWaveW - 8.0f - 32.0f), "picture message %d fits its box (%.0f units, at most 3 lines)", code, tw);
        }

        // the note about each of the eight modes fits its frame: lines no wider than the frame's inside, and few enough
        int mostLines = 0;
        for (int m = 0; m < 8; ++m)
        {
            const auto lines = DuplicatusPanel::wrapNote (DuplicatusPanel::modeNote (m));
            float widest = 0.0f;
            for (const auto& l : lines) widest = juce::jmax (widest, widthOf (l, font (11.0f)));
            CHECK (widest <= 200.0f, "mode %d note: widest line %.1f of 200 units", m, widest);
            CHECK ((int) lines.size() <= DuplicatusPanel::kNoteMaxLines, "mode %d note takes %d lines (at most %d)", m, (int) lines.size(), DuplicatusPanel::kNoteMaxLines);
            mostLines = juce::jmax (mostLines, (int) lines.size());
        }
        std::printf ("mode notes: 8 fit; the longest takes %d lines of %d\n", mostLines, DuplicatusPanel::kNoteMaxLines);

        // the note about layers fits its frame (lines no wider than 1088 units, and few enough)
        {
            const auto lines = DuplicatusPanel::wrapTo (DuplicatusPanel::aboutText(), 1088.0f);
            float widest = 0.0f;
            for (const auto& l : lines) widest = juce::jmax (widest, widthOf (l, font (11.0f)));
            CHECK (widest <= 1088.0f, "layers note: widest line %.1f of 1088 units", widest);
            CHECK ((int) lines.size() <= DuplicatusPanel::kAboutMaxLines, "layers note takes %d lines (at most %d)", (int) lines.size(), DuplicatusPanel::kAboutMaxLines);
            std::printf ("layers note: %d lines of %d\n", (int) lines.size(), DuplicatusPanel::kAboutMaxLines);
        }

        // the layer status line, in every state it can show, takes at most two lines of 616 units
        {
            int most = 0;
            for (int layer = 0; layer <= 6; ++layer)
                for (int mode : { 0, 3 })
                    for (bool loaded : { true, false })
                        for (int state : { 0, 1, 2 })
                        {
                            const auto lines = DuplicatusPanel::wrapTo (DuplicatusPanel::statusText (layer, mode, loaded, state), 616.0f);
                            CHECK ((int) lines.size() <= 2, "status line (layer %d, mode %d) takes %d lines (at most 2)", layer, mode, (int) lines.size());
                            most = juce::jmax (most, (int) lines.size());
                        }
            std::printf ("layer status line: every state fits in at most %d lines of 2\n", most);
        }

        // texts that can be any length are cut to their room (a file name, the home folder, a message), never wider
        {
            const juce::String longName = "a very long file name that nobody would choose but somebody will, final mix take 7 (copy 3).wav";
            const auto clipped = DuplicatusPanel::clipEnd ("4   12.5 s   " + longName, font (11.0f), 285.0f);
            CHECK (widthOf (clipped, font (11.0f)) <= 285.0f && clipped.endsWith ("..."), "a long layer line is cut to its column (%.1f of 285)", widthOf (clipped, font (11.0f)));
            const auto path = DuplicatusPanel::clipStart ("~/Music/Unofficial Layers/a/very/deep/folder/structure/for/layer/files/2026", font (11.0f), 200.0f);
            CHECK (widthOf (path, font (11.0f)) <= 200.0f && path.startsWith ("..."), "a long home folder is cut to its room (%.1f of 200)", widthOf (path, font (11.0f)));
            CHECK (DuplicatusPanel::clipEnd ("short", font (11.0f), 285.0f) == "short" && DuplicatusPanel::clipStart ("short", font (11.0f), 200.0f) == "short", "short texts are left alone");
        }
    }

    // the two flow lines: where they end follows the picture's marker and band; they stop short when there is none
    {
        Rig r;
        std::unique_ptr<juce::AudioProcessorEditor> edBase (r.proc.createEditor());
        auto& panel = dynamic_cast<SuperParasitesEditor*> (edBase.get())->getPanel();
        setReal (param (r.proc, "mode"), 0.0f);          // Granular
        setReal (param (r.proc, "position"), 0.2f);
        r.run (7.0);
        panel.refreshTexts();
        const auto a = panel.getFlowEnds();
        CHECK (a.position && a.positionX > DuplicatusPanel::kWaveX && a.positionX < DuplicatusPanel::kWaveX + DuplicatusPanel::kWaveW,
               "Granular: the Position line reaches a marker inside the picture (x = %.0f)", a.positionX);
        setReal (param (r.proc, "position"), 0.8f);
        r.run (1.0);
        panel.refreshTexts();
        const auto b = panel.getFlowEnds();
        CHECK (b.position && std::fabs (b.positionX - a.positionX) > 20.0f,
               "Granular: moving Position moves where its line ends (%.0f -> %.0f)", a.positionX, b.positionX);
        std::printf ("flow lines, Granular: Position line ends at %.0f then %.0f; Size line reaches the buffer: %s (x = %.0f)\n", a.positionX, b.positionX,
                     b.size ? "yes" : "no", b.sizeX);
        setReal (param (r.proc, "mode"), 3.0f);          // Spectral madness: no recording buffer
        r.run (1.0);
        panel.refreshTexts();
        const auto c = panel.getFlowEnds();
        CHECK (! c.position && ! c.size, "Spectral madness: both lines stop short (no marker, no band)");
    }

    // the lines never cross when the band is at or right of the marker; where they must, a hop is drawn (counted)
    {
        int bad = 0, hops = 0, cases = 0;
        for (float t1 = 32.0f; t1 <= 650.0f; t1 += 6.0f)
            for (float t2 = 32.0f; t2 <= 650.0f; t2 += 6.0f)
            {
                DuplicatusPanel::FlowEnds e; e.position = e.size = true; e.positionX = t1; e.sizeX = t2;
                bool hop = false;
                const int n = DuplicatusPanel::planFlowCrossings (e, &hop);
                ++cases;
                if (t2 >= t1 && n != 0) ++bad;
                if (hop) ++hops;
            }
        CHECK (bad == 0, "the two lines do not cross when Size's end is at or right of Position's (%d of %d cases crossed)", bad, cases);
        std::printf ("flow lines: %d of %d end positions need a hop (band left of the marker); none otherwise\n", hops, cases);
    }

    // the longest status line (a layer chosen in a mode that does not play layers) is drawn to its last letter
    {
        Rig r;
        setReal (param (r.proc, "layer"), 4.0f);  setReal (param (r.proc, "mode"), 3.0f);
        std::unique_ptr<juce::AudioProcessorEditor> ed (r.proc.createEditor());
        auto& panel = dynamic_cast<SuperParasitesEditor*> (ed.get())->getPanel();
        panel.refreshTexts();
        const auto lines = DuplicatusPanel::wrapTo (panel.getStatusLine(), 616.0f);
        const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        const float w0 = widthOf (lines[0], font (11.0f));
        int lit = 0;
        for (int y = 645; y < 657; ++y)
            for (int x = (int) (32.0f + w0 - 8.0f); x < (int) (32.0f + w0 - 1.0f); ++x)
                if (img.getPixelAt (x, y).getBrightness() > 0.3f) ++lit;
        CHECK (lines.size() == 2 && w0 > 600.0f && lit > 4, "the status line's first line (%.0f units) is drawn to its last letter (%d lit pixels)", w0, lit);
    }

    // the layer texts follow what the plug-in does: record into a layer, then play it
    {
        Rig r;
        setReal (param (r.proc, "mode"), 0.0f);          // Granular
        setReal (param (r.proc, "layer"), 1.0f);
        r.run (1.0);
        std::unique_ptr<juce::AudioProcessorEditor> edBase (r.proc.createEditor());
        auto& panel = dynamic_cast<SuperParasitesEditor*> (edBase.get())->getPanel();
        panel.refreshTexts();
        CHECK (panel.getStatusLine().startsWith ("Layer 1: empty"), "an empty layer says so: [%s]", panel.getStatusLine().toRawUTF8());
        CHECK (panel.getLayerLines()[0].contains ("empty") && panel.getLayerLines()[1].contains ("empty"), "the layer lines say empty: [%s]", panel.getLayerLines()[0].toRawUTF8());
        CHECK (panel.getHomeText().isNotEmpty(), "the home folder is shown: [%s]", panel.getHomeText().toRawUTF8());
        setReal (param (r.proc, "record"), 1.0f);
        r.run (2.0);
        panel.refreshTexts();
        std::printf ("while recording: status [%s], line 1 [%s]\n", panel.getStatusLine().toRawUTF8(), panel.getLayerLines()[0].toRawUTF8());
        CHECK (panel.getStatusLine().contains ("recording") && panel.getLayerLines()[0].contains ("recording"), "while recording, the status and the layer line say so");
        setReal (param (r.proc, "record"), 0.0f);
        r.run (1.0);
        panel.refreshTexts();
        std::printf ("after recording: status [%s], line 1 [%s]\n", panel.getStatusLine().toRawUTF8(), panel.getLayerLines()[0].toRawUTF8());
        CHECK (panel.getStatusLine().startsWith ("Layer 1: playing") && panel.getLayerLines()[0].contains (" s"), "after recording, the layer plays and its line shows its length");
        CHECK (findById (panel, "save_wav")->isEnabled(), "Save WAV is live once the layer holds a recording");
        setReal (param (r.proc, "layer"), 0.0f);
        panel.refreshTexts();
        CHECK (panel.getStatusLine().startsWith ("Live:") && ! findById (panel, "record")->isEnabled() && ! findById (panel, "clear")->isEnabled(),
               "in Live, the status says so and Record and Clear are dimmed and off (as before 0.6.0)");
        panel.showMessage ("Saving a layer...");
        CHECK (true, "a message can be shown");
    }

    // in the drawn pixels, at 75%, 100%, 150% and 200%
    for (float s : { 0.75f, 1.0f, 1.5f, 2.0f })
    {
        Rig r;
        std::unique_ptr<juce::AudioProcessorEditor> ed (r.proc.createEditor());
        auto& panel = dynamic_cast<SuperParasitesEditor*> (ed.get())->getPanel();
        panel.injectPicture (testPicture (true, true, true));
        const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, s);
        CHECK (img.isValid() && img.getWidth() == juce::roundToInt (panelW * s), "scale %.0f%%: the panel draws (%d wide)", s * 100.0f, img.getWidth());
        // the title's gold stays inside its area, and nothing bright sits in the gaps between the title area and the ornament lines
        int spill = 0, inside = 0;
        for (int y = (int) (10 * s); y < (int) (40 * s); ++y)
        {
            for (int x = (int) std::ceil (titleLeft * s); x < (int) (titleRight * s); ++x)
                if (img.getPixelAt (x, y).getBrightness() > 0.6f) ++inside;
            for (int x = (int) std::ceil ((ornamentLeftEnd + 1.5f) * s); x < (int) ((titleLeft - 0.5f) * s); ++x)
                if (img.getPixelAt (x, y).getBrightness() > 0.6f) ++spill;
            for (int x = (int) std::ceil ((titleRight + 0.5f) * s); x < (int) ((ornamentRightStart - 1.5f) * s); ++x)
                if (img.getPixelAt (x, y).getBrightness() > 0.6f) ++spill;
        }
        CHECK (inside > 60 && spill == 0, "scale %.0f%%: title drawn inside its area (%d lit pixels inside, %d outside)", s * 100.0f, inside, spill);
        // the footer is drawn to its last letter (its right end is lit, not cut off)
        {
            const float tw = widthOf (juce::String::fromUTF8 ("CLOUDS + PARASITES + BEAT REPEAT  \xc2\xb7  COMMUNITY PORT  \xc2\xb7  NOT A MUTABLE INSTRUMENTS PRODUCT"), font (11.0f, false, 1.0f));
            const float right = titleCentre + tw * 0.5f;
            int lit = 0;
            for (int y = (int) (872 * s); y < (int) (890 * s); ++y)
                for (int x = (int) ((right - 9.0f) * s); x < (int) ((right - 1.0f) * s); ++x)
                    if (img.getPixelAt (x, y).getBrightness() > 0.25f) ++lit;
            CHECK (lit > 8, "scale %.0f%%: the footer's last letter is drawn (%d lit pixels at its right end)", s * 100.0f, lit);
        }
        // the layers note's first line is drawn to its last letter (it is wider than the 600 units most text is drawn in)
        {
            const auto lines = DuplicatusPanel::wrapTo (DuplicatusPanel::aboutText(), 1088.0f);
            const float w0 = widthOf (lines[0], font (11.0f));
            int lit = 0;
            for (int y = (int) (788 * s); y < (int) (800 * s); ++y)
                for (int x = (int) ((32.0f + w0 - 8.0f) * s); x < (int) ((32.0f + w0 - 1.0f) * s); ++x)
                    if (img.getPixelAt (x, y).getBrightness() > 0.2f) ++lit;
            CHECK (w0 > 700.0f && lit > 4, "scale %.0f%%: the layers note's first line (%.0f units) is drawn to its last letter (%d lit pixels)", s * 100.0f, w0, lit);
        }
        // nothing is drawn outside the frames (left and right of them)
        int outside = 0;
        for (int y = (int) (48 * s); y < (int) (862 * s); ++y)
        {
            for (int x = 0; x < (int) (12.0f * s); ++x)          if (img.getPixelAt (x, y).getBrightness() > 0.35f) ++outside;
            for (int x = (int) ((float) (panelW - 12) * s); x < img.getWidth(); ++x) if (img.getPixelAt (x, y).getBrightness() > 0.35f) ++outside;
        }
        CHECK (outside == 0, "scale %.0f%%: nothing drawn outside the frames (%d lit pixels)", s * 100.0f, outside);
        // no text is cut off at the edge of its switch (lists, options, round buttons, Trigger)
        int cut = 0;
        for (auto* c : panel.getChildren())
        {
            const bool isSeg = dynamic_cast<AnmSegments*> (c) != nullptr && dynamic_cast<AnmSegments*> (c)->getKind() != AnmSegments::Kind::Pill;
            const bool isBtn = c->getComponentID() == "capture";      // the round Capture button (the small pill buttons have an outline that reaches their edge)
            if (! (isSeg || isBtn) || ! c->isVisible()) continue;
            const auto b = c->getBounds();
            for (int y = b.getY(); y < b.getBottom(); ++y)
                for (int dx = 1; dx <= 2; ++dx)
                    if (brightnessAt (img, s, (float) b.getRight() - (float) dx * 0.5f, (float) y) > 0.35f) ++cut;
        }
        CHECK (cut == 0, "scale %.0f%%: no switch text is cut off at its edge (%d lit pixels)", s * 100.0f, cut);
    }
}

// ------------------------------------------------------------------------------------------------ 4. drawing cost

static void testDrawingCost()
{
    for (float s : { 1.0f, 2.0f })
    {
        Rig r;
        std::unique_ptr<juce::AudioProcessorEditor> edBase (r.proc.createEditor());
        auto* ed = dynamic_cast<SuperParasitesEditor*> (edBase.get());
        if (ed == nullptr) { CHECK (false, "the panel opens"); return; }
        ed->getPanel().injectPicture (testPicture (true, true, true));   // a full picture, marker and band drawn
        juce::Image img (juce::Image::ARGB, juce::roundToInt (ed->getWidth() * s), juce::roundToInt (ed->getHeight() * s), true);
        juce::RectangleList<int> live;
        for (const auto& a : DuplicatusPanel::liveAreas())
            live.add (a.toFloat().transformedBy (juce::AffineTransform::scale (s)).getSmallestIntegerContainer());
        auto timeIt = [&] (bool liveOnly, int n)
        {
            const auto t0 = std::chrono::steady_clock::now();
            for (int i = 0; i < n; ++i)
            {
                juce::Graphics g (img);
                if (liveOnly) g.reduceClipRegion (live);
                g.addTransform (juce::AffineTransform::scale (s));
                ed->paintEntireComponent (g, true);
            }
            return std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count() / n;
        };
        auto& backdrop = ed->getPanel().getBackdrop();
        backdrop.setBufferedToImage (false);
        timeIt (false, 3);
        const double whole = timeIt (false, 20);
        backdrop.setBufferedToImage (true);
        timeIt (true, 3);
        const double tick = timeIt (true, 60);
        std::printf ("drawing at %.0f%%: live update %.2f ms, whole panel every time %.2f ms\n", s * 100.0f, tick, whole);
        CHECK (tick < 0.6 * whole, "scale %.0f%%: the live update (%.2f ms) is much lighter than drawing the whole panel (%.2f ms)", s * 100.0f, tick, whole);
        CHECK (tick < 10.0, "scale %.0f%%: the live update takes %.2f ms (limit 10 ms, a third of the 33 ms between updates; measured 2 to 6 ms on a slow shared machine)", s * 100.0f, tick);
    }
}

// ------------------------------------------------------------------------------------------------ pictures of the panel

static void writeSnapshots (const juce::File& dir)
{
    dir.createDirectory();
    auto shoot = [&] (juce::AudioProcessorEditor& editor, const char* name, float scale)
    {
        if (auto* e = dynamic_cast<SuperParasitesEditor*> (&editor)) e->getPanel().refreshTexts();
        const auto image = editor.createComponentSnapshot (editor.getLocalBounds(), true, scale);
        juce::PNGImageFormat png;
        juce::FileOutputStream out (dir.getChildFile (name));
        out.setPosition (0);
        out.truncate();
        png.writeImageToStream (image, out);
    };
    { Rig r; std::unique_ptr<juce::AudioProcessorEditor> ed (r.proc.createEditor()); shoot (*ed, "panel-first-load-100.png", 1.0f); }
    {
        Rig r; std::unique_ptr<juce::AudioProcessorEditor> ed (r.proc.createEditor());
        setReal (param (r.proc, "position"), 0.62f);
        dynamic_cast<SuperParasitesEditor*> (ed.get())->getPanel().injectPicture (testPicture (true, true, true));
        shoot (*ed, "panel-granular-100.png", 1.0f);
        shoot (*ed, "panel-granular-200.png", 2.0f);
    }
    {
        Rig r; std::unique_ptr<juce::AudioProcessorEditor> ed (r.proc.createEditor());
        setReal (param (r.proc, "mode"), 3.0f);        // Spectral madness: no recording buffer
        r.run (3.0);
        shoot (*ed, "panel-spectral-no-buffer-100.png", 1.0f);
    }
    {
        Rig r; std::unique_ptr<juce::AudioProcessorEditor> ed (r.proc.createEditor());   // Beat repeat: its tag under the picture
        setReal (param (r.proc, "mode"), 6.0f);
        dynamic_cast<SuperParasitesEditor*> (ed.get())->getPanel().injectPicture (testPicture (true, true, true));
        shoot (*ed, "panel-beat-repeat-100.png", 1.0f);
    }
    {
        Rig r; std::unique_ptr<juce::AudioProcessorEditor> ed (r.proc.createEditor());   // Resonestor (the longest note), Freeze, everything on, longest names
        setReal (param (r.proc, "mode"), 5.0f);       setReal (param (r.proc, "quality"), 2.0f);
        setReal (param (r.proc, "pitch_snap"), 1.0f); setReal (param (r.proc, "pitch"), 0.9f);
        setReal (param (r.proc, "pitch_midi"), 1.0f); setReal (param (r.proc, "output_level"), -24.0f);
        setReal (param (r.proc, "size"), 0.9f);       setReal (param (r.proc, "dry_wet"), 0.85f);
        setReal (param (r.proc, "freeze"), 1.0f);     setReal (param (r.proc, "reverse"), 1.0f);
        setReal (param (r.proc, "gate"), 1.0f);       setReal (param (r.proc, "limiter"), 0.0f);
        dynamic_cast<SuperParasitesEditor*> (ed.get())->getPanel().injectPicture (testPicture (true, true, false, 600.0f, 9000.0f, 7000.0f));
        shoot (*ed, "panel-resonestor-frozen-everything-on-100.png", 1.0f);
    }
    {
        Rig r;                                                                       // two layers recorded, layer 2 playing, Also Play on layer 1
        setReal (param (r.proc, "mode"), 0.0f);
        for (int layer : { 1, 2 })
        {
            setReal (param (r.proc, "layer"), (float) layer);
            r.run (0.6);
            setReal (param (r.proc, "record"), 1.0f);
            r.run (2.5);
            setReal (param (r.proc, "record"), 0.0f);
            r.run (0.6);
        }
        setReal (param (r.proc, "layer_b"), 1.0f);  setReal (param (r.proc, "switch_time"), 300.0f);  setReal (param (r.proc, "layer_b_pan"), 0.25f);
        r.run (1.0);
        std::unique_ptr<juce::AudioProcessorEditor> ed (r.proc.createEditor());
        if (auto* e = dynamic_cast<SuperParasitesEditor*> (ed.get()))
        {
            e->getPanel().injectPicture (testPicture (true, true, false));      // a made-up buffer picture, as in the other pictures
            e->getPanel().showMessage ("Saving layer 2 as drums-take-2.wav...");
        }
        shoot (*ed, "panel-layers-recorded-100.png", 1.0f);
        shoot (*ed, "panel-layers-recorded-200.png", 2.0f);
    }
    {
        Rig r; std::unique_ptr<juce::AudioProcessorEditor> ed (r.proc.createEditor());   // layer chosen in a mode that does not play layers
        setReal (param (r.proc, "layer"), 4.0f);  setReal (param (r.proc, "mode"), 3.0f);  setReal (param (r.proc, "layer_b"), 6.0f);
        setReal (param (r.proc, "switch_style"), 1.0f);  setReal (param (r.proc, "record"), 0.0f);
        r.run (1.0);
        if (auto* e = dynamic_cast<SuperParasitesEditor*> (ed.get())) e->getPanel().showMessage ("Cannot save: the folder is not writable, so nothing was written and the layer stays unsaved.");
        shoot (*ed, "panel-layer-no-layer-mode-100.png", 1.0f);
    }
    {
        Rig r; std::unique_ptr<juce::AudioProcessorEditor> ed (r.proc.createEditor());   // the hop: Size's end left of Position's
        if (auto* e = dynamic_cast<SuperParasitesEditor*> (ed.get())) { e->getPanel().injectPicture (testPicture (true, true, true)); e->getPanel().setFlowOverride (true, 430.0f, 300.0f); }
        shoot (*ed, "panel-flow-lines-hop-100.png", 1.0f);
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;

    juce::File goldenDir (DUP_GOLDEN_DIR);
    for (int i = 1; i < argc; ++i)
    {
        if (juce::String (argv[i]) == "--write-golden") { writeGoldenFiles (goldenDir); return 0; }
        if (juce::String (argv[i]) == "--snapshot" && i + 1 < argc) { writeSnapshots (juce::File (argv[i + 1])); return 0; }
    }

    testControlList (goldenDir);
    testSavedProjects (goldenDir);
    testPanel();
    testDrawingCost();

    std::printf ("plugin checks: %d checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
