#include "CurveView.h"
#include "../PluginProcessor.h"

namespace ceq::ui {

CurveView::CurveView(ContourProcessor& p) : proc(p), params{p}, popup(p) {
    setWantsKeyboardFocus(true);
    spec.fill(-120.0f);
    addChildComponent(popup);
    popup.onClose = [this] { select(-1); };
    popup.onDelete = [this] { removeBand(selected); };
    startTimerHz(60);
}

CurveView::~CurveView() { stopTimer(); }

void CurveView::resized() {
    rebuildCurves(true);
    layoutPopup();
}

// ------------------------------------------------------------------------------------------
void CurveView::rebuildCurves(bool force) {
    const auto now = proc.getBandSettings();
    const double fs = proc.getSampleRateSafe();
    bool same = !force && fs == cacheFs;
    if (same)
        for (int i = 0; i < kNumBands && same; ++i) {
            const auto &a = now[(size_t) i], &b = cache[(size_t) i];
            same = a.active == b.active && a.on == b.on && a.type == b.type && a.freq == b.freq && a.gain == b.gain &&
                   a.q == b.q && a.slope == b.slope;
        }
    if (same) return;
    cache = now;
    cacheFs = fs;

    const int cols = juce::jmax(2, (int) (pw() / 2.0f) + 1);
    colFreq.resize((size_t) cols);
    for (int c = 0; c < cols; ++c) colFreq[(size_t) c] = fOfX(PL + pw() * (float) c / (float) (cols - 1));
    sumDb.assign((size_t) cols, 0.0f);

    for (int i = 0; i < kNumBands; ++i) {
        auto& v = bandDb[(size_t) i];
        v.assign((size_t) cols, 0.0f);
        const auto& s = cache[(size_t) i];
        nodeDb[(size_t) i] = 0.0f;
        if (!s.active) continue;
        const auto set = dsp::designBand(s.type, s.freq, s.gain, s.q, s.slope, fs);
        const double k = 2.0 * dsp::kPi / fs;
        for (int c = 0; c < cols; ++c) {
            const double f = colFreq[(size_t) c];
            v[(size_t) c] = f < 0.5 * fs ? (float) set.dB(k * f) : v[(size_t) juce::jmax(0, c - 1)];
        }
        nodeDb[(size_t) i] = (float) set.dB(k * juce::jmin((double) s.freq, 0.49 * fs));
        if (s.on)
            for (int c = 0; c < cols; ++c) sumDb[(size_t) c] += v[(size_t) c];
    }
    repaint();
}

float CurveView::nodeY(int b) const {
    const auto& s = cache[(size_t) b];
    return juce::jlimit(14.0f, (float) kHeight - 14.0f, yOf(s.on ? nodeDb[(size_t) b] : 0.0f));
}

juce::Point<float> CurveView::nodePos(int b) const { return {xOf(cache[(size_t) b].freq), nodeY(b)}; }

int CurveView::hitNode(juce::Point<float> p) const {
    auto inside = [&](int b) {
        if (b < 0 || !cache[(size_t) b].active) return false;
        const auto n = nodePos(b);
        return std::abs(p.x - n.x) <= 18.0f && std::abs(p.y - n.y) <= 18.0f;
    };
    if (inside(selected)) return selected;
    for (int b = kNumBands - 1; b >= 0; --b)
        if (inside(b)) return b;
    return -1;
}

// ------------------------------------------------------------------------------------------
void CurveView::select(int band) {
    if (band >= 0 && !proc.getBandSettings()[(size_t) band].active) band = -1;
    selected = band;
    popup.setBand(band);
    popup.setVisible(band >= 0);
    layoutPopup();
    repaint();
}

void CurveView::layoutPopup() {
    if (selected < 0) return;
    const auto n = nodePos(selected);
    const float W = (float) getWidth();
    const int left = (int) juce::jlimit(8.0f, juce::jmax(8.0f, W - 256.0f), n.x - 124.0f);
    const int top = n.y < mid() ? (int) ((float) kHeight - PB - (float) BandPopup::kHeight + 10.0f) : 8;
    popup.setBounds(left, top, BandPopup::kWidth, BandPopup::kHeight);
}

void CurveView::addBandAt(juce::Point<float> p) {
    const auto all = proc.getBandSettings();
    int slot = -1;
    for (int i = 0; i < kNumBands; ++i)
        if (!all[(size_t) i].active) { slot = i; break; }
    if (slot < 0) return;
    proc.undoManager.beginNewTransaction("Add band");
    params.set(slot, "type", (float) Bell, false);
    params.set(slot, "freq", juce::jlimit(kMinFreq, kMaxFreq, fOfX(p.x)), false);
    params.set(slot, "gain", juce::jlimit(-kMaxGain, kMaxGain, (mid() - p.y) / half() * 15.0f), false);
    params.set(slot, "q", 1.0f, false);
    params.set(slot, "slope", 1.0f, false);
    params.set(slot, "on", 1.0f, false);
    params.set(slot, "active", 1.0f, false);
    rebuildCurves(true);
    select(slot);
}

void CurveView::removeBand(int band) {
    if (band < 0) return;
    if (proc.soloBand.load() == band) proc.soloBand.store(-1);
    params.set(band, "active", 0.0f);
    select(-1);
    rebuildCurves(true);
}

// ------------------------------------------------------------------------------------------
void CurveView::mouseMove(const juce::MouseEvent& e) {
    setMouseCursor(hitNode(e.position) >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
}

void CurveView::mouseDown(const juce::MouseEvent& e) {
    grabKeyboardFocus();
    const int hit = hitNode(e.position);
    if (hit < 0) {
        if (e.getNumberOfClicks() == 1) select(-1);
        return;
    }
    select(hit);
    if (e.mods.isPopupMenu()) {
        params.set(hit, "on", cache[(size_t) hit].on ? 0.0f : 1.0f);
        popup.refresh();
        return;
    }
    dragBand = hit;
    dragStart = e.position;
    startFreq = cache[(size_t) hit].freq;
    startGain = cache[(size_t) hit].gain;
    dragGain = !isCut(cache[(size_t) hit].type);
    proc.undoManager.beginNewTransaction("Move band");
    params.begin(hit, "freq");
    if (dragGain) params.begin(hit, "gain");
}

void CurveView::mouseDrag(const juce::MouseEvent& e) {
    if (dragBand < 0) return;
    const float fine = e.mods.isShiftDown() ? 0.2f : 1.0f;
    const auto d = e.position - dragStart;
    const float f = juce::jlimit(kMinFreq, kMaxFreq, startFreq * std::pow(1000.0f, d.x * fine / pw()));
    params.during(dragBand, "freq", f);
    if (dragGain && !e.mods.isCommandDown()) {
        const float dd = -d.y * fine / half() * 15.0f;
        const float mult = cache[(size_t) dragBand].type == Bell ? 1.0f : 2.0f;
        params.during(dragBand, "gain", juce::jlimit(-kMaxGain, kMaxGain, startGain + dd * mult));
    }
    rebuildCurves(false);
    layoutPopup();
    popup.refresh();
}

void CurveView::mouseUp(const juce::MouseEvent&) {
    if (dragBand < 0) return;
    params.end(dragBand, "freq");
    if (dragGain) params.end(dragBand, "gain");
    dragBand = -1;
}

void CurveView::mouseDoubleClick(const juce::MouseEvent& e) {
    const int hit = hitNode(e.position);
    if (hit >= 0) {
        params.set(hit, "gain", 0.0f);
        popup.refresh();
        return;
    }
    addBandAt(e.position);
}

void CurveView::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) {
    int b = hitNode(e.position);
    if (b < 0) b = selected;
    if (b < 0 || w.deltaY == 0.0f) return;
    const auto now = juce::Time::currentTimeMillis();
    if (now - lastWheelMs > 600) proc.undoManager.beginNewTransaction("Change Q");
    lastWheelMs = now;
    const float q = proc.getBandSettings()[(size_t) b].q;
    params.set(b, "q", juce::jlimit(kMinQ, kMaxQ, w.deltaY > 0 ? q * 1.12f : q / 1.12f), false);
    rebuildCurves(false);
    popup.refresh();
}

bool CurveView::keyPressed(const juce::KeyPress& k) {
    if ((k == juce::KeyPress::deleteKey || k == juce::KeyPress::backspaceKey) && selected >= 0) {
        removeBand(selected);
        return true;
    }
    if (k == juce::KeyPress::escapeKey && selected >= 0) {
        select(-1);
        return true;
    }
    return false;
}

// ------------------------------------------------------------------------------------------
void CurveView::updateSpectrum() {
    const int mode = proc.getAnalyzerMode();
    const int got = proc.pullAnalyzerSamples(pullBuf.data(), (int) pullBuf.size());
    if (mode == ContourProcessor::AnaOff) {
        specValid = false;
        return;
    }
    for (int i = 0; i < got; ++i) {
        ring[(size_t) ringPos] = pullBuf[(size_t) i];
        ringPos = (ringPos + 1) % kFftSize;
    }
    // newest kFftSize samples, oldest first
    for (int i = 0; i < kFftSize; ++i) fftData[(size_t) i] = ring[(size_t) ((ringPos + i) % kFftSize)];
    std::fill(fftData.begin() + kFftSize, fftData.end(), 0.0f);
    window.multiplyWithWindowingTable(fftData.data(), (size_t) kFftSize);
    fft.performFrequencyOnlyForwardTransform(fftData.data(), true);

    const double fs = proc.getSampleRateSafe();
    const float binHz = (float) (fs / kFftSize);
    const float norm = 4.0f / (float) kFftSize;
    for (int i = 0; i < kSpecPoints; ++i) {
        const float f = 20.0f * std::pow(1000.0f, (float) i / (kSpecPoints - 1));
        const float fLo = 20.0f * std::pow(1000.0f, ((float) i - 0.5f) / (kSpecPoints - 1));
        const float fHi = 20.0f * std::pow(1000.0f, ((float) i + 0.5f) / (kSpecPoints - 1));
        float mag;
        const float bLo = fLo / binHz, bHi = fHi / binHz;
        if (bHi - bLo < 1.0f) { // interpolate
            const float b = f / binHz;
            const int b0 = juce::jlimit(0, kFftSize / 2 - 1, (int) b);
            const float t = b - (float) b0;
            mag = fftData[(size_t) b0] * (1 - t) + fftData[(size_t) juce::jmin(kFftSize / 2, b0 + 1)] * t;
        } else {
            mag = 0;
            for (int b = (int) bLo; b <= juce::jmin(kFftSize / 2, (int) bHi); ++b) mag = juce::jmax(mag, fftData[(size_t) b]);
        }
        float db = juce::Decibels::gainToDecibels(mag * norm, -120.0f) + 4.5f * std::log2(f / 1000.0f);
        if (f > 0.5 * fs) db = -120.0f;
        auto& s = spec[(size_t) i];
        s = db > s ? s + 0.6f * (db - s) : juce::jmax(db, s - 1.2f);
    }
    specValid = true;
}

void CurveView::timerCallback() {
    rebuildCurves(false);
    if (selected >= 0 && !cache[(size_t) selected].active) select(-1);
    if (selected >= 0 && dragBand < 0) {
        layoutPopup();
        popup.refresh();
    }
    updateSpectrum();
    repaint();
}

// ------------------------------------------------------------------------------------------
void CurveView::paint(juce::Graphics& g) {
    const float W = (float) getWidth(), H = (float) kHeight;
    g.fillAll(col::bg);

    const float x0 = xOf(20.0f), x1 = xOf(20000.0f), y0 = yOf(0.0f);

    // analyzer
    if (specValid) {
        juce::Path sp;
        const float bottom = H - PB, span = H - PT - PB;
        sp.startNewSubPath(x0, bottom);
        for (int i = 0; i < kSpecPoints; ++i) {
            const float f = 20.0f * std::pow(1000.0f, (float) i / (kSpecPoints - 1));
            const float y = juce::jlimit(PT - 10.0f, bottom, bottom - (spec[(size_t) i] + 80.0f) / 80.0f * span);
            sp.lineTo(xOf(f), y);
        }
        sp.lineTo(x1, bottom);
        sp.closeSubPath();
        g.setColour(juce::Colours::white.withAlpha(0.07f));
        g.fillPath(sp);
    }

    // grid crosses
    static const float FL[] = {20, 50, 100, 200, 500, 1000, 2000, 5000, 10000, 20000};
    static const char* FLT[] = {"20", "50", "100", "200", "500", "1k", "2k", "5k", "10k", "20k"};
    static const int DB[] = {12, 9, 6, 3, 0, -3, -6, -9, -12};
    g.setColour(col::grid);
    for (float f : FL)
        for (int d : DB) {
            const float x = xOf(f), y = yOf((float) d);
            g.fillRect(x - 3.0f, y - 0.5f, 6.0f, 1.0f);
            g.fillRect(x - 0.5f, y - 3.0f, 1.0f, 6.0f);
        }
    // dashed 0 dB line
    for (float x = x0; x < x1; x += 6.0f) g.fillRect(x, y0 - 0.5f, juce::jmin(2.0f, x1 - x), 1.0f);

    // band curves
    const bool bypassed = proc.param(pid::bypass)->getValue() > 0.5f;
    const float groupAlpha = bypassed ? 0.35f : 1.0f;
    const int solo = proc.soloBand.load();
    const int cols = (int) colFreq.size();
    auto colX = [&](int c) { return PL + pw() * (float) c / (float) (cols - 1); };
    auto clampY = [&](float d) { return juce::jlimit(-20.0f, H + 20.0f, yOf(d)); };

    { // curves are clipped to the plot so steep cuts don't run into the labels
    juce::Graphics::ScopedSaveState clipState(g);
    g.reduceClipRegion(0, 0, getWidth(), (int) (H - PB) + 6);
    if (view != Sum && cols > 1) {
        for (int b = 0; b < kNumBands; ++b) {
            const auto& s = cache[(size_t) b];
            if (!s.active || !s.on) continue;
            const bool dim = solo >= 0 && solo != b;
            auto c = bandColour(s.freq);
            if (bypassed) c = c.withSaturation(0.0f);
            juce::Path line;
            line.startNewSubPath(colX(0), clampY(bandDb[(size_t) b][0]));
            for (int i = 1; i < cols; ++i) line.lineTo(colX(i), clampY(bandDb[(size_t) b][(size_t) i]));
            juce::Path fill(line);
            fill.lineTo(x1, y0);
            fill.lineTo(x0, y0);
            fill.closeSubPath();
            const float fillA = isCut(s.type) ? 0.6f : 1.0f;
            g.setColour(c.withAlpha((dim ? 0.08f : (b == selected ? 0.5f : 0.36f)) * fillA * groupAlpha));
            g.fillPath(fill);
            g.setColour(c.withAlpha((dim ? 0.15f : 0.9f) * groupAlpha));
            g.strokePath(line, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved));
        }
    }

    if (view != Bands && cols > 1) {
        juce::Path sum;
        sum.startNewSubPath(colX(0), clampY(sumDb[0]));
        for (int i = 1; i < cols; ++i) sum.lineTo(colX(i), clampY(sumDb[(size_t) i]));
        g.setColour(juce::Colours::white.withAlpha(0.9f * groupAlpha));
        g.strokePath(sum, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    }

    // axis labels
    g.setFont(mono(12.0f));
    g.setColour(col::freqLabel);
    for (int i = 0; i < 10; ++i) g.drawText(FLT[i], juce::Rectangle<float>(xOf(FL[i]) - 20.0f, 552.0f, 40.0f, 16.0f), juce::Justification::centredTop);
    g.setFont(mono(11.0f));
    for (int d : DB) {
        g.setColour(d > 0 ? col::dbPos : (d < 0 ? col::dbNeg : col::dim));
        const juce::String t = (d > 0 ? "+" : (d < 0 ? juce::String::fromUTF8("\xe2\x88\x92") : "")) + juce::String(std::abs(d));
        g.drawText(t, juce::Rectangle<float>(4.0f, yOf((float) d) - 8.0f, 30.0f, 16.0f), juce::Justification::centredRight);
    }

    // solo badge
    if (solo >= 0 && cache[(size_t) solo].active) {
        const juce::String t = juce::String::fromUTF8("SOLO \xc2\xb7 BAND ") + juce::String(solo + 1);
        const auto f = inter(11.0f, Weight::SemiBold).withExtraKerningFactor(0.08f);
        const float w = juce::GlyphArrangement::getStringWidth(f, t) + 20.0f;
        juce::Rectangle<float> r(52.0f, 10.0f, w, 24.0f);
        g.setColour(col::soloBg);
        g.fillRoundedRectangle(r, 12.0f);
        g.setColour(col::soloFg);
        g.setFont(f);
        g.drawText(t, r, juce::Justification::centred);
    }

    // nodes
    auto drawNode = [&](int b) {
        const auto& s = cache[(size_t) b];
        const auto p = nodePos(b);
        const bool on = b == selected;
        const float size = on ? 18.0f : 14.0f;
        const auto c = bandColour(s.freq);
        const float a = s.on ? 1.0f : 0.35f;
        auto r = juce::Rectangle<float>(size, size).withCentre(p);
        if (on) {
            juce::Path e;
            e.addEllipse(r);
            juce::DropShadow(c.withAlpha(0.9f), 14, {}).drawForPath(g, e);
        }
        g.setColour(c.withMultipliedAlpha(a));
        g.fillEllipse(r);
        g.setColour((on ? juce::Colours::white : col::bg).withMultipliedAlpha(a));
        g.drawEllipse(r.reduced(1.0f), 2.0f);
    };
    for (int b = 0; b < kNumBands; ++b)
        if (cache[(size_t) b].active && b != selected) drawNode(b);
    if (selected >= 0 && cache[(size_t) selected].active) drawNode(selected);

    // popup shadow (the popup itself is a child component)
    if (popup.isVisible())
        juce::DropShadow(juce::Colours::black.withAlpha(0.55f), 36, {0, 14}).drawForRectangle(g, popup.getBounds());

    juce::ignoreUnused(W);
}

} // namespace ceq::ui
