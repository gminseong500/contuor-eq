#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace ceq;

namespace {
constexpr int kChunk = 32;
}

ContourProcessor::ContourProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, &undoManager, "PARAMS", createParameterLayout()),
      presets(*this) {
    for (int i = 0; i < kNumBands; ++i) {
        auto& b = bands[(size_t) i];
        b.active = apvts.getRawParameterValue(pid::band(i, "active"));
        b.on = apvts.getRawParameterValue(pid::band(i, "on"));
        b.type = apvts.getRawParameterValue(pid::band(i, "type"));
        b.freq = apvts.getRawParameterValue(pid::band(i, "freq"));
        b.gain = apvts.getRawParameterValue(pid::band(i, "gain"));
        b.q = apvts.getRawParameterValue(pid::band(i, "q"));
        b.slope = apvts.getRawParameterValue(pid::band(i, "slope"));
    }
    outputDb = apvts.getRawParameterValue(pid::output);
    bypass = apvts.getRawParameterValue(pid::bypass);
    channelMode = apvts.getRawParameterValue(pid::channel);
    phase = apvts.getRawParameterValue(pid::phase);
    bypassParam = dynamic_cast<juce::AudioParameterBool*>(apvts.getParameter(pid::bypass));

    apvts.state.setProperty("presetName", "Default", nullptr);

    uiState.setProperty("view", "Both", nullptr);
    uiState.setProperty("analyzer", "Post", nullptr);
    uiState.setProperty("browser", true, nullptr);
    uiState.setProperty("openFolder", "Vocals", nullptr);
    uiState.setProperty("scale", 1.0, nullptr);
}

bool ContourProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    return layouts.getMainInputChannelSet() == out;
}

juce::AudioProcessorEditor* ContourProcessor::createEditor() { return new ContourEditor(*this); }

juce::RangedAudioParameter* ContourProcessor::bandParam(int band, const char* suffix) const {
    return apvts.getParameter(pid::band(band, suffix));
}

// ---------------------------------------------------------------------------------------------
void ContourProcessor::prepareToPlay(double sampleRate, int) {
    currentRate.store(sampleRate);
    for (auto& b : bands) {
        b.sFreq.reset(sampleRate, 0.03);
        b.sQ.reset(sampleRate, 0.03);
        b.sGain.reset(sampleRate, 0.03);
        b.sMix.reset(sampleRate, 0.02);
        b.sFreq.setCurrentAndTargetValue(b.freq->load());
        b.sQ.setCurrentAndTargetValue(b.q->load());
        b.sGain.setCurrentAndTargetValue(b.gain->load());
        b.sMix.setCurrentAndTargetValue(b.active->load() > 0.5f && b.on->load() > 0.5f ? 1.0f : 0.0f);
        b.curType = -1;
    }
    sOut.reset(sampleRate, 0.02);
    sOut.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(outputDb->load()));
    sWet.reset(sampleRate, 0.02);
    sWet.setCurrentAndTargetValue(bypass->load() > 0.5f ? 0.0f : 1.0f);
    sSolo.reset(sampleRate, 0.02);
    sSolo.setCurrentAndTargetValue(0.0f);
    sPhase.reset(sampleRate, 0.01);
    sPhase.setCurrentAndTargetValue(phase->load() > 0.5f ? -1.0f : 1.0f);
    resetDsp();
}

void ContourProcessor::resetDsp() {
    for (auto& b : bands)
        for (auto& ch : b.state)
            for (auto& s : ch) s.reset();
    for (auto& s : soloState) s.reset();
    lastSolo = -1;
}

void ContourProcessor::pushAnalyzer(const float* mono, int n) {
    const auto scope = anaFifo.write(n);
    if (scope.blockSize1 > 0) std::copy(mono, mono + scope.blockSize1, anaData.data() + scope.startIndex1);
    if (scope.blockSize2 > 0) std::copy(mono + scope.blockSize1, mono + scope.blockSize1 + scope.blockSize2, anaData.data() + scope.startIndex2);
}

int ContourProcessor::pullAnalyzerSamples(float* dest, int maxSamples) {
    const auto scope = anaFifo.read(juce::jmin(maxSamples, anaFifo.getNumReady()));
    if (scope.blockSize1 > 0) std::copy(anaData.data() + scope.startIndex1, anaData.data() + scope.startIndex1 + scope.blockSize1, dest);
    if (scope.blockSize2 > 0) std::copy(anaData.data() + scope.startIndex2, anaData.data() + scope.startIndex2 + scope.blockSize2, dest + scope.blockSize1);
    return scope.blockSize1 + scope.blockSize2;
}

void ContourProcessor::setAnalyzerMode(int m) {
    analyzerMode.store(juce::jlimit(0, 2, m));
    static const char* names[] = {"Pre", "Post", "Off"};
    uiState.setProperty("analyzer", names[analyzerMode.load()], nullptr);
}

void ContourProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals noDenormals;
    const int numIn = getTotalNumInputChannels(), numOut = getTotalNumOutputChannels();
    for (int ch = numIn; ch < numOut; ++ch) buffer.clear(ch, 0, buffer.getNumSamples());

    const int numCh = juce::jmin(2, buffer.getNumChannels());
    const int numSamples = buffer.getNumSamples();
    if (numCh == 0 || numSamples == 0) return;
    const double fs = currentRate.load();

    // ---- block-rate targets ------------------------------------------------------------
    for (auto& b : bands) {
        const bool live = b.active->load() > 0.5f && b.on->load() > 0.5f;
        b.sMix.setTargetValue(live ? 1.0f : 0.0f);
        b.sFreq.setTargetValue(b.freq->load());
        b.sQ.setTargetValue(b.q->load());
        b.sGain.setTargetValue(b.gain->load());
    }
    sOut.setTargetValue(juce::Decibels::decibelsToGain(outputDb->load()));
    sWet.setTargetValue(bypass->load() > 0.5f ? 0.0f : 1.0f);
    sPhase.setTargetValue(phase->load() > 0.5f ? -1.0f : 1.0f);

    int solo = soloBand.load();
    if (solo >= 0 && (solo >= kNumBands || bands[(size_t) solo].active->load() < 0.5f)) solo = -1;
    if (solo >= 0 && solo != lastSolo) {
        for (auto& s : soloState) s.reset();
        lastSolo = solo;
    }
    sSolo.setTargetValue(solo >= 0 ? 1.0f : 0.0f);

    const int mode = numCh == 2 ? (int) channelMode->load() : 0; // 0 stereo, 1 mid, 2 side
    const int chBegin = mode == 2 ? 1 : 0;
    const int chEnd = mode == 0 ? numCh : (mode == 1 ? 1 : 2);
    const int anaMode = analyzerMode.load();

    float* data[2] = {buffer.getWritePointer(0), buffer.getWritePointer(numCh > 1 ? 1 : 0)};

    float dry[2][kChunk], mix[kChunk], mono[kChunk], gain[kChunk], wet[kChunk], soloMix[kChunk];
    float peak[2] = {0.0f, 0.0f};

    for (int start = 0; start < numSamples; start += kChunk) {
        const int n = juce::jmin(kChunk, numSamples - start);
        float* x[2] = {data[0] + start, data[1] + start};

        for (int ch = 0; ch < numCh; ++ch) std::copy(x[ch], x[ch] + n, dry[ch]);

        if (anaMode == AnaPre) {
            for (int i = 0; i < n; ++i) mono[i] = numCh == 2 ? 0.5f * (dry[0][i] + dry[1][i]) : dry[0][i];
            pushAnalyzer(mono, n);
        }

        const bool fullyBypassed = !sWet.isSmoothing() && sWet.getTargetValue() == 0.0f;

        if (!fullyBypassed) {
            if (mode != 0) { // L/R -> M/S
                for (int i = 0; i < n; ++i) {
                    const float l = x[0][i], r = x[1][i];
                    x[0][i] = 0.5f * (l + r);
                    x[1][i] = 0.5f * (l - r);
                }
            }

            for (auto& b : bands) {
                // smoothed parameters -> coefficients (once per chunk)
                b.sFreq.skip(n);
                b.sQ.skip(n);
                b.sGain.skip(n);
                const float f = b.sFreq.getCurrentValue(), g = b.sGain.getCurrentValue(), q = b.sQ.getCurrentValue();
                const int type = (int) b.type->load(), slope = (int) b.slope->load();

                const bool mixing = b.sMix.isSmoothing();
                if (!mixing && b.sMix.getTargetValue() == 0.0f) continue;
                for (int i = 0; i < n; ++i) mix[i] = b.sMix.getNextValue();

                if (type != b.curType || slope != b.curSlope || f != b.lastF || g != b.lastG || q != b.lastQ) {
                    const int oldN = b.coeffs.n;
                    if (type != b.curType) for (auto& ch : b.state) for (auto& s : ch) s.reset();
                    b.coeffs = dsp::designBand(type, f, g, q, slope, fs);
                    if (b.coeffs.n > oldN)
                        for (auto& ch : b.state) for (int k = oldN; k < b.coeffs.n; ++k) ch[k].reset();
                    b.curType = type; b.curSlope = slope; b.lastF = f; b.lastG = g; b.lastQ = q;
                }

                for (int ch = chBegin; ch < chEnd; ++ch) {
                    auto* st = b.state[ch];
                    for (int i = 0; i < n; ++i) {
                        double y = x[ch][i];
                        for (int k = 0; k < b.coeffs.n; ++k) y = st[k].process(y, b.coeffs.s[(size_t) k]);
                        x[ch][i] = mixing ? x[ch][i] + mix[i] * ((float) y - x[ch][i]) : (float) y;
                    }
                }
            }

            // band solo / audition
            if (sSolo.isSmoothing() || sSolo.getTargetValue() > 0.0f) {
                if (lastSolo >= 0) {
                    const auto& b = bands[(size_t) lastSolo];
                    soloCoeff = dsp::designSolo((int) b.type->load(), b.sFreq.getCurrentValue(), b.sQ.getCurrentValue(), fs);
                }
                for (int i = 0; i < n; ++i) soloMix[i] = sSolo.getNextValue();
                for (int ch = chBegin; ch < chEnd; ++ch)
                    for (int i = 0; i < n; ++i) {
                        const float y = (float) soloState[ch].process(x[ch][i], soloCoeff);
                        x[ch][i] += soloMix[i] * (y - x[ch][i]);
                    }
            }

            if (mode != 0) { // M/S -> L/R
                for (int i = 0; i < n; ++i) {
                    const float m = x[0][i], s = x[1][i];
                    x[0][i] = m + s;
                    x[1][i] = m - s;
                }
            }
        } else {
            for (auto& b : bands) { b.sFreq.skip(n); b.sQ.skip(n); b.sGain.skip(n); b.sMix.skip(n); }
            sSolo.skip(n);
        }

        // output gain, polarity, bypass crossfade
        for (int i = 0; i < n; ++i) {
            gain[i] = sOut.getNextValue() * sPhase.getNextValue();
            wet[i] = sWet.getNextValue();
        }
        for (int ch = 0; ch < numCh; ++ch) {
            for (int i = 0; i < n; ++i) {
                const float w = x[ch][i] * gain[i];
                const float y = dry[ch][i] + wet[i] * (w - dry[ch][i]);
                x[ch][i] = y;
                peak[ch] = juce::jmax(peak[ch], std::abs(y));
            }
        }

        if (anaMode == AnaPost) {
            for (int i = 0; i < n; ++i) mono[i] = numCh == 2 ? 0.5f * (x[0][i] + x[1][i]) : x[0][i];
            pushAnalyzer(mono, n);
        }
    }

    if (numCh == 1) peak[1] = peak[0];
    for (int ch = 0; ch < 2; ++ch) {
        float prev = meterPeak[ch].load();
        while (peak[ch] > prev && !meterPeak[ch].compare_exchange_weak(prev, peak[ch])) {}
    }
}

// ---------------------------------------------------------------------------------------------
BandArray ContourProcessor::getBandSettings() const {
    BandArray out;
    for (int i = 0; i < kNumBands; ++i) {
        const auto& b = bands[(size_t) i];
        auto& s = out[(size_t) i];
        s.active = b.active->load() > 0.5f;
        s.on = b.on->load() > 0.5f;
        s.type = (int) b.type->load();
        s.freq = b.freq->load();
        s.gain = b.gain->load();
        s.q = b.q->load();
        s.slope = (int) b.slope->load();
    }
    return out;
}

void ContourProcessor::applyBandSettings(const BandArray& arr, bool newTransaction) {
    if (newTransaction) undoManager.beginNewTransaction("Load preset");
    auto set = [](juce::RangedAudioParameter* p, float v) {
        if (p == nullptr) return;
        p->beginChangeGesture();
        p->setValueNotifyingHost(p->convertTo0to1(v));
        p->endChangeGesture();
    };
    for (int i = 0; i < kNumBands; ++i) {
        const auto& s = arr[(size_t) i];
        set(bandParam(i, "type"), (float) s.type);
        set(bandParam(i, "freq"), s.freq);
        set(bandParam(i, "gain"), s.gain);
        set(bandParam(i, "q"), s.q);
        set(bandParam(i, "slope"), (float) s.slope);
        set(bandParam(i, "on"), s.on ? 1.0f : 0.0f);
        set(bandParam(i, "active"), s.active ? 1.0f : 0.0f);
    }
    soloBand.store(-1);
}

void ContourProcessor::setPresetInfo(const juce::String& name, const juce::String& folder, const juce::String& path) {
    apvts.state.setProperty("presetName", name, nullptr);
    apvts.state.setProperty("presetFolder", folder, nullptr);
    apvts.state.setProperty("presetPath", path, nullptr);
}

void ContourProcessor::selectAB(int slot) {
    slot = juce::jlimit(0, 1, slot);
    if (slot == abSlot) return;
    abSlots[abSlot] = apvts.copyState();
    if (abSlots[slot].isValid()) apvts.replaceState(abSlots[slot].createCopy());
    abSlot = slot;
    soloBand.store(-1);
    undoManager.clearUndoHistory();
}

void ContourProcessor::copyToOtherSlot() { abSlots[1 - abSlot] = apvts.copyState(); }

// ---------------------------------------------------------------------------------------------
void ContourProcessor::getStateInformation(juce::MemoryBlock& destData) {
    juce::ValueTree root("ContourEQState");
    root.setProperty("version", 1, nullptr);
    root.appendChild(apvts.copyState(), nullptr);
    root.appendChild(uiState.createCopy(), nullptr);
    juce::ValueTree ab("AB");
    ab.setProperty("slot", abSlot, nullptr);
    if (abSlots[1 - abSlot].isValid()) {
        juce::ValueTree other("Other");
        other.appendChild(abSlots[1 - abSlot].createCopy(), nullptr);
        ab.appendChild(other, nullptr);
    }
    root.appendChild(ab, nullptr);
    if (auto xml = root.createXml()) copyXmlToBinary(*xml, destData);
}

void ContourProcessor::setStateInformation(const void* data, int sizeInBytes) {
    auto xml = getXmlFromBinary(data, sizeInBytes);
    if (xml == nullptr) return;
    auto root = juce::ValueTree::fromXml(*xml);
    if (!root.hasType("ContourEQState")) return;

    auto params = root.getChildWithName(apvts.state.getType());
    if (params.isValid()) apvts.replaceState(params);

    auto ui = root.getChildWithName("UI");
    if (ui.isValid()) {
        uiState.copyPropertiesFrom(ui, nullptr);
        const auto ana = uiState.getProperty("analyzer", "Post").toString();
        analyzerMode.store(ana == "Pre" ? AnaPre : (ana == "Off" ? AnaOff : AnaPost));
    }

    auto ab = root.getChildWithName("AB");
    abSlots[0] = abSlots[1] = {};
    abSlot = ab.isValid() ? juce::jlimit(0, 1, (int) ab.getProperty("slot", 0)) : 0;
    if (ab.isValid()) {
        auto other = ab.getChildWithName("Other");
        if (other.isValid() && other.getNumChildren() > 0) abSlots[1 - abSlot] = other.getChild(0).createCopy();
    }
    soloBand.store(-1);
    undoManager.clearUndoHistory();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ContourProcessor(); }
