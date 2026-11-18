#include "AlphaLookAndFeel.h"

namespace alpha
{

//==============================================================================
namespace fonts
{
    juce::Font label (float size, bool bold)
    {
        return juce::Font (juce::FontOptions (juce::Font::getDefaultSansSerifFontName(), size,
                                              bold ? juce::Font::bold : juce::Font::plain));
    }

    juce::Font mono (float size, bool bold)
    {
        return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), size,
                                              bold ? juce::Font::bold : juce::Font::plain));
    }

    juce::Font stencil (float size)
    {
        return juce::Font (juce::FontOptions (juce::Font::getDefaultSansSerifFontName(), size, juce::Font::bold))
                   .withExtraKerningFactor (0.08f);
    }
}

namespace
{
    juce::Point<float> polar (juce::Point<float> c, float r, float angle)
    {
        return { c.x + r * std::sin (angle), c.y - r * std::cos (angle) };
    }

    void strokeGlowArc (juce::Graphics& g, juce::Point<float> c, float r, float a0, float a1,
                        float thickness, juce::Colour col)
    {
        juce::Path p;
        p.addCentredArc (c.x, c.y, r, r, 0.0f, a0, a1, true);
        g.setColour (col.withAlpha (0.18f));
        g.strokePath (p, juce::PathStrokeType (thickness * 3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (col.withAlpha (0.35f));
        g.strokePath (p, juce::PathStrokeType (thickness * 1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (col);
        g.strokePath (p, juce::PathStrokeType (thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void drawKnurledBody (juce::Graphics& g, juce::Point<float> c, float rBody, float rCap, float angle)
    {
        // drop shadow
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillEllipse (c.x - rBody * 1.02f, c.y - rBody * 0.94f, rBody * 2.12f, rBody * 2.12f);

        // skirt
        juce::ColourGradient skirt (juce::Colour (0xff2a302c), c.x, c.y - rBody,
                                    juce::Colour (0xff070908), c.x, c.y + rBody, false);
        g.setGradientFill (skirt);
        g.fillEllipse (c.x - rBody, c.y - rBody, rBody * 2.0f, rBody * 2.0f);

        // knurling (rotates with the knob)
        const int teeth = juce::jlimit (24, 72, (int) (rBody * 2.2f));
        for (int i = 0; i < teeth; ++i)
        {
            const float a = angle + juce::MathConstants<float>::twoPi * (float) i / (float) teeth;
            const float shade = 0.5f + 0.5f * std::cos (a + 0.6f);
            g.setColour (juce::Colour (0xff3a423d).interpolatedWith (juce::Colour (0xff0b0d0c), 1.0f - shade));
            g.drawLine (juce::Line<float> (polar (c, rCap * 1.04f, a), polar (c, rBody * 0.97f, a)), juce::jmax (1.0f, rBody * 0.045f));
        }

        g.setColour (juce::Colours::black);
        g.drawEllipse (c.x - rBody, c.y - rBody, rBody * 2.0f, rBody * 2.0f, 1.2f);

        // cap
        juce::ColourGradient cap (juce::Colour (0xff3b4540), c.x - rCap * 0.6f, c.y - rCap * 0.8f,
                                  juce::Colour (0xff0c0f0d), c.x + rCap * 0.5f, c.y + rCap, true);
        g.setGradientFill (cap);
        g.fillEllipse (c.x - rCap, c.y - rCap, rCap * 2.0f, rCap * 2.0f);
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.drawEllipse (c.x - rCap + 1.0f, c.y - rCap + 1.0f, rCap * 2.0f - 2.0f, rCap * 2.0f - 2.0f, 1.0f);
    }
}

//==============================================================================
AlphaLookAndFeel::AlphaLookAndFeel()
{
    using namespace juce;
    setColour (ResizableWindow::backgroundColourId, colours::background);
    setColour (PopupMenu::backgroundColourId, colours::crt);
    setColour (PopupMenu::textColourId, colours::phosphor);
    setColour (PopupMenu::highlightedBackgroundColourId, colours::phosphorDeep);
    setColour (PopupMenu::highlightedTextColourId, colours::phosphor.brighter (0.4f));
    setColour (ComboBox::textColourId, colours::phosphor);
    setColour (ComboBox::backgroundColourId, colours::crt);
    setColour (ComboBox::outlineColourId, colours::panelEdge);
    setColour (ComboBox::arrowColourId, colours::phosphorDim);
    setColour (Label::textColourId, colours::text);
    setColour (TextButton::textColourOffId, colours::textDim);
    setColour (TextButton::textColourOnId, colours::phosphor);
    setColour (TextButton::buttonColourId, colours::panelLight);
    setColour (TextButton::buttonOnColourId, colours::phosphorDeep);
    setColour (BubbleComponent::backgroundColourId, colours::crt);
    setColour (BubbleComponent::outlineColourId, colours::phosphorDim);
    setColour (TooltipWindow::backgroundColourId, colours::crt);
    setColour (TooltipWindow::textColourId, colours::phosphor);
    setColour (TooltipWindow::outlineColourId, colours::phosphorDim);
}

//==============================================================================
void AlphaLookAndFeel::drawBigDial (juce::Graphics& g, juce::Rectangle<float> area, float pos,
                                    float a0, float a1, bool enabled)
{
    using namespace juce;
    const float R = jmin (area.getWidth(), area.getHeight()) * 0.5f;
    const auto c = area.getCentre();
    const float angle = a0 + pos * (a1 - a0);

    // scale plate
    ColourGradient plate (Colour (0xff1b2a21), c.x, c.y - R, Colour (0xff07100b), c.x, c.y + R, false);
    g.setGradientFill (plate);
    g.fillEllipse (c.x - R, c.y - R, R * 2, R * 2);
    g.setColour (colours::panelEdge);
    g.drawEllipse (c.x - R + 1, c.y - R + 1, R * 2 - 2, R * 2 - 2, 1.5f);

    // ticks + numbers
    for (int i = 0; i <= 20; ++i)
    {
        const float t = (float) i / 20.0f;
        const float a = a0 + t * (a1 - a0);
        const bool major = (i % 2) == 0;
        const bool lit = t <= pos + 1.0e-4f && enabled;
        g.setColour (lit ? colours::phosphor : colours::textDim.withAlpha (0.7f));
        g.drawLine (Line<float> (polar (c, R * (major ? 0.70f : 0.73f), a), polar (c, R * 0.78f, a)), major ? 2.0f : 1.0f);

        if (major)
        {
            g.setFont (fonts::mono (R * 0.105f));
            const auto p = polar (c, R * 0.885f, a);
            g.setColour (lit ? colours::phosphor : colours::text.withAlpha (0.75f));
            g.drawText (String (i * 5), Rectangle<float> (R * 0.3f, R * 0.14f).withCentre (p), Justification::centred);
        }
    }

    // value arc
    g.setColour (Colours::black.withAlpha (0.6f));
    {
        Path track;
        track.addCentredArc (c.x, c.y, R * 0.64f, R * 0.64f, 0.0f, a0, a1, true);
        g.strokePath (track, PathStrokeType (R * 0.05f, PathStrokeType::curved, PathStrokeType::rounded));
    }
    if (enabled && pos > 0.001f)
        strokeGlowArc (g, c, R * 0.64f, a0, angle, R * 0.035f, colours::phosphor);

    drawKnurledBody (g, c, R * 0.54f, R * 0.40f, angle);

    // pointer
    g.setColour (colours::phosphor.withAlpha (0.25f));
    g.drawLine (Line<float> (polar (c, R * 0.10f, angle), polar (c, R * 0.50f, angle)), R * 0.07f);
    g.setColour (enabled ? colours::phosphor : colours::textDim);
    g.drawLine (Line<float> (polar (c, R * 0.12f, angle), polar (c, R * 0.50f, angle)), R * 0.03f);

    g.setColour (colours::text.withAlpha (0.8f));
    g.setFont (fonts::stencil (R * 0.10f));
    g.drawText ("D-VERX", Rectangle<float> (R * 0.6f, R * 0.14f).withCentre ({ c.x, c.y + R * 0.22f }), Justification::centred);
}

void AlphaLookAndFeel::drawKnob (juce::Graphics& g, juce::Rectangle<float> area, float pos,
                                 float a0, float a1, bool enabled, bool bipolar)
{
    using namespace juce;
    const float R = jmin (area.getWidth(), area.getHeight()) * 0.5f;
    const auto c = area.getCentre();
    const float angle = a0 + pos * (a1 - a0);

    for (int i = 0; i <= 10; ++i)
    {
        const float a = a0 + (float) i / 10.0f * (a1 - a0);
        g.setColour (colours::textDim.withAlpha (i % 5 == 0 ? 0.9f : 0.5f));
        g.drawLine (Line<float> (polar (c, R * 0.90f, a), polar (c, R * (i % 5 == 0 ? 1.0f : 0.97f), a)), i % 5 == 0 ? 1.6f : 1.0f);
    }

    {
        Path track;
        track.addCentredArc (c.x, c.y, R * 0.80f, R * 0.80f, 0.0f, a0, a1, true);
        g.setColour (Colours::black.withAlpha (0.7f));
        g.strokePath (track, PathStrokeType (R * 0.09f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    if (enabled)
    {
        const float from = bipolar ? (a0 + a1) * 0.5f : a0;
        if (std::abs (angle - from) > 0.01f)
            strokeGlowArc (g, c, R * 0.80f, jmin (from, angle), jmax (from, angle), R * 0.06f, colours::phosphor);
    }

    drawKnurledBody (g, c, R * 0.66f, R * 0.48f, angle);

    g.setColour (enabled ? colours::phosphor : colours::textDim);
    g.drawLine (Line<float> (polar (c, R * 0.14f, angle), polar (c, R * 0.60f, angle)), jmax (2.0f, R * 0.07f));
}

void AlphaLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                                         float pos, float a0, float a1, juce::Slider& s)
{
    const auto area = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (2.0f);
    const auto style = s.getProperties()["alphaStyle"].toString();

    if (style == "big")
        drawBigDial (g, area, pos, a0, a1, s.isEnabled());
    else
        drawKnob (g, area, pos, a0, a1, s.isEnabled(), (bool) s.getProperties()["bipolar"]);
}

//==============================================================================
void AlphaLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&,
                                             bool highlighted, bool down)
{
    using namespace juce;
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    const auto ledVar = b.getProperties()["ledColour"];
    const Colour led = ledVar.isVoid() ? colours::phosphor : Colour ((uint32) (int64) ledVar);

    // bezel
    g.setColour (Colours::black);
    g.fillRoundedRectangle (r.translated (0.0f, 1.5f), 3.0f);

    ColourGradient body (on ? led.withMultipliedBrightness (0.35f) : Colour (0xff222a25), r.getX(), r.getY(),
                         on ? led.withMultipliedBrightness (0.18f) : Colour (0xff0e1310), r.getX(), r.getBottom(), false);
    g.setGradientFill (body);
    g.fillRoundedRectangle (down ? r.translated (0.0f, 1.0f) : r, 3.0f);

    if (on)
    {
        g.setColour (led.withAlpha (0.25f));
        g.drawRoundedRectangle (r.expanded (1.0f), 4.0f, 2.0f);
    }

    g.setColour (highlighted ? colours::phosphorDim : Colour (0xff35443a));
    g.drawRoundedRectangle (r, 3.0f, 1.0f);

    // small LED lamp in the top-left corner
    const float d = jlimit (4.0f, 7.0f, r.getHeight() * 0.22f);
    auto lamp = Rectangle<float> (d, d).withPosition (r.getX() + 4.0f, r.getY() + 3.5f);
    if (on)
    {
        g.setColour (led.withAlpha (0.35f));
        g.fillEllipse (lamp.expanded (2.5f));
    }
    g.setColour (on ? led : Colour (0xff102017));
    g.fillEllipse (lamp);
    g.setColour (Colours::black.withAlpha (0.6f));
    g.drawEllipse (lamp, 0.8f);
}

juce::Font AlphaLookAndFeel::getTextButtonFont (juce::TextButton&, int h)
{
    return fonts::label (juce::jlimit (9.0f, 13.0f, (float) h * 0.42f));
}

void AlphaLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool down)
{
    const auto ledVar = b.getProperties()["ledColour"];
    const juce::Colour led = ledVar.isVoid() ? colours::phosphor : juce::Colour ((juce::uint32) (juce::int64) ledVar);
    g.setFont (getTextButtonFont (b, b.getHeight()));
    g.setColour (b.getToggleState() ? led : colours::textDim);
    auto r = b.getLocalBounds().withTrimmedLeft (8);
    if (down) r.translate (0, 1);
    g.drawFittedText (b.getButtonText(), r, juce::Justification::centred, 1);
}

//==============================================================================
void AlphaLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox&)
{
    using namespace juce;
    auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (1.0f);
    g.setColour (Colours::black);
    g.fillRoundedRectangle (r, 3.0f);
    ColourGradient glass (Colour (0xff04170c), r.getX(), r.getY(), Colour (0xff010603), r.getX(), r.getBottom(), false);
    g.setGradientFill (glass);
    g.fillRoundedRectangle (r.reduced (2.0f), 2.0f);
    g.setColour (colours::panelEdge);
    g.drawRoundedRectangle (r, 3.0f, 1.2f);

    // scanlines
    g.setColour (Colours::black.withAlpha (0.25f));
    for (float yy = r.getY() + 3.0f; yy < r.getBottom() - 2.0f; yy += 2.0f)
        g.drawHorizontalLine ((int) yy, r.getX() + 2.0f, r.getRight() - 2.0f);

    Path arrow;
    const float ax = r.getRight() - 14.0f, ay = r.getCentreY();
    arrow.addTriangle (ax - 4.0f, ay - 2.0f, ax + 4.0f, ay - 2.0f, ax, ay + 3.0f);
    g.setColour (colours::phosphorDim);
    g.fillPath (arrow);
}

juce::Font AlphaLookAndFeel::getComboBoxFont (juce::ComboBox& b)
{
    return fonts::mono (juce::jlimit (11.0f, 15.0f, (float) b.getHeight() * 0.5f));
}

void AlphaLookAndFeel::positionComboBoxText (juce::ComboBox& b, juce::Label& l)
{
    l.setBounds (8, 1, b.getWidth() - 28, b.getHeight() - 2);
    l.setFont (getComboBoxFont (b));
}

juce::Font AlphaLookAndFeel::getPopupMenuFont()                { return fonts::mono (14.0f); }
juce::Font AlphaLookAndFeel::getSliderPopupFont (juce::Slider&) { return fonts::mono (13.0f); }
int AlphaLookAndFeel::getSliderPopupPlacement (juce::Slider&)   { return juce::BubbleComponent::above; }

void AlphaLookAndFeel::drawBubble (juce::Graphics& g, juce::BubbleComponent&, const juce::Point<float>&,
                                   const juce::Rectangle<float>& body)
{
    g.setColour (colours::crt.withAlpha (0.95f));
    g.fillRoundedRectangle (body, 3.0f);
    g.setColour (colours::phosphorDim);
    g.drawRoundedRectangle (body, 3.0f, 1.0f);
}

} // namespace alpha
