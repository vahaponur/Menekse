// Dev tool: renders the knobs of every theme to a PNG.
#include <JuceHeader.h>
#include "UI/KnobRenderer.h"
int main (int, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    juce::Image img (juce::Image::ARGB, 1500, 1020, true); juce::Graphics g (img);
    for (int t = 0; t < th::numThemes; ++t)
    {
        th::themeIndex() = t; const float y = (float) t * 340.f;
        g.setColour (th::pal().body); g.fillRect (0.f, y, 1500.f, 340.f); g.setTiledImageFill (th::plateTexture(), 0, 0, 1.f); g.fillRect (0.f, y, 1500.f, 340.f);
        g.addTransform (juce::AffineTransform::scale (2.f));
        const float Y = y / 2;
        for (int i = 0; i < 7; ++i) { const float a = juce::degreesToRadians (-150.f + 50.f * (float) i); const juce::Point<float> c (55.f + 92.f * (float) i, Y + 55.f); knob::scale (g, c, 35.f); knob::draw (g, knob::Type::Knob, c, 60.f, a); th::caption (g, "RESONANCE", { c.x - 45.f, Y + 92.f, 90.f, 14.f }, 11.f); }
        knob::scale (g, { 75.f, Y + 130.f }, 30.f, 21, 5.f); knob::draw (g, knob::Type::Knob, { 75.f, Y + 130.f }, 54.f, 0.f);
        knob::draw (g, knob::Type::Selector, { 200.f, Y + 130.f }, 70.f, -0.85f); knob::draw (g, knob::Type::Selector, { 300.f, Y + 130.f }, 70.f, 0.f); knob::draw (g, knob::Type::Selector, { 400.f, Y + 130.f }, 70.f, 0.85f);
        for (int i = 0; i < 4; ++i) { const juce::Colour d[] { juce::Colour (0xffc79a3a), juce::Colour (0xff4b7fc4), juce::Colour (0xffc8545a), juce::Colour (0xff8f62d8) }; knob::draw (g, knob::Type::Trim, { 480.f + 34.f * (float) i, Y + 130.f }, 28.f, (float) i * 0.7f - 1.f, d[i]); }
        th::led (g, { 640.f, Y + 120.f, 8.f, 8.f }, true); th::led (g, { 660.f, Y + 120.f, 8.f, 8.f }, false); th::led (g, { 680.f, Y + 120.f, 8.f, 8.f }, true, th::pal().ledCyan);
        auto f = th::button (g, { 700.f, Y + 105.f, 38.f, 42.f }, th::pal().keyWhite, false); th::barLed (g, f.withSizeKeepingCentre (16.f, 4.f).withY (f.getY() + 7.f), true);
        g.addTransform (juce::AffineTransform::scale (0.5f));
    }
    juce::File f (argv[1]); f.deleteFile(); juce::FileOutputStream os (f); juce::PNGImageFormat().writeImageToStream (img, os);
    return 0;
}
