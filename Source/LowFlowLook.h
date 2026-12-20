#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "BinaryData.h"

// LOWFLOW's look: the LOWROLL family (black candy paint, fine chrome trim, a single pinstripe, mono titles
// with an accent dash, Yellowtail script) in LOWFLOW's ember. Its own lowrider cues are hydraulic, because
// LOWFLOW is the pump under the car: a pump piston that moves with the sidechain, braided steel lines
// carrying the signal between effects, a pressure gauge for the output, a switch-box plate for the toggles,
// and chain-link steering-wheel rims on the knobs. Kept subtle: they read as hardware first.
namespace lf
{
    const juce::Colour black     { 0xff09090a };
    const juce::Colour panel     { 0xff121315 };
    const juce::Colour ember     { 0xfffd491c };
    const juce::Colour emberHot  { 0xffff7a3c };
    const juce::Colour emberDeep { 0xff8a2410 };
    const juce::Colour cream     { 0xfff2ead2 };
    const juce::Colour text      { 0xffe9eaee };
    const juce::Colour dim       { 0xff8b8f99 };
    const juce::Colour faint     { 0xff4a4d55 };
    const juce::Colour chromeHi  { 0xfff6f7fa };
    const juce::Colour chromeMid { 0xffa9adb6 };
    const juce::Colour chromeLo  { 0xff42454c };

    inline juce::Font mono (float size, bool bold = false, float spacing = 0.14f)
    {
        return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), size, bold ? juce::Font::bold : juce::Font::plain))
                   .withExtraKerningFactor (spacing);
    }
    inline juce::Font sans (float size, bool bold = false)
    {
        return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
    }
    inline juce::Font script (float size)
    {
        static juce::Typeface::Ptr tf = juce::Typeface::createSystemTypefaceFor (BinaryData::YellowtailRegular_ttf, BinaryData::YellowtailRegular_ttfSize);
        return juce::Font (juce::FontOptions (tf).withHeight (size));
    }

    inline juce::ColourGradient chrome (juce::Rectangle<float> r, bool vertical = true)
    {
        juce::ColourGradient g (chromeHi, r.getX(), r.getY(), chromeLo, vertical ? r.getX() : r.getRight(), vertical ? r.getBottom() : r.getY(), false);
        g.addColour (0.42, chromeMid);
        g.addColour (0.5, chromeLo);
        g.addColour (0.58, chromeMid.brighter (0.35f));
        g.addColour (0.85, chromeHi.darker (0.15f));
        return g;
    }

    // Black candy with a faint ember flake and the brand halftone rising from the bottom; made once
    inline juce::Image makePaint (int w, int h)
    {
        juce::Image img (juce::Image::RGB, w, h, false);
        juce::Graphics g (img);
        juce::ColourGradient base (juce::Colour (0xff17161a), w * 0.5f, h * 0.30f, juce::Colour (0xff060607), 0.0f, (float) h * 1.1f, true);
        g.setGradientFill (base);
        g.fillAll();
        juce::ColourGradient warm (ember.withAlpha (0.035f), w * 0.5f, (float) h * 0.05f, ember.withAlpha (0.0f), w * 0.5f, (float) h * 0.5f, false);
        g.setGradientFill (warm);
        g.fillRect (0, 0, w, h);
        juce::Random rng (1979);
        for (int i = 0; i < w * h / 300; ++i)
        {
            const float x = rng.nextFloat() * w, y = rng.nextFloat() * h, b = rng.nextFloat();
            g.setColour ((b > 0.94f ? juce::Colours::white : ember).withAlpha (0.025f + 0.09f * b * b));
            g.fillRect (x, y, 1.0f, 1.0f);
        }
        for (float y = h * 0.6f; y < h; y += 9.0f)
        {
            const float t = (y - h * 0.6f) / (h * 0.4f), r = 0.5f + 1.0f * t;
            for (float x = 4.5f; x < w; x += 9.0f)
            {
                const float cx = std::abs (x - w * 0.5f) / (w * 0.5f);
                g.setColour (ember.withAlpha (0.07f * t * (1.0f - 0.6f * cx)));
                g.fillEllipse (x - r, y - r, r * 2, r * 2);
            }
        }
        return img;
    }

    inline void drawChromeFrame (juce::Graphics& g, juce::Rectangle<float> r, float radius, float thickness)
    {
        juce::Path ring;
        ring.addRoundedRectangle (r, radius);
        ring.addRoundedRectangle (r.reduced (thickness), juce::jmax (0.0f, radius - thickness));
        ring.setUsingNonZeroWinding (false);
        g.setGradientFill (chrome (r));
        g.fillPath (ring);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.drawRoundedRectangle (r.reduced (thickness), juce::jmax (0.0f, radius - thickness), 1.0f);
    }

    // Panel: the LOWROLL family panel, ember dash
    inline void drawPanel (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title, const juce::String& sub = {})
    {
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillRoundedRectangle (r.translated (0, 5), 14);
        g.setColour (panel.withAlpha (0.88f));
        g.fillRoundedRectangle (r, 14);
        drawChromeFrame (g, r, 14, 1.6f);
        g.setColour (cream.withAlpha (0.09f));
        g.drawRoundedRectangle (r.reduced (6.0f), 10, 0.8f);
        if (title.isNotEmpty())
        {
            g.setColour (ember);
            g.fillRoundedRectangle (r.getX() + 22, r.getY() + 22, 14, 3, 1.5f);
            g.setColour (text);
            g.setFont (mono (14.0f, true, 0.28f));
            g.drawText (title.toUpperCase(), (int) r.getX() + 44, (int) r.getY() + 12, 300, 22, juce::Justification::centredLeft);
            if (sub.isNotEmpty())
            {
                const float tw = juce::GlyphArrangement::getStringWidth (mono (14.0f, true, 0.28f), title.toUpperCase());
                g.setColour (dim);
                g.setFont (mono (10.0f, false, 0.2f));
                g.drawText (sub, (int) (r.getX() + 58 + tw), (int) r.getY() + 12, 520, 22, juce::Justification::centredLeft);
            }
        }
    }

    // Chain-link steering-wheel rim knob. The ember arc is the value; the pointer is the ember mark on the cap.
    inline void drawChainKnob (juce::Graphics& g, juce::Rectangle<float> area, float pos, bool enabled = true, juce::Colour accent = ember)
    {
        const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
        const auto c = area.getCentre();
        const float a0 = juce::MathConstants<float>::pi * 1.25f, a1 = juce::MathConstants<float>::pi * 2.75f;
        const float ang = a0 + pos * (a1 - a0);
        juce::Path track; track.addCentredArc (c.x, c.y, r - 2.5f, r - 2.5f, 0, a0, a1, true);
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.strokePath (track, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        juce::Path val; val.addCentredArc (c.x, c.y, r - 2.5f, r - 2.5f, 0, a0, ang, true);
        g.setColour (accent.withAlpha (0.28f));
        g.strokePath (val, juce::PathStrokeType (8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (enabled ? accent : dim);
        g.strokePath (val, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // rim of chain links (drawn small enough to read as a knurled ring until you look closely)
        const float rr = r - 9.0f;
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillEllipse (c.x - rr, c.y - rr + 3, rr * 2, rr * 2);
        g.setColour (juce::Colour (0xff141416));
        g.fillEllipse (c.x - rr, c.y - rr, rr * 2, rr * 2);
        const int links = juce::jlimit (10, 22, (int) (rr * 0.62f));
        const float linkR = rr - 3.2f;
        for (int i = 0; i < links; ++i)
        {
            const float t = juce::MathConstants<float>::twoPi * ((float) i + 0.5f) / (float) links;
            const float lx = c.x + std::cos (t) * linkR, ly = c.y + std::sin (t) * linkR;
            const float len = juce::MathConstants<float>::twoPi * linkR / (float) links * 0.95f;
            juce::Path link;
            if (i % 2 == 0) link.addRoundedRectangle (-len * 0.55f, -2.6f, len * 1.1f, 5.2f, 2.6f);
            else            link.addRoundedRectangle (-len * 0.5f, -1.2f, len, 2.4f, 1.2f);
            link.applyTransform (juce::AffineTransform::rotation (t + juce::MathConstants<float>::halfPi).translated (lx, ly));
            g.setGradientFill (chrome ({ lx - 4, ly - 4, 8, 8 }, (i % 4) < 2));
            if (i % 2 == 0) g.strokePath (link, juce::PathStrokeType (1.5f));
            else            g.fillPath (link);
        }
        // cap
        const float cap = rr * 0.66f;
        juce::ColourGradient face (juce::Colour (0xff2a2b30), c.x, c.y - cap, juce::Colour (0xff0d0d0f), c.x, c.y + cap, false);
        g.setGradientFill (face);
        g.fillEllipse (c.x - cap, c.y - cap, cap * 2, cap * 2);
        g.setGradientFill (chrome ({ c.x - cap, c.y - cap, cap * 2, cap * 2 }));
        g.drawEllipse (c.x - cap, c.y - cap, cap * 2, cap * 2, 1.4f);
        const float hub = cap * 0.34f;
        g.setGradientFill (chrome ({ c.x - hub, c.y - hub, hub * 2, hub * 2 }));
        g.fillEllipse (c.x - hub, c.y - hub, hub * 2, hub * 2);
        const float px = std::sin (ang), py = -std::cos (ang);
        g.setColour (enabled ? accent : dim);
        g.drawLine (c.x + px * cap * 0.45f, c.y + py * cap * 0.45f, c.x + px * cap * 0.92f, c.y + py * cap * 0.92f, 2.6f);
    }

    // Switch-box bat toggle (shared with LOWROLL), ember LED
    inline void drawToggle (juce::Graphics& g, juce::Rectangle<float> r, bool on)
    {
        auto plate = r.withSizeKeepingCentre (juce::jmin (r.getWidth(), 30.0f), r.getHeight());
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillRoundedRectangle (plate.translated (0, 2), 6);
        g.setGradientFill (chrome (plate));
        g.fillRoundedRectangle (plate, 6);
        const auto c = plate.getCentre();
        g.setColour (juce::Colour (0xff1b1c1f));
        g.fillEllipse (c.x - 7, c.y - 7, 14, 14);
        juce::Path bat;
        const float dir = on ? -1.0f : 1.0f;
        bat.addRoundedRectangle (c.x - 3.5f, c.y + (on ? -plate.getHeight() * 0.42f : 0.0f), 7.0f, plate.getHeight() * 0.42f, 3.5f);
        g.setGradientFill (chrome (plate, false));
        g.fillPath (bat);
        g.setGradientFill (chrome ({ c.x - 5, c.y + dir * plate.getHeight() * 0.40f - 5, 10, 10 }));
        g.fillEllipse (c.x - 5.5f, c.y + dir * plate.getHeight() * 0.40f - 5.5f, 11, 11);
        const auto led = juce::Rectangle<float> (7, 7).withCentre ({ plate.getRight() + 9, plate.getY() + 7 });
        if (on) { g.setColour (ember.withAlpha (0.35f)); g.fillEllipse (led.expanded (4)); }
        g.setColour (on ? ember : juce::Colour (0xff2a2d2f));
        g.fillEllipse (led);
    }

    inline void drawCandyButton (juce::Graphics& g, juce::Rectangle<float> r, bool down, bool candy, bool highlighted)
    {
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillRoundedRectangle (r.translated (0, down ? 1.5f : 4.0f), r.getHeight() * 0.32f);
        g.setGradientFill (chrome (r));
        g.fillRoundedRectangle (r, r.getHeight() * 0.32f);
        auto in = r.reduced (3.0f).translated (0, down ? 1.0f : 0.0f);
        if (candy)
        {
            juce::ColourGradient cg (emberHot, in.getX(), in.getY(), emberDeep, in.getX(), in.getBottom(), false);
            cg.addColour (0.5, ember);
            g.setGradientFill (cg);
        }
        else
        {
            juce::ColourGradient cg (juce::Colour (0xff2a2b30), in.getX(), in.getY(), juce::Colour (0xff0e0e10), in.getX(), in.getBottom(), false);
            g.setGradientFill (cg);
        }
        g.fillRoundedRectangle (in, in.getHeight() * 0.3f);
        juce::Random rng ((juce::int64) (r.getX() * 7 + r.getY()));
        for (int i = 0; i < (int) (in.getWidth() * in.getHeight() / 26); ++i)
        {
            g.setColour (juce::Colours::white.withAlpha (candy ? 0.08f * rng.nextFloat() : 0.03f * rng.nextFloat()));
            g.fillRect (in.getX() + rng.nextFloat() * in.getWidth(), in.getY() + rng.nextFloat() * in.getHeight(), 1.0f, 1.0f);
        }
        g.setColour (juce::Colours::white.withAlpha (highlighted ? 0.28f : 0.16f));
        g.fillRoundedRectangle (in.withHeight (in.getHeight() * 0.42f).reduced (4, 2), in.getHeight() * 0.2f);
    }

    // Output pressure gauge: dB scale with the hot zone in ember, plus a small accent lamp
    inline void drawGauge (juce::Graphics& g, juce::Rectangle<float> r, float levelDb, float accentGlow)
    {
        const auto c = r.getCentre();
        const float R = juce::jmin (r.getWidth(), r.getHeight()) * 0.5f;
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillEllipse (c.x - R, c.y - R + 3, R * 2, R * 2);
        g.setGradientFill (chrome (r));
        g.fillEllipse (c.x - R, c.y - R, R * 2, R * 2);
        const float f = R - 4;
        juce::ColourGradient face (juce::Colour (0xff201714), c.x, c.y - f, juce::Colour (0xff070606), c.x, c.y + f, false);
        g.setGradientFill (face);
        g.fillEllipse (c.x - f, c.y - f, f * 2, f * 2);
        const float lo = -36.0f, hi = 0.0f;
        const float a0 = juce::MathConstants<float>::pi * 1.25f, a1 = juce::MathConstants<float>::pi * 2.75f;
        auto angOf = [&] (float db) { return a0 + (juce::jlimit (lo, hi, db) - lo) / (hi - lo) * (a1 - a0); };
        juce::Path hot; hot.addCentredArc (c.x, c.y, f - 6, f - 6, 0, angOf (-6.0f), angOf (0.0f), true);
        g.setColour (ember.withAlpha (0.85f));
        g.strokePath (hot, juce::PathStrokeType (4.5f));
        for (int db = -36; db <= 0; db += 3)
        {
            const float a = angOf ((float) db), len = db % 12 == 0 ? 7.0f : 3.5f;
            g.setColour (cream.withAlpha (db % 12 == 0 ? 0.9f : 0.45f));
            g.drawLine (c.x + std::sin (a) * (f - 3), c.y - std::cos (a) * (f - 3), c.x + std::sin (a) * (f - 3 - len), c.y - std::cos (a) * (f - 3 - len), 1.1f);
            if (db == -24 || db == -12 || db == 0)
            {
                g.setFont (mono (8.0f));
                g.drawText (db == 0 ? juce::String ("0") : juce::String (db), (int) (c.x + std::sin (a) * (f - 17) - 12), (int) (c.y - std::cos (a) * (f - 17) - 6), 24, 12, juce::Justification::centred);
            }
        }
        g.setColour (dim);
        g.setFont (mono (7.0f, true, 0.3f));
        g.drawText ("dB", (int) (c.x - 12), (int) (c.y + f * 0.30f), 24, 10, juce::Justification::centred);
        // accent lamp
        const auto lamp = juce::Rectangle<float> (6, 6).withCentre ({ c.x, c.y + f * 0.62f });
        if (accentGlow > 0.01f) { g.setColour (ember.withAlpha (0.4f * accentGlow)); g.fillEllipse (lamp.expanded (4)); }
        g.setColour (ember.interpolatedWith (juce::Colour (0xff2a2220), 1.0f - accentGlow));
        g.fillEllipse (lamp);
        const float a = angOf (levelDb);
        g.setColour (emberHot);
        g.drawLine (c.x, c.y, c.x + std::sin (a) * (f - 8), c.y - std::cos (a) * (f - 8), 2.0f);
        g.setGradientFill (chrome ({ c.x - 6, c.y - 6, 12, 12 }));
        g.fillEllipse (c.x - 5, c.y - 5, 10, 10);
    }

    // Hydraulic pump piston: the rod is fully out at full level and sinks as the sidechain ducks
    inline void drawPiston (juce::Graphics& g, juce::Rectangle<float> r, float gain)
    {
        const float w = r.getWidth();
        auto body = r.withTrimmedTop (r.getHeight() * 0.42f);
        // rod
        const float travel = r.getHeight() * 0.40f;
        const float rodTop = body.getY() - travel * juce::jlimit (0.0f, 1.0f, gain);
        auto rod = juce::Rectangle<float> (w * 0.28f, body.getY() - rodTop + 8).withCentre ({ r.getCentreX(), (rodTop + body.getY() + 8) * 0.5f });
        g.setGradientFill (chrome (rod, false));
        g.fillRect (rod);
        auto eye = juce::Rectangle<float> (w * 0.62f, w * 0.38f).withCentre ({ r.getCentreX(), rodTop });
        g.setGradientFill (chrome (eye));
        g.fillRoundedRectangle (eye, eye.getHeight() * 0.5f);
        g.setColour (juce::Colour (0xff111113));
        g.fillEllipse (eye.withSizeKeepingCentre (eye.getHeight() * 0.45f, eye.getHeight() * 0.45f));
        // cylinder
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillRoundedRectangle (body.translated (0, 3), 4);
        g.setGradientFill (chrome (body, false));
        g.fillRoundedRectangle (body, 4);
        for (float y : { body.getY() + 6.0f, body.getBottom() - 8.0f })
        {
            g.setColour (juce::Colours::black.withAlpha (0.35f));
            g.fillRect (body.getX(), y, body.getWidth(), 2.0f);
        }
        // ember fluid window
        auto win = body.reduced (w * 0.3f, 14.0f);
        g.setColour (juce::Colour (0xff120c0a));
        g.fillRoundedRectangle (win, 2);
        auto fluid = win.withTrimmedTop (win.getHeight() * (1.0f - juce::jlimit (0.0f, 1.0f, gain)));
        g.setColour (ember.withAlpha (0.85f));
        g.fillRoundedRectangle (fluid, 2);
    }

    // Braided steel hydraulic line between two points, with hex fittings at both ends
    inline void drawHose (juce::Graphics& g, juce::Point<float> a, juce::Point<float> b, float thick, bool live)
    {
        juce::Path p;
        p.startNewSubPath (a);
        const float sag = std::abs (b.x - a.x) * 0.18f;
        p.cubicTo (a.x + (b.x - a.x) * 0.35f, a.y + sag, a.x + (b.x - a.x) * 0.65f, b.y + sag, b.x, b.y);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.strokePath (p, juce::PathStrokeType (thick + 2), juce::AffineTransform::translation (0, 3));
        g.setColour (juce::Colour (0xff6d7078));
        g.strokePath (p, juce::PathStrokeType (thick));
        // braid: two crossing dash patterns
        const float dashes[] = { 2.0f, 2.2f };
        juce::Path braid;
        juce::PathStrokeType (thick * 0.7f).createDashedStroke (braid, p, dashes, 2);
        g.setColour (chromeHi.withAlpha (0.55f));
        g.fillPath (braid);
        g.setColour (live ? ember.withAlpha (0.35f) : juce::Colours::transparentBlack);
        g.strokePath (p, juce::PathStrokeType (1.2f));
        for (auto pt : { a, b })
        {
            juce::Path hex;
            hex.addPolygon (pt, 6, thick * 0.95f, juce::MathConstants<float>::pi / 6.0f);
            g.setGradientFill (chrome ({ pt.x - thick, pt.y - thick, thick * 2, thick * 2 }));
            g.fillPath (hex);
            g.setColour (juce::Colours::black.withAlpha (0.45f));
            g.strokePath (hex, juce::PathStrokeType (0.8f));
        }
    }

    // Small pinstripe flourish (shared LOWROLL motif), used once under the logo
    inline void drawFlourish (juce::Graphics& g, juce::Rectangle<float> r, float alpha = 0.6f)
    {
        juce::Path half;
        auto P = [&r] (float x, float y) { return juce::Point<float> (r.getCentreX() + x * r.getWidth() * 0.5f, r.getCentreY() + y * r.getHeight()); };
        half.startNewSubPath (P (0.03f, 0.0f));
        half.cubicTo (P (0.22f, -0.42f), P (0.55f, -0.36f), P (0.70f, -0.06f));
        half.cubicTo (P (0.78f, 0.12f), P (0.64f, 0.26f), P (0.57f, 0.12f));
        half.startNewSubPath (P (0.05f, 0.06f));
        half.cubicTo (P (0.30f, 0.34f), P (0.76f, 0.34f), P (0.97f, 0.04f));
        juce::Path full = half;
        full.addPath (half, juce::AffineTransform::scale (-1.0f, 1.0f, r.getCentreX(), r.getCentreY()));
        g.setColour (ember.withAlpha (alpha * 0.8f));
        g.strokePath (full, juce::PathStrokeType (1.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), juce::AffineTransform::translation (1.0f, 1.3f));
        g.setColour (cream.withAlpha (alpha));
        g.strokePath (full, juce::PathStrokeType (1.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}

class LowFlowLook : public juce::LookAndFeel_V4
{
public:
    LowFlowLook()
    {
        using namespace lf;
        setColourScheme ({ black, panel, panel, chromeLo, text, ember, juce::Colours::black, panel, text });
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff121315));
        setColour (juce::PopupMenu::highlightedBackgroundColourId, ember);
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour (juce::PopupMenu::textColourId, text);
        setColour (juce::ComboBox::textColourId, juce::Colour (0xff15171a));
        setColour (juce::ComboBox::arrowColourId, juce::Colour (0xff15171a));
        setColour (juce::Label::textColourId, text);
        setColour (juce::Slider::textBoxTextColourId, text);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xff121315));
        setColour (juce::TooltipWindow::textColourId, text);
        setColour (juce::TooltipWindow::outlineColourId, ember.withAlpha (0.5f));
        setColour (juce::TextButton::textColourOffId, text);
        setColour (juce::TextButton::textColourOnId, juce::Colours::white);
        setColour (juce::ToggleButton::textColourId, text);
        setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::ScrollBar::thumbColourId, chromeLo);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider& s) override
    {
        const auto accent = s.getProperties()["chrome"] ? lf::chromeHi : lf::ember;
        lf::drawChainKnob (g, juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (2.0f), pos, s.isEnabled(), accent);
    }

    juce::Label* createSliderTextBox (juce::Slider& s) override
    {
        auto* l = LookAndFeel_V4::createSliderTextBox (s);
        l->setFont (lf::mono (10.5f, false, 0.08f));
        l->setColour (juce::Label::textColourId, lf::dim);
        l->setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
        l->setColour (juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        return l;
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (1.0f);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillRoundedRectangle (r.translated (0, 2), 7);
        g.setGradientFill (lf::chrome (r));
        g.fillRoundedRectangle (r, 7);
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.drawRoundedRectangle (r.reduced (0.5f), 7, 1.0f);
        juce::Path arrow;
        const float ax = r.getRight() - 16, ay = r.getCentreY();
        arrow.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
        g.setColour (box.findColour (juce::ComboBox::arrowColourId));
        g.fillPath (arrow);
    }
    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds (10, 1, box.getWidth() - 28, box.getHeight() - 2);
        label.setFont (lf::sans (13.5f, true));
    }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return lf::sans (13.5f, true); }
    juce::Font getPopupMenuFont() override { return lf::sans (15.0f); }

    void drawPopupMenuBackground (juce::Graphics& g, int w, int h) override
    {
        g.fillAll (juce::Colour (0xff111214));
        g.setColour (lf::ember.withAlpha (0.4f));
        g.drawRect (0, 0, w, h, 1);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        if (b.getProperties()["flat"]) return;
        const bool candy = b.getProperties()["candy"] || b.getToggleState();
        lf::drawCandyButton (g, b.getLocalBounds().toFloat().reduced (1.0f), down, candy, over);
    }
    juce::Font getTextButtonFont (juce::TextButton&, int h) override { return lf::mono (juce::jmin (13.0f, h * 0.42f), true, 0.18f); }
    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool over, bool down) override
    {
        const bool candy = b.getProperties()["candy"] || b.getToggleState();
        g.setFont (getTextButtonFont (b, b.getHeight()));
        if (b.getProperties()["flat"]) g.setColour (over ? lf::ember : lf::text);
        else g.setColour (candy ? juce::Colours::white : lf::text);
        g.drawText (b.getButtonText(), b.getLocalBounds().translated (0, down ? 1 : 0), juce::Justification::centred);
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool, bool) override
    {
        auto r = b.getLocalBounds().toFloat();
        lf::drawToggle (g, r.removeFromLeft (30.0f), b.getToggleState());
        g.setColour (b.getToggleState() ? lf::ember : lf::text);
        g.setFont (lf::mono (11.5f, true, 0.18f));
        g.drawText (b.getButtonText(), r.withTrimmedLeft (22), juce::Justification::centredLeft);
    }
};
