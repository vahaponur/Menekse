#pragma once
#include <JuceHeader.h>
#include "Theme.h"
#include "../PluginProcessor.h"

// The step grid on the LCD: octave rows, twelve note names (or ten chord indices), and the step attributes. Sixteen steps
// at a time with a scroll bar; double-click the bar to see the whole pattern. Shows the slot chosen on the pattern buttons.
class PatternView : public juce::Component, private juce::Timer
{
public:
    explicit PatternView (MenekseProcessor& p) : proc (p) { reload(); startTimerHz (30); }

    std::function<void()> onChange;     // pattern, selection or template changed
    bool templateMode = false;          // RANDOM tab: the left column picks what is randomized
    bool showSelection = false;

    bool isArp() const { return arp; }
    int slot() const { return slotIdx; }
    const mn::Pattern& pattern() const { return pat; }
    int selectedStep() const { return selected; }
    void selectStep (int i) { selected = pat.length > 0 ? ((i % pat.length) + pat.length) % pat.length : -1; reveal (selected); repaint(); if (onChange) onChange(); }

    // ---- edits (each one is an undo step)
    template <typename Fn> void edit (Fn&& fn) { pushUndo(); fn (pat); commit(); }
    void setLength (int L) { L = juce::jlimit (1, mn::maxSteps, L); if (L != pat.length) edit ([L] (mn::Pattern& p) { p.length = L; }); }
    void shift (int dir) { edit ([dir] (mn::Pattern& p) { mn::rotate (p, dir); }); }
    void shiftPitch (int dir) { const bool a = arp; edit ([dir, a] (mn::Pattern& p) { mn::shiftPitch (p, dir, a); }); }
    void clear() { const bool a = arp; edit ([a] (mn::Pattern& p) { for (auto& s : p.steps) { s = {}; if (a) s.note = 0; } }); proc.setPatternName (arp, slotIdx, "Empty"); }
    void randomize() { const bool a = arp; edit ([&, a] (mn::Pattern& p) { mn::randomize (p, proc.randomTemplate, rng, a); }); proc.setPatternName (arp, slotIdx, "Random"); }
    void setPattern (const mn::Pattern& p) { edit ([&] (mn::Pattern& q) { q = p; }); }
    void undo() { if (undoStack.empty()) return; redoStack.push_back (pat); pat = undoStack.back(); undoStack.pop_back(); commit(); }
    void redo() { if (redoStack.empty()) return; undoStack.push_back (pat); pat = redoStack.back(); redoStack.pop_back(); commit(); }
    bool canUndo() const { return ! undoStack.empty(); }
    bool canRedo() const { return ! redoStack.empty(); }

    // step entry from keys: writes the selected step; `advance` moves on to the next one
    void enterNote (int note, bool accent, bool slide, bool vib, bool advance = true)      // note: 0..59, or a chord index in an arp pattern
    {
        if (selected < 0) return;
        const int sel = selected; const bool a = arp;
        edit ([=] (mn::Pattern& p) { auto& s = p.steps[(size_t) sel]; s.gate = mn::Note; s.note = (int8_t) juce::jlimit (a ? 1 : 0, a ? mn::maxArpIndex : mn::noteRange, note); s.accent = accent; s.slide = slide; s.vib = vib; });
        if (advance) selectStep (sel + 1);
    }
    void enterGate (mn::Gate gt, bool advance = true)
    {
        if (selected < 0 || (arp && gt == mn::Tie)) return;
        const int sel = selected;
        edit ([=] (mn::Pattern& p) { auto& s = p.steps[(size_t) sel]; s.gate = gt; if (gt == mn::Tie && sel > 0) s.note = p.steps[(size_t) sel - 1].note; });
        if (advance) selectStep (sel + 1);
    }
    void toggleFlag (int which)    // 0 accent, 1 slide, 2 vibrato
    {
        if (selected < 0) return;
        const int sel = selected;
        edit ([=] (mn::Pattern& p) { auto& s = p.steps[(size_t) sel]; if (which == 0) s.accent = ! s.accent; else if (which == 1) s.slide = ! s.slide; else s.vib = ! s.vib; });
    }
    void setStepOctave (int oct) { if (selected < 0) return; const int sel = selected; const bool a = arp; edit ([=] (mn::Pattern& p) { p.steps[(size_t) sel].setOctave (oct, a); }); }

    // ---- painting -----------------------------------------------------------------------------
    void paint (juce::Graphics& g) override
    {
        const auto& p = th::pal(); const float cw = colW(); const int vis = visible();
        const int cur = proc.uiPattern.load() == slotIdx ? proc.uiStep.load() : -1;
        const auto note = arp ? p.noteArp : p.noteSeq;
        const auto oct = octArea(), nts = noteArea(), att = attrArea(); const float orh = oct.getHeight() / 4.f, nrh = nts.getHeight() / (float) noteRows(), arh = att.getHeight() / (float) attrRows();

        // ---- left column
        auto headBox = [&] (juce::Rectangle<float> r) { g.setColour (p.head); g.fillRect (r); };
        const auto hx = 0.f, hw = head - 2.f; const bool tm = templateMode; const auto& rt = proc.randomTemplate;
        headBox ({ hx, oct.getY(), hw, oct.getHeight() });
        g.setColour (p.headInk); g.setFont (th::print_ (12.f));
        static const char* on[] { "+3", "+2", "+1", "-1" }; static const int oi[] { 4, 3, 2, 0 };
        for (int i = 0; i < 4; ++i)
        {
            auto r = juce::Rectangle<float> (hx + 42.f, oct.getY() + orh * (float) i, hw - 42.f, orh);
            if (tm && rt.octs[(size_t) oi[i]]) { g.setColour (p.part); g.fillRect (r.reduced (1.f, 0.8f)); }
            g.setColour (p.headInk); g.setFont (th::print_ (11.5f)); g.drawText (on[i], r.withTrimmedRight (8.f), juce::Justification::centredRight, false);
            if (i > 0) { g.setColour (p.headInk.withAlpha (0.45f)); g.fillRect (r.getX() + 4.f, r.getY(), r.getWidth() - 4.f, 0.8f); }
        }
        if (tm)
        {
            auto r = juce::Rectangle<float> (hx, oct.getY() + orh * 3.f, 41.f, orh); g.setColour (rt.octs[1] ? p.part : p.headInk.withAlpha (0.2f)); g.fillRect (r.reduced (1.f, 0.8f));
            g.setColour (p.headInk); g.drawText ("0", r, juce::Justification::centred, false);
        }
        g.setColour (p.headInk); g.setFont (th::print_ (12.f)); g.drawText ("OCT", juce::Rectangle<float> (hx, oct.getY(), 41.f, tm ? orh * 3.f : oct.getHeight()), juce::Justification::centred, false);

        headBox ({ hx, nts.getY(), hw, nts.getHeight() });
        for (int i = 0; i < noteRows(); ++i)
        {
            auto r = juce::Rectangle<float> (hx, nts.getY() + nrh * (float) i, hw, nrh); const int n = noteRows() - 1 - i;
            if (arp)
            {
                const bool light = (n & 1) == 0; auto c = r.withTrimmedLeft (41.f).reduced (0.f, 0.6f); g.setColour (light ? p.gridWhite : p.gridBlack); g.fillRect (c);
                g.setColour (p.lcdInk); g.setFont (th::print_ (12.f)); g.drawText (juce::String (n + 1), c, juce::Justification::centred, false);
            }
            else
            {
                const bool black = isBlack (n); auto c = r.reduced (1.5f, 1.1f); const bool sel = tm && rt.notes[(size_t) n];
                g.setColour (sel ? (black ? p.part.darker (0.25f) : p.part.interpolatedWith (juce::Colours::white, 0.45f)) : (black ? p.head : p.headInk.interpolatedWith (juce::Colours::white, 0.45f))); g.fillRect (c);
                if (n == 0 || (tm && ! black)) { g.setColour (p.head); g.setFont (th::print_ (9.5f)); g.drawText (mn::noteNames[n], c.withTrimmedRight (5.f), juce::Justification::centredRight, false); }
            }
        }
        if (arp)
        {
            juce::Graphics::ScopedSaveState ss (g); g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi, hx + 20.f, nts.getCentreY())); g.setColour (p.headInk); g.setFont (th::print_ (12.f));
            g.drawText ("PITCH INDEX", juce::Rectangle<float> (140.f, 20.f).withCentre ({ hx + 20.f, nts.getCentreY() }), juce::Justification::centred, false);
        }
        headBox ({ hx, att.getY(), hw, att.getHeight() });
        static const char* an[] { "SLIDE", "ACCENT", "VIBRATO", "TIE" }; const bool inPart[] { rt.slide, rt.accent, rt.vib, rt.tie };
        for (int i = 0; i < attrRows(); ++i)
        {
            auto r = juce::Rectangle<float> (hx, att.getY() + arh * (float) i, hw, arh); if (tm && inPart[i]) { g.setColour (p.part); g.fillRect (r.reduced (1.f, 0.8f)); }
            g.setColour (p.headInk); g.setFont (th::print_ (11.5f)); g.drawText (an[i], r.withTrimmedLeft (6.f), juce::Justification::centredLeft, false);
            if (i > 0) { g.setColour (p.headInk.withAlpha (0.45f)); g.fillRect (r.getX() + 4.f, r.getY(), r.getWidth() - 8.f, 0.8f); }
        }

        // ---- cells
        for (int c = 0; c < vis; ++c)
        {
            const int i = first() + c; const bool live = i < pat.length; const float x = head + cw * (float) c; const auto& s = pat.steps[(size_t) juce::jmin (i, mn::maxSteps - 1)];
            auto cell = [&] (float y, float h, juce::Colour col, bool set) { g.setColour (live ? (set ? note : col) : col.interpolatedWith (p.lcdLo, 0.75f)); g.fillRect (x + 0.7f, y + 0.7f, cw - 1.4f, h - 1.4f); };
            for (int r = 0; r < 4; ++r) cell (oct.getY() + orh * (float) r, orh, r == 3 ? p.gridOctB : p.gridOct, live && s.octave (arp) == oi[r] - 1 && (s.gate != mn::Tie));
            int tieRoot = i; if (! arp) while (tieRoot > 0 && pat.steps[(size_t) tieRoot].gate == mn::Tie) --tieRoot;
            for (int r = 0; r < noteRows(); ++r)
            {
                const int n = noteRows() - 1 - r; const float y = nts.getY() + nrh * (float) r;
                const bool set = live && s.gate == mn::Note && (arp ? s.note == n + 1 : s.name() == n);
                cell (y, nrh, (arp ? (n & 1) == 0 : ! isBlack (n)) ? p.gridWhite : p.gridBlack, set);
                if (live && ! arp && s.gate == mn::Tie && pat.steps[(size_t) tieRoot].gate == mn::Note && pat.steps[(size_t) tieRoot].name() == n) { g.setColour (note.withAlpha (0.55f)); g.fillRect (x - 0.7f, y + nrh * 0.3f, cw, nrh * 0.4f); }
            }
            const bool flags[] { s.slide, s.accent, s.vib, s.gate == mn::Tie };
            for (int r = 0; r < attrRows(); ++r) cell (att.getY() + arh * (float) r, arh, r == 0 ? p.gridOctB : p.gridOct, live && flags[r]);
        }
        // ---- lines: every step thin, every fourth heavy, a frame around each block
        for (auto& a : { oct, nts, att })
        {
            g.setColour (p.gridLine);
            for (int c = 0; c <= vis; ++c) { const bool beat = (first() + c) % 4 == 0; const float x = head + cw * (float) c; g.fillRect (x - (beat ? 1.5f : 0.5f), a.getY(), beat ? 3.f : 1.f, a.getHeight()); }
            g.setColour (p.head); g.drawRect (juce::Rectangle<float> (0.f, a.getY(), head + cw * (float) vis, a.getHeight()).expanded (1.2f), 2.4f);
        }
        // ---- playing step / selected step
        const float gy = oct.getY(), gh = att.getBottom() - gy;
        if (cur >= first() && cur < first() + vis) { g.setColour (p.ledRed.withAlpha (0.26f)); g.fillRect (head + cw * (float) (cur - first()), gy, cw, gh); }
        if (showSelection && selected >= first() && selected < first() + vis) { g.setColour (p.part); g.drawRect (juce::Rectangle<float> (head + cw * (float) (selected - first()), gy, cw, gh), 2.f); }
        // ---- scroll bar
        auto sb = barArea(); g.setColour (p.lcdDim.withAlpha (0.35f)); g.fillRect (sb);
        g.setColour (p.head.withAlpha (0.75f)); const float L = (float) juce::jmax (pat.length, vis); g.fillRect (sb.getX() + sb.getWidth() * (float) first() / L, sb.getY(), sb.getWidth() * (float) vis / L, sb.getHeight());
        g.setColour (p.lcd); g.setFont (th::print_ (9.f)); g.drawText (pat.length > 16 ? juce::String (first() + 1) + " - " + juce::String (juce::jmin (first() + vis, pat.length)) + " of " + juce::String (pat.length) : juce::String(), sb, juce::Justification::centred, false);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        painting = false; dragErase = false; zone = Zone::None; const auto pos = e.position;
        if (barArea().expanded (0.f, 4.f).contains (pos)) { zone = Zone::Bar; barGrab = pos.x; barFirst = first(); return; }
        if (pos.x < head) { headerClick (pos); return; }
        const int col = colAt (pos.x); if (col < 0) return;
        selected = col; auto& s = pat.steps[(size_t) col];
        if (octArea().contains (pos)) { zone = Zone::Oct; const int o = octRow (pos.y); pushUndo(); painting = true; value = s.octave (arp) == o ? 0 : o; s.setOctave (value, arp); commit(); return; }
        if (attrArea().contains (pos)) { zone = Zone::Attr; row = attrRow (pos.y); pushUndo(); painting = true; value = ! flag (col, row); setFlag (col, row, value != 0); commit(); return; }
        if (! noteArea().contains (pos)) { repaint(); if (onChange) onChange(); return; }
        zone = Zone::Notes; pushUndo(); painting = true; const int n = noteRow (pos.y);
        if (e.mods.isPopupMenu() || (s.gate == mn::Note && sameRow (s, n))) { s.gate = mn::Rest; if (arp) s.note = 0; dragErase = true; }
        else { place (s, n); audition (s); }
        commit();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (zone == Zone::Bar) { const float L = (float) juce::jmax (pat.length, visible()); scrollTo (barFirst + juce::roundToInt ((e.position.x - barGrab) / barArea().getWidth() * L)); return; }
        const int col = colAt (e.position.x); if (! painting || col < 0) return;
        auto& s = pat.steps[(size_t) col]; const auto before = s;
        if (zone == Zone::Oct) s.setOctave (value, arp);
        else if (zone == Zone::Attr) setFlag (col, row, value != 0);
        else if (zone == Zone::Notes) { if (dragErase) { if (s.gate == mn::Note) { s.gate = mn::Rest; if (arp) s.note = 0; } } else if (noteArea().contains (e.position)) place (s, noteRow (e.position.y)); }
        if (col != selected || ! (before == s)) { selected = col; commit(); }
    }
    void mouseUp (const juce::MouseEvent&) override { painting = false; zone = Zone::None; if (auditionNote >= 0) { proc.keyboardState.noteOff (1, auditionNote, 0.f); auditionNote = -1; } }
    void mouseDoubleClick (const juce::MouseEvent& e) override { if (barArea().expanded (0.f, 4.f).contains (e.position)) { fitAll = ! fitAll; scroll = 0; repaint(); } }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        if (std::abs (w.deltaX) > std::abs (w.deltaY) || barArea().expanded (0.f, 6.f).contains (e.position)) { const float d = std::abs (w.deltaX) > std::abs (w.deltaY) ? w.deltaX : w.deltaY; if (std::abs (d) > 0.02f) scrollTo (first() + (d > 0 ? -1 : 1)); return; }
        const int col = colAt (e.position.x); if (col < 0 || std::abs (w.deltaY) < 0.02f || pat.steps[(size_t) col].gate != mn::Note) return;
        const int d = w.deltaY > 0 ? 1 : -1; const bool a = arp;
        edit ([=] (mn::Pattern& p) { auto& s = p.steps[(size_t) col]; s.note = (int8_t) juce::jlimit (a ? 1 : 0, a ? mn::maxArpIndex : mn::noteRange, s.note + d); });
    }

private:
    enum class Zone { None, Oct, Notes, Attr, Bar };
    static constexpr float head = 89.f, gapY = 6.f, bar = 11.f;
    static bool isBlack (int n) { return n == 1 || n == 3 || n == 6 || n == 8 || n == 10; }
    int noteRows() const { return arp ? 10 : 12; }
    int attrRows() const { return arp ? 3 : 4; }
    float rowH() const { return ((float) getHeight() - bar - 5.f - 2.f * gapY - 4.f) / 20.f; }
    juce::Rectangle<float> octArea() const { return { 0.f, 2.f, (float) getWidth(), rowH() * 4.f }; }
    juce::Rectangle<float> noteArea() const { return { 0.f, octArea().getBottom() + gapY, (float) getWidth(), rowH() * (arp ? 13.f : 12.f) }; }
    juce::Rectangle<float> attrArea() const { return { 0.f, noteArea().getBottom() + gapY, (float) getWidth(), rowH() * (float) attrRows() }; }
    juce::Rectangle<float> barArea() const { return { head, (float) getHeight() - bar, (float) getWidth() - head, bar }; }
    int visible() const { return fitAll ? juce::jmax (16, pat.length) : 16; }
    int first() const { return fitAll ? 0 : juce::jlimit (0, juce::jmax (0, pat.length - 16), scroll); }
    float colW() const { return ((float) getWidth() - head - 1.5f) / (float) visible(); }
    void scrollTo (int f) { const int v = juce::jlimit (0, juce::jmax (0, pat.length - 16), f); if (v != scroll) { scroll = v; repaint(); } }
    void reveal (int step) { if (step < 0 || fitAll) return; if (step < first() || step >= first() + 16) scrollTo (step / 16 * 16); }
    int colAt (float x) const { if (x < head) return -1; const int c = first() + (int) ((x - head) / colW()); return c < pat.length && c < first() + visible() ? c : -1; }
    int octRow (float y) const { static const int o[] { 3, 2, 1, -1 }; return o[juce::jlimit (0, 3, (int) ((y - octArea().getY()) / rowH()))]; }
    int noteRow (float y) const { return noteRows() - 1 - juce::jlimit (0, noteRows() - 1, (int) ((y - noteArea().getY()) / (noteArea().getHeight() / (float) noteRows()))); }
    int attrRow (float y) const { return juce::jlimit (0, attrRows() - 1, (int) ((y - attrArea().getY()) / rowH())); }
    bool sameRow (const mn::Step& s, int n) const { return arp ? s.note == n + 1 : s.name() == n; }
    void place (mn::Step& s, int n) { s.gate = mn::Note; if (arp) s.note = (int8_t) (n + 1); else s.setName (n); }
    bool flag (int col, int r) const { const auto& s = pat.steps[(size_t) col]; return r == 0 ? s.slide : (r == 1 ? s.accent : (r == 2 ? s.vib : s.gate == mn::Tie)); }
    void setFlag (int col, int r, bool v)
    {
        auto& s = pat.steps[(size_t) col];
        if (r == 0) s.slide = v; else if (r == 1) s.accent = v; else if (r == 2) s.vib = v;
        else if (! arp) { if (v) { s.gate = mn::Tie; s.note = pat.steps[(size_t) ((col - 1 + pat.length) % pat.length)].note; } else if (s.gate == mn::Tie) s.gate = mn::Rest; }
    }
    void headerClick (juce::Point<float> pos)
    {
        if (! templateMode) return;
        auto& t = proc.randomTemplate;
        if (octArea().contains (pos)) { const int r = juce::jlimit (0, 3, (int) ((pos.y - octArea().getY()) / rowH())); static const size_t idx[] { 4, 3, 2, 0 }; if (pos.x < 41.f) { if (r == 3) t.octs[1] = ! t.octs[1]; } else t.octs[idx[r]] = ! t.octs[idx[r]]; }
        else if (noteArea().contains (pos) && ! arp) { const auto n = (size_t) noteRow (pos.y); t.notes[n] = ! t.notes[n]; }
        else if (attrArea().contains (pos)) { bool* f[] { &t.slide, &t.accent, &t.vib, &t.tie }; auto& x = *f[attrRow (pos.y)]; x = ! x; }
        repaint(); if (onChange) onChange();
    }
    void pushUndo() { undoStack.push_back (pat); if (undoStack.size() > 100) undoStack.erase (undoStack.begin()); redoStack.clear(); }
    void commit()
    {
        if (selected >= pat.length) selected = pat.length - 1;
        proc.setPattern (arp, slotIdx, pat);
        if (proc.getPatternName (arp, slotIdx) == "Empty" && ! pat.isEmpty()) proc.setPatternName (arp, slotIdx, "Pattern " + mn::slotName (slotIdx));
        known = proc.bankVersion.load(); repaint(); if (onChange) onChange();
    }
    void reload()
    {
        arp = proc.isArpMode(); slotIdx = proc.editSlot(); pat = proc.getPattern (arp, slotIdx); known = proc.bankVersion.load();
        if (selected >= pat.length) selected = -1;
    }
    void audition (const mn::Step& s)
    {
        if (arp || proc.uiStep.load() >= 0 || proc.hostNoteMode()) return;
        auditionNote = juce::jlimit (0, 127, mn::noteBase + s.note); proc.keyboardState.noteOn (1, auditionNote, 0.7f);
    }
    void timerCallback() override
    {
        if (proc.isArpMode() != arp || proc.editSlot() != slotIdx) { undoStack.clear(); redoStack.clear(); selected = -1; scroll = 0; reload(); repaint(); if (onChange) onChange(); }
        else if (proc.bankVersion.load() != known) { reload(); repaint(); if (onChange) onChange(); }
        const int s = proc.uiPattern.load() == slotIdx ? proc.uiStep.load() : -1;
        if (s != lastStep) { lastStep = s; if (s >= 0 && proc.followPattern.load() && zone == Zone::None && ! isMouseButtonDown()) reveal (s); repaint(); }
    }

    MenekseProcessor& proc; mn::Pattern pat; std::vector<mn::Pattern> undoStack, redoStack;
    int known = -1, slotIdx = 0, selected = -1, lastStep = -2, auditionNote = -1, scroll = 0, value = 0, row = 0, barFirst = 0;
    float barGrab = 0.f; Zone zone = Zone::None;
    bool arp = false, dragErase = false, painting = false, fitAll = false;
    juce::Random rng;
};
