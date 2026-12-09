#import <AppKit/AppKit.h>

#include "AppKitProjectTreeDockControl.h"
#include "NativeIconAssets.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {

desktop::sequence::Point screenPoint(NSEvent* event) {
    const auto point = event.window ? [event.window convertPointToScreen:event.locationInWindow] : NSEvent.mouseLocation;
    return {static_cast<float>(point.x), static_cast<float>(NSMaxY(NSScreen.screens.firstObject.frame) - point.y)};
}

}

@interface ProducerProjectTreeDockControlView : NSView {
@public
    desktop::AppKitPaneControl::Actions actions;
    BOOL divider, right, tracksHoverCursor;
    int width, minimum, maximum;
    NSString* accessibilityName;
    NSCursor* cursor;
    NSCursor* closedHand;
    NSView* peer;
    std::function<void()> redraw;
@private
    id escapeMonitor;
    BOOL pointerInside, highlighted;
}
- (void)finishTracking;
- (void)updateHighlight;
- (void)clearHoverCursor;
@end

@implementation ProducerProjectTreeDockControlView
- (BOOL)isFlipped { return YES; }
- (BOOL)acceptsFirstMouse:(NSEvent*)event { (void)event; return YES; }
- (BOOL)acceptsFirstResponder { return divider && NSApp.currentEvent.type != NSEventTypeLeftMouseDown; }
- (BOOL)becomeFirstResponder {
    if (![super becomeFirstResponder]) return NO;
    if (redraw) redraw();
    return YES;
}
- (BOOL)resignFirstResponder {
    if (![super resignFirstResponder]) return NO;
    if (redraw) redraw();
    return YES;
}
- (BOOL)isAccessibilityElement { return divider && self.window != nil; }
- (BOOL)isAccessibilityEnabled { return self.window != nil; }
- (NSString*)accessibilityRole { return NSAccessibilitySliderRole; }
- (NSString*)accessibilityTitle { return accessibilityName; }
- (NSString*)accessibilityLabel { return self.accessibilityTitle; }
- (NSNumber*)accessibilityValue { return @(width); }
- (NSNumber*)accessibilityMinValue { return @(minimum); }
- (NSNumber*)accessibilityMaxValue { return @(maximum); }
- (void)setAccessibilityValue:(id)value {
    if (![value isKindOfClass:NSNumber.class]) return;
    const auto proposed = [static_cast<NSNumber*>(value) doubleValue];
    if (std::isfinite(proposed))
        actions.resize(static_cast<int>(std::lround(std::clamp(proposed, double(minimum), double(maximum)))));
}
- (BOOL)accessibilityPerformIncrement { actions.resize(width + 1); return YES; }
- (BOOL)accessibilityPerformDecrement { actions.resize(width - 1); return YES; }
- (BOOL)isAccessibilityFocused { return self.window.isKeyWindow && self.window.firstResponder == self; }
- (void)setAccessibilityFocused:(BOOL)focused { if (focused) [self.window makeFirstResponder:self]; }
- (void)resetCursorRects {
    [super resetCursorRects];
    if (!tracksHoverCursor) [self addCursorRect:self.bounds cursor:cursor];
}
- (void)cursorUpdate:(NSEvent*)event {
    if (!tracksHoverCursor) {
        [super cursorUpdate:event];
        return;
    }
    auto* content = self.window.contentView;
    auto* parent = content.superview;
    const auto point = parent ? [parent convertPoint:event.locationInWindow fromView:nil] : event.locationInWindow;
    if ([content hitTest:point] == self) [cursor set];
    else if (!escapeMonitor) [self clearHoverCursor];
}
- (void)mouseMoved:(NSEvent*)event {
    if (tracksHoverCursor) [self cursorUpdate:event];
    else [super mouseMoved:event];
}
- (void)mouseDown:(NSEvent*)event {
    if (event.modifierFlags & NSEventModifierFlagControl) return;
    actions.begin(screenPoint(event));
    if (closedHand) [closedHand set];
    if (!escapeMonitor) {
        auto* control = self;
        escapeMonitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown handler:^NSEvent*(NSEvent* key) {
            if (key.keyCode == 53 && control->actions.cancel()) return nil;
            return key;
        }];
    }
    [self updateHighlight];
}
- (void)mouseEntered:(NSEvent*)event {
    if (tracksHoverCursor) [self cursorUpdate:event];
    pointerInside = YES;
    [self updateHighlight];
}
- (void)mouseExited:(NSEvent*)event {
    (void)event;
    if (!escapeMonitor) [self clearHoverCursor];
    pointerInside = NO;
    [self updateHighlight];
}
- (void)clearHoverCursor {
    // A plain control may leave the divider's cursor in place. Preserve any cursor its new owner set.
    if (tracksHoverCursor && NSCursor.currentCursor == cursor) [NSCursor.arrowCursor set];
}
- (void)updateHighlight {
    const auto active = pointerInside || escapeMonitor != nil;
    if ((highlighted != NO) == active) return;
    highlighted = active;
    if (actions.highlight) actions.highlight(active);
}
- (void)mouseDragged:(NSEvent*)event {
    if (escapeMonitor) actions.move(screenPoint(event));
}
- (void)mouseUp:(NSEvent*)event {
    if (!escapeMonitor) return;
    [self finishTracking];
    if (tracksHoverCursor) [self cursorUpdate:event];
    actions.end(screenPoint(event));
}
- (void)keyDown:(NSEvent*)event {
    const auto modifiers = NSEventModifierFlagCommand | NSEventModifierFlagControl |
                           NSEventModifierFlagOption | NSEventModifierFlagShift;
    if (divider && !(event.modifierFlags & modifiers) && (event.keyCode == 123 || event.keyCode == 124)) {
        const auto step = right ? -8 : 8;
        actions.resize(width + (event.keyCode == 123 ? -step : step));
        return;
    }
    if (peer) [peer keyDown:event];
    else [super keyDown:event];
}
- (void)finishTracking {
    if (!escapeMonitor) return;
    [NSEvent removeMonitor:std::exchange(escapeMonitor, nil)];
    if (!divider) [cursor set];
    [self updateHighlight];
}
- (void)dealloc {
    [self finishTracking];
    [cursor release];
    [closedHand release];
    [accessibilityName release];
    [super dealloc];
}
@end

namespace desktop {

struct AppKitPaneControl::Impl {
    ProducerProjectTreeDockControlView* view = [ProducerProjectTreeDockControlView new];
    sequence::View surface;
    const bool paintsFace;

    Impl(Kind kind, Actions actions, const char* label) : surface([this](auto& painter) { paint(painter); },
        {.failureVariable = "PRODUCER_PROJECT_TREE_FRAME_SURFACE_FAILURE",
         .surfaceName = kind == Kind::divider ? "Project Tree divider" : "Project Tree dock handle"}),
        paintsFace(kind != Kind::editorDivider) {
        view->divider = kind != Kind::grip;
        view->tracksHoverCursor = kind == Kind::editorDivider;
        view->accessibilityName = [[NSString alloc] initWithUTF8String:label];
        view->actions = std::move(actions);
        if (kind == Kind::divider) view->cursor = static_cast<NSCursor*>(createAppKitAssetCursor("tree-splitter", 20, 20, 10, 10));
        if (kind == Kind::grip) view->cursor = [NSCursor.openHandCursor retain];
        if (view->tracksHoverCursor) {
            // Use a distinct cursor object so leaving this divider does not clear a neighboring resize cursor.
            auto* systemCursor = NSCursor.resizeLeftRightCursor;
            view->cursor = [[NSCursor alloc] initWithImage:systemCursor.image hotSpot:systemCursor.hotSpot];
        }
        if (!view->cursor) view->cursor = [NSCursor.resizeLeftRightCursor retain];
        if (!view->divider) view->closedHand = static_cast<NSCursor*>(createAppKitClosedHandCursor());
        view->redraw = [this] { surface.invalidate(bounds()); };
        if (view->actions.highlight || view->tracksHoverCursor) {
            NSTrackingAreaOptions options = NSTrackingInVisibleRect | NSTrackingActiveInKeyWindow
                | NSTrackingMouseEnteredAndExited;
            // Editor input views register overlapping tracking areas above the divider.
            if (view->tracksHoverCursor) options |= NSTrackingMouseMoved | NSTrackingCursorUpdate;
            auto* tracking = [[NSTrackingArea alloc] initWithRect:NSZeroRect options:options owner:view userInfo:nil];
            [view addTrackingArea:tracking];
            [tracking release];
        }
    }

    ~Impl() {
        [view finishTracking];
        surface.detach();
        [view removeFromSuperview];
        [view release];
    }

    sequence::Rect bounds() const {
        const auto size = view.bounds.size;
        return {0, 0, static_cast<float>(size.width), static_cast<float>(size.height)};
    }

    void paint(sequence::Painter& painter) const {
        const auto area = bounds();
        if (view->divider) {
            painter.fill({view->right ? 0 : area.width - 1, 0, 1, area.height}, 0xffd6d6d6);
            if (view.accessibilityFocused) {
                const auto x = view->right ? area.width - 4 : 2;
                for (float y = 2; y < area.height - 2; y += 4) painter.fill({x, y, 2, 2}, 0xff163a57);
            }
        } else if (area.width == 4) {
            painter.fill({0, 0, 1, area.height}, 0xffffffff);
            painter.fill({area.width - 1, 0, 1, area.height}, 0xffa0a0a0);
        } else {
            painter.fill({0, 0, area.width, 1}, 0xffffffff);
            painter.fill({0, area.height - 1, area.width, 1}, 0xffa0a0a0);
        }
    }
};

AppKitPaneControl::AppKitPaneControl(Kind kind, Actions actions, const char* label)
    : impl_(std::make_unique<Impl>(kind, std::move(actions), label)) {}

AppKitPaneControl::~AppKitPaneControl() = default;

void AppKitPaneControl::attach(void* anchor, sequence::Rect bounds) {
    auto* peer = static_cast<NSView*>(anchor);
    if (!peer.window || bounds.empty()) {
        detach();
        return;
    }
    auto* parent = static_cast<NSView*>(sequence::hostForNativeControls(peer));
    if (!parent) parent = peer;
    auto* view = impl_->view;
    view->peer = peer;
    view.frame = [peer convertRect:NSMakeRect(bounds.x, bounds.y, bounds.width, bounds.height) toView:parent];
    if (view.superview != parent) [parent addSubview:view positioned:NSWindowAbove relativeTo:nil];
    if (impl_->paintsFace) impl_->surface.attach(view, impl_->bounds());
}

void AppKitPaneControl::detach() {
    auto* view = impl_->view;
    [view finishTracking];
    if (view.window.firstResponder == view && ![view.window makeFirstResponder:view->peer])
        [view.window makeFirstResponder:nil];
    [view removeFromSuperview];
    view->peer = nil;
    impl_->surface.detach();
}

void AppKitPaneControl::finishTracking() { [impl_->view finishTracking]; }

void AppKitPaneControl::setPaneWidth(int width, int minimum, int maximum, bool right) {
    auto* view = impl_->view;
    const bool changed = view->width != width || view->minimum != minimum || view->maximum != maximum;
    const bool moved = view->right != right;
    view->width = width;
    view->minimum = minimum;
    view->maximum = maximum;
    view->right = right;
    if (changed && view.window) NSAccessibilityPostNotification(view, NSAccessibilityValueChangedNotification);
    if (moved) view->redraw();
}

bool AppKitPaneControl::focused() const { return impl_->view.accessibilityFocused; }

}
