#include "PluginProcessor.h"
#if ! MENEKSE_HEADLESS
 #include "PluginEditor.h"
#endif

MenekseProcessor::MenekseProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "MENEKSE", createLayout())
{
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            raw[rp->paramID.toStdString()] = apvts.getRawParameterValue (rp->paramID);
    monoStack.reserve (64); chord.reserve (64); keysDown.reserve (64); chordCopy.reserve (64);
    loadFavorites();
    loadPreset (0, false);
}

bool MenekseProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void MenekseProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    maxBlock = juce::jmax (64, samplesPerBlock);
    voice.prepare (sr);
    decimator.prepare (maxBlock);
    engine.prepare (sr);
    dist.prepare (sr, maxBlock);
    dynamics.prepare (sr);
    fx.prepare (sr, maxBlock);
    os.assign ((size_t) maxBlock * 2, 0.f);
    mono.assign ((size_t) maxBlock, 0.f);
    masterGain.reset (sr, 0.03);
    masterGain.setCurrentAndTargetValue (pv (P::master) * pv (P::master) / 0.5625f);
    monoStack.clear(); keysDown.clear(); chord.clear();
    midiOut.ensureSize (2048);
    lastMode = -1;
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

void MenekseProcessor::fillBank (const Preset& pr)
{
    auto& lib = getPatternLibrary();
    auto collect = [&] (bool arp, const std::vector<int>& own)
    {
        std::vector<int> out = own;
        auto addIf = [&] (int i) { if ((int) out.size() < 12 && std::find (out.begin(), out.end(), i) == out.end()) out.push_back (i); };
        const int start = own.empty() ? 0 : own.back() + 1, n = (int) lib.size();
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
void MenekseProcessor::applyValues (const std::vector<std::pair<juce::String, float>>& values, bool soundOnly)
{
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
        {
            const auto& id = rp->paramID;
            if (id == P::master || id == P::run || id == P::transpose || id == P::arpLatch || id == P::trig) continue;
            if (soundOnly && ! isSoundParam (id)) continue;
            rp->setValueNotifyingHost (rp->getDefaultValue());
        }
    for (auto& [id, value] : values)
    {
        if (id == P::master || id == P::run) continue;
        if (soundOnly && ! isSoundParam (id)) continue;
        if (auto* rp = apvts.getParameter (id)) rp->setValueNotifyingHost (rp->convertTo0to1 (value));
    }
}

void MenekseProcessor::loadPreset (int index, bool soundOnly)
{
    auto& list = getFactoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) list.size())) return;
    const auto& pr = list[(size_t) index];
    currentPreset.store (index);
    presetName = pr.name;
    applyValues (pr.values, soundOnly);
    if (! soundOnly)
    {
        setParam (P::mode, (float) pr.mode);
        setParam (P::tempo, pr.bpm);
        setParam (P::pattern, 0.f);
        fillBank (pr);
    }
    updateHostDisplay (ChangeDetails().withProgramChanged (true));
}

void MenekseProcessor::initPatch()
{
    applyValues ({}, true);
    presetName = "Init";
    currentPreset.store (0);
}

juce::File MenekseProcessor::dataDir()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("Application Support/Vahap Labs/Menekse");
}

juce::Array<juce::File> MenekseProcessor::getUserPresets() const
{
    auto files = userPresetDir().findChildFiles (juce::File::findFiles, false, "*.menekse");
    files.sort();
    return files;
}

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

bool MenekseProcessor::saveUserPreset (const juce::String& name)
{
    const auto clean = juce::File::createLegalFileName (name.trim());
    if (clean.isEmpty()) return false;
    auto state = apvts.copyState();
    writeBank (state);
    state.setProperty ("presetName", clean, nullptr);
    userPresetDir().createDirectory();
    if (auto xml = state.createXml())
        if (xml->writeTo (userPresetDir().getChildFile (clean + ".menekse"))) { presetName = clean; currentPreset.store (-1); return true; }
    return false;
}

bool MenekseProcessor::loadUserPreset (const juce::File& f, bool soundOnly)
{
    auto xml = juce::XmlDocument::parse (f);
    if (xml == nullptr) return false;
    auto tree = juce::ValueTree::fromXml (*xml);
    std::vector<std::pair<juce::String, float>> values;
    for (auto child : tree)
        if (child.hasType ("PARAM")) values.push_back ({ child["id"].toString(), (float) child["value"] });
    applyValues (values, soundOnly);
    if (! soundOnly) readBank (tree);
    presetName = f.getFileNameWithoutExtension();
    currentPreset.store (-1);
    return true;
}

void MenekseProcessor::loadFavorites()
{
    favorites.clear();
    favorites.addLines (dataDir().getChildFile ("favorites.txt").loadFileAsString());
    favorites.removeEmptyStrings();
}

void MenekseProcessor::toggleFavorite (const juce::String& name)
{
    if (favorites.contains (name)) favorites.removeString (name); else favorites.add (name);
    dataDir().createDirectory();
    dataDir().getChildFile ("favorites.txt").replaceWithText (favorites.joinIntoString ("\n"));
}

// ---- state ------------------------------------------------------------------------------------------
void MenekseProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    writeBank (state);
    state.setProperty ("preset", currentPreset.load(), nullptr);
    state.setProperty ("presetName", presetName, nullptr);
    state.setProperty ("midiOut", midiOutEnabled.load(), nullptr);
    state.setProperty ("accentVel", accentVelocity.load(), nullptr);
    state.setProperty ("bendRange", bendRange.load(), nullptr);
    state.setProperty ("uiScale", uiScalePercent, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void MenekseProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            readBank (tree);
            for (int i = tree.getNumChildren(); --i >= 0;)
                if (tree.getChild (i).hasType ("BANK")) tree.removeChild (i, nullptr);
            currentPreset.store ((int) tree.getProperty ("preset", 0));
            presetName = tree.getProperty ("presetName", "Init").toString();
            midiOutEnabled.store ((bool) tree.getProperty ("midiOut", true));
            accentVelocity.store ((int) tree.getProperty ("accentVel", 100));
            bendRange.store ((int) tree.getProperty ("bendRange", 2));
            uiScalePercent = (int) tree.getProperty ("uiScale", 0);
            apvts.replaceState (tree);
        }
}

// ---- audio --------------------------------------------------------------------------------------------
void MenekseProcessor::refreshParams()
{
    vp.wave = pi (P::wave); vp.tune = pv (P::tune); vp.cutoff = pv (P::cutoff); vp.res = pv (P::res); vp.envMod = pv (P::envMod);
    vp.decay = pv (P::decay); vp.accent = pv (P::accent); vp.slide = pv (P::slide); vp.sweep = pv (P::sweep); vp.attack = pv (P::attack);
    vp.accDecay = pv (P::accDecay); vp.accVol = pv (P::accVol); vp.vibSpeed = pv (P::vibSpeed); vp.vibDepth = pv (P::vibDepth);
    vp.coupleSweep = pb (P::coupleSweep); vp.coupleAcc = pb (P::coupleAcc);
    vp.tCut = pv (P::tCut); vp.tBass = pv (P::tBass); vp.tAccEnv = pv (P::tAccEnv); vp.tAccAmp = pv (P::tAccAmp); vp.tC13 = pv (P::tC13);
    vp.tScale = pv (P::tScale); vp.tPw = pv (P::tPw); vp.tClick = pb (P::tClick); vp.tNoise = pv (P::tNoise); vp.tDrift = pv (P::tDrift);
    vp.bend = bend * (float) bendRange.load(); vp.modWheel = modWheel;
    voice.setParams (vp);

    dp.on = pb (P::distOn); dp.model = pi (P::distModel); dp.drive = pv (P::drive); dp.color = pv (P::color); dp.mix = pv (P::distMix);

    fxp.revOn = pb (P::revOn); fxp.revPre = pv (P::revPre); fxp.revSize = pv (P::revSize); fxp.revDecay = pv (P::revDecay); fxp.revBright = pv (P::revBright);
    fxp.revDiff = pv (P::revDiff); fxp.revMod = pv (P::revMod); fxp.revEl = pv (P::revEl); fxp.revMix = pv (P::revMix);
    fxp.eqOn = pb (P::eqOn);
    fxp.eqF[0] = pv (P::eqF1); fxp.eqF[1] = pv (P::eqF2); fxp.eqF[2] = pv (P::eqF3); fxp.eqF[3] = pv (P::eqF4);
    fxp.eqG[0] = pv (P::eqG1); fxp.eqG[1] = pv (P::eqG2); fxp.eqG[2] = pv (P::eqG3); fxp.eqG[3] = pv (P::eqG4);
    fxp.dlyOn = pb (P::dlyOn); fxp.dlySync = pb (P::dlySync); fxp.dlyL = pi (P::dlyL); fxp.dlyR = pi (P::dlyR); fxp.dlyTime = pv (P::dlyTime);
    fxp.dlyFb = pv (P::dlyFb); fxp.dlyType = pi (P::dlyType); fxp.dlyCut = pv (P::dlyCut); fxp.dlyReso = pv (P::dlyReso); fxp.dlySpread = pv (P::dlySpread);
    fxp.dlyMix = pv (P::dlyMix);
    fxp.choOn = pb (P::choOn); fxp.choOffset = pv (P::choOffset); fxp.choMode = pv (P::choMode); fxp.choHp = pv (P::choHp); fxp.choDepth = pv (P::choDepth);
    fxp.choRate = pv (P::choRate); fxp.choSpatial = pv (P::choSpatial); fxp.choMix = pv (P::choMix);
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
            if (latch && keysDown.empty()) chord.clear();       // a fresh press after letting go starts a new chord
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
        if (pi (P::trig) == 1)                                   // Host Note: C1.. select and start patterns
        {
            const int slot = note - 36;
            if (slot >= 0 && slot < mn::numSlots) { if (m.isNoteOn()) engine.hostNoteOn (slot); else engine.hostNoteOff (slot); }
            return;
        }
        if (uiHostPlaying.load() || pb (P::run)) return;         // the sequencer is playing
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
    ctx.velAccent = 127; ctx.velNormal = 90;

    auto runSegment = [&] (int start, int len)
    {
        if (len <= 0) return;
        ctx.beat = ppq + (double) start * bpm / 60.0 / sr;
        ctx.midiOffset = offset + start;
        engine.process (voice, ctx, len, [&] (int s, int l) { voice.render (os.data() + 2 * (start + s), 2 * l); });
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

    decimator.process (os.data(), mono.data(), n);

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
    masterGain.setTargetValue (pv (P::master) * pv (P::master) / 0.5625f);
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
