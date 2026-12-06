#pragma once

#include "../sequence/SequenceRaster.h"

#include <functional>
#include <memory>
#include <span>
#include <string>

namespace desktop {

class AppKitMenuHeadings final {
public:
    struct Heading {
        std::string title;
        float fontHeight;
        sequence::Rect bounds;
    };

    explicit AppKitMenuHeadings(std::function<void(int, bool pressed)>);
    ~AppKitMenuHeadings();

    void* attach(void* windowContent, sequence::Rect frame, std::span<const Heading>, bool enabled);
    void detach();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
