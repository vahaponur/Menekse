#pragma once
#include <JuceHeader.h>
#include "Widgets.h"
#include "SeqPanel.h"

// "3 /16 Full": drag the numbers, click the word. In a project from v2 it shows (and until touched uses) the old division.
class FractionLcd : public juce::Component, private juce::Timer
{
public:
    FractionLcd (MenekseProcessor& p, Hooks& h, bool rightSide) : proc (p), hooks (h), right (rightSide) { startTimerHz (10); setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paint (juce::Graphics& g) override
    {
        th::lcdBox (g, getLocalBounds().toFloat().withTrimmedBottom (1.5f)); const auto f = now(); const bool on = proc.param (P::dlySync) > 0.5f; g.setColour (on ? th::pal().lcdInk : th::pal().lcdDim); g.setFont (th::print_ (16.f)); const float h = (float) getHeight() - 1.f;
        g.drawText (juce::String (f.num), juce::Rectangle<float> (8.f, 0.f, 26.f, h), juce::Justification::centredRight, false); g.drawText ("/", juce::Rectangle<float> (34.f, 0.f, 14.f, h), juce::Justification::centred, false); g.drawText (mk::denNames()[f.den], juce::Rectangle<float> (48.f, 0.f, 28.f, h), juce::Justification::centredLeft, false);
        const double s = mk::fracBeats (f.num, f.den, f.mod) * 60.0 / juce::jmax (30.0f, proc.uiBpm.load()); const bool over = s > mk::maxDelaySeconds;
        if (over) { g.setColour (th::pal().part); g.setFont (th::print_ (11.f)); } g.drawText (over ? "16 s MAX" : mk::modNames()[f.mod], juce::Rectangle<float> (84.f, 0.f, (float) getWidth() - 92.f, h), juce::Justification::centredLeft, false);
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        zone = e.position.x < 40.f ? 0 : (e.position.x < 80.f ? 1 : 2); if (e.mods.isPopupMenu()) { hooks.paramMenu (*this, id (zone)); return; }
        y0 = e.position.y; start = now();
        if (zone == 2) { juce::PopupMenu m; for (int i = 0; i < 3; ++i) m.addItem (i + 1, mk::modNames()[i], true, i == start.mod); juce::Component::SafePointer<FractionLcd> safe (this); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe] (int r) { if (safe != nullptr && r > 0) { auto f = safe->now(); f.mod = r - 1; safe->store (f); } }); }
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu() || zone == 2) return; auto f = start; const int d = (int) ((y0 - e.position.y) / (zone == 0 ? 7.f : 14.f)); if (zone == 0) f.num = juce::jlimit (1, 32, f.num + d); else f.den = juce::jlimit (0, 6, f.den + d); store (f); }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override { if (std::abs (w.deltaY) < 0.03f) return; const int d = w.deltaY > 0 ? 1 : -1; auto f = now(); if (e.position.x < 40.f) f.num = juce::jlimit (1, 32, f.num + d); else if (e.position.x < 80.f) f.den = juce::jlimit (0, 6, f.den + d); else f.mod = juce::jlimit (0, 2, f.mod + d); store (f); }
private:
    const char* id (int z) const { static const char* l[] { P::dlyLN, P::dlyLD, P::dlyLM }; static const char* r[] { P::dlyRN, P::dlyRD, P::dlyRM }; return (right ? r : l)[z]; }
    int pi (const char* i) const { return (int) std::lround (proc.param (i)); }
    mk::Frac get (bool r) const { if (proc.param (P::dlyFrac) < 0.5f) return mk::divToFrac (pi (r ? P::dlyR : P::dlyL)); return r ? mk::Frac { pi (P::dlyRN), pi (P::dlyRD), pi (P::dlyRM) } : mk::Frac { pi (P::dlyLN), pi (P::dlyLD), pi (P::dlyLM) }; }
    mk::Frac now() const { return get (right); }
    void store (mk::Frac f)
    {
        if (proc.param (P::dlyFrac) < 0.5f) { const auto o = get (! right); proc.setParam (right ? P::dlyLN : P::dlyRN, (float) o.num); proc.setParam (right ? P::dlyLD : P::dlyRD, (float) o.den); proc.setParam (right ? P::dlyLM : P::dlyRM, (float) o.mod); }
        proc.setParam (id (0), (float) f.num); proc.setParam (id (1), (float) f.den); proc.setParam (id (2), (float) f.mod); proc.setParam (P::dlyFrac, 1.f); repaint();
    }
    void timerCallback() override { const auto f = now(); const int s = f.num * 1000 + f.den * 10 + f.mod + (proc.param (P::dlySync) > 0.5f ? 100000 : 0) + (int) proc.uiBpm.load() * 1000000; if (s != sig) { sig = s; repaint(); } }
    MenekseProcessor& proc; Hooks& hooks; bool right; int zone = 0, sig = -1; float y0 = 0.f; mk::Frac start { 3, 4, 0 };
};

// Square button with an LED, bound to a bool parameter
class ParamPad : public ParamControl
{
public:
    ParamPad (MenekseProcessor& p, Hooks& h, const juce::String& id, juce::String cap) : ParamControl (p, h, id), caption (std::move (cap)) {}
    void paint (juce::Graphics& g) override { auto r = juce::Rectangle<float> (42.f, 45.f).withCentre ({ (float) getWidth() * 0.5f, 24.f }); auto f = th::button (g, r, th::pal().keyWhite, false); th::barLed (g, { f.getCentreX() - 9.f, f.getY() + 8.f, 18.f, 4.5f }, real > 0.5f); th::caption (g, caption, { 0.f, 51.f, (float) getWidth(), 14.f }, 11.f); }
    void mouseDown (const juce::MouseEvent& e) override { if (! menuClick (e)) attach->setValueAsCompleteGesture (real > 0.5f ? 0.f : 1.f); }
private: juce::String caption;
};

// Insert effects. Tabs in signal order: click = show, LED = on / off, drag sideways = reorder. MORE folds the full panel out.
class FxPanel : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 434, shortH = 210, tallH = 366;
    FxPanel (MenekseProcessor& p, Hooks& h, PresetActions& a) : proc (p), hooks (h), actions (a)
    {
        struct K { const char* id; const char* cap; float x, y; bool basic; float bx; };
        auto add = [&] (int fx, std::initializer_list<K> list) { for (auto& k : list) { auto* c = new Knob (proc, hooks, k.id, k.cap); ctrl[fx].add (c); pos[fx].push_back ({ k.x, k.y, k.basic ? k.bx : -1.f }); addChildComponent (c); } };
        constexpr float c0 = 92.f, c1 = 176.f, c2 = 260.f, c3 = 344.f, lo = 301.f;
        add (mk::Reverb, { { P::revESize, "SIZE", 54.f, 151.f, false, 0 }, { P::revSize, "SIZE", 381.f, 151.f, false, 0 }, { P::revEDiff, "DIFFUSION", 134.f, 194.f, false, 0 }, { P::revMod, "MODULATION", 218.f, 194.f, false, 0 }, { P::revDiff, "DIFFUSION", 302.f, 194.f, false, 0 },
                           { P::revPre, "PREDELAY", c0, lo, true, c0 }, { P::revEl, "EARLY/LATE", c1, lo, true, c1 }, { P::revDecay, "FEEDBACK", c2, lo, true, c2 }, { P::revMix, "FX", c3, lo, true, c3 } });
        static const char* f[] { P::eqF1, P::eqF2, P::eqF3, P::eqF4 }; static const char* w[] { P::eqW1, P::eqW2, P::eqW3, P::eqW4 }; static const char* gn[] { P::eqG1, P::eqG2, P::eqG3, P::eqG4 }; static const char* bn[] { "LOW", "MID-LOW", "MID-HIGH", "HIGH" };
        for (int b = 0; b < 4; ++b) { const float x = c0 + 84.f * (float) b; add (mk::Eq, { { f[b], "", x, 136.f, false, 0 }, { w[b], "", x, 218.f, false, 0 }, { gn[b], bn[b], x, lo, true, x } }); }
        add (mk::Delay, { { P::dlyReso, "RESO", 386.f, 178.f, false, 0 }, { P::dlyTime, "TIME", 191.f, 178.f, false, 0 }, { P::dlyFb, "FEEDBACK", 50.f, lo, true, c0 }, { P::dlyCut, "CUTOFF", 218.f, lo, true, c1 }, { P::dlySpread, "SPREAD", 302.f, lo, true, c2 }, { P::dlyMix, "FX", 386.f, lo, true, c3 } });
        add (mk::Chorus, { { P::choOffset, "OFFSET", c0, 177.f, false, 0 }, { P::choMode, "MODE", c1, 177.f, false, 0 }, { P::choHp, "HI PASS", c2, 177.f, false, 0 }, { P::choVol, "VOLUME", c3, 177.f, false, 0 }, { P::choDepth, "DEPTH", c0, lo, true, c0 }, { P::choRate, "RATE", c1, lo, true, c1 }, { P::choSpatial, "SPATIAL", c2, lo, true, c2 }, { P::choMix, "FX", c3, lo, true, c3 } });
        add (mk::Limiter, { { P::limKnee, "KNEE", 138.f, 177.f, false, 0 }, { P::limRatio, "RATIO", 222.f, 177.f, false, 0 }, { P::limAtt, "ATTACK", 54.f, lo, true, c0 }, { P::limRel, "RELEASE", 138.f, lo, true, c1 }, { P::limThr, "THR", 222.f, lo, true, c2 }, { P::limGain, "GAIN", 306.f, lo, true, c3 } });
        eBright = make<ValueLcd> (P::revEBright, 15.f); lBright = make<ValueLcd> (P::revBright, 15.f); for (auto* b : { eBright.get(), lBright.get() }) { auto* self = b; b->display = [self, this] { return juce::String (juce::roundToInt (proc.param (self->id().toRawUTF8()) * 100.f)); }; }
        sync = std::make_unique<ParamPad> (proc, hooks, P::dlySync, "SYNC"); addChildComponent (*sync); clip = std::make_unique<ParamPad> (proc, hooks, P::limClip, "SOFT CLIP"); addChildComponent (*clip);
        fracL = std::make_unique<FractionLcd> (proc, hooks, false); fracR = std::make_unique<FractionLcd> (proc, hooks, true); addChildComponent (*fracL); addChildComponent (*fracR);
        type = make<ValueLcd> (P::dlyType, 16.f); shelf = std::make_unique<LedSwitch> (proc, hooks, P::eqShelf, "SHELVES"); addChildComponent (*shelf);
        addAndMakeVisible (name); name.text = [this] { return proc.unitName (kind()); }; name.onClick = [this] { actions.browse (kind()); }; name.onStep = [this] (int d) { actions.stepPreset (kind(), d); }; name.onRightClick = [this] { actions.presetMenu (name, kind()); };
        addAndMakeVisible (save); save.onClick = [this] { actions.savePreset (kind()); }; addAndMakeVisible (more); more.onClick = [this] { setMore (! isMore); };
        for (int fx : order()) if (isOn (fx) && fx != mk::Limiter) { selected = fx; break; }
        arrange(); startTimerHz (20);
    }
    std::function<void()> onSize;
    bool isOpen() const { return isMore; }
    void setMore (bool m) { isMore = m; arrange(); if (onSize) onSize(); }
    void select (int fx) { selected = fx; arrange(); }
    Kind kind() const { static const Kind k[] { Kind::Reverb, Kind::Eq, Kind::Delay, Kind::Chorus, Kind::Limiter }; return k[selected]; }

    void paint (juce::Graphics& g) override
    {
        const auto& p = th::pal(); const float w = (float) getWidth(), h = (float) getHeight();
        if (isMore) { auto r = juce::Rectangle<float> (0.f, 0.f, w, h - 4.f); g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillRect (r.translated (0.f, 4.f)); g.setColour (p.body); g.fillRect (r); g.setTiledImageFill (th::plateTexture(), 0, 0, 1.f); g.fillRect (r); g.setColour (p.grooveLight); g.fillRect (0.f, tabsH, 1.5f, h - tabsH - 4.f); g.setColour (p.grooveDark); g.fillRect (w - 1.5f, tabsH, 1.5f, h - tabsH - 4.f); g.fillRect (0.f, h - 5.5f, w, 1.5f); }
        const auto ord = order();
        for (int i = 0; i < 5; ++i)
        {
            const int fx = ord[(size_t) i]; const bool sel = fx == selected; auto r = tab (i);
            if (! sel) { g.setGradientFill (juce::ColourGradient (p.tabOff.darker (0.12f), 0.f, 0.f, p.tabOff, 0.f, tabsH, false)); g.fillRect (r); g.setColour (p.grooveLight.withAlpha (0.55f)); g.fillRect (r.getX(), r.getBottom() - 1.2f, r.getWidth(), 1.2f); g.setColour (p.grooveDark); g.fillRect (r.getX(), r.getBottom() - 2.6f, r.getWidth(), 1.4f); g.fillRect (r.getRight() - 1.2f, r.getY(), 1.2f, r.getHeight()); g.setColour (p.grooveLight.withAlpha (0.5f)); g.fillRect (r.getX(), r.getY(), 1.f, r.getHeight()); }
            th::led (g, juce::Rectangle<float> (9.f, 9.f).withCentre ({ r.getX() + 13.f, r.getCentreY() }), isOn (fx)); th::caption (g, mk::fxNames()[fx].toUpperCase(), r.withTrimmedLeft (23.f), 11.5f, juce::Justification::centredLeft, sel ? p.print : p.tabInk);
        }
        th::caption (g, "SAVE", { 2.f, 75.f, 52.f, 13.f }, 10.5f); th::caption (g, "PRESET", { 58.f, 82.f, 318.f, 14.f }, 11.f); th::caption (g, isMore ? "LESS" : "MORE", { 380.f, 75.f, 50.f, 13.f }, 10.5f);
        if (! isMore) return;
        if (selected == mk::Reverb)
        {
            th::caption (g, "BRIGHTNESS", { 158.f, 126.f, 120.f, 14.f }, 10.5f); th::caption (g, "EARLY", { 26.f, 236.f, 56.f, 14.f }, 12.f); th::caption (g, "LATE", { 354.f, 236.f, 54.f, 14.f }, 12.f);
            g.setColour (p.print); g.fillRect (53.3f, 207.f, 1.4f, 26.f); g.fillRect (380.3f, 207.f, 1.4f, 26.f); g.fillRect (83.f, 242.5f, 14.f, 1.4f); g.fillRect (340.f, 242.5f, 12.f, 1.4f);
        }
        else if (selected == mk::Eq) { th::caption (g, "FREQ", { 2.f, 129.f, 44.f, 14.f }, 11.f); th::caption (g, "WIDTH", { 2.f, 211.f, 44.f, 14.f }, 11.f); th::caption (g, "GAIN", { 2.f, 294.f, 44.f, 14.f }, 11.f); }
        else if (selected == mk::Delay) { if (proc.param (P::dlySync) > 0.5f) { th::caption (g, "LEFT", { 106.f, 121.f, 170.f, 14.f }, 11.f); th::caption (g, "RIGHT", { 106.f, 219.f, 170.f, 14.f }, 11.f); } th::caption (g, "TYPE", { 104.f, 341.f, 60.f, 14.f }, 11.f); }
        else if (selected == mk::Limiter)
        {
            auto r = juce::Rectangle<float> (290.f, 160.f, 130.f, 30.f); th::lcdBox (g, r); const float gr = juce::jlimit (0.f, 24.f, proc.uiGr.load()); auto in = r.reduced (5.f, 6.f); g.setColour (p.part.withAlpha (0.8f)); g.fillRect (in.withWidth (in.getWidth() * gr / 24.f)); g.setColour (p.lcdInk); g.setFont (th::print_ (12.f)); g.drawText ("-" + juce::String (gr, 1) + " dB", r, juce::Justification::centred, false); th::caption (g, "GAIN REDUCTION", { 284.f, 194.f, 142.f, 14.f }, 10.5f);
        }
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        dragFx = -1; const auto ord = order();
        for (int i = 0; i < 5; ++i) if (tab (i).contains (e.position))
        {
            const int fx = ord[(size_t) i]; static const char* on[] { P::revOn, P::eqOn, P::dlyOn, P::choOn, P::limOn };
            if (e.mods.isPopupMenu()) { hooks.paramMenu (*this, on[fx]); return; }
            if (e.position.x < tab (i).getX() + 22.f) { proc.setParam (on[fx], isOn (fx) ? 0.f : 1.f); repaint(); return; }
            dragFx = fx; select (fx); return;
        }
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (dragFx < 0 || std::abs (e.getDistanceFromDragStartX()) < 8) return;
        auto ord = order(); const int from = (int) std::distance (ord.begin(), std::find (ord.begin(), ord.end(), dragFx)), to = juce::jlimit (0, 4, (int) (e.position.x / ((float) W / 5.f)));
        if (to == from) return;
        const int step = to > from ? 1 : -1; for (int i = from; i != to; i += step) std::swap (ord[(size_t) i], ord[(size_t) (i + step)]);      // the others keep their order
        proc.setParam (P::fxOrder, (float) mk::encodeOrder (ord)); repaint();
    }

private:
    static constexpr float tabsH = 34.f;
    struct Pos { float x, y, bx; };
    template <typename T> std::unique_ptr<T> make (const char* id, float size) { auto c = std::make_unique<T> (proc, hooks, id, size); addChildComponent (*c); return c; }
    std::array<int, 5> order() const { return mk::decodeOrder ((int) std::lround (proc.param (P::fxOrder))); }
    bool isOn (int fx) const { static const char* on[] { P::revOn, P::eqOn, P::dlyOn, P::choOn, P::limOn }; return proc.param (on[fx]) > 0.5f; }
    juce::Rectangle<float> tab (int i) const { const float w = (float) W / 5.f; return { w * (float) i, 0.f, w, tabsH }; }
    void arrange()
    {
        const bool sy = proc.param (P::dlySync) > 0.5f; lastSync = sy;
        for (int fx = 0; fx < 5; ++fx) for (int i = 0; i < ctrl[fx].size(); ++i)
        {
            auto* k = ctrl[fx][i]; const auto& q = pos[fx][(size_t) i]; bool vis = fx == selected && (isMore || q.bx >= 0.f); if (k->id() == P::dlyTime) vis = vis && ! sy; k->setVisible (vis);
            if (isMore) k->place (q.x, q.y); else if (q.bx >= 0.f) k->place (q.bx, 146.f);
        }
        const bool rv = isMore && selected == mk::Reverb, dl = isMore && selected == mk::Delay; eBright->setVisible (rv); lBright->setVisible (rv); sync->setVisible (dl); type->setVisible (dl); fracL->setVisible (dl && sy); fracR->setVisible (dl && sy); clip->setVisible (isMore && selected == mk::Limiter); shelf->setVisible (isMore && selected == mk::Eq);
        save.setBounds (7, 47, 43, 27); name.setBounds (58, 46, 318, 35); more.setBounds (384, 47, 43, 27); eBright->setBounds (106, 117, 56, 33); lBright->setBounds (274, 117, 56, 33); sync->setBounds (14, 154, 70, 68); fracL->setBounds (106, 138, 170, 35); fracR->setBounds (106, 180, 170, 35); type->setBounds (106, 278, 56, 46); clip->setBounds (352, 277, 76, 68); shelf->setBounds (4, 336, 84, 18); repaint();
    }
    void timerCallback() override
    {
        if ((proc.param (P::dlySync) > 0.5f) != lastSync) arrange();
        int s = (int) std::lround (proc.param (P::fxOrder)) * 64; for (int fx = 0; fx < 5; ++fx) s += isOn (fx) ? 1 << fx : 0; if (isMore && selected == mk::Limiter) s += (int) (proc.uiGr.load() * 10.f) * 8192; if (s != sig) { sig = s; repaint(); }
    }
    MenekseProcessor& proc; Hooks& hooks; PresetActions& actions; juce::OwnedArray<Knob> ctrl[5]; std::vector<Pos> pos[5];
    std::unique_ptr<ValueLcd> eBright, lBright, type; std::unique_ptr<ParamPad> sync, clip; std::unique_ptr<FractionLcd> fracL, fracR; std::unique_ptr<LedSwitch> shelf; Lcd name; Pad save { {}, Pad::Face::A }, more { {}, Pad::Face::White };
    int selected = mk::Reverb, dragFx = -1, sig = -1; bool isMore = false, lastSync = true;
};
