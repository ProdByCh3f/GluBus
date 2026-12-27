#include "PluginEditor.h"

using juce::Colour;
static constexpr float pi = juce::MathConstants<float>::pi;

// all surfaces share one light source: above and slightly left
static void shadow (juce::Graphics& g, juce::Point<float> c, float r)
{
    for (int i = 6; i > 0; --i)
    {
        g.setColour (juce::Colours::black.withAlpha (0.09f));
        g.fillEllipse (juce::Rectangle<float> (2 * r + i * 2.0f, 2 * r + i * 2.0f).withCentre (c.translated (2.5f, 4.5f)));
    }
}

static void metalDisc (juce::Graphics& g, juce::Point<float> c, float r, Colour light, Colour dark)
{
    auto area = juce::Rectangle<float> (2 * r, 2 * r).withCentre (c);
    g.setGradientFill ({ light, c.x - r * 0.6f, c.y - r * 0.8f, dark, c.x + r * 0.6f, c.y + r * 0.8f, false });
    g.fillEllipse (area);
    // turned-metal reflections: two soft wedges that stay put while the knob rotates
    for (int i = -9; i <= 9; ++i)
    {
        const float alpha = 0.2f * (1.0f - std::abs ((float) i) / 10.0f);
        for (float base : { -0.75f, pi - 0.75f })
        {
            g.setColour (juce::Colours::white.withAlpha (alpha));
            g.drawLine ({ c, c.getPointOnCircumference (r - 1, base + (float) i * 0.055f) }, 1.3f);
        }
    }
    g.setColour (juce::Colours::black.withAlpha (0.12f));
    for (float k = 0.3f; k < 0.95f; k += 0.16f)
        g.drawEllipse (area.withSizeKeepingCentre (2 * r * k, 2 * r * k), 0.6f);
}

static void screw (juce::Graphics& g, juce::Point<float> c, float slot)
{
    shadow (g, c, 6);
    metalDisc (g, c, 7, Colour (0xffd9d9d4), Colour (0xff55565a));
    g.setColour (Colour (0xff1b1b1d));
    for (float a : { slot, slot + pi / 2 })
        g.drawLine ({ c.getPointOnCircumference (4.5f, a), c.getPointOnCircumference (4.5f, a + pi) }, 1.5f);
}

static void jewel (juce::Graphics& g, juce::Point<float> c, float r, Colour colour, float glow)
{
    if (glow > 0.01f)
    {
        g.setGradientFill ({ colour.withAlpha (0.55f * glow), c.x, c.y, colour.withAlpha (0.0f), c.x + r * 3, c.y, true });
        g.fillEllipse (juce::Rectangle<float> (6 * r, 6 * r).withCentre (c));
    }
    g.setColour (Colour (0xff0d0d0e));
    g.fillEllipse (juce::Rectangle<float> (2 * r + 3, 2 * r + 3).withCentre (c));
    g.setColour (colour.darker (1.6f).interpolatedWith (colour.brighter (0.3f), glow));
    g.fillEllipse (juce::Rectangle<float> (2 * r, 2 * r).withCentre (c));
    g.setColour (juce::Colours::white.withAlpha (0.35f + 0.4f * glow));
    g.fillEllipse (juce::Rectangle<float> (r * 0.7f, r * 0.55f).withCentre (c.translated (-r * 0.3f, -r * 0.35f)));
}

static void engrave (juce::Graphics& g, const juce::String& text, juce::Rectangle<int> area, Colour ink,
                     juce::Justification j = juce::Justification::centred)
{
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.drawText (text, area.translated (0, -1), j);
    g.setColour (ink);
    g.drawText (text, area, j);
}


juce::Font GluBusLook::font (float size, int style) const
{
    return juce::Font (juce::FontOptions (retro ? juce::Font::getDefaultSerifFontName()
                                                : juce::Font::getDefaultSansSerifFontName(), size, style));
}

void GluBusLook::apply()
{
    setColour (juce::Label::textColourId, ink());
    setColour (juce::Slider::textBoxTextColourId, ink());
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::black);
    setColour (juce::Slider::textBoxBackgroundColourId, well());
    setColour (juce::Slider::textBoxHighlightColourId, accent().withAlpha (0.4f));
    setColour (juce::TextEditor::textColourId, ink());
    setColour (juce::CaretComponent::caretColourId, ink());
    setColour (juce::TextButton::textColourOffId, ink());
    setColour (juce::TextButton::textColourOnId, accent().brighter (0.3f));
    setColour (juce::ComboBox::textColourId, ink());
    setColour (juce::PopupMenu::backgroundColourId, well());
    setColour (juce::PopupMenu::textColourId, ink());
    setColour (juce::PopupMenu::headerTextColourId, accent());
    setColour (juce::PopupMenu::highlightedBackgroundColourId, accent());
    setColour (juce::PopupMenu::highlightedTextColourId, well());
    setColour (juce::BubbleComponent::backgroundColourId, well());
    setColour (juce::BubbleComponent::outlineColourId, accent());
    setColour (juce::TooltipWindow::textColourId, ink());
}

void GluBusLook::drawButtonBackground (juce::Graphics& g, juce::Button& b, const Colour&, bool over, bool down)
{
    const bool on = b.getToggleState(), pushed = on || down;
    auto r = b.getLocalBounds().toFloat().reduced (2);
    g.setColour (Colour (0xff070708)); // slot in the faceplate
    g.fillRoundedRectangle (r.expanded (1.5f), 5);
    auto cap = r.reduced (1).translated (0, pushed ? 1.0f : -0.5f);
    const Colour base (retro ? 0xff3a2a1f : 0xff30353b);
    g.setGradientFill ({ base.brighter (pushed ? 0.05f : over ? 0.55f : 0.35f), 0, cap.getY(),
                         base.darker (pushed ? 0.2f : 0.5f), 0, cap.getBottom(), false });
    g.fillRoundedRectangle (cap, 4);
    g.setColour (juce::Colours::white.withAlpha (b.hasKeyboardFocus (true) ? 0.7f : pushed ? 0.07f : 0.2f));
    g.drawRoundedRectangle (cap.reduced (0.5f), 4, 1);
    if (b.getProperties()["lamp"]) // selector buttons carry a state lamp
            jewel (g, { cap.getX() + 9, cap.getCentreY() }, 3.0f, accent(), on ? 1.0f : 0.0f);
}

void GluBusLook::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat();
    const bool on = b.getToggleState();
    const juce::Point<float> pivot (14, r.getCentreY());
    jewel (g, { 36, r.getCentreY() }, 3.0f, accent(), on ? 1.0f : 0.0f);
    shadow (g, pivot, 8);
    metalDisc (g, pivot, 10, Colour (0xffcfd0cc), Colour (0xff4c4e52)); // hex nut
    g.setColour (Colour (0xff101012));
    g.fillEllipse (juce::Rectangle<float> (11, 11).withCentre (pivot));
    const juce::Point<float> tip (pivot.x, pivot.y + (on ? -10.0f : 10.0f)); // bat lever
    g.setColour (juce::Colours::black.withAlpha (0.4f));
    g.drawLine ({ pivot.translated (3, 4), tip.translated (3, 4) }, 6);
    g.setGradientFill ({ Colour (0xfff4f4ef), tip.x - 4, tip.y, Colour (0xff6d6f73), tip.x + 4, tip.y, false });
    g.drawLine ({ pivot, tip }, 5.5f);
    g.fillEllipse (juce::Rectangle<float> (8.5f, 8.5f).withCentre (tip));
    g.setColour (over || b.hasKeyboardFocus (true) ? ink().brighter (0.5f) : ink());
    g.setFont (font (14.0f, juce::Font::bold));
    g.drawText (b.getButtonText(), r.withTrimmedLeft (46), juce::Justification::centredLeft);
}

void GluBusLook::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    auto r = juce::Rectangle<float> ((float) w, (float) h).reduced (1);
    g.setColour (Colour (0xff060607));
    g.fillRoundedRectangle (r, 4);
    g.setGradientFill ({ juce::Colours::black, 0, 2, well().brighter (0.08f), 0, (float) h, false });
    g.fillRoundedRectangle (r.reduced (2), 3);
    g.setColour (juce::Colours::white.withAlpha (box.hasKeyboardFocus (true) ? 0.6f : 0.16f));
    g.drawRoundedRectangle (r, 4, 1);
    juce::Path arrow;
    arrow.addTriangle ((float) w - 19, h * 0.42f, (float) w - 9, h * 0.42f, (float) w - 14, h * 0.64f);
    g.setColour (accent());
    g.fillPath (arrow);
}

void GluBusLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                   float start, float end, juce::Slider& s)
{
    const auto area = juce::Rectangle<int> (x, y, w, h).toFloat();
    const auto c = area.getCentre();
    const float R = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f - 1;
    auto* dial = dynamic_cast<Dial*> (&s);
    const float angle = start + (dial != nullptr && dial->shown >= 0 ? dial->shown : pos) * (end - start);
    const float alpha = s.isEnabled() ? 1.0f : 0.35f;

    for (int i = 0; i <= 20; ++i) // silk-screened scale
    {
        const float a = start + (end - start) * (float) i / 20.0f;
        g.setColour (ink().withAlpha (alpha * (i % 2 == 0 ? 0.85f : 0.4f)));
        g.drawLine ({ c.getPointOnCircumference (R - (i % 10 == 0 ? 6.0f : 4.0f), a), c.getPointOnCircumference (R, a) }, 1.1f);
    }

    const float r = R - 7;
    shadow (g, c, r);
    g.setGradientFill ({ Colour (retro ? 0xff4b382a : 0xff45474b), c.x - r, c.y - r,
                         Colour (0xff050505), c.x + r, c.y + r, false });
    g.fillEllipse (juce::Rectangle<float> (2 * r, 2 * r).withCentre (c));
    const int grips = retro ? 18 : 40; // fluted bakelite or fine knurl
    for (int i = 0; i < grips; ++i)
    {
        const float a = angle + 2 * pi * (float) i / (float) grips;
        const float lit = 0.5f + 0.5f * std::cos (a + pi / 4);
        g.setColour (juce::Colours::white.withAlpha (0.04f + 0.3f * lit * lit));
        g.drawLine ({ c.getPointOnCircumference (r * 0.79f, a), c.getPointOnCircumference (r - 0.8f, a) }, retro ? 2.8f : 1.3f);
    }
    if (retro)
        metalDisc (g, c, r * 0.64f, Colour (0xfff0d79a), Colour (0xff7a5a24));
    else
        metalDisc (g, c, r * 0.68f, Colour (0xffe3e5e6), Colour (0xff5b6066));

    const juce::Line<float> mark (c.getPointOnCircumference (r * 0.2f, angle), c.getPointOnCircumference (r * 0.97f, angle));
    g.setColour (juce::Colours::black.withAlpha (0.8f));
    g.drawLine (mark, 4.4f);
    g.setColour (Colour (retro ? 0xfffff4d6 : 0xffffffff).withAlpha (alpha));
    g.drawLine (mark, 2.2f);
    if (! s.isEnabled())
    {
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillEllipse (juce::Rectangle<float> (2 * r, 2 * r).withCentre (c));
    }
}

void GluBusEditor::Face::paint (juce::Graphics& g)
{
    const auto all = getLocalBounds().toFloat();
    const float W = all.getWidth(), H = all.getHeight();
    g.setGradientFill ({ Colour (retro ? 0xff4d3022 : 0xff454a50), 0, 0, Colour (retro ? 0xff24160f : 0xff1d2024), 0, H, false });
    g.fillAll();

    juce::Random rnd (11); // seeded: the same metal on every repaint
    if (retro) // hammered enamel
        for (int i = 0; i < 5200; ++i)
        {
            const float px = rnd.nextFloat() * W, py = rnd.nextFloat() * H, d = 1.5f + rnd.nextFloat() * 3.5f;
            g.setColour ((i % 2 ? juce::Colours::white : juce::Colours::black).withAlpha (0.035f));
            g.fillEllipse (px, py, d, d * 0.8f);
        }
    else // brushed aluminium
        for (int i = 0; i < 2600; ++i)
        {
            const float px = rnd.nextFloat() * W - 60, py = rnd.nextFloat() * H;
            g.setColour ((i % 2 ? juce::Colours::white : juce::Colours::black).withAlpha (0.02f + rnd.nextFloat() * 0.05f));
            g.fillRect (px, py, 30 + rnd.nextFloat() * 170, 0.7f);
        }
    g.setGradientFill ({ juce::Colours::white.withAlpha (0.08f), W * 0.3f, 0,
                         juce::Colours::black.withAlpha (0.18f), W * 0.75f, H, false });
    g.fillAll();

    for (float side : { 0.0f, W - 20 }) // rack ears, or walnut cheeks on the retro unit
    {
        auto cheek = juce::Rectangle<float> (side, 0, 20, H);
        g.setGradientFill ({ Colour (retro ? 0xff8a5530 : 0xff63686e), side, 0,
                             Colour (retro ? 0xff3d2010 : 0xff24272b), side + 20, 0, false });
        g.fillRect (cheek);
        if (retro)
            for (int i = 0; i < 9; ++i)
            {
                g.setColour (juce::Colours::black.withAlpha (0.25f));
                g.fillRect (side + 1 + rnd.nextFloat() * 18, 0.0f, 0.6f + rnd.nextFloat(), H);
            }
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillRect (side < 1.0f ? 20.0f : side - 2, 0.0f, 2.0f, H);
    }
    for (float sx : { 10.0f, W - 10 })
        for (float sy : { 16.0f, H - 16 })
            screw (g, { sx, sy }, rnd.nextFloat() * pi);

    for (float y : { 56.0f, 328.0f }) // machined grooves between sections
    {
        g.setColour (juce::Colours::black.withAlpha (0.65f));
        g.fillRect (22.0f, y, W - 44, 2.0f);
        g.setColour (juce::Colours::white.withAlpha (0.14f));
        g.fillRect (22.0f, y + 2, W - 44, 1.0f);
    }

    const Colour ink (retro ? 0xfff1e2bd : 0xffeef1f3);
    const auto serif = juce::Font::getDefaultSerifFontName(), sans = juce::Font::getDefaultSansSerifFontName();
    g.setFont (juce::FontOptions (retro ? serif : sans, 27.0f, retro ? juce::Font::italic | juce::Font::bold : juce::Font::bold));
    engrave (g, "GluBus", { 40, 14, 140, 32 }, ink, juce::Justification::centredLeft);
    g.setFont (juce::FontOptions (retro ? serif : sans, 12.0f, juce::Font::plain));
    engrave (g, "Stereo bus compressor", { 36, 300, 140, 18 }, ink.withAlpha (0.75f));
}

void GrMeter::advance (float vuLinear, float grDb, float seconds)
{
    // VU: deflection is proportional to voltage, 0 VU = -18 dBFS sine (mean rectified value)
    constexpr float zeroVu = 0.0801f, fullScale = 1.4125f; // +3 VU
    const float goal = showGr ? 1.0f - juce::jlimit (0.0f, 20.0f, grDb) / 20.0f
                              : juce::jlimit (0.0f, 1.06f, vuLinear / zeroVu / fullScale);
    // damped spring: 99 % in about 300 ms with ~1 % overshoot, like a real VU movement
    const float wn = showGr ? 22.0f : 14.0f, zeta = 0.81f;
    for (float left = juce::jmin (seconds, 0.1f); left > 0; left -= 0.004f)
    {
        const float dt = juce::jmin (left, 0.004f);
        velocity += dt * (wn * wn * (goal - position) - 2 * zeta * wn * velocity);
        position += dt * velocity;
    }
    lamp += juce::jmin (1.0f, seconds * 12.0f) * (juce::jlimit (0.0f, 1.0f, grDb / 6.0f) - lamp);
    repaint();
}

void GrMeter::paint (juce::Graphics& g)
{
    auto outer = getLocalBounds().toFloat().reduced (2);
    g.setGradientFill ({ Colour (retro ? 0xfff2d692 : 0xffb9bec3), outer.getX(), outer.getY(),
                         Colour (retro ? 0xff6e5020 : 0xff33373c), outer.getRight(), outer.getBottom(), false });
    g.fillRoundedRectangle (outer, 12); // bevelled bezel
    g.setColour (Colour (0xff0b0b0c));
    g.fillRoundedRectangle (outer.reduced (8), 7);
    const auto r = outer.reduced (11);

    // back-lit paper dial
    g.setGradientFill ({ Colour (retro ? 0xfffff1c2 : 0xfffdfbf1), r.getCentreX(), r.getBottom(),
                         Colour (retro ? 0xffcf9c48 : 0xffbdb9a8), r.getX(), r.getY(), true });
    g.fillRoundedRectangle (r, 5);

    const Colour ink (0xff1d1712), red (0xffb3251b);
    const juce::Point<float> pivot (r.getCentreX(), r.getBottom() + 40);
    const float radius = r.getHeight() - 2, sweep = 0.8f;
    auto angle = [sweep] (float pos) { return (pos * 2 - 1) * sweep; };
    const auto typeface = retro ? juce::Font::getDefaultSerifFontName() : juce::Font::getDefaultSansSerifFontName();
    auto line = [&] (float pos, float from, float to, Colour colour, float width)
    {
        g.setColour (colour);
        g.drawLine ({ pivot.getPointOnCircumference (from, angle (pos)), pivot.getPointOnCircumference (to, angle (pos)) }, width);
    };
    auto label = [&] (float pos, const juce::String& text, Colour colour)
    {
        g.setColour (colour);
        g.drawText (text, juce::Rectangle<float> (32, 16).withCentre (pivot.getPointOnCircumference (radius - 27, angle (pos))),
                    juce::Justification::centred);
    };

    g.setFont (juce::FontOptions (typeface, 14.0f, juce::Font::bold));
    juce::Path arc;
    arc.addCentredArc (pivot.x, pivot.y, radius - 12, radius - 12, 0, angle (0), angle (1), true);
    g.setColour (ink);
    g.strokePath (arc, juce::PathStrokeType (1.4f));

    if (showGr)
        for (int db = 0; db <= 20; ++db)
        {
            const float pos = 1.0f - (float) db / 20.0f;
            line (pos, radius - 12, radius - (db % 4 == 0 ? 0.0f : 6.0f), ink, db % 4 == 0 ? 2.0f : 1.0f);
            if (db % 4 == 0) label (pos, juce::String (db), ink);
        }
    else
    {
        auto pos = [] (float vu) { return std::pow (10.0f, (vu - 3.0f) / 20.0f); };
        juce::Path hot;
        hot.addCentredArc (pivot.x, pivot.y, radius - 8, radius - 8, 0, angle (pos (0)), angle (1), true);
        g.setColour (red);
        g.strokePath (hot, juce::PathStrokeType (7.0f));
        for (int vu : { -20, -10, -7, -5, -3, -2, -1, 0, 1, 2, 3 })
        {
            line (pos ((float) vu), radius - 12, radius, vu > 0 ? red : ink, 1.8f);
            if (vu != -2 && vu != -1 && vu != 2)
                label (pos ((float) vu), juce::String (std::abs (vu)), vu > 0 ? red : ink);
        }
    }

    g.setColour (ink);
    g.setFont (juce::FontOptions (typeface, showGr ? 19.0f : 32.0f, juce::Font::bold));
    g.drawText (showGr ? "Gain reduction" : "VU", r.withTrimmedTop (r.getHeight() * 0.48f).withHeight (36), juce::Justification::centred);
    g.setFont (juce::FontOptions (typeface, 12.0f, juce::Font::plain));
    g.drawText ("GluBus", r.withTrimmedTop (r.getHeight() * 0.67f).withHeight (18), juce::Justification::centred);

    g.saveState();
    g.reduceClipRegion (r.toNearestInt());
    const float a = angle (juce::jlimit (-0.03f, 1.06f, position));
    auto needle = [&] (juce::Point<float> offset, Colour colour) // tapered pointer
    {
        juce::Path p;
        p.addTriangle (pivot.getPointOnCircumference (radius - 3, a) + offset,
                       pivot.getPointOnCircumference (3.0f, a - pi / 2) + offset,
                       pivot.getPointOnCircumference (3.0f, a + pi / 2) + offset);
        g.setColour (colour);
        g.fillPath (p);
    };
    needle ({ 7, 5 }, juce::Colours::black.withAlpha (0.2f));
    needle ({}, retro ? Colour (0xff6e150f) : Colour (0xff141414));
    const juce::Point<float> hub (pivot.x, r.getBottom() + 14);
    shadow (g, hub, 40);
    g.setGradientFill ({ Colour (0xff3a3a3d), hub.x - 30, hub.y - 40, Colour (0xff050506), hub.x + 30, hub.y, false });
    g.fillEllipse (juce::Rectangle<float> (90, 90).withCentre (hub));
    screw (g, { hub.x, r.getBottom() - 13 }, 0.5f); // zero adjust

    // inner shadow of the recess, then the glass in front of it
    g.setGradientFill ({ juce::Colours::black.withAlpha (0.35f), 0, r.getY(),
                         juce::Colours::transparentBlack, 0, r.getY() + 22, false });
    g.fillRect (r.withHeight (22));
    juce::Path glare;
    glare.addQuadrilateral (r.getX(), r.getY(), r.getX() + r.getWidth() * 0.55f, r.getY(),
                            r.getX() + r.getWidth() * 0.3f, r.getBottom(), r.getX(), r.getBottom());
    g.setGradientFill ({ juce::Colours::white.withAlpha (0.2f), r.getX(), r.getY(),
                         juce::Colours::white.withAlpha (0.02f), r.getX() + r.getWidth() * 0.4f, r.getBottom(), false });
    g.fillPath (glare);
    g.restoreState();

    jewel (g, { r.getRight() - 20, r.getBottom() - 20 }, 6.0f, Colour (0xffff7a1a), lamp);
}

GluBusEditor::GluBusEditor (GluBusProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (panel);
    panel.setSize (W, H);
    face.setBounds (panel.getLocalBounds());
    face.setInterceptsMouseClicks (false, false);
    face.setBufferedToImage (true); // the metal texture is drawn once, not 60 times a second
    panel.addAndMakeVisible (face);
    panel.addAndMakeVisible (meter);
    meter.setBounds (180, 66, 500, 246);

    const char* ids[]   = { "input", "threshold", "ratio", "attack", "release", "makeup", "drive", "mix", "output" };
    const char* names[] = { "Input", "Threshold", "Ratio", "Attack", "Release", "Makeup", "Drive", "Dry/Wet", "Output" };
    const int margin = 25, cell = (W - 2 * margin) / numKnobs;
    for (int i = 0; i < numKnobs; ++i)
    {
        auto& k = knobs[i];
        k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 20);
        k.slider.setRotaryParameters (pi * 1.25f, pi * 2.75f, true);
        k.slider.setPopupDisplayEnabled (true, false, &panel);
        k.slider.setTitle (names[i]);
        k.name.setText (names[i], juce::dontSendNotification);
        k.name.setJustificationType (juce::Justification::centred);
        k.name.setMinimumHorizontalScale (0.8f);
        panel.addAndMakeVisible (k.slider);
        panel.addAndMakeVisible (k.name);
        k.name.setBounds (margin + i * cell, 342, cell, 20);
        k.slider.setBounds (margin + i * cell, 366, cell, 96);
        k.link = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, ids[i], k.slider);
    }
    panel.addAndMakeVisible (autoRelease);
    panel.addAndMakeVisible (autoMakeup);
    autoRelease.setBounds (margin + 4 * cell - 70, 466, 160, 30);
    autoMakeup.setBounds (margin + 5 * cell + 4, 466, 160, 30);
    releaseLink = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "auto", autoRelease);
    makeupLink = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "automakeup", autoMakeup);

    auto button = [this] (juce::TextButton& b, const char* text, juce::Rectangle<int> area, std::function<void()> action)
    {
        b.setButtonText (text);
        b.setBounds (area);
        b.onClick = std::move (action);
        b.getProperties().set ("lamp", true);
        panel.addAndMakeVisible (b);
    };
    const char* modeNames[] = { "Modern", "Vintage", "Punch" };
    for (int i = 0; i < 3; ++i)
        button (modes[i], modeNames[i], { 40, 112 + i * 52, 118, 40 }, [this, i]
        {
            if (auto* q = proc.apvts.getParameter ("mode"))
            {
                q->beginChangeGesture();
                q->setValueNotifyingHost (q->convertTo0to1 ((float) i));
                q->endChangeGesture();
            }
            refresh();
        });
    button (themes[0], "Dark",  { 692, 16, 66, 32 }, [this] { proc.uiTheme = 0; refresh(); });
    button (themes[1], "Retro", { 760, 16, 66, 32 }, [this] { proc.uiTheme = 1; refresh(); });
    button (meterModes[0], "VU", { 706, 120, 58, 32 }, [this] { proc.uiMeterGr = 0; refresh(); });
    button (meterModes[1], "GR", { 766, 120, 58, 32 }, [this] { proc.uiMeterGr = 1; refresh(); });
    button (saveButton, "Save", { 448, 18, 62, 28 }, [this] { chooseFile (true); });
    saveButton.getProperties().remove ("lamp");
    button (loadButton, "Load", { 512, 18, 62, 28 }, [this] { chooseFile (false); });
    loadButton.getProperties().remove ("lamp");

    presets.setBounds (192, 18, 250, 28);
    presets.setTitle ("Preset");
    fillPresets();
    presets.onChange = [this]
    {
        const int id = presets.getSelectedId();
        if (id >= 100)    proc.loadPreset (userFiles[id - 100]);
        else if (id > 0)  proc.loadFactoryPreset (id - 1);
        refresh();
    };
    scales.setBounds (598, 18, 86, 28);
    scales.setTitle ("Interface size");
    for (int s : { 100, 125, 150, 175, 200 }) scales.addItem (juce::String (s) + " %", s);
    scales.onChange = [this] { if (scales.getSelectedId() > 0) setScale (scales.getSelectedId()); };
    oversampling.setBounds (706, 236, 118, 30);
    oversampling.setTitle ("Oversampling");
    osName.setText ("Oversampling", juce::dontSendNotification);
    osName.setJustificationType (juce::Justification::centred);
    osName.setBounds (700, 212, 130, 20);
    panel.addAndMakeVisible (osName);
    oversampling.addItemList ({ "Off", "2x", "4x", "8x" }, 1);
    osLink = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "os", oversampling);
    for (auto* c : { &presets, &scales, &oversampling }) panel.addAndMakeVisible (c);

    meter.showGr = proc.uiMeterGr != 0;
    meter.position = meter.showGr ? 1.0f : 0.0f;
    setResizable (true, true);
    setResizeLimits (W, H, W * 2, H * 2);
    getConstrainer()->setFixedAspectRatio ((double) W / H);
    setScale (proc.uiScale);
    refresh();
    lastTick = lastBlockTime = juce::Time::getMillisecondCounterHiRes();
    startTimerHz (60);
}

GluBusEditor::~GluBusEditor() { setLookAndFeel (nullptr); }

void GluBusEditor::setScale (int percent)
{
    percent = juce::jlimit (100, 200, percent);
    setSize (W * percent / 100, H * percent / 100);
}

void GluBusEditor::resized()
{
    const float s = (float) getWidth() / W;
    panel.setTransform (juce::AffineTransform::scale (s));
    proc.uiScale = juce::jlimit (100, 200, juce::roundToInt (s * 100));
    scales.setSelectedId (proc.uiScale, juce::dontSendNotification);
    scales.setText (juce::String (proc.uiScale.load()) + " %", juce::dontSendNotification);
}

void GluBusEditor::fillPresets()
{
    presets.clear (juce::dontSendNotification);
    presets.addSectionHeading ("Factory");
    presets.addItemList (GluBusProcessor::factoryPresets(), 1);
    userFiles = GluBusProcessor::presetFolder().findChildFiles (juce::File::findFiles, false, "*.glubuspreset");
    userFiles.sort();
    if (! userFiles.isEmpty()) presets.addSectionHeading ("User");
    for (int i = 0; i < userFiles.size(); ++i)
        presets.addItem (userFiles[i].getFileNameWithoutExtension(), 100 + i);
}

void GluBusEditor::chooseFile (bool save)
{
    auto folder = GluBusProcessor::presetFolder();
    folder.createDirectory();
    chooser = std::make_unique<juce::FileChooser> (save ? "Save preset" : "Load preset",
                  save ? folder.getChildFile ("My preset.glubuspreset") : folder, "*.glubuspreset");
    const int chooserFlags = save ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                               | juce::FileBrowserComponent::warnAboutOverwriting
                           : juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
    chooser->launchAsync (chooserFlags, [this, save] (const juce::FileChooser& fc)
    {
        const auto file = fc.getResult();
        if (file == juce::File()) return;
        const bool ok = save ? proc.savePreset (file.withFileExtension ("glubuspreset")) : proc.loadPreset (file);
        if (! ok)
            juce::AlertWindow::showAsync (juce::MessageBoxOptions::makeOptionsOk (juce::MessageBoxIconType::WarningIcon,
                save ? "Preset not saved" : "Preset not loaded",
                save ? "Check that the folder is writable." : "This is not a GluBus preset file.", "OK", this), nullptr);
        fillPresets();
        refresh();
    });
}

void GluBusEditor::refresh()
{
    const bool retro = proc.uiTheme != 0;
    const int mode = juce::roundToInt (proc.apvts.getRawParameterValue ("mode")->load());
    for (int i = 0; i < 3; ++i) modes[i].setToggleState (i == mode, juce::dontSendNotification);
    for (int i = 0; i < 2; ++i) themes[i].setToggleState ((i == 1) == retro, juce::dontSendNotification);
    meter.showGr = proc.uiMeterGr != 0;
    for (int i = 0; i < 2; ++i) meterModes[i].setToggleState ((i == 1) == meter.showGr, juce::dontSendNotification);

    // controls that currently do nothing are dimmed
    auto enable = [this] (int i, bool on)
    {
        if (knobs[i].slider.isEnabled() != on) { knobs[i].slider.setEnabled (on); knobs[i].slider.repaint(); }
    };
    enable (4, ! autoRelease.getToggleState());
    enable (5, ! autoMakeup.getToggleState());
    enable (6, mode != glubus::modern);
    if (presets.getText() != proc.presetName)
        presets.setText (proc.presetName, juce::dontSendNotification);

    if (retro != look.retro || ! face.isVisible() || panel.findColour (juce::Label::textColourId) != look.ink())
    {
        look.retro = face.retro = meter.retro = retro;
        look.apply();
        sendLookAndFeelChange();
        panel.repaint();
    }
}

void GluBusEditor::timerCallback()
{
    const double now = juce::Time::getMillisecondCounterHiRes();
    const float dt = (float) ((now - lastTick) * 0.001);
    lastTick = now;
    refresh(); // follows automation and project recall

    if (const unsigned b = proc.blocks; b != lastBlocks) { lastBlocks = b; lastBlockTime = now; }
    const bool running = now - lastBlockTime < 300;
    const float gr = proc.meterGr.exchange (0.0f);
    grHeld = running ? (gr > 0 || dt > 0.03f ? gr : grHeld * 0.9f) : 0.0f;
    meter.advance (running ? proc.meterVu.load() : 0.0f, grHeld, dt);

    const float ease = 1.0f - std::exp (-dt / 0.05f);
    for (auto& k : knobs)
    {
        auto& s = k.slider;
        const float real = (float) s.valueToProportionOfLength (s.getValue());
        float next = s.shown < 0 || s.isMouseButtonDown() ? real : s.shown + ease * (real - s.shown);
        if (std::abs (real - next) < 0.001f) next = real;
        if (std::abs (next - s.shown) > 1.0e-5f) { s.shown = next; s.repaint(); }
    }

    // while auto makeup is on, the knob caption shows the gain actually applied
    const auto caption = autoMakeup.getToggleState() ? "Auto +" + juce::String (proc.autoGainDb.load(), 1)
                                                     : juce::String ("Makeup");
    knobs[5].name.setText (caption, juce::dontSendNotification);
}
