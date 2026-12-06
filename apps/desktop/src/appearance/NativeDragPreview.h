#pragma once

#include "../sequence/SequenceView.h"

#include <memory>

namespace desktop {

class NativeDragPreview final {
public:
    NativeDragPreview();
    ~NativeDragPreview();

    // Screen coordinates are measured in points from the top of the primary display.
    bool show(void* parentView, sequence::Rect bounds, std::function<void(sequence::Painter&)> paint,
              sequence::ViewOptions options, std::function<void()> cancel,
              CGImageRef image = nullptr, float imageOpacity = 1.0f);
    // The viewport is in parent coordinates. Drag and occlusion bounds are relative to it.
    bool showEmbedded(void* parentView, sequence::Rect viewport, sequence::Rect bounds, sequence::Rect occlusion,
                      std::function<void(sequence::Painter&)> paint, sequence::ViewOptions options,
                      std::function<void()> cancel);
    void followPointer(std::function<void(sequence::Point, bool released)>);
    void move(sequence::Rect bounds);
    void setOpacity(float opacity);
    bool writePNG(const char* path) const;
    void dismiss(std::optional<sequence::Rect> destination = {});
    void close();

private:
    struct Window;
    std::shared_ptr<Window> window_;
};

}
