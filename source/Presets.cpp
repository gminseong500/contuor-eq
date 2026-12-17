#include "Presets.h"

namespace ceq {
namespace {

struct B {
    int type;
    float f, g, q;
    int slope = 1;
};

BandArray make(std::initializer_list<B> list) {
    BandArray a;
    for (int i = 0; i < kNumBands; ++i) {
        a[(size_t) i] = BandSettings{};
        a[(size_t) i].freq = defaultSlotFreq(i);
    }
    int i = 0;
    for (const auto& b : list) {
        auto& s = a[(size_t) i++];
        s.active = true;
        s.on = true;
        s.type = b.type;
        s.freq = b.f;
        s.gain = b.g;
        s.q = b.q;
        s.slope = b.slope;
    }
    return a;
}

} // namespace

const std::vector<FactoryFolder>& factoryPresets() {
    static const std::vector<FactoryFolder> folders = {
        {"Vocals", {
            {"Vocal polish", make({{LowShelf, 70, 4.5f, 0.8f}, {Bell, 220, -5.5f, 1.1f}, {Bell, 700, 7.0f, 1.0f},
                                   {Bell, 2800, -4.0f, 1.6f}, {Bell, 4300, 2.5f, 0.9f}, {HighShelf, 12000, 5.5f, 0.9f}})},
            {"Air & presence", make({{LowCut, 90, 0, 0.71f, 1}, {Bell, 4500, 3.0f, 0.8f}, {HighShelf, 10000, 5.0f, 0.7f}})},
            {"De-mud", make({{LowCut, 70, 0, 0.71f, 1}, {Bell, 300, -4.5f, 1.0f}, {Bell, 520, -2.0f, 1.5f}})},
        }},
        {"Drums", {
            {"Kick punch", make({{LowCut, 30, 0, 0.71f, 0}, {Bell, 60, 4.0f, 1.0f}, {Bell, 350, -5.0f, 1.2f}, {Bell, 3500, 3.5f, 1.4f}})},
            {"Snare crack", make({{LowCut, 90, 0, 0.71f, 1}, {Bell, 200, 2.5f, 1.2f}, {Bell, 900, -3.0f, 1.5f}, {Bell, 5000, 4.0f, 1.0f}})},
            {"Overhead shine", make({{LowCut, 150, 0, 0.71f, 1}, {Bell, 400, -2.0f, 0.8f}, {HighShelf, 9000, 4.0f, 0.7f}})},
        }},
        {"Bass", {
            {"Bass weight", make({{LowCut, 30, 0, 0.71f, 1}, {LowShelf, 90, 3.5f, 0.7f}, {Bell, 250, -3.0f, 1.0f}, {HighCut, 8000, 0, 0.71f, 0}})},
            {"Growl focus", make({{LowCut, 35, 0, 0.71f, 1}, {Bell, 120, -1.5f, 1.0f}, {Bell, 800, 3.5f, 1.2f}, {Bell, 1600, 2.0f, 1.0f}})},
        }},
        {"Guitars", {
            {"Clean sparkle", make({{LowCut, 100, 0, 0.71f, 1}, {Bell, 350, -2.5f, 1.0f}, {HighShelf, 7000, 3.5f, 0.7f}})},
            {"Tame fizz", make({{LowCut, 80, 0, 0.71f, 1}, {Bell, 3500, -3.0f, 1.5f}, {Bell, 6000, -4.0f, 2.0f}, {HighCut, 11000, 0, 0.71f, 0}})},
        }},
        {"Mix bus", {
            {"Bus glue tilt", make({{LowCut, 25, 0, 0.71f, 1}, {LowShelf, 800, -1.5f, 0.5f}, {HighShelf, 800, 1.5f, 0.5f}})},
        }},
        {"Mastering", {
            {"Master sheen", make({{LowCut, 20, 0, 0.71f, 0}, {Bell, 3000, -0.8f, 0.7f}, {HighShelf, 14000, 1.5f, 0.7f}})},
            {"Low-end tidy", make({{LowCut, 28, 0, 0.71f, 2}, {LowShelf, 60, 1.0f, 0.7f}, {Bell, 180, -1.5f, 1.0f}})},
        }},
        {"Lo-fi", {
            {"Radio band", make({{LowCut, 400, 0, 0.71f, 2}, {Bell, 1500, 5.0f, 0.8f}, {HighCut, 3500, 0, 0.71f, 2}})},
            {"Cassette dull", make({{LowCut, 50, 0, 0.71f, 1}, {Bell, 120, 1.5f, 0.8f}, {HighShelf, 6000, -4.0f, 0.7f}, {HighCut, 12000, 0, 0.71f, 1}})},
        }},
    };
    return folders;
}

} // namespace ceq
