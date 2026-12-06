#import <AppKit/AppKit.h>

#include "AppKitTableHeaderInput.h"
#include "NativeAppKitWindow.h"

#include <cmath>
#include <optional>
#include <utility>

using HeaderInput = desktop::AppKitTableHeaderInput;

@interface ProducerTableHeaderInputView : NSView {
@public
    HeaderInput::Actions actions;
    std::optional<NSPoint> down;
    bool dragged;
    id escapeMonitor;
    __unsafe_unretained NSWindow* escapeWindow;
}
- (void)resetGesture;
- (void)watchEscapeInWindow:(NSWindow*)window;
- (void)stopWatchingEscape;
@end

@implementation ProducerTableHeaderInputView
- (instancetype)initWithFrame:(NSRect)frame {
    self = [super initWithFrame:frame];
    if (self) {
        auto* tracking = [[NSTrackingArea alloc] initWithRect:NSZeroRect options:NSTrackingInVisibleRect
            | NSTrackingActiveInKeyWindow | NSTrackingMouseEnteredAndExited | NSTrackingMouseMoved
            | NSTrackingCursorUpdate owner:self userInfo:nil];
        [self addTrackingArea:tracking];
        [tracking release];
    }
    return self;
}
- (void)dealloc {
    [self resetGesture];
    [super dealloc];
}
- (BOOL)isFlipped { return YES; }
- (BOOL)acceptsFirstResponder { return actions.focusOnPress; }
- (BOOL)acceptsFirstMouse:(NSEvent*)event { (void)event; return YES; }
- (void)keyDown:(NSEvent*)event { [self.window keyDown:event]; }
- (void)resetGesture {
    down.reset();
    dragged = false;
    [self stopWatchingEscape];
}
- (void)stopWatchingEscape {
    if (escapeMonitor) [NSEvent removeMonitor:std::exchange(escapeMonitor, nil)];
    escapeWindow = nil;
}
- (void)watchEscapeInWindow:(NSWindow*)window {
    if (!window || (escapeMonitor && escapeWindow == window)) return;
    [self stopWatchingEscape];
    escapeWindow = window;
    __unsafe_unretained auto* view = self;
    escapeMonitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown handler:^NSEvent*(NSEvent* event) {
        if (event.window == view->escapeWindow && event.keyCode == 53 && view->actions.cancelDrag()) {
            [view resetGesture];
            return nil;
        }
        return event;
    }];
}
- (void)send:(NSEvent*)event phase:(HeaderInput::Phase)phase contextMenu:(BOOL)contextMenu {
    const auto point = [self convertPoint:event.locationInWindow fromView:nil];
    const auto x = static_cast<float>(point.x), y = static_cast<float>(point.y);
    const auto screen = desktop::NativeAppKitWindow::viewBoundsOnScreen(self, {x, y, 1, 1});
    actions.pointer({phase, {x, y}, {screen.x, screen.y}, contextMenu != NO, dragged,
                     phase == HeaderInput::Phase::press ? static_cast<int>(event.clickCount) : 0,
                     down ? static_cast<float>(point.x - down->x) : 0.0f});
}
- (void)cursorUpdate:(NSEvent*)event {
    const auto point = [self convertPoint:event.locationInWindow fromView:nil];
    auto* cursor = actions.resizeCursor(static_cast<float>(point.x)) ? NSCursor.resizeLeftRightCursor : NSCursor.arrowCursor;
    [cursor set];
}
- (void)mouseEntered:(NSEvent*)event { [self mouseMoved:event]; }
- (void)mouseMoved:(NSEvent*)event {
    [self send:event phase:HeaderInput::Phase::move contextMenu:NO];
    [self cursorUpdate:event];
}
- (void)mouseExited:(NSEvent*)event {
    [self send:event phase:HeaderInput::Phase::exit contextMenu:NO];
    if (!down) [NSCursor.arrowCursor set];
}
- (void)rightMouseDown:(NSEvent*)event {
    [self resetGesture];
    if (actions.focusOnPress) [self.window makeFirstResponder:self];
    [self send:event phase:HeaderInput::Phase::press contextMenu:YES];
}
- (void)mouseDown:(NSEvent*)event {
    if (event.modifierFlags & NSEventModifierFlagControl) {
        [self rightMouseDown:event];
        return;
    }
    [self resetGesture];
    if (actions.focusOnPress) [self.window makeFirstResponder:self];
    down = [self convertPoint:event.locationInWindow fromView:nil];
    [self send:event phase:HeaderInput::Phase::press contextMenu:NO];
}
- (void)mouseDragged:(NSEvent*)event {
    if (!down) return;
    const auto point = [self convertPoint:event.locationInWindow fromView:nil];
    if (!dragged && std::hypot(point.x - down->x, point.y - down->y) >= 3) dragged = true;
    [self watchEscapeInWindow:self.window];
    [self send:event phase:HeaderInput::Phase::drag contextMenu:NO];
}
- (void)mouseUp:(NSEvent*)event {
    if (down) [self send:event phase:HeaderInput::Phase::release contextMenu:NO];
    [self resetGesture];
    [self cursorUpdate:event];
}
@end

namespace desktop {

struct AppKitTableHeaderInput::Impl {
    Impl(const std::string& label, Actions actions) : view([[ProducerTableHeaderInputView alloc] initWithFrame:NSZeroRect]) {
        view->actions = std::move(actions);
        [view setAccessibilityElement:YES];
        [view setAccessibilityRole:NSAccessibilityGroupRole];
        [view setAccessibilityLabel:[NSString stringWithUTF8String:label.c_str()]];
    }
    ~Impl() {
        [view resetGesture];
        [view removeFromSuperview];
        [view release];
    }
    ProducerTableHeaderInputView* view;
    std::vector<Column> columns;
};

AppKitTableHeaderInput::AppKitTableHeaderInput(std::string label, Actions actions)
    : impl_(std::make_unique<Impl>(label, std::move(actions))) {}
AppKitTableHeaderInput::~AppKitTableHeaderInput() = default;

void AppKitTableHeaderInput::attach(void* host, sequence::Rect frame) {
    auto* parent = static_cast<NSView*>(host);
    auto* view = impl_->view;
    view.frame = NSMakeRect(frame.x, frame.y, frame.width, frame.height);
    if (view.superview != parent) [parent addSubview:view positioned:NSWindowAbove relativeTo:nil];
}

void AppKitTableHeaderInput::setColumns(const std::vector<Column>& columns) {
    if (impl_->columns == columns) return;
    impl_->columns = columns;
    auto* children = [NSMutableArray arrayWithCapacity:columns.size()];
    for (const auto& column : columns) {
        const auto bounds = column.bounds;
        auto* name = [NSString stringWithUTF8String:column.title.c_str()];
        NSAccessibilityElement* child = [NSAccessibilityElement accessibilityElementWithRole:NSAccessibilityColumnRole frame:NSZeroRect
            label:name parent:impl_->view];
        [child setAccessibilityTitle:name];
        [child setAccessibilityEnabled:YES];
        child.accessibilityFrameInParentSpace = NSMakeRect(bounds.x, bounds.y, bounds.width, bounds.height);
        [children addObject:child];
    }
    [impl_->view setAccessibilityChildren:children];
    NSAccessibilityPostNotification(impl_->view, NSAccessibilityLayoutChangedNotification);
}

void AppKitTableHeaderInput::detach() {
    [impl_->view resetGesture];
    [impl_->view removeFromSuperview];
}

bool AppKitTableHeaderInput::focus() { return [impl_->view.window makeFirstResponder:impl_->view] == YES; }
bool AppKitTableHeaderInput::focused() const { return impl_->view.window.firstResponder == impl_->view; }

void AppKitTableHeaderInput::stopWatchingEscape() { [impl_->view stopWatchingEscape]; }

} // namespace desktop
