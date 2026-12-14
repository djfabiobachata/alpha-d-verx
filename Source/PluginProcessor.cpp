#include "PluginProcessor.h"
#include "DSP/AlphaSafety.h"
#include "PluginEditor.h"
#include "Presets.h"

using namespace alpha;

//==============================================================================
AlphaDVerxProcessor::AlphaDVerxProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ALPHA_D_VERX", createParameterLayout())
{
    p.amount    = apvts.getRawParameterValue (ids::amount);
    p.mode      = apvts.getRawParameterValue (ids::mode);
    p.tail      = apvts.getRawParameterValue (ids::tail);
    p.early     = apvts.getRawParameterValue (ids::early);
    p.presence  = apvts.getRawParameterValue (ids::presence);
    p.decayAuto = apvts.getRawParameterValue (ids::decayAuto);
    p.decayTime = apvts.getRawParameterValue (ids::decayTime);
    p.inGain    = apvts.getRawParameterValue (ids::inputGain);
    p.outGain   = apvts.getRawParameterValue (ids::outputGain);
    p.monitor   = apvts.getRawParameterValue (ids::monitor);
    p.link      = apvts.getRawParameterValue (ids::link);
    p.bypass    = apvts.getRawParameterValue (ids::bypass);

    for (int b = 0; b < kNumBands; ++b)
    {
        p.strength[(size_t) b]   = apvts.getRawParameterValue (ids::bandStrength (b));
        p.solo[(size_t) b]       = apvts.getRawParameterValue (ids::bandSolo (b));
        p.delta[(size_t) b]      = apvts.getRawParameterValue (ids::bandDelta (b));
        p.bandBypass[(size_t) b] = apvts.getRawParameterValue (ids::bandBypass (b));
    }
    for (int i = 0; i < kNumCrossovers; ++i)
        p.xover[(size_t) i] = apvts.getRawParameterValue (ids::crossover (i));

    bypassParam = apvts.getParameter (ids::bypass);

    // a sensible default so hosts that query latency before prepareToPlay get a real value
    engine.prepare (48000.0, 2);
    setLatencySamples (engine.getLatencySamples());
}

//==============================================================================
bool AlphaDVerxProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in  = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();

    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;

    return in == out;
}

void AlphaDVerxProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate.store (sampleRate);
    const int numCh = juce::jmax (1, juce::jmin (2, getTotalNumOutputChannels()));

    engine.prepare (sampleRate, 2);
    latency = engine.getLatencySamples();
    setLatencySamples (latency);

    const int chunk = juce::jmax (samplesPerBlock, 512);
    scratch.setSize (2, chunk, false, true, false);
    inRamp.assign ((size_t) chunk, 1.0f);
    outRamp.assign ((size_t) chunk, 1.0f);
    mixRamp.assign ((size_t) chunk, 0.0f);

    dryDelay.setSize (2, juce::jmax (1, latency), false, true, false);
    dryDelay.clear();
    dryDelayPos = 0;

    inGainSmooth.reset (sampleRate, 0.03);
    outGainSmooth.reset (sampleRate, 0.03);
    bypassMix.reset (sampleRate, 0.025);
    inGainSmooth.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (p.inGain->load()));
    outGainSmooth.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (p.outGain->load()));
    bypassMix.setCurrentAndTargetValue (p.bypass->load() > 0.5f ? 1.0f : 0.0f);

    juce::ignoreUnused (numCh);
}

void AlphaDVerxProcessor::releaseResources()
{
    engine.reset();
}

//==============================================================================
void AlphaDVerxProcessor::updateEngineParams()
{
    EngineParams e;
    e.amount     = p.amount->load() * 0.01f;
    e.vocalMode  = p.mode->load() > 0.5f;
    e.tail       = p.tail->load() * 0.01f;
    e.early      = p.early->load() * 0.01f;
    e.presence   = p.presence->load() * 0.01f;
    e.autoDecay  = p.decayAuto->load() > 0.5f;
    e.manualT60  = p.decayTime->load();
    e.monitor    = p.monitor->load() > 0.5f ? 1 : 0;
    e.stereoLink = p.link->load() > 0.5f;

    for (int b = 0; b < kNumBands; ++b)
    {
        e.bandStrength[(size_t) b] = p.strength[(size_t) b]->load() * 0.01f;
        e.bandSolo[(size_t) b]     = p.solo[(size_t) b]->load() > 0.5f;
        e.bandDelta[(size_t) b]    = p.delta[(size_t) b]->load() > 0.5f;
        e.bandBypass[(size_t) b]   = p.bandBypass[(size_t) b]->load() > 0.5f;
    }
    for (int i = 0; i < kNumCrossovers; ++i)
        e.crossover[(size_t) i] = p.xover[(size_t) i]->load();

    engine.setParams (e);

    inGainSmooth.setTargetValue  (juce::Decibels::decibelsToGain (p.inGain->load()));
    outGainSmooth.setTargetValue (juce::Decibels::decibelsToGain (p.outGain->load()));
    bypassMix.setTargetValue (p.bypass->load() > 0.5f ? 1.0f : 0.0f);
}

void AlphaDVerxProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    midi.clear();

    const int numIn  = getTotalNumInputChannels();
    const int numOut = getTotalNumOutputChannels();
    const int n      = buffer.getNumSamples();

    for (int ch = numIn; ch < numOut; ++ch)
        buffer.clear (ch, 0, n);

    const int numCh = juce::jmin (2, numIn, numOut, buffer.getNumChannels());
    if (numCh <= 0 || n <= 0 || scratch.getNumSamples() == 0)
        return;

    // hosts and other plug-ins can send NaN / Inf / absurd values: clean them before they reach
    // the engine or the dry (bypass / mix) path
    alpha_safety::sanitizeInput (buffer.getArrayOfWritePointers(), numCh, n);

    updateEngineParams();

    float* ptrs[2] = { nullptr, nullptr };
    int pos = 0;
    while (pos < n)
    {
        const int chunk = juce::jmin (n - pos, scratch.getNumSamples());
        for (int ch = 0; ch < numCh; ++ch)
            ptrs[ch] = buffer.getWritePointer (ch, pos);
        processChunk (ptrs, numCh, chunk);
        pos += chunk;
    }
}

void AlphaDVerxProcessor::processChunk (float* const* io, int numCh, int n)
{
    // ---- input meter + keep a copy of the untouched input for the bypass path
    float peakIn = 0.0f;
    for (int ch = 0; ch < numCh; ++ch)
    {
        scratch.copyFrom (ch, 0, io[ch], n);
        peakIn = juce::jmax (peakIn, scratch.getMagnitude (ch, 0, n));
    }

    for (int i = 0; i < n; ++i)
    {
        inRamp[(size_t) i]  = inGainSmooth.getNextValue();
        outRamp[(size_t) i] = outGainSmooth.getNextValue();
        mixRamp[(size_t) i] = bypassMix.getNextValue();
    }

    for (int ch = 0; ch < numCh; ++ch)
        juce::FloatVectorOperations::multiply (io[ch], inRamp.data(), n);

    engine.process (io, numCh, n);

    float peakOut = 0.0f;
    const int L = dryDelay.getNumSamples();
    int startPos = dryDelayPos;

    for (int ch = 0; ch < numCh; ++ch)
    {
        float* d  = dryDelay.getWritePointer (ch);
        const float* src = scratch.getReadPointer (ch);
        float* y  = io[ch];
        int dp = startPos;

        for (int i = 0; i < n; ++i)
        {
            const float dry = d[dp];
            d[dp] = src[i];
            if (++dp >= L) dp = 0;

            const float wet = y[i] * outRamp[(size_t) i];
            const float m   = mixRamp[(size_t) i];
            y[i] = wet + (dry - wet) * m;
        }
        peakOut = juce::jmax (peakOut, juce::FloatVectorOperations::findMaximum (y, n),
                              -juce::FloatVectorOperations::findMinimum (y, n));
    }

    // mono input feeding a stereo-configured delay: keep channel 2 in sync
    dryDelayPos = (startPos + n) % L;

    auto toDb = [] (float v) { return juce::Decibels::gainToDecibels (v, -100.0f); };
    const float inDb = toDb (peakIn), outDb = toDb (peakOut);
    inputLevelDb.store (juce::jmax (inDb, inputLevelDb.load() - 1.5f));
    outputLevelDb.store (juce::jmax (outDb, outputLevelDb.load() - 1.5f));
}

//==============================================================================
juce::AudioProcessorEditor* AlphaDVerxProcessor::createEditor()
{
    return new AlphaDVerxEditor (*this);
}

int AlphaDVerxProcessor::getNumPrograms()
{
    return numFactoryPresets;
}

const juce::String AlphaDVerxProcessor::getProgramName (int index)
{
    return juce::isPositiveAndBelow (index, numFactoryPresets) ? juce::String (factoryPresets[index].name) : juce::String();
}

void AlphaDVerxProcessor::setCurrentProgram (int index)
{
    if (! juce::isPositiveAndBelow (index, numFactoryPresets))
        return;

    currentProgram = index;
    const auto& fp = factoryPresets[index];

    auto set = [this] (const juce::String& id, float value)
    {
        if (auto* param = apvts.getParameter (id))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->convertTo0to1 (value));
            param->endChangeGesture();
        }
    };

    set (ids::amount, fp.amount);
    set (ids::mode, (float) fp.mode);
    set (ids::tail, fp.tail);
    set (ids::early, fp.early);
    set (ids::presence, fp.presence);
    set (ids::decayAuto, 1.0f);

    for (int b = 0; b < kNumBands; ++b)
    {
        set (ids::bandStrength (b), fp.strength[(size_t) b]);
        set (ids::bandSolo (b), 0.0f);
        set (ids::bandDelta (b), 0.0f);
        set (ids::bandBypass (b), 0.0f);
    }
    for (int i = 0; i < kNumCrossovers; ++i)
        set (ids::crossover (i), ids::xoverSpecs[i].def);

    set (ids::monitor, 0.0f);
    ++presetChangeCounter;
}

//==============================================================================
void AlphaDVerxProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    state.setProperty ("version", JucePlugin_VersionString, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void AlphaDVerxProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentProgram = juce::jlimit (0, numFactoryPresets - 1, (int) tree.getProperty ("program", 0));
            apvts.replaceState (tree);
            ++presetChangeCounter;
        }
    }
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AlphaDVerxProcessor();
}
