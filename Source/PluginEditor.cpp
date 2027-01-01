#include "PluginEditor.h"

MenekseEditor::MenekseEditor (MenekseProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    loadSettings(); lnf.refresh(); setLookAndFeel (&lnf); addAndMakeVisible (content);

    // ------------------------------------------------------------------ scene, synthesis, name plate
    gear = add<Gear>(); gear->onClick = [this] { showMenu(); };
    auto display = [this] (Kind k) { auto* d = add<Lcd>(); d->size = 17.f; d->text = [this, k] { return proc.unitName (k); }; d->onClick = [this, k] { showBrowser (k); }; d->onStep = [this, k] (int dir) { stepPreset (k, dir); }; d->onRightClick = [this, d, k] { presetMenu (*d, k); }; return d; };
    scene = display (Kind::Scene); synth = display (Kind::Synth); scene->setTooltip ("Scene: sound, all patterns and the play mode"); synth->setTooltip ("Synthesis: the sound only, your patterns stay");
    saveScene = add<Pad> ("", Pad::Face::A); saveScene->onClick = [this] { savePreset (Kind::Scene); }; saveSynth = add<Pad> ("", Pad::Face::A); saveSynth->onClick = [this] { savePreset (Kind::Synth); };
    hood = add<Hood> (proc, *this, *this);

    // ------------------------------------------------------------------ synthesis row
    wave = add<SlideSwitch> (proc, *this, P::wave, 0);
    ext = add<LedSwitch> (proc, *this, P::extTune, "EXT. MODE"); const float ky = 186.f; float x = 137.f; const float dx = 83.8f;
    tune = knob (P::tune, "TUNING", x, ky); fine = knob (P::fine, "FINE TUNE", x, ky); trans = add<ValueLcd> (proc, *this, P::transSt, 16.f);
    for (auto& [id, cap] : { std::pair { P::cutoff, "CUT OFF" }, std::pair { P::res, "RESONANCE" }, std::pair { P::envMod, "ENVMOD" }, std::pair { P::decay, "DECAY" }, std::pair { P::accent, "ACCENT" } }) knob (id, cap, x += dx, ky);
    x = 648.f; knob (P::slide, "SLIDE TIME", x, ky); sweep = knob (P::sweep, "SWEEP AMT.", x += dx, ky); knob (P::attack, "ENV. ATTACK", x += dx, ky); knob (P::accDecay, "ACC. DECAY", x += dx, ky); accVol = knob (P::accVol, "ACC. VOL.", x += dx, ky); knob (P::vibSpeed, "VIB. SPEED", x += dx, ky); knob (P::vibDepth, "VIB. DEPTH", x += dx, ky);
    for (float lx : { 137.f + 2 * dx, 648.f + dx }) { auto* l = add<LedSwitch> (proc, *this, P::coupleSweep); l->setBounds ((int) lx - 10, 125, 20, 20); }
    for (float lx : { 137.f + 5 * dx, 648.f + 4 * dx }) { auto* l = add<LedSwitch> (proc, *this, P::coupleAcc, "", LedSwitch::Tone::Cyan); l->setBounds ((int) lx - 10, 125, 20, 20); }

    // ------------------------------------------------------------------ play mode, distortion, effects, master
    mode = add<ModeSelector> (proc, *this); keysBtn = add<Pad> ("KEYS", Pad::Face::Dark, 10.f); keysBtn->onClick = [this] { setKeys (! proc.keysOpen); }; keysBtn->setTooltip ("Play keys under the panel");
    add<LedSwitch> (proc, *this, P::distOn, "ACTIVE")->setBounds (168, 250, 80, 20);
    model = add<Lcd>(); model->size = 16.f; model->text = [this] { const int m = (int) std::lround (proc.param (P::distModel)); return proc.param (P::distSeries) > 0.5f ? mk::acidNames()[m] : mk::distNames()[m]; }; model->sub = [this] { return mk::seriesNames()[(int) std::lround (proc.param (P::distSeries))].toUpperCase(); }; model->onClick = [this] { showModels(); };
    model->onRightClick = [this] { paramMenu (*model, P::distModel); }; model->onStep = [this] (int d) { const int i = ((int) std::lround (proc.param (P::distSeries)) * 19 + (int) std::lround (proc.param (P::distModel)) + d + 38) % 38; proc.setParam (P::distSeries, (float) (i / 19)); proc.setParam (P::distModel, (float) (i % 19)); };
    const float my = 393.f; knob (P::dyn, "DYNAMICS", 204.f, my, 54.f); add<SlideSwitch> (proc, *this, P::dynPost, 1)->setBounds (258, 371, 23, 44); knob (P::drive, "DRIVE", 334.f, my, 54.f); knob (P::color, "COLOR", 406.f, my, 54.f); knob (P::distMix, "MIX", 478.f, my, 54.f);
    add<LedSwitch> (proc, *this, P::fxBypass, "BYPASS FX")->setBounds (974, 250, 110, 20); knob (P::master, "VOLUME", 1036.f, 352.f, 98.f, 21, 91.f); vu = add<VuMeter> (proc);

    // ------------------------------------------------------------------ sequencer
    seq = add<SeqPanel> (proc, *this); keyboard = add<KeyboardView> (proc, *this, *seq); keyboard->onExport = [this] { proc.seqView = 0; syncMode(); seq->setExport (true); }; strip = add<KeyStrip> (proc, seq->view); auto& view = seq->view;
    copyB = add<Pad> ("", Pad::Face::A); copyB->onClick = [this, &view] { clipboard = view.pattern(); clipArp = view.isArp(); hasClip = true; juce::SystemClipboard::copyTextToClipboard (mn::patternToText (clipboard, clipArp)); };
    pasteB = add<Pad> ("", Pad::Face::B); pasteB->onClick = [this, &view] { const auto t = juce::SystemClipboard::getTextFromClipboard(); if (t.containsChar (';') && t.contains ("sc=")) view.setPattern (mn::parsePattern (t, view.isArp())); else if (hasClip && clipArp == view.isArp()) view.setPattern (clipboard); };
    clearB = add<Pad> ("", Pad::Face::C); clearB->onClick = [&view] { view.clear(); };
    startB = add<Pad> ("", Pad::Face::C); startB->ledState = [this] { return proc.isRunning() ? 1 : 0; }; startB->onClick = [this] { proc.startStop(); }; startB->onRightClick = [this] { paramMenu (*startB, P::run); };
    followB = add<Pad> ("", Pad::Face::White); followB->ledState = [this] { return proc.followPattern.load() ? 1 : 0; }; followB->onClick = [this] { proc.followPattern.store (! proc.followPattern.load()); }; followB->setTooltip ("The editor shows the pattern that is playing");
    latchB = add<Pad> ("LATCH", Pad::Face::White, 11.f); latchB->ledState = [this] { return proc.param (P::arpLatch) > 0.5f ? 1 : 0; }; latchB->onClick = [this] { proc.setParam (P::arpLatch, proc.param (P::arpLatch) > 0.5f ? 0.f : 1.f); }; latchB->onRightClick = [this] { paramMenu (*latchB, P::arpLatch); }; chordB = add<Pad> ("CLR CHORD", Pad::Face::Dark, 10.f); chordB->onClick = [this] { proc.clearChord(); };
    tempo = add<Lcd>(); tempo->size = 13.f; tempo->just = juce::Justification::centred; tempo->text = [this] { return proc.uiHostPlaying.load() ? juce::String (proc.uiBpm.load(), 1) + " HOST" : juce::String (proc.param (P::tempo), 1) + " BPM"; }; tempo->onRightClick = [this] { paramMenu (*tempo, P::tempo); }; tempo->onClick = [this] { paramMenu (*tempo, P::tempo); }; tempo->onStep = [this] (int d) { proc.setParam (P::tempo, juce::jlimit (50.f, 220.f, std::round (proc.param (P::tempo)) + (float) d)); }; tempo->setTooltip ("Tempo while the host is stopped. Click to type, wheel or arrows to change.");
    for (int i = 0; i < 2; ++i) { auto* t = tabs[i] = add<Ghost>(); t->onClick = [this, i] { proc.setParam (P::trig, (float) i); }; t->onRight = [this, t] { paramMenu (*t, P::trig); }; }
    seqGear = add<Gear>(); seqGear->onClick = [this] { showSeqMenu(); };
    for (int i = 0; i < 12; ++i)
    {
        auto* b = pads[i] = add<SlotPad> (juce::String (i + 1), Pad::Face::White, 16.f); b->onClick = [this, i] { proc.setParam (P::pattern, (float) (bank * 12 + i)); }; b->onRightClick = [this, b] { paramMenu (*b, P::pattern); }; b->onPresetDrop = [this, i] { dropPresetsOn (bank * 12 + i); };
        // red = playing (or selected while stopped), blue = waiting for the current pattern to end, or being edited while another one plays
        b->ledState = [this, i] { const int s = bank * 12 + i; const bool sel = proc.editSlot() == s, run = proc.isRunning(); if (run && proc.uiPattern.load() == s) return 1; if (! sel) return 0; return run || proc.hostNoteMode() ? 2 : 1; };
    }
    for (int i = 0; i < 4; ++i) { banks[i] = add<Pad> (juce::String::charToString ((juce::juce_wchar) ('A' + i)), Pad::Face::Dark, 16.f); banks[i]->onClick = [this, i] { bank = i; }; banks[i]->ledState = [this, i] { if (bank == i) return 1; return proc.isRunning() && proc.uiPattern.load() / 12 == i ? (blink & 4 ? 1 : 0) : 0; }; }
    lower = { seq, keyboard, copyB, pasteB, clearB, startB, followB, latchB, chordB, tempo, seqGear }; for (auto* b : pads) lower.add (b); for (auto* b : banks) lower.add (b); for (auto* t : tabs) lower.add (t);
    fx_ = add<FxPanel> (proc, *this, *this); fx_->onSize = [this] { layout(); updateHeight(); };
    content.addChildComponent (tip); content.addMouseListener (this, true);

    layout(); syncMode(); syncTuning(); setResizable (true, true); applyUiScale(); startTimerHz (24);
}

MenekseEditor::~MenekseEditor() { stopTimer(); content.removeMouseListener (this); setLookAndFeel (nullptr); }

void MenekseEditor::mouseDown (const juce::MouseEvent& e)
{
    if (menu == nullptr) return;
    if (menuFresh) { menuFresh = false; return; }                               // the click that opened it
    if (e.eventComponent != menu.get() && ! menu->isParentOf (e.eventComponent)) { juce::Component::SafePointer<MenekseEditor> safe (this); juce::MessageManager::callAsync ([safe] { if (safe != nullptr) safe->menu = nullptr; }); }
}

// ---- size -------------------------------------------------------------------------------------------------------
int MenekseEditor::contentHeight() const
{
    int h = (int) std::lround (proc.param (P::mode)) == 0 ? upperH : baseH;                 // EXT: the sequencer is folded away
    if (h == upperH && fx_ != nullptr && fx_->isOpen()) h = 247 + FxPanel::tallH + 6;
    if (browser != nullptr && browser->isVisible()) h = juce::jmax (h, 760);
    return h + (proc.keysOpen ? stripH : 0);
}

// Straight to the constrainer. setResizeLimits would also push the window, while it still has its old height, into the new limits:
// below 82 % of full size that made it narrower each time a preset list was opened in EXT mode.
void MenekseEditor::setLimits (int h)
{
    auto* c = getConstrainer(); c->setFixedAspectRatio ((double) baseW / (double) h); c->setSizeLimits (baseW * 5 / 10, h * 5 / 10, baseW * 2, h * 2);
}

void MenekseEditor::updateHeight()
{
    const int h = contentHeight(); const float scale = (float) getWidth() / (float) baseW; content.setSize (baseW, h); layout();
    setLimits (h); const int want = juce::roundToInt ((float) h * scale); if (getHeight() != want) setSize (getWidth(), want); content.repaint();
}

void MenekseEditor::applyUiScale()
{
    float s = (float) proc.uiScalePercent / 100.f;
    if (proc.uiScalePercent <= 0) { s = 1.f; if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) s = juce::jmin (1.f, (float) d->userBounds.getHeight() * 0.88f / (float) (baseH + (proc.keysOpen ? stripH : 0)), (float) d->userBounds.getWidth() * 0.95f / (float) baseW); }
    const int h = contentHeight(); content.setSize (baseW, h); setLimits (h); setSize (juce::roundToInt ((float) baseW * s), juce::roundToInt ((float) h * s));
}
void MenekseEditor::resized() { content.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) baseW)); }

void MenekseEditor::layout()
{
    gear->setBounds (4, 3, 26, 26); scene->setBounds (30, 40, 327, 37); saveScene->setBounds (316, 84, 42, 27); synth->setBounds (428, 40, 327, 37); saveSynth->setBounds (714, 84, 42, 27); hood->setBounds (794, 0, Hood::W, Hood::H);
    wave->setBounds (17, 162, 22, 42); ext->setBounds (94, 124, 96, 18); trans->setBounds (48, 166, 46, 36); mode->setBounds (0, 266, 158, 180); keysBtn->setBounds (8, 254, 42, 22); model->setBounds (176, 293, 327, 36); vu->setBounds (1114, 292, 76, 158);
    fx_->setBounds (519, 246, FxPanel::W, fx_->isOpen() ? FxPanel::tallH : FxPanel::shortH); fx_->toFront (false); tip.toFront (false);
    seq->setBounds (11, 474, SeqPanel::W, SeqPanel::H); keyboard->setBounds (11, 474, SeqPanel::W, SeqPanel::H);
    copyB->setBounds (1000, 486, 42, 46); pasteB->setBounds (1060, 486, 42, 46); clearB->setBounds (1120, 486, 42, 46); startB->setBounds (984, 612, 42, 46); followB->setBounds (984, 612, 42, 46); latchB->setBounds (980, 575, 98, 28); chordB->setBounds (1081, 575, 100, 28); tempo->setBounds (1036, 632, 104, 28); seqGear->setBounds (1150, 634, 24, 24);
    for (int i = 0; i < 12; ++i) pads[i]->setBounds (984 + (i % 4) * 50, 668 + (i / 4) * 50, 42, 46); for (int i = 0; i < 4; ++i) banks[i]->setBounds (984 + i * 50, 818, 42, 46);
    for (int i = 0; i < 2; ++i) tabs[i]->setBounds (974 + 107 * i, 572, 107, 34);
    strip->setBounds (12, contentHeight() - stripH + 2, baseW - 24, stripH - 6); if (browser != nullptr) { const auto k = browser->currentKind(); const bool pat = k == Kind::SeqPattern || k == Kind::ArpPattern; browser->setBounds (pat ? juce::Rectangle<int> (4, 244, 958, baseH - 250) : juce::Rectangle<int> (4, 118, baseW - 8, juce::jmin (contentHeight(), baseH) - 124)); browser->toFront (false); }
    if (menu != nullptr) menu->toFront (false);
}

// ---- mode dependent parts ----------------------------------------------------------------------------------------
void MenekseEditor::syncMode()
{
    lastMode = (int) std::lround (proc.param (P::mode)); lastTrig = proc.hostNoteMode() ? 1 : 0; const bool ex = lastMode == 0, arp = lastMode == 2, host = proc.hostNoteMode();
    for (auto* c : lower) c->setVisible (! ex);
    if (! ex) { seq->setVisible (proc.seqView == 0); keyboard->setVisible (proc.seqView == 1); startB->setVisible (! host); followB->setVisible (host); latchB->setVisible (arp); chordB->setVisible (arp); for (auto* t : tabs) t->setVisible (! arp); }
    seq->view.showSelection = proc.keysOpen || proc.seqView == 1; strip->setVisible (proc.keysOpen); keysBtn->latched = proc.keysOpen; if (getWidth() > 0) updateHeight(); content.repaint();
}
void MenekseEditor::syncTuning() { const bool e = proc.param (P::extTune) > 0.5f; tune->setVisible (! e); fine->setVisible (e); trans->setVisible (e); content.repaint (0, 120, 200, 130); }

void MenekseEditor::timerCallback()
{
    ++blink; const int m = (int) std::lround (proc.param (P::mode));
    if (m != lastMode || (proc.hostNoteMode() ? 1 : 0) != lastTrig || strip->isVisible() != proc.keysOpen) syncMode();
    if ((proc.param (P::extTune) > 0.5f) != fine->isVisible()) syncTuning();
    sweep->setDimmed (proc.param (P::coupleSweep) > 0.5f); accVol->setDimmed (proc.param (P::coupleAcc) > 0.5f);
    const int slot = proc.editSlot(); if (slot != lastSlot) { if (slot / 12 != bank) bank = slot / 12; lastSlot = slot; }
    if (proc.wideRanges() != lastWide) { lastWide = proc.wideRanges(); content.repaint(); }
    const int s = (proc.isRunning() ? 1 : 0) + proc.uiPattern.load() * 2 + slot * 128 + bank * 8192 + (proc.followPattern.load() ? 65536 : 0) + (proc.param (P::arpLatch) > 0.5f ? 131072 : 0) + ((blink & 4) != 0 && proc.isRunning() && proc.uiPattern.load() / 12 != bank ? 262144 : 0);
    if (s != sig) { sig = s; for (auto* b : pads) b->repaint(); for (auto* b : banks) b->repaint(); startB->repaint(); followB->repaint(); latchB->repaint(); }
    if (m == 2 && (blink % 6) == 0) content.repaint (972, 535, 220, 40);
}

// ---- value read-out and parameter menu -----------------------------------------------------------------------------
void MenekseEditor::showTip (juce::Component& at, const juce::String& t)
{
    const int w = juce::jmax (52, (int) juce::GlyphArrangement::getStringWidth (th::print_ (13.f), t) + 20); const auto r = content.getLocalArea (&at, at.getLocalBounds()); tip.text = t; int y = r.getY() - 20; if (y < 2) y = r.getBottom() + 2;
    tip.setBounds (juce::jlimit (2, baseW - w - 2, r.getCentreX() - w / 2), y, w, 25); tip.setVisible (true); tip.toFront (false); tip.repaint();
}
void MenekseEditor::showParamMenu (const juce::String& id, juce::Point<int> at)
{
    hideTip(); menu = std::make_unique<ParamMenu> (proc, id, [safe = juce::Component::SafePointer<MenekseEditor> (this)] { if (safe != nullptr) safe->menu = nullptr; }); content.addAndMakeVisible (*menu);
    menu->setTopLeftPosition (juce::jlimit (4, baseW - ParamMenu::W - 4, at.x), juce::jlimit (4, content.getHeight() - ParamMenu::H - 4, at.y)); menu->toFront (true);
}
void MenekseEditor::paramMenu (juce::Component& at, const juce::String& id) { const auto r = content.getLocalArea (&at, at.getLocalBounds()); menuFresh = true; showParamMenu (id, { r.getCentreX() + 14, r.getCentreY() - 30 }); }

// ---- presets --------------------------------------------------------------------------------------------------------
void MenekseEditor::showBrowser (Kind k)
{
    if (browser != nullptr && browser->isVisible() && browser->currentKind() == k) { hideBrowser(); return; }
    if (browser == nullptr) { browser = std::make_unique<Browser> (proc, [safe = juce::Component::SafePointer<MenekseEditor> (this)] { if (safe != nullptr) safe->hideBrowser(); }); content.addChildComponent (*browser); }
    hideTip(); browser->setVisible (true); browser->setSize (900, 600); browser->open (k); updateHeight(); layout(); browser->open (k);
}
void MenekseEditor::hideBrowser() { if (browser != nullptr) browser->setVisible (false); updateHeight(); }

void MenekseEditor::stepPreset (Kind k, int dir)
{
    const auto cur = k == Kind::Scene ? proc.getCurrentPresetName() : (k == Kind::SeqPattern || k == Kind::ArpPattern ? proc.getPatternName (k == Kind::ArpPattern, proc.editSlot()) : proc.unitName (k).upToLastOccurrenceOf (" *", false, false));
    if (browser == nullptr) { browser = std::make_unique<Browser> (proc, [safe = juce::Component::SafePointer<MenekseEditor> (this)] { if (safe != nullptr) safe->hideBrowser(); }); content.addChildComponent (*browser); }
    browser->step (k, dir, cur);
}

void MenekseEditor::savePreset (Kind k)
{
    const auto start = (k == Kind::SeqPattern || k == Kind::ArpPattern ? proc.getPatternName (k == Kind::ArpPattern, proc.editSlot()) : proc.unitName (k)).upToLastOccurrenceOf (" *", false, false); const bool named = ! start.startsWith ("- ");
    auto* w = new juce::AlertWindow ("Save " + juce::String (kindName (k)).toLowerCase() + " preset", k == Kind::Scene ? "Sound, 48 + 48 patterns, randomizer template and play mode." : "", juce::MessageBoxIconType::NoIcon, this); w->setLookAndFeel (&lnf);
    w->addTextEditor ("name", named ? start : juce::String(), "Name"); w->addTextEditor ("author", juce::String(), "Author"); w->addTextEditor ("desc", juce::String(), "Description"); w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::StringArray tags; if (const auto* e = proc.store.find (k, start)) tags = e->tags;
    juce::Component::SafePointer<MenekseEditor> safe (this);
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe, w, k, tags] (int r)
    {
        if (safe == nullptr || r != 1) return; const auto n = w->getTextEditorContents ("name"), a = w->getTextEditorContents ("author"), d = w->getTextEditorContents ("desc"); if (n.trim().isEmpty()) return;
        auto go = [safe, k, n, tags, a, d] { if (safe == nullptr) return; if (! safe->proc.saveAs (k, n, tags, a, d)) safe->message ("Could not save", "The preset folder is not writable:\n" + PresetStore::folder (k).getFullPathName()); if (safe->browser != nullptr && safe->browser->isVisible()) safe->browser->refreshAll(); };
        safe->proc.store.rescan (k); if (safe->proc.store.find (k, juce::File::createLegalFileName (n.trim()), false) != nullptr) juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::NoIcon, "Replace \"" + n.trim() + "\"?", "You already have a preset with this name.", "Replace", "Cancel", safe, juce::ModalCallbackFunction::create ([go] (int yes) { if (yes == 1) go(); })); else go();
    }), true);
}

void MenekseEditor::presetMenu (juce::Component& at, Kind k)
{
    juce::PopupMenu m; m.addItem (1, "Init"); m.addItem (2, "Reload"); m.addItem (3, "Save"); juce::Component::SafePointer<MenekseEditor> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&at), [safe, k] (int r) { if (safe == nullptr) return; if (r == 1) safe->proc.init (k); else if (r == 2) safe->proc.reload (k); else if (r == 3) safe->savePreset (k); });
}

void MenekseEditor::showModels()
{
    juce::PopupMenu m; const int s = (int) std::lround (proc.param (P::distSeries)), cur = (int) std::lround (proc.param (P::distModel));
    for (int k : { 1, 0 }) { if (k == 0) m.addColumnBreak(); m.addSectionHeader (mk::seriesNames()[k]); const auto& n = k == 1 ? mk::acidNames() : mk::distNames(); for (int i = 0; i < n.size(); ++i) m.addItem (1 + k * 100 + i, n[i], true, k == s && i == cur); }
    juce::Component::SafePointer<MenekseEditor> safe (this); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (model), [safe] (int r) { if (safe != nullptr && r > 0) { safe->proc.setParam (P::distSeries, (float) ((r - 1) / 100)); safe->proc.setParam (P::distModel, (float) ((r - 1) % 100)); } });
}

void MenekseEditor::message (const juce::String& t, const juce::String& x) { juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::NoIcon, t, x, "OK", this); }

// ---- drag and drop -------------------------------------------------------------------------------------------------
bool MenekseEditor::shouldDropFilesWhenDraggedExternally (const juce::DragAndDropTarget::SourceDetails& d, juce::StringArray& files, bool& canMove) { canMove = false; if (d.description == "presets" && browser != nullptr) files = browser->dragFiles(); return ! files.isEmpty(); }
void MenekseEditor::dropPresetsOn (int slot)
{
    if (browser == nullptr) return; const auto k = browser->currentKind(); if (k != Kind::SeqPattern && k != Kind::ArpPattern) return;
    for (auto& e : browser->selected()) { if (slot >= mn::numSlots) break; proc.loadPatternEntry (e, slot++); }               // several patterns fill the following slots
}
bool MenekseEditor::isInterestedInFileDrag (const juce::StringArray& files) { for (auto& f : files) if (juce::File (f).hasFileExtension ("mid;midi;mnk;menekse;mnkcc")) return true; return false; }
void MenekseEditor::filesDropped (const juce::StringArray& files, int px, int py)
{
    const auto pt = content.getLocalPoint (this, juce::Point<int> (px, py)); int slot = proc.editSlot(); for (int i = 0; i < 12; ++i) if (pads[i]->isVisible() && pads[i]->getBounds().contains (pt)) slot = bank * 12 + i;
    juce::StringArray problems, library; const bool inBrowser = browser != nullptr && browser->isVisible() && browser->getBounds().contains (pt);
    for (auto& path : files)
    {
        const juce::File f (path); const auto body = f.hasFileExtension ("mnk;menekse") ? PresetStore::read (f) : juce::ValueTree(); const Kind k = PresetStore::kindOf (body); const bool pattern = f.hasFileExtension ("mid;midi") || k == Kind::SeqPattern || k == Kind::ArpPattern;
        if (f.hasFileExtension ("mnkcc")) proc.setCcMap (f.loadFileAsString()); else if (pattern && ! inBrowser) { juce::String why; if (! proc.importPatternFile (f, proc.isArpMode(), juce::jmin (slot, mn::numSlots - 1), why)) problems.add (why); else ++slot; } else if (f.hasFileExtension ("mnk;menekse")) library.add (path); else problems.add (f.getFileName() + ": drop MIDI clips on the pattern grid or a pattern button.");
    }
    if (! library.isEmpty()) { juce::StringArray bad; proc.store.importFiles (library, bad); for (auto& b : bad) problems.add (b + " is not a Menekse preset."); if (browser != nullptr) browser->refreshAll(); }
    if (! problems.isEmpty()) message ("Not everything could be read", problems.joinIntoString ("\n"));
}

// ---- menus -----------------------------------------------------------------------------------------------------------
void MenekseEditor::setTheme (int i) { th::themeIndex() = juce::jlimit (0, th::numThemes - 1, i); lnf.refresh(); sendLookAndFeelChange(); repaint(); std::function<void (juce::Component&)> all = [&all] (juce::Component& c) { c.repaint(); for (auto* k : c.getChildren()) all (*k); }; all (*this); }
void MenekseEditor::loadSettings() { if (auto x = juce::XmlDocument::parse (settingsFile())) { th::themeIndex() = juce::jlimit (0, th::numThemes - 1, x->getIntAttribute ("theme", 0)); } }
void MenekseEditor::saveSettings() const { auto x = juce::XmlDocument::parse (settingsFile()); if (x == nullptr) x = std::make_unique<juce::XmlElement> ("SETTINGS"); x->setAttribute ("theme", th::themeIndex()); x->setAttribute ("hoodAnimation", hood->animate); PresetStore::dataDir().createDirectory(); x->writeTo (settingsFile()); }

void MenekseEditor::showMenu()
{
    juce::PopupMenu m, midi, gui, qual, def, vel, bend, size, theme, view, ql, qo, vA, vN;
    for (int v : { 64, 80, 100, 110, 120 }) vel.addItem (1000 + v, juce::String (v) + " and above", true, proc.accentVelocity.load() == v);
    for (int v : { 100, 110, 120, 127 }) vA.addItem (1200 + v, juce::String (v), true, proc.velAccent.load() == v); for (int v : { 50, 64, 80, 90, 100 }) vN.addItem (1400 + v, juce::String (v), true, proc.velNormal.load() == v);
    for (int b = 0; b <= 12; ++b) bend.addItem (1600 + b, juce::String (b) + (b == 1 ? " semitone" : " semitones"), true, proc.bendRange.load() == b);
    midi.addItem (1, "Enable MIDI out", true, proc.midiOutEnabled.load()); midi.addSubMenu ("Accent velocity threshold", vel); midi.addSubMenu ("Accented note velocity", vA); midi.addSubMenu ("Non-accented note velocity", vN); midi.addSubMenu ("Pitch bend range", bend); midi.addSeparator(); midi.addItem (2, "Load CC map..."); midi.addItem (3, "Save CC map..."); midi.addItem (4, "Clear CC map", proc.ccMapText().isNotEmpty());
    for (int i = 0; i < th::numThemes; ++i) theme.addItem (100 + i, th::palette (i).name, true, i == th::themeIndex()); size.addItem (200, "Fit the screen", true, proc.uiScalePercent == 0); for (int s : { 60, 75, 100, 125, 150, 175 }) size.addItem (200 + s, juce::String (s) + "%", true, proc.uiScalePercent == s);
    view.addItem (10, "Piano roll", true, proc.seqView == 0); view.addItem (11, "Keyboard", true, proc.seqView == 1); gui.addSubMenu ("Theme", theme); gui.addSubMenu ("Size", size); gui.addSubMenu ("Sequencer view", view); gui.addItem (12, "Play keys", true, proc.keysOpen); gui.addItem (13, "Animate the calibration cover", true, hood->animate);
    for (int i = 0; i < 4; ++i) { ql.addItem (500 + i, MenekseProcessor::qualityNames()[i], true, proc.qualityLive.load() == i); qo.addItem (510 + i, MenekseProcessor::qualityNames()[i], true, proc.qualityOffline.load() == i); } qual.addSubMenu ("Real-time", ql); qual.addSubMenu ("Offline (bounce)", qo);
    def.addItem (20, "Save current"); def.addItem (21, "Restore factory", MenekseProcessor::hasDefault()); m.addSubMenu ("MIDI", midi); m.addSubMenu ("GUI", gui); m.addSubMenu ("Quality", qual); m.addSubMenu ("Default state", def); if (! proc.wideRanges()) { m.addSeparator(); m.addItem (30, "Use the full knob ranges (this project was made with version 2)"); } m.addSeparator(); m.addItem (99, juce::String (juce::CharPointer_UTF8 ("Menek\xc5\x9f" "e " MENEKSE_VERSION "  \xc2\xb7  Asynced Labs")), false);
    juce::Component::SafePointer<MenekseEditor> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (gear), [safe] (int r)
    {
        if (safe == nullptr || r == 0) return; auto& e = *safe; auto& p = e.proc;
        auto chooser = [safe] (bool save) { auto c = std::make_shared<juce::FileChooser> (save ? "Save the controller map" : "Load a controller map", PresetStore::dataDir().getChildFile ("CC Map.mnkcc"), "*.mnkcc"); c->launchAsync (save ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting : juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe, save, c] (const juce::FileChooser& f) { const auto file = f.getResult(); if (safe == nullptr || file == juce::File()) return; if (save) file.replaceWithText (safe->proc.ccMapText().replace (",", "\n")); else safe->proc.setCcMap (file.loadFileAsString()); }); };
        if (r == 1) p.midiOutEnabled.store (! p.midiOutEnabled.load()); else if (r == 2) chooser (false); else if (r == 3) chooser (true); else if (r == 4) p.setCcMap ({}); else if (r == 10 || r == 11) e.setView (r - 10); else if (r == 12) e.setKeys (! p.keysOpen); else if (r == 13) { e.hood->animate = ! e.hood->animate; e.saveSettings(); }
        else if (r == 20) { if (! p.saveAsDefault()) e.message ("Could not save", "The settings folder is not writable."); } else if (r == 21) MenekseProcessor::defaultStateFile().moveToTrash(); else if (r == 30) p.setWideRanges (true);
        else if (r >= 1600) p.bendRange.store (r - 1600); else if (r >= 1400) p.velNormal.store (r - 1400); else if (r >= 1200) p.velAccent.store (r - 1200); else if (r >= 1000) p.accentVelocity.store (r - 1000); else if (r >= 510) p.qualityOffline.store (r - 510); else if (r >= 500) p.qualityLive.store (r - 500); else if (r >= 200) { p.uiScalePercent = r - 200; e.applyUiScale(); e.updateHeight(); } else if (r >= 100) { e.setTheme (r - 100); e.saveSettings(); }
    });
}

void MenekseEditor::showSeqMenu()
{
    juce::PopupMenu m, base, over; m.addItem (1, "Host link active (follow the song position)", true, proc.hostLink.load()); m.addItem (2, "Follow the playing pattern", true, proc.followPattern.load());
    for (int n : { 0, 12, 24, 36 }) base.addItem (100 + n, "MIDI note " + juce::String (n) + "  (" + juce::MidiMessage::getMidiNoteName (n, true, true, 3) + " in Live, " + juce::MidiMessage::getMidiNoteName (n, true, true, 4) + " in Logic)", true, proc.hostNoteBase.load() == n); m.addSubMenu ("Host Note: first key", base);
    const int o = (int) std::lround (proc.param (P::arpOver)); over.addItem (10, "Plays note 1", true, o == 0); over.addItem (11, "Continues an octave higher", true, o == 1); m.addSubMenu ("Arpeggiator: index nobody holds", over); juce::Component::SafePointer<MenekseEditor> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (seqGear), [safe] (int r) { if (safe == nullptr || r == 0) return; auto& p = safe->proc; if (r == 1) p.hostLink.store (! p.hostLink.load()); else if (r == 2) p.followPattern.store (! p.followPattern.load()); else if (r >= 100) p.hostNoteBase.store (r - 100); else p.setParam (P::arpOver, (float) (r - 10)); });
}

// ---- the plate --------------------------------------------------------------------------------------------------------
void MenekseEditor::paintPlate (juce::Graphics& g)
{
    const auto& p = th::pal(); const float W = (float) baseW, H = (float) content.getHeight(); const bool ex = lastMode == 0;
    g.setGradientFill (juce::ColourGradient (p.bodyHi, 0.f, 0.f, p.body, 0.f, juce::jmin (H, 420.f), false)); g.fillAll(); g.setTiledImageFill (th::plateTexture(), 0, 0, 1.f); g.fillAll(); auto cap = [&g] (const juce::String& t, float x, float y, float w, float size = 11.f, juce::Justification j = juce::Justification::centred, juce::Colour c = th::pal().print) { th::caption (g, t, { x, y, w, 16.f }, size, j, c); };
    // ---- top strip
    th::grooveV (g, 393.f, 0.f, 116.f); th::grooveH (g, 0.f, W, 116.f); cap ("SCENE", 30.f, 14.f, 327.f, 13.f, juce::Justification::centred, p.printDim); cap ("SYNTHESIS", 428.f, 14.f, 327.f, 13.f, juce::Justification::centred, p.printDim); cap ("PRESET", 30.f, 89.f, 327.f, 12.f); cap ("PRESET", 428.f, 89.f, 327.f, 12.f); cap ("SAVE", 262.f, 89.f, 48.f, 12.f, juce::Justification::centredRight); cap ("SAVE", 660.f, 89.f, 48.f, 12.f, juce::Justification::centredRight);
    // ---- synthesis row
    th::grooveV (g, 600.f, 119.f, 241.f); th::grooveH (g, 0.f, W, 241.f); { juce::Path saw, sq; saw.startNewSubPath (19.f, 156.f); saw.lineTo (19.f, 145.f); saw.lineTo (28.f, 156.f); saw.lineTo (28.f, 145.f); saw.lineTo (37.f, 156.f); sq.startNewSubPath (18.f, 219.f); sq.lineTo (18.f, 209.f); sq.lineTo (23.f, 209.f); sq.lineTo (23.f, 219.f); sq.lineTo (28.f, 219.f); sq.lineTo (28.f, 209.f); sq.lineTo (33.f, 209.f); sq.lineTo (33.f, 219.f); sq.lineTo (38.f, 219.f); g.setColour (p.print); g.strokePath (saw, juce::PathStrokeType (1.9f)); g.strokePath (sq, juce::PathStrokeType (1.9f)); } cap ("WAVE", 4.f, 225.f, 48.f);
    if (fine != nullptr && fine->isVisible()) cap ("TRANS.", 44.f, 225.f, 54.f);
    // ---- play mode, distortion, effects, master
    th::grooveV (g, 158.f, 244.f, 458.f); th::grooveV (g, 517.f, 244.f, 458.f); th::grooveV (g, 954.f, 244.f, 458.f); if (! ex) th::grooveH (g, 0.f, W, 458.f);
    cap ("DISTORTION", 250.f, 252.f, 174.f, 13.f, juce::Justification::centred, p.printDim); cap ("MODEL", 176.f, 331.f, 327.f); cap ("POST", 244.f, 353.f, 50.f, 10.5f); cap ("PRE", 244.f, 416.f, 50.f, 10.5f); cap ("ORDER", 244.f, 431.f, 50.f); cap ("0 dB", 1006.f, 274.f, 60.f); cap ("-inf.", 966.f, 405.f, 40.f); cap ("+12 dB", 1066.f, 405.f, 44.f);
    if (proc.keysOpen) { const float y = H - (float) stripH - 1.f; juce::ignoreUnused (y); }
    if (ex) return;
    // ---- pattern buttons
    cap ("COPY", 991.f, 535.f, 60.f); cap ("PASTE", 1051.f, 535.f, 60.f); cap ("CLEAR", 1111.f, 535.f, 60.f);
    const bool arp = lastMode == 2, host = proc.hostNoteMode(); const juce::Rectangle<float> box (974.f, 572.f, 214.f, 300.f);
    g.setColour (p.grooveLight.withAlpha (0.8f)); g.fillRect (box.getX(), box.getY(), 1.3f, box.getHeight()); g.fillRect (box.getX(), box.getBottom(), box.getWidth(), 1.3f); g.setColour (p.grooveDark); g.fillRect (box.getRight(), box.getY(), 1.4f, box.getHeight()); g.fillRect (box.getX(), box.getBottom() - 1.4f, box.getWidth(), 1.4f);
    if (! arp) for (int i = 0; i < 2; ++i) { const bool sel = (i == 1) == host; const juce::Rectangle<float> t (box.getX() + 107.f * (float) i, box.getY(), 107.f, 34.f); if (! sel) { g.setGradientFill (juce::ColourGradient (p.tabOff.darker (0.12f), 0.f, t.getY(), p.tabOff, 0.f, t.getBottom(), false)); g.fillRect (t); g.setColour (p.grooveDark); g.fillRect (t.getX(), t.getBottom() - 1.4f, t.getWidth(), 1.4f); } th::caption (g, i == 0 ? "LIVE" : "HOST NOTE", t, 12.f, juce::Justification::centred, sel ? p.print : p.tabInk); }
    g.setColour (p.grooveDark); g.fillRect (box.getX(), box.getY() - 1.4f, box.getWidth(), 1.4f); cap (host ? "FOLLOW" : "START/STOP", 1030.f, 613.f, 116.f, 12.f, juce::Justification::centredLeft);
    if (arp) { const auto c = proc.chordText(); cap (c.isEmpty() ? juce::String ("hold keys = chord") : c, 976.f, 553.f, 210.f, 11.5f, juce::Justification::centred, p.printDim); }
}
