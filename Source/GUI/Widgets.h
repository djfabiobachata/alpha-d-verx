#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "AlphaLookAndFeel.h"

class AlphaDVerxProcessor;

namespace alpha
{

//==============================================================================
/** Static drawing helpers used to build the cached chassis image. */
namespace chassis
{
    void drawScrew (juce::Graphics&, juce::Point<float> centre, float radius, float angle);
    void drawPanel (juce::Graphics&, juce::Rectangle<float> area, const juce::String& title);
    void drawSubPanel (juce::Graphics&, juce::Rectangle<float> area);
    void drawGrill (juce::Graphics&, juce::Rectangle<float> area);
    void drawLabel (juce::Graphics&, const juce::String& text, juce::Rectangle<float> area,
                    float size = 11.0f, juce::Justification j = juce::Justification::centred);
    void drawLogo (juce::Graphics&, juce::Rectangle<float> area);
    void drawNoise (juce::Graphics&, juce::Rectangle<int> area, float amount);
}

//==============================================================================
/** An image cache rendered at the context's physical pixel scale, so it can be
    blitted 1:1 (no resampling) on every frame. */
struct CachedLayer
{
    juce::Image image;
    float scale = 0.0f;
    bool dirty = true;

    void invalidate() noexcept { dirty = true; }

    template <typename RenderFn>
    void draw (juce::Graphics& g, juce::Rectangle<int> size, RenderFn&& render)
    {
        const float s = juce::jlimit (0.25f, 8.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
        if (dirty || image.isNull() || std::abs (s - scale) > 0.001f
            || image.getWidth()  != juce::jmax (1, juce::roundToInt ((float) size.getWidth()  * s))
            || image.getHeight() != juce::jmax (1, juce::roundToInt ((float) size.getHeight() * s)))
        {
            scale = s;
            image = juce::Image (juce::Image::ARGB,
                                 juce::jmax (1, juce::roundToInt ((float) size.getWidth()  * s)),
                                 juce::jmax (1, juce::roundToInt ((float) size.getHeight() * s)), true);
            juce::Graphics ig (image);
            ig.addTransform (juce::AffineTransform::scale (s));
            render (ig);
            dirty = false;
        }
        g.drawImageTransformed (image, juce::AffineTransform::scale (1.0f / scale));
    }
};

//==============================================================================
/** Widgets animated by the editor's single shared timer (no per-widget timers). */
class Animated
{
public:
    virtual ~Animated() = default;
    /** Called ~30 times per second. Must only repaint() when something visible changed. */
    virtual void tick() = 0;
};

//==============================================================================
/** Several LED buttons acting as a radio group bound to a choice / bool parameter. */
class ChoiceButtons final : public juce::Component
{
public:
    ChoiceButtons (juce::RangedAudioParameter& param, const juce::StringArray& labels, bool vertical);
    void resized() override;
    void setLedColour (juce::Colour c);

private:
    juce::RangedAudioParameter& parameter;
    juce::OwnedArray<juce::TextButton> buttons;
    std::unique_ptr<juce::ParameterAttachment> attachment;
    bool vertical;
};

//==============================================================================
class VuMeter final : public juce::Component, public Animated
{
public:
    explicit VuMeter (AlphaDVerxProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override { face.invalidate(); glass.invalidate(); }
    void tick() override;

private:
    struct Geometry
    {
        juce::Rectangle<float> face;
        juce::Point<float> pivot;
        float radius = 1.0f;
        static constexpr float aMin = -0.92f, aMax = 0.92f;
        float dbToAngle (float db) const noexcept;
        juce::Point<float> at (float r, float a) const noexcept;
    };
    Geometry geometry() const;
    void renderFace (juce::Graphics&);
    void renderGlass (juce::Graphics&);

    AlphaDVerxProcessor& proc;
    CachedLayer face, glass;
    float needle = 0.0f;   // dB of reduction, 0 .. -24
    float peakHold = 0.0f;
    float drawnNeedle = 1.0f, drawnPeak = 1.0f;
    int holdTicks = 0;
};

//==============================================================================
class LedLadder final : public juce::Component, public Animated
{
public:
    LedLadder (std::atomic<float>& levelDb, juce::String label);
    void paint (juce::Graphics&) override;
    void tick() override;

    static constexpr int numSegments = 18;

private:
    int litSegments (float db) const noexcept;
    std::atomic<float>& source;
    juce::String label;
    float level = -100.0f;
    int drawnLit = -1;
};

//==============================================================================
/** CRT spectrum analyser with draggable crossover handles. */
class SpectrumScope final : public juce::Component, public juce::SettableTooltipClient, public Animated
{
public:
    SpectrumScope (AlphaDVerxProcessor&, juce::AudioProcessorValueTreeState&);
    void tick() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    void renderGrid (juce::Graphics&);
    void renderOverlay (juce::Graphics&);
    float freqToX (float f) const;
    float xToFreq (float x) const;
    float dbToY (float db) const;
    int hitHandle (float x) const;

    AlphaDVerxProcessor& proc;
    juce::AudioProcessorValueTreeState& state;
    std::array<juce::RangedAudioParameter*, 5> xoverParams {};
    std::array<std::atomic<float>*, 6> strengthValues {};
    std::array<std::atomic<float>*, 6> soloValues {}, bypassValues {};

    std::array<float, 160> smIn {}, smOut {}, smRev {};
    std::array<float, 160> xs {};             // cached x position of each display bin
    int dragging = -1, hover = -1;
    CachedLayer grid, overlay;
    juce::Path pIn, pInFill, pOut, pRev;      // re-used, no per-frame allocation once warmed up
    juce::uint64 drawnStateHash = 0;
};

//==============================================================================
/** Small CRT showing the current room decay envelope (T60). */
class DecayScope final : public juce::Component, public Animated
{
public:
    explicit DecayScope (AlphaDVerxProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override { layer.invalidate(); }
    void tick() override;

private:
    void render (juce::Graphics&);
    AlphaDVerxProcessor& proc;
    CachedLayer layer;
    float t60 = 0.8f, drawnT60 = -1.0f;
};

//==============================================================================
class SevenSegment final : public juce::Component
{
public:
    void setText (const juce::String& t) { if (t != text) { text = t; repaint(); } }
    void paint (juce::Graphics&) override;

private:
    juce::String text { "0.00" };
};

//==============================================================================
class Terminal final : public juce::Component, public Animated
{
public:
    explicit Terminal (AlphaDVerxProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override { frame.invalidate(); scan.invalidate(); }
    void tick() override;      // called by the editor at ~2 Hz

private:
    void refreshLines();
    AlphaDVerxProcessor& proc;
    CachedLayer frame, scan;
    bool cursor = true;
    int ticks = 0;
    juce::StringArray lines;
};

} // namespace alpha
