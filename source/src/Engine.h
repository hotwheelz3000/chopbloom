// ChopBloom - slicing, analysis and playback engine (no GUI code)
#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <memory>
#include <vector>
#include "Fx.h"

namespace cb
{
constexpr int maxLoops = 4, maxSteps = 32, maxSlices = 64, maxVoices = 32, firstNote = 60; // C5 in FL Studio naming (middle C)

// Key layouts. Classic: one long run of keys from C5, every key the next slice.
// Zones: each loop gets its own 6 keys, laid out for FL's typing keyboard (Q = C5, Z = C4).
enum KeyLayout { layoutClassic = 0, layoutZones = 1 };
constexpr int zoneKeys = 6;
constexpr int zoneStart[maxLoops] = { 60, 66, 48, 54 }; // Q 2 W 3 E R | 5 T 6 Y 7 U | Z S X D C V | G B H N J M
constexpr double kPi = 3.14159265358979323846;

enum SliceMode { transient = 0, rms, grid, count, oneShot };

// per-key settings in the Zones layout, like Serato Sample's cue point settings
struct KeyFx
{
    float gainDb = 0;  // -24..+12
    int pitch = 0;     // semitones -24..24
    float attack = 0;  // 0..1 -> 0..500 ms
    float release = 0; // 0..1 -> 10 ms..2 s after the key is let go
    float filter = 1;  // 1 = open, lower = darker (low-pass)
    bool reverse = false;
    int length = 0;    // chops: 0 = to the next chop, -1 = to the end of the loop, >0 = samples (Length menu)
    bool isNeutral() const { return gainDb == 0 && pitch == 0 && attack == 0 && release == 0 && filter >= 1 && ! reverse && length == 0; }
};

// Simple view: a Serato-style cue on one of 16 pads
struct Cue
{
    int start = -1;        // sample in the original file, -1 = empty pad
    int end = -1;          // -1 = plays to the end of the file
    bool favorite = false; // Autoset leaves it alone
    KeyFx fx;
};
constexpr int numCues = 16, cueFirstNote = 48; // old Simple view (1.7): C4 .. D#5
// 2.0: keys and pads play one loop's chops 1-16 from C5 (Q 2 W 3 E R 5 T 6 Y 7 U I 9 O 0)
constexpr int numPads = 16, padFirstNote = 60;

struct Loop
{
    std::shared_ptr<const juce::AudioBuffer<float>> original; // as loaded, always 2 channels
    std::shared_ptr<const juce::AudioBuffer<float>> audio;    // what plays: original stretched and/or shifted
    double sourceRate = 44100.0;
    juce::String name, path;
    std::vector<int> slices; // start samples in the original, ascending, first is 0
    double bpm = 120.0;
    int beats = 8;
    bool bpmFromName = false;
    int key = -1;          // detected: 0 = C .. 11 = B, -1 = no clear key (drums)
    bool minor = false;
    int keyOverride = -1;  // -1 = use the detected key, 0..11 major, 12..23 minor
    std::array<int, zoneKeys> keySlices { -1, -1, -1, -1, -1, -1 }; // Zones layout: -1 = pick automatically
    std::array<KeyFx, zoneKeys> keyFx {};
    std::array<Cue, numCues> cues {};
    std::array<KeyFx, maxSlices> chopFx {}; // 2.0: each chop's own settings, used everywhere it plays
    float volumeDb = 0;                     // this loop's level in the mix
    int chopEvery = 0;                      // last Chop menu choice in 1/16 notes (0 = Auto / Even / by hand), for the label
    int gridOffset = 0; // Grid edit: where beat 1 sits, in samples of the original file
    int userShift = 0;     // semitones the user added
    float keyShift = 0;    // semitones Key Match added
    bool stretch = true;   // follow the DAW tempo
    bool edited = false;   // markers moved by hand: slicing changes leave them alone
    bool mute = false, solo = false; // in the beat only; keys still play
    double renderedRatio = 1.0; // what `audio` holds: length ratio and shift
    float renderedShift = 0;
    bool clamped = false;  // the tempo change was more than 2x, so it was limited
    std::vector<int> leads;    // per slice: samples of quiet before its hit (original coords)
    std::vector<float> punch;  // per slice: low-end hit strength, used by the Guide

    int length() const { return original ? original->getNumSamples() : 0; }
    int playLength() const { return audio ? audio->getNumSamples() : 0; }
    int numSlices() const { return (int) slices.size(); }
    int sliceStart (int i) const { return slices[(size_t) juce::jlimit (0, numSlices() - 1, i)]; }
    int sliceEnd (int i) const { return i + 1 < numSlices() ? slices[(size_t) (i + 1)] : length(); }
    int toPlay (int originalPos) const
    {
        return length() > 0 ? (int) ((juce::int64) originalPos * playLength() / length()) : 0;
    }
    int effectiveKey() const { return keyOverride >= 0 ? keyOverride % 12 : key; }
    // the slice a zone key plays: your choice, or slices spread evenly through the loop
    int keySlice (int k) const
    {
        const int n = numSlices();
        if (k < 0 || k >= zoneKeys || n == 0) return -1;
        if (keySlices[(size_t) k] >= 0 && keySlices[(size_t) k] < n) return keySlices[(size_t) k];
        if (n <= zoneKeys) return k < n ? k : -1;
        return juce::jlimit (0, n - 1, (int) std::lround ((double) k * n / zoneKeys));
    }
    bool effectiveMinor() const { return keyOverride >= 0 ? keyOverride >= 12 : minor; }
    float totalShift() const { return keyShift + (float) userShift; }
};

struct LoopSet
{
    std::array<std::shared_ptr<const Loop>, maxLoops> loops;
    int totalSlices() const;
    bool isEmpty() const;
    // global slice number (MIDI key order) -> loop and slice
    bool locate (int global, int& loop, int& slice) const;
    // which loop and slice a MIDI note plays in a key layout
    bool mapNote (int note, int layout, int& loop, int& slice) const;
    // the first note that plays this slice, or -1 when no key does
    int noteFor (int loop, int slice, int layout) const;
    int globalIndex (int loop, int slice) const;
    // where a key's chop stops (exclusive slice index) for a Chop length setting
    int chopEnd (int loop, int slice, int layout, int chopLength) const;
};

struct Step
{
    int loop = 0, slice = 0;
    bool on = true, locked = false, reverse = false;
    int ratchet = 1; // 1..4 hits in the step
    int pitch = 0;   // semitones, -12..12
    float fade = 0;  // fade out, 0..1 of the voice length
    float fadeIn = 0; // fade in, 0..1 of the voice length
    int bus = 0;     // 0 dry, 1 Crush, 2 Space
    float gate = 1;   // how long this step rings, 0.05..1 of the step
    float gainDb = 0; // -24..+12
};

struct Pattern
{
    std::array<Step, maxSteps> steps;
    juce::uint32 seed = 1;
    int length = 0; // 0 = the step count picked in the list; set when steps are deleted
};

struct Params
{
    int length = 16;
    float swing = 0, chance = 1, nudge = 0, randPitch = 0, volumeDb = 0;
    float gate = 1;  // 1 = slices play until the next hit, lower = shorter
    float tight = 0; // trims the quiet lead-in before each slice's hit
    float crushBits = 0.5f, crushRate = 0.3f, crushTone = 0.7f, crushLevelDb = 0;
    int delayDiv = 2;
    float feedback = 0.35f, verb = 0.5f, spaceLevelDb = 0;
    float bpm = 120;
    bool play = false;
    int keyLayout = layoutZones;
    bool monoKeys = false;  // a new key cuts off the last one
    bool simplePads = false; // Simple view: keys play the selected loop's 16 cues
    int padLoop = 0;
    int keysLoop = 4;        // 2.0: which loop the keys play: 0..3, 4 = the selected one
    bool cueHold = true;     // Hold: a cue plays while its key is down; Trigger: one tap plays it through
    bool velocity = true;
    bool metronome = false;  // Grid edit: clicks on the beat while the source plays
    int melodyNote = -1;    // Melody mode: every key plays this key's chop, pitched (-1 = off)
    int chopLength = 4; // keys: 0..3 = 1..4 slices, 4 = to the next key, 5 = to the end of the loop
    bool scaleLock = false; // random pitch stays in the song key
    int songKey = -1;       // 0..11 major, 12..23 minor, -1 none
    int crushFx = 0, spaceFx = 0, masterFx = 0;
    float crushFxAmt = 0.5f, spaceFxAmt = 0.5f, masterFxAmt = 0.5f;
};

struct TimeInfo { bool playing = false; double ppq = 0, bpm = 120; };

// ------------------------------------------------------------------ analysis
namespace analysis
{
    std::vector<int> slice (const juce::AudioBuffer<float>&, double sr, int mode, float sensitivity,
                            int count, int gridDiv, int beats, bool drum = false);
    std::vector<int> scaleJumps (int songKey); // in-key jumps for random pitch
    void guessTempo (Loop&);      // sets bpm/beats from the length (and the name, if it has one)
    void detectKey (Loop&);       // sets key/minor, or key = -1
    // target: -1 = the first loop that has a key, 0..11 major, 12..23 minor
    void matchKeys (LoopSet&, bool enabled, int target = -1);
    void measureSlices (Loop&); // fills leads and punch
    int snapToZero (const juce::AudioBuffer<float>&, int pos, int radius);
    juce::String keyName (int key, bool minor);
}

// ------------------------------------------------------------------ playback
class Engine
{
public:
    void prepare (double sampleRate, int blockSize);
    void reset();
    void setLoops (std::shared_ptr<const LoopSet> set);
    void setPattern (const Pattern& p) { pattern = p; }
    void setParams (const Params& p) { prm = p; }

    void process (juce::AudioBuffer<float>& out, const juce::MidiBuffer& midi, const TimeInfo& time);
    void audition (int loop, int slice, int endSlice = -1);

    // read by the UI
    int currentStep = -1;
    int lastLoop = -1;
    float lastPos = -1; // 0..1 of the last loop that sounded
    int lastNote = -1;  // last MIDI note played, for the keyboard view

    double sampleRate() const { return sr; }

private:
    struct Voice
    {
        bool active = false, reverse = false, seq = false;
        const juce::AudioBuffer<float>* audio = nullptr;
        int loop = 0, start = 0, end = 0, note = -1, bus = 0;
        double pos = 0, rate = 1;
        float gain = 1;
        int length = 0, played = 0, fadeIn = 32, fadeOut = 64, release = -1, releaseLen = 128;
        int keyRelease = 0;                 // samples of release when the key is let go
        float lpA = 1.0f, lpL = 0, lpR = 0; // per-key low-pass (1 = off)
    };

    void startVoice (int loop, int slice, int offset, double semis, bool reverse, int bus, float gain,
                     int lengthLimit, float fade, bool seq, int note, float fadeIn = 0, int endSlice = -1,
                     const KeyFx* fx = nullptr, int rangeStart = -1, int rangeEnd = -1);
public:
    void playSource (int loop, int fromSample); // the source player: plays the loop from a point to its end
    void stopSource();
    float sourcePos = -1; // 0..1 of the playing source, -1 = stopped
private:
    int sourceCmdLoop = -1, sourceCmdFrom = 0;
    bool sourceStopCmd = false;
    double clickPhase = 0; int clickLeft = 0; bool accentClick = false;
    void chokeSequencer (int offset);
    void runSequencer (int numSamples, const TimeInfo& t);
    void renderVoices (int from, int to);
    void renderBuses (int numSamples);
    float trigPpq (juce::int64 k, int hit, int hits, juce::Random& rng, float nudgeDraw) const;

    double sr = 44100.0;
    int maxBlock = 512;
    std::shared_ptr<const LoopSet> loops, previous;
    Pattern pattern;
    Params prm;
    std::array<Voice, maxVoices> voices;
    juce::AudioBuffer<float> dry, crush, space;
    struct Pending { int offset; juce::int64 k; int hit; };
    std::vector<Pending> pending;
    double internalPpq = 0;
    bool wasPlaying = false;
    int auditionLoop = -1, auditionSlice = -1, auditionEnd = -1;

    // Crush bus
    float holdL = 0, holdR = 0, lpL = 0, lpR = 0;
    int holdCount = 0;
    // Space bus
    juce::AudioBuffer<float> delayLine;
    int delayWrite = 0;
    juce::Reverb reverb;
    juce::SmoothedValue<float> volume, crushGain, spaceGain;
    FxSlot crushFx, spaceFx, masterFx;
    bool loopSilenced (int loop) const; // muted, or another loop is soloed
    void scaleCache (int key);
    std::array<int, 24> cachedJumps {};
    int numJumps = 0, cachedKey = -100;
};

juce::uint32 hash (juce::uint32 seed, juce::int64 k);
} // namespace cb
