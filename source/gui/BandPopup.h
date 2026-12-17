#pragma once

#include "Theme.h"
#include "../Params.h"

class ContourProcessor;

namespace ceq::ui {

// Helper for writing band parameters from the GUI with proper host gestures + undo grouping.
struct BandParams {
    ContourProcessor& proc;
    BandSettings get(int band) const;
    void set(int band, const char* what, float value, bool newTransaction = true);
    void begin(int band, const char* what);
    void during(int band, const char* what, float value);
    void end(int band, const char* what);
};

// The floating band editor ("Band N" card) from the design.
class BandPopup : public juce::Component {
public:
    explicit BandPopup(ContourProcessor& p);

    static constexpr int kWidth = 248, kHeight = 186;

    void setBand(int index);
    int getBand() const { return band; }
    void refresh(); // pull values from parameters

    std::function<void()> onClose, onDelete;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    ContourProcessor& proc;
    BandParams params;
    int band = -1;
    BandSettings cur;

    FlatButton solo, power, del, close;
    std::array<FlatButton, 5> types;
    struct Row {
        juce::String label;
        juce::Label value;
        FlatButton dec, inc;
    };
    std::array<Row, 3> rows;

    void step(int row, int dir);
    void typed(int row, const juce::String& text);
};

} // namespace ceq::ui
