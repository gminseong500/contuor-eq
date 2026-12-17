#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace ceq::ui {

// Palette taken from the "Parametric EQ VST UI" design.
namespace col {
inline const juce::Colour bg{0xFF0B0C0F}, panel{0xFF111216}, bar{0xFF15171C}, line{0xFF23262D}, sep{0xFF2A2E37},
    btn{0xFF1F232B}, btnBorder{0xFF2E333D}, popup{0xFF17191E}, text{0xFFE6E8EC}, title{0xFFEDEFF3}, dim{0xFF8B93A1},
    mid{0xFFA3AAB6}, faint{0xFF5D636E}, light{0xFFDADDE3}, preset{0xFFC9CED6}, accent{0xFF8FD3FF},
    grid{0xFF3A3F4A}, freqLabel{0xFF7FD6A4}, dbPos{0xFFB9A3FF}, dbNeg{0xFF6FD3C7}, green{0xFF3DDC97},
    yellow{0xFFF2C94C}, red{0xFFFF6B6B}, peak{0xFFFF7A7A}, soloBg{0xFF3A2A12}, soloFg{0xFFF6C26B},
    selItemBg{0xFF1F2A36}, segOn{0xFF2A2E37}, typeBorderOn{0xFF454B57}, meterMask{0xFF1C1F25};
}

enum class Weight { Light, Regular, Medium, SemiBold };

juce::Font inter(float cssPx, Weight w = Weight::Regular, bool italic = false);
juce::Font mono(float cssPx, bool medium = false);

// Colour of a band from its frequency (same hue mapping as the design).
juce::Colour bandColour(float freq);

// Parse an SVG path (in a viewBox of vbW x vbH) and fit it into `area`.
juce::Path svgPath(const char* d, float vbW, float vbH, juce::Rectangle<float> area);
void strokeSvg(juce::Graphics& g, const char* d, float vbW, float vbH, juce::Rectangle<float> area, float strokeWidth,
               juce::Colour c);

// Small self-painting button: background / foreground / border colours + paint lambda.
class FlatButton : public juce::Button {
public:
    FlatButton() : juce::Button({}) { setMouseCursor(juce::MouseCursor::PointingHandCursor); }

    std::function<void(juce::Graphics&, juce::Rectangle<float>, juce::Colour fg)> drawContent;
    juce::Colour bg = juce::Colours::transparentBlack, fg = col::mid, border = juce::Colours::transparentBlack;
    juce::Colour hoverBg = juce::Colour(0x14FFFFFF);
    float radius = 6.0f;
    juce::String text;
    juce::Font font = inter(12.0f, Weight::Medium);

    void paintButton(juce::Graphics& g, bool over, bool down) override;
};

class LookAndFeel : public juce::LookAndFeel_V4 {
public:
    LookAndFeel();
    juce::Typeface::Ptr getTypefaceForFont(const juce::Font& f) override;
    void fillTextEditorBackground(juce::Graphics&, int w, int h, juce::TextEditor&) override;
    void drawTextEditorOutline(juce::Graphics&, int w, int h, juce::TextEditor&) override;
    void drawScrollbar(juce::Graphics&, juce::ScrollBar&, int x, int y, int w, int h, bool vertical, int thumbStart,
                       int thumbSize, bool over, bool down) override;
};

} // namespace ceq::ui
