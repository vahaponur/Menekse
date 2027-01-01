#pragma once
#include <JuceHeader.h>
#include "Params.h"
#include "Distortion.h"

namespace mn
{
struct FxParams
{
    bool revOn = false; float revPre = 0.25f, revSize = 0.55f, revDecay = 0.45f, revBright = 0.55f, revDiff = 0.7f, revMod = 0.3f, revEl = 0.65f, revMix = 0.2f, revESize = 0.55f, revEBright = 1.f, revEDiff = 0.f;
    bool wide = true;                                            // ranges, see mk::Ranges
    bool eqOn = false, eqShelf = false; float eqF[4] { 0.21f, 0.45f, 0.69f, 0.9f }, eqG[4] { 0.5f, 0.5f, 0.5f, 0.5f }, eqW[4] { mk::eqWidthV2, mk::eqWidthV2, mk::eqWidthV2, mk::eqWidthV2 };
    bool dlyOn = false, dlySync = true; double dlyBeatsL = 0.75, dlyBeatsR = 0.75; int dlyType = 1; float dlyTime = 0.6f, dlyFb = 0.4f, dlyCut = 0.72f, dlyReso = 0.1f, dlySpread = 0.7f, dlyMix = 0.22f;
    bool choOn = false; float choOffset = 0.25f, choMode = 0.7f, choHp = 0.3f, choDepth = 0.4f, choRate = 0.45f, choSpatial = 0.8f, choMix = 0.4f, choVol = 0.5f;
    bool limOn = true, limClip = true; float limThr = 0.17f, limRatio = 0.8f, limAtt = 0.3f, limRel = 0.45f, limKnee = 0.4f, limGain = 0.12f;
    std::array<int, 5> order { 0, 1, 2, 3, 4 };
    double bpm = 120.0;
};

// "FX" knobs: dry stays full until half way, then fades
inline void mixGains (float mix, float& dry, float& wet) { wet = juce::jmin (1.f, mix * 2.f); dry = juce::jmin (1.f, 2.f - mix * 2.f); }

class DelayLine
{
public:
    void prepare (int maxSamples) { buf.assign ((size_t) maxSamples + 8, 0.f); w = 0; }
    inline void push (float v) { buf[(size_t) w] = v; if (++w >= (int) buf.size()) w = 0; }
    inline float read (float delaySamples) const
    {
        const int size = (int) buf.size();
        float rp = (float) w - delaySamples; if (rp < 0.f) rp += (float) size;
        const int i0 = (int) rp; const float fr = rp - (float) i0;
        const int i1 = i0 + 1 >= size ? 0 : i0 + 1;
        return buf[(size_t) (i0 >= size ? i0 - size : i0)] + (buf[(size_t) i1] - buf[(size_t) (i0 >= size ? i0 - size : i0)]) * fr;
    }
    inline float readInt (int delaySamples) const { int rp = w - delaySamples; if (rp < 0) rp += (int) buf.size(); return buf[(size_t) rp]; }
    void clear() { std::fill (buf.begin(), buf.end(), 0.f); }
    int size() const { return (int) buf.size(); }
private:
    std::vector<float> buf; int w = 0;
};

// ---------------------------------------------------------------------------------------------
// Double-line chorus
class Chorus
{
public:
    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        for (auto& l : lines) l.prepare ((int) (sr * 0.08f));
        ph1 = 0.f; ph2 = 0.25f; hpL = hpR = 0.f;
    }
    void process (float* L, float* R, int n, const FxParams& p)
    {
        const float rate = mk::choHz (p.choRate);
        const float inc1 = rate / sr, inc2 = rate * 0.73f / sr;
        const float base = mk::choOffMs (p.choOffset) * 0.001f * sr;
        const float depth = (0.2f + p.choDepth * 5.5f) * 0.001f * sr;
        const float hpC = 1.f - std::exp (-juce::MathConstants<float>::twoPi * mk::choHpHz (p.choHp) / sr);
        float dry, wet; mixGains (p.choMix, dry, wet);
        const float off = p.choSpatial * 0.5f, vol = mk::choVolGain (p.choVol);
        auto lfo = [] (float ph) { ph -= std::floor (ph); return 0.5f + 0.5f * std::sin (ph * juce::MathConstants<float>::twoPi); };
        for (int i = 0; i < n; ++i)
        {
            ph1 += inc1; if (ph1 >= 1.f) ph1 -= 1.f;
            ph2 += inc2; if (ph2 >= 1.f) ph2 -= 1.f;
            lines[0].push (L[i]); lines[1].push (R[i]);
            const float dA = base + depth * 0.5f;
            float wl = lines[0].read (dA + depth * 0.5f * (lfo (ph1) * 2.f - 1.f)) + p.choMode * lines[0].read (dA * 1.37f + depth * 0.5f * (lfo (ph2) * 2.f - 1.f));
            float wr = lines[1].read (dA + depth * 0.5f * (lfo (ph1 + off) * 2.f - 1.f)) + p.choMode * lines[1].read (dA * 1.37f + depth * 0.5f * (lfo (ph2 + off) * 2.f - 1.f));
            hpL += (wl - hpL) * hpC; hpR += (wr - hpR) * hpC;
            wl -= hpL; wr -= hpR;
            const float norm = 1.f / (1.f + p.choMode * 0.5f);
            L[i] = (L[i] * dry + wl * wet * norm) * vol;
            R[i] = (R[i] * dry + wr * wet * norm) * vol;
        }
    }
private:
    float sr = 48000.f, ph1 = 0.f, ph2 = 0.25f, hpL = 0.f, hpR = 0.f;
    DelayLine lines[2];
};

// ---------------------------------------------------------------------------------------------
// Stereo delay: independent left / right times, multimode filter in the loop, ping-pong spread
class StereoDelay
{
public:
    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        dl.prepare ((int) (sr * (mk::maxDelaySeconds + 0.1))); dr.prepare ((int) (sr * (mk::maxDelaySeconds + 0.1)));
        tL = tR = -1.f; ic1L = ic2L = ic1R = ic2R = 0.f;
    }
    void process (float* L, float* R, int n, const FxParams& p)
    {
        const float maxD = sr * (float) mk::maxDelaySeconds;
        float wantL, wantR;
        if (p.dlySync)
        {
            const float beat = 60.f / (float) juce::jmax (30.0, p.bpm);
            wantL = (float) p.dlyBeatsL * beat * sr; wantR = (float) p.dlyBeatsR * beat * sr;
        }
        else { wantL = mk::dlyFreeS (p.dlyTime) * sr; wantR = wantL * (1.f + p.dlySpread * 0.012f); }
        wantL = juce::jlimit (8.f, maxD, wantL); wantR = juce::jlimit (8.f, maxD, wantR);
        if (tL < 0.f) { tL = wantL; tR = wantR; }
        // TPT state variable filter in the feedback path
        const float g = std::tan (juce::MathConstants<float>::pi * juce::jmin (mk::dlyCutHz (p.dlyCut, p.wide), sr * 0.45f) / sr);
        const float kq = 2.f - 1.85f * p.dlyReso;
        const float a1 = 1.f / (1.f + g * (g + kq)), a2 = g * a1, a3 = g * a2;
        const float fb = p.dlyFb * 0.97f, cross = p.dlySpread;
        float dry, wet; mixGains (p.dlyMix, dry, wet);
        auto filt = [&] (float v, float& ic1, float& ic2)
        {
            if (p.dlyType == 0) return v;
            const float v3 = v - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
            ic1 = 2.f * v1 - ic1; ic2 = 2.f * v2 - ic2;
            return p.dlyType == 1 ? v2 : (p.dlyType == 2 ? v1 : v - kq * v1 - v2);
        };
        for (int i = 0; i < n; ++i)
        {
            tL += (wantL - tL) * 0.0004f; tR += (wantR - tR) * 0.0004f;
            const float oL = filt (dl.read (tL), ic1L, ic2L), oR = filt (dr.read (tR), ic1R, ic2R);
            const float in = 0.5f * (L[i] + R[i]);
            // spread 0 = two parallel delays, 1 = ping-pong (input left, bounces right)
            dl.push (in + std::tanh (fb * ((1.f - cross) * oL + cross * oR)));
            dr.push (in * (1.f - cross) + std::tanh (fb * ((1.f - cross) * oR + cross * oL)));
            L[i] = L[i] * dry + oL * wet;
            R[i] = R[i] * dry + oR * wet;
        }
    }
private:
    float sr = 48000.f, tL = -1.f, tR = -1.f, ic1L = 0.f, ic2L = 0.f, ic1R = 0.f, ic2R = 0.f;
    DelayLine dl, dr;
};

// ---------------------------------------------------------------------------------------------
// Reverb: predelay -> early reflection taps + (allpass diffusion -> 8-line feedback delay network)
class FdnReverb
{
public:
    static constexpr int N = 8;
    void prepare (double sampleRate)
    {
        sr = (float) sampleRate;
        preL.prepare ((int) (sr * 0.45f)); preR.prepare ((int) (sr * 0.45f));
        for (int i = 0; i < N; ++i) { lines[i].prepare ((int) (sr * 0.2f)); lp[i] = 0.f; }
        static const float apMs[2][4] { { 4.7f, 7.9f, 11.3f, 14.9f }, { 5.3f, 8.3f, 12.1f, 15.7f } };
        for (int c = 0; c < 2; ++c) for (int a = 0; a < 4; ++a) { ap[c][a].prepare ((int) (sr * 0.02f)); apLen[c][a] = (int) (apMs[c][a] * 0.001f * sr); }
        for (int c = 0; c < 2; ++c) for (int a = 0; a < 2; ++a) { eap[c][a].prepare ((int) (sr * 0.012f)); eapLen[c][a] = (int) ((c == 0 ? (a == 0 ? 3.1f : 5.9f) : (a == 0 ? 3.7f : 6.7f)) * 0.001f * sr); }
        ph1 = 0.f; ph2 = 0.f; elpL = elpR = 0.f;
    }
    void process (float* L, float* R, int n, const FxParams& p)
    {
        static const float baseMs[N] { 31.7f, 37.3f, 41.9f, 47.1f, 53.9f, 61.3f, 67.9f, 73.3f };
        static const float erL[6] { 7.1f, 13.3f, 19.7f, 27.9f, 35.1f, 44.3f }, erR[6] { 8.9f, 15.1f, 22.3f, 30.7f, 38.9f, 47.9f };
        const float sizeScale = 0.35f + p.revSize * 1.25f;
        const float rt = mk::rt60 (p.revDecay);
        float len[N], gain[N];
        for (int i = 0; i < N; ++i)
        {
            len[i] = baseMs[i] * sizeScale * 0.001f * sr;
            gain[i] = std::pow (10.f, -3.f * (len[i] / sr) / rt);
        }
        const float damp = 1.f - std::exp (-juce::MathConstants<float>::twoPi * mk::brightHz (p.revBright) / sr);
        const float apG = 0.25f + p.revDiff * 0.45f;
        const float pre = juce::jmax (1.f, mk::preMs (p.revPre) * 0.001f * sr);
        const float erScale = (0.5f + p.revESize) * 0.001f * sr;
        const float eDamp = p.revEBright >= 0.999f ? 1.f : 1.f - std::exp (-juce::MathConstants<float>::twoPi * mk::brightHz (p.revEBright) / sr);
        const float eDiff = p.revEDiff, eG = 0.3f + 0.4f * p.revEDiff;
        const float modDepth = p.revMod * 0.0012f * sr;
        const float inc1 = 0.37f / sr, inc2 = 0.53f / sr;
        float dry, wet; mixGains (p.revMix, dry, wet);
        const float early = (1.f - p.revEl) * 0.9f, late = p.revEl * 0.42f + 0.06f;

        for (int s = 0; s < n; ++s)
        {
            preL.push (L[s]); preR.push (R[s]);
            const float inL = preL.read (pre), inR = preR.read (pre);
            // early reflections
            float eL = 0.f, eR = 0.f, tapG = 0.8f;
            for (int t = 0; t < 6; ++t)
            {
                eL += preL.read (pre + erL[t] * erScale) * tapG * ((t & 1) ? -1.f : 1.f);
                eR += preR.read (pre + erR[t] * erScale) * tapG * ((t & 1) ? 1.f : -1.f);
                tapG *= 0.78f;
            }
            elpL += (eL - elpL) * eDamp; eL = elpL;
            elpR += (eR - elpR) * eDamp; eR = elpR;
            if (eDiff > 0.001f)        // rough walls: each reflection is smeared by two short allpasses
            {
                float sL = eL, sR = eR;
                for (int a = 0; a < 2; ++a)
                {
                    const float bl = eap[0][a].readInt (eapLen[0][a]), vl = sL - eG * bl; eap[0][a].push (vl); sL = bl + eG * vl;
                    const float br = eap[1][a].readInt (eapLen[1][a]), vr = sR - eG * br; eap[1][a].push (vr); sR = br + eG * vr;
                }
                eL += (sL - eL) * eDiff; eR += (sR - eR) * eDiff;
            }
            // diffusion
            float dL = inL, dR = inR;
            for (int a = 0; a < 4; ++a)
            {
                const float bl = ap[0][a].readInt (apLen[0][a]), vl = dL - apG * bl; ap[0][a].push (vl); dL = bl + apG * vl;
                const float br = ap[1][a].readInt (apLen[1][a]), vr = dR - apG * br; ap[1][a].push (vr); dR = br + apG * vr;
            }
            // feedback delay network
            ph1 += inc1; if (ph1 >= 1.f) ph1 -= 1.f;
            ph2 += inc2; if (ph2 >= 1.f) ph2 -= 1.f;
            const float m1 = std::sin (ph1 * juce::MathConstants<float>::twoPi) * modDepth, m2 = std::sin (ph2 * juce::MathConstants<float>::twoPi) * modDepth;
            float o[N];
            for (int i = 0; i < N; ++i)
            {
                const float mod = i == 0 ? m1 : (i == 3 ? -m1 : (i == 5 ? m2 : (i == 6 ? -m2 : 0.f)));
                o[i] = lines[i].read (len[i] + mod + 2.f);
                lp[i] += (o[i] - lp[i]) * damp;
            }
            float v[N];
            for (int i = 0; i < N; ++i) v[i] = lp[i] * gain[i];
            // Hadamard mix
            for (int h = 1; h < N; h <<= 1)
                for (int i = 0; i < N; i += h << 1)
                    for (int j = i; j < i + h; ++j) { const float a = v[j], b = v[j + h]; v[j] = a + b; v[j + h] = a - b; }
            const float norm = 0.35355339f;
            for (int i = 0; i < N; ++i) lines[i].push (v[i] * norm + ((i & 1) ? dR : dL) * 0.5f);
            const float lateL = o[0] - o[2] + o[4] - o[6], lateR = o[1] - o[3] + o[5] - o[7];
            L[s] = L[s] * dry + (eL * early + lateL * late) * wet;
            R[s] = R[s] * dry + (eR * early + lateR * late) * wet;
        }
    }
private:
    float sr = 48000.f, lp[N] {}, ph1 = 0.f, ph2 = 0.f;
    DelayLine preL, preR, lines[N], ap[2][4], eap[2][2];
    int apLen[2][4] {}, eapLen[2][2] {};
    float elpL = 0.f, elpR = 0.f;
};

// ---------------------------------------------------------------------------------------------
// 4-band parametric equalizer. Every band is a bell with its own width; `eqShelf` turns the outer two into shelves (v2)
class Eq4
{
public:
    void prepare (double sampleRate) { sr = sampleRate; for (auto& ch : bq) for (auto& b : ch) b.reset(); last.fill (-1.f); }
    void process (float* L, float* R, int n, const FxParams& p)
    {
        std::array<float, 14> now { p.eqF[0], p.eqG[0], p.eqF[1], p.eqG[1], p.eqF[2], p.eqG[2], p.eqF[3], p.eqG[3],
                                    p.eqW[0], p.eqW[1], p.eqW[2], p.eqW[3], p.eqShelf ? 1.f : 0.f, p.wide ? 1.f : 0.f };
        if (now != last)
        {
            last = now;
            for (int c = 0; c < 2; ++c)
            {
                for (int b = 0; b < 4; ++b)
                {
                    const double f = mk::eqHz (b, p.eqF[b], p.wide), q = mk::eqQ (p.eqW[b]), db = mk::eqDb (p.eqG[b], p.wide);
                    if (p.eqShelf && b == 0) bq[c][b].lowShelf (sr, f, db, q / 0.9);
                    else if (p.eqShelf && b == 3) bq[c][b].highShelf (sr, f, db, q / 0.9);
                    else bq[c][b].peak (sr, f, q, db);
                }
            }
        }
        for (int i = 0; i < n; ++i)
        {
            float l = L[i], r = R[i];
            for (int b = 0; b < 4; ++b) { l = bq[0][b].process (l); r = bq[1][b].process (r); }
            L[i] = l; R[i] = r;
        }
    }
private:
    double sr = 48000.0;
    Biquad bq[2][4];
    std::array<float, 14> last {};
};

// ---------------------------------------------------------------------------------------------
// Limiter / compressor with knee, make-up gain and an optional soft clipper at 0 dB
class Limiter
{
public:
    void prepare (double sampleRate) { sr = (float) sampleRate; env = 0.f; gr.store (0.f); }
    std::atomic<float> gr { 0.f };     // current gain reduction in dB, for the UI
    void process (float* L, float* R, int n, const FxParams& p)
    {
        const float thr = mk::limThrDb (p.limThr, p.wide), ratio = mk::limRatio (p.limRatio), knee = p.limKnee * 18.f;
        const float at = std::exp (-1.f / (mk::limAttMs (p.limAtt) * 0.001f * sr)), rl = std::exp (-1.f / (mk::limRelMs (p.limRel) * 0.001f * sr));
        const float makeup = juce::Decibels::decibelsToGain (mk::limGainDb (p.limGain));
        const float slope = 1.f - 1.f / ratio;
        float maxGr = 0.f;
        for (int i = 0; i < n; ++i)
        {
            const float a = juce::jmax (std::abs (L[i]), std::abs (R[i]));
            env = a > env ? at * env + (1.f - at) * a : rl * env + (1.f - rl) * a;
            const float over = juce::Decibels::gainToDecibels (env + 1.0e-9f) - thr;
            float red = 0.f;
            if (knee > 0.01f && over > -knee * 0.5f && over < knee * 0.5f) { const float t = over + knee * 0.5f; red = slope * t * t / (2.f * knee); }
            else if (over > 0.f) red = slope * over;
            maxGr = juce::jmax (maxGr, red);
            const float g = juce::Decibels::decibelsToGain (-red) * makeup;
            float l = L[i] * g, r = R[i] * g;
            if (p.limClip) { l = clip (l); r = clip (r); }
            L[i] = l; R[i] = r;
        }
        gr.store (maxGr);
    }
private:
    static inline float clip (float x)
    {
        const float a = std::abs (x);
        if (a <= 0.7f) return x;
        const float y = 0.7f + 0.3f * std::tanh ((a - 0.7f) / 0.3f);     // smooth knee into the ceiling at 1.0
        return x > 0.f ? y : -y;
    }
    float sr = 48000.f, env = 0.f;
};

// ---------------------------------------------------------------------------------------------
class FxChain
{
public:
    void prepare (double sampleRate, int)
    {
        chorus.prepare (sampleRate); delay.prepare (sampleRate); reverb.prepare (sampleRate); eq.prepare (sampleRate); limiter.prepare (sampleRate);
    }
    void process (float* L, float* R, int n, const FxParams& p)
    {
        for (int slot : p.order)
        {
            switch (slot)
            {
                case mk::Reverb:  if (p.revOn) reverb.process (L, R, n, p); break;
                case mk::Eq:      if (p.eqOn) eq.process (L, R, n, p); break;
                case mk::Delay:   if (p.dlyOn) delay.process (L, R, n, p); break;
                case mk::Chorus:  if (p.choOn) chorus.process (L, R, n, p); break;
                case mk::Limiter: if (p.limOn) limiter.process (L, R, n, p); else limiter.gr.store (0.f); break;
                default: break;
            }
        }
    }
    Limiter limiter;
private:
    Chorus chorus; StereoDelay delay; FdnReverb reverb; Eq4 eq;
};
} // namespace mn
