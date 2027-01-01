#include "Presets.h"
#include "PresetData.h"
#include "DSP/Params.h"

namespace
{
enum Kind { Float, Bool, Wave, Model, Div, Filt, EqDb, Order };
struct Alias { const char* key; const char* id; Kind kind; const char* fx; };   // fx: effect switched on when this key is set

const Alias aliases[] {
    { "wave", P::wave, Wave, nullptr },      { "tune", P::tune, Float, nullptr },     { "cut", P::cutoff, Float, nullptr },   { "res", P::res, Float, nullptr },
    { "env", P::envMod, Float, nullptr },    { "dec", P::decay, Float, nullptr },     { "acc", P::accent, Float, nullptr },   { "sld", P::slide, Float, nullptr },
    { "swp", P::sweep, Float, nullptr },     { "atk", P::attack, Float, nullptr },    { "adec", P::accDecay, Float, nullptr }, { "avol", P::accVol, Float, nullptr },
    { "vsp", P::vibSpeed, Float, nullptr },  { "vdp", P::vibDepth, Float, nullptr },  { "csw", P::coupleSweep, Bool, nullptr }, { "cac", P::coupleAcc, Bool, nullptr },
    { "tcut", P::tCut, Float, nullptr },     { "tbass", P::tBass, Float, nullptr },   { "taenv", P::tAccEnv, Float, nullptr }, { "taamp", P::tAccAmp, Float, nullptr },
    { "tc13", P::tC13, Float, nullptr },     { "tscale", P::tScale, Float, nullptr }, { "tpw", P::tPw, Float, nullptr },      { "tclick", P::tClick, Bool, nullptr },
    { "tnoise", P::tNoise, Float, nullptr }, { "tdrift", P::tDrift, Float, nullptr },
    { "dist", P::distOn, Bool, nullptr },    { "model", P::distModel, Model, nullptr }, { "dyn", P::dyn, Float, nullptr },    { "post", P::dynPost, Bool, nullptr },
    { "drive", P::drive, Float, nullptr },   { "color", P::color, Float, nullptr },   { "dmix", P::distMix, Float, nullptr },
    { "order", P::fxOrder, Order, nullptr }, { "bypass", P::fxBypass, Bool, nullptr },
    { "rev", P::revOn, Bool, nullptr },      { "rpre", P::revPre, Float, P::revOn },  { "rsize", P::revSize, Float, P::revOn }, { "rdec", P::revDecay, Float, P::revOn },
    { "rbri", P::revBright, Float, P::revOn }, { "rdif", P::revDiff, Float, P::revOn }, { "rmod", P::revMod, Float, P::revOn }, { "rel", P::revEl, Float, P::revOn },
    { "rmix", P::revMix, Float, P::revOn },
    { "eq", P::eqOn, Bool, nullptr },        { "ef1", P::eqF1, Float, P::eqOn },      { "eg1", P::eqG1, EqDb, P::eqOn },      { "ef2", P::eqF2, Float, P::eqOn },
    { "eg2", P::eqG2, EqDb, P::eqOn },       { "ef3", P::eqF3, Float, P::eqOn },      { "eg3", P::eqG3, EqDb, P::eqOn },      { "ef4", P::eqF4, Float, P::eqOn },
    { "eg4", P::eqG4, EqDb, P::eqOn },
    { "dly", P::dlyOn, Bool, nullptr },      { "sync", P::dlySync, Bool, P::dlyOn },  { "dl", P::dlyL, Div, P::dlyOn },       { "dr", P::dlyR, Div, P::dlyOn },
    { "dtime", P::dlyTime, Float, P::dlyOn }, { "dfb", P::dlyFb, Float, P::dlyOn },   { "dtype", P::dlyType, Filt, P::dlyOn }, { "dcut", P::dlyCut, Float, P::dlyOn },
    { "dreso", P::dlyReso, Float, P::dlyOn }, { "dspr", P::dlySpread, Float, P::dlyOn }, { "dwet", P::dlyMix, Float, P::dlyOn },
    { "cho", P::choOn, Bool, nullptr },      { "coff", P::choOffset, Float, P::choOn }, { "cmode", P::choMode, Float, P::choOn }, { "chp", P::choHp, Float, P::choOn },
    { "cdep", P::choDepth, Float, P::choOn }, { "crate", P::choRate, Float, P::choOn }, { "cspa", P::choSpatial, Float, P::choOn }, { "cmix", P::choMix, Float, P::choOn },
    { "lim", P::limOn, Bool, nullptr },      { "lthr", P::limThr, Float, nullptr },   { "lrat", P::limRatio, Float, nullptr }, { "latt", P::limAtt, Float, nullptr },
    { "lrel", P::limRel, Float, nullptr },   { "lknee", P::limKnee, Float, nullptr }, { "lgain", P::limGain, Float, nullptr }, { "lclip", P::limClip, Bool, nullptr } };

float convert (const Alias& a, const juce::String& v)
{
    switch (a.kind)
    {
        case Float: case Bool: return v.getFloatValue();
        case Wave:  return v.startsWithIgnoreCase ("sq") ? 1.f : 0.f;
        case Model: return (float) juce::jmax (0, mk::distNames().indexOf (v.replaceCharacter ('_', ' '), true));
        case Div:   return (float) juce::jmax (0, mk::divNames().indexOf (v, true));
        case Filt:  return (float) juce::jmax (0, mk::filtNames().indexOf (v, true));
        case EqDb:  return juce::jlimit (0.f, 1.f, v.getFloatValue() / 36.f + 0.5f);
        case Order:
        {
            std::array<int, 5> o { 0, 1, 2, 3, 4 };
            const juce::String letters ("REDCL");
            if (v.length() == 5) for (int i = 0; i < 5; ++i) o[(size_t) i] = juce::jmax (0, letters.indexOfChar (v[i]));
            return (float) mk::encodeOrder (o);
        }
    }
    return 0.f;
}

struct Library
{
    std::vector<Preset> presets;
    std::vector<PatternDef> patterns;
    juce::StringArray errors;

    Library()
    {
        juce::String text;
        for (auto* t : presetText) text << t << "\n";
        Preset* cur = nullptr;
        auto lines = juce::StringArray::fromLines (text);
        for (auto line : lines)
        {
            line = line.trim();
            if (line.isEmpty()) continue;
            if (line.startsWithChar ('@'))
            {
                auto f = juce::StringArray::fromTokens (line.substring (1), "|", "");
                Preset p;
                p.name = f[0].trim(); p.style = f[1].trim(); p.type = f[2].trim();
                p.mode = f[3].trim() == "ext" ? 0 : (f[3].trim() == "arp" ? 2 : 1);
                p.bpm = f[4].getFloatValue();
                presets.push_back (std::move (p));
                cur = &presets.back();
                continue;
            }
            if (cur == nullptr) continue;
            if (line.startsWithChar ('>') || line.startsWithChar ('~'))
            {
                const bool arp = line.startsWithChar ('~');
                PatternDef d;
                auto& list = arp ? cur->arps : cur->patterns;
                d.name = cur->name + (list.empty() ? juce::String() : " " + juce::String::charToString ((juce::juce_wchar) ('B' + (int) list.size() - 1)));
                d.style = cur->style; d.arp = arp;
                d.pattern = mn::parsePattern (line.substring (1).trim(), arp);
                list.push_back ((int) patterns.size());
                patterns.push_back (std::move (d));
                continue;
            }
            juce::StringArray enable;
            for (auto& tok : juce::StringArray::fromTokens (line, " \t", ""))
            {
                const auto key = tok.upToFirstOccurrenceOf ("=", false, false), val = tok.fromFirstOccurrenceOf ("=", false, false);
                bool found = false;
                for (auto& a : aliases)
                    if (key == a.key)
                    {
                        cur->values.push_back ({ a.id, convert (a, val) });
                        if (a.fx != nullptr) enable.addIfNotAlreadyThere (a.fx);
                        found = true; break;
                    }
                if (! found) errors.add (cur->name + ": " + tok);
            }
            for (auto& id : enable)
            {
                bool set = false;
                for (auto& [k, v] : cur->values) if (k == id) set = true;
                if (! set) cur->values.push_back ({ id, 1.f });
            }
        }
    }
};

const Library& library() { static const Library lib; return lib; }
}

const std::vector<Preset>& getFactoryPresets() { return library().presets; }
const std::vector<PatternDef>& getPatternLibrary() { return library().patterns; }
juce::StringArray getPresetErrors() { return library().errors; }

juce::StringArray getPresetStyles()
{
    juce::StringArray c;
    for (auto& p : getFactoryPresets()) c.addIfNotAlreadyThere (p.style);
    return c;
}

juce::StringArray getPresetTypes()
{
    juce::StringArray c;
    for (auto& p : getFactoryPresets()) c.addIfNotAlreadyThere (p.type);
    return c;
}

bool isSoundParam (const juce::String& id)
{
    return ! (id == P::mode || id == P::run || id == P::tempo || id == P::transpose || id == P::arpLatch || id == P::master
              || id == P::trig || id == P::pattern);
}
