#pragma once
#include <JuceHeader.h>
#include "Widgets.h"

// Preset browser for every kind of preset: sources and tag filters on the left, results in columns, information on the right.
// A click loads at once; OK keeps it, CANCEL puts everything back. Presets can be dragged out as files and dropped in.
class Browser : public juce::Component
{
public:
    Browser (MenekseProcessor& p, std::function<void()> closeFn) : proc (p), onClose (std::move (closeFn)), filters (*this), info (*this)
    {
        search.setTextToShowWhenEmpty ("Find preset ...", th::pal().lcdDim); search.setFont (th::text (14.f)); search.onTextChange = [this] { scroll = 0; rebuild(); }; search.onEscapeKey = [this] { finish (false); }; search.onReturnKey = [this] { finish (true); };
        for (auto* c : std::initializer_list<juce::Component*> { &search, &clearSearch, &pinOnly, &favOnly, &cancel, &ok }) addAndMakeVisible (c);
        filterPort.setViewedComponent (&filters, false); filterPort.setScrollBarsShown (true, false); filterPort.setScrollBarThickness (9); addAndMakeVisible (filterPort); infoPort.setViewedComponent (&info, false); infoPort.setScrollBarsShown (true, false); infoPort.setScrollBarThickness (9); addAndMakeVisible (infoPort);
        clearSearch.onClick = [this] { search.clear(); rebuild(); }; pinOnly.outline = favOnly.outline = true; pinOnly.lit = [this] { return onlyPins; }; favOnly.lit = [this] { return onlyFavs; }; pinOnly.onClick = [this] { onlyPins = ! onlyPins; rebuild(); }; favOnly.onClick = [this] { onlyFavs = ! onlyFavs; rebuild(); };
        pinOnly.setTooltip ("Show pinned presets only (pins belong to this instance)"); favOnly.setTooltip ("Show favourites only (shared by all instances)"); cancel.outline = true; cancel.onClick = [this] { finish (false); }; ok.onClick = [this] { finish (true); }; setWantsKeyboardFocus (true);
    }

    void open (Kind k)
    {
        if (k != kind) { kind = k; active.clear(); allOf.clear(); scroll = 0; search.setText ({}, false); factoryOn = userOn = true; }
        before.reset(); proc.getStateInformation (before); proc.store.rescan (k); selection.clear(); editTags = false; rebuild();
        const auto cur = k == Kind::Scene ? proc.getCurrentPresetName() : (k == Kind::SeqPattern || k == Kind::ArpPattern ? proc.getPatternName (k == Kind::ArpPattern, proc.editSlot()) : proc.unitName (k).upToLastOccurrenceOf (" *", false, false));
        for (int i = 0; i < (int) shown.size(); ++i) if (entry (i).name == cur) { selection = { i }; anchor = i; reveal (i); break; }
        info.refresh(); filters.refresh(); grabKeyboardFocus();
    }
    Kind currentKind() const { return kind; }
    // files of the selected presets, for dragging
    juce::StringArray dragFiles() const { juce::StringArray f; auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Menekse/presets"); for (int i : selection) { const auto x = MenekseProcessor::exportEntry (entry (i), dir); if (x.existsAsFile()) f.add (x.getFullPathName()); } return f; }
    std::vector<PresetStore::Entry> selected() const { std::vector<PresetStore::Entry> v; for (int i : selection) v.push_back (entry (i)); return v; }
    void refreshAll() { proc.store.rescan (kind); rebuild(); }

    // the next / previous preset of a kind in the order (and with the filters) the browser shows
    void step (Kind k, int dir, const juce::String& current)
    {
        std::vector<PresetStore::Entry> list; if (k == kind && ! shown.empty()) for (int i = 0; i < (int) shown.size(); ++i) list.push_back (entry (i)); else list = proc.store.entries (k);
        if (list.empty()) return;
        int at = dir > 0 ? -1 : 0; for (int i = 0; i < (int) list.size(); ++i) if (list[(size_t) i].name == current) at = i;
        proc.load (list[(size_t) ((at + dir + (int) list.size()) % (int) list.size())]);
    }

    void paint (juce::Graphics& g) override
    {
        const auto& p = th::pal(); auto r = getLocalBounds().toFloat(); g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRect (r); r = r.reduced (3.f); g.setColour (p.lcdFrame); g.fillRoundedRectangle (r, 5.f); g.setColour (p.lcd); g.fillRoundedRectangle (r.reduced (3.f), 3.f);
        g.setColour (p.head); g.fillRect (r.reduced (3.f).withHeight (30.f)); g.setColour (p.headInk); g.setFont (th::print_ (15.f)); g.drawText (juce::String (kindName (kind)).toUpperCase() + " PRESETS", 18, 6, 300, 30, juce::Justification::centredLeft, false);
        g.setFont (th::text (12.f)); g.drawText (juce::String ((int) shown.size()) + " of " + juce::String ((int) proc.store.entries (kind).size()) + (selection.size() > 1 ? ",  " + juce::String ((int) selection.size()) + " selected" : juce::String()), getWidth() - 320, 6, 300, 30, juce::Justification::centredRight, false);
        const auto a = results(); g.setColour (p.lcdDim.withAlpha (0.6f)); g.fillRect (a.getX() - 7.f, a.getY(), 1.f, a.getHeight()); g.fillRect (a.getRight() + 6.f, a.getY(), 1.f, a.getHeight());
        juce::Graphics::ScopedSaveState ss (g); g.reduceClipRegion (a.toNearestInt());
        for (int i = 0; i < (int) shown.size(); ++i)
        {
            const auto c = cell (i); if (c.getRight() < a.getX() || c.getX() > a.getRight()) continue;
            const auto& e = entry (i); const bool sel = std::find (selection.begin(), selection.end(), i) != selection.end(); if (sel) { g.setColour (p.part); g.fillRect (c.reduced (1.f, 0.5f)); } else if (i == hover) { g.setColour (p.head.withAlpha (0.10f)); g.fillRect (c.reduced (1.f, 0.5f)); }
            const auto ink = sel ? juce::Colours::white : p.lcdInk; g.setColour (ink); g.setFont (e.factory ? th::text (13.5f) : th::print_ (13.f)); const bool fav = proc.store.isFavorite (e), pin = proc.pins.contains (e.key()), show = i == hover || sel;
            g.drawText (e.name, c.withTrimmedLeft (8.f).withTrimmedRight (fav || pin || show ? 36.f : 4.f), juce::Justification::centredLeft, true); if (fav || show) heart (g, heartBox (c), fav, ink); if (pin || show) pinIcon (g, pinBox (c), pin, ink);
        }
        if (shown.empty()) { g.setColour (p.lcdDim); g.setFont (th::text (15.f)); g.drawText (kind != Kind::Scene && ! factoryOn ? "No user presets yet. SAVE next to the display makes one." : "Nothing matches these filters.", a, juce::Justification::centred, false); }
        if (maxScroll() > 0) { auto b = a.withTop (a.getBottom() - 7.f); g.setColour (p.lcdDim.withAlpha (0.3f)); g.fillRect (b); const float vis = a.getWidth() / ((float) columns() * colW); g.setColour (p.head.withAlpha (0.7f)); g.fillRect (b.getX() + b.getWidth() * (float) scroll / ((float) columns() * colW), b.getY(), b.getWidth() * vis, 7.f); }
    }
    void resized() override
    {
        const int h = getHeight(), w = getWidth(); filterPort.setBounds (12, 42, leftW - 8, h - 92); infoPort.setBounds (w - rightW - 4, 42, rightW - 8, h - 92); filters.setSize (leftW - 20, filters.getHeight()); info.setSize (rightW - 20, info.getHeight());
        const int y = h - 42; search.setBounds (leftW + 12, y, juce::jmin (330, w - leftW - rightW - 120), 28); clearSearch.setBounds (search.getRight() + 4, y, 28, 28); pinOnly.setBounds (clearSearch.getRight() + 10, y, 46, 28); favOnly.setBounds (pinOnly.getRight() + 4, y, 46, 28); ok.setBounds (w - 92, y, 76, 28); cancel.setBounds (w - 180, y, 80, 28);
    }
    void mouseMove (const juce::MouseEvent& e) override { const int i = at (e.position); if (i != hover) { hover = i; repaint(); } }
    void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        grabKeyboardFocus(); const int i = at (e.position); dragged = false; if (i < 0) return; const auto c = cell (i); const auto en = entry (i);
        if (! e.mods.isPopupMenu() && heartBox (c).expanded (2.f).contains (e.position)) { proc.store.setFavorite (en, ! proc.store.isFavorite (en)); if (onlyFavs) rebuild(); repaint(); return; }
        if (! e.mods.isPopupMenu() && pinBox (c).expanded (2.f).contains (e.position)) { pin ({ en }, ! proc.pins.contains (en.key())); return; }
        const bool in = std::find (selection.begin(), selection.end(), i) != selection.end();
        if (e.mods.isPopupMenu()) { if (! in) choose (i, true); contextMenu(); return; }
        if (e.mods.isShiftDown() && anchor >= 0) { selection.clear(); for (int k = juce::jmin (anchor, i); k <= juce::jmax (anchor, i); ++k) selection.push_back (k); }
        else if (e.mods.isCommandDown()) { if (in) selection.erase (std::find (selection.begin(), selection.end(), i)); else selection.push_back (i); anchor = i; }
        else if (! in || selection.size() == 1) { choose (i, true); return; }
        info.refresh(); repaint();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (dragged || selection.empty() || e.getDistanceFromDragStart() < 8 || e.mods.isPopupMenu()) return;
        dragged = true; if (auto* d = juce::DragAndDropContainer::findParentDragContainerFor (this))
        {
            const juce::String t = selection.size() == 1 ? entry (selection[0]).name : juce::String ((int) selection.size()) + " presets"; juce::Image img (juce::Image::ARGB, 360, 52, true); { juce::Graphics g (img); g.addTransform (juce::AffineTransform::scale (2.f)); g.setColour (th::pal().part); g.fillRoundedRectangle (0.f, 0.f, 180.f, 26.f, 4.f); g.setColour (juce::Colours::white); g.setFont (th::print_ (12.5f)); g.drawText (t, 8, 0, 166, 26, juce::Justification::centredLeft, true); }
            d->startDragging ("presets", this, juce::ScaledImage (img, 2.0), true);
        }
    }
    void mouseUp (const juce::MouseEvent& e) override { if (! dragged && ! e.mods.isPopupMenu() && ! e.mods.isCommandDown() && ! e.mods.isShiftDown() && selection.size() > 1) { const int i = at (e.position); if (i >= 0) choose (i, true); } }
    void mouseDoubleClick (const juce::MouseEvent& e) override { if (at (e.position) >= 0) finish (true); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { const float d = std::abs (w.deltaX) > std::abs (w.deltaY) ? w.deltaX : w.deltaY; scroll = juce::jlimit (0, maxScroll(), scroll - (int) (d * 420.f)); repaint(); }
    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::escapeKey) { finish (false); return true; } if (k == juce::KeyPress::returnKey) { finish (true); return true; }
        const int cur = selection.empty() ? -1 : selection.back(); int n = cur;
        if (k == juce::KeyPress::downKey) n = cur + 1; else if (k == juce::KeyPress::upKey) n = cur - 1; else if (k == juce::KeyPress::rightKey) n = cur + rows(); else if (k == juce::KeyPress::leftKey) n = cur - rows(); else if (k.getModifiers().isCommandDown() && k.getKeyCode() == 'A') { selection.clear(); for (int i = 0; i < (int) shown.size(); ++i) selection.push_back (i); info.refresh(); repaint(); return true; } else return false;
        if (! shown.empty()) { n = juce::jlimit (0, (int) shown.size() - 1, n); choose (n, true); reveal (n); } return true;
    }

private:
    static constexpr int leftW = 236, rightW = 238; static constexpr float rowH = 20.f;
    const PresetStore::Entry& entry (int i) const { return proc.store.entries (kind)[(size_t) shown[(size_t) i]]; }
    juce::Rectangle<float> results() const { return { (float) leftW + 12.f, 42.f, (float) (getWidth() - leftW - rightW - 24), (float) getHeight() - 92.f }; }
    int rows() const { return juce::jmax (1, (int) ((results().getHeight() - 8.f) / rowH)); }
    int columns() const { return ((int) shown.size() + rows() - 1) / rows(); }
    int maxScroll() const { return juce::jmax (0, (int) ((float) columns() * colW - results().getWidth())); }
    juce::Rectangle<float> cell (int i) const { const auto a = results(); return { a.getX() + colW * (float) (i / rows()) - (float) scroll, a.getY() + rowH * (float) (i % rows()), colW, rowH }; }
    int at (juce::Point<float> p) const { if (! results().contains (p)) return -1; for (int i = 0; i < (int) shown.size(); ++i) if (cell (i).contains (p)) return i; return -1; }
    static juce::Rectangle<float> heartBox (juce::Rectangle<float> c) { return { c.getRight() - 18.f, c.getCentreY() - 6.f, 12.f, 12.f }; }
    static juce::Rectangle<float> pinBox (juce::Rectangle<float> c) { return { c.getRight() - 34.f, c.getCentreY() - 6.f, 12.f, 12.f }; }
    static void heart (juce::Graphics& g, juce::Rectangle<float> r, bool on, juce::Colour c) { juce::Path h; const float x = r.getCentreX(), y = r.getCentreY(); h.startNewSubPath (x, y + 5.f); h.cubicTo (x - 9.f, y - 1.f, x - 4.f, y - 8.f, x, y - 3.f); h.cubicTo (x + 4.f, y - 8.f, x + 9.f, y - 1.f, x, y + 5.f); g.setColour (c.withAlpha (on ? 1.f : 0.45f)); if (on) g.fillPath (h); else g.strokePath (h, juce::PathStrokeType (1.1f)); }
    static void pinIcon (juce::Graphics& g, juce::Rectangle<float> r, bool on, juce::Colour c) { const float x = r.getCentreX(), y = r.getCentreY(); g.setColour (c.withAlpha (on ? 1.f : 0.45f)); g.fillRect (x - 3.f, y - 5.f, 6.f, 1.6f); g.fillRect (x - 2.f, y - 4.f, 4.f, 4.f); g.fillRect (x - 4.f, y, 8.f, 1.6f); g.fillRect (x - 0.6f, y + 1.f, 1.2f, 5.f); }
    void reveal (int i) { const auto c = cell (i); const auto a = results(); if (c.getX() < a.getX()) scroll -= (int) (a.getX() - c.getX()); if (c.getRight() > a.getRight()) scroll += (int) (c.getRight() - a.getRight()); scroll = juce::jlimit (0, maxScroll(), scroll); }
    void choose (int i, bool load) { selection = { i }; anchor = i; editTags = false; const auto e = entry (i); if (load) proc.load (e); info.refresh(); repaint(); }
    void finish (bool keep) { if (! keep) { proc.restore (before); } if (onClose) juce::MessageManager::callAsync (onClose); }
    void pin (const std::vector<PresetStore::Entry>& list, bool on) { for (auto& e : list) { if (on) proc.pins.addIfNotAlreadyThere (e.key()); else proc.pins.removeString (e.key()); } if (onlyPins) rebuild(); repaint(); }
    bool matches (const PresetStore::Entry& e) const
    {
        if (e.factory ? ! factoryOn : ! userOn) return false; if (onlyFavs && ! proc.store.isFavorite (e)) return false; if (onlyPins && ! proc.pins.contains (e.key())) return false;
        if (search.getText().trim().isNotEmpty()) { const auto hay = e.name + " " + e.tags.joinIntoString (" ") + " " + e.author; for (auto& w : juce::StringArray::fromTokens (search.getText(), " ", "")) if (w.isNotEmpty() && ! hay.containsIgnoreCase (w)) return false; }
        if (filterOn) for (auto& [group, tags] : active) { if (tags.isEmpty()) continue; const bool all = allOf.contains (group); bool any = false, every = true; for (auto& t : tags) { const bool has = e.tags.contains (group + "/" + t); any |= has; every &= has; } if (all ? ! every : ! any) return false; }
        return true;
    }
    void rebuild()
    {
        juce::StringArray keep; for (int i : selection) if (i < (int) shown.size() && shown[(size_t) i] < (int) proc.store.entries (kind).size()) keep.add (entry (i).name);
        shown.clear(); const auto& all = proc.store.entries (kind); for (int i = 0; i < (int) all.size(); ++i) if (matches (all[(size_t) i])) shown.push_back (i);
        selection.clear(); for (int i = 0; i < (int) shown.size(); ++i) if (keep.contains (entry (i).name)) selection.push_back (i);
        scroll = juce::jlimit (0, maxScroll(), scroll); hover = -1; filters.refresh(); info.refresh(); repaint();
    }
    static void ask (const juce::String& title, const juce::String& message, const juce::String& start, std::function<void (juce::String)> done, juce::Component* owner)
    {
        auto* w = new juce::AlertWindow (title, message, juce::MessageBoxIconType::NoIcon, owner); w->setLookAndFeel (&owner->getLookAndFeel()); w->addTextEditor ("t", start); w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        w->enterModalState (true, juce::ModalCallbackFunction::create ([w, done] (int r) { if (r == 1) done (w->getTextEditorContents ("t")); }), true);
    }
    void contextMenu()
    {
        const auto sel = selected(); if (sel.empty()) return; bool anyUser = false, anyFav = false, anyPin = false; for (auto& e : sel) { anyUser |= ! e.factory; anyFav |= proc.store.isFavorite (e); anyPin |= proc.pins.contains (e.key()); }
        juce::PopupMenu m; m.addItem (1, "Rename", sel.size() == 1 && ! sel[0].factory); m.addItem (2, sel.size() == 1 ? "Delete" : "Delete items", anyUser); m.addItem (3, "Select all"); m.addSeparator(); m.addItem (4, "Set favourite"); m.addItem (5, "Clear favourite", anyFav); m.addItem (6, "Pin"); m.addItem (7, "Unpin", anyPin); m.addSeparator(); m.addItem (8, "Show preset folder");
        juce::Component::SafePointer<Browser> safe (this); m.showMenuAsync (juce::PopupMenu::Options(), [safe, sel] (int r)
        {
            if (safe == nullptr) return; auto& b = *safe; auto& st = b.proc.store;
            if (r == 1) ask ("Rename preset", {}, sel[0].name, [safe, sel] (juce::String n) { if (safe != nullptr) { safe->proc.store.rename (sel[0], n); safe->rebuild(); } }, safe);
            else if (r == 2) { juce::StringArray n; for (auto& e : sel) if (! e.factory) n.add (e.name); juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::NoIcon, "Delete " + juce::String (n.size()) + (n.size() == 1 ? " preset?" : " presets?"), n.joinIntoString (", ").substring (0, 300) + "\nThe files go to the Trash.", "Delete", "Cancel", safe, juce::ModalCallbackFunction::create ([safe, sel] (int yes) { if (safe == nullptr || yes != 1) return; for (auto& e : sel) safe->proc.store.remove (e); safe->selection.clear(); safe->rebuild(); })); }
            else if (r == 3) { b.selection.clear(); for (int i = 0; i < (int) b.shown.size(); ++i) b.selection.push_back (i); b.info.refresh(); b.repaint(); }
            else if (r == 4 || r == 5) { for (auto& e : sel) st.setFavorite (e, r == 4); b.rebuild(); } else if (r == 6 || r == 7) b.pin (sel, r == 6);
            else if (r == 8) { PresetStore::folder (b.kind).createDirectory(); PresetStore::folder (b.kind).revealToUser(); }
        });
    }

    // ---- left column
    struct Filters : juce::Component
    {
        explicit Filters (Browser& o) : b (o) {}
        struct Hit { juce::Rectangle<float> r; int type; juce::String group, tag; bool custom; };      // 0 factory 1 user 2 filter switch 3 operator 4 tag 5 group 6 add group
        std::vector<Hit> hits;
        void layout (juce::Graphics* g)
        {
            hits.clear(); const auto& p = th::pal(); const float W = (float) juce::jmax (100, getWidth()); float y = 2.f; const auto& all = b.proc.store.entries (b.kind); int nf = 0, nu = 0; for (auto& e : all) ++(e.factory ? nf : nu);
            auto head = [&] (const char* t) { if (g) { g->setColour (p.lcdInk); g->setFont (th::print_ (14.f)); g->drawText (t, juce::Rectangle<float> (4.f, y, W, 20.f), juce::Justification::centredLeft, false); } y += 22.f; };
            head ("Sources"); for (int i = 0; i < 2; ++i) { const bool on = i == 0 ? b.factoryOn : b.userOn; juce::Rectangle<float> r { 4.f, y, W - 8.f, 20.f }; if (g) { g->setColour (on ? p.head : p.lcdDim.withAlpha (0.25f)); g->fillRect (r); g->setColour (on ? p.headInk : p.lcdInk); g->setFont (th::text (13.f)); g->drawText (i == 0 ? "Factory" : "User", r.reduced (8.f, 0.f), juce::Justification::centredLeft, false); g->drawText (juce::String (i == 0 ? nf : nu), r.reduced (8.f, 0.f), juce::Justification::centredRight, false); } hits.push_back ({ r, i, {}, {}, false }); y += 22.f; }
            y += 8.f; juce::Rectangle<float> sw { W - 40.f, y + 2.f, 34.f, 16.f }; if (g) { g->setColour (b.filterOn ? p.part : p.lcdDim); g->fillRoundedRectangle (sw, 8.f); g->setColour (p.lcd); g->fillEllipse (sw.getX() + (b.filterOn ? 20.f : 2.f), sw.getY() + 2.f, 12.f, 12.f); } hits.push_back ({ sw, 2, {}, {}, false }); juce::Rectangle<float> fl { 4.f, y, 80.f, 20.f }; hits.push_back ({ fl, 6, {}, {}, false }); head ("Filter");
            for (auto& gr : b.proc.store.groups (b.kind))
            {
                const float top = y; y += 24.f; float x = 10.f; std::vector<std::pair<juce::Rectangle<float>, juce::String>> chips;
                for (auto& t : gr.tags) { const float w = juce::GlyphArrangement::getStringWidth (th::text (12.f), t) + 14.f; if (x + w > W - 10.f) { x = 10.f; y += 21.f; } chips.push_back ({ { x, y, w, 18.f }, t }); x += w + 4.f; } y += 24.f; const bool any = ! b.allOf.contains (gr.name);
                if (g)
                {
                    g->setColour (p.lcdDim); g->drawRoundedRectangle (4.f, top, W - 8.f, y - top - 2.f, 4.f, 1.f); g->setColour (p.lcdInk); g->setFont (th::print_ (12.5f)); g->drawText (gr.name, juce::Rectangle<float> (12.f, top + 3.f, W - 70.f, 18.f), juce::Justification::centredLeft, false);
                    juce::Rectangle<float> op { W - 46.f, top + 4.f, 34.f, 16.f }; g->setColour (p.lcdDim); g->drawRoundedRectangle (op, 3.f, 1.f); g->setColour (p.part); g->setFont (th::print_ (11.f)); g->drawText (any ? "Any" : "All", op, juce::Justification::centred, false);
                    for (auto& [r, t] : chips) { const bool on = b.active[gr.name].contains (t); g->setColour (on ? p.part : p.lcdDim.withAlpha (0.55f)); g->fillRoundedRectangle (r, 3.f); g->setColour (on ? juce::Colours::white : p.lcdInk); g->setFont (th::text (12.f)); g->drawText (t, r, juce::Justification::centred, false); }
                }
                hits.push_back ({ { W - 46.f, top + 4.f, 34.f, 16.f }, 3, gr.name, {}, false }); hits.push_back ({ { 8.f, top + 2.f, W - 60.f, 20.f }, 5, gr.name, {}, gr.custom }); for (auto& [r, t] : chips) hits.push_back ({ r, 4, gr.name, t, gr.customTags.contains (t) }); y += 5.f;
            }
            height = (int) y + 6;
        }
        void refresh() { layout (nullptr); setSize (leftW - 20, height); repaint(); }
        void paint (juce::Graphics& g) override { layout (&g); }
        void mouseDown (const juce::MouseEvent& e) override
        {
            for (auto h : hits) if (h.r.contains (e.position))
            {
                if (h.type == 0) { b.factoryOn = ! b.factoryOn; if (! b.factoryOn && ! b.userOn) b.userOn = true; } else if (h.type == 1) { b.userOn = ! b.userOn; if (! b.factoryOn && ! b.userOn) b.factoryOn = true; } else if (h.type == 2) b.filterOn = ! b.filterOn; else if (h.type == 3) { if (b.allOf.contains (h.group)) b.allOf.removeString (h.group); else b.allOf.add (h.group); }
                else if (h.type == 4) { if (e.mods.isPopupMenu()) { tagMenu (h); return; } auto& t = b.active[h.group]; if (t.contains (h.tag)) t.removeString (h.tag); else t.add (h.tag); } else if (h.type == 5) { groupMenu (h); return; } else { juce::PopupMenu m; m.addItem (1, "Add group"); juce::Component::SafePointer<Browser> safe (&b); m.showMenuAsync (juce::PopupMenu::Options(), [safe] (int r) { if (safe != nullptr && r == 1) ask ("New group", "A group holds tags, for example \"Set list\".", {}, [safe] (juce::String n) { if (safe != nullptr) { safe->proc.store.addGroup (safe->kind, n); safe->rebuild(); } }, safe); }); return; }
                b.scroll = 0; b.rebuild(); return;
            }
        }
        void tagMenu (Hit h)
        {
            juce::PopupMenu m, mv; const auto gs = b.proc.store.groups (b.kind); for (int i = 0; i < (int) gs.size(); ++i) if (gs[(size_t) i].name != h.group) mv.addItem (100 + i, gs[(size_t) i].name); m.addItem (1, "Rename", h.custom); m.addSubMenu ("Move to", mv, h.custom); m.addItem (2, "Remove", h.custom); if (! h.custom) { m.addSeparator(); m.addItem (9, "Factory tags cannot be changed", false); } juce::Component::SafePointer<Browser> safe (&b);
            m.showMenuAsync (juce::PopupMenu::Options(), [safe, h, gs] (int r) { if (safe == nullptr || r == 0) return; auto& st = safe->proc.store; const auto k = safe->kind; if (r == 1) ask ("Rename tag", {}, h.tag, [safe, h] (juce::String n) { if (safe != nullptr) { safe->proc.store.renameTag (safe->kind, h.group, h.tag, n); safe->active.clear(); safe->rebuild(); } }, safe); else if (r == 2) st.removeTag (k, h.group, h.tag); else if (r >= 100) st.moveTag (k, h.group, h.tag, gs[(size_t) (r - 100)].name); safe->active.clear(); safe->rebuild(); });
        }
        void groupMenu (Hit h)
        {
            juce::PopupMenu m; m.addItem (1, "Add tag"); m.addItem (2, "Rename", h.custom); m.addItem (3, "Remove", h.custom); m.addItem (4, "Move up", h.custom); m.addItem (5, "Move down", h.custom); juce::Component::SafePointer<Browser> safe (&b);
            m.showMenuAsync (juce::PopupMenu::Options(), [safe, h] (int r) { if (safe == nullptr || r == 0) return; auto& st = safe->proc.store; const auto k = safe->kind; if (r == 1) ask ("New tag in " + h.group, {}, {}, [safe, h] (juce::String n) { if (safe != nullptr) { safe->proc.store.addTag (safe->kind, h.group, n); safe->rebuild(); } }, safe); else if (r == 2) ask ("Rename group", {}, h.group, [safe, h] (juce::String n) { if (safe != nullptr) { safe->proc.store.renameGroup (safe->kind, h.group, n); safe->active.clear(); safe->rebuild(); } }, safe); else if (r == 3) { if (! st.removeGroup (k, h.group)) juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::NoIcon, "This group still has tags", "Remove or move its tags first.", "OK", safe); } else st.moveGroup (k, h.group, r == 4 ? -1 : 1); safe->rebuild(); });
        }
        Browser& b; int height = 100;
    };
    // ---- right column
    struct Info : juce::Component
    {
        explicit Info (Browser& o) : b (o) {}
        struct Hit { juce::Rectangle<float> r; int type; juce::String tag; };     // 0 tag chip 1 edit tags 2 ok 3 cancel 4 author 5 description 6 delete
        std::vector<Hit> hits; std::map<juce::String, int> state, original;        // 0 none 1 some 2 all
        void layout (juce::Graphics* g)
        {
            hits.clear(); const auto& p = th::pal(); const float W = (float) juce::jmax (100, getWidth()); float y = 2.f; const auto sel = b.selected(); if (sel.empty()) { if (g) { g->setColour (p.lcdDim); g->setFont (th::text (13.f)); g->drawFittedText ("Select a preset to see its tags, author and description.", 6, 8, (int) W - 12, 50, juce::Justification::topLeft, 3); } height = 70; return; }
            if (g) { g->setColour (p.lcdInk); g->setFont (th::print_ (16.f)); g->drawFittedText (sel[0].name + (sel.size() > 1 ? "  (+" + juce::String ((int) sel.size() - 1) + ")" : juce::String()), 6, 2, (int) W - 40, 22, juce::Justification::centredLeft, 1); } bool anyUser = false; for (auto& e : sel) anyUser |= ! e.factory;
            auto button = [&] (juce::Rectangle<float> r, const juce::String& t, int type, bool strong) { if (g) { if (strong) { g->setColour (p.part); g->fillRoundedRectangle (r, 3.f); } else { g->setColour (p.lcdDim); g->drawRoundedRectangle (r, 3.f, 1.f); } g->setColour (strong ? juce::Colours::white : p.lcdInk); g->setFont (th::print_ (11.f)); g->drawText (t, r, juce::Justification::centred, false); } hits.push_back ({ r, type, {} }); };
            if (anyUser) button ({ W - 52.f, 4.f, 46.f, 18.f }, "Delete", 6, false); y = 32.f;
            auto head = [&] (const char* t) { if (g) { g->setColour (p.lcdInk); g->setFont (th::print_ (13.f)); g->drawText (t, juce::Rectangle<float> (6.f, y, 120.f, 18.f), juce::Justification::centredLeft, false); } };
            head ("Tags"); if (b.editTags) { button ({ W - 100.f, y, 46.f, 18.f }, "Cancel", 3, false); button ({ W - 50.f, y, 44.f, 18.f }, "OK", 2, true); } else button ({ W - 50.f, y, 44.f, 18.f }, "Edit", 1, false); y += 22.f;
            for (auto& gr : b.proc.store.groups (b.kind))
            {
                juce::StringArray tags; for (auto& t : gr.tags) { int n = 0; for (auto& e : sel) n += e.tags.contains (gr.name + "/" + t) ? 1 : 0; if (b.editTags || n > 0) tags.add (t); } if (tags.isEmpty()) continue;
                if (g) { g->setColour (p.lcdDim); g->setFont (th::text (11.5f)); g->drawText (gr.name, juce::Rectangle<float> (8.f, y, W - 16.f, 15.f), juce::Justification::centredLeft, false); } y += 16.f; float x = 8.f;
                for (auto& t : tags) { const auto full = gr.name + "/" + t; const int st = b.editTags ? state[full] : 2; const bool changed = b.editTags && state[full] != original[full]; const float w = juce::GlyphArrangement::getStringWidth (th::text (12.f), t) + 14.f + (changed ? 7.f : 0.f); if (x + w > W - 6.f) { x = 8.f; y += 21.f; } juce::Rectangle<float> r { x, y, w, 18.f }; if (g) { g->setColour (b.editTags && st == 0 ? p.lcdDim.withAlpha (0.45f) : p.part); g->fillRoundedRectangle (r, 3.f); if (st == 1) { juce::Graphics::ScopedSaveState ss (*g); g->reduceClipRegion (r.withTrimmedLeft (w * 0.5f).toNearestInt()); g->setColour (p.lcdDim); g->fillRoundedRectangle (r, 3.f); } g->setColour (b.editTags && st == 0 ? p.lcdInk : juce::Colours::white); g->setFont (th::text (12.f)); g->drawText ((changed ? "* " : "") + t, r, juce::Justification::centred, false); } if (b.editTags) hits.push_back ({ r, 0, full }); x += w + 4.f; }
                y += 24.f;
            }
            y += 4.f; head ("Author"); if (anyUser) button ({ W - 50.f, y, 44.f, 18.f }, "Edit", 4, false); y += 21.f; if (g) { g->setColour (p.lcdLo); g->fillRect (6.f, y, W - 12.f, 22.f); g->setColour (p.lcdInk); g->setFont (th::text (13.f)); g->drawText (sel[0].author.isEmpty() ? juce::String ("-") : sel[0].author, juce::Rectangle<float> (12.f, y, W - 24.f, 22.f), juce::Justification::centredLeft, true); } y += 32.f;
            head ("Description"); if (anyUser) button ({ W - 50.f, y, 44.f, 18.f }, "Edit", 5, false); y += 21.f; if (g) { g->setColour (p.lcdLo); g->fillRect (6.f, y, W - 12.f, 74.f); g->setColour (p.lcdInk); g->setFont (th::text (12.5f)); g->drawFittedText (sel[0].description.isEmpty() ? juce::String ("-") : sel[0].description, 12, (int) y + 4, (int) W - 24, 66, juce::Justification::topLeft, 4); } y += 82.f; height = (int) y;
        }
        void refresh() { if (b.editTags && state.empty()) begin(); layout (nullptr); setSize (rightW - 20, height); repaint(); }
        void begin() { state.clear(); const auto sel = b.selected(); for (auto& gr : b.proc.store.groups (b.kind)) for (auto& t : gr.tags) { int n = 0; for (auto& e : sel) n += e.tags.contains (gr.name + "/" + t) ? 1 : 0; state[gr.name + "/" + t] = n == 0 ? 0 : (n == (int) sel.size() ? 2 : 1); } original = state; }
        void paint (juce::Graphics& g) override { layout (&g); }
        void mouseDown (const juce::MouseEvent& e) override
        {
            for (auto h : hits) if (h.r.contains (e.position))
            {
                const auto sel = b.selected(); if (sel.empty()) return; juce::Component::SafePointer<Browser> safe (&b);
                if (h.type == 0) { int& s = state[h.tag]; s = original[h.tag] == 1 ? (s == 1 ? 2 : (s == 2 ? 0 : 1)) : (s == 2 ? 0 : 2); } else if (h.type == 1) { b.editTags = true; begin(); } else if (h.type == 3) { b.editTags = false; state.clear(); }
                else if (h.type == 2) { for (auto& x : sel) { auto t = x.tags; for (auto& [name, s] : state) if (s != original[name]) { if (s == 2) t.addIfNotAlreadyThere (name); else if (s == 0) t.removeString (name); } b.proc.store.setTags (x, t); } b.editTags = false; state.clear(); b.rebuild(); }
                else if (h.type == 4 || h.type == 5) { const bool author = h.type == 4; ask (author ? "Author" : "Description", {}, author ? sel[0].author : sel[0].description, [safe, sel, author] (juce::String t) { if (safe == nullptr) return; for (auto& x : sel) if (author) safe->proc.store.setAuthor (x, t); else safe->proc.store.setDescription (x, t); safe->rebuild(); }, &b); } else if (h.type == 6) { b.contextMenuDelete(); }
                refresh(); return;
            }
        }
        Browser& b; int height = 100;
    };
    void contextMenuDelete() { contextMenu(); }

    MenekseProcessor& proc; std::function<void()> onClose; Kind kind = Kind::count; juce::MemoryBlock before; std::vector<int> shown, selection; int anchor = -1, hover = -1, scroll = 0; const float colW = 176.f;
    std::map<juce::String, juce::StringArray> active; juce::StringArray allOf; bool factoryOn = true, userOn = true, filterOn = true, onlyFavs = false, onlyPins = false, editTags = false, dragged = false;
    Filters filters; Info info; juce::Viewport filterPort, infoPort; juce::TextEditor search; InkButton clearSearch { "x", InkButton::Icon::None, 14.f }, pinOnly { "PIN", InkButton::Icon::None, 11.f }, favOnly { "FAV", InkButton::Icon::None, 11.f }, cancel { "CANCEL", InkButton::Icon::None, 12.f }, ok { "OK", InkButton::Icon::None, 13.f };
};
