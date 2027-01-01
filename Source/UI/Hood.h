#pragma once
#include <JuceHeader.h>
#include "Widgets.h"
#include "SeqPanel.h"

// The name plate. Lift it (OPEN) and the circuit board with the service trim pots is underneath.
class Hood : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 400, H = 114;
    Hood (MenekseProcessor& p, Hooks& h, PresetActions& a) : actions (a)
    {
        const juce::Colour amber (0xffc99a36), blue (0xff4a7fc6), red (0xffca5660), lilac (0xff9266da);
        struct T { const char* id; const char* cap; juce::Colour c; };
        for (auto& t : { T { P::tCut, "CUTOFF\n[oct]", amber }, T { P::tBass, "VCO HP\n[Hz]", amber }, T { P::tAccEnv, "ACCENV\n[%]", blue }, T { P::tAccAmp, "ACCAMP\n[%]", blue }, T { P::tC13, "SWEEP\n[time]", blue }, T { P::tScale, "V/OCT\n[scale]", red }, T { P::tPw, "SQR PW\nSHIFT", red }, T { P::tNoise, "VCA\nNOISE", amber }, T { P::tDrift, "DRIFT\n[ct]", lilac } })
            { auto* k = pots.add (new TrimPot (p, h, t.id, t.cap, t.c)); addChildComponent (k); }
        click = std::make_unique<SlideSwitch> (p, h, P::tClick, 1); addChildComponent (*click); addChildComponent (name); name.size = 15.f; name.text = [&p] { return p.unitName (Kind::Calibration); }; name.onClick = [this] { actions.browse (Kind::Calibration); }; name.onStep = [this] (int d) { actions.stepPreset (Kind::Calibration, d); }; name.onRightClick = [this] { actions.presetMenu (name, Kind::Calibration); };
    }
    bool animate = true;
    bool isOpen() const { return target > 0.5f; }
    void setOpen (bool o, bool now = false) { target = o ? 1.f : 0.f; if (now || ! animate) { pos = target; apply(); } else startTimerHz (60); if (o) apply(); }
    void paint (juce::Graphics& g) override
    {
        if (pos <= 0.f) return; auto r = getLocalBounds().toFloat().reduced (2.f); g.setColour (juce::Colour (0xff12081c)); g.fillRect (r); auto in = r.reduced (4.f);
        // violet circuit board
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3b1a72), 0.f, in.getY(), juce::Colour (0xff24104a), 0.f, in.getBottom(), false)); g.fillRect (in); g.setColour (juce::Colour (0xff6b41b0).withAlpha (0.55f)); juce::Random rn (3);
        for (int i = 0; i < 26; ++i) { juce::Path t; float x = in.getX() + rn.nextFloat() * in.getWidth(), y = in.getY() + rn.nextFloat() * in.getHeight(); t.startNewSubPath (x, y); for (int k = 0; k < 3; ++k) { const float d = 12.f + rn.nextFloat() * 44.f; if (k & 1) y += rn.nextBool() ? d * 0.4f : -d * 0.4f; else x += rn.nextBool() ? d : -d; t.lineTo (juce::jlimit (in.getX(), in.getRight(), x), juce::jlimit (in.getY(), in.getBottom(), y)); } g.strokePath (t, juce::PathStrokeType (1.2f)); g.fillEllipse (x - 2.f, y - 2.f, 4.f, 4.f); }
        g.setColour (juce::Colour (0xfff4ecff)); g.setFont (th::print_ (8.2f)); g.drawFittedText ("VCA\nCLICKS", juce::Rectangle<float> (354.f, 46.f, 38.f, 20.f).toNearestInt(), juce::Justification::centred, 2, 0.8f);
    }
    void paintOverChildren (juce::Graphics& g) override
    {
        const float off = -pos * (float) H; if (pos >= 1.f) { lid (g); return; }
        juce::Graphics::ScopedSaveState ss (g); g.addTransform (juce::AffineTransform::translation (0.f, off)); const auto& p = th::pal(); auto r = juce::Rectangle<float> (4.f, 0.f, (float) W - 12.f, (float) H - 2.f);
        if (pos > 0.f) { g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRect (r.translated (0.f, 5.f)); } g.setColour (p.body); g.fillRect (r); g.setTiledImageFill (th::plateTexture(), 0, 0, 1.f); g.fillRect (r);
        g.setColour (p.grooveDark); g.fillRect (r.getX(), 0.f, 1.5f, r.getHeight()); g.fillRect (r.getX(), r.getBottom() - 1.5f, r.getWidth(), 1.5f); g.fillRect (r.getRight() - 1.5f, 0.f, 1.5f, r.getHeight()); g.setColour (p.grooveLight); g.fillRect (r.getX() + 1.5f, 0.f, 1.f, r.getHeight()); g.fillRect (r.getRight(), 0.f, 1.f, r.getHeight()); g.fillRect (r.getX(), r.getBottom(), r.getWidth(), 1.f);
        // emblem: a violet with five petals
        { const juce::Point<float> c { 48.f, 56.f }; for (int i = 0; i < 5; ++i) { juce::Path pe; pe.addEllipse (-9.5f, -27.f, 19.f, 24.f); g.setColour (p.print.withAlpha (i == 0 || i == 1 || i == 4 ? 1.f : 0.86f)); g.fillPath (pe, juce::AffineTransform::rotation ((float) i * juce::MathConstants<float>::twoPi / 5.f).translated (c.x, c.y)); } g.setColour (p.body); g.fillEllipse (c.x - 6.5f, c.y - 6.5f, 13.f, 13.f); g.setColour (p.ledRed); g.fillEllipse (c.x - 3.f, c.y - 3.f, 6.f, 6.f); }
        const juce::String n (juce::CharPointer_UTF8 ("Menek\xc5\x9f" "e")); g.setFont (th::logo (46.f)); g.setColour (p.grooveDark.withAlpha (0.6f)); g.drawText (n, 86, 15, 250, 56, juce::Justification::centredLeft, false); g.setColour (p.print); g.drawText (n, 84, 13, 250, 56, juce::Justification::centredLeft, false); g.setFont (th::logo (20.f)); g.setColour (p.printDim); g.drawText ("Acid Line", 88, 66, 130, 26, juce::Justification::centredLeft, false);
        th::caption (g, "ASYNCED LABS  MN-3", { 200.f, 74.f, 140.f, 14.f }, 9.5f, juce::Justification::centredLeft, p.printDim); hatch (g, "OPEN", p.printDim);
    }
    void resized() override { name.setBounds (14, 8, 330, 34); int x = 10; for (auto* k : pots) { k->setBounds (x, 46, 38, 56); x += 38; } click->setBounds (362, 68, 22, 32); }
    void mouseDown (const juce::MouseEvent& e) override { if (latch().expanded (6.f).contains (e.position) || (! isOpen() && e.position.x > 330.f)) setOpen (! isOpen()); }
    void mouseMove (const juce::MouseEvent& e) override { setMouseCursor (latch().expanded (6.f).contains (e.position) ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
private:
    juce::Rectangle<float> latch() const { return pos > 0.5f ? juce::Rectangle<float> (350.f, 10.f, 36.f, 28.f) : juce::Rectangle<float> (344.f, 66.f, 38.f, 34.f); }
    void hatch (juce::Graphics& g, const juce::String& t, juce::Colour c) { const auto r = latch(); for (int i = 0; i < 4; ++i) { const float y = r.getY() + 4.f * (float) i, w = 12.f + 6.f * (float) i; g.setColour (c); g.fillRect (r.getCentreX() - w * 0.5f, y, w, 2.f); g.setColour (th::pal().grooveDark.withAlpha (0.5f)); g.fillRect (r.getCentreX() - w * 0.5f, y + 2.f, w, 0.8f); } th::caption (g, t, { r.getX() - 6.f, r.getY() + 17.f, r.getWidth() + 12.f, 14.f }, 11.f, juce::Justification::centred, c); }
    void lid (juce::Graphics& g) { hatch (g, "CLOSE", juce::Colour (0xffcdb4f5)); }
    void apply() { const bool v = pos > 0.01f || target > 0.5f; for (auto* k : pots) k->setVisible (v && pos > 0.02f); click->setVisible (v && pos > 0.02f); name.setVisible (v && pos > 0.02f); repaint(); }
    void timerCallback() override { const float d = target - pos; pos = std::abs (d) < 0.02f ? target : pos + d * 0.22f; if (juce::approximatelyEqual (pos, target)) stopTimer(); apply(); }
    PresetActions& actions; juce::OwnedArray<TrimPot> pots; std::unique_ptr<SlideSwitch> click; Lcd name; float pos = 0.f, target = 0.f;
};
