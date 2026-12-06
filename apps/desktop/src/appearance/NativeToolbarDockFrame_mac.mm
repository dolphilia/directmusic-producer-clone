#include "NativeToolbarDockFrame.h"

#include "NativeToolbarLayout_mac.h"

#include <cmath>
#include <utility>

namespace {

desktop::sequence::Point screenPoint(NSView* view, NSEvent* event) {
    const auto point = [view.window convertPointToScreen:event.locationInWindow];
    return {static_cast<float>(std::round(point.x)),
        static_cast<float>(std::round(NSMaxY(NSScreen.screens.firstObject.frame) - point.y))};
}

}

@interface ProducerToolbarDockView : NSView {
@public
    desktop::NativeToolbarDockFrame::Actions actions;
    desktop::sequence::Point start, anchor;
    id escapeMonitor;
    BOOL moved;
}
- (void)stopTracking;
@end

@implementation ProducerToolbarDockView
- (BOOL)isFlipped { return YES; }
- (BOOL)acceptsFirstMouse:(NSEvent*)event { (void)event; return YES; }
- (void)resetCursorRects { [self addCursorRect:self.bounds cursor:NSCursor.openHandCursor]; }
- (void)mouseDown:(NSEvent*)event {
    if ((event.modifierFlags & NSEventModifierFlagControl) || escapeMonitor) return;
    const auto local = [self convertPoint:event.locationInWindow fromView:nil];
    anchor = {static_cast<float>(std::round(local.x)), static_cast<float>(std::round(local.y))};
    start = screenPoint(self,event);
    moved = NO;
    [NSCursor.closedHandCursor set];
    escapeMonitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown handler:^NSEvent*(NSEvent* key) {
        if (key.keyCode == 53) {
            [self stopTracking];
            return nil;
        }
        return key;
    }];
}
- (void)mouseDragged:(NSEvent*)event {
    if (!escapeMonitor) return;
    const auto screen = screenPoint(self,event);
    const auto dx = screen.x - start.x, dy = screen.y - start.y;
    if (!moved && (dx*dx + dy*dy < 16)) return;
    moved = YES;
    if (actions.drag) actions.drag(screen,anchor);
}
- (void)mouseUp:(NSEvent*)event {
    if (!escapeMonitor) return;
    const auto screen = screenPoint(self,event);
    const bool drop = moved && (screen.x != start.x || screen.y != start.y);
    const auto grip = anchor;
    [self stopTracking];
    if (drop && actions.drop) actions.drop(screen,grip);
}
- (void)stopTracking {
    if (!escapeMonitor) return;
    [NSEvent removeMonitor:std::exchange(escapeMonitor,nil)];
    moved = NO;
    [NSCursor.openHandCursor set];
    if (actions.ended) actions.ended();
}
@end

namespace desktop {

void paintDockedToolbarBevel(sequence::Painter& painter, sequence::Rect area) {
    if (area.empty()) return;
    painter.fill({area.x,area.y,area.width,1},0xfffafafa);
    painter.fill({area.x,area.bottom()-1,area.width,1},0xffadadad);
    painter.fill({area.right()-1,area.y,1,area.height},0xffadadad);
}

struct NativeToolbarDockFrame::Impl {
    ProducerToolbarDockView* view = [ProducerToolbarDockView new];
    sequence::View surface{[this](auto& painter) {
        const auto bounds = toolbarRegion(view.bounds);
        painter.fill(bounds,0xffeeeeee);
        paintDockedToolbarBevel(painter,bounds);
    }, {
        .failureVariable = "PRODUCER_TOOLBAR_BEVEL_SURFACE_FAILURE", .surfaceName = "Toolbar bevel",
        .stackBelowSubviews = true}};

    explicit Impl(Actions actions) { view->actions = std::move(actions); }

    ~Impl() {
        view->actions = {};
        detach();
        [view release];
    }

    void detach() {
        [view stopTracking];
        surface.detach();
        [view removeFromSuperview];
    }
};

NativeToolbarDockFrame::NativeToolbarDockFrame(Actions actions) : impl_(std::make_unique<Impl>(std::move(actions))) {}
NativeToolbarDockFrame::~NativeToolbarDockFrame() = default;

void NativeToolbarDockFrame::attach(void* peer, sequence::Rect frame) {
    auto* anchor = static_cast<NSView*>(peer);
    auto* parent = static_cast<NSView*>(sequence::hostForNativeControls(anchor));
    if (!parent || !parent.window || frame.empty()) {
        detach();
        return;
    }
    auto& dock = *impl_;
    dock.view.frame = [anchor convertRect:toolbarRect(frame) toView:parent];
    if (dock.view.superview != parent) [parent addSubview:dock.view positioned:NSWindowAbove relativeTo:nil];
    dock.surface.attach(dock.view,{0,0,frame.width,frame.height});
}
void NativeToolbarDockFrame::detach() { impl_->detach(); }
bool NativeToolbarDockFrame::dragging() const { return impl_->view->escapeMonitor != nil; }
bool NativeToolbarDockFrame::displayed() const { return impl_->view.window.isVisible; }

}
