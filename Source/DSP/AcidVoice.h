#pragma once
#include <JuceHeader.h>
#include "Params.h"

namespace mn
{
// Cascade of half-band decimators: 1x, 2x, 4x or 8x down to the host rate.
class Decimator;

// Everything the voice needs from the parameters, refreshed once per block.
struct VoiceParams
{
    int wave = 0;
    float tune = 0.f, cutoff = 0.38f, res = 0.7f, envMod = 0.5f, decay = 0.35f, accent = 0.6f, slide = 0.62f, sweep = 0.5f,
          attack = 0.41f, accDecay = 0.14f, accVol = 0.6f, vibSpeed = 0.35f, vibDepth = 0.35f;
    bool coupleSweep = true, coupleAcc = true;
    float tCut = 0.5f, tBass = 0.55f, tAccEnv = 0.5f, tAccAmp = 0.5f, tC13 = 0.5f, tScale = 0.5f, tPw = 0.5f, tNoise = 0.12f, tDrift = 0.2f;
    bool tClick = true;
    float bend = 0.f, modWheel = 0.f;   // semitones, 0..1
};

inline float polyBlep (float t, float dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.f; }
    if (t > 1.f - dt) { t = (t - 1.f) / dt; return t * t + t + t + 1.f; }
    return 0.f;
}

// Half-band FIR decimator (2x -> 1x), linear phase.
class Decimator2
{
public:
    void prepare (int maxOutSamples)
    {
        const double beta = 7.5;
        auto bessel = [] (double x) { double sum = 1.0, term = 1.0; for (int k = 1; k < 30; ++k) { term *= (x / (2.0 * k)) * (x / (2.0 * k)); sum += term; } return sum; };
        double total = 0.0;
        for (int n = 0; n < taps; ++n)
        {
            const int m = n - taps / 2;
            const double sinc = m == 0 ? 0.5 : std::sin (juce::MathConstants<double>::pi * m * 0.5) / (juce::MathConstants<double>::pi * m);
            const double r = (double) m / (double) (taps / 2);
            const double w = bessel (beta * std::sqrt (juce::jmax (0.0, 1.0 - r * r))) / bessel (beta);
            h[n] = (float) (sinc * w); total += sinc * w;
        }
        for (auto& c : h) c = (float) (c / total);
        tmp.assign ((size_t) (taps - 1 + 2 * maxOutSamples), 0.f);
    }
    void reset() { std::fill (tmp.begin(), tmp.end(), 0.f); }
    // in: 2*n samples, out: n samples
    void process (const float* in, float* out, int n)
    {
        std::copy (in, in + 2 * n, tmp.begin() + (taps - 1));
        for (int i = 0; i < n; ++i)
        {
            const float* x = tmp.data() + 2 * i;
            float acc = 0.f;
            for (int j = 0; j < taps; ++j) acc += h[j] * x[j];
            out[i] = acc;
        }
        std::copy (tmp.begin() + 2 * n, tmp.begin() + 2 * n + (taps - 1), tmp.begin());
    }
private:
    static constexpr int taps = 47;
    float h[taps] {};
    std::vector<float> tmp;
};

class Decimator
{
public:
    void prepare (int maxOutSamples)
    {
        for (int i = 0; i < 3; ++i) stage[i].prepare (maxOutSamples << i);
        for (auto& t : tmp) t.assign ((size_t) maxOutSamples * 8, 0.f);
    }
    void reset() { for (auto& s : stage) s.reset(); }
    // in: factor * n samples (factor 1, 2, 4, 8), out: n samples
    void process (const float* in, float* out, int n, int factor)
    {
        if (factor <= 1) { std::copy (in, in + n, out); return; }
        int f = factor, which = 0; const float* src = in;
        while (f > 2) { float* dst = tmp[which].data(); stage[f == 8 ? 2 : 1].process (src, dst, n * f / 2); src = dst; which ^= 1; f /= 2; }
        stage[0].process (src, out, n);
    }
private:
    Decimator2 stage[3];
    std::vector<float> tmp[2];
};

// Monophonic acid voice. Runs at `factor` times the host rate (2 = normal quality, the rate v2 used).
//
//   VCO      falling saw / pitch dependent pulse, through the coupling high-pass
//   VCF      four-pole diode ladder (first capacitor half size), zero-delay feedback, high-pass in the
//            resonance path, input saturation. Resonant frequency = 1.414 x the ladder corner.
//   MEG      attack / exponential decay; accented notes use their own (short) decay
//   ACCENT   MEG -> accent pot -> VCA (through a 1.5 ms RC) and -> the sweep network: a capacitor charged
//            through a diode (147 ms) and discharged (100 ms). The resonance pot's second gang crossfades
//            between the spiky node and the capacitor, so repeated accents at high resonance climb ("wow").
//   VCA      fast attack, slow decay while the gate is held, short release; optional click and noise
//   SLIDE    RC on the pitch CV, vibrato = two alternating pitches through the same RC
class AcidVoice
{
public:
    void prepare (double hostSampleRate, int factor = 2)
    {
        sr = (float) (hostSampleRate * (double) factor);
        reset();
    }

    void reset()
    {
        phase = 0.f; z[0] = z[1] = z[2] = z[3] = 0.f; sh = 0.f;
        meg = 0.f; megAttack = false; veg = 0.f; vegAttack = false; vC = 0.f; accA = 0.f; clickEnv = 0.f;
        gate = false; accentNow = false; sliding = false; vibOn = false;
        vcoLp = 0.f; outLp = 0.f; vibPhase = 0.f; vibSm = 0.f; driftVal = 0.f; driftTarget = 0.f; driftCount = 0;
        lastPitch = -999.f; inc = 0.001f;
    }

    void setParams (const VoiceParams& vp) { p = vp; }

    // legato: glide from the current pitch without retriggering the envelopes (a slid step / overlapping keys)
    void noteOn (int midiNote, bool accent, bool legato, bool vibrato)
    {
        target = (float) midiNote;
        vibOn = vibrato;
        if (legato && gate)
        {
            sliding = true;
            accentNow = accent;
        }
        else
        {
            cur = target; sliding = false;
            accentNow = accent;
            megAttack = true; vegAttack = true; gate = true;
            clickEnv = 1.f;
        }
    }

    void noteOff() { gate = false; }
    void kill() { gate = false; veg = 0.f; }
    bool isGateOn() const noexcept { return gate; }
    float cutoffNow() const noexcept { return lastFc; }

    // n samples at the oversampled rate
    void render (float* out, int n)
    {
        const float fs = sr;
        const float pi = juce::MathConstants<float>::pi;
        const float k = mk::resK (p.res);
        const float envOct = mk::envOct (p.envMod);
        const float baseOct = std::log2 (mk::cutoffHz (p.cutoff)) + mk::trimOct (p.tCut) - 0.12f * envOct;
        const float megAtk = 1.f - std::exp (-1.f / (mk::attackS (p.attack) * fs));
        const float megDecN = std::exp (-1.f / (mk::decayTau (p.decay) * fs));
        const float megDecA = std::exp (-1.f / (mk::accDecayTau (p.accDecay) * fs));
        const float c13 = mk::c13Scale (p.tC13);
        const float capChg = 1.f - std::exp (-1.f / (0.147f * c13 * fs));
        const float capLeak = std::exp (-1.f / (0.100f * c13 * fs));
        const float sweepR = p.coupleSweep ? p.res : p.sweep;
        const float accFilt = p.accent * mk::trimGain (p.tAccEnv) * 4.2f;                // octaves per unit of accent CV
        const float accAmpAmt = (p.coupleAcc ? p.accent : p.accVol) * mk::trimGain (p.tAccAmp) * 1.5f;
        const float accAmpSm = 1.f - std::exp (-1.f / (0.00155f * fs));
        const float slideCoef = 1.f - std::exp (-1.f / (mk::slideTau (p.slide) * fs));
        const float vegAtk = 1.f - std::exp (-1.f / ((p.tClick ? 0.0004f : 0.003f) * fs));
        const float vegDec = std::exp (-1.f / (2.5f * fs));
        const float vegRel = std::exp (-1.f / (0.006f * fs));
        const float clickDec = std::exp (-1.f / (0.0005f * fs));
        const float vcoHp = 1.f - std::exp (-2.f * pi * mk::bassHz (p.tBass) / fs);
        const float gh = std::tan (pi * 40.f / fs), bh = 1.f / (1.f + gh);
        const float outHp = 1.f - std::exp (-2.f * pi * 22.f / fs);
        const float comp = 1.f + 0.5f * k;
        const bool vibActive = vibOn || p.modWheel > 0.01f;
        const float vibDepth = mk::vibSemis (p.vibDepth) * (vibOn ? 1.f : p.modWheel);
        const float vibInc = mk::vibHz (p.vibSpeed) / fs;
        const float scale = mk::octScale (p.tScale);
        const float pwTrim = mk::pwShift (p.tPw);
        const float noiseAmt = p.tNoise * 0.012f;
        const float driftAmt = p.tDrift * 0.09f;
        const float fcMax = fs * 0.2f;

        for (int i = 0; i < n; ++i)
        {
            // ---- pitch CV
            if (sliding) cur += (target - cur) * slideCoef;
            float vibT = 0.f;
            if (vibActive) { vibPhase += vibInc; if (vibPhase >= 1.f) vibPhase -= 1.f; vibT = vibPhase < 0.5f ? vibDepth : -vibDepth; }
            vibSm += (vibT - vibSm) * slideCoef;
            if (--driftCount <= 0) { driftCount = 4096; driftTarget = (rng.nextFloat() * 2.f - 1.f) * driftAmt; }
            driftVal += (driftTarget - driftVal) * 0.00002f;
            const float pitch = 36.f + (cur + p.tune + p.bend + vibSm - 36.f) * scale + driftVal;
            if (std::abs (pitch - lastPitch) > 1.0e-5f)
            {
                lastPitch = pitch;
                inc = juce::jlimit (1.0e-6f, 0.25f, 440.f * std::exp2 ((pitch - 69.f) / 12.f) / fs);
                pw = juce::jlimit (0.1f, 0.9f, 0.45f + 0.26f * juce::jlimit (0.f, 1.f, (60.f - pitch) / 36.f) + pwTrim);
            }

            // ---- VCO
            phase += inc; if (phase >= 1.f) phase -= 1.f;
            float osc;
            if (p.wave == 0) osc = 1.f - 2.f * phase + polyBlep (phase, inc);
            else
            {
                osc = phase < pw ? 1.f : -1.f;
                osc += polyBlep (phase, inc);
                float t2 = phase - pw; if (t2 < 0.f) t2 += 1.f;
                osc -= polyBlep (t2, inc);
                osc *= 0.78f;
            }
            vcoLp += (osc - vcoLp) * vcoHp;
            const float x = (osc - vcoLp) * 0.18f;

            // ---- envelopes
            if (megAttack) { meg += (1.05f - meg) * megAtk; if (meg >= 1.f) { meg = 1.f; megAttack = false; } }
            else meg *= accentNow ? megDecA : megDecN;
            const float accIn = accentNow ? meg : 0.f;
            if (accIn > vC) vC += (accIn - vC) * capChg;
            vC *= capLeak;
            const float accCv = (0.68f * accIn + 0.32f * vC) * (1.f - sweepR) + vC * 1.6f * sweepR;
            const float fc = juce::jlimit (16.f, fcMax, std::exp2 (baseOct + envOct * meg + accFilt * accCv));
            lastFc = fc;

            // ---- diode ladder, trapezoidal, solved with zero delay in the feedback loop
            const float w = pi * fc * 0.70711f / fs;
            const float w2 = w * w;
            const float g = w * (1.f + w2 * (0.333333f + w2 * (0.133333f + w2 * 0.053968f)));
            const float a = 1.f + 2.f * g;
            const float ia = 1.f / a;
            const float c1 = -2.f * g * ia;
            const float i2 = 1.f / (a + g * c1), c2 = -g * i2;
            const float i3 = 1.f / (a + g * c2), c3 = -g * i3;
            const float i4 = 1.f / (a + g * c3);
            const float G = 2.f * g * ia * g * i2 * g * i3 * g * i4;
            const float d1s = z[0] * ia;
            const float d2s = (z[1] + g * d1s) * i2;
            const float d3s = (z[2] + g * d2s) * i3;
            const float S = (z[3] + g * d3s) * i4;
            const float y4p = (G * (x + k * bh * sh) + S) / (1.f + G * k * bh);
            const float u = std::tanh (x - k * bh * (y4p - sh));
            const float d1 = (z[0] + 2.f * g * u) * ia;
            const float d2 = (z[1] + g * d1) * i2;
            const float d3 = (z[2] + g * d2) * i3;
            const float y4 = (z[3] + g * d3) * i4;
            const float y3 = d3 - c3 * y4;
            const float y2 = d2 - c2 * y3;
            const float y1 = d1 - c1 * y2;
            z[0] = 2.f * y1 - z[0]; z[1] = 2.f * y2 - z[1]; z[2] = 2.f * y3 - z[2]; z[3] = 2.f * y4 - z[3];
            const float lpf = (gh * y4 + sh) * bh;
            sh = 2.f * lpf - sh;
            float y = y4 * comp;
            if (! std::isfinite (y)) { z[0] = z[1] = z[2] = z[3] = 0.f; sh = 0.f; y = 0.f; }

            // ---- VCA
            if (gate)
            {
                if (vegAttack) { veg += (1.03f - veg) * vegAtk; if (veg >= 1.f) { veg = 1.f; vegAttack = false; } }
                else veg *= vegDec;
            }
            else veg *= vegRel;
            accA += (accIn * accAmpAmt - accA) * accAmpSm;
            float s = y * veg * (1.f + accA);
            if (p.tClick) { s += clickEnv * 0.1f * veg; }
            clickEnv *= clickDec;
            s += (rng.nextFloat() * 2.f - 1.f) * noiseAmt * veg;

            outLp += (s - outLp) * outHp;
            out[i] = (s - outLp) * 1.9f;
        }
    }

private:
    VoiceParams p;
    float sr = 96000.f;
    float phase = 0.f, inc = 0.001f, pw = 0.5f, lastPitch = -999.f;
    float z[4] {}, sh = 0.f;
    float meg = 0.f, veg = 0.f, vC = 0.f, accA = 0.f, clickEnv = 0.f;
    float cur = 36.f, target = 36.f;
    float vcoLp = 0.f, outLp = 0.f, lastFc = 1000.f;
    float vibPhase = 0.f, vibSm = 0.f, driftVal = 0.f, driftTarget = 0.f;
    int driftCount = 0;
    bool gate = false, accentNow = false, sliding = false, megAttack = false, vegAttack = false, vibOn = false;
    juce::Random rng { 303 };
};
} // namespace mn
