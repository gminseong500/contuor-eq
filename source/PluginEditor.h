#pragma once

#include "PluginProcessor.h"
#include "gui/Theme.h"
#include "gui/CurveView.h"
#include "gui/Panels.h"

class ContourEditor final : public juce::AudioProcessorEditor, private juce::Timer {
public:
    explicit ContourEditor(ContourProcessor&);
    ~ContourEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

    static constexpr int kW = 1120, kH = 680;

private:
    ContourProcessor& proc;
    ceq::ui::LookAndFeel lnf;

    // everything is laid out in design pixels (1120 x 680) inside `content`, which is scaled.
    struct Content : juce::Component {
        void paint(juce::Graphics& g) override { g.fillAll(ceq::ui::col::bg); }
    } content;

    ceq::ui::TopBar top;
    ceq::ui::BrowserPanel browser;
    ceq::ui::CurveView curve;
    ceq::ui::MeterPanel meter;
    ceq::ui::BottomBar bottom;
    ceq::ui::NameDialog dialog;
    juce::TooltipWindow tooltips{this, 600};

    bool browserOn() const { return (bool) proc.uiState.getProperty("browser", true); }
    void layoutContent();
    void syncFromState();
    void promptNewPreset();
    void timerCallback() override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ContourEditor)
};
