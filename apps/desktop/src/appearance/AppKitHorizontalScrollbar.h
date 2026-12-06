#pragma once

#include "../sequence/SequenceRaster.h"

#include <functional>
#include <memory>
#include <optional>
#include <string>

namespace desktop {

inline constexpr int classicScrollbarThickness = 17;

class AppKitHorizontalScrollbar final {
public:
    using Move = std::function<void(double)>;
    enum class WheelAxis { both, horizontal };
    enum class ArrowExtent { thickness, extended };
    struct Range {
        double length, extent, offset, lineStep;
        double minimumValue = 0;
        double pageFraction = 1;
        bool operator==(const Range&) const = default;
    };

    AppKitHorizontalScrollbar(std::string title, Move move, WheelAxis = WheelAxis::both,
                              const char* surfaceName = "Minimised documents scrollbar",
                              ArrowExtent = ArrowExtent::extended, int lineStep = 16);
    ~AppKitHorizontalScrollbar();

    void attach(void* peer, sequence::Rect viewport, sequence::Rect bar, int contentWidth, int offset,
                std::optional<sequence::Rect> clip = std::nullopt);
    void attachRange(void* peer, sequence::Rect bar, Range, sequence::Rect clip);
    void detach();
    bool attached() const;
    void* nativeView() const;
    void paintPreview(sequence::Painter&, sequence::Rect bounds) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

class AppKitVerticalScrollbar final {
public:
    struct TrackInput {
        float minimumThumb = 0;
        std::function<void()> mousePress;
    };
    AppKitVerticalScrollbar(std::string title, AppKitHorizontalScrollbar::Move move, const char* surfaceName,
                            AppKitHorizontalScrollbar::ArrowExtent = AppKitHorizontalScrollbar::ArrowExtent::extended,
                            int lineStep = 16, std::optional<TrackInput> = {});
    ~AppKitVerticalScrollbar();

    void attach(void* peer, sequence::Rect viewport, sequence::Rect bar, int contentHeight, int offset,
                std::optional<sequence::Rect> clip = std::nullopt);
    void attachRange(void* peer, sequence::Rect bar, AppKitHorizontalScrollbar::Range, sequence::Rect clip);
    void setRange(AppKitHorizontalScrollbar::Range);
    void detach();
    bool attached() const;
    void* nativeView() const;
    void paintPreview(sequence::Painter&, sequence::Rect bounds) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
