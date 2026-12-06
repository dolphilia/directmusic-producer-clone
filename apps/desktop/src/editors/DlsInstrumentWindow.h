#pragma once

#include "../sequence/SequenceRaster.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace desktop {

class DlsInstrumentWindow {
public:
    struct Instrument {
        std::size_t index;
        std::uint32_t bank, program;
        std::string name;
        float textHeight;
    };
    struct Selection { std::size_t collection, instrument; };
    using Load = std::function<std::vector<Instrument>(std::size_t)>;
    using Completion = std::function<void(std::optional<Selection>)>;

    static constexpr int width = 363, height = 253;

    DlsInstrumentWindow(std::vector<std::string> collections, std::uint32_t originalPatch, Load);
    ~DlsInstrumentWindow();
    bool show(void* ownerView, sequence::Rect screenContentBounds, Completion);
    bool active() const;
    bool snapshot(const char* path) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
