#pragma once

#include <juce_core/juce_core.h>

#include "../sequence/SequenceRaster.h"

#include <functional>
#include <memory>
#include <optional>

namespace desktop {

namespace sequence { struct Rect; }

class NativeFloatingPalette;

class FloatingStatusWindow {
public:
    using Point = sequence::Point;
    using Bounds = sequence::Rect;
    struct ResizeLimits {
        Point minimum, maximum;
    };
    static Point contentOrigin() noexcept;

    using Reference = juce::WeakReference<FloatingStatusWindow>;
    using NativeContent = std::function<void(void*, const sequence::Rect&)>;
    enum class NativeContentLayout { toolbar, full };

    FloatingStatusWindow(void* ownerView, const juce::String& title, Point dropPoint,
                         int toolbarWidth, std::function<int(int)> heightForWidth,
                         Point dropGrip, std::optional<ResizeLimits>, NativeContent,
                         NativeContentLayout = NativeContentLayout::toolbar, bool useWindowHost = false);
    virtual ~FloatingStatusWindow();

    FloatingStatusWindow(const FloatingStatusWindow&) = delete;
    FloatingStatusWindow& operator=(const FloatingStatusWindow&) = delete;

    void refreshNativeContent();
    bool isActiveWindow() const;
    bool hasEmbeddedPeer() const { return false; }

    void fitToolbar(int toolbarWidth);
    void constrainToDisplay();
    Bounds screenContentBounds() const;
    void placeAt(Point screenPosition);
    void showPalette(bool visible);
    void bringPaletteToFront(bool activate);
    std::function<void()> dock, hide;
    std::function<void(Point screen, int gripX, int barCentreOffset)> titleDrop;
    std::function<void(Point screen, int gripX, int barCentreOffset)> titleDragged;
    std::function<void()> titleDragEnded;
    bool isTitleDragging() const noexcept;
    bool isVisible() const;

private:
    Bounds fittedBounds(Point screenPosition, int toolbarWidth) const;
    void setScreenContentBounds(Bounds);
    void closePalette();
    std::function<int(int)> heightForWidth_;
    std::unique_ptr<NativeFloatingPalette> native_;
    JUCE_DECLARE_WEAK_REFERENCEABLE(FloatingStatusWindow)
};

}
