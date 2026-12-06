#pragma once

#include "AppKitControlButtons.h"

#include <array>
#include <cstddef>
#include <functional>
#include <string>

namespace desktop {

class AppKitZoomButtons {
public:
    using Placement = AppKitControlButtons::Placement;

    AppKitZoomButtons(std::array<std::string, 2> titles, std::function<void(bool)> zoom,
                     std::function<void()> redraw);
    void attach(void* peer, const std::array<Placement, 2>&);
    void detach();
    bool hovered(std::size_t) const;
    bool pressed(std::size_t) const;

private:
    AppKitControlButtons buttons_;
};

}
