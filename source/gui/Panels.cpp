#include "Panels.h"
#include "../PluginProcessor.h"

namespace ceq::ui {

namespace {
const juce::String minus = juce::String::fromUTF8("\xe2\x88\x92");

void iconize(FlatButton& b, const char* d, float vbW, float vbH, float w, float h, float sw) {
    b.drawContent = [=](juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c) {
        strokeSvg(g, d, vbW, vbH, r.withSizeKeepingCentre(w, h), sw, c);
    };
}

juce::String fmtDb(float db) {
    if (db <= -99.0f) return minus + "INF";
    const float r = std::round(db * 10.0f) / 10.0f;
    return (r > 0 ? "+" : (r < 0 ? minus : juce::String())) + juce::String(std::abs(r), 1);
}
} // namespace

// =============================================================================================
TopBar::TopBar() {
    iconize(browser, "M2 3 H14 A2 2 0 0 1 16 5 V13 A2 2 0 0 1 14 15 H4 A2 2 0 0 1 2 13 Z M7 3 V15", 18, 18, 18, 18, 1.5f);
    iconize(prev, "M2 6.5 L5 3.5 L8 6.5", 10, 10, 10, 10, 1.5f);
    iconize(next, "M2 3.5 L5 6.5 L8 3.5", 10, 10, 10, 10, 1.5f);
    iconize(save, "M3 2.5 H11 L13.5 5 V13.5 H2.5 V2.5 Z M5 2.5 V6 H10 V2.5 M5 13.5 V9.5 H11 V13.5", 16, 16, 16, 16, 1.3f);
    iconize(undo, "M5 4 L2.5 6.5 L5 9 M2.5 6.5 H10 A3.5 3.5 0 0 1 10 13.5 H7", 16, 16, 16, 16, 1.4f);
    iconize(redo, "M11 4 L13.5 6.5 L11 9 M13.5 6.5 H6 A3.5 3.5 0 0 0 6 13.5 H9", 16, 16, 16, 16, 1.4f);
    iconize(copy, "M3 2 L7 6 L3 10", 10, 12, 10, 12, 1.5f);
    iconize(full, "M2.5 6 V2.5 H6 M10 2.5 H13.5 V6 M13.5 10 V13.5 H10 M6 13.5 H2.5 V10", 16, 16, 16, 16, 1.4f);
    a.text = "A";
    b.text = "B";
    for (auto* x : {&a, &b}) x->font = inter(14.0f, Weight::SemiBold);

    browser.setTooltip("Preset browser");
    prev.setTooltip("Previous preset");
    next.setTooltip("Next preset");
    save.setTooltip("Save preset");
    undo.setTooltip("Undo");
    redo.setTooltip("Redo");
    a.setTooltip("Setting A");
    b.setTooltip("Setting B");
    copy.setTooltip("Copy current setting to the other slot");
    full.setTooltip("Larger window");

    for (auto* x : {&prev, &next}) { x->fg = col::dim; x->hoverBg = juce::Colour(0x10FFFFFF); }
    save.fg = col::dim;
    copy.fg = col::dim;
    full.fg = col::mid;

    browser.onClick = [this] { if (onBrowser) onBrowser(); };
    prev.onClick = [this] { if (onPrev) onPrev(); };
    next.onClick = [this] { if (onNext) onNext(); };
    save.onClick = [this] { if (onSave) onSave(); };
    undo.onClick = [this] { if (onUndo) onUndo(); };
    redo.onClick = [this] { if (onRedo) onRedo(); };
    copy.onClick = [this] { if (onCopy) onCopy(); };
    full.onClick = [this] { if (onFull) onFull(); };
    a.onClick = [this] { if (onAB) onAB(0); };
    b.onClick = [this] { if (onAB) onAB(1); };

    for (auto* x : {&browser, &prev, &next, &save, &undo, &redo, &a, &b, &copy, &full}) addAndMakeVisible(x);
}

void TopBar::update(bool browserOn, const juce::String& preset, bool canUndo, bool canRedo, int ab, bool fullOn) {
    browser.bg = browserOn ? col::line : juce::Colours::transparentBlack;
    browser.fg = browserOn ? col::title : col::mid;
    presetName = preset;
    undo.fg = canUndo ? col::mid : col::faint;
    redo.fg = canRedo ? col::mid : col::faint;
    undo.setEnabled(canUndo);
    redo.setEnabled(canRedo);
    a.bg = ab == 0 ? col::line : juce::Colours::transparentBlack;
    a.fg = ab == 0 ? juce::Colours::white : col::dim;
    b.bg = ab == 1 ? col::line : juce::Colours::transparentBlack;
    b.fg = ab == 1 ? juce::Colours::white : col::dim;
    full.bg = fullOn ? col::line : juce::Colours::transparentBlack;
    repaint();
}

void TopBar::resized() {
    browser.setBounds(10, 6, 36, 36);
    presetBox = {52, 8, 260, 32};
    prev.setBounds(presetBox.getRight() - 2 - 26 - 26, 11, 26, 26);
    next.setBounds(presetBox.getRight() - 2 - 26, 11, 26, 26);
    save.setBounds(presetBox.getRight() + 6, 6, 36, 36);

    full.setBounds(1120 - 10 - 36, 6, 36, 36);
    copy.setBounds(1025, 9, 28, 30);
    b.setBounds(989, 9, 30, 30);
    a.setBounds(953, 9, 30, 30);
    redo.setBounds(896, 6, 36, 36);
    undo.setBounds(854, 6, 36, 36);
}

void TopBar::paint(juce::Graphics& g) {
    g.fillAll(col::bar);
    g.setColour(col::line);
    g.fillRect(0, getHeight() - 1, getWidth(), 1);

    // preset box
    g.setColour(col::bg);
    g.fillRoundedRectangle(presetBox.toFloat(), 6.0f);
    g.setColour(col::line);
    g.drawRoundedRectangle(presetBox.toFloat().reduced(0.5f), 6.0f, 1.0f);
    g.setColour(col::preset);
    g.setFont(inter(13.0f, Weight::Regular, true));
    g.drawText(presetName, presetBox.withTrimmedLeft(12).withTrimmedRight(58), juce::Justification::centredLeft, true);

    // separators
    g.setColour(col::sep);
    g.fillRect(942, 14, 1, 20);
    g.fillRect(1063, 14, 1, 20);

    // title  CONTOUR EQ
    const auto f1 = inter(18.0f, Weight::Light).withExtraKerningFactor(0.46f);
    const auto f2 = inter(18.0f, Weight::Medium).withExtraKerningFactor(0.46f);
    const float w1 = juce::GlyphArrangement::getStringWidth(f1, "CONTOUR");
    const float gap = 18.0f * 0.3f;
    const float w2 = juce::GlyphArrangement::getStringWidth(f2, "EQ");
    const float x = 560.0f - (w1 + gap + w2) * 0.5f;
    g.setColour(col::title);
    g.setFont(f1);
    g.drawText("CONTOUR", juce::Rectangle<float>(x, 10.0f, w1 + 4, 28.0f), juce::Justification::centredLeft, false);
    g.setColour(col::accent);
    g.setFont(f2);
    g.drawText("EQ", juce::Rectangle<float>(x + w1 + gap, 10.0f, w2 + 4, 28.0f), juce::Justification::centredLeft, false);
}

// =============================================================================================
void PresetList::setRows(std::vector<Row> r) {
    rows = std::move(r);
    ys.clear();
    int y = 0;
    for (const auto& row : rows) {
        ys.push_back(y);
        y += (row.folder ? 32 : 28) + 2;
    }
    setSize(getWidth(), juce::jmax(10, y));
    repaint();
}

int PresetList::rowAt(int y) const {
    for (int i = (int) rows.size() - 1; i >= 0; --i)
        if (y >= ys[(size_t) i]) return y < ys[(size_t) i] + (rows[(size_t) i].folder ? 32 : 28) ? i : -1;
    return -1;
}

void PresetList::paint(juce::Graphics& g) {
    for (int i = 0; i < (int) rows.size(); ++i) {
        const auto& r = rows[(size_t) i];
        const int h = r.folder ? 32 : 28;
        juce::Rectangle<float> area(0.0f, (float) ys[(size_t) i], (float) getWidth(), (float) h);
        if (!r.folder && r.current) {
            g.setColour(col::selItemBg);
            g.fillRoundedRectangle(area, 6.0f);
        } else if (i == hover) {
            g.setColour(juce::Colour(0x0DFFFFFF));
            g.fillRoundedRectangle(area, 6.0f);
        }
        if (r.folder) {
            auto chev = juce::Drawable::parseSVGPath("M3.5 2 L7 5 L3.5 8");
            chev.applyTransform(juce::AffineTransform::rotation(r.open ? juce::MathConstants<float>::halfPi : 0.0f, 5, 5)
                                    .translated(8.0f, area.getCentreY() - 5.0f));
            g.setColour(col::dim);
            g.strokePath(chev, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            strokeSvg(g, "M1 2 H5.5 L7 3.5 H14 V12 H1 Z", 15, 13, {26.0f, area.getCentreY() - 6.5f, 15.0f, 13.0f}, 1.2f,
                      r.user ? col::accent.withAlpha(0.8f) : col::dim);
            g.setColour(col::light);
            g.setFont(inter(14.0f, Weight::Medium));
            g.drawText(r.name, area.withTrimmedLeft(49).withTrimmedRight(4), juce::Justification::centredLeft, true);
        } else {
            g.setColour(r.current ? col::accent : col::mid);
            g.setFont(inter(13.0f));
            g.drawText(r.name, area.withTrimmedLeft(41).withTrimmedRight(4), juce::Justification::centredLeft, true);
        }
    }
}

void PresetList::mouseMove(const juce::MouseEvent& e) {
    const int h = rowAt(e.y);
    if (h != hover) { hover = h; repaint(); }
    setMouseCursor(h >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
}
void PresetList::mouseExit(const juce::MouseEvent&) { hover = -1; repaint(); }
void PresetList::mouseUp(const juce::MouseEvent& e) {
    const int i = rowAt(e.y);
    if (i >= 0 && e.mouseWasClicked() && onClick) onClick(rows[(size_t) i]);
}

BrowserPanel::BrowserPanel(ContourProcessor& p) : proc(p) {
    auto setup = [this](FlatButton& b, const char* utf8Label, const char* d) {
        b.fg = col::dim;
        const auto label = juce::String::fromUTF8(utf8Label);
        b.drawContent = [label, d](juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c) {
            strokeSvg(g, d, 14, 14, {r.getX() + 8.0f, r.getCentreY() - 7.0f, 14.0f, 14.0f}, 1.4f, c);
            g.setColour(c);
            g.setFont(inter(13.0f, Weight::Regular, true));
            g.drawText(label, r.withTrimmedLeft(32), juce::Justification::centredLeft, false);
        };
        addAndMakeVisible(b);
    };
    setup(newPreset, "New preset\xe2\x80\xa6", "M7 2 V12 M2 7 H12");
    setup(newFolder, "New folder\xe2\x80\xa6", "M1.5 3 H5.5 L7 4.5 H12.5 V11.5 H1.5 Z M7 6.5 V10 M5.25 8.25 H8.75");
    newPreset.onClick = [this] { if (onNewPreset) onNewPreset(); };
    newFolder.onClick = [this] { if (onNewFolder) onNewFolder(); };

    viewport.setViewedComponent(&list, false);
    viewport.setScrollBarsShown(true, false);
    viewport.setScrollBarThickness(6);
    addAndMakeVisible(viewport);

    list.onClick = [this](const PresetList::Row& r) {
        if (r.folder) {
            const auto cur = proc.uiState.getProperty("openFolder").toString();
            proc.uiState.setProperty("openFolder", cur == r.name ? juce::String() : r.name, nullptr);
        } else {
            proc.presets.load(r.entry);
        }
        rebuild();
        if (onChanged) onChanged();
    };
}

juce::String BrowserPanel::getOpenFolder() const { return proc.uiState.getProperty("openFolder").toString(); }

bool BrowserPanel::openFolderIsUser() const {
    for (const auto& f : proc.presets.folders())
        if (f.name == getOpenFolder()) return f.user;
    return false;
}

void BrowserPanel::rebuild() {
    std::vector<PresetList::Row> rows;
    const auto open = getOpenFolder();
    const auto curName = proc.presets.currentName(), curFolder = proc.presets.currentFolder();
    for (const auto& f : proc.presets.folders()) {
        PresetList::Row fr;
        fr.folder = true;
        fr.name = f.name;
        fr.open = f.name == open;
        fr.user = f.user;
        rows.push_back(fr);
        if (!fr.open) continue;
        for (const auto& e : f.items) {
            PresetList::Row r;
            r.folder = false;
            r.name = e.name;
            r.folderName = f.name;
            r.current = e.name == curName && e.folder == curFolder;
            r.entry = e;
            rows.push_back(r);
        }
    }
    list.setSize(viewport.getWidth() - 8, list.getHeight());
    list.setRows(std::move(rows));
}

void BrowserPanel::paint(juce::Graphics& g) {
    g.fillAll(col::panel);
    g.setColour(col::line);
    g.fillRect(getWidth() - 1, 0, 1, getHeight());
    g.fillRect(12, 10 + 32 + 2 + 32 + 2 + 6, getWidth() - 24, 1);
}

void BrowserPanel::resized() {
    newPreset.setBounds(8, 10, getWidth() - 16, 32);
    newFolder.setBounds(8, 44, getWidth() - 16, 32);
    viewport.setBounds(8, 91, getWidth() - 10, getHeight() - 91 - 10);
    rebuild();
}

// =============================================================================================
MeterPanel::MeterPanel(ContourProcessor& p) : proc(p) {
    iconize(power, "M7 1.5 V7 M3.6 3.6 A4.6 4.6 0 1 0 10.4 3.6", 14, 14, 14, 14, 1.6f);
    power.radius = 16.0f;
    power.border = col::btnBorder;
    power.setTooltip("Bypass");
    power.onClick = [this] {
        auto* bp = proc.param(pid::bypass);
        proc.undoManager.beginNewTransaction("Bypass");
        bp->beginChangeGesture();
        bp->setValueNotifyingHost(bp->getValue() > 0.5f ? 0.0f : 1.0f);
        bp->endChangeGesture();
    };
    for (auto* b : {&dec, &inc}) {
        b->bg = col::btn;
        b->border = col::btnBorder;
        b->fg = col::text;
        b->radius = 5.0f;
        b->font = inter(13.0f);
        addAndMakeVisible(b);
    }
    dec.text = minus;
    inc.text = "+";
    dec.setTooltip("Lower output gain");
    inc.setTooltip("Raise output gain");
    dec.onClick = [this] { setOut(outDb() - 0.5f, true); };
    inc.onClick = [this] { setOut(outDb() + 0.5f, true); };
    addAndMakeVisible(power);
    startTimerHz(30);
}

MeterPanel::~MeterPanel() { stopTimer(); }

float MeterPanel::outDb() const { return proc.param(pid::output)->convertFrom0to1(proc.param(pid::output)->getValue()); }

void MeterPanel::setOut(float db, bool newTransaction) {
    auto* p = proc.param(pid::output);
    if (newTransaction) proc.undoManager.beginNewTransaction("Output");
    p->beginChangeGesture();
    p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(-kMaxOut, kMaxOut, db)));
    p->endChangeGesture();
    repaint();
}

void MeterPanel::resized() {
    // bottom-up layout: padding 14, buttons 22, gap 8, text 16, gap 8, knob 60, gap 8, meter, gap 8, peak 14, padding 12
    const int w = getWidth(), h = getHeight();
    int y = h - 14 - 22;
    dec.setBounds(w / 2 - 32, y, 30, 22);
    inc.setBounds(w / 2 + 2, y, 30, 22);
    y -= 8 + 16;
    y -= 8 + 60;
    knobArea = {w / 2 - 30, y, 60, 60};
    power.setBounds(knobArea.getX() + 14, knobArea.getY() + 14, 32, 32);
    peakArea = {0, 12, w, 14};
    meterArea = {w / 2 - 24, 12 + 14 + 8, 48, y - 8 - (12 + 14 + 8)};
}

void MeterPanel::timerCallback() {
    const float dt = 1.0f / 30.0f;
    for (int ch = 0; ch < 2; ++ch) {
        const float pk = juce::Decibels::gainToDecibels(proc.takePeak(ch), -100.0f);
        levelDb[ch] = pk > levelDb[ch] ? pk : juce::jmax(pk, levelDb[ch] - 26.0f * dt);
        holdDb = juce::jmax(holdDb, pk);
    }
    const bool byp = proc.param(pid::bypass)->getValue() > 0.5f;
    power.bg = byp ? col::soloBg : col::btn;
    power.fg = byp ? col::soloFg : col::green;
    repaint();
}

void MeterPanel::paint(juce::Graphics& g) {
    g.fillAll(col::panel);
    g.setColour(col::line);
    g.fillRect(0, 0, 1, getHeight());

    // peak readout: current level (grey) + held peak (red). Click to reset the hold.
    g.setFont(mono(11.0f));
    const auto cur = fmtDb(juce::jmax(levelDb[0], levelDb[1]));
    const auto hold = fmtDb(holdDb);
    const auto f = mono(11.0f);
    const float w1 = juce::GlyphArrangement::getStringWidth(f, cur), w2 = juce::GlyphArrangement::getStringWidth(f, hold);
    const float x = (float) getWidth() * 0.5f - (w1 + 8 + w2) * 0.5f;
    g.setColour(col::dim);
    g.drawText(cur, juce::Rectangle<float>(x, (float) peakArea.getY(), w1 + 2, 14.0f), juce::Justification::centredLeft, false);
    g.setColour(holdDb > -0.05f ? col::red : col::peak);
    g.drawText(hold, juce::Rectangle<float>(x + w1 + 8, (float) peakArea.getY(), w2 + 2, 14.0f), juce::Justification::centredLeft, false);

    // meter bars
    const auto m = meterArea.toFloat();
    auto bar = [&](float bx, float db) {
        juce::Rectangle<float> r(bx, m.getY(), 8.0f, m.getHeight());
        juce::ColourGradient grad(col::green, r.getX(), r.getBottom(), col::red, r.getX(), r.getY(), false);
        grad.addColour(0.6, col::green);
        grad.addColour(0.82, col::yellow);
        g.setGradientFill(grad);
        g.fillRoundedRectangle(r, 2.0f);
        const float frac = juce::jlimit(0.0f, 1.0f, 1.0f + db / 66.667f);
        g.setColour(col::meterMask);
        g.fillRoundedRectangle(r.withHeight(r.getHeight() * (1.0f - frac)), 2.0f);
    };
    bar(m.getX(), levelDb[0]);
    bar(m.getRight() - 8.0f, levelDb[1]);
    g.setFont(mono(10.0f));
    g.setColour(col::dim);
    static const std::pair<const char*, float> ticks[] = {{"0", 0}, {"6", 9}, {"12", 18}, {"24", 36}, {"36", 54}, {"60", 90}};
    for (auto& t : ticks)
        g.drawText(t.first, juce::Rectangle<float>(m.getX() + 13.0f, m.getY() + m.getHeight() * t.second / 100.0f - 1.0f, 22.0f, 12.0f),
                   juce::Justification::centredTop, false);

    // output knob arc (-135..135 degrees, value from 0 dB at the top)
    const auto k = knobArea.toFloat();
    const float cx = k.getCentreX(), cy = k.getCentreY(), rad = 25.0f;
    const float db = outDb();
    const float ang = juce::degreesToRadians(-135.0f + 270.0f * juce::jlimit(0.0f, 1.0f, (db + kMaxOut) / (2 * kMaxOut)));
    juce::Path bg, val;
    bg.addCentredArc(cx, cy, rad, rad, 0, juce::degreesToRadians(-135.0f), juce::degreesToRadians(135.0f), true);
    g.setColour(col::sep);
    g.strokePath(bg, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    if (std::abs(ang) > 0.01f) {
        val.addCentredArc(cx, cy, rad, rad, 0, juce::jmin(0.0f, ang), juce::jmax(0.0f, ang), true);
        g.setColour(col::title);
        g.strokePath(val, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    g.setColour(col::title);
    g.fillEllipse(juce::Rectangle<float>(8.0f, 8.0f).withCentre({cx + rad * std::sin(ang), cy - rad * std::cos(ang)}));

    g.setColour(col::text);
    g.setFont(mono(13.0f));
    g.drawText(fmtDb(db) + "dB", juce::Rectangle<float>(0, k.getBottom() + 8.0f, (float) getWidth(), 16.0f), juce::Justification::centred, false);
}

void MeterPanel::mouseDown(const juce::MouseEvent& e) {
    if (peakArea.contains(e.getPosition())) { holdDb = -100.0f; repaint(); return; }
    if (knobArea.contains(e.getPosition())) {
        draggingKnob = true;
        dragStartValue = outDb();
        proc.undoManager.beginNewTransaction("Output");
        proc.param(pid::output)->beginChangeGesture();
    }
}

void MeterPanel::mouseDrag(const juce::MouseEvent& e) {
    if (!draggingKnob) return;
    const float sens = e.mods.isShiftDown() ? 0.02f : 0.1f;
    auto* p = proc.param(pid::output);
    p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(-kMaxOut, kMaxOut, dragStartValue - (float) e.getDistanceFromDragStartY() * sens)));
    repaint();
}

void MeterPanel::mouseUp(const juce::MouseEvent&) {
    if (draggingKnob) proc.param(pid::output)->endChangeGesture();
    draggingKnob = false;
}

void MeterPanel::mouseDoubleClick(const juce::MouseEvent& e) {
    if (knobArea.contains(e.getPosition())) setOut(0.0f, true);
}

void MeterPanel::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) {
    if (!knobArea.contains(e.getPosition()) || w.deltaY == 0.0f) return;
    const auto now = juce::Time::currentTimeMillis();
    const bool fresh = now - lastWheelMs > 600;
    lastWheelMs = now;
    setOut(outDb() + (w.deltaY > 0 ? 0.5f : -0.5f), fresh);
}

// =============================================================================================
Segmented::Segmented(juce::StringArray labels) {
    for (int i = 0; i < labels.size(); ++i) {
        auto* b = buttons.add(new FlatButton());
        b->text = labels[i];
        b->radius = 5.0f;
        b->font = inter(12.0f, Weight::Medium);
        b->onClick = [this, i] {
            setSelected(i);
            if (onChange) onChange(i);
        };
        addAndMakeVisible(b);
    }
    setSelected(0);
}

int Segmented::preferredWidth() const {
    int w = 4;
    for (auto* b : buttons) w += (int) std::ceil(juce::GlyphArrangement::getStringWidth(b->font, b->text)) + 20 + 2;
    return w - 2;
}

void Segmented::setSelected(int i) {
    selected = i;
    for (int k = 0; k < buttons.size(); ++k) {
        buttons[k]->bg = k == i ? col::segOn : juce::Colours::transparentBlack;
        buttons[k]->fg = k == i ? juce::Colours::white : col::mid;
        buttons[k]->repaint();
    }
}

void Segmented::resized() {
    int x = 2;
    for (auto* b : buttons) {
        const int w = (int) std::ceil(juce::GlyphArrangement::getStringWidth(b->font, b->text)) + 20;
        b->setBounds(x, 2, w, getHeight() - 4);
        x += w + 2;
    }
}

void Segmented::paint(juce::Graphics& g) {
    g.setColour(col::bg);
    g.fillRoundedRectangle(getLocalBounds().toFloat(), 7.0f);
    g.setColour(col::line);
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(0.5f), 7.0f, 1.0f);
}

BottomBar::BottomBar() {
    for (auto* s : {&view, &channel, &analyzer}) addAndMakeVisible(s);
    iconize(phase, "M9 4 A5 5 0 1 1 8.99 4 M3 15 L15 3", 18, 18, 18, 18, 1.5f);
    phase.drawContent = [](juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c) {
        auto a = r.withSizeKeepingCentre(18, 18);
        g.setColour(c);
        g.drawEllipse(a.withSizeKeepingCentre(10, 10), 1.5f);
        g.drawLine(a.getX() + 3, a.getY() + 15, a.getX() + 15, a.getY() + 3, 1.5f);
    };
    phase.setTooltip("Invert phase");
    addAndMakeVisible(phase);
}

void BottomBar::setPhase(bool on) {
    phase.bg = on ? col::line : juce::Colours::transparentBlack;
    phase.fg = on ? col::accent : col::mid;
    phase.repaint();
}

void BottomBar::resized() {
    // label widths: VIEW / CHANNEL / ANALYZER with 0.1em tracking
    const auto f = inter(11.0f, Weight::SemiBold).withExtraKerningFactor(0.1f);
    int x = 14;
    auto place = [&](Segmented& s, const char* label) {
        x += (int) std::ceil(juce::GlyphArrangement::getStringWidth(f, label)) + 8;
        const int w = s.preferredWidth();
        s.setBounds(x, 9, w, 30);
        x += w + 22;
    };
    place(view, "VIEW");
    place(channel, "CHANNEL");
    place(analyzer, "ANALYZER");
    phase.setBounds(getWidth() - 14 - 34, 7, 34, 34);
}

void BottomBar::paint(juce::Graphics& g) {
    g.fillAll(col::bar);
    g.setColour(col::line);
    g.fillRect(0, 0, getWidth(), 1);
    const auto f = inter(11.0f, Weight::SemiBold).withExtraKerningFactor(0.1f);
    g.setFont(f);
    g.setColour(col::dim);
    auto label = [&](Segmented& s, const char* t) {
        const int w = (int) std::ceil(juce::GlyphArrangement::getStringWidth(f, t));
        g.drawText(t, s.getX() - 8 - w, 0, w + 4, getHeight(), juce::Justification::centredLeft, false);
    };
    label(view, "VIEW");
    label(channel, "CHANNEL");
    label(analyzer, "ANALYZER");
    g.setFont(inter(11.0f));
    const juce::String hint = juce::String::fromUTF8("Double-click to add a band \xc2\xb7 Scroll for Q");
    g.drawText(hint, juce::Rectangle<int>(analyzer.getRight() + 10, 0, phase.getX() - 22 - analyzer.getRight() - 10, getHeight()),
               juce::Justification::centredRight, true);
}

// =============================================================================================
NameDialog::NameDialog() {
    setInterceptsMouseClicks(true, true);
    setWantsKeyboardFocus(true);
    editor.setFont(inter(14.0f));
    editor.setIndents(10, 8);
    editor.setJustification(juce::Justification::centredLeft);
    editor.onReturnKey = [this] { finish(true); };
    editor.onEscapeKey = [this] { finish(false); };
    addAndMakeVisible(editor);
    ok.text = "Save";
    cancel.text = "Cancel";
    ok.bg = col::accent.withAlpha(0.18f);
    ok.fg = col::accent;
    ok.border = col::accent.withAlpha(0.5f);
    cancel.bg = col::btn;
    cancel.border = col::btnBorder;
    cancel.fg = col::text;
    for (auto* b : {&ok, &cancel}) { b->font = inter(13.0f, Weight::Medium); addAndMakeVisible(b); }
    ok.onClick = [this] { finish(true); };
    cancel.onClick = [this] { finish(false); };
    setVisible(false);
}

void NameDialog::show(const juce::String& t, const juce::String& initial, std::function<void(const juce::String&)> cb) {
    title = t;
    callback = std::move(cb);
    editor.setText(initial, false);
    editor.selectAll();
    setVisible(true);
    toFront(true);
    editor.grabKeyboardFocus();
    repaint();
}

void NameDialog::finish(bool accept) {
    setVisible(false);
    auto cb = std::move(callback);
    callback = nullptr;
    if (accept && cb && editor.getText().trim().isNotEmpty()) cb(editor.getText().trim());
}

void NameDialog::resized() {
    box = getLocalBounds().withSizeKeepingCentre(320, 150);
    editor.setBounds(box.getX() + 16, box.getY() + 48, box.getWidth() - 32, 34);
    ok.setBounds(box.getRight() - 16 - 80, box.getBottom() - 16 - 30, 80, 30);
    cancel.setBounds(ok.getX() - 8 - 80, ok.getY(), 80, 30);
}

void NameDialog::paint(juce::Graphics& g) {
    g.fillAll(juce::Colours::black.withAlpha(0.5f));
    juce::DropShadow(juce::Colours::black.withAlpha(0.6f), 36, {0, 14}).drawForRectangle(g, box);
    g.setColour(col::popup);
    g.fillRoundedRectangle(box.toFloat(), 10.0f);
    g.setColour(col::btnBorder);
    g.drawRoundedRectangle(box.toFloat().reduced(0.5f), 10.0f, 1.0f);
    g.setColour(col::text);
    g.setFont(inter(14.0f, Weight::SemiBold));
    g.drawText(title, box.getX() + 16, box.getY() + 14, box.getWidth() - 32, 24, juce::Justification::centredLeft);
}

void NameDialog::mouseDown(const juce::MouseEvent& e) {
    if (!box.contains(e.getPosition())) finish(false);
}

bool NameDialog::keyPressed(const juce::KeyPress& k) {
    if (k == juce::KeyPress::escapeKey) { finish(false); return true; }
    return false;
}

} // namespace ceq::ui
