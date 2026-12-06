#pragma once

#include "../sequence/SequenceRaster.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>

namespace desktop {

class MuteRemapWindow {
public:
    using ChannelName = std::function<std::string(std::uint32_t)>;
    using Completion = std::function<void(std::optional<std::int64_t>)>;

    static constexpr int width = 343;
    static constexpr int height = 122;

    MuteRemapWindow(std::uint32_t source, std::uint32_t channelLimit, std::string timing, ChannelName);
    ~MuteRemapWindow();

    bool show(void* owner, sequence::Rect screenContentBounds, Completion);
    bool active() const;
    bool snapshot(const char* path) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
