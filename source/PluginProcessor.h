#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include "Params.h"
#include "PresetManager.h"
#include "dsp/FilterDesign.h"

class ContourProcessor final : public juce::AudioProcessor {
public:
    ContourProcessor();
    ~ContourProcessor() override = default;

    // AudioProcessor
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Contour EQ"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParam; }

    // ---- shared state -------------------------------------------------------------------
    juce::UndoManager undoManager{30000, 30};
    juce::AudioProcessorValueTreeState apvts;
    juce::ValueTree uiState{"UI"};

    juce::RangedAudioParameter* bandParam(int band, const char* suffix) const;
    juce::RangedAudioParameter* param(const juce::String& id) const { return apvts.getParameter(id); }

    ceq::BandArray getBandSettings() const;
    void applyBandSettings(const ceq::BandArray& bands, bool newTransaction);

    // preset bookkeeping (kept in the parameter state so A/B and sessions remember it)
    juce::String getPresetName() const { return apvts.state.getProperty("presetName", "Default"); }
    juce::String getPresetFolder() const { return apvts.state.getProperty("presetFolder", ""); }
    juce::String getPresetPath() const { return apvts.state.getProperty("presetPath", ""); }
    void setPresetInfo(const juce::String& name, const juce::String& folder, const juce::String& path);

    // A/B compare
    int getABSlot() const { return abSlot; }
    void selectAB(int slot);
    void copyToOtherSlot();

    // solo (not automatable, not saved)
    std::atomic<int> soloBand{-1};

    // analyzer
    enum AnalyzerMode { AnaPre = 0, AnaPost, AnaOff };
    void setAnalyzerMode(int m);
    int getAnalyzerMode() const { return analyzerMode.load(); }
    int pullAnalyzerSamples(float* dest, int maxSamples);

    // meters: peak since the last call (linear)
    float takePeak(int channel) { return meterPeak[channel & 1].exchange(0.0f); }

    double getSampleRateSafe() const { return currentRate.load(); }

    ceq::PresetManager presets;

private:
    struct BandDsp {
        std::atomic<float>* active = nullptr, * on = nullptr, * type = nullptr, * freq = nullptr,
            * gain = nullptr, * q = nullptr, * slope = nullptr;
        juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> sFreq, sQ;
        juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> sGain, sMix;
        int curType = -1, curSlope = -1;
        float lastF = -1, lastG = -1000, lastQ = -1;
        ceq::dsp::SectionSet coeffs;
        ceq::dsp::BiquadState state[2][ceq::dsp::kMaxSections];
    };

    std::array<BandDsp, ceq::kNumBands> bands;
    std::atomic<float>* outputDb = nullptr, * bypass = nullptr, * channelMode = nullptr, * phase = nullptr;
    juce::AudioParameterBool* bypassParam = nullptr;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> sOut, sWet, sSolo, sPhase;
    ceq::dsp::Biquad soloCoeff;
    ceq::dsp::BiquadState soloState[2];
    int lastSolo = -1;

    std::atomic<double> currentRate{48000.0};
    std::atomic<int> analyzerMode{AnaPost};
    std::atomic<float> meterPeak[2]{0.0f, 0.0f};

    juce::AbstractFifo anaFifo{1 << 15};
    std::vector<float> anaData = std::vector<float>(1 << 15, 0.0f);

    juce::ValueTree abSlots[2];
    int abSlot = 0;

    void resetDsp();
    void pushAnalyzer(const float* mono, int n);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ContourProcessor)
};
