// ChopBloom - audio processor implementation
#include "ChopProcessor.h"
#include "ChopEditor.h"
#include <mutex>
#include "../third_party/signalsmith/signalsmith-stretch.h"

using APVTS = juce::AudioProcessorValueTreeState;

static const int gridDivs[] = { 4, 8, 16, 32 };
static const int lengths[] = { 8, 16, 32, 12, 24, 14 }; // new choices go at the end so saved projects keep theirs

APVTS::ParameterLayout ChopBloomProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    auto pct = [] (float v, int) { return String (roundToInt (v * 100)) + "%"; };
    auto pctBack = [] (const String& s) { return s.getFloatValue() / 100.0f; };
    auto db = [] (float v, int) { return (v > 0 ? "+" : "") + String (v, 1) + " dB"; };
    auto add01 = [&] (const char* id, const char* name, float def) {
        p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (0, 1), def,
            AudioParameterFloatAttributes().withStringFromValueFunction (pct).withValueFromStringFunction (pctBack)));
    };
    auto addDb = [&] (const char* id, const char* name, float lo, float hi, float def) {
        p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (lo, hi, 0.1f), def,
            AudioParameterFloatAttributes().withStringFromValueFunction (db)));
    };
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { CbID::sliceMode, 1 }, "Slice Mode",
                                                         StringArray { "Transient", "Loudness", "Grid", "Equal", "One Shot" }, 0));
    add01 (CbID::sens, "Sensitivity", 0.6f);
    p.push_back (std::make_unique<AudioParameterInt> (ParameterID { CbID::count, 1 }, "Slices", 2, 64, 16));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { CbID::grid, 1 }, "Grid",
                                                         StringArray { "1/4", "1/8", "1/16", "1/32" }, 2));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { CbID::keyMatch, 1 }, "Key Match", true));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { CbID::length, 1 }, "Steps",
                                                         StringArray { "8", "16", "32", "12 (3/4)", "24 (6/8)", "14 (7/8)" }, 1));
    add01 (CbID::swing, "Swing", 0.0f);
    add01 (CbID::chance, "Chance", 1.0f);
    add01 (CbID::nudge, "Nudge", 0.0f);
    add01 (CbID::randPitch, "Random Pitch", 0.0f);
    add01 (CbID::tighten, "Tight", 0.0f);
    add01 (CbID::gate, "Gate", 1.0f);
    p.push_back (std::make_unique<AudioParameterInt> (ParameterID { CbID::pitch, 1 }, "Pitch", -12, 12, 0,
        AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return (v > 0 ? "+" : "") + String (v) + " st"; })));
    {
        StringArray g;
        for (const auto& x : cb::guides) g.add (x.name);
        p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { CbID::guide, 1 }, "Guide", g, 0));
        StringArray keys { "Auto" };
        for (int k = 0; k < 24; ++k) keys.add (cb::analysis::keyName (k % 12, k >= 12));
        p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { CbID::keyTarget, 1 }, "Key", keys, 0));
    }
    add01 (CbID::crushBits, "Crush Bits", 0.5f);
    add01 (CbID::crushRate, "Crush Rate", 0.2f);
    add01 (CbID::crushTone, "Crush Tone", 0.8f);
    addDb (CbID::crushLevel, "Crush Level", -24, 6, -3);
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { CbID::delayDiv, 1 }, "Space Time",
                                                         StringArray { "1/8", "3/16", "1/4", "3/8" }, 2));
    add01 (CbID::feedback, "Space Feedback", 0.3f);
    add01 (CbID::verb, "Space Reverb", 0.4f);
    addDb (CbID::spaceLevel, "Space Level", -24, 6, -4);
    addDb (CbID::volume, "Volume", -24, 6, 0);
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { CbID::bpm, 1 }, "Tempo", NormalisableRange<float> (60, 200, 1), 120,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " BPM"; })));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { CbID::play, 1 }, "Play", false));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { CbID::sync, 1 }, "Sync", true));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { CbID::keyLayout, 1 }, "Key Layout",
                                                         StringArray { "Classic", "Zones" }, cb::layoutZones));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { CbID::sliceDrum, 1 }, "Drum Slicing", false));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { CbID::scaleLock, 1 }, "Scale Lock", false));
    {
        StringArray fx;
        for (auto* n : cb::fxNames) fx.add (n);
        p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { CbID::crushFx, 1 }, "Crush FX", fx, 0));
        add01 (CbID::crushFxAmt, "Crush FX Amount", 0.5f);
        p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { CbID::spaceFx, 1 }, "Space FX", fx, 0));
        add01 (CbID::spaceFxAmt, "Space FX Amount", 0.5f);
        p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { CbID::masterFx, 1 }, "Master FX", fx, 0));
        add01 (CbID::masterFxAmt, "Master FX Amount", 0.5f);
    }
    // new parameters always go at the end, so hosts that number them keep their automation
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { CbID::chopLength, 1 }, "Chop Length",
                 StringArray { "1 slice", "2 slices", "3 slices", "4 slices", "To next key", "To end of loop" }, 4));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { CbID::monoKeys, 1 }, "Mono Keys", false));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { CbID::cueHold, 1 }, "Cue Hold", true));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { CbID::velocity, 1 }, "Velocity", true));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { CbID::quantize, 1 }, "Quantize", false));
    return { p.begin(), p.end() };
}

ChopBloomProcessor::ChopBloomProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ChopBloom", createLayout())
{
    formats.registerBasicFormats();
    for (auto id : { CbID::sliceMode, CbID::sens, CbID::count, CbID::grid, CbID::keyMatch, CbID::keyTarget, CbID::sliceDrum })
        apvts.addParameterListener (id, this);
    loopSet = std::make_shared<cb::LoopSet>();
    renderer.startThread();
    applyFactoryPreset (0);
    startTimer (100);
}

ChopBloomProcessor::~ChopBloomProcessor()
{
    for (auto id : { CbID::sliceMode, CbID::sens, CbID::count, CbID::grid, CbID::keyMatch, CbID::keyTarget, CbID::sliceDrum })
        apvts.removeParameterListener (id, this);
    cancelPendingUpdate();
    stopTimer();
    renderer.signalThreadShouldExit();
    renderer.add ({}); // wake it
    renderer.stopThread (4000);
}

bool ChopBloomProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void ChopBloomProcessor::prepareToPlay (double sampleRate, int block)
{
    heldLow = 0; heldHigh = 0;
    engine.setParams (currentParams());
    engine.prepare (sampleRate, block);
    engine.setLoops (getLoops());
    audioPatternVersion = -1;
}

cb::Params ChopBloomProcessor::currentParams() const
{
    auto v = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    cb::Params p;
    p.length = lengths[juce::jlimit (0, 5, (int) v (CbID::length))];
    if (const int custom = customLength.load(); custom > 0) p.length = juce::jlimit (1, cb::maxSteps, custom);
    p.chopLength = (int) v (CbID::chopLength);
    p.monoKeys = v (CbID::monoKeys) > 0.5f;
    p.cueHold = v (CbID::cueHold) > 0.5f;
    p.velocity = v (CbID::velocity) > 0.5f;
    p.padLoop = padLoop.load();
    p.keysLoop = keysLoop.load();
    p.metronome = metronomeOn.load();
    p.melodyNote = melodyNote.load();
    p.swing = v (CbID::swing); p.chance = v (CbID::chance); p.nudge = v (CbID::nudge);
    p.randPitch = v (CbID::randPitch); p.tight = v (CbID::tighten); p.gate = v (CbID::gate); p.volumeDb = v (CbID::volume);
    p.crushBits = v (CbID::crushBits); p.crushRate = v (CbID::crushRate); p.crushTone = v (CbID::crushTone);
    p.crushLevelDb = v (CbID::crushLevel);
    p.delayDiv = (int) v (CbID::delayDiv); p.feedback = v (CbID::feedback); p.verb = v (CbID::verb);
    p.spaceLevelDb = v (CbID::spaceLevel);
    p.bpm = v (CbID::bpm);
    p.play = v (CbID::play) > 0.5f;
    p.keyLayout = (int) v (CbID::keyLayout);
    p.scaleLock = v (CbID::scaleLock) > 0.5f;
    p.songKey = songKeyCache.load();
    p.crushFx = (int) v (CbID::crushFx); p.crushFxAmt = v (CbID::crushFxAmt);
    p.spaceFx = (int) v (CbID::spaceFx); p.spaceFxAmt = v (CbID::spaceFxAmt);
    p.masterFx = (int) v (CbID::masterFx); p.masterFxAmt = v (CbID::masterFxAmt);
    return p;
}

void ChopBloomProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    engine.setLoops (std::atomic_load (&loopSet));
    if (patternVersion.load() != audioPatternVersion)
    {
        const juce::SpinLock::ScopedTryLockType lock (patternLock);
        if (lock.isLocked()) { engine.setPattern (pattern); audioPatternVersion = patternVersion.load(); }
    }
    int start1, size1, start2, size2;
    auditionFifo.prepareToRead (1, start1, size1, start2, size2);
    if (size1 > 0) engine.audition (auditionQueue[(size_t) start1].loop, auditionQueue[(size_t) start1].slice, auditionQueue[(size_t) start1].end);
    auditionFifo.finishedRead (size1);

    // remember which keys are held so the editor can light up their slices
    {
        juce::uint64 lo = heldLow.load(), hi = heldHigh.load();
        for (const auto m : midi)
        {
            const auto msg = m.getMessage();
            const int n = msg.getNoteNumber();
            auto& word = n < 64 ? lo : hi;
            const juce::uint64 bit = (juce::uint64) 1 << (n & 63);
            if (msg.isNoteOn()) word |= bit;
            else if (msg.isNoteOff()) word &= ~bit;
            else if (msg.isAllNotesOff() || msg.isAllSoundOff()) lo = hi = 0;
        }
        heldLow = lo; heldHigh = hi;
    }

    auto params = currentParams();
    const bool sync = apvts.getRawParameterValue (CbID::sync)->load() > 0.5f;
    cb::TimeInfo t;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) hostBpm = *b;
            // SYNC: use the DAW's tempo (loops are stretched to it too)
            if (sync && hostBpm.load() > 0) params.bpm = (float) hostBpm.load();
            // the beat only plays from PLAY; while the DAW is also playing it locks to the DAW's beat grid
            if (sync && params.play && pos->getIsPlaying())
                if (auto q = pos->getPpqPosition()) { t.ppq = *q; t.playing = true; t.bpm = params.bpm; }
        }
    if (! t.playing) t.bpm = params.bpm;
    engine.setParams (params);
    if (srcStop.exchange (false)) engine.stopSource();
    if (const int n = padOn.exchange (-1); n >= 0) midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
    if (const int n = padOff.exchange (-1); n >= 0) midi.addEvent (juce::MidiMessage::noteOff (1, n), juce::jmax (0, buffer.getNumSamples() - 1));
    if (const int sl = srcLoop.exchange (-1); sl >= 0) engine.playSource (sl, srcFrom.load());
    engine.process (buffer, midi, t);
    sourcePosUi = engine.sourcePos;
    // Preview: the dragged file, played once on top
    if (auto pv = std::atomic_load (&previewBuffer))
    {
        int pos = previewPos.load();
        const int n = juce::jmin (buffer.getNumSamples(), pv->getNumSamples() - pos);
        if (n > 0)
        {
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                buffer.addFrom (ch, 0, *pv, juce::jmin (ch, 1), pos, n);
            previewPos = pos + n;
        }
        if (previewPos.load() >= pv->getNumSamples()) std::atomic_store (&previewBuffer, std::shared_ptr<const juce::AudioBuffer<float>>());
    }
    uiStep = engine.currentStep;
    uiLoop = engine.lastLoop;
    uiPos = engine.lastPos;
    uiNote = engine.lastNote;
    midi.clear();
}

// =================================================================== loops
void ChopBloomProcessor::sliceLoop (cb::Loop& l) const
{
    auto v = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    l.leads.clear();
    l.slices = cb::analysis::slice (*l.original, l.sourceRate, (int) v (CbID::sliceMode), v (CbID::sens),
                                    (int) v (CbID::count), gridDivs[juce::jlimit (0, 3, (int) v (CbID::grid))], l.beats,
                                    v (CbID::sliceDrum) > 0.5f);
}

std::shared_ptr<cb::Loop> ChopBloomProcessor::makeLoop (juce::AudioBuffer<float> audio, double rate, const juce::String& name) const
{
    auto l = std::make_shared<cb::Loop>();
    if (audio.getNumChannels() == 1)
    {
        audio.setSize (2, audio.getNumSamples(), true, false, false);
        audio.copyFrom (1, 0, audio, 0, 0, audio.getNumSamples());
    }
    l->original = std::make_shared<const juce::AudioBuffer<float>> (std::move (audio));
    l->audio = l->original;
    l->sourceRate = rate;
    l->name = name;
    cb::analysis::guessTempo (*l);
    cb::analysis::detectKey (*l);
    sliceLoop (*l);
    return l;
}

void ChopBloomProcessor::publish (std::shared_ptr<cb::LoopSet> set)
{
    for (auto& l : set->loops)
        if (l && l->leads.size() != l->slices.size())
        {
            auto copy = std::make_shared<cb::Loop> (*l);
            cb::analysis::measureSlices (*copy);
            l = copy;
        }
    cb::analysis::matchKeys (*set, apvts.getRawParameterValue (CbID::keyMatch)->load() > 0.5f,
                             (int) apvts.getRawParameterValue (CbID::keyTarget)->load() - 1);
    auto old = std::atomic_exchange (&loopSet, std::shared_ptr<const cb::LoopSet> (set));
    graveyard.push_back (old);
    songKeyCache = songKeyIndex();
    // anything the audio thread has moved past can go
    graveyard.erase (std::remove_if (graveyard.begin(), graveyard.end() - 1,
                                     [] (const auto& s) { return s.use_count() <= 1; }), graveyard.end() - 1);
    {
        const juce::SpinLock::ScopedLockType lock (patternLock);
        clampPattern (pattern, *set);
    }
    ++patternVersion;
    requestRenders();
}

void ChopBloomProcessor::clampPattern (cb::Pattern& p, const cb::LoopSet& set) const
{
    int firstLoop = -1;
    for (int i = 0; i < cb::maxLoops; ++i) if (set.loops[(size_t) i]) { firstLoop = i; break; }
    for (auto& s : p.steps)
    {
        if (firstLoop < 0) { s.loop = 0; s.slice = 0; continue; }
        if (! set.loops[(size_t) juce::jlimit (0, cb::maxLoops - 1, s.loop)]) { s.loop = firstLoop; }
        const int n = set.loops[(size_t) s.loop]->numSlices();
        s.slice = n > 0 ? ((s.slice % n) + n) % n : 0;
    }
}

juce::String ChopBloomProcessor::loadFile (int slot, const juce::File& file)
{
    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
    if (reader == nullptr) return "Couldn't read " + file.getFileName() + ". Use WAV, AIFF, FLAC or MP3.";
    const auto maxLen = (juce::int64) (reader->sampleRate * 60.0);
    const int len = (int) juce::jmin (reader->lengthInSamples, maxLen);
    if (len < (int) (reader->sampleRate * 0.1)) return file.getFileName() + " is too short.";
    juce::AudioBuffer<float> audio ((int) juce::jlimit (1u, 2u, reader->numChannels), len);
    reader->read (&audio, 0, len, 0, true, true);
    auto loop = makeLoop (std::move (audio), reader->sampleRate, file.getFileNameWithoutExtension());
    loop->path = file.getFullPathName();
    auto set = std::make_shared<cb::LoopSet> (*getLoops());
    auto& dest = set->loops[(size_t) juce::jlimit (0, cb::maxLoops - 1, slot)];
    if (dest) { loop->mute = dest->mute; loop->solo = dest->solo; } // Replace keeps the loop's mute and solo
    dest = loop;
    publish (set);

    if (reader->lengthInSamples > maxLen) return "Loaded the first 60 seconds of " + file.getFileName() + ".";
    return {};
}

void ChopBloomProcessor::clearSlot (int slot)
{
    auto set = std::make_shared<cb::LoopSet> (*getLoops());
    set->loops[(size_t) juce::jlimit (0, cb::maxLoops - 1, slot)] = nullptr;
    publish (set);
}

juce::StringArray ChopBloomProcessor::reslice()
{
    juce::StringArray skipped;
    auto set = std::make_shared<cb::LoopSet> (*getLoops());
    for (auto& l : set->loops)
    {
        if (! l) continue;
        if (l->edited) { skipped.add (l->name); continue; }
        auto copy = std::make_shared<cb::Loop> (*l);
        sliceLoop (*copy);
        l = copy;
    }
    publish (set);
    return skipped;
}

void ChopBloomProcessor::changeLoop (int slot, const std::function<void (cb::Loop&)>& change)
{
    auto set = std::make_shared<cb::LoopSet> (*getLoops());
    auto& l = set->loops[(size_t) juce::jlimit (0, cb::maxLoops - 1, slot)];
    if (! l) return;
    auto copy = std::make_shared<cb::Loop> (*l);
    change (*copy);
    l = copy;
    publish (set);
}

void ChopBloomProcessor::resliceLoop (int slot)
{
    pushLoopUndo();
    changeLoop (slot, [this] (cb::Loop& l) { l.edited = false; sliceLoop (l); });
}

void ChopBloomProcessor::setMute (int slot, bool on) { changeLoop (slot, [on] (cb::Loop& l) { l.mute = on; if (on) l.solo = false; }); }
void ChopBloomProcessor::setSolo (int slot, bool on) { changeLoop (slot, [on] (cb::Loop& l) { l.solo = on; if (on) l.mute = false; }); }

void ChopBloomProcessor::setStretch (int slot, bool on) { changeLoop (slot, [on] (cb::Loop& l) { l.stretch = on; }); }
void ChopBloomProcessor::setKeyOverride (int slot, int key) { changeLoop (slot, [key] (cb::Loop& l) { l.keyOverride = juce::jlimit (-1, 23, key); }); }
void ChopBloomProcessor::setUserShift (int slot, int st) { changeLoop (slot, [st] (cb::Loop& l) { l.userShift = juce::jlimit (-12, 12, st); }); }

void ChopBloomProcessor::setLoopBpm (int slot, double bpm)
{
    changeLoop (slot, [bpm] (cb::Loop& l) {
        l.bpm = juce::jlimit (40.0, 300.0, bpm);
        l.beats = juce::jmax (1, (int) std::round (l.length() / l.sourceRate * l.bpm / 60.0));
    });
}

// =================================================================== stretching
bool ChopBloomProcessor::isSynced() const
{
    return hostBpm.load() > 0 && apvts.getRawParameterValue (CbID::sync)->load() > 0.5f;
}

double ChopBloomProcessor::targetBpm() const
{
    // SYNC on in a DAW: the DAW's tempo. Otherwise the tempo box.
    return isSynced() ? hostBpm.load() : (double) apvts.getRawParameterValue (CbID::bpm)->load();
}

bool ChopBloomProcessor::isSliceHeld (int loop, int slice) const
{
    const auto loops = getLoops();
    const int layout = (int) apvts.getRawParameterValue (CbID::keyLayout)->load();
    const juce::uint64 words[2] = { heldLow.load(), heldHigh.load() };
    for (int w = 0; w < 2; ++w)
        for (juce::uint64 bits = words[w]; bits != 0; bits &= bits - 1)
        {
            int b = 0;
            while (((bits >> b) & 1u) == 0) ++b;
            int l = -1, sl = -1;
            if (loops->mapNote (w * 64 + b, layout, l, sl) && l == loop && sl == slice) return true;
        }
    return false;
}

int ChopBloomProcessor::keyLayout() const { return (int) apvts.getRawParameterValue (CbID::keyLayout)->load(); }

void ChopBloomProcessor::setKeySlice (int slot, int key, int slice)
{
    pushLoopUndo();
    if (key < 0 || key >= cb::zoneKeys) return;
    changeLoop (slot, [key, slice] (cb::Loop& l) { l.keySlices[(size_t) key] = slice; });
}

void ChopBloomProcessor::resetKeySlices (int slot)
{
    pushLoopUndo();
    changeLoop (slot, [] (cb::Loop& l) { l.keySlices.fill (-1); });
}

void ChopBloomProcessor::RenderThread::add (RenderJob job)
{
    {
        const std::lock_guard<std::mutex> g (lock);
        if (job.original)
        {
            // a newer request for the same slot replaces the waiting one
            queue.erase (std::remove_if (queue.begin(), queue.end(), [&] (const RenderJob& j) { return j.slot == job.slot; }), queue.end());
            queue.push_back (std::move (job));
        }
    }
    wake.signal();
}

std::vector<ChopBloomProcessor::RenderJob> ChopBloomProcessor::RenderThread::takeResults()
{
    const std::lock_guard<std::mutex> g (lock);
    std::vector<RenderJob> out;
    out.swap (done);
    return out;
}

bool ChopBloomProcessor::RenderThread::busy() const
{
    const std::lock_guard<std::mutex> g (lock);
    return working.load() || ! queue.empty() || ! done.empty();
}

void ChopBloomProcessor::RenderThread::run()
{
    while (! threadShouldExit())
    {
        RenderJob job;
        {
            const std::lock_guard<std::mutex> g (lock);
            if (! queue.empty())
            {
                job = queue.front();
                queue.erase (queue.begin());
                working = true;
            }
        }
        if (! job.original) { wake.wait (200); continue; }

        const auto& in = *job.original;
        const int inLen = in.getNumSamples();
        const int outLen = juce::jmax (64, (int) std::round (inLen * job.ratio));
        auto out = std::make_shared<juce::AudioBuffer<float>> (2, outLen);
        out->clear();
        signalsmith::stretch::SignalsmithStretch<float> stretch;
        stretch.presetDefault (2, (float) job.rate);
        stretch.setTransposeSemitones (job.shift);
        const float* inputs[2] = { in.getReadPointer (0), in.getReadPointer (1) };
        float* outputs[2] = { out->getWritePointer (0), out->getWritePointer (1) };
        if (! stretch.exact (inputs, inLen, outputs, outLen))
        {
            // too short to stretch: plain resample keeps it usable
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < outLen; ++i)
                    outputs[c][i] = inputs[c][juce::jlimit (0, inLen - 1, (int) ((juce::int64) i * inLen / outLen))];
        }
        job.result = out;
        {
            const std::lock_guard<std::mutex> g (lock);
            done.push_back (std::move (job));
            working = false;
        }
    }
}

static bool same (double a, double b) { return std::abs (a - b) < 1.0e-4; }

void ChopBloomProcessor::requestRenders()
{
    const auto loops = getLoops();
    const double target = targetBpm();
    for (int i = 0; i < cb::maxLoops; ++i)
    {
        const auto& l = loops->loops[(size_t) i];
        if (! l) { requestedFor[(size_t) i] = nullptr; continue; }
        const double wanted = l->stretch && target > 0 ? l->bpm / target : 1.0;
        const double ratio = juce::jlimit (0.5, 2.0, wanted);
        const bool clamped = wanted < 0.4999 || wanted > 2.0001;
        const float shift = l->totalShift() + globalShift();
        if (same (ratio, l->renderedRatio) && std::abs (shift - l->renderedShift) < 0.01f && l->audio)
        {
            if (clamped != l->clamped) changeLoop (i, [clamped] (cb::Loop& x) { x.clamped = clamped; });
            continue;
        }
        if (requestedFor[(size_t) i] == l->original.get() && same (requested[(size_t) i].first, ratio)
            && std::abs (requested[(size_t) i].second - shift) < 0.01f) continue; // already on its way
        requestedFor[(size_t) i] = l->original.get();
        requested[(size_t) i] = { ratio, shift };
        RenderJob job;
        job.slot = i; job.original = l->original; job.rate = l->sourceRate; job.ratio = ratio; job.shift = shift;
        if (same (ratio, 1.0) && std::abs (shift) < 0.01f)
        {
            job.result = l->original; // nothing to do
            changeLoop (i, [job] (cb::Loop& x) {
                if (x.original == job.original) { x.audio = job.result; x.renderedRatio = 1; x.renderedShift = 0; x.clamped = false; }
            });
            continue;
        }
        renderer.add (std::move (job));
    }
}

void ChopBloomProcessor::collectRenders()
{
    for (auto& job : renderer.takeResults())
    {
        auto loops = getLoops();
        const auto& l = loops->loops[(size_t) job.slot];
        if (! l || l->original != job.original) continue;
        const double target = targetBpm();
        const double ratio = juce::jlimit (0.5, 2.0, l->stretch && target > 0 ? l->bpm / target : 1.0);
        if (! same (ratio, job.ratio) || std::abs (l->totalShift() + globalShift() - job.shift) > 0.01f) continue; // outdated
        const double wanted = l->stretch && target > 0 ? l->bpm / target : 1.0;
        changeLoop (job.slot, [job, wanted] (cb::Loop& x) {
            x.audio = job.result;
            x.renderedRatio = job.ratio;
            x.renderedShift = job.shift;
            x.clamped = wanted < 0.4999 || wanted > 2.0001;
        });
    }
}

bool ChopBloomProcessor::rendersPending() const { return renderer.busy(); }

bool ChopBloomProcessor::waitForRenders (int timeoutMs)
{
    const auto end = juce::Time::getMillisecondCounter() + (juce::uint32) timeoutMs;
    requestRenders();
    while (juce::Time::getMillisecondCounter() < end)
    {
        collectRenders();
        if (! renderer.busy()) { collectRenders(); return true; }
        juce::Thread::sleep (5);
    }
    return false;
}

void ChopBloomProcessor::timerCallback()
{
    collectRenders();
    songKeyCache = songKeyIndex();
    // follow tempo changes once they settle, so dragging the tempo doesn't queue dozens of renders
    const double target = targetBpm();
    if (std::abs (target - pendingTarget) > 0.01) { pendingTarget = target; stableTicks = 0; }
    else if (std::abs (target - lastTarget) > 0.01 && ++stableTicks >= 3) { lastTarget = target; requestRenders(); }
    if (std::abs (globalShift() - lastPitch) > 0.01f) { lastPitch = globalShift(); requestRenders(); }
}

void ChopBloomProcessor::setMarkers (int slot, std::vector<int> starts)
{
    pushLoopUndo();
    auto set = std::make_shared<cb::LoopSet> (*getLoops());
    auto& l = set->loops[(size_t) juce::jlimit (0, cb::maxLoops - 1, slot)];
    if (! l) return;
    auto copy = std::make_shared<cb::Loop> (*l);
    std::sort (starts.begin(), starts.end());
    starts.erase (std::unique (starts.begin(), starts.end()), starts.end());
    std::vector<int> clean { 0 };
    for (int s : starts)
        if (s > clean.back() + 64 && s < copy->length() - 64 && (int) clean.size() < cb::maxSlices) clean.push_back (s);
    // each chop keeps its settings when cuts move: match old chops to new ones by where they start
    std::array<cb::KeyFx, cb::maxSlices> fx {};
    const auto& old = copy->slices;
    for (size_t i = 0; i < clean.size(); ++i)
    {
        int best = -1, dist = 1 << 30;
        for (size_t j = 0; j < old.size(); ++j)
            if (std::abs (old[j] - clean[i]) < dist) { dist = std::abs (old[j] - clean[i]); best = (int) j; }
        const int tol = (int) (copy->sourceRate * 0.25);
        if (best >= 0 && best < cb::maxSlices && dist <= tol) fx[i] = copy->chopFx[(size_t) best];
    }
    copy->chopFx = fx;
    copy->slices = clean;
    copy->leads.clear();
    copy->edited = true;
    copy->chopEvery = chopEveryPending;
    chopEveryPending = 0;
    l = copy;
    publish (set);
}

void ChopBloomProcessor::setChopFx (int slot, int chop, const cb::KeyFx& fx, const juce::String& tag)
{
    if (chop < 0 || chop >= cb::maxSlices) return;
    pushLoopUndo (tag);
    changeLoop (slot, [chop, fx] (cb::Loop& l) { l.chopFx[(size_t) chop] = fx; });
}

void ChopBloomProcessor::setLoopVolume (int slot, float db)
{
    pushLoopUndo ("vol" + juce::String (slot));
    changeLoop (slot, [db] (cb::Loop& l) { l.volumeDb = juce::jlimit (-36.0f, 12.0f, db); });
}

void ChopBloomProcessor::sixEvenChops (int slot)
{
    const auto l = getLoops()->loops[(size_t) juce::jlimit (0, cb::maxLoops - 1, slot)];
    if (! l || ! l->original) return;
    std::vector<int> starts;
    for (int i = 0; i < cb::zoneKeys; ++i)
        starts.push_back (i == 0 ? 0 : cb::analysis::snapToZero (*l->original, (int) ((juce::int64) l->length() * i / cb::zoneKeys), 150));
    pushLoopUndo();
    ++loopUndoGroup;
    setMarkers (slot, starts);
    resetKeySlices (slot);
    --loopUndoGroup; // keys go back to automatic: with 6 slices that is one chop per key
}

bool ChopBloomProcessor::togglePreview (juce::String& problem)
{
    if (isPreviewing()) { std::atomic_store (&previewBuffer, std::shared_ptr<const juce::AudioBuffer<float>>()); return false; }
    auto b = renderBuffer (dragBars, problem);
    if (b.getNumSamples() == 0) return false;
    // the render uses the plugin's own sample rate, so it plays back as is
    previewPos = 0;
    std::atomic_store (&previewBuffer, std::shared_ptr<const juce::AudioBuffer<float>> (std::make_shared<juce::AudioBuffer<float>> (std::move (b))));
    return true;
}

void ChopBloomProcessor::setCue (int slot, int pad, const cb::Cue& cue, const juce::String& undoTag)
{
    if (pad < 0 || pad >= cb::numCues) return;
    pushLoopUndo (undoTag);
    changeLoop (slot, [pad, cue] (cb::Loop& l) {
        auto c = cue;
        const int len = l.length();
        if (c.start >= 0) c.start = juce::jlimit (0, juce::jmax (0, len - 2), c.start);
        if (c.end >= 0 && c.end <= c.start + 32) c.end = -1;
        if (c.end > len) c.end = -1;
        l.cues[(size_t) pad] = c;
    });
}

void ChopBloomProcessor::setCues (int slot, const std::array<cb::Cue, cb::numCues>& cues)
{
    pushLoopUndo();
    changeLoop (slot, [cues] (cb::Loop& l) { l.cues = cues; });
}

int ChopBloomProcessor::snapToGrid (int slot, int sample) const
{
    const auto l = getLoops()->loops[(size_t) juce::jlimit (0, cb::maxLoops - 1, slot)];
    if (! l || l->beats <= 0) return sample;
    const double step = (double) l->length() / l->beats / 8.0;
    return juce::jlimit (0, juce::jmax (0, l->length() - 2), (int) std::round (std::round ((sample - l->gridOffset) / step) * step + l->gridOffset));
}

void ChopBloomProcessor::setGrid (int slot, int offset, double bpm)
{
    pushLoopUndo ("grid" + juce::String (slot));
    changeLoop (slot, [offset] (cb::Loop& l) { l.gridOffset = juce::jlimit (-l.length(), l.length(), offset); });
    if (bpm > 0) setLoopBpm (slot, bpm);
}

void ChopBloomProcessor::ensureCues (int slot)
{
    const auto l = getLoops()->loops[(size_t) juce::jlimit (0, cb::maxLoops - 1, slot)];
    if (! l) return;
    for (const auto& c : l->cues) if (c.start >= 0) return;
    ++loopUndoGroup; // not an edit of yours, so no undo step
    autoset (slot, autoHits);
    --loopUndoGroup;
}

void ChopBloomProcessor::autoset (int slot, int mode)
{
    const auto l = getLoops()->loops[(size_t) juce::jlimit (0, cb::maxLoops - 1, slot)];
    if (! l || ! l->original) return;
    const int len = l->length();
    std::vector<int> pts;
    if (mode == autoSlice)
        for (int i = 0; i < cb::numCues; ++i) pts.push_back ((int) ((juce::int64) len * i / cb::numCues));
    else
    {
        const float sens = apvts.getRawParameterValue (CbID::sens)->load();
        pts = cb::analysis::slice (*l->original, l->sourceRate, mode == autoHits ? cb::rms : cb::transient, sens, 16, 16, l->beats, mode == autoDrums);
        if (mode == autoRandom || (int) pts.size() > cb::numCues)
        {
            // keep 16 of the hits: spread out (or at random for Random)
            juce::Random r ((juce::int64) juce::Time::getMillisecondCounter());
            std::vector<int> pick;
            if (mode == autoRandom) { auto all = pts; while (! all.empty() && (int) pick.size() < cb::numCues) { const int i = r.nextInt ((int) all.size()); pick.push_back (all[(size_t) i]); all.erase (all.begin() + i); } }
            else for (int i = 0; i < cb::numCues; ++i) pick.push_back (pts[(size_t) ((juce::int64) i * (int) pts.size() / cb::numCues)]);
            std::sort (pick.begin(), pick.end());
            pts = pick;
        }
    }
    // fill the pads that aren't favourites, skipping points a favourite already uses
    auto cues = l->cues;
    std::vector<int> free;
    for (int k = 0; k < cb::numCues; ++k) if (! cues[(size_t) k].favorite) free.push_back (k);
    std::vector<int> use;
    for (int p : pts)
    {
        bool taken = false;
        for (auto& c : cues) if (c.favorite && std::abs (c.start - p) < 256) taken = true;
        if (! taken) use.push_back (p);
    }
    for (size_t i = 0; i < free.size(); ++i)
    {
        auto& c = cues[(size_t) free[i]];
        const auto keep = c.fx;
        c = {};
        c.fx = keep;
        if (i < use.size())
        {
            c.start = mode == autoSlice ? use[i] : cb::analysis::snapToZero (*l->original, use[i], 150);
            c.end = i + 1 < use.size() ? use[i + 1] : -1; // each pad plays up to the next one
        }
    }
    setCues (slot, cues);
}

void ChopBloomProcessor::chopEvery (int slot, double beats)
{
    const auto l = getLoops()->loops[(size_t) juce::jlimit (0, cb::maxLoops - 1, slot)];
    if (! l || ! l->original || beats <= 0) return;
    const int count = juce::jlimit (1, cb::maxSlices, (int) std::round (l->beats / beats));
    std::vector<int> starts;
    for (int i = 0; i < count; ++i)
        starts.push_back (i == 0 ? 0 : cb::analysis::snapToZero (*l->original, (int) ((juce::int64) l->length() * i / count), 150));
    pushLoopUndo();
    ++loopUndoGroup;
    chopEveryPending = juce::roundToInt (beats * 4.0);
    setMarkers (slot, starts);
    resetKeySlices (slot);
    --loopUndoGroup;
}

void ChopBloomProcessor::setKeyFx (int slot, int key, const cb::KeyFx& fx)
{
    if (key < 0 || key >= cb::zoneKeys) return;
    pushLoopUndo ("fx" + juce::String (slot) + "." + juce::String (key));
    changeLoop (slot, [key, fx] (cb::Loop& l) { l.keyFx[(size_t) key] = fx; });
}

void ChopBloomProcessor::splitSlice (int slot, int slice)
{
    pushLoopUndo();
    auto loops = getLoops();
    const auto& l = loops->loops[(size_t) juce::jlimit (0, cb::maxLoops - 1, slot)];
    if (! l || l->numSlices() >= cb::maxSlices) return;
    const int a = l->sliceStart (slice), b = l->sliceEnd (slice);
    if (b - a < 256) return;
    auto starts = l->slices;
    starts.push_back (cb::analysis::snapToZero (*l->original, (a + b) / 2, 200));
    // steps after the split slice keep pointing at the same audio
    {
        const juce::SpinLock::ScopedLockType lock (patternLock);
        for (auto& s : pattern.steps) if (s.loop == slot && s.slice > slice) ++s.slice;
    }
    setMarkers (slot, starts);
}

void ChopBloomProcessor::audition (int loop, int slice, int endSlice)
{
    int s1, n1, s2, n2;
    auditionFifo.prepareToWrite (1, s1, n1, s2, n2);
    if (n1 > 0) auditionQueue[(size_t) s1] = { loop, slice, endSlice };
    auditionFifo.finishedWrite (n1);
}

void ChopBloomProcessor::parameterChanged (const juce::String& id, float)
{
    if (ignoreSliceChanges.load() > 0) return;
    (id == CbID::keyMatch ? keyChanged : sliceChanged) = true;
    triggerAsyncUpdate();
}

void ChopBloomProcessor::handleAsyncUpdate()
{
    if (ignoreSliceChanges.load() > 0) return;
    if (sliceChanged.exchange (false))
    {
        const auto skipped = reslice();
        keyChanged = false;
        if (! skipped.isEmpty())
        {
            sliceNotice = "Kept your markers on " + skipped.joinIntoString (", ") + ". Use its tab menu to re-slice it.";
            ++sliceNoticeVersion;
        }
    }
    if (keyChanged.exchange (false)) publish (std::make_shared<cb::LoopSet> (*getLoops()));
}

// =================================================================== pattern
cb::Pattern ChopBloomProcessor::getPattern() const
{
    const juce::SpinLock::ScopedLockType lock (patternLock);
    return pattern;
}

void ChopBloomProcessor::setPattern (const cb::Pattern& p) { setPatternInternal (p, true); currentRhythm = -1; }

void ChopBloomProcessor::setPatternInternal (const cb::Pattern& p, bool recordUndo)
{
    if (recordUndo)
    {
        // quick runs of edits (a slider drag) become one undo step
        const auto now = juce::Time::getMillisecondCounter();
        if (undoStack.empty() || now - lastUndoPush > 350)
        {
            undoStack.push_back ({ getPattern(), nullptr });
            if (undoStack.size() > 100) undoStack.erase (undoStack.begin());
        }
        lastUndoPush = now;
        redoStack.clear();
    }
    {
        const juce::SpinLock::ScopedLockType lock (patternLock);
        pattern = p;
        customLength = p.length;
        clampPattern (pattern, *getLoops());
    }
    ++patternVersion;
}

void ChopBloomProcessor::setStep (int index, const cb::Step& s)
{
    auto p = getPattern();
    p.steps[(size_t) juce::jlimit (0, cb::maxSteps - 1, index)] = s;
    setPattern (p);
}

void ChopBloomProcessor::moveStep (int from, int to, bool copy)
{
    const int len = currentParams().length;
    if (from < 0 || to < 0 || from >= len || to >= len || from == to) return;
    auto p = getPattern();
    auto& st = p.steps;
    if (copy)
    {
        const bool keepLock = st[(size_t) to].locked;
        st[(size_t) to] = st[(size_t) from];
        st[(size_t) to].locked = keepLock;
    }
    else
    {
        const auto moved = st[(size_t) from];
        if (from < to) for (int i = from; i < to; ++i) st[(size_t) i] = st[(size_t) i + 1];
        else           for (int i = from; i > to; --i) st[(size_t) i] = st[(size_t) i - 1];
        st[(size_t) to] = moved;
    }
    lastUndoPush = 0; // a drag is always its own undo step
    setPattern (p);
}

void ChopBloomProcessor::shiftPattern (int dir)
{
    const int len = currentParams().length;
    if (len < 2 || dir == 0) return;
    auto p = getPattern();
    std::array<cb::Step, cb::maxSteps> old = p.steps;
    for (int i = 0; i < len; ++i)
        p.steps[(size_t) (((i + dir) % len + len) % len)] = old[(size_t) i];
    lastUndoPush = 0;
    setPattern (p);
    currentRhythm = -1;
}

void ChopBloomProcessor::deleteStep (int index)
{
    const int len = currentParams().length;
    if (len <= 1 || index < 0 || index >= len) return;
    auto p = getPattern();
    for (int i = index; i < len - 1; ++i) p.steps[(size_t) i] = p.steps[(size_t) i + 1];
    p.steps[(size_t) len - 1] = {};
    p.steps[(size_t) len - 1].on = false;
    p.length = len - 1;
    lastUndoPush = 0;
    setPattern (p);
    currentRhythm = -1;
}

void ChopBloomProcessor::removeEmptySteps()
{
    const int len = currentParams().length;
    auto p = getPattern();
    int n = 0;
    std::array<cb::Step, cb::maxSteps> kept {};
    for (int i = 0; i < len; ++i) if (p.steps[(size_t) i].on) kept[(size_t) n++] = p.steps[(size_t) i];
    if (n == 0 || n == len) return;
    for (int i = 0; i < cb::maxSteps; ++i)
    {
        p.steps[(size_t) i] = i < n ? kept[(size_t) i] : cb::Step{};
        if (i >= n) p.steps[(size_t) i].on = false;
    }
    p.length = n;
    lastUndoPush = 0;
    setPattern (p);
    currentRhythm = -1;
}

void ChopBloomProcessor::setListLength (int choice)
{
    if (auto* prm = apvts.getParameter (CbID::length)) prm->setValueNotifyingHost (prm->convertTo0to1 ((float) juce::jlimit (0, 5, choice)));
    auto p = getPattern();
    if (p.length != 0) { p.length = 0; setPattern (p); }
}

void ChopBloomProcessor::randomizeInto (cb::Pattern& p, juce::Random& rng, int what) const
{
    const auto loops = getLoops();
    const int total = loops->totalSlices();
    const int guide = juce::jlimit (0, cb::numGuides - 1, (int) apvts.getRawParameterValue (CbID::guide)->load());
    const char* g = cb::guides[guide].steps;
    // the punchiest third of all slices land on the guide's hits
    std::vector<std::pair<float, int>> byPunch;
    for (int l = 0; l < cb::maxLoops; ++l)
        if (const auto& loop = loops->loops[(size_t) l])
            for (int i = 0; i < loop->numSlices(); ++i)
                byPunch.push_back ({ i < (int) loop->punch.size() ? loop->punch[(size_t) i] : 0.0f, loops->globalIndex (l, i) });
    std::sort (byPunch.begin(), byPunch.end(), [] (auto& a, auto& b) { return a.first > b.first; });
    const int punchy = juce::jmax (1, (int) byPunch.size() / 3);
    std::vector<int> loaded;
    for (int l = 0; l < cb::maxLoops; ++l) if (loops->loops[(size_t) l]) loaded.push_back (l);
    static const int jumps[] = { 0, 0, 0, 12, -12, 7, -5, 5 };

    for (int i = 0; i < cb::maxSteps; ++i)
    {
        auto& s = p.steps[(size_t) i];
        if (s.locked) continue;
        const char gc = g[i % 16];
        const bool hit = guide > 0 && gc == 'x';
        if (what == rndAll || what == rndRhythm)
        {
            const float odds = gc == 'x' ? 1.0f : gc == 'o' ? (guide == 0 ? 0.88f : 0.7f) : 0.25f;
            s.on = (i == 0 && guide == 0) || rng.nextFloat() < odds;
            const float rr = rng.nextFloat() * (guide == 4 ? 0.5f : 1.0f); // Trap rolls more
            s.ratchet = hit ? 1 : rr < 0.02f ? 4 : rr < 0.06f ? 3 : rr < 0.14f ? 2 : 1;
        }
        if (total > 0 && what == rndAll)
        {
            loops->locate (hit && ! byPunch.empty() ? byPunch[(size_t) rng.nextInt (punchy)].second : rng.nextInt (total), s.loop, s.slice);
            s.reverse = ! hit && rng.nextFloat() < 0.06f;
            s.pitch = 0; s.fade = 0; s.fadeIn = 0; s.gate = 1; s.gainDb = 0;
        }
        else if (total > 0 && what == rndSlices)
        {
            if (const auto& l = loops->loops[(size_t) juce::jlimit (0, 3, s.loop)]) s.slice = rng.nextInt (juce::jmax (1, l->numSlices()));
        }
        else if (total > 0 && what == rndSamples && ! loaded.empty())
        {
            const auto& from = loops->loops[(size_t) juce::jlimit (0, 3, s.loop)];
            int to = loaded[(size_t) rng.nextInt ((int) loaded.size())];
            if (loaded.size() > 1) while (to == s.loop) to = loaded[(size_t) rng.nextInt ((int) loaded.size())];
            const int oldN = from ? juce::jmax (1, from->numSlices()) : 1, newN = juce::jmax (1, loops->loops[(size_t) to]->numSlices());
            s.slice = juce::jlimit (0, newN - 1, s.slice * newN / oldN);
            s.loop = to;
        }
        else if (what == rndPitch) s.pitch = jumps[rng.nextInt (8)];
        else if (what == rndRatchets) { const float rr = rng.nextFloat(); s.ratchet = rr < 0.1f ? 4 : rr < 0.25f ? 3 : rr < 0.5f ? 2 : 1; }
    }
    if (what == rndAll || what == rndRhythm) p.seed = (juce::uint32) rng.nextInt();
}

void ChopBloomProcessor::randomize (int what)
{
    auto p = getPattern();
    randomizeInto (p, juce::Random::getSystemRandom(), what);
    setPattern (p);
}

void ChopBloomProcessor::clearPart (int what)
{
    auto p = getPattern();
    for (auto& s : p.steps)
    {
        if (s.locked) continue;
        switch (what)
        {
            case clrPitch:    s.pitch = 0; break;
            case clrRatchets: s.ratchet = 1; break;
            case clrFades:    s.fade = 0; s.fadeIn = 0; break;
            case clrBuses:    s.bus = 0; break;
            case clrReverse:  s.reverse = false; break;
            default:          s.on = true; break;
        }
    }
    setPattern (p);
}

void ChopBloomProcessor::applyRhythm (int index)
{
    index = juce::jlimit (0, cb::numRhythms - 1, index);
    const char* r = cb::rhythms[index].steps;
    auto p = getPattern();
    for (int i = 0; i < cb::maxSteps; ++i)
    {
        auto& s = p.steps[(size_t) i];
        if (s.locked) continue;
        const char c = r[i % 16];
        s.on = c != '.';
        s.ratchet = (c >= '2' && c <= '4') ? c - '0' : 1;
        s.reverse = c == 'r';
        s.fade = c == 'f' ? 0.6f : 0.0f;
        s.fadeIn = c == 'i' ? 0.6f : 0.0f;
    }
    setPattern (p);
    currentRhythm = index;
}

void ChopBloomProcessor::clearAll()
{
    publish (std::make_shared<cb::LoopSet>());
    cb::Pattern p;
    for (int i = 0; i < cb::maxSteps; ++i) p.steps[(size_t) i].slice = i;
    setPattern (p);
}

void ChopBloomProcessor::pushLoopUndo (const juce::String& tag)
{
    if (loopUndoGroup > 0) return; // part of an action that already saved an undo step
    // a slider drag on one key's setting becomes one undo step
    const auto now = juce::Time::getMillisecondCounter();
    const bool merge = tag.isNotEmpty() && tag == lastLoopTag && ! undoStack.empty() && undoStack.back().loops != nullptr
                       && now - lastLoopPush <= 350;
    lastLoopTag = tag;
    if (! merge)
    {
        undoStack.push_back ({ {}, getLoops() });
        if (undoStack.size() > 100) undoStack.erase (undoStack.begin());
    }
    lastLoopPush = now;
    redoStack.clear();
}

bool ChopBloomProcessor::undo()
{
    if (undoStack.empty()) return false;
    auto e = undoStack.back();
    undoStack.pop_back();
    if (e.loops)
    {
        redoStack.push_back ({ {}, getLoops() });
        publish (std::make_shared<cb::LoopSet> (*e.loops));
        lastLoopPush = 0;
    }
    else
    {
        redoStack.push_back ({ getPattern(), nullptr });
        setPatternInternal (e.pattern, false);
    }
    currentRhythm = -1;
    return true;
}

bool ChopBloomProcessor::redo()
{
    if (redoStack.empty()) return false;
    auto e = redoStack.back();
    redoStack.pop_back();
    if (e.loops)
    {
        undoStack.push_back ({ {}, getLoops() });
        publish (std::make_shared<cb::LoopSet> (*e.loops));
        lastLoopPush = 0;
    }
    else
    {
        undoStack.push_back ({ getPattern(), nullptr });
        setPatternInternal (e.pattern, false);
    }
    currentRhythm = -1;
    return true;
}

float ChopBloomProcessor::globalShift() const { return apvts.getRawParameterValue (CbID::pitch)->load(); }

int ChopBloomProcessor::songKeyIndex() const
{
    int key = -1;
    bool minor = false;
    const int chosen = (int) apvts.getRawParameterValue (CbID::keyTarget)->load() - 1;
    if (chosen >= 0 && apvts.getRawParameterValue (CbID::keyMatch)->load() > 0.5f) { key = chosen % 12; minor = chosen >= 12; }
    else
        for (const auto& l : getLoops()->loops)
            if (l && l->effectiveKey() >= 0)
            {
                key = l->effectiveKey() + juce::roundToInt (l->totalShift());
                minor = l->effectiveMinor();
                break;
            }
    if (key < 0) return -1;
    key = ((key + juce::roundToInt (globalShift())) % 12 + 12) % 12;
    return key + (minor ? 12 : 0);
}

juce::String ChopBloomProcessor::songKey() const
{
    const int k = songKeyIndex();
    if (k < 0) return "No key";
    return cb::analysis::keyName (k % 12, false) + (k >= 12 ? " min" : " maj");
}

void ChopBloomProcessor::inOrder()
{
    auto p = getPattern();
    auto loops = getLoops();
    const int total = loops->totalSlices();
    for (int i = 0; i < cb::maxSteps; ++i)
    {
        auto& s = p.steps[(size_t) i];
        if (s.locked) continue;
        const int bus = s.bus;
        s = cb::Step{};
        s.bus = bus;
        if (total > 0) loops->locate (i % total, s.loop, s.slice);
    }
    setPattern (p);
}

void ChopBloomProcessor::setAllLocks (bool locked)
{
    auto p = getPattern();
    for (auto& s : p.steps) s.locked = locked;
    setPattern (p);
}

// =================================================================== presets
void ChopBloomProcessor::setCurrentProgram (int index)
{
    if (index >= 0 && index < cb::numFactoryPresets()) applyFactoryPreset (index);
}

const juce::String ChopBloomProcessor::getProgramName (int index)
{
    return index >= 0 && index < cb::numFactoryPresets() ? cb::factoryPresets()[(size_t) index].name : "";
}

void ChopBloomProcessor::applyFactoryPreset (int index)
{
    index = juce::jlimit (0, cb::numFactoryPresets() - 1, index);
    const auto& f = cb::factoryPresets()[(size_t) index];
    ++ignoreSliceChanges;
    auto set = [this] (const char* id, float v) {
        if (auto* p = apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v));
    };
    set (CbID::sliceMode, (float) f.sliceMode); set (CbID::count, (float) f.count);
    set (CbID::grid, (float) (f.gridDiv == 4 ? 0 : f.gridDiv == 8 ? 1 : f.gridDiv == 32 ? 3 : 2));
    set (CbID::length, (float) (f.length == 8 ? 0 : f.length == 32 ? 2 : 1));
    set (CbID::sens, f.sens); set (CbID::swing, f.swing); set (CbID::chance, f.chance); set (CbID::nudge, f.nudge);
    set (CbID::randPitch, f.randPitch); set (CbID::tighten, f.tight); set (CbID::gate, f.gate);
    set (CbID::guide, (float) f.guide);
    set (CbID::crushBits, f.crushBits); set (CbID::crushRate, f.crushRate); set (CbID::crushTone, f.crushTone);
    set (CbID::crushLevel, (float) f.crushLevel);
    set (CbID::delayDiv, (float) f.delayDiv); set (CbID::feedback, f.feedback); set (CbID::verb, f.verb);
    set (CbID::spaceLevel, (float) f.spaceLevel);
    // factory presets start with the newer extras off
    for (auto id : { CbID::crushFx, CbID::spaceFx, CbID::masterFx, CbID::scaleLock, CbID::sliceDrum }) set (id, 0.0f);

    currentProgram = index;
    currentPresetName = f.name;
    --ignoreSliceChanges;
    sliceChanged = keyChanged = false;
    cancelPendingUpdate();
    if (! getLoops()->isEmpty())
    {
        const auto skipped = reslice();
        if (! skipped.isEmpty())
        {
            sliceNotice = "Kept your markers on " + skipped.joinIntoString (", ") + ". Use its tab menu to re-slice it.";
            ++sliceNoticeVersion;
        }
    }
    applyPatternLayout (f);
}

// The preset's step layout on whatever loops are loaded: in order or a seeded shuffle, then bus routing.
void ChopBloomProcessor::applyPatternLayout (const cb::FactoryPreset& f)
{
    const auto loops = getLoops();
    cb::Pattern p;
    const int total = loops->totalSlices();
    juce::Random rng ((juce::int64) f.seed);
    for (int i = 0; i < cb::maxSteps; ++i)
    {
        auto& s = p.steps[(size_t) i];
        if (total > 0) loops->locate (i % total, s.loop, s.slice);
        else s.slice = i;
    }
    if (f.rhythm != -2 && total > 0) randomizeInto (p, rng, rndAll);
    p.seed = f.seed;
    for (int i = 0; i < cb::maxSteps; ++i)
    {
        auto& s = p.steps[(size_t) i];
        if (f.crushEvery > 0 && i % f.crushEvery == f.crushEvery - 1) s.bus = 1;
        if (f.spaceEvery > 0 && i % f.spaceEvery == f.spaceEvery - 1) s.bus = 2;
    }
    setPattern (p);
    if (f.rhythm >= 0) applyRhythm (f.rhythm);
}

juce::File ChopBloomProcessor::getShareFolder()
{
    auto d = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("ChopBloom Shared");
    d.createDirectory();
    return d;
}

// A share file is the whole kit: loops (FLAC), markers, sequence and every setting.
juce::File ChopBloomProcessor::saveShareFile (const juce::String& name, juce::String& problem)
{
    waitForRenders (5000);
    if (getLoops()->isEmpty()) { problem = "Load a loop first."; return {}; }
    auto state = captureState (true);
    state.setProperty ("presetName", name, nullptr);
    const auto f = getShareFolder().getNonexistentChildFile (juce::File::createLegalFileName (name.isEmpty() ? "ChopBloom Kit" : name), ".cbshare");
    juce::FileOutputStream out (f);
    if (! out.openedOk()) { problem = "Couldn't write " + f.getFullPathName(); return {}; }
    juce::GZIPCompressorOutputStream zip (out, 6);
    state.writeToStream (zip);
    zip.flush();
    return f;
}

bool ChopBloomProcessor::loadShareFile (const juce::File& f)
{
    juce::FileInputStream in (f);
    if (! in.openedOk()) return false;
    juce::GZIPDecompressorInputStream unzip (in);
    auto state = juce::ValueTree::readFromStream (unzip);
    if (! state.isValid() || state.getType().toString() != "ChopBloomState") return false;
    restoreState (state, true);
    currentPresetName = f.getFileNameWithoutExtension();
    return true;
}

juce::File ChopBloomProcessor::getUserPresetFolder()
{
    auto d = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                 .getChildFile ("Hotwheelz Audio").getChildFile ("ChopBloom").getChildFile ("Presets");
    d.createDirectory();
    return d;
}

juce::Array<juce::File> ChopBloomProcessor::getUserPresets() const
{
    auto files = getUserPresetFolder().findChildFiles (juce::File::findFiles, false, "*.cbpreset");
    files.sort();
    return files;
}

bool ChopBloomProcessor::saveUserPreset (const juce::String& name)
{
    const auto clean = juce::File::createLegalFileName (name.trim());
    if (clean.isEmpty()) return false;
    auto s = captureState (false); // sound settings and steps; your loops stay in the project
    s.setProperty ("presetName", clean, nullptr);
    auto xml = s.createXml();
    if (! xml || ! xml->writeTo (getUserPresetFolder().getChildFile (clean + ".cbpreset"))) return false;
    currentPresetName = clean;
    return true;
}

bool ChopBloomProcessor::loadUserPreset (const juce::File& file)
{
    auto xml = juce::XmlDocument::parse (file);
    if (! xml) return false;
    auto s = juce::ValueTree::fromXml (*xml);
    if (! s.hasType ("ChopBloomState")) return false;
    restoreState (s, false);
    currentPresetName = file.getFileNameWithoutExtension();
    return true;
}

// =================================================================== state
juce::ValueTree ChopBloomProcessor::captureState (bool includeLoops)
{
    juce::ValueTree s ("ChopBloomState");
    s.setProperty ("version", 1, nullptr);
    s.setProperty ("presetName", currentPresetName, nullptr);
    s.setProperty ("dragBars", dragBars, nullptr);
    s.setProperty ("dragTail", dragTail, nullptr);
    s.setProperty ("melodyNote", melodyNote.load(), nullptr);
    s.setProperty ("keysLoop", keysLoop.load(), nullptr);
    s.appendChild (apvts.copyState(), nullptr);

    const auto p = getPattern();
    juce::ValueTree pt ("Pattern");
    pt.setProperty ("seed", (juce::int64) p.seed, nullptr);
    pt.setProperty ("length", p.length, nullptr);
    for (const auto& st : p.steps)
    {
        juce::ValueTree x ("Step");
        x.setProperty ("loop", st.loop, nullptr); x.setProperty ("slice", st.slice, nullptr);
        x.setProperty ("on", st.on, nullptr); x.setProperty ("locked", st.locked, nullptr);
        x.setProperty ("reverse", st.reverse, nullptr); x.setProperty ("ratchet", st.ratchet, nullptr);
        x.setProperty ("pitch", st.pitch, nullptr); x.setProperty ("fade", st.fade, nullptr);
        x.setProperty ("fadeIn", st.fadeIn, nullptr);
        x.setProperty ("bus", st.bus, nullptr);
        x.setProperty ("gate", st.gate, nullptr);
        x.setProperty ("gainDb", st.gainDb, nullptr);
        pt.appendChild (x, nullptr);
    }
    s.appendChild (pt, nullptr);

    if (! includeLoops) return s;
    juce::ValueTree lt ("Loops");
    const auto loops = getLoops();
    for (int i = 0; i < cb::maxLoops; ++i)
    {
        const auto& l = loops->loops[(size_t) i];
        if (! l) continue;
        juce::ValueTree x ("Loop");
        x.setProperty ("slot", i, nullptr);
        x.setProperty ("name", l->name, nullptr);
        x.setProperty ("path", l->path, nullptr);
        x.setProperty ("bpm", l->bpm, nullptr);
        x.setProperty ("beats", l->beats, nullptr);
        x.setProperty ("key", l->key, nullptr);
        x.setProperty ("minor", l->minor, nullptr);
        x.setProperty ("keyOverride", l->keyOverride, nullptr);
        x.setProperty ("userShift", l->userShift, nullptr);
        x.setProperty ("stretch", l->stretch, nullptr);
        x.setProperty ("edited", l->edited, nullptr);
        x.setProperty ("mute", l->mute, nullptr);
        x.setProperty ("solo", l->solo, nullptr);
        juce::StringArray starts;
        for (int st : l->slices) starts.add (juce::String (st));
        x.setProperty ("slices", starts.joinIntoString (","), nullptr);
        juce::StringArray keys;
        for (int k : l->keySlices) keys.add (juce::String (k));
        x.setProperty ("keySlices", keys.joinIntoString (","), nullptr);
        juce::StringArray fxs;
        for (const auto& f : l->keyFx)
            fxs.add (juce::String (f.gainDb) + " " + juce::String (f.pitch) + " " + juce::String (f.attack) + " " + juce::String (f.release) + " "
                     + juce::String (f.filter) + " " + juce::String (f.reverse ? 1 : 0));
        x.setProperty ("keyFx", fxs.joinIntoString (","), nullptr);
        juce::StringArray cs;
        for (const auto& q : l->cues)
            cs.add (juce::String (q.start) + " " + juce::String (q.end) + " " + juce::String (q.favorite ? 1 : 0) + " "
                    + juce::String (q.fx.gainDb) + " " + juce::String (q.fx.pitch) + " " + juce::String (q.fx.attack) + " "
                    + juce::String (q.fx.release) + " " + juce::String (q.fx.filter) + " " + juce::String (q.fx.reverse ? 1 : 0));
        x.setProperty ("cues", cs.joinIntoString (","), nullptr);
        x.setProperty ("gridOffset", l->gridOffset, nullptr);
        juce::StringArray cf;
        for (int i = 0; i < l->numSlices() && i < cb::maxSlices; ++i)
        {
            const auto& f = l->chopFx[(size_t) i];
            cf.add (juce::String (f.gainDb) + " " + juce::String (f.pitch) + " " + juce::String (f.attack) + " " + juce::String (f.release) + " "
                    + juce::String (f.filter) + " " + juce::String (f.reverse ? 1 : 0) + " " + juce::String (f.length));
        }
        x.setProperty ("chopFx", cf.joinIntoString (","), nullptr);
        x.setProperty ("volumeDb", l->volumeDb, nullptr);
        x.setProperty ("chopEvery", l->chopEvery, nullptr);
        if (l->original)
        {
            // keep the user's audio with the project, compressed losslessly
            juce::MemoryBlock mb;
            juce::FlacAudioFormat flac;
            auto stream = std::make_unique<juce::MemoryOutputStream> (mb, false);
            if (auto* w = flac.createWriterFor (stream.get(), l->sourceRate, 2, 24, {}, 0))
            {
                stream.release();
                std::unique_ptr<juce::AudioFormatWriter> writer (w);
                writer->writeFromAudioSampleBuffer (*l->original, 0, l->length());
                writer.reset();
                x.setProperty ("audio", mb, nullptr);
                x.setProperty ("rate", l->sourceRate, nullptr);
            }
        }
        lt.appendChild (x, nullptr);
    }
    s.appendChild (lt, nullptr);
    return s;
}

void ChopBloomProcessor::restoreState (const juce::ValueTree& s, bool includeLoops)
{
    ++ignoreSliceChanges;
    const auto params = s.getChildWithName (apvts.state.getType());
    if (params.isValid())
    {
        const int layoutBefore = keyLayout();
        bool hasLayout = false; // checked first: replaceState adds any missing parameters to the tree
        for (const auto& c : params)
            if (c.getProperty ("id").toString() == CbID::keyLayout) hasLayout = true;
        apvts.replaceState (params.createCopy());
        // replaceState skips a parameter whose current value rounds to the saved one (a switch left at 0.3 reads as off),
        // so set each one from the saved tree to put it exactly back
        for (const auto& child : params)
            if (auto* prm = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (child.getProperty ("id").toString())))
            {
                const float norm = prm->convertTo0to1 ((float) child.getProperty ("value"));
                if (std::abs (prm->getValue() - norm) > 1.0e-6f) prm->setValueNotifyingHost (norm);
            }
        // projects and kits saved before the Zones layout keep the keys they were made with
        if (! hasLayout)
            if (auto* p = apvts.getParameter (CbID::keyLayout))
                p->setValueNotifyingHost (p->convertTo0to1 ((float) (includeLoops ? cb::layoutClassic : layoutBefore)));
    }
    dragBars = juce::jlimit (1, 16, (int) s.getProperty ("dragBars", 8));
    dragTail = (bool) s.getProperty ("dragTail", false);
    if (includeLoops) melodyNote = juce::jlimit (-1, 127, (int) s.getProperty ("melodyNote", -1));
    if (includeLoops) keysLoop = juce::jlimit (0, 4, (int) s.getProperty ("keysLoop", 4));

    auto set = std::make_shared<cb::LoopSet>();
    if (! includeLoops) set = std::make_shared<cb::LoopSet> (*getLoops());
    for (const auto& x : includeLoops ? s.getChildWithName ("Loops") : juce::ValueTree())
    {
        const int slot = juce::jlimit (0, cb::maxLoops - 1, (int) x.getProperty ("slot"));
        std::shared_ptr<cb::Loop> l;
        if (auto* mb = x.getProperty ("audio").getBinaryData(); mb != nullptr && mb->getSize() > 0)
        {
            juce::FlacAudioFormat flac;
            std::unique_ptr<juce::AudioFormatReader> r (flac.createReaderFor (new juce::MemoryInputStream (*mb, false), true));
            if (r)
            {
                juce::AudioBuffer<float> a (2, (int) r->lengthInSamples);
                r->read (&a, 0, (int) r->lengthInSamples, 0, true, true);
                l = makeLoop (std::move (a), r->sampleRate, x.getProperty ("name").toString());
            }
        }
        else if (juce::File f (x.getProperty ("path").toString()); f.existsAsFile())
        {
            std::unique_ptr<juce::AudioFormatReader> r (formats.createReaderFor (f));
            if (r)
            {
                const int len = (int) juce::jmin (r->lengthInSamples, (juce::int64) (r->sampleRate * 60));
                juce::AudioBuffer<float> a ((int) juce::jlimit (1u, 2u, r->numChannels), len);
                r->read (&a, 0, len, 0, true, true);
                l = makeLoop (std::move (a), r->sampleRate, x.getProperty ("name").toString());
            }
        }
        if (! l) continue;
        l->path = x.getProperty ("path").toString();
        l->bpm = x.getProperty ("bpm", l->bpm);
        l->beats = x.getProperty ("beats", l->beats);
        l->key = x.getProperty ("key", l->key);
        l->minor = x.getProperty ("minor", l->minor);
        l->keyOverride = juce::jlimit (-1, 23, (int) x.getProperty ("keyOverride", -1));
        l->userShift = juce::jlimit (-12, 12, (int) x.getProperty ("userShift", 0));
        l->stretch = x.getProperty ("stretch", true);
        l->edited = x.getProperty ("edited", false);
        l->mute = x.getProperty ("mute", false);
        l->solo = x.getProperty ("solo", false);
        std::vector<int> starts;
        for (auto& t : juce::StringArray::fromTokens (x.getProperty ("slices").toString(), ",", ""))
            if (t.isNotEmpty()) starts.push_back (t.getIntValue());
        if (! starts.empty() && starts.front() == 0 && starts.back() < l->length()) { l->slices = starts; l->leads.clear(); }
        {
            const auto keys = juce::StringArray::fromTokens (x.getProperty ("keySlices").toString(), ",", "");
            for (int k = 0; k < cb::zoneKeys && k < keys.size(); ++k) l->keySlices[(size_t) k] = juce::jmax (-1, keys[k].getIntValue());
            const auto fxs = juce::StringArray::fromTokens (x.getProperty ("keyFx").toString(), ",", "");
            for (int k = 0; k < cb::zoneKeys && k < fxs.size(); ++k)
            {
                const auto t = juce::StringArray::fromTokens (fxs[k], " ", "");
                if (t.size() < 5) continue;
                auto& f = l->keyFx[(size_t) k];
                f.gainDb = juce::jlimit (-24.0f, 12.0f, t[0].getFloatValue());
                f.pitch = juce::jlimit (-24, 24, t[1].getIntValue());
                f.attack = juce::jlimit (0.0f, 1.0f, t[2].getFloatValue());
                f.release = juce::jlimit (0.0f, 1.0f, t[3].getFloatValue());
                f.filter = juce::jlimit (0.0f, 1.0f, t[4].getFloatValue());
                f.reverse = t.size() > 5 && t[5].getIntValue() != 0;
            }
            const auto cs = juce::StringArray::fromTokens (x.getProperty ("cues").toString(), ",", "");
            for (int k = 0; k < cb::numCues && k < cs.size(); ++k)
            {
                const auto t = juce::StringArray::fromTokens (cs[k], " ", "");
                if (t.size() < 9) continue;
                auto& q = l->cues[(size_t) k];
                q.start = juce::jlimit (-1, l->length() - 1, t[0].getIntValue());
                q.end = juce::jlimit (-1, l->length(), t[1].getIntValue());
                q.favorite = t[2].getIntValue() != 0;
                q.fx.gainDb = juce::jlimit (-24.0f, 12.0f, t[3].getFloatValue());
                q.fx.pitch = juce::jlimit (-24, 24, t[4].getIntValue());
                q.fx.attack = juce::jlimit (0.0f, 1.0f, t[5].getFloatValue());
                q.fx.release = juce::jlimit (0.0f, 1.0f, t[6].getFloatValue());
                q.fx.filter = juce::jlimit (0.0f, 1.0f, t[7].getFloatValue());
                q.fx.reverse = t[8].getIntValue() != 0;
            }
            l->gridOffset = (int) x.getProperty ("gridOffset", 0);
            const auto cf = juce::StringArray::fromTokens (x.getProperty ("chopFx").toString(), ",", "");
            for (int i = 0; i < cb::maxSlices && i < cf.size(); ++i)
            {
                const auto t = juce::StringArray::fromTokens (cf[i], " ", "");
                if (t.size() < 7) continue;
                auto& f = l->chopFx[(size_t) i];
                f.gainDb = juce::jlimit (-24.0f, 12.0f, t[0].getFloatValue());
                f.pitch = juce::jlimit (-24, 24, t[1].getIntValue());
                f.attack = juce::jlimit (0.0f, 1.0f, t[2].getFloatValue());
                f.release = juce::jlimit (0.0f, 1.0f, t[3].getFloatValue());
                f.filter = juce::jlimit (0.0f, 1.0f, t[4].getFloatValue());
                f.reverse = t[5].getIntValue() != 0;
                f.length = juce::jmax (-1, t[6].getIntValue());
            }
            l->volumeDb = juce::jlimit (-36.0f, 12.0f, (float) x.getProperty ("volumeDb", 0.0f));
            l->chopEvery = (int) x.getProperty ("chopEvery", 0);
        }
        set->loops[(size_t) slot] = l;
    }
    if (includeLoops) publish (set);
    else if (! set->isEmpty())
    {
        // a settings-only preset brings its slicing settings to the loaded loops
        cancelPendingUpdate();
        reslice();
    }

    cb::Pattern p;
    const auto pt = s.getChildWithName ("Pattern");
    p.seed = (juce::uint32) (juce::int64) pt.getProperty ("seed", 1);
    p.length = juce::jlimit (0, cb::maxSteps, (int) pt.getProperty ("length", 0));
    for (int i = 0; i < juce::jmin (cb::maxSteps, pt.getNumChildren()); ++i)
    {
        const auto x = pt.getChild (i);
        auto& st = p.steps[(size_t) i];
        st.loop = x.getProperty ("loop", 0); st.slice = x.getProperty ("slice", 0);
        st.on = x.getProperty ("on", true); st.locked = x.getProperty ("locked", false);
        st.reverse = x.getProperty ("reverse", false);
        st.ratchet = juce::jlimit (1, 4, (int) x.getProperty ("ratchet", 1));
        st.pitch = juce::jlimit (-12, 12, (int) x.getProperty ("pitch", 0));
        st.fade = juce::jlimit (0.0f, 1.0f, (float) x.getProperty ("fade", 0.0f));
        st.fadeIn = juce::jlimit (0.0f, 1.0f, (float) x.getProperty ("fadeIn", 0.0f));
        st.gate = juce::jlimit (0.05f, 1.0f, (float) x.getProperty ("gate", 1.0f));
        st.gainDb = juce::jlimit (-24.0f, 12.0f, (float) x.getProperty ("gainDb", 0.0f));
        st.bus = juce::jlimit (0, 2, (int) x.getProperty ("bus", 0));
    }
    setPattern (p);
    currentPresetName = s.getProperty ("presetName", "Untitled").toString();
    cancelPendingUpdate();
    sliceChanged = keyChanged = false;
    --ignoreSliceChanges;
}

void ChopBloomProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto s = captureState (true);
    s.setProperty ("editorW", editorWidth, nullptr);
    s.setProperty ("program", currentProgram, nullptr);
    if (auto xml = s.createXml()) copyXmlToBinary (*xml, dest);
}

void ChopBloomProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto s = juce::ValueTree::fromXml (*xml);
        if (! s.hasType ("ChopBloomState")) return;
        restoreState (s, true);
        editorWidth = juce::jlimit (800, 2400, (int) s.getProperty ("editorW", 1180));
        currentProgram = juce::jlimit (0, cb::numFactoryPresets() - 1, (int) s.getProperty ("program", 0));
    }
}

// =================================================================== export
juce::File ChopBloomProcessor::getRenderFolder()
{
    auto d = juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("ChopBloom Renders");
    d.createDirectory();
    return d;
}

juce::AudioBuffer<float> ChopBloomProcessor::renderBuffer (int bars, juce::String& problem)
{
    waitForRenders (10000);
    auto loops = getLoops();
    if (loops->isEmpty()) { problem = "Load a loop first."; return {}; }
    const double rate = getSampleRate() > 0 ? getSampleRate() : 44100.0;
    auto params = currentParams();
    const double bpm = targetBpm();
    params.bpm = (float) bpm;
    params.play = false;
    cb::Engine e;
    e.setParams (params);
    e.prepare (rate, 512);
    e.setLoops (loops);
    e.setPattern (getPattern());

    bars = juce::jlimit (1, 16, bars);
    const double beats = bars * 4.0;
    const int body = (int) std::round (beats * 60.0 / bpm * rate);
    juce::MidiBuffer none;
    auto run = [&] (juce::AudioBuffer<float>& buf, int len, double ppqStart, int playUntil)
    {
        for (int pos = 0; pos < len; pos += 512)
        {
            const int n = juce::jmin (512, len - pos);
            juce::AudioBuffer<float> view (buf.getArrayOfWritePointers(), 2, pos, n);
            cb::TimeInfo t;
            t.playing = pos < playUntil;
            t.bpm = bpm;
            t.ppq = ppqStart + pos * bpm / 60.0 / rate;
            e.process (view, none, t);
        }
    };

    juce::AudioBuffer<float> out;
    int end = 0;
    if (dragTail)
    {
        // one pass, then the effects ring out after the last bar
        const int tail = (int) (rate * 4.0);
        out.setSize (2, body + tail);
        out.clear();
        run (out, body + tail, 0.0, body);
        end = out.getNumSamples();
        while (end > body && out.getMagnitude (end - 256 > 0 ? end - 256 : 0, juce::jmin (256, end)) < 0.0003f) end -= 256;
        end = juce::jmax (body, end);
    }
    else
    {
        // exactly the bars asked for: first play the end of the loop so its slices and
        // effect tails are already ringing when the file starts, like a looping beat
        const double warmBeats = juce::jmin (beats, std::ceil (6.0 * bpm / 60.0 * 4.0) / 4.0);
        const int warm = (int) std::round (warmBeats * 60.0 / bpm * rate);
        juce::AudioBuffer<float> scratch (2, juce::jmax (1, warm));
        scratch.clear();
        run (scratch, warm, beats - warmBeats, warm);
        out.setSize (2, body);
        out.clear();
        run (out, body, 0.0, body);
        end = body; // the end flows straight into the start, so no edge fades
    }

    out.setSize (2, end, true);
    lastRenderRate = rate;
    return out;
}

juce::File ChopBloomProcessor::renderToFile (int bars, juce::String& problem)
{
    auto out = renderBuffer (bars, problem);
    if (out.getNumSamples() == 0) return {};
    const int end = out.getNumSamples();
    const double rate = lastRenderRate;
    const double bpm = targetBpm();
    auto file = getRenderFolder().getChildFile ("ChopBloom " + juce::String (juce::roundToInt (bpm)) + "bpm "
                                                 + juce::String (bars) + (bars == 1 ? " bar " : " bars ")
                                                 + juce::Time::getCurrentTime().formatted ("%H%M%S") + ".wav")
                    .getNonexistentSibling();
    juce::WavAudioFormat wav;
    auto stream = std::make_unique<juce::FileOutputStream> (file);
    if (! stream->openedOk()) { problem = "Couldn't write to " + getRenderFolder().getFullPathName(); return {}; }
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (stream.get(), rate, 2, 24, {}, 0));
    if (! w) { problem = "Couldn't create the WAV file."; return {}; }
    stream.release();
    w->writeFromAudioSampleBuffer (out, 0, end);
    return file;
}

juce::AudioProcessorEditor* ChopBloomProcessor::createEditor() { return new ChopBloomEditor (*this); }

#if ! CHOPBLOOM_TEST_BUILD
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ChopBloomProcessor(); }
#endif
