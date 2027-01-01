#pragma once
#include <JuceHeader.h>

// Colours of the faceplate. Purple in every theme: Violet (default), Lilac (light plate, dark print), Night (dark plate).
namespace th
{
struct Palette
{
    const char* name;
    juce::Colour body, bodyHi, bodyLo, grooveDark, grooveLight, print, printDim;
    juce::Colour collar, skirt, cap, mark, skirtMark;
    juce::Colour lcdFrame, lcd, lcdLo, lcdInk, lcdDim;
    juce::Colour gridOct, gridOctB, gridWhite, gridBlack, gridLine, head, headInk, noteSeq, noteArp, part;
    juce::Colour keyWhite, keyBlack, btnA, btnB, btnC, btnDark, tabOff, tabInk;
    juce::Colour ledRed, ledBlue, ledCyan, ledOff;
};
using C = juce::Colour;

inline const Palette& palette (int i)
{
    static const Palette p[] {
        { "Violet",
          C (0xff7447b6), C (0xff8152c6), C (0xff643aa2), C (0xff3b1c69), C (0xffa27edb), C (0xfffbf8ff), C (0xffd9c8f4),
          C (0xff9168d6), C (0xff7850bd), C (0xffc3b6da), C (0xff230c40), C (0xfffdfbff),
          C (0xff150a22), C (0xffcdbfe6), C (0xffb9a8d8), C (0xff1f0b38), C (0xff8a75b0),
          C (0xffd9b4d6), C (0xffc39cc3), C (0xffd5cbe8), C (0xffb3a5cf), C (0xff3a2456), C (0xff1d0c33), C (0xffd8caef), C (0xff6b0f4b), C (0xff213a86), C (0xffb92468),
          C (0xfff2edfa), C (0xff2f223f), C (0xffc39bff), C (0xfff08bc4), C (0xffe8457f), C (0xff3a2a52), C (0xff5a368f), C (0xffe6dbf8),
          C (0xffff3b5c), C (0xff5fa0ff), C (0xff4fe6ff), C (0xff3a1028) },
        { "Lilac",
          C (0xffcfc1e6), C (0xffddd1f0), C (0xffbcabd9), C (0xff8f7cb4), C (0xfff3ecff), C (0xff2a1250), C (0xff6b5596),
          C (0xffae98d6), C (0xff9c86c8), C (0xffd5cbe6), C (0xff2a1250), C (0xff2a1250),
          C (0xff1a0c2c), C (0xffbdb0d6), C (0xffa99ac8), C (0xff1f0b38), C (0xff7b679f),
          C (0xffcfa9cc), C (0xffb792b9), C (0xffcdc3df), C (0xffaa9cc6), C (0xff2f1c48), C (0xff1d0c33), C (0xffcabbe4), C (0xff6b0f4b), C (0xff213a86), C (0xffb92468),
          C (0xfffaf7ff), C (0xff3a2c4e), C (0xffb487ff), C (0xffec7cba), C (0xffe0396f), C (0xff4b3a66), C (0xffa593c6), C (0xff2a1250),
          C (0xffff3b5c), C (0xff3f86ff), C (0xff22c9ea), C (0xff4a1a34) },
        { "Night",
          C (0xff33254a), C (0xff3e2e59), C (0xff291d3d), C (0xff140c20), C (0xff58437c), C (0xffcdbcec), C (0xff8f7cb3),
          C (0xff644d8d), C (0xff4a3a6a), C (0xff9b8eb8), C (0xff120820), C (0xfff0e8ff),
          C (0xff08040e), C (0xff3b2f52), C (0xff2e2442), C (0xffd9c6ff), C (0xff7c6a9f),
          C (0xff3a2a4a), C (0xff31233f), C (0xff342a49), C (0xff281f3a), C (0xff6c5896), C (0xff0f0719), C (0xffb9a4e4), C (0xffd77bd0), C (0xff7ea0ff), C (0xffff4f9a),
          C (0xff8d80a6), C (0xff191022), C (0xff8a62c9), C (0xffb0578c), C (0xffad2f5c), C (0xff21172f), C (0xff241a35), C (0xff9c89c2),
          C (0xffff3b5c), C (0xff5fa0ff), C (0xff4fe6ff), C (0xff2c0d1e) } };
    return p[juce::jlimit (0, 2, i)];
}
inline constexpr int numThemes = 3;

// One theme for every open window of the plug-in, remembered in the user's settings.
inline int& themeIndex() { static int i = 0; return i; }
inline const Palette& pal() { return palette (themeIndex()); }

inline juce::Colour ink() { return pal().lcd.getPerceivedBrightness() > 0.4f ? pal().head : pal().lcdDim.brighter (0.15f); }      // fills and lines drawn on the LCD

// The panel is drawn for Helvetica. Arial and Liberation Sans have the same letter widths, so the texts also fit on Windows and Linux.
#if JUCE_MAC && ! MENEKSE_PORTABLE_FONTS
inline juce::Font print_ (float size)  { return juce::Font (juce::FontOptions ("Helvetica Neue", "Bold", size)); }
inline juce::Font text (float size)    { return juce::Font (juce::FontOptions ("Helvetica Neue", "Medium", size)); }
inline juce::Font narrow (float size)  { return juce::Font (juce::FontOptions ("Helvetica Neue", "Condensed Bold", size)); }
inline juce::Font logo (float size)    { return juce::Font (juce::FontOptions ("Avenir Next", "Heavy Italic", size)); }
#else
struct Sans { juce::String name; float width = 1.f; };
inline const Sans& sans()
{
    static const Sans s = []
    {
        const auto all = juce::Font::findAllTypefaceNames();
        for (const char* n : { "Arial", "Liberation Sans", "Arimo", "Nimbus Sans", "Helvetica" }) if (all.contains (n)) return Sans { n, 1.f };
        return Sans { juce::Font::getDefaultSansSerifFontName(), 0.87f };      // most likely DejaVu Sans, which runs wider
    }();
    return s;
}
inline juce::Font sansFont (const char* style, float size, float width = 1.f) { return juce::Font (juce::FontOptions (sans().name, style, size * 0.96f)).withHorizontalScale (sans().width * width); }
inline juce::Font print_ (float size)  { return sansFont ("Bold", size); }
inline juce::Font text (float size)    { return sansFont ("Regular", size); }
inline juce::Font narrow (float size)  { return sansFont ("Bold", size, 0.8f); }
inline juce::Font logo (float size)    { return sansFont ("Bold Italic", size); }
#endif

inline void caption (juce::Graphics& g, const juce::String& t, juce::Rectangle<float> r, float size = 11.f,
                     juce::Justification j = juce::Justification::centred, juce::Colour c = pal().print)
{
    g.setColour (c); g.setFont (print_ (size));
    g.drawText (t, r, j, false);
}

// ---- embossing: a groove cut into the plate, lit from above
inline void grooveH (juce::Graphics& g, float x1, float x2, float y)
{
    g.setColour (pal().grooveDark); g.fillRect (x1, y, x2 - x1, 1.6f);
    g.setColour (pal().grooveLight); g.fillRect (x1, y + 1.6f, x2 - x1, 1.2f);
}
inline void grooveV (juce::Graphics& g, float x, float y1, float y2)
{
    g.setColour (pal().grooveLight.withAlpha (0.8f)); g.fillRect (x - 1.2f, y1, 1.2f, y2 - y1);
    g.setColour (pal().grooveDark); g.fillRect (x, y1, 1.6f, y2 - y1);
    g.setColour (pal().grooveLight); g.fillRect (x + 1.6f, y1, 1.2f, y2 - y1);
}
inline void raised (juce::Graphics& g, juce::Rectangle<float> r, float corner = 2.f)        // a plate standing proud of the panel
{
    g.setColour (juce::Colours::black.withAlpha (0.28f)); g.fillRoundedRectangle (r.translated (0.f, 2.f).expanded (1.f), corner + 1.f);
    g.setGradientFill (juce::ColourGradient (pal().bodyHi, r.getX(), r.getY(), pal().body, r.getX(), r.getBottom(), false)); g.fillRoundedRectangle (r, corner);
    g.setColour (pal().grooveLight.withAlpha (0.9f)); g.fillRect (r.getX() + corner, r.getY(), r.getWidth() - 2 * corner, 1.2f); g.fillRect (r.getX(), r.getY() + corner, 1.2f, r.getHeight() - 2 * corner);
    g.setColour (pal().grooveDark); g.fillRect (r.getX() + corner, r.getBottom() - 1.4f, r.getWidth() - 2 * corner, 1.4f); g.fillRect (r.getRight() - 1.4f, r.getY() + corner, 1.4f, r.getHeight() - 2 * corner);
}

// round LED in a bezel
inline void led (juce::Graphics& g, juce::Rectangle<float> r, bool on, juce::Colour c = pal().ledRed)
{
    if (on) { g.setGradientFill (juce::ColourGradient (c.withAlpha (0.55f), r.getCentreX(), r.getCentreY(), c.withAlpha (0.f), r.getCentreX() + r.getWidth() * 1.3f, r.getCentreY(), true)); g.fillEllipse (r.expanded (r.getWidth() * 0.8f)); }
    g.setColour (juce::Colour (0xff12081c)); g.fillEllipse (r.expanded (1.4f));
    g.setGradientFill (on ? juce::ColourGradient (c.interpolatedWith (juce::Colours::white, 0.45f), r.getCentreX() - r.getWidth() * 0.15f, r.getY() + r.getHeight() * 0.25f, c, r.getCentreX(), r.getBottom(), true)
                          : juce::ColourGradient (pal().ledOff.brighter (0.35f), r.getCentreX(), r.getY(), pal().ledOff, r.getCentreX(), r.getBottom(), false));
    g.fillEllipse (r);
    g.setColour (juce::Colours::white.withAlpha (on ? 0.7f : 0.22f)); g.fillEllipse (r.getX() + r.getWidth() * 0.25f, r.getY() + r.getHeight() * 0.14f, r.getWidth() * 0.35f, r.getHeight() * 0.25f);
}
// flat LED window in a button
inline void barLed (juce::Graphics& g, juce::Rectangle<float> r, bool on, juce::Colour c = pal().ledRed)
{
    g.setColour (juce::Colour (0xff1c0712)); g.fillRect (r.expanded (0.8f));
    g.setColour (on ? c : pal().ledOff); g.fillRect (r);
    if (on)
    {
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.9f), r.getCentreX(), r.getCentreY(), c.withAlpha (0.f), r.getCentreX() + r.getWidth() * 0.35f, r.getCentreY(), true)); g.fillRect (r);
        g.setGradientFill (juce::ColourGradient (c.withAlpha (0.35f), r.getCentreX(), r.getCentreY(), c.withAlpha (0.f), r.getCentreX() + r.getWidth(), r.getCentreY(), true)); g.fillEllipse (r.withSizeKeepingCentre (r.getWidth() * 2.f, r.getWidth() * 1.3f));
    }
}

// liquid crystal behind a thick bezel
inline void lcdBox (juce::Graphics& g, juce::Rectangle<float> r, float bezel = 4.f)
{
    const auto& p = pal();
    g.setColour (p.grooveLight.withAlpha (0.55f)); g.fillRoundedRectangle (r.translated (0.f, 1.3f), 3.5f);
    g.setColour (p.lcdFrame); g.fillRoundedRectangle (r, 3.f);
    auto in = r.reduced (bezel);
    g.setGradientFill (juce::ColourGradient (p.lcdLo, in.getX(), in.getY(), p.lcd, in.getX(), in.getY() + juce::jmin (in.getHeight(), 26.f), false)); g.fillRoundedRectangle (in, 1.5f);
    g.setColour (juce::Colours::black.withAlpha (0.20f)); g.fillRect (in.getX(), in.getY(), in.getWidth(), 1.6f); g.fillRect (in.getX(), in.getY(), 1.4f, in.getHeight());
}

// push button: black well, moulded cap with a lit top edge
inline juce::Rectangle<float> button (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, bool down)
{
    g.setColour (juce::Colours::black.withAlpha (0.25f)); g.fillRoundedRectangle (r.translated (0.f, 2.f), 3.5f);
    g.setColour (juce::Colour (0xff120819)); g.fillRoundedRectangle (r, 3.f);
    auto f = r.reduced (2.4f); if (down) f = f.translated (0.f, 0.8f);
    const auto top = down ? c.darker (0.18f) : c.brighter (0.16f), bot = down ? c.darker (0.05f) : c.darker (0.16f);
    g.setGradientFill (juce::ColourGradient (top, f.getX(), f.getY(), bot, f.getX(), f.getBottom(), false)); g.fillRoundedRectangle (f, 2.f);
    g.setColour (juce::Colours::white.withAlpha (down ? 0.06f : 0.38f)); g.fillRect (f.getX() + 1.5f, f.getY() + 0.5f, f.getWidth() - 3.f, 1.1f);
    g.setColour (juce::Colours::white.withAlpha (down ? 0.03f : 0.14f)); g.fillRect (f.getX() + 0.5f, f.getY() + 1.5f, 1.f, f.getHeight() - 3.f);
    g.setColour (juce::Colours::black.withAlpha (0.20f)); g.fillRect (f.getX() + 1.5f, f.getBottom() - 1.5f, f.getWidth() - 3.f, 1.4f);
    return f;
}
inline juce::Colour inkOn (juce::Colour c) { return c.getPerceivedBrightness() > 0.52f ? juce::Colour (0xff1f0b38) : juce::Colour (0xfff6f0ff); }

// the plate itself: fine-grained powder coat, rendered once per size and theme
inline const juce::Image& plateTexture()
{
    static juce::Image img;
    if (img.isNull())
    {
        img = juce::Image (juce::Image::ARGB, 256, 256, true); juce::Random r (5);
        juce::Image::BitmapData d (img, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < 256; ++y) for (int x = 0; x < 256; ++x) { const float v = r.nextFloat(); d.setPixelColour (x, y, (v > 0.5f ? juce::Colours::white : juce::Colours::black).withAlpha (std::abs (v - 0.5f) * 0.075f)); }
    }
    return img;
}
}
