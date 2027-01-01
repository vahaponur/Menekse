// The installed plug-in inside a real host: loads the VST3 or AU bundle, opens its window, clicks presets in the SYNTHESIS and SCENE
// lists like a hand would, and meanwhile plays a MIDI line into it.   argv[1] = path of a .vst3 or .component, or the identifier
// of an installed Audio Unit ("AudioUnit:Synths/aumu,Mnks,Vhpl"), argv[2] = scratch file
// MENEKSE_SCREEN=681 pretends that the screen has only 681 usable points from top to bottom, as on GitHub Actions: a smaller window.
#import <AppKit/AppKit.h>
#import <AudioToolbox/AudioToolbox.h>
#import <objc/runtime.h>          // before JUCE: both have a Point and a Component
#include <JuceHeader.h>

static int failures = 0;
static void check (bool ok, const juce::String& what) { std::printf ("%-104s %s\n", what.toRawUTF8(), ok ? "OK" : "FAIL"); if (! ok) ++failures; }
// Lets the window work for this long. The window looks for changes 24 times a second, and on a busy machine those looks come late:
// so this also waits until as many of them have happened as belong in the time (3 s at most).
static void pump (int ms)
{
    struct Ticks : juce::Timer { int n = 0; void timerCallback() override { ++n; } } ticks; ticks.startTimerHz (24);
    auto* loop = juce::MessageManager::getInstance(); loop->runDispatchLoopUntil (ms);
    for (int late = 0; ticks.n < ms / 50 && late < 3000; late += 10) loop->runDispatchLoopUntil (10);
}

struct Transport : juce::AudioPlayHead
{
    juce::int64 samples = 0; bool playing = true; double bpm = 126.0, sr = 48000.0;
    juce::Optional<PositionInfo> getPosition() const override
    { PositionInfo i; i.setIsPlaying (playing); i.setBpm (bpm); i.setTimeInSamples (samples); i.setTimeInSeconds ((double) samples / sr); i.setPpqPosition ((double) samples / sr * bpm / 60.0); i.setTimeSignature (juce::AudioPlayHead::TimeSignature { 4, 4 }); return i; }
};

struct SizeLog : juce::ComponentListener          // MENEKSE_TRACE=1: every size the window of the plug-in goes through
{
    void componentMovedOrResized (juce::Component& c, bool, bool resized) override { if (resized) std::printf ("   size %d x %d\n", c.getWidth(), c.getHeight()); }
};

struct Host
{
    std::unique_ptr<juce::AudioPluginInstance> plug; std::unique_ptr<juce::AudioProcessorEditor> ed; std::unique_ptr<juce::Component> window; Transport transport;
    std::vector<int> sent, back; double sum = 0; int blocks = 0, position = 0, held = -1;

    juce::AudioProcessorParameter* param (const juce::String& name) { for (auto* q : plug->getParameters()) if (q->getName (60) == name) return q; return nullptr; }
    juce::String text (const juce::String& name) { auto* q = param (name); return q != nullptr ? q->getCurrentValueAsText() : "?"; }

    // the user's own MIDI line, one note per 24 blocks
    void play (int n)
    {
        static const int line[] { 45, 48, 52, 57, 55, 52, 48, 43 };
        juce::AudioBuffer<float> b (juce::jmax (2, plug->getTotalNumOutputChannels()), 256);
        for (int i = 0; i < n; ++i, ++position)
        {
            juce::MidiBuffer m;
            if (position % 24 == 0) { held = line[(position / 24) % 8]; m.addEvent (juce::MidiMessage::noteOn (1, held, (juce::uint8) 90), 3); sent.push_back (held); }
            if (position % 24 == 16 && held >= 0) { m.addEvent (juce::MidiMessage::noteOff (1, held), 3); held = -1; }
            b.clear(); plug->processBlock (b, m); transport.samples += 256;
            for (const auto x : m) if (x.getMessage().isNoteOn()) back.push_back (x.getMessage().getNoteNumber());
            sum += b.getRMSLevel (0, 0, 256); ++blocks;
        }
    }
    void clear() { while (position % 24 != 0) play (1); sent.clear(); back.clear(); sum = 0; blocks = 0; }

    void click (float x, float y)
    {
        const float s = (float) ed->getWidth() / 1200.f;
        NSView* root = (NSView*) window->getPeer()->getNativeHandle(); NSWindow* w = [root window];
        const auto p = window->getLocalPoint (ed.get(), juce::Point<float> (x * s, y * s));
        const NSPoint inRoot = NSMakePoint (p.x, [root isFlipped] ? p.y : root.bounds.size.height - p.y);
        const NSPoint at = [root convertPoint: inRoot toView: nil];
        NSView* hit = [[w contentView] hitTest: [[[w contentView] superview] convertPoint: at fromView: nil]]; if (hit == nil) { std::printf ("nothing at %g %g\n", x, y); return; }
        if (trace) std::printf ("   click %g %g -> %s in %s, window at %g %g\n", x, y, [NSStringFromClass ([hit class]) UTF8String], [NSStringFromClass ([[hit superview] class]) UTF8String], w.frame.origin.x, w.frame.origin.y);
        auto ev = [&] (NSEventType t) { return [NSEvent mouseEventWithType: t location: at modifierFlags: 0 timestamp: [[NSProcessInfo processInfo] systemUptime] windowNumber: [w windowNumber] context: nil eventNumber: 0 clickCount: 1 pressure: 1.f]; };
        [hit mouseDown: ev (NSEventTypeLeftMouseDown)]; pump (30); [hit mouseUp: ev (NSEventTypeLeftMouseUp)]; pump (60);
    }
    bool trace = false;
    void picture (const juce::String& path)
    { NSView* v = (NSView*) window->getPeer()->getNativeHandle(); NSBitmapImageRep* r = [v bitmapImageRepForCachingDisplayInRect: v.bounds]; [v cacheDisplayInRect: v.bounds toBitmapImageRep: r]; [[r representationUsingType: NSBitmapImageFileTypePNG properties: @{}] writeToFile: [NSString stringWithUTF8String: path.toRawUTF8()] atomically: YES]; }
    void synthList() { click (590, 58); } void sceneList() { click (193, 58); }
    void row (int i) { click (300.f, 171.f + 20.f * (float) i); }               // first column
    void button (float x) { click (x, (float) ed->getHeight() * 1200.f / (float) ed->getWidth() - 34.f); } void ok() { button (1142); } void cancel() { button (1056); }
};

// A .component that is not installed: registered for this process only, under a code of its own, so an installed one is never mixed up with it.
static juce::String registerComponent (const juce::String& path)
{
    NSBundle* bundle = [NSBundle bundleWithPath: [NSString stringWithUTF8String: juce::File (path).getFullPathName().toRawUTF8()]];
    void* factory = [bundle load] ? CFBundleGetFunctionPointerForName (CFBundleGetBundleWithIdentifier ((CFStringRef) [bundle bundleIdentifier]), CFSTR ("MenekseAUFactory")) : nullptr;
    if (factory == nullptr) return {};
    AudioComponentDescription d { kAudioUnitType_MusicDevice, 'MnkF', 'Vhpl', 0, 0 };
    return AudioComponentRegister (&d, CFSTR ("Asynced Labs: Menekse (file)"), 0x30000, (AudioComponentFactoryFunction) factory) != nullptr ? "AudioUnit:Synths/aumu,MnkF,Vhpl" : "";
}

int main (int argc, char** argv)
{
    setvbuf (stdout, nullptr, _IONBF, 0);
    if (const int usable = juce::SystemStats::getEnvironmentVariable ("MENEKSE_SCREEN", "0").getIntValue(); usable > 0)
        method_setImplementation (class_getInstanceMethod ([NSScreen class], @selector (visibleFrame)), imp_implementationWithBlock (^(NSScreen* screen) { NSRect f = screen.frame; f.size.height = usable; return f; }));
    juce::ScopedJuceInitialiser_GUI init; [NSApp setActivationPolicy: NSApplicationActivationPolicyProhibited];        // never takes the keyboard from the person at the desk
    if (argc < 2) return 2;
    juce::String which (argv[1]); if (which.trimCharactersAtEnd ("/").endsWith (".component")) { std::printf ("== %s\n", argv[1]); which = registerComponent (which); }
    const bool au = which.startsWith ("AudioUnit"); std::printf ("== %s\n", which.toRawUTF8());
    std::unique_ptr<juce::AudioPluginFormat> format; if (au) format = std::make_unique<juce::AudioUnitPluginFormat>(); else format = std::make_unique<juce::VST3PluginFormat>();
    juce::OwnedArray<juce::PluginDescription> types; format->findAllTypesForFile (types, which); if (types.isEmpty()) { std::printf ("no plug-in found\n"); return 2; }
    SizeLog sizes; const bool traceSizes = juce::SystemStats::getEnvironmentVariable ("MENEKSE_TRACE", {}).isNotEmpty(); Host h; juce::String error; h.plug = format->createInstanceFromDescription (*types[0], 48000.0, 256, error); if (h.plug == nullptr) { std::printf ("%s\n", error.toRawUTF8()); return 2; }
    h.plug->setPlayHead (&h.transport); h.plug->setPlayConfigDetails (0, 2, 48000, 256); h.plug->prepareToPlay (48000, 256);
    h.ed.reset (h.plug->createEditorIfNeeded()); if (traceSizes) h.ed->addComponentListener (&sizes); h.window = std::make_unique<juce::Component>(); h.window->setOpaque (true); h.window->setSize (h.ed->getWidth(), h.ed->getHeight()); h.window->addAndMakeVisible (*h.ed); h.window->setTopLeftPosition (-6000, 0);
    h.window->addToDesktop (juce::ComponentPeer::windowIgnoresKeyPresses); [[(NSView*) h.window->getPeer()->getNativeHandle() window] setAnimationBehavior: NSWindowAnimationBehaviorNone]; h.window->setVisible (true); pump (600);
    {   // the window stays off the screen, so "which window is at this point?" has to be answered here or JUCE ignores the click
        const NSInteger number = [[(NSView*) h.window->getPeer()->getNativeHandle() window] windowNumber];
        method_setImplementation (class_getClassMethod ([NSWindow class], @selector (windowNumberAtPoint:belowWindowWithWindowNumber:)), imp_implementationWithBlock (^(id, NSPoint, NSInteger) { return number; }));
    }
    const juce::String mode = "Play Mode", cut = "Cut Off Freq"; std::printf ("window %d x %d, mode %s, program %d of %d\n", h.ed->getWidth(), h.ed->getHeight(), h.text (mode).toRawUTF8(), h.plug->getCurrentProgram(), h.plug->getNumPrograms());
    if (argc > 3) for (auto* q : h.plug->getParameters()) std::printf ("   %s = %s\n", q->getName (60).toRawUTF8(), q->getCurrentValueAsText().toRawUTF8());

    // ---- EXT, the host is playing, sounds are changed under a running line
    auto sound = [&] { juce::String s; for (auto* n : { "Cut Off Freq", "Resonance", "Env Mod", "Decay", "Accent", "Drive" }) s << h.text (n) << "|"; return s; };
    auto samePart = [&] { return h.sent == h.back && h.sent.size() > 4 && h.sum / h.blocks > 0.005; };
    h.param (mode)->setValueNotifyingHost (0.f); pump (200); h.play (48); const auto ext = h.text (mode); h.clear();
    if (argc > 3) { h.trace = true; h.synthList(); h.row (12); std::printf ("   editor %d x %d\n", h.ed->getWidth(), h.ed->getHeight()); h.picture (juce::String (argv[2]) + "_row.png"); return 0; }
    h.synthList(); juce::StringArray sounds; juce::String lost;
    for (int i : { 3, 5, 7, 10, 12, 17, 20, 24 }) { h.row (i); h.play (40); sounds.addIfNotAlreadyThere (sound()); if (h.text (mode) != ext) { lost << i << ":" << h.text (mode) << " "; h.param (mode)->setValueNotifyingHost (0.f); } }
    check (sounds.size() == 8, "SYNTHESIS list: eight clicks give eight different sounds (" + juce::String (sounds.size()) + ")");
    check (lost.isEmpty(), "SYNTHESIS list: the play mode stays EXT after every click " + lost); check (samePart(), "the host's line plays on, note for note, and no pattern note is added (" + juce::String (h.sent.size()) + " in, " + juce::String (h.back.size()) + " out, level " + juce::String (h.sum / h.blocks, 3) + ")");
    const auto kept = sound(); h.ok(); pump (80); h.clear(); h.play (200); check (h.text (mode) == ext && sound() == kept && samePart(), "OK closes the list: still EXT, still the chosen sound, still the host's line");

    // ---- what a host may do by itself afterwards
    const int prog = h.plug->getCurrentProgram(); if (! au) { h.plug->setCurrentProgram (prog); pump (80); h.clear(); h.play (120); check (h.text (mode) == ext && sound() == kept && samePart(), "the host sends the program number it knows back: nothing is reloaded"); }     // in an AU this is the user choosing a factory preset
    juce::MemoryBlock saved; h.plug->getStateInformation (saved);
    {
        Host r; r.plug = format->createInstanceFromDescription (*types[0], 48000.0, 256, error); r.plug->setPlayHead (&r.transport); r.plug->setPlayConfigDetails (0, 2, 48000, 256); r.plug->prepareToPlay (48000, 256); r.plug->setStateInformation (saved.getData(), (int) saved.getSize()); pump (100);
        r.clear(); r.play (200); juce::String s; for (auto* n : { "Cut Off Freq", "Resonance", "Env Mod", "Decay", "Accent", "Drive" }) s << r.text (n) << "|"; check (r.text (mode) == ext && s == kept && r.sent == r.back, "the project is saved and opened again: EXT and the sound are back");
    }
    // ---- cancel
    h.synthList(); if (argc > 2) h.picture (juce::String (argv[2]) + "_list.png"); h.row (9); if (argc > 2) h.picture (juce::String (argv[2]) + "_row9.png"); const auto other = sound(); h.cancel(); pump (80); h.clear(); h.play (120); { const bool a = other != kept, b = sound() == kept, c = h.text (mode) == ext, d = samePart(); check (a && b && c && d, "CANCEL returns to the earlier sound, still EXT"); if (! (a && b && c && d)) std::printf ("   another sound before CANCEL %d, earlier sound back %d, EXT %d, same line %d (%d in, %d out, level %.3f)\n   kept  %s\n   other %s\n   now   %s\n", a, b, c, d, (int) h.sent.size(), (int) h.back.size(), h.sum / h.blocks, kept.toRawUTF8(), other.toRawUTF8(), sound().toRawUTF8()); }

    // ---- a scene is the whole instrument: the play mode and the patterns come with it
    const int before = h.plug->getCurrentProgram(); h.sceneList(); h.row (5); pump (100); const auto sceneMode = h.text (mode); h.clear(); h.play (200); int own = 0; for (int n : h.back) own += std::find (h.sent.begin(), h.sent.end(), n) == h.sent.end();
    check (sceneMode != ext && own > 4, "SCENE list: a scene brings its own play mode (" + sceneMode + ") and its own line"); const int during = h.plug->getCurrentProgram();
    h.cancel(); pump (150); const int after = h.plug->getCurrentProgram(); check (h.text (mode) == ext && sound() == kept, "CANCEL after a scene: EXT and the sound are back"); check (after == before, "... and the host is told the program number is back too (" + juce::String (before) + " > " + juce::String (during) + " > " + juce::String (after) + ")");
    if (! au) h.plug->setCurrentProgram (after); pump (80); check (h.text (mode) == ext && sound() == kept, "... so sending it back changes nothing");
    h.clear(); h.play (120); check (samePart(), "... and the host's line is the only one playing");
    h.ed = nullptr; h.window = nullptr; h.plug = nullptr; pump (50);
    std::printf ("%d failures\n", failures); return failures == 0 ? 0 : 1;
}
