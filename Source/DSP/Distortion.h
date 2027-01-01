#pragma once
#include <JuceHeader.h>
#include "Params.h"

namespace mn
{
// Transposed direct form II biquad with RBJ designs.
struct Biquad
{
    float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f, z1 = 0.f, z2 = 0.f;
    void reset() { z1 = z2 = 0.f; }
    inline float process (float x) { const float y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return y; }
    void set (double B0, double B1, double B2, double A0, double A1, double A2)
    { b0 = (float) (B0 / A0); b1 = (float) (B1 / A0); b2 = (float) (B2 / A0); a1 = (float) (A1 / A0); a2 = (float) (A2 / A0); }
    void bypass() { b0 = 1.f; b1 = b2 = a1 = a2 = 0.f; }
    void peak (double fs, double f, double q, double dB)
    {
        if (std::abs (dB) < 0.01) { bypass(); return; }
        const double A = std::pow (10.0, dB / 40.0), w = juce::MathConstants<double>::twoPi * juce::jlimit (10.0, fs * 0.45, f) / fs, al = std::sin (w) / (2.0 * q), c = std::cos (w);
        set (1.0 + al * A, -2.0 * c, 1.0 - al * A, 1.0 + al / A, -2.0 * c, 1.0 - al / A);
    }
    void lowShelf (double fs, double f, double dB, double steep = 1.0)
    {
        if (std::abs (dB) < 0.01) { bypass(); return; }
        const double A = std::pow (10.0, dB / 40.0), w = juce::MathConstants<double>::twoPi * juce::jlimit (10.0, fs * 0.45, f) / fs, c = std::cos (w), al = std::sin (w) / 2.0 * std::sqrt (2.0) / steep, sq = 2.0 * std::sqrt (A) * al;
        set (A * ((A + 1) - (A - 1) * c + sq), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sq), (A + 1) + (A - 1) * c + sq, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sq);
    }
    void highShelf (double fs, double f, double dB, double steep = 1.0)
    {
        if (std::abs (dB) < 0.01) { bypass(); return; }
        const double A = std::pow (10.0, dB / 40.0), w = juce::MathConstants<double>::twoPi * juce::jlimit (10.0, fs * 0.45, f) / fs, c = std::cos (w), al = std::sin (w) / 2.0 * std::sqrt (2.0) / steep, sq = 2.0 * std::sqrt (A) * al;
        set (A * ((A + 1) + (A - 1) * c + sq), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sq), (A + 1) - (A - 1) * c + sq, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sq);
    }
    void lowPass (double fs, double f, double q = 0.7071)
    {
        const double w = juce::MathConstants<double>::twoPi * juce::jlimit (10.0, fs * 0.45, f) / fs, al = std::sin (w) / (2.0 * q), c = std::cos (w);
        set ((1 - c) * 0.5, 1 - c, (1 - c) * 0.5, 1 + al, -2 * c, 1 - al);
    }
    void highPass (double fs, double f, double q = 0.7071)
    {
        const double w = juce::MathConstants<double>::twoPi * juce::jlimit (10.0, fs * 0.45, f) / fs, al = std::sin (w) / (2.0 * q), c = std::cos (w);
        set ((1 + c) * 0.5, -(1 + c), (1 + c) * 0.5, 1 + al, -2 * c, 1 - al);
    }
};

// ---------------------------------------------------------------------------------------------
// Two series of 19 distortion models. Each one is a small pedal-like chain, oversampled 4x at normal quality:
//   high-pass -> pre-emphasis bell -> gain -> shaper (-> low-pass -> second shaper) -> low-pass -> voicing bell
// plus an optional clean low band that bypasses the clipping (keeps the sub under an overdrive).
enum Shaper { ShSoft, ShDiode, ShHard, ShAsym, ShFuzz, ShOctave, ShTube, ShTape, ShCubic, ShFold, ShTri, ShRect, ShCrush, ShSpeaker };

struct DistModel
{
    float preHp, bellF, bellDb, bellQ;
    Shaper shaper; float gain, bias; int stages; float interLp;
    float cleanLow;                 // Hz, 0 = off
    float postLp, voiceF, voiceDb, voiceQ, trimDb;
};

inline const DistModel& distModel (int i)
{
    static const DistModel m[] {
        //  preHp bellF bellDb Q   shaper     gain bias st interLp clean postLp voiceF voiceDb Q   trim
        {  25.f,  800.f,  0.f, 0.7f, ShSoft,    1.0f, 0.00f, 1, 0.f,    0.f, 11000.f,  900.f,  0.f, 0.7f,  0.f },   // Diode Clean
        {  60.f, 1000.f,  6.f, 0.7f, ShDiode,   1.6f, 0.00f, 1, 0.f,    0.f,  7500.f, 1500.f,  2.f, 0.8f, -1.f },   // Diode Crunch
        { 180.f,  720.f,  5.f, 0.6f, ShAsym,    1.4f, 0.08f, 1, 0.f,  170.f,  4800.f,  750.f,  3.f, 0.7f, -1.f },   // Green Drive
        {  80.f, 1200.f,  4.f, 0.7f, ShHard,    2.2f, 0.00f, 1, 0.f,    0.f,  8500.f,  500.f, -6.f, 0.9f, -3.f },   // Orange Dist
        {  60.f, 1500.f,  3.f, 0.7f, ShHard,    3.0f, 0.03f, 1, 0.f,    0.f,  3800.f, 2200.f,  3.f, 1.0f, -4.f },   // Rodent
        { 100.f,  600.f,  3.f, 0.7f, ShSoft,    2.4f, 0.00f, 2, 2200.f, 0.f,  6000.f, 1000.f, -9.f, 0.8f, -2.f },   // Muff Wall
        {  20.f,  400.f,  2.f, 0.7f, ShFuzz,    2.0f, 0.55f, 1, 0.f,    0.f,  5200.f,  300.f,  2.f, 0.7f, -2.f },   // Fuzz Germanium
        {  40.f, 2500.f,  4.f, 0.8f, ShFuzz,    3.2f, 0.25f, 1, 0.f,    0.f,  8500.f, 2500.f,  3.f, 1.0f, -4.f },   // Fuzz Silicon
        { 150.f, 1800.f,  5.f, 0.8f, ShOctave,  2.2f, 0.00f, 1, 0.f,    0.f,  7000.f, 1800.f,  4.f, 1.0f, -3.f },   // Octave Fuzz
        { 120.f,  900.f, 10.f, 0.8f, ShHard,    2.6f, 0.00f, 2, 5000.f, 0.f,  9000.f,  700.f,-12.f, 1.0f, -3.f },   // Metal Scoop
        {  20.f,  200.f,  2.f, 0.6f, ShTube,    1.0f, 0.10f, 1, 0.f,    0.f, 10000.f, 3000.f, -1.f, 0.6f,  0.f },   // Tube Warm
        {  35.f,  700.f,  4.f, 0.7f, ShTube,    1.8f, 0.22f, 2, 6500.f, 0.f,  6500.f, 1200.f,  2.f, 0.7f, -2.f },   // Tube Hot
        {  20.f, 6000.f,  6.f, 0.5f, ShTape,    1.0f, 0.00f, 1, 0.f,    0.f, 12000.f, 6000.f, -5.f, 0.5f,  1.f },   // Tape Sat
        {  50.f, 2000.f,  5.f, 0.9f, ShCubic,   1.6f, 0.05f, 1, 0.f,    0.f,  9000.f, 3200.f,  2.f, 1.0f, -1.f },   // Transistor Bite
        {  30.f,  500.f,  0.f, 0.7f, ShFold,    1.0f, 0.00f, 1, 0.f,    0.f, 10000.f, 1000.f,  0.f, 0.7f, -1.f },   // Wavefolder
        {  30.f,  500.f,  0.f, 0.7f, ShTri,     1.0f, 0.00f, 1, 0.f,    0.f,  8000.f, 1400.f,  2.f, 0.8f, -1.f },   // Tri Folder
        {  40.f,  900.f,  3.f, 0.7f, ShRect,    1.5f, 0.00f, 1, 0.f,    0.f,  8000.f,  900.f,  0.f, 0.7f, -1.f },   // Rectifier
        {  20.f,  800.f,  0.f, 0.7f, ShCrush,   1.0f, 0.00f, 1, 0.f,    0.f, 14000.f, 1000.f,  0.f, 0.7f, -1.f },   // Bit Crush
        { 120.f, 1200.f,  6.f, 0.9f, ShSpeaker, 2.4f, 0.12f, 1, 0.f,    0.f,  3200.f, 1300.f,  5.f, 1.2f, -3.f } }; // Blown Speaker
    return m[juce::jlimit (0, 18, i)];
}

// Second series: three circuits (diode pair, op-amp overdrive, hard clipper with a slow op-amp) that differ in what is
// filtered before and after the clipping - bias, low cut, low boost, mid punch, tilt, a whistling resonance. Filtering
// before the clipper decides which part of the 303 breaks up; filtering after it decides what you hear of it.
inline const DistModel& acidModel (int i)
{
    static const DistModel m[] {
        //  preHp bellF bellDb Q   shaper     gain bias st interLp clean postLp voiceF voiceDb Q   trim
        {  18.f,  800.f,  0.f, 0.7f, ShDiode,   1.0f, 0.00f, 1, 0.f,    0.f, 12000.f,  900.f,  0.f, 0.7f,  0.f },   // Diode Pure
        {  18.f,  800.f,  0.f, 0.7f, ShDiode,   1.3f, 0.45f, 1, 0.f,    0.f, 11000.f,  900.f,  0.f, 0.7f,  0.f },   // Diode + Bias
        {  18.f,   90.f,  9.f, 0.5f, ShDiode,   1.0f, 0.00f, 1, 0.f,    0.f,  9000.f,  110.f,  4.f, 0.6f, -1.5f },  // Diode + Low Boost
        { 260.f,  800.f,  2.f, 0.6f, ShDiode,   1.5f, 0.00f, 1, 0.f,    0.f, 11000.f, 1500.f,  1.f, 0.7f,  1.f },   // Diode + Low Cut I
        { 900.f, 1600.f,  4.f, 0.6f, ShDiode,   2.6f, 0.00f, 1, 0.f,    0.f, 12000.f, 2200.f,  2.f, 0.7f,  2.f },   // Diode + Low Cut II
        {  60.f,  650.f, 11.f, 1.1f, ShDiode,   1.1f, 0.00f, 1, 0.f,    0.f,  8000.f,  700.f,  5.f, 1.0f, -3.f },   // Diode + Mid Punch
        {  40.f, 3800.f, 10.f, 0.4f, ShDiode,   1.2f, 0.00f, 1, 0.f,    0.f, 10000.f,  140.f,  3.f, 0.5f, -1.f },   // Diode + Tilt
        {  90.f, 2400.f, 15.f, 4.5f, ShDiode,   1.3f, 0.00f, 1, 0.f,    0.f, 11000.f, 2400.f,  9.f, 5.0f, -2.f },   // Diode Whistle
        {  40.f,  500.f,  4.f, 0.7f, ShFuzz,    1.1f, 0.18f, 2, 3000.f, 0.f,  6000.f, 1100.f,  3.f, 0.8f, -4.f },   // Fuzzy Drive
        {  70.f,  700.f,  3.f, 0.5f, ShAsym,    1.0f, 0.00f, 1, 0.f,  110.f, 10000.f,  800.f,  0.f, 0.7f, -1.f },   // Drive Clean
        {  70.f,  700.f,  3.f, 0.5f, ShAsym,    1.4f, 0.50f, 1, 0.f,  110.f,  9000.f,  800.f,  0.f, 0.7f, -1.f },   // Drive + Bias
        { 320.f,  900.f,  4.f, 0.6f, ShAsym,    1.8f, 0.05f, 1, 0.f,    0.f, 10000.f, 1400.f,  2.f, 0.7f,  0.f },   // Drive + Low Cut I
        {1100.f, 1900.f,  5.f, 0.6f, ShAsym,    3.2f, 0.05f, 1, 0.f,    0.f, 11000.f, 2600.f,  3.f, 0.8f,  1.f },   // Drive + Low Cut II
        {  60.f, 2600.f,  5.f, 0.4f, ShAsym,    1.2f, 0.00f, 1, 0.f,   90.f,  9500.f,  160.f,  2.f, 0.5f, -1.f },   // Drive + Tilt I
        {  90.f, 4600.f, 17.f, 0.4f, ShAsym,    1.3f, 0.00f, 1, 0.f,   90.f, 11000.f, 3500.f,  4.f, 0.5f, -3.f },   // Drive + Tilt II
        { 120.f, 1100.f,  8.f, 0.9f, ShAsym,    1.3f, 0.08f, 1, 0.f,  100.f,  6500.f, 1900.f,  6.f, 1.2f, -2.f },   // Drive Coloured
        {  80.f,  900.f,  5.f, 0.7f, ShAsym,    2.4f, 0.20f, 2, 5500.f, 0.f,  7500.f, 1300.f,  2.f, 0.8f, -3.f },   // Drive Dirty
        {  40.f, 1300.f,  2.f, 0.6f, ShHard,    2.0f, 0.00f, 1, 0.f,    0.f,  6500.f, 1000.f,  0.f, 0.7f, -3.f },   // Rodent Clean
        { 420.f, 1500.f,  5.f, 0.7f, ShHard,    3.2f, 0.00f, 1, 0.f,    0.f,  6000.f, 1800.f,  2.f, 0.8f, -2.f } }; // Rodent + Low Cut
    return m[juce::jlimit (0, 18, i)];
}

inline float shape (Shaper sh, float x, float drive01)
{
    using std::tanh; using std::abs;
    switch (sh)
    {
        case ShSoft:    return tanh (x);
        case ShDiode:   { const float a = abs (x); return x / std::pow (1.f + a * a * std::sqrt (a), 0.4f); }
        case ShHard:    return juce::jlimit (-1.f, 1.f, x * 1.0f) * 0.92f + 0.08f * tanh (x);
        case ShAsym:    return x >= 0.f ? tanh (x) : tanh (0.6f * x) * 1.25f;
        case ShFuzz:    { const float y = tanh (3.f * x); return y > 0.f ? y : y * 0.72f; }
        case ShOctave:  return tanh (abs (x) * 2.2f - 0.55f) + 0.25f * tanh (x);
        case ShTube:    return x >= 0.f ? x / (1.f + x) * 1.6f : tanh (x * 0.8f) * 1.1f;
        case ShTape:    return std::atan (x * 1.3f) * 0.72f;
        case ShCubic:   { const float y = juce::jlimit (-1.5f, 1.5f, x); return (y - 4.f * y * y * y / 27.f) + 0.12f * std::sin (6.f * y) * (1.f - abs (y) / 1.5f); }
        case ShFold:    return std::sin (x * 1.2f);
        case ShTri:     { float y = x * 0.5f + 0.25f; y -= std::floor (y); return tanh ((abs (y - 0.5f) * 4.f - 1.f) * 1.4f) * 0.9f; }
        case ShRect:    { const float t = tanh (x); return 0.35f * t + 0.85f * abs (t) - 0.3f; }
        case ShCrush:   { const float steps = 2.f + (1.f - drive01) * 30.f; return std::round (tanh (x) * steps) / steps; }
        case ShSpeaker: return x >= 0.f ? juce::jmin (1.f, x) : tanh (x * 1.5f) * 0.8f;
    }
    return x;
}

class Distortion
{
public:
    struct Params { bool on = true; int series = 0, model = 0; float drive = 0.25f, color = 0.5f, mix = 1.f; };

    // orders 1..4 = 2x, 4x, 8x, 16x oversampling
    void prepare (double sampleRate, int maxBlock, int order = 2)
    {
        sr = sampleRate;
        for (int o = 0; o < 4; ++o)
        {
            if (os[o] == nullptr) os[o] = std::make_unique<juce::dsp::Oversampling<float>> (1, (size_t) o + 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true);
            os[o]->initProcessing ((size_t) maxBlock);
        }
        dry.assign ((size_t) maxBlock, 0.f);
        setOrder (order);
    }
    void setOrder (int order)
    {
        ord = juce::jlimit (1, 4, order);
        osr = sr * (double) (1 << ord);
        os[ord - 1]->reset();
        lastModel = -1; lastColor = -1.f;
        preHp = cleanLp = interLp = dc1 = dc2 = tiltLp = 0.f; hold = 0.f; holdCount = 0;
        bell.reset(); post.reset(); voice.reset(); post2.reset();
    }

    void process (float* x, int n, const Params& p)
    {
        if (! p.on) return;
        const auto& m = p.series == 1 ? acidModel (p.model) : distModel (p.model);
        const int modelKey = p.series * 100 + p.model;
        if (modelKey != lastModel)
        {
            lastModel = modelKey;
            bell.peak (osr, m.bellF, m.bellQ, m.bellDb);
            post.lowPass (osr, m.postLp, 0.7071);
            post2.lowPass (osr, m.postLp * 1.15, 0.9);
            voice.peak (osr, m.voiceF, m.voiceQ, m.voiceDb);
            bell.reset(); post.reset(); post2.reset(); voice.reset();
            preHp = cleanLp = interLp = 0.f;
        }
        std::copy (x, x + n, dry.begin());
        const float pre = juce::Decibels::decibelsToGain (p.drive * 38.f) * m.gain;
        const float hpC = 1.f - std::exp (-juce::MathConstants<float>::twoPi * m.preHp / (float) osr);
        const float clC = m.cleanLow > 0.f ? 1.f - std::exp (-juce::MathConstants<float>::twoPi * m.cleanLow / (float) osr) : 0.f;
        const float ilC = m.interLp > 0.f ? 1.f - std::exp (-juce::MathConstants<float>::twoPi * m.interLp / (float) osr) : 1.f;
        const float bias0 = shape (m.shaper, m.bias, p.drive);
        const int crushHold = m.shaper == ShCrush ? juce::jmax (1, (1 + (int) (p.drive * 60.f)) * (1 << ord) / 4) : 0;

        float* chans[] { x };
        juce::dsp::AudioBlock<float> block (chans, 1, (size_t) n);
        auto up = os[ord - 1]->processSamplesUp (block);
        auto* u = up.getChannelPointer (0);
        for (size_t i = 0; i < up.getNumSamples(); ++i)
        {
            const float in = u[i];
            preHp += (in - preHp) * hpC;
            float s = in - preHp;
            cleanLp += (in - cleanLp) * clC;
            s = bell.process (s) * pre;
            if (crushHold > 0) { if (--holdCount <= 0) { holdCount = crushHold; hold = s; } s = hold; }
            s = shape (m.shaper, s + m.bias, p.drive) - bias0;
            if (m.stages > 1)
            {
                interLp += (s - interLp) * ilC;
                s = shape (m.shaper, interLp * 2.2f + m.bias, p.drive) - bias0;
            }
            s = voice.process (post2.process (post.process (s)));
            u[i] = s + cleanLp;
        }
        os[ord - 1]->processSamplesDown (block);

        // colour (tilt around 800 Hz), DC blocker, level compensation, mix
        const float c = (p.color - 0.5f) * 2.f;
        const float gH = juce::Decibels::decibelsToGain (c * 9.f), gL = juce::Decibels::decibelsToGain (-c * 6.f);
        const float tC = 1.f - std::exp (-juce::MathConstants<float>::twoPi * 800.f / (float) sr);
        const float comp = juce::Decibels::decibelsToGain (-3.f - p.drive * 7.f + m.trimDb);
        const float wet = p.mix, dryG = 1.f - p.mix;
        for (int i = 0; i < n; ++i)
        {
            tiltLp += (x[i] - tiltLp) * tC;
            const float t = tiltLp * gL + (x[i] - tiltLp) * gH;
            const float y = t - dc1 + 0.9972f * dc2; dc1 = t; dc2 = y;
            x[i] = y * comp * wet + dry[(size_t) i] * dryG;
        }
    }

private:
    double sr = 48000.0, osr = 192000.0;
    int lastModel = -1; float lastColor = -1.f;
    float preHp = 0.f, cleanLp = 0.f, interLp = 0.f, dc1 = 0.f, dc2 = 0.f, tiltLp = 0.f, hold = 0.f; int holdCount = 0;
    Biquad bell, post, post2, voice;
    std::vector<float> dry;
    std::unique_ptr<juce::dsp::Oversampling<float>> os[4];
    int ord = 2;
};

// One-knob compressor ("Dynamics").
class Dynamics
{
public:
    void prepare (double sampleRate) { sr = (float) sampleRate; env = 0.f; }
    void process (float* x, int n, float amount)
    {
        if (amount < 0.001f) return;
        const float thr = -6.f - amount * 30.f, ratio = 1.f + amount * 9.f, makeup = amount * 13.f;
        const float at = std::exp (-1.f / (0.002f * sr)), rt = std::exp (-1.f / (0.11f * sr));
        for (int i = 0; i < n; ++i)
        {
            const float a = std::abs (x[i]);
            env = a > env ? at * env + (1.f - at) * a : rt * env + (1.f - rt) * a;
            const float over = juce::Decibels::gainToDecibels (env + 1.0e-9f) - thr;
            const float gr = over > 0.f ? over * (1.f - 1.f / ratio) : 0.f;
            x[i] *= juce::Decibels::decibelsToGain (makeup - gr);
        }
    }
private:
    float sr = 48000.f, env = 0.f;
};
} // namespace mn
