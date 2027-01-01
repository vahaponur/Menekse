#pragma once
#include <JuceHeader.h>

namespace mn
{
inline constexpr int maxSteps = 64;
inline constexpr int numSlots = 48;           // 4 banks x 12 patterns
inline constexpr int noteRange = 36;          // step notes 0..36 = MIDI 24 (C1) .. 60 (C4)
inline constexpr int noteBase = 24;
inline constexpr int maxArpIndex = 8;

enum Gate : uint8_t { Rest = 0, Note = 1, Tie = 2 };

// One step. In a sequencer pattern `note` is the pitch (0..36). In an arpeggiator pattern it is the pitch
// index into the held chord (1..8) and `oct` shifts it by octaves.
struct Step
{
    int8_t note = 12;
    int8_t oct = 0;
    uint8_t gate = Rest;
    bool accent = false, slide = false, vib = false;
    bool operator== (const Step& o) const { return note == o.note && oct == o.oct && gate == o.gate && accent == o.accent && slide == o.slide && vib == o.vib; }
};

struct Pattern
{
    std::array<Step, maxSteps> steps {};
    int length = 16;
    int scale = 2;            // index into scaleNames(): duration of one step
    float shuffle = 0.f;      // 0..1 -> odd steps delayed by up to half a step
    float gate = 0.5f;        // step length: fraction of the step the note sounds
    bool operator== (const Pattern& o) const
    {
        if (length != o.length || scale != o.scale || std::abs (shuffle - o.shuffle) > 0.006f || std::abs (gate - o.gate) > 0.006f) return false;
        for (int i = 0; i < length; ++i) if (! (steps[(size_t) i] == o.steps[(size_t) i])) return false;
        return true;
    }
    bool isEmpty() const { for (int i = 0; i < length; ++i) if (steps[(size_t) i].gate != Rest) return false; return true; }
};

struct Bank
{
    std::array<Pattern, numSlots> seq {}, arp {};
};

inline const juce::StringArray& scaleNames() { static juce::StringArray a { "1/32", "1/16T", "1/16", "1/8T", "1/8", "1/4" }; return a; }
inline double scaleBeats (int i) { static const double b[] { 0.125, 1.0 / 6.0, 0.25, 1.0 / 3.0, 0.5, 1.0 }; return b[juce::jlimit (0, 5, i)]; }

inline const char* const noteNames[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
inline juce::String stepNoteName (int n) { const int m = noteBase + n; return juce::String (noteNames[m % 12]) + juce::String (m / 12 - 1); }
inline juce::String slotName (int slot) { return juce::String::charToString ((juce::juce_wchar) ('A' + slot / 12)) + juce::String (slot % 12 + 1); }

// ---- text notation -------------------------------------------------------------------------------
// Sequencer: one token per step.  "C2" note, flags a=accent s=slide v=vibrato ("D#2as"), "-" rest, "~" tie.
// Arpeggiator: "1a 2 3s 4+ 2- -"  digit = chord index, +/- octave (++ = two up), flags a s v, "-" rest.
inline void parseSteps (Pattern& p, const juce::String& text, bool arp)
{
    auto toks = juce::StringArray::fromTokens (text, " \t\n", "");
    toks.removeEmptyStrings();
    p.length = juce::jlimit (1, maxSteps, toks.size());
    for (auto& s : p.steps) s = {};
    int lastNote = 12;
    for (int i = 0; i < p.length; ++i)
    {
        const auto t = toks[i];
        auto& s = p.steps[(size_t) i];
        if (arp)
        {
            s.note = 0;
            if (t == "-" || ! juce::CharacterFunctions::isDigit (t[0])) continue;
            s.note = (int8_t) juce::jlimit (1, maxArpIndex, (int) t[0] - '0');
            s.gate = Note;
            int oct = 0; for (int c = 1; c < t.length(); ++c) { if (t[c] == '+') ++oct; else if (t[c] == '-') --oct; }
            s.oct = (int8_t) juce::jlimit (-1, 2, oct);
            s.accent = t.containsChar ('a'); s.slide = t.containsChar ('s'); s.vib = t.containsChar ('v');
            continue;
        }
        if (t == "-") { s.gate = Rest; s.note = (int8_t) lastNote; continue; }
        juce::String flags;
        if (t.startsWithChar ('~')) { s.gate = Tie; s.note = (int8_t) lastNote; flags = t.substring (1); }
        else
        {
            const juce::String letters ("C D EF G A B");
            int pc = letters.indexOfChar (t[0]), idx = 1;
            if (pc < 0) { s.gate = Rest; s.note = (int8_t) lastNote; continue; }
            if (t[idx] == '#') { ++pc; ++idx; }
            const int octave = t[idx] - '0'; ++idx;
            s.note = (int8_t) juce::jlimit (0, noteRange, (octave + 1) * 12 + pc - noteBase);
            s.gate = Note; lastNote = s.note;
            flags = t.substring (idx);
        }
        s.accent = flags.containsChar ('a'); s.slide = flags.containsChar ('s'); s.vib = flags.containsChar ('v');
    }
}

inline juce::String stepsToText (const Pattern& p, bool arp)
{
    juce::StringArray out;
    for (int i = 0; i < p.length; ++i)
    {
        const auto& s = p.steps[(size_t) i];
        juce::String t;
        if (arp)
        {
            if (s.gate != Note || s.note <= 0) { out.add ("-"); continue; }
            t << (int) s.note;
            if (s.oct > 0) t << juce::String::repeatedString ("+", s.oct); else if (s.oct < 0) t << "-";
        }
        else
        {
            if (s.gate == Rest) { out.add ("-"); continue; }
            t = s.gate == Tie ? juce::String ("~") : stepNoteName (s.note);
        }
        if (s.accent) t << "a";
        if (s.slide) t << "s";
        if (s.vib) t << "v";
        out.add (t);
    }
    return out.joinIntoString (" ");
}

// "sc=1/16 sh=0.2 g=0.5 ; C2 C2a ..."   (the part before ';' is optional)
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
            if (key == "sc") p.scale = juce::jmax (0, scaleNames().indexOf (val));
            else if (key == "sh") p.shuffle = juce::jlimit (0.f, 1.f, val.getFloatValue());
            else if (key == "g") p.gate = juce::jlimit (0.05f, 1.f, val.getFloatValue());
        }
    }
    parseSteps (p, steps, arp);
    return p;
}

inline juce::String patternToText (const Pattern& p, bool arp)
{
    return "sc=" + scaleNames()[p.scale] + " sh=" + juce::String (p.shuffle, 2) + " g=" + juce::String (p.gate, 2) + " ; " + stepsToText (p, arp);
}

// ---- randomizer -----------------------------------------------------------------------------------
struct Scale { const char* name; std::vector<int> semis; };
inline const std::vector<Scale>& scales()
{
    static const std::vector<Scale> s {
        { "Minor", { 0, 2, 3, 5, 7, 8, 10 } },             { "Phrygian", { 0, 1, 3, 5, 7, 8, 10 } },
        { "Dorian", { 0, 2, 3, 5, 7, 9, 10 } },            { "Harmonic Minor", { 0, 2, 3, 5, 7, 8, 11 } },
        { "Minor Pentatonic", { 0, 3, 5, 7, 10 } },        { "Blues", { 0, 3, 5, 6, 7, 10 } },
        { "Phrygian Dominant", { 0, 1, 4, 5, 7, 8, 10 } }, { "Locrian", { 0, 1, 3, 5, 6, 8, 10 } },
        { "Major", { 0, 2, 4, 5, 7, 9, 11 } },             { "Mixolydian", { 0, 2, 4, 5, 7, 9, 10 } },
        { "Root + Fifth", { 0, 7 } },                      { "Root + Octave", { 0 } },
        { "Chromatic", { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 } } };
    return s;
}

struct RandomSettings
{
    int scale = 0, root = 0;
    float notes = 0.75f, accents = 0.3f, slides = 0.25f, vibs = 0.f, octaves = 0.25f;
    bool doNotes = true, doRhythm = true, doAccents = true, doSlides = true, doVibs = true;
};

inline void randomize (Pattern& p, const RandomSettings& r, juce::Random& rng, bool arp)
{
    const auto& sc = scales()[(size_t) juce::jlimit (0, (int) scales().size() - 1, r.scale)].semis;
    for (int i = 0; i < p.length; ++i)
    {
        auto& s = p.steps[(size_t) i];
        if (r.doRhythm)
        {
            if (i == 0 || rng.nextFloat() < r.notes) s.gate = Note;
            else s.gate = (! arp && p.steps[(size_t) i - 1].gate != Rest && rng.nextFloat() < 0.12f) ? Tie : Rest;
        }
        if (r.doNotes)
        {
            if (arp)
            {
                s.note = (int8_t) (1 + rng.nextInt (4));
                const float o = rng.nextFloat();
                s.oct = (int8_t) (o < r.octaves ? 1 : (o < r.octaves * 1.3f ? -1 : 0));
            }
            else
            {
                const int deg = rng.nextFloat() < 0.34f ? 0 : sc[(size_t) rng.nextInt ((int) sc.size())];
                int n = 12 + r.root + deg;
                const float o = rng.nextFloat();
                if (o < r.octaves) n += 12; else if (o < r.octaves * 1.4f) n -= 12;
                while (n > noteRange) n -= 12;
                while (n < 0) n += 12;
                s.note = (int8_t) n;
            }
        }
        if (! arp && s.gate == Tie && i > 0) s.note = p.steps[(size_t) i - 1].note;
        if (arp && s.gate == Note && s.note <= 0) s.note = 1;
        if (r.doAccents) s.accent = rng.nextFloat() < r.accents;
        if (r.doSlides) s.slide = rng.nextFloat() < r.slides;
        if (r.doVibs) s.vib = rng.nextFloat() < r.vibs;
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

// ---- MIDI export -------------------------------------------------------------------------------
inline juce::File exportPatternToMidi (const Pattern& p, int transpose, double bpm, const juce::File& dir, const juce::String& name)
{
    const int tpq = 960; const double step = tpq * scaleBeats (p.scale);
    juce::MidiMessageSequence seq;
    seq.addEvent (juce::MidiMessage::tempoMetaEvent ((int) (60000000.0 / juce::jmax (20.0, bpm))), 0.0);
    seq.addEvent (juce::MidiMessage::textMetaEvent (3, "Menekse " + name), 0.0);
    const int L = p.length;
    auto at = [&] (int k) { return (k + ((k & 1) ? p.shuffle * 0.5 : 0.0)) * step; };
    for (int i = 0; i < L; ++i)
    {
        const auto& s = p.steps[(size_t) i];
        if (s.gate != Note) continue;
        int j = i; while (j + 1 < L && p.steps[(size_t) j + 1].gate == Tie) ++j;
        const bool slideInto = p.steps[(size_t) j].slide && p.steps[(size_t) ((j + 1) % L)].gate == Note;
        const double end = slideInto ? at (j + 1) + 30.0 : juce::jmin (at (j) + p.gate * step, at (j + 1) - 10.0); // overlap = legato slide
        const int note = juce::jlimit (0, 127, noteBase + s.note + transpose);
        seq.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) (s.accent ? 127 : 90)), at (i));
        seq.addEvent (juce::MidiMessage::noteOff (1, note), end);
    }
    seq.addEvent (juce::MidiMessage::endOfTrack(), L * step);
    seq.updateMatchedPairs();
    juce::MidiFile mf; mf.setTicksPerQuarterNote (tpq); mf.addTrack (seq);
    dir.createDirectory();
    auto f = dir.getChildFile ("Menekse - " + juce::File::createLegalFileName (name) + ".mid");
    f.deleteFile();
    if (auto os = f.createOutputStream()) { mf.writeTo (*os); os->flush(); }
    return f;
}
} // namespace mn
