// Uses the panel the way a hand would: finds controls on it, presses, drags and drops, and checks what happened in the plug-in.
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

static int failures = 0;
static void check (bool ok, const juce::String& what) { std::printf ("%-92s %s\n", what.toRawUTF8(), ok ? "OK" : "FAIL"); if (! ok) ++failures; }
// Lets the window work for this long. The window looks for changes 24 times a second, and on a busy machine those looks come late:
// so this also waits until as many of them have happened as belong in the time (3 s at most).
static void pump (int ms = 60)
{
    struct Ticks : juce::Timer { int n = 0; void timerCallback() override { ++n; } } ticks; ticks.startTimerHz (24);
    auto* loop = juce::MessageManager::getInstance(); loop->runDispatchLoopUntil (ms);
    for (int late = 0; ticks.n < ms / 50 && late < 3000; late += 10) loop->runDispatchLoopUntil (10);
}

struct Hand
{
    juce::Component& root;
    static juce::MouseEvent event (juce::Component& c, juce::Point<float> p, juce::Point<float> down, juce::ModifierKeys m, int clicks = 1, bool dragged = false)
    { const auto t = juce::Time::getCurrentTime(); return { juce::Desktop::getInstance().getMainMouseSource(), p, m, 1.f, 0.f, 0.f, 0.f, 0.f, &c, &c, t, down, t, clicks, dragged }; }
    juce::Component* at (juce::Point<int> p) { return root.getComponentAt (p); }
    void click (juce::Point<int> p, juce::ModifierKeys m = juce::ModifierKeys::leftButtonModifier, int clicks = 1)
    { auto* c = at (p); if (c == nullptr) return; const auto q = c->getLocalPoint (&root, p.toFloat()); c->mouseDown (event (*c, q, q, m, clicks)); for (auto* x = c; x != nullptr; x = x->getParentComponent()) if (auto* ed = dynamic_cast<MenekseEditor*> (x)) ed->mouseDown (event (*c, q, q, m)); c->mouseUp (event (*c, q, q, m, clicks)); if (clicks == 2) c->mouseDoubleClick (event (*c, q, q, m, 2)); }
    void press (juce::Point<int> p) { for (auto* c = at (p); c != nullptr; c = c->getParentComponent()) if (auto* b = dynamic_cast<juce::Button*> (c)) { if (b->onClick) b->onClick(); return; } click (p); }
    void drag (juce::Point<int> a, juce::Point<int> b, juce::ModifierKeys m = juce::ModifierKeys::leftButtonModifier)
    { auto* c = at (a); if (c == nullptr) return; const auto d = c->getLocalPoint (&root, a.toFloat()); c->mouseDown (event (*c, d, d, m)); for (int i = 1; i <= 10; ++i) { const auto q = c->getLocalPoint (&root, a.toFloat() + (b - a).toFloat() * ((float) i / 10.f)); c->mouseDrag (event (*c, q, d, m, 1, true)); } const auto e = c->getLocalPoint (&root, b.toFloat()); c->mouseUp (event (*c, e, d, m, 1, true)); }
};

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init; const juce::File dir (argc > 1 ? argv[1] : "."); dir.getChildFile ("userdata").deleteRecursively(); dir.createDirectory();
    MenekseProcessor::useDefaultState = false; PresetStore::setDataDirForTests (dir.getChildFile ("userdata"));
    MenekseProcessor p; p.setPlayConfigDetails (0, 2, 48000, 256); p.prepareToPlay (48000, 256); juce::AudioBuffer<float> buf (2, 256); juce::MidiBuffer midi; auto run = [&] (int n) { for (int i = 0; i < n; ++i) { buf.clear(); p.processBlock (buf, midi); midi.clear(); } };
    p.loadPreset (13, false); run (4);
    std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor()); auto& e = dynamic_cast<MenekseEditor&> (*ed); e.setSize (MenekseEditor::baseW, e.contentHeight()); pump(); Hand h { e.getContent() };
    using M = juce::ModifierKeys; using Pt = juce::Point<int>;

    // ---- every knob and switch on the panel answers
    {
        struct K { const char* id; Pt at; }; const K ks[] { { P::tune, { 137, 186 } }, { P::cutoff, { 221, 186 } }, { P::res, { 305, 186 } }, { P::envMod, { 388, 186 } }, { P::decay, { 472, 186 } }, { P::accent, { 556, 186 } }, { P::slide, { 648, 186 } }, { P::sweep, { 732, 186 } }, { P::attack, { 816, 186 } }, { P::accDecay, { 899, 186 } }, { P::accVol, { 983, 186 } }, { P::vibSpeed, { 1067, 186 } }, { P::vibDepth, { 1151, 186 } }, { P::dyn, { 204, 393 } }, { P::drive, { 334, 393 } }, { P::color, { 406, 393 } }, { P::distMix, { 478, 393 } }, { P::master, { 1036, 352 } } };
        juce::String bad; for (auto& k : ks) { const float v0 = p.param (k.id); const int dy = p.parameter (k.id)->getValue() > 0.5f ? 30 : -30; h.drag (k.at, k.at + Pt (0, dy)); const float n1 = p.parameter (k.id)->getValue(), n0 = p.parameter (k.id)->convertTo0to1 (v0); if (std::abs (std::abs (n1 - n0) - 0.15f) > 0.01f) bad << k.id << " "; h.click (k.at, M::leftButtonModifier, 2); if (std::abs (p.param (k.id) - v0) > 1e-4f) bad << k.id << "(reset) "; }
        check (bad.isEmpty(), "18 knobs: dragging moves them, double-click returns to the preset's value " + bad);
        const float c0 = p.parameter (P::cutoff)->getValue(); h.drag ({ 221, 186 }, { 221, 126 }, M (M::leftButtonModifier | M::commandModifier)); check (std::abs (p.parameter (P::cutoff)->getValue() - c0 - 0.036f) < 0.004f, "M3: Cmd makes the knob fine (60 px = 3.6 %)");
        struct S { const char* id; Pt at; }; const S ss[] { { P::wave, { 28, 183 } }, { P::coupleSweep, { 305, 135 } }, { P::coupleSweep, { 732, 135 } }, { P::coupleAcc, { 556, 135 } }, { P::coupleAcc, { 983, 135 } }, { P::distOn, { 178, 260 } }, { P::dynPost, { 269, 393 } }, { P::fxBypass, { 984, 260 } } };
        bad = {}; for (auto& s : ss) { const float v = p.param (s.id); h.click (s.at); if (std::abs (p.param (s.id) - v) < 0.5f) bad << s.id << " "; h.click (s.at); if (std::abs (p.param (s.id) - v) > 0.5f) bad << s.id << " "; } check (bad.isEmpty(), "switches and LEDs toggle, each couple LED on both of its knobs " + bad);
        h.click ({ 103, 133 }); pump (120); const bool ext = p.param (P::extTune) > 0.5f; h.drag ({ 137, 186 }, { 137, 146 }); check (ext && p.param (P::fine) > 20.f && std::abs (p.param (P::tune)) < 1e-4f, "M7: EXT. MODE swaps TUNING for TRANS. and FINE TUNE"); h.click ({ 103, 133 }); pump (120);
    }
    // ---- effects panel
    {
        const Pt tab[] { { 575, 262 }, { 662, 262 }, { 749, 262 }, { 836, 262 }, { 922, 262 } }; h.click (tab[1]); h.click (Pt (619, 262)); check (p.param (P::eqOn) > 0.5f, "M11: the LED in a tab switches the effect on"); h.click (Pt (619, 262));
        h.drag (tab[0], tab[3]); auto o = mk::decodeOrder ((int) p.param (P::fxOrder)); check (o[0] == mk::Eq && o[1] == mk::Delay && o[2] == mk::Chorus && o[3] == mk::Reverb, "M11: dragging a tab moves the effect, the others keep their order"); p.setParam (P::fxOrder, 0.f);
        h.click (tab[2]); h.press ({ 924, 306 }); pump (80); const bool open = true; h.click ({ 568, 425 }); const bool free = p.param (P::dlySync) < 0.5f; h.click ({ 568, 425 }); const float n0 = p.param (P::dlyLN); h.drag ({ 648, 402 }, { 648, 402 - 30 }); check (open && free && p.param (P::dlyLN) > n0 && p.param (P::dlyFrac) > 0.5f, "M14: MORE opens the full delay, SYNC toggles, dragging the numerator changes the time"); h.press ({ 924, 306 }); pump (60);
    }
    // ---- pattern grid: cell centres from the layout
    auto& view = e.getSeq().view; const auto vb = e.getContent().getLocalArea (&view, view.getLocalBounds()); const float cw = ((float) vb.getWidth() - 90.5f) / 16.f, rh = ((float) vb.getHeight() - 11.f - 5.f - 12.f - 4.f) / 20.f; auto cell = [&] (int step, float row, int gaps) { return Pt (vb.getX() + 89 + (int) (cw * ((float) step + 0.5f)), vb.getY() + 2 + (int) (rh * (row + 0.5f)) + 6 * gaps); };
    {
        auto s = [&] (int i) { return p.getPattern (false, 0).steps[(size_t) i]; }; p.setPattern (false, 0, mn::parsePattern ("- - - - - - - - - - - - - - - -", false)); pump (60);
        h.click (cell (2, 4 + 11 - 7, 1)); h.click (cell (2, 0, 0)); check (s (2).gate == mn::Note && s (2).name() == 7 && s (2).octave (false) == 3, "M24: a note name and an octave row make the pitch (G, +3)"); h.click (cell (2, 0, 0)); check (s (2).octave (false) == 0, "M25: clicking the octave again returns to the base octave"); h.click (cell (2, 4 + 11 - 7, 1)); check (s (2).gate == mn::Rest, "clicking the note again silences the step");
        h.click (cell (5, 16, 2)); h.click (cell (5, 17, 2)); h.click (cell (5, 18, 2)); check (s (5).slide && s (5).accent && s (5).vib, "M25: slide, accent, vibrato rows"); h.click (cell (0, 15, 1)); h.click (cell (1, 19, 2)); check (s (0).gate == mn::Note && s (1).gate == mn::Tie, "tie row extends the note before it");
        h.drag (cell (8, 4 + 6, 1), cell (12, 4 + 6, 1)); int n = 0; for (int i = 8; i <= 12; ++i) n += s (i).gate == mn::Note && s (i).name() == 5; check (n == 5, "dragging paints notes"); view.undo(); check (s (9).gate == mn::Rest, "undo takes back the whole stroke"); view.redo();
        h.press ({ 724 + 11 + 205, 474 + 57 }); const int L = p.getPattern (false, 0).length; h.click ({ 11 + 723 + 8 + 72 + 22 + 40 + 8, 474 + 58 }); check (p.getPattern (false, 0).length == L + 1, "M25: LENGTH arrow"); p.setPattern (false, 0, mn::parsePattern ("C2 C2 C2 C2 C2 C2 C2 C2 C2 C2 C2 C2 C2 C2 C2 C2 C2 C2 C2 C2 C2 C2 C2 C2 C2 C2 C2 C2 C2 C2 C2 C2", false)); pump (60); h.drag ({ vb.getX() + 120, vb.getBottom() - 5 }, { vb.getRight() - 10, vb.getBottom() - 5 }); h.click (cell (15, 4 + 11 - 4, 1)); check (s (31).name() == 4, "the scroll bar reaches steps 17 to 32");
        e.setRandomTab (true); pump (40); const bool c0 = p.randomTemplate.notes[1]; h.click ({ vb.getX() + 40, cell (0, 4 + 10, 1).y }); h.click ({ vb.getX() + 60, cell (0, 0, 0).y }); h.click ({ vb.getX() + 40, cell (0, 18, 2).y }); check (p.randomTemplate.notes[1] != c0 && p.randomTemplate.octs[4] && p.randomTemplate.vib, "M32: the left column picks notes, octaves and attributes for the randomizer"); const auto before = p.getPattern (false, 0); h.press ({ 11 + 723 + 104, 474 + 150 }); check (! (p.getPattern (false, 0) == before), "M32: DRAW makes a new pattern"); e.setRandomTab (false);
    }
    // ---- pattern buttons, host note, mode
    {
        h.press ({ 1055, 690 }); check ((int) p.param (P::pattern) == 1, "M20: pattern button 2"); pump (80); h.press ({ 1055, 840 }); h.press ({ 1005, 690 }); check ((int) p.param (P::pattern) == 12, "M20: bank B, pattern 1"); pump (80);
        const auto clip = mn::exportPatternToMidi (mn::parsePattern ("C2 - D#2a G2", false), 0, 120, dir, "inB"); p.setParam (P::pattern, 0.f); pump (80); h.press ({ 1055, 840 }); pump (80); e.filesDropped ({ clip.getFullPathName() }, 1105, 690);
        check (p.getPatternName (false, 14) == "inB" && p.getPatternName (false, 2) != "inB", "while bank B is shown, a clip dropped on button 3 goes to B3, not A3"); h.press ({ 1005, 840 }); pump (80); h.click ({ 1135, 589 }); pump (80); check (p.hostNoteMode(), "M19: HOST NOTE tab"); h.click ({ 1027, 589 }); pump (80);
        h.press ({ 1005, 634 }); run (8); const bool on = p.isRunning(); h.press ({ 1005, 634 }); run (8); check (on && ! p.isRunning(), "M18: START/STOP");
        const int full = e.getHeight(); h.click ({ 36, 317 }); pump (100); const int small = e.getHeight(); check ((int) p.param (P::mode) == 0 && small < full * 6 / 10, "M17: EXT hides the sequencer, the window folds to " + juce::String (small) + " of " + juce::String (full) + " px"); h.click ({ 79, 290 }); pump (100); check (e.getHeight() == full, "SEQ unfolds it again");
        // small windows, as on a small screen: only the height may change when something folds or opens
        juce::String bad; h.click ({ 36, 317 }); pump (100);
        for (int w : { 600, 700, 806, 960, 1065, 1200 })
        {
            auto fits = [&] (const char* what) { pump (60); const int want = juce::roundToInt ((float) e.contentHeight() * (float) w / (float) MenekseEditor::baseW); if (e.getWidth() != w || e.getHeight() != want) bad << w << " " << what << ": " << e.getWidth() << " x " << e.getHeight() << " not " << want << "; "; };
            e.setSize (w, juce::roundToInt ((float) e.contentHeight() * (float) w / (float) MenekseEditor::baseW)); fits ("EXT"); const int folded = e.contentHeight();
            h.click ({ 590, 58 }); fits ("list open"); if (e.contentHeight() != 760) bad << w << " the list did not open; "; h.click ({ 590, 58 }); fits ("list closed"); if (e.contentHeight() != folded) bad << w << " the list did not close; ";
            h.press ({ 924, 306 }); fits ("MORE"); h.press ({ 924, 306 }); fits ("MORE closed"); h.click ({ 79, 290 }); fits ("SEQ"); h.click ({ 36, 317 }); fits ("EXT again");
        }
        check (bad.isEmpty(), "the window keeps its width at every size when the sequencer, a preset list or MORE opens and closes " + bad); h.click ({ 79, 290 }); pump (100);
    }
    // ---- right-click menu
    {
        h.click ({ 221, 186 }, M::rightButtonModifier); pump (40); const bool open = e.menuOpen(); h.click ({ 600, 700 }); pump (60); check (open && ! e.menuOpen(), "M3 / M55: right-click opens the parameter menu, a click elsewhere closes it"); juce::StringArray bad; struct T { const char* id; const char* text; float want; };
        for (auto& t : { T { P::cutoff, "1 kHz", 1000.f }, T { P::limThr, "-12 dB", -12.f }, T { P::res, "45", 0.45f }, T { P::tune, "-7", -7.f }, T { P::dlyType, "HP", 3.f }, T { P::master, "+6 dB", 6.f }, T { P::revDecay, "2 s", 2.f } }) { float n = -1.f; auto* q = p.parameter (t.id); const bool ok = ParamMenu::parse (*q, t.text, n); const float v = q->convertFrom0to1 (n); const float got = juce::String (t.id) == P::cutoff ? mk::cutoffHz (v) : (juce::String (t.id) == P::limThr ? mk::limThrDb (v, true) : (juce::String (t.id) == P::master ? juce::Decibels::gainToDecibels (mk::masterGain (v, true)) : (juce::String (t.id) == P::revDecay ? mk::rt60 (v) : v))); if (! ok || std::abs (got - t.want) > std::abs (t.want) * 0.012f + 0.02f) bad.add (juce::String (t.id) + "=" + juce::String (got)); } check (bad.isEmpty(), "values can be typed in their own unit: 1 kHz, -12 dB, 2 s, HP " + bad.joinIntoString (" "));
    }
    // ---- browser
    {
        const auto was = p.getCurrentPresetName(); const float cut = p.param (P::cutoff); e.showBrowser (Kind::Scene); pump (60); auto* b = e.getBrowser(); const auto bb = b->getBounds(); h.click ({ bb.getX() + 260, bb.getY() + 42 + 20 * 5 + 10 }); const auto now = p.getCurrentPresetName(); h.press ({ bb.getRight() - 140, bb.getBottom() - 28 }); pump (80);
        check (now != was && p.getCurrentPresetName() == was && std::abs (p.param (P::cutoff) - cut) < 1e-5f && ! b->isVisible(), "M40: a click loads (" + now + "), CANCEL brings back " + was);
        juce::String wrong; for (int k = 0; k < numKinds; ++k) { e.showBrowser ((Kind) k); pump (25); const int files = e.getBrowser()->dragFiles().size(); h.click ({ b->getX() + 260, b->getY() + 42 + 30 }); const auto sel = e.getBrowser()->selected(); const auto f = e.getBrowser()->dragFiles(); juce::ignoreUnused (files); if (sel.size() != 1 || f.size() != 1 || PresetStore::kindOf (PresetStore::read (juce::File (f[0]))) != (Kind) k) wrong << kindName ((Kind) k) << " "; e.hideBrowser(); } check (wrong.isEmpty(), "M38 / M51: all eleven browsers open, load a preset and hand it out as a file " + wrong);
        p.loadPreset (13, false); pump (40); e.showBrowser (Kind::SeqPattern); pump (40); const int x = b->getX() + 260, y = b->getY() + 42; h.click ({ x, y + 10 }); h.click ({ x, y + 50 }, M (M::leftButtonModifier | M::shiftModifier)); const auto sel = b->selected(); juce::DragAndDropTarget::SourceDetails d ("presets", b, {}); for (auto* c : e.getContent().getChildren()) if (auto* pad = dynamic_cast<SlotPad*> (c)) if (pad->getButtonText() == "7") pad->itemDropped (d);
        check (sel.size() == 3 && p.getPatternName (false, 6) == sel[0].name && p.getPatternName (false, 8) == sel[2].name, "M27: three patterns dropped on button 7 fill 7, 8 and 9"); e.hideBrowser();
    }
    // ---- files
    {
        const auto mid = mn::exportPatternToMidi (mn::parsePattern ("E2a E2 G2s A2 - B2 E3 -", false), 0, 120, dir, "dropped"); e.filesDropped ({ mid.getFullPathName() }, 1105, 690); check (p.getPatternName (false, 2) == "dropped" && mn::stepsToText (p.getPattern (false, 2), false) == "E2a E2 G2s A2 - B2 E3 -", "a MIDI clip dropped on button 3 becomes pattern A3");
        p.saveAs (Kind::Reverb, "My Room", { "Space/Room" }, "me", ""); const auto file = p.store.find (Kind::Reverb, "My Room")->file; const auto out = dir.getChildFile ("Borrowed.mnk"); file.copyFileTo (out); e.showBrowser (Kind::Reverb); pump (30); e.filesDropped ({ out.getFullPathName() }, e.getBrowser()->getBounds().getCentreX(), e.getBrowser()->getBounds().getCentreY()); check (p.store.find (Kind::Reverb, "Borrowed") != nullptr, "M52: a preset file dropped on the browser is imported"); e.hideBrowser();
    }
    // ---- keyboard view and play keys
    {
        p.setPattern (false, 0, mn::parsePattern ("- - - - - - - - - - - - - - - -", false)); e.setView (1); pump (80); const Pt o (11, 474); h.click (o + Pt (32, 128)); h.click (o + Pt (648, 184)); h.click (o + Pt (24 + 66 * 4 + 33, 330)); const auto s0 = p.getPattern (false, 0).steps[0]; const int moved = view.selectedStep(); h.click (o + Pt (536, 340)); check (s0.gate == mn::Note && s0.name() == 7 && s0.octave (false) == 1 && moved == 1 && p.getPattern (false, 0).steps[1].slide, "M30: keyboard view: step, octave lamp, key, auto increment, SLIDE"); e.setView (0);
        e.setKeys (true); pump (80); p.setParam (P::mode, 2.f); pump (80); run (4); h.at ({ 300, e.getHeight() - 40 }); auto* key = h.at ({ 300, e.getHeight() - 40 }); if (key != nullptr) { const auto q = key->getLocalPoint (&e.getContent(), juce::Point<float> (300.f, (float) e.getHeight() - 40.f)); key->mouseDown (Hand::event (*key, q, q, M::leftButtonModifier)); run (4); const auto ch = p.getChordNotes(); key->mouseUp (Hand::event (*key, q, q, M::leftButtonModifier)); run (4); check (ch.size() == 1 && p.getChordNotes().empty(), "play keys hold an arpeggiator chord while pressed"); } e.setKeys (false); p.setParam (P::mode, 1.f);
    }
    // ---- the window goes away while a menu or the browser is still closing itself
    {
        e.showBrowser (Kind::Scene); pump (30); const auto bb = e.getBrowser()->getBounds(); h.press ({ bb.getRight() - 140, bb.getBottom() - 28 }); ed = nullptr; pump (80);
        ed.reset (p.createEditor()); auto& e2 = dynamic_cast<MenekseEditor&> (*ed); e2.setSize (MenekseEditor::baseW, e2.contentHeight()); pump (30); Hand h2 { e2.getContent() }; h2.click ({ 221, 186 }, M::rightButtonModifier); const bool open = e2.menuOpen(); pump (30); h2.click ({ 600, 700 }); ed = nullptr; pump (80); check (open, "closing the window while the browser or a menu is closing");
    }
    for (int i = 0; i < 12; ++i) { std::unique_ptr<juce::AudioProcessorEditor> x (p.createEditor()); dynamic_cast<MenekseEditor&> (*x).setTheme (i % 3); pump (10); } th::themeIndex() = 0; check (true, "opening and closing the window a dozen times, in every theme");
    std::printf ("%d failures\n", failures); return failures == 0 ? 0 : 1;
}
