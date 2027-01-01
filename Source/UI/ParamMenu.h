#pragma once
#include <JuceHeader.h>
#include "Widgets.h"

// Right-click on any control: its name, its value (type a new one), and the MIDI controller it listens to.
class ParamMenu : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 196, H = 172;
    ParamMenu (MenekseProcessor& p, const juce::String& id, std::function<void()> closeFn) : proc (p), param (*p.parameter (id)), onClose (std::move (closeFn)), before (p.getCC (param.getParameterIndex()))
    {
        value.setFont (th::print_ (14.f)); value.setText (param.getText (param.getValue(), 64), false); value.setSelectAllWhenFocused (true); value.setColour (juce::TextEditor::textColourId, th::pal().lcdInk); value.setColour (juce::TextEditor::highlightedTextColourId, th::pal().lcdInk); value.applyColourToAllText (th::pal().lcdInk); value.onReturnKey = [this] { enter(); close(); }; value.onEscapeKey = [this] { close(); }; addAndMakeVisible (value);
        for (auto* b : { &a, &b_ }) { b->outline = true; addAndMakeVisible (b); }
        a.onClick = [this] { if (learning) { proc.stopLearn(); learning = false; } else { proc.startLearn (param.getParameterIndex()); learning = true; } update(); };
        b_.onClick = [this] { if (learning) { const int c = proc.learnedCC.load(); proc.stopLearn(); learning = false; if (c >= 0) proc.setCC (param.getParameterIndex(), c); close(); } else { proc.setCC (param.getParameterIndex(), -1); update(); } };
        update(); startTimerHz (20); setSize (W, H);
    }
    ~ParamMenu() override { if (learning) proc.stopLearn(); }
    void paint (juce::Graphics& g) override
    {
        const auto& p = th::pal(); auto r = getLocalBounds().toFloat(); g.setColour (juce::Colours::black.withAlpha (0.4f)); g.fillRoundedRectangle (r.withTrimmedTop (3.f), 5.f); r.removeFromBottom (4.f); g.setColour (p.lcdFrame); g.fillRoundedRectangle (r, 5.f); g.setColour (p.lcd); g.fillRoundedRectangle (r.reduced (2.f), 4.f);
        g.setColour (p.lcdInk); g.setFont (th::print_ (13.f)); g.drawText (param.getName (64), 12, 8, W - 24, 18, juce::Justification::centredLeft, true); g.setColour (p.lcdDim); g.fillRect (12, 62, W - 24, 1); g.setColour (p.lcdInk); g.drawText ("MIDI CC", 12, 70, 80, 18, juce::Justification::centredLeft, false);
        const int cc = learning ? proc.learnedCC.load() : proc.getCC (param.getParameterIndex()); auto box = juce::Rectangle<float> (12.f, 92.f, (float) W - 24.f, 24.f); g.setColour (p.lcdLo); g.fillRect (box); g.setColour (learning ? p.part : p.lcdDim); g.drawRect (box, 1.4f); g.setColour (p.lcdInk); g.setFont (th::print_ (13.f));
        g.drawText (cc >= 0 ? "# " + juce::String (cc) : (learning ? juce::String ("move a controller...") : juce::String ("# ---")), box.reduced (8.f, 0.f), juce::Justification::centredLeft, false);
    }
    void resized() override { value.setBounds (12, 30, W - 24, 24); a.setBounds (12, 126, 82, 26); b_.setBounds (W - 94, 126, 82, 26); }
    // reads "1.2 kHz", "-6 dB", "45 %", "Diode Clean": the knob position whose read-out comes closest
    static bool parse (juce::RangedAudioParameter& p, const juce::String& text, float& norm)
    {
        auto quantity = [] (const juce::String& t) { const auto s = t.trim().toLowerCase(); double v = s.retainCharacters ("-+.0123456789").getDoubleValue(); if (s.contains ("khz")) v *= 1000.0; else if (s.endsWith (" s") || (s.endsWithChar ('s') && ! s.endsWith ("ms"))) v *= 1000.0; if (s.contains ("-inf")) v = -200.0; return v; };
        if (auto* c = dynamic_cast<juce::AudioParameterChoice*> (&p)) { for (int i = 0; i < c->choices.size(); ++i) if (c->choices[i].startsWithIgnoreCase (text.trim())) { norm = p.convertTo0to1 ((float) i); return true; } return false; }
        if (! text.containsAnyOf ("0123456789") && ! text.containsIgnoreCase ("inf")) return false;
        const double want = quantity (text); double best = 1.0e18; const int n = p.isDiscrete() ? juce::jmax (1, p.getNumSteps() - 1) : 2000; for (int i = 0; i <= n; ++i) { const float x = (float) i / (float) n; const double d = std::abs (quantity (p.getText (x, 64)) - want); if (d < best) { best = d; norm = x; } } return true;
    }
private:
    void enter() { float n = 0.f; if (parse (param, value.getText(), n)) { param.beginChangeGesture(); param.setValueNotifyingHost (n); param.endChangeGesture(); } }
    void close() { if (onClose) juce::MessageManager::callAsync (onClose); }
    void update() { a.setButtonText (learning ? "Cancel" : "Learn"); b_.setButtonText (learning ? "OK" : "Clear"); repaint(); }
    void timerCallback() override { const int s = proc.learnedCC.load() * 2 + (learning ? 1 : 0); if (s != sig) { sig = s; repaint(); } if (! value.hasKeyboardFocus (true)) { const auto t = param.getText (param.getValue(), 64); if (t != value.getText()) value.setText (t, false); } }
    MenekseProcessor& proc; juce::RangedAudioParameter& param; std::function<void()> onClose; int before, sig = -9; bool learning = false; juce::TextEditor value; InkButton a { "Learn", InkButton::Icon::None, 12.5f }, b_ { "Clear", InkButton::Icon::None, 12.5f };
};
