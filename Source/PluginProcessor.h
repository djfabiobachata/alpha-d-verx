#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "DSP/DereverbEngine.h"
#include "Parameters.h"

class AlphaDVerxProcessor final : public juce::AudioProcessor
{
public:
    AlphaDVerxProcessor();
    ~AlphaDVerxProcessor() override = default;

    //==========================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==========================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Alpha D-VERX"; }
    bool acceptsMidi() const override  { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParam; }

    //==========================================================================
    juce::AudioProcessorValueTreeState apvts;
    alpha::DereverbEngine engine;

    std::atomic<float> inputLevelDb  { -100.0f };
    std::atomic<float> outputLevelDb { -100.0f };
    std::atomic<double> currentSampleRate { 48000.0 };
    std::atomic<int> presetChangeCounter { 0 };

private:
    void updateEngineParams();
    void processChunk (float* const* io, int numChannels, int numSamples);

    struct Cached
    {
        std::atomic<float>* amount = nullptr;
        std::atomic<float>* mode = nullptr;
        std::atomic<float>* tail = nullptr;
        std::atomic<float>* early = nullptr;
        std::atomic<float>* presence = nullptr;
        std::atomic<float>* decayAuto = nullptr;
        std::atomic<float>* decayTime = nullptr;
        std::atomic<float>* inGain = nullptr;
        std::atomic<float>* outGain = nullptr;
        std::atomic<float>* monitor = nullptr;
        std::atomic<float>* link = nullptr;
        std::atomic<float>* bypass = nullptr;
        std::array<std::atomic<float>*, alpha::kNumBands> strength {}, solo {}, delta {}, bandBypass {};
        std::array<std::atomic<float>*, alpha::kNumCrossovers> xover {};
    } p;

    juce::AudioProcessorParameter* bypassParam = nullptr;

    juce::SmoothedValue<float> inGainSmooth, outGainSmooth, bypassMix;
    juce::AudioBuffer<float> dryDelay;        // latency-matched copy of the input for bypass
    int dryDelayPos = 0, latency = 0;
    juce::AudioBuffer<float> scratch;
    std::vector<float> inRamp, outRamp, mixRamp;

    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AlphaDVerxProcessor)
};
