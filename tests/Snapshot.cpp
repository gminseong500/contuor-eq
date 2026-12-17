// Renders the real plugin editor to a PNG (used to compare against the HTML design).
// Usage: ContourSnapshot out.png [presetName|-] [selectedBand|-1] [browser 0/1] [solo -1..9]
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "gui/CurveView.h"

template <typename T>
static T* findChild(juce::Component* c) {
    if (auto* t = dynamic_cast<T*>(c)) return t;
    for (auto* ch : c->getChildren())
        if (auto* f = findChild<T>(ch)) return f;
    return nullptr;
}

// Feeds steady sines through processBlock and compares the measured gain with the curve the UI draws.
static int measure() {
    int fails = 0;
    auto run = [&](const char* preset, int channelMode, bool bypass, float outDb) {
        ContourProcessor p;
        p.setPlayConfigDetails(2, 2, 48000.0, 256);
        p.prepareToPlay(48000.0, 256);
        for (const auto& e : p.presets.flat()) if (e.name == preset) p.presets.load(e);
        auto setP = [&](const juce::String& id, float v) { auto* x = p.param(id); x->setValueNotifyingHost(x->convertTo0to1(v)); };
        setP(ceq::pid::channel, (float) channelMode);
        setP(ceq::pid::bypass, bypass ? 1.0f : 0.0f);
        setP(ceq::pid::output, outDb);
        const auto bands = p.getBandSettings();
        double worst = 0;
        for (double f : {40.0, 100.0, 220.0, 700.0, 1500.0, 2800.0, 6000.0, 12000.0}) {
            double expect = bypass ? 0.0 : outDb;
            if (!bypass)
                for (const auto& b : bands)
                    if (b.active && b.on) expect += ceq::dsp::designBand(b.type, b.freq, b.gain, b.q, b.slope, 48000.0).dB(2 * ceq::dsp::kPi * f / 48000.0);
            juce::AudioBuffer<float> buf(2, 256);
            juce::MidiBuffer midi;
            double ph = 0, inE = 0, outL = 0, outR = 0;
            for (int blk = 0; blk < 400; ++blk) {
                for (int i = 0; i < 256; ++i) {
                    const float x = (float) (0.1 * std::sin(ph));
                    ph += 2 * juce::MathConstants<double>::pi * f / 48000.0;
                    buf.setSample(0, i, x);
                    buf.setSample(1, i, channelMode == 2 ? -x : x); // side test: pure S signal
                }
                if (blk >= 300) for (int i = 0; i < 256; ++i) inE += buf.getSample(0, i) * buf.getSample(0, i);
                p.processBlock(buf, midi);
                if (blk >= 300) for (int i = 0; i < 256; ++i) { outL += buf.getSample(0, i) * buf.getSample(0, i); outR += buf.getSample(1, i) * buf.getSample(1, i); }
            }
            const double gL = 10 * std::log10(outL / inE), gR = 10 * std::log10(outR / inE);
            // Mid mode with a mono (mid-only) signal, or Side mode with a side-only signal: EQ applies fully.
            const double err = std::max(std::abs(gL - expect), std::abs(gR - expect));
            worst = std::max(worst, err);
            std::printf("  %-13s ch=%d byp=%d out=%+.0f  f=%6.0f  expect %+6.2f  got L %+6.2f R %+6.2f\n", preset, channelMode, bypass, outDb, f, expect, gL, gR);
        }
        std::printf("  -> worst error %.3f dB\n", worst);
        if (worst > 0.1) ++fails;
    };
    run("Vocal polish", 0, false, 0.0f);
    run("Radio band", 0, false, 0.0f);
    run("Kick punch", 1, false, -3.0f);
    run("Snare crack", 2, false, 0.0f);
    run("Vocal polish", 0, true, 0.0f);
    std::printf(fails ? "MEASURE FAILURES: %d\n" : "MEASURE OK\n", fails);
    return fails;
}

int main(int argc, char** argv) {
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 1 && juce::String(argv[1]) == "measure") return measure();
    const juce::String out = argc > 1 ? argv[1] : "snapshot.png";
    const juce::String preset = argc > 2 ? argv[2] : "Vocal polish";
    const int sel = argc > 3 ? juce::String(argv[3]).getIntValue() : 2;
    const bool browser = argc > 4 ? juce::String(argv[4]).getIntValue() != 0 : true;
    const int solo = argc > 5 ? juce::String(argv[5]).getIntValue() : -1;

    auto proc = std::make_unique<ContourProcessor>();
    proc->setPlayConfigDetails(2, 2, 48000.0, 512);
    proc->prepareToPlay(48000.0, 512);
    for (const auto& e : proc->presets.flat())
        if (e.name == preset) proc->presets.load(e);
    proc->uiState.setProperty("browser", browser, nullptr);
    proc->soloBand.store(solo);

    // pink-ish noise + a few tones through the plugin so the analyzer and meters have content
    juce::AudioBuffer<float> buf(2, 512);
    juce::MidiBuffer midi;
    juce::Random rnd(7);
    double b0 = 0, b1 = 0, b2 = 0, ph = 0;
    for (int blk = 0; blk < 60; ++blk) {
        for (int i = 0; i < 512; ++i) {
            const double w = rnd.nextFloat() * 2 - 1;
            b0 = 0.99765 * b0 + w * 0.0990460; b1 = 0.96300 * b1 + w * 0.2965164; b2 = 0.57000 * b2 + w * 1.0526913;
            ph += 2 * juce::MathConstants<double>::pi * 110.0 / 48000.0;
            const float s = (float) (0.02 * (b0 + b1 + b2 + w * 0.1848) + 0.03 * std::sin(ph) + 0.01 * std::sin(ph * 9.1));
            buf.setSample(0, i, s);
            buf.setSample(1, i, s * 0.9f);
        }
        proc->processBlock(buf, midi);
    }

    std::unique_ptr<juce::AudioProcessorEditor> ed(proc->createEditor());
    ed->setSize(1120, 680);
    if (auto* cv = findChild<ceq::ui::CurveView>(ed.get())) cv->select(sel);
    juce::MessageManager::getInstance()->runDispatchLoopUntil(700);

    // keep meters alive for the shot
    for (int blk = 0; blk < 4; ++blk) proc->processBlock(buf, midi);
    juce::MessageManager::getInstance()->runDispatchLoopUntil(80);

    auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f);
    juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile(out);
    f.deleteFile();
    juce::FileOutputStream os(f);
    juce::PNGImageFormat().writeImageToStream(img, os);
    std::printf("wrote %s\n", f.getFullPathName().toRawUTF8());
    ed.reset();
    return 0;
}
