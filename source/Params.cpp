#include "Params.h"

namespace ceq {

static juce::NormalisableRange<float> logRange(float lo, float hi) {
    return {lo, hi,
            [](float a, float b, float t) { return a * std::pow(b / a, t); },
            [](float a, float b, float v) { return std::log(v / a) / std::log(b / a); },
            [](float a, float b, float v) { return juce::jlimit(a, b, v); }};
}

float defaultSlotFreq(int slot) {
    static const float f[kNumBands] = {60, 150, 300, 600, 1000, 2000, 3500, 6000, 10000, 15000};
    return f[juce::jlimit(0, kNumBands - 1, slot)];
}

juce::String formatFreq(float f) {
    if (f >= 1000.0f) return juce::String(f / 1000.0f, f >= 10000.0f ? 1 : 2) + " kHz";
    return juce::String(juce::roundToInt(f)) + " Hz";
}

juce::String formatGain(float g) {
    const float r = std::round(g * 10.0f) / 10.0f;
    const juce::String sign = r > 0 ? "+" : (r < 0 ? juce::String::fromUTF8("\xe2\x88\x92") : "");
    return sign + juce::String(std::abs(r), 1) + " dB";
}

float parseFreq(const juce::String& in) {
    auto s = in.trim().toLowerCase().removeCharacters(" ");
    float mult = 1.0f;
    if (s.endsWith("khz")) { mult = 1000.0f; s = s.dropLastCharacters(3); }
    else if (s.endsWith("hz")) { s = s.dropLastCharacters(2); }
    else if (s.endsWith("k")) { mult = 1000.0f; s = s.dropLastCharacters(1); }
    return s.getFloatValue() * mult;
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout() {
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    const auto hz = AudioParameterFloatAttributes().withLabel("Hz").withStringFromValueFunction(
        [](float v, int) { return formatFreq(v); }).withValueFromStringFunction([](const String& s) { return parseFreq(s); });
    const auto db = AudioParameterFloatAttributes().withLabel("dB").withStringFromValueFunction(
        [](float v, int) { return formatGain(v); });
    const auto qa = AudioParameterFloatAttributes().withStringFromValueFunction(
        [](float v, int) { return String(v, 2); });

    for (int i = 0; i < kNumBands; ++i) {
        const auto name = "Band " + String(i + 1) + " ";
        auto group = std::make_unique<AudioProcessorParameterGroup>("band" + String(i + 1), "Band " + String(i + 1), "|");
        group->addChild(std::make_unique<AudioParameterBool>(ParameterID{pid::band(i, "active"), 1}, name + "Active", false));
        group->addChild(std::make_unique<AudioParameterBool>(ParameterID{pid::band(i, "on"), 1}, name + "On", true));
        group->addChild(std::make_unique<AudioParameterChoice>(ParameterID{pid::band(i, "type"), 1}, name + "Type", typeNames(), Bell));
        group->addChild(std::make_unique<AudioParameterFloat>(ParameterID{pid::band(i, "freq"), 1}, name + "Freq",
                                                              logRange(kMinFreq, kMaxFreq), defaultSlotFreq(i), hz));
        group->addChild(std::make_unique<AudioParameterFloat>(ParameterID{pid::band(i, "gain"), 1}, name + "Gain",
                                                              NormalisableRange<float>(-kMaxGain, kMaxGain, 0.01f), 0.0f, db));
        group->addChild(std::make_unique<AudioParameterFloat>(ParameterID{pid::band(i, "q"), 1}, name + "Q",
                                                              logRange(kMinQ, kMaxQ), 1.0f, qa));
        group->addChild(std::make_unique<AudioParameterChoice>(ParameterID{pid::band(i, "slope"), 1}, name + "Slope", slopeNames(), 1));
        layout.add(std::move(group));
    }

    layout.add(std::make_unique<AudioParameterFloat>(ParameterID{pid::output, 1}, "Output",
                                                     NormalisableRange<float>(-kMaxOut, kMaxOut, 0.01f), 0.0f, db));
    layout.add(std::make_unique<AudioParameterBool>(ParameterID{pid::bypass, 1}, "Bypass", false));
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID{pid::channel, 1}, "Channel", channelNames(), 0));
    layout.add(std::make_unique<AudioParameterBool>(ParameterID{pid::phase, 1}, "Invert phase", false));
    return layout;
}

} // namespace ceq
