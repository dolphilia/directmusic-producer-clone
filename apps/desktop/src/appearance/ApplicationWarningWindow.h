#pragma once

#include "../sequence/SequenceRaster.h"

#include <functional>
#include <memory>
#include <string>

namespace desktop {

class ApplicationWarningWindow {
public:
    struct Layout {
        int width, height;
        sequence::Rect message, icon;
        std::uint32_t background;
        const char* artwork = "warning";
        float footerHeight = 42;
        std::uint32_t footerColour = 0xffefefef;
        const char* failureVariable = "PRODUCER_APPLICATION_WARNING_SURFACE_FAILURE";
        const char* surfaceName = "Application warning";
        const char* unavailableMessage = "Application warning unavailable";
    };

    ApplicationWarningWindow(std::string title, std::string message, Layout);
    ~ApplicationWarningWindow();
    bool show(void* owner, sequence::Rect screenContentBounds, std::function<void()> closed);
    bool active() const;
    bool snapshot(const char* path) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
