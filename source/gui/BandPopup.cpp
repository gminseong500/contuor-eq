#include "BandPopup.h"
#include "../PluginProcessor.h"

namespace ceq::ui {

// ------------------------------------------------------------------------------------------
BandSettings BandParams::get(int b) const { return proc.getBandSettings()[(size_t) b]; }

void BandParams::set(int b, const char* what, float v, bool newTransaction) {
    if (auto* p = proc.bandParam(b, what)) {
        if (newTransaction) proc.undoManager.beginNewTransaction();
        p->beginChangeGesture();
        p->setValueNotifyingHost(p->convertTo0to1(v));
        p->endChangeGesture();
    }
}
void BandParams::begin(int b, const char* what) {
    if (auto* p = proc.bandParam(b, what)) p->beginChangeGesture();
}
void BandParams::during(int b, const char* what, float v) {
    if (auto* p = proc.bandParam(b, what)) p->setValueNotifyingHost(p->convertTo0to1(v));
}
void BandParams::end(int b, const char* what) {
    if (auto* p = proc.bandParam(b, what)) p->endChangeGesture();
}

// ------------------------------------------------------------------------------------------
namespace icon {
const char* solo = "M2.5 10 V8.5 A5.5 5.5 0 0 1 13.5 8.5 V10 M2.5 10 H4.5 V13.5 H2.5 Z M11.5 10 H13.5 V13.5 H11.5 Z";
const char* power = "M7 1.5 V7 M3.6 3.6 A4.6 4.6 0 1 0 10.4 3.6";
const char* trash = "M2 3.5 H12 M5 3.5 V2 H9 V3.5 M3.5 3.5 L4.2 12 H9.8 L10.5 3.5";
const char* close = "M2.5 2.5 L9.5 9.5 M9.5 2.5 L2.5 9.5";
const char* types[5] = {"M1 11 C4 11 5 3 9 3 H17", "M1 3 H5 C8 3 9 9 12 9 H17", "M1 9 H4 C7 9 7 2 9 2 S11 9 14 9 H17",
                        "M1 9 H6 C9 9 10 3 13 3 H17", "M1 3 H9 C13 3 14 11 17 11"};
} // namespace icon

BandPopup::BandPopup(ContourProcessor& p) : proc(p), params{p} {
    setSize(kWidth, kHeight);

    auto iconBtn = [this](FlatButton& b, const char* d, float vb, float sz, float sw) {
        b.drawContent = [d, vb, sz, sw](juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c) {
            strokeSvg(g, d, vb, vb, r.withSizeKeepingCentre(sz, sz), sw, c);
        };
        addAndMakeVisible(b);
    };
    iconBtn(solo, icon::solo, 16, 15, 1.4f);
    iconBtn(power, icon::power, 14, 14, 1.5f);
    iconBtn(del, icon::trash, 14, 14, 1.3f);
    iconBtn(close, icon::close, 12, 12, 1.5f);
    solo.setTooltip("Solo this band");
    power.setTooltip("Band on/off");
    del.setTooltip("Delete band");
    close.setTooltip("Close band editor");

    solo.onClick = [this] {
        proc.soloBand.store(proc.soloBand.load() == band ? -1 : band);
        refresh();
    };
    power.onClick = [this] { params.set(band, "on", cur.on ? 0.0f : 1.0f); refresh(); };
    del.onClick = [this] { if (onDelete) onDelete(); };
    close.onClick = [this] { if (onClose) onClose(); };

    for (int t = 0; t < 5; ++t) {
        auto& b = types[(size_t) t];
        b.radius = 6.0f;
        b.drawContent = [t](juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c) {
            strokeSvg(g, icon::types[t], 18, 12, r.withSizeKeepingCentre(20, 13), 1.5f, c);
        };
        b.setTooltip(typeNames()[t]);
        b.onClick = [this, t] { params.set(band, "type", (float) t); refresh(); };
        addAndMakeVisible(b);
    }

    const char* labels[3] = {"FREQ", "GAIN", "Q"};
    for (int r = 0; r < 3; ++r) {
        auto& row = rows[(size_t) r];
        row.label = labels[r];
        row.value.setFont(mono(13.0f));
        row.value.setColour(juce::Label::textColourId, col::text);
        row.value.setEditable(false, true, false);
        row.value.setTooltip("Double-click to type a value");
        row.value.onTextChange = [this, r] { typed(r, rows[(size_t) r].value.getText()); };
        addAndMakeVisible(row.value);
        for (auto* b : {&row.dec, &row.inc}) {
            b->bg = col::btn;
            b->border = col::btnBorder;
            b->fg = col::text;
            b->radius = 5.0f;
            b->font = inter(14.0f);
            addAndMakeVisible(*b);
        }
        row.dec.text = juce::String::fromUTF8("\xe2\x88\x92");
        row.inc.text = "+";
        row.dec.onClick = [this, r] { step(r, -1); };
        row.inc.onClick = [this, r] { step(r, +1); };
    }
}

void BandPopup::setBand(int index) {
    band = index;
    refresh();
}

void BandPopup::refresh() {
    if (band < 0) return;
    cur = params.get(band);
    const bool cut = isCut(cur.type);
    const bool soloed = proc.soloBand.load() == band;

    solo.bg = soloed ? col::soloBg : juce::Colours::transparentBlack;
    solo.fg = soloed ? col::soloFg : col::mid;
    power.fg = cur.on ? col::green : col::faint;
    del.fg = col::mid;
    close.fg = col::mid;

    for (int t = 0; t < 5; ++t) {
        auto& b = types[(size_t) t];
        const bool on = cur.type == t;
        b.bg = on ? col::segOn : juce::Colours::transparentBlack;
        b.fg = on ? juce::Colours::white : col::mid;
        b.border = on ? col::typeBorderOn : col::sep;
    }

    rows[1].label = cut ? "SLOPE" : "GAIN";
    rows[0].value.setText(formatFreq(cur.freq), juce::dontSendNotification);
    rows[1].value.setText(cut ? slopeNames()[cur.slope] : formatGain(cur.gain), juce::dontSendNotification);
    rows[2].value.setText(juce::String(cur.q, 2), juce::dontSendNotification);
    rows[0].dec.setTooltip("Lower frequency");
    rows[0].inc.setTooltip("Raise frequency");
    rows[1].dec.setTooltip(cut ? "Gentler slope" : "Lower gain");
    rows[1].inc.setTooltip(cut ? "Steeper slope" : "Raise gain");
    rows[2].dec.setTooltip("Wider band");
    rows[2].inc.setTooltip("Narrower band");
    repaint();
}

void BandPopup::step(int r, int dir) {
    if (band < 0) return;
    cur = params.get(band);
    switch (r) {
        case 0: params.set(band, "freq", juce::jlimit(kMinFreq, kMaxFreq, cur.freq * std::pow(2.0f, dir / 6.0f))); break;
        case 1:
            if (isCut(cur.type)) params.set(band, "slope", (float) juce::jlimit(0, 3, cur.slope + dir));
            else params.set(band, "gain", juce::jlimit(-kMaxGain, kMaxGain, cur.gain + 0.5f * (float) dir));
            break;
        default: params.set(band, "q", juce::jlimit(kMinQ, kMaxQ, dir > 0 ? cur.q * 1.2f : cur.q / 1.2f)); break;
    }
    refresh();
}

void BandPopup::typed(int r, const juce::String& text) {
    if (band < 0) return;
    cur = params.get(band);
    const auto t = text.replace(juce::String::fromUTF8("\xe2\x88\x92"), "-");
    switch (r) {
        case 0: {
            const float f = parseFreq(t);
            if (f > 0) params.set(band, "freq", juce::jlimit(kMinFreq, kMaxFreq, f));
            break;
        }
        case 1:
            if (isCut(cur.type)) {
                const int dbOct = t.getIntValue();
                if (dbOct >= 12) params.set(band, "slope", (float) juce::jlimit(0, 3, dbOct / 12 - 1));
            } else if (t.containsAnyOf("0123456789")) {
                params.set(band, "gain", juce::jlimit(-kMaxGain, kMaxGain, t.retainCharacters("0123456789.-+").getFloatValue()));
            }
            break;
        default: {
            const float q = t.getFloatValue();
            if (q > 0) params.set(band, "q", juce::jlimit(kMinQ, kMaxQ, q));
        }
    }
    refresh();
}

void BandPopup::paint(juce::Graphics& g) {
    auto r = getLocalBounds().toFloat();
    g.setColour(col::popup); // (drop shadow is painted by the parent CurveView)
    g.fillRoundedRectangle(r, 10.0f);
    g.setColour(col::btnBorder);
    g.drawRoundedRectangle(r.reduced(0.5f), 10.0f, 1.0f);

    if (band < 0) return;
    // header
    g.setColour(bandColour(cur.freq));
    g.fillEllipse(12.0f, 12.0f + 9.0f, 10.0f, 10.0f);
    g.setColour(col::text);
    g.setFont(inter(13.0f, Weight::SemiBold));
    g.drawText("Band " + juce::String(band + 1), 30, 12, 120, 28, juce::Justification::centredLeft);

    g.setFont(inter(11.0f, Weight::SemiBold).withExtraKerningFactor(0.08f));
    g.setColour(col::dim);
    for (int i = 0; i < 3; ++i) g.drawText(rows[(size_t) i].label, 12, 90 + i * 30, 44, 24, juce::Justification::centredLeft);
}

void BandPopup::resized() {
    int x = kWidth - 12 - 28;
    for (auto* b : {&close, &del, &power, &solo}) {
        b->setBounds(x, 12, 28, 28);
        x -= 28 + 8;
    }
    for (int t = 0; t < 5; ++t) types[(size_t) t].setBounds(12 + t * (41 + 4), 50, 41, 30);
    for (int i = 0; i < 3; ++i) {
        const int y = 90 + i * 30;
        auto& row = rows[(size_t) i];
        row.inc.setBounds(kWidth - 12 - 30, y, 30, 24);
        row.dec.setBounds(kWidth - 12 - 30 - 4 - 30, y, 30, 24);
        row.value.setBounds(12 + 44 + 4 - 4, y, row.dec.getX() - (12 + 44 + 4) - 4 + 4, 24);
        row.value.setBorderSize({0, 4, 0, 4});
    }
}

} // namespace ceq::ui
