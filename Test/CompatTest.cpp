// Does v3 still play what v2 played?  argv[1] = folder written by MenekseDumpV2.
//  A  every project state saved by v2, loaded here, rendered and subtracted from what v2 rendered
//  B  every factory preset of v2 by the same program number
//  C  the parameter table: every v2 id still exists with the same steps and the same value at the same automation position
#include <JuceHeader.h>
#include "PluginProcessor.h"

static const double sr = 48000.0; static const int block = 256, blocks = 375;

static std::vector<float> render (MenekseProcessor& p, int mode)
{
    juce::AudioBuffer<float> b (2, block); juce::MidiBuffer m; std::vector<float> out; out.reserve ((size_t) (blocks * block * 2));
    const int lead[] { 48, 51, 55, 53 };
    for (int k = 0; k < blocks; ++k)
    {
        if (mode == 2 && k == 0) for (int nn : { 36, 39, 43 }) m.addEvent (juce::MidiMessage::noteOn (1, nn, (juce::uint8) 100), 0);
        if (mode == 0 && k % 80 == 0 && k / 80 < 4)
        {
            const int j = k / 80; if (j > 0) m.addEvent (juce::MidiMessage::noteOff (1, lead[j - 1]), 10);
            m.addEvent (juce::MidiMessage::noteOn (1, lead[j], (juce::uint8) (j % 3 == 0 ? 120 : 90)), 0);
        }
        b.clear(); p.processBlock (b, m); m.clear();
        for (int s = 0; s < block; ++s) { out.push_back (b.getSample (0, s)); out.push_back (b.getSample (1, s)); }
    }
    return out;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    if (argc < 2) return 2;
    const juce::File dir (argv[1]);
    const bool quick = argc > 2;
    MenekseProcessor::useDefaultState = false;
    PresetStore::setDataDirForTests (dir.getChildFile ("userdata"));
    int fails = 0;
    const auto names = juce::StringArray::fromLines (dir.getChildFile ("names.txt").loadFileAsString().trim());
    auto diffDb = [] (const std::vector<float>& a, const juce::MemoryBlock& mb)
    {
        const float* ref = (const float*) mb.getData(); const size_t n = juce::jmin (a.size(), mb.getSize() / sizeof (float));
        double d = 0, r = 0; for (size_t i = 0; i < n; ++i) { const double e = a[i] - ref[i]; d += e * e; r += (double) ref[i] * ref[i]; }
        return 10.0 * std::log10 ((d + 1e-20) / (r + 1e-20));
    };
    auto bankOf = [] (MenekseProcessor& p) { juce::String t; for (bool arp : { false, true }) for (int i = 0; i < mn::numSlots; ++i) t << p.getPatternName (arp, i) << ":" << mn::patternToText (p.getPattern (arp, i), arp) << "\n"; return t; };
    juce::String bankA; int banks = 0;
    double worstA = -999, worstB = -999; juce::String wA, wB; int nA = 0, nB = 0;
    for (int i = 0; i < names.size(); ++i)
    {
        if (quick && i % 8 != 0) continue;
        juce::MemoryBlock state, pcm;
        if (! dir.getChildFile (juce::String (i) + ".state").loadFileAsData (state) || ! dir.getChildFile (juce::String (i) + ".f32").loadFileAsData (pcm)) continue;
        for (int pass = 0; pass < 2; ++pass)
        {
            MenekseProcessor p; p.setPlayConfigDetails (0, 2, sr, block); p.prepareToPlay (sr, block);
            if (pass == 0) p.setStateInformation (state.getData(), (int) state.getSize());
            else
            {
                if (p.getProgramName (i) != names[i]) { std::printf ("program %d is %s, was %s\n", i, p.getProgramName (i).toRawUTF8(), names[i].toRawUTF8()); ++fails; }
                p.loadPreset (i, false); p.setParam (P::arpLatch, 1.f);
            }
            if (pass == 0) bankA = bankOf (p); else if (bankOf (p) == bankA) ++banks; else { std::printf ("  %s puts other patterns on its 96 buttons\n", names[i].toRawUTF8()); ++fails; }
            const int mode = (int) std::lround (p.param (P::mode));
            p.setParam (P::run, mode == 1 ? 1.f : 0.f);
            const double db = diffDb (render (p, mode), pcm);
            if (pass == 0) { ++nA; if (db > worstA) { worstA = db; wA = names[i]; } } else { ++nB; if (db > worstB) { worstB = db; wB = names[i]; } }
            if (db > -50.0) { std::printf ("  %s %-22s difference %.1f dB\n", pass == 0 ? "state " : "preset", names[i].toRawUTF8(), db); ++fails; }
        }
    }
    std::printf ("B  %d of %d v2 scenes fill all 96 pattern buttons as they did\n", banks, nB);
    std::printf ("A  %d v2 project states: largest difference %.1f dB (%s)\n", nA, worstA, wA.toRawUTF8());
    std::printf ("B  %d v2 factory presets: largest difference %.1f dB (%s)\n", nB, worstB, wB.toRawUTF8());

    {
        // C: a v2 project open in v3
        juce::MemoryBlock state; dir.getChildFile ("0.state").loadFileAsData (state);
        MenekseProcessor p; p.setStateInformation (state.getData(), (int) state.getSize());
        int checked = 0, bad = 0;
        for (auto& line : juce::StringArray::fromLines (dir.getChildFile ("params.txt").loadFileAsString().trim()))
        {
            const auto f = juce::StringArray::fromTokens (line, "|", "");
            auto* q = p.parameter (f[0]);
            if (q == nullptr) { std::printf ("  missing parameter %s\n", f[0].toRawUTF8()); ++bad; continue; }
            bool ok = q->getNumSteps() == f[1].getIntValue();
            const float at[] { 0.f, 0.13f, 0.5f, 0.77f, 1.f };
            for (int k = 0; k < 5; ++k) ok = ok && std::abs (q->convertFrom0to1 (at[k]) - f[3 + k].getFloatValue()) < 1.0e-4f;
            if (! ok) { std::printf ("  %s changed its steps or range\n", f[0].toRawUTF8()); ++bad; }
            if (q->getParameterIndex() != checked) { std::printf ("  %s moved from place %d to %d\n", f[0].toRawUTF8(), checked, q->getParameterIndex()); ++bad; }     // some hosts address parameters by place
            ++checked;
        }
        std::printf ("C  %d v2 parameters (id, place in the list, steps, range): %d changed\n", checked, bad);
        fails += bad;
        const bool legacy = ! p.wideRanges() && p.parameter ("eq_f1")->getText (0.5f, 32) == "109 Hz" && p.parameter ("lim_thr")->getText (1.f, 32) == "-36.0 dB";
        std::printf ("   a v2 project keeps the v2 knob ranges (automation means the same): %s\n", legacy ? "OK" : "FAIL");
        if (! legacy) { std::printf ("   eq %s lim %s wide %d\n", p.parameter ("eq_f1")->getText (0.5f, 32).toRawUTF8(), p.parameter ("lim_thr")->getText (1.f, 32).toRawUTF8(), (int) p.wideRanges()); ++fails; }
        // moving to the wide ranges and back must not change the sound
        p.setParam (P::master, 0.62f); p.setParam (P::eqF2, 0.3f); p.setParam (P::eqG2, 0.8f); p.setParam (P::limThr, 0.5f);
        const float g0 = mk::masterGain (p.param (P::master), false), f0 = mk::eqHz (1, p.param (P::eqF2), false), d0 = mk::eqDb (p.param (P::eqG2), false), t0 = mk::limThrDb (p.param (P::limThr), false);
        p.setWideRanges (true);
        const bool same = std::abs (mk::masterGain (p.param (P::master), true) / g0 - 1.f) < 0.002f && std::abs (mk::eqHz (1, p.param (P::eqF2), true) / f0 - 1.f) < 0.002f
                       && std::abs (mk::eqDb (p.param (P::eqG2), true) - d0) < 0.02f && std::abs (mk::limThrDb (p.param (P::limThr), true) - t0) < 0.02f;
        std::printf ("   converting to the wide ranges keeps the values: %s\n", same ? "OK" : "FAIL"); if (! same) ++fails;
    }
    std::printf ("%d compatibility failures\n", fails);
    return fails == 0 ? 0 : 1;
}
