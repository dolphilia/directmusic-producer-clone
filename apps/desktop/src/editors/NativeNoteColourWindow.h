#pragma once

#include "../sequence/SequenceRaster.h"

#include <array>
#include <optional>

namespace desktop {

class NativeNoteColourWindow {
public:
    using Swatches = std::array<std::uint32_t, 16>;
    using Finished = std::function<void(std::optional<std::uint32_t>)>;
    static constexpr int width = 260, height = 344;

    NativeNoteColourWindow(std::uint32_t rgb, Swatches&);
    ~NativeNoteColourWindow();
    bool show(void* owner, sequence::Rect placement, Finished);
    bool snapshot(const char* path) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
