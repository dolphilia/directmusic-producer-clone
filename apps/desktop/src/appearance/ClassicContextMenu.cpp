#include "ClassicContextMenu.h"
#include "NativeAppKitWindow.h"

namespace desktop {

void ClassicContextMenu::openOnScreen(void* host, sequence::Rect anchor, const MenuModel& model,
                                      const char* name, const char* failureVariable, Style style,
                                      std::function<bool()> sourceAvailable, std::function<void(int)> perform) {
    if (!NativeAppKitWindow::viewIsShowing(host)) return;
    const auto local = NativeAppKitWindow::viewPointFromScreen(host, {anchor.x, anchor.y});
    openNative(host, {local.x, local.y, anchor.width, anchor.height}, model, name, failureVariable,
        style, std::move(sourceAvailable), std::move(perform));
}

void ClassicContextMenu::openOnScreen(void* host, sequence::Point position, std::span<const Item> items,
                                      const char* name, const char* failureVariable, Style style,
                                      std::function<void(int)> perform) {
    if (!NativeAppKitWindow::viewIsShowing(host)) return;
    const auto local = NativeAppKitWindow::viewPointFromScreen(host, position);
    openNative(host, {local.x, local.y, 1, 1}, items, name, failureVariable, style, std::move(perform));
}

}
