#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "UI/LookAndFeel.h"
#include "UI/Widgets.h"
#include "UI/PatternView.h"
#include "UI/SeqPanel.h"
#include "UI/KeyStrip.h"
#include "UI/FxPanel.h"
#include "UI/ParamMenu.h"
#include "UI/Browser.h"
#include "UI/Hood.h"

// Pattern button: click selects, patterns dragged from the browser (or files) drop into it
class SlotPad : public Pad, public juce::DragAndDropTarget
{
public:
    using Pad::Pad;
    std::function<void()> onPresetDrop; bool over = false;
    bool isInterestedInDragSource (const SourceDetails& d) override { return d.description == "presets" && onPresetDrop != nullptr; }
    void itemDragEnter (const SourceDetails&) override { over = true; repaint(); }
    void itemDragExit (const SourceDetails&) override { over = false; repaint(); }
    void itemDropped (const SourceDetails&) override { over = false; repaint(); if (onPresetDrop) onPresetDrop(); }
    void paintButton (juce::Graphics& g, bool a, bool b) override { Pad::paintButton (g, a, b); if (over) { g.setColour (th::pal().ledBlue); g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1.f), 3.f, 2.5f); } }
};

class MenekseEditor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer, public juce::FileDragAndDropTarget,
                      private Hooks, private PresetActions, private juce::Timer
{
public:
    static constexpr int baseW = 1200, baseH = 892, upperH = 462, stripH = 124;

    explicit MenekseEditor (MenekseProcessor&);
    ~MenekseEditor() override;
    void paint (juce::Graphics&) override {}
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override;        // listens to the whole panel: a click elsewhere closes the parameter menu

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

    // for snapshots and the menu
    void showBrowser (Kind k);
    void hideBrowser();
    void openHood (bool open) { hood->setOpen (open, true); }
    void openFx (int fx, bool more) { fx_->select (fx); fx_->setMore (more); }
    void setView (int keyboard) { proc.seqView = keyboard; syncMode(); }
    void setKeys (bool open) { proc.keysOpen = open; updateHeight(); }
    void setRandomTab (bool r) { seq->setRandom (r); }
    void setTheme (int i);
    void showParamMenu (const juce::String& id, juce::Point<int> at);
    int contentHeight() const;
    Browser* getBrowser() const { return browser.get(); }
    juce::Component& getContent() { return content; }
    SeqPanel& getSeq() { return *seq; }
    bool menuOpen() const { return menu != nullptr; }

private:
    // Hooks
    void paramMenu (juce::Component& at, const juce::String& id) override;
    void showTip (juce::Component& at, const juce::String& text) override;
    void hideTip() override { tip.setVisible (false); }
    // PresetActions
    void browse (Kind k) override { showBrowser (k); }
    void savePreset (Kind k) override;
    void stepPreset (Kind k, int dir) override;
    void presetMenu (juce::Component& at, Kind k) override;
    // drag and drop
    bool shouldDropFilesWhenDraggedExternally (const juce::DragAndDropTarget::SourceDetails&, juce::StringArray& files, bool& canMove) override;
    void dropPresetsOn (int slot);

    struct Content : juce::Component { explicit Content (MenekseEditor& e) : ed (e) {} void paint (juce::Graphics& g) override { ed.paintPlate (g); } MenekseEditor& ed; };
    struct Tip : juce::Component { juce::String text; Tip() { setInterceptsMouseClicks (false, false); } void paint (juce::Graphics& g) override { auto r = getLocalBounds().toFloat(); g.setColour (th::pal().lcdFrame); g.fillRoundedRectangle (r, 4.f); g.setColour (th::pal().lcd); g.fillRoundedRectangle (r.reduced (2.f), 2.5f); g.setColour (th::pal().lcdInk); g.setFont (th::print_ (13.f)); g.drawText (text, r, juce::Justification::centred, false); } };

    struct Ghost : juce::Component { std::function<void()> onClick, onRight; Ghost() { setMouseCursor (juce::MouseCursor::PointingHandCursor); } void mouseDown (const juce::MouseEvent& e) override { if (e.mods.isPopupMenu()) { if (onRight) onRight(); } else if (onClick) onClick(); } };

    void paintPlate (juce::Graphics&);
    void layout();
    void syncMode();
    void syncTuning();
    void updateHeight();
    void setLimits (int contentH);
    void applyUiScale();
    void timerCallback() override;
    void showMenu();
    void showSeqMenu();
    void showModels();
    void message (const juce::String& title, const juce::String& text);
    static juce::File settingsFile() { return PresetStore::dataDir().getChildFile ("settings.xml"); }
    void loadSettings();
    void saveSettings() const;
    Knob* knob (const juce::String& id, const juce::String& cap, float x, float y, float dia = 60.f, int marks = 11, float gap = 47.f) { auto* k = new Knob (proc, *this, id, cap, dia, marks); owned.add (k); content.addAndMakeVisible (k); k->place (x, y, gap); return k; }
    template <typename T, typename... A> T* add (A&&... a) { auto* c = new T (std::forward<A> (a)...); owned.add (c); content.addAndMakeVisible (c); return c; }

    MenekseProcessor& proc; MenekseLookAndFeel lnf; Content content { *this }; juce::OwnedArray<juce::Component> owned; juce::TooltipWindow tooltips { this, 900 }; Tip tip;
    Gear *gear = nullptr, *seqGear = nullptr; Lcd *scene = nullptr, *synth = nullptr, *model = nullptr, *tempo = nullptr; Pad *saveScene = nullptr, *saveSynth = nullptr; Hood* hood = nullptr;
    SlideSwitch* wave = nullptr; LedSwitch* ext = nullptr; ValueLcd* trans = nullptr; Knob *tune = nullptr, *fine = nullptr, *sweep = nullptr, *accVol = nullptr;
    ModeSelector* mode = nullptr; Pad* keysBtn = nullptr; FxPanel* fx_ = nullptr; VuMeter* vu = nullptr; SeqPanel* seq = nullptr; KeyboardView* keyboard = nullptr; KeyStrip* strip = nullptr;
    Pad *copyB = nullptr, *pasteB = nullptr, *clearB = nullptr, *startB = nullptr, *followB = nullptr, *latchB = nullptr, *chordB = nullptr; SlotPad* pads[12] {}; Pad* banks[4] {}; Ghost* tabs[2] {};
    std::unique_ptr<Browser> browser; std::unique_ptr<ParamMenu> menu; juce::Array<juce::Component*> lower;
    int bank = 0, lastMode = -1, lastSlot = -1, blink = 0, lastTrig = -1, sig = -1; bool lastWide = true, menuFresh = false; mn::Pattern clipboard; bool clipArp = false, hasClip = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MenekseEditor)
};
