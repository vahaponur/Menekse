#pragma once
#include <JuceHeader.h>

namespace mn
{
inline constexpr int maxSteps = 64;
inline constexpr int numSlots = 48;           // 4 banks x 12 patterns
inline constexpr int noteRange = 59;          // step notes 0..59 = MIDI 24 (C1) .. 83 (B5): twelve note names x octaves -1 .. +3
inline constexpr int noteBase = 24;
inline constexpr int maxArpIndex = 10;
inline constexpr int minOct = -1, maxOct = 3, numOcts = 5;

enum Gate : uint8_t { Rest = 0, Note = 1, Tie = 2 };

// One step. In a sequencer pattern `note` is the pitch (0..59; note / 12 - 1 is the octave row, note % 12 the note
// name). In an arpeggiator pattern it is the pitch index into the held chord (1..10) and `oct` shifts it by octaves.
// A rest keeps its octave and attributes, like a silenced step on the hardware.
struct Step
{
    int8_t note = 12;
    int8_t oct = 0;
    uint8_t gate = Rest;
    bool accent = false, slide = false, vib = false;
    bool operator== (const Step& o) const       // the note name of a silent step and the pitch of a tie mean nothing
    {
        return oct == o.oct && gate == o.gate && accent == o.accent && slide == o.slide && vib == o.vib
            && (gate == Note ? note == o.note : (gate == Tie || note / 12 == o.note / 12));
    }

    int octave (bool arp) const { return arp ? oct : note / 12 - 1; }
    void setOctave (int o, bool arp) { o = juce::jlimit (minOct, maxOct, o); if (arp) oct = (int8_t) o; else note = (int8_t) ((o + 1) * 12 + note % 12); }
    int name() const { return note % 12; }
    void setName (int n) { note = (int8_t) (note / 12 * 12 + n); }
};

// ---- duration of one step: note value 1/64 .. 1/1, full / dotted / triplet -------------------------------
inline const juce::StringArray& scaleValues() { static juce::StringArray a { "1/64", "1/32", "1/16", "1/8", "1/4", "1/2", "1/1" }; return a; }
inline const juce::StringArray& scaleMods()   { static juce::StringArray a { "Full", "Dot", "Triplet" }; return a; }
inline double scaleBeats (int value, int mod) { return std::ldexp (0.0625, juce::jlimit (0, 6, value)) * (mod == 1 ? 1.5 : (mod == 2 ? 2.0 / 3.0 : 1.0)); }

struct Pattern
{
    std::array<Step, maxSteps> steps {};
    int length = 16;
    int scale = 2, mod = 0;   // step duration: scaleValues()[scale], scaleMods()[mod]
    float shuffle = 0.f;      // 0..1 -> odd steps delayed by up to half a step
    float gate = 0.5f;        // step length: fraction of the step the note sounds
    bool operator== (const Pattern& o) const
    {
        if (length != o.length || scale != o.scale || mod != o.mod || std::abs (shuffle - o.shuffle) > 0.006f || std::abs (gate - o.gate) > 0.006f) return false;
        for (int i = 0; i < length; ++i) if (! (steps[(size_t) i] == o.steps[(size_t) i])) return false;
        return true;
    }
    bool isEmpty() const { for (int i = 0; i < length; ++i) if (steps[(size_t) i].gate != Rest) return false; return true; }
    double stepBeats() const { return scaleBeats (scale, mod); }
    juce::String scaleText() const { return scaleValues()[scale] + (mod == 1 ? "D" : (mod == 2 ? "T" : "")); }
    bool setScaleText (const juce::String& t)
    {
        const int m = t.endsWithChar ('D') ? 1 : (t.endsWithChar ('T') ? 2 : 0);
        const int v = scaleValues().indexOf (m ? t.dropLastCharacters (1) : t);
        if (v < 0) return false;
        scale = v; mod = m; return true;
    }
};

struct Bank
{
    std::array<Pattern, numSlots> seq {}, arp {};
};

inline const char* const noteNames[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
inline juce::String stepNoteName (int n) { const int m = noteBase + n; return juce::String (noteNames[m % 12]) + juce::String (m / 12 - 1); }
inline juce::String slotName (int slot) { return juce::String::charToString ((juce::juce_wchar) ('A' + slot / 12)) + juce::String (slot % 12 + 1); }

// ---- text notation -------------------------------------------------------------------------------
// Sequencer: one token per step.  "C2" note, flags a=accent s=slide v=vibrato ("D#2as"), "-" rest, "~" tie.
// Arpeggiator: "1a 2 3s 4+ 2- -"  digit(s) = chord index, +/- octave (++ = two up), flags a s v, "-" rest.
// A rest that carries something says so: "-as" (attributes), "-^3" (octave row, 0 = -1 .. 4 = +3).
inline void parseSteps (Pattern& p, const juce::String& text, bool arp)
{
    auto toks = juce::StringArray::fromTokens (text, " \t\n", "");
    toks.removeEmptyStrings();
    p.length = juce::jlimit (1, maxSteps, toks.size());
    for (auto& s : p.steps) { s = {}; if (arp) s.note = 0; }
    int lastNote = 12;
    for (int i = 0; i < juce::jmin (toks.size(), maxSteps); ++i)
    {
        const auto t = toks[i];
        auto& s = p.steps[(size_t) i];
        auto flagsFrom = [&s] (const juce::String& f) { s.accent = f.containsChar ('a'); s.slide = f.containsChar ('s'); s.vib = f.containsChar ('v'); };
        if (t.startsWithChar ('-'))
        {
            s.gate = Rest; s.note = (int8_t) (arp ? 0 : 12 + lastNote % 12);
            const int hat = t.indexOfChar ('^');
            if (hat >= 0) s.setOctave (t[hat + 1] - '0' - 1, arp);
            flagsFrom (t);
            continue;
        }
        if (arp)
        {
            s.note = 0;
            if (! juce::CharacterFunctions::isDigit (t[0])) continue;
            s.note = (int8_t) juce::jlimit (1, maxArpIndex, t.initialSectionContainingOnly ("0123456789").getIntValue());
            s.gate = Note;
            int oct = 0; for (int c = 1; c < t.length(); ++c) { if (t[c] == '+') ++oct; else if (t[c] == '-') --oct; }
            s.oct = (int8_t) juce::jlimit (minOct, maxOct, oct);
            flagsFrom (t);
            continue;
        }
        if (t.startsWithChar ('~')) { s.gate = Tie; s.note = (int8_t) lastNote; flagsFrom (t.substring (1)); continue; }
        const juce::String letters ("C D EF G A B");
        int pc = letters.indexOfChar (t[0]), idx = 1;
        if (pc < 0) { s.gate = Rest; s.note = (int8_t) lastNote; continue; }
        if (t[idx] == '#') { ++pc; ++idx; }
        const int octave = t[idx] - '0'; ++idx;
        int n = (octave + 1) * 12 + pc - noteBase;
        while (n < 0) n += 12;
        while (n > noteRange) n -= 12;
        s.note = (int8_t) n; s.gate = Note; lastNote = s.note;
        flagsFrom (t.substring (idx));
    }
}

inline juce::String stepsToText (const Pattern& p, bool arp)
{
    juce::StringArray out;
    for (int i = 0; i < p.length; ++i)
    {
        const auto& s = p.steps[(size_t) i];
        juce::String t;
        if (s.gate == Rest || (arp && s.note <= 0))
        {
            t = "-";
            if (s.octave (arp) != 0) t << "^" << (s.octave (arp) + 1);
        }
        else if (arp)
        {
            t << (int) s.note;
            if (s.oct > 0) t << juce::String::repeatedString ("+", s.oct); else if (s.oct < 0) t << "-";
        }
        else if (s.gate == Tie) t = "~";
        else t = stepNoteName (s.note);
        if (s.accent) t << "a";
        if (s.slide) t << "s";
        if (s.vib) t << "v";
        out.add (t);
    }
    return out.joinIntoString (" ");
}

// "sc=1/16T sh=0.2 g=0.5 ; C2 C2a ..."   (the part before ';' is optional)
inline Pattern parsePattern (const juce::String& text, bool arp)
{
    Pattern p;
    juce::String steps = text;
    if (text.containsChar (';'))
    {
        steps = text.fromFirstOccurrenceOf (";", false, false);
        for (auto& tok : juce::StringArray::fromTokens (text.upToFirstOccurrenceOf (";", false, false), " ", ""))
        {
            const auto key = tok.upToFirstOccurrenceOf ("=", false, false), val = tok.fromFirstOccurrenceOf ("=", false, false);
            if (key == "sc") p.setScaleText (val);
            else if (key == "sh") p.shuffle = juce::jlimit (0.f, 1.f, val.getFloatValue());
            else if (key == "g") p.gate = juce::jlimit (0.05f, 1.f, val.getFloatValue());
        }
    }
    parseSteps (p, steps, arp);
    return p;
}

inline juce::String patternToText (const Pattern& p, bool arp)
{
    return "sc=" + p.scaleText() + " sh=" + juce::String (p.shuffle, 2) + " g=" + juce::String (p.gate, 2) + " ; " + stepsToText (p, arp);
}

// ---- randomizer -----------------------------------------------------------------------------------
// A template says which note names, octaves and attributes take part; the amounts say how dense each part gets.
// Anything that is not part of the template stays as it is in the pattern.
struct RandomTemplate
{
    std::array<bool, 12> notes { true, false, true, true, false, true, false, true, true, false, true, false };   // C minor
    std::array<bool, numOcts> octs { false, true, true, false, false };                                         // -1, 0, +1, +2, +3
    bool slide = true, accent = true, vib = false, tie = false;
    float aNote = 0.75f, aSlide = 0.25f, aAcc = 0.3f, aVib = 0.2f, aOct = 0.3f;
    bool operator== (const RandomTemplate& o) const
    {
        auto eq = [] (float a, float b) { return std::abs (a - b) < 0.006f; };
        return notes == o.notes && octs == o.octs && slide == o.slide && accent == o.accent && vib == o.vib && tie == o.tie
            && eq (aNote, o.aNote) && eq (aSlide, o.aSlide) && eq (aAcc, o.aAcc) && eq (aVib, o.aVib) && eq (aOct, o.aOct);
    }
    bool sameAs (RandomTemplate o) const        // the amount of a part that is switched off does not matter
    {
        if (! o.vib && ! vib) o.aVib = aVib;
        if (! o.slide && ! slide) o.aSlide = aSlide;
        if (! o.accent && ! accent) o.aAcc = aAcc;
        return o == *this;
    }
    void transpose (int dir) { auto n = notes; for (int i = 0; i < 12; ++i) notes[(size_t) ((i + dir + 12) % 12)] = n[(size_t) i]; }

    juce::String toText() const
    {
        juce::String t ("n=");
        for (bool b : notes) t << (b ? "1" : "0");
        t << " o="; for (bool b : octs) t << (b ? "1" : "0");
        t << " f=" << (slide ? "s" : "") << (accent ? "a" : "") << (vib ? "v" : "") << (tie ? "t" : "");
        t << " a=" << juce::String (aNote, 2) << "," << juce::String (aSlide, 2) << "," << juce::String (aAcc, 2) << "," << juce::String (aVib, 2) << "," << juce::String (aOct, 2);
        return t;
    }
    static RandomTemplate fromText (const juce::String& text)
    {
        RandomTemplate r;
        for (auto& tok : juce::StringArray::fromTokens (text, " ", ""))
        {
            const auto key = tok.upToFirstOccurrenceOf ("=", false, false), v = tok.fromFirstOccurrenceOf ("=", false, false);
            if (key == "n") for (int i = 0; i < 12; ++i) r.notes[(size_t) i] = v[i] == '1';
            else if (key == "o") for (int i = 0; i < numOcts; ++i) r.octs[(size_t) i] = v[i] == '1';
            else if (key == "f") { r.slide = v.containsChar ('s'); r.accent = v.containsChar ('a'); r.vib = v.containsChar ('v'); r.tie = v.containsChar ('t'); }
            else if (key == "a")
            {
                const auto a = juce::StringArray::fromTokens (v, ",", "");
                float* dst[] { &r.aNote, &r.aSlide, &r.aAcc, &r.aVib, &r.aOct };
                for (int i = 0; i < juce::jmin (5, a.size()); ++i) *dst[i] = juce::jlimit (0.f, 1.f, a[i].getFloatValue());
            }
        }
        return r;
    }
};

inline void randomize (Pattern& p, const RandomTemplate& r, juce::Random& rng, bool arp)
{
    std::vector<int> names, octs;
    for (int i = 0; i < 12; ++i) if (r.notes[(size_t) i]) names.push_back (i);
    bool base = false;
    for (int i = 0; i < numOcts; ++i) if (r.octs[(size_t) i]) { if (i == 1) base = true; else octs.push_back (i - 1); }
    for (int i = 0; i < p.length; ++i)
    {
        auto& s = p.steps[(size_t) i];
        if (! names.empty())
        {
            if (rng.nextFloat() < r.aNote)
            {
                s.gate = Note;
                if (arp) s.note = (int8_t) (1 + rng.nextInt (4)); else s.setName (names[(size_t) rng.nextInt ((int) names.size())]);
            }
            else if (r.tie && ! arp && i > 0 && p.steps[(size_t) i - 1].gate != Rest && rng.nextFloat() < 0.4f) { s.gate = Tie; s.note = p.steps[(size_t) i - 1].note; }
            else { s.gate = Rest; if (arp) s.note = 0; }
        }
        if (s.gate != Tie && (base || ! octs.empty()))
            s.setOctave (base && (octs.empty() || rng.nextFloat() >= r.aOct) ? 0 : octs[(size_t) rng.nextInt ((int) octs.size())], arp);
        if (r.slide) s.slide = rng.nextFloat() < r.aSlide;
        if (r.accent) s.accent = rng.nextFloat() < r.aAcc;
        if (r.vib) s.vib = rng.nextFloat() < r.aVib;
    }
}

inline void rotate (Pattern& p, int dir)
{
    auto* b = p.steps.data(); const int L = p.length;
    if (dir > 0) std::rotate (b, b + L - 1, b + L); else std::rotate (b, b + 1, b + L);
}

// transposes by one semitone (sequencer; wraps inside the range) or one chord index (arpeggiator: "inversion")
inline void shiftPitch (Pattern& p, int dir, bool arp)
{
    for (int i = 0; i < p.length; ++i)
    {
        auto& s = p.steps[(size_t) i];
        if (arp) { if (s.gate == Note) s.note = (int8_t) ((s.note - 1 + dir + maxArpIndex) % maxArpIndex + 1); }
        else s.note = (int8_t) ((s.note + dir + noteRange + 1) % (noteRange + 1));
    }
}

// ---- MIDI export / import -----------------------------------------------------------------------
inline juce::MidiFile patternToMidi (const Pattern& p, int transpose, double bpm, const juce::String& name, int velAccent, int velNormal)
{
    const int tpq = 960; const double step = tpq * p.stepBeats();
    juce::MidiMessageSequence seq;
    seq.addEvent (juce::MidiMessage::tempoMetaEvent ((int) (60000000.0 / juce::jmax (20.0, bpm))), 0.0);
    seq.addEvent (juce::MidiMessage::textMetaEvent (3, "Menekse " + name), 0.0);
    const int L = p.length;
    auto at = [&] (int k) { return (k + ((k & 1) ? p.shuffle * 0.5 : 0.0)) * step; };
    bool vib = false;
    for (int i = 0; i < L; ++i)
    {
        const auto& s = p.steps[(size_t) i];
        if (s.gate != Note) continue;
        int j = i; while (j + 1 < L && p.steps[(size_t) j + 1].gate == Tie) ++j;
        const bool slideInto = p.steps[(size_t) j].slide && p.steps[(size_t) ((j + 1) % L)].gate == Note;
        const double end = slideInto ? at (j + 1) + 30.0 : juce::jmin (at (j) + p.gate * step, at (j + 1) - 10.0); // overlap = legato slide
        const int note = juce::jlimit (0, 127, noteBase + s.note + transpose);
        if (s.vib != vib) { vib = s.vib; seq.addEvent (juce::MidiMessage::controllerEvent (1, 1, vib ? 127 : 0), at (i)); }
        seq.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) (s.accent ? velAccent : velNormal)), at (i));
        seq.addEvent (juce::MidiMessage::noteOff (1, note), end);
    }
    if (vib) seq.addEvent (juce::MidiMessage::controllerEvent (1, 1, 0), L * step);
    seq.addEvent (juce::MidiMessage::endOfTrack(), L * step);
    seq.updateMatchedPairs();
    juce::MidiFile mf; mf.setTicksPerQuarterNote (tpq); mf.addTrack (seq);
    return mf;
}

inline juce::File exportPatternToMidi (const Pattern& p, int transpose, double bpm, const juce::File& dir, const juce::String& name, int velAccent = 127, int velNormal = 90)
{
    dir.createDirectory();
    auto f = dir.getChildFile (juce::File::createLegalFileName (name) + ".mid");
    f.deleteFile();
    if (auto os = f.createOutputStream()) { patternToMidi (p, transpose, bpm, name, velAccent, velNormal).writeTo (*os); os->flush(); }
    return f;
}

// Any monophonic MIDI clip becomes a pattern: the step value is the coarsest one the notes fit, velocity >= accentVelocity
// is an accent, a note reaching into the next one is a slide, a long note is tied, CC1 above 0 is vibrato.
inline bool importMidi (const juce::MidiFile& src, Pattern& out, int accentVelocity = 100)
{
    juce::MidiFile mf (src);
    const int tpq = mf.getTimeFormat();
    if (tpq <= 0) return false;
    struct N { double on, off; int note, vel; bool vib; };
    std::vector<N> notes; double total = 0.0;
    for (int t = 0; t < mf.getNumTracks(); ++t)
    {
        juce::MidiMessageSequence seq (*mf.getTrack (t));
        seq.updateMatchedPairs();
        bool vib = false;
        for (int i = 0; i < seq.getNumEvents(); ++i)
        {
            const auto* e = seq.getEventPointer (i); const auto& m = e->message;
            total = juce::jmax (total, m.getTimeStamp() / tpq);
            if (m.isControllerOfType (1)) vib = m.getControllerValue() > 0;
            if (! m.isNoteOn()) continue;
            const double on = m.getTimeStamp() / tpq, off = e->noteOffObject != nullptr ? e->noteOffObject->message.getTimeStamp() / tpq : on + 0.125;
            notes.push_back ({ on, off, m.getNoteNumber(), (int) m.getVelocity(), vib });
        }
    }
    if (notes.empty()) return false;
    std::stable_sort (notes.begin(), notes.end(), [] (const N& a, const N& b) { return a.on < b.on || (a.on == b.on && a.note < b.note); });
    notes.erase (std::unique (notes.begin(), notes.end(), [] (const N& a, const N& b) { return std::abs (a.on - b.on) < 0.01; }), notes.end());   // chords: lowest note

    // step value: 1/16 first, then finer / triplet grids if they fit clearly better; shuffle up to 75 % on the odd steps is not an error
    const int cand[][2] { { 2, 0 }, { 2, 2 }, { 1, 0 }, { 3, 2 }, { 1, 2 } };
    double bestErr = 1.0e9, shuffleSum = 0.0; int shuffleN = 0, best = 0;
    for (int c = 0; c < 5; ++c)
    {
        const double sb = scaleBeats (cand[c][0], cand[c][1]);
        double err = 0.0, sh = 0.0; int shN = 0; bool sameStep = false; int prev = -1;
        for (auto& n : notes)
        {
            const double x = n.on / sb; int k = (int) std::floor (x + 0.25); const double d = x - k;
            if ((k & 1) && d > 0.02 && d <= 0.5) { sh += d; ++shN; } else err += std::abs (d - std::round (d)) * sb;
            if (k == prev) sameStep = true;
            prev = k;
        }
        err /= (double) notes.size();
        if (sameStep) err += 1.0;
        if (err < bestErr - 0.012) { bestErr = err; best = c; shuffleSum = sh; shuffleN = shN; }
    }
    Pattern p; p.scale = cand[best][0]; p.mod = cand[best][1];
    while (p.scale < 6 && total / p.stepBeats() > maxSteps + 0.5)        // too long for 64 steps: take the next coarser step if every note still fits
    {
        const double twice = p.stepBeats() * 2.0; bool fits = true;
        for (auto& n : notes) if (std::abs (n.on / twice - std::round (n.on / twice)) > 0.02) fits = false;
        if (! fits) break;
        ++p.scale; shuffleN = 0;
    }
    const double sb = p.stepBeats();
    int odd = 0; for (auto& n : notes) if (((int) std::floor (n.on / sb + 0.25)) & 1) ++odd;
    p.shuffle = shuffleN > 0 && shuffleN * 2 > odd ? (float) juce::jlimit (0.0, 1.0, shuffleSum / shuffleN * 2.0) : 0.f;
    const int bar = juce::jmax (1, (int) std::lround (4.0 / sb));
    int L = (int) std::ceil (total / sb - 0.2);              // a slide across the loop point reaches a little past the end
    if (L <= 0) L = bar;
    if (L % 4 != 0 && L < maxSteps) L = (L / 4 + 1) * 4;
    p.length = juce::jlimit (1, maxSteps, L);
    double gateSum = 0.0; int gateN = 0;
    for (size_t i = 0; i < notes.size(); ++i)
    {
        const auto& n = notes[i];
        const int k = (int) std::floor (n.on / sb + 0.25);
        if (k >= p.length) break;
        int nn = n.note - noteBase; while (nn < 0) nn += 12; while (nn > noteRange) nn -= 12;
        auto& s = p.steps[(size_t) k];
        s.gate = Note; s.note = (int8_t) nn; s.accent = n.vel >= accentVelocity; s.vib = n.vib;
        const double nextOn = i + 1 < notes.size() ? notes[i + 1].on : p.length * sb;
        const int kNext = i + 1 < notes.size() ? (int) std::floor (nextOn / sb + 0.25) : p.length;
        const bool slide = n.off >= nextOn - 1.0e-4;
        const int last = slide ? kNext - 1 : juce::jmax (k, juce::jmin (kNext - 1, (int) std::ceil (n.off / sb - 0.02) - 1));
        for (int j = k + 1; j <= last && j < p.length; ++j) { auto& t = p.steps[(size_t) j]; t.gate = Tie; t.note = s.note; }
        p.steps[(size_t) juce::jmin (last, p.length - 1)].slide = slide;
        if (! slide) { gateSum += juce::jlimit (0.05, 1.0, n.off / sb - last - ((last & 1) ? p.shuffle * 0.5 : 0.0)); ++gateN; }
    }
    if (gateN > 0) p.gate = (float) (std::round (gateSum / gateN * 20.0) / 20.0);
    p.gate = juce::jlimit (0.05f, 1.f, p.gate);
    out = p;
    return true;
}
} // namespace mn
