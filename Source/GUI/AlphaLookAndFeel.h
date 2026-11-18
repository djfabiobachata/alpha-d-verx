#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace alpha
{

namespace colours
{
    inline const juce::Colour background   { 0xff050806 };
    inline const juce::Colour chassis      { 0xff0b120e };
    inline const juce::Colour panel        { 0xff0f1a14 };
    inline const juce::Colour panelLight   { 0xff18291f };
    inline const juce::Colour panelEdge    { 0xff2b4d38 };
    inline const juce::Colour header       { 0xff1e7a44 };
    inline const juce::Colour headerText   { 0xff04140a };
    inline const juce::Colour phosphor     { 0xff3dff86 };
    inline const juce::Colour phosphorDim  { 0xff1c9a4d };
    inline const juce::Colour phosphorDeep { 0xff0d4a26 };
    inline const juce::Colour text         { 0xffc4f5d2 };
    inline const juce::Colour textDim      { 0xff6aa382 };
    inline const juce::Colour crt          { 0xff020c06 };
    inline const juce::Colour knob         { 0xff151917 };
    inline const juce::Colour metal        { 0xff8c9a92 };
    inline const juce::Colour warn         { 0xffffb347 };
    inline const juce::Colour reverbTrace  { 0xffb6ff3d };
}

namespace fonts
{
    juce::Font label   (float size, bool bold = true);
    juce::Font mono    (float size, bool bold = true);
    juce::Font stencil (float size);
}

class AlphaLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    AlphaLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float startAngle, float endAngle, juce::Slider&) override;

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool highlighted, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int buttonHeight) override;

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;

    juce::Font getPopupMenuFont() override;
    juce::Font getSliderPopupFont (juce::Slider&) override;
    int getSliderPopupPlacement (juce::Slider&) override;

    void drawBubble (juce::Graphics&, juce::BubbleComponent&, const juce::Point<float>& tip,
                     const juce::Rectangle<float>& body) override;

    static void drawBigDial (juce::Graphics&, juce::Rectangle<float> area, float pos,
                             float startAngle, float endAngle, bool enabled);
    static void drawKnob (juce::Graphics&, juce::Rectangle<float> area, float pos,
                          float startAngle, float endAngle, bool enabled, bool bipolar);
};

} // namespace alpha
