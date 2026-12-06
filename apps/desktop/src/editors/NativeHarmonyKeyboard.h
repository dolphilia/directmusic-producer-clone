#pragma once

#include "../sequence/SequenceRaster.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>

namespace desktop {

class NativeHarmonyKeyboard {
public:
    struct State {
        std::uint64_t tones = 0, outsideScale = 0;
        int root = -1;
        bool enabled = false, flats = false;
        bool operator==(const State&) const = default;
    };

    NativeHarmonyKeyboard(std::string title, int octaves, std::string on, std::string off,
                          std::function<void(unsigned)> toggle, std::uint32_t selectedColour = 0xffff0000);
    ~NativeHarmonyKeyboard();
    bool focused() const;
    bool focus();
    void* nativeView() const;
    void attach(void* parent, sequence::Rect, std::optional<sequence::Rect> clip = {});
    void detach();
    void update(State);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
