// Offline test: preset text, notation, every preset rendered in its own play mode (NaN / silence / clipping),
// sequencer timing, pattern queue, Host Note trigger, live override, MIDI output, state, effects.
// With the editor compiled in it also writes UI snapshots.
#include <JuceHeader.h>
#include "PluginProcessor.h"
#if ! MENEKSE_HEADLESS
 #include "PluginEditor.h"
#endif

struct FakeHost : juce::AudioPlayHead
{
    double ppq = 0.0, bpm = 120.0; bool playing = false;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p; p.setBpm (bpm); p.setIsPlaying (playing); p.setPpqPosition (ppq);
        return p;
    }
};

// log-frequency spectrogram (40 Hz .. 16 kHz, 70 dB range) for eyeballing envelopes, accents and effect tails
static void writeSpectrogram (const juce::AudioBuffer<float>& rec, double sr, const juce::File& png)
{
    const int order = 12, N = 1 << order, hop = 512, rows = 300;
    juce::dsp::FFT fft (order);
    juce::dsp::WindowingFunction<float> win ((size_t) N, juce::dsp::WindowingFunction<float>::hann);
    const int cols = juce::jmax (1, (rec.getNumSamples() - N) / hop);
    juce::Image img (juce::Image::RGB, cols, rows, true);
    std::vector<float> data ((size_t) N * 2);
    for (int c = 0; c < cols; ++c)
    {
        std::fill (data.begin(), data.end(), 0.f);
        for (int i = 0; i < N; ++i) data[(size_t) i] = 0.5f * (rec.getSample (0, c * hop + i) + rec.getSample (1, c * hop + i));
        win.multiplyWithWindowingTable (data.data(), (size_t) N);
        fft.performFrequencyOnlyForwardTransform (data.data());
        for (int r = 0; r < rows; ++r)
        {
            const double f = 40.0 * std::pow (400.0, (double) (rows - 1 - r) / (rows - 1));
            const int bin = juce::jlimit (1, N / 2 - 1, (int) std::lround (f * N / sr));
            const float db = juce::Decibels::gainToDecibels (data[(size_t) bin] / (float) (N / 4) + 1.0e-9f);
            const float v = juce::jlimit (0.f, 1.f, (db + 70.f) / 70.f);
            img.setPixelAt (c, r, juce::Colour::fromFloatRGBA (v * v, v * 0.55f, juce::jmin (1.f, v * 1.5f), 1.f));
        }
    }
    png.deleteFile();
    juce::PNGImageFormat fmt; juce::FileOutputStream os (png); fmt.writeImageToStream (img, os);
}

static int failures = 0;
static void check (bool ok, const juce::String& what) { std::printf ("%-66s %s\n", what.toRawUTF8(), ok ? "OK" : "FAIL"); if (! ok) ++failures; }

struct Stats { float peak = 0.f; double rms = 0.0; bool nan = false; int steps = 0; float gr = 0.f; };

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File outDir (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
    outDir.createDirectory();
    const bool writeWav = argc > 2 && juce::String (argv[2]) == "wav";
    const bool verbose = argc > 2; const bool uiOnly = argc > 2 && juce::String (argv[2]) == "ui"; juce::ignoreUnused (uiOnly);

    const double sr = 48000.0; const int block = 256;
    MenekseProcessor::useDefaultState = false;
    PresetStore::setDataDirForTests (outDir.getChildFile ("userdata"));
    outDir.getChildFile ("userdata").deleteRecursively();
    MenekseProcessor proc;
    proc.setPlayConfigDetails (0, 2, sr, block);
    proc.prepareToPlay (sr, block);
    auto setP = [&] (const char* id, float v) { proc.setParam (id, v); };
    juce::AudioBuffer<float> buf (2, block); juce::MidiBuffer midi;
    int lastStepSeen = -2;
    auto run = [&] (int blocks, Stats* st = nullptr, std::vector<juce::MidiMessage>* out = nullptr)
    {
        double sq = 0.0;
        for (int b = 0; b < blocks; ++b)
        {
            buf.clear(); proc.processBlock (buf, midi);
            if (out) for (const auto m : midi) out->push_back (m.getMessage());
            midi.clear();
            if (st)
            {
                const int s = proc.uiStep.load(); if (s != lastStepSeen && s >= 0) ++st->steps; lastStepSeen = s;
                st->gr = juce::jmax (st->gr, proc.uiGr.load());
                for (int ch = 0; ch < 2; ++ch) for (int i = 0; i < block; ++i)
                { const float v = buf.getSample (ch, i); if (! std::isfinite (v)) st->nan = true; st->peak = juce::jmax (st->peak, std::abs (v)); sq += v * v; }
            }
        }
        if (st) st->rms = std::sqrt (sq / (blocks * block * 2.0));
    };
    auto settle = [&] { setP (P::run, 0.f); proc.clearChord(); midi.clear(); midi.addEvent (juce::MidiMessage::allNotesOff (1), 0); run (700); };

    if (! uiOnly)
    {
    // ---- preset text + notation
    {
        const auto errs = getPresetErrors();
        for (auto& e : errs) std::printf ("  unknown key: %s\n", e.toRawUTF8());
        check (errs.isEmpty(), "preset text: every key is known");
        int odd = 0;
        for (auto& d : getPatternLibrary())
        {
            const int L = d.pattern.length;
            if (L != 8 && L != 12 && L != 16 && L != 24 && L != 32) { std::printf ("  %s has %d steps\n", d.name.toRawUTF8(), L); ++odd; }
            if (d.pattern.isEmpty()) { std::printf ("  %s is empty\n", d.name.toRawUTF8()); ++odd; }
        }
        check (odd == 0, "pattern library: lengths are whole bars, none empty");
        juce::StringArray names; int dup = 0;
        for (auto& p : getFactoryPresets()) { if (names.contains (p.name)) { std::printf ("  duplicate name %s\n", p.name.toRawUTF8()); ++dup; } names.add (p.name); }
        check (dup == 0, "preset names are unique");
        auto& lib = getPatternLibrary(); int same = 0;
        for (size_t i = 0; i < lib.size(); ++i) for (size_t j = i + 1; j < lib.size(); ++j)
            if (lib[i].arp == lib[j].arp && lib[i].pattern.steps == lib[j].pattern.steps && lib[i].pattern.length == lib[j].pattern.length)
            { std::printf ("  same pattern: %s / %s\n", lib[i].name.toRawUTF8(), lib[j].name.toRawUTF8()); ++same; }
        check (same == 0, "every pattern is different");
        std::printf ("  %d presets, %d patterns, %d styles\n", (int) getFactoryPresets().size(), (int) lib.size(), getPresetStyles().size());

        auto p = mn::parsePattern ("sc=1/8 sh=0.25 g=0.80 ; C2a C2 C3s ~ - D#2asv", false);
        check (p.length == 6 && p.scale == 3 && p.steps[0].accent && p.steps[2].slide && p.steps[3].gate == mn::Tie && p.steps[4].gate == mn::Rest
               && p.steps[5].vib && p.steps[5].note == 15 && std::abs (p.shuffle - 0.25f) < 1e-4f, "pattern parse");
        check (mn::parsePattern (mn::patternToText (p, false), false) == p, "pattern text round trip");
        auto a = mn::parsePattern ("1a 2+ 3- - 4++s", true);
        check (a.length == 5 && a.steps[1].oct == 1 && a.steps[2].oct == -1 && a.steps[3].gate == mn::Rest && a.steps[4].oct == 2 && a.steps[4].slide, "arp parse");
        check (mn::parsePattern (mn::patternToText (a, true), true) == a, "arp text round trip");
        bool orderOk = true;
        for (int i = 0; i < 120; ++i) if (mk::encodeOrder (mk::decodeOrder (i)) != i) orderOk = false;
        check (orderOk, "fx order permutation round trip");
    }

    // ---- every preset in its own mode
    const int numPresets = proc.getNumPrograms();
    int presetFails = 0; double minRms = 10, maxRms = 0; juce::String quiet, loud;
    for (int pi = 0; pi < numPresets; ++pi)
    {
        proc.loadPreset (pi, false);
        const auto& pr = getFactoryPresets()[(size_t) pi];
        setP (P::run, pr.mode == 1 ? 1.f : 0.f);
        const int blocks = (int) (sr * 4.0) / block;
        juce::AudioBuffer<float> rec (2, blocks * block);
        Stats st; double sq = 0.0;
        const int chordNotes[] { 36, 39, 43, 46 }, lead[] { 48, 51, 55, 53, 51, 48, 46, 48 };
        for (int b = 0; b < blocks; ++b)
        {
            if (pr.mode == 2 && b == 0) setP (P::arpLatch, 1.f);
            if (pr.mode == 2 && b == 0) for (int n : chordNotes) midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
            if (pr.mode == 2 && b == 20) for (int n : chordNotes) midi.addEvent (juce::MidiMessage::noteOff (1, n), 0);   // latched: keeps going
            if (pr.mode == 0 && b % 40 == 0 && b / 40 < 8)
            {
                const int k = b / 40;
                if (k > 0) midi.addEvent (juce::MidiMessage::noteOff (1, lead[k - 1]), 10);
                midi.addEvent (juce::MidiMessage::noteOn (1, lead[k], (juce::uint8) (k % 3 == 0 ? 120 : 90)), 0);
            }
            Stats one; run (1, &one);
            for (int ch = 0; ch < 2; ++ch) rec.copyFrom (ch, b * block, buf, ch, 0, block);
            st.nan |= one.nan; st.peak = juce::jmax (st.peak, one.peak); sq += one.rms * one.rms; st.steps += one.steps; st.gr = juce::jmax (st.gr, one.gr);
        }
        st.rms = std::sqrt (sq / blocks);
        const bool stepping = pr.mode == 0 || st.steps >= 6;
        const bool ok = ! st.nan && st.rms > 0.02 && st.peak <= 1.0f && stepping;
        if (! ok) ++presetFails;
        if (st.rms < minRms) { minRms = st.rms; quiet = pr.name; }
        if (st.rms > maxRms) { maxRms = st.rms; loud = pr.name; }
        if (! ok || verbose) std::printf ("%-22s %-16s peak %.3f rms %.4f gr %4.1f steps %3d %s\n", pr.name.toRawUTF8(), pr.style.toRawUTF8(), st.peak, st.rms, st.gr, st.steps,
                                          st.nan ? "NAN!" : (ok ? "OK" : "FAIL"));
        if (verbose && juce::StringArray { "Violet Squelch", "Hard Mauve", "Hypnotic Pad", "Psy Roller", "Channel Stab", "Long Build" }.contains (pr.name))
            writeSpectrogram (rec, sr, outDir.getChildFile ("spec_" + pr.name.replaceCharacter (' ', '_') + ".png"));
        if (writeWav)
        {
            juce::File f = outDir.getChildFile (juce::String (pi).paddedLeft ('0', 3) + "_" + juce::File::createLegalFileName (pr.name).replaceCharacter (' ', '_') + ".wav");
            f.deleteFile();
            juce::WavAudioFormat wav;
            if (auto stream = std::unique_ptr<juce::FileOutputStream> (f.createOutputStream()))
                if (auto writer = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (stream.release(), sr, 2, 16, {}, 0)))
                    writer->writeFromAudioSampleBuffer (rec, 0, rec.getNumSamples());
        }
        settle();
    }
    check (presetFails == 0, juce::String (numPresets) + " presets render: finite, audible, no clipping, stepping");
    std::printf ("  quietest %s (rms %.3f), loudest %s (rms %.3f)\n", quiet.toRawUTF8(), minRms, loud.toRawUTF8(), maxRms);

    // ---- host sync, pattern queue, host stop
    {
        proc.loadPreset (0, false); setP (P::run, 0.f);
        FakeHost host; host.playing = true; host.bpm = 120.0; host.ppq = 0.0;
        proc.setPlayHead (&host);
        const double beatsPerBlock = host.bpm / 60.0 * block / sr;
        int stepAtBeat2 = -1, switchedAtStep = -1, lastStep = -1; bool queuedSeen = false; double sumSq = 0.0;
        for (int b = 0; b < 800; ++b)
        {
            buf.clear(); proc.processBlock (buf, midi); midi.clear();
            for (int i = 0; i < block; ++i) sumSq += buf.getSample (0, i) * buf.getSample (0, i);
            host.ppq += beatsPerBlock;
            if (stepAtBeat2 < 0 && host.ppq >= 2.05) { stepAtBeat2 = proc.uiStep.load(); setP (P::pattern, 1.f); }   // queue pattern A2 mid-bar
            else if (stepAtBeat2 >= 0 && switchedAtStep < 0)
            {
                if (proc.uiPattern.load() == 0) queuedSeen = true;
                else switchedAtStep = lastStep;
            }
            lastStep = proc.uiStep.load();
        }
        check (stepAtBeat2 == 8, "host sync: beat 2 plays step 9, got index " + juce::String (stepAtBeat2));
        check (sumSq > 1.0, "host sync: the sequencer makes sound");
        check (queuedSeen && switchedAtStep == 15 && proc.uiPattern.load() == 1, "queued pattern takes over at the pattern end (after step " + juce::String (switchedAtStep + 1) + ")");
        host.playing = false; run (200);
        check (proc.uiStep.load() == -1 && ! proc.uiGate.load(), "host stop resets the step and closes the gate");
        proc.setPlayHead (nullptr);
        setP (P::pattern, 0.f);
    }

    // ---- MIDI output: balanced note on / off, slides overlap
    {
        proc.loadPreset (0, false); setP (P::run, 1.f);
        std::vector<juce::MidiMessage> evs; run (400, nullptr, &evs);
        setP (P::run, 0.f); run (20, nullptr, &evs);
        int on = 0, off = 0, open = 0, maxOpen = 0;
        for (auto& e : evs) { if (e.isNoteOn()) { ++on; ++open; } else if (e.isNoteOff()) { ++off; --open; } maxOpen = juce::jmax (maxOpen, open); }
        check (on > 10 && on == off && open == 0 && maxOpen == 2, "MIDI out: " + juce::String (on) + " notes, all closed, slides overlap");
        proc.midiOutEnabled.store (false); evs.clear(); setP (P::run, 1.f); run (100, nullptr, &evs); setP (P::run, 0.f); run (20);
        check (evs.empty(), "MIDI out can be switched off");
        proc.midiOutEnabled.store (true);
    }

    // ---- Host Note trigger
    {
        proc.loadPreset (0, false); setP (P::trig, 1.f); setP (P::run, 0.f);
        run (200);
        Stats idle; run (60, &idle);
        midi.addEvent (juce::MidiMessage::noteOn (1, 14, (juce::uint8) 100), 0);          // third of the 48 notes -> slot A3
        Stats st; run (300, &st);
        check (idle.rms < 1.0e-3 && st.rms > 0.02 && proc.uiPattern.load() == 2 && st.steps >= 10, "Host Note: a key starts its pattern (slot A3)");
        midi.addEvent (juce::MidiMessage::noteOff (1, 14), 0); run (60);
        check (proc.uiStep.load() == -1, "Host Note: releasing the key stops");
        setP (P::trig, 0.f);
    }

    // ---- live override
    {
        proc.loadPreset (0, false); setP (P::run, 1.f);
        Stats normal; run (300, &normal);
        proc.overrides.store (mn::StepEngine::NoteClr); run (60); Stats muted; run (200, &muted);
        proc.overrides.store (0); Stats back; run (300, &back);
        check (normal.rms > 0.02 && muted.rms < normal.rms * 0.02 && back.rms > 0.02, "live override: NOTE CLR mutes, release brings it back");
        setP (P::run, 0.f); run (100);
    }

    // ---- sound-only load keeps patterns; state round trip; user edits survive
    {
        proc.loadPreset (5, false);
        const auto before = proc.getPattern (false, 0);
        proc.loadPreset (30, true);
        check (proc.getPattern (false, 0) == before, "sound-only load keeps the pattern bank");
        auto edited = before; edited.steps[3].accent = ! edited.steps[3].accent; edited.shuffle = 0.4f; edited.length = 12;
        proc.setPattern (false, 7, edited); proc.setPatternName (false, 7, "My Edit");
        const float cut = proc.param (P::cutoff);
        juce::MemoryBlock mb; proc.getStateInformation (mb);
        proc.loadPreset (0, false);
        proc.setStateInformation (mb.getData(), (int) mb.getSize());
        check (proc.getPattern (false, 7) == edited && proc.getPatternName (false, 7) == "My Edit" && std::abs (proc.param (P::cutoff) - cut) < 1.0e-4f,
               "state save / restore (parameters + pattern bank)");
    }

    // ---- effects: each insert alone, every order, big / odd block sizes
    {
        proc.loadPreset (0, false); setP (P::run, 1.f);
        const char* ons[] { P::revOn, P::eqOn, P::dlyOn, P::choOn, P::limOn };
        bool ok = true;
        for (int e = 0; e < 5; ++e)
        {
            for (auto* id : ons) setP (id, 0.f);
            setP (ons[e], 1.f);
            Stats st; run (150, &st);
            if (st.nan || st.rms < 0.01 || st.peak > 1.6f) { ok = false; std::printf ("  effect %d: rms %.3f peak %.2f\n", e, st.rms, st.peak); }
        }
        for (auto* id : ons) setP (id, 1.f);
        for (int o = 0; o < 120; o += 7) { setP (P::fxOrder, (float) o); Stats st; run (20, &st); if (st.nan || st.peak > 1.0f) { ok = false; std::printf ("  order %d: peak %.2f nan %d\n", o, st.peak, (int) st.nan); } }
        check (ok, "insert effects: each alone and in different orders");
        bool sizes = true;
        for (int bs : { 1, 7, 64, 333, 1024, 4096 })
        {
            juce::AudioBuffer<float> b2 (2, bs); juce::MidiBuffer m2;
            for (int k = 0; k < 12; ++k) { b2.clear(); proc.processBlock (b2, m2); for (int i = 0; i < bs; ++i) if (! std::isfinite (b2.getSample (0, i))) sizes = false; }
        }
        check (sizes, "odd and oversized blocks");
        settle();
    }

    // ---- every distortion model is finite, bounded and passes signal
    {
        bool ok = true;
        for (int m = 0; m < mk::distNames().size(); ++m)
        {
            mn::Distortion d; d.prepare (sr, block);
            double sq = 0; float pk = 0;
            for (int rep = 0; rep < 40; ++rep)
            {
                std::vector<float> x ((size_t) block);
                for (int i = 0; i < block; ++i) x[(size_t) i] = 0.4f * std::sin ((float) (rep * block + i) * 0.0105f) + 0.1f * std::sin ((float) (rep * block + i) * 0.13f);
                mn::Distortion::Params p; p.model = m; p.drive = 0.6f;
                d.process (x.data(), block, p);
                for (float v : x) { if (! std::isfinite (v)) ok = false; pk = juce::jmax (pk, std::abs (v)); if (rep > 5) sq += v * v; }
            }
            const double rms = std::sqrt (sq / (34.0 * block));
            if (verbose) std::printf ("  %-16s rms %.3f peak %.2f\n", mk::distNames()[m].toRawUTF8(), rms, pk);
            if (rms < 0.03 || pk > 3.f) { ok = false; std::printf ("  %s: rms %.3f peak %.2f\n", mk::distNames()[m].toRawUTF8(), rms, pk); }
        }
        check (ok, "19 distortion models: finite, bounded, audible");
    }

    } // ! uiOnly

#if ! MENEKSE_HEADLESS
    // ---- UI snapshots
    struct Shot { const char* file; int preset; std::function<void (MenekseEditor&)> prepare; };
    const Shot shots[] {
        { "ui_sequencer", 13, [] (MenekseEditor&) {} },
        { "ui_random", 50, [] (MenekseEditor& e) { e.setRandomTab (true); e.openFx (mk::Delay, false); } },
        { "ui_arp", 139, [] (MenekseEditor& e) { e.openHood (true); } },
        { "ui_keyboard", 22, [] (MenekseEditor& e) { e.setView (1); e.setKeys (true); } },
        { "ui_external", 125, [] (MenekseEditor&) {} },
        { "ui_browser", 46, [] (MenekseEditor& e) { e.showBrowser (Kind::Scene); } },
        { "ui_browser_patterns", 46, [] (MenekseEditor& e) { e.showBrowser (Kind::SeqPattern); } },
        { "ui_midi_learn", 13, [&] (MenekseEditor& e) { proc.setCC (proc.parameter (P::cutoff)->getParameterIndex(), 74); e.showParamMenu (P::cutoff, { 238, 150 }); } },
        { "ui_fx_reverb", 13, [] (MenekseEditor& e) { e.openFx (mk::Reverb, true); } }, { "ui_fx_eq", 13, [] (MenekseEditor& e) { e.openFx (mk::Eq, true); } }, { "ui_fx_delay", 13, [] (MenekseEditor& e) { e.openFx (mk::Delay, true); } },
        { "ui_fx_chorus", 13, [] (MenekseEditor& e) { e.openFx (mk::Chorus, true); } }, { "ui_fx_limiter", 13, [] (MenekseEditor& e) { e.openFx (mk::Limiter, true); } },
        { "ui_theme_lilac", 13, [] (MenekseEditor& e) { e.setTheme (1); } }, { "ui_theme_night", 13, [] (MenekseEditor& e) { e.setTheme (2); } } };
    for (auto& shot : shots)
    {
        proc.seqView = 0; proc.keysOpen = false; proc.loadPreset (shot.preset, false);
        if (proc.isArpMode()) { setP (P::arpLatch, 1.f); for (int n : { 36, 39, 43, 46 }) midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0); } else setP (P::run, 1.f);
        run (300);
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        auto* me = dynamic_cast<MenekseEditor*> (ed.get());
        me->setTheme (0); me->setSize (MenekseEditor::baseW, me->contentHeight());
        shot.prepare (*me);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (150);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), false, 1.5f);
        juce::File png = outDir.getChildFile (juce::String (shot.file) + ".png"); png.deleteFile();
        juce::PNGImageFormat fmt; juce::FileOutputStream os (png); fmt.writeImageToStream (img, os);
        std::printf ("wrote %s (%d x %d)\n", png.getFileName().toRawUTF8(), ed->getWidth(), ed->getHeight());
        ed = nullptr; th::themeIndex() = 0; settle();
    }
#endif

    std::printf ("%d failures\n", failures);
    return failures == 0 ? 0 : 1;
}
