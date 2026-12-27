#include "PluginEditor.h"
#include <cstdio>
#include <random>

static int failures = 0;
static void check (bool ok, const char* name, double v)
{
    std::printf ("%s  %-46s %.4f\n", ok ? "ok  " : "FAIL", name, v);
    if (! ok) ++failures;
}
static void set (GluBusProcessor& p, const char* id, float v)
{
    auto* q = p.apvts.getParameter (id);
    q->setValueNotifyingHost (q->convertTo0to1 (v));
}
using Buf = juce::AudioBuffer<float>;
static Buf sine (double fs, double sec, double hz, float db)
{
    Buf b (2, (int) (fs * sec));
    for (int i = 0; i < b.getNumSamples(); ++i)
        for (int c = 0; c < 2; ++c)
            b.setSample (c, i, juce::Decibels::decibelsToGain (db) * (float) std::sin (2 * 3.141592653589793 * hz * i / fs));
    return b;
}
static void run (GluBusProcessor& p, Buf& b, int block = 512)
{
    juce::MidiBuffer m;
    for (int pos = 0; pos < b.getNumSamples(); pos += block)
    {
        Buf view (b.getArrayOfWritePointers(), 2, pos, juce::jmin (block, b.getNumSamples() - pos));
        p.processBlock (view, m);
    }
}
static double amp (const Buf& b, double fs, double hz) // amplitude of one frequency in the last half second
{
    const int n = (int) (fs / 2), start = b.getNumSamples() - n;
    double re = 0, im = 0;
    for (int i = 0; i < n; ++i)
    {
        const double w = 2 * 3.141592653589793 * hz * i / fs, x = b.getSample (0, start + i);
        re += x * std::cos (w); im += x * std::sin (w);
    }
    return 2 * std::sqrt (re * re + im * im) / n;
}
static double dB (double x) { return 20 * std::log10 (x + 1e-12); }

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    for (double fs : { 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        for (int vint = 0; vint < 2; ++vint)
        {
            GluBusProcessor p;
            set (p, "mode", (float) vint);
            p.prepareToPlay (fs, 512);
            std::printf ("-- fs %.0f %s, latency %d\n", fs, vint ? "vintage" : "modern", p.getLatencySamples());
            auto b = sine (fs, 2.0, 1000, -6); // 10 dB over threshold, 4:1 => about 7.5 dB GR
            run (p, b);
            const double gr = -6 - dB (amp (b, fs, 1000));
            check (gr > (vint ? 4.0 : 6.3) && gr < 8.5, "static gain reduction, dB", gr);
            const double h2 = dB (amp (b, fs, 2000) / amp (b, fs, 1000));
            const double h3 = dB (amp (b, fs, 3000) / amp (b, fs, 1000));
            check (vint ? h2 > -50 && h2 < -18 : h2 < -70, "2nd harmonic, dBc", h2);
            check (h3 < -30, "3rd harmonic, dBc", h3);
        }
    }

    const double fs = 48000;
    { // mix 0 must be the input, delayed by the reported latency
        GluBusProcessor p; set (p, "mix", 0); set (p, "makeup", 12); p.prepareToPlay (fs, 512);
        auto b = sine (fs, 1.0, 997, -6), ref = sine (fs, 1.0, 997, -6);
        run (p, b);
        double err = 0; const int lat = p.getLatencySamples();
        for (int i = 2000; i < b.getNumSamples(); ++i)
            err = juce::jmax (err, (double) std::abs (b.getSample (0, i) - ref.getSample (0, i - lat)));
        check (err < 0.01, "mix 0 nulls against delayed input", err);
    }
    for (int isAuto = 0; isAuto < 2; ++isAuto)
    { // long burst then quiet: auto release has a slow tail, manual 0.1 s does not
        GluBusProcessor p; set (p, "release", 0.1f); set (p, "auto", (float) isAuto); p.prepareToPlay (fs, 512);
        auto loud = sine (fs, 2.0, 1000, -4); run (p, loud);
        auto quiet = sine (fs, 0.5, 1000, -50); run (p, quiet);
        p.meterGr = 0; auto probe = sine (fs, 0.02, 1000, -50); run (p, probe);
        const double left = p.meterGr.load();
        check (isAuto ? left > 2.0 : left < 0.2, isAuto ? "auto release tail after 0.5 s, dB" : "0.1 s release after 0.5 s, dB", left);
    }
    { // abuse: random block sizes, NaN/inf, extreme settings, live toggling
        GluBusProcessor p; p.prepareToPlay (fs, 128);
        std::mt19937 rng (1); std::uniform_real_distribution<float> u (-2, 2), v (0, 1);
        juce::MidiBuffer m; bool finite = true; double peakOut = 0;
        for (int it = 0; it < 1500; ++it)
        {
            if (it % 7 == 0)
                for (auto* q : p.getParameters()) q->setValueNotifyingHost (v (rng));
            Buf b (2, (int) (rng() % 700));
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < b.getNumSamples(); ++i) b.setSample (c, i, u (rng));
            if (it % 101 == 0 && b.getNumSamples() > 3) { b.setSample (0, 1, NAN); b.setSample (1, 2, INFINITY); }
            p.processBlock (b, m);
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < b.getNumSamples(); ++i)
                { finite &= std::isfinite (b.getSample (c, i)); peakOut = juce::jmax (peakOut, (double) std::abs (b.getSample (c, i))); }
        }
        check (finite, "stress test output finite, peak", peakOut);
    }
    { // switching vintage during a tone must not click
        GluBusProcessor p; set (p, "threshold", -24); p.prepareToPlay (fs, 512);
        auto a = sine (fs, 1.0, 100, -10); run (p, a);
        set (p, "mode", 1); auto b = sine (fs, 1.0, 100, -10); run (p, b);
        double step = 0;
        for (int i = 1; i < 9600; ++i) step = juce::jmax (step, (double) std::abs (b.getSample (0, i) - b.getSample (0, i - 1)));
        check (step < 0.02, "max sample step while toggling", step);
    }
    { // state round trip
        GluBusProcessor a, b; set (a, "ratio", 7); set (a, "mode", 2); set (a, "mix", 63);
        juce::MemoryBlock mb; a.getStateInformation (mb); b.setStateInformation (mb.getData(), (int) mb.getSize());
        check (std::abs (b.apvts.getRawParameterValue ("ratio")->load() - 7) < 0.01f
               && b.apvts.getRawParameterValue ("mode")->load() > 1.5f, "state round trip", 1);
    }
    { // punch compresses harder than modern, and lets more of a transient through
        double gr[2], peakOfHit[2];
        for (int i = 0; i < 2; ++i)
        {
            GluBusProcessor p; set (p, "mode", i ? 2.0f : 0.0f); set (p, "attack", 1); p.prepareToPlay (fs, 512);
            auto quiet = sine (fs, 0.3, 1000, -40); run (p, quiet);
            auto loud = sine (fs, 1.5, 1000, -6); run (p, loud);
            peakOfHit[i] = loud.getMagnitude (0, p.getLatencySamples() + 48, 96);
            gr[i] = -6 - dB (amp (loud, fs, 1000));
        }
        check (gr[1] > gr[0] + 0.7, "punch extra gain reduction, dB", gr[1] - gr[0]);
        std::printf ("     transient peaks %.3f %.3f\n", peakOfHit[0], peakOfHit[1]);
        check (peakOfHit[1] > peakOfHit[0] * 1.1, "punch transient vs modern, ratio", peakOfHit[1] / peakOfHit[0]);
    }
    for (int mode = 0; mode < 3; ++mode)
    { // auto makeup restores the input loudness
        GluBusProcessor p; set (p, "mode", (float) mode); set (p, "threshold", -24); set (p, "automakeup", 1); p.prepareToPlay (fs, 512);
        auto b = sine (fs, 12, 1000, -8); run (p, b);
        const double diff = dB (amp (b, fs, 1000)) + 8;
        check (std::abs (diff) < 0.5, "auto makeup loudness error, dB", diff);
    }
    { // input and output gain
        GluBusProcessor p; set (p, "mix", 0); set (p, "input", 6); set (p, "output", -10); p.prepareToPlay (fs, 512);
        auto b = sine (fs, 1, 1000, -10); run (p, b);
        check (std::abs (dB (amp (b, fs, 1000)) + 14) < 0.05, "input +6 and output -10, result dB", dB (amp (b, fs, 1000)));
    }
    { // every oversampling mode: same latency, aligned dry signal, live switching
        GluBusProcessor p; set (p, "mix", 0); p.prepareToPlay (fs, 512);
        const int lat = p.getLatencySamples();
        for (int os : { 0, 1, 2, 3, 0, 2 })
        {
            set (p, "os", (float) os);
            auto b = sine (fs, 0.5, 997, -6), ref = sine (fs, 0.5, 997, -6); run (p, b);
            double err = 0;
            for (int i = 4000; i < b.getNumSamples(); ++i)
                err = juce::jmax (err, (double) std::abs (b.getSample (0, i) - ref.getSample (0, i - lat)));
            check (err < 0.01 && p.getLatencySamples() == lat, "oversampling alignment error", err);
        }
    }
    { // aliasing: 3rd harmonic of 10 kHz folds to 18 kHz at 48 kHz
        double alias[2];
        for (int i = 0; i < 2; ++i)
        {
            GluBusProcessor p; set (p, "mode", 1); set (p, "drive", 100); set (p, "threshold", 0); set (p, "os", i ? 2.0f : 0.0f);
            p.prepareToPlay (fs, 512);
            auto b = sine (fs, 1, 10000, -3); run (p, b);
            alias[i] = dB (amp (b, fs, 18000) / amp (b, fs, 10000));
        }
        check (alias[1] < alias[0] - 30, "aliasing improvement at 4x, dB", alias[0] - alias[1]);
    }
    { // VU ballistics: 0 VU tone, 99 % of the step after about 300 ms
        GrMeter m; m.showGr = false;
        const float zeroDeflection = 1.0f / 1.4125f;
        m.advance (0.0801f, 0, 0.1f); m.advance (0.0801f, 0, 0.1f); m.advance (0.0801f, 0, 0.1f);
        check (std::abs (m.position / zeroDeflection - 1) < 0.03, "VU position after 300 ms, relative", m.position / zeroDeflection);
    }
    { // presets
        const auto file = juce::File::createTempFile (".glubuspreset");
        GluBusProcessor a, b; a.loadFactoryPreset (4); set (a, "output", -3);
        const bool saved = a.savePreset (file), loaded = b.loadPreset (file);
        bool same = true;
        for (auto* id : { "threshold", "ratio", "attack", "release", "mix", "output", "mode", "automakeup" })
            same &= std::abs (a.apvts.getRawParameterValue (id)->load() - b.apvts.getRawParameterValue (id)->load()) < 0.01f;
        check (saved && loaded && same, "preset file round trip", 1);
        file.replaceWithText ("garbage");
        check (! b.loadPreset (file), "broken preset rejected", 1);
        file.deleteFile();
    }
    { // CPU
        GluBusProcessor p; p.prepareToPlay (fs, 512); auto b = sine (fs, 10, 220, -6);
        const auto t0 = juce::Time::getMillisecondCounterHiRes(); run (p, b);
        const double pct = (juce::Time::getMillisecondCounterHiRes() - t0) / 100.0;
        check (pct < 10, "CPU, percent of realtime (48 kHz stereo)", pct);
    }
    if (argc > 1) // screenshots with the meters driven by real audio
    {
        struct Shot { const char* name; int theme, meterGr, preset; float level; };
        for (auto shot : { Shot { "dark-gr", 0, 1, 1, -10.0f }, Shot { "retro-vu", 1, 0, 3, -18.5f }, Shot { "punch", 0, 0, 2, -18.0f } })
        {
            GluBusProcessor p; p.loadFactoryPreset (shot.preset);
            p.uiTheme = shot.theme; p.uiMeterGr = shot.meterGr; p.prepareToPlay (48000, 512);
            auto warm = sine (48000, 4, 220, shot.level); run (p, warm);
            std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor());
            for (int i = 0; i < 70; ++i)
            {
                auto more = sine (48000, 0.02, 200, shot.level); run (p, more);
                juce::MessageManager::getInstance()->runDispatchLoopUntil (20);
            }
            juce::File out (juce::String (argv[1]) + "/" + shot.name + ".png");
            out.deleteFile(); juce::FileOutputStream s (out);
            juce::PNGImageFormat().writeImageToStream (e->createComponentSnapshot (e->getLocalBounds(), true, 1.0f), s);
        }
    }
    std::printf ("failures: %d\n", failures);
    return failures != 0;
}
