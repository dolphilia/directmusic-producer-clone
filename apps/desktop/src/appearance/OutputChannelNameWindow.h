#pragma once

#include "../sequence/SequenceRaster.h"

#include <functional>
#include <memory>
#include <optional>
#include <string>

namespace desktop {

class OutputChannelNameWindow {
public:
    using Completion = std::function<void(std::optional<std::string>)>;

    static constexpr int width = 385;
    static constexpr int height = 66;

    OutputChannelNameWindow(std::string channel, std::string name);
    ~OutputChannelNameWindow();

    bool show(void* owner, sequence::Rect screenContentBounds, Completion);
    bool active() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
