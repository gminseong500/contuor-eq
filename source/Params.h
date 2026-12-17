#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <array>

namespace ceq {

constexpr int kNumBands = 10;

constexpr float kMinFreq = 20.0f, kMaxFreq = 20000.0f;
constexpr float kMaxGain = 15.0f;
constexpr float kMinQ = 0.1f, kMaxQ = 10.0f;
constexpr float kMaxOut = 12.0f;

enum Type { LowCut = 0, LowShelf, Bell, HighShelf, HighCut };

inline const juce::StringArray& typeNames() {
    static const juce::StringArray n{"Low cut", "Low shelf", "Bell", "High shelf", "High cut"};
    return n;
}
inline const juce::StringArray& slopeNames() {
    static const juce::StringArray n{"12 dB/oct", "24 dB/oct", "36 dB/oct", "48 dB/oct"};
    return n;
}
inline const juce::StringArray& channelNames() {
    static const juce::StringArray n{"Stereo", "Mid", "Side"};
    return n;
}

inline bool isCut(int type) { return type == LowCut || type == HighCut; }

namespace pid {
inline juce::String band(int i, const char* suffix) { return "b" + juce::String(i + 1) + "_" + suffix; }
inline const juce::String output{"output"}, bypass{"bypass"}, channel{"channel"}, phase{"phase"};
} // namespace pid

struct BandSettings {
    bool active = false, on = true;
    int type = Bell;
    float freq = 1000.0f, gain = 0.0f, q = 1.0f;
    int slope = 1;
};

using BandArray = std::array<BandSettings, kNumBands>;

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

// Default (inactive) frequency for an empty slot, so freshly added bands spread nicely.
float defaultSlotFreq(int slot);

juce::String formatFreq(float f);       // "1.20 kHz", "220 Hz"
juce::String formatGain(float g);       // "+4.5 dB", "−3.0 dB"
float parseFreq(const juce::String& s); // accepts "1.2k", "1200", "1200 Hz"

} // namespace ceq
