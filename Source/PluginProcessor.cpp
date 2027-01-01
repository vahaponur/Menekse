#include "PluginProcessor.h"
#if ! MENEKSE_HEADLESS
 #include "PluginEditor.h"
#endif

bool MenekseProcessor::useDefaultState = true;

MenekseProcessor::MenekseProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "MENEKSE", createLayout (ranges)),
      cc ((size_t) getParameters().size())
{
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            raw[rp->paramID.toStdString()] = apvts.getRawParameterValue (rp->paramID);
    for (auto& c : cc) c.store (-1);
    monoStack.reserve (64); chord.reserve (64); keysDown.reserve (64); chordCopy.reserve (64);
    loadPreset (0, false);
    if (useDefaultState && hasDefault())
    {
        juce::MemoryBlock mb;
        if (defaultStateFile().loadFileAsData (mb)) setStateInformation (mb.getData(), (int) mb.getSize());
    }
}

bool MenekseProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void MenekseProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    maxBlock = juce::jmax (64, samplesPerBlock);
    decimator.prepare (maxBlock);
    engine.prepare (sr);
    dist.prepare (sr, maxBlock);
    dynamics.prepare (sr);
    fx.prepare (sr, maxBlock);
    os.assign ((size_t) maxBlock * 8, 0.f);
    mono.assign ((size_t) maxBlock, 0.f);
    masterGain.reset (sr, 0.03);
    masterGain.setCurrentAndTargetValue (mk::masterGain (pv (P::master), ranges->wide));
    monoStack.clear(); keysDown.clear(); chord.clear();
    midiOut.ensureSize (2048);
    lastMode = -1; quality = -1;
    applyQuality();
}

void MenekseProcessor::applyQuality()
{
    const int q = juce::jlimit (0, 3, isNonRealtime() ? qualityOffline.load() : qualityLive.load());
    if (q == quality) return;
    quality = q;
    osFactor = 1 << q;                    // oscillator + filter at 1x, 2x, 4x, 8x ...
    voice.prepare (sr, osFactor);
    decimator.reset();
    dist.setOrder (q + 1);                // ... distortion at 2x, 4x, 8x, 16x
}

const juce::String MenekseProcessor::getProgramName (int index)
{
    auto& list = getFactoryPresets();
    return juce::isPositiveAndBelow (index, (int) list.size()) ? list[(size_t) index].name : juce::String();
}

juce::String MenekseProcessor::getCurrentPresetStyle() const
{
    auto& list = getFactoryPresets();
    const int i = currentPreset.load();
    return juce::isPositiveAndBelow (i, (int) list.size()) ? list[(size_t) i].style : juce::String ("User");
}

void MenekseProcessor::setParam (const char* id, float realValue)
{
    if (auto* rp = apvts.getParameter (id)) rp->setValueNotifyingHost (rp->convertTo0to1 (realValue));
}

static const char* const rangedIds[] { "eq_f1", "eq_f2", "eq_f3", "eq_f4", "eq_g1", "eq_g2", "eq_g3", "eq_g4", "lim_thr", "dly_cut", "master" };

void MenekseProcessor::setWideRanges (bool wide)
{
    if (wide == ranges->wide.load()) return;
    std::vector<float> v;
    for (auto* id : rangedIds) v.push_back (mk::convertRange (id, pv (id), wide));
    ranges->wide.store (wide);
    for (size_t i = 0; i < v.size(); ++i) setParam (rangedIds[i], v[i]);
}

void MenekseProcessor::markReference()
{
    for (auto& [id, v] : raw) reference[juce::String (id)] = v->load();
}
float MenekseProcessor::referenceValue (const juce::String& id) const
{
    const auto it = reference.find (id);
    return it != reference.end() ? it->second : 0.f;
}

// ---- pattern bank ---------------------------------------------------------------------------------
mn::Pattern MenekseProcessor::getPattern (bool arp, int slot) const
{
    const juce::SpinLock::ScopedLockType l (bankLock);
    return (arp ? bank.arp : bank.seq)[(size_t) juce::jlimit (0, mn::numSlots - 1, slot)];
}

void MenekseProcessor::setPattern (bool arp, int slot, const mn::Pattern& p)
{
    {
        const juce::SpinLock::ScopedLockType l (bankLock);
        (arp ? bank.arp : bank.seq)[(size_t) juce::jlimit (0, mn::numSlots - 1, slot)] = p;
    }
    bankVersion.fetch_add (1);
}

void MenekseProcessor::loadLibraryPattern (int libraryIndex, int slot)
{
    auto& lib = getPatternLibrary();
    if (! juce::isPositiveAndBelow (libraryIndex, (int) lib.size())) return;
    const auto& d = lib[(size_t) libraryIndex];
    setPatternName (d.arp, slot, d.name);
    setPattern (d.arp, slot, d.pattern);
}

bool MenekseProcessor::loadPatternEntry (const PresetStore::Entry& e, int slot)
{
    const bool arp = e.kind == Kind::ArpPattern;
    if (e.factory) { loadLibraryPattern (e.index, slot); return true; }
    const auto body = PresetStore::read (e.file);
    if (! body.hasProperty ("data")) return false;
    setPatternName (arp, slot, e.name);
    setPattern (arp, slot, mn::parsePattern (body["data"].toString(), arp));
    return true;
}

bool MenekseProcessor::importPatternFile (const juce::File& f, bool arp, int slot, juce::String& message)
{
    if (f.hasFileExtension ("mid;midi"))
    {
        if (arp) { message = "A MIDI clip can only become a sequencer pattern."; return false; }
        juce::FileInputStream is (f); juce::MidiFile mf; mn::Pattern p;
        if (! is.openedOk() || ! mf.readFrom (is) || ! mn::importMidi (mf, p, accentVelocity.load())) { message = f.getFileName() + " has no notes to read."; return false; }
        setPatternName (false, slot, f.getFileNameWithoutExtension()); setPattern (false, slot, p);
        return true;
    }
    const auto body = PresetStore::read (f);
    const Kind k = PresetStore::kindOf (body);
    if (! body.hasProperty ("data") || (k != Kind::SeqPattern && k != Kind::ArpPattern)) { message = f.getFileName() + " is not a Menekse pattern or a MIDI clip."; return false; }
    if ((k == Kind::ArpPattern) != arp) { message = arp ? "That is a sequencer pattern; switch to SEQ to use it." : "That is an arpeggiator pattern; switch to ARP to use it."; return false; }
    setPatternName (arp, slot, body.getProperty ("name", f.getFileNameWithoutExtension()).toString());
    setPattern (arp, slot, mn::parsePattern (body["data"].toString(), arp));
    return true;
}

static juce::ValueTree patternBody (const mn::Pattern& p, bool arp, const juce::String& name)
{
    juce::ValueTree t ("MNK");
    t.setProperty ("kind", (int) (arp ? Kind::ArpPattern : Kind::SeqPattern), nullptr);
    t.setProperty ("name", name, nullptr);
    t.setProperty ("data", mn::patternToText (p, arp), nullptr);
    return t;
}

juce::File MenekseProcessor::exportPatternFile (bool arp, int slot) const
{
    auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("Menekse");
    dir.createDirectory();
    auto f = dir.getChildFile (juce::File::createLegalFileName (getPatternName (arp, slot)) + ".mnk");
    f.deleteFile();
    if (auto xml = patternBody (getPattern (arp, slot), arp, getPatternName (arp, slot)).createXml()) xml->writeTo (f);
    return f;
}

int MenekseProcessor::editSlot() const
{
    if (followPattern.load() && hostNoteMode() && uiStep.load() >= 0) return juce::jlimit (0, mn::numSlots - 1, uiPattern.load());
    return juce::jlimit (0, mn::numSlots - 1, (int) std::lround (param (P::pattern)));
}

void MenekseProcessor::fillBank (const Preset& pr)
{
    auto& lib = getPatternLibrary();
    auto collect = [&] (bool arp, const std::vector<int>& own)
    {
        std::vector<int> out = own;
        auto addIf = [&] (int i) { if ((int) out.size() < 12 && std::find (out.begin(), out.end(), i) == out.end()) out.push_back (i); };
        const int n = pr.librarySize > 0 ? pr.librarySize : (int) lib.size(), start = own.empty() ? 0 : own.back() + 1;
        for (int k = 0; k < n; ++k) { const int i = (start + k) % n; if (lib[(size_t) i].arp == arp && (arp || lib[(size_t) i].style == pr.style)) addIf (i); }
        if (! arp && (int) out.size() < 4)                                      // styles with few patterns borrow the classics
            for (int i = 0; i < n; ++i) if (! lib[(size_t) i].arp && lib[(size_t) i].style == "Classic Acid") addIf (i);
        return out;
    };
    mn::Bank b;
    for (int s = 0; s < mn::numSlots; ++s) { seqNames[s] = "Empty"; arpNames[s] = "Empty"; }
    const auto seqs = collect (false, pr.patterns), arps = collect (true, pr.arps);
    for (size_t i = 0; i < seqs.size(); ++i) { b.seq[i] = lib[(size_t) seqs[i]].pattern; seqNames[i] = lib[(size_t) seqs[i]].name; }
    for (size_t i = 0; i < arps.size(); ++i) { b.arp[i] = lib[(size_t) arps[i]].pattern; arpNames[i] = lib[(size_t) arps[i]].name; }
    {
        const juce::SpinLock::ScopedLockType l (bankLock);
        bank = b;
    }
    bankVersion.fetch_add (1);
}

// ---- presets --------------------------------------------------------------------------------------
std::vector<float> MenekseProcessor::snapshot (Kind k) const
{
    std::vector<float> v;
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (unitHasParam (k == Kind::Scene ? Kind::Synth : k, rp->paramID)) v.push_back (rp->getValue());
    return v;
}

void MenekseProcessor::remember (Kind k, const juce::String& name) { names[(int) k] = name; loaded[(int) k] = snapshot (k); }

bool MenekseProcessor::isModified (Kind k) const
{
    const auto now = snapshot (k); const auto& was = loaded[(int) k];
    if (now.size() != was.size()) return false;
    for (size_t i = 0; i < now.size(); ++i) if (std::abs (now[i] - was[i]) > 1.0e-4f) return true;
    return false;
}

juce::String MenekseProcessor::unitName (Kind k) const
{
    if (k == Kind::Scene) return presetName;
    const auto& n = names[(int) k];
    if (n.isEmpty() && k != Kind::Synth && k != Kind::Random)               // nothing loaded: say so if the unit is as it comes
    {
        bool asNew = true;
        for (auto* p : getParameters())
            if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
                if (unitHasParam (k, rp->paramID) && std::abs (rp->getValue() - rp->getDefaultValue()) > 1.0e-4f) { asNew = false; break; }
        return asNew ? "- Init -" : "- Custom -";
    }
    if (n.isEmpty() || (k != Kind::Synth && isModified (k))) return "- Custom -";
    return n + (k == Kind::Synth && isModified (k) ? " *" : "");
}

// Sets every parameter of the kind: what the preset names, the defaults for the rest. Values are in the wide ranges.
void MenekseProcessor::applyValues (const ParamValues& values, Kind k)
{
    const bool wide = ranges->wide.load();
    auto belongs = [k] (const juce::String& id)
    {
        if (k != Kind::Scene) return unitHasParam (k, id);
        return ! (id == P::master || id == P::run || id == P::transpose || id == P::arpLatch || id == P::trig || id == P::dlyL || id == P::dlyR);
    };
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
        {
            const auto& id = rp->paramID;
            if (! belongs (id)) continue;
            float v = rp->convertFrom0to1 (rp->getDefaultValue());
            for (auto& [vid, x] : values) if (vid == id) v = x;
            if (! wide) v = mk::convertRange (id, v, false);
            rp->setValueNotifyingHost (rp->convertTo0to1 (v));
        }
}

void MenekseProcessor::loadPreset (int index, bool soundOnly)
{
    auto& list = getFactoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) list.size())) return;
    const auto& pr = list[(size_t) index];
    setWideRanges (true);                                  // a whole new sound: nothing of the old ranges is left to protect
    applyValues (pr.values, soundOnly ? Kind::Synth : Kind::Scene);
    if (! soundOnly)
    {
        currentPreset.store (index);
        presetName = pr.name;
        setParam (P::mode, (float) pr.mode);
        setParam (P::tempo, pr.bpm);
        setParam (P::pattern, 0.f);
        fillBank (pr);
        randomTemplate = {}; remember (Kind::Random, {});
        loaded[(int) Kind::Scene] = snapshot (Kind::Scene);
    }
    remember (Kind::Synth, pr.name);
    for (auto k : { Kind::Calibration, Kind::Reverb, Kind::Eq, Kind::Delay, Kind::Chorus, Kind::Limiter }) remember (k, {});
    markReference();
    presetVersion.fetch_add (1);
    if (soundOnly) updateHostDisplay (ChangeDetails().withNonParameterStateChanged (true)); else programChanged();
}

juce::ValueTree MenekseProcessor::capture (Kind k) const
{
    if (k == Kind::Scene)
    {
        auto state = const_cast<MenekseProcessor*> (this)->apvts.copyState();
        writeBank (state); writeExtras (state);
        return state;
    }
    if (k == Kind::SeqPattern || k == Kind::ArpPattern)
    {
        const bool arp = k == Kind::ArpPattern;
        return patternBody (getPattern (arp, editSlot()), arp, getPatternName (arp, editSlot()));
    }
    juce::ValueTree t ("MNK");
    t.setProperty ("kind", (int) k, nullptr);
    if (k == Kind::Random) { t.setProperty ("data", randomTemplate.toText(), nullptr); return t; }
    t.setProperty ("wide", true, nullptr);
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            if (unitHasParam (k, rp->paramID))
            {
                const float v = rp->convertFrom0to1 (rp->getValue());
                juce::ValueTree c ("PARAM");
                c.setProperty ("id", rp->paramID, nullptr);
                c.setProperty ("value", ranges->wide.load() ? v : mk::convertRange (rp->paramID, v, true), nullptr);
                t.appendChild (c, nullptr);
            }
    return t;
}

ParamValues MenekseProcessor::readValues (const juce::ValueTree& body, bool toWide)
{
    ParamValues v;
    for (auto child : body)
        if (child.hasType ("PARAM"))
        {
            const auto id = child["id"].toString(); const float x = (float) child["value"];
            v.push_back ({ id, toWide ? mk::convertRange (id, x, true) : x });
        }
    return v;
}

bool MenekseProcessor::apply (Kind k, const juce::ValueTree& source)
{
    if (! source.isValid()) return false;
    auto body = source.createCopy();
    if (k == Kind::SeqPattern || k == Kind::ArpPattern)
    {
        const bool arp = k == Kind::ArpPattern;
        if (! body.hasProperty ("data")) return false;
        setPatternName (arp, editSlot(), body["name"].toString());
        setPattern (arp, editSlot(), mn::parsePattern (body["data"].toString(), arp));
        return true;
    }
    if (k == Kind::Random) { if (! body.hasProperty ("data")) return false; randomTemplate = mn::RandomTemplate::fromText (body["data"].toString()); return true; }
    if (body.hasType (apvts.state.getType())) migrate (body);           // a v2 scene
    auto values = readValues (body, ! (bool) body.getProperty ("wide", true));
    for (auto& [id, v] : values) if (id == P::dlyFrac) v = 1.f;          // presets always carry the time as a fraction
    if (k == Kind::Scene || k == Kind::Synth) setWideRanges (true);
    applyValues (values, k);
    if (k == Kind::Scene)
    {
        readBank (body);
        if (body.hasProperty ("rnd")) randomTemplate = mn::RandomTemplate::fromText (body["rnd"].toString());
    }
    return true;
}

bool MenekseProcessor::load (const PresetStore::Entry& e)
{
    bool ok = true;
    if (e.kind == Kind::SeqPattern || e.kind == Kind::ArpPattern) ok = loadPatternEntry (e, editSlot());
    else if (e.factory && (e.kind == Kind::Scene || e.kind == Kind::Synth)) { loadPreset (e.index, e.kind == Kind::Synth); return true; }
    else if (e.factory)
    {
        const auto& u = getUnitPresets (e.kind)[(size_t) e.index];
        if (e.kind == Kind::Random) randomTemplate = mn::RandomTemplate::fromText (u.random); else applyValues (u.values, e.kind);
    }
    else ok = apply (e.kind, PresetStore::read (e.file));
    if (! ok) return false;
    if (e.kind == Kind::Scene)
    {
        presetName = e.name; currentPreset.store (-1);
        for (auto k : { Kind::Scene, Kind::Synth, Kind::Calibration, Kind::Reverb, Kind::Eq, Kind::Delay, Kind::Chorus, Kind::Limiter }) remember (k, k == Kind::Synth || k == Kind::Scene ? e.name : juce::String());
    }
    else remember (e.kind, e.name);
    markReference();
    presetVersion.fetch_add (1);
    if (e.kind == Kind::Scene) programChanged();
    return true;
}

juce::File MenekseProcessor::exportEntry (const PresetStore::Entry& e, const juce::File& dir)
{
    if (! e.factory) return e.file;
    dir.createDirectory();
    juce::ValueTree body;
    if (e.kind == Kind::SeqPattern || e.kind == Kind::ArpPattern) { const auto& d = getPatternLibrary()[(size_t) e.index]; body = patternBody (d.pattern, d.arp, d.name); }
    else if (e.kind == Kind::Random) { body = juce::ValueTree ("MNK"); body.setProperty ("data", getUnitPresets (e.kind)[(size_t) e.index].random, nullptr); }
    else { const bool was = useDefaultState; useDefaultState = false; MenekseProcessor tmp; useDefaultState = was; tmp.load (e); body = tmp.capture (e.kind); }
    body.setProperty ("kind", (int) e.kind, nullptr); body.setProperty ("tags", e.tags.joinIntoString ("\n"), nullptr); body.setProperty ("author", e.author, nullptr); body.setProperty ("description", e.description, nullptr);
    auto f = dir.getChildFile (juce::File::createLegalFileName (e.name) + PresetStore::extension (e.kind));
    f.deleteFile();
    if (auto xml = body.createXml()) xml->writeTo (f);
    return f;
}

bool MenekseProcessor::saveAs (Kind k, const juce::String& name, const juce::StringArray& tags, const juce::String& author, const juce::String& description)
{
    if (! store.save (k, name, capture (k), tags, author, description)) return false;
    const auto clean = juce::File::createLegalFileName (name.trim());
    if (k == Kind::Scene) { presetName = clean; currentPreset.store (-1); }
    if (k == Kind::SeqPattern || k == Kind::ArpPattern) setPatternName (k == Kind::ArpPattern, editSlot(), clean);
    remember (k, clean);
    presetVersion.fetch_add (1);
    if (k == Kind::Scene) programChanged();
    return true;
}

bool MenekseProcessor::saveUserPreset (const juce::String& name) { return saveAs (Kind::Scene, name, {}, {}, {}); }

bool MenekseProcessor::loadUserPreset (const juce::File& f, bool soundOnly)
{
    PresetStore::Entry e; e.kind = Kind::Scene; e.factory = false; e.file = f; e.name = f.getFileNameWithoutExtension();
    if (! soundOnly) return load (e);
    if (! apply (Kind::Synth, PresetStore::read (f))) return false;
    remember (Kind::Synth, e.name); markReference(); presetVersion.fetch_add (1);
    return true;
}

void MenekseProcessor::init (Kind k)
{
    if (k == Kind::Scene) { loadPreset (0, false); return; }
    if (k == Kind::Random) { randomTemplate = {}; remember (k, {}); }
    else if (k == Kind::SeqPattern || k == Kind::ArpPattern)
    {
        const bool arp = k == Kind::ArpPattern; mn::Pattern p; if (arp) for (auto& s : p.steps) s.note = 0;
        setPatternName (arp, editSlot(), "Empty"); setPattern (arp, editSlot(), p);
    }
    else
    {
        if (k == Kind::Synth) setWideRanges (true);
        applyValues ({}, k); remember (k, "- Init -");
    }
    markReference();
    presetVersion.fetch_add (1);
}

void MenekseProcessor::reload (Kind k)
{
    const auto name = k == Kind::Scene ? presetName : (k == Kind::SeqPattern || k == Kind::ArpPattern ? getPatternName (k == Kind::ArpPattern, editSlot()) : names[(int) k]);
    if (name == "- Init -") { init (k); return; }
    const PresetStore::Entry* e = nullptr;
    if (k == Kind::Scene && currentPreset.load() >= 0) { loadPreset (currentPreset.load(), false); return; }
    e = store.find (k, name);
    if (e == nullptr && k == Kind::Synth) e = store.find (Kind::Scene, name);
    if (e != nullptr) { auto copy = *e; if (copy.kind == Kind::Scene && k == Kind::Synth && ! copy.factory) loadUserPreset (copy.file, true); else load (copy); }
}

// ---- state ------------------------------------------------------------------------------------------
void MenekseProcessor::writeBank (juce::ValueTree& state) const
{
    for (int i = state.getNumChildren(); --i >= 0;)
        if (state.getChild (i).hasType ("BANK")) state.removeChild (i, nullptr);
    juce::ValueTree b ("BANK");
    mn::Bank copy;
    { const juce::SpinLock::ScopedLockType l (bankLock); copy = bank; }
    for (int arp = 0; arp < 2; ++arp)
        for (int s = 0; s < mn::numSlots; ++s)
        {
            const auto& p = (arp ? copy.arp : copy.seq)[(size_t) s];
            if (p.isEmpty()) continue;
            juce::ValueTree n ("P");
            n.setProperty ("arp", arp, nullptr); n.setProperty ("slot", s, nullptr);
            n.setProperty ("name", (arp ? arpNames : seqNames)[s], nullptr);
            n.setProperty ("data", mn::patternToText (p, arp != 0), nullptr);
            b.appendChild (n, nullptr);
        }
    state.appendChild (b, nullptr);
}

void MenekseProcessor::readBank (const juce::ValueTree& state)
{
    auto b = state.getChildWithName ("BANK");
    if (! b.isValid()) return;
    mn::Bank nb;
    for (int s = 0; s < mn::numSlots; ++s) { seqNames[s] = "Empty"; arpNames[s] = "Empty"; }
    for (auto n : b)
    {
        const bool arp = (int) n["arp"] != 0; const int s = juce::jlimit (0, mn::numSlots - 1, (int) n["slot"]);
        (arp ? nb.arp : nb.seq)[(size_t) s] = mn::parsePattern (n["data"].toString(), arp);
        (arp ? arpNames : seqNames)[s] = n["name"].toString();
    }
    { const juce::SpinLock::ScopedLockType l (bankLock); bank = nb; }
    bankVersion.fetch_add (1);
}

// everything in the state that is neither a parameter nor the pattern bank
void MenekseProcessor::writeExtras (juce::ValueTree& s) const
{
    auto set = [&s] (const char* k, const juce::var& v) { s.setProperty (k, v, nullptr); };
    set ("v", 3); set ("wide", ranges->wide.load());
    set ("preset", currentPreset.load()); set ("presetName", presetName);
    for (auto k : { Kind::Synth, Kind::Calibration, Kind::Reverb, Kind::Eq, Kind::Delay, Kind::Chorus, Kind::Limiter, Kind::Random })
        set (("name" + juce::String ((int) k)).toRawUTF8(), k != Kind::Synth && isModified (k) ? juce::String() : names[(int) k]);
    set ("midiOut", midiOutEnabled.load()); set ("accentVel", accentVelocity.load()); set ("bendRange", bendRange.load());
    set ("velAcc", velAccent.load()); set ("velNorm", velNormal.load());
    set ("hostLink", hostLink.load()); set ("follow", followPattern.load()); set ("hostBase", hostNoteBase.load());
    set ("qLive", qualityLive.load()); set ("qOffline", qualityOffline.load());
    set ("uiScale", uiScalePercent); set ("seqView", seqView); set ("keys", keysOpen);
    set ("rnd", randomTemplate.toText()); set ("cc", ccMapText()); set ("pins", pins.joinIntoString ("\n"));
}

void MenekseProcessor::readExtras (const juce::ValueTree& s)
{
    auto i = [&s] (const char* k, int def) { return (int) s.getProperty (k, def); };
    currentPreset.store (i ("preset", 0));
    presetName = s.getProperty ("presetName", "Init").toString();
    for (int k = 0; k < numKinds; ++k) names[k] = s.getProperty (("name" + juce::String (k)).toRawUTF8(), "").toString();
    if (names[(int) Kind::Synth].isEmpty()) names[(int) Kind::Synth] = presetName;
    midiOutEnabled.store ((bool) s.getProperty ("midiOut", true));
    accentVelocity.store (i ("accentVel", 100)); bendRange.store (juce::jlimit (0, 12, i ("bendRange", 2)));
    velAccent.store (juce::jlimit (1, 127, i ("velAcc", 127))); velNormal.store (juce::jlimit (1, 127, i ("velNorm", 90)));
    hostLink.store ((bool) s.getProperty ("hostLink", false)); followPattern.store ((bool) s.getProperty ("follow", true));
    hostNoteBase.store (juce::jlimit (0, 80, i ("hostBase", 12)));
    qualityLive.store (juce::jlimit (0, 3, i ("qLive", 1))); qualityOffline.store (juce::jlimit (0, 3, i ("qOffline", 2)));
    uiScalePercent = i ("uiScale", 0); seqView = juce::jlimit (0, 1, i ("seqView", 0)); keysOpen = (bool) s.getProperty ("keys", false);
    if (s.hasProperty ("rnd")) randomTemplate = mn::RandomTemplate::fromText (s["rnd"].toString());
    setCcMap (s["cc"].toString());
    pins = juce::StringArray::fromLines (s["pins"].toString()); pins.removeEmptyStrings();
}

// A state without "v" was written by v2: fill in what v3 added so that it behaves exactly as it did.
void MenekseProcessor::migrate (juce::ValueTree& s)
{
    if (s.hasProperty ("v")) return;
    auto get = [&s] (const juce::String& id, float def) { for (auto c : s) if (c.hasType ("PARAM") && c["id"].toString() == id) return (float) c["value"]; return def; };
    auto add = [&s] (const char* id, float v)
    { juce::ValueTree c ("PARAM"); c.setProperty ("id", id, nullptr); c.setProperty ("value", v, nullptr); s.appendChild (c, nullptr); };
    add (P::extTune, 0.f); add (P::transSt, 0.f); add (P::fine, 0.f); add (P::distSeries, 0.f);
    add (P::revESize, get (P::revSize, 0.55f)); add (P::revEBright, 1.f); add (P::revEDiff, 0.f);      // one size knob, unfiltered early reflections
    for (auto* id : { P::eqW1, P::eqW2, P::eqW3, P::eqW4 }) add (id, mk::eqWidthV2);
    add (P::eqShelf, 1.f); add (P::choVol, 0.5f); add (P::arpOver, 1.f);
    const auto l = mk::divToFrac ((int) std::lround (get (P::dlyL, 7.f))), r = mk::divToFrac ((int) std::lround (get (P::dlyR, 7.f)));
    add (P::dlyFrac, 0.f);                                                                             // times still come from the v2 parameters
    add (P::dlyLN, (float) l.num); add (P::dlyLD, (float) l.den); add (P::dlyLM, (float) l.mod);
    add (P::dlyRN, (float) r.num); add (P::dlyRD, (float) r.den); add (P::dlyRM, (float) r.mod);
    s.setProperty ("v", 3, nullptr); s.setProperty ("wide", false, nullptr);
    s.setProperty ("hostLink", true, nullptr); s.setProperty ("hostBase", 36, nullptr); s.setProperty ("qOffline", 1, nullptr);
}

void MenekseProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    writeBank (state);
    writeExtras (state);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void MenekseProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            migrate (tree);
            readBank (tree);
            for (int i = tree.getNumChildren(); --i >= 0;)
                if (tree.getChild (i).hasType ("BANK")) tree.removeChild (i, nullptr);
            ranges->wide.store ((bool) tree.getProperty ("wide", true));
            readExtras (tree);
            apvts.replaceState (tree);
            for (auto* q : getParameters())                         // a switch keeps the raw 0.138 a host once sent it and calls that "off" already: put it exactly on its step
                if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (q); rp != nullptr && rp->isDiscrete())
                    if (const float exact = rp->convertTo0to1 (rp->convertFrom0to1 (rp->getValue())); std::abs (exact - rp->getValue()) > 1.0e-6f) rp->setValueNotifyingHost (exact);
            for (int k = 0; k < numKinds; ++k) loaded[k] = snapshot ((Kind) k);
            markReference();
            presetVersion.fetch_add (1);
        }
}

void MenekseProcessor::restore (const juce::MemoryBlock& state)
{
    setStateInformation (state.getData(), (int) state.getSize());
    programChanged();
}

bool MenekseProcessor::saveAsDefault()
{
    juce::MemoryBlock mb; getStateInformation (mb);
    PresetStore::dataDir().createDirectory();
    return defaultStateFile().replaceWithData (mb.getData(), mb.getSize());
}

// ---- MIDI learn -------------------------------------------------------------------------------------------
void MenekseProcessor::setCC (int paramIndex, int number) { if (juce::isPositiveAndBelow (paramIndex, (int) cc.size())) cc[(size_t) paramIndex].store (number); }

juce::String MenekseProcessor::ccMapText() const
{
    juce::StringArray t;
    for (int i = 0; i < (int) cc.size(); ++i)
        if (cc[(size_t) i].load() >= 0) if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (getParameters()[i])) t.add (rp->paramID + "=" + juce::String (cc[(size_t) i].load()));
    return t.joinIntoString (",");
}

void MenekseProcessor::setCcMap (const juce::String& text)
{
    for (auto& c : cc) c.store (-1);
    for (auto& tok : juce::StringArray::fromTokens (text, ",\n", ""))
        if (auto* rp = apvts.getParameter (tok.upToFirstOccurrenceOf ("=", false, false).trim())) setCC (rp->getParameterIndex(), juce::jlimit (0, 127, tok.fromFirstOccurrenceOf ("=", false, false).getIntValue()));
}

void MenekseProcessor::startStop()
{
    const bool host = uiHostPlaying.load(), playing = isRunning();
    if (playing) { setParam (P::run, 0.f); if (host) hostMuted.store (true); }
    else if (host) hostMuted.store (false);
    else setParam (P::run, 1.f);
}

// ---- audio --------------------------------------------------------------------------------------------
void MenekseProcessor::refreshParams()
{
    vp.wave = pi (P::wave); vp.tune = pb (P::extTune) ? pv (P::transSt) + pv (P::fine) * 0.01f : pv (P::tune); vp.cutoff = pv (P::cutoff); vp.res = pv (P::res); vp.envMod = pv (P::envMod);
    vp.decay = pv (P::decay); vp.accent = pv (P::accent); vp.slide = pv (P::slide); vp.sweep = pv (P::sweep); vp.attack = pv (P::attack);
    vp.accDecay = pv (P::accDecay); vp.accVol = pv (P::accVol); vp.vibSpeed = pv (P::vibSpeed); vp.vibDepth = pv (P::vibDepth);
    vp.coupleSweep = pb (P::coupleSweep); vp.coupleAcc = pb (P::coupleAcc);
    vp.tCut = pv (P::tCut); vp.tBass = pv (P::tBass); vp.tAccEnv = pv (P::tAccEnv); vp.tAccAmp = pv (P::tAccAmp); vp.tC13 = pv (P::tC13);
    vp.tScale = pv (P::tScale); vp.tPw = pv (P::tPw); vp.tClick = pb (P::tClick); vp.tNoise = pv (P::tNoise); vp.tDrift = pv (P::tDrift);
    vp.bend = bend * (float) bendRange.load(); vp.modWheel = modWheel;
    voice.setParams (vp);

    dp.on = pb (P::distOn); dp.series = pi (P::distSeries); dp.model = pi (P::distModel); dp.drive = pv (P::drive); dp.color = pv (P::color); dp.mix = pv (P::distMix);

    const bool wide = ranges->wide.load();
    fxp.wide = wide;
    fxp.revESize = pv (P::revESize); fxp.revEBright = pv (P::revEBright); fxp.revEDiff = pv (P::revEDiff);
    fxp.revOn = pb (P::revOn); fxp.revPre = pv (P::revPre); fxp.revSize = pv (P::revSize); fxp.revDecay = pv (P::revDecay); fxp.revBright = pv (P::revBright);
    fxp.revDiff = pv (P::revDiff); fxp.revMod = pv (P::revMod); fxp.revEl = pv (P::revEl); fxp.revMix = pv (P::revMix);
    fxp.eqOn = pb (P::eqOn); fxp.eqShelf = pb (P::eqShelf);
    fxp.eqW[0] = pv (P::eqW1); fxp.eqW[1] = pv (P::eqW2); fxp.eqW[2] = pv (P::eqW3); fxp.eqW[3] = pv (P::eqW4);
    fxp.eqF[0] = pv (P::eqF1); fxp.eqF[1] = pv (P::eqF2); fxp.eqF[2] = pv (P::eqF3); fxp.eqF[3] = pv (P::eqF4);
    fxp.eqG[0] = pv (P::eqG1); fxp.eqG[1] = pv (P::eqG2); fxp.eqG[2] = pv (P::eqG3); fxp.eqG[3] = pv (P::eqG4);
    fxp.dlyOn = pb (P::dlyOn); fxp.dlySync = pb (P::dlySync); fxp.dlyTime = pv (P::dlyTime);
    fxp.dlyFb = pv (P::dlyFb); fxp.dlyType = pi (P::dlyType); fxp.dlyCut = pv (P::dlyCut); fxp.dlyReso = pv (P::dlyReso); fxp.dlySpread = pv (P::dlySpread);
    fxp.dlyMix = pv (P::dlyMix);
    if (pb (P::dlyFrac))
    {
        fxp.dlyBeatsL = mk::fracBeats (pi (P::dlyLN), pi (P::dlyLD), pi (P::dlyLM));
        fxp.dlyBeatsR = mk::fracBeats (pi (P::dlyRN), pi (P::dlyRD), pi (P::dlyRM));
    }
    else { fxp.dlyBeatsL = mk::divBeats (pi (P::dlyL)); fxp.dlyBeatsR = mk::divBeats (pi (P::dlyR)); }
    fxp.choOn = pb (P::choOn); fxp.choOffset = pv (P::choOffset); fxp.choMode = pv (P::choMode); fxp.choHp = pv (P::choHp); fxp.choDepth = pv (P::choDepth);
    fxp.choRate = pv (P::choRate); fxp.choSpatial = pv (P::choSpatial); fxp.choMix = pv (P::choMix); fxp.choVol = pv (P::choVol);
    fxp.limOn = pb (P::limOn); fxp.limThr = pv (P::limThr); fxp.limRatio = pv (P::limRatio); fxp.limAtt = pv (P::limAtt); fxp.limRel = pv (P::limRel);
    fxp.limKnee = pv (P::limKnee); fxp.limGain = pv (P::limGain); fxp.limClip = pb (P::limClip);
    fxp.order = mk::decodeOrder (pi (P::fxOrder));
}

void MenekseProcessor::handleMidi (const juce::MidiMessage& m, int samplePos)
{
    const int mode = pi (P::mode);
    if (m.isPitchWheel()) { bend = (float) (m.getPitchWheelValue() - 8192) / 8192.f; return; }
    if (m.isController())
    {
        const int number = m.getControllerNumber(), target = learnParam.load();
        if (target >= 0 && number < 120) { learnedCC.store (number); return; }       // waiting for a controller: show it, move nothing
        bool mapped = false;
        for (size_t i = 0; i < cc.size(); ++i)
            if (cc[i].load() == number) { getParameters()[(int) i]->setValueNotifyingHost ((float) m.getControllerValue() / 127.f); mapped = true; }
        if (mapped) return;
        if (m.getControllerNumber() == 1) modWheel = (float) m.getControllerValue() / 127.f;
        if (m.getControllerNumber() == 123 || m.getControllerNumber() == 120)
        { monoStack.clear(); keysDown.clear(); chord.clear(); engine.clearHostNotes(); voice.noteOff(); }
        return;
    }
    if (! (m.isNoteOn() || m.isNoteOff())) return;
    const int note = m.getNoteNumber();

    if (mode == mn::StepEngine::Arpeggiator)
    {
        const bool latch = pb (P::arpLatch);
        if (m.isNoteOn())
        {
            if (keysDown.empty()) { if (latch) chord.clear(); engine.restartArp(); }     // a fresh press after letting go starts a new chord from step 1
            if (keysDown.size() < 32) keysDown.push_back (note);
            if (chord.size() < 10 && std::find (chord.begin(), chord.end(), note) == chord.end()) chord.push_back (note);
            std::sort (chord.begin(), chord.end());
        }
        else
        {
            keysDown.erase (std::remove (keysDown.begin(), keysDown.end(), note), keysDown.end());
            if (! latch) chord.erase (std::remove (chord.begin(), chord.end(), note), chord.end());
        }
        return;
    }

    if (mode == mn::StepEngine::Sequencer)
    {
        if (pi (P::trig) == 1)                                   // Host Note: 48 notes select and start patterns
        {
            const int slot = note - hostNoteBase.load();
            if (slot >= 0 && slot < mn::numSlots) { if (m.isNoteOn()) engine.hostNoteOn (slot); else engine.hostNoteOff (slot); }
            return;
        }
        if ((uiHostPlaying.load() && ! hostMuted.load()) || pb (P::run)) return;         // the sequencer is playing
    }

    // play it as a mono synth: overlapping notes slide, hard hits are accented
    if (mode == mn::StepEngine::External && midiOutEnabled.load()) midiOut.addEvent (m, samplePos);
    if (m.isNoteOn())
    {
        const bool legato = ! monoStack.empty();
        monoStack.erase (std::remove (monoStack.begin(), monoStack.end(), note), monoStack.end());
        if (monoStack.size() < 48) monoStack.push_back (note);
        voice.noteOn (note + pi (P::transpose), m.getVelocity() >= accentVelocity.load(), legato, false);
    }
    else
    {
        const bool wasTop = ! monoStack.empty() && monoStack.back() == note;
        monoStack.erase (std::remove (monoStack.begin(), monoStack.end(), note), monoStack.end());
        if (monoStack.empty()) voice.noteOff();
        else if (wasTop) voice.noteOn (monoStack.back() + pi (P::transpose), false, true, false);
    }
}

void MenekseProcessor::processChunk (juce::AudioBuffer<float>& buffer, int offset, int n, const juce::MidiBuffer& midiIn,
                                     bool hostPlaying, double ppq, double bpm)
{
    const int mode = pi (P::mode);
    mn::StepEngine::Context ctx;
    ctx.mode = mode; ctx.hostPlaying = hostPlaying; ctx.run = pb (P::run); ctx.hostNote = pi (P::trig) == 1; ctx.bpm = bpm;
    ctx.transpose = pi (P::transpose); ctx.wantPattern = juce::jlimit (0, mn::numSlots - 1, pi (P::pattern));
    ctx.overrides = overrides.load();
    ctx.bank = &audioBank; ctx.chord = &chord;
    ctx.midiOut = midiOutEnabled.load() ? &midiOut : nullptr;
    ctx.velAccent = velAccent.load(); ctx.velNormal = velNormal.load();
    ctx.hostLink = hostLink.load(); ctx.hostMuted = hostMuted.load(); ctx.arpOctaveUp = pi (P::arpOver) == 1;

    auto runSegment = [&] (int start, int len)
    {
        if (len <= 0) return;
        ctx.beat = ppq + (double) start * bpm / 60.0 / sr;
        ctx.midiOffset = offset + start;
        engine.process (voice, ctx, len, [&] (int s, int l) { voice.render (os.data() + osFactor * (start + s), osFactor * l); });
    };

    int pos = 0;
    for (auto it = midiIn.findNextSamplePosition (offset); it != midiIn.cend(); ++it)
    {
        const auto meta = *it;
        if (meta.samplePosition >= offset + n) break;
        const int at = juce::jlimit (0, n, meta.samplePosition - offset);
        runSegment (pos, at - pos);
        pos = juce::jmax (pos, at);
        handleMidi (meta.getMessage(), meta.samplePosition);
        vp.bend = bend * (float) bendRange.load(); vp.modWheel = modWheel;      // pitch bend / mod wheel take effect right away
        voice.setParams (vp);
    }
    runSegment (pos, n - pos);

    decimator.process (os.data(), mono.data(), n, osFactor);

    auto* L = buffer.getWritePointer (0) + offset;
    auto* R = buffer.getWritePointer (1) + offset;
    if (! pb (P::fxBypass))
    {
        const float dynAmt = pv (P::dyn);
        if (dp.on && ! pb (P::dynPost)) dynamics.process (mono.data(), n, dynAmt);
        dist.process (mono.data(), n, dp);
        if (dp.on && pb (P::dynPost)) dynamics.process (mono.data(), n, dynAmt);
        std::copy (mono.data(), mono.data() + n, L);
        std::copy (mono.data(), mono.data() + n, R);
        fx.process (L, R, n, fxp);
    }
    else
    {
        std::copy (mono.data(), mono.data() + n, L);
        std::copy (mono.data(), mono.data() + n, R);
    }
}

static inline float safety (float x)
{
    const float a = std::abs (x);
    if (a <= 0.9f) return x;
    const float y = 0.9f + 0.1f * std::tanh ((a - 0.9f) * 10.f);
    return x > 0.f ? y : -y;
}

void MenekseProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples();
    buffer.clear();
    if (buffer.getNumChannels() < 2 || total == 0) { midi.clear(); return; }

    keyboardState.processNextMidiBuffer (midi, 0, total, true);
    applyQuality();
    refreshParams();
    midiOut.clear();

    // host transport
    bool hostPlaying = false; double ppq = 0.0, bpm = pv (P::tempo);
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            hostPlaying = pos->getIsPlaying();
            if (auto q = pos->getPpqPosition()) ppq = *q; else hostPlaying = false;
            if (hostPlaying) if (auto b = pos->getBpm()) bpm = *b;
        }
    uiHostPlaying.store (hostPlaying);
    if (! hostPlaying) hostMuted.store (false);
    uiBpm.store ((float) bpm);
    fxp.bpm = bpm;

    // play mode change: silence and forget held notes
    const int mode = pi (P::mode);
    if (mode != lastMode)
    {
        voice.noteOff(); monoStack.clear(); keysDown.clear(); chord.clear(); engine.clearHostNotes();
        lastMode = mode;
    }
    if (clearChordReq.exchange (false)) { chord.clear(); keysDown.clear(); }
    const bool latch = pb (P::arpLatch);
    if (lastLatch && ! latch) { chord = keysDown; std::sort (chord.begin(), chord.end()); }
    lastLatch = latch;

    // pattern bank hand-over
    if (bankVersion.load() != audioBankVersion)
    {
        const juce::SpinLock::ScopedTryLockType l (bankLock);
        if (l.isLocked()) { audioBank = bank; audioBankVersion = bankVersion.load(); }
    }

    for (int off = 0; off < total; off += maxBlock)
    {
        const int n = juce::jmin (maxBlock, total - off);
        processChunk (buffer, off, n, midi, hostPlaying, ppq + (double) off * bpm / 60.0 / sr, bpm);
    }

    {
        const juce::SpinLock::ScopedTryLockType l (chordLock);
        if (l.isLocked()) chordCopy = chord;
    }

    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getWritePointer (1);
    masterGain.setTargetValue (mk::masterGain (pv (P::master), ranges->wide));
    float pl = 0.f, pr = 0.f;
    for (int i = 0; i < total; ++i)
    {
        const float g = masterGain.getNextValue();
        L[i] = safety (L[i] * g);       // transparent below 0.9, never above 1.0 whatever the effect order
        R[i] = safety (R[i] * g);
        pl = juce::jmax (pl, std::abs (L[i])); pr = juce::jmax (pr, std::abs (R[i]));
    }
    levelL.store (juce::jmax (pl, levelL.load() * 0.88f));
    levelR.store (juce::jmax (pr, levelR.load() * 0.88f));
    uiStep.store (engine.uiStep.load());
    uiPattern.store (engine.uiPattern.load());
    uiCutoff.store (voice.cutoffNow());
    uiGate.store (voice.isGateOn());
    uiGr.store (fx.limiter.gr.load());

    midi.clear();
    if (midiOutEnabled.load()) midi.swapWith (midiOut);
}

juce::String MenekseProcessor::chordText() const
{
    std::vector<int> c;
    { const juce::SpinLock::ScopedLockType l (chordLock); c = chordCopy; }
    juce::StringArray s;
    for (int nn : c) s.add (juce::MidiMessage::getMidiNoteName (nn, true, true, 4));
    return s.joinIntoString (" ");
}

#if MENEKSE_HEADLESS
juce::AudioProcessorEditor* MenekseProcessor::createEditor() { return nullptr; }
#else
juce::AudioProcessorEditor* MenekseProcessor::createEditor() { return new MenekseEditor (*this); }
#endif

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MenekseProcessor(); }
