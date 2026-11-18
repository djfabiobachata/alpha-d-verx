#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "DSP/DereverbEngine.h"

namespace alpha::ids
{
    inline const juce::String amount     { "amount" };
    inline const juce::String mode       { "mode" };
    inline const juce::String tail       { "tail" };
    inline const juce::String early      { "early" };
    inline const juce::String presence   { "presence" };
    inline const juce::String decayAuto  { "decayAuto" };
    inline const juce::String decayTime  { "decayTime" };
    inline const juce::String inputGain  { "inputGain" };
    inline const juce::String outputGain { "outputGain" };
    inline const juce::String monitor    { "monitor" };
    inline const juce::String link       { "stereoLink" };
    inline const juce::String bypass     { "bypass" };

    inline juce::String bandStrength (int b) { return "band" + juce::String (b + 1) + "Strength"; }
    inline juce::String bandSolo     (int b) { return "band" + juce::String (b + 1) + "Solo"; }
    inline juce::String bandDelta    (int b) { return "band" + juce::String (b + 1) + "Delta"; }
    inline juce::String bandBypass   (int b) { return "band" + juce::String (b + 1) + "Bypass"; }
    inline juce::String crossover    (int i) { return "xover" + juce::String (i + 1); }

    struct XoverSpec { float lo, hi, def; };
    inline constexpr XoverSpec xoverSpecs[kNumCrossovers] = {
        {   40.0f,   600.0f,   150.0f },
        {  150.0f,  2000.0f,   500.0f },
        {  400.0f,  5000.0f,  1500.0f },
        { 1000.0f, 10000.0f,  4000.0f },
        { 3000.0f, 18000.0f,  9000.0f },
    };
}

namespace alpha
{

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto pct = [] (float v, int) { return String (juce::roundToInt (v)) + " %"; };
    auto db  = [] (float v, int) { return (v >= 0 ? "+" : "") + String (v, 1) + " dB"; };
    auto hz  = [] (float v, int) { return v >= 1000.0f ? String (v / 1000.0f, 2) + " kHz" : String (juce::roundToInt (v)) + " Hz"; };
    auto sec = [] (float v, int) { return String (v, 2) + " s"; };

    auto percentParam = [&] (const String& id, const String& name, float max, float def)
    {
        return std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name,
                   NormalisableRange<float> (0.0f, max, 0.1f), def,
                   AudioParameterFloatAttributes().withStringFromValueFunction (pct).withLabel ("%"));
    };

    layout.add (percentParam (ids::amount,   "De-Reverb",  100.0f, 80.0f));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::mode, 1 }, "Mode", StringArray { "Dialogue", "Vocal" }, 0));
    layout.add (percentParam (ids::tail,     "Tail Smoothing", 100.0f, 35.0f));
    layout.add (percentParam (ids::early,    "Early Reflections", 100.0f, 40.0f));
    layout.add (percentParam (ids::presence, "Presence", 100.0f, 25.0f));

    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ids::decayAuto, 1 }, "Decay Auto", true));
    {
        NormalisableRange<float> r (0.1f, 5.0f, 0.01f);
        r.setSkewForCentre (0.8f);
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::decayTime, 1 }, "Decay Time (T60)", r, 0.8f,
                        AudioParameterFloatAttributes().withStringFromValueFunction (sec).withLabel ("s")));
    }

    for (int b = 0; b < kNumBands; ++b)
    {
        const String n = "Band " + String (b + 1);
        layout.add (percentParam (ids::bandStrength (b), n + " Strength", 200.0f, 100.0f));
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { ids::bandSolo (b),   1 }, n + " Solo",   false));
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { ids::bandDelta (b),  1 }, n + " Delta",  false));
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { ids::bandBypass (b), 1 }, n + " Bypass", false));
    }

    for (int i = 0; i < kNumCrossovers; ++i)
    {
        const auto& s = ids::xoverSpecs[i];
        NormalisableRange<float> r (s.lo, s.hi, 1.0f);
        r.setSkewForCentre (std::sqrt (s.lo * s.hi));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { ids::crossover (i), 1 },
                        "Crossover " + String (i + 1), r, s.def,
                        AudioParameterFloatAttributes().withStringFromValueFunction (hz).withLabel ("Hz")));
    }

    auto gainParam = [&] (const String& id, const String& name)
    {
        return std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name,
                   NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f,
                   AudioParameterFloatAttributes().withStringFromValueFunction (db).withLabel ("dB"));
    };
    layout.add (gainParam (ids::inputGain,  "Input Gain"));
    layout.add (gainParam (ids::outputGain, "Output Gain"));

    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { ids::monitor, 1 }, "Monitor", StringArray { "Voice", "Reverb (Delta)" }, 0));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ids::link, 1 },   "Stereo Link", true));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ids::bypass, 1 }, "Bypass", false));

    return layout;
}

} // namespace alpha
