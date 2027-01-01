#pragma once
#include <JuceHeader.h>
#include "DSP/Pattern.h"

// The kinds of preset the plug-in knows. Order is saved in files and state: append only.
enum class Kind { Scene = 0, Synth, Calibration, Reverb, Eq, Delay, Chorus, Limiter, SeqPattern, ArpPattern, Random, count };
inline constexpr int numKinds = (int) Kind::count;
inline const char* kindName (Kind k)
{
    static const char* n[] { "Scene", "Synthesis", "Calibration", "Reverb", "EQ", "Delay", "Chorus", "Limiter", "Pattern", "Arp Pattern", "Randomizer" };
    return n[juce::jlimit (0, numKinds - 1, (int) k)];
}

using ParamValues = std::vector<std::pair<juce::String, float>>;   // parameter id -> real value (wide ranges)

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
    ParamValues values;
    std::vector<int> patterns, arps;                      // indices into the pattern library
    int librarySize = 0;                                  // how much of the library fills the slots it leaves open; 0 = all of it
};

// A preset of a single unit: calibration, one insert effect, or a randomizer template.
struct UnitPreset
{
    juce::String name;
    juce::StringArray tags;                               // "Group/Tag"
    ParamValues values;
    juce::String random;                                  // randomizer template text
};

const std::vector<Preset>& getFactoryPresets();
const std::vector<PatternDef>& getPatternLibrary();
const std::vector<UnitPreset>& getUnitPresets (Kind k);   // Calibration, Reverb .. Limiter, Random
juce::StringArray getPresetErrors();                      // unknown keys in the preset text (empty when all is well)
juce::StringArray getPresetStyles();
juce::StringArray getPresetTypes();

// what a factory entry is filed under, derived from its content
juce::StringArray sceneTags (const Preset& p);
juce::StringArray patternTags (const PatternDef& d);

// parameters a synthesis preset holds (everything except play mode / sequencer / master), and those of a single unit
bool isSoundParam (const juce::String& id);
bool unitHasParam (Kind k, const juce::String& id);
