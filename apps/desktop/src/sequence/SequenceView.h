#pragma once

#include "SequenceRaster.h"

#include <optional>
#include <string>
#include <vector>

namespace desktop::sequence {

struct ViewOptions {
    std::string unavailableMessage;
    std::string accessibilityLabel;
    bool sequenceDiagnostics = false;
    const char* failureVariable = nullptr;
    const char* surfaceName = "Native Sequence";
    std::optional<Point> unavailableOrigin = std::nullopt;
    bool stackBelowSubviews = false;
    bool stackBelowPeer = false;
    bool retainedPresentation = false;
};

void drawIntoWindowSnapshot(const std::function<void()>& draw);
void compositePeerBackdropsForSnapshot(void* rootView, Rect region, CGContextRef bitmap);
std::string bundledControlSvg(std::string_view name);
void* addPeerContainer(void* windowContent);
void* hostForNativeControls(void* peer);

class View {
public:
    enum class Placement { insideHost, controlOverlay };

    explicit View(std::function<void(Painter&)> paint, ViewOptions options = {});
    ~View();
    View(const View&) = delete;
    View& operator=(const View&) = delete;

    // Frame coordinates are in the supplied AppKit view's points.
    void attach(void* parent, Rect frame, Placement = Placement::insideHost);
    void detach();
    void raise();
    bool attached() const;
    void setContentClip(std::optional<Rect> clip);
    void setContentClipRegions(std::optional<std::vector<Rect>> regions);
    void invalidate(Rect region);
    bool writePNG(const char* path, std::optional<Rect> crop = std::nullopt) const;

private:
    void* nativeView;
};

}
