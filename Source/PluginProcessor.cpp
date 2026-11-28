#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout VelvetLimiterAudioProcessor::createLayout()
{
    using FP  = juce::AudioParameterFloat;
    using BP  = juce::AudioParameterBool;
    using PID = juce::ParameterID;
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    p.push_back (std::make_unique<FP> (PID { "gain", 1 },      "Gain",      juce::NormalisableRange<float> (0.0f, 24.0f, 0.1f), 3.0f, "dB"));
    p.push_back (std::make_unique<FP> (PID { "ceiling", 1 },   "Ceiling",   juce::NormalisableRange<float> (-12.0f, 0.0f, 0.1f), -1.0f, "dBFS"));
    juce::NormalisableRange<float> rr (10.0f, 500.0f, 0.1f);
    rr.setSkewForCentre (70.0f);
    p.push_back (std::make_unique<FP> (PID { "release", 1 },   "Release",   rr, 120.0f, "ms"));
    p.push_back (std::make_unique<FP> (PID { "lookahead", 1 }, "Lookahead", juce::NormalisableRange<float> (0.0f, 5.0f, 0.1f), 2.0f, "ms"));
    p.push_back (std::make_unique<BP> (PID { "autorelease", 1 }, "Auto Release", false));
    p.push_back (std::make_unique<BP> (PID { "truepeak", 1 },    "True Peak",    true));
    p.push_back (std::make_unique<BP> (PID { "link", 1 },        "Link",         true));
    p.push_back (std::make_unique<BP> (PID { "bypass", 1 },      "Bypass",       false));
    return { p.begin(), p.end() };
}

VelvetLimiterAudioProcessor::VelvetLimiterAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "VelvetLimiterState", createLayout())
{
    for (int c = 0; c < 2; ++c) { meterIn[c] = 0.0f; meterOut[c] = 0.0f; }
    meterGR = 0.0f;
    pGain   = apvts.getRawParameterValue ("gain");
    pCeil   = apvts.getRawParameterValue ("ceiling");
    pRel    = apvts.getRawParameterValue ("release");
    pLook   = apvts.getRawParameterValue ("lookahead");
    pAuto   = apvts.getRawParameterValue ("autorelease");
    pTP     = apvts.getRawParameterValue ("truepeak");
    pLink   = apvts.getRawParameterValue ("link");
    pBypass = apvts.getRawParameterValue ("bypass");
}

bool VelvetLimiterAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet()  == juce::AudioChannelSet::stereo()
        && layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void VelvetLimiterAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    maxBlock = juce::jmax (64, samplesPerBlock);
    oversampler.initProcessing ((size_t) maxBlock);
    oversampler.reset();
    const int osLat = (int) std::ceil (oversampler.getLatencyInSamples());
    core.prepare (sampleRate, osLat);
    gainedBuf.setSize (2, maxBlock);
    gainedBuf.clear();

    gainSm.reset (sampleRate, 0.02);
    gainSm.setCurrentAndTargetValue (vl::dbToLin (pGain->load()));
    bypassSm.reset (sampleRate, 0.01);
    bypassSm.setCurrentAndTargetValue (pBypass->load() > 0.5f ? 1.0f : 0.0f);

    setLatencySamples (core.latency());   // latencia fija: PDC estable en REAPER
}

void VelvetLimiterAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c)
        buffer.clear (c, 0, buffer.getNumSamples());
    if (buffer.getNumChannels() < 2) return;

    const int total = buffer.getNumSamples();
    for (int start = 0; start < total; start += maxBlock)
    {
        const int n = juce::jmin (maxBlock, total - start);
        processChunk (buffer.getWritePointer (0, start), buffer.getWritePointer (1, start), n);
    }
}

void VelvetLimiterAudioProcessor::processChunk (float* l, float* r, int n)
{
    float* io[2] = { l, r };
    const bool tp   = pTP->load()   > 0.5f;
    const bool byp  = pBypass->load() > 0.5f;

    core.setParams (pCeil->load(), pLook->load(), pRel->load(), pAuto->load() > 0.5f, pLink->load() > 0.5f);
    gainSm.setTargetValue (vl::dbToLin (pGain->load()));
    bypassSm.setTargetValue (byp ? 1.0f : 0.0f);

    // 1) Input Boost
    for (int i = 0; i < n; ++i)
    {
        const float g = gainSm.getNextValue();
        gainedBuf.setSample (0, i, l[i] * g);
        gainedBuf.setSample (1, i, r[i] * g);
    }

    // 2) Pico verdadero: sobremuestreo x4 solo para deteccion (el audio no se sobremuestrea)
    const float* osPtr[2] = { nullptr, nullptr };
    if (tp)
    {
        juce::dsp::AudioBlock<float> blk (gainedBuf);
        auto sub = blk.getSubBlock (0, (size_t) n);
        auto osBlk = oversampler.processSamplesUp (sub);
        osPtr[0] = osBlk.getChannelPointer (0);
        osPtr[1] = osBlk.getChannelPointer (1);
    }

    float inPk[2] = { 0.0f, 0.0f }, outPk[2] = { 0.0f, 0.0f }, grPk = 0.0f;

    for (int i = 0; i < n; ++i)
    {
        const float dryIn[2] = { l[i], r[i] };
        const float xg[2]    = { gainedBuf.getSample (0, i), gainedBuf.getSample (1, i) };
        float tpPk[2] = { 0.0f, 0.0f };
        if (tp)
            for (int c = 0; c < 2; ++c)
            {
                const float* o = osPtr[c] + 4 * i;
                tpPk[c] = std::max ({ std::fabs (o[0]), std::fabs (o[1]), std::fabs (o[2]), std::fabs (o[3]) });
            }

        float wet[2], dry[2];
        const float gr = core.process (xg, dryIn, tpPk, wet, dry);
        const float b = bypassSm.getNextValue();

        for (int c = 0; c < 2; ++c)
        {
            io[c][i] = wet[c] + (dry[c] - wet[c]) * b;
            inPk[c]  = std::max (inPk[c],  std::fabs (dryIn[c]));
            outPk[c] = std::max (outPk[c], std::fabs (io[c][i]));
        }
        if (! byp) grPk = std::max (grPk, gr);
    }

    for (int c = 0; c < 2; ++c)
    {
        if (inPk[c]  > meterIn[c].load())  meterIn[c].store (inPk[c]);
        if (outPk[c] > meterOut[c].load()) meterOut[c].store (outPk[c]);
    }
    if (grPk > meterGR.load()) meterGR.store (grPk);
}

juce::AudioProcessorEditor* VelvetLimiterAudioProcessor::createEditor()
{
    return new VelvetLimiterAudioProcessorEditor (*this);
}

int VelvetLimiterAudioProcessor::getPresetIndex() const
{
    return (int) apvts.state.getProperty ("preset", 0);
}

void VelvetLimiterAudioProcessor::applyPreset (int index)
{
    apvts.state.setProperty ("preset", index, nullptr);
    VelvetLimiterPresets::apply (apvts, index);
}

void VelvetLimiterAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void VelvetLimiterAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VelvetLimiterAudioProcessor();
}
