#pragma once
#include "Pattern.h"
#include "AcidVoice.h"

namespace mn
{
// Plays the selected sequencer or arpeggiator pattern into the voice, sample accurately, in beats.
//  - host playing: starts at the song position. With `hostLink` it stays locked to it (follows loops and jumps),
//    without it only the start is aligned and the pattern then runs on its own clock. Host stopped: free-running on
//    `run` (sequencer) or while a chord is held (arpeggiator)
//  - Live trigger: a newly selected pattern takes over when the current one reaches its end
//  - Host Note trigger: MIDI notes C1.. choose and start patterns, releasing the key stops
//  - Live Override: force / remove notes, slides, accents and vibrato without touching the pattern
//  - optional MIDI output of what it plays
class StepEngine
{
public:
    enum Mode { External = 0, Sequencer = 1, Arpeggiator = 2 };
    enum Override { NoteSet = 1, NoteClr = 2, SlideSet = 4, SlideClr = 8, AccSet = 16, AccClr = 32, VibSet = 64, VibClr = 128 };

    struct Context
    {
        int mode = Sequencer;
        bool hostPlaying = false, run = false, hostNote = false, hostLink = true, hostMuted = false, arpOctaveUp = false;
        double beat = 0.0, bpm = 120.0;       // song position at the start of this segment (host playing)
        int transpose = 0, wantPattern = 0, overrides = 0;
        const Bank* bank = nullptr;
        const std::vector<int>* chord = nullptr;
        juce::MidiBuffer* midiOut = nullptr;  // nullptr = MIDI output off
        int midiOffset = 0, velNormal = 90, velAccent = 127;
    };

    void prepare (double sampleRate) { sr = sampleRate; held.reserve (64); reset(); }
    void reset()
    {
        active = false; freeBeat = 0.0; gateOff = -1.0; expected = -1.0e9; midiNote = -1; prevSlide = false; retrig = false; arpRetrig = false; midiVib = false;
        held.clear(); uiStep.store (-1);
    }

    void hostNoteOn (int slot) { held.erase (std::remove (held.begin(), held.end(), slot), held.end()); held.push_back (slot); trigSlot = slot; retrig = true; }
    void hostNoteOff (int slot)
    {
        const bool wasTop = ! held.empty() && held.back() == slot;
        held.erase (std::remove (held.begin(), held.end(), slot), held.end());
        if (wasTop && ! held.empty()) { trigSlot = held.back(); retrig = true; }
    }
    void clearHostNotes() { held.clear(); }
    void restartArp() { arpRetrig = true; }        // all keys were let go and a new chord starts

    std::atomic<int> uiStep { -1 }, uiPattern { 0 };

    // render(start, len) renders `len` host-rate samples of the voice; events fire between calls
    template <typename RenderFn>
    void process (AcidVoice& voice, const Context& c, int numSamples, RenderFn&& render)
    {
        const bool arp = c.mode == Arpeggiator;
        const bool hostNote = c.hostNote && ! arp;
        bool want = false;
        if (c.mode == Sequencer) want = hostNote ? ! held.empty() : ((c.hostPlaying && ! c.hostMuted) || c.run);
        else if (arp) want = c.chord != nullptr && ! c.chord->empty();

        if (! want || c.bank == nullptr)
        {
            if (active)
            {
                noteOff (voice, c, 0); active = false; gateOff = -1.0; uiStep.store (-1);
                if (c.midiOut != nullptr && midiVib) c.midiOut->addEvent (juce::MidiMessage::controllerEvent (1, 1, 0), c.midiOffset);
                midiVib = false;
            }
            cur = hostNote ? juce::jlimit (0, numSlots - 1, trigSlot) : c.wantPattern;
            uiPattern.store (cur);
            render (0, numSamples);
            return;
        }

        const auto& pats = arp ? c.bank->arp : c.bank->seq;
        const double inc = c.bpm / 60.0 / sr;
        const bool linked = c.hostPlaying && c.hostLink;
        double beat = linked || (c.hostPlaying && (! active || ! usingHost)) ? c.beat : freeBeat;
        const int wantSlot = hostNote ? juce::jlimit (0, numSlots - 1, trigSlot) : c.wantPattern;

        if (! active || usingHost != c.hostPlaying || lastMode != c.mode || (linked && std::abs (beat - expected) > 0.02) || (hostNote && retrig) || (arp && arpRetrig))
        {
            if (active) noteOff (voice, c, 0);
            cur = wantSlot;
            const auto& pat = pats[(size_t) cur];
            const double sb = pat.stepBeats(); const int L = juce::jmax (1, pat.length);
            if (! c.hostPlaying && (! active || usingHost)) { freeBeat = 0.0; beat = 0.0; }
            if (arp)             { patStart = c.hostPlaying ? std::ceil (beat / sb - 1.0e-6) * sb : beat; k = 0; }
            else if (hostNote)   { patStart = beat; k = 0; }
            else if (c.hostPlaying)
            {
                const double pb = L * sb;
                patStart = std::floor (beat / pb + 1.0e-9) * pb;
                k = (int) std::ceil ((beat - patStart) / sb - 1.0e-6);
            }
            else                 { patStart = beat; k = 0; }
            gateOff = -1.0; prevSlide = false; active = true;
        }
        retrig = false; arpRetrig = false; usingHost = c.hostPlaying; lastMode = c.mode;

        int i = 0;
        for (int guard = 0; guard < 4096 && i < numSamples; ++guard)
        {
            const auto& pat = pats[(size_t) cur];
            const double sb = pat.stepBeats(); const int L = juce::jmax (1, pat.length);
            const double now = beat + i * inc;
            const double tStep = k >= L ? patStart + L * sb : stepTime (pat, k, sb);
            const double tEvt = (gateOff >= 0.0 && gateOff < tStep) ? gateOff : tStep;
            const double samplesTo = (tEvt - now) / inc;
            if (samplesTo >= (double) (numSamples - i)) break;
            const int adv = juce::jmax (0, (int) std::ceil (samplesTo - 1.0e-9));
            if (adv > 0) { render (i, adv); i += adv; }
            const double t = beat + i * inc + 1.0e-9;
            if (gateOff >= 0.0 && gateOff <= t) { noteOff (voice, c, i); gateOff = -1.0; }
            if (k >= L)
            {
                if (patStart + L * sb <= t)
                {
                    patStart += L * sb; k = 0;
                    if (wantSlot != cur) cur = wantSlot;     // queued pattern takes over at the pattern end
                }
            }
            else if (stepTime (pat, k, sb) <= t)
            {
                if (stepTime (pat, k, sb) > t - sb) fire (voice, c, pat, L, sb, i, arp);   // skip steps we are late for (edits while playing)
                ++k;
            }
        }
        if (i < numSamples) render (i, numSamples - i);
        expected = beat + numSamples * inc;
        freeBeat = expected;
        uiPattern.store (cur);
    }

private:
    double stepTime (const Pattern& p, int kk, double sb) const { return patStart + ((double) kk + ((kk & 1) ? p.shuffle * 0.5 : 0.0)) * sb; }

    static Step withOverrides (Step s, int ov, bool arp)
    {
        if (ov & NoteClr) s.gate = Rest;
        else if ((ov & NoteSet) && s.gate == Rest) { s.gate = Note; if (arp && s.note <= 0) s.note = 1; }
        if (ov & SlideSet) s.slide = true;
        if (ov & SlideClr) s.slide = false;
        if (ov & AccSet) s.accent = true;
        if (ov & AccClr) s.accent = false;
        if (ov & VibSet) s.vib = true;
        if (ov & VibClr) s.vib = false;
        return s;
    }
    static bool sounds (const Step& s, bool arp) { return s.gate == Note && (! arp || s.note > 0); }

    void fire (AcidVoice& voice, const Context& c, const Pattern& pat, int L, double sb, int sample, bool arp)
    {
        uiStep.store (k);
        const Step s = withOverrides (pat.steps[(size_t) k], c.overrides, arp);
        if (s.gate == Tie && ! arp) return;                       // the running note keeps its gate
        int note = 0;
        const int nCh = (arp && c.chord != nullptr) ? (int) c.chord->size() : 0;
        if (! sounds (s, arp) || (arp && nCh == 0))
        {
            if (prevSlide && gateOff < 0.0) { noteOff (voice, c, sample); prevSlide = false; }   // a slide that leads nowhere
            return;
        }
        if (arp)
        {
            // an index above the number of held notes plays note 1, or (as v2 did) carries on an octave higher
            const int ci = s.note - 1;
            note = (c.arpOctaveUp ? (*c.chord)[(size_t) (ci % nCh)] + 12 * (ci / nCh) : (*c.chord)[(size_t) (ci < nCh ? ci : 0)]) + 12 * s.oct + c.transpose;
        }
        else note = noteBase + s.note + c.transpose;
        note = juce::jlimit (12, 108, note);

        const bool legato = voice.isGateOn() && prevSlide;
        voice.noteOn (note, s.accent, legato, s.vib);
        if (c.midiOut != nullptr)
        {
            const int at = c.midiOffset + sample;
            if (s.vib != midiVib) { midiVib = s.vib; c.midiOut->addEvent (juce::MidiMessage::controllerEvent (1, 1, midiVib ? 127 : 0), at); }
            if (legato && midiNote >= 0 && midiNote != note)
            {
                c.midiOut->addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) (s.accent ? c.velAccent : c.velNormal)), at);
                c.midiOut->addEvent (juce::MidiMessage::noteOff (1, midiNote), at);
            }
            else if (legato && midiNote == note)
            {
                if (s.accent)       // same pitch cannot overlap itself: the sustain pedal keeps the receiving synth legato
                {
                    c.midiOut->addEvent (juce::MidiMessage::controllerEvent (1, 64, 127), at);
                    c.midiOut->addEvent (juce::MidiMessage::noteOff (1, midiNote), at);
                    c.midiOut->addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) c.velAccent), at);
                    c.midiOut->addEvent (juce::MidiMessage::controllerEvent (1, 64, 0), at);
                }
            }
            else
            {
                if (midiNote >= 0) c.midiOut->addEvent (juce::MidiMessage::noteOff (1, midiNote), at);
                c.midiOut->addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) (s.accent ? c.velAccent : c.velNormal)), at);
            }
        }
        midiNote = note;

        // how long it sounds: ties extend it, a slide into a sounding step holds the gate
        int j = k, ties = 0; bool slide = s.slide;
        if (! arp)
            while (ties < L - 1)
            {
                const Step nx = withOverrides (pat.steps[(size_t) ((j + 1) % L)], c.overrides, arp);
                if (nx.gate != Tie) break;
                j = (j + 1) % L; ++ties; slide = nx.slide;
            }
        const Step next = withOverrides (pat.steps[(size_t) ((j + 1) % L)], c.overrides, arp);
        if (slide && sounds (next, arp) && L > 1) { gateOff = -1.0; prevSlide = true; }
        else
        {
            prevSlide = false;
            const int last = k + ties;
            const double tNext = last + 1 >= L && ties == 0 ? patStart + L * sb : stepTime (pat, last + 1, sb);
            gateOff = juce::jmin (stepTime (pat, last, sb) + pat.gate * sb, tNext - 0.02 * sb);
        }
    }

    void noteOff (AcidVoice& voice, const Context& c, int sample)
    {
        voice.noteOff();
        if (c.midiOut != nullptr && midiNote >= 0) c.midiOut->addEvent (juce::MidiMessage::noteOff (1, midiNote), c.midiOffset + sample);
        midiNote = -1;
    }

    double sr = 48000.0, freeBeat = 0.0, patStart = 0.0, gateOff = -1.0, expected = -1.0e9;
    int k = 0, cur = 0, trigSlot = 0, lastMode = -1, midiNote = -1;
    bool active = false, usingHost = false, prevSlide = false, retrig = false, arpRetrig = false, midiVib = false;
    std::vector<int> held;
};
} // namespace mn
