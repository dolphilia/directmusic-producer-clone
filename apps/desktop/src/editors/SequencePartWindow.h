#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <set>

namespace desktop {

namespace sequence { struct Rect; }

class SequencePartWindow {
public:
    using OccupiedChannels = std::function<std::set<std::uint32_t>()>;
    using CreatePart = std::function<void(std::uint32_t)>;

    SequencePartWindow(OccupiedChannels, CreatePart);
    ~SequencePartWindow();

    bool show(void* owner, sequence::Rect anchor, std::function<void()> closed);
    bool active() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
