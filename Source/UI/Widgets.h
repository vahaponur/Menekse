#pragma once
#include <JuceHeader.h>
#include "LookAndFeel.h"
#include "KnobRenderer.h"
#include "../PluginProcessor.h"

// What the controls need from the window around them.
struct Hooks
{
    virtual ~Hooks() = default;
    virtual void paramMenu (juce::Component& at, const juce::String& id) = 0;      // right-click: value, MIDI learn
    virtual void showTip (juce::Component& at, const juce::String& text) = 0;      // value read-out while dragging / hovering
    virtual void hideTip() = 0;
};

// A control bound to one parameter. Right-click opens the parameter menu everywhere.
class ParamControl : public juce::Component
{
public:
    ParamControl (MenekseProcessor& p, Hooks& h, const juce::String& id) : proc (p), hooks (h), param (*p.parameter (id)), paramId (id)
    {
        attach = std::make_unique<juce::ParameterAttachment> (param, [this] (float v) { real = v; valueChanged(); repaint(); });
        attach->sendInitialUpdate();
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }
    float norm() const { return param.convertTo0to1 (real); }
    juce::String valueText() const { return param.getText (param.convertTo0to1 (real), 64); }
    const juce::String& id() const { return paramId; }
    void setReal (float v) { attach->setValueAsCompleteGesture (v); }
    virtual void valueChanged() {}
protected:
    bool menuClick (const juce::MouseEvent& e) { if (! e.mods.isPopupMenu()) return false; hooks.hideTip(); hooks.paramMenu (*this, paramId); return true; }
    MenekseProcessor& proc; Hooks& hooks;
    juce::RangedAudioParameter& param; juce::String paramId;
    std::unique_ptr<juce::ParameterAttachment> attach;
    float real = 0.f;
};

// Metal knob with its printed scale and caption. Drag up / down; Cmd or Shift = fine; wheel; double-click = back to the preset's value.
class Knob : public ParamControl, private juce::Timer
{
public:
    Knob (MenekseProcessor& p, Hooks& h, const juce::String& id, juce::String cap, float diameter = 60.f, int marksOnScale = 11)
        : ParamControl (p, h, id), caption (std::move (cap)), dia (diameter), marks (marksOnScale) {}
    void place (float cx, float cy, float captionGap = 47.f)          // centre of the knob
    {
        const float half = juce::jmax (dia * 0.75f + 2.f, 44.f); gap = captionGap;
        setBounds (juce::Rectangle<float> (cx - half, cy - dia * 0.5f - 14.f, half * 2.f, dia * 0.5f + 14.f + captionGap + 8.f).getSmallestIntegerContainer());
        centre = { cx - (float) getX(), cy - (float) getY() };
    }
    void setDimmed (bool d) { if (d != dimmed) { dimmed = d; repaint(); } }
    void setCaption (const juce::String& c) { if (c != caption) { caption = c; repaint(); } }

    void paint (juce::Graphics& g) override
    {
        knob::scale (g, centre, dia * 0.5f + 4.f, marks, dia > 90.f ? 9.f : (dia > 56.f ? 6.5f : 5.5f));
        knob::draw (g, knob::Type::Knob, centre, dia, juce::degreesToRadians (-150.f + 300.f * norm()));
        if (dimmed) { g.setColour (th::pal().body.withAlpha (0.45f)); g.fillEllipse (juce::Rectangle<float> (dia + 2.f, dia + 2.f).withCentre (centre)); }
        if (caption.isNotEmpty()) th::caption (g, caption, { 0.f, centre.y + gap - 7.f, (float) getWidth(), 14.f }, dia > 90.f ? 12.f : 11.f, juce::Justification::centred, dimmed ? th::pal().printDim : th::pal().print);
    }
    bool hitTest (int x, int y) override { return juce::Point<float> ((float) x, (float) y).getDistanceFrom (centre) <= dia * 0.5f + 6.f; }
    void mouseEnter (const juce::MouseEvent&) override { if (! dragging) startTimer (450); }
    void mouseExit (const juce::MouseEvent&) override { stopTimer(); if (! dragging) hooks.hideTip(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (menuClick (e)) return;
        dragging = true; lastY = e.position.y; pos = norm(); attach->beginGesture(); tip();
    }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! dragging) return;
        const float d = (lastY - e.position.y) * (e.mods.isCommandDown() || e.mods.isCtrlDown() || e.mods.isShiftDown() ? 0.0006f : 0.005f);
        lastY = e.position.y; pos = juce::jlimit (0.f, 1.f, pos + d);
        attach->setValueAsPartOfGesture (param.convertFrom0to1 (pos)); tip();
    }
    void mouseUp (const juce::MouseEvent& e) override { if (! dragging) return; dragging = false; attach->endGesture(); if (! contains (e.getPosition())) hooks.hideTip(); }
    void mouseDoubleClick (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) { attach->setValueAsCompleteGesture (proc.referenceValue (paramId)); tip(); } }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        if (std::abs (w.deltaY) < 0.0001f) return;
        const bool steps = param.isDiscrete();
        const float d = steps ? (w.deltaY > 0 ? 1.f : -1.f) / (float) juce::jmax (1, param.getNumSteps() - 1) : w.deltaY * (e.mods.isCommandDown() || e.mods.isShiftDown() ? 0.02f : 0.16f);
        attach->setValueAsCompleteGesture (param.convertFrom0to1 (juce::jlimit (0.f, 1.f, norm() + d))); tip();
    }
private:
    void tip() { hooks.showTip (*this, valueText()); }
    void timerCallback() override { stopTimer(); if (isMouseOver()) tip(); }
    juce::String caption; float dia, gap = 47.f; int marks; juce::Point<float> centre;
    bool dragging = false, dimmed = false; float lastY = 0.f, pos = 0.f;
};

// Service trim pot
class TrimPot : public ParamControl
{
public:
    TrimPot (MenekseProcessor& p, Hooks& h, const juce::String& id, juce::String cap, juce::Colour c) : ParamControl (p, h, id), caption (std::move (cap)), disc (c) {}
    void paint (juce::Graphics& g) override
    {
        g.setColour (juce::Colour (0xfff4ecff)); g.setFont (th::print_ (8.2f));
        g.drawFittedText (caption, 0, 0, getWidth(), 20, juce::Justification::centred, 2, 0.8f);
        knob::draw (g, knob::Type::Trim, { (float) getWidth() * 0.5f, 36.f }, 28.f, juce::degreesToRadians (-150.f + 300.f * norm()), disc);
    }
    void mouseDown (const juce::MouseEvent& e) override { if (menuClick (e)) return; down = true; lastY = e.position.y; pos = norm(); attach->beginGesture(); hooks.showTip (*this, valueText()); }
    void mouseDrag (const juce::MouseEvent& e) override { if (! down) return; pos = juce::jlimit (0.f, 1.f, pos + (lastY - e.position.y) * (e.mods.isCommandDown() || e.mods.isShiftDown() ? 0.0006f : 0.006f)); lastY = e.position.y; attach->setValueAsPartOfGesture (param.convertFrom0to1 (pos)); hooks.showTip (*this, valueText()); }
    void mouseUp (const juce::MouseEvent&) override { if (down) { down = false; attach->endGesture(); hooks.hideTip(); } }
    void mouseDoubleClick (const juce::MouseEvent&) override { attach->setValueAsCompleteGesture (proc.referenceValue (paramId)); }
private:
    juce::String caption; juce::Colour disc; bool down = false; float lastY = 0.f, pos = 0.f;
};

// LED that toggles a bool parameter, with its name printed beside it
class LedSwitch : public ParamControl
{
public:
    enum class Tone { Red, Cyan };
    LedSwitch (MenekseProcessor& p, Hooks& h, const juce::String& id, juce::String text = {}, Tone t = Tone::Red) : ParamControl (p, h, id), label (std::move (text)), tone (t) {}
    void paint (juce::Graphics& g) override
    {
        const float d = 9.f; auto r = juce::Rectangle<float> (d, d).withCentre ({ label.isEmpty() ? (float) getWidth() * 0.5f : 9.f, (float) getHeight() * 0.5f });
        th::led (g, r, real > 0.5f, tone == Tone::Red ? th::pal().ledRed : th::pal().ledCyan);
        if (label.isNotEmpty()) th::caption (g, label, getLocalBounds().toFloat().withTrimmedLeft (19.f), 11.f, juce::Justification::centredLeft);
    }
    void mouseDown (const juce::MouseEvent& e) override { if (! menuClick (e)) attach->setValueAsCompleteGesture (real > 0.5f ? 0.f : 1.f); }
private:
    juce::String label; Tone tone;
};

// Black slide switch, two positions, top = `topValue`
class SlideSwitch : public ParamControl
{
public:
    SlideSwitch (MenekseProcessor& p, Hooks& h, const juce::String& id, int topVal) : ParamControl (p, h, id), topValue (topVal) {}
    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (1.f);
        g.setColour (th::pal().grooveLight.withAlpha (0.7f)); g.fillRoundedRectangle (r.translated (0.f, 1.2f), 2.f);
        g.setColour (juce::Colour (0xff0e0716)); g.fillRoundedRectangle (r, 2.f);
        auto in = r.reduced (2.f); const bool up = (int) std::lround (real) == topValue; const float half = in.getHeight() * 0.5f;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1b1226), 0.f, in.getY(), juce::Colour (0xff362a45), 0.f, in.getBottom(), false)); g.fillRect (in);
        auto cap = in.withHeight (half + 1.f).withY (up ? in.getY() : in.getBottom() - half - 1.f);
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRect (cap.translated (0.f, 2.f).getIntersection (in));
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff6c5d80), 0.f, cap.getY(), juce::Colour (0xff30253d), 0.f, cap.getBottom(), false)); g.fillRect (cap);
        const int ridges = 5; const float step = cap.getHeight() / (float) ridges;
        for (int i = 0; i < ridges; ++i) { const float y = cap.getY() + step * (float) i; g.setColour (juce::Colours::white.withAlpha (0.26f)); g.fillRect (cap.getX(), y + 0.6f, cap.getWidth(), 0.9f); g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillRect (cap.getX(), y + step - 1.1f, cap.getWidth(), 1.1f); }
    }
    void mouseDown (const juce::MouseEvent& e) override { if (! menuClick (e)) attach->setValueAsCompleteGesture (real > 0.5f ? 0.f : 1.f); }
private:
    int topValue;
};

// PLAY MODE: EXT - SEQ - ARP
class ModeSelector : public ParamControl
{
public:
    ModeSelector (MenekseProcessor& p, Hooks& h) : ParamControl (p, h, P::mode) {}
    void paint (juce::Graphics& g) override
    {
        const auto c = centre(); static const char* n[] { "EXT", "SEQ", "ARP" };
        for (int i = 0; i < 3; ++i)
        {
            const float a = angle (i); const juce::Point<float> d { std::sin (a), -std::cos (a) }; const auto dot = c + d * (radius + 9.f);
            const bool on = i == (int) std::lround (real);
            g.setColour (on ? th::pal().ledRed : th::pal().print); g.fillEllipse (juce::Rectangle<float> (7.f, 7.f).withCentre (dot));
            if (on) { g.setColour (th::pal().ledRed.withAlpha (0.3f)); g.fillEllipse (juce::Rectangle<float> (14.f, 14.f).withCentre (dot)); }
            th::caption (g, n[i], juce::Rectangle<float> (36.f, 14.f).withCentre (dot + (i == 1 ? juce::Point<float> (0.f, -12.f) : juce::Point<float> (i == 0 ? -22.f : 22.f, -1.f))), 12.f);
        }
        knob::draw (g, knob::Type::Selector, c, radius * 2.f, angle ((int) std::lround (real)));
        th::caption (g, "PLAY MODE", { 0.f, c.y + radius + 14.f, (float) getWidth(), 16.f }, 13.f);
    }
    void mouseDown (const juce::MouseEvent& e) override { if (! menuClick (e)) pick (e); }
    void mouseDrag (const juce::MouseEvent& e) override { if (! e.mods.isPopupMenu()) pick (e); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { if (std::abs (w.deltaY) > 0.05f) set ((int) std::lround (real) + (w.deltaY > 0 ? 1 : -1)); }
private:
    juce::Point<float> centre() const { return { (float) getWidth() * 0.5f, 87.f }; }
    static float angle (int i) { return juce::degreesToRadians (-42.f + 42.f * (float) i); }
    void set (int i) { i = juce::jlimit (0, 2, i); if (i != (int) std::lround (real)) attach->setValueAsCompleteGesture ((float) i); }
    void pick (const juce::MouseEvent& e) { const auto d = e.position - centre(); const float a = std::atan2 (d.x, -d.y); set (a < angle (1) - 0.35f ? 0 : (a > angle (1) + 0.35f ? 2 : 1)); }
    static constexpr float radius = 47.f;
};

// Push button. ledState: 0 off, 1 red, 2 blue; no function = no LED.
class Pad : public juce::Button
{
public:
    enum class Face { White, Dark, A, B, C };
    Pad (const juce::String& t, Face f = Face::White, float textHeight = 14.f) : juce::Button (t), face (f), size (textHeight) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    std::function<int()> ledState; std::function<void()> onRightClick;
    bool latched = false;
    void paintButton (juce::Graphics& g, bool, bool down) override
    {
        const auto& p = th::pal(); const juce::Colour c = face == Face::White ? p.keyWhite : (face == Face::Dark ? p.btnDark : (face == Face::A ? p.btnA : (face == Face::B ? p.btnB : p.btnC)));
        auto f = th::button (g, getLocalBounds().toFloat().withTrimmedBottom (2.f), c, down || latched);
        float textY = f.getY();
        if (ledState)
        {
            const int s = ledState(); const float w = juce::jmin (18.f, f.getWidth() * 0.45f);
            if (f.getHeight() < 30.f && getButtonText().isNotEmpty())
            {
                th::barLed (g, { f.getX() + 8.f, f.getCentreY() - 2.f, 14.f, 4.f }, s != 0, s == 2 ? p.ledBlue : p.ledRed);
                g.setColour (th::inkOn (c)); g.setFont (th::print_ (size)); g.drawText (getButtonText(), f.withTrimmedLeft (22.f), juce::Justification::centred, false); return;
            }
            th::barLed (g, { f.getCentreX() - w * 0.5f, f.getY() + juce::jmax (4.f, f.getHeight() * 0.15f), w, 4.f }, s != 0, s == 2 ? p.ledBlue : p.ledRed);
            textY = f.getY() + f.getHeight() * 0.28f;
        }
        g.setColour (th::inkOn (c).withAlpha (isEnabled() ? 1.f : 0.4f)); g.setFont (th::print_ (size));
        g.drawFittedText (getButtonText(), juce::Rectangle<float> (f.getX(), textY, f.getWidth(), f.getBottom() - textY).toNearestInt(), juce::Justification::centred, 1, 0.8f);
    }
    void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) { if (onRightClick) onRightClick(); return; } juce::Button::mouseDown (e); }
private:
    Face face; float size;
};

// Small gear button
class Gear : public juce::Button
{
public:
    Gear() : juce::Button ("options") { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        const auto c = getLocalBounds().toFloat().getCentre(); const float R = juce::jmin ((float) getWidth(), (float) getHeight()) * 0.40f;
        juce::Path p; for (int i = 0; i < 8; ++i) { const float a = (float) i * juce::MathConstants<float>::pi / 4.f; juce::Path t; t.addRectangle (-R * 0.20f, -R, R * 0.40f, R * 0.5f); p.addPath (t, juce::AffineTransform::rotation (a).translated (c.x, c.y)); }
        p.addEllipse (juce::Rectangle<float> (R * 1.44f, R * 1.44f).withCentre (c)); g.setColour (over ? th::pal().print : th::pal().print.withAlpha (0.9f)); g.fillPath (p);
        g.setColour (th::pal().body); g.fillEllipse (juce::Rectangle<float> (R * 0.62f, R * 0.62f).withCentre (c));
    }
};

// Liquid-crystal text window. Hovering its right end shows previous / next arrows.
class Lcd : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    std::function<juce::String()> text, sub; std::function<void()> onClick, onRightClick; std::function<void (int)> onStep;
    float size = 15.f; juce::Justification just = juce::Justification::centredLeft;
    Lcd() { setMouseCursor (juce::MouseCursor::PointingHandCursor); startTimerHz (12); }
    void paint (juce::Graphics& g) override
    {
        const auto& p = th::pal(); th::lcdBox (g, getLocalBounds().toFloat().withTrimmedBottom (1.5f));
        auto r = getLocalBounds().toFloat().withTrimmedBottom (1.5f).reduced (9.f, 4.f);
        if (arrows()) { r.removeFromRight (40.f); for (int i = 0; i < 2; ++i) { auto b = arrow (i); g.setColour (p.lcdInk); g.fillRect (b); juce::Path t; const auto c = b.getCentre(); const float s = i == 0 ? -1.f : 1.f; t.addTriangle (c.x + 4.f * s, c.y, c.x - 3.f * s, c.y - 5.f, c.x - 3.f * s, c.y + 5.f); g.setColour (p.lcd); g.fillPath (t); } }
        else if (sub) { g.setFont (th::print_ (9.5f)); g.setColour (p.lcdDim); g.drawText (sub(), r, juce::Justification::centredRight, false); }
        g.setColour (p.lcdInk); g.setFont (th::print_ (size)); if (text) g.drawText (text(), r, just, true);
    }
    void mouseEnter (const juce::MouseEvent&) override { repaint(); }
    void mouseExit (const juce::MouseEvent&) override { repaint(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu()) { if (onRightClick) onRightClick(); return; }
        if (arrows()) for (int i = 0; i < 2; ++i) if (arrow (i).contains (e.position)) { onStep (i == 0 ? -1 : 1); repaint(); return; }
        if (onClick) onClick();
    }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { if (onStep && std::abs (w.deltaY) > 0.04f) { onStep (w.deltaY > 0 ? -1 : 1); repaint(); } }
private:
    bool arrows() const { return onStep && isMouseOver(); }
    juce::Rectangle<float> arrow (int i) const { const float h = (float) getHeight() - 15.f; return { (float) getWidth() - 46.f + 20.f * (float) i, 7.f, 18.f, h }; }
    void timerCallback() override { const auto t = (text ? text() : juce::String()) + "|" + (sub ? sub() : juce::String()); if (t != last) { last = t; repaint(); } }
    juce::String last;
};

// Small numeric LCD for a parameter: drag or wheel changes it, click opens the list of a choice.
class ValueLcd : public ParamControl
{
public:
    ValueLcd (MenekseProcessor& p, Hooks& h, const juce::String& id, float textSize = 14.f) : ParamControl (p, h, id), size (textSize) {}
    std::function<juce::String()> display; std::function<void()> beforeEdit;
    void paint (juce::Graphics& g) override
    {
        th::lcdBox (g, getLocalBounds().toFloat().withTrimmedBottom (1.5f), 3.5f); g.setColour (th::pal().lcdInk); g.setFont (th::print_ (size));
        g.drawText (display ? display() : valueText(), getLocalBounds().withTrimmedBottom (1), juce::Justification::centred, false);
    }
    void mouseDown (const juce::MouseEvent& e) override { if (menuClick (e)) return; startY = e.position.y; start = norm(); moved = false; }
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu() || std::abs (e.position.y - startY) < 3.f) return;
        if (! moved && beforeEdit) beforeEdit();
        moved = true;
        const float span = param.isDiscrete() ? juce::jmax (90.f, (float) param.getNumSteps() * 5.f) : 180.f;
        attach->setValueAsCompleteGesture (param.convertFrom0to1 (juce::jlimit (0.f, 1.f, start + (startY - e.position.y) / span)));
    }
    void mouseUp (const juce::MouseEvent& e) override
    {
        auto* c = dynamic_cast<juce::AudioParameterChoice*> (&param);
        if (moved || e.mods.isPopupMenu() || c == nullptr) return;
        juce::PopupMenu m; for (int i = 0; i < c->choices.size(); ++i) m.addItem (i + 1, c->choices[i], true, i == c->getIndex());
        juce::Component::SafePointer<ValueLcd> safe (this);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [safe] (int r) { if (safe != nullptr && r > 0) { if (safe->beforeEdit) safe->beforeEdit(); safe->setReal ((float) (r - 1)); } });
    }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
    {
        if (std::abs (w.deltaY) < 0.02f) return;
        if (beforeEdit) beforeEdit();
        const float d = param.isDiscrete() ? 1.f / (float) juce::jmax (1, param.getNumSteps() - 1) : 0.01f;
        attach->setValueAsCompleteGesture (param.convertFrom0to1 (juce::jlimit (0.f, 1.f, norm() + (w.deltaY > 0 ? d : -d))));
    }
private:
    float size, startY = 0.f, start = 0.f; bool moved = false;
};

// Two columns of LED segments with the dB scale between them
class VuMeter : public juce::Component, private juce::Timer
{
public:
    explicit VuMeter (MenekseProcessor& p) : proc (p) { startTimerHz (30); }
    void paint (juce::Graphics& g) override
    {
        static const int db[] { 6, 3, 0, -3, -6, -9, -12, -15, -18, -21, -24 }; const float step = ((float) getHeight() - 18.f) / 11.f, w = (float) getWidth();
        const float lv[] { juce::Decibels::gainToDecibels (proc.levelL.load() + 1.0e-6f), juce::Decibels::gainToDecibels (proc.levelR.load() + 1.0e-6f) };
        for (int i = 0; i < 11; ++i)
        {
            const float y = step * (float) i + 1.5f;
            for (int c = 0; c < 2; ++c)
            {
                const bool on = lv[c] >= (float) db[i] - 0.5f; const juce::Colour lit = i < 2 ? th::pal().ledRed : (i == 2 ? juce::Colour (0xffffb04a) : juce::Colour (0xffb98cff));
                auto r = juce::Rectangle<float> (c == 0 ? 0.f : w - 21.f, y, 21.f, 6.5f);
                g.setColour (juce::Colour (0xff0f0717)); g.fillRect (r); g.setColour (on ? lit : lit.darker (2.6f).withMultipliedSaturation (0.8f)); g.fillRect (r.reduced (1.2f));
                if (on) { g.setColour (lit.withAlpha (0.22f)); g.fillRect (r.expanded (2.f)); g.setColour (juce::Colours::white.withAlpha (0.35f)); g.fillRect (r.reduced (1.2f).withHeight (1.2f)); }
            }
            th::caption (g, (db[i] > 0 ? "+" : "") + juce::String (db[i]), { 21.f, y - 2.f, w - 42.f, 10.f }, 9.5f);
        }
        th::caption (g, "OUTPUT", { -6.f, (float) getHeight() - 15.f, w + 12.f, 14.f }, 11.f);
    }
private:
    void timerCallback() override { const int s = (int) (proc.levelL.load() * 400.f) * 1000 + (int) (proc.levelR.load() * 400.f); if (s != last) { last = s; repaint(); } }
    MenekseProcessor& proc; int last = -1;
};

// ---- ink on glass: flat controls drawn inside an LCD
class InkButton : public juce::Button
{
public:
    enum class Icon { None, Left, Right, Up, Down, Undo, Redo };
    InkButton (const juce::String& t, Icon i = Icon::None, float textHeight = 12.f) : juce::Button (t), icon (i), size (textHeight) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    std::function<bool()> lit; bool outline = false; juce::Justification just = juce::Justification::centred;
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        const auto& p = th::pal(); auto r = getLocalBounds().toFloat(); bool solid = outline ? (down || (lit && lit())) : ! (lit && ! lit());
        if (down && ! outline) solid = false;
        const auto paper = p.lcd, ink = th::ink();
        if (solid) { g.setColour (isEnabled() ? ink : p.lcdDim); g.fillRect (r); } else { g.setColour (ink); g.drawRect (r, 1.6f); }
        if (over && ! solid) { g.setColour (ink.withAlpha (0.08f)); g.fillRect (r); }
        const auto c = solid ? paper : ink; g.setColour (c); const auto m = r.getCentre(); juce::Path t;
        switch (icon)
        {
            case Icon::Left: t.addTriangle (m.x - 4.f, m.y, m.x + 3.5f, m.y - 5.5f, m.x + 3.5f, m.y + 5.5f); break;
            case Icon::Right: t.addTriangle (m.x + 4.f, m.y, m.x - 3.5f, m.y - 5.5f, m.x - 3.5f, m.y + 5.5f); break;
            case Icon::Up: t.addTriangle (m.x, m.y - 4.f, m.x - 6.f, m.y + 3.5f, m.x + 6.f, m.y + 3.5f); break;
            case Icon::Down: t.addTriangle (m.x, m.y + 4.f, m.x - 6.f, m.y - 3.5f, m.x + 6.f, m.y - 3.5f); break;
            case Icon::Undo: case Icon::Redo:
            {
                const float s = icon == Icon::Undo ? 1.f : -1.f; juce::Path a; a.addCentredArc (m.x, m.y + 1.5f, 5.f, 4.5f, 0.f, s * -1.2f, s * 2.4f, true); g.strokePath (a, juce::PathStrokeType (1.8f));
                t.addTriangle (m.x - s * 8.f, m.y + 1.f, m.x - s * 2.5f, m.y - 5.5f, m.x - s * 1.5f, m.y + 2.f); break;
            }
            default: break;
        }
        g.fillPath (t);
        if (icon == Icon::None) { g.setFont (th::print_ (size)); g.drawText (getButtonText(), r.reduced (4.f, 0.f), just, true); }
    }
private:
    Icon icon; float size;
};

// name  < value >  unit, inside an LCD
class InkStepper : public juce::Component
{
public:
    std::function<juce::String()> value; std::function<void (int)> onStep; std::function<void()> onClick;
    juce::String name, unit; float nameW = 72.f, valueW = 40.f;
    explicit InkStepper (juce::String n, juce::String u = {}) : name (std::move (n)), unit (std::move (u)) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paint (juce::Graphics& g) override
    {
        const auto& p = th::pal(); const float h = (float) getHeight(); g.setColour (p.lcdInk); g.setFont (th::print_ (12.f)); g.drawText (name, juce::Rectangle<float> (0.f, 0.f, nameW, h), juce::Justification::centredLeft, false);
        for (int i = 0; i < 2; ++i) { auto b = arrow (i); g.setColour (th::ink()); g.fillRect (b); const auto c = b.getCentre(); const float s = i == 0 ? -1.f : 1.f; juce::Path t; t.addTriangle (c.x + 4.f * s, c.y, c.x - 3.5f * s, c.y - 5.5f, c.x - 3.5f * s, c.y + 5.5f); g.setColour (p.lcd); g.fillPath (t); }
        g.setColour (p.lcdInk); g.setFont (th::print_ (16.f)); if (value) g.drawText (value(), juce::Rectangle<float> (nameW + 20.f, 0.f, valueW, h), juce::Justification::centred, false);
        g.setFont (th::print_ (13.f)); g.drawText (unit, juce::Rectangle<float> (nameW + valueW + 46.f, 0.f, 24.f, h), juce::Justification::centredLeft, false);
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        y0 = e.position.y; acc = 0; if (e.mods.isPopupMenu()) return;
        for (int i = 0; i < 2; ++i) if (arrow (i).expanded (2.f, 4.f).contains (e.position)) { step (i == 0 ? -1 : 1); return; }
        if (e.position.x > nameW && onClick) onClick();
    }
    void mouseDrag (const juce::MouseEvent& e) override { const int n = (int) ((y0 - e.position.y) / 7.f); if (n != acc) { step (n - acc); acc = n; } }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { if (std::abs (w.deltaY) > 0.02f) step (w.deltaY > 0 ? 1 : -1); }
private:
    void step (int d) { if (onStep) onStep (d); repaint(); }
    juce::Rectangle<float> arrow (int i) const { return { i == 0 ? nameW : nameW + 22.f + valueW, 1.f, 17.f, (float) getHeight() - 2.f }; }
    float y0 = 0.f; int acc = 0;
};

// Knob drawn in ink: a circle with a hand
class InkKnob : public juce::Component
{
public:
    std::function<float()> get; std::function<void (float)> set; juce::String name; bool active = true; float def = 0.5f;
    explicit InkKnob (juce::String n) : name (std::move (n)) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paint (juce::Graphics& g) override
    {
        const auto& p = th::pal(); const auto ink = active ? p.lcdInk : p.lcdDim; const float R = 11.5f; const juce::Point<float> c { (float) getWidth() * 0.5f, 13.5f }; const float v = get ? get() : 0.f, a = juce::degreesToRadians (-150.f + 300.f * v);
        g.setColour (ink); g.drawEllipse (juce::Rectangle<float> (R * 2, R * 2).withCentre (c), 2.f); g.drawLine (c.x, c.y, c.x + std::sin (a) * R, c.y - std::cos (a) * R, 2.2f);
        g.setFont (th::print_ (10.5f)); g.drawText (drag ? juce::String (juce::roundToInt (v * 100.f)) + "%" : name, 0, 28, getWidth(), 13, juce::Justification::centred, false);
    }
    void mouseDown (const juce::MouseEvent& e) override { y0 = e.position.y; v0 = get(); drag = active; repaint(); }
    void mouseDrag (const juce::MouseEvent& e) override { if (active) { set (juce::jlimit (0.f, 1.f, v0 + (y0 - e.position.y) * 0.006f)); repaint(); } }
    void mouseUp (const juce::MouseEvent&) override { drag = false; repaint(); }
    void mouseDoubleClick (const juce::MouseEvent&) override { if (active) { set (def); repaint(); } }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { if (active) { set (juce::jlimit (0.f, 1.f, get() + w.deltaY * 0.2f)); repaint(); } }
private:
    float y0 = 0.f, v0 = 0.f; bool drag = false;
};
