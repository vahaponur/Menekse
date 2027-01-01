#pragma once
#include <JuceHeader.h>
#include "DSP/Params.h"
#include "DSP/AcidVoice.h"
#include "DSP/Pattern.h"
#include "DSP/Sequencer.h"
#include "DSP/Distortion.h"
#include "DSP/Effects.h"
#include "Presets.h"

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

    int getNumPrograms() override { return (int) getFactoryPresets().size(); }
    int getCurrentProgram() override { return juce::jmax (0, currentPreset.load()); }
    void setCurrentProgram (int index) override { loadPreset (index, false); }
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---- parameters
    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;
    float param (const char* id) const { return raw.at (id)->load(); }
    void setParam (const char* id, float realValue);

    // ---- presets
    void loadPreset (int index, bool soundOnly);
    void initPatch();
    juce::String getCurrentPresetName() const { return presetName; }
    juce::String getCurrentPresetStyle() const;
    std::atomic<int> currentPreset { 0 };       // factory index, -1 = user preset
    static juce::File dataDir();
    static juce::File userPresetDir() { return dataDir().getChildFile ("Presets"); }
    juce::Array<juce::File> getUserPresets() const;
    bool saveUserPreset (const juce::String& name);
    bool loadUserPreset (const juce::File& f, bool soundOnly);
    bool isFavorite (const juce::String& name) const { return favorites.contains (name); }
    void toggleFavorite (const juce::String& name);

    // ---- pattern bank (edited on the message thread, handed to the audio thread through a spin lock)
    mn::Pattern getPattern (bool arp, int slot) const;
    void setPattern (bool arp, int slot, const mn::Pattern& p);
    juce::String getPatternName (bool arp, int slot) const { return (arp ? arpNames : seqNames)[juce::jlimit (0, mn::numSlots - 1, slot)]; }
    void setPatternName (bool arp, int slot, const juce::String& n) { (arp ? arpNames : seqNames)[juce::jlimit (0, mn::numSlots - 1, slot)] = n; }
    void loadLibraryPattern (int libraryIndex, int slot);
    int editSlot() const { return juce::jlimit (0, mn::numSlots - 1, (int) std::lround (param (P::pattern))); }
    std::atomic<int> bankVersion { 0 };

    // ---- live info / controls for the editor
    std::atomic<int> uiStep { -1 }, uiPattern { 0 }, overrides { 0 };
    std::atomic<float> uiCutoff { 1000.f }, levelL { 0.f }, levelR { 0.f }, uiBpm { 120.f }, uiGr { 0.f };
    std::atomic<bool> uiHostPlaying { false }, uiGate { false };
    juce::String chordText() const;
    std::vector<int> getChordNotes() const { const juce::SpinLock::ScopedLockType l (chordLock); return chordCopy; }
    void clearChord() { clearChordReq.store (true); }

    // ---- settings saved with the plug-in state
    std::atomic<bool> midiOutEnabled { true };
    std::atomic<int> accentVelocity { 100 }, bendRange { 2 };
    int uiScalePercent = 0;      // 0 = fit to screen

private:
    void processChunk (juce::AudioBuffer<float>& buffer, int offset, int n, const juce::MidiBuffer& midiIn, bool hostPlaying, double ppq, double bpm);
    void handleMidi (const juce::MidiMessage& m, int samplePos);
    void refreshParams();
    void applyValues (const std::vector<std::pair<juce::String, float>>& values, bool soundOnly);
    void fillBank (const Preset& pr);
    void writeBank (juce::ValueTree& state) const;
    void readBank (const juce::ValueTree& state);
    void loadFavorites();

    mn::AcidVoice voice;
    mn::Decimator2 decimator;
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
    juce::StringArray favorites;

    // MIDI state (audio thread)
    std::vector<int> monoStack, chord, keysDown;
    mutable juce::SpinLock chordLock;
    std::vector<int> chordCopy;
    juce::MidiBuffer midiOut;
    int lastMode = -1;
    bool lastLatch = true;
    float bend = 0.f, modWheel = 0.f;
    std::atomic<bool> clearChordReq { false };

    std::vector<float> os, mono;
    int maxBlock = 512;
    double sr = 48000.0;

    std::unordered_map<std::string, std::atomic<float>*> raw;
    float pv (const char* id) const { return raw.at (id)->load(); }
    int pi (const char* id) const { return (int) std::lround (raw.at (id)->load()); }
    bool pb (const char* id) const { return raw.at (id)->load() > 0.5f; }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MenekseProcessor)
};
