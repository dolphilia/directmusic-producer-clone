#pragma once

#include <array>
#include <cstddef>
#include <string>

namespace desktop {

struct NativeWavePropertyTabs {
    static constexpr std::size_t capacity = 4;
    std::array<std::string, capacity> titles;
    std::array<int, capacity> widths{};
    std::size_t selected = 0;
    std::size_t count = 3;
    int captionInset = 6;
    int top = 4;
    bool operator==(const NativeWavePropertyTabs&) const = default;
};

}
