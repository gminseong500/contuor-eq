#include "Theme.h"
#include "BinaryData.h"

namespace ceq::ui {

namespace {
struct Faces {
    juce::Typeface::Ptr light, regular, italic, medium, semibold, mono, monoMedium;
    Faces() {
        using namespace ContourFonts;
        light = juce::Typeface::createSystemTypefaceFor(InterLight_ttf, InterLight_ttfSize);
        regular = juce::Typeface::createSystemTypefaceFor(InterRegular_ttf, InterRegular_ttfSize);
        italic = juce::Typeface::createSystemTypefaceFor(InterItalic_ttf, InterItalic_ttfSize);
        medium = juce::Typeface::createSystemTypefaceFor(InterMedium_ttf, InterMedium_ttfSize);
        semibold = juce::Typeface::createSystemTypefaceFor(InterSemiBold_ttf, InterSemiBold_ttfSize);
        mono = juce::Typeface::createSystemTypefaceFor(JetBrainsMonoRegular_ttf, JetBrainsMonoRegular_ttfSize);
        monoMedium = juce::Typeface::createSystemTypefaceFor(JetBrainsMonoMedium_ttf, JetBrainsMonoMedium_ttfSize);
    }
};
Faces& faces() {
    static Faces f;
    return f;
}
} // namespace

juce::Font inter(float px, Weight w, bool italic) {
    auto& f = faces();
    juce::Typeface::Ptr tf = italic ? f.italic
                           : w == Weight::Light  ? f.light
                           : w == Weight::Medium ? f.medium
                           : w == Weight::SemiBold ? f.semibold
                                                   : f.regular;
    return juce::Font(juce::FontOptions(tf).withPointHeight(px));
}

juce::Font mono(float px, bool medium) {
    auto& f = faces();
    return juce::Font(juce::FontOptions(medium ? f.monoMedium : f.mono).withPointHeight(px));
}

juce::Colour bandColour(float freq) {
    const float t = (std::log10(juce::jmax(20.0f, freq)) - std::log10(20.0f)) / 3.0f;
    const float hue = std::fmod(230.0f + 150.0f * t, 360.0f) / 360.0f;
    return juce::Colour::fromHSL(hue, 0.88f, 0.62f, 1.0f);
}

juce::Path svgPath(const char* d, float vbW, float vbH, juce::Rectangle<float> area) {
    auto p = juce::Drawable::parseSVGPath(d);
    p.applyTransform(juce::AffineTransform::scale(area.getWidth() / vbW, area.getHeight() / vbH)
                         .translated(area.getX(), area.getY()));
    return p;
}

void strokeSvg(juce::Graphics& g, const char* d, float vbW, float vbH, juce::Rectangle<float> area, float sw,
               juce::Colour c) {
    g.setColour(c);
    g.strokePath(svgPath(d, vbW, vbH, area),
                 juce::PathStrokeType(sw * area.getWidth() / vbW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void FlatButton::paintButton(juce::Graphics& g, bool over, bool down) {
    auto r = getLocalBounds().toFloat();
    const float alpha = isEnabled() ? 1.0f : 0.3f;
    g.setColour(bg.withMultipliedAlpha(alpha));
    g.fillRoundedRectangle(r, radius);
    if ((over || down) && isEnabled()) {
        g.setColour(hoverBg.withMultipliedAlpha(down ? 1.8f : 1.0f));
        g.fillRoundedRectangle(r, radius);
    }
    if (!border.isTransparent()) {
        g.setColour(border.withMultipliedAlpha(alpha));
        g.drawRoundedRectangle(r.reduced(0.5f), radius, 1.0f);
    }
    const auto c = fg.withMultipliedAlpha(alpha);
    if (drawContent) drawContent(g, r, c);
    if (text.isNotEmpty()) {
        g.setColour(c);
        g.setFont(font);
        g.drawText(text, r, juce::Justification::centred, false);
    }
}

LookAndFeel::LookAndFeel() {
    setColour(juce::TextEditor::backgroundColourId, col::bg);
    setColour(juce::TextEditor::textColourId, col::text);
    setColour(juce::TextEditor::highlightColourId, col::accent.withAlpha(0.35f));
    setColour(juce::TextEditor::highlightedTextColourId, col::text);
    setColour(juce::TextEditor::outlineColourId, col::btnBorder);
    setColour(juce::TextEditor::focusedOutlineColourId, col::accent);
    setColour(juce::CaretComponent::caretColourId, col::accent);
    setColour(juce::Label::textColourId, col::text);
    setColour(juce::Label::textWhenEditingColourId, col::text);
    setColour(juce::Label::backgroundWhenEditingColourId, col::bg);
    setColour(juce::Label::outlineWhenEditingColourId, col::accent);
    setColour(juce::ScrollBar::thumbColourId, col::sep);
}

juce::Typeface::Ptr LookAndFeel::getTypefaceForFont(const juce::Font& f) {
    if (f.getTypefaceName() == juce::Font::getDefaultSansSerifFontName())
        return inter(13.0f).getTypefacePtr();
    return LookAndFeel_V4::getTypefaceForFont(f);
}

void LookAndFeel::fillTextEditorBackground(juce::Graphics& g, int w, int h, juce::TextEditor&) {
    g.setColour(col::bg);
    g.fillRoundedRectangle(0, 0, (float) w, (float) h, 5.0f);
}

void LookAndFeel::drawTextEditorOutline(juce::Graphics& g, int w, int h, juce::TextEditor& te) {
    g.setColour(te.hasKeyboardFocus(true) ? col::accent : col::btnBorder);
    g.drawRoundedRectangle(0.5f, 0.5f, (float) w - 1.0f, (float) h - 1.0f, 5.0f, 1.0f);
}

void LookAndFeel::drawScrollbar(juce::Graphics& g, juce::ScrollBar&, int x, int y, int w, int h, bool vertical,
                                int thumbStart, int thumbSize, bool over, bool down) {
    juce::Rectangle<float> t = vertical ? juce::Rectangle<float>((float) x + 2, (float) thumbStart, (float) w - 4, (float) thumbSize)
                                        : juce::Rectangle<float>((float) thumbStart, (float) y + 2, (float) thumbSize, (float) h - 4);
    g.setColour(col::sep.brighter(over || down ? 0.3f : 0.0f));
    g.fillRoundedRectangle(t, 2.0f);
}

} // namespace ceq::ui
