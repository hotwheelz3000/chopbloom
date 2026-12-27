// ChopBloom - audio processor
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <atomic>
#include "Engine.h"
#include "Presets.h"

namespace CbID
{
    static constexpr const char* sliceMode = "sliceMode";
    static constexpr const char* sens      = "sens";
    static constexpr const char* count     = "count";
    static constexpr const char* grid      = "grid";
    static constexpr const char* keyMatch  = "keyMatch";
    static constexpr const char* length    = "length";
    static constexpr const char* swing     = "swing";
    static constexpr const char* chance    = "chance";
    static constexpr const char* nudge     = "nudge";
    static constexpr const char* randPitch = "randPitch";
    static constexpr const char* tighten   = "tighten";   // shown as "Tight": trims the quiet before each hit
    static constexpr const char* gate      = "gate";
    static constexpr const char* pitch     = "pitch";
    static constexpr const char* guide     = "guide";
    static constexpr const char* keyTarget = "keyTarget";
    static constexpr const char* sync      = "sync";      // follow the DAW's tempo
    static constexpr const char* keyLayout = "keyLayout"; // 0 Classic, 1 Zones
    static constexpr const char* crushBits = "crushBits";
    static constexpr const char* crushRate = "crushRate";
    static constexpr const char* crushTone = "crushTone";
    static constexpr const char* crushLevel= "crushLevel";
    static constexpr const char* delayDiv  = "delayDiv";
    static constexpr const char* feedback  = "feedback";
    static constexpr const char* verb      = "verb";
    static constexpr const char* spaceLevel= "spaceLevel";
    static constexpr const char* volume    = "volume";
    static constexpr const char* bpm       = "bpm";
    static constexpr const char* play      = "play";
    static constexpr const char* chopLength= "chopLength"; // how long a key's chop plays
    static constexpr const char* monoKeys  = "monoKeys";   // a new key cuts off the last one
    static constexpr const char* cueHold   = "cueHold";    // Simple view: Hold (on) or Trigger (off)
    static constexpr const char* velocity  = "velocity";   // Simple view: key velocity sets the level
    static constexpr const char* quantize  = "quantize";   // Simple view: new cues snap to 1/8 beat
    static constexpr const char* sliceDrum = "sliceDrum"; // Transient / Loudness tuned for drum hits
    static constexpr const char* scaleLock = "scaleLock"; // Rnd Pitch stays in the song key
    static constexpr const char* crushFx   = "crushFx";
    static constexpr const char* crushFxAmt= "crushFxAmt";
    static constexpr const char* spaceFx   = "spaceFx";
    static constexpr const char* spaceFxAmt= "spaceFxAmt";
    static constexpr const char* masterFx  = "masterFx";
    static constexpr const char* masterFxAmt="masterFxAmt";
}

class ChopBloomProcessor : public juce::AudioProcessor,
                           private juce::AudioProcessorValueTreeState::Listener,
                           private juce::AsyncUpdater,
                           private juce::Timer
{
public:
    ChopBloomProcessor();
    ~ChopBloomProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "ChopBloom"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return cb::numFactoryPresets(); }
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---------------- loops (message thread)
    std::shared_ptr<const cb::LoopSet> getLoops() const { return std::atomic_load (&loopSet); }
    juce::String loadFile (int slot, const juce::File&); // empty on success, otherwise the problem
    void clearSlot (int slot);
    juce::StringArray reslice();            // returns the names of hand-edited loops it left alone
    void resliceLoop (int slot);            // back to automatic markers for one loop
    void setMarkers (int slot, std::vector<int> starts);
    void setStretch (int slot, bool on);
    void setKeyOverride (int slot, int key); // -1 auto, 0..11 major, 12..23 minor
    void setUserShift (int slot, int semitones);
    void setLoopBpm (int slot, double bpm);
    void setMute (int slot, bool on);
    void setSolo (int slot, bool on);
    double targetBpm() const;
    bool waitForRenders (int timeoutMs);     // message thread: finish pending stretches now
    bool rendersPending() const;
    juce::String sliceNotice;                // set when a slicing change skipped edited loops
    std::atomic<int> sliceNoticeVersion { 0 };
    void splitSlice (int slot, int slice);
    void audition (int loop, int slice, int endSlice = -1); // endSlice: hear a whole key chop
    void sixEvenChops (int slot);            // Zones: 6 equal chops, one per key
    void chopEvery (int slot, double beats); // markers every so many beats of the loop
    void setKeyFx (int slot, int key, const cb::KeyFx&);
    void setChopFx (int slot, int chop, const cb::KeyFx&, const juce::String& undoTag = {});
    void setLoopVolume (int slot, float db);
    std::atomic<int> keysLoop { 4 }; // which loop the keys play: 0..3, 4 = the selected one
    int chopEveryPending = 0;
    // ---- Simple view (Serato-style cues)
    void setCue (int slot, int pad, const cb::Cue&, const juce::String& undoTag = {});
    void setCues (int slot, const std::array<cb::Cue, cb::numCues>&);
    enum AutosetMode { autoHits = 0, autoDrums, autoSlice, autoRandom };
    void autoset (int slot, int mode);            // fills the pads that aren't favourites
    void ensureCues (int slot);                   // a loop with no cues yet gets them from Autoset
    int snapToGrid (int slot, int sample) const;  // Quantize: nearest 1/8 beat on the loop's grid
    void setGrid (int slot, int offset, double bpm);
    void playSource (int slot, int fromSample) { srcFrom = fromSample; srcLoop = slot; }
    void stopSource() { srcStop = true; }
    bool isSourcePlaying() const { return sourcePosUi.load() >= 0.0f; }
    std::atomic<float> sourcePosUi { -1.0f };
    std::atomic<bool> metronomeOn { false };
    std::atomic<bool> simplePadsOn { true };
    std::atomic<int> padLoop { 0 };
    std::atomic<int> padOn { -1 }, padOff { -1 }; // a pad clicked on screen, played like a key
    std::atomic<int> melodyNote { -1 };      // Melody mode source key, -1 = off
    juce::AudioFormatManager formats;

    // ---------------- pattern (message thread)
    cb::Pattern getPattern() const;
    void setPattern (const cb::Pattern&);
    void setStep (int index, const cb::Step&);
    void moveStep (int from, int to, bool copy); // drag in the sequence: move shifts the steps between, copy overwrites
    void shiftPattern (int dir);
    void deleteStep (int index);                 // the steps after slide left, the beat gets one step shorter
    void removeEmptySteps();                     // takes out every off step and closes the gaps
    void setListLength (int choice);             // pick a length from the list (drops a custom length)
    int stepCount() const { return currentParams().length; }                 // slide the whole beat one step (-1 left, +1 right), wrapping round

    enum RandomWhat { rndAll = 0, rndRhythm, rndSlices, rndSamples, rndPitch, rndRatchets };
    enum ClearWhat { clrPitch = 0, clrRatchets, clrFades, clrBuses, clrReverse, clrAllOn };
    void shuffle() { randomize (rndAll); }
    void randomize (int what);
    void clearPart (int what);
    void applyRhythm (int index);           // pattern library entry, keeps slice choices
    int currentRhythm = -1;
    void inOrder();
    void setAllLocks (bool locked);
    void clearAll();                        // removes every loop and resets the sequence
    bool undo();
    bool redo();
    bool canUndo() const { return ! undoStack.empty(); }
    bool canRedo() const { return ! redoStack.empty(); }
    juce::String songKey() const;           // e.g. "D min", after Key Match and Pitch
    int songKeyIndex() const;               // 0..11 major, 12..23 minor, -1 none
    std::atomic<int> songKeyCache { -1 };   // for the audio thread
    float globalShift() const;
    std::atomic<int> patternVersion { 0 };

    // ---------------- presets
    void applyFactoryPreset (int index);
    static juce::File getUserPresetFolder();
    juce::Array<juce::File> getUserPresets() const;
    bool saveUserPreset (const juce::String& name);
    bool loadUserPreset (const juce::File&);
    juce::String currentPresetName { "Init" };
    juce::File saveShareFile (const juce::String& name, juce::String& problem);
    bool loadShareFile (const juce::File&);
    juce::ValueTree captureState (bool includeLoops);            // includeLoops: with audio (projects, share files)
    void restoreState (const juce::ValueTree&, bool includeLoops); // false: settings only (presets)
    static juce::File getShareFolder();
    void applyPatternLayout (const cb::FactoryPreset&);

    // ---------------- export
    juce::File renderToFile (int bars, juce::String& problem);
    juce::AudioBuffer<float> renderBuffer (int bars, juce::String& problem); // exactly what gets dragged
    bool togglePreview (juce::String& problem); // play the dragged file once (true = started)
    bool isPreviewing() const { return std::atomic_load (&previewBuffer) != nullptr; }
    bool simpleView = false;                     // 1.6-1.7 only; 2.0 has one screen
    static juce::File getRenderFolder();
    int dragBars = 8;
    bool dragTail = false; // false: exact length, tails wrap to the start so the file loops cleanly

    // ---------------- UI feedback
    std::atomic<int> uiStep { -1 }, uiLoop { -1 }, uiNote { -1 };
    std::atomic<float> uiPos { -1.0f };
    std::atomic<double> hostBpm { 0.0 };
    std::atomic<juce::uint64> heldLow { 0 }, heldHigh { 0 }; // MIDI notes held now, for the light-up
    bool isNoteHeld (int note) const
    {
        if (note < 0 || note > 127) return false;
        return ((note < 64 ? heldLow.load() : heldHigh.load()) >> (note & 63)) & 1u;
    }
    bool isSynced() const;    // in a DAW with SYNC on: tempo follows the DAW
    bool isSliceHeld (int loop, int slice) const; // a held MIDI key is playing this slice
    int keyLayout() const;
    void setKeySlice (int slot, int key, int slice); // Zones layout: put a slice on a key (-1 = automatic)
    void resetKeySlices (int slot);
    bool inHost() const { return wrapperType != wrapperType_Standalone; }
    int editorWidth = 1180, editorHeight = 720;
    int selectedSlot = 0;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

private:
    void parameterChanged (const juce::String&, float) override;
    void handleAsyncUpdate() override;
    void publish (std::shared_ptr<cb::LoopSet> set);
    void sliceLoop (cb::Loop&) const;
    std::shared_ptr<cb::Loop> makeLoop (juce::AudioBuffer<float> audio, double rate, const juce::String& name) const;
    void changeLoop (int slot, const std::function<void (cb::Loop&)>& change);
    void timerCallback() override;
    void requestRenders();
    void collectRenders();

    struct RenderJob
    {
        int slot = 0;
        std::shared_ptr<const juce::AudioBuffer<float>> original;
        double rate = 44100, ratio = 1;
        float shift = 0;
        std::shared_ptr<const juce::AudioBuffer<float>> result;
    };
    class RenderThread : public juce::Thread
    {
    public:
        RenderThread() : juce::Thread ("ChopBloom stretch") {}
        void run() override;
        void add (RenderJob);
        std::vector<RenderJob> takeResults();
        bool busy() const;
    private:
        mutable std::mutex lock;
        std::vector<RenderJob> queue, done;
        std::atomic<bool> working { false };
        juce::WaitableEvent wake;
    };
    RenderThread renderer;
    std::array<std::pair<double, float>, cb::maxLoops> requested {};
    std::array<const void*, cb::maxLoops> requestedFor {};
    double lastTarget = 0, pendingTarget = 0;
    int stableTicks = 0;
    void clampPattern (cb::Pattern&, const cb::LoopSet&) const;
    void setPatternInternal (const cb::Pattern&, bool recordUndo);
    void randomizeInto (cb::Pattern&, juce::Random&, int what) const;
    // one undo list for sequence edits and chop edits: an entry with loops holds the chops as they were
    struct UndoEntry { cb::Pattern pattern; std::shared_ptr<const cb::LoopSet> loops; };
    std::vector<UndoEntry> undoStack, redoStack;
    juce::uint32 lastLoopPush = 0;
    juce::String lastLoopTag;
    int loopUndoGroup = 0; // >0 while one action makes several chop edits
    void pushLoopUndo (const juce::String& tag = {}); // call before a chop edit; same tag within 350 ms merges
    juce::uint32 lastUndoPush = 0;
    float lastPitch = 0;
public:
    cb::Params currentParams() const;
private:

    std::shared_ptr<const cb::LoopSet> loopSet;
    std::vector<std::shared_ptr<const cb::LoopSet>> graveyard;
    cb::Pattern pattern;
    juce::SpinLock patternLock;
    std::atomic<int> customLength { 0 };
    std::shared_ptr<const juce::AudioBuffer<float>> previewBuffer; // read with atomic_load
    std::atomic<int> previewPos { 0 };
    std::atomic<int> srcLoop { -1 }, srcFrom { 0 };
    std::atomic<bool> srcStop { false };
    double lastRenderRate = 44100.0; // copy of pattern.length, readable from any thread
    int audioPatternVersion = -1;
    cb::Engine engine;
    juce::AbstractFifo auditionFifo { 32 };
    struct Audition { int loop = 0, slice = 0, end = -1; };
    std::array<Audition, 32> auditionQueue {};
    std::atomic<int> ignoreSliceChanges { 0 };
    std::atomic<bool> keyChanged { false }, sliceChanged { false };
    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChopBloomProcessor)
};
