#pragma once
#include <JuceHeader.h>
#include "DSP/Pattern.h"

// A pattern of the factory library (usable in any slot of the pattern bank).
struct PatternDef
{
    juce::String name, style;
    bool arp = false;
    mn::Pattern pattern;
};

// A scene = sound (voice + trims + distortion + effects) + play mode + tempo + patterns for the bank.
struct Preset
{
    juce::String name, style, type;                       // style = genre, type = what it is for (Bass, Lead, Stab, Pad, ...)
    int mode = 1;                                         // 0 External, 1 Sequencer, 2 Arpeggiator
    float bpm = 132.f;
    std::vector<std::pair<juce::String, float>> values;   // parameter id -> real value
    std::vector<int> patterns, arps;                      // indices into the pattern library
};

const std::vector<Preset>& getFactoryPresets();
const std::vector<PatternDef>& getPatternLibrary();
juce::StringArray getPresetErrors();     // unknown keys in the preset text (empty when all is well)
juce::StringArray getPresetStyles();
juce::StringArray getPresetTypes();

// parameters a "sound only" load touches (everything except play mode / sequencer / master)
bool isSoundParam (const juce::String& id);
