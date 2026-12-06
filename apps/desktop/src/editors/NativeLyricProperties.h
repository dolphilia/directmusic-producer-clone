#pragma once

#include "../appearance/AppKitPropertiesContent.h"
#include "NativeTimedPositionControls.h"

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>

namespace desktop {

class NativeLyricProperties final : public AppKitPropertiesContent {
public:
    static constexpr std::array<std::uint32_t, 3> timingFlags{4, 8, 16};

    struct Labels {
        std::string tab, text, textLabel, timing;
        std::array<std::string, 3> delivery;
        NativeTimedPositionControls::Values positionLabels;
    };

    struct State {
        std::string text;
        std::uint32_t timing = 0;
        NativeTimedPositionControls::Values position;
    };

    struct Actions {
        std::function<void(std::string)> changeText;
        std::function<void(std::uint32_t)> changeTiming;
        std::function<void(std::size_t, const std::string&, int)> changePosition;
    };

    NativeLyricProperties(Labels, Actions);
    ~NativeLyricProperties() override;

    void update(State, bool resetInput);
    void* attach(void* windowContent) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
