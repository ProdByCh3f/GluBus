#pragma once
#include <algorithm>
#include <cmath>

// Glue-compressor core. Runs at the oversampled rate; no JUCE dependency.
namespace glubus
{
enum Mode { modern = 0, vintage = 1, punch = 2 };

struct Settings
{
    float thresholdDb = -16, ratio = 4, attackMs = 10, releaseSec = 0.3f;
    float makeupDb = 0, mix = 1, drive = 0.35f, inputDb = 0, outputDb = 0;
    bool autoRelease = false, autoMakeup = false;
    int mode = modern;
};

class Compressor
{
public:
    // no allocation: safe to call from the audio thread when oversampling changes
    void setRate (double sampleRate)
    {
        fs = sampleRate;
        smooth = coef (0.02);
        peakDecay = coef (0.008);
        rmsCoef = coef (0.006);
        loudCoef = coef (1.5);
        dcR = (float) std::exp (-2.0 * pi * 5.0 / fs);
        dezip = std::min (1.0f, (float) (0.02 * 192000.0 / fs)); // ~0.25 ms
        set (target);
        for (int c = 0; c < 2; ++c) hpX[c] = hpY[c] = dcX[c] = dcY[c] = 0;
    }

    void reset (const Settings& s)
    {
        set (s);
        thr = s.thresholdDb; ratio = s.ratio; makeup = s.makeupDb; mix = s.mix; drive = s.drive;
        inGain = fromDb (s.inputDb); outGain = fromDb (s.outputDb);
        vint = s.mode == vintage ? 1.0f : 0.0f;
        pun = s.mode == punch ? 1.0f : 0.0f;
        autoAmt = s.autoMakeup ? 1.0f : 0.0f;
        for (int c = 0; c < 2; ++c) hpX[c] = hpY[c] = dcX[c] = dcY[c] = 0;
        peak = ms = fast = slow = gr = 0;
        inEnergy = outEnergy = autoDb = 0;
        counter = 0;
    }

    void set (const Settings& s)
    {
        target = s;
        const bool v = s.mode == vintage, p = s.mode == punch;
        // punch never attacks faster than ~5 ms, so transients always get through
        const double attMs = p ? std::max (3.0f, s.attackMs) * 1.8 : s.attackMs * (v ? 1.35 : 1.0);
        attA = coef (attMs * 0.001);
        relA = coef (s.releaseSec * (p ? 0.7 : 1.0));
        autoFastRel = coef (v ? 0.12 : p ? 0.05 : 0.08);
        autoSlowAtt = coef (v ? 0.35 : 0.25);
        autoSlowRel = coef (v ? 1.6 : p ? 0.7 : 1.1);
        // sidechain high-pass keeps the kick from pumping the whole bus
        hpR = (float) std::exp (-2.0 * pi * (v ? 90.0 : p ? 100.0 : 60.0) / fs);
    }

    float gainReductionDb() const { return gr; }
    float autoMakeupDb() const    { return autoDb; }

    void process (float& l, float& r, int numChannels)
    {
        const float k = 1 - smooth;
        thr     += k * (target.thresholdDb - thr);
        ratio   += k * (target.ratio - ratio);
        makeup  += k * (target.makeupDb - makeup);
        mix     += k * (target.mix - mix);
        drive   += k * (target.drive - drive);
        vint    += k * ((target.mode == vintage ? 1.0f : 0.0f) - vint);
        pun     += k * ((target.mode == punch ? 1.0f : 0.0f) - pun);
        autoAmt += k * ((target.autoMakeup ? 1.0f : 0.0f) - autoAmt);
        if ((counter & 31) == 0) { inTarget = fromDb (target.inputDb); outTarget = fromDb (target.outputDb); }
        inGain  += k * (inTarget - inGain);
        outGain += k * (outTarget - outGain);

        float* io[2] = { &l, &r };
        float linked = 0;
        for (int c = 0; c < numChannels; ++c)
        {
            *io[c] *= inGain;
            const float x = *io[c];
            const float h = 0.5f * (1 + hpR) * (x - hpX[c]) + hpR * hpY[c];
            hpX[c] = x; hpY[c] = h;
            linked = std::max (linked, std::abs (h)); // stereo link: image never shifts
        }

        peak = std::max (linked, peak * peakDecay);
        ms = rmsCoef * ms + (1 - rmsCoef) * linked * linked;
        const float peakDb = toDb (peak);
        const float level = peakDb + vint * (toDb (std::sqrt (2.0f * ms)) - peakDb); // sine-calibrated RMS

        const float knee = 6.0f + 10.0f * vint - 4.0f * pun;
        const float over = level - thr;
        const float t = std::clamp (over / 18.0f, 0.0f, 1.0f);
        float eff = 1.0f + (ratio - 1.0f) * (1.0f - vint * 0.5f * (1.0f - t)); // vari-mu curve
        eff = 1.0f + (eff - 1.0f) * (1.0f + 0.7f * pun);                       // punch hits harder
        const float slope = 1.0f - 1.0f / eff;
        float want = 0;
        if (over >= knee * 0.5f)      want = slope * over;
        else if (over > -knee * 0.5f) want = slope * (over + knee * 0.5f) * (over + knee * 0.5f) / (2 * knee);

        fast = follow (fast, want, attA, target.autoRelease ? autoFastRel : relA);
        if (target.autoRelease) slow = follow (slow, want, autoSlowAtt, autoSlowRel);
        else                    slow *= relA;
        gr += dezip * (std::max (fast, slow) - gr);
        if (gr < 1.0e-6f) gr = 0;

        const float g = fromDb (-gr);
        // vintage: asymmetric (even harmonics). punch: nearly symmetric (odd)
        const float colour = std::min (1.0f, vint + 0.35f * pun); // punch keeps its peaks
        const float d = 0.4f + 2.0f * drive;
        const float bias = 0.12f * vint / std::max (colour, 1.0e-3f);
        const float tb = colour > 1.0e-4f ? std::tanh (d * bias) : 0.0f;
        const float norm = 1.0f / (d * (1 - tb * tb)); // unity gain for quiet signals

        float wet[2] {}, inSq = 0, outSq = 0;
        for (int c = 0; c < numChannels; ++c)
        {
            const float dry = *io[c];
            float comp = dry * g;
            if (colour > 1.0e-4f) // modern stays bit-clean
            {
                const float diff = (std::tanh (d * (comp + bias)) - tb) * norm - comp;
                const float blocked = diff - dcX[c] + dcR * dcY[c];
                dcX[c] = diff; dcY[c] = blocked;
                comp += colour * blocked;
            }
            wet[c] = comp;
            inSq += dry * dry; outSq += comp * comp;
        }

        // auto makeup matches the loudness before and after, frozen during silence
        if (inSq > 1.0e-6f)
        {
            inEnergy  = loudCoef * inEnergy  + (1 - loudCoef) * inSq;
            outEnergy = loudCoef * outEnergy + (1 - loudCoef) * outSq;
        }
        if ((counter++ & 63) == 0 && outEnergy > 1.0e-12f)
            autoTarget = std::clamp (10.0f * std::log10 (inEnergy / outEnergy), 0.0f, 24.0f);
        autoDb += k * ((inEnergy > 0 ? autoTarget : 0.0f) - autoDb);

        const float mk = fromDb (makeup + autoAmt * (autoDb - makeup));
        for (int c = 0; c < numChannels; ++c)
        {
            const float dry = *io[c];
            *io[c] = (dry + mix * (wet[c] * mk - dry)) * outGain;
        }
    }

private:
    static constexpr double pi = 3.14159265358979;
    float coef (double seconds) const { return (float) std::exp (-1.0 / (seconds * fs)); }
    static float toDb (float x) { return 20.0f * std::log10 (std::max (x, 1.0e-6f)); }
    static float fromDb (float db) { return std::pow (10.0f, db * 0.05f); }
    static float follow (float s, float in, float a, float rel)
    {
        const float c = in > s ? a : rel;
        return c * s + (1 - c) * in;
    }

    Settings target;
    double fs = 192000;
    unsigned counter = 0;
    float smooth = 0, peakDecay = 0, rmsCoef = 0, loudCoef = 0, dcR = 0, hpR = 0, dezip = 0.02f;
    float attA = 0, relA = 0, autoFastRel = 0, autoSlowAtt = 0, autoSlowRel = 0;
    float thr = -16, ratio = 4, makeup = 0, mix = 1, drive = 0.35f, vint = 0, pun = 0, autoAmt = 0;
    float inGain = 1, outGain = 1, inTarget = 1, outTarget = 1;
    float inEnergy = 0, outEnergy = 0, autoDb = 0, autoTarget = 0;
    float hpX[2] {}, hpY[2] {}, dcX[2] {}, dcY[2] {};
    float peak = 0, ms = 0, fast = 0, slow = 0, gr = 0;
};
}
