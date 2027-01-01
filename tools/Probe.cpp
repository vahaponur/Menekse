// Dev tool: numeric checks of the voice (levels, resonant frequency, accent sweep, stability).
#include <JuceHeader.h>
#include "DSP/AcidVoice.h"

static void measure (mn::VoiceParams vp, int note, bool accent, float seconds, float& rms, float& peak, float& zcHz)
{
    mn::AcidVoice v; v.prepare (48000.0); v.setParams (vp);
    const int n = (int) (96000 * seconds);
    std::vector<float> buf ((size_t) n);
    v.noteOn (note, accent, false, false);
    v.render (buf.data(), n);
    double sq = 0; peak = 0; int zc = 0;
    const int skip = n / 4;
    for (int i = skip; i < n; ++i) { sq += buf[i] * buf[i]; peak = std::max (peak, std::abs (buf[i])); if (buf[i - 1] < 0 && buf[i] >= 0) ++zc; }
    rms = (float) std::sqrt (sq / (n - skip)); zcHz = zc / (seconds * 0.75f);
}

int main()
{
    mn::VoiceParams base; base.envMod = 0.f; base.tNoise = 0.f; base.tDrift = 0.f; base.tClick = false;
    std::printf ("--- level vs cutoff/res (C2 saw, env mod 0)   rms / peak\n");
    for (float res : { 0.f, 0.5f, 0.7f, 0.85f, 1.f })
    {
        std::printf ("res %.2f (k=%5.2f): ", res, mk::resK (res));
        for (float cut : { 0.f, 0.2f, 0.4f, 0.6f, 0.8f, 1.f })
        {
            auto vp = base; vp.res = res; vp.cutoff = cut; float r, p, z; measure (vp, 36, false, 1.0f, r, p, z);
            std::printf (" %.3f/%.2f", r, p);
        }
        std::printf ("\n");
    }
    std::printf ("--- same, square\n");
    for (float res : { 0.f, 0.7f, 1.f })
    {
        std::printf ("res %.2f: ", res);
        for (float cut : { 0.f, 0.2f, 0.4f, 0.6f, 0.8f, 1.f })
        {
            auto vp = base; vp.wave = 1; vp.res = res; vp.cutoff = cut; float r, p, z; measure (vp, 36, false, 1.0f, r, p, z);
            std::printf (" %.3f/%.2f", r, p);
        }
        std::printf ("\n");
    }
    std::printf ("--- level vs note (cut .4 res .7): ");
    for (int note : { 24, 30, 36, 42, 48, 54, 60 }) { auto vp = base; float r, p, z; measure (vp, note, false, 1.0f, r, p, z); std::printf (" n%d %.3f", note, r); }
    std::printf ("\n--- resonant peak (strongest harmonic of a 27.5 Hz saw at res 1): ");
    for (float cut : { 0.2f, 0.4f, 0.6f, 0.8f })
    {
        auto vp = base; vp.res = 1.f; vp.cutoff = cut;
        mn::AcidVoice v; v.prepare (48000.0); v.setParams (vp);
        const int n = 96000; std::vector<float> buf ((size_t) n);
        v.noteOn (21, false, false, false); v.render (buf.data(), n);
        double best = 0, bestF = 0;
        for (int h = 3; h < 200; ++h)
        {
            const double f = 27.5 * h, w = 2.0 * juce::MathConstants<double>::pi * f / 96000.0; double re = 0, im = 0;
            for (int i = n / 2; i < n; ++i) { re += buf[i] * std::cos (w * i); im += buf[i] * std::sin (w * i); }
            const double m = re * re + im * im; if (m > best) { best = m; bestF = f; }
        }
        std::printf (" want %.0f got %.0f |", mk::cutoffHz (cut), bestF);
    }
    std::printf ("\n--- harmonics 1..12 of C2 saw, cutoff 520 Hz (= 8th harmonic)\n");
    for (float res : { 0.f, 0.5f, 0.7f, 0.85f, 1.f })
    {
        auto vp = base; vp.res = res; vp.cutoff = 0.4f;
        mn::AcidVoice v; v.prepare (48000.0); v.setParams (vp);
        const int n = 96000; std::vector<float> buf ((size_t) n);
        v.noteOn (36, false, false, false); v.render (buf.data(), n);
        std::printf ("res %.2f:", res);
        for (int h = 1; h <= 12; ++h)
        {
            const double f = 65.406 * h, w = 2.0 * juce::MathConstants<double>::pi * f / 96000.0; double re = 0, im = 0;
            for (int i = n / 2; i < n; ++i) { re += buf[i] * std::cos (w * i); im += buf[i] * std::sin (w * i); }
            std::printf (" %.3f", 2.0 * std::sqrt (re * re + im * im) / (n / 2));
        }
        std::printf ("\n");
    }
    std::printf ("--- accent: peak cutoff of 6 repeated accented 16ths @130bpm\n");
    for (float res : { 0.1f, 0.6f, 1.f })
    {
        auto vp = base; vp.res = res; vp.envMod = 0.3f; vp.accent = 1.f;
        mn::AcidVoice v; v.prepare (48000.0); v.setParams (vp);
        const int step = (int) (96000 * 60.0 / 130.0 / 4.0);
        std::vector<float> buf ((size_t) step);
        std::printf ("res %.1f base %.0f Hz: ", res, mk::cutoffHz (vp.cutoff));
        for (int s = 0; s < 6; ++s)
        {
            v.noteOn (36, true, false, false);
            float pk = 0; int at = 0;
            for (int i = 0; i < step; i += 32) { if (i == step / 2 / 32 * 32) v.noteOff(); v.render (buf.data() + i, std::min (32, step - i)); if (v.cutoffNow() > pk) { pk = v.cutoffNow(); at = i; } }
            std::printf (" %.0f@%dms", pk, at * 1000 / 96000);
        }
        std::printf ("\n");
    }
    std::printf ("--- stability sweep: ");
    {
        juce::Random r (1); mn::AcidVoice v; v.prepare (48000.0); std::vector<float> buf (512); bool ok = true; float mx = 0;
        for (int it = 0; it < 4000; ++it)
        {
            mn::VoiceParams vp; vp.wave = r.nextInt (2); vp.cutoff = r.nextFloat(); vp.res = r.nextFloat(); vp.envMod = r.nextFloat(); vp.decay = r.nextFloat();
            vp.accent = r.nextFloat(); vp.tCut = r.nextFloat(); vp.tAccEnv = r.nextFloat(); vp.tC13 = r.nextFloat(); vp.tune = r.nextFloat() * 24 - 12;
            v.setParams (vp);
            if (it % 3 == 0) v.noteOn (24 + r.nextInt (60), r.nextBool(), r.nextBool(), r.nextBool());
            if (it % 7 == 0) v.noteOff();
            v.render (buf.data(), 512);
            for (float s : buf) { if (! std::isfinite (s)) ok = false; mx = std::max (mx, std::abs (s)); }
        }
        std::printf ("%s max %.2f\n", ok ? "finite" : "NAN", mx);
    }
    return 0;
}
