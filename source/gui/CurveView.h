#pragma once

#include <juce_dsp/juce_dsp.h>
#include "Theme.h"
#include "BandPopup.h"
#include "../dsp/FilterDesign.h"

class ContourProcessor;

namespace ceq::ui {

// The big response display: analyzer, per-band curves, sum curve, draggable nodes, band popup.
class CurveView : public juce::Component, private juce::Timer {
public:
    explicit CurveView(ContourProcessor& p);
    ~CurveView() override;

    enum View { Bands = 0, Sum, Both };
    void setViewMode(int v) { view = v; repaint(); }

    int getSelected() const { return selected; }
    void select(int band);

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseMove(const juce::MouseEvent&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    bool keyPressed(const juce::KeyPress&) override;

    static constexpr int kHeight = 584;

private:
    ContourProcessor& proc;
    BandParams params;
    BandPopup popup;
    int view = Both;
    int selected = -1;

    // geometry (same constants as the design)
    static constexpr float PL = 44, PR = 20, PT = 28, PB = 48;
    float pw() const { return (float) getWidth() - PL - PR; }
    float half() const { return ((float) kHeight - PT - PB) * 0.5f; }
    float mid() const { return PT + half(); }
    float xOf(float f) const { return PL + (std::log10(f) - std::log10(20.0f)) / 3.0f * pw(); }
    float fOfX(float x) const { return 20.0f * std::pow(10.0f, 3.0f * juce::jlimit(0.0f, 1.0f, (x - PL) / pw())); }
    float yOf(float d) const { return mid() - d / 15.0f * half(); }

    // cached curves
    BandArray cache{};
    double cacheFs = 0;
    std::vector<float> colFreq;                         // frequency for each plotted column
    std::array<std::vector<float>, kNumBands> bandDb;   // per-band dB per column
    std::vector<float> sumDb;
    std::array<float, kNumBands> nodeDb{};              // response of each band at its own frequency
    void rebuildCurves(bool force);
    float nodeY(int band) const;
    juce::Point<float> nodePos(int band) const;
    int hitNode(juce::Point<float> p) const;

    // dragging
    int dragBand = -1;
    juce::Point<float> dragStart;
    float startFreq = 0, startGain = 0;
    bool dragGain = false;
    juce::int64 lastWheelMs = 0;

    void addBandAt(juce::Point<float> p);
    void removeBand(int band);
    void layoutPopup();

    // analyzer
    static constexpr int kFftOrder = 12, kFftSize = 1 << kFftOrder, kSpecPoints = 320;
    juce::dsp::FFT fft{kFftOrder};
    juce::dsp::WindowingFunction<float> window{(size_t) kFftSize, juce::dsp::WindowingFunction<float>::hann, false};
    std::vector<float> ring = std::vector<float>(kFftSize, 0.0f), fftData = std::vector<float>(2 * kFftSize, 0.0f),
                       pullBuf = std::vector<float>(1 << 15, 0.0f);
    int ringPos = 0;
    std::array<float, kSpecPoints> spec{};
    bool specValid = false;
    void updateSpectrum();

    void timerCallback() override;
};

} // namespace ceq::ui
