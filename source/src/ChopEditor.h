// ChopBloom - editor
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "ChopProcessor.h"
#include "../shared/LookAndFeel.h"

namespace cbui
{
// Editable colours, saved for every ChopBloom (not per project).
struct Theme
{
    enum Id { background = 0, stage, accentA, accentB, sample1, sample2, sample3, sample4, numColours };
    juce::Colour c[numColours] = { juce::Colour (0xff14112e), juce::Colour (0xff0b0a1f), juce::Colour (0xff3ee6ff), juce::Colour (0xffff4fc4),
                                   vbui::Pal::tone, vbui::Pal::dynamics, vbui::Pal::space, vbui::Pal::width };
    static const char* names[numColours];
    static constexpr int numPresets = 15;
    static const char* presetNames[numPresets];
    static Theme preset (int which);
    static Theme& current();
    static juce::File file();
    void load();
    bool save() const;
};

juce::Colour loopColour (int loop);
juce::Colour keyColour (int loop, int key);
juce::Colour padColour (int pad);
// colours worked out from the theme, so every theme reads well
float contrastRatio (juce::Colour a, juce::Colour b);   // WCAG contrast, 1..21
juce::Colour inkOn (juce::Colour surface);              // main text on a surface (at least 4.5:1)
juce::Colour dimOn (juce::Colour surface);              // quieter text that still has 4.5:1
juce::Colour controlColour();                           // buttons, boxes and knob centres
juce::Colour backgroundColour();
juce::Colour stageColour();
juce::Colour busColour (int bus);
juce::Colour stepColour (float t); // cyan to pink across the sequence

class LookAndFeel : public vbui::LookAndFeel
{
public:
    LookAndFeel();
    void applyTheme(); // menus, tooltips, boxes and text fields follow the theme
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int, int, int, int, juce::ComboBox&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
};

class Knob : public juce::Component
{
public:
    Knob (juce::AudioProcessorValueTreeState&, const char* id, const juce::String& title, juce::Colour, const juce::String& tip);
    void resized() override;
    void paint (juce::Graphics&) override;
    juce::Slider slider;
private:
    juce::String title;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
};

class WaveView : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit WaveView (ChopBloomProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseMagnify (const juce::MouseEvent&, float scale) override;
    void zoomBy (float factor, float atX); // >1 zooms in, around a point of the view
    void zoomFit() { viewStart = 0; viewSpan = 1; repaint(); if (onViewChanged) onViewChanged(); }
    void setViewCentre (double t) { viewStart = juce::jlimit (0.0, 1.0 - viewSpan, t - viewSpan * 0.5); repaint(); if (onViewChanged) onViewChanged(); }
    double getViewStart() const { return viewStart; }
    double getViewSpan() const { return viewSpan; }
    std::function<void()> onViewChanged;
    // Simple view (Serato-style): cues, playhead, grid
    int selectedCue = 0;
    int playhead = 0;          // sample of the original file
    bool gridEdit = false, frozen = false;
    std::function<void (int)> onPlayheadMoved;
    std::function<void (int)> onCueSelected;
    std::function<void (int)> onChopClicked; // 2.0: a chop clicked on the waveform
    void followPlayhead (int sample); // keeps the playhead in view (unless Freeze is on)
    bool isZoomed() const { return viewSpan < 0.999; }
    int highlightSlice = -1, highlightStep = 0;
    std::function<void (int)> onSliceClicked;
private:
    std::shared_ptr<const cb::Loop> current() const;
    float xOf (int sample, int length) const;
    int sampleAt (float x, int length) const;
    int markerNear (float x) const;
    bool isKeyEdge (int marker) const; // Zones: a marker where a key's chop starts or ends
    void paintCues (juce::Graphics&, juce::Rectangle<float> r, int len);
    bool cueMouseDown (const juce::MouseEvent&);
    int cueDrag = -1, cueWhat = 0, gridDragFrom = 0, gridOffsetFrom = 0;
    struct Chop { int slice, note, start, end, key; };
    std::vector<Chop> keyChops (const std::vector<int>& markers) const; // what each key plays
    ChopBloomProcessor& proc;
    std::vector<float> peaks;
    const void* peaksFor = nullptr;
    int peaksWidth = 0;
    double viewStart = 0, viewSpan = 1; // the part of the loop on screen, 0..1
    double peaksStart = -1, peaksSpan = -1;
    std::vector<int> dragMarkers;
    int dragIndex = -1, hoverMarker = -1;
    bool dragged = false;
};

// Loops as glowing orbs, their slices as dots, joined in the order the sequence plays them.
class Constellation : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit Constellation (ChopBloomProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hoverOrb = -1; repaint(); }
    int playing = -1, selectedStep = 0;
    std::function<void (int)> onOpen, onAdd, onMenu, onSelectSlot;
    std::function<bool (int, int)> onDot; // return true when the click was used (key assignment)
    juce::Point<float> orbCentre (int slot) const;
    float orbRadius() const { return getWidth() < 600 ? juce::jmin (getHeight() * 0.09f, 30.0f) : juce::jmin (getHeight() * 0.13f, 46.0f); }
    juce::Point<float> dotPos (int slot, int slice, int count) const;
private:
    int orbAt (juce::Point<float>) const;
    std::pair<int, int> dotAt (juce::Point<float>) const;
    ChopBloomProcessor& proc;
    int hoverOrb = -1;
};

class SeqStrip : public juce::Component
{
public:
    explicit SeqStrip (ChopBloomProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
    int selected = 0, playing = -1;
    std::function<void (int)> onSelect;
    std::function<void()> onChanged; // after a move, paste or menu edit
private:
    juce::Rectangle<float> cellBounds (int index, int length) const;
    int cellAt (juce::Point<float>, int length) const;
    int slotAt (float x, int length) const; // nearest cell, for drops
    void showStepMenu (int index);
    ChopBloomProcessor& proc;
    int dragFrom = -1, dropAt = -1, hover = -1;
    bool dragCopy = false;
    juce::Point<float> dragPos;
    bool hasClip = false;
    cb::Step clip;
};

// Simple view: the whole loop small, with its chops and a box for the part the big waveform shows
class OverviewView : public juce::Component
{
public:
    OverviewView (ChopBloomProcessor& p, WaveView& w) : proc (p), wave (w) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { mouseDrag (e); }
    void mouseDrag (const juce::MouseEvent& e) override { wave.setViewCentre ((e.position.x - 4.0) / juce::jmax (1.0, getWidth() - 8.0)); repaint(); }
private:
    ChopBloomProcessor& proc;
    WaveView& wave;
    std::vector<float> peaks;
    const void* peaksFor = nullptr;
};

// Simple view: one big pad per key of the selected sample, like Serato Sample's cue pads
class PadsView : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit PadsView (ChopBloomProcessor& p) : proc (p) {}
    std::function<int()> loopToShow; // 2.0: which loop's chops the pads show
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { if (pressed >= 0 && onPadUp) onPadUp (pressed); pressed = -1; repaint(); }
    int selected = 0;                       // the pad whose settings show
    std::array<bool, cb::numCues> picked {}; // Shift-click / Select All: settings change on all of them
    std::function<void (int, bool)> onPad;  // pad 0..15, shift held
    std::function<void (int)> onPadUp;
private:
    juce::Rectangle<float> padBounds (int k) const;
    ChopBloomProcessor& proc;
    int pressed = -1;
};

class KeyboardView : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit KeyboardView (ChopBloomProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void paintOverChildren (juce::Graphics&) override;
    static juce::String macKey (int note); // FL typing keyboard, Q = C5
    int litNote = -1;
    int assignNote = -1; // Zones: the key waiting for a slice
    int selectedNote = -1; // Zones: the key whose settings show under the keyboard
    std::function<void (int)> onAssignChanged;
    std::function<void (int)> onSelected;
private:
    int noteOf (int index) const;
    int numKeys() const;
    juce::Rectangle<float> keyBounds (int i, bool& black) const;
    int keyAt (juce::Point<float>) const;
    ChopBloomProcessor& proc;
};

class StepPanel : public juce::Component
{
public:
    explicit StepPanel (ChopBloomProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void setStepIndex (int i) { index = i; refresh(); }
    void refreshColours();
    void refresh();
private:
    void commit (const std::function<void (cb::Step&)>& change);
    ChopBloomProcessor& proc;
    int index = 0;
    cb::Step step;
    juce::ComboBox loopBox;
    juce::TextButton prevSlice { "<" }, nextSlice { ">" }, hear { "Play" }, onBtn { "On" }, lockBtn { "Lock" },
                     revBtn { "Reverse" }, splitBtn { "Split" };
    juce::TextButton ratchet[4], bus[3];
    juce::Slider pitch, fadeIn, fade, stepGate, stepVol;
    juce::Label sliceLabel;
};

class DragHandle : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit DragHandle (ChopBloomProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override { dragging = false; repaint(); }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    std::function<void (const juce::String&)> onProblem;
private:
    ChopBloomProcessor& proc;
    bool dragging = false;
};

class ColourPanel : public juce::Component, private juce::ChangeListener
{
public:
    ColourPanel();
    void paint (juce::Graphics&) override;
    void resized() override;
    std::function<void (const Theme& before)> onChanged;
    std::function<void()> onClose;
private:
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    void pick (int which);
    void set (const Theme& t);
    juce::TextButton swatches[Theme::numColours], resetBtn { "Reset" }, closeBtn { "Done" };
    juce::ComboBox presetBox;
    int editing = -1;
    juce::Component::SafePointer<juce::ColourSelector> selector;
};

class EditorContent : public juce::Component
{
public:
    explicit EditorContent (ChopBloomProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    void tick();
    void loadInto (int slot, const juce::File&);
    void showMessage (const juce::String&);
    int slotAt (juce::Point<int>) const;
    void showTab (int tab);
    void openLoopEditor (int slot);
    void closeLoopEditor();
    bool loadShare (const juce::File&);
    void refreshColours(); // labels, sliders and knob text follow the theme
    void showColours (bool show) { colourPanel.setVisible (show); if (show) colourPanel.toFront (false); }

private:
    void refreshPresetBox();
    void refreshRhythmBox();
    void refreshEditorHeader();
    void openSlotMenu (int slot, juce::Component* target);
    void chooseFileFor (int slot);
    void selectSlot (int slot);
    void selectStep (int i);
    void stepPreset (int delta);
    void updateVisibility();
    void afterPatternChange();
    void applyTheme (const Theme& before);

    void assignSlice (int loop, int slice); // Zones: put a slice on the chosen key

    ChopBloomProcessor& proc;
    int tab = 0;
    bool loopEditor = false;

    // top bar
    DragHandle dragHandle;
    juce::TextButton dragMenu { juce::String::fromUTF8 ("\xe2\x96\xbe") };
    juce::TextButton randomBtn { "RANDOMIZE" }, rndSamples { "Samples" }, rndSlices { "Slices" };
    juce::TextButton playBtn { "PLAY" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> playAtt;
    juce::Slider tempo;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> tempoAtt;
    juce::TextButton syncBtn { "SYNC" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> syncAtt;
    juce::Label hostTempo;
    juce::uint64 lastHeldLo = ~(juce::uint64) 0, lastHeldHi = ~(juce::uint64) 0;
    double shownHostBpm = -1;
    bool shownSynced = false;
    void updateTempoDisplay();
    juce::ComboBox guideBox, keyBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> guideAtt, keyTargetAtt;
    juce::Label songKey;
    Knob pitchKnob, volume;

    // stage
    Constellation stage;
    Knob gate, nudge, chance, tight, randPitch;
    juce::TextButton backBtn { "< Back" }, loopMenuBtn { "Loop options" }, zoomInBtn { "+" }, zoomOutBtn { "-" }, fitBtn { "Fit" };
    juce::Label loopTitle;
    WaveView wave;
    juce::ComboBox modeBox, gridBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> modeAtt, gridAtt;
    juce::Slider sens, count;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sensAtt, countAtt;
    juce::TextButton keyBtn { "KEY MATCH" }, drumBtn { "Drum" }, scaleBtn { "SCALE" }, sixBtn { "6 chops" }, everyBtn { "Chop every" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> keyAtt, drumAtt, scaleAtt;

    // bottom tabs
    juce::TextButton tabBtns[3];
    juce::TextButton prevRhythm { "<" }, nextRhythm { ">" }, sparkle { juce::String::fromUTF8 ("\xe2\x9c\xa6") }, rndClear { "Rnd / Clear" },
                     lockAll { "Lock all" }, unlockAll { "Unlock" };
    juce::ComboBox rhythmBox, lengthBox, feelBox;
    std::unique_ptr<juce::ParameterAttachment> lengthAtt;
    juce::TextButton shiftLeft, shiftRight;
    void fillRhythms();
    void stepRhythm (int dir);
    SeqStrip strip;
    StepPanel panel;
    KeyboardView keys;
    Knob swing, bits, rate, tone, crushLevel, feedback, verb, spaceLevel;
    juce::ComboBox timeBox, crushFxBox, spaceFxBox, masterFxBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> timeAtt, crushFxAtt, spaceFxAtt, masterFxAtt;
    juce::Slider crushFxAmt, spaceFxAmt, masterFxAmt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> crushFxAmtAtt, spaceFxAmtAtt, masterFxAmtAtt;

    // keyboard tab
    juce::ComboBox layoutBox, chopBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> layoutAtt, chopAtt;
    juce::TextButton resetKeysBtn { "Reset keys" }, monoBtn { "Mono" }, melodyBtn { "Melody" }, keyFxReset { "Reset key" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> monoAtt;
    juce::Label keyHint, keyFxLabel;
    juce::Slider keyVol, keyPitch, keyAtk, keyRel, keyFilt;
    juce::TextButton keyRev { "Reverse" }, viewBtn { "Advanced" }, autoBtn { "Autoset" }, useZonesBtn { "Use Zones keys" };
    // Simple view (Serato-style)
    juce::TextButton srcPlayBtn { "Play" }, freezeBtn { "Freeze" }, gridBtn { "Grid" }, bpmDown { "-" }, bpmUp { "+" },
                     x2Btn { "2x" }, halfBtn { "1/2" }, metroBtn { "Click" }, gridSave { "Save" }, gridCancel { "Cancel" },
                     holdBtn { "Hold" }, velBtn { "Velocity" }, quantBtn { "Quantize" }, selAllBtn { "Select all" },
                     pntBtn { "Pitch 'n Time" }, favBtn { "Favorite" }, delBtn { "Delete" }, lenBtn { "Length" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> holdAtt, velAtt, quantAtt;
    juce::Label timeLabel, bpmLabel, trackInfo;
    juce::ComboBox autoModeBox;
    int gridBackupOffset = 0; double gridBackupBpm = 0;
    void setGridEdit (bool on, bool keep);
    void cuePadsChanged();
    std::vector<int> pickedPads() const;
    OverviewView overview { proc, wave };
    PadsView pads { proc };
    void setSimple (bool on);
    void paintFooter (juce::Graphics&, juce::Colour bg);
    void layoutSimple();
    void selectPad (int k, bool shift = false);
    void refreshKeyFx();
public:
    void zoomWaveForTest() { wave.zoomBy (4.0f, wave.getWidth() * 0.3f); }
    void setSimpleForTest (bool on) { setSimple (on); }
private:
    void commitKeyFx();
    bool keyFxSelected (int& slot, int& key) const;
    // ---- 2.0: one screen
    juce::TextButton randomMenu { juce::String::fromUTF8 ("\xe2\x96\xbe") }, chopMenuBtn { "Chop: Auto" }, waveMoreBtn { "More" },
                     feelBtn { "Feel" }, seqMoreBtn { "More" }, keysBtn { "Keys: selected loop" };
    juce::Label padsHint;
    int padsLoop() const;          // the loop the keys and pads play
    int selectedChop = 0;          // the chop whose settings show in the Pads tab
    void selectChop (int chop, bool play);
    void openChopMenu();
    void openWaveMore();
    void openRandomMenu();
    void openSeqMore();
    void openFeel();
    void openKeysMenu();
    void updateChopLabel();

    // colours
    juce::TextButton colourBtn { "Colors" };
    ColourPanel colourPanel;

    // bottom bar
    juce::TextButton prevPreset { "<" }, nextPreset { ">" }, savePreset { "Save" }, shareBtn { "Share" },
                     undoBtn { "Undo" }, redoBtn { "Redo" }, clearAllBtn { "Clear All" };
    juce::TextButton presetBtn;
    juce::ComboBox filterBox;
    int userIndex = -1;
    void openPresetMenu();
    juce::Label message;

    int lastStep = -2, lastPatternVersion = -1, messageTicks = 0, lastNotice = 0, lastNote = -2, lastRhythm = -9, lastLayout = -1;
    double lastTarget = 0;
    float lastPos = -2;
    const cb::LoopSet* lastLoops = nullptr;
    juce::String shownPreset, shownKey;
    juce::Array<juce::File> userPresets, shareFiles;
};
} // namespace cbui

class ChopBloomEditor : public juce::AudioProcessorEditor, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    explicit ChopBloomEditor (ChopBloomProcessor&);
    ~ChopBloomEditor() override;
    void paint (juce::Graphics&) override {}
    void resized() override;
    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray&, int x, int y) override;
    cbui::EditorContent& getContent() { return content; }
    static constexpr int baseW = 1180, baseH = 720;
private:
    void timerCallback() override;
    ChopBloomProcessor& proc;
    cbui::LookAndFeel lnf;
    cbui::EditorContent content;
    juce::TooltipWindow tooltips { this, 600 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChopBloomEditor)
};
