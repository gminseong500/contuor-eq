#pragma once

#include "Theme.h"
#include "../PresetManager.h"

class ContourProcessor;

namespace ceq::ui {

// ---------------------------------------------------------------------------------------------
class TopBar : public juce::Component {
public:
    TopBar();
    void update(bool browserOn, const juce::String& preset, bool canUndo, bool canRedo, int ab, bool full);

    std::function<void()> onBrowser, onPrev, onNext, onSave, onUndo, onRedo, onCopy, onFull;
    std::function<void(int)> onAB;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    FlatButton browser, prev, next, save, undo, redo, a, b, copy, full;
    juce::String presetName;
    juce::Rectangle<int> presetBox;
};

// ---------------------------------------------------------------------------------------------
class PresetList : public juce::Component {
public:
    struct Row {
        bool folder;
        juce::String name, folderName;
        bool open = false, current = false, user = false;
        PresetEntry entry;
    };
    void setRows(std::vector<Row> r);

    std::function<void(const Row&)> onClick;

    void paint(juce::Graphics&) override;
    void mouseMove(const juce::MouseEvent&) override;
    void mouseExit(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;

private:
    std::vector<Row> rows;
    std::vector<int> ys;
    int hover = -1;
    int rowAt(int y) const;
};

class BrowserPanel : public juce::Component {
public:
    explicit BrowserPanel(ContourProcessor& p);
    void rebuild();

    std::function<void()> onNewPreset, onNewFolder, onChanged;

    void paint(juce::Graphics&) override;
    void resized() override;

    juce::String getOpenFolder() const;
    bool openFolderIsUser() const;

private:
    ContourProcessor& proc;
    FlatButton newPreset, newFolder;
    juce::Viewport viewport;
    PresetList list;
};

// ---------------------------------------------------------------------------------------------
class MeterPanel : public juce::Component, private juce::Timer {
public:
    explicit MeterPanel(ContourProcessor& p);
    ~MeterPanel() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
    void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

private:
    ContourProcessor& proc;
    FlatButton power, dec, inc;
    float levelDb[2] = {-100.0f, -100.0f};
    float holdDb = -100.0f;
    juce::Rectangle<int> knobArea, peakArea, meterArea;
    bool draggingKnob = false;
    float dragStartValue = 0;
    juce::int64 lastWheelMs = 0;

    float outDb() const;
    void setOut(float db, bool newTransaction);
    void timerCallback() override;
};

// ---------------------------------------------------------------------------------------------
class Segmented : public juce::Component {
public:
    Segmented(juce::StringArray labels);
    void setSelected(int i);
    int getSelected() const { return selected; }
    std::function<void(int)> onChange;
    void paint(juce::Graphics&) override;
    void resized() override;
    int preferredWidth() const;

private:
    juce::OwnedArray<FlatButton> buttons;
    int selected = 0;
};

class BottomBar : public juce::Component {
public:
    BottomBar();
    Segmented view{{"Bands", "Sum", "Both"}}, channel{{"Stereo", "Mid", "Side"}}, analyzer{{"Pre", "Post", "Off"}};
    FlatButton phase;
    void setPhase(bool on);
    void paint(juce::Graphics&) override;
    void resized() override;
};

// ---------------------------------------------------------------------------------------------
class NameDialog : public juce::Component {
public:
    NameDialog();
    void show(const juce::String& title, const juce::String& initial, std::function<void(const juce::String&)> onOk);
    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;
    bool keyPressed(const juce::KeyPress&) override;

private:
    juce::String title;
    juce::TextEditor editor;
    FlatButton ok, cancel;
    std::function<void(const juce::String&)> callback;
    juce::Rectangle<int> box;
    void finish(bool accept);
};

} // namespace ceq::ui
