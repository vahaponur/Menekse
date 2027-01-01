#include "Presets.h"
#include "PresetData.h"
#include "UnitPresets.h"
#include "DSP/Params.h"

namespace
{
enum Type { Float, Bool, Wave, Model, Time, Filt, EqDb, Order, Hz, Band };
struct Alias { const char* key; const char* id; Type kind; const char* fx; };   // fx: effect switched on when this key is set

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
    { "dly", P::dlyOn, Bool, nullptr },      { "sync", P::dlySync, Bool, P::dlyOn },  { "dl", "L", Time, P::dlyOn },          { "dr", "R", Time, P::dlyOn },         { "time", "LR", Time, P::dlyOn },       { "dfc", P::dlyCut, Hz, P::dlyOn },
    { "dtime", P::dlyTime, Float, P::dlyOn }, { "dfb", P::dlyFb, Float, P::dlyOn },   { "dtype", P::dlyType, Filt, P::dlyOn }, { "dcut", P::dlyCut, Float, P::dlyOn },
    { "dreso", P::dlyReso, Float, P::dlyOn }, { "dspr", P::dlySpread, Float, P::dlyOn }, { "dwet", P::dlyMix, Float, P::dlyOn },
    { "cho", P::choOn, Bool, nullptr },      { "coff", P::choOffset, Float, P::choOn }, { "cmode", P::choMode, Float, P::choOn }, { "chp", P::choHp, Float, P::choOn },
    { "cdep", P::choDepth, Float, P::choOn }, { "crate", P::choRate, Float, P::choOn }, { "cspa", P::choSpatial, Float, P::choOn }, { "cmix", P::choMix, Float, P::choOn },
    { "cvol", P::choVol, Float, P::choOn },  { "series", P::distSeries, Float, nullptr }, { "over", P::arpOver, Float, nullptr },
    { "esize", P::revESize, Float, P::revOn }, { "ebri", P::revEBright, Float, P::revOn }, { "edif", P::revEDiff, Float, P::revOn },
    { "eqsh", P::eqShelf, Bool, P::eqOn },   { "b1", "1", Band, P::eqOn },            { "b2", "2", Band, P::eqOn },            { "b3", "3", Band, P::eqOn },  { "b4", "4", Band, P::eqOn },
    { "acid", P::distModel, Model, nullptr },
    { "lim", P::limOn, Bool, nullptr },      { "lthr", P::limThr, Float, nullptr },   { "lrat", P::limRatio, Float, nullptr }, { "latt", P::limAtt, Float, nullptr },
    { "lrel", P::limRel, Float, nullptr },   { "lknee", P::limKnee, Float, nullptr }, { "lgain", P::limGain, Float, nullptr }, { "lclip", P::limClip, Bool, nullptr } };

float value (const Alias& a, const juce::String& v)
{
    switch (a.kind)
    {
        case Wave:  return v.startsWithIgnoreCase ("sq") ? 1.f : 0.f;
        case Model: return (float) juce::jmax (0, (juce::String (a.key) == "acid" ? mk::acidNames() : mk::distNames()).indexOf (v.replaceCharacter ('_', ' '), true));
        case Filt:  return (float) juce::jmax (0, mk::filtNames().indexOf (v, true));
        case EqDb:  return juce::jlimit (0.f, 1.f, v.getFloatValue() / 48.f + 0.5f);
        case Hz:    return juce::jlimit (0.f, 1.f, std::log (v.getFloatValue() / 10.f) / std::log (1600.f));
        case Order:
        {
            std::array<int, 5> o { 0, 1, 2, 3, 4 };
            const juce::String letters ("REDCL");
            if (v.length() == 5) for (int i = 0; i < 5; ++i) o[(size_t) i] = juce::jmax (0, letters.indexOfChar (v[i]));
            return (float) mk::encodeOrder (o);
        }
        default: return v.getFloatValue();
    }
}

// Reads "key=value" tokens. `v2` = written for the ranges of v2 (PresetData.h): the knob positions that moved are converted.
void readValues (const juce::String& line, ParamValues& out, juce::StringArray& errors, const juce::String& owner, bool v2)
{
    juce::StringArray enable;
    auto set = [&out] (const juce::String& id, float x) { for (auto& [k, v] : out) if (k == id) { v = x; return; } out.push_back ({ id, x }); };
    auto setTime = [&] (const juce::String& side, juce::String t)
    {
        int mod = 0;
        if (t.endsWithChar ('D')) mod = 1; else if (t.endsWithChar ('T')) mod = 2;
        if (mod) t = t.dropLastCharacters (1);
        const int den = mk::denNames().indexOf (t.fromFirstOccurrenceOf ("/", false, false));
        if (den < 0) { errors.add (owner + ": " + t); return; }
        set (side == "L" ? P::dlyLN : P::dlyRN, t.getFloatValue()); set (side == "L" ? P::dlyLD : P::dlyRD, (float) den); set (side == "L" ? P::dlyLM : P::dlyRM, (float) mod);
    };
    for (auto& tok : juce::StringArray::fromTokens (line, " \t", ""))
    {
        if (tok.isEmpty()) continue;
        const auto key = tok.upToFirstOccurrenceOf ("=", false, false), val = tok.fromFirstOccurrenceOf ("=", false, false);
        const Alias* hit = nullptr;
        for (auto& a : aliases) if (key == a.key) { hit = &a; break; }
        if (hit == nullptr) { errors.add (owner + ": " + tok); continue; }
        if (hit->fx != nullptr) enable.addIfNotAlreadyThere (hit->fx);
        const juce::String id (hit->id);
        if (hit->kind == Time)
        {
            if (id == "LR") { setTime ("L", val.upToFirstOccurrenceOf (",", false, false)); setTime ("R", val.containsChar (',') ? val.fromFirstOccurrenceOf (",", false, false) : val); }
            else setTime (id, val);
        }
        else if (hit->kind == Band)
        {
            const auto f = juce::StringArray::fromTokens (val, ",", "");
            if (f.size() != 3) { errors.add (owner + ": " + tok); continue; }
            set ("eq_f" + id, juce::jlimit (0.f, 1.f, std::log (f[0].getFloatValue() / 20.f) / std::log (800.f)));
            set ("eq_g" + id, juce::jlimit (0.f, 1.f, f[1].getFloatValue() / 48.f + 0.5f));
            set ("eq_w" + id, juce::jlimit (0.f, 1.f, std::log (f[2].getFloatValue() / 0.5f) / std::log (8.f)));
        }
        else
        {
            const float x = value (*hit, val);
            if (hit->kind == Model && (key == "acid" ? mk::acidNames() : mk::distNames()).indexOf (val.replaceCharacter ('_', ' '), true) < 0) errors.add (owner + ": " + tok);
            set (id, v2 && hit->kind == Float ? mk::convertRange (id, x, true) : x);
            if (key == "acid") set (P::distSeries, 1.f);
            if (v2 && key == "rsize") set (P::revESize, x);                // one size knob in v2
            if (v2 && hit->kind == EqDb) set (P::eqShelf, 1.f);
        }
    }
    if (v2 || owner.isEmpty()) for (auto& id : enable) { bool have = false; for (auto& [k, v] : out) if (k == id) have = true; if (! have) out.push_back ({ id, 1.f }); }
}

struct Library
{
    std::vector<Preset> presets;
    std::vector<PatternDef> patterns;
    juce::StringArray errors;

    Library()
    {
        juce::String text;
        int scenesOfV2 = 173;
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
                if ((int) presets.size() < scenesOfV2)                 // what v2 used when a scene did not say
                {
                    p.values.push_back ({ P::slide, 0.62f });
                    if (p.mode == 2) p.values.push_back ({ P::arpOver, 1.f });
                }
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
            readValues (line, cur->values, errors, cur->name, true);
        }
        int patternsOfV2 = 0; for (int i = 0; i < juce::jmin (scenesOfV2, (int) presets.size()); ++i) patternsOfV2 += (int) (presets[(size_t) i].patterns.size() + presets[(size_t) i].arps.size());
        for (int i = 0; i < juce::jmin (scenesOfV2, (int) presets.size()); ++i) presets[(size_t) i].librarySize = patternsOfV2;       // later patterns must not change what an old scene puts on its free buttons
        readUnits();
    }

    std::vector<UnitPreset> units[numKinds];

    void readUnits()
    {
        const std::pair<const char*, Kind> sections[] { { "#calibration", Kind::Calibration }, { "#reverb", Kind::Reverb }, { "#eq", Kind::Eq }, { "#delay", Kind::Delay },
                                                        { "#chorus", Kind::Chorus }, { "#limiter", Kind::Limiter }, { "#randomizer", Kind::Random } };
        Kind kind = Kind::Calibration;
        for (auto line : juce::StringArray::fromLines (unitPresetText))
        {
            line = line.trim();
            if (line.isEmpty()) continue;
            if (line.startsWithChar ('#')) { bool ok = false; for (auto& [n, k] : sections) if (line == n) { kind = k; ok = true; } if (! ok) errors.add (line); continue; }
            auto& list = units[(int) kind];
            if (line.startsWithChar ('@'))
            {
                auto f = juce::StringArray::fromTokens (line.substring (1), "|", "");
                UnitPreset u; u.name = f[0].trim(); f.remove (0); f.trim(); u.tags = f;
                list.push_back (std::move (u));
                continue;
            }
            if (list.empty()) continue;
            if (kind == Kind::Random) list.back().random = line;
            else readValues (line, list.back().values, errors, list.back().name, false);
        }
        for (int k = 0; k < numKinds; ++k)
            for (auto& u : units[k]) for (auto& [id, v] : u.values) if (! unitHasParam ((Kind) k, id)) errors.add (u.name + ": " + id + " is not part of " + kindName ((Kind) k));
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

const std::vector<UnitPreset>& getUnitPresets (Kind k) { return library().units[juce::jlimit (0, numKinds - 1, (int) k)]; }

bool isSoundParam (const juce::String& id)
{
    return ! (id == P::mode || id == P::run || id == P::tempo || id == P::transpose || id == P::arpLatch || id == P::master
              || id == P::trig || id == P::pattern || id == P::arpOver);
}

bool unitHasParam (Kind k, const juce::String& id)
{
    auto pre = [&id] (const char* s) { return id.startsWith (s) && ! id.endsWith ("_on"); };
    switch (k)
    {
        case Kind::Synth:       return isSoundParam (id);
        case Kind::Calibration: return id.startsWith ("t_");
        case Kind::Reverb:      return pre ("rev_");
        case Kind::Eq:          return pre ("eq_");
        case Kind::Delay:       return pre ("dly_") && id != P::dlyL && id != P::dlyR;
        case Kind::Chorus:      return pre ("cho_");
        case Kind::Limiter:     return pre ("lim_");
        default:                return false;
    }
}

juce::StringArray sceneTags (const Preset& p)
{
    auto get = [&p] (const char* id, float def) { for (auto& [k, v] : p.values) if (k == id) return v; return def; };
    juce::StringArray t { "Style/" + p.style, "For/" + p.type, juce::String ("Wave/") + (get (P::wave, 0.f) > 0.5f ? "Square" : "Saw") };
    const float res = get (P::res, 0.7f), cut = get (P::cutoff, 0.38f), drive = get (P::drive, 0.25f);
    if (res >= 0.84f) t.add ("Tone/Squelchy");
    if (cut <= 0.27f) t.add ("Tone/Dark");
    if (cut >= 0.45f) t.add ("Tone/Bright");
    if (drive >= 0.45f) t.add ("Tone/Driven"); else if (drive <= 0.25f) t.add ("Tone/Clean");
    const bool rev = get (P::revOn, 0.f) > 0.5f, dly = get (P::dlyOn, 0.f) > 0.5f;
    if ((rev && get (P::revMix, 0.2f) >= 0.3f) || (dly && get (P::dlyMix, 0.22f) >= 0.3f)) t.add ("Tone/Spacious"); else if (! rev && ! dly) t.add ("Tone/Dry");
    t.add (juce::String ("Mode/") + (p.mode == 0 ? "External" : (p.mode == 1 ? "Sequencer" : "Arpeggiator")));
    t.add (juce::String ("Tempo/") + (p.bpm < 112 ? "Slow" : (p.bpm < 127 ? "House" : (p.bpm < 140 ? "Techno" : "Fast"))));
    return t;
}

juce::StringArray patternTags (const PatternDef& d)
{
    juce::StringArray t { "Style/" + d.style, "Length/" + juce::String (d.pattern.length) };
    int notes = 0, slides = 0, accents = 0;
    for (int i = 0; i < d.pattern.length; ++i) { const auto& s = d.pattern.steps[(size_t) i]; if (s.gate == mn::Note) ++notes; if (s.slide) ++slides; if (s.accent) ++accents; }
    const float L = (float) d.pattern.length;
    t.add (notes / L >= 0.85f ? "Density/Busy" : (notes / L <= 0.5f ? "Density/Sparse" : "Density/Medium"));
    if (slides / L >= 0.25f) t.add ("Feel/Sliding");
    if (accents / L >= 0.3f) t.add ("Feel/Accented");
    if (d.pattern.shuffle > 0.05f) t.add ("Feel/Shuffled");
    if (d.pattern.mod == 2) t.add ("Feel/Triplet");
    return t;
}
