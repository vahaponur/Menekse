#pragma once
#include <JuceHeader.h>
#include "Theme.h"

// Knobs drawn as lit metal instead of flat vectors. Every pixel gets a surface normal from a small height model -
// collar, black groove, sloping skirt, knurled cap with a chamfer and a cut pointer - and is shaded by one light above the
// panel. The cap turns, the light does not, so the chamfer flashes when it points up and goes dark when it points down.
namespace knob
{
enum class Type { Knob, Selector, Trim };

struct V3 { float x, y, z; };
inline V3 norm (V3 a) { const float l = 1.f / std::sqrt (a.x * a.x + a.y * a.y + a.z * a.z); return { a.x * l, a.y * l, a.z * l }; }
inline float dot (V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float smooth (float a, float b, float x) { const float t = juce::jlimit (0.f, 1.f, (x - a) / (b - a)); return t * t * (3.f - 2.f * t); }

struct RGB { float r = 0, g = 0, b = 0; };
inline RGB rgb (juce::Colour c) { return { c.getFloatRed(), c.getFloatGreen(), c.getFloatBlue() }; }
inline RGB mix (RGB a, RGB b, float t) { return { a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t }; }

inline RGB lit (RGB base, V3 n, float gloss, float specAmt, float ao = 1.f)
{
    static const V3 L = norm ({ -0.34f, -0.72f, 0.72f }), H = norm ({ -0.34f, -0.72f, 1.72f }), F = norm ({ 0.5f, 0.55f, 0.65f });
    n = norm (n);
    const float d = juce::jmax (0.f, dot (n, L)), f = juce::jmax (0.f, dot (n, F)), s = std::pow (juce::jmax (0.f, dot (n, H)), gloss) * specAmt;
    const float k = (0.30f + 0.98f * d + 0.12f * f) * ao;
    return { base.r * k + s * 0.95f, base.g * k + s * 0.90f, base.b * k + s };
}

// colour of the point (x, y); knob radius = 1, y down. ang = pointer angle, 0 = up, clockwise. Returns alpha.
inline float shadeKnob (float x, float y, float ang, const th::Palette& pal, RGB& out, float px)
{
    const float r = std::sqrt (x * x + y * y);
    const float sa = std::sin (ang), ca = std::cos (ang);
    const float u = x * ca + y * sa, v = x * sa - y * ca;           // u across, v towards the pointer
    const V3 rad { r > 1e-4f ? x / r : 0.f, r > 1e-4f ? y / r : 0.f, 0.f };
    const float aa = px * 0.9f;

    // teeth of the cap
    const float th = std::atan2 (u, v);
    const int teeth = 30;
    const float ph = th * (float) teeth / juce::MathConstants<float>::twoPi;
    const float fr = ph - std::floor (ph);                           // 0..1 inside one tooth
    const float tri = 1.f - std::abs (fr * 2.f - 1.f);               // 0 in the gap, 1 on the ridge
    const float capR = 0.505f + 0.045f * smooth (0.05f, 0.75f, tri);
    const float flat = 0.445f;

    RGB c; float alpha = 1.f;
    if (r < capR + aa)
    {
        // ---- cap
        RGB cc;
        const RGB base = rgb (pal.cap);
        if (r > flat)
        {
            // side of the cap between the teeth: normal leans outwards and sideways along the tooth
            const float side = (fr < 0.5f ? -1.f : 1.f) * 0.75f;
            const float cosT = std::cos (th + ang), sinT = std::sin (th + ang);        // tangent in panel space
            V3 n { rad.x * 0.75f + cosT * side * 0.8f, rad.y * 0.75f + sinT * side * 0.8f, 0.75f };
            const float depth = smooth (flat, capR, r);
            cc = lit (base, n, 18.f, 0.25f, (0.62f + 0.38f * tri) * (1.f - 0.28f * depth));
        }
        else
        {
            // top face: turned metal (light streaks that stay with the light), slightly domed rim
            V3 n { rad.x * 0.10f * smooth (0.30f, flat, r), rad.y * 0.10f * smooth (0.30f, flat, r), 1.f };
            const float a = std::atan2 (y, x);
            const float streak = std::pow (std::abs (std::cos (a + 1.05f)), 10.f) * smooth (0.02f, 0.2f, r);
            const float grain = std::sin (r * 260.f + 3.f * std::sin (a * 7.f)) * 0.012f;
            cc = lit (base, n, 30.f, 0.10f, 1.f + grain);
            cc = mix (cc, { 1.f, 0.99f, 1.f }, streak * 0.55f);
            cc = mix (cc, { base.r * 0.72f, base.g * 0.70f, base.b * 0.76f }, std::pow (std::abs (std::sin (a + 1.05f)), 6.f) * smooth (0.02f, 0.25f, r) * 0.45f);
            const float rim = smooth (flat - 0.035f, flat, r);
            cc = mix (cc, lit (base, { rad.x * 0.8f, rad.y * 0.8f, 0.8f }, 20.f, 0.35f), rim);
        }
        // chamfer towards the pointer
        const float edge = 0.215f;
        if (v > edge - aa)
        {
            V3 n { sa * 0.80f, -ca * 0.80f, 0.80f };
            RGB f = lit (base, n, 9.f, 0.42f, r > flat ? 0.72f + 0.28f * tri : 1.f);
            cc = mix (cc, f, smooth (edge - aa, edge + aa, v));
            const float line = 1.f - smooth (0.f, 0.022f + aa, std::abs (v - edge));                // the ridge where the two faces meet
            cc = mix (cc, lit (base, { -sa * 0.3f, ca * 0.3f, 1.f }, 8.f, 0.7f), line * 0.65f);
        }
        // pointer: a slot cut through the chamfer, filled with paint
        const float half = 0.047f;
        if (v > 0.11f && std::abs (u) < half + 0.035f)
        {
            const float in = (1.f - smooth (half - aa, half + aa, std::abs (u))) * smooth (0.11f, 0.11f + 2.f * aa + 0.01f, v);
            const float lip = (1.f - smooth (half + 0.005f, half + 0.032f, std::abs (u))) * smooth (0.11f, 0.15f, v) * (1.f - in);
            cc = mix (cc, lit (base, { ca * (u > 0 ? -1.f : 1.f), sa * (u > 0 ? -1.f : 1.f), 0.6f }, 10.f, 0.3f), lip * 0.8f);
            cc = mix (cc, rgb (pal.mark), in);
        }
        c = cc;
        const float cover = 1.f - smooth (capR - aa, capR + aa, r);
        if (cover < 1.f) { RGB under = lit (rgb (pal.skirt), { rad.x * 0.55f, rad.y * 0.55f, 0.84f }, 14.f, 0.12f, 0.45f); c = mix (under, cc, cover); }
    }
    else if (r < 0.80f)
    {
        // ---- skirt, with the shadow the cap throws on it
        const float sx = x - 0.055f, sy = y - 0.150f;
        const float shadow = 1.f - 0.52f * (1.f - smooth (0.44f, 0.70f, std::sqrt (sx * sx + sy * sy)));
        const float ao = 0.60f + 0.40f * smooth (0.52f, 0.66f, r);
        V3 n { rad.x * 0.62f, rad.y * 0.62f, 0.78f };
        c = lit (rgb (pal.skirt), n, 10.f, 0.20f, shadow * ao * 1.12f);
        const float w = 0.032f;                                                               // pointer line carried on across the skirt
        if (v > 0.5f && std::abs (u) < w + aa) c = mix (c, lit (rgb (pal.skirtMark), { rad.x * 0.3f, rad.y * 0.3f, 0.95f }, 10.f, 0.f, 0.80f + 0.20f * shadow), (1.f - smooth (w - aa, w + aa, std::abs (u))) * smooth (0.575f, 0.60f, r));
    }
    else if (r < 0.865f) { const float up = smooth (0.80f, 0.865f, r); c = lit ({ 0.055f, 0.03f, 0.085f }, { -rad.x, -rad.y, 1.f }, 6.f, 0.10f * up); }
    else
    {
        // ---- collar: a half-round ring
        const float t = juce::jlimit (-1.f, 1.f, (r - 0.932f) / 0.068f);
        c = lit (rgb (pal.collar), { rad.x * t * 0.95f, rad.y * t * 0.95f, std::sqrt (juce::jmax (0.05f, 1.f - t * t * 0.9f)) }, 22.f, 0.55f);
        const float blend = smooth (0.865f, 0.865f + 2.f * aa, r);
        c = mix ({ 0.05f, 0.03f, 0.08f }, c, blend);
        alpha = 1.f - smooth (1.f - aa, 1.f + aa, r);
    }
    // seams between the rings
    if (r >= capR + aa && r < 0.80f + aa && r > 0.80f - 2.f * aa) c = mix (c, { 0.05f, 0.03f, 0.08f }, smooth (0.80f - 2.f * aa, 0.80f, r));
    out = c;
    return alpha;
}

// the PLAY MODE selector: a round base with a tall bar across it
inline float shadeSelector (float x, float y, float ang, const th::Palette& pal, RGB& out, float px)
{
    const float r = std::sqrt (x * x + y * y), sa = std::sin (ang), ca = std::cos (ang);
    const float u = x * ca + y * sa, v = x * sa - y * ca;
    const V3 rad { r > 1e-4f ? x / r : 0.f, r > 1e-4f ? y / r : 0.f, 0.f };
    const float aa = px * 0.9f; RGB c; float alpha = 1.f;
    const float half = 0.275f, top = 0.225f, endR = 0.86f;
    const RGB base = rgb (pal.cap);
    if (std::abs (u) < half && r < endR)
    {
        const V3 across { ca, sa, 0.f }, along { sa, -ca, 0.f };
        V3 n { 0.f, 0.f, 1.f };
        if (std::abs (u) > top) { const float s = u > 0 ? 1.f : -1.f; n = { across.x * s * 1.3f, across.y * s * 1.3f, 0.6f }; }
        else if (v > 0.56f) n = { along.x * 0.85f, along.y * 0.85f, 0.75f };
        else if (v < -0.70f) n = { -along.x * 0.9f, -along.y * 0.9f, 0.7f };
        const float streak = std::pow (std::abs (std::cos (std::atan2 (y, x) + 1.05f)), 8.f);
        c = lit (base, n, 12.f, 0.30f);
        if (std::abs (u) <= top && v <= 0.56f && v >= -0.70f) { c = mix (c, { base.r * 0.80f, base.g * 0.78f, base.b * 0.84f }, 0.35f * (1.f - streak)); c = mix (c, { 1.f, 1.f, 1.f }, streak * 0.35f); }
        const float e1 = 1.f - smooth (0.f, 0.02f + aa, std::abs (std::abs (u) - top)), e2 = (1.f - smooth (0.f, 0.02f + aa, std::abs (v - 0.56f))) * (std::abs (u) < top ? 1.f : 0.f);
        c = mix (c, { 1.f, 1.f, 1.f }, juce::jmax (e1 * 0.28f, e2 * 0.45f));
        const float w = 0.040f;
        if (v > 0.22f && std::abs (u) < w + 0.02f) c = mix (c, rgb (pal.mark), (1.f - smooth (w - aa, w + aa, std::abs (u))) * smooth (0.22f, 0.25f, v));
    }
    else if (r < 0.88f)
    {
        const float du = std::abs (u - (0.06f * ca + 0.15f * sa)) ;                          // shadow of the bar falls down-right
        const float shadow = 1.f - 0.55f * (1.f - smooth (half - 0.02f, half + 0.20f, du)) * (1.f - smooth (0.75f, 0.95f, r));
        c = lit (rgb (pal.skirt), { rad.x * r * 0.75f, rad.y * r * 0.75f, 0.75f }, 9.f, 0.28f, shadow * (0.72f + 0.28f * smooth (half, half + 0.14f, std::abs (u))));
    }
    else if (r < 0.945f) c = lit ({ 0.055f, 0.03f, 0.085f }, { -rad.x, -rad.y, 1.f }, 6.f, 0.08f);
    else
    {
        const float t = juce::jlimit (-1.f, 1.f, (r - 0.972f) / 0.028f);
        c = lit (rgb (pal.collar), { rad.x * t, rad.y * t, 0.5f }, 20.f, 0.5f);
        alpha = 1.f - smooth (1.f - aa, 1.f + aa, r);
    }
    out = c; return alpha;
}

// service trim pot: black square case, coloured disc with an arrow slot
inline float shadeTrim (float x, float y, float ang, juce::Colour disc, RGB& out, float px)
{
    const float ax = std::abs (x), ay = std::abs (y), box = juce::jmax (ax, ay), r = std::sqrt (x * x + y * y), aa = px * 0.9f;
    const float sa = std::sin (ang), ca = std::cos (ang), u = x * ca + y * sa, v = x * sa - y * ca;
    const V3 rad { r > 1e-4f ? x / r : 0.f, r > 1e-4f ? y / r : 0.f, 0.f };
    RGB c = lit ({ 0.17f, 0.15f, 0.20f }, box > 0.90f ? V3 { ax > ay ? (x > 0 ? 1.f : -1.f) : 0.f, ax > ay ? 0.f : (y > 0 ? 1.f : -1.f), 0.8f } : V3 { 0, 0, 1 }, 10.f, 0.15f);
    const float cx = ax - 0.78f, cy = ay - 0.78f, cr = std::sqrt (cx * cx + cy * cy);
    if (cr < 0.11f) c = lit ({ 0.55f, 0.50f, 0.52f }, { cx * 5.f * (x > 0 ? 1.f : -1.f), cy * 5.f * (y > 0 ? 1.f : -1.f), 0.8f }, 10.f, 0.5f);
    if (r < 0.80f)
    {
        const RGB base = rgb (disc);
        V3 n = r > 0.68f ? V3 { rad.x, rad.y, 0.7f } : V3 { 0, 0, 1 };
        RGB d = lit (base, n, 12.f, 0.35f);
        // arrow
        const bool shaft = std::abs (u) < 0.11f && v > -0.50f && v < 0.30f, tip = v >= 0.16f && v < 0.56f && std::abs (u) < (0.56f - v) * 0.85f;
        if (shaft || tip) d = lit ({ base.r * 0.28f, base.g * 0.28f, base.b * 0.28f }, { u > 0 ? -0.5f : 0.5f, -0.4f, 1.f }, 8.f, 0.10f);
        c = mix (c, d, 1.f - smooth (0.80f - aa, 0.80f + aa, r));
    }
    out = c;
    return 1.f - smooth (1.f - aa, 1.f + aa, box);
}

// renders (or fetches) the picture of a knob; `size` = diameter in physical pixels. The image is 1.5 x as large to hold the shadow.
inline juce::Image image (Type type, int size, float ang, juce::Colour disc = {})
{
    const int frame = (int) std::lround (ang * 57.29578f / 1.5f);              // 1.5 degree steps
    struct Key { int a, b, c, d; juce::uint32 e; bool operator< (const Key& o) const { return std::tie (a, b, c, d, e) < std::tie (o.a, o.b, o.c, o.d, o.e); } };
    static std::map<Key, juce::Image> cache;
    const Key key { (int) type, size, frame, th::themeIndex(), disc.getARGB() };
    if (auto it = cache.find (key); it != cache.end()) return it->second;
    if (cache.size() > 1200) cache.clear();

    const float a = (float) frame * 1.5f / 57.29578f, R = (float) size * 0.5f;
    const int full = (int) std::ceil ((float) size * 1.5f);
    const float mid = (float) full * 0.5f, px = 1.f / R;
    const auto& pal = th::pal();
    juce::Image img (juce::Image::ARGB, full, full, true);
    juce::Image::BitmapData data (img, juce::Image::BitmapData::writeOnly);
    const int ss = size < 150 ? 2 : 1;
    for (int y = 0; y < full; ++y)
        for (int x = 0; x < full; ++x)
        {
            float sr = 0, sg = 0, sb = 0, sA = 0;
            for (int j = 0; j < ss; ++j) for (int i = 0; i < ss; ++i)
            {
                const float fx = ((float) x + ((float) i + 0.5f) / (float) ss - mid) * px, fy = ((float) y + ((float) j + 0.5f) / (float) ss - mid) * px;
                RGB c; float al = 0.f;
                if (fx * fx + fy * fy < 2.3f)
                    al = type == Type::Knob ? shadeKnob (fx, fy, a, pal, c, px / (float) ss) : (type == Type::Selector ? shadeSelector (fx, fy, a, pal, c, px / (float) ss) : shadeTrim (fx, fy, a, disc, c, px / (float) ss));
                // shadow on the panel: a tight contact shadow plus a long soft one
                const float s1 = std::sqrt ((fx - 0.02f) * (fx - 0.02f) + (fy - 0.06f) * (fy - 0.06f)), s2 = std::sqrt ((fx - 0.05f) * (fx - 0.05f) + (fy - 0.20f) * (fy - 0.20f));
                const float sh = type == Type::Trim ? 0.f : juce::jmax (0.55f * (1.f - smooth (0.96f, 1.10f, s1)), 0.38f * (1.f - smooth (0.78f, 1.28f, s2)));
                const float oa = al + sh * (1.f - al);
                sr += c.r * al; sg += c.g * al; sb += c.b * al; sA += oa;
            }
            const float k = 1.f / (float) (ss * ss);
            auto q = [k] (float v) { return (juce::uint8) juce::jlimit (0, 255, (int) std::lround (v * k * 255.f)); };
            const juce::uint8 A = q (sA);
            juce::PixelARGB p (A, juce::jmin (A, q (sr)), juce::jmin (A, q (sg)), juce::jmin (A, q (sb)));    // premultiplied
            *(juce::PixelARGB*) data.getPixelPointer (x, y) = p;
        }
    cache[key] = img;
    return img;
}

inline void draw (juce::Graphics& g, Type type, juce::Point<float> centre, float diameter, float ang, juce::Colour disc = {})
{
    const float scale = juce::jlimit (0.5f, 4.f, g.getInternalContext().getPhysicalPixelScaleFactor());
    const int px = juce::jmax (8, juce::roundToInt (diameter * scale));
    const auto img = image (type, px, ang, disc);
    const float w = (float) img.getWidth() * diameter / (float) px;
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.setOpacity (1.f);
    g.drawImage (img, juce::Rectangle<float> (w, w).withCentre (centre));
}

// printed scale around a knob: eleven marks, the middle one heavy
inline void scale (juce::Graphics& g, juce::Point<float> c, float radius, int marks = 11, float len = 6.f)
{
    g.setColour (th::pal().print);
    for (int i = 0; i < marks; ++i)
    {
        const float a = juce::degreesToRadians (-150.f + 300.f * (float) i / (float) (marks - 1));
        const bool mid = i == marks / 2, minor = marks > 11 && (i & 1);
        const float r1 = radius, r2 = radius + (mid ? len + 1.5f : (minor ? len * 0.55f : len));
        g.drawLine (c.x + std::sin (a) * r1, c.y - std::cos (a) * r1, c.x + std::sin (a) * r2, c.y - std::cos (a) * r2, mid ? 3.4f : (minor ? 1.2f : 1.7f));
    }
}
}
