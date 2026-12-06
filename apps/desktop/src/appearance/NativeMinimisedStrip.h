#pragma once

#include "../sequence/SequenceRaster.h"

#include <string>
#include <vector>

namespace desktop {

class NativeMinimisedStrip {
public:
    static constexpr int itemWidth = 202, rowHeight = 30, scrollbarHeight = 17;
    struct Item {
        std::string title;
        float textHeight;
        bool operator==(const Item&) const = default;
    };
    using Activate = std::function<void(std::size_t item, bool close)>;

    explicit NativeMinimisedStrip(Activate);
    ~NativeMinimisedStrip();
    void setItems(std::vector<Item>);
    void attach(void* peer, sequence::Rect bounds);
    void detach();
    void revealLast();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
