#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "GUI/AlphaLookAndFeel.h"
#include "GUI/Widgets.h"

/** All controls live in a fixed 1000 x 680 "faceplate" that is scaled to the window size. */
class AlphaFaceplate final : public juce::Component, private juce::Timer
{
public:
    static constexpr int baseWidth = 1000, baseHeight = 680;

    explicit AlphaFaceplate (AlphaDVerxProcessor&);
    ~AlphaFaceplate() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    struct Knob
    {
        juce::Slider slider;
        std::unique_ptr<SliderAttachment> attachment;
        juce::String caption;
    };

    void timerCallback() override;
    void setupKnob (Knob&, const juce::String& paramId, const juce::String& caption, bool big = false, bool bipolar = false);
    void setupToggle (juce::TextButton&, std::unique_ptr<ButtonAttachment>&, const juce::String& paramId,
                      const juce::String& text, juce::Colour led);
    void buildChassis();
    void refreshPresetBox();

    AlphaDVerxProcessor& proc;
    alpha::AlphaLookAndFeel lnf;
    juce::Image chassisImage;
    float chassisScale = 0.0f;     // physical pixels per faceplate unit of the cached chassis

    // top bar
    juce::ComboBox presetBox;
    juce::TextButton prevPreset { "<" }, nextPreset { ">" };
    Knob inGain, outGain;
    alpha::LedLadder inMeter, outMeter;

    // DE-REVERB panel
    Knob amount;
    std::unique_ptr<alpha::ChoiceButtons> modeButtons;

    // ROOM METER panel
    alpha::VuMeter vu;
    Knob early, tail, presence;

    // DECAY panel
    alpha::DecayScope decayScope;
    alpha::SevenSegment t60Display;
    std::unique_ptr<alpha::ChoiceButtons> decayButtons;
    Knob decayTime;

    // BAND MATRIX
    alpha::SpectrumScope scope;
    std::array<Knob, alpha::kNumBands> bandKnobs;
    std::array<juce::TextButton, alpha::kNumBands> soloButtons, deltaButtons, bypassButtons;
    std::array<std::unique_ptr<ButtonAttachment>, alpha::kNumBands> soloAtt, deltaAtt, bypassAtt;
    std::array<juce::Label, alpha::kNumBands> bandRange;

    // OUTPUT strip
    std::unique_ptr<alpha::ChoiceButtons> monitorButtons;
    juce::TextButton linkButton, bypassButton;
    std::unique_ptr<ButtonAttachment> linkAtt, engineBypassAtt;
    alpha::Terminal terminal;

    int lastPresetCounter = -1;
    int tickCount = 0;

    // panel rectangles (faceplate coordinates)
    juce::Rectangle<int> rTop, rDereverb, rRoom, rDecay, rBands, rOutput;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AlphaFaceplate)
};

//==============================================================================
class AlphaDVerxEditor final : public juce::AudioProcessorEditor
{
public:
    explicit AlphaDVerxEditor (AlphaDVerxProcessor&);
    ~AlphaDVerxEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    AlphaFaceplate faceplate;
    juce::TooltipWindow tooltips { this, 600 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AlphaDVerxEditor)
};
