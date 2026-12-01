#include "PluginEditor.h"

using namespace AnmStyle;
using Kind = AnmSegments::Kind;

namespace
{
    constexpr float kRing = 31.0f;                   // the gold range arc's radius
    constexpr float kNoteX = 925.0f, kNoteW = 200.0f, kNoteY = 77.0f, kNoteLine = 15.0f;   // the mode note: left edge, width, first baseline, line step
    constexpr float kAboutX = 32.0f, kAboutW = 1088.0f, kAboutY = 797.0f;                  // the layers note: left edge, width, first baseline
    constexpr float kStatusX = 32.0f, kStatusW = 616.0f, kStatusY = 654.0f;                // the line under the layer switch (two lines at most)
    constexpr float kLinesY = 694.0f, kLinesStep = 18.0f, kLinesColW = 308.0f, kLinesTextW = 285.0f;   // the six layer lines, two columns of three
    constexpr float kWavX = 926.0f, kWavW = 200.0f;                                        // the WAV Files frame's inside
    constexpr float kHomeTitleY = 489.0f, kHomeTextY = 506.0f, kMessageY = 530.0f;         // home folder title, path, first message line

    // The recording-buffer picture: its box is DuplicatusPanel::kWave*, the drawn columns sit 4 units inside it.
    constexpr float kInX = DuplicatusPanel::kWaveX + 4.0f, kInW = DuplicatusPanel::kWaveW - 8.0f;

    // The flow lines from Position and Size to the recording buffer
    constexpr float kBufferBottom = 156.5f;          // the recording buffer frame's lower line (where the lines arrive)
    constexpr float kPlayTop = 178.5f;               // the playback frame's upper line (where the lines leave the section)
    constexpr float kLaneTop = 161.5f, kLaneLow = 166.5f, kStubEnd = 171.0f;

    // Knobs: centre (panel units), label. The order is the order of the value texts.
    constexpr DupKnobSpec kKnobs[DuplicatusPanel::kNumKnobs] = {
        { "position",     "POSITION",      58.0f, 232.0f }, { "size",     "SIZE",          143.0f, 232.0f },
        { "density",      "DENSITY",      228.0f, 232.0f }, { "texture",  "TEXTURE",       313.0f, 232.0f },
        { "pitch",        "PITCH",        423.0f, 232.0f },
        { "dry_wet",      "DRY/WET",       67.0f, 388.0f }, { "spread",   "STEREO SPREAD", 172.0f, 388.0f },
        { "feedback",     "FEEDBACK",     278.0f, 388.0f }, { "reverb",   "REVERB",        383.0f, 388.0f },
        { "output_level", "OUTPUT LEVEL", 520.0f, 388.0f },
        { "switch_time",  "SWITCH TIME",  968.0f, 285.0f },
        { "layer_b_level", "ALSO PLAY LEVEL", 806.0f, 682.0f }, { "layer_b_pan", "ALSO PLAY PAN", 976.0f, 682.0f } };

    // Section frames, each with its title set into the top line. titleX: -1 = at the left, -2 = centred, else its x.
    // The recording buffer's title is drawn live (it says which recording the picture shows), so its entry has none here.
    struct Frame { float x, y, w, h; const char* title; float titleX; };
    constexpr Frame kFrames[] = { { 14.5f,  48.5f, 651.0f, 108.0f, "", -2.0f },
                                  { 14.5f, 178.5f, 342.0f, 144.0f, "PLAYBACK", 170.0f },
                                  { 376.5f, 178.5f, 289.0f, 144.0f, "PITCH", -1.0f },
                                  { 14.5f, 334.5f, 421.0f, 144.0f, "BLEND  \xc2\xb7  FOUR ROLES", -1.0f },
                                  { 455.5f, 334.5f, 210.0f, 144.0f, "OUTPUT", -1.0f },
                                  { 14.5f, 490.5f, 651.0f, 82.0f, "PERFORM", -1.0f },
                                  { 677.5f, 48.5f, 224.0f, 192.0f, "MODE", -1.0f },
                                  { 677.5f, 252.5f, 224.0f, 112.0f, "QUALITY", -1.0f },
                                  { 677.5f, 376.5f, 224.0f, 112.0f, "BUFFER LENGTH", -1.0f },
                                  { 677.5f, 500.5f, 224.0f, 72.0f, "ENGINE RATE", -1.0f },
                                  { 913.5f, 48.5f, 224.0f, 170.5f, "WHAT THE KNOBS DO", -1.0f },
                                  { 913.5f, 231.0f, 224.0f, 144.0f, "SWITCHING", -1.0f },
                                  { 913.5f, 387.0f, 224.0f, 185.5f, "WAV FILES", -1.0f },
                                  { 14.5f, 584.5f, 651.0f, 172.0f, "LAYERS", -1.0f },
                                  { 677.5f, 584.5f, 460.0f, 172.0f, "ALSO PLAY", -1.0f },
                                  { 14.5f, 768.5f, 1123.0f, 90.5f, "ABOUT LAYERS", -1.0f } };
    constexpr float kFooterY = 883.0f;

    // Row titles (baseline y) and the room each has to the right
    struct RowSpec { const char* text; float x, y, room; };
    constexpr RowSpec kRows[] = { { "PITCH SNAP", 468.0f, 204.5f, 190.0f }, { "HOME FOLDER", 926.0f, 489.0f, 200.0f } };

    const juce::Font& capsFont()  { static const juce::Font f = font (11.0f, false, 2.0f); return f; }
    const juce::Font& knobFont()  { static const juce::Font f = font (11.0f, false, 1.6f); return f; }
    const juce::Font& rowFont()   { static const juce::Font f = font (11.0f, false, 1.5f); return f; }
    const juce::Font& footFont()  { static const juce::Font f = font (11.0f, false, 1.0f); return f; }
    const juce::Font& headFont()  { static const juce::Font f = font (11.0f, false, 1.0f); return f; }
    const juce::Font& plainFont() { static const juce::Font f = font (11.0f); return f; }
    // A line of running text that may be wider than the 600 units textIn draws in (the layers note and the status line).
    void textRow (juce::Graphics& g, const juce::String& t, const juce::Font& f, float x, float baseline, juce::Colour c)
    {
        g.setColour (c);
        g.setFont (f);
        g.drawText (t, juce::Rectangle<float> (x, baseline - f.getAscent(), widthOf (t, f) + 8.0f, f.getHeight()), juce::Justification::centredLeft, false);
    }
    const char* footerText()      { return "CLOUDS + PARASITES + BEAT REPEAT  \xc2\xb7  COMMUNITY PORT  \xc2\xb7  NOT A MUTABLE INSTRUMENTS PRODUCT"; }

    // The labels shown for a switch: the parameter's own choices in capitals (checked against the parameter). The layer
    // choices show just the number ("Layer 3" -> "3") under a heading that says Layer / Also Play.
    juce::StringArray labelsFor (const juce::String& id)
    {
        if (id == "pitch_snap") return { "OFF", "STEPS", "SEMITONES" };
        if (id == "mode")       return { "GRANULAR", "PITCH SHIFTER / TIME STRETCH", "LOOPING DELAY", "SPECTRAL MADNESS",
                                         "OLIVERB", "RESONESTOR", "BEAT REPEAT", "SPECTRAL CLOUDS" };
        if (id == "quality")    return { "STEREO, 16-BIT", "MONO, 16-BIT", "STEREO, 8-BIT (LOW-FI)", "MONO, 8-BIT (LOW-FI)" };
        if (id == "buffer_length") return { "1 S (AS THE MODULE)", "4 S", "10 S", "20 S" };
        if (id == "engine_rate")   return { "32 KHZ (ORIGINAL)", "48 KHZ (HD)" };
        if (id == "switch_style")  return { "DIP", "CROSSFADE" };
        if (id == "layer")      return { "LIVE", "1", "2", "3", "4", "5", "6" };
        if (id == "layer_b")    return { "OFF", "1", "2", "3", "4", "5", "6" };
        if (id == "record")     return { "RECORD" };
        if (id == "pitch_midi") return { "PITCH FOLLOWS MIDI" };
        if (id == "limiter")    return { "LIMITER" };
        if (id == "freeze")     return { "FREEZE" };
        if (id == "reverse")    return { "REVERSE" };
        if (id == "gate")       return { "GATE" };
        jassertfalse;
        return {};
    }

    struct SegSpec { const char* id; Kind kind; juce::Rectangle<int> r; float spacing; };

    // The four round buttons of the Perform frame, spread evenly over its width: Freeze, Capture, Reverse, Gate.
    constexpr float kPerformY = 523.0f;
    std::array<int, 4> performX()
    {
        const float w[4] = { AnmSegments::naturalWidth ("FREEZE", Kind::Round), AnmSegments::naturalWidth ("CAPTURE", Kind::Round),
                             AnmSegments::naturalWidth ("REVERSE", Kind::Round), AnmSegments::naturalWidth ("GATE", Kind::Round) };
        const float gap = (627.0f - (w[0] + w[1] + w[2] + w[3])) / 3.0f;
        std::array<int, 4> x {};
        float at = 26.0f;
        for (int i = 0; i < 4; ++i) { x[(size_t) i] = juce::roundToInt (at); at += w[i] + gap; }
        return x;
    }

    std::vector<SegSpec> segSpecs()
    {
        const int midiW    = juce::roundToInt (AnmSegments::naturalWidth ("PITCH FOLLOWS MIDI", Kind::Option));
        const int limiterW = juce::roundToInt (AnmSegments::naturalWidth ("LIMITER", Kind::Option));
        auto rw = [] (const char* t) { return juce::roundToInt (AnmSegments::naturalWidth (t, Kind::Round)); };
        const auto px = performX();
        return { { "pitch_snap", Kind::List,   { 468, 212, 190, 66 }, 1.2f },
                 { "pitch_midi", Kind::Option, { 468, 283, midiW, 26 }, 1.2f },
                 { "limiter",    Kind::Option, { 583, 375, limiterW, 26 }, 1.2f },
                 { "mode",       Kind::List,   { 689, 66, 200, 160 }, 0.8f },
                 { "quality",    Kind::List,   { 689, 270, 200, 80 }, 0.8f },
                 { "buffer_length", Kind::List, { 689, 394, 200, 80 }, 0.8f },
                 { "engine_rate", Kind::List,  { 689, 518, 200, 40 }, 0.8f },
                 { "switch_style", Kind::List, { 1013, 265, 116, 40 }, 1.2f },
                 { "freeze",     Kind::Round,  { px[0], (int) kPerformY, rw ("FREEZE"), 34 }, 1.2f },
                 { "reverse",    Kind::Round,  { px[2], (int) kPerformY, rw ("REVERSE"), 34 }, 1.2f },
                 { "gate",       Kind::Round,  { px[3], (int) kPerformY, rw ("GATE"), 34 }, 1.2f },
                 { "layer",      Kind::Pill,   { 32, 603, 392, 26 }, 1.2f },
                 { "record",     Kind::Round,  { 440, 599, rw ("RECORD"), 34 }, 1.2f },
                 { "layer_b",    Kind::Pill,   { 695, 603, 392, 26 }, 1.2f } };
    }

    // The five buttons that are not parameters: Clear, Save WAV, Load WAV, Folder (small pills) and Capture (round, in Perform).
    struct ButtonSpec { const char* id; const char* text; juce::Rectangle<int> r; };
    const ButtonSpec kButtons[] = { { "clear", "CLEAR", { 582, 603, 66, 26 } },
                                        { "save_wav", "SAVE WAV", { 926, 405, 96, 26 } },
                                        { "load_wav", "LOAD WAV", { 1030, 405, 96, 26 } },
                                        { "home_folder", "FOLDER...", { 926, 441, 200, 26 } } };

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

    // ---------------------------------------------------------------------------------------- the two flow lines
    using Pt = juce::Point<float>;
    struct Plan
    {
        std::vector<Pt> pts[2];                       // [0] Position's line, [1] Size's line; the first point is at the playback frame
        std::vector<std::vector<float>> hops[2];      // per segment: x positions where it hops over the other line
        bool present[2] = { false, false };
        float endX[2] = { 0.0f, 0.0f };
        int crossings = 0;
    };

    bool horizontal (Pt a, Pt b) { return std::abs (a.y - b.y) < 0.01f; }

    // Every place where a horizontal piece of one line meets a vertical piece of the other.
    int crossingsOf (Plan& p, bool record)
    {
        int n = 0;
        for (int i = 0; i < 2; ++i)
        {
            const int j = 1 - i;
            const auto& A = p.pts[i];
            const auto& B = p.pts[j];
            for (size_t a = 0; a + 1 < A.size(); ++a)
            {
                if (! horizontal (A[a], A[a + 1])) continue;
                const float y = A[a].y, xl = juce::jmin (A[a].x, A[a + 1].x), xr = juce::jmax (A[a].x, A[a + 1].x);
                for (size_t b = 0; b + 1 < B.size(); ++b)
                {
                    if (horizontal (B[b], B[b + 1])) continue;
                    const float x = B[b].x, yt = juce::jmin (B[b].y, B[b + 1].y), yb = juce::jmax (B[b].y, B[b + 1].y);
                    if (x > xl + 0.6f && x < xr - 0.6f && y > yt + 0.6f && y < yb - 0.6f)
                    {
                        ++n;
                        if (record) p.hops[i][a].push_back (x);
                    }
                }
            }
        }
        return n;
    }

    Plan makePlanFor (const DuplicatusPanel::FlowEnds& e, int order)
    {
        Plan p;
        const float x[2] = { kKnobs[0].x, kKnobs[1].x };
        p.present[0] = e.position;  p.present[1] = e.size;
        p.endX[0] = e.positionX;    p.endX[1] = e.sizeX;
        const bool both = p.present[0] && p.present[1];
        for (int i = 0; i < 2; ++i)
        {
            float lane = kLaneTop;
            if (both) lane = (order == 0) == (i == 0) ? kLaneTop : kLaneLow;     // order 0: Position on the top lane
            if (! p.present[i])
                p.pts[i] = { { x[i], kPlayTop }, { x[i], kStubEnd } };
            else if (std::abs (p.endX[i] - x[i]) < 1.0f)
                p.pts[i] = { { x[i], kPlayTop }, { x[i], kBufferBottom } };
            else
                p.pts[i] = { { x[i], kPlayTop }, { x[i], lane }, { p.endX[i], lane }, { p.endX[i], kBufferBottom } };
            p.hops[i].assign (p.pts[i].size() - 1, {});
        }
        return p;
    }

    // The lane order with fewer crossings wins (Position on top when equal); remaining crossings are drawn as hops.
    Plan makePlan (const DuplicatusPanel::FlowEnds& e)
    {
        Plan a = makePlanFor (e, 0), b = makePlanFor (e, 1);
        Plan t = a; const int na = crossingsOf (t, false);
        t = b;      const int nb = crossingsOf (t, false);
        Plan& best = nb < na ? b : a;
        best.crossings = crossingsOf (best, true);
        return best;
    }

    juce::Path buildLine (const std::vector<Pt>& v, std::vector<std::vector<float>> hops)
    {
        const float r = 4.0f, halfHop = 5.0f, lift = 7.0f;
        juce::Path p;
        p.startNewSubPath (v[0]);
        for (size_t i = 0; i + 1 < v.size(); ++i)
        {
            const Pt a = v[i], b = v[i + 1];
            const float len = a.getDistanceFrom (b);
            const Pt dir ((b.x - a.x) / len, (b.y - a.y) / len);
            const bool lastSeg = i + 2 >= v.size();
            const float cut = juce::jmin (r, len * 0.5f);
            const Pt end = lastSeg ? b : Pt (b.x - dir.x * cut, b.y - dir.y * cut);
            auto& h = hops[i];
            std::sort (h.begin(), h.end(), [&] (float p1, float p2) { return dir.x > 0 ? p1 < p2 : p1 > p2; });
            for (float hx : h)
            {
                p.lineTo (hx - dir.x * halfHop, a.y);
                p.quadraticTo (hx, a.y - lift, hx + dir.x * halfHop, a.y);
            }
            p.lineTo (end);
            if (! lastSeg)
            {
                const Pt c = v[i + 2];
                const float len2 = b.getDistanceFrom (c);
                const float cut2 = juce::jmin (r, len2 * 0.5f);
                p.quadraticTo (b, Pt (b.x + (c.x - b.x) / len2 * cut2, b.y + (c.y - b.y) / len2 * cut2));
            }
        }
        return p;
    }
}


const DupKnobSpec& DuplicatusPanel::knobSpec (int i) { return kKnobs[i]; }

const char* DuplicatusPanel::hiddenReason (int code)
{
    return code == 2 ? "No recording buffer in this mode: it works on the spectrum / resonators, so there is nothing for Position to point at."
         : code == 3 ? "In this mode Position is the reverb's pre-delay, not a place in a recording."
                     : "Rebuilding the recording buffer...";
}

// What the knobs do in each mode, read from the firmware source (not checked against a real module). Same words as before 0.6.0.
const char* DuplicatusPanel::modeNote (int mode)
{
    static const char* text[] = {
        "Granular: DENSITY sets grain overlap and whether grains are random or repeatable; TEXTURE sets the grain window and then the diffusion.",
        "Pitch shifter / time stretch: TEXTURE is a low-pass / high-pass filter (centre = off), DENSITY adds diffusion. CAPTURE taps a tempo.",
        "Looping delay: TEXTURE is a low-pass / high-pass filter (centre = off), DENSITY adds diffusion, PITCH shifts the loop. CAPTURE taps a tempo.",
        "Spectral madness: SIZE warps the spectrum, DENSITY sets the refresh rate and phase randomisation, TEXTURE quantises it. GATE glitches it.",
        "Oliverb (Parasites reverb): POSITION is pre-delay, SIZE room size, DENSITY decay, TEXTURE a filter, PITCH shifts the reverb. STEREO SPREAD = diffusion, FEEDBACK = modulation rate, REVERB = modulation depth. FREEZE holds the tail.",
        "Resonestor (resonator bank): CAPTURE strikes it. PITCH tunes it, SIZE picks the chord, DENSITY is the feedback/decay, TEXTURE the damping or narrowness, POSITION shapes the burst. DRY/WET = distortion, FEEDBACK = harmonicity, REVERB = spread, STEREO SPREAD = stereo/separation.",
        "Beat repeat (Kammerl): CAPTURE starts a slice. DRY/WET = chance a slice fires, STEREO SPREAD = clock divider, FEEDBACK = playback pattern, POSITION/SIZE set the loop, DENSITY scales it, TEXTURE moves the slice, REVERB = slice feedback.",
        "Spectral clouds: POSITION is how many bands survive (all muted at 0), SIZE the band spacing, DENSITY how smoothly bands change, TEXTURE randomises phase, STEREO SPREAD = how often bands re-roll. CAPTURE re-rolls them now."
    };
    return text[juce::jlimit (0, 7, mode)];
}

// The note about layers (same words as before 0.6.0).
const char* DuplicatusPanel::aboutText()
{
    return "Pick a layer, press RECORD (it clears the layer and records until it is full; press again to stop early; RECORD can be automated). "
           "SAVE WAV writes the layer to a WAV file and links the layer to it; LOAD WAV puts a WAV file into the layer (any sample rate, mono or stereo; longer files are cut). "
           "Presets and projects remember the links, not the audio: the files are found again by name or, if they were moved, by looking through the FOLDER... home folder. "
           "A layer marked 'unsaved' has no file, so it will not come back with a preset. Changing Quality, Buffer Length or Engine Rate reloads linked layers from their files and empties the others. "
           "SWITCH TIME: Instant = a very short swap; higher = fade out, swap, fade in. Layers play in Granular, Pitch shifter / time stretch, Looping delay and Beat repeat, held like FREEZE.";
}

// The text broken into lines at word ends, no wider than `width` units.
std::vector<juce::String> DuplicatusPanel::wrapTo (const juce::String& t, float width)
{
    std::vector<juce::String> lines;
    juce::String cur;
    for (const auto& word : juce::StringArray::fromTokens (t, " ", ""))
    {
        const juce::String trial = cur.isEmpty() ? word : cur + " " + word;
        if (cur.isNotEmpty() && widthOf (trial, plainFont()) > width) { lines.push_back (cur); cur = word; }
        else cur = trial;
    }
    if (cur.isNotEmpty()) lines.push_back (cur);
    return lines;
}

std::vector<juce::String> DuplicatusPanel::wrapNote (const juce::String& t) { return wrapTo (t, kNoteW); }

juce::String DuplicatusPanel::clipEnd (const juce::String& s, const juce::Font& f, float width)
{
    if (widthOf (s, f) <= width) return s;
    juce::String t = s;
    while (t.isNotEmpty() && widthOf (t + "...", f) > width) t = t.dropLastCharacters (1);
    return t + "...";
}

juce::String DuplicatusPanel::clipStart (const juce::String& s, const juce::Font& f, float width)
{
    if (widthOf (s, f) <= width) return s;
    juce::String t = s;
    while (t.isNotEmpty() && widthOf ("..." + t, f) > width) t = t.substring (1);
    return "..." + t;
}

// The line under the layer switch: what the selected layer is doing (the same words as before 0.6.0).
juce::String DuplicatusPanel::statusText (int layer, int mode, bool loaded, int state)
{
    if (layer == 0) return "Live: the always-recording buffer (no layer is playing).";
    const juce::String name = "Layer " + juce::String (layer);
    if (! SuperParasitesEngine::modeUsesLayers (mode))
        return name + " is kept safe; this mode works on the live input. Layers play in Granular, Pitch shifter / time stretch, Looping delay and Beat repeat.";
    if (! loaded) return name + ": switching...";
    return state == SuperParasitesEngine::LayerRecording ? name + ": recording..."
         : state == SuperParasitesEngine::LayerFilled    ? name + ": playing"
                                                         : name + ": empty - press RECORD, or LOAD WAV";
}

// The recording-buffer frame's title: says which recording the picture shows.
juce::String DuplicatusPanel::bufferTitle (int layer, int mode, bool loaded)
{
    const juce::String head = juce::String::fromUTF8 ("RECORDING BUFFER  \xc2\xb7  ");
    if (layer == 0 || ! SuperParasitesEngine::modeUsesLayers (mode)) return head + "LIVE INPUT";
    return head + "LAYER " + juce::String (layer) + (loaded ? "" : " (SWITCHING...)");
}

int DuplicatusPanel::planFlowCrossings (const FlowEnds& e, bool* hopDrawn)
{
    const Plan p = makePlan (e);
    if (hopDrawn != nullptr) *hopDrawn = p.crossings > 0;
    return p.crossings;
}

// ================================================================================================ panel

DuplicatusPanel::DuplicatusPanel (SuperParasitesAudioProcessor& p) : proc (p)
{
    setLookAndFeel (&lnf);
    proc.waveformViewerOpened();           // from now on the audio thread keeps the picture up to date

    // The fixed artwork, drawn once into a stored picture
    backdrop.setBounds (0, 0, panelW, panelH);
    backdrop.setInterceptsMouseClicks (false, false);
    backdrop.setBufferedToImage (true);
    addAndMakeVisible (backdrop);

    for (int i = 0; i < kNumKnobs; ++i)
    {
        knobs.push_back (std::make_unique<AnmKnob> (proc.apvts, kKnobs[i].id));
        auto& k = *knobs.back();
        k.setBounds (juce::roundToInt (kKnobs[i].x - kRing), juce::roundToInt (kKnobs[i].y - kRing), 62, 62);
        k.setComponentID (kKnobs[i].id);
        k.textFromValueFunction = [this, i] (double v) { return valueTextFor (i, v); };   // also the drag bubble
        addAndMakeVisible (k);
    }

    for (const auto& s : segSpecs())
    {
        auto* prm = dynamic_cast<juce::RangedAudioParameter*> (proc.apvts.getParameter (s.id));
        jassert (prm != nullptr);
        segments.push_back (std::make_unique<AnmSegments> (*prm, labelsFor (s.id), s.kind, s.spacing));
        auto& sg = *segments.back();
        sg.setBounds (s.r);
        sg.setComponentID (s.id);
        addAndMakeVisible (sg);
    }

    // Capture: the module's CAPTURE button / input (MIDI note-ons also fire it); not a parameter
    capture = std::make_unique<AnmButton> ("capture", "CAPTURE", true);
    capture->setBounds (performX()[1], (int) kPerformY, juce::roundToInt (AnmSegments::naturalWidth ("CAPTURE", Kind::Round)), 34);
    capture->setComponentID ("capture");
    capture->onPress = [this] { proc.requestCapture(); capture->flash(); };
    addAndMakeVisible (*capture);

    // Clear, Save WAV, Load WAV and Folder: not parameters
    auto makeButton = [this] (const ButtonSpec& b)
    {
        auto btn = std::make_unique<AnmButton> (b.id, b.text, false);
        btn->setBounds (b.r);
        btn->setComponentID (b.id);
        addAndMakeVisible (*btn);
        return btn;
    };
    clearButton = makeButton (kButtons[0]);  saveButton = makeButton (kButtons[1]);
    loadButton  = makeButton (kButtons[2]);  homeButton = makeButton (kButtons[3]);
    clearButton->onPress = [this] { proc.requestClearLayer(); };
    saveButton->onPress  = [this] { startSave(); };
    loadButton->onPress  = [this] { startLoad(); };
    homeButton->onPress  = [this] { chooseHome(); };

    updateTexts();
    updateLayerTexts();
    startTimerHz (30);
}

DuplicatusPanel::~DuplicatusPanel()
{
    stopTimer();
    proc.waveformViewerClosed();
    setLookAndFeel (nullptr);
}

void DuplicatusPanel::readPicture()
{
    if (useInjected) snap = injected;
    else proc.waveform().read (snap);
    haveSnap = true;
}

juce::String DuplicatusPanel::valueTextFor (int i, double v) const
{
    auto raw = [this] (const char* id) { return proc.apvts.getRawParameterValue (id)->load(); };
    const juce::String id (kKnobs[i].id);
    if (std::abs (v) < 0.005) v = 0.0;                    // never show "-0.00"
    if (id == "pitch")
    {
        // The knob is the module's detented pitch knob (0..1); the text is the semitones it gives. With Pitch Snap on, it shows
        // the note that actually plays (the snapped whole-semitone value).
        const float st = SuperParasitesEngine::pitchPotToSemitones ((float) v);
        const int mode = (int) raw ("pitch_snap");
        if (mode == SuperParasitesEngine::SnapOff) return std::abs (st) < 0.05f ? juce::String ("0.0") : juce::String (st, 1);
        const int n = (int) std::lround (SuperParasitesEngine::snapPitch (st, mode));
        return n > 0 ? "+" + juce::String (n) : juce::String (n);
    }
    if (id == "output_level") return (v >= 0.0 ? "+" : "") + juce::String (v, 2) + " dB";
    if (id == "switch_time" || id == "layer_b_pan")       // the parameter's own text: "Instant", "200 ms", "Centre", "30% L"
        if (auto* prm = proc.apvts.getParameter (id))
            return prm->getText (prm->convertTo0to1 ((float) v), 20);
    return juce::String (v, 2);
}

juce::Array<juce::Rectangle<int>> DuplicatusPanel::liveAreas()
{
    juce::Array<juce::Rectangle<int>> a;
    a.add ({ 0, 46, 680, 134 });                            // [0] the recording buffer picture, its title and the moving ends of the two lines
    a.add ({ 913, 50, 224, 168 });                          // [1] the note about the selected mode (redrawn only when the mode changes)
    a.add ({ 24, 638, 635, 38 });                           // [2] the layer status (redrawn only when its text changes)
    a.add ({ 24, 680, 635, 66 });                           // [3] the six layer lines (only when a line changes)
    a.add ({ 919, 478, 212, 92 });                          // [4] the home folder and the message (only when they change)
    for (const auto& k : kKnobs)
        a.add ({ juce::roundToInt (k.x) - 40, juce::roundToInt (k.y) + 55, 80, 17 });   // [5..] the value under each knob
    return a;
}

void DuplicatusPanel::updateTexts()
{
    const auto areas = liveAreas();
    const int mode = currentMode();
    if (mode != shownMode) { shownMode = mode; noteLines = wrapNote (modeNote (mode)); repaint (areas[1]); }
    for (int i = 0; i < kNumKnobs; ++i)
    {
        const auto s = valueTextFor (i, (double) proc.apvts.getRawParameterValue (kKnobs[i].id)->load());
        if (s != values[(size_t) i])
        {
            values[(size_t) i] = s;
            repaint (areas[(size_t) i + 5]);
        }
    }
}

// The layer status, the six layer lines, the home folder and the message; and which of the layer buttons can be used.
void DuplicatusPanel::updateLayerTexts()
{
    const auto areas = liveAreas();
    const int layer = (int) proc.apvts.getRawParameterValue ("layer")->load();
    const int mode = currentMode();
    const bool usesLayers = SuperParasitesEngine::modeUsesLayers (mode);
    const bool recordingNow = proc.anyLayerRecording();
    auto& lib = proc.layerLibrary();

    // the status line under the layer switch
    const bool loaded = proc.loadedLayer() == layer;
    const int state = layer > 0 ? (int) proc.layerStatus (layer).state : 0;
    const auto st = statusText (layer, mode, loaded, state);
    if (st != status || selectedLayer != layer)
    {
        status = st;
        statusLines = wrapTo (status, kStatusW);
        repaint (areas[2]);
    }

    // one line per layer: length, and the file it is linked to (or "unsaved")
    bool linesChanged = selectedLayer != layer;
    selectedLayer = layer;
    for (int i = 1; i <= SuperParasitesEngine::kNumLayers; ++i)
    {
        const auto s = proc.layerStatus (i);
        const auto li = lib.info (i);
        juce::String t = juce::String (i) + "   ";
        int tone = 0;
        if (s.state == SuperParasitesEngine::LayerRecording) { t << "recording..."; tone = 2; }
        else if (s.state == SuperParasitesEngine::LayerFilled) t << juce::String (s.seconds, 1) << " s";
        else { t << "empty"; tone = 1; }
        if (li.status == LayerLibrary::Missing || li.status == LayerLibrary::Failed) { t << "   " << juce::String::fromUTF8 (li.message.c_str()); tone = 0; }
        else if (li.status == LayerLibrary::Waiting || li.status == LayerLibrary::Working) { t << "   " << juce::String::fromUTF8 (li.message.c_str()); tone = 2; }
        else if (li.bound) t << "   " << juce::String::fromUTF8 (li.fileName.c_str()) << (li.status == LayerLibrary::Changed ? "  (file changed)" : "");
        else if (li.unsaved) { t << "   unsaved"; tone = 0; }
        if (t != layerLines[(size_t) i - 1] || tone != layerTone[(size_t) i - 1]) { layerLines[(size_t) i - 1] = t; layerTone[(size_t) i - 1] = tone; linesChanged = true; }
    }
    if (linesChanged) repaint (areas[3]);

    // the home folder, and the message that lasts about nine seconds
    auto shown = proc.getHomeFolder().getFullPathName();
    const auto userHome = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getFullPathName();
    if (shown.startsWith (userHome)) shown = "~" + shown.substring (userHome.length());
    bool homeChanged = false;
    if (shown != homeShown) { homeShown = shown; homeChanged = true; }
    if (messageTicks > 0 && --messageTicks == 0) { message = {}; homeChanged = true; }
    if (homeChanged) repaint (areas[4]);

    // which buttons can be used (the same rules as before 0.6.0); the others are drawn dimmed
    auto use = [] (juce::Component* c, bool on) { if (c->isEnabled() != on) { c->setEnabled (on); } c->setAlpha (on ? 1.0f : dimAlpha); };
    for (auto& sg : segments)
        if (sg->getComponentID() == "record") use (sg.get(), layer > 0 && usesLayers);
    use (clearButton.get(), layer > 0);
    use (saveButton.get(), layer > 0 && proc.layerStatus (juce::jmax (1, layer)).state == SuperParasitesEngine::LayerFilled);
    use (loadButton.get(), layer > 0 && ! recordingNow && proc.layerFormat().valid);
}

void DuplicatusPanel::showMessage (const juce::String& text)
{
    message = text;
    messageTicks = 270;     // about 9 seconds
    repaint (liveAreas()[4]);
}

void DuplicatusPanel::timerCallback()
{
    readPicture();
    updateTexts();
    updateLayerTexts();
    capture->tick();
    repaint (liveAreas()[0]);
}

void DuplicatusPanel::startSave()
{
    const int layer = (int) proc.apvts.getRawParameterValue ("layer")->load();
    if (layer < 1) return;
    const auto home = proc.getHomeFolder();
    home.createDirectory();
    chooser = std::make_unique<juce::FileChooser> ("Save layer " + juce::String (layer) + " as a WAV file (the layer is then linked to it)",
                                                   home.getChildFile (juce::String::fromUTF8 (proc.layerLibrary().suggestedFileName (layer).c_str())), "*.wav");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                              | juce::FileBrowserComponent::warnAboutOverwriting,
                          [this, layer] (const juce::FileChooser& fc)
    {
        auto f = fc.getResult();
        if (f == juce::File()) return;                         // cancelled
        if (! f.hasFileExtension ("wav")) f = f.withFileExtension ("wav");
        std::string why;
        if (! proc.layerLibrary().saveLayer (layer, f.getFullPathName().toStdString(), why)) showMessage (juce::String::fromUTF8 (why.c_str()));
        else showMessage ("Saving " + f.getFileName() + "...");
    });
}

void DuplicatusPanel::startLoad()
{
    const int layer = (int) proc.apvts.getRawParameterValue ("layer")->load();
    if (layer < 1) return;
    chooser = std::make_unique<juce::FileChooser> ("Load a WAV file into layer " + juce::String (layer) + " (the layer is then linked to it)", proc.getHomeFolder(), "*.wav");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                          [this, layer] (const juce::FileChooser& fc)
    {
        const auto f = fc.getResult();
        if (f == juce::File()) return;                         // cancelled
        std::string why;
        if (! proc.layerLibrary().loadLayer (layer, f.getFullPathName().toStdString(), why)) showMessage (juce::String::fromUTF8 (why.c_str()));
        else showMessage ("Loading " + f.getFileName() + "...");
    });
}

void DuplicatusPanel::chooseHome()
{
    chooser = std::make_unique<juce::FileChooser> ("Choose the home folder for layer files (saved layers go here by default; "
                                                   "moved files are searched for here)", proc.getHomeFolder(), "");
    chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                          [this] (const juce::FileChooser& fc)
    {
        const auto d = fc.getResult();
        if (d == juce::File() || ! d.isDirectory()) return;
        proc.setHomeFolder (d);
        showMessage ("Home folder set.");
    });
}

DuplicatusPanel::FlowEnds DuplicatusPanel::getFlowEnds() const
{
    FlowEnds e;
    if (override_)
    {
        e.position = e.size = true;
        e.positionX = overridePos;
        e.sizeX = overrideSize;
        return e;
    }
    if (! haveSnap || snap.hidden != 0 || snap.ringFrames <= 0) return e;
    const float ring = (float) snap.ringFrames;
    auto xOf = [&] (float back) { return kInX + snap.columnOfBack (back, (int) kInW); };
    auto keep = [] (float x) { return juce::jlimit (kInX + 1.0f, kInX + kInW - 1.0f, x); };
    if (snap.hasMarker)
    {
        e.position = true;
        e.positionX = keep (xOf (juce::jlimit (0.0f, ring, snap.markerBack)));
    }
    if (snap.hasBand)
    {
        const float far = juce::jmin (snap.bandFar, ring), len = juce::jlimit (0.0f, ring, snap.bandLen);
        e.size = true;
        e.sizeX = keep ((xOf (far) + xOf (juce::jmax (far - len, 0.0f))) * 0.5f);     // the middle of the shaded band
    }
    return e;
}

std::vector<DupFitItem> DuplicatusPanel::fitItems()
{
    std::vector<DupFitItem> v;
    for (const auto& f : kFrames)
    {
        if (juce::String (f.title).isEmpty()) continue;
        const float x0 = f.titleX >= 0.0f ? f.titleX : f.x + 18.0f;
        v.push_back ({ juce::String ("frame title ") + f.title, juce::String::fromUTF8 (f.title), capsFont(), x0, f.x + f.w - 18.0f });
    }
    // the recording buffer's live title, in every state it can show
    for (int layer = 0; layer <= 6; ++layer)
        for (bool loaded : { true, false })
            v.push_back ({ juce::String ("buffer title, layer ") + juce::String (layer) + (loaded ? "" : " switching"),
                           bufferTitle (layer, 0, loaded), capsFont(), kFrames[0].x + 18.0f, kFrames[0].x + kFrames[0].w - 18.0f });
    auto frameOf = [] (float x, float y) -> const Frame&
    {
        for (const auto& f : kFrames)
            if (x >= f.x && x <= f.x + f.w && y >= f.y && y <= f.y + f.h) return f;
        return kFrames[0];
    };
    for (const auto& k : kKnobs)
    {
        const auto& f = frameOf (k.x, k.y);
        v.push_back ({ juce::String ("knob label ") + k.label, k.label, knobFont(), f.x + 8.0f, f.x + f.w - 8.0f });
        v.push_back ({ juce::String ("value room ") + k.id, "-48.00", font (11.0f), k.x - 40.0f, k.x + 40.0f });
    }
    v.push_back ({ "value room output_level", "+24.00 dB", font (11.0f), 520.0f - 40.0f, 520.0f + 40.0f });
    v.push_back ({ "value room pitch (snapped)", "+24", font (11.0f), 423.0f - 40.0f, 423.0f + 40.0f });
    v.push_back ({ "value room switch_time", "1999 ms", font (11.0f), 968.0f - 40.0f, 968.0f + 40.0f });
    v.push_back ({ "value room layer_b_pan", "100% R", font (11.0f), 976.0f - 40.0f, 976.0f + 40.0f });
    for (const auto& r : kRows)
        v.push_back ({ juce::String ("row title ") + r.text, r.text, rowFont(), r.x, r.x + r.room });
    for (const auto& s : segSpecs())
    {
        const auto labels = labelsFor (s.id);
        const float x = (float) s.r.getX(), w = (float) s.r.getWidth();
        if (s.kind == Kind::List)
        {
            const auto& f = frameOf (x + 1.0f, (float) s.r.getY() + 1.0f);
            for (const auto& l : labels)
                v.push_back ({ juce::String ("list ") + s.id + ": " + l, l, font (11.0f, false, s.spacing), x + 18.0f, juce::jmin (x + w, f.x + f.w - 8.0f) });
        }
        else if (s.kind == Kind::Pill)
        {   // a chosen label has a lamp to its left (7 units and its radius), so each label needs its width plus that on both sides
            const float cw = w / (float) labels.size();
            for (int i = 0; i < labels.size(); ++i)
                v.push_back ({ juce::String ("pill ") + s.id + ": " + labels[i], labels[i], font (11.0f, false, s.spacing),
                               x + cw * (float) i + 12.0f, x + cw * (float) (i + 1) - 4.0f });
        }
        else if (s.kind == Kind::Round)
            v.push_back ({ juce::String ("button ") + s.id, labels[0], font (AnmDraw::labelSize, false, AnmDraw::labelSpacing),
                           x + 20.0f + AnmDraw::roundR + AnmDraw::roundTextGap, x + w });
        else
            v.push_back ({ juce::String ("option ") + s.id, labels[0], font (AnmDraw::labelSize, false, 1.3f), x + 17.0f, x + w });
    }
    v.push_back ({ "button capture", "CAPTURE", font (AnmDraw::labelSize, false, AnmDraw::labelSpacing),
                   (float) performX()[1] + 20.0f + AnmDraw::roundR + AnmDraw::roundTextGap,
                   (float) performX()[1] + AnmSegments::naturalWidth ("CAPTURE", Kind::Round) });
    for (const auto& b : kButtons)
        v.push_back ({ juce::String ("button ") + b.id, b.text, font (11.0f, false, 1.2f), (float) b.r.getX() + 10.0f, (float) b.r.getRight() - 10.0f });
    v.push_back ({ "footer", juce::String::fromUTF8 (footerText()), footFont(), 20.0f, (float) panelW - 20.0f });
    for (const char* tag : { "FROZEN: THE RECORDING IS HELD STILL", "BEAT REPEAT KEEPS RECORDING WHILE FREEZE IS ON", "POSITION / SIZE TAKE EFFECT AT THE NEXT SLICE",
                             "HELD: A LAYER PLAYS FROM ITS OWN RECORDING" })
        v.push_back ({ juce::String ("buffer tag ") + tag, tag, headFont(), 80.0f, 600.0f });
    return v;
}

// ------------------------------------------------------------------------------------------------ fixed artwork

void DuplicatusPanel::paintBackdrop (juce::Graphics& g)
{
    g.setColour (panel());
    g.fillRoundedRectangle (getLocalBounds().toFloat(), 12.0f);

    // Header: the title between two ornament lines
    textIn (g, titleString(), titleFont(), titleCentre, titleBaseline, goldText(), juce::Justification::centred);
    g.setColour (gold());
    g.fillRect (160.0f, 24.6f, ornamentLeftEnd - 160.0f, 0.8f);
    g.fillRect (ornamentRightStart, 24.6f, (float) panelW - 160.0f - ornamentRightStart, 0.8f);
    g.fillEllipse (158.2f, 23.2f, 3.6f, 3.6f);
    g.fillEllipse ((float) panelW - 161.8f, 23.2f, 3.6f, 3.6f);
    textAt (g, "PARTICLEDOTS", 22.0f, 29.0f, muted(), 11.0f, juce::Justification::centredLeft, false, 2.5f);

    // Section frames, each with its title set into the top line (the recording buffer's title is drawn live)
    for (const auto& f : kFrames)
    {
        g.setColour (gold());
        g.drawRoundedRectangle (f.x, f.y, f.w, f.h, 10.0f, 0.9f);
        const juce::String t = juce::String::fromUTF8 (f.title);
        if (t.isEmpty()) continue;
        const float tw = widthOf (t, capsFont());
        const float tx = f.titleX == -2.0f ? f.x + f.w * 0.5f - tw * 0.5f : f.titleX >= 0.0f ? f.titleX : f.x + 18.0f;
        g.setColour (panel());
        g.fillRect (tx - 6.0f, f.y - 5.0f, tw + 12.0f, 10.0f);
        textIn (g, t, capsFont(), tx, f.y + 4.0f, goldText(), juce::Justification::centredLeft);
    }

    // The picture's box and the fixed parts of the flow lines (each one true: see the README). Where a line ends on a
    // control or a section it ends in a node.
    g.setColour (gold().withAlpha (0.6f));
    g.drawRoundedRectangle (kWaveX + 0.5f, kWaveY + 0.5f, kWaveW - 1.0f, kWaveH - 1.0f, 5.0f, 0.6f);
    //  - Position and Size run up out of the Playback section to the recording buffer (their upper ends move: see paintFlowLines)
    for (int i : { 0, 1 })
    {
        stroke (g, run ({ { kKnobs[i].x, kKnobs[i].y - kRing }, { kKnobs[i].x, kPlayTop } }));
        node (g, kKnobs[i].x, kPlayTop);
    }
    //  - Pitch Snap acts on the Pitch knob: a bracket round its three choices, joined to the knob
    stroke (g, run ({ { 454.0f, 232.0f }, { 458.0f, 232.0f }, { 458.0f, 246.0f }, { 463.0f, 246.0f } }));
    stroke (g, run ({ { 463.0f, 217.0f }, { 463.0f, 275.0f } }));
    node (g, 463.0f, 246.0f);
    //  - the Limiter sits after Output Level
    stroke (g, run ({ { 551.0f, 388.0f }, { 576.0f, 388.0f } }));
    node (g, 576.0f, 388.0f);
    //  - Switch Style only matters when Switch Time is above 0: a bracket round its two choices, joined to the Switch Time knob
    stroke (g, run ({ { 999.0f, 285.0f }, { 1008.0f, 285.0f } }));
    stroke (g, run ({ { 1008.0f, 265.0f }, { 1008.0f, 305.0f } }));
    node (g, 1008.0f, 285.0f);
    //  - the layer chosen under Also Play, and its level and pan: the choice feeds both knobs
    stroke (g, run ({ { 891.0f, 629.0f }, { 891.0f, 640.0f } }));
    node (g, 891.0f, 629.0f);
    stroke (g, run ({ { 806.0f, 651.0f }, { 806.0f, 640.0f }, { 976.0f, 640.0f }, { 976.0f, 651.0f } }));
    node (g, 806.0f, 651.0f);
    node (g, 976.0f, 651.0f);

    // The knobs' range arcs (7:30 round to 4:30) with a dot at each end, and their labels
    for (const auto& k : kKnobs)
    {
        juce::Path arc;
        arc.addCentredArc (k.x, k.y, kRing, kRing, 0.0f, juce::degreesToRadians (-135.0f), juce::degreesToRadians (135.0f), true);
        g.setColour (gold());
        g.strokePath (arc, juce::PathStrokeType (0.9f));
        const float d = kRing * 0.70710678f;
        g.fillEllipse (k.x - d - 1.8f, k.y + d - 1.8f, 3.6f, 3.6f);
        g.fillEllipse (k.x + d - 1.8f, k.y + d - 1.8f, 3.6f, 3.6f);
        textIn (g, k.label, knobFont(), k.x, k.y + 52.0f, text(), juce::Justification::centred);
    }

    // Row titles
    for (const auto& r : kRows)
        textIn (g, r.text, rowFont(), r.x, r.y, goldText(), juce::Justification::centredLeft);

    // The note about layers
    {
        const auto lines = wrapTo (aboutText(), kAboutW);
        for (size_t i = 0; i < lines.size(); ++i)
            textRow (g, lines[i], plainFont(), kAboutX, kAboutY + kNoteLine * (float) i, muted());
    }

    {   // the footer is wider than the 600 units textIn draws in, so it gets the whole window width
        g.setColour (footer());
        g.setFont (footFont());
        g.drawText (juce::String::fromUTF8 (footerText()), juce::Rectangle<float> (0.0f, kFooterY - footFont().getAscent(), (float) panelW, footFont().getHeight()),
                    juce::Justification::centred, false);
    }
}

// ------------------------------------------------------------------------------------------------ live drawing

void DuplicatusPanel::paintBuffer (juce::Graphics& g)
{
    const int layer = (int) proc.apvts.getRawParameterValue ("layer")->load();
    const int mode = currentMode();
    const bool layerPlays = layer > 0 && SuperParasitesEngine::modeUsesLayers (mode);
    const bool layerHeld = layerPlays && proc.loadedLayer() == layer;

    {   // the frame's title says which recording the picture shows
        const juce::String t = bufferTitle (layer, mode, proc.loadedLayer() == layer);
        const auto& f = kFrames[0];
        const float tw = widthOf (t, capsFont());
        const float tx = f.x + f.w * 0.5f - tw * 0.5f;
        g.setColour (panel());
        g.fillRect (tx - 6.0f, f.y - 5.0f, tw + 12.0f, 10.0f);
        textIn (g, t, capsFont(), tx, f.y + 4.0f, goldText(), juce::Justification::centredLeft);
    }

    if (! haveSnap) return;
    const bool freezeOn = proc.apvts.getRawParameterValue ("freeze")->load() > 0.5f;
    const float midY = kWaveY + kWaveH * 0.5f;

    if (snap.hidden != 0)
    {   // a mode with nothing to point at: greyed out, with the reason
        g.setColour (muted());
        g.setFont (font (11.0f));
        g.drawFittedText (hiddenReason (snap.hidden), juce::Rectangle<int> ((int) kInX + 16, (int) kWaveY + 6, (int) kInW - 32, (int) kWaveH - 12),
                          juce::Justification::centred, 3);
        return;
    }

    if (snap.ringFrames <= 0) return;
    const int w = (int) kInW;
    const float ring = (float) snap.ringFrames;
    auto xOf = [&] (float back) { return kInX + snap.columnOfBack (back, w); };

    // the band (Size) and the slice outline, drawn first so the waveform stays readable on top
    auto drawSpan = [&] (float farBack, float len, bool outline)
    {
        len = juce::jlimit (0.0f, ring, len);
        auto one = [&] (float f, float l)
        {   // a stretch from `f` back to `f - l` back, clipped to the picture
            const float x0 = xOf (juce::jmin (f, ring)), x1 = xOf (juce::jmax (f - l, 0.0f));
            if (x1 <= x0) return;
            if (outline) { g.setColour (muted().withAlpha (0.7f)); g.drawRect (x0, kWaveY + 3.0f, x1 - x0, kWaveH - 6.0f, 1.0f); }
            else         { g.setColour (text().withAlpha (0.12f)); g.fillRect (x0, kWaveY + 2.0f, x1 - x0, kWaveH - 4.0f); }
        };
        one (farBack, len);
        if (farBack > ring) one (farBack - ring, juce::jmin (len, farBack - ring));       // the part that wrapped round to the newest end
    };
    if (snap.hasSlice) drawSpan (snap.sliceFar, snap.sliceLen, true);
    if (snap.hasBand)  drawSpan (snap.bandFar, snap.bandLen, false);

    // the waveform: loudest peak under each column, square-rooted so quiet sounds still show; one filled shape
    {
        std::vector<float> col ((size_t) w);
        snap.columns (w, col.data());
        const float half = kWaveH * 0.5f - 4.0f;
        juce::Path envelope;
        envelope.preallocateSpace (6 * w + 16);
        envelope.startNewSubPath (kInX, midY - 0.5f);
        for (int x = 0; x < w; ++x)
            envelope.lineTo (kInX + (float) x + 0.5f, midY - juce::jmax (std::sqrt (juce::jlimit (0.0f, 1.0f, col[(size_t) x])) * half, 0.5f));
        for (int x = w - 1; x >= 0; --x)
            envelope.lineTo (kInX + (float) x + 0.5f, midY + juce::jmax (std::sqrt (juce::jlimit (0.0f, 1.0f, col[(size_t) x])) * half, 0.5f));
        envelope.closeSubPath();
        g.setColour (text().withAlpha (snap.writing ? 0.34f : 0.22f));
        g.fillPath (envelope);
    }

    // the marker at the Position setting: a blue line with a lit lamp (the lamp colour means "chosen")
    if (snap.hasMarker)
    {
        const float x = xOf (juce::jlimit (0.0f, ring, snap.markerBack));
        g.setColour (lamp());
        g.fillRect (x - 0.75f, kWaveY + 14.0f, 1.5f, kWaveH - 16.0f);
        drawLamp (g, x, kWaveY + 12.0f, true, 3.2f);
        const juce::String t = "POSITION  " + juce::String (snap.seconds (juce::jlimit (0.0f, ring, snap.markerBack)), 2) + (snap.kind == 3 ? " S DELAY" : " S BACK");
        const float tw = widthOf (t, headFont());
        const bool left = x + 8.0f + tw > kInX + kInW - 4.0f;
        textIn (g, t, headFont(), left ? x - 8.0f : x + 8.0f, kWaveY + 16.0f, lampText(),
                left ? juce::Justification::centredRight : juce::Justification::centredLeft);
    }

    // the time scale under the picture, and whether the recording is moving or held
    textAt (g, "-" + juce::String (snap.seconds (ring), 1) + " S", 26.0f, 141.0f, muted(), 11.0f, juce::Justification::centredLeft, false, 1.0f);
    textAt (g, "NOW", 654.0f, 141.0f, muted(), 11.0f, juce::Justification::centredRight, false, 1.0f);
    if (layerHeld || (! snap.writing && freezeOn))
    {
        const juce::String t = layerHeld ? "HELD: A LAYER PLAYS FROM ITS OWN RECORDING" : "FROZEN: THE RECORDING IS HELD STILL";
        const float tw = widthOf (t, headFont());
        drawLamp (g, 340.0f - tw * 0.5f - 7.0f, 137.0f, true, 2.6f);
        textIn (g, t, headFont(), 340.0f + 5.0f, 141.0f, lampText(), juce::Justification::centred);
    }
    else if (mode == 6)   // Beat repeat
        textIn (g, freezeOn ? "BEAT REPEAT KEEPS RECORDING WHILE FREEZE IS ON" : "POSITION / SIZE TAKE EFFECT AT THE NEXT SLICE",
                headFont(), 340.0f, 141.0f, muted(), juce::Justification::centred);
}

void DuplicatusPanel::paintNote (juce::Graphics& g)
{
    if (! g.getClipBounds().intersects (liveAreas()[1])) return;       // not asked to redraw the note: nothing to do
    for (size_t i = 0; i < noteLines.size(); ++i)
        textIn (g, noteLines[i], plainFont(), kNoteX, kNoteY + kNoteLine * (float) i, muted(), juce::Justification::centredLeft);
}

// The layer status, the six layer lines, the home folder and the message.
void DuplicatusPanel::paintLayers (juce::Graphics& g)
{
    const auto clip = g.getClipBounds();
    const auto areas = liveAreas();
    if (clip.intersects (areas[2]))
        for (size_t i = 0; i < statusLines.size() && i < 2; ++i)
        {
            auto t = statusLines[i];
            if (i == 1 && statusLines.size() > 2) t = clipEnd (t + " ...", plainFont(), kStatusW);
            textRow (g, t, plainFont(), kStatusX, kStatusY + kNoteLine * (float) i, text());
        }
    if (clip.intersects (areas[3]))
        for (int i = 0; i < 6; ++i)
        {
            const float x = 32.0f + (float) (i / 3) * kLinesColW, y = kLinesY + (float) (i % 3) * kLinesStep;
            if (i + 1 == selectedLayer) drawLamp (g, x + 6.0f, y - 4.0f, true, 3.0f);
            const int tone = layerTone[(size_t) i];
            textIn (g, clipEnd (layerLines[(size_t) i], plainFont(), kLinesTextW), plainFont(), x + 17.0f, y,
                    tone == 2 ? lampText() : tone == 1 ? muted() : text(), juce::Justification::centredLeft);
        }
    if (clip.intersects (areas[4]))
    {
        textIn (g, clipStart (homeShown, plainFont(), kWavW), plainFont(), kWavX, kHomeTextY, muted(), juce::Justification::centredLeft);
        if (message.isNotEmpty())
        {
            const auto lines = wrapTo (message, kWavW);
            for (size_t i = 0; i < lines.size() && i < 3; ++i)
            {
                auto t = lines[i];
                if (i == 2 && lines.size() > 3) t = clipEnd (t + " ...", plainFont(), kWavW);
                textIn (g, clipEnd (t, plainFont(), kWavW), plainFont(), kWavX, kMessageY + kNoteLine * (float) i, lampText(), juce::Justification::centredLeft);
            }
        }
    }
}

void DuplicatusPanel::paintFlowLines (juce::Graphics& g)
{
    const Plan plan = makePlan (getFlowEnds());
    for (int i = 0; i < 2; ++i)
    {
        stroke (g, buildLine (plan.pts[i], plan.hops[i]));
        if (plan.present[i]) node (g, plan.endX[i], kBufferBottom);
    }
}

void DuplicatusPanel::paintOverChildren (juce::Graphics& g)
{
    paintBuffer (g);
    paintFlowLines (g);
    paintNote (g);
    paintLayers (g);

    // Values under the knobs
    for (int i = 0; i < kNumKnobs; ++i)
        textAt (g, values[(size_t) i], kKnobs[i].x, kKnobs[i].y + 67.0f, muted(), 11.0f);
}

// ================================================================================================ editor

SuperParasitesEditor::SuperParasitesEditor (SuperParasitesAudioProcessor& p) : juce::AudioProcessorEditor (p), panel (p)
{
    addAndMakeVisible (panel);
    panel.setBounds (0, 0, panelW, panelH);
    setResizable (false, false);
    setSize (panelW, panelH);
}

void SuperParasitesEditor::paint (juce::Graphics& g)
{
    g.fillAll (window());
}
