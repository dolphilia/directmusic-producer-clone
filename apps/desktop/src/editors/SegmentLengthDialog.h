#pragma once

#include <producer/formats/directmusic.h>
#include <functional>
#include <memory>
#include <string>

namespace desktop {

inline std::string formatSegmentClock(std::uint64_t milliseconds) {
    const auto padded = [](std::uint64_t value, std::size_t digits) {
        auto text = std::to_string(value);
        if (text.size() < digits) text.insert(0, digits - text.size(), '0');
        return text;
    };
    return padded(milliseconds / 60000, 1) + ":" + padded(milliseconds / 1000 % 60, 2)
        + ":" + padded(milliseconds % 1000, 3);
}

class SegmentLengthDialog {
public:
    using Choice = producer::formats::directmusic::SegmentLengthChoice;
    using Finish = std::function<void(std::optional<Choice>)>;

    struct PartLength {
        unsigned measures = 0;
        std::uint32_t extensionBars = 0;
        bool pickup = false;
    };

    SegmentLengthDialog(const producer::formats::Chunk& segment, std::optional<PartLength> part = {});
    ~SegmentLengthDialog();

    bool show(void* owner, Finish finished);
    static bool snapshotCurrent(const char* path);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
