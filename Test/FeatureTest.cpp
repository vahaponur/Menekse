// Measures behaviour instead of trusting labels: every check names the rule it comes from (M = Phoscyon 2 manual page,
// 303 = published TB-303 figures from the Devil Fish manual).
#include <JuceHeader.h>
#include "PluginProcessor.h"

static int failures = 0;
static void check (bool ok, const juce::String& what) { std::printf ("%-92s %s\n", what.toRawUTF8(), ok ? "OK" : "FAIL"); if (! ok) ++failures; }
static const double sr = 48000.0; static const int block = 128;

struct Host : juce::AudioPlayHead
{
    double ppq = 0.0, bpm = 120.0; bool playing = false;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (bpm); p.setIsPlaying (playing); p.setPpqPosition (ppq); return p; }
};

struct Rig
{
    MenekseProcessor p; Host host; juce::AudioBuffer<float> b { 2, block }; juce::MidiBuffer m;
    std::vector<juce::MidiMessage> out; std::vector<float> audio; std::vector<int> steps; double now = 0.0;
    Rig() { p.setPlayConfigDetails (0, 2, sr, block); p.prepareToPlay (sr, block); p.setPlayHead (&host); }
    void on (int n, int v = 90) { m.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) v), 0); }
    void off (int n) { m.addEvent (juce::MidiMessage::noteOff (1, n), 0); }
    void cc (int n, int v) { m.addEvent (juce::MidiMessage::controllerEvent (1, n, v), 0); }
    void run (double seconds)
    {
        for (int k = (int) std::ceil (seconds * sr / block); --k >= 0;)
        {
            b.clear(); p.processBlock (b, m);
            for (const auto e : m) { auto msg = e.getMessage(); msg.setTimeStamp (now + e.samplePosition / sr); out.push_back (msg); }
            m.clear();
            for (int i = 0; i < block; ++i) audio.push_back (b.getSample (0, i));
            const int st = p.uiStep.load(); if (steps.empty() || steps.back() != st) steps.push_back (st);
            if (host.playing) host.ppq += host.bpm / 60.0 * block / sr;
            now += block / sr;
        }
    }
    void clear() { out.clear(); audio.clear(); steps.clear(); }
    std::vector<int> notesOn() const { std::vector<int> n; for (auto& e : out) if (e.isNoteOn()) n.push_back (e.getNoteNumber()); return n; }
    double rms() const { double s = 0; for (float v : audio) s += v * v; return std::sqrt (s / juce::jmax ((size_t) 1, audio.size())); }
};
static juce::String show (const std::vector<int>& v, size_t max = 12) { juce::StringArray s; for (size_t i = 0; i < juce::jmin (max, v.size()); ++i) s.add (juce::String (v[i])); return s.joinIntoString (" "); }

static double tone (const std::vector<float>& x, double f, size_t from = 0)
{
    double re = 0, im = 0, w = juce::MathConstants<double>::twoPi * f / sr; const size_t n = x.size() - from;
    for (size_t i = from; i < x.size(); ++i) { const double win = 0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * (double) (i - from) / (double) n); re += win * x[i] * std::cos (w * (double) i); im += win * x[i] * std::sin (w * (double) i); }
    return 4.0 * std::sqrt (re * re + im * im) / (double) n;
}

static void voice()
{
    std::printf ("\n-- voice, against published TB-303 figures\n");
    auto make = [] { mn::VoiceParams v; v.tNoise = 0; v.tDrift = 0; v.tClick = false; return v; };
    auto cutoffTime = [&] (mn::VoiceParams vp, bool accent, double frac)          // time until the filter envelope has fallen to frac (in octaves)
    {
        vp.envMod = 0.4f; if (accent) vp.accent = 0.f;
        mn::AcidVoice v; v.prepare (sr, 2); v.setParams (vp); v.noteOn (36, accent, false, false);
        std::vector<float> o (2); double peak = 0, base = std::log2 (mk::cutoffHz (vp.cutoff)) - 0.12 * mk::envOct (0.4f); int at = 0;
        for (int i = 0; i < (int) sr * 12; ++i) { v.render (o.data(), 2); const double oct = std::log2 (v.cutoffNow()) - base; if (oct > peak) { peak = oct; at = i; } else if (oct < peak * frac) return (i - at) / sr; }
        return 99.0;
    };
    auto a = make(); a.decay = 0.f; auto z = make(); z.decay = 1.f;
    const double d0 = cutoffTime (a, false, 0.05), d1 = cutoffTime (z, false, 0.05), da = cutoffTime (make(), true, 0.05);
    check (d0 > 0.17 && d0 < 0.25, "303: shortest filter decay about 200 ms (to 5 %), measured " + juce::String (juce::roundToInt (d0 * 1000)) + " ms");
    check (d1 > 1.8 && d1 < 3.3, "303: longest filter decay 2 s or more, measured " + juce::String (d1, 2) + " s");
    check (da > 0.17 && da < 0.25, "303: accented notes decay in about 200 ms whatever DECAY says, measured " + juce::String (juce::roundToInt (da * 1000)) + " ms");
    {
        // slide: time to 95 % of an octave jump at the default SLIDE TIME
        const double t = mk::slideTau (0.395f) * 3.0;
        check (t > 0.055 && t < 0.075, "303: default slide about 60 ms, is " + juce::String (juce::roundToInt (t * 1000)) + " ms");
    }
    {
        auto vp = make(); mn::AcidVoice v; v.prepare (sr, 2); v.setParams (vp); v.noteOn (36, false, false, false);
        std::vector<float> o ((size_t) sr); v.render (o.data(), (int) sr); v.noteOff(); v.render (o.data(), (int) sr);
        float before = 0; for (int i = 0; i < 400; ++i) before = juce::jmax (before, std::abs (o[(size_t) i]));
        int last = 0; for (int i = 0; i < (int) sr; ++i) if (std::abs (o[(size_t) i]) > before * 0.1f) last = i;
        const double ms = last / (sr * 2) * 1000;
        check (ms > 6 && ms < 22, "303: a note is gone about 16 ms after the gate, measured " + juce::String (ms, 1) + " ms (-20 dB)");
    }
    {
        // M6/M7: couple LED on -> SWEEP AMT does nothing; off -> it does
        auto sig = [&] (bool couple, float sweep) { auto vp = make(); vp.coupleSweep = couple; vp.sweep = sweep; vp.accent = 1.f; mn::AcidVoice v; v.prepare (sr, 2); v.setParams (vp); double s = 0; std::vector<float> o (2);
            v.noteOn (36, true, false, false); for (int i = 0; i < 4800; ++i) { v.render (o.data(), 2); s += std::log2 (v.cutoffNow()); } return s / 4800; };
        check (std::abs (sig (true, 0.f) - sig (true, 1.f)) < 1e-6 && std::abs (sig (false, 0.f) - sig (false, 1.f)) > 0.05, "M7: SWEEP AMT only acts when the Resonance / Sweep couple is off");
    }
    {
        // M7: EXT. MODE: transposition in semitones + fine tune in cents
        auto pitch = [] (bool ext, float tune, int st, float fine)
        {
            Rig r; r.p.setParam (P::mode, 0.f); r.p.setParam (P::fxBypass, 1.f); r.p.setParam (P::tDrift, 0.f); r.p.setParam (P::envMod, 0.f); r.p.setParam (P::cutoff, 0.1f); r.p.setParam (P::res, 0.f);
            r.p.setParam (P::extTune, ext); r.p.setParam (P::tune, tune); r.p.setParam (P::transSt, (float) st); r.p.setParam (P::fine, fine);
            r.on (57); r.run (1.2); double best = 0, bf = 0; std::vector<float> x (r.audio.begin() + 9600, r.audio.end());
            for (double f = 150; f < 480; f *= 1.0005) { const double m = tone (x, f); if (m > best) { best = m; bf = f; } }
            return 1200.0 * std::log2 (bf / 220.0);
        };
        const double n = pitch (false, 0.f, 7, 50.f), t = pitch (false, -5.f, 0, 0.f), e = pitch (true, -5.f, 7, 50.f);
        check (std::abs (n) < 4 && std::abs (t + 500) < 4 && std::abs (e - 750) < 4, "M7: tuning " + juce::String (juce::roundToInt (n)) + " / " + juce::String (juce::roundToInt (t)) + " ct, EXT. MODE +7 st +50 ct = " + juce::String (juce::roundToInt (e)) + " ct");
    }
}

static mn::Pattern pat (const char* t, bool arp = false) { return mn::parsePattern (t, arp); }

static void sequencer()
{
    std::printf ("\n-- sequencer\n");
    {
        Rig r; r.p.loadPreset (0, false);
        auto p = pat ("C1 B5 F#4 C3"); r.p.setPattern (false, 0, p); r.p.setParam (P::run, 1.f); r.run (0.6);
        check (r.notesOn().size() >= 4 && show (r.notesOn(), 4) == "24 83 66 48", "M24: five octaves of notes reach the output: " + show (r.notesOn(), 4));
        mn::shiftPitch (p, 1, false); mn::shiftPitch (p, 1, false);
        check (p.steps[1].note == 1 && p.steps[0].note == 2, "M26: transposing wraps at the end of the note range");
    }
    {
        bool ok = true;
        for (auto& d : getPatternLibrary()) if (! (mn::parsePattern (mn::patternToText (d.pattern, d.arp), d.arp) == d.pattern)) ok = false;
        juce::Random rng (4); mn::RandomTemplate t; t.octs = { true, true, true, true, true }; t.vib = t.tie = true;
        for (int k = 0; k < 400 && ok; ++k) { mn::Pattern p; p.length = 1 + rng.nextInt (64); p.scale = rng.nextInt (7); p.mod = rng.nextInt (3); mn::randomize (p, t, rng, k & 1);
            if (! (mn::parsePattern (mn::patternToText (p, k & 1), k & 1) == p)) { ok = false; std::printf ("  %s\n", mn::patternToText (p, k & 1).toRawUTF8()); } }
        check (ok, "patterns survive being saved as text (library + 400 random, rests keep octave and attributes)");
    }
    {
        // M25: scale = note value x full / dotted / triplet
        Rig r; r.p.loadPreset (0, false); r.p.setParam (P::tempo, 120.f); bool ok = true; juce::String got;
        const std::tuple<int, int, double> cases[] { { 2, 0, 0.125 }, { 2, 1, 0.1875 }, { 2, 2, 0.083333 }, { 0, 0, 0.03125 }, { 4, 0, 0.5 }, { 6, 0, 2.0 } };
        for (auto& [sc, md, sec] : cases)
        {
            auto p = pat ("C2 C2 C2 C2"); p.scale = sc; p.mod = md; r.p.setParam (P::run, 0.f); r.run (0.1); r.p.setPattern (false, 0, p); r.clear();
            r.p.setParam (P::run, 1.f); r.run (sec * 2.5 + 0.05);
            double a = -1, c = -1; for (auto& e : r.out) if (e.isNoteOn()) { if (a < 0) a = e.getTimeStamp(); else if (c < 0) c = e.getTimeStamp(); }
            if (std::abs ((c - a) - sec) > 0.001) { ok = false; got << p.scaleText() << "=" << juce::String (c - a, 4) << " "; }
        }
        check (ok, "M25: step durations 1/64 .. 1/1, full / dotted / triplet " + got);
    }
    {
        // M21 Host Link: off = the start is aligned, later jumps are ignored; on = the cursor follows the song
        for (bool link : { false, true })
        {
            Rig r; r.p.loadPreset (0, false); r.p.hostLink.store (link); r.p.setParam (P::run, 0.f);
            r.host.playing = true; r.host.ppq = 1.0; r.run (0.02); const int first = r.p.uiStep.load();
            r.run (0.6); const int before = r.p.uiStep.load(); r.host.ppq = 0.0; r.run (0.02); const int after = r.p.uiStep.load();
            check (first == 4 && (link ? after == 0 : (after == before || after == before + 1)), juce::String ("M21: host link ") + (link ? "on: the pattern follows a jump" : "off: starts aligned, then ignores a jump")
                   + " (" + juce::String (first) + ", " + juce::String (before) + " -> " + juce::String (after) + ")");
        }
    }
    {
        Rig r; r.p.loadPreset (0, false); r.host.playing = true; r.run (0.3); const bool a = r.p.isRunning(); r.p.startStop(); r.run (0.2); const bool b = r.p.isRunning();
        r.p.startStop(); r.run (0.3); const bool c = r.p.isRunning(); r.p.startStop(); r.run (0.1); r.host.playing = false; r.run (0.1); r.host.playing = true; r.run (0.1);
        check (a && ! b && c && r.p.isRunning(), "M18: START/STOP also stops and restarts while the host is playing");
    }
    {
        // M21 / M22 Host Note, Follow
        Rig r; r.p.loadPreset (0, false); r.p.setParam (P::trig, 1.f); r.host.playing = true; r.run (0.2); const bool silent = ! r.p.isRunning();
        r.on (12 + 5); r.run (0.3); const int a = r.p.uiPattern.load(); const int follow = r.p.editSlot(); r.p.followPattern.store (false); const int fixed = r.p.editSlot();
        r.on (12 + 47); r.run (0.1); const int b = r.p.uiPattern.load(); r.off (12 + 47); r.off (12 + 5); r.run (0.1);
        check (silent && a == 5 && b == 47 && ! r.p.isRunning(), "M21: Host Note: the host's play has no effect, 48 notes from MIDI 12 pick the patterns");
        check (follow == 5 && fixed == 0, "M22: FOLLOW shows the playing pattern in the editor");
    }
    {
        // M22 MIDI output
        Rig r; r.p.loadPreset (0, false); r.p.velAccent.store (120); r.p.velNormal.store (70);
        r.p.setPattern (false, 0, pat ("C2a C2v C2 D2s D2a - - -")); r.p.setParam (P::run, 1.f); r.run (1.05);
        juce::String seq; for (auto& e : r.out) { if (e.isNoteOn()) seq << "N" << (int) e.getVelocity() << " "; else if (e.isController()) seq << "C" << e.getControllerNumber() << ":" << e.getControllerValue() << " "; }
        check (seq.startsWith ("N120 C1:127 N70 C1:0 N70 N70 C64:127 N120 C64:0"), "M22: MIDI out velocities, CC1 on vibrato steps, CC64 for a slide into an accented same note: " + seq.substring (0, 62));
    }
    {
        // M23 live override is not destructive
        Rig r; r.p.loadPreset (0, false); const auto before = r.p.getPattern (false, 0); r.p.overrides.store (mn::StepEngine::AccSet | mn::StepEngine::SlideClr); r.p.setParam (P::run, 1.f); r.run (1.0);
        bool all = true; int n = 0; for (auto& e : r.out) if (e.isNoteOn()) { ++n; if (e.getVelocity() != 127) all = false; }
        check (all && n > 6 && r.p.getPattern (false, 0) == before, "M23: live override forces accents and leaves the pattern alone");
    }
    {
        // clip export and import: the whole library there and back
        int same = 0, total = 0; juce::StringArray bad;
        for (auto& d : getPatternLibrary())
        {
            if (d.arp) continue;
            ++total;
            mn::Pattern q; const auto mf = mn::patternToMidi (d.pattern, 0, 120, d.name, 127, 90);
            juce::MemoryOutputStream os; mf.writeTo (os); juce::MemoryInputStream is (os.getData(), os.getDataSize(), false); juce::MidiFile back; back.readFrom (is);
            // same music: every onset, pitch, accent and slide, and the same loop length (the step value may differ: 1/8 notes fit a 1/16 grid)
            bool ok = mn::importMidi (back, q) && std::abs (q.length * q.stepBeats() - d.pattern.length * d.pattern.stepBeats()) < 1e-6;
            struct Ev { double at; int note; bool acc, slide, vib; };
            auto events = [] (const mn::Pattern& z) { std::vector<Ev> v; for (int i = 0; i < z.length; ++i) { const auto& t = z.steps[(size_t) i]; if (t.gate != mn::Note) continue; int j = i; while (j + 1 < z.length && z.steps[(size_t) j + 1].gate == mn::Tie) ++j;
                v.push_back ({ (i + ((i & 1) ? z.shuffle * 0.5 : 0)) * z.stepBeats(), t.note, t.accent, z.steps[(size_t) j].slide && z.steps[(size_t) ((j + 1) % z.length)].gate == mn::Note, t.vib }); } return v; };
            const auto ea = events (q), eb = events (d.pattern); ok = ok && ea.size() == eb.size();
            for (size_t i = 0; ok && i < ea.size(); ++i) ok = std::abs (ea[i].at - eb[i].at) < 0.012 && ea[i].note == eb[i].note && ea[i].acc == eb[i].acc && ea[i].slide == eb[i].slide && ea[i].vib == eb[i].vib;
            if (ok) ++same; else bad.add (d.name + " (" + d.pattern.scaleText() + " -> " + q.scaleText() + ", " + juce::String (d.pattern.length) + " -> " + juce::String (q.length) + ")");
        }
        check (same == total, "MIDI clips: " + juce::String (same) + " of " + juce::String (total) + " library patterns come back note for note");
        for (int i = 0; i < juce::jmin (8, bad.size()); ++i) std::printf ("     %s\n", bad[i].toRawUTF8());
    }
}

static void arpeggiator()
{
    std::printf ("\n-- arpeggiator\n");
    auto play = [] (const char* text, std::vector<int> chord, int over, double secs = 0.55)
    {
        Rig r; r.p.loadPreset (0, false); r.p.setParam (P::mode, 2.f); r.p.setParam (P::arpOver, (float) over); r.p.setPattern (true, 0, pat (text, true)); r.p.setParam (P::tempo, 120.f); r.run (0.05); r.clear();
        for (int n : chord) r.on (n);
        r.run (secs); return show (r.notesOn(), 4);
    };
    check (play ("1 2 3", { 55, 48, 52 }, 0) == "48 52 55 48", "M35: held keys are indexed from the lowest: C E G");
    check (play ("1 2 3", { 48, 52 }, 0) == "48 52 48 48", "M35: an index nobody holds plays note 1: C E C");
    check (play ("1 2 3", { 48, 52 }, 1) == "48 52 60 48", "v2 rule still available: the missing index continues an octave up");
    check (play ("10 9 1+++ 1-", { 36, 38, 40, 41, 43, 45, 47, 48, 50, 52 }, 0) == "52 50 72 24", "M34/M35: ten indices, octaves -1 .. +3");
    {
        Rig r; r.p.loadPreset (0, false); r.p.setParam (P::mode, 2.f); r.p.setPattern (true, 0, pat ("1 2 3 1+ 2+ 3+ 1 1", true)); r.run (0.05); r.clear();
        r.on (48); r.on (52); r.on (55); r.run (0.3); const int s1 = r.p.uiStep.load(); r.off (55); r.on (57); r.run (0.02); const int s2 = r.p.uiStep.load();
        r.off (48); r.off (52); r.off (57); r.run (0.05); const bool stopped = ! r.p.isRunning(); r.on (48); r.run (0.02); const int s3 = r.p.uiStep.load();
        check (s1 >= 2 && s2 >= s1 && stopped && s3 == 0, "M35: changing keys keeps the cursor, letting go stops, new keys start from step 1");
        r.p.setParam (P::arpLatch, 1.f); r.run (0.25); r.off (48); r.run (0.2); const bool runs = r.p.isRunning(); r.on (50); r.run (0.02);
        check (runs && r.p.uiStep.load() == 0 && r.p.getChordNotes() == std::vector<int> { 50 }, "latch: keeps playing, a new press starts a new chord from step 1");
    }
}

static void randomizer()
{
    std::printf ("\n-- randomizer\n");
    juce::Random rng (11); mn::RandomTemplate t; t.notes.fill (false); t.notes[0] = t.notes[3] = t.notes[7] = true; t.octs = { false, true, false, true, false };
    t.aNote = 0.5f; t.aSlide = 0.3f; t.aAcc = 0.6f; t.vib = false; t.aOct = 0.5f;
    mn::Pattern p; p.length = 64; int notes = 0, slides = 0, acc = 0, total = 0; bool inside = true, vibKept = true;
    for (int k = 0; k < 100; ++k) { for (auto& s : p.steps) s.vib = true; mn::randomize (p, t, rng, false); for (auto& s : p.steps) { ++total; if (s.gate == mn::Note) { ++notes; const int n = s.note % 12, o = s.note / 12 - 1; if ((n != 0 && n != 3 && n != 7) || (o != 0 && o != 2)) inside = false; } slides += s.slide; acc += s.accent; if (! s.vib) vibKept = false; } }
    check (inside, "M32: only the note names and octaves of the template are drawn");
    check (std::abs (notes / (double) total - 0.5) < 0.03 && std::abs (slides / (double) total - 0.3) < 0.03 && std::abs (acc / (double) total - 0.6) < 0.03, "M32: AMOUNT sets the density (50 / 30 / 60 %)");
    check (vibKept, "M32: a part that is not in the template is left alone");
    t.transpose (1); check (t.notes[1] && t.notes[4] && t.notes[8] && ! t.notes[0], "M33: the template transposes by a semitone");
    check (mn::RandomTemplate::fromText (t.toText()) == t, "template text round trip");
}

static std::vector<float> through (const std::function<void (float*, float*, int)>& fn, std::vector<float> x, bool right = false)
{
    std::vector<float> l = x, r = x;
    for (size_t i = 0; i + 256 <= l.size(); i += 256) fn (l.data() + i, r.data() + i, 256);
    return right ? r : l;
}

static void effects()
{
    std::printf ("\n-- insert effects and master\n");
    std::vector<float> imp (48128, 0.f); imp[0] = 1.f;
    {
        mn::Eq4 eq; eq.prepare (sr); mn::FxParams f; f.eqF[1] = std::log (1000.f / 20.f) / std::log (800.f); f.eqG[1] = 1.f;
        f.eqW[1] = std::log (1.f / 0.5f) / std::log (8.f);
        const auto y = through ([&] (float* l, float* r, int n) { eq.process (l, r, n, f); }, imp);
        auto mag = [&] (double hz) { double re = 0, im = 0, w = juce::MathConstants<double>::twoPi * hz / sr; for (size_t i = 0; i < y.size(); ++i) { re += y[i] * std::cos (w * (double) i); im += y[i] * std::sin (w * (double) i); } return 10 * std::log10 (re * re + im * im); };
        check (std::abs (mag (1000) - 24) < 0.1 && std::abs (mag (1000 * std::sqrt (2.0)) - 12) < 1.2 && std::abs (mag (1000 / std::sqrt (2.0)) - 12) < 1.2,
               "M12: EQ gain +24 dB, width 1 octave: " + juce::String (mag (1000), 1) + " dB at 1 kHz, " + juce::String (mag (707.1), 1) + " / " + juce::String (mag (1414.2), 1) + " half an octave away");
        check (std::abs (mk::eqHz (0, 0, true) - 20) < 0.01 && std::abs (mk::eqHz (3, 1, true) - 16000) < 2 && std::abs (mk::eqOct (0) - 0.5) < 1e-4 && std::abs (mk::eqOct (1) - 4) < 1e-3, "M12: ranges 20 Hz .. 16 kHz, 0.5 .. 4 octaves, every band");
    }
    {
        auto first = [&] (double beats, double bpm) { mn::StereoDelay d; d.prepare (sr); mn::FxParams f; f.dlySync = true; f.dlyBeatsL = f.dlyBeatsR = beats; f.bpm = bpm; f.dlyType = 0; f.dlyFb = 0; f.dlySpread = 0; f.dlyMix = 1.f;
            std::vector<float> x ((size_t) (sr * 9) / 256 * 256, 0.f); x[10] = 1.f; const auto y = through ([&] (float* l, float* r, int n) { d.process (l, r, n, f); }, x); size_t at = 0; for (size_t i = 0; i < y.size(); ++i) if (std::abs (y[i]) > std::abs (y[at])) at = i; return (double) at / sr; };
        const double a = first (mk::fracBeats (3, 4, 0), 120), b = first (mk::fracBeats (5, 4, 2), 120), c = first (mk::fracBeats (2, 0, 0), 60);
        check (std::abs (a - 0.375) < 0.002 && std::abs (b - 0.41667) < 0.002 && std::abs (c - 8.0) < 0.002, "M14: delay 3/16 = " + juce::String (a, 3) + " s, 5/16 triplet = " + juce::String (b, 3) + " s, two bars at 60 BPM = " + juce::String (c, 2) + " s");
        bool eq = true; for (int i = 0; i < 11; ++i) { const auto q = mk::divToFrac (i); if (std::abs (mk::fracBeats (q.num, q.den, q.mod) - mk::divBeats (i)) > 1e-9) eq = false; }
        check (eq, "the eleven delay times of v2 are exact fractions");
    }
    {
        auto energy = [&] (float esize, float ebri, float lsize, float lbri, float el, int from, int to, bool high)
        { mn::FdnReverb rv; rv.prepare (sr); mn::FxParams f; f.revPre = 0; f.revMix = 1; f.revMod = 0; f.revDecay = 0.4f; f.revESize = esize; f.revEBright = ebri; f.revSize = lsize; f.revBright = lbri; f.revEl = el;
          const auto y = through ([&] (float* l, float* r, int n) { rv.process (l, r, n, f); }, imp); double s = 0, last = 0; for (int i = from; i < to; ++i) { const double v = high ? y[(size_t) i] - last : y[(size_t) i]; last = y[(size_t) i]; s += v * v; } return s; };
        const double e0 = energy (0.5f, 1.f, 0.5f, 0.5f, 0.f, 0, 4000, true), e1 = energy (0.5f, 0.1f, 0.5f, 0.5f, 0.f, 0, 4000, true), e2 = energy (0.5f, 1.f, 0.5f, 0.05f, 0.f, 0, 1400, true);
        const double l0 = energy (0.5f, 1.f, 0.5f, 0.9f, 1.f, 12000, 40000, true), l1 = energy (0.5f, 1.f, 0.5f, 0.1f, 1.f, 12000, 40000, true), l2 = energy (0.5f, 0.1f, 0.5f, 0.9f, 1.f, 12000, 40000, true);
        check (e1 < e0 * 0.3 && l1 < l0 * 0.3 && std::abs (l2 / l0 - 1) < 0.05 && e2 > e1 * 2, "M15: early and late reflections have their own brightness");
        auto firstTap = [&] (float esize) { mn::FdnReverb rv; rv.prepare (sr); mn::FxParams f; f.revPre = 0; f.revMix = 1; f.revEl = 0; f.revESize = esize; f.revEDiff = 0; const auto y = through ([&] (float* l, float* r, int n) { rv.process (l, r, n, f); }, imp); for (size_t i = 1; i < y.size(); ++i) if (std::abs (y[i]) > 0.2f) return (double) i / sr * 1000; return 0.0; };
        check (firstTap (1.f) > firstTap (0.f) * 2.5, "M15: early SIZE moves the early reflections (" + juce::String (firstTap (0.f), 1) + " -> " + juce::String (firstTap (1.f), 1) + " ms)");
    }
    {
        mn::Chorus c; c.prepare (sr); mn::FxParams f; f.choVol = 0.f; const auto y = through ([&] (float* l, float* r, int n) { c.process (l, r, n, f); }, imp); double s = 0; for (float v : y) s += v * v;
        check (s < 1e-12 && std::abs (mk::choVolGain (0.5f) - 1) < 1e-4, "M13: chorus VOLUME goes to silence, middle is 0 dB");
    }
    check (mk::masterGain (0, true) == 0.f && std::abs (mk::masterGain (0.5f, true) - 1) < 1e-5 && std::abs (juce::Decibels::gainToDecibels (mk::masterGain (1, true)) - 12) < 0.01, "M16: VOLUME -inf .. 0 dB in the middle .. +12 dB");
    check (std::abs (mk::limThrDb (1, true) + 48) < 0.01 && std::abs (mk::limRatio (1) - 40) < 0.1 && std::abs (mk::limAttMs (0) - 0.1) < 0.01 && std::abs (mk::limRelMs (1) - 500) < 1, "M13: limiter 0 .. -48 dB, 1:1 .. 1:40, 0.1 .. 100 ms, 25 .. 500 ms");
    check (std::abs (mk::dlyCutHz (0, true) - 10) < 0.01 && std::abs (mk::dlyCutHz (1, true) - 16000) < 2 && std::abs (mk::dlyFreeS (0) - 0.01) < 1e-4 && std::abs (mk::dlyFreeS (1) - 1) < 1e-3, "M14: delay filter 10 Hz .. 16 kHz, free time 0.01 .. 1 s");
}

static void distortion()
{
    std::printf ("\n-- distortion: both series on a real 303 line\n");
    // test signal: the voice playing a squelchy note
    std::vector<float> src ((size_t) 96 * 512);
    {
        mn::VoiceParams vp; vp.res = 0.85f; vp.envMod = 0.6f; vp.decay = 0.5f; vp.tNoise = vp.tDrift = 0; mn::AcidVoice v; v.prepare (sr, 2); v.setParams (vp); mn::Decimator d; d.prepare (512); std::vector<float> o (1024);
        for (int k = 0; k < 96; ++k) { if (k % 24 == 0) v.noteOn (36 + (k / 24) * 5, k % 48 == 0, false, false); if (k % 24 == 16) v.noteOff(); v.render (o.data(), 1024); d.process (o.data(), src.data() + k * 512, 512, 2); }
    }
    const int nb = 20;
    auto analyse = [&] (int series, int model, float drive, std::array<double, nb>& band, double& even)
    {
        mn::Distortion d; d.prepare (sr, 512, 2); mn::Distortion::Params p; p.series = series; p.model = model; p.drive = drive;
        auto x = src; for (size_t i = 0; i < x.size(); i += 512) d.process (x.data() + i, 512, p);
        juce::dsp::FFT fft (13); std::vector<float> buf (16384); band.fill (1e-12);
        juce::dsp::WindowingFunction<float> w (8192, juce::dsp::WindowingFunction<float>::hann);
        for (size_t s = 0; s + 8192 <= x.size(); s += 4096) { std::fill (buf.begin(), buf.end(), 0.f); std::copy (x.begin() + (long) s, x.begin() + (long) s + 8192, buf.begin()); w.multiplyWithWindowingTable (buf.data(), 8192); fft.performFrequencyOnlyForwardTransform (buf.data());
            for (int k = 4; k < 4096; ++k) { const int b = (int) (std::log2 (k * sr / 8192 / 40.0) / std::log2 (16000.0 / 40.0) * nb); if (b >= 0 && b < nb) band[(size_t) b] += buf[(size_t) k] * buf[(size_t) k]; } }
        double tot = 0; for (double v : band) tot += v; for (double& v : band) v = 10 * std::log10 (v / tot);
        mn::Distortion d2; d2.prepare (sr, 512, 2); std::vector<float> t ((size_t) 48 * 512); for (size_t i = 0; i < t.size(); ++i) t[i] = 0.3f * (float) std::sin (juce::MathConstants<double>::twoPi * 200.0 * (double) i / sr);
        for (size_t i = 0; i < t.size(); i += 512) d2.process (t.data() + i, 512, p);
        even = 20 * std::log10 ((tone (t, 400, 4096) + 1e-9) / (tone (t, 200, 4096) + 1e-9));
        bool fin = true; for (float v : x) if (! std::isfinite (v)) fin = false; return fin;
    };
    std::array<double, nb> B[2][19]; double E[2][19]; bool finite = true;
    for (int s = 0; s < 2; ++s) for (int m = 0; m < 19; ++m) finite = analyse (s, m, 0.45f, B[s][m], E[s][m]) && finite;
    check (finite, "38 models are finite");
    auto dist = [&] (int s1, int a, int s2, int b) { double d = 0; for (int i = 0; i < nb; ++i) { const double x = juce::jmax (-45.0, B[s1][a][(size_t) i]) - juce::jmax (-45.0, B[s2][b][(size_t) i]); d += x * x; } return std::sqrt (d / nb); };
    double closest = 99; int ca = 0, cb = 0;
    for (int a = 0; a < 19; ++a) for (int b = a + 1; b < 19; ++b) { const double d = dist (1, a, 1, b) + std::abs (E[1][a] - E[1][b]) * 0.05; if (d < closest) { closest = d; ca = a; cb = b; } }
    check (closest > 0.8, "ACID DRIVE: no two models sound alike; closest pair " + mk::acidNames()[ca] + " / " + mk::acidNames()[cb] + " (" + juce::String (closest, 1) + " dB)");
    auto band = [&] (int m, int lo, int hi) { double s = 0; for (int i = lo; i < hi; ++i) s += std::pow (10.0, B[1][m][(size_t) i] / 10); return 10 * std::log10 (s); };
    enum { Pure, Bias, LowB, Cut1, Cut2, Mid, Tilt, Whistle, Fuzzy, OClean, OBias, OCut1, OCut2, OTilt1, OTilt2, OCol, ODirty, RClean, RCut };
    check (band (LowB, 0, 6) > band (Pure, 0, 6) + 0.4 && band (Cut1, 0, 6) < band (Pure, 0, 6) - 3 && band (Cut2, 0, 6) < band (Cut1, 0, 6) - 3, "low boost > pure > low cut I > low cut II in the bass (" + juce::String (band (LowB, 0, 6), 1) + " " + juce::String (band (Pure, 0, 6), 1) + " " + juce::String (band (Cut1, 0, 6), 1) + " " + juce::String (band (Cut2, 0, 6), 1) + " dB)");
    check (E[1][Bias] > E[1][Pure] + 15 && E[1][OBias] > E[1][OClean] + 3, "bias adds even harmonics (2nd: " + juce::String (juce::roundToInt (E[1][Pure])) + " -> " + juce::String (juce::roundToInt (E[1][Bias])) + " dB)");
    check (band (Tilt, 13, 20) > band (Pure, 13, 20) + 2 && band (OTilt2, 13, 20) > band (OTilt1, 13, 20) + 1, "tilt brings up the top, II more than I");
    check (band (Whistle, 13, 15) > band (Pure, 13, 15) + 6, "whistle: a peak around 2.4 kHz (+" + juce::String (band (Whistle, 13, 15) - band (Pure, 13, 15), 1) + " dB)");
    check (band (Mid, 8, 11) > band (Pure, 8, 11) + 2, "mid punch: more around 650 Hz (+" + juce::String (band (Mid, 8, 11) - band (Pure, 8, 11), 1) + " dB)");
    std::printf ("     nearest PEDALS model for each ACID DRIVE model:\n");
    for (int a = 0; a < 19; ++a) { int best = 0; for (int b = 1; b < 19; ++b) if (dist (1, a, 0, b) < dist (1, a, 0, best)) best = b; std::printf ("       %-20s %-16s %4.1f dB apart\n", mk::acidNames()[a].toRawUTF8(), mk::distNames()[best].toRawUTF8(), dist (1, a, 0, best)); }
}

static void controllers()
{
    std::printf ("\n-- MIDI learn, settings, quality\n");
    Rig r; r.p.loadPreset (0, false); r.p.setParam (P::mode, 0.f);
    const int cut = r.p.parameter (P::cutoff)->getParameterIndex(), res = r.p.parameter (P::res)->getParameterIndex();
    const float before = r.p.param (P::cutoff);
    r.p.startLearn (cut); r.cc (74, 100); r.run (0.01);
    check (r.p.learnedCC.load() == 74 && r.p.param (P::cutoff) == before, "M55: LEARN shows the moved controller (#74) and changes nothing yet");
    r.p.setCC (cut, 74); r.p.stopLearn(); r.cc (74, 127); r.run (0.01); const float hi = r.p.param (P::cutoff); r.cc (74, 0); r.run (0.01);
    check (hi > 0.999f && r.p.param (P::cutoff) < 0.001f, "M55: the linked controller moves the knob");
    r.p.setCC (res, 1); r.cc (1, 64); r.run (0.01); check (std::abs (r.p.param (P::res) - 64 / 127.f) < 0.001f, "the mod wheel can be learned too");
    const auto map = r.p.ccMapText(); juce::MemoryBlock mb; r.p.getStateInformation (mb); r.p.setCcMap ({}); const bool cleared = r.p.getCC (cut) < 0;
    Rig q; q.p.setStateInformation (mb.getData(), (int) mb.getSize());
    check (cleared && q.p.ccMapText() == map && q.p.getCC (cut) == 74, "M56: the controller map is saved with the project: " + map);
    q.p.setCcMap ("cutoff=20\nres=21"); check (q.p.ccMapText() == "cutoff=20,res=21", "M56: a map can be loaded from text");
    {
        // what a host does: any value for every parameter, save, other values, restore; every parameter must report the saved value again
        Rig a; juce::Random rnd (303); juce::StringArray bad; auto shake = [&] { for (auto* x : a.p.getParameters()) x->setValueNotifyingHost (rnd.nextFloat()); };
        for (int round = 0; round < 40; ++round)
        {
            shake(); std::vector<float> want; for (auto* x : a.p.getParameters()) { auto* rp = dynamic_cast<juce::RangedAudioParameter*> (x); want.push_back (rp->convertTo0to1 (rp->convertFrom0to1 (rp->getValue()))); }
            juce::MemoryBlock saved; a.p.getStateInformation (saved); shake(); a.p.setStateInformation (saved.getData(), (int) saved.getSize());
            for (int i = 0; i < (int) want.size(); ++i) if (std::abs (a.p.getParameters()[i]->getValue() - want[(size_t) i]) > 1.0e-3f) bad.addIfNotAlreadyThere (a.p.getParameters()[i]->getName (40));
        }
        check (bad.isEmpty(), "40 random projects: every parameter reports exactly the saved value to the host " + bad.joinIntoString (", "));
    }
    {
        Rig a; a.p.loadPreset (0, false); a.p.setParam (P::run, 1.f); a.run (0.5); bool ok = true; double base = 0; juce::String lv;
        for (int ql : { 1, 0, 2, 3 }) { a.p.qualityLive.store (ql); a.run (0.1); a.clear(); a.run (2.0); const double v = a.rms(); if (ql == 1) base = v; if (std::abs (20 * std::log10 (v / base)) > 1.0) ok = false; for (float x : a.audio) if (! std::isfinite (x)) ok = false; lv << MenekseProcessor::qualityNames()[ql] << " " << juce::String (20 * std::log10 (v / base), 2) << " dB  "; }
        check (ok, "M56: quality levels switch while playing at the same loudness: " + lv);
        // aliasing: energy between the harmonics of a high, distorted note
        auto alias = [] (int ql) { Rig b; b.p.qualityLive.store (ql); b.p.setParam (P::mode, 0.f); for (auto* id : { P::tDrift, P::tNoise, P::envMod, P::accent }) b.p.setParam (id, 0.f); b.p.setParam (P::cutoff, 1.f); b.p.setParam (P::drive, 0.8f); b.p.setParam (P::limOn, 0.f); b.p.setParam (P::distModel, 3.f);
            b.on (93); b.run (1.4); std::vector<float> x (b.audio.begin() + 9600, b.audio.end()); const double f0 = 1760.0; double in = 0, out = 0; for (double f = 300; f < 12000; f += 37) { const double h = std::abs (f / f0 - std::round (f / f0)) * f0; const double m = tone (x, f); if (h > 60) out += m * m; } for (int k = 1; k < 7; ++k) { const double m = tone (x, f0 * k); in += m * m; } return 10 * std::log10 (out / in); };
        const double a0 = alias (0), a1 = alias (1), a2 = alias (2);
        check (a1 < a0 - 3 && a2 < a1 - 1, "higher quality = less aliasing on a driven A6: " + juce::String (juce::roundToInt (a0)) + " / " + juce::String (juce::roundToInt (a1)) + " / " + juce::String (juce::roundToInt (a2)) + " dB");
    }
}

static void presets (const juce::File& dir)
{
    std::printf ("\n-- presets, tags, files\n");
    Rig r; auto& p = r.p; auto& st = p.store;
    int total = 0; for (int k = 0; k < numKinds; ++k) { std::printf ("     %-12s %3d\n", kindName ((Kind) k), (int) st.entries ((Kind) k).size()); total += (int) st.entries ((Kind) k).size(); }
    std::printf ("     total        %d\n", total);
    check (getPresetErrors().isEmpty(), "every key in the preset texts is known" + (getPresetErrors().isEmpty() ? juce::String() : ": " + getPresetErrors()[0]));
    {
        bool ok = true; juce::String bad;
        for (auto k : { Kind::Calibration, Kind::Reverb, Kind::Eq, Kind::Delay, Kind::Chorus, Kind::Limiter })
            for (auto& e : st.entries (k))
            {
                p.loadPreset (20, false); std::map<juce::String, float> was; for (auto* q : p.getParameters()) if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (q)) was[rp->paramID] = rp->getValue();
                auto copy = e; p.load (copy);
                for (auto* q : p.getParameters()) if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (q)) if (! unitHasParam (k, rp->paramID) && std::abs (rp->getValue() - was[rp->paramID]) > 1e-6f) { ok = false; bad = e.name + " touched " + rp->paramID; }
                if (p.unitName (k) != e.name) { ok = false; bad = e.name + " shows " + p.unitName (k); }
            }
        check (ok, "M37: unit presets change their own unit only " + bad);
        p.setParam (P::revMix, 0.77f); check (p.unitName (Kind::Reverb) == "- Custom -", "M38: a changed effect shows - Custom -");
    }
    {
        p.loadPreset (30, false); p.setParam (P::cutoff, 0.123f); p.randomTemplate.aNote = 0.42f; auto e = p.getPattern (false, 9); e.steps[2].vib = true; e.length = 20; p.setPattern (false, 9, e); p.setPatternName (false, 9, "Mine");
        const bool saved = p.saveAs (Kind::Scene, "My Scene", { "Style/Minimal", "For/Bass" }, "me", "a test"); p.loadPreset (0, false);
        const auto* s = st.find (Kind::Scene, "My Scene"); const bool loaded = s != nullptr && p.load (PresetStore::Entry (*s));
        check (saved && loaded && std::abs (p.param (P::cutoff) - 0.123f) < 1e-5f && p.getPattern (false, 9) == e && p.getPatternName (false, 9) == "Mine" && std::abs (p.randomTemplate.aNote - 0.42f) < 0.006f && s->author == "me" && s->tags.contains ("For/Bass"),
               "M37: a scene keeps sound, 48 + 48 patterns, randomizer template, tags, author");
        bool all = true; for (auto k : { Kind::Synth, Kind::Calibration, Kind::Reverb, Kind::Eq, Kind::Delay, Kind::Chorus, Kind::Limiter, Kind::SeqPattern, Kind::Random }) { if (! p.saveAs (k, "U " + juce::String (kindName (k)), {}, {}, {})) all = false; const auto* x = st.find (k, "U " + juce::String (kindName (k))); if (x == nullptr || ! p.load (PresetStore::Entry (*x))) all = false; }
        check (all, "M37: every kind of preset can be saved and loaded");
    }
    {
        st.addTag (Kind::Scene, "Style", "My Style"); st.addGroup (Kind::Scene, "Set List"); st.addTag (Kind::Scene, "Set List", "Friday");
        auto f = PresetStore::Entry (*st.find (Kind::Scene, "Hypno Loop")); auto t = f.tags; t.add ("Set List/Friday"); st.setTags (f, t);
        const bool tagged = st.find (Kind::Scene, "Hypno Loop")->tags.contains ("Set List/Friday");
        st.renameTag (Kind::Scene, "Set List", "Friday", "Saturday"); const bool renamed = st.find (Kind::Scene, "Hypno Loop")->tags.contains ("Set List/Saturday") && ! st.find (Kind::Scene, "Hypno Loop")->tags.contains ("Set List/Friday");
        PresetStore again; const bool persisted = again.find (Kind::Scene, "Hypno Loop")->tags.contains ("Set List/Saturday");
        st.moveTag (Kind::Scene, "Set List", "Saturday", "Style"); const bool moved = st.find (Kind::Scene, "Hypno Loop")->tags.contains ("Style/Saturday"); const bool gone = st.removeGroup (Kind::Scene, "Set List");
        st.removeTag (Kind::Scene, "Style", "Saturday"); const bool removed = ! st.find (Kind::Scene, "Hypno Loop")->tags.contains ("Style/Saturday");
        check (tagged && renamed && persisted && moved && gone && removed, "M52-M54: own tags and groups: add, rename, move, remove, also on factory presets");
        st.setFavorite (f, true); PresetStore b; check (b.isFavorite (f), "M50: favourites are shared by all instances"); st.setFavorite (f, false);
    }
    {
        const auto* e = st.find (Kind::Scene, "My Scene"); const auto copy = dir.getChildFile ("Shared.menekse"); e->file.copyFileTo (copy); juce::StringArray bad; const int n = st.importFiles ({ copy.getFullPathName(), dir.getChildFile ("nope.mnk").getFullPathName() }, bad);
        check (n == 1 && bad.size() == 1 && st.find (Kind::Scene, "Shared") != nullptr, "M52: dropped preset files are imported, broken ones are reported");
        const bool ren = st.rename (PresetStore::Entry (*st.find (Kind::Scene, "Shared")), "Shared 2"); check (ren && st.find (Kind::Scene, "Shared") == nullptr && st.find (Kind::Scene, "Shared 2") != nullptr, "M46: rename");
        juce::String msg; const auto mid = mn::exportPatternToMidi (pat ("C2a D2s F2 - G2 ~ C3v -"), 0, 120, dir, "clip"); const bool ok = p.importPatternFile (mid, false, 20, msg);
        check (ok && mn::stepsToText (p.getPattern (false, 20), false).startsWith ("C2a D2s F2 - G2 ~ C3v -"), "a MIDI clip becomes a pattern: " + mn::stepsToText (p.getPattern (false, 20), false));
        const auto nat = p.exportPatternFile (false, 20); check (p.importPatternFile (nat, false, 21, msg) && p.getPattern (false, 21) == p.getPattern (false, 20), "M28: native pattern files go out and in"); check (! p.importPatternFile (nat, true, 0, msg) && msg.isNotEmpty(), "M36: a sequencer pattern is refused by the arpeggiator");
    }
    {
        MenekseProcessor::useDefaultState = true; p.loadPreset (40, false); p.setParam (P::cutoff, 0.222f); p.qualityLive.store (2); p.saveAsDefault(); MenekseProcessor fresh; const bool ok = std::abs (fresh.param (P::cutoff) - 0.222f) < 1e-5f && fresh.qualityLive.load() == 2;
        MenekseProcessor::defaultStateFile().deleteFile(); MenekseProcessor plain; check (ok && std::abs (plain.param (P::cutoff) - 0.222f) > 0.01f, "M57: save current as default, restore factory"); MenekseProcessor::useDefaultState = false;
    }
}

// What a SCENE and what a SYNTHESIS preset may touch (M5, M37) and that a line from the DAW plays through a change of sound (M17, M22).
struct Programs : juce::AudioProcessorListener
{
    explicit Programs (MenekseProcessor& x) : p (x) { p.addListener (this); told = p.getCurrentProgram(); } ~Programs() override { p.removeListener (this); }
    void audioProcessorParameterChanged (juce::AudioProcessor*, int, float) override {}
    void audioProcessorChanged (juce::AudioProcessor*, const ChangeDetails& d) override { if (d.programChanged) { told = p.getCurrentProgram(); ++times; } }
    MenekseProcessor& p; int told = 0, times = 0;
};

static void scope()
{
    std::printf ("\n-- SCENE and SYNTHESIS: what a preset changes\n");
    {
        auto& all = getFactoryPresets(); std::vector<int> used (19); int later = 0, drives = 0; for (size_t i = (size_t) MenekseProcessor::programsOfV2; i < all.size(); ++i) { ++later; float series = 0, model = 0; for (auto& [id, v] : all[i].values) { if (id == P::distSeries) series = v; if (id == P::distModel) model = v; } if (series > 0.5f) { ++drives; ++used[(size_t) model]; } }
        check (drives == later && std::count (used.begin(), used.end(), 0) == 0, "scenes of version 3: " + juce::String (later) + ", all with an ACID DRIVE model, all 19 models in use");
    }
    auto rest = [] (MenekseProcessor& p)                                        // everything that is not sound
    {
        juce::String s; for (auto* q : p.getParameters()) if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (q)) if (! isSoundParam (rp->paramID)) s << rp->paramID << "=" << juce::String (rp->paramID == juce::String (P::master) ? juce::Decibels::gainToDecibels (mk::masterGain (p.param (P::master), p.wideRanges())) : rp->getValue(), 3) << " ";
        for (bool arp : { false, true }) for (int i = 0; i < mn::numSlots; ++i) s << p.getPatternName (arp, i) << ":" << mn::patternToText (p.getPattern (arp, i), arp) << "\n";
        return s << p.randomTemplate.toText() << (int) p.hostLink.load() << (int) p.followPattern.load() << p.bendRange.load() << p.accentVelocity.load() << p.velAccent.load() << p.velNormal.load() << (int) p.midiOutEnabled.load() << p.ccMapText() << p.getCurrentPresetName() << p.getCurrentProgram();
    };
    auto sound = [] (MenekseProcessor& p) { std::vector<float> v; for (auto* q : p.getParameters()) if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (q)) if (isSoundParam (rp->paramID)) v.push_back (rp->getValue()); return v; };
    const char* const modes[] { "EXT", "SEQ", "ARP" };
    Rig r; auto& p = r.p; const auto synths = p.store.entries (Kind::Synth), scenes = p.store.entries (Kind::Scene); juce::StringArray bad;
    auto own = [&] (int mode)                                                   // a session of one's own: nothing in it comes from a factory scene
    {
        p.loadPreset (0, false); p.setParam (P::mode, (float) mode); p.setParam (P::tempo, 133.f); p.setParam (P::transpose, 3.f); p.setParam (P::master, 0.41f); p.setParam (P::arpLatch, 1.f); p.setParam (P::pattern, 5.f);
        p.setPattern (false, 5, mn::parsePattern ("C3a - G2s A#2 D3 - F2 -", false)); p.setPatternName (false, 5, "My line"); p.setPattern (true, 5, mn::parsePattern ("1 3 2+ -", true)); p.randomTemplate.aNote = 0.3f; p.bendRange.store (7); p.setCcMap ("cutoff=20");
    };
    for (int mode = 0; mode < 3; ++mode) { own (mode); const auto before = rest (p); for (auto& e : synths) { p.load (e); if (rest (p) != before) bad.addIfNotAlreadyThere (juce::String (modes[mode]) + "/" + e.name); } }
    check (bad.isEmpty(), "M5: " + juce::String ((int) synths.size()) + " SYNTHESIS presets in EXT, SEQ and ARP: mode, patterns, tempo, volume, randomizer stay " + bad.joinIntoString (" ").substring (0, 60));
    bad.clear(); for (size_t i = 0; i < synths.size(); ++i) { p.load (scenes[i]); const auto a = sound (p); own (0); p.load (synths[i]); if (sound (p) != a) bad.add (synths[i].name); }
    check (bad.isEmpty(), "M37: a SYNTHESIS preset is the whole sound of its scene: knobs, calibration, distortion, effects " + bad.joinIntoString (" ").substring (0, 60));
    {
        own (0); p.setParam (P::cutoff, 0.234f); p.saveAs (Kind::Synth, "Scope Sound", {}, "me", ""); p.loadPreset (60, false); p.setParam (P::cutoff, 0.345f); p.saveAs (Kind::Scene, "Scope Scene", {}, "me", "");       // that scene is in SEQ
        own (0); const auto before = rest (p); p.load (PresetStore::Entry (*p.store.find (Kind::Synth, "Scope Sound"))); const bool a = rest (p) == before && std::abs (p.param (P::cutoff) - 0.234f) < 1e-5f;
        p.loadUserPreset (p.store.find (Kind::Scene, "Scope Scene")->file, true); const bool b = rest (p) == before && std::abs (p.param (P::cutoff) - 0.345f) < 1e-5f; p.init (Kind::Synth); const bool c = rest (p) == before; p.load (synths[30]); p.reload (Kind::Synth); const bool d = rest (p) == before;
        p.load (PresetStore::Entry (*p.store.find (Kind::Scene, "Scope Scene"))); check (a && b && c && d, "own SYNTHESIS presets, Init and Reload leave the session alone too"); check ((int) p.param (P::mode) == 1 && p.getPatternName (false, 0) == p.store.find (Kind::Scene, scenes[60].name)->name, "M37: an own scene brings the play mode and the patterns it was saved with");
    }
    {
        bad.clear(); for (size_t i = 0; i < scenes.size(); ++i) { own (0); p.load (scenes[i]); if ((int) p.param (P::mode) != getFactoryPresets()[i].mode || p.getPatternName (false, 5) == "My line" || p.getPatternName (true, 5) == "My line" || ! (p.randomTemplate == mn::RandomTemplate())) bad.add (scenes[i].name); }
        check (bad.isEmpty(), "M5 / M37: " + juce::String ((int) scenes.size()) + " SCENES set the play mode, both pattern banks and the randomizer template " + bad.joinIntoString (" ").substring (0, 60));
    }
    // ---- the DAW plays its own line in EXT while the sounds change
    {
        const int line[] { 45, 48, 52, 57, 55, 52, 48, 43 }; own (0); r.host.playing = true; r.run (0.2); r.clear(); std::vector<int> want; int cut = 0; double quietest = 1.0; size_t at = 0;
        for (int k = 0; k < 64; ++k)
        {
            const int n = line[k % 8]; r.on (n); want.push_back (n); r.run (0.08); p.load (synths[at]); at = (at + 11) % synths.size(); r.run (0.005); if (! p.uiGate.load()) ++cut;      // changed in the middle of a held note
            r.audio.clear(); r.run (0.06); quietest = juce::jmin (quietest, r.rms()); r.off (n); r.run (0.04);
        }
        check (r.notesOn() == want && p.uiStep.load() < 0, "EXT, DAW running: 64 sound changes, the DAW's notes pass through unchanged, the sequencer stays silent (" + juce::String ((int) want.size()) + " notes)");
        check (cut == 0 && quietest > 0.004, "EXT: a held note keeps sounding through the change (quietest " + juce::String (quietest, 3) + ")"); r.host.playing = false;
    }
    {
        auto play = [&] (bool change) { Rig q; q.p.loadPreset (40, false); q.p.setPattern (false, 0, mn::parsePattern ("C3a - G2s A#2 D3 - F2 - C2 C2 D#2a -", false)); q.host.playing = true; for (int k = 0; k < 24; ++k) { if (change) q.p.load (synths[(size_t) (k * 7 + 3) % synths.size()]); q.run (0.21); } juce::String s; for (auto& e : q.out) s << e.getDescription() << juce::roundToInt (e.getTimeStamp() * 1000.0) << ";"; return s; };
        const auto plain = play (false); check (plain.length() > 1000 && play (true) == plain, "SEQ: the own pattern runs on to the millisecond while the sounds change");
    }
    // ---- the program number the host holds is always the one the plug-in has: sending it back may not load anything
    {
        Rig q; Programs host (q.p); auto& x = q.p; juce::StringArray wrong; auto echo = [&] (const char* what) { const auto before = rest (x); const auto s = sound (x); if (host.told != x.getCurrentProgram()) wrong.add (what); if (host.told != x.getCurrentProgram()) x.setCurrentProgram (host.told); if (rest (x) != before || sound (x) != s) wrong.add (juce::String (what) + " (reloaded)"); };
        x.load (scenes[5]); x.setParam (P::mode, 0.f); echo ("scene"); const int n = host.times; x.load (synths[20]); echo ("synthesis"); const bool silent = host.times == n; juce::MemoryBlock before; x.getStateInformation (before); x.load (scenes[9]); x.restore (before); echo ("cancel"); const bool ext = (int) x.param (P::mode) == 0;
        x.load (scenes[7]); x.load (PresetStore::Entry (*x.store.find (Kind::Scene, "Scope Scene"))); echo ("own scene"); x.load (scenes[7]); x.saveAs (Kind::Scene, "Scope Scene 2", {}, "", ""); echo ("save scene");
        check (wrong.isEmpty() && ext, "the host's program number follows scene, CANCEL, own scene and save " + wrong.joinIntoString (", ")); check (silent, "a SYNTHESIS preset is not announced as a new program");
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File dir (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
    dir.getChildFile ("userdata").deleteRecursively(); dir.createDirectory();
    MenekseProcessor::useDefaultState = false; PresetStore::setDataDirForTests (dir.getChildFile ("userdata"));
    const juce::String only = argc > 2 ? argv[2] : "";
    auto want = [&] (const char* n) { return only.isEmpty() || only == n; };
    if (want ("voice")) voice();
    if (want ("seq")) sequencer();
    if (want ("arp")) arpeggiator();
    if (want ("random")) randomizer();
    if (want ("fx")) effects();
    if (want ("dist")) distortion();
    if (want ("midi")) controllers();
    if (want ("presets")) presets (dir);
    if (want ("scope")) scope();
    std::printf ("\n%d failures\n", failures);
    return failures == 0 ? 0 : 1;
}
