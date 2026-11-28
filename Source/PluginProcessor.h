#pragma once
#include <JuceHeader.h>
#include "VelvetLimiterDSP.h"
#include "VelvetLimiterPresets.h"

class VelvetLimiterAudioProcessor : public juce::AudioProcessor
{
public:
    VelvetLimiterAudioProcessor();
    ~VelvetLimiterAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "VelvetLimiter"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    juce::AudioProcessorValueTreeState apvts;

    // Presets (el indice elegido se guarda en el estado del proyecto)
    int  getPresetIndex() const;
    void applyPreset (int index);

    // Medidores (el editor los lee y los pone a cero)
    std::atomic<float> meterIn[2], meterOut[2], meterGR;

private:
    void processChunk (float* l, float* r, int n);

    vl::LimiterCore core;
    juce::dsp::Oversampling<float> oversampler { 2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };
    juce::AudioBuffer<float> gainedBuf;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> gainSm;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> bypassSm;
    int maxBlock = 512;

    std::atomic<float> *pGain, *pCeil, *pRel, *pLook, *pAuto, *pTP, *pLink, *pBypass;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VelvetLimiterAudioProcessor)
};
