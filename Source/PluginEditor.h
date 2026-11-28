#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

namespace VelvetColours
{
    const juce::Colour bg1    { 0xfff4eee2 }, bg2 { 0xffd6d3cc }, card { 0xfffcfaf5 };
    const juce::Colour ink    { 0xff3a362f }, mute { 0xff8a8478 }, line { 0xffd9d3c5 };
    const juce::Colour track  { 0xffe7e2d6 }, pill { 0xffefe9dc };
    const juce::Colour orange { 0xfff08a24 }, orange2 { 0xffffb866 };
}

class VelvetLookAndFeel : public juce::LookAndFeel_V4
{
public:
    VelvetLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float startAngle, float endAngle, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float sliderPos, float minPos, float maxPos, juce::Slider::SliderStyle, juce::Slider&) override;
    int  getSliderThumbRadius (juce::Slider&) override { return 8; }
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
};

// Medidor estereo (IN / OUT) con retencion de pico
class StereoMeter : public juce::Component
{
public:
    void setValues (float l, float r, float pl, float pr) { v[0] = l; v[1] = r; pk[0] = pl; pk[1] = pr; repaint(); }
    void paint (juce::Graphics&) override;
private:
    float v[2] { -80.f, -80.f }, pk[2] { -80.f, -80.f };
};

// Medidor vertical de reduccion de ganancia (0 .. -12 dB, cae desde arriba)
class GRMeter : public juce::Component
{
public:
    void setValue (float db) { gr = db; repaint(); }
    void paint (juce::Graphics&) override;
private:
    float gr = 0.0f;
};

class GRHistory : public juce::Component
{
public:
    void push (float db);
    void paint (juce::Graphics&) override;
private:
    std::vector<float> h = std::vector<float> (260, 0.0f);
};

class VelvetLimiterAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit VelvetLimiterAudioProcessorEditor (VelvetLimiterAudioProcessor&);
    ~VelvetLimiterAudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    struct Knob
    {
        juce::Slider slider;
        juce::Label title, value, sub;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
        juce::String id;
    };
    void setupKnob (Knob&, const juce::String& id, const juce::String& titleText, bool rotary);
    juce::String format (const juce::String& id, double v) const;
    void refreshLabels();

    VelvetLimiterAudioProcessor& proc;
    VelvetLookAndFeel laf;

    juce::ComboBox presetBox;
    Knob gainK, relK, lookK, ceilK;
    juce::TextButton tpBtn { "TRUE PEAK x4" }, autoBtn { "AUTO RELEASE" }, linkBtn { "LINK" }, bypBtn { "BYPASS" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> tpAtt, autoAtt, linkAtt, bypAtt;

    StereoMeter inMeter, outMeter;
    GRMeter grMeter;
    GRHistory history;
    juce::Label inNum, grNum, outNum;

    float inLv[2] { -80.f, -80.f }, inPk[2] { -80.f, -80.f }, outLv[2] { -80.f, -80.f }, outPk[2] { -80.f, -80.f };
    float grShown = 0.0f;
    bool lastBypass = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VelvetLimiterAudioProcessorEditor)
};
