#pragma once

#include "../sequence/SequenceRaster.h"

#include <producer/music/curve.h>

#include <functional>
#include <memory>
#include <optional>
#include <span>

namespace desktop {

class SequenceControllerWindow {
public:
    using Completion = std::function<void(std::optional<producer::music::Controller>)>;
    static constexpr int width = 382;
    static constexpr int height = 118;

    explicit SequenceControllerWindow(std::span<const producer::music::Controller> existing);
    ~SequenceControllerWindow();

    bool show(void* ownerView, sequence::Rect screenContentBounds, Completion);
    bool active() const;
    bool snapshot(const char* path, const char* choicesPath) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
