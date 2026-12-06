#include "FloatingStatusWindow.h"

#include "NativeFloatingPalette.h"

#include <algorithm>

namespace desktop {
namespace {

constexpr int classicFrameInset = 3;
constexpr int classicCaptionHeight = 17;

sequence::Rect roundedBounds(sequence::Rect bounds) {
    return {static_cast<float>(juce::roundToInt(bounds.x)), static_cast<float>(juce::roundToInt(bounds.y)),
        static_cast<float>(juce::roundToInt(bounds.width)), static_cast<float>(juce::roundToInt(bounds.height))};
}

sequence::Rect constrainedBounds(sequence::Rect bounds, sequence::Rect area) {
    const auto width = std::min(bounds.width, area.width);
    const auto height = std::min(bounds.height, area.height);
    return {std::clamp(bounds.x, area.x, area.right() - width),
        std::clamp(bounds.y, area.y, area.bottom() - height), width, height};
}

}

FloatingStatusWindow::Point FloatingStatusWindow::contentOrigin() noexcept {
    return {6, classicFrameInset + classicCaptionHeight + 2};
}

FloatingStatusWindow::Bounds FloatingStatusWindow::fittedBounds(Point screenPosition, int toolbarWidth) const {
    const auto area = roundedBounds(NativeAppKitWindow::visibleScreenBoundsAt(screenPosition));
    const auto origin = contentOrigin();
    const float preferred = std::max(116.0f, toolbarWidth + 2 * origin.x);
    const float width = area.empty() ? preferred : std::min(area.width, preferred);
    const float height = heightForWidth_(static_cast<int>(width - 2 * origin.x)) + origin.y + classicFrameInset;
    const sequence::Rect bounds{screenPosition.x, screenPosition.y, width, height};
    return area.empty() ? bounds : constrainedBounds(bounds, area);
}

void FloatingStatusWindow::fitToolbar(int toolbarWidth) {
    const auto bounds = screenContentBounds();
    setScreenContentBounds(fittedBounds({bounds.x, bounds.y}, toolbarWidth));
}

void FloatingStatusWindow::constrainToDisplay() {
    const auto bounds = screenContentBounds();
    const auto area = roundedBounds(NativeAppKitWindow::visibleScreenBoundsFor(bounds));
    if (!area.empty()) setScreenContentBounds(constrainedBounds(bounds, area));
}

void FloatingStatusWindow::placeAt(Point screenPosition) {
    const auto bounds = screenContentBounds();
    setScreenContentBounds({screenPosition.x, screenPosition.y, bounds.width, bounds.height});
}

void FloatingStatusWindow::closePalette() {
    if (hide) hide();
}

}

namespace desktop {
FloatingStatusWindow::FloatingStatusWindow(void* ownerView, const juce::String& title,
        Point dropPoint, int toolbarWidth, std::function<int(int)> heightForWidth,
        Point dropGrip, std::optional<ResizeLimits> resize, NativeContent content,
        NativeContentLayout layout, bool useWindowHost)
    : heightForWidth_(std::move(heightForWidth)) {
    const auto bounds = fittedBounds({dropPoint.x - dropGrip.x, dropPoint.y - dropGrip.y}, toolbarWidth);
    const ResizeLimits defaults{{116, contentOrigin().y + classicFrameInset + 1}, {32768, 32768}};
    const auto limits = resize.value_or(defaults);
    native_ = std::make_unique<NativeFloatingPalette>(NativeAppKitWindow::Options{
        .bounds = bounds, .minimum = limits.minimum, .maximum = limits.maximum,
        .style = NativeAppKitWindow::Style::palette, .auxiliary = true, .resizable = resize.has_value(), .shadow = false,
        .backdrop = std::nullopt}, ownerView, title.toStdString(), NativeFloatingPalette::Actions{
            .close = [this] { closePalette(); },
            .dock = [this] { if (dock) dock(); },
            .dragEnded = [this] { if (titleDragEnded) titleDragEnded(); },
            .dragged = [this](auto screen, int grip, int centre) {
                if (titleDragged) titleDragged(screen, grip, centre);
            },
            .dropped = [this](auto screen, int grip, int centre) {
                if (titleDrop) titleDrop(screen, grip, centre);
            },
            .placeContent = std::move(content), .fullContent = layout == NativeContentLayout::full,
            .useWindowHost = useWindowHost});
    native_->show(true);
}

FloatingStatusWindow::~FloatingStatusWindow() = default;

FloatingStatusWindow::Bounds FloatingStatusWindow::screenContentBounds() const {
    return roundedBounds(native_->bounds());
}

void FloatingStatusWindow::setScreenContentBounds(Bounds bounds) {
    if (bounds != screenContentBounds()) native_->setBounds(bounds);
}

void FloatingStatusWindow::showPalette(bool visible) {
    if (visible != isVisible()) native_->show(visible);
}

void FloatingStatusWindow::refreshNativeContent() {
    native_->refreshContent();
}

void FloatingStatusWindow::bringPaletteToFront(bool activate) {
    if (activate) native_->activate();
    else native_->show(true);
}

bool FloatingStatusWindow::isActiveWindow() const {
    return native_->active();
}

bool FloatingStatusWindow::isTitleDragging() const noexcept {
    return native_->dragging();
}

bool FloatingStatusWindow::isVisible() const {
    return native_->visible();
}

}
