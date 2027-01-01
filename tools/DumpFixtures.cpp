// Renders every factory preset with the sources it is compiled against and writes: the plug-in state, the audio
// and the parameter table. Built once against Test/v2 to freeze how v2 sounds (see Test/CompatTest.cpp).
#include <JuceHeader.h>
#include "PluginProcessor.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File out (argv[1]); out.createDirectory();
    juce::ignoreUnused (argc);
    const double sr = 48000.0; const int block = 256, blocks = 375;      // 2 s
    {
        MenekseProcessor p; juce::String t;
        for (auto* q : p.getParameters())
        {
            auto* r = dynamic_cast<juce::RangedAudioParameter*> (q);
            t << r->paramID << "|" << r->getNumSteps() << "|" << r->getDefaultValue();
            for (float v : { 0.f, 0.13f, 0.5f, 0.77f, 1.f }) t << "|" << juce::String (r->convertFrom0to1 (v), 6);
            t << "\n";
        }
        out.getChildFile ("params.txt").replaceWithText (t);
    }
    const int n = (int) getFactoryPresets().size();
    juce::String names;
    for (int i = 0; i < n; ++i)
    {
        MenekseProcessor p;
        p.setPlayConfigDetails (0, 2, sr, block); p.prepareToPlay (sr, block);
        p.loadPreset (i, false);
        const auto& pr = getFactoryPresets()[(size_t) i];
        names << pr.name << "\n";
        juce::MemoryBlock mb; p.getStateInformation (mb);
        out.getChildFile (juce::String (i) + ".state").replaceWithData (mb.getData(), mb.getSize());
        p.setParam (P::run, pr.mode == 1 ? 1.f : 0.f);
        juce::AudioBuffer<float> b (2, block); juce::MidiBuffer m;
        juce::MemoryOutputStream pcm;
        const int lead[] { 48, 51, 55, 53 };
        for (int k = 0; k < blocks; ++k)
        {
            if (pr.mode == 2 && k == 0) for (int nn : { 36, 39, 43 }) m.addEvent (juce::MidiMessage::noteOn (1, nn, (juce::uint8) 100), 0);
            if (pr.mode == 0 && k % 80 == 0 && k / 80 < 4)
            {
                const int j = k / 80; if (j > 0) m.addEvent (juce::MidiMessage::noteOff (1, lead[j - 1]), 10);
                m.addEvent (juce::MidiMessage::noteOn (1, lead[j], (juce::uint8) (j % 3 == 0 ? 120 : 90)), 0);
            }
            b.clear(); p.processBlock (b, m); m.clear();
            for (int s = 0; s < block; ++s) { pcm.writeFloat (b.getSample (0, s)); pcm.writeFloat (b.getSample (1, s)); }
        }
        out.getChildFile (juce::String (i) + ".f32").replaceWithData (pcm.getData(), pcm.getDataSize());
    }
    out.getChildFile ("names.txt").replaceWithText (names);
    std::printf ("%d presets dumped to %s\n", n, out.getFullPathName().toRawUTF8());
    return 0;
}
