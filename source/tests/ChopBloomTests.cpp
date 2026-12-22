// ChopBloom - headless test runner
// Usage: ChopBloomTests [snapshotDir]
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "../src/ChopProcessor.h"
#include "../src/ChopEditor.h"
#include "TestLoops.h"
#include <iostream>

static int failures = 0, checks = 0;
#define CHECK(cond, msg) do { ++checks; if (! (cond)) { ++failures; std::cout << "  FAIL: " << msg << "\n"; } } while (0)

static void setParam (ChopBloomProcessor& p, const char* id, float v)
{
    auto* prm = p.apvts.getParameter (id);
    prm->setValueNotifyingHost (prm->convertTo0to1 (v));
}

static bool allFinite (const juce::AudioBuffer<float>& b)
{
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i)
            if (! std::isfinite (b.getSample (c, i))) return false;
    return true;
}

static void run (ChopBloomProcessor& p, juce::AudioBuffer<float>& b, int block, juce::MidiBuffer* midi = nullptr)
{
    juce::MidiBuffer empty;
    for (int pos = 0; pos < b.getNumSamples(); pos += block)
    {
        const int n = std::min (block, b.getNumSamples() - pos);
        juce::AudioBuffer<float> view (b.getArrayOfWritePointers(), b.getNumChannels(), pos, n);
        juce::MidiBuffer m;
        if (midi) for (const auto ev : *midi) if (ev.samplePosition >= pos && ev.samplePosition < pos + n) m.addEvent (ev.getMessage(), ev.samplePosition - pos);
        p.processBlock (view, midi ? m : empty);
    }
}

static int patternLengthOf (ChopBloomProcessor& p)
{
    static const int lens[] = { 8, 16, 32 };
    return lens[juce::jlimit (0, 2, (int) p.apvts.getRawParameterValue (CbID::length)->load())];
}

// a pretend DAW: fixed tempo, transport running from bar 1
struct FakeHost : juce::AudioPlayHead
{
    double bpm = 136, ppq = 0, rate = 48000;
    bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo i;
        i.setBpm (bpm);
        i.setPpqPosition (ppq);
        i.setIsPlaying (playing);
        return i;
    }
    void advance (int samples) { if (playing) ppq += samples / rate * bpm / 60.0; }
};

// a loop of short clicks every quarter note at 120 BPM (one bar at 48 kHz)
static juce::AudioBuffer<float> clicks (double fs, int hits)
{
    juce::AudioBuffer<float> b (2, (int) (fs * 2.0));
    b.clear();
    for (int h = 0; h < hits; ++h)
        for (int i = 0; i < 300; ++i)
        {
            const float v = std::sin (i * 0.3f) * std::exp (-i / 60.0f) * 0.8f;
            const int at = (int) (h * b.getNumSamples() / (double) hits) + i;
            b.setSample (0, at, v); b.setSample (1, at, v);
        }
    return b;
}

static juce::AudioBuffer<float> sine (double fs, double hz, double secs)
{
    juce::AudioBuffer<float> b (2, (int) (fs * secs));
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        const float v = 0.5f * (float) std::sin (2.0 * cb::kPi * hz * i / fs);
        b.setSample (0, i, v); b.setSample (1, i, v);
    }
    return b;
}

static double frequency (const juce::AudioBuffer<float>& b, double fs)
{
    const int a = b.getNumSamples() / 4, e = b.getNumSamples() * 3 / 4;
    int crossings = 0;
    for (int i = a + 1; i < e; ++i) if ((b.getSample (0, i - 1) < 0) != (b.getSample (0, i) < 0)) ++crossings;
    return crossings / 2.0 / ((e - a) / fs);
}

static juce::File writeWav (const juce::AudioBuffer<float>& b, double fs, const juce::String& name)
{
    auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile (name);
    f.deleteFile();
    juce::WavAudioFormat wav;
    auto os = std::make_unique<juce::FileOutputStream> (f);
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (os.get(), fs, 2, 24, {}, 0));
    os.release();
    w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
    return f;
}

// Loads synthetic test loops as files, the way a user would.
static void loadTestLoops (ChopBloomProcessor& p, std::initializer_list<int> ids)
{
    int slot = 0;
    for (int id : ids)
    {
        const auto name = juce::String (cb::demo::loops[id].name) + " " + juce::String ((int) cb::demo::loops[id].bpm) + " bpm.wav";
        auto f = writeWav (cb::demo::make (id), cb::demo::rate, name);
        p.loadFile (slot++, f);
        f.deleteFile();
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const double fs = 48000.0;

    if (argc > 2 && juce::String (argv[1]) == "analyze")
    {
        // play a share file like FL would (host tempo, transport running) and measure each step
        const double fs = argc > 4 ? juce::String (argv[4]).getDoubleValue() : 48000.0;
        ChopBloomProcessor q;
        FakeHost h;
        h.rate = fs; h.bpm = argc > 3 ? juce::String (argv[3]).getDoubleValue() : 93.0;
        q.setPlayHead (&h);
        q.prepareToPlay (fs, 1024);
        juce::Random blockRng (5);
        if (! q.loadShareFile (juce::File (argv[2]))) { std::cout << "can't open\n"; return 1; }
        juce::AudioBuffer<float> warm (2, 256); juce::MidiBuffer none;
        setParam (q, CbID::play, 1);
        q.processBlock (warm, none);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (600);
        q.waitForRenders (30000);
        h.ppq = 0;
        auto pat = q.getPattern();
        const int len = patternLengthOf (q);
        const double stepSamples = 60.0 / h.bpm / 4.0 * fs;
        const int total = (int) (stepSamples * len * 4);
        juce::AudioBuffer<float> out (2, total);
        for (int pos = 0; pos < total;)
        {
            const int n = std::min (1 + blockRng.nextInt (1024), total - pos); // FL sends uneven block sizes
            juce::AudioBuffer<float> view (out.getArrayOfWritePointers(), 2, pos, n);
            q.processBlock (view, none);
            h.advance (n);
            if (h.ppq >= len / 4.0) h.ppq -= len / 4.0; // pattern loops like FL's pattern mode
            pos += n;
        }
        auto P = [&] (const char* id) { return q.apvts.getRawParameterValue (id)->load(); };
        std::cout << "tempo " << h.bpm << ", steps " << len << ", gate " << P (CbID::gate) << ", chance " << P (CbID::chance)
                  << ", nudge " << P (CbID::nudge) << ", swing " << P (CbID::swing) << ", tight " << P (CbID::tighten)
                  << ", crushLevel " << P (CbID::crushLevel) << ", spaceLevel " << P (CbID::spaceLevel) << ", feedback " << P (CbID::feedback) << "\n";
        for (int i = 0; i < len; ++i)
        {
            const auto& s = pat.steps[(size_t) i];
            std::cout << "step " << (i + 1) << (s.on ? " ON " : " off") << " loop " << s.loop + 1 << " slice " << s.slice + 1
                      << " x" << s.ratchet << (s.reverse ? " rev" : "") << " bus " << s.bus << " |";
            for (int bar = 0; bar < 4; ++bar)
            {
                const int a2 = (int) ((bar * len + i) * stepSamples);
                std::cout << " " << juce::String (juce::Decibels::gainToDecibels (out.getMagnitude (0, a2, (int) stepSamples), -100.0f), 0);
                std::cout << "/" << juce::String (juce::Decibels::gainToDecibels (out.getMagnitude (0, a2 + (int) (stepSamples * 0.5), (int) (stepSamples * 0.5)), -100.0f), 0);
            }
            std::cout << "\n";
        }
        juce::WavAudioFormat wav;
        auto f = juce::File ("/home/claude/kit/render.wav");
        f.deleteFile();
        std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (f), fs, 2, 24, {}, 0));
        w->writeFromAudioSampleBuffer (out, 0, out.getNumSamples());
        q.setPlayHead (nullptr);
        return 0;
    }

    { // 1
        std::cout << "[1] ChopBloom starts empty; every factory preset plays your loops and never adds audio\n";
        {
            ChopBloomProcessor fresh;
            CHECK (fresh.getLoops()->isEmpty(), "no loops built in");
            for (int i = 0; i < cb::numFactoryPresets(); ++i) fresh.setCurrentProgram (i);
            CHECK (fresh.getLoops()->isEmpty(), "presets don't load audio");
        }
        for (int i = 0; i < cb::numFactoryPresets(); ++i)
        {
            ChopBloomProcessor p;
            p.prepareToPlay (fs, 512);
            loadTestLoops (p, { 0, 4 });
            const auto before = p.getLoops()->loops[0]->original;
            p.setCurrentProgram (i);
            CHECK (p.getLoops()->loops[0]->original == before && ! p.getLoops()->loops[2], juce::String ("keeps your loops: ") + cb::factoryPresets()[(size_t) (i)].name);
            setParam (p, CbID::play, 1);
            juce::AudioBuffer<float> b (2, (int) fs * 3);
            run (p, b, 512);
            const bool empty = p.getLoops()->isEmpty();
            const float pk = b.getMagnitude (0, b.getNumSamples());
            CHECK (allFinite (b), juce::String ("finite: ") + cb::factoryPresets()[(size_t) (i)].name);
            CHECK (pk < 1.0f, juce::String ("under 0 dBFS: ") + cb::factoryPresets()[(size_t) (i)].name);
            CHECK (! empty && pk > 0.02f, juce::String ("makes sound: ") + cb::factoryPresets()[(size_t) (i)].name);
        }
    }

    { // 2
        std::cout << "[2] slicing modes\n";
        auto a = clicks (fs, 8);
        auto t = cb::analysis::slice (a, fs, cb::transient, 0.6f, 16, 16, 4);
        auto e = cb::analysis::slice (a, fs, cb::count, 0.6f, 12, 16, 4);
        auto g = cb::analysis::slice (a, fs, cb::grid, 0.6f, 16, 8, 4);
        auto r = cb::analysis::slice (a, fs, cb::rms, 0.6f, 16, 16, 4);
        std::cout << "    transient " << t.size() << ", equal " << e.size() << ", grid " << g.size() << ", loudness " << r.size() << "\n";
        CHECK (t.size() == 8, "transient finds 8 clicks");
        CHECK (e.size() == 12, "equal makes 12");
        CHECK (g.size() == 8, "grid 1/8 over 4 beats makes 8");
        CHECK (r.size() == 8, "loudness finds 8 clicks");
        bool close = true;
        for (size_t i = 1; i < t.size(); ++i) close &= std::abs (t[i] - (int) (i * a.getNumSamples() / 8.0)) < (int) (fs * 0.006);
        CHECK (close, "transient markers land on the clicks");
        CHECK (t.front() == 0 && e.front() == 0, "first slice starts at 0");
    }

    { // 3
        std::cout << "[3] tempo and key detection\n";
        cb::Loop keys; keys.original = keys.audio = std::make_shared<juce::AudioBuffer<float>> (cb::demo::make (4)); keys.sourceRate = cb::demo::rate; keys.name = "Velvet Keys";
        cb::analysis::guessTempo (keys); cb::analysis::detectKey (keys);
        std::cout << "    keys loop: " << keys.bpm << " BPM, " << cb::analysis::keyName (keys.key, keys.minor) << "\n";
        CHECK (std::abs (keys.bpm - 85.0) < 0.5, "keys tempo from length");
        CHECK ((keys.key == 5 && keys.minor) || (keys.key == 8 && ! keys.minor), "keys in F minor (or relative Ab)");
        cb::Loop drums; drums.original = drums.audio = std::make_shared<juce::AudioBuffer<float>> (cb::demo::make (0)); drums.sourceRate = cb::demo::rate;
        cb::analysis::detectKey (drums);
        CHECK (drums.key == -1, "drum loop has no key");
        cb::Loop named; named.original = named.audio = drums.audio; named.sourceRate = 44100; named.name = "my loop 93 bpm";
        cb::analysis::guessTempo (named);
        CHECK (std::abs (named.bpm - 93) < 0.01 && named.bpmFromName, "bpm from the file name");
        cb::LoopSet set;
        auto pad = std::make_shared<cb::Loop>(); pad->original = pad->audio = std::make_shared<juce::AudioBuffer<float>> (cb::demo::make (7)); pad->sourceRate = cb::demo::rate;
        cb::analysis::detectKey (*pad);
        std::cout << "    pad loop: " << cb::analysis::keyName (pad->key, pad->minor) << "\n";
        set.loops[0] = std::make_shared<cb::Loop> (keys); set.loops[1] = pad;
        cb::analysis::matchKeys (set, true);
        CHECK (set.loops[0]->keyShift == 0, "first loop stays put");
        const int rel0 = (keys.key + (keys.minor ? 3 : 0)) % 12, rel1 = (pad->key + (pad->minor ? 3 : 0)) % 12;
        CHECK (pad->key < 0 || ((rel1 + (int) set.loops[1]->keyShift + 12) % 12 == rel0), "second loop shifted to match");
        cb::analysis::matchKeys (set, false);
        CHECK (set.loops[1]->keyShift == 0, "key match off resets");
    }

    { // 4
        std::cout << "[4] sequencer timing follows the tempo\n";
        ChopBloomProcessor p;
        p.prepareToPlay (fs, 256);
        p.setCurrentProgram (0); // Init: in order, no effects
        auto f = writeWav (clicks (fs, 1), fs, "chopbloom_click.wav");
        CHECK (p.loadFile (0, f).isEmpty(), "load wav");
        setParam (p, CbID::sliceMode, cb::count); setParam (p, CbID::count, 2);
        p.reslice();
        auto pat = p.getPattern();
        for (auto& s : pat.steps) { s = cb::Step{}; s.slice = 0; }
        p.setPattern (pat);
        setParam (p, CbID::bpm, 120); setParam (p, CbID::play, 1);
        juce::AudioBuffer<float> b (2, (int) fs); b.clear();
        run (p, b, 256);
        std::vector<int> onsets;
        for (int i = 1; i < b.getNumSamples(); ++i)
            if (std::abs (b.getSample (0, i)) > 0.05f && (onsets.empty() || i - onsets.back() > 2000)) onsets.push_back (i);
        const double sixteenth = fs * 60.0 / 120.0 / 4.0;
        bool ok = onsets.size() >= 7;
        for (size_t i = 0; i < onsets.size(); ++i) ok &= std::abs (onsets[i] - i * sixteenth) < 40;
        std::cout << "    " << onsets.size() << " hits in 1 s at 120 BPM\n";
        CHECK (ok, "a hit every 16th note");

        setParam (p, CbID::chance, 0);
        juce::AudioBuffer<float> q (2, (int) fs); q.clear();
        run (p, q, 256);
        CHECK (q.getMagnitude (0, (int) (fs * 0.3), (int) (fs * 0.7)) < 1.0e-4f, "chance 0 is silent");
        setParam (p, CbID::chance, 1);

        auto r = p.getPattern(); r.steps[0].ratchet = 4; p.setPattern (r);
        setParam (p, CbID::play, 0); run (p, q, 256); setParam (p, CbID::play, 1);
        juce::AudioBuffer<float> rb (2, (int) (fs * 0.1)); rb.clear();
        run (p, rb, 256);
        int hits = 0;
        for (int i = 1, last = -5000; i < rb.getNumSamples(); ++i)
            if (std::abs (rb.getSample (0, i)) > 0.05f && i - last > 1000) { ++hits; last = i; }
        CHECK (hits == 4, "ratchet 4 plays four hits in the first step (got " + juce::String (hits) + ")");
        f.deleteFile();
    }

    { // 5
        std::cout << "[5] MIDI keys play slices\n";
        ChopBloomProcessor p; p.simpleView = false; p.simplePadsOn = false; // the Advanced key layouts
        p.prepareToPlay (fs, 512);
        loadTestLoops (p, { 0 });
        setParam (p, CbID::play, 0);
        juce::MidiBuffer m;
        m.addEvent (juce::MidiMessage::noteOn (1, cb::firstNote, (juce::uint8) 120), 1000);
        m.addEvent (juce::MidiMessage::noteOff (1, cb::firstNote), 20000);
        juce::AudioBuffer<float> b (2, 40000); b.clear();
        run (p, b, 512, &m);
        CHECK (b.getMagnitude (0, 0, 1000) < 1.0e-6f, "silent before the note");
        CHECK (b.getMagnitude (0, 1000, 4000) > 0.05f, "note C1 plays slice 1");
        CHECK (b.getMagnitude (0, 22000, 10000) < 1.0e-3f, "note off stops it");
    }

    { // 6
        std::cout << "[6] shuffle keeps locked steps, split keeps references\n";
        ChopBloomProcessor p;
        loadTestLoops (p, { 0, 2, 4, 6 });
        p.setCurrentProgram (13);
        auto before = p.getPattern();
        before.steps[3].locked = true; before.steps[3].slice = 1; before.steps[3].loop = 0;
        p.setPattern (before);
        bool changed = false;
        for (int i = 0; i < 5; ++i)
        {
            p.shuffle();
            const auto a = p.getPattern();
            CHECK (a.steps[3].slice == 1 && a.steps[3].loop == 0 && a.steps[3].locked, "locked step unchanged");
            for (int s = 0; s < cb::maxSteps; ++s) if (s != 3 && (a.steps[(size_t) s].slice != before.steps[(size_t) s].slice)) changed = true;
        }
        CHECK (changed, "shuffle changes unlocked steps");
        const int n = p.getLoops()->loops[0]->numSlices();
        auto pat = p.getPattern(); pat.steps[5].loop = 0; pat.steps[5].slice = n - 1; pat.steps[5].locked = true; p.setPattern (pat);
        p.splitSlice (0, 0);
        CHECK (p.getLoops()->loops[0]->numSlices() == n + 1, "split adds a slice");
        CHECK (p.getPattern().steps[5].slice == n, "later steps still point at the same audio");
    }

    { // 7
        std::cout << "[7] project save and restore, including your own audio\n";
        ChopBloomProcessor a;
        a.setCurrentProgram (0);
        auto f = writeWav (clicks (fs, 8), fs, "chopbloom_8clicks.wav");
        CHECK (a.loadFile (1, f).isEmpty(), "load");
        loadTestLoops (a, { 2 }); // slot 0
        auto pat = a.getPattern(); pat.steps[2].bus = 2; pat.steps[2].pitch = 5; pat.steps[2].loop = 1; pat.steps[2].slice = 3; a.setPattern (pat);
        setParam (a, CbID::swing, 0.4f);
        auto markers = a.getLoops()->loops[1]->slices;
        markers.push_back (500);
        a.setMarkers (1, markers);
        juce::MemoryBlock mb; a.getStateInformation (mb);
        f.deleteFile(); // audio must come from the project, not the file
        ChopBloomProcessor b;
        b.setStateInformation (mb.getData(), (int) mb.getSize());
        const auto l = b.getLoops()->loops[1];
        CHECK (l != nullptr && l->length() == a.getLoops()->loops[1]->length(), "user audio restored from the project");
        CHECK (l != nullptr && l->slices == a.getLoops()->loops[1]->slices, "hand-moved markers restored");
        CHECK (b.getLoops()->loops[0] && b.getLoops()->loops[0]->length() == a.getLoops()->loops[0]->length(), "second loop restored");
        const auto s = b.getPattern().steps[2];
        CHECK (s.bus == 2 && s.pitch == 5 && s.loop == 1 && s.slice == 3, "step restored");
        CHECK (std::abs (b.apvts.getRawParameterValue (CbID::swing)->load() - 0.4f) < 0.01f, "swing restored");
    }

    { // 8
        std::cout << "[8] user presets\n";
        ChopBloomProcessor p; loadTestLoops (p, { 5, 7 }); p.setCurrentProgram (6);
        setParam (p, CbID::swing, 0.33f);
        auto pp = p.getPattern(); pp.steps[7].bus = 2; pp.steps[7].ratchet = 3; p.setPattern (pp);
        const auto name = "zz ChopBloom Test " + juce::String (juce::Random::getSystemRandom().nextInt (100000));
        CHECK (p.saveUserPreset (name), "save");
        auto file = ChopBloomProcessor::getUserPresetFolder().getChildFile (name + ".cbpreset");
        CHECK (file.loadFileAsString().length() < 20000 && ! file.loadFileAsString().contains ("audio="), "preset file holds no audio");
        ChopBloomProcessor q;
        loadTestLoops (q, { 0 });
        const auto mine = q.getLoops()->loops[0]->original;
        CHECK (q.loadUserPreset (file), "load");
        CHECK (q.getLoops()->loops[0]->original == mine && ! q.getLoops()->loops[1], "your loops stay loaded");
        CHECK (std::abs (q.apvts.getRawParameterValue (CbID::swing)->load() - 0.33f) < 0.01f, "settings come back");
        CHECK (q.getPattern().steps[7].bus == 2 && q.getPattern().steps[7].ratchet == 3, "steps come back");
        file.deleteFile();
    }

    { // 9
        std::cout << "[9] render for drag-to-DAW\n";
        ChopBloomProcessor p;
        p.prepareToPlay (fs, 512);
        loadTestLoops (p, { 2, 5 });
        p.setCurrentProgram (3);
        setParam (p, CbID::bpm, 120);
        juce::String problem;
        auto f = p.renderToFile (2, problem);
        CHECK (f.existsAsFile(), "file written: " + problem);
        juce::AudioFormatManager fm; fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f));
        CHECK (r != nullptr, "readable wav");
        if (r)
        {
            const double secs = r->lengthInSamples / r->sampleRate;
            std::cout << "    " << secs << " s at " << r->sampleRate << " Hz\n";
            CHECK (r->lengthInSamples == (juce::int64) std::round (4.0 * r->sampleRate), "exactly 2 bars at 120 BPM, no tail");
            juce::AudioBuffer<float> b (2, (int) r->lengthInSamples);
            r->read (&b, 0, (int) r->lengthInSamples, 0, true, true);
            CHECK (b.getMagnitude (0, b.getNumSamples()) > 0.05f, "render has audio");
        }
        r.reset();
        f.deleteFile();
        for (int bars : { 8, 16 })
        {
            auto g = p.renderToFile (bars, problem);
            std::unique_ptr<juce::AudioFormatReader> rr (fm.createReaderFor (g));
            CHECK (rr && rr->lengthInSamples == (juce::int64) std::round (bars * 2.0 * rr->sampleRate), juce::String (bars) + " bars is exact");
            if (rr && bars == 8)
            {
                juce::AudioBuffer<float> b (2, (int) rr->lengthInSamples);
                rr->read (&b, 0, (int) rr->lengthInSamples, 0, true, true);
                const int n = b.getNumSamples();
                CHECK (std::abs (b.getSample (0, n - 1) - b.getSample (0, 0)) < 0.5f, "the end runs into the start");
            }
            rr.reset(); g.deleteFile();
        }
        p.dragTail = true;
        {
            auto g = p.renderToFile (2, problem);
            std::unique_ptr<juce::AudioFormatReader> rr (fm.createReaderFor (g));
            CHECK (rr && rr->lengthInSamples >= (juce::int64) std::round (4.0 * rr->sampleRate)
                       && rr->lengthInSamples <= (juce::int64) (8.1 * rr->sampleRate), "tail mode adds the ring-out");
            rr.reset(); g.deleteFile();
        }
        p.dragTail = false;
        CHECK (ChopBloomProcessor().dragBars == 8, "8 bars by default");
        ChopBloomProcessor e; e.setCurrentProgram (0);
        CHECK (! e.renderToFile (2, problem).existsAsFile() && problem.isNotEmpty(), "no loop gives a message");
    }

    { // 10
        std::cout << "[10] slicing changes from the host redo the markers\n";
        ChopBloomProcessor p;
        loadTestLoops (p, { 0 });
        setParam (p, CbID::sliceMode, cb::count);
        setParam (p, CbID::count, 5);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (50);
        CHECK (p.getLoops()->loops[0]->numSlices() == 5, "equal mode, 5 slices");
    }


    { // 12
        std::cout << "[12] loops stretch to the song tempo and keep their pitch\n";
        ChopBloomProcessor p;
        p.setCurrentProgram (0);
        setParam (p, CbID::bpm, 120);
        auto f = writeWav (sine (fs, 440, 4.0), fs, "chopbloom tone 60 bpm.wav");
        CHECK (p.loadFile (0, f).isEmpty(), "load");
        CHECK (p.waitForRenders (20000), "render finished");
        auto l = p.getLoops()->loops[0];
        std::cout << "    loop " << l->bpm << " BPM -> 120: " << l->length() << " -> " << l->playLength() << " samples\n";
        CHECK (std::abs (l->playLength() - l->length() * 0.5) < 64, "60 BPM loop is half as long at 120 BPM");
        CHECK (std::abs (frequency (*l->audio, fs) - 440.0) < 6.0, "pitch kept while stretching (" + juce::String (frequency (*l->audio, fs), 1) + " Hz)");

        setParam (p, CbID::bpm, 200);
        p.waitForRenders (20000);
        l = p.getLoops()->loops[0];
        CHECK (l->clamped && std::abs (l->playLength() - l->length() * 0.5) < 64, "more than 2x is limited and flagged");

        p.setStretch (0, false);
        p.waitForRenders (20000);
        l = p.getLoops()->loops[0];
        CHECK (l->audio == l->original && ! l->clamped, "stretch off plays the original");

        p.setUserShift (0, 12);
        p.waitForRenders (20000);
        l = p.getLoops()->loops[0];
        CHECK (l->playLength() == l->length(), "shifting keeps the length");
        CHECK (std::abs (frequency (*l->audio, fs) - 880.0) < 12.0, "+12 is an octave up (" + juce::String (frequency (*l->audio, fs), 1) + " Hz)");

        p.setKeyOverride (0, 7 + 12); // G minor
        CHECK (p.getLoops()->loops[0]->effectiveKey() == 7 && p.getLoops()->loops[0]->effectiveMinor(), "key override");
        p.setLoopBpm (0, 90);
        CHECK (std::abs (p.getLoops()->loops[0]->bpm - 90) < 0.01, "loop tempo can be set");

        // the sequencer lands on the grid after stretching a 2-bar loop from 100 to 120 BPM
        ChopBloomProcessor q;
        q.prepareToPlay (fs, 256);
        q.setCurrentProgram (0);
        setParam (q, CbID::bpm, 120);
        auto clicksFile = writeWav (clicks (fs, 1), fs, "chopbloom grid 60 bpm.wav"); // one click per 2 s loop
        q.loadFile (0, clicksFile);
        q.waitForRenders (20000);
        CHECK (std::abs (q.getLoops()->loops[0]->playLength() - fs) < 64, "2 s loop at 60 BPM plays in 1 s at 120 BPM");
        f.deleteFile(); clicksFile.deleteFile();
    }

    { // 13
        std::cout << "[13] hand-moved markers survive slicing changes\n";
        ChopBloomProcessor p;
        loadTestLoops (p, { 0, 2, 4, 6 });
        p.setCurrentProgram (13);
        auto edited = p.getLoops()->loops[0]->slices;
        edited.push_back (777);
        p.setMarkers (0, edited);
        const auto kept = p.getLoops()->loops[0]->slices;
        CHECK (p.getLoops()->loops[0]->edited, "marked as edited");
        setParam (p, CbID::sliceMode, cb::count);
        setParam (p, CbID::count, 6);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (50);
        CHECK (p.getLoops()->loops[0]->slices == kept, "edited loop kept its markers");
        CHECK (p.getLoops()->loops[1]->numSlices() == 6, "other loops re-sliced");
        CHECK (p.sliceNotice.contains (p.getLoops()->loops[0]->name), "notice names the loop");
        p.resliceLoop (0);
        CHECK (! p.getLoops()->loops[0]->edited && p.getLoops()->loops[0]->numSlices() == 6, "re-slice this loop");

        juce::MemoryBlock mb;
        auto e = p.getLoops()->loops[1]->slices; e.push_back (999); p.setMarkers (1, e);
        p.setStretch (2, false); p.setUserShift (2, -3);
        p.getStateInformation (mb);
        ChopBloomProcessor r; r.setStateInformation (mb.getData(), (int) mb.getSize());
        CHECK (r.getLoops()->loops[1]->edited, "edited flag saved");
        CHECK (! r.getLoops()->loops[2]->stretch && r.getLoops()->loops[2]->userShift == -3, "stretch and shift saved");
    }

    { // 16
        std::cout << "[16] off steps are silent\n";
        ChopBloomProcessor q;
        FakeHost h;
        h.rate = fs; h.bpm = 93;
        q.setPlayHead (&h);
        q.prepareToPlay (fs, 256);
        q.setCurrentProgram (0);
        loadTestLoops (q, { 4, 0 });
        q.waitForRenders (20000);
        setParam (q, CbID::gate, 0.34f);
        setParam (q, CbID::play, 1);
        auto pat = q.getPattern();
        for (int i = 0; i < 16; ++i) { pat.steps[(size_t) i].on = i < 8 || i == 15; pat.steps[(size_t) i].ratchet = 1; }
        pat.steps[8].ratchet = 4; pat.steps[8].reverse = true;
        q.setPattern (pat);
        const double stepSamples = 60.0 / 93.0 / 4.0 * fs;
        const int total = (int) (stepSamples * 16 * 4);
        juce::AudioBuffer<float> out (2, total);
        juce::MidiBuffer none;
        for (int pos = 0; pos < total; pos += 256)
        {
            const int n = std::min (256, total - pos);
            juce::AudioBuffer<float> view (out.getArrayOfWritePointers(), 2, pos, n);
            q.processBlock (view, none);
            h.advance (n);
        }
        float worst = 0; int worstStep = -1;
        for (int bar = 0; bar < 4; ++bar)
            for (int st = 9; st < 15; ++st)
            {
                const int a = (int) ((bar * 16 + st) * stepSamples), len = (int) stepSamples;
                const float m = out.getMagnitude (0, a, len);
                if (m > worst) { worst = m; worstStep = bar * 16 + st; }
            }
        std::cout << "    loudest sample inside steps 10-15: " << worst << " (step " << worstStep % 16 + 1 << ", bar " << worstStep / 16 + 1 << ")\n";
        CHECK (out.getMagnitude (0, 0, (int) (stepSamples * 8)) > 0.05f, "steps that are on make sound");
        CHECK (worst < 0.001f, "steps that are off make no sound");
        q.setPlayHead (nullptr);
    }

    { // 15
        std::cout << "[15] SYNC follows the DAW tempo, the beat only plays from PLAY, held-note light-up\n";
        CHECK (cb::firstNote == 60, "slice 1 is on C5 (MIDI 60)");
        ChopBloomProcessor p;
        FakeHost host;
        host.rate = fs;
        p.setPlayHead (&host);
        p.prepareToPlay (fs, 512);
        p.setCurrentProgram (0);
        loadTestLoops (p, { 4 });
        p.setLoopBpm (0, 92);
        juce::AudioBuffer<float> b (2, 512);
        juce::MidiBuffer none;
        p.processBlock (b, none);
        CHECK (p.isSynced() && std::abs (p.targetBpm() - 136.0) < 0.01, "SYNC on follows the DAW tempo");
        juce::MessageManager::getInstance()->runDispatchLoopUntil (400);
        p.waitForRenders (20000);
        auto l = p.getLoops()->loops[0];
        const double want = l->length() * 92.0 / 136.0;
        CHECK (std::abs (l->playLength() - want) < want * 0.002, "92 BPM loop stretched to 136 (" 
               + juce::String (l->playLength()) + " vs " + juce::String (want, 0) + " samples)");
        // every slice starts on the same fraction of the loop as before, so hits stay on the beat grid
        bool scaled = true;
        for (int i = 0; i < l->numSlices(); ++i)
        {
            const double before = (double) l->slices[(size_t) i] / l->length();
            const double after = (double) l->toPlay (l->slices[(size_t) i]) / l->playLength();
            scaled &= std::abs (before - after) < 0.001;
        }
        CHECK (scaled, "slices keep their place in the beat after stretching");

        // sequencer steps follow the host's beat: step k starts at ppq k/4
        {
            ChopBloomProcessor q;
            FakeHost h2;
            h2.rate = fs;
            q.setPlayHead (&h2);
            q.prepareToPlay (fs, 64);
            q.setCurrentProgram (0);
            loadTestLoops (q, { 4 });
            q.waitForRenders (20000);
            setParam (q, CbID::play, 1); // with PLAY on and the DAW playing, the beat locks to the DAW's grid
            int lastStep = -1, changes = 0;
            bool onGrid = true;
            juce::AudioBuffer<float> blk (2, 64);
            for (int i = 0; i < (int) (fs * 1.0) / 64; ++i)
            {
                const double ppqAtStart = h2.ppq;
                q.processBlock (blk, none);
                h2.advance (64);
                const int st = q.uiStep.load();
                onGrid &= st == (int) std::floor (ppqAtStart * 4.0) % 16;
                if (st != lastStep) { lastStep = st; ++changes; }
            }
            CHECK (changes >= 8 && onGrid, "steps land on the DAW's 16th-note grid at 136 BPM (" + juce::String (changes) + " steps)");
        }

        // SYNC off: the tempo box counts
        setParam (p, CbID::sync, 0);
        setParam (p, CbID::bpm, 100);
        p.processBlock (b, none);
        CHECK (! p.isSynced() && std::abs (p.targetBpm() - 100.0) < 0.01, "SYNC off uses the tempo box");
        juce::MessageManager::getInstance()->runDispatchLoopUntil (900);
        p.waitForRenders (20000);
        l = p.getLoops()->loops[0];
        CHECK (std::abs (l->playLength() - l->length() * 92.0 / 100.0) < l->playLength() * 0.002, "SYNC off stretches loops to the tempo box");
        for (int sync : { 1, 0 })
        {
            // the DAW playing never starts the beat; PLAY does
            ChopBloomProcessor q;
            FakeHost h3;
            h3.rate = fs;
            q.setPlayHead (&h3);
            q.prepareToPlay (fs, 512);
            q.setCurrentProgram (0);
            loadTestLoops (q, { 4 });
            q.waitForRenders (20000);
            setParam (q, CbID::sync, (float) sync);
            juce::AudioBuffer<float> o (2, (int) fs);
            for (int pos = 0; pos < o.getNumSamples(); pos += 512)
            {
                juce::AudioBuffer<float> view (o.getArrayOfWritePointers(), 2, pos, std::min (512, o.getNumSamples() - pos));
                q.processBlock (view, none);
                h3.advance (view.getNumSamples());
            }
            CHECK (o.getMagnitude (0, 0, o.getNumSamples()) < 0.0001f, juce::String ("FL playing doesn't start the beat (SYNC ") + (sync ? "on)" : "off)"));
            setParam (q, CbID::play, 1);
            for (int pos = 0; pos < o.getNumSamples(); pos += 512)
            {
                juce::AudioBuffer<float> view (o.getArrayOfWritePointers(), 2, pos, std::min (512, o.getNumSamples() - pos));
                q.processBlock (view, none);
                h3.advance (view.getNumSamples());
            }
            CHECK (o.getMagnitude (0, 0, o.getNumSamples()) > 0.05f, juce::String ("PLAY plays the beat (SYNC ") + (sync ? "on)" : "off)"));
            q.setPlayHead (nullptr);
        }
        setParam (p, CbID::sync, 1);

        // held keys
        juce::MidiBuffer on, off;
        on.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
        on.addEvent (juce::MidiMessage::noteOn (1, 62, (juce::uint8) 100), 0);
        p.processBlock (b, on);
        CHECK (p.isNoteHeld (60) && p.isNoteHeld (62) && ! p.isNoteHeld (61), "held keys are tracked (C5 and D5)");
        off.addEvent (juce::MidiMessage::noteOff (1, 60), 0);
        p.processBlock (b, off);
        CHECK (! p.isNoteHeld (60) && p.isNoteHeld (62), "letting go of a key turns it off");
        p.setPlayHead (nullptr);
    }

    { // 14
        std::cout << "[14] guide, randomize modes, pattern library, clear, undo, pitch, key, gate, tight, fades, share\n";
        CHECK (cb::numFactoryPresets() == 100, "100 factory presets");
        {
            juce::StringArray names;
            for (const auto& f : cb::factoryPresets()) names.addIfNotAlreadyThere (f.name);
            CHECK (names.size() == 100, "preset names are unique");
        }
        ChopBloomProcessor p;
        p.prepareToPlay (fs, 512);
        p.setCurrentProgram (0);
        loadTestLoops (p, { 0, 4, 6 });
        p.waitForRenders (20000);
        const auto loops = p.getLoops();
        CHECK (loops->loops[0]->leads.size() == loops->loops[0]->slices.size()
               && loops->loops[0]->punch.size() == loops->loops[0]->slices.size(), "each slice is measured (lead-in and punch)");

        // Guide: its 'x' steps always play and get the punchiest slices
        setParam (p, CbID::guide, 1);
        setParam (p, CbID::length, 1);
        std::vector<std::pair<float, int>> byPunch;
        for (int l = 0; l < cb::maxLoops; ++l)
            if (const auto& loop = loops->loops[(size_t) l])
                for (int i = 0; i < loop->numSlices(); ++i) byPunch.push_back ({ loop->punch[(size_t) i], loops->globalIndex (l, i) });
        std::sort (byPunch.begin(), byPunch.end(), [] (auto& a, auto& b) { return a.first > b.first; });
        const int punchy = juce::jmax (1, (int) byPunch.size() / 3);
        bool guideOk = true;
        for (int round = 0; round < 20; ++round)
        {
            p.randomize (ChopBloomProcessor::rndAll);
            const auto pat = p.getPattern();
            for (int i = 0; i < 16; ++i)
                if (cb::guides[1].steps[i] == 'x')
                {
                    const auto& s = pat.steps[(size_t) i];
                    const int gi = loops->globalIndex (s.loop, s.slice);
                    bool top = false;
                    for (int k = 0; k < punchy; ++k) top |= byPunch[(size_t) k].second == gi;
                    guideOk &= s.on && top;
                }
        }
        CHECK (guideOk, "Kick guide: main hits always play, on the punchiest slices");
        setParam (p, CbID::guide, 0);

        // randomize one part at a time
        auto before = p.getPattern();
        p.randomize (ChopBloomProcessor::rndSlices);
        auto after = p.getPattern();
        bool rhythmKept = true, loopKept = true;
        for (int i = 0; i < cb::maxSteps; ++i)
        {
            rhythmKept &= before.steps[(size_t) i].on == after.steps[(size_t) i].on && before.steps[(size_t) i].ratchet == after.steps[(size_t) i].ratchet;
            loopKept &= before.steps[(size_t) i].loop == after.steps[(size_t) i].loop;
        }
        CHECK (rhythmKept && loopKept, "Randomize Slices keeps the rhythm and the loops");
        before = after;
        p.randomize (ChopBloomProcessor::rndSamples);
        after = p.getPattern();
        int moved = 0;
        rhythmKept = true;
        for (int i = 0; i < 16; ++i)
        {
            moved += before.steps[(size_t) i].loop != after.steps[(size_t) i].loop;
            rhythmKept &= before.steps[(size_t) i].on == after.steps[(size_t) i].on;
        }
        CHECK (moved == 16 && rhythmKept, "Randomize Samples moves every step to another loop, rhythm kept");

        // pattern library
        const auto slicesBefore = p.getPattern();
        p.applyRhythm (2); // Four on the Floor
        auto pat = p.getPattern();
        bool libOk = true;
        for (int i = 0; i < 16; ++i)
            libOk &= pat.steps[(size_t) i].on == (cb::rhythms[2].steps[i] != '.')
                  && pat.steps[(size_t) i].slice == slicesBefore.steps[(size_t) i].slice;
        CHECK (libOk && p.currentRhythm == 2, "pattern library sets the rhythm and keeps slice choices");
        p.applyRhythm (14); // Reverse Tails
        pat = p.getPattern();
        bool hasRev = false;
        for (int i = 0; i < 16; ++i) hasRev |= pat.steps[(size_t) i].reverse;
        CHECK (hasRev, "rhythms can reverse steps");
        p.randomize (ChopBloomProcessor::rndPitch);
        p.clearPart (ChopBloomProcessor::clrPitch);
        pat = p.getPattern();
        bool flat = true;
        for (const auto& st : pat.steps) flat &= st.pitch == 0;
        CHECK (flat, "Clear Pitch");

        // undo / redo
        juce::Thread::sleep (400);
        const auto snap = p.getPattern();
        auto st = snap.steps[3]; st.pitch = 7; p.setStep (3, st);
        st.pitch = 9; p.setStep (3, st); // quick second edit joins the first
        CHECK (p.undo() && p.getPattern().steps[3].pitch == snap.steps[3].pitch, "one undo reverts a quick run of edits");
        CHECK (p.redo() && p.getPattern().steps[3].pitch == 9, "redo");

        // fade in survives save/restore
        st = p.getPattern().steps[5]; st.fadeIn = 0.4f; st.fade = 0.3f; p.setStep (5, st);
        {
            ChopBloomProcessor q;
            juce::MemoryBlock mb;
            p.getStateInformation (mb);
            q.setStateInformation (mb.getData(), (int) mb.getSize());
            CHECK (std::abs (q.getPattern().steps[5].fadeIn - 0.4f) < 0.001f && std::abs (q.getPattern().steps[5].fade - 0.3f) < 0.001f,
                   "fade in and fade out are saved");
        }

        // gate shortens hits
        auto energy = [&] (float gateValue) {
            ChopBloomProcessor q;
            q.prepareToPlay (fs, 512);
            q.setCurrentProgram (0);
            loadTestLoops (q, { 4 });
            q.waitForRenders (20000);
            setParam (q, CbID::gate, gateValue);
            setParam (q, CbID::play, 1);
            juce::AudioBuffer<float> b (2, (int) fs * 2);
            run (q, b, 512);
            return b.getRMSLevel (0, 0, b.getNumSamples());
        };
        const float full = energy (1.0f), gated = energy (0.25f);
        CHECK (gated < full * 0.85f, "Gate shortens the slices (" + juce::String (gated / full, 2) + ")");

        // global pitch and key target, without speed change
        {
            ChopBloomProcessor q;
            q.prepareToPlay (fs, 512);
            q.setCurrentProgram (0);
            setParam (q, CbID::bpm, 120);
            CHECK (q.loadFile (0, writeWav (sine (fs, 220, 4.0), fs, "chopbloom pitch 120 bpm.wav")).isEmpty(), "load tone");
            q.waitForRenders (20000);
            const int len0 = q.getLoops()->loops[0]->playLength();
            setParam (q, CbID::pitch, 12);
            juce::MessageManager::getInstance()->runDispatchLoopUntil (400);
            q.waitForRenders (20000);
            const auto l = q.getLoops()->loops[0];
            CHECK (std::abs (frequency (*l->audio, fs) - 440.0) < 8.0, "Pitch +12 doubles the pitch (" + juce::String (frequency (*l->audio, fs), 1) + " Hz)");
            CHECK (std::abs (l->playLength() - len0) < 64, "Pitch keeps the length");

            ChopBloomProcessor k;
            k.prepareToPlay (fs, 512);
            k.setCurrentProgram (0);
            loadTestLoops (k, { 4, 6 }); // Fm and Gm
            setParam (k, CbID::keyMatch, 1);
            setParam (k, CbID::keyTarget, 1 + 12 + 2); // D minor
            juce::MessageManager::getInstance()->runDispatchLoopUntil (300);
            k.waitForRenders (20000);
            bool inKey = true;
            for (const auto& x : k.getLoops()->loops)
                if (x && x->effectiveKey() >= 0) inKey &= ((x->effectiveKey() + (x->effectiveMinor() ? 3 : 0) + juce::roundToInt (x->totalShift())) % 12 + 12) % 12 == 5; // D minor or its relative F major
            CHECK (inKey, "Key target moves every tonal loop to D minor (or F major)");
            CHECK (k.songKey().startsWith ("D") && k.songKey().endsWith ("min"), "song key shows " + k.songKey());
        }

        // share file round trip, then Clear All
        juce::String problem;
        const auto shareFile = p.saveShareFile ("ChopBloom test kit", problem);
        CHECK (shareFile.existsAsFile() && shareFile.hasFileExtension ("cbshare"), "share file saved " + problem);
        const auto patBefore = p.getPattern();
        const int slicesTotal = p.getLoops()->totalSlices();
        p.clearAll();
        CHECK (p.getLoops()->isEmpty(), "Clear All removes the loops");
        CHECK (p.loadShareFile (shareFile), "share file opens");
        CHECK (p.getLoops()->totalSlices() == slicesTotal && p.getPattern().steps[5].fadeIn > 0.3f
               && p.getPattern().steps[3].pitch == patBefore.steps[3].pitch, "share file brings back loops, slices and steps");
        shareFile.deleteFile();
    }

    { // 22
        std::cout << "[22] Simple view cues (Serato-style)\n";
        ChopBloomProcessor p;
        loadTestLoops (p, { 0 });
        p.prepareToPlay (48000, 512);
        p.waitForRenders (10000);
        setParam (p, CbID::play, 0);
        int set = 0; for (auto& q : p.getLoops()->loops[0]->cues) set += q.start >= 0;
        CHECK (set > 0, "loading a sample fills its pads");
        p.simplePadsOn = true; p.padLoop = 0;
        auto pad = [&] (int k, int offAt) {
            juce::AudioBuffer<float> b (2, 24000); b.clear();
            juce::MidiBuffer m;
            m.addEvent (juce::MidiMessage::noteOn (1, cb::cueFirstNote + k, (juce::uint8) 100), 0);
            if (offAt > 0) m.addEvent (juce::MidiMessage::noteOff (1, cb::cueFirstNote + k), offAt);
            run (p, b, 512, &m);
            juce::AudioBuffer<float> tail (2, 24000); tail.clear(); run (p, tail, 512);
            return std::make_pair (b.getRMSLevel (0, 12000, 12000), tail.getRMSLevel (0, 0, 24000));
        };
        cb::Cue c; c.start = 0;
        p.setCue (0, 0, c);
        const auto held = pad (0, 1000);
        CHECK (held.first < 0.002f, "Hold: letting go stops the cue");
        setParam (p, CbID::cueHold, 0);
        const auto trig = pad (0, 1000);
        CHECK (trig.first > 0.005f, "Trigger: one tap plays the cue through");
        setParam (p, CbID::cueHold, 1);
        c.end = 4800; p.setCue (0, 0, c);
        CHECK (p.getLoops()->loops[0]->cues[0].end == 4800, "a cue keeps its end point");
        CHECK (pad (0, 0).first < 0.002f, "a cue stops at its end point");
        p.setCue (0, 1, {});
        CHECK (pad (1, 0).first < 1.0e-5f, "an empty pad is silent");
        // autoset keeps favourites
        auto fav = p.getLoops()->loops[0]->cues[3]; fav.start = 1234; fav.favorite = true; p.setCue (0, 3, fav);
        p.autoset (0, ChopBloomProcessor::autoSlice);
        CHECK (p.getLoops()->loops[0]->cues[3].start == 1234, "Autoset leaves a favourite alone");
        CHECK (p.getLoops()->loops[0]->cues[0].start == 0 && p.getLoops()->loops[0]->cues[1].start > 0, "Slice spreads the pads");
        CHECK (p.undo() && p.getLoops()->loops[0]->cues[3].start == 1234, "Autoset can be undone");
        // quantize and grid
        p.setGrid (0, 100, 0);
        const auto& lp = *p.getLoops()->loops[0];
        const double step = (double) lp.length() / lp.beats / 8.0;
        const int snapped = p.snapToGrid (0, 100 + (int) (step * 3.4));
        CHECK (std::abs (snapped - (100 + (int) std::round (step * 3))) <= 1, "Quantize snaps to 1/8 beat from the grid");
        // source player
        p.playSource (0, 0);
        juce::AudioBuffer<float> b (2, 4800); b.clear(); run (p, b, 512);
        CHECK (p.isSourcePlaying() && b.getMagnitude (0, 4800) > 0.01f, "the source player plays");
        p.metronomeOn = true;
        { juce::AudioBuffer<float> m2 (2, 48000); m2.clear(); run (p, m2, 512); CHECK (allFinite (m2), "metronome stays finite"); }
        p.stopSource();
        { juce::AudioBuffer<float> s2 (2, 4800); s2.clear(); run (p, s2, 512); }
        CHECK (! p.isSourcePlaying(), "the source player stops");
        // saved
        ChopBloomProcessor q;
        q.restoreState (p.captureState (true), true);
        CHECK (q.getLoops()->loops[0]->cues[3].favorite && q.getLoops()->loops[0]->gridOffset == 100, "cues and the grid are saved");
        CHECK (ChopBloomProcessor().simpleView, "new instances open in Simple");
    }

    { // 21
        std::cout << "[21] Serato-style key features\n";
        ChopBloomProcessor p; p.simpleView = false; p.simplePadsOn = false; // the Advanced key layouts
        loadTestLoops (p, { 4 });
        p.prepareToPlay (48000, 512);
        p.waitForRenders (10000);
        setParam (p, CbID::keyLayout, 1);
        setParam (p, CbID::play, 0);
        p.chopEvery (0, 1.0);
        CHECK (p.getLoops()->loops[0]->numSlices() == p.getLoops()->loops[0]->beats, "chop every 1/4 gives one slice per beat");
        p.sixEvenChops (0);
        CHECK (p.getLoops()->loops[0]->numSlices() == 6 && p.getLoops()->loops[0]->keySlice (5) == 5, "6 even chops: one per key");
        auto keyRms = [&] (int note, int noteOffAt = 24000) {
            juce::AudioBuffer<float> b (2, 48000); b.clear();
            juce::MidiBuffer m;
            m.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), 0);
            m.addEvent (juce::MidiMessage::noteOff (1, note), noteOffAt);
            run (p, b, 512, &m);
            juce::AudioBuffer<float> silence (2, 48000); silence.clear(); run (p, silence, 512); // let it ring out
            return b.getRMSLevel (0, 0, b.getNumSamples());
        };
        const float plain = keyRms (60);
        CHECK (plain > 0.001f, "key Q plays");
        cb::KeyFx quiet; quiet.gainDb = -24;
        p.setKeyFx (0, 0, quiet);
        CHECK (keyRms (60) < plain * 0.12f, "a key's volume works");
        cb::KeyFx dark; dark.filter = 0.0f;
        p.setKeyFx (0, 0, dark);
        CHECK (keyRms (60) < plain * 0.9f, "a key's filter takes level away");
        cb::KeyFx slow; slow.attack = 1.0f;
        p.setKeyFx (0, 0, slow);
        CHECK (keyRms (60) < plain, "a slow attack is quieter at the start");
        p.setKeyFx (0, 0, {});
        {
            cb::KeyFx f; f.gainDb = -6; f.pitch = 3; f.attack = 0.2f; f.release = 0.5f; f.filter = 0.7f;
            p.setKeyFx (0, 2, f);
            ChopBloomProcessor q;
            q.restoreState (p.captureState (true), true);
            const auto& g = q.getLoops()->loops[0]->keyFx[2];
            CHECK (std::abs (g.gainDb + 6) < 0.01f && g.pitch == 3 && std::abs (g.filter - 0.7f) < 0.01f, "key settings are saved");
            p.setKeyFx (0, 2, {});
        }
        // melody: every key plays Q's chop, so two keys give the same chop at different pitches
        // chop edits undo through the same Undo
        {
            const int before = p.getLoops()->loops[0]->numSlices();
            p.chopEvery (0, 1.0);
            CHECK (p.getLoops()->loops[0]->numSlices() != before, "chop every changed the chops");
            CHECK (p.undo() && p.getLoops()->loops[0]->numSlices() == before, "one undo puts the chops back");
            CHECK (p.redo() && p.getLoops()->loops[0]->numSlices() != before, "redo does them again");
            p.undo();
            cb::KeyFx f; f.gainDb = -12;
            p.setKeyFx (0, 1, f);
            CHECK (p.undo() && p.getLoops()->loops[0]->keyFx[1].gainDb == 0, "key settings undo");
            auto starts = p.getLoops()->loops[0]->slices;
            starts.push_back ((starts[0] + starts[1]) / 2);
            p.setMarkers (0, starts);
            CHECK (p.getLoops()->loops[0]->numSlices() == before + 1 && p.undo() && p.getLoops()->loops[0]->numSlices() == before,
                   "an added cut can be undone");
        }
        {
            juce::String problem;
            CHECK (p.togglePreview (problem) && p.isPreviewing(), "preview starts");
            juce::AudioBuffer<float> b (2, 4096); b.clear(); run (p, b, 512);
            CHECK (b.getMagnitude (0, 4096) > 0.0001f, "preview plays the dragged file");
            CHECK (! p.togglePreview (problem) && ! p.isPreviewing(), "preview stops");
            cb::KeyFx r; r.reverse = true;
            p.setKeyFx (0, 4, r);
            ChopBloomProcessor q;
            q.restoreState (p.captureState (true), true);
            CHECK (q.getLoops()->loops[0]->keyFx[4].reverse && q.simpleView == p.simpleView, "key reverse and the view are saved");
            p.setKeyFx (0, 4, {});
        }
        p.melodyNote = 60;
        const float m1 = keyRms (62), m2 = keyRms (66);
        CHECK (m1 > 0.001f && m2 > 0.001f, "melody mode plays on other keys");
        p.melodyNote = -1;
        // mono: a second key cuts off the first
        setParam (p, CbID::monoKeys, 1);
        {
            juce::AudioBuffer<float> b (2, 48000); b.clear();
            juce::MidiBuffer m;
            m.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
            m.addEvent (juce::MidiMessage::noteOn (1, 61, (juce::uint8) 100), 4800);
            run (p, b, 512, &m);
            CHECK (allFinite (b), "mono stays finite");
        }
        setParam (p, CbID::monoKeys, 0);
    }

    { // 20
        std::cout << "[20] chop length and deleting steps\n";
        ChopBloomProcessor p;
        loadTestLoops (p, { 0 });
        setParam (p, CbID::sliceMode, 3); setParam (p, CbID::count, 24); p.reslice();
        const auto loops = p.getLoops();
        const auto& l = *loops->loops[0];
        CHECK (l.numSlices() == 24, "24 equal slices");
        const int s0 = l.keySlice (0), s1 = l.keySlice (1);
        CHECK (loops->chopEnd (0, s0, cb::layoutZones, 0) == s0 + 1, "1 slice stops at the next slice");
        CHECK (loops->chopEnd (0, s0, cb::layoutZones, 2) == s0 + 3, "3 slices");
        CHECK (loops->chopEnd (0, s0, cb::layoutZones, 4) == s1, "to next key stops where the next key starts");
        CHECK (loops->chopEnd (0, l.keySlice (5), cb::layoutZones, 4) == 24, "the last key plays to the end");
        CHECK (loops->chopEnd (0, 3, cb::layoutZones, 5) == 24, "to end of loop");
        CHECK (loops->chopEnd (0, 3, cb::layoutClassic, 4) == 4, "Classic: to next key is one slice");
        CHECK (ChopBloomProcessor().currentParams().chopLength == 4, "To next key by default");

        setParam (p, CbID::length, 1);
        auto pat = p.getPattern();
        for (int i = 0; i < 16; ++i) { pat.steps[(size_t) i] = {}; pat.steps[(size_t) i].pitch = i - 6; pat.steps[(size_t) i].on = i % 2 == 0; }
        p.setPattern (pat);
        p.deleteStep (2);
        CHECK (p.stepCount() == 15 && p.getPattern().steps[2].pitch == -3, "delete step slides the rest left and shortens the beat");
        CHECK (p.undo() && p.stepCount() == 16 && p.getPattern().steps[2].pitch == -4, "undo brings the step and the length back");
        p.removeEmptySteps();
        CHECK (p.stepCount() == 8 && p.getPattern().steps[1].pitch == -4 && p.getPattern().steps[7].pitch == 8, "remove empty steps keeps only the on steps");
        {
            ChopBloomProcessor q;
            q.restoreState (p.captureState (true), true);
            CHECK (q.stepCount() == 8, "the shorter beat is saved");
        }
        {
            juce::String problem;
            auto f = p.renderToFile (2, problem);
            CHECK (f.existsAsFile(), "an 8-step custom beat renders");
            f.deleteFile();
        }
        p.setListLength (2);
        CHECK (p.stepCount() == 32, "picking from the list drops the custom length");
    }

    { // 19
        std::cout << "[19] 1.5.0 additions\n";
        juce::AudioFormatManager fm; fm.registerBasicFormats();
        auto renderRms = [&] (ChopBloomProcessor& p, bool& finite) {
            juce::String problem;
            auto f = p.renderToFile (2, problem);
            std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f));
            double sum = 0; finite = true; int n = 0;
            if (r)
            {
                juce::AudioBuffer<float> b (2, (int) r->lengthInSamples);
                r->read (&b, 0, (int) r->lengthInSamples, 0, true, true);
                n = b.getNumSamples();
                for (int ch = 0; ch < 2; ++ch)
                    for (int i = 0; i < n; ++i) { const float x = b.getSample (ch, i); if (! std::isfinite (x)) finite = false; sum += x * x; }
            }
            r.reset(); f.deleteFile();
            return n > 0 ? std::sqrt (sum / (2.0 * n)) : 0.0;
        };
        ChopBloomProcessor p;
        loadTestLoops (p, { 0 });
        setParam (p, CbID::length, 1);
        auto allSteps = [&] (std::function<void (cb::Step&)> f) {
            auto pat = p.getPattern();
            const int n = p.getLoops()->loops[0]->numSlices();
            for (int i = 0; i < cb::maxSteps; ++i) { auto& s = pat.steps[(size_t) i]; s = {}; s.loop = 0; s.slice = i % n; f (s); }
            p.setPattern (pat);
        };
        bool fin = true;
        allSteps ([] (cb::Step&) {});
        const double base = renderRms (p, fin);
        CHECK (base > 0.01 && fin, "the test beat makes sound");
        allSteps ([] (cb::Step& s) { s.gainDb = -24; });
        CHECK (renderRms (p, fin) < base * 0.12, "step volume -24 dB is much quieter");
        allSteps ([] (cb::Step& s) { s.gate = 0.1f; });
        CHECK (renderRms (p, fin) < base * 0.8, "a short step gate is quieter");
        allSteps ([] (cb::Step&) {});
        p.setMute (0, true);
        CHECK (renderRms (p, fin) < 1.0e-4, "a muted loop is silent in the beat");
        p.setSolo (0, true);
        CHECK (! p.getLoops()->loops[0]->mute && renderRms (p, fin) > base * 0.9, "solo un-mutes and plays");
        p.setSolo (0, false);
        // save and restore keep mute, gate and volume
        p.setMute (0, true);
        allSteps ([] (cb::Step& s) { s.gate = 0.4f; s.gainDb = -6; });
        {
            ChopBloomProcessor q;
            q.restoreState (p.captureState (true), true);
            CHECK (q.getLoops()->loops[0] && q.getLoops()->loops[0]->mute, "mute is saved with the project");
            CHECK (std::abs (q.getPattern().steps[3].gate - 0.4f) < 0.001f && std::abs (q.getPattern().steps[3].gainDb + 6) < 0.001f,
                   "step gate and volume are saved");
        }
        p.setMute (0, false);
        allSteps ([] (cb::Step&) {});

        // effect slots: every type stays finite and makes sound, a closed filter is darker/quieter
        for (int t = 1; t < cb::fxCount; ++t)
        {
            setParam (p, CbID::masterFx, (float) t); setParam (p, CbID::masterFxAmt, 0.8f);
            const double v = renderRms (p, fin);
            CHECK (fin && v > 0.001, juce::String ("master ") + cb::fxNames[t] + " is finite and audible");
        }
        setParam (p, CbID::masterFx, 0);
        {
            ChopBloomProcessor h; // a bright pluck: little below the closed filter
            loadTestLoops (h, { 5 });
            const double open = renderRms (h, fin);
            setParam (h, CbID::masterFx, (float) cb::fxFilter); setParam (h, CbID::masterFxAmt, 1.0f);
            const double closed = renderRms (h, fin);
            CHECK (closed < open * 0.8, "a closed filter takes the highs away");
        }
        for (auto id : { CbID::crushFx, CbID::spaceFx })
        {
            setParam (p, id, (float) cb::fxDistortion);
            allSteps ([id] (cb::Step& s) { s.bus = id == CbID::crushFx ? 1 : 2; });
            CHECK (renderRms (p, fin) > 0.001 && fin, juce::String (id) + " slot works");
            setParam (p, id, 0);
        }
        allSteps ([] (cb::Step&) {});

        // shift
        {
            auto pat = p.getPattern();
            for (int i = 0; i < 16; ++i) pat.steps[(size_t) i].pitch = i - 6;
            p.setPattern (pat);
            p.shiftPattern (1);
            auto q = p.getPattern();
            CHECK (q.steps[0].pitch == 9 && q.steps[1].pitch == -6 && q.steps[15].pitch == 8, "shift right wraps the last step to the start");
            p.shiftPattern (-1);
            CHECK (p.getPattern().steps[0].pitch == -6, "shift left puts it back");
            CHECK (p.undo() && p.getPattern().steps[0].pitch == 9, "shifts can be undone");
        }
        // odd lengths
        setParam (p, CbID::length, 5);
        {
            juce::String problem;
            auto f = p.renderToFile (2, problem);
            CHECK (f.existsAsFile(), "14 steps (7/8) renders");
            f.deleteFile();
        }
        setParam (p, CbID::length, 1);
        // slicing
        setParam (p, CbID::sliceMode, 4);
        p.reslice();
        CHECK (p.getLoops()->loops[0]->numSlices() == 1, "One Shot is one slice");
        setParam (p, CbID::sliceMode, 0);
        setParam (p, CbID::sliceDrum, 0);
        p.reslice();
        const int plain = p.getLoops()->loops[0]->numSlices();
        setParam (p, CbID::sliceDrum, 1);
        p.reslice();
        CHECK (p.getLoops()->loops[0]->numSlices() >= plain, "Drum finds at least as many hits");
        setParam (p, CbID::sliceDrum, 0);
        // scale
        {
            const auto j = cb::analysis::scaleJumps (0);
            auto has = [&] (int v) { return std::find (j.begin(), j.end(), v) != j.end(); };
            CHECK (has (2) && has (7) && has (12) && has (-12) && ! has (1) && ! has (6), "C major jumps stay in the scale");
            const auto m = cb::analysis::scaleJumps (12 + 9); // A minor
            CHECK (std::find (m.begin(), m.end(), 3) != m.end() && std::find (m.begin(), m.end(), 4) == m.end(), "minor uses the minor scale");
        }
        // pattern library
        int dotted = 0, triplet = 0;
        for (int i = 0; i < cb::numRhythms; ++i) { dotted += cb::rhythms[i].feel == cb::feelDotted; triplet += cb::rhythms[i].feel == cb::feelTriplet; }
        CHECK (cb::numRhythms == 24 && dotted >= 4 && triplet >= 4, "the library has dotted and triplet patterns");
        CHECK (std::string (cb::rhythms[8].name) == "Garage Skip", "old pattern numbers are unchanged");
    }

    { // 18
        std::cout << "[18] rearranging steps\n";
        ChopBloomProcessor p;
        loadTestLoops (p, { 0 });
        setParam (p, CbID::length, 1); // 16 steps
        auto pat = p.getPattern();
        const int n = p.getLoops()->loops[0]->numSlices();
        for (int i = 0; i < 16; ++i) { pat.steps[(size_t) i] = {}; pat.steps[(size_t) i].slice = i % n; pat.steps[(size_t) i].pitch = i - 6; }
        p.setPattern (pat);
        p.moveStep (2, 5, false);
        auto q = p.getPattern();
        CHECK (q.steps[5].pitch == -4 && q.steps[2].pitch == -3 && q.steps[4].pitch == -1 && q.steps[6].pitch == 0, "move right shifts the steps between");
        p.moveStep (5, 2, false);
        q = p.getPattern();
        bool back = true; for (int i = 0; i < 16; ++i) back = back && q.steps[(size_t) i].pitch == i - 6;
        CHECK (back, "move left puts it back");
        p.moveStep (1, 9, true);
        q = p.getPattern();
        CHECK (q.steps[9].pitch == -5 && q.steps[1].pitch == -5 && q.steps[8].pitch == 2, "Option copies over the target");
        CHECK (p.undo() && p.getPattern().steps[9].pitch == 3, "undo takes the copy back");
        p.moveStep (3, 20, false);
        CHECK (p.getPattern().steps[3].pitch == -3, "out of range does nothing");
    }

    { // 17
        std::cout << "[17] key layouts (Zones and Classic), choosing key slices, old projects keep Classic, colours\n";
        ChopBloomProcessor p; p.simpleView = false; p.simplePadsOn = false; // the Advanced key layouts
        p.prepareToPlay (fs, 512);
        p.setCurrentProgram (0);
        loadTestLoops (p, { 0, 4, 6, 8 });
        p.waitForRenders (20000);
        CHECK (p.keyLayout() == cb::layoutZones, "new ChopBloom uses the Zones layout");
        const auto loops = p.getLoops();
        int l = -1, sl = -1;
        bool zonesOk = true;
        for (int z = 0; z < cb::maxLoops; ++z)
            for (int k = 0; k < cb::zoneKeys; ++k)
            {
                const bool hit = loops->mapNote (cb::zoneStart[z] + k, cb::layoutZones, l, sl);
                const int want = loops->loops[(size_t) z]->keySlice (k); // -1 when the loop has fewer slices than keys
                zonesOk &= want < 0 ? ! hit : (hit && l == z && sl == want);
            }
        CHECK (zonesOk, "every zone key plays its own sample (Q=C5 sample 1, 5 sample 2, Z sample 3, G sample 4)");
        CHECK (! loops->mapNote (72, cb::layoutZones, l, sl) && ! loops->mapNote (47, cb::layoutZones, l, sl), "keys outside the zones are silent");
        const int n0 = loops->loops[0]->numSlices();
        CHECK (loops->loops[0]->keySlice (0) == 0 && (n0 <= 6 || loops->loops[0]->keySlice (5) > loops->loops[0]->keySlice (4)),
               "automatic key slices start at slice 1 and spread through the loop");
        CHECK (loops->mapNote (61, cb::layoutClassic, l, sl) && l == 0 && sl == 1, "Classic: C#5 plays slice 2");
        // choose a slice for a key
        p.setKeySlice (1, 2, 3);
        CHECK (p.getLoops()->mapNote (cb::zoneStart[1] + 2, cb::layoutZones, l, sl) && l == 1 && sl == 3, "a chosen slice goes on its key");
        CHECK (p.getLoops()->noteFor (1, 3, cb::layoutZones) == cb::zoneStart[1] + 2, "the step panel can name the key for a slice");
        // MIDI through the engine
        {
            juce::MidiBuffer m;
            m.addEvent (juce::MidiMessage::noteOn (1, 48, (juce::uint8) 110), 0);
            juce::AudioBuffer<float> o (2, 8192);
            run (p, o, 512, &m);
            CHECK (o.getMagnitude (0, 0, o.getNumSamples()) > 0.01f, "Z (C4) plays sample 3 in Zones");
            CHECK (p.isSliceHeld (2, p.getLoops()->loops[2]->keySlice (0)), "the held key lights its slice");
        }
        // saved with the project
        {
            juce::MemoryBlock mb;
            p.getStateInformation (mb);
            ChopBloomProcessor q;
            q.setStateInformation (mb.getData(), (int) mb.getSize());
            CHECK (q.keyLayout() == cb::layoutZones && q.getLoops()->loops[1] && q.getLoops()->loops[1]->keySlices[2] == 3,
                   "key layout and chosen key slices are saved");
            // an older project (no key layout saved) keeps the Classic keys it was made with
            auto st = q.captureState (true);
            auto params = st.getChildWithName (q.apvts.state.getType());
            for (int i = params.getNumChildren(); --i >= 0;)
                if (params.getChild (i).getProperty ("id").toString() == CbID::keyLayout) params.removeChild (i, nullptr);
            ChopBloomProcessor old;
            old.restoreState (st, true);
            CHECK (old.keyLayout() == cb::layoutClassic, "projects from before Zones open in Classic");
            // a settings-only preset without it leaves the layout alone
            ChopBloomProcessor pre;
            pre.restoreState (st, false);
            CHECK (pre.keyLayout() == cb::layoutZones, "old presets don't change the key layout");
        }
        // colours
        {
            const auto file = cbui::Theme::file();
            const bool had = file.existsAsFile();
            juce::MemoryBlock backup;
            if (had) file.loadFileAsData (backup);
            auto t = cbui::Theme::preset (2);
            t.c[cbui::Theme::sample1] = juce::Colour (0xff123456);
            CHECK (t.save(), "colours save");
            cbui::Theme back;
            back.load();
            CHECK (back.c[cbui::Theme::sample1] == juce::Colour (0xff123456) && back.c[cbui::Theme::accentB] == cbui::Theme::preset (2).c[cbui::Theme::accentB],
                   "colours load back");
            bool differ = true;
            for (int i = 1; i < cbui::Theme::numPresets; ++i) differ &= cbui::Theme::preset (i).c[cbui::Theme::accentA] != cbui::Theme::preset (0).c[cbui::Theme::accentA];
            CHECK (differ, "themes differ from the default");
            if (had) file.replaceWithData (backup.getData(), backup.getSize()); else file.deleteFile();
        }
    }

    if (argc > 1)
    { // 11
        std::cout << "[11] editor snapshots\n";
        juce::File dir (juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]));
        dir.createDirectory();
        ChopBloomProcessor p; p.prepareToPlay (fs, 512);
        loadTestLoops (p, { 0, 2, 4, 6 });
        p.setCurrentProgram (13);
        p.waitForRenders (20000);
        setParam (p, CbID::play, 1);
        juce::AudioBuffer<float> b (2, 30000); run (p, b, 512);
        {
            // the Simple view, as new instances open
            CHECK (ChopBloomProcessor().simpleView, "new instances open in the Simple view");
            p.editorWidth = 1180;
            std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
            if (auto* t = dynamic_cast<juce::Timer*> (ed.get())) t->stopTimer();
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            juce::PNGImageFormat png;
            juce::FileOutputStream os (dir.getChildFile ("ChopBloom_Simple.png"));
            os.setPosition (0); os.truncate();
            png.writeImageToStream (img, os);
            if (auto* ce = dynamic_cast<ChopBloomEditor*> (ed.get()))
            {
                ce->getContent().setSimpleForTest (false); // Simple -> Advanced must bring everything back
                auto img2 = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
                juce::FileOutputStream os2 (dir.getChildFile ("ChopBloom_SimpleToAdvanced.png"));
                os2.setPosition (0); os2.truncate();
                png.writeImageToStream (img2, os2);
                p.simpleView = true;
            }
        }
        p.simpleView = false; // the rest of the snapshots show the Advanced view
        for (int w : { 1180, 1600, 820 })
        {
            p.editorWidth = w;
            std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
            CHECK (ed->getWidth() == w && std::abs (ed->getHeight() - w * 720.0 / 1180.0) <= 1.0, "editor size " + juce::String (w));
            if (auto* t = dynamic_cast<juce::Timer*> (ed.get())) t->stopTimer();
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            juce::PNGImageFormat png;
            auto out = dir.getChildFile ("ChopBloom_UI_" + juce::String (w) + ".png");
            out.deleteFile();
            juce::FileOutputStream os (out);
            CHECK (png.writeImageToStream (img, os), "snapshot written");
        }
        {
            p.editorWidth = 1180;
            std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
            auto* ce = dynamic_cast<ChopBloomEditor*> (ed.get());
            CHECK (ce != nullptr, "editor type");
            if (auto* t = dynamic_cast<juce::Timer*> (ed.get())) t->stopTimer();
            auto shot = [&] (const juce::String& name) {
                ce->getContent().tick();
                auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
                auto out = dir.getChildFile ("ChopBloom_" + name + ".png");
                out.deleteFile();
                juce::FileOutputStream os (out);
                juce::PNGImageFormat png;
                CHECK (png.writeImageToStream (img, os), "snapshot " + name);
            };
            ce->getContent().showTab (1); shot ("Keyboard");
            ce->getContent().showColours (true); shot ("Colors"); ce->getContent().showColours (false);
            ce->getContent().showTab (2); shot ("Effects");
            ce->getContent().showTab (0); ce->getContent().openLoopEditor (1); shot ("LoopEditor");
            {
                auto* lay = p.apvts.getParameter (CbID::keyLayout);
                const float before = lay->getValue();
                lay->setValueNotifyingHost (0.0f);
                shot ("LoopEditor_Classic");
                ce->getContent().zoomWaveForTest();
                shot ("LoopEditor_Zoom");
                lay->setValueNotifyingHost (before);
            }
            ce->getContent().closeLoopEditor();
            // every theme: screenshot it and check every kind of text is readable
            const auto saved = cbui::Theme::current();
            bool readable = true;
            juce::String worst;
            for (int i = 0; i < cbui::Theme::numPresets; ++i)
            {
                cbui::Theme::current() = cbui::Theme::preset (i);
                const juce::Colour surfaces[] = { cbui::backgroundColour(), cbui::stageColour(), cbui::controlColour(),
                                                  cbui::controlColour().darker (0.35f), cbui::Theme::current().c[cbui::Theme::accentA] };
                for (auto sfc : surfaces)
                {
                    const float ink = cbui::contrastRatio (cbui::inkOn (sfc), sfc), dim = cbui::contrastRatio (cbui::dimOn (sfc), sfc);
                    if (ink < 4.5f || dim < 4.5f) { readable = false; worst << cbui::Theme::presetNames[i] << " " << sfc.toDisplayString (false) << " "; }
                }
                ce->getContent().refreshColours();
                ce->getContent().showTab (i % 3);
                shot ("Theme_" + juce::String (cbui::Theme::presetNames[i]).removeCharacters ("-"));
            }
            CHECK (readable, "every theme's text has at least 4.5:1 contrast " + worst);
            cbui::Theme::current() = saved;
            ce->getContent().refreshColours();
        }
    }

    std::cout << "\n" << (checks - failures) << "/" << checks << " checks passed\n";
    return failures == 0 ? 0 : 1;
}
