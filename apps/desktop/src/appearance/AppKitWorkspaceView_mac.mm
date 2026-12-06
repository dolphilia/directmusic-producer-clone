#import <AppKit/AppKit.h>
#import <QuartzCore/CALayer.h>

#include "AppKitWorkspaceView.h"

#include "../sequence/SequenceView.h"

#include <algorithm>

@interface ProducerWorkspaceView : NSView
@end

@implementation ProducerWorkspaceView
- (BOOL)isFlipped { return YES; }
- (void)didAddSubview:(NSView*)subview {
    [super didAddSubview:subview];
    // Child layers should repaint at their new geometry in AppKit's display pass.
    subview.layer.drawsAsynchronously = NO;
}
- (NSView*)hitTest:(NSPoint)point {
    NSView* hit = [super hitTest:point];
    return hit == self ? nil : hit;
}
@end

namespace desktop {

namespace {
sequence::Point documentMousePosition(NSEvent* event) {
    const auto point = event.window ? [event.window convertPointToScreen:event.locationInWindow] : NSEvent.mouseLocation;
    return {static_cast<float>(point.x), static_cast<float>(NSMaxY(NSScreen.screens.firstObject.frame) - point.y)};
}

NSCursor* documentResizeCursor(unsigned edges) {
    if (@available(macOS 15.0, *)) {
        static_assert(static_cast<unsigned>(AppKitDocumentFrameInput::top) == NSCursorFrameResizePositionTop);
        static_assert(static_cast<unsigned>(AppKitDocumentFrameInput::left) == NSCursorFrameResizePositionLeft);
        static_assert(static_cast<unsigned>(AppKitDocumentFrameInput::bottom) == NSCursorFrameResizePositionBottom);
        static_assert(static_cast<unsigned>(AppKitDocumentFrameInput::right) == NSCursorFrameResizePositionRight);
        return [NSCursor frameResizeCursorFromPosition:static_cast<NSCursorFrameResizePosition>(edges)
                                          inDirections:NSCursorFrameResizeDirectionsAll];
    }
    return edges & (AppKitDocumentFrameInput::left | AppKitDocumentFrameInput::right)
        ? NSCursor.resizeLeftRightCursor : NSCursor.resizeUpDownCursor;
}
}

class AppKitDocumentFrameInput::Input : public std::enable_shared_from_this<Input> {
public:
    Input(HitAt hitAt, Drag drag) : hitAt_(std::move(hitAt)), dragFrame_(std::move(drag)) {}

    ~Input() {
        if (monitor_) [NSEvent removeMonitor:monitor_];
    }

    void installMonitor() {
        const auto weak = weak_from_this();
        monitor_ = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskLeftMouseDown | NSEventMaskLeftMouseDragged
            | NSEventMaskLeftMouseUp | NSEventMaskMouseMoved | NSEventMaskCursorUpdate | NSEventMaskMouseExited
            handler:^NSEvent*(NSEvent* event) {
                if (auto input = weak.lock()) return input->handle(event);
                return event;
            }];
    }

    void anchorTo(NSWindow* window) {
        if (window_ == window) return;
        if (drag_) dragFrame_({}, true);
        drag_ = false;
        hover_ = 0;
        window_ = window;
    }

private:
    void updateCursor(unsigned edges) {
        if (!edges && hover_) [NSCursor.arrowCursor set];
        hover_ = edges;
        if (!hover_ || refreshPending_) return;
        refreshPending_ = true;
        const auto weak = weak_from_this();
        dispatch_async(dispatch_get_main_queue(), ^{
            if (auto input = weak.lock()) {
                input->refreshPending_ = false;
                if (input->hover_ && NSApp.active && !NSApp.modalWindow)
                    [documentResizeCursor(input->hover_) set];
            }
        });
    }

    NSEvent* handle(NSEvent* event) {
        const auto type = event.type;
        if (drag_ && type == NSEventTypeLeftMouseUp) {
            drag_ = false;
            dragFrame_({}, true);
            return nil;
        }
        if (drag_ && type == NSEventTypeLeftMouseDragged && !NSApp.modalWindow) {
            dragFrame_(documentMousePosition(event), false);
            return nil;
        }
        if (drag_ && (type == NSEventTypeLeftMouseDown || NSApp.modalWindow || !(NSEvent.pressedMouseButtons & 1))) {
            drag_ = false;
            dragFrame_({}, true);
        }
        if (drag_) return event;
        const bool beginning = type == NSEventTypeLeftMouseDown;
        const auto hit = window_ && event.window == window_ && !NSApp.modalWindow
            && (beginning || type == NSEventTypeMouseMoved || type == NSEventTypeCursorUpdate)
            ? hitAt_(documentMousePosition(event), beginning ? std::max(1, static_cast<int>(event.clickCount)) : 0) : 0;
        const auto edges = hit & ~static_cast<unsigned>(caption);
        updateCursor(edges);
        if (hit && beginning) {
            drag_ = true;
            return nil;
        }
        return edges && type == NSEventTypeCursorUpdate ? nil : event;
    }

    HitAt hitAt_;
    Drag dragFrame_;
    NSWindow* window_ = nil;
    id monitor_ = nil;
    unsigned hover_ = 0;
    bool drag_ = false;
    bool refreshPending_ = false;
};

AppKitDocumentFrameInput::AppKitDocumentFrameInput(HitAt hitAt, Drag drag)
    : input_(std::make_shared<Input>(std::move(hitAt), std::move(drag))) {
    input_->installMonitor();
}

AppKitDocumentFrameInput::~AppKitDocumentFrameInput() = default;

void AppKitDocumentFrameInput::setAnchor(void* anchorView) {
    input_->anchorTo(static_cast<NSView*>(anchorView).window);
}

bool appKitWorkspaceOverlaps(void* anchorView, sequence::Rect screenBounds) {
    auto* anchor = static_cast<NSView*>(anchorView);
    auto* window = anchor.window;
    if (window == nil)
        return false;

    const auto desktopTop = NSMaxY(NSScreen.screens.firstObject.frame);
    const auto screenRect = NSMakeRect(screenBounds.x, desktopTop - screenBounds.bottom(),
                                       screenBounds.width, screenBounds.height);
    const auto windowRect = [window convertRectFromScreen:screenRect];
    for (NSView* view in window.contentView.subviews) {
        if ([view isKindOfClass:ProducerWorkspaceView.class] && !view.hidden && view.subviews.count != 0
            && ![anchor isDescendantOf:view] && NSIntersectsRect(windowRect, [view convertRect:view.bounds toView:nil]))
            return true;
    }
    return false;
}

AppKitWorkspaceView::AppKitWorkspaceView(std::function<void(void*)> activateDocument)
    : view([ProducerWorkspaceView new]) {
    auto* clip = static_cast<ProducerWorkspaceView*>(view);
    clip.clipsToBounds = YES;
    mouseMonitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskLeftMouseDown | NSEventMaskRightMouseDown
                                                       handler:^NSEvent*(NSEvent* event) {
        if (NSApp.modalWindow || event.window != clip.window || clip.superview == nil || clip.hidden)
            return event;

        const auto point = [clip.superview convertPoint:event.locationInWindow fromView:nil];
        auto* hit = [clip hitTest:point];
        while (hit != nil && hit.superview != clip)
            hit = hit.superview;
        if (hit != nil)
            activateDocument(hit);
        return event;
    }];
}

AppKitWorkspaceView::~AppKitWorkspaceView() {
    if (mouseMonitor != nullptr)
        [NSEvent removeMonitor:static_cast<id>(mouseMonitor)];
    auto* clip = static_cast<ProducerWorkspaceView*>(view);
    dragOverlay.reset();
    [clip removeFromSuperview];
    [clip release];
}

void AppKitWorkspaceView::setDragOverlay(sequence::Rect bounds, DragOverlayPainter paint) {
    if (bounds.empty()) {
        if (dragOverlay) dragOverlay->detach();
        paintDragOverlay = {};
        return;
    }
    if (!dragOverlay)
        dragOverlay = std::make_unique<sequence::View>(
            [this](auto& painter) { if (paintDragOverlay) paintDragOverlay(painter); },
            sequence::ViewOptions{"Dock guide unavailable", {}, false,
                "PRODUCER_WORKSPACE_DRAG_GUIDE_SURFACE_FAILURE", "Workspace drag guide"});
    paintDragOverlay = std::move(paint);
    dragOverlay->attach(view, bounds);
    dragOverlay->raise();
    dragOverlay->invalidate({0, 0, bounds.width, bounds.height});
}

void AppKitWorkspaceView::updateFrame(void* anchorView, sequence::Rect frame, bool visible) {
    auto* clip = static_cast<ProducerWorkspaceView*>(view);
    auto* root = static_cast<NSView*>(anchorView);
    auto* parent = root.window.contentView;
    if (clip.superview != parent) {
        [clip removeFromSuperview];
        [parent addSubview:clip];
    }
    if (parent == nil)
        return;

    clip.frame = [root convertRect:NSMakeRect(frame.x, frame.y, frame.width, frame.height) toView:parent];
    clip.hidden = !visible;
}

int AppKitWorkspaceView::stackingIndex(void* childView) const {
    auto* clip = static_cast<ProducerWorkspaceView*>(view);
    const auto index = [clip.subviews indexOfObjectIdenticalTo:static_cast<NSView*>(childView)];
    return index == NSNotFound ? -1 : static_cast<int>(index);
}

}
