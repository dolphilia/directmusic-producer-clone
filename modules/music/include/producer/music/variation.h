#pragma once

#include <producer/music/time.h>
#include <cstdint>
#include <random>

namespace producer::music {
enum class VariationMode : std::uint32_t { sequential,random,randomStart,noRepeat,randomRow };

struct VariationHistory {
    std::uint32_t last=0,used=0;
};

struct SequentialVariations {
    std::uint32_t mask=0,first=0;
    std::uint32_t at(std::uint64_t loop) const noexcept;
};

struct LoopVariations {
    std::uint32_t mask=0,first=0,seed=0;
    VariationMode mode=VariationMode::sequential;
    std::uint32_t at(std::uint64_t loop) const noexcept;
};

struct ChannelVariation {
    std::uint32_t pchannel,mask;
    bool operator==(const ChannelVariation&) const=default;
};
struct VariationSnapshot {
    Tick time;
    std::vector<ChannelVariation> channels;
    bool operator==(const VariationSnapshot&) const=default;
};

std::uint32_t chooseVariation(std::uint32_t mask,VariationMode,VariationHistory&,std::mt19937&);
}
