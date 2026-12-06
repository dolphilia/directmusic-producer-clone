#pragma once

#include "../sequence/SequenceRaster.h"
namespace desktop::sequence { class View; }

namespace desktop {

bool appKitWorkspaceOverlaps(void* anchorView, sequence::Rect screenBounds);
class AppKitDocumentFrameInput final {
public:
    enum Hit : unsigned { top = 1, left = 2, bottom = 4, right = 8, caption = 16 };
    using HitAt = std::function<unsigned(sequence::Point, int clickCount)>;
    using Drag = std::function<void(sequence::Point, bool finished)>;

    AppKitDocumentFrameInput(HitAt, Drag);
    ~AppKitDocumentFrameInput();
    void setAnchor(void* anchorView);

private:
    class Input;
    std::shared_ptr<Input> input_;
};

class AppKitWorkspaceView final {
public:
    using DragOverlayPainter = std::function<void(sequence::Painter&)>;

    explicit AppKitWorkspaceView(std::function<void(void*)> activateDocument);
    ~AppKitWorkspaceView();

    void updateFrame(void* anchorView, sequence::Rect frame, bool visible);
    void setDragOverlay(sequence::Rect bounds, DragOverlayPainter paint);
    void* nativeView() const { return view; }
    int stackingIndex(void* childView) const;

private:
    void* view;
    DragOverlayPainter paintDragOverlay;
    std::unique_ptr<sequence::View> dragOverlay;
    void* mouseMonitor;
};

}
