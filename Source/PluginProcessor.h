#pragma once
#include <JuceHeader.h>
#include "DSP/Params.h"
#include "DSP/AcidVoice.h"
#include "DSP/Pattern.h"
#include "DSP/Sequencer.h"
#include "DSP/Distortion.h"
#include "DSP/Effects.h"
#include "Presets.h"
#include "PresetStore.h"

class MenekseProcessor : public juce::AudioProcessor
{
public:
    MenekseProcessor();
    ~MenekseProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    // The host's programs are the factory scenes. VST3 sends a program as a position between 0 and 1, so there the list keeps the length it
    // had in v2: a longer one would make old automation land on other scenes. Later scenes are in the browser (and in the AU's preset menu).
    static constexpr int programsOfV2 = 173;
    int getNumPrograms() override { const int n = (int) getFactoryPresets().size(); return wrapperType == wrapperType_VST3 ? juce::jmin (n, programsOfV2) : n; }
    int getCurrentProgram() override { const int i = currentPreset.load(); return juce::isPositiveAndBelow (i, getNumPrograms()) ? i : 0; }
    void setCurrentProgram (int index) override { loadPreset (index, false); }
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---- parameters
private:
    std::shared_ptr<mk::Ranges> ranges { std::make_shared<mk::Ranges>() };
public:
    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;
    float param (const char* id) const { return raw.at (id)->load(); }
    void setParam (const char* id, float realValue);
    void programChanged() { updateHostDisplay (ChangeDetails().withProgramChanged (true)); }      // after every change of currentPreset: a host left with an old number may send it back, which would load that scene
    juce::RangedAudioParameter* parameter (const juce::String& id) const { return apvts.getParameter (id); }
    bool wideRanges() const { return ranges->wide.load(); }
    void setWideRanges (bool wide);                         // keeps the sound, moves the knobs
    // the value a double-click restores: what the last loaded preset / project set
    float referenceValue (const juce::String& id) const;
    void markReference();
    void restore (const juce::MemoryBlock& state);          // back to an earlier getStateInformation(), from inside the plug-in (CANCEL)

    // ---- presets: a scene is sound + patterns + randomizer template + play mode, everything else is a part of the sound and leaves the rest alone
    PresetStore store;
    void loadPreset (int index, bool soundOnly);
    juce::String getCurrentPresetName() const { return presetName; }
    juce::String getCurrentPresetStyle() const;
    std::atomic<int> currentPreset { 0 };                   // factory index, -1 = user preset
    bool saveUserPreset (const juce::String& name);
    bool loadUserPreset (const juce::File& f, bool soundOnly);

    juce::ValueTree capture (Kind k) const;                 // what a preset of this kind would save right now
    bool apply (Kind k, const juce::ValueTree& body);
    bool load (const PresetStore::Entry& e);
    static juce::File exportEntry (const PresetStore::Entry& e, const juce::File& dir);      // any preset, factory ones too, as a file
    bool saveAs (Kind k, const juce::String& name, const juce::StringArray& tags, const juce::String& author, const juce::String& description);
    void init (Kind k);
    void reload (Kind k);
    bool isModified (Kind k) const;                         // changed since the preset was loaded
    juce::String unitName (Kind k) const;                   // shown in the unit's display
    std::atomic<int> presetVersion { 0 };                   // bumped whenever a preset or project is loaded

    // ---- pattern bank (edited on the message thread, handed to the audio thread through a spin lock)
    mn::Pattern getPattern (bool arp, int slot) const;
    void setPattern (bool arp, int slot, const mn::Pattern& p);
    juce::String getPatternName (bool arp, int slot) const { return (arp ? arpNames : seqNames)[juce::jlimit (0, mn::numSlots - 1, slot)]; }
    void setPatternName (bool arp, int slot, const juce::String& n) { (arp ? arpNames : seqNames)[juce::jlimit (0, mn::numSlots - 1, slot)] = n; }
    void loadLibraryPattern (int libraryIndex, int slot);
    bool loadPatternEntry (const PresetStore::Entry& e, int slot);
    bool importPatternFile (const juce::File& f, bool arp, int slot, juce::String& message);      // .mnk pattern or a MIDI clip
    juce::File exportPatternFile (bool arp, int slot) const;
    bool isArpMode() const { return (int) std::lround (param (P::mode)) == 2; }
    bool hostNoteMode() const { return param (P::trig) > 0.5f && ! isArpMode(); }
    int editSlot() const;                                   // the slot the editor shows
    std::atomic<int> bankVersion { 0 };
    mn::RandomTemplate randomTemplate;

    // ---- transport
    void startStop();                                       // the START/STOP button, with and without the host running
    bool isRunning() const { return uiStep.load() >= 0; }

    // ---- MIDI learn: one controller per parameter
    int getCC (int paramIndex) const { return juce::isPositiveAndBelow (paramIndex, (int) cc.size()) ? cc[(size_t) paramIndex].load() : -1; }
    void setCC (int paramIndex, int number);
    void startLearn (int paramIndex) { learnedCC.store (-1); learnParam.store (paramIndex); }
    void stopLearn() { learnParam.store (-1); learnedCC.store (-1); }
    std::atomic<int> learnParam { -1 }, learnedCC { -1 };
    juce::String ccMapText() const;
    void setCcMap (const juce::String& text);

    // ---- live info / controls for the editor
    std::atomic<int> uiStep { -1 }, uiPattern { 0 }, overrides { 0 };
    std::atomic<float> uiCutoff { 1000.f }, levelL { 0.f }, levelR { 0.f }, uiBpm { 120.f }, uiGr { 0.f };
    std::atomic<bool> uiHostPlaying { false }, uiGate { false };
    juce::String chordText() const;
    std::vector<int> getChordNotes() const { const juce::SpinLock::ScopedLockType l (chordLock); return chordCopy; }
    void clearChord() { clearChordReq.store (true); }

    // ---- settings saved with the plug-in state
    std::atomic<bool> midiOutEnabled { true }, hostLink { false }, followPattern { true };
    std::atomic<int> accentVelocity { 100 }, bendRange { 2 }, velAccent { 127 }, velNormal { 90 };
    std::atomic<int> hostNoteBase { 12 };                   // MIDI note that plays pattern A1 in Host Note mode
    std::atomic<int> qualityLive { 1 }, qualityOffline { 2 };     // 0 Draft, 1 Normal, 2 High, 3 Ultra
    static const juce::StringArray& qualityNames() { static juce::StringArray a { "Draft", "Normal", "High", "Ultra" }; return a; }
    int uiScalePercent = 0;                                 // 0 = fit to screen
    int seqView = 0;                                        // 0 piano roll, 1 keyboard
    bool keysOpen = false;                                  // the play keys under the panel
    juce::StringArray pins;                                 // pinned presets ("Kind/Name"), per instance

    // ---- default state for new instances
    static juce::File defaultStateFile() { return PresetStore::dataDir().getChildFile ("default.mnkstate"); }
    bool saveAsDefault();
    static bool hasDefault() { return defaultStateFile().existsAsFile(); }
    static bool useDefaultState;                            // tests switch it off

private:
    void processChunk (juce::AudioBuffer<float>& buffer, int offset, int n, const juce::MidiBuffer& midiIn, bool hostPlaying, double ppq, double bpm);
    void handleMidi (const juce::MidiMessage& m, int samplePos);
    void refreshParams();
    void applyQuality();
    void applyValues (const ParamValues& values, Kind k);
    static ParamValues readValues (const juce::ValueTree& body, bool toWide);
    void fillBank (const Preset& pr);
    void writeBank (juce::ValueTree& state) const;
    void readBank (const juce::ValueTree& state);
    void writeExtras (juce::ValueTree& state) const;
    void readExtras (const juce::ValueTree& state);
    static void migrate (juce::ValueTree& state);           // states written by v2
    void remember (Kind k, const juce::String& name);
    std::vector<float> snapshot (Kind k) const;

    mn::AcidVoice voice;
    mn::Decimator decimator;
    mn::StepEngine engine;
    mn::Distortion dist;
    mn::Dynamics dynamics;
    mn::FxChain fx;
    mn::FxParams fxp;
    mn::Distortion::Params dp;
    mn::VoiceParams vp;
    juce::SmoothedValue<float> masterGain;

    mutable juce::SpinLock bankLock;
    mn::Bank bank, audioBank;
    int audioBankVersion = -1;
    juce::String seqNames[mn::numSlots], arpNames[mn::numSlots];
    juce::String presetName { "Init" };
    juce::String names[numKinds];
    std::vector<float> loaded[numKinds];                    // values right after loading, for isModified()
    std::map<juce::String, float> reference;

    // MIDI state (audio thread)
    std::vector<int> monoStack, chord, keysDown;
    mutable juce::SpinLock chordLock;
    std::vector<int> chordCopy;
    juce::MidiBuffer midiOut;
    int lastMode = -1;
    bool lastLatch = false;
    float bend = 0.f, modWheel = 0.f;
    std::atomic<bool> clearChordReq { false }, hostMuted { false };
    std::vector<std::atomic<int>> cc;

    std::vector<float> os, mono;
    int maxBlock = 512, quality = -1, osFactor = 2;
    double sr = 48000.0;

    std::unordered_map<std::string, std::atomic<float>*> raw;
    float pv (const char* id) const { return raw.at (id)->load(); }
    int pi (const char* id) const { return (int) std::lround (raw.at (id)->load()); }
    bool pb (const char* id) const { return raw.at (id)->load() > 0.5f; }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MenekseProcessor)
};
