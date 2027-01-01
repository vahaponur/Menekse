#pragma once
#include <JuceHeader.h>
#include "Widgets.h"
#include "PatternView.h"

// What a unit asks of the window: open the browser for a kind of preset, ask for a name and save one.
struct PresetActions
{
    virtual ~PresetActions() = default;
    virtual void browse (Kind k) = 0;
    virtual void savePreset (Kind k) = 0;
    virtual void stepPreset (Kind k, int dir) = 0;
    virtual void presetMenu (juce::Component& at, Kind k) = 0;            // Init / Reload / Save
};

// A box that is dragged out of the window as a file
class DragBox : public juce::Component
{
public:
    std::function<juce::File()> makeFile; juce::String title, line;
    void paint (juce::Graphics& g) override
    {
        const auto& p = th::pal(); auto r = getLocalBounds().toFloat().reduced (1.f); g.setColour (p.lcd.withAlpha (isMouseOver() ? 1.f : 0.92f)); g.fillRoundedRectangle (r, 5.f); g.setColour (p.head); g.drawRoundedRectangle (r.reduced (4.f), 4.f, 1.6f);
        juce::Path a; const auto c = r.getCentre().translated (0.f, -18.f); a.addArrow ({ c.x, c.y - 20.f, c.x, c.y + 16.f }, 7.f, 20.f, 14.f); g.fillPath (a);
        g.setFont (th::print_ (14.f)); g.drawText (title, r.withTrimmedTop (r.getHeight() * 0.58f).withHeight (20.f), juce::Justification::centred, false); g.setFont (th::text (11.f)); g.drawText (line, r.withTrimmedTop (r.getHeight() * 0.58f + 20.f).withHeight (16.f), juce::Justification::centred, false);
    }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (dragging || e.getDistanceFromDragStart() < 6 || ! makeFile) return;
        const auto f = makeFile(); if (! f.existsAsFile()) return;
        dragging = true; juce::Component::SafePointer<DragBox> safe (this);
        juce::DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this, [safe] { if (safe != nullptr) safe->dragging = false; });
    }
private:
    bool dragging = false;
};

// The big LCD: pattern name line, step grid, EDIT / RANDOM properties, live override, export overlay.
class SeqPanel : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 948, H = 400;
    SeqPanel (MenekseProcessor& p, PresetActions& a) : proc (p), actions (a), view (p)
    {
        addAndMakeVisible (view); view.onChange = [this] { refresh(); };
        auto add = [this] (juce::Component& c) { addAndMakeVisible (c); };
        for (auto* c : std::initializer_list<juce::Component*> { &exportB, &saveB, &prevB, &nextB, &undoB, &redoB, &editTab, &randTab, &name, &len, &shuf, &gate, &scaleVal, &scaleMod, &key, &shL, &shR, &trU, &trD, &tplName, &tplU, &tplD, &draw }) add (*c);
        name.just = juce::Justification::centredLeft; tplName.just = juce::Justification::centredLeft; scaleVal.just = juce::Justification::centredRight; scaleMod.just = juce::Justification::centredLeft;
        exportB.onClick = [this] { setExport (! exporting); }; exportB.setTooltip ("Drag the pattern into your project as a MIDI clip, or as a Menekse pattern file");
        saveB.onClick = [this] { actions.savePreset (kind()); };
        name.onClick = [this] { actions.browse (kind()); }; prevB.onClick = [this] { actions.stepPreset (kind(), -1); }; nextB.onClick = [this] { actions.stepPreset (kind(), 1); };
        undoB.onClick = [this] { view.undo(); }; redoB.onClick = [this] { view.redo(); };
        editTab.lit = [this] { return ! random; }; randTab.lit = [this] { return random; }; editTab.onClick = [this] { setRandom (false); }; randTab.onClick = [this] { setRandom (true); };
        len.value = [this] { return juce::String (view.pattern().length); }; len.onStep = [this] (int d) { view.setLength (view.pattern().length + d); };
        len.onClick = [this] { juce::PopupMenu m; for (int L : { 4, 8, 12, 16, 24, 32, 48, 64 }) m.addItem (L, juce::String (L) + " steps", true, L == view.pattern().length); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (len), [this] (int r) { if (r > 0) view.setLength (r); }); };
        shuf.value = [this] { return juce::String (juce::roundToInt (view.pattern().shuffle * 100.f)); }; shuf.onStep = [this] (int d) { const float v = juce::jlimit (0.f, 1.f, view.pattern().shuffle + 0.02f * (float) d); view.edit ([v] (mn::Pattern& q) { q.shuffle = v; }); };
        gate.value = [this] { return juce::String (juce::roundToInt (view.pattern().gate * 100.f)); }; gate.onStep = [this] (int d) { const float v = juce::jlimit (0.05f, 1.f, view.pattern().gate + 0.02f * (float) d); view.edit ([v] (mn::Pattern& q) { q.gate = v; }); };
        scaleVal.onClick = [this] { juce::PopupMenu m; for (int i = 0; i < 7; ++i) m.addItem (i + 1, mn::scaleValues()[i], true, i == view.pattern().scale); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (scaleVal), [this] (int r) { if (r > 0) view.edit ([r] (mn::Pattern& q) { q.scale = r - 1; }); }); };
        scaleMod.onClick = [this] { juce::PopupMenu m; for (int i = 0; i < 3; ++i) m.addItem (i + 1, mn::scaleMods()[i], true, i == view.pattern().mod); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (scaleMod), [this] (int r) { if (r > 0) view.edit ([r] (mn::Pattern& q) { q.mod = r - 1; }); }); };
        key.value = [this] { const int v = (int) std::lround (proc.param (P::transpose)); return (v > 0 ? "+" : "") + juce::String (v); }; key.onStep = [this] (int d) { proc.setParam (P::transpose, (float) juce::jlimit (-12, 12, (int) std::lround (proc.param (P::transpose)) + d)); };
        shL.onClick = [this] { view.shift (-1); }; shR.onClick = [this] { view.shift (1); }; trU.onClick = [this] { view.shiftPitch (1); }; trD.onClick = [this] { view.shiftPitch (-1); };
        tplName.onClick = [this] { actions.browse (Kind::Random); }; tplU.onClick = [this] { proc.randomTemplate.transpose (1); refresh(); }; tplD.onClick = [this] { proc.randomTemplate.transpose (-1); refresh(); };
        draw.onClick = [this] { view.randomize(); };
        float mn::RandomTemplate::* const fields[] { &mn::RandomTemplate::aNote, &mn::RandomTemplate::aSlide, &mn::RandomTemplate::aAcc, &mn::RandomTemplate::aVib, &mn::RandomTemplate::aOct }; static const char* kn[] { "NOTE", "SLIDE", "ACC", "VIBR", "OCT" }; const float defs[] { 0.75f, 0.25f, 0.3f, 0.2f, 0.3f };
        for (int i = 0; i < 5; ++i) { auto* k = knobs.add (new InkKnob (kn[i])); const auto f = fields[i]; k->def = defs[i]; k->get = [this, f] { return proc.randomTemplate.*f; }; k->set = [this, f] (float v) { proc.randomTemplate.*f = v; }; addAndMakeVisible (k); }
        for (int i = 0; i < 8; ++i)
        {
            auto* b = ovr.add (new InkButton ((i & 1) ? "CLR" : "SET", InkButton::Icon::None, 10.5f)); b->outline = true; addAndMakeVisible (b);
            b->onStateChange = [this] { int mask = 0; for (int k = 0; k < 8; ++k) if (ovr[k]->isDown()) mask |= 1 << k; proc.overrides.store (mask); };
        }
        for (auto* c : std::initializer_list<juce::Component*> { &dragMidi, &dragPat, &vAcc, &vNorm, &closeExport }) addChildComponent (c);
        dragMidi.title = "Drag MIDI file"; dragMidi.line = "onto a track, as a clip"; dragMidi.makeFile = [this] { return mn::exportPatternToMidi (view.pattern(), (int) std::lround (proc.param (P::transpose)), proc.uiHostPlaying.load() ? proc.uiBpm.load() : proc.param (P::tempo), juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Menekse"), proc.getPatternName (false, view.slot()), proc.velAccent.load(), proc.velNormal.load()); };
        dragPat.title = "Drag pattern"; dragPat.line = "to a folder or another Menekse"; dragPat.makeFile = [this] { return proc.exportPatternFile (view.isArp(), view.slot()); };
        vAcc.value = [this] { return juce::String (proc.velAccent.load()); }; vAcc.onStep = [this] (int d) { proc.velAccent.store (juce::jlimit (1, 127, proc.velAccent.load() + d)); }; vNorm.value = [this] { return juce::String (proc.velNormal.load()); }; vNorm.onStep = [this] (int d) { proc.velNormal.store (juce::jlimit (1, 127, proc.velNormal.load() + d)); };
        vAcc.nameW = vNorm.nameW = 150.f; closeExport.onClick = [this] { setExport (false); };
        setRandom (false); startTimerHz (10);
    }
    ~SeqPanel() override { proc.overrides.store (0); }

    PatternView view;
    Kind kind() const { return view.isArp() ? Kind::ArpPattern : Kind::SeqPattern; }
    void setRandom (bool r) { random = r; view.templateMode = r; refresh(); repaint(); view.repaint(); }
    void setExport (bool e) { exporting = e; for (juce::Component* c : { (juce::Component*) &dragPat, (juce::Component*) &vAcc, (juce::Component*) &vNorm, (juce::Component*) &closeExport }) { c->setVisible (e); c->toFront (false); } dragMidi.setVisible (e && ! view.isArp()); dragMidi.toFront (false); repaint(); }

    void paint (juce::Graphics& g) override
    {
        const auto& p = th::pal(); auto r = getLocalBounds().toFloat().withTrimmedBottom (3.f); th::lcdBox (g, r, 9.f);
        g.setColour (juce::Colours::white.withAlpha (0.10f)); g.drawRoundedRectangle (r.reduced (1.5f), 3.f, 1.f);
        // properties frame
        const float x = X; auto frame = [&] (float y, float h) { g.setColour (th::ink()); g.drawRect (juce::Rectangle<float> (x, y, PW, h), 2.2f); };
        frame (38.f, 238.f); g.setColour (th::ink()); g.setFont (th::print_ (12.f));
        if (! random)
        {
            g.fillRect (x, 130.f, PW, 2.2f); g.fillRect (x, 188.f, PW, 2.2f); g.setColour (p.lcdInk); g.drawText ("SCALE", juce::Rectangle<float> (x + 8.f, 138.f, 60.f, 20.f), juce::Justification::centredLeft, false);
            g.setColour (th::ink()); g.fillRect (x + 76.f, 138.f, 122.f, 20.f); g.drawRect (juce::Rectangle<float> (x + 8.f, 197.f, PW - 16.f, 30.f), 2.f); g.drawRect (juce::Rectangle<float> (x + 8.f, 235.f, PW - 16.f, 30.f), 2.f);
            g.setColour (p.lcdInk); g.setFont (th::print_ (13.f)); g.drawText ("SHIFT", juce::Rectangle<float> (x, 197.f, PW, 30.f), juce::Justification::centred, false); g.drawText (view.isArp() ? "INVERSION" : "TRANSPOSE", juce::Rectangle<float> (x, 235.f, PW, 30.f), juce::Justification::centred, false);
        }
        else
        {
            g.setColour (p.lcdInk); g.drawText ("PRESET", juce::Rectangle<float> (x, 70.f, PW, 16.f), juce::Justification::centred, false); g.setColour (th::ink()); g.drawRect (juce::Rectangle<float> (x + 8.f, 94.f, PW - 16.f, 30.f), 2.f);
            g.setColour (p.lcdInk); g.setFont (th::print_ (13.f)); g.drawText ("TRANSPOSE", juce::Rectangle<float> (x, 94.f, PW, 30.f), juce::Justification::centred, false); g.setColour (th::ink()); g.fillRect (x, 176.f, PW, 2.2f); g.setColour (p.lcdInk); g.setFont (th::print_ (12.f)); g.drawText ("AMOUNT", juce::Rectangle<float> (x, 184.f, PW, 16.f), juce::Justification::centred, false);
        }
        g.setColour (th::ink()); g.fillRect (x, 286.f, PW, 22.f); g.drawRect (juce::Rectangle<float> (x, 286.f, PW, 98.f), 2.2f); g.setColour (p.lcd); g.setFont (th::print_ (12.5f)); g.drawText ("LIVE OVERRIDE", juce::Rectangle<float> (x, 286.f, PW, 22.f), juce::Justification::centred, false);
        static const char* on[] { "NOTE", "SLIDE", "ACC", "VIBR" }; g.setColour (p.lcdInk); g.setFont (th::print_ (11.5f)); for (int i = 0; i < 4; ++i) g.drawText (on[i], juce::Rectangle<float> (x + 2.f + 51.f * (float) i, 362.f, 51.f, 16.f), juce::Justification::centred, false);
    }
    void paintOverChildren (juce::Graphics& g) override
    {
        if (! exporting) return;
        // the grid goes dark behind the two boxes
        juce::Graphics::ScopedSaveState ss (g); juce::Path hole; hole.addRectangle (view.getBounds().toFloat()); hole.setUsingNonZeroWinding (false);
        for (auto* c : std::initializer_list<juce::Component*> { &dragMidi, &dragPat, &vAcc, &vNorm, &closeExport }) if (c->isVisible()) hole.addRectangle (c->getBounds().toFloat().expanded (c == &vAcc || c == &vNorm ? 8.f : 0.f));
        g.setColour (juce::Colour (0xff12081c).withAlpha (0.82f)); g.fillPath (hole);
    }
    void resized() override
    {
        const int y = 15, h = 22, x = (int) X; exportB.setBounds (20, y, 68, h); saveB.setBounds (91, y, 46, h); name.setBounds (140, y, 462, h); prevB.setBounds (605, y, 20, h); nextB.setBounds (628, y, 20, h); undoB.setBounds (656, y, 26, h); redoB.setBounds (685, y, 26, h);
        view.setBounds (20, 43, 692, 343); editTab.setBounds (x, y, 103, h + 1); randTab.setBounds (x + 106, y, 103, h + 1);
        int yy = 48; for (auto* s : { &len, &shuf, &gate }) { s->setBounds (x + 8, yy, 196, 21); yy += 26; }
        scaleVal.setBounds (x + 76, 138, 54, 20); scaleMod.setBounds (x + 131, 138, 67, 20); key.setBounds (x + 8, 162, 196, 21);
        shL.setBounds (x + 13, 202, 22, 20); shR.setBounds (x + 174, 202, 22, 20); trU.setBounds (x + 13, 240, 22, 20); trD.setBounds (x + 174, 240, 22, 20);
        tplName.setBounds (x + 8, 47, 193, 22); tplU.setBounds (x + 13, 99, 22, 20); tplD.setBounds (x + 174, 99, 22, 20); draw.setBounds (x + 50, 136, 109, 28);
        for (int i = 0; i < 5; ++i) knobs[i]->setBounds (x + 3 + i * 41, 208, 40, 44);
        for (int i = 0; i < 8; ++i) ovr[i]->setBounds (x + 8 + (i / 2) * 51, (i & 1) ? 339 : 315, 42, 20);
        dragMidi.setBounds (170, 120, 200, 150); dragPat.setBounds (395, 120, 200, 150); vAcc.setBounds (170, 296, 250, 22); vNorm.setBounds (170, 326, 250, 22); closeExport.setBounds (500, 300, 95, 28);
    }

private:
    static constexpr float X = 723.f, PW = 209.f;
    void refresh()
    {
        const bool r = random; for (auto* c : std::initializer_list<juce::Component*> { &len, &shuf, &gate, &scaleVal, &scaleMod, &key, &shL, &shR, &trU, &trD }) c->setVisible (! r);
        for (auto* c : std::initializer_list<juce::Component*> { &tplName, &tplU, &tplD, &draw }) c->setVisible (r); for (auto* k : knobs) k->setVisible (r);
        const auto& t = proc.randomTemplate; bool anyNote = false; for (bool b : t.notes) anyNote |= b; bool otherOct = false; for (int i = 0; i < mn::numOcts; ++i) if (i != 1) otherOct |= t.octs[(size_t) i];
        const bool act[] { anyNote, t.slide, t.accent, t.vib, otherOct && t.octs[1] }; for (int i = 0; i < 5; ++i) { if (knobs[i]->active != act[i]) knobs[i]->active = act[i]; knobs[i]->repaint(); }
        name.setButtonText (mn::slotName (view.slot()) + "   " + proc.getPatternName (view.isArp(), view.slot())); scaleVal.setButtonText (mn::scaleValues()[view.pattern().scale]); scaleMod.setButtonText (mn::scaleMods()[view.pattern().mod]);
        undoB.setEnabled (view.canUndo()); redoB.setEnabled (view.canRedo()); for (auto* s : { &len, &shuf, &gate, &key }) s->repaint();
        if (view.isArp() != wasArp) { wasArp = view.isArp(); if (exporting) setExport (true); repaint(); }
    }
    void timerCallback() override
    {
        const auto n = mn::slotName (view.slot()) + "   " + proc.getPatternName (view.isArp(), view.slot()); if (n != name.getButtonText()) refresh();
        const auto t = proc.unitName (Kind::Random); const auto shown = proc.randomTemplate.toText(); if (shown != lastTpl) { lastTpl = shown; refresh(); view.repaint(); }
        if (tplName.getButtonText() != tplText()) tplName.setButtonText (tplText());
        juce::ignoreUnused (t); const int k = (int) std::lround (proc.param (P::transpose)); if (k != lastKey) { lastKey = k; key.repaint(); }
    }
    juce::String tplText() const
    {
        for (auto& u : getUnitPresets (Kind::Random)) if (mn::RandomTemplate::fromText (u.random).sameAs (proc.randomTemplate)) return u.name;
        for (auto& e : proc.store.entries (Kind::Random)) if (! e.factory && e.name == proc.unitName (Kind::Random)) return e.name;
        return "- Custom -";
    }
    MenekseProcessor& proc; PresetActions& actions; bool random = false, exporting = false, wasArp = false; juce::String lastTpl; int lastKey = -99;
    InkButton exportB { "EXPORT" }, saveB { "SAVE" }, name { {} , InkButton::Icon::None, 13.f }, prevB { "prev", InkButton::Icon::Left }, nextB { "next", InkButton::Icon::Right }, undoB { "undo", InkButton::Icon::Undo }, redoB { "redo", InkButton::Icon::Redo };
    InkButton editTab { "EDIT", InkButton::Icon::None, 13.f }, randTab { "RANDOM", InkButton::Icon::None, 13.f }, scaleVal { "1/16", InkButton::Icon::None, 13.f }, scaleMod { "Full", InkButton::Icon::None, 13.f };
    InkStepper len { "LENGTH" }, shuf { "SHUFFLE", "%" }, gate { "STEP LEN.", "%" }, key { "KEY", "st" };
    InkButton shL { "l", InkButton::Icon::Left }, shR { "r", InkButton::Icon::Right }, trU { "u", InkButton::Icon::Up }, trD { "d", InkButton::Icon::Down }, tplName { {}, InkButton::Icon::None, 13.f }, tplU { "u", InkButton::Icon::Up }, tplD { "d", InkButton::Icon::Down }, draw { "DRAW", InkButton::Icon::None, 14.f };
    juce::OwnedArray<InkKnob> knobs; juce::OwnedArray<InkButton> ovr;
    DragBox dragMidi, dragPat; InkStepper vAcc { "ACCENTED VELOCITY" }, vNorm { "NORMAL VELOCITY" }; InkButton closeExport { "CLOSE", InkButton::Icon::None, 13.f };
};

// The same pattern edited the hardware way: step LEDs in four parts, a small keyboard, octave lamps, attribute keys.
class KeyboardView : public juce::Component, private juce::Timer
{
public:
    KeyboardView (MenekseProcessor& p, PresetActions& a, SeqPanel& s) : proc (p), actions (a), panel (s), view (s.view)
    {
        name.size = 15.f; name.text = [this] { return mn::slotName (view.slot()) + "  " + proc.getPatternName (view.isArp(), view.slot()); }; name.onClick = [this] { actions.browse (panel.kind()); }; name.onStep = [this] (int d) { actions.stepPreset (panel.kind(), d); };
        scale.size = 15.f; scale.text = [this] { return view.pattern().scaleText(); }; scale.just = juce::Justification::centred; scale.onClick = [this] { juce::PopupMenu m; for (int md = 0; md < 3; ++md) { m.addSectionHeader (mn::scaleMods()[md]); for (int i = 0; i < 7; ++i) m.addItem (1 + i + md * 10, mn::scaleValues()[i], true, i == view.pattern().scale && md == view.pattern().mod); } m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (scale), [this] (int r) { if (r > 0) view.edit ([r] (mn::Pattern& q) { q.scale = (r - 1) % 10; q.mod = (r - 1) / 10; }); }); };
        length.size = 17.f; length.just = juce::Justification::centred; length.text = [this] { return juce::String (view.pattern().length); }; length.onStep = [this] (int d) { view.setLength (view.pattern().length + d); };
        for (auto* c : std::initializer_list<juce::Component*> { &name, &scale, &length, &exportB, &autoInc, &stepL, &stepR, &trD, &trU, &shL, &shR, &shuffle, &gate }) addAndMakeVisible (c);
        exportB.onClick = [this] { if (onExport) onExport(); }; autoInc.ledState = [this] { return autoIncrement ? 1 : 0; }; autoInc.onClick = [this] { autoIncrement = ! autoIncrement; };
        stepL.onClick = [this] { view.selectStep (view.selectedStep() < 0 ? 0 : view.selectedStep() - 1); }; stepR.onClick = [this] { view.selectStep (view.selectedStep() + 1); }; trD.onClick = [this] { view.shiftPitch (-1); }; trU.onClick = [this] { view.shiftPitch (1); }; shL.onClick = [this] { view.shift (-1); }; shR.onClick = [this] { view.shift (1); };
        shuffle.get = [this] { return view.pattern().shuffle; }; shuffle.set = [this] (float v) { view.edit ([v] (mn::Pattern& q) { q.shuffle = v; }); }; gate.get = [this] { return view.pattern().gate; }; gate.set = [this] (float v) { v = juce::jmax (0.05f, v); view.edit ([v] (mn::Pattern& q) { q.gate = v; }); };
        startTimerHz (30);
    }
    ~KeyboardView() override { release(); }
    std::function<void()> onExport;

    void paint (juce::Graphics& g) override
    {
        layout(); const auto& p = th::pal(); const auto& pat = view.pattern(); const bool arp = view.isArp(); const int cur = proc.uiPattern.load() == view.slot() ? proc.uiStep.load() : -1, sel = view.selectedStep(), shown = sel >= 0 ? sel : juce::jmax (0, cur);
        th::caption (g, "PATTERN CONTROL", { 10.f, 2.f, 290.f, 16.f }, 12.f, juce::Justification::centred, p.printDim); th::caption (g, "PATTERN EDIT", { 330.f, 2.f, 610.f, 16.f }, 12.f, juce::Justification::centred, p.printDim); th::grooveV (g, 318.f, 4.f, 82.f);
        auto cap = [&] (const char* t, float x, float w) { th::caption (g, t, { x, 64.f, w, 14.f }, 10.5f); };
        cap ("PATTERN NAME", 10.f, 226.f); cap ("EXPORT", 246.f, 64.f); cap ("AUTO INC.", 326.f, 70.f); cap ("STEP POS.", 404.f, 90.f); cap (arp ? "INVERSION" : "TRANSPOSE", 504.f, 90.f); cap ("SHIFT", 604.f, 90.f); cap ("SCALE", 704.f, 110.f); cap ("LENGTH", 824.f, 110.f);
        // step lamps
        g.setColour (p.btnDark); g.fillRect (10.f, 92.f, 726.f, 18.f); g.fillRect (746.f, 92.f, 190.f, 18.f); th::caption (g, "STEP", { 10.f, 92.f, 726.f, 18.f }, 11.f, juce::Justification::centred, th::inkOn (p.btnDark)); th::caption (g, "PART", { 746.f, 92.f, 190.f, 18.f }, 11.f, juce::Justification::centred, th::inkOn (p.btnDark));
        const int part = shown / 16;
        auto lamp = [&] (juce::Rectangle<float> r, int number, bool dark, bool lit, bool dim, juce::Colour c) { g.setColour (dark ? p.btnDark : p.bodyHi); g.fillRect (r); g.setColour (p.btnDark); g.drawRect (r, 1.4f); th::led (g, juce::Rectangle<float> (9.f, 9.f).withCentre ({ r.getCentreX(), r.getY() + 13.f }), lit, c); th::caption (g, juce::String (number), r.withTrimmedTop (22.f), 11.f, juce::Justification::centred, (dark ? th::inkOn (p.btnDark) : p.print).withAlpha (dim ? 0.35f : 1.f)); };
        for (int i = 0; i < 16; ++i) { const int s = part * 16 + i; lamp (steps[i], s + 1, i % 4 == 0, s == cur || (cur < 0 && s == sel) || (s == sel && (blink & 8)), s >= pat.length, s == sel && s != cur ? p.ledBlue : p.ledRed); }
        for (int i = 0; i < 4; ++i) lamp (parts[i], i + 1, true, i == part, i * 16 >= pat.length, p.ledRed);
        // keys
        const auto s = pat.steps[(size_t) juce::jlimit (0, mn::maxSteps - 1, shown)]; static const char* nn[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        for (int i = 0; i < 12; ++i)
        {
            const bool lit = s.gate == mn::Note && (arp ? s.note == i + 1 : s.name() == i); auto f = th::button (g, keys[i], black (i) ? p.keyBlack : p.keyWhite, held == i); th::led (g, juce::Rectangle<float> (9.f, 9.f).withCentre ({ f.getCentreX(), f.getY() + 12.f }), lit);
            g.setColour (th::inkOn (black (i) ? p.keyBlack : p.keyWhite).withAlpha (arp && i >= mn::maxArpIndex ? 0.2f : 0.85f)); g.setFont (th::print_ (11.f)); g.drawText (arp ? juce::String (i + 1) : juce::String (nn[i]), f.withTrimmedTop (f.getHeight() - 20.f), juce::Justification::centred, false);
        }
        // note preview
        g.setColour (preview ? p.ledRed : p.printDim); { juce::Path n; const float x = note.getX() + 8.f, y = note.getY() + 4.f; n.addEllipse (x - 4.f, y + 14.f, 8.f, 6.f); n.addRectangle (x + 2.4f, y, 1.8f, 17.f); n.addQuadrilateral (x + 2.4f, y, x + 11.f, y + 4.f, x + 11.f, y + 8.f, x + 2.4f, y + 4.f); g.fillPath (n); if (! preview) g.drawLine (x - 6.f, y + 20.f, x + 12.f, y, 1.6f); }
        // octave lamps, attributes
        th::caption (g, "OCTAVE", { octs[0].getX() - 10.f, octs[0].getBottom() + 14.f, octs[4].getRight() - octs[0].getX() + 20.f, 14.f }, 11.f); for (int i = 0; i < 5; ++i) { th::led (g, octs[i].withSizeKeepingCentre (10.f, 10.f), s.octave (arp) == i - 1); th::caption (g, (i > 1 ? "+" : "") + juce::String (i - 1), { octs[i].getX() - 8.f, octs[i].getBottom() - 2.f, octs[i].getWidth() + 16.f, 14.f }, 11.f); }
        struct A { const char* t; bool on; }; const A at[] { { "SLIDE", s.slide }, { "ACCENT", s.accent }, { "VIBRATO", s.vib }, { "REST", s.gate == mn::Rest }, { "TIE", s.gate == mn::Tie } };
        for (int i = 0; i < 5; ++i) { if (arp && i == 4) continue; g.setColour (p.btnDark); g.fillRect (attrs[i].getX() - 4.f, attrs[i].getY() - 24.f, attrs[i].getWidth() + 8.f, 18.f); th::caption (g, at[i].t, { attrs[i].getX() - 6.f, attrs[i].getY() - 24.f, attrs[i].getWidth() + 12.f, 18.f }, 9.8f, juce::Justification::centred, th::inkOn (p.btnDark)); auto f = th::button (g, attrs[i], i < 3 ? p.btnDark : p.btnA, held == 20 + i); th::led (g, juce::Rectangle<float> (9.f, 9.f).withCentre ({ f.getCentreX(), f.getY() + 12.f }), at[i].on); }
    }
    void resized() override
    {
        name.setBounds (10, 24, 226, 36); exportB.setBounds (260, 23, 38, 40); autoInc.setBounds (342, 23, 38, 40); stepL.setBounds (408, 23, 40, 40); stepR.setBounds (451, 23, 40, 40); trD.setBounds (508, 23, 40, 40); trU.setBounds (551, 23, 40, 40); shL.setBounds (608, 23, 40, 40); shR.setBounds (651, 23, 40, 40); scale.setBounds (708, 24, 102, 36); length.setBounds (834, 24, 90, 36);
        shuffle.setBounds (846, 170, 96, 100); gate.setBounds (846, 284, 96, 100);
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        layout(); const auto q = e.position; const bool arp = view.isArp(); const int shown = view.selectedStep() >= 0 ? view.selectedStep() : 0;
        for (int i = 0; i < 16; ++i) if (steps[i].contains (q)) { const int s = shown / 16 * 16 + i; if (s < view.pattern().length) view.selectStep (s); return; }
        for (int i = 0; i < 4; ++i) if (parts[i].contains (q)) { if (i * 16 < view.pattern().length) view.selectStep (i * 16 + shown % 16 < view.pattern().length ? i * 16 + shown % 16 : i * 16); return; }
        if (note.contains (q)) { preview = ! preview; repaint(); return; }
        if (view.selectedStep() < 0) view.selectStep (0);
        const auto s = view.pattern().steps[(size_t) view.selectedStep()];
        for (int i = 0; i < 5; ++i) { if (octs[i].expanded (4.f, 10.f).contains (q)) { view.setStepOctave (i - 1); repaint(); return; } if (attrs[i].contains (q)) { held = 20 + i; if (i == 0) view.toggleFlag (1); else if (i == 1) view.toggleFlag (0); else if (i == 2) view.toggleFlag (2); else view.enterGate (i == 3 ? mn::Rest : mn::Tie, autoIncrement); repaint(); return; } }
        for (int i = 0; i < 12; ++i) if (keys[i].contains (q))
        {
            if (arp && i >= mn::maxArpIndex) return;
            held = i; const int n = arp ? i + 1 : (s.octave (false) + 1) * 12 + i;
            if (s.gate == mn::Note && (arp ? s.note == n : s.name() == i) && ! autoIncrement) view.enterGate (mn::Rest, false);
            else { if (preview && ! arp && ! proc.isRunning()) { sounding = mn::noteBase + n; proc.keyboardState.noteOn (1, sounding, s.accent ? 1.f : 0.7f); } view.enterNote (n, s.accent, s.slide, s.vib, autoIncrement); }
            repaint(); return;
        }
    }
    void mouseUp (const juce::MouseEvent&) override { release(); held = -1; repaint(); }

private:
    // metal knob for a value that is not a parameter
    struct FreeKnob : juce::Component
    {
        std::function<float()> get; std::function<void (float)> set; juce::String name; float y0 = 0, v0 = 0; bool drag = false; explicit FreeKnob (juce::String n) : name (std::move (n)) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
        void paint (juce::Graphics& g) override { const juce::Point<float> c { 48.f, 42.f }; knob::scale (g, c, 30.f, 11, 5.5f); knob::draw (g, knob::Type::Knob, c, 52.f, juce::degreesToRadians (-150.f + 300.f * get())); th::caption (g, drag ? juce::String (juce::roundToInt (get() * 100.f)) + "%" : name, { 0.f, 80.f, 96.f, 14.f }, 11.f); }
        void mouseDown (const juce::MouseEvent& e) override { y0 = e.position.y; v0 = get(); drag = true; repaint(); } void mouseDrag (const juce::MouseEvent& e) override { set (juce::jlimit (0.f, 1.f, v0 + (y0 - e.position.y) * 0.005f)); repaint(); } void mouseUp (const juce::MouseEvent&) override { drag = false; repaint(); }
    };
    static bool black (int i) { return i == 1 || i == 3 || i == 6 || i == 8 || i == 10; }
    void layout()
    {
        for (int i = 0; i < 16; ++i) steps[i] = { 10.f + 45.4f * (float) i, 110.f, 45.4f, 38.f }; for (int i = 0; i < 4; ++i) parts[i] = { 746.f + 47.5f * (float) i, 110.f, 47.5f, 38.f };
        const float kw = 66.f, x0 = 24.f; int w = 0; for (int i = 0; i < 12; ++i) { if (black (i)) keys[i] = { x0 + kw * (float) w - 21.f, 166.f, 42.f, 92.f }; else { keys[i] = { x0 + kw * (float) w + 9.f, 280.f, 48.f, 100.f }; ++w; } }
        note = { 14.f, 166.f, 24.f, 30.f }; for (int i = 0; i < 5; ++i) { octs[i] = { 540.f + 50.f * (float) i, 176.f, 16.f, 16.f }; attrs[i] = { 512.f + 64.f * (float) i, 296.f, 48.f, 84.f }; }
    }
    void release() { if (sounding >= 0) proc.keyboardState.noteOff (1, sounding, 0.f); sounding = -1; }
    void timerCallback() override { if (! isVisible()) return; ++blink; const int sig = proc.uiStep.load() * 131 + view.selectedStep() * 7 + proc.bankVersion.load() * 3 + view.slot() * 1009 + (blink & 8); if (sig != last) { last = sig; repaint(); shuffle.repaint(); gate.repaint(); } }
    MenekseProcessor& proc; PresetActions& actions; SeqPanel& panel; PatternView& view; Lcd name, scale, length; Pad exportB { {}, Pad::Face::A }, autoInc { {}, Pad::Face::White }, stepL { "<", Pad::Face::C, 17.f }, stepR { ">", Pad::Face::C, 17.f }, trD { "-", Pad::Face::B, 19.f }, trU { "+", Pad::Face::B, 19.f }, shL { "<", Pad::Face::A, 17.f }, shR { ">", Pad::Face::A, 17.f };
    FreeKnob shuffle { "SHUFFLE" }, gate { "STEP LEN" }; juce::Rectangle<float> steps[16], parts[4], keys[12], octs[5], attrs[5], note; int held = -1, sounding = -1, blink = 0, last = -1; bool autoIncrement = true, preview = true;
};
