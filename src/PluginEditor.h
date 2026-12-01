// The Duplicatus panel (the plug-in was called Unofficial SuperParasites Layers until version 0.6.0). Laid out at 1152 x 898
// units in the "gold sections" look of the Anamnesis plugin; there is no zoom menu. Only the look changed in 0.6.0: the
// controls are the same parameters as before, in the same order, with the same ranges.
//
// Drawing is split in two so the panel stays light to draw:
//   - the fixed artwork (frames, titles, labels, knob arcs, the fixed parts of the flow lines, the layers note) is a child
//     component drawn once into a stored picture (redrawn only when the window opens or the display scale changes);
//   - 30 times a second only the live areas are redrawn: the recording-buffer picture with its title, marker and band, the
//     moving ends of the two flow lines from Position and Size, the value texts under the knobs (only when one changed), the
//     note about the selected mode (only when the mode changed), the layer status and the six layer lines (only when their
//     text changed) and the home folder / message area.

#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <memory>
#include <vector>
#include "PluginProcessor.h"
#include "Controls.h"

// A text on the panel and the room it has (panel units, x only), for the check program.
struct DupFitItem
{
    juce::String what, text;
    juce::Font font;
    float x0, x1;
};

// Where a knob sits (panel units) and what it is, for the panel and the check program.
struct DupKnobSpec { const char* id; const char* label; float x, y; };

class DuplicatusPanel : public juce::Component, private juce::Timer
{
public:
    explicit DuplicatusPanel (SuperParasitesAudioProcessor&);
    ~DuplicatusPanel() override;

    void paintOverChildren (juce::Graphics&) override;

    // ---- for the check program ----
    juce::Component& getBackdrop() { return backdrop; }
    static juce::Array<juce::Rectangle<int>> liveAreas();      // the areas redrawn 30 times a second (panel units)
    static std::vector<DupFitItem> fitItems();                  // every text and the room it has
    static constexpr int kNumKnobs = 13;
    static const DupKnobSpec& knobSpec (int i);
    const juce::String& getValueText (int i) const { return values[(size_t) i]; }
    void refreshTexts() { readPicture(); updateTexts(); updateLayerTexts(); }       // what the 30-times-a-second timer does, without repainting
    static const char* hiddenReason (int hiddenCode);           // the text shown in place of the picture (codes 2, 3, 1)
    static const char* modeNote (int mode);                     // what the knobs do in each of the eight modes
    static std::vector<juce::String> wrapNote (const juce::String&);   // the mode note broken into the lines it is drawn in
    static std::vector<juce::String> wrapTo (const juce::String&, float width);
    static constexpr int kNoteMaxLines = 9;
    static constexpr int kAboutMaxLines = 4;
    static const char* aboutText();                             // the note about layers (bottom of the panel)
    static juce::String statusText (int layer, int mode, bool loaded, int state);    // the line under the layer switch
    static juce::String bufferTitle (int layer, int mode, bool loaded);              // the recording-buffer frame's title
    static juce::String clipEnd (const juce::String&, const juce::Font&, float width);     // ends in "..." when too wide
    static juce::String clipStart (const juce::String&, const juce::Font&, float width);   // starts with "..." when too wide
    // The layer lines and the home folder / message texts, as drawn.
    const std::array<juce::String, 6>& getLayerLines() const { return layerLines; }
    const juce::String& getStatusLine() const { return status; }
    const juce::String& getHomeText() const { return homeShown; }
    void showMessage (const juce::String& text);
    // The two flow lines from Position and Size: where each one ends on the recording buffer (panel x), and whether it
    // reaches it at all (it stops short when the mode has no marker / band).
    struct FlowEnds { bool position = false, size = false; float positionX = 0.0f, sizeX = 0.0f; };
    FlowEnds getFlowEnds() const;
    void setFlowOverride (bool on, float positionX, float sizeX) { override_ = on; overridePos = positionX; overrideSize = sizeX; }
    // How many times the two lines would cross, and how many were drawn with a hop (the lane order is chosen to avoid any).
    static int planFlowCrossings (const FlowEnds&, bool* hopDrawn = nullptr);
    // Shows a made-up picture instead of the processor's (the check feeds a test picture; it cannot rely on audio here).
    void injectPicture (const WaveformPicture::Snapshot& s) { injected = s; useInjected = true; readPicture(); }
    AnmButton& getCaptureButton() { return *capture; }
    static constexpr float kWaveX = 24.0f, kWaveY = 62.0f, kWaveW = 632.0f, kWaveH = 62.0f;   // the picture's box

private:
    struct Backdrop : public juce::Component
    {
        explicit Backdrop (DuplicatusPanel& p) : owner (p) {}
        void paint (juce::Graphics& g) override { owner.paintBackdrop (g); }
        DuplicatusPanel& owner;
    };

    void timerCallback() override;
    void readPicture();
    juce::String valueTextFor (int i, double v) const;
    void updateTexts();
    void updateLayerTexts();
    void paintBackdrop (juce::Graphics&);
    void paintBuffer (juce::Graphics&);
    void paintNote (juce::Graphics&);
    void paintLayers (juce::Graphics&);
    void paintFlowLines (juce::Graphics&);
    int currentMode() const { return (int) proc.apvts.getRawParameterValue ("mode")->load(); }
    void startSave();
    void startLoad();
    void chooseHome();

    SuperParasitesAudioProcessor& proc;
    AnmLookAndFeel lnf;
    Backdrop backdrop { *this };
    std::vector<std::unique_ptr<AnmKnob>> knobs;
    std::vector<std::unique_ptr<AnmSegments>> segments;
    std::unique_ptr<AnmButton> capture, clearButton, saveButton, loadButton, homeButton;
    std::unique_ptr<juce::FileChooser> chooser;
    WaveformPicture::Snapshot snap;
    bool haveSnap = false;
    bool useInjected = false;
    WaveformPicture::Snapshot injected;
    bool override_ = false;
    float overridePos = 0.0f, overrideSize = 0.0f;
    int shownMode = -1;
    std::vector<juce::String> noteLines;                          // the selected mode's note, already broken into lines
    std::array<juce::String, (size_t) kNumKnobs> values;
    // layer texts
    juce::String status;
    std::vector<juce::String> statusLines;
    std::array<juce::String, 6> layerLines;
    std::array<int, 6> layerTone {};                              // 0 = normal, 1 = quiet (empty), 2 = active (blue)
    int selectedLayer = 0;
    juce::String homeShown, message;
    int messageTicks = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DuplicatusPanel)
};

class SuperParasitesEditor : public juce::AudioProcessorEditor
{
public:
    explicit SuperParasitesEditor (SuperParasitesAudioProcessor&);
    void paint (juce::Graphics&) override;
    DuplicatusPanel& getPanel() { return panel; }

private:
    DuplicatusPanel panel;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SuperParasitesEditor)
};
