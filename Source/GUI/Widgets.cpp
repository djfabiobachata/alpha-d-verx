#include "Widgets.h"
#include "../PluginProcessor.h"
#include "../Parameters.h"

namespace alpha
{

//==============================================================================
// Chassis drawing helpers
//==============================================================================
namespace chassis
{
    void drawScrew (juce::Graphics& g, juce::Point<float> c, float r, float angle)
    {
        using namespace juce;
        g.setColour (Colours::black.withAlpha (0.6f));
        g.fillEllipse (c.x - r, c.y - r + 1.0f, r * 2.0f, r * 2.0f);
        ColourGradient head (Colour (0xff9aa79f), c.x - r * 0.5f, c.y - r * 0.6f,
                             Colour (0xff2c332f), c.x + r * 0.6f, c.y + r * 0.8f, true);
        g.setGradientFill (head);
        g.fillEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f);
        g.setColour (Colours::black.withAlpha (0.7f));
        g.drawEllipse (c.x - r, c.y - r, r * 2.0f, r * 2.0f, 0.8f);
        const float dx = std::cos (angle) * r * 0.75f, dy = std::sin (angle) * r * 0.75f;
        g.drawLine (c.x - dx, c.y - dy, c.x + dx, c.y + dy, juce::jmax (1.0f, r * 0.3f));
    }

    void drawPanel (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title)
    {
        using namespace juce;
        // outer shadow
        g.setColour (Colours::black.withAlpha (0.65f));
        g.fillRoundedRectangle (r.translated (0.0f, 3.0f).expanded (1.0f), 6.0f);

        ColourGradient body (colours::panelLight, r.getX(), r.getY(), colours::panel, r.getX(), r.getBottom(), false);
        g.setGradientFill (body);
        g.fillRoundedRectangle (r, 5.0f);

        g.setColour (colours::panelEdge);
        g.drawRoundedRectangle (r.reduced (0.5f), 5.0f, 1.4f);
        g.setColour (Colours::white.withAlpha (0.06f));
        g.drawHorizontalLine ((int) r.getY() + 2, r.getX() + 6.0f, r.getRight() - 6.0f);

        // screws
        const float sr = 4.2f, in = 9.0f;
        Random rnd ((int64) (r.getX() * 31.0f + r.getY() * 7.0f));
        drawScrew (g, { r.getX() + in, r.getY() + in }, sr, rnd.nextFloat() * 3.0f);
        drawScrew (g, { r.getRight() - in, r.getY() + in }, sr, rnd.nextFloat() * 3.0f);
        drawScrew (g, { r.getX() + in, r.getBottom() - in }, sr, rnd.nextFloat() * 3.0f);
        drawScrew (g, { r.getRight() - in, r.getBottom() - in }, sr, rnd.nextFloat() * 3.0f);

        if (title.isNotEmpty())
        {
            auto strip = Rectangle<float> (r.getX() + 20.0f, r.getY() + 5.0f, r.getWidth() - 40.0f, 18.0f);
            g.setColour (Colours::black.withAlpha (0.5f));
            g.fillRoundedRectangle (strip.translated (0.0f, 1.0f), 2.0f);
            ColourGradient hg (colours::header.brighter (0.15f), strip.getX(), strip.getY(),
                               colours::header.darker (0.35f), strip.getX(), strip.getBottom(), false);
            g.setGradientFill (hg);
            g.fillRoundedRectangle (strip, 2.0f);
            g.setColour (colours::headerText);
            g.setFont (fonts::stencil (12.5f));
            g.drawText (title, strip, Justification::centred);
        }
    }

    void drawSubPanel (juce::Graphics& g, juce::Rectangle<float> r)
    {
        using namespace juce;
        g.setColour (Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (Colours::black.withAlpha (0.8f));
        g.drawRoundedRectangle (r, 4.0f, 1.0f);
        g.setColour (Colours::white.withAlpha (0.05f));
        g.drawHorizontalLine ((int) r.getBottom(), r.getX() + 4.0f, r.getRight() - 4.0f);
    }

    void drawGrill (juce::Graphics& g, juce::Rectangle<float> r)
    {
        using namespace juce;
        g.setColour (Colours::black.withAlpha (0.6f));
        g.fillRoundedRectangle (r.translated (0.0f, 2.0f), 5.0f);
        ColourGradient bg (colours::header.darker (0.2f), r.getX(), r.getY(), colours::phosphorDeep, r.getX(), r.getBottom(), false);
        g.setGradientFill (bg);
        g.fillRoundedRectangle (r, 5.0f);
        const int slots = (int) (r.getWidth() / 7.0f);
        const float w = r.getWidth() / (float) slots;
        for (int i = 1; i < slots - 0; ++i)
        {
            auto s = Rectangle<float> (r.getX() + w * (float) i - 2.0f, r.getY() + 6.0f, 3.5f, r.getHeight() - 12.0f);
            g.setColour (Colours::black.withAlpha (0.85f));
            g.fillRoundedRectangle (s, 1.5f);
            g.setColour (Colours::white.withAlpha (0.08f));
            g.drawVerticalLine ((int) s.getRight(), s.getY() + 1.0f, s.getBottom() - 1.0f);
        }
        g.setColour (Colours::black);
        g.drawRoundedRectangle (r, 5.0f, 1.2f);
    }

    void drawLabel (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> r, float size, juce::Justification j)
    {
        g.setFont (fonts::label (size));
        g.setColour (juce::Colours::black.withAlpha (0.7f));
        g.drawText (text, r.translated (0.0f, 1.0f), j);
        g.setColour (colours::text);
        g.drawText (text, r, j);
    }

    void drawLogo (juce::Graphics& g, juce::Rectangle<float> r)
    {
        using namespace juce;
        GlyphArrangement ga;
        const auto font = fonts::stencil (r.getHeight() * 0.78f);
        ga.addFittedText (font, "ALPHA D-VERX", r.getX(), r.getY(), r.getWidth(), r.getHeight() * 0.80f,
                          Justification::centredLeft, 1, 1.0f);
        Path p;
        ga.createPath (p);

        g.setColour (Colours::black.withAlpha (0.8f));
        g.fillPath (p, AffineTransform::translation (2.0f, 3.0f));
        g.setColour (Colours::black);
        g.strokePath (p, PathStrokeType (3.5f, PathStrokeType::curved, PathStrokeType::rounded));

        const auto b = p.getBounds();
        ColourGradient fill (Colour (0xffe6fff0), b.getX(), b.getY(), Colour (0xff7fb894), b.getX(), b.getBottom(), false);
        g.setGradientFill (fill);
        g.fillPath (p);

        g.setColour (colours::phosphor.withAlpha (0.9f));
        g.setFont (fonts::mono (10.0f));
        g.drawText ("SPECTRAL DE-REVERB PROCESSOR", Rectangle<float> (b.getX() + 2.0f, b.getBottom() + 2.0f, b.getWidth(), 12.0f),
                    Justification::centredLeft);
    }

    void drawNoise (juce::Graphics& g, juce::Rectangle<int> area, float amount)
    {
        juce::Random rnd (1234);
        const int n = (int) ((float) (area.getWidth() * area.getHeight()) * amount / 40.0f);
        for (int i = 0; i < n; ++i)
        {
            const int x = area.getX() + rnd.nextInt (area.getWidth());
            const int y = area.getY() + rnd.nextInt (area.getHeight());
            g.setColour (rnd.nextBool() ? juce::Colours::white.withAlpha (0.025f) : juce::Colours::black.withAlpha (0.08f));
            g.fillRect (x, y, 1, 1);
        }
    }
}

//==============================================================================
// ChoiceButtons
//==============================================================================
ChoiceButtons::ChoiceButtons (juce::RangedAudioParameter& param, const juce::StringArray& labels, bool isVertical)
    : parameter (param), vertical (isVertical)
{
    for (int i = 0; i < labels.size(); ++i)
    {
        auto* b = buttons.add (new juce::TextButton (labels[i]));
        b->setClickingTogglesState (false);
        b->onClick = [this, i] { if (attachment) attachment->setValueAsCompleteGesture ((float) i); };
        addAndMakeVisible (b);
    }

    attachment = std::make_unique<juce::ParameterAttachment> (parameter, [this] (float v)
    {
        const int idx = juce::roundToInt (v);
        for (int i = 0; i < buttons.size(); ++i)
            buttons[i]->setToggleState (i == idx, juce::dontSendNotification);
    });
    attachment->sendInitialUpdate();
}

void ChoiceButtons::setLedColour (juce::Colour c)
{
    for (auto* b : buttons)
        b->getProperties().set ("ledColour", (juce::int64) c.getARGB());
}

void ChoiceButtons::resized()
{
    auto r = getLocalBounds();
    const int n = juce::jmax (1, buttons.size());
    for (int i = 0; i < buttons.size(); ++i)
    {
        if (vertical)
            buttons[i]->setBounds (r.removeFromTop (getHeight() / n).reduced (0, 2));
        else
            buttons[i]->setBounds (r.removeFromLeft (getWidth() / n).reduced (2, 0));
    }
}

//==============================================================================
// VU meter (gain reduction)
//==============================================================================
VuMeter::VuMeter (AlphaDVerxProcessor& p) : proc (p) {}

float VuMeter::Geometry::dbToAngle (float db) const noexcept
{
    const float t = std::sqrt (juce::jlimit (0.0f, 1.0f, -db / 24.0f));
    return aMax - t * (aMax - aMin);
}

juce::Point<float> VuMeter::Geometry::at (float r, float a) const noexcept
{
    return { pivot.x + r * std::sin (a), pivot.y - r * std::cos (a) };
}

VuMeter::Geometry VuMeter::geometry() const
{
    Geometry geo;
    geo.face   = getLocalBounds().toFloat().reduced (8.0f);
    geo.pivot  = { geo.face.getCentreX(), geo.face.getBottom() + geo.face.getHeight() * 0.55f };
    geo.radius = geo.face.getHeight() * 1.30f;
    return geo;
}

void VuMeter::tick()
{
    const float target = juce::jlimit (-24.0f, 0.0f, proc.engine.getReductionDb());
    const float coef = target < needle ? 0.36f : 0.15f;
    needle += (target - needle) * coef;

    if (needle < peakHold) { peakHold = needle; holdTicks = 45; }
    else if (--holdTicks < 0) peakHold += (needle - peakHold) * 0.06f;

    // only repaint when the needle has moved by a visible amount
    Geometry geo;
    if (std::abs (geo.dbToAngle (needle) - geo.dbToAngle (drawnNeedle)) > 0.002f
        || std::abs (geo.dbToAngle (peakHold) - geo.dbToAngle (drawnPeak)) > 0.004f)
        repaint();
}

void VuMeter::renderFace (juce::Graphics& g)
{
    using namespace juce;
    auto r = getLocalBounds().toFloat();
    const auto geo = geometry();
    const auto& fr = geo.face;

    g.setColour (Colours::black);
    g.fillRoundedRectangle (r, 6.0f);
    ColourGradient bez (Colour (0xff3a463f), r.getX(), r.getY(), Colour (0xff0d120f), r.getX(), r.getBottom(), false);
    g.setGradientFill (bez);
    g.fillRoundedRectangle (r.reduced (2.0f), 5.0f);

    ColourGradient fg (Colour (0xffd9f5d9), fr.getCentreX(), fr.getBottom() - fr.getHeight() * 0.2f,
                       Colour (0xff86b590), fr.getX(), fr.getY(), true);
    g.setGradientFill (fg);
    g.fillRoundedRectangle (fr, 3.0f);

    Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (fr.toNearestInt());

    {
        Path zone;
        zone.addCentredArc (geo.pivot.x, geo.pivot.y, geo.radius * 0.93f, geo.radius * 0.93f, 0.0f,
                            geo.dbToAngle (-24.0f), geo.dbToAngle (-10.0f), true);
        g.setColour (colours::phosphorDeep.withAlpha (0.8f));
        g.strokePath (zone, PathStrokeType (geo.radius * 0.05f));
    }
    {
        Path arc;
        arc.addCentredArc (geo.pivot.x, geo.pivot.y, geo.radius * 0.88f, geo.radius * 0.88f, 0.0f, Geometry::aMin, Geometry::aMax, true);
        g.setColour (Colour (0xff0a1a10));
        g.strokePath (arc, PathStrokeType (1.4f));
    }

    const float marks[] = { 0, -1, -2, -3, -4, -6, -8, -10, -15, -20, -24 };
    g.setFont (fonts::mono (jmax (8.0f, fr.getHeight() * 0.10f)));
    for (float m : marks)
    {
        const float a = geo.dbToAngle (m);
        const bool major = (m == 0 || m == -2 || m == -4 || m == -6 || m == -10 || m == -15 || m == -24);
        g.setColour (Colour (0xff0a1a10));
        g.drawLine (Line<float> (geo.at (geo.radius * 0.88f, a), geo.at (geo.radius * (major ? 0.98f : 0.94f), a)), major ? 1.6f : 1.0f);
        if (major)
            g.drawText (String ((int) -m), Rectangle<float> (26.0f, 12.0f).withCentre (geo.at (geo.radius * 1.065f, a)), Justification::centred);
    }

    g.setColour (Colour (0xff0a1a10).withAlpha (0.85f));
    g.setFont (fonts::stencil (jmax (8.0f, fr.getHeight() * 0.11f)));
    g.drawText ("REDUCTION  dB", fr.withTrimmedTop (fr.getHeight() * 0.52f).withHeight (fr.getHeight() * 0.16f), Justification::centred);
    g.setFont (fonts::mono (jmax (7.0f, fr.getHeight() * 0.08f)));
    g.drawText ("ALPHA D-VERX", fr.withTrimmedTop (fr.getHeight() * 0.67f).withHeight (fr.getHeight() * 0.12f), Justification::centred);
}

void VuMeter::renderGlass (juce::Graphics& g)
{
    using namespace juce;
    const auto fr = geometry().face;
    ColourGradient gl (Colours::white.withAlpha (0.20f), fr.getX(), fr.getY(),
                       Colours::white.withAlpha (0.0f), fr.getX(), fr.getCentreY(), false);
    g.setGradientFill (gl);
    g.fillRect (fr.withHeight (fr.getHeight() * 0.45f));

    auto cover = Rectangle<float> (fr.getWidth() * 0.34f, fr.getHeight() * 0.18f)
                     .withCentre ({ fr.getCentreX(), fr.getBottom() - fr.getHeight() * 0.06f });
    g.setColour (Colour (0xff141a16));
    g.fillRoundedRectangle (cover, 3.0f);
    g.setColour (colours::panelEdge);
    g.drawRoundedRectangle (cover, 3.0f, 1.0f);
}

void VuMeter::paint (juce::Graphics& g)
{
    using namespace juce;
    face.draw (g, getLocalBounds(), [this] (Graphics& fg) { renderFace (fg); });

    const auto geo = geometry();
    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (geo.face.toNearestInt());

        g.setColour (colours::phosphorDeep.withAlpha (0.7f));
        const float pa = geo.dbToAngle (peakHold);
        g.drawLine (Line<float> (geo.at (geo.radius * 0.80f, pa), geo.at (geo.radius * 0.90f, pa)), 2.0f);

        const float a = geo.dbToAngle (needle);
        g.setColour (Colours::black.withAlpha (0.25f));
        g.drawLine (Line<float> (geo.at (geo.radius * 0.15f, a).translated (2.0f, 2.0f), geo.at (geo.radius * 0.97f, a).translated (2.0f, 2.0f)), 1.8f);
        g.setColour (Colour (0xff050505));
        g.drawLine (Line<float> (geo.at (geo.radius * 0.15f, a), geo.at (geo.radius * 0.97f, a)), 1.6f);
    }

    glass.draw (g, getLocalBounds(), [this] (Graphics& gg) { renderGlass (gg); });
    drawnNeedle = needle;
    drawnPeak   = peakHold;
}

//==============================================================================
// LED ladder
//==============================================================================
LedLadder::LedLadder (std::atomic<float>& src, juce::String l) : source (src), label (std::move (l)) {}

int LedLadder::litSegments (float db) const noexcept
{
    int n = 0;
    for (int i = 0; i < numSegments; ++i)
        if (db >= -54.0f + 60.0f * (float) i / (float) (numSegments - 1))
            n = i + 1;
    return n;
}

void LedLadder::tick()
{
    const float v = source.load();
    level = v > level ? v : juce::jmax (v, level - 2.1f);
    if (litSegments (level) != drawnLit)
        repaint();
}

void LedLadder::paint (juce::Graphics& g)
{
    using namespace juce;
    auto r = getLocalBounds().toFloat();
    auto text = label.isNotEmpty() ? r.removeFromBottom (12.0f) : Rectangle<float>();

    g.setColour (Colours::black);
    g.fillRoundedRectangle (r, 3.0f);

    const int lit = litSegments (level);
    const float h = (r.getHeight() - 6.0f) / (float) numSegments;
    for (int i = 0; i < numSegments; ++i)
    {
        const float db = -54.0f + 60.0f * (float) i / (float) (numSegments - 1);
        const bool on = i < lit;
        const Colour c = db > 0.0f ? colours::warn : (db > -12.0f ? colours::reverbTrace : colours::phosphor);
        g.setColour (on ? c : c.withAlpha (0.08f));
        g.fillRect (Rectangle<float> (r.getX() + 3.0f, r.getBottom() - 3.0f - h * (float) (i + 1), r.getWidth() - 6.0f, h - 1.5f));
    }

    if (label.isNotEmpty())
    {
        g.setFont (fonts::label (8.5f));
        g.setColour (colours::textDim);
        g.drawText (label, text, Justification::centred);
    }
    drawnLit = lit;
}

//==============================================================================
// Spectrum scope
//==============================================================================
SpectrumScope::SpectrumScope (AlphaDVerxProcessor& p, juce::AudioProcessorValueTreeState& s)
    : proc (p), state (s)
{
    for (int i = 0; i < 5; ++i)
        xoverParams[(size_t) i] = state.getParameter (ids::crossover (i));
    for (int b = 0; b < 6; ++b)
    {
        strengthValues[(size_t) b] = state.getRawParameterValue (ids::bandStrength (b));
        soloValues[(size_t) b]     = state.getRawParameterValue (ids::bandSolo (b));
        bypassValues[(size_t) b]   = state.getRawParameterValue (ids::bandBypass (b));
    }
    smIn.fill (-120.0f); smOut.fill (-120.0f); smRev.fill (-120.0f);
    pIn.preallocateSpace (3 * 170);
    pInFill.preallocateSpace (3 * 175);
    pOut.preallocateSpace (3 * 170);
    pRev.preallocateSpace (3 * 170);
}

float SpectrumScope::freqToX (float f) const
{
    return 6.0f + ((float) getWidth() - 12.0f) * std::log10 (juce::jlimit (20.0f, 20000.0f, f) / 20.0f) / 3.0f;
}

float SpectrumScope::xToFreq (float x) const
{
    return 20.0f * std::pow (1000.0f, juce::jlimit (0.0f, 1.0f, (x - 6.0f) / ((float) getWidth() - 12.0f)));
}

float SpectrumScope::dbToY (float db) const
{
    const float top = 16.0f, bottom = (float) getHeight() - 14.0f;
    return juce::jmap (juce::jlimit (-96.0f, 0.0f, db), -96.0f, 0.0f, bottom, top);
}

void SpectrumScope::resized()
{
    grid.invalidate();
    overlay.invalidate();
    for (int i = 0; i < 160; ++i)
        xs[(size_t) i] = freqToX (proc.engine.getDisplayFrequency (i));
}

void SpectrumScope::renderGrid (juce::Graphics& g)
{
    using namespace juce;
    auto r = getLocalBounds().toFloat();

    g.setColour (Colours::black);
    g.fillRoundedRectangle (r, 5.0f);
    ColourGradient crt (Colour (0xff06200f), r.getCentreX(), r.getCentreY(), colours::crt, r.getX(), r.getY(), true);
    g.setGradientFill (crt);
    g.fillRoundedRectangle (r.reduced (2.0f), 4.0f);

    g.setFont (fonts::mono (9.0f, false));
    for (float f : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
    {
        const float x = freqToX (f);
        g.setColour (colours::phosphor.withAlpha (0.10f));
        g.drawVerticalLine ((int) x, 14.0f, r.getBottom() - 12.0f);
        g.setColour (colours::phosphorDim.withAlpha (0.7f));
        g.drawText (f >= 1000.0f ? String ((int) (f / 1000.0f)) + "k" : String ((int) f),
                    Rectangle<float> (x - 15.0f, r.getBottom() - 13.0f, 30.0f, 11.0f), Justification::centred);
    }
    for (float db = -84.0f; db < 0.0f; db += 12.0f)
    {
        g.setColour (colours::phosphor.withAlpha (0.08f));
        g.drawHorizontalLine ((int) dbToY (db), 4.0f, r.getRight() - 4.0f);
    }

    const float bottom = r.getBottom() - 14.0f;
    g.setFont (fonts::mono (9.0f));
    auto lg = Rectangle<float> (r.getRight() - 196.0f, bottom - 13.0f, 186.0f, 11.0f);
    g.setColour (colours::phosphorDim);  g.drawText ("IN",         lg.removeFromLeft (30.0f), Justification::centredRight);
    g.setColour (colours::reverbTrace);  g.drawText ("REVERB EST", lg.removeFromLeft (80.0f), Justification::centredRight);
    g.setColour (colours::phosphor);     g.drawText ("OUT",        lg.removeFromLeft (40.0f), Justification::centredRight);
}

void SpectrumScope::renderOverlay (juce::Graphics& g)
{
    using namespace juce;
    const auto r = getLocalBounds().toFloat();
    g.setColour (Colours::black.withAlpha (0.18f));
    for (int y = 3; y < getHeight() - 2; y += 3)
        g.drawHorizontalLine (y, 3.0f, r.getRight() - 3.0f);
    ColourGradient gl (Colours::white.withAlpha (0.06f), 0.0f, 0.0f, Colours::white.withAlpha (0.0f), 0.0f, r.getHeight() * 0.5f, false);
    g.setGradientFill (gl);
    g.fillRoundedRectangle (r.reduced (3.0f).withHeight (r.getHeight() * 0.5f), 4.0f);
    g.setColour (colours::panelEdge);
    g.drawRoundedRectangle (r.reduced (1.0f), 5.0f, 1.2f);
}

void SpectrumScope::tick()
{
    float maxDelta = 0.0f;
    auto smooth = [&maxDelta] (float& s, float v)
    {
        const float before = s;
        s = v > s ? s + (v - s) * 0.6f : s + (v - s) * 0.18f;
        maxDelta = juce::jmax (maxDelta, std::abs (s - before));
    };

    for (int i = 0; i < 160; ++i)
    {
        smooth (smIn[(size_t) i],  proc.engine.displayIn[(size_t) i].load (std::memory_order_relaxed));
        smooth (smOut[(size_t) i], proc.engine.displayOut[(size_t) i].load (std::memory_order_relaxed));
        smooth (smRev[(size_t) i], proc.engine.displayReverb[(size_t) i].load (std::memory_order_relaxed));
    }

    // parameters that change the picture (band edges, strengths, solo, bypass)
    juce::uint64 h = 1469598103934665603ull;
    auto mix = [&h] (float v) { h = (h ^ (juce::uint64) juce::roundToInt (v * 100.0f)) * 1099511628211ull; };
    for (auto* x : xoverParams)    mix (x->getValue() * 1000.0f);
    for (auto* v : strengthValues) mix (v->load());
    for (auto* v : soloValues)     mix (v->load());
    for (auto* v : bypassValues)   mix (v->load());

    if (maxDelta > 0.15f || h != drawnStateHash)
        repaint();
}

void SpectrumScope::paint (juce::Graphics& g)
{
    using namespace juce;
    grid.draw (g, getLocalBounds(), [this] (Graphics& gg) { renderGrid (gg); });

    const auto r = getLocalBounds().toFloat();
    const float bottom = r.getBottom() - 14.0f;

    // band regions
    std::array<float, 7> edges {};
    edges[0] = freqToX (20.0f);
    for (int i = 0; i < 5; ++i)
        edges[(size_t) i + 1] = freqToX (xoverParams[(size_t) i]->convertFrom0to1 (xoverParams[(size_t) i]->getValue()));
    edges[6] = freqToX (20000.0f);

    bool anySolo = false;
    for (auto* s : soloValues) anySolo = anySolo || s->load() > 0.5f;

    g.setFont (fonts::mono (9.5f));
    for (int b = 0; b < 6; ++b)
    {
        const float x0 = edges[(size_t) b], x1 = jmax (x0 + 1.0f, edges[(size_t) b + 1]);
        const float strength = strengthValues[(size_t) b]->load() / 200.0f;
        const bool byp  = bypassValues[(size_t) b]->load() > 0.5f;
        const bool solo = soloValues[(size_t) b]->load() > 0.5f;
        const bool muted = anySolo && ! solo;

        auto col = Rectangle<float> (x0, 14.0f, x1 - x0, bottom - 14.0f);
        if (! byp && ! muted)
        {
            const float hh = col.getHeight() * strength;
            g.setColour (colours::phosphor.withAlpha (0.07f));
            g.fillRect (col.withTop (bottom - hh));
            g.setColour (colours::phosphor.withAlpha (0.35f));
            g.drawHorizontalLine ((int) (bottom - hh), x0 + 1.0f, x1 - 1.0f);
        }
        if (muted)
        {
            g.setColour (Colours::black.withAlpha (0.45f));
            g.fillRect (col);
        }

        g.setColour (byp ? colours::warn.withAlpha (0.8f) : (solo ? colours::reverbTrace : colours::phosphorDim));
        if (x1 - x0 > 22.0f)
            g.drawText ("B" + String (b + 1) + (byp ? " BYP" : ""), Rectangle<float> (x0, 2.0f, x1 - x0, 12.0f), Justification::centred);
    }

    // curves (paths are rebuilt in place, no allocation once warmed up)
    pIn.clear(); pInFill.clear(); pOut.clear(); pRev.clear();
    for (int i = 0; i < 160; ++i)
    {
        const float x = xs[(size_t) i];
        const float yi = dbToY (smIn[(size_t) i]), yo = dbToY (smOut[(size_t) i]), yr = dbToY (smRev[(size_t) i]);
        if (i == 0)
        {
            pInFill.startNewSubPath (x, bottom); pInFill.lineTo (x, yi);
            pIn.startNewSubPath (x, yi); pOut.startNewSubPath (x, yo); pRev.startNewSubPath (x, yr);
        }
        else
        {
            pInFill.lineTo (x, yi); pIn.lineTo (x, yi); pOut.lineTo (x, yo); pRev.lineTo (x, yr);
        }
    }
    pInFill.lineTo (xs[159], bottom);
    pInFill.closeSubPath();

    g.setColour (colours::phosphorDeep.withAlpha (0.55f));
    g.fillPath (pInFill);
    g.setColour (colours::phosphorDim.withAlpha (0.6f));
    g.strokePath (pIn, PathStrokeType (1.0f));
    g.setColour (colours::reverbTrace.withAlpha (0.6f));
    g.strokePath (pRev, PathStrokeType (1.0f));
    g.setColour (colours::phosphor.withAlpha (0.22f));
    g.strokePath (pOut, PathStrokeType (3.0f));
    g.setColour (colours::phosphor);
    g.strokePath (pOut, PathStrokeType (1.4f));

    // crossover handles
    for (int i = 0; i < 5; ++i)
    {
        const float x = edges[(size_t) i + 1];
        const bool active = (i == dragging || i == hover);
        g.setColour (colours::phosphor.withAlpha (active ? 0.9f : 0.45f));
        g.fillRect (Rectangle<float> (x - (active ? 0.75f : 0.5f), 14.0f, active ? 1.5f : 1.0f, bottom - 14.0f));

        Path tri;
        tri.addTriangle (x - 5.0f, 14.0f, x + 5.0f, 14.0f, x, 21.0f);
        g.fillPath (tri);

        if (active)
        {
            const float f = xoverParams[(size_t) i]->convertFrom0to1 (xoverParams[(size_t) i]->getValue());
            const String txt = f >= 1000.0f ? String (f / 1000.0f, 2) + " kHz" : String (roundToInt (f)) + " Hz";
            auto box = Rectangle<float> (64.0f, 15.0f).withCentre ({ jlimit (36.0f, r.getRight() - 36.0f, x), 32.0f });
            g.setColour (colours::crt.withAlpha (0.9f));
            g.fillRoundedRectangle (box, 2.0f);
            g.setColour (colours::phosphor);
            g.drawRoundedRectangle (box, 2.0f, 1.0f);
            g.setFont (fonts::mono (10.5f));
            g.drawText (txt, box, Justification::centred);
        }
    }

    overlay.draw (g, getLocalBounds(), [this] (Graphics& gg) { renderOverlay (gg); });

    // remember what is on screen
    juce::uint64 h = 1469598103934665603ull;
    auto mix = [&h] (float v) { h = (h ^ (juce::uint64) juce::roundToInt (v * 100.0f)) * 1099511628211ull; };
    for (auto* x : xoverParams)    mix (x->getValue() * 1000.0f);
    for (auto* v : strengthValues) mix (v->load());
    for (auto* v : soloValues)     mix (v->load());
    for (auto* v : bypassValues)   mix (v->load());
    drawnStateHash = h;
}

int SpectrumScope::hitHandle (float x) const
{
    int best = -1;
    float bestDist = 7.0f;
    for (int i = 0; i < 5; ++i)
    {
        const float hx = freqToX (xoverParams[(size_t) i]->convertFrom0to1 (xoverParams[(size_t) i]->getValue()));
        const float d = std::abs (hx - x);
        if (d < bestDist) { bestDist = d; best = i; }
    }
    return best;
}

void SpectrumScope::mouseMove (const juce::MouseEvent& e)
{
    const int h = hitHandle ((float) e.x);
    if (h != hover)
    {
        hover = h;
        setMouseCursor (h >= 0 ? juce::MouseCursor::LeftRightResizeCursor : juce::MouseCursor::NormalCursor);
        repaint();
    }
}

void SpectrumScope::mouseDown (const juce::MouseEvent& e)
{
    dragging = hitHandle ((float) e.x);
    if (dragging >= 0)
        xoverParams[(size_t) dragging]->beginChangeGesture();
}

void SpectrumScope::mouseDrag (const juce::MouseEvent& e)
{
    if (dragging < 0)
        return;

    auto* p = xoverParams[(size_t) dragging];
    float f = xToFreq ((float) e.x);

    if (dragging > 0)
    {
        auto* lo = xoverParams[(size_t) dragging - 1];
        f = juce::jmax (f, lo->convertFrom0to1 (lo->getValue()) * 1.1f);
    }
    if (dragging < 4)
    {
        auto* hi = xoverParams[(size_t) dragging + 1];
        f = juce::jmin (f, hi->convertFrom0to1 (hi->getValue()) / 1.1f);
    }

    p->setValueNotifyingHost (p->convertTo0to1 (f));
    repaint();
}

void SpectrumScope::mouseUp (const juce::MouseEvent&)
{
    if (dragging >= 0)
        xoverParams[(size_t) dragging]->endChangeGesture();
    dragging = -1;
    repaint();
}

void SpectrumScope::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int h = hitHandle ((float) e.x);
    if (h >= 0)
    {
        auto* p = xoverParams[(size_t) h];
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->getDefaultValue());
        p->endChangeGesture();
    }
}

//==============================================================================
// Decay scope
//==============================================================================
DecayScope::DecayScope (AlphaDVerxProcessor& p) : proc (p) {}

void DecayScope::tick()
{
    t60 += (juce::jlimit (0.1f, 5.0f, proc.engine.getEstimatedT60()) - t60) * 0.12f;
    if (std::abs (t60 - drawnT60) > 0.005f)
    {
        layer.invalidate();
        repaint();
    }
}

void DecayScope::paint (juce::Graphics& g)
{
    layer.draw (g, getLocalBounds(), [this] (juce::Graphics& lg) { render (lg); });
}

void DecayScope::render (juce::Graphics& g)
{
    using namespace juce;
    drawnT60 = t60;
    auto r = getLocalBounds().toFloat();
    g.setColour (Colours::black);
    g.fillRoundedRectangle (r, 6.0f);
    auto screen = r.reduced (4.0f);
    ColourGradient crt (Colour (0xff072a14), screen.getCentreX(), screen.getCentreY(), colours::crt, screen.getX(), screen.getY(), true);
    g.setGradientFill (crt);
    g.fillRoundedRectangle (screen, 10.0f);

    auto plot = screen.reduced (10.0f, 9.0f);
    const float maxT = 3.0f;
    auto xOf = [&] (float t)  { return plot.getX() + plot.getWidth() * t / maxT; };
    auto yOf = [&] (float db) { return plot.getY() + plot.getHeight() * (-db / 70.0f); };

    g.setColour (colours::phosphor.withAlpha (0.10f));
    for (int i = 1; i < 6; ++i)  g.drawVerticalLine ((int) xOf ((float) i * 0.5f), plot.getY(), plot.getBottom());
    for (int i = 1; i < 7; ++i)  g.drawHorizontalLine ((int) yOf (-10.0f * (float) i), plot.getX(), plot.getRight());

    Path p;
    Random rnd (77);
    for (int i = 0; i <= 120; ++i)
    {
        const float t = maxT * (float) i / 120.0f;
        const float db = jmax (-70.0f, -60.0f * t / t60 + (rnd.nextFloat() - 0.5f) * 2.0f);
        const auto pt = Point<float> (xOf (t), yOf (db));
        if (i == 0) p.startNewSubPath (pt); else p.lineTo (pt);
    }
    g.setColour (colours::phosphor.withAlpha (0.2f));
    g.strokePath (p, PathStrokeType (4.0f));
    g.setColour (colours::phosphor);
    g.strokePath (p, PathStrokeType (1.4f));

    const float tx = xOf (jmin (t60, maxT));
    const float dashes[] = { 3.0f, 3.0f };
    g.setColour (colours::reverbTrace.withAlpha (0.7f));
    g.drawDashedLine (Line<float> (tx, plot.getY(), tx, plot.getBottom()), dashes, 2, 1.0f);
    g.drawDashedLine (Line<float> (plot.getX(), yOf (-60.0f), plot.getRight(), yOf (-60.0f)), dashes, 2, 1.0f);

    // marker dot where the envelope crosses -60 dB
    const Point<float> dot (tx, yOf (-60.0f));
    g.setColour (colours::phosphor.withAlpha (0.3f));
    g.fillEllipse (Rectangle<float> (10.0f, 10.0f).withCentre (dot));
    g.setColour (Colours::white.withAlpha (0.9f));
    g.fillEllipse (Rectangle<float> (3.5f, 3.5f).withCentre (dot));

    g.setFont (fonts::mono (9.0f));
    g.setColour (colours::phosphorDim);
    g.drawText ("-60dB", Rectangle<float> (plot.getRight() - 40.0f, yOf (-60.0f) - 12.0f, 40.0f, 11.0f), Justification::centredRight);
    g.drawText ("ROOM DECAY", Rectangle<float> (plot.getRight() - 80.0f, plot.getY(), 80.0f, 11.0f), Justification::centredRight);

    g.setColour (Colours::black.withAlpha (0.2f));
    for (int y = (int) screen.getY(); y < (int) screen.getBottom(); y += 3)
        g.drawHorizontalLine (y, screen.getX(), screen.getRight());
    ColourGradient gl (Colours::white.withAlpha (0.10f), screen.getX(), screen.getY(), Colours::white.withAlpha (0.0f), screen.getX(), screen.getCentreY(), false);
    g.setGradientFill (gl);
    g.fillRoundedRectangle (screen.withHeight (screen.getHeight() * 0.5f), 10.0f);
}

//==============================================================================
// Seven-segment display
//==============================================================================
void SevenSegment::paint (juce::Graphics& g)
{
    using namespace juce;
    auto r = getLocalBounds().toFloat();
    g.setColour (Colours::black);
    g.fillRoundedRectangle (r, 3.0f);
    g.setColour (Colour (0xff031208));
    g.fillRoundedRectangle (r.reduced (2.0f), 2.0f);
    g.setColour (colours::panelEdge);
    g.drawRoundedRectangle (r, 3.0f, 1.0f);

    // a b c d e f g
    auto segmentsFor = [] (juce_wchar ch) -> int
    {
        switch (ch)
        {
            case '0': return 0b0111111; case '1': return 0b0000110; case '2': return 0b1011011;
            case '3': return 0b1001111; case '4': return 0b1100110; case '5': case 'S': case 's': return 0b1101101;
            case '6': return 0b1111101; case '7': return 0b0000111; case '8': return 0b1111111;
            case '9': return 0b1101111; case '-': return 0b1000000; case 'A': return 0b1110111;
            case 'U': return 0b0111110; case 't': return 0b1111000; case 'o': return 0b1011100;
            case 'E': return 0b1111001; case 'r': return 0b1010000; case 'H': return 0b1110110;
            case 'L': return 0b0111000; case 'n': return 0b1010100; case 'P': return 0b1110011;
            default:  return 0;
        }
    };

    // split into cells, attaching '.' to the previous cell
    struct Cell { int segs; bool dot; };
    std::vector<Cell> cells;
    for (auto ch : text)
    {
        if (ch == '.' && ! cells.empty()) { cells.back().dot = true; continue; }
        cells.push_back ({ segmentsFor (ch), false });
    }
    if (cells.empty())
        return;

    auto inner = r.reduced (6.0f, 5.0f);
    const float cw = inner.getWidth() / (float) cells.size();
    const float h = inner.getHeight();
    const float w = jmin (cw * 0.72f, h * 0.55f);
    const float t = jmax (2.0f, w * 0.17f);

    for (size_t i = 0; i < cells.size(); ++i)
    {
        const float x = inner.getX() + cw * (float) i + (cw - w) * 0.5f;
        const float y = inner.getY();
        const float sk = w * 0.12f;   // italic skew

        auto seg = [&] (int idx, Line<float> l)
        {
            const bool on = (cells[i].segs >> idx) & 1;
            auto skew = [&] (Point<float> p) { return Point<float> (p.x + sk * (1.0f - (p.y - y) / h), p.y); };
            Line<float> ls (skew (l.getStart()), skew (l.getEnd()));
            if (on)
            {
                g.setColour (colours::phosphor.withAlpha (0.25f));
                g.drawLine (ls, t * 2.2f);
                g.setColour (colours::phosphor);
            }
            else
                g.setColour (colours::phosphor.withAlpha (0.06f));
            g.drawLine (ls, t);
        };

        const float m = t * 0.7f;
        seg (0, { x + m, y,             x + w - m, y });
        seg (1, { x + w, y + m,         x + w,     y + h * 0.5f - m });
        seg (2, { x + w, y + h * 0.5f + m, x + w,  y + h - m });
        seg (3, { x + m, y + h,         x + w - m, y + h });
        seg (4, { x,     y + h * 0.5f + m, x,      y + h - m });
        seg (5, { x,     y + m,         x,         y + h * 0.5f - m });
        seg (6, { x + m, y + h * 0.5f,  x + w - m, y + h * 0.5f });

        g.setColour (cells[i].dot ? colours::phosphor : colours::phosphor.withAlpha (0.06f));
        g.fillEllipse (x + w + (cw - w) * 0.22f - t * 0.6f, y + h - t * 0.6f, t * 1.3f, t * 1.3f);
    }
}

//==============================================================================
// Terminal
//==============================================================================
Terminal::Terminal (AlphaDVerxProcessor& p) : proc (p) { refreshLines(); }

void Terminal::refreshLines()
{
    using namespace juce;
    auto& s = proc.apvts;
    const bool vocal  = s.getRawParameterValue (ids::mode)->load() > 0.5f;
    const bool autoD  = s.getRawParameterValue (ids::decayAuto)->load() > 0.5f;
    const bool byp    = s.getRawParameterValue (ids::bypass)->load() > 0.5f;
    const bool delta  = s.getRawParameterValue (ids::monitor)->load() > 0.5f;
    const float t60   = proc.engine.getEstimatedT60();
    const double sr   = proc.currentSampleRate.load();

    lines.clearQuick();
    lines.add ("D-VERX spectral engine ONLINE");
    lines.add (String ("Profile ") + (vocal ? "VOCAL" : "DIALOGUE") + "  Decay " + (autoD ? "AUTO " : "MAN ") + String (t60, 2) + "s");
    lines.add ("Latency " + String (proc.engine.getLatencySamples()) + " smp @ " + String (sr / 1000.0, 1) + " kHz");
    lines.add (byp ? "Status: ** BYPASSED **" : (delta ? "Status: monitoring REVERB delta" : "Status: processing voice"));
    lines.add ("System Version v" + String (JucePlugin_VersionString));
}

void Terminal::tick()
{
    cursor = ! cursor;
    if ((ticks++ % 2) == 0)
        refreshLines();
    repaint();
}

void Terminal::paint (juce::Graphics& g)
{
    using namespace juce;
    const auto r = getLocalBounds().toFloat();

    frame.draw (g, getLocalBounds(), [r] (Graphics& fg)
    {
        fg.setColour (Colours::black);
        fg.fillRoundedRectangle (r, 4.0f);
        fg.setColour (Colour (0xff021006));
        fg.fillRoundedRectangle (r.reduced (3.0f), 3.0f);
        fg.setColour (colours::panelEdge);
        fg.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.0f);
    });

    auto text = r.reduced (9.0f, 6.0f);
    const float lh = jmin (12.5f, text.getHeight() / (float) jmax (1, lines.size()));
    g.setFont (fonts::mono (jmin (11.0f, lh * 0.9f), false));
    g.setColour (colours::phosphor);
    for (int i = 0; i < lines.size(); ++i)
    {
        auto line = text.removeFromTop (lh);
        String s = lines[i];
        if (i == lines.size() - 1 && cursor) s << " _";
        g.drawText (s, line, Justification::centredLeft);
    }

    scan.draw (g, getLocalBounds(), [this, r] (Graphics& sg)
    {
        sg.setColour (Colours::black.withAlpha (0.25f));
        for (int y = 3; y < getHeight() - 2; y += 2)
            sg.drawHorizontalLine (y, 3.0f, r.getRight() - 3.0f);
    });
}

} // namespace alpha
