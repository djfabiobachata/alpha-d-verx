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
class VuMeter final : public juce::Component, private juce::Timer
{
public:
    explicit VuMeter (AlphaDVerxProcessor&);
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;
    AlphaDVerxProcessor& proc;
    float needle = 0.0f;   // dB of reduction, 0 .. -24
    float peakHold = 0.0f;
    int holdTicks = 0;
};

//==============================================================================
class LedLadder final : public juce::Component, private juce::Timer
{
public:
    LedLadder (std::atomic<float>& levelDb, juce::String label);
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;
    std::atomic<float>& source;
    juce::String label;
    float level = -100.0f;
};

//==============================================================================
/** CRT spectrum analyser with draggable crossover handles. */
class SpectrumScope final : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    SpectrumScope (AlphaDVerxProcessor&, juce::AudioProcessorValueTreeState&);
    ~SpectrumScope() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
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
    int dragging = -1, hover = -1;
    juce::Image grid;
};

//==============================================================================
/** Small CRT showing the current room decay envelope (T60). */
class DecayScope final : public juce::Component, private juce::Timer
{
public:
    explicit DecayScope (AlphaDVerxProcessor&);
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;
    AlphaDVerxProcessor& proc;
    float t60 = 0.8f;
    float sweep = 0.0f;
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
class Terminal final : public juce::Component, private juce::Timer
{
public:
    explicit Terminal (AlphaDVerxProcessor&);
    void paint (juce::Graphics&) override;

private:
    void timerCallback() override;
    AlphaDVerxProcessor& proc;
    bool cursor = true;
    int ticks = 0;
    juce::StringArray lines;
};

} // namespace alpha
