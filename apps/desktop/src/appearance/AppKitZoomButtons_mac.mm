#include "AppKitZoomButtons.h"

#include <utility>

namespace desktop {

AppKitZoomButtons::AppKitZoomButtons(std::array<std::string, 2> titles, std::function<void(bool)> zoom,
                                   std::function<void()> redraw)
    : buttons_(titles, [zoom = std::move(zoom)](std::size_t index) { zoom(index == 0); },
          [redraw = std::move(redraw)](std::size_t) { redraw(); }) {}

void AppKitZoomButtons::attach(void* peer, const std::array<Placement, 2>& placement) {
    buttons_.attach(peer, placement);
}
void AppKitZoomButtons::detach() { buttons_.detach(); }
bool AppKitZoomButtons::hovered(std::size_t index) const { return buttons_.hovered(index); }
bool AppKitZoomButtons::pressed(std::size_t index) const { return buttons_.pressed(index); }

}
