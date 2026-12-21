// ChopBloom - the extra effect slot on Crush, Space and the master: one effect, one Amount.
#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>

namespace cb
{
enum FxType { fxOff = 0, fxFilter, fxDistortion, fxShaper, fxDynamics, fxGlitch, fxGrains, fxDelay, fxReverb, fxCount };
inline const char* fxNames[] = { "Off", "Filter", "Distortion", "Shaper", "Dynamics", "Glitch", "Grains", "Delay", "Reverb" };

class FxSlot
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        const int len = (int) (sr * 2.0); // room for a beat at 30 BPM, grains and the delay
        buf.setSize (2, len);
        reverb.setSampleRate (sr);
        reset();
        amountSm.reset (sr, 0.03);
    }

    void reset()
    {
        buf.clear();
        write = 0;
        for (auto& f : svf) f = {};
        env = 0;
        glitchLeft = 0; glitchOn = false; glitchPos = 0; glitchLen = 1; stepCount = 0;
        for (auto& g : grains) g = {};
        grainTimer = 0;
        reverb.reset();
        rng.setSeed (12345);
        lastType = -1;
    }

    // type and amount 0..1, bpm for the tempo-synced ones
    void process (float* l, float* r, int n, int type, float amount, double bpm)
    {
        if (type != lastType) { if (lastType >= 0) reset(); lastType = type; }
        amountSm.setTargetValue (juce::jlimit (0.0f, 1.0f, amount));
        if (type <= fxOff || type >= fxCount || buf.getNumSamples() == 0) { amountSm.skip (n); return; }
        bpm = juce::jlimit (30.0, 300.0, bpm);
        const int len = buf.getNumSamples();
        float* bl = buf.getWritePointer (0);
        float* br = buf.getWritePointer (1);

        if (type == fxReverb)
        {
            juce::Reverb::Parameters p;
            const float a = amountSm.getTargetValue();
            amountSm.skip (n);
            p.roomSize = 0.5f + 0.45f * a; p.damping = 0.4f; p.wetLevel = 0.4f * a; p.dryLevel = 1.0f - 0.45f * a; p.width = 1.0f;
            reverb.setParameters (p);
            reverb.processStereo (l, r, n);
            return;
        }

        const int sixteenth = juce::jmax (16, (int) (sr * 15.0 / bpm));
        for (int i = 0; i < n; ++i)
        {
            const float a = amountSm.getNextValue();
            float x = l[i], y = r[i];
            bl[write] = x; br[write] = y; // input history for glitch, grains and delay
            switch (type)
            {
                case fxFilter:
                {
                    // low-pass that closes as Amount goes up, with a little resonance
                    const float fc = 18000.0f * std::pow (0.011f, a);
                    const float g = std::tan ((float) juce::MathConstants<double>::pi * juce::jmin (fc, (float) sr * 0.45f) / (float) sr);
                    const float k = 2.0f - 0.8f * a; // 1/Q, a gentle peak
                    x = svfLow (svf[0], x, g, k);
                    y = svfLow (svf[1], y, g, k);
                    break;
                }
                case fxDistortion:
                {
                    const float drive = 1.0f + a * 24.0f, make = 1.0f / (1.0f + 0.12f * drive);
                    x = std::tanh (x * drive) * make;
                    y = std::tanh (y * drive) * make;
                    break;
                }
                case fxShaper:
                {
                    // wavefolder blended in
                    const float f = 1.0f + a * 5.0f;
                    x = (1.0f - a) * x + a * 0.4f * std::sin (x * f * 1.5707963f);
                    y = (1.0f - a) * y + a * 0.4f * std::sin (y * f * 1.5707963f);
                    break;
                }
                case fxDynamics:
                {
                    // compressor: lower threshold and more make-up as Amount goes up
                    const float lvl = juce::jmax (std::abs (x), std::abs (y));
                    const float att = 1.0f - std::exp (-1.0f / (0.003f * (float) sr)), rel = 1.0f - std::exp (-1.0f / (0.12f * (float) sr));
                    env += (lvl > env ? att : rel) * (lvl - env);
                    const float thr = juce::Decibels::decibelsToGain (-30.0f * a);
                    float gain = 1.0f;
                    if (env > thr && env > 1.0e-6f) gain = std::pow (thr / env, 0.75f); // 4:1
                    gain *= juce::Decibels::decibelsToGain (14.0f * a);
                    x *= gain; y *= gain;
                    break;
                }
                case fxGlitch:
                {
                    // on each 1/16, sometimes repeat a short bit of what just played
                    if (stepCount <= 0)
                    {
                        stepCount = sixteenth;
                        glitchOn = rng.nextFloat() < a * 0.7f;
                        const int divs[] = { 2, 4, 8 };
                        glitchLen = juce::jmax (16, sixteenth / divs[rng.nextInt (3)]);
                        glitchPos = (write - glitchLen + len) % len;
                        glitchLeft = 0;
                    }
                    --stepCount;
                    if (glitchOn)
                    {
                        const int p = (glitchPos + glitchLeft) % len;
                        const float w = glitchLeft < 32 ? glitchLeft / 32.0f : glitchLeft > glitchLen - 32 ? (glitchLen - glitchLeft) / 32.0f : 1.0f;
                        x = bl[p] * w; y = br[p] * w;
                        glitchLeft = (glitchLeft + 1) % glitchLen;
                    }
                    break;
                }
                case fxGrains:
                {
                    // short windowed grains from the last moment, blended in
                    const int gLen = (int) (sr * 0.07);
                    if (--grainTimer <= 0)
                    {
                        grainTimer = gLen / 3;
                        for (auto& g : grains)
                            if (g.left <= 0)
                            {
                                g.len = g.left = gLen;
                                g.pos = (double) ((write - gLen - rng.nextInt ((int) (sr * 0.35)) + 2 * len) % len);
                                g.rate = rng.nextFloat() < 0.3f ? (rng.nextBool() ? 2.0 : 0.5) : 1.0;
                                break;
                            }
                    }
                    float gx = 0, gy = 0;
                    for (auto& g : grains)
                    {
                        if (g.left <= 0) continue;
                        const float t = 1.0f - (float) g.left / (float) g.len;
                        const float w = 0.5f - 0.5f * std::cos (6.2831853f * t);
                        const int p = ((int) g.pos) % len;
                        gx += bl[p] * w; gy += br[p] * w;
                        g.pos += g.rate; if (g.pos >= len) g.pos -= len;
                        --g.left;
                    }
                    x = (1.0f - a) * x + a * gx * 0.8f;
                    y = (1.0f - a) * y + a * gy * 0.8f;
                    break;
                }
                case fxDelay:
                {
                    // 3/16 echo with feedback, Amount sets the mix
                    const int d = juce::jlimit (1, len - 1, sixteenth * 3);
                    const int p = (write - d + len) % len;
                    const float ex = bl[p], ey = br[p];
                    bl[write] = l[i] + ey * 0.45f; // ping-pong feedback into the history
                    br[write] = r[i] + ex * 0.45f;
                    x = l[i] + ex * a;
                    y = r[i] + ey * a;
                    break;
                }
                default: break;
            }
            l[i] = x; r[i] = y;
            write = (write + 1) % len;
        }
    }

private:
    struct Svf { float ic1 = 0, ic2 = 0; };
    static float svfLow (Svf& s, float v0, float g, float k)
    {
        const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
        const float v3 = v0 - s.ic2;
        const float v1 = a1 * s.ic1 + a2 * v3;
        const float v2 = s.ic2 + a2 * s.ic1 + a3 * v3;
        s.ic1 = 2.0f * v1 - s.ic1;
        s.ic2 = 2.0f * v2 - s.ic2;
        return v2;
    }
    struct Grain { double pos = 0, rate = 1; int len = 0, left = 0; };

    double sr = 44100.0;
    juce::AudioBuffer<float> buf;
    int write = 0;
    Svf svf[2];
    float env = 0;
    bool glitchOn = false;
    int glitchLeft = 0, glitchPos = 0, glitchLen = 1, stepCount = 0;
    Grain grains[6];
    int grainTimer = 0;
    juce::Reverb reverb;
    juce::Random rng;
    juce::SmoothedValue<float> amountSm;
    int lastType = -1;
};
} // namespace cb
