#pragma once
#include <JuceHeader.h>
#include "Theme.h"
#include "PatternView.h"

// Play keys under the panel (opened with KEYS): thirteen keys with LEDs, octave DOWN / UP, attributes, REST / TIE, BACK / NEXT.
// The keys always sound (live playing, arpeggiator chords); with WRITE on they also enter the note into the selected step.
class KeyStrip : public juce::Component, private juce::Timer
{
public:
    KeyStrip (MenekseProcessor& p, PatternView& v) : proc (p), view (v) { startTimerHz (30); }
    ~KeyStrip() override { release(); }
    bool writing() const { return write; }

    void paint (juce::Graphics& g) override
    {
        layout(); const auto& p = th::pal(); th::grooveH (g, 0.f, (float) getWidth(), 0.f);
        const bool arp = proc.isArpMode(); int litNote = -1; bool fAcc = false, fSlide = false, fVib = false; const auto& pat = view.pattern();
        const bool playing = proc.uiPattern.load() == view.slot() && proc.uiStep.load() >= 0; const int shown = playing ? proc.uiStep.load() : view.selectedStep();
        if (shown >= 0 && shown < pat.length && ! arp)
        {
            const auto& s = pat.steps[(size_t) shown]; int k = shown; while (k > 0 && pat.steps[(size_t) k].gate == mn::Tie) --k;
            if (pat.steps[(size_t) k].gate == mn::Note && s.gate != mn::Rest) litNote = mn::noteBase + pat.steps[(size_t) k].note;
            fAcc = s.accent; fSlide = s.slide; fVib = s.vib;
        }
        if (write && ! playing) { fAcc = pAcc; fSlide = pSlide; fVib = pVib; }
        const auto chord = arp ? proc.getChordNotes() : std::vector<int>(); const int base = 36 + 12 * octave;
        static const char* names[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B", "C" };
        for (int i = 0; i < 13; ++i)
        {
            const int midi = base + i; bool lit = litNote == midi || heldKey == i; for (int c : chord) if (c == midi) lit = true;
            auto f = th::button (g, keys[i], isBlack (i) ? p.keyBlack : p.keyWhite, heldKey == i);
            th::led (g, juce::Rectangle<float> (8.f, 8.f).withCentre ({ f.getCentreX(), f.getY() + 9.f }), lit);
            if (isBlack (i)) th::caption (g, names[i], { keys[i].getX(), keys[i].getY() - 13.f, keys[i].getWidth(), 12.f }, 10.f); else th::caption (g, names[i], { keys[i].getX(), keys[i].getBottom() + 2.f, keys[i].getWidth(), 12.f }, 10.f);
        }
        struct B { int id; const char* text; juce::Colour c; bool led, on; };
        const B bs[] { { Back, "BACK", p.btnDark, false, false }, { Next, "NEXT", p.btnDark, false, false }, { Write, "WRITE", p.btnC, true, write }, { Down, "DOWN", p.btnDark, true, octave < 0 }, { Up, "UP", p.btnDark, true, octave > 0 },
                       { Slide, "SLIDE", p.keyWhite, true, fSlide }, { Acc, "ACCENT", p.keyWhite, true, fAcc }, { Vib, "VIBRATO", p.keyWhite, true, fVib }, { Rest, "REST", p.btnA, false, false }, { Tie, "TIE", p.btnA, false, false } };
        for (auto& b : bs)
        {
            auto f = th::button (g, fn[b.id], b.c, held == b.id);
            if (b.led) { th::barLed (g, { f.getCentreX() - 8.f, f.getY() + 6.f, 16.f, 3.6f }, b.on); f.removeFromTop (10.f); }
            g.setColour (th::inkOn (b.c)); g.setFont (th::print_ (10.5f)); g.drawText (b.text, f, juce::Justification::centred, false);
        }
        th::caption (g, "OCTAVE " + juce::String (octave > 0 ? "+" : "") + juce::String (octave), { fn[Down].getX() - 10.f, 4.f, fn[Down].getWidth() + 20.f, 12.f }, 10.f);
        auto lcd = juce::Rectangle<float> (fn[Back].getX(), fn[Write].getY(), fn[Back].getWidth(), fn[Write].getHeight() - 1.f); th::lcdBox (g, lcd, 3.5f); g.setColour (p.lcdInk); g.setFont (th::print_ (17.f));
        g.drawText (shown >= 0 ? juce::String (shown + 1) : juce::String ("--"), lcd, juce::Justification::centred, false); th::caption (g, "STEP", { lcd.getX(), lcd.getBottom() + 2.f, lcd.getWidth(), 12.f }, 10.f);
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        layout();
        for (int i = 12; i >= 0; --i) if (keys[i].contains (e.position)) { pressKey (i); return; }
        for (int b = 0; b < numFn; ++b) if (fn[b].contains (e.position)) { held = b; pressFn (b); repaint(); return; }
    }
    void mouseUp (const juce::MouseEvent&) override { release(); held = -1; repaint(); }

private:
    enum Fn { Back, Next, Write, Down, Up, Acc, Slide, Vib, Rest, Tie, numFn };
    static bool isBlack (int i) { return i == 1 || i == 3 || i == 6 || i == 8 || i == 10; }
    void layout()
    {
        const float W = (float) getWidth(), top = 18.f, rh = 40.f, bw = 60.f;
        fn[Back] = { 6.f, top, bw, rh }; fn[Next] = { 10.f + bw, top, bw, rh }; fn[Write] = { 10.f + bw, top + rh + 4.f, bw, rh };
        const float kx = 2.f * bw + 34.f, right = 352.f, kw = (W - kx - right - 10.f) / 8.f; int white = 0;
        for (int i = 0; i < 13; ++i) if (! isBlack (i)) { keys[i] = { kx + (float) white * kw + 3.f, top + rh + 4.f, kw - 6.f, rh }; ++white; }
        white = 0; for (int i = 0; i < 13; ++i) { if (! isBlack (i)) { ++white; continue; } keys[i] = { kx + (float) white * kw - kw * 0.5f + 6.f, top, kw - 12.f, rh }; }
        float x = W - right; fn[Down] = { x, top, 64.f, rh }; fn[Up] = { x, top + rh + 4.f, 64.f, rh }; x += 78.f;
        for (int b : { (int) Slide, (int) Acc, (int) Vib }) { fn[b] = { x, top + 20.f, 62.f, 46.f }; x += 66.f; }
        x += 8.f; fn[Rest] = { x, top, 60.f, rh }; fn[Tie] = { x, top + rh + 4.f, 60.f, rh };
    }
    void pressKey (int i)
    {
        heldKey = i; heldNote = 36 + 12 * octave + i; proc.keyboardState.noteOn (1, heldNote, pAcc && write ? 1.f : 0.7f);
        if (write && (int) std::lround (proc.param (P::mode)) == 1) view.enterNote (heldNote - mn::noteBase, pAcc, pSlide, pVib);
        repaint();
    }
    void release() { if (heldNote >= 0) proc.keyboardState.noteOff (1, heldNote, 0.f); heldNote = -1; heldKey = -1; }
    void pressFn (int b)
    {
        const int sel = view.selectedStep();
        switch (b)
        {
            case Back: view.selectStep (sel < 0 ? 0 : sel - 1); break;
            case Next: view.selectStep (sel + 1); break;
            case Write: write = ! write; if (write && sel < 0) view.selectStep (0); break;
            case Down: octave = juce::jmax (-1, octave - 1); break;
            case Up: octave = juce::jmin (3, octave + 1); break;
            case Acc: if (write) pAcc = ! pAcc; else view.toggleFlag (0); break;
            case Slide: if (write) pSlide = ! pSlide; else view.toggleFlag (1); break;
            case Vib: if (write) pVib = ! pVib; else view.toggleFlag (2); break;
            case Rest: if (sel < 0) view.selectStep (0); view.enterGate (mn::Rest); break;
            case Tie: if (sel < 0) view.selectStep (0); view.enterGate (mn::Tie); break;
            default: break;
        }
    }
    void timerCallback() override
    {
        const int sig = proc.uiStep.load() * 131 + view.selectedStep() * 7 + proc.bankVersion.load() + (int) proc.getChordNotes().size() * 1009 + view.slot();
        if (sig != lastSig) { lastSig = sig; repaint(); }
    }
    MenekseProcessor& proc; PatternView& view; juce::Rectangle<float> keys[13], fn[numFn];
    int octave = 0, heldKey = -1, heldNote = -1, held = -1, lastSig = 0; bool write = false, pAcc = false, pSlide = false, pVib = false;
};
