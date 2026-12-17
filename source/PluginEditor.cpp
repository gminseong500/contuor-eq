#include "PluginEditor.h"

using namespace ceq;

ContourEditor::ContourEditor(ContourProcessor& p)
    : AudioProcessorEditor(&p), proc(p), browser(p), curve(p), meter(p) {
    setLookAndFeel(&lnf);

    content.setSize(kW, kH);
    addAndMakeVisible(content);
    for (juce::Component* c : {(juce::Component*) &top, (juce::Component*) &browser, (juce::Component*) &curve,
                               (juce::Component*) &meter, (juce::Component*) &bottom})
        content.addAndMakeVisible(c);
    content.addChildComponent(dialog);

    // ---- top bar -------------------------------------------------------------------------
    top.onBrowser = [this] {
        proc.uiState.setProperty("browser", !browserOn(), nullptr);
        curve.select(-1);
        layoutContent();
    };
    top.onPrev = [this] { proc.presets.step(-1); browser.rebuild(); };
    top.onNext = [this] { proc.presets.step(+1); browser.rebuild(); };
    top.onSave = [this] {
        if (!proc.presets.saveCurrent()) promptNewPreset();
        browser.rebuild();
    };
    top.onUndo = [this] { proc.undoManager.undo(); };
    top.onRedo = [this] { proc.undoManager.redo(); };
    top.onAB = [this](int slot) {
        proc.selectAB(slot);
        curve.select(-1);
        browser.rebuild();
        syncFromState();
    };
    top.onCopy = [this] { proc.copyToOtherSlot(); };
    top.onFull = [this] {
        const double s = (double) getWidth() / kW;
        const double target = s < 1.2 ? 1.4 : 1.0;
        setSize(juce::roundToInt(kW * target), juce::roundToInt(kH * target));
    };

    // ---- browser ------------------------------------------------------------------------
    browser.onNewPreset = [this] { promptNewPreset(); };
    browser.onNewFolder = [this] {
        dialog.show("New folder", "", [this](const juce::String& name) {
            if (proc.presets.createFolder(name)) proc.uiState.setProperty("openFolder", juce::File::createLegalFileName(name), nullptr);
            browser.rebuild();
        });
    };

    // ---- bottom bar ---------------------------------------------------------------------
    bottom.view.onChange = [this](int v) {
        static const char* n[] = {"Bands", "Sum", "Both"};
        proc.uiState.setProperty("view", n[v], nullptr);
        curve.setViewMode(v);
    };
    bottom.channel.onChange = [this](int v) {
        auto* c = proc.param(pid::channel);
        proc.undoManager.beginNewTransaction("Channel");
        c->beginChangeGesture();
        c->setValueNotifyingHost(c->convertTo0to1((float) v));
        c->endChangeGesture();
    };
    bottom.analyzer.onChange = [this](int v) { proc.setAnalyzerMode(v); };
    bottom.phase.onClick = [this] {
        auto* ph = proc.param(pid::phase);
        proc.undoManager.beginNewTransaction("Phase");
        ph->beginChangeGesture();
        ph->setValueNotifyingHost(ph->getValue() > 0.5f ? 0.0f : 1.0f);
        ph->endChangeGesture();
    };

    syncFromState();

    setResizable(true, true);
    if (auto* c = getConstrainer()) {
        c->setFixedAspectRatio((double) kW / kH);
        c->setSizeLimits(kW * 6 / 10, kH * 6 / 10, kW * 2, kH * 2);
    }
    const double scale = juce::jlimit(0.6, 2.0, (double) proc.uiState.getProperty("scale", 1.0));
    setSize(juce::roundToInt(kW * scale), juce::roundToInt(kH * scale));
    startTimerHz(15);
}

ContourEditor::~ContourEditor() {
    stopTimer();
    setLookAndFeel(nullptr);
}

void ContourEditor::paint(juce::Graphics& g) { g.fillAll(ui::col::bg); }

void ContourEditor::resized() {
    const float s = (float) getWidth() / (float) kW;
    content.setTransform(juce::AffineTransform::scale(s));
    proc.uiState.setProperty("scale", s, nullptr);
    layoutContent();
}

void ContourEditor::layoutContent() {
    const bool b = browserOn();
    const int bw = b ? 200 : 0;
    top.setBounds(0, 0, kW, 48);
    browser.setVisible(b);
    browser.setBounds(0, 48, 200, 584);
    curve.setBounds(bw, 48, kW - 88 - bw, ui::CurveView::kHeight);
    meter.setBounds(kW - 88, 48, 88, 584);
    bottom.setBounds(0, 632, kW, 48);
    dialog.setBounds(0, 0, kW, kH);
    syncFromState();
}

void ContourEditor::syncFromState() {
    const auto view = proc.uiState.getProperty("view", "Both").toString();
    const int v = view == "Bands" ? 0 : (view == "Sum" ? 1 : 2);
    bottom.view.setSelected(v);
    curve.setViewMode(v);
    bottom.analyzer.setSelected(proc.getAnalyzerMode());
    bottom.channel.setSelected((int) proc.param(pid::channel)->convertFrom0to1(proc.param(pid::channel)->getValue()));
    bottom.setPhase(proc.param(pid::phase)->getValue() > 0.5f);
    top.update(browserOn(), proc.presets.currentName(), proc.undoManager.canUndo(), proc.undoManager.canRedo(),
               proc.getABSlot(), getWidth() > kW * 1.2);
}

void ContourEditor::promptNewPreset() {
    const auto folder = browser.openFolderIsUser() ? browser.getOpenFolder() : juce::String(PresetManager::kUserFolder);
    dialog.show("Save preset to \"" + folder + "\"", proc.presets.currentName(), [this, folder](const juce::String& name) {
        if (proc.presets.saveAs(folder, name)) proc.uiState.setProperty("openFolder", juce::File::createLegalFileName(folder), nullptr);
        browser.rebuild();
        syncFromState();
    });
}

void ContourEditor::timerCallback() { syncFromState(); }
