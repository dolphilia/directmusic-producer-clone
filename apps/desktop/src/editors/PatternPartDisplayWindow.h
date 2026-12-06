#pragma once

#include "../sequence/SequenceRaster.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace desktop {

class PatternPartDisplayWindow {
public:
    enum class Action { display, create, link };
    struct Choice { std::size_t reference; std::string label; };
    using ChannelName = std::function<std::string(std::uint32_t)>;
    using ReferenceCount = std::function<std::size_t(std::uint32_t)>;
    using AddDisplay = std::function<bool(std::uint32_t, Action, std::size_t)>;
    using PartChoices = std::function<std::vector<Choice>(Action, std::uint32_t)>;

    PatternPartDisplayWindow(std::uint32_t first, std::uint32_t maxChannel, bool hasReferences,
                             ChannelName, ReferenceCount, AddDisplay, PartChoices);
    ~PatternPartDisplayWindow();

    bool show(void* owner, sequence::Rect screenContentBounds, std::function<void()> closed);
    bool active() const;
    static bool snapshotActive(const char* path);

    static constexpr int width = 312, height = 135;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
