#pragma once
#include <JuceHeader.h>
#include "Theme.h"

// Menus, dialogs, text fields and scroll bars in the colours of the current theme. The panel itself draws its own controls.
class MenekseLookAndFeel : public juce::LookAndFeel_V4
{
public:
    MenekseLookAndFeel() { refresh(); }
    void refresh()
    {
        using namespace juce; const auto& p = th::pal();
        const Colour menu = p.body.darker (0.55f), line = p.printDim;
        setColour (ResizableWindow::backgroundColourId, p.bodyLo);
        setColour (Label::textColourId, p.print);
        setColour (ComboBox::backgroundColourId, p.lcd); setColour (ComboBox::textColourId, p.lcdInk); setColour (ComboBox::outlineColourId, p.lcdFrame); setColour (ComboBox::arrowColourId, p.lcdInk);
        setColour (PopupMenu::backgroundColourId, Colour (0xff2a1744)); setColour (PopupMenu::textColourId, Colour (0xfff4ecff)); setColour (PopupMenu::headerTextColourId, Colour (0xffc39bff));
        setColour (PopupMenu::highlightedBackgroundColourId, Colour (0xffb58cf5)); setColour (PopupMenu::highlightedTextColourId, Colour (0xff1f0b38));
        setColour (TextEditor::backgroundColourId, p.lcd); setColour (TextEditor::textColourId, p.lcdInk); setColour (TextEditor::highlightColourId, p.btnA.withAlpha (0.8f));
        setColour (TextEditor::highlightedTextColourId, p.lcdInk); setColour (TextEditor::outlineColourId, p.lcdFrame); setColour (TextEditor::focusedOutlineColourId, p.btnC);
        setColour (CaretComponent::caretColourId, p.lcdInk);
        setColour (AlertWindow::backgroundColourId, Colour (0xff35205a)); setColour (AlertWindow::textColourId, Colour (0xfff4ecff)); setColour (AlertWindow::outlineColourId, Colour (0xffb58cf5));
        setColour (TextButton::buttonColourId, p.keyWhite); setColour (TextButton::textColourOffId, th::inkOn (p.keyWhite)); setColour (TextButton::textColourOnId, th::inkOn (p.keyWhite));
        setColour (ScrollBar::thumbColourId, p.lcdDim); setColour (TooltipWindow::backgroundColourId, p.lcd); setColour (TooltipWindow::textColourId, p.lcdInk); setColour (TooltipWindow::outlineColourId, p.lcdFrame);
        ignoreUnused (menu, line);
    }
    juce::Font getLabelFont (juce::Label&) override { return th::print_ (11.f); }
    juce::Font getPopupMenuFont() override { return th::text (14.f); }
    juce::Font getTextButtonFont (juce::TextButton&, int h) override { return th::print_ (juce::jmin (12.f, (float) h * 0.5f)); }
    juce::Font getAlertWindowMessageFont() override { return th::text (14.f); }
    juce::Font getAlertWindowTitleFont() override { return th::print_ (17.f); }
    juce::Font getAlertWindowFont() override { return th::text (13.f); }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour& c, bool, bool down) override { th::button (g, b.getLocalBounds().toFloat().withTrimmedBottom (2.f), c, down); }
    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        g.setColour (th::inkOn (b.findColour (juce::TextButton::buttonColourId))); g.setFont (getTextButtonFont (b, b.getHeight()));
        g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (3, 0).withTrimmedBottom (2), juce::Justification::centred, 1, 0.8f);
    }
    void drawPopupMenuBackground (juce::Graphics& g, int w, int h) override { g.fillAll (findColour (juce::PopupMenu::backgroundColourId)); g.setColour (juce::Colour (0xffb58cf5).withAlpha (0.6f)); g.drawRect (0, 0, w, h, 1); }
    void drawScrollbar (juce::Graphics& g, juce::ScrollBar&, int x, int y, int w, int h, bool vertical, int start, int size, bool, bool) override
    {
        g.setColour (th::pal().lcdDim.withAlpha (0.25f)); g.fillRect (x, y, w, h);
        g.setColour (th::pal().lcdInk.withAlpha (0.65f));
        if (vertical) g.fillRect (x + 2, start, w - 4, size); else g.fillRect (start, y + 2, size, h - 4);
    }
};
