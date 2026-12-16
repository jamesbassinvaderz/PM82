#pragma once
// PM82 – the factory presets, all built from scratch (no samples).
#include "SynthEngine.h"
#include "FxChain.h"

namespace pm
{
struct Preset
{
    juce::String name; int category = cStab; int genre = gHouse;
    OscSettings osc; SynthSettings synth; FxSettings fx;
    bool stabFriendly = false;   // sounds great in STAB mode
};
const std::vector<Preset>& factoryPresets();
} // namespace pm
