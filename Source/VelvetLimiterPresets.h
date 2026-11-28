#pragma once
#include <JuceHeader.h>

namespace VelvetLimiterPresets
{
struct Preset
{
    const char* name;
    float gain;        // dB   0 .. 24
    float ceiling;     // dBFS -12 .. 0
    float release;     // ms   10 .. 500
    float lookahead;   // ms   0 .. 5   (Punch -> Transparent)
    bool  autoRelease;
    bool  truePeak;
    bool  link;
};

static const Preset presets[] =
{
    { "Default (Transparent)",            3.0f, -1.0f, 120.0f, 2.0f, false, true, true },
    { "Streaming (-14 LUFS / -1.0 dBTP)", 4.0f, -1.0f, 150.0f, 3.0f, true,  true, true },
    { "Broadcast Loud",                   9.0f, -0.5f,  60.0f, 1.5f, false, true, true },
    { "Tropical Master Punch",            6.0f, -0.3f,  80.0f, 1.0f, false, true, true },
    { "Brickwall Safety",                 1.5f, -1.0f, 200.0f, 5.0f, true,  true, true }
};
static constexpr int numPresets = (int) (sizeof (presets) / sizeof (presets[0]));

inline void setParam (juce::AudioProcessorValueTreeState& apvts, const char* id, float value)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (value));
}

inline void apply (juce::AudioProcessorValueTreeState& apvts, int index)
{
    if (index < 0 || index >= numPresets) return;
    const auto& p = presets[index];
    setParam (apvts, "gain",        p.gain);
    setParam (apvts, "ceiling",     p.ceiling);
    setParam (apvts, "release",     p.release);
    setParam (apvts, "lookahead",   p.lookahead);
    setParam (apvts, "autorelease", p.autoRelease ? 1.0f : 0.0f);
    setParam (apvts, "truepeak",    p.truePeak ? 1.0f : 0.0f);
    setParam (apvts, "link",        p.link ? 1.0f : 0.0f);
    setParam (apvts, "bypass",      0.0f);
}

inline bool matches (juce::AudioProcessorValueTreeState& apvts, int index)
{
    if (index < 0 || index >= numPresets) return false;
    const auto& p = presets[index];
    auto v = [&] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    return std::abs (v ("gain") - p.gain) < 0.15f
        && std::abs (v ("ceiling") - p.ceiling) < 0.15f
        && std::abs (v ("release") - p.release) < 0.6f
        && std::abs (v ("lookahead") - p.lookahead) < 0.15f
        && (v ("autorelease") > 0.5f) == p.autoRelease
        && (v ("truepeak") > 0.5f) == p.truePeak
        && (v ("link") > 0.5f) == p.link;
}
} // namespace VelvetLimiterPresets
