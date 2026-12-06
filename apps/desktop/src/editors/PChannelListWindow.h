#pragma once

#include "../sequence/SequenceRaster.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace desktop {

class PChannelListWindow {
public:
    enum class Layout { band, toolGraph, mute };
    using Channels = std::vector<std::uint32_t>;
    using ChannelName = std::function<std::string(std::uint32_t)>;
    using Completion = std::function<void(const Channels& initial, const Channels& channels)>;

    PChannelListWindow(Channels channels, std::uint32_t limit, Layout layout = Layout::band,
        ChannelName channelName = {}, Channels occupied = {});
    ~PChannelListWindow();
    bool show(void* owner, sequence::Point centre, sequence::Rect displayArea, const char* title, Completion);
    bool active() const;
    bool snapshot(const char* path) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
