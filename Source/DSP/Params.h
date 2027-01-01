#pragma once
#include <JuceHeader.h>

// Parameter IDs. Knobs are stored 0..1 and mapped to real units by the functions in `mk`.
namespace P
{
#define MN_ID(name, str) inline constexpr const char* name = str;
    // voice (the six classic knobs + the extra ones)
    MN_ID (wave, "wave")           MN_ID (tune, "tune")           MN_ID (cutoff, "cutoff")       MN_ID (res, "res")
    MN_ID (envMod, "envmod")       MN_ID (decay, "decay")         MN_ID (accent, "accent")
    MN_ID (slide, "slide")         MN_ID (sweep, "sweep")         MN_ID (attack, "attack")       MN_ID (accDecay, "accdecay")
    MN_ID (accVol, "accvol")       MN_ID (vibSpeed, "vibspeed")   MN_ID (vibDepth, "vibdepth")
    MN_ID (coupleSweep, "couple_sweep")                           MN_ID (coupleAcc, "couple_acc")
    // trim pots (under the hood)
    MN_ID (tCut, "t_cut")          MN_ID (tBass, "t_bass")        MN_ID (tAccEnv, "t_accenv")    MN_ID (tAccAmp, "t_accamp")
    MN_ID (tC13, "t_c13")          MN_ID (tScale, "t_scale")      MN_ID (tPw, "t_pw")            MN_ID (tClick, "t_click")
    MN_ID (tNoise, "t_noise")      MN_ID (tDrift, "t_drift")
    // distortion
    MN_ID (distOn, "dist_on")      MN_ID (distModel, "dist_model") MN_ID (dyn, "dyn")            MN_ID (dynPost, "dyn_post")
    MN_ID (drive, "dist_drive")    MN_ID (color, "dist_color")    MN_ID (distMix, "dist_mix")
    // insert effects
    MN_ID (fxOrder, "fx_order")    MN_ID (fxBypass, "fx_bypass")
    MN_ID (revOn, "rev_on")        MN_ID (revPre, "rev_pre")      MN_ID (revSize, "rev_size")    MN_ID (revDecay, "rev_decay")
    MN_ID (revBright, "rev_bright") MN_ID (revDiff, "rev_diff")   MN_ID (revMod, "rev_mod")      MN_ID (revEl, "rev_el")       MN_ID (revMix, "rev_mix")
    MN_ID (eqOn, "eq_on")          MN_ID (eqF1, "eq_f1")          MN_ID (eqG1, "eq_g1")          MN_ID (eqF2, "eq_f2")         MN_ID (eqG2, "eq_g2")
    MN_ID (eqF3, "eq_f3")          MN_ID (eqG3, "eq_g3")          MN_ID (eqF4, "eq_f4")          MN_ID (eqG4, "eq_g4")
    MN_ID (dlyOn, "dly_on")        MN_ID (dlySync, "dly_sync")    MN_ID (dlyL, "dly_l")          MN_ID (dlyR, "dly_r")         MN_ID (dlyTime, "dly_time")
    MN_ID (dlyFb, "dly_fb")        MN_ID (dlyType, "dly_type")    MN_ID (dlyCut, "dly_cut")      MN_ID (dlyReso, "dly_reso")   MN_ID (dlySpread, "dly_spread")
    MN_ID (dlyMix, "dly_mix")
    MN_ID (choOn, "cho_on")        MN_ID (choOffset, "cho_offset") MN_ID (choMode, "cho_mode")   MN_ID (choHp, "cho_hp")       MN_ID (choDepth, "cho_depth")
    MN_ID (choRate, "cho_rate")    MN_ID (choSpatial, "cho_spatial") MN_ID (choMix, "cho_mix")
    MN_ID (limOn, "lim_on")        MN_ID (limThr, "lim_thr")      MN_ID (limRatio, "lim_ratio")  MN_ID (limAtt, "lim_att")     MN_ID (limRel, "lim_rel")
    MN_ID (limKnee, "lim_knee")    MN_ID (limGain, "lim_gain")    MN_ID (limClip, "lim_clip")
    // master / play
    MN_ID (master, "master")       MN_ID (mode, "mode")           MN_ID (run, "run")             MN_ID (tempo, "tempo")
    MN_ID (transpose, "transpose") MN_ID (arpLatch, "arp_latch")  MN_ID (trig, "trig")           MN_ID (pattern, "pattern")
    // ---- added in v3 (version hint 2). Every v2 id above keeps its range, so old projects and automation still fit.
    MN_ID (extTune, "ext_tune")    MN_ID (transSt, "trans_st")    MN_ID (fine, "fine")
    MN_ID (distSeries, "dist_series")
    MN_ID (revESize, "rev_esize")  MN_ID (revEBright, "rev_ebright") MN_ID (revEDiff, "rev_ediff")
    MN_ID (eqW1, "eq_w1")          MN_ID (eqW2, "eq_w2")          MN_ID (eqW3, "eq_w3")          MN_ID (eqW4, "eq_w4")         MN_ID (eqShelf, "eq_shelf")
    MN_ID (dlyFrac, "dly_frac")    MN_ID (dlyLN, "dly_ln")        MN_ID (dlyLD, "dly_ld")        MN_ID (dlyLM, "dly_lm")
    MN_ID (dlyRN, "dly_rn")        MN_ID (dlyRD, "dly_rd")        MN_ID (dlyRM, "dly_rm")
    MN_ID (choVol, "cho_vol")      MN_ID (arpOver, "arp_over")
#undef MN_ID
}

namespace mk
{
    // v3 widened four kinds of range to the ones in the reference manual (EQ bands 20 Hz..16 kHz / +-24 dB, limiter
    // threshold to -48 dB, delay filter from 10 Hz, volume -inf..+12 dB with 0 dB in the middle). `wide` is a property
    // of the instance, not a parameter: a project saved by v2 opens with wide = false and keeps its old ranges, so its
    // automation lanes mean what they meant.
    struct Ranges { std::atomic<bool> wide { true }; };

    // ---- voice
    inline float cutoffHz (float v)    { return 110.f * std::exp2 (v * 5.6f); }                 // resonant frequency, 110 Hz .. 5.3 kHz
    inline float resK (float v)        { return 16.45f * (1.35f * v - 0.35f * v * v); }          // ladder feedback, self-oscillation would be 17
    inline float envOct (float v)      { return v * 5.f; }
    inline float decayTau (float v)    { return 0.07f * std::pow (14.3f, v); }                  // 70 ms .. 1 s time constant
    inline float accDecayTau (float v) { return 0.05f * std::pow (12.f, v); }
    inline float slideTau (float v)    { return 0.004f * std::pow (75.f, v); }                  // RC on the pitch CV
    inline float attackS (float v)     { return 0.0003f * std::pow (266.f, v); }
    inline float vibHz (float v)       { return 2.f + v * 12.f; }
    inline float vibSemis (float v)    { return v; }
    // ---- trims
    inline float trimOct (float v)     { return (v - 0.5f) * 2.f; }
    inline float bassHz (float v)      { return 8.f * std::pow (20.f, v); }                     // VCO coupling high-pass 8 .. 160 Hz
    inline float trimGain (float v)    { return v * 2.f; }
    inline float c13Scale (float v)    { return 0.25f * std::pow (16.f, v); }
    inline float octScale (float v)    { return 0.94f + v * 0.12f; }
    inline float pwShift (float v)     { return (v - 0.5f) * 0.4f; }
    // ---- distortion / effects
    inline float preMs (float v)       { return v * v * 200.f; }
    inline float rt60 (float v)        { return 0.25f * std::pow (80.f, v); }                   // 0.25 .. 20 s
    inline float brightHz (float v)    { return 900.f * std::pow (20.f, v); }
    inline float eqHz (int band, float v, bool wide)
    {
        if (wide) return 20.f * std::pow (800.f, v);                                            // 20 Hz .. 16 kHz, every band
        static const float lo[] { 30.f, 150.f, 600.f, 2000.f }, ratio[] { 13.3f, 13.3f, 13.3f, 8.f };
        return lo[band] * std::pow (ratio[band], v);
    }
    inline float eqDb (float v, bool wide) { return (v - 0.5f) * (wide ? 48.f : 36.f); }
    inline float eqOct (float v)       { return 0.5f * std::pow (8.f, v); }                     // 0.5 .. 4 octaves
    inline float eqQ (float v)         { const float p2 = std::exp2 (eqOct (v)); return std::sqrt (p2) / (p2 - 1.f); }
    inline constexpr float eqWidthV2 = 0.537922f;                                               // = the fixed Q 0.9 of v2
    inline float dlyFreeS (float v)    { return 0.01f * std::pow (100.f, v); }                  // 10 ms .. 1 s
    inline float dlyCutHz (float v, bool wide) { return wide ? 10.f * std::pow (1600.f, v) : 60.f * std::pow (233.f, v); }
    inline float choOffMs (float v)    { return 1.f + v * 29.f; }
    inline float choHpHz (float v)     { return 20.f * std::pow (50.f, v); }
    inline float choHz (float v)       { return 0.05f * std::pow (160.f, v); }
    inline float limThrDb (float v, bool wide) { return -v * (wide ? 48.f : 36.f); }
    inline float choVolGain (float v)  { return v <= 0.001f ? 0.f : juce::Decibels::decibelsToGain ((v - 0.5f) * 36.f); }
    inline float masterGain (float v, bool wide)
    {
        if (! wide) return v * v / 0.5625f;
        return v <= 0.5f ? 4.f * v * v : juce::Decibels::decibelsToGain ((v - 0.5f) * 24.f);    // -inf .. 0 dB .. +12 dB
    }

    // the knob position in one range that gives the same sound in the other
    inline float convertRange (const juce::String& id, float v, bool toWide)
    {
        auto lim = [] (float x) { return juce::jlimit (0.f, 1.f, x); };
        const char* f[] { "eq_f1", "eq_f2", "eq_f3", "eq_f4" }; const char* g[] { "eq_g1", "eq_g2", "eq_g3", "eq_g4" };
        static const float lo[] { 30.f, 150.f, 600.f, 2000.f }, ratio[] { 13.3f, 13.3f, 13.3f, 8.f };
        for (int b = 0; b < 4; ++b)
        {
            if (id == f[b]) return toWide ? lim (std::log (eqHz (b, v, false) / 20.f) / std::log (800.f))
                                          : lim (std::log (eqHz (b, v, true) / lo[b]) / std::log (ratio[b]));
            if (id == g[b]) return lim (0.5f + (v - 0.5f) * (toWide ? 0.75f : 4.f / 3.f));
        }
        if (id == "lim_thr") return lim (v * (toWide ? 0.75f : 4.f / 3.f));
        if (id == "dly_cut") return toWide ? lim (std::log (dlyCutHz (v, false) / 10.f) / std::log (1600.f))
                                           : lim (std::log (dlyCutHz (v, true) / 60.f) / std::log (233.f));
        if (id == "master")
        {
            const float gain = masterGain (v, ! toWide);
            if (! toWide) return lim (std::sqrt (gain * 0.5625f));
            return gain <= 1.f ? lim (std::sqrt (gain) * 0.5f) : lim (0.5f + juce::Decibels::gainToDecibels (gain) / 24.f);
        }
        return v;
    }
    inline float limRatio (float v)    { return std::pow (40.f, v); }
    inline float limAttMs (float v)    { return 0.1f * std::pow (1000.f, v); }
    inline float limRelMs (float v)    { return 25.f * std::pow (20.f, v); }
    inline float limGainDb (float v)   { return v * 24.f; }

    inline const juce::StringArray& waveNames()  { static juce::StringArray a { "Saw", "Square" }; return a; }
    inline const juce::StringArray& modeNames()  { static juce::StringArray a { "External", "Sequencer", "Arpeggiator" }; return a; }
    inline const juce::StringArray& trigNames()  { static juce::StringArray a { "Live", "Host Note" }; return a; }
    inline const juce::StringArray& filtNames()  { static juce::StringArray a { "Off", "LP", "BP", "HP" }; return a; }
    inline const juce::StringArray& divNames()   { static juce::StringArray a { "1/32", "1/16T", "1/16", "1/8T", "1/16D", "1/8", "1/4T", "1/8D", "1/4", "1/4D", "1/2" }; return a; }
    inline double divBeats (int i)
    {
        static const double b[] { 0.125, 1.0 / 6.0, 0.25, 1.0 / 3.0, 0.375, 0.5, 2.0 / 3.0, 0.75, 1.0, 1.5, 2.0 };
        return b[juce::jlimit (0, 10, i)];
    }
    // ---- delay time as a fraction of a bar: num / den, full / dotted / triplet ("3/16 Full")
    inline const juce::StringArray& denNames()   { static juce::StringArray a { "1", "2", "4", "8", "16", "32", "64" }; return a; }
    inline const juce::StringArray& modNames()   { static juce::StringArray a { "Full", "Dot", "Triplet" }; return a; }
    inline double modFactor (int m)              { return m == 1 ? 1.5 : (m == 2 ? 2.0 / 3.0 : 1.0); }
    inline double fracBeats (int num, int den, int mod) { return 4.0 * num / (double) (1 << juce::jlimit (0, 6, den)) * modFactor (mod); }
    struct Frac { int num, den, mod; };
    inline Frac divToFrac (int i)                // the eleven fixed divisions of v2, exactly
    {
        static const Frac f[] { { 1, 5, 0 }, { 1, 4, 2 }, { 1, 4, 0 }, { 1, 3, 2 }, { 1, 4, 1 }, { 1, 3, 0 }, { 1, 2, 2 }, { 1, 3, 1 }, { 1, 2, 0 }, { 1, 2, 1 }, { 1, 1, 0 } };
        return f[juce::jlimit (0, 10, i)];
    }
    inline constexpr double maxDelaySeconds = 16.0;

    inline const juce::StringArray& seriesNames() { static juce::StringArray a { "Pedals", "Acid Drive" }; return a; }
    inline const juce::StringArray& acidNames()   // second series: one diode, one overdrive and one hard clipper, voiced the way 303 players filter them
    {
        static juce::StringArray a { "Diode Pure", "Diode + Bias", "Diode + Low Boost", "Diode + Low Cut I", "Diode + Low Cut II", "Diode + Mid Punch",
                                     "Diode + Tilt", "Diode Whistle", "Fuzzy Drive", "Drive Clean", "Drive + Bias", "Drive + Low Cut I", "Drive + Low Cut II",
                                     "Drive + Tilt I", "Drive + Tilt II", "Drive Coloured", "Drive Dirty", "Rodent Clean", "Rodent + Low Cut" };
        return a;
    }
    inline const juce::StringArray& distNames()
    {
        static juce::StringArray a { "Diode Clean", "Diode Crunch", "Green Drive", "Orange Dist", "Rodent", "Muff Wall", "Fuzz Germanium",
                                     "Fuzz Silicon", "Octave Fuzz", "Metal Scoop", "Tube Warm", "Tube Hot", "Tape Sat", "Transistor Bite",
                                     "Wavefolder", "Tri Folder", "Rectifier", "Bit Crush", "Blown Speaker" };
        return a;
    }
    // insert effects: index = effect id
    enum Fx { Reverb = 0, Eq, Delay, Chorus, Limiter, numFx };
    inline const juce::StringArray& fxNames()    { static juce::StringArray a { "Reverb", "EQ", "Delay", "Chorus", "Limiter" }; return a; }

    // permutation index <-> order of the 5 insert effects (Lehmer code); 0 = Reverb EQ Delay Chorus Limiter
    inline std::array<int, 5> decodeOrder (int index)
    {
        std::array<int, 5> out {}; int pool[5] { 0, 1, 2, 3, 4 }; int n = 5;
        const int fact[5] { 24, 6, 2, 1, 1 };
        index = juce::jlimit (0, 119, index);
        for (int i = 0; i < 5; ++i)
        {
            const int d = index / fact[i]; index %= fact[i];
            out[(size_t) i] = pool[d];
            for (int j = d; j < n - 1; ++j) pool[j] = pool[j + 1];
            --n;
        }
        return out;
    }
    inline int encodeOrder (const std::array<int, 5>& order)
    {
        int pool[5] { 0, 1, 2, 3, 4 }; int n = 5, idx = 0; const int fact[5] { 24, 6, 2, 1, 1 };
        for (int i = 0; i < 5; ++i)
        {
            int d = 0; while (d < n && pool[d] != order[(size_t) i]) ++d;
            idx += d * fact[i];
            for (int j = d; j < n - 1; ++j) pool[j] = pool[j + 1];
            --n;
        }
        return idx;
    }
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout (std::shared_ptr<mk::Ranges> rg)
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    using Fn = std::function<String (float)>;
    auto str = [] (Fn f) { return AudioParameterFloatAttributes().withStringFromValueFunction ([f] (float v, int) { return f (v); }); };
    auto pct = str ([] (float v) { return String (roundToInt (v * 100.f)) + "%"; });
    auto hz = [] (float h) { return h >= 1000.f ? String (h / 1000.f, 2) + " kHz" : String (roundToInt (h)) + " Hz"; };
    auto ms = [] (float s) { return s >= 1.f ? String (s, 2) + " s" : String (s * 1000.f, s < 0.01f ? 1 : 0) + " ms"; };
    auto db = [] (float d) { return (d > 0.05f ? "+" : "") + String (d, 1) + " dB"; };
    auto add = [&] (const char* id, const char* name, float def, AudioParameterFloatAttributes a)
    { l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (0.f, 1.f), def, a)); };
    auto addB = [&] (const char* id, const char* name, bool def) { l.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def)); };
    auto addC = [&] (const char* id, const char* name, const StringArray& c, int def) { l.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, c, def)); };
    auto addI = [&] (const char* id, const char* name, int lo, int hi, int def) { l.add (std::make_unique<AudioParameterInt> (ParameterID { id, 1 }, name, lo, hi, def)); };

    // ---- voice
    addC (P::wave, "Waveform", mk::waveNames(), 0);
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { P::tune, 1 }, "Tuning", NormalisableRange<float> (-12.f, 12.f), 0.f,
           AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return (v > 0 ? "+" : "") + String (v, 2) + " st"; })));
    add (P::cutoff, "Cut Off Freq", 0.38f, str ([hz] (float v) { return hz (mk::cutoffHz (v)); }));
    add (P::res, "Resonance", 0.7f, pct);
    add (P::envMod, "Env Mod", 0.5f, pct);
    add (P::decay, "Decay", 0.35f, str ([ms] (float v) { return ms (mk::decayTau (v) * 3.f); }));
    add (P::accent, "Accent", 0.6f, pct);
    add (P::slide, "Slide Time", 0.395f, str ([ms] (float v) { return ms (mk::slideTau (v) * 3.f); }));
    add (P::sweep, "Sweep Amt", 0.5f, pct);
    add (P::attack, "Env Attack", 0.41f, str ([ms] (float v) { return ms (mk::attackS (v)); }));
    add (P::accDecay, "Acc Decay", 0.14f, str ([ms] (float v) { return ms (mk::accDecayTau (v) * 3.f); }));
    add (P::accVol, "Acc Vol", 0.6f, pct);
    add (P::vibSpeed, "Vib Speed", 0.35f, str ([] (float v) { return String (mk::vibHz (v), 1) + " Hz"; }));
    add (P::vibDepth, "Vib Depth", 0.35f, str ([] (float v) { return String (roundToInt (mk::vibSemis (v) * 100.f)) + " ct"; }));
    addB (P::coupleSweep, "Resonance/Sweep Couple", true);
    addB (P::coupleAcc, "Accent/AccVol Couple", true);

    // ---- trims
    add (P::tCut, "Trim Cutoff", 0.5f, str ([] (float v) { return String (mk::trimOct (v), 2) + " oct"; }));
    add (P::tBass, "Trim Bass HP", 0.55f, str ([hz] (float v) { return hz (mk::bassHz (v)); }));
    add (P::tAccEnv, "Trim Acc Env", 0.5f, pct);
    add (P::tAccAmp, "Trim Acc Amp", 0.5f, pct);
    add (P::tC13, "Trim Sweep Time", 0.5f, str ([] (float v) { return String (mk::c13Scale (v), 2) + "x"; }));
    add (P::tScale, "Trim Oct Scale", 0.5f, str ([] (float v) { return String (mk::octScale (v), 3) + " V/oct"; }));
    add (P::tPw, "Trim Square PW", 0.5f, str ([] (float v) { return String (roundToInt (mk::pwShift (v) * 100.f)) + "%"; }));
    addB (P::tClick, "VCA Clicks", true);
    add (P::tNoise, "VCA Noise", 0.12f, pct);
    add (P::tDrift, "Drift", 0.2f, pct);

    // ---- distortion
    addB (P::distOn, "Distortion On", true);
    addC (P::distModel, "Distortion Model", mk::distNames(), 0);
    add (P::dyn, "Dynamics", 0.15f, pct);
    addB (P::dynPost, "Dynamics Post", false);
    add (P::drive, "Drive", 0.25f, pct);
    add (P::color, "Color", 0.5f, str ([] (float v) { const int c = roundToInt ((v - 0.5f) * 200.f); return c == 0 ? String ("neutral") : (c > 0 ? "+" : "") + String (c); }));
    add (P::distMix, "Dist Mix", 1.f, pct);

    // ---- insert effects
    addI (P::fxOrder, "FX Order", 0, 119, 0);
    addB (P::fxBypass, "Bypass FX", false);

    addB (P::revOn, "Reverb On", false);
    add (P::revPre, "Reverb Predelay", 0.25f, str ([ms] (float v) { return ms (mk::preMs (v) * 0.001f); }));
    add (P::revSize, "Reverb Size", 0.55f, pct);
    add (P::revDecay, "Reverb Decay", 0.45f, str ([ms] (float v) { return ms (mk::rt60 (v)); }));
    add (P::revBright, "Reverb Brightness", 0.55f, str ([hz] (float v) { return hz (mk::brightHz (v)); }));
    add (P::revDiff, "Reverb Diffusion", 0.7f, pct);
    add (P::revMod, "Reverb Modulation", 0.3f, pct);
    add (P::revEl, "Reverb Early/Late", 0.65f, pct);
    add (P::revMix, "Reverb FX", 0.2f, pct);

    addB (P::eqOn, "EQ On", false);
    const float eqDef[] { 0.2116f, 0.4485f, 0.6869f, 0.8974f };
    const char* eqF[] { P::eqF1, P::eqF2, P::eqF3, P::eqF4 }; const char* eqG[] { P::eqG1, P::eqG2, P::eqG3, P::eqG4 };
    for (int b = 0; b < 4; ++b)
    {
        add (eqF[b], ("EQ Freq " + String (b + 1)).toRawUTF8(), eqDef[b], str ([hz, b, rg] (float v) { return hz (mk::eqHz (b, v, rg->wide)); }));
        add (eqG[b], ("EQ Gain " + String (b + 1)).toRawUTF8(), 0.5f, str ([db, rg] (float v) { return db (mk::eqDb (v, rg->wide)); }));
    }

    addB (P::dlyOn, "Delay On", false);
    addB (P::dlySync, "Delay Sync", true);
    addC (P::dlyL, "Delay Left", mk::divNames(), 7);
    addC (P::dlyR, "Delay Right", mk::divNames(), 7);
    add (P::dlyTime, "Delay Time", 0.6f, str ([ms] (float v) { return ms (mk::dlyFreeS (v)); }));
    add (P::dlyFb, "Delay Feedback", 0.4f, pct);
    addC (P::dlyType, "Delay Filter", mk::filtNames(), 1);
    add (P::dlyCut, "Delay Cutoff", 0.775f, str ([hz, rg] (float v) { return hz (mk::dlyCutHz (v, rg->wide)); }));
    add (P::dlyReso, "Delay Reso", 0.1f, pct);
    add (P::dlySpread, "Delay Spread", 0.7f, pct);
    add (P::dlyMix, "Delay FX", 0.22f, pct);

    addB (P::choOn, "Chorus On", false);
    add (P::choOffset, "Chorus Offset", 0.25f, str ([] (float v) { return String (mk::choOffMs (v), 1) + " ms"; }));
    add (P::choMode, "Chorus Mode", 0.7f, pct);
    add (P::choHp, "Chorus Hi Pass", 0.3f, str ([hz] (float v) { return hz (mk::choHpHz (v)); }));
    add (P::choDepth, "Chorus Depth", 0.4f, pct);
    add (P::choRate, "Chorus Rate", 0.45f, str ([] (float v) { return String (mk::choHz (v), 2) + " Hz"; }));
    add (P::choSpatial, "Chorus Spatial", 0.8f, pct);
    add (P::choMix, "Chorus FX", 0.4f, pct);

    addB (P::limOn, "Limiter On", true);
    add (P::limThr, "Limiter Threshold", 0.1275f, str ([db, rg] (float v) { return db (mk::limThrDb (v, rg->wide)); }));
    add (P::limRatio, "Limiter Ratio", 0.8f, str ([] (float v) { return "1:" + String (mk::limRatio (v), 1); }));
    add (P::limAtt, "Limiter Attack", 0.3f, str ([] (float v) { return String (mk::limAttMs (v), 1) + " ms"; }));
    add (P::limRel, "Limiter Release", 0.45f, str ([] (float v) { return String (roundToInt (mk::limRelMs (v))) + " ms"; }));
    add (P::limKnee, "Limiter Knee", 0.4f, pct);
    add (P::limGain, "Limiter Gain", 0.12f, str ([db] (float v) { return db (mk::limGainDb (v)); }));
    addB (P::limClip, "Soft Clip", true);

    // ---- master / play
    add (P::master, "Volume", 0.5f, str ([rg] (float v) { const float g = mk::masterGain (v, rg->wide); return g < 1.0e-4f ? String ("-inf") : (g > 1.006f ? "+" : "") + String (Decibels::gainToDecibels (g), 1) + " dB"; }));
    addC (P::mode, "Play Mode", mk::modeNames(), 1);
    addB (P::run, "Start/Stop", false);
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { P::tempo, 1 }, "Tempo", NormalisableRange<float> (50.f, 220.f, 0.5f), 132.f,
           AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " BPM"; })));
    addI (P::transpose, "Transpose", -12, 12, 0);
    addB (P::arpLatch, "Arp Latch", false);
    addC (P::trig, "Pattern Trigger", mk::trigNames(), 0);
    addI (P::pattern, "Pattern", 0, 47, 0);

    // ---- v3
    auto add2 = [&] (const char* id, const char* name, float def, AudioParameterFloatAttributes a)
    { l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 2 }, name, NormalisableRange<float> (0.f, 1.f), def, a)); };
    auto addB2 = [&] (const char* id, const char* name, bool def) { l.add (std::make_unique<AudioParameterBool> (ParameterID { id, 2 }, name, def)); };
    auto addC2 = [&] (const char* id, const char* name, const StringArray& c, int def) { l.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 2 }, name, c, def)); };
    auto addI2 = [&] (const char* id, const char* name, int lo, int hi, int def) { l.add (std::make_unique<AudioParameterInt> (ParameterID { id, 2 }, name, lo, hi, def)); };
    addB2 (P::extTune, "Ext. Tuning Mode", false);
    addI2 (P::transSt, "Transposition", -12, 12, 0);
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { P::fine, 2 }, "Fine Tune", NormalisableRange<float> (-100.f, 100.f), 0.f,
           AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return (v > 0 ? "+" : "") + String (v, 1) + " ct"; })));
    addC2 (P::distSeries, "Distortion Series", mk::seriesNames(), 0);
    add2 (P::revESize, "Reverb Early Size", 0.55f, pct);
    add2 (P::revEBright, "Reverb Early Brightness", 1.f, pct);
    add2 (P::revEDiff, "Reverb Early Diffusion", 0.f, pct);
    const char* eqW[] { P::eqW1, P::eqW2, P::eqW3, P::eqW4 };
    for (int b = 0; b < 4; ++b)
        add2 (eqW[b], ("EQ Width " + String (b + 1)).toRawUTF8(), mk::eqWidthV2, str ([] (float v) { return String (mk::eqOct (v), 2) + " oct"; }));
    addB2 (P::eqShelf, "EQ Outer Shelves", false);
    addB2 (P::dlyFrac, "Delay Fractions", true);
    addI2 (P::dlyLN, "Delay Left Num", 1, 32, 3);   addC2 (P::dlyLD, "Delay Left Den", mk::denNames(), 4);   addC2 (P::dlyLM, "Delay Left Mod", mk::modNames(), 0);
    addI2 (P::dlyRN, "Delay Right Num", 1, 32, 3);  addC2 (P::dlyRD, "Delay Right Den", mk::denNames(), 4);  addC2 (P::dlyRM, "Delay Right Mod", mk::modNames(), 0);
    add2 (P::choVol, "Chorus Volume", 0.5f, str ([db] (float v) { return v <= 0.001f ? String ("-inf") : db ((v - 0.5f) * 36.f); }));
    addC2 (P::arpOver, "Arp Missing Index", StringArray { "Plays note 1", "Next octave" }, 0);
    return l;
}
