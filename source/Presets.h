#pragma once

#include "Params.h"
#include <vector>

namespace ceq {

struct FactoryPreset {
    juce::String name;
    BandArray bands;
};

struct FactoryFolder {
    juce::String name;
    std::vector<FactoryPreset> presets;
};

const std::vector<FactoryFolder>& factoryPresets();

} // namespace ceq
