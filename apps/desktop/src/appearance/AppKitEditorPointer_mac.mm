#include "AppKitEditorPointer.h"
#include "NativeAppKitWindow.h"
#include "NativeIconAssets.h"
#include "ClassicDialogControls_mac.h"

#import <AppKit/AppKit.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <tuple>
#include <utility>

namespace {

NSCursor* loadSystemCursor(NSString* name, NSCursor* fallback) {
    auto* bundle = [NSBundle bundleWithPath:@"/System/Library/Frameworks/ApplicationServices.framework/Frameworks/HIServices.framework"];
    auto* directory = [[bundle resourceURL] URLByAppendingPathComponent:[@"cursors" stringByAppendingPathComponent:name]];
    if (!directory) return fallback;
    auto* image = [[[NSImage alloc] initWithContentsOfURL:[directory URLByAppendingPathComponent:@"cursor.pdf"]] autorelease];
    auto* hotspot = [NSDictionary dictionaryWithContentsOfURL:[directory URLByAppendingPathComponent:@"info.plist"]];
    if (!image || !hotspot[@"hotx"] || !hotspot[@"hoty"]) return fallback;
    return [[NSCursor alloc] initWithImage:image hotSpot:NSMakePoint([hotspot[@"hotx"] doubleValue], [hotspot[@"hoty"] doubleValue])];
}

NSCursor* systemMovementCursor(desktop::AppKitEditorPointer::Cursor kind) {
    using Cursor = desktop::AppKitEditorPointer::Cursor;
    if (kind == Cursor::move) {
        static auto* move = loadSystemCursor(@"move", NSCursor.openHandCursor);
        return move;
    }
    if (kind == Cursor::resizeTopRightBottomLeft) {
        static auto* diagonal = loadSystemCursor(@"resizenortheastsouthwest", NSCursor.resizeLeftRightCursor);
        return diagonal;
    }
    static auto* diagonal = loadSystemCursor(@"resizenorthwestsoutheast", NSCursor.resizeLeftRightCursor);
    return diagonal;
}

} // namespace

@interface ProducerEditorPointerView : NSView <ProducerDocumentKeyEquivalent> {
@public
    desktop::AppKitEditorPointer::Actions actions;
    NSRect visible;
    NSPoint origin;
    double pressTime, pressTravel;
    bool tracking, hovered, pressedInside, dragged, contextDown, rightDown, takesKeyboardFocus, focusOnPress, exposesAccessibility,
        selected, enabled;
    std::map<std::tuple<std::string,int,int,int,int>,NSCursor*> cursors;
}
- (void)cancelGesture;
- (desktop::AppKitEditorPointer::Event)pointerEvent:(NSEvent*)event;
- (BOOL)handleKeyStroke:(NSEvent*)event;
@end

@implementation ProducerEditorPointerView
- (void)dealloc {
    for(const auto& cursor:cursors) [cursor.second release];
    [super dealloc];
}
- (BOOL)isFlipped { return YES; }
- (BOOL)acceptsFirstMouse:(NSEvent*)event { (void)event; return YES; }
- (BOOL)acceptsFirstResponder {
    if (!takesKeyboardFocus || !enabled) return NO;
    if (focusOnPress) return YES;
    // AppKit can assign the hit view as first responder before calling mouseDown:.
    auto* event = NSApp.currentEvent;
    if (event.window != self.window
        || (event.type != NSEventTypeLeftMouseDown && event.type != NSEventTypeRightMouseDown)) return YES;
    const auto point = [self convertPoint:event.locationInWindow fromView:nil];
    return !NSPointInRect(point, visible);
}
- (BOOL)becomeFirstResponder {
    const auto accepted = [super becomeFirstResponder];
    if (accepted && actions.focusChanged) actions.focusChanged();
    return accepted;
}
- (BOOL)resignFirstResponder {
    const auto accepted = [super resignFirstResponder];
    if (accepted && actions.focusChanged) actions.focusChanged();
    return accepted;
}
- (BOOL)performDocumentKeyEquivalent:(NSEvent*)event {
    return [self handleKeyStroke:event];
}

- (BOOL)handleKeyStroke:(NSEvent*)event {
    const auto action = actions.keyStroke;
    auto* window = self.window;
    if (!enabled || !action || !window || window.attachedSheet || NSApp.modalWindow
        || window.firstResponder != self) return NO;
    const auto characters = event.charactersIgnoringModifiers;
    if (characters.length != 1) return NO;
    const auto modifiers = event.modifierFlags;
    [[self retain] autorelease];
    return action({static_cast<char16_t>([characters characterAtIndex:0]),
                   (modifiers & NSEventModifierFlagShift) != 0, (modifiers & NSEventModifierFlagControl) != 0,
                   (modifiers & NSEventModifierFlagOption) != 0, (modifiers & NSEventModifierFlagCommand) != 0});
}
- (void)keyDown:(NSEvent*)event {
    if ([self handleKeyStroke:event]) return;
    const auto modifiers = event.modifierFlags
        & (NSEventModifierFlagShift | NSEventModifierFlagControl | NSEventModifierFlagOption | NSEventModifierFlagCommand);
    if (actions.key && (modifiers == 0 || modifiers == NSEventModifierFlagCommand)
        && actions.key(event.keyCode, modifiers == NSEventModifierFlagCommand)) return;
    if (modifiers == NSEventModifierFlagOption && actions.optionKey && actions.optionKey(event.keyCode)) return;
    if (modifiers == NSEventModifierFlagShift && actions.shiftKey && actions.shiftKey(event.keyCode)) return;
    if (modifiers == 0 && (event.keyCode == 36 || event.keyCode == 49 || event.keyCode == 76)
        && [self accessibilityPerformPress]) return;
    if (takesKeyboardFocus && self.nextKeyView && event.keyCode == 48
        && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) {
        desktop::NativeAppKitWindow::focusSiblingView(self, modifiers != 0);
        return;
    }
    [super keyDown:event];
}
- (BOOL)isAccessibilityElement { return exposesAccessibility; }
- (NSString*)accessibilityRole { return actions.activate ? NSAccessibilityButtonRole : NSAccessibilityGroupRole; }
- (NSString*)accessibilityTitle { return self.accessibilityLabel; }
- (BOOL)isAccessibilitySelected { return selected; }
- (BOOL)isAccessibilityEnabled { return enabled; }
- (BOOL)accessibilityPerformPress {
    if (!enabled) return NO;
    if (const auto action = actions.activate) return action();
    return NO;
}
- (NSRect)accessibilityFrame {
    return [self.window convertRectToScreen:[self convertRect:visible toView:nil]];
}
- (NSView*)hitTest:(NSPoint)point {
    const auto local = [self convertPoint:point fromView:self.superview];
    if (!enabled || !NSPointInRect(local, visible)) return nil;
    if (actions.hitTest && !actions.hitTest({static_cast<float>(local.x), static_cast<float>(local.y)})) return nil;
    return [super hitTest:point];
}
- (void)setHovered:(bool)next {
    if (hovered == next) return;
    hovered = next;
    if (actions.appearanceChanged) actions.appearanceChanged();
}
- (NSCursor*)cursorForAsset:(desktop::AppKitEditorPointer::CursorAsset)asset {
    auto [item, added] = cursors.try_emplace(std::tuple{std::string(asset.name), asset.width, asset.height,
        asset.hotspotX, asset.hotspotY}, nil);
    if (added) item->second = static_cast<NSCursor*>(desktop::createAppKitAssetCursor(asset.name, asset.width,
        asset.height, asset.hotspotX, asset.hotspotY));
    return item->second;
}
- (void)updatePointerCursor:(NSEvent*)event {
    if (!actions.cursor && !actions.horizontalResizeCursor && !actions.verticalResizeCursor && !actions.cursorAsset)
        return;
    if (!tracking) {
        // Tracking areas can overlap. The view that would receive a click owns the cursor.
        auto* content = self.window.contentView;
        auto* parent = content.superview;
        const auto point = parent ? [parent convertPoint:event.locationInWindow fromView:nil] : event.locationInWindow;
        if ([content hitTest:point] != self) return;
    }
    const auto pointer = [self pointerEvent:event];
    using Cursor = desktop::AppKitEditorPointer::Cursor;
    NSCursor* cursor = NSCursor.arrowCursor;
    if (!actions.cursor) {
        if (actions.horizontalResizeCursor && actions.horizontalResizeCursor(pointer.local))
            cursor = NSCursor.resizeLeftRightCursor;
        if (actions.verticalResizeCursor) cursor = NSCursor.resizeUpDownCursor;
        if (actions.cursorAsset) if (const auto asset = actions.cursorAsset(pointer.local))
            if (auto* custom = [self cursorForAsset:*asset]) cursor = custom;
        if (event.type == NSEventTypeCursorUpdate || NSCursor.currentCursor != cursor) [cursor set];
        return;
    }
    const auto shape = actions.cursor(pointer);
    if (const auto* asset = std::get_if<desktop::AppKitEditorPointer::CursorAsset>(&shape)) {
        if (auto* custom = [self cursorForAsset:*asset]) cursor = custom;
    } else {
        switch (std::get<Cursor>(shape)) {
            case Cursor::arrow: break;
            case Cursor::openHand: cursor = NSCursor.openHandCursor; break;
            case Cursor::closedHand: cursor = NSCursor.closedHandCursor; break;
            case Cursor::copy: cursor = NSCursor.dragCopyCursor; break;
            case Cursor::horizontalResize: cursor = NSCursor.resizeLeftRightCursor; break;
            case Cursor::verticalResize: cursor = NSCursor.resizeUpDownCursor; break;
            case Cursor::crosshair: cursor = NSCursor.crosshairCursor; break;
            case Cursor::move:
            case Cursor::resizeTopLeftBottomRight:
            case Cursor::resizeTopRightBottomLeft: cursor = systemMovementCursor(std::get<Cursor>(shape)); break;
        }
    }
    if (event.type == NSEventTypeCursorUpdate || NSCursor.currentCursor != cursor) [cursor set];
}
- (void)cursorUpdate:(NSEvent*)event { [self updatePointerCursor:event]; }
- (void)mouseMoved:(NSEvent*)event {
    const auto position = [self convertPoint:event.locationInWindow fromView:nil];
    [self setHovered:NSPointInRect(position, visible)];
    if (hovered) [self updatePointerCursor:event];
}
- (void)mouseEntered:(NSEvent*)event { [self mouseMoved:event]; }
- (void)mouseExited:(NSEvent*)event {
    (void)event;
    [self setHovered:false];
}
- (desktop::AppKitEditorPointer::Event)pointerEvent:(NSEvent*)event {
    const auto local = [self convertPoint:event.locationInWindow fromView:nil];
    const desktop::sequence::Point point{static_cast<float>(local.x), static_cast<float>(local.y)};
    const auto screen = desktop::NativeAppKitWindow::viewBoundsOnScreen(self, {point.x, point.y, 1, 1});
    const auto modifiers = event.modifierFlags;
    const bool command = (modifiers & NSEventModifierFlagCommand) != 0;
    const bool control = (modifiers & NSEventModifierFlagControl) != 0;
    const bool additive = command || control;
    const bool shift = (modifiers & NSEventModifierFlagShift) != 0;
    const auto press = [self convertPoint:origin fromView:nil];
    const auto location = event.locationInWindow;
    const auto travel = std::max(pressTravel, std::hypot(location.x - origin.x, location.y - origin.y));
    constexpr auto clickEvents = NSEventMaskLeftMouseDown | NSEventMaskLeftMouseUp | NSEventMaskLeftMouseDragged |
        NSEventMaskRightMouseDown | NSEventMaskRightMouseUp | NSEventMaskRightMouseDragged |
        NSEventMaskOtherMouseDown | NSEventMaskOtherMouseUp | NSEventMaskOtherMouseDragged;
    const auto clicks = (NSEventMaskFromType(event.type) & clickEvents) != 0 ? static_cast<int>(event.clickCount) : 0;
    return {point, {screen.x, screen.y}, contextDown, additive || shift, dragged, clicks,
        (modifiers & NSEventModifierFlagOption) != 0, shift, additive, rightDown,
        {static_cast<float>(press.x), static_cast<float>(press.y)}, command, control, static_cast<float>(travel),
        event.timestamp - pressTime};
}
- (void)mouseDown:(NSEvent*)event {
    dragged = false;
    rightDown = event.type == NSEventTypeRightMouseDown;
    contextDown = rightDown || (event.modifierFlags & NSEventModifierFlagControl) != 0;
    if (takesKeyboardFocus && focusOnPress) [self.window makeFirstResponder:self];
    origin = event.locationInWindow;
    pressTime = event.timestamp;
    pressTravel = 0;
    if (const auto action = actions.press) {
        [self retain];
        tracking = action([self pointerEvent:event]);
        if (actions.appearanceChanged) actions.appearanceChanged();
        [self release];
    } else if (actions.activatesOnRelease) {
        tracking = true;
        // A button press can arrive without a preceding tracking-area enter event.
        pressedInside = (!contextDown || !actions.buttonContextMenu)
            && NSPointInRect([self convertPoint:event.locationInWindow fromView:nil], visible);
        if (actions.appearanceChanged) actions.appearanceChanged();
    }
}
- (void)rightMouseDown:(NSEvent*)event { [self mouseDown:event]; }
- (void)mouseDragged:(NSEvent*)event {
    if (!tracking) return;
    const auto current = event.locationInWindow;
    pressTravel = std::max(pressTravel, std::hypot(current.x - origin.x, current.y - origin.y));
    dragged = pressTravel >= 3;
    if (const auto action = actions.drag) {
        [self retain];
        action([self pointerEvent:event]);
        if (self.window) [self updatePointerCursor:event];
        [self release];
    } else if (actions.activatesOnRelease && (!contextDown || !actions.buttonContextMenu)) {
        const bool inside = NSPointInRect([self convertPoint:current fromView:nil], visible);
        if (std::exchange(pressedInside, inside) != inside && actions.appearanceChanged) actions.appearanceChanged();
    }
}
- (void)rightMouseDragged:(NSEvent*)event { [self mouseDragged:event]; }
- (void)mouseUp:(NSEvent*)event {
    if (!std::exchange(tracking, false)) return;
    const auto inside = actions.activatesOnRelease &&
        NSPointInRect([self convertPoint:event.locationInWindow fromView:nil], visible);
    if (actions.activatesOnRelease && !inside) hovered = false;
    if (actions.appearanceChanged) actions.appearanceChanged();
    if (const auto action = actions.release) {
        [self retain];
        action([self pointerEvent:event]);
        if (self.window) [self updatePointerCursor:event];
        [self release];
    }
    else if (actions.activatesOnRelease && enabled && contextDown && actions.buttonContextMenu) {
        const auto show = actions.buttonContextMenu;
        show([self pointerEvent:event]);
    } else if (inside && enabled) {
        if (const auto click = actions.buttonClick) click([self pointerEvent:event]);
        else [self accessibilityPerformPress];
    }
}
- (void)rightMouseUp:(NSEvent*)event { [self mouseUp:event]; }
- (void)cancelGesture {
    if (!std::exchange(tracking, false)) return;
    if (actions.cursor) [NSCursor.arrowCursor set];
    if (actions.appearanceChanged) actions.appearanceChanged();
    if (const auto action = actions.cancel) action();
}
- (void)scrollWheel:(NSEvent*)event {
    const auto flags = event.modifierFlags;
    if ((actions.scroll || actions.scrollAt)
        && !(flags & (NSEventModifierFlagOption | NSEventModifierFlagControl | NSEventModifierFlagCommand))) {
        const bool precise = event.hasPreciseScrollingDeltas;
        const auto scale = precise ? 0.5f / 256.0f : 10.0f / 256.0f;
        const auto x = static_cast<float>(precise ? event.scrollingDeltaX : event.deltaX) * scale;
        const auto y = static_cast<float>(precise ? event.scrollingDeltaY : event.deltaY) * scale;
        const bool shift = (flags & NSEventModifierFlagShift) != 0;
        if (actions.scrollAt) {
            const auto local = [self convertPoint:event.locationInWindow fromView:nil];
            if (actions.scrollAt({static_cast<float>(local.x), static_cast<float>(local.y)}, x, y, shift)) return;
        } else if (actions.scroll(x, y, shift)) return;
    }
    [super scrollWheel:event];
}
@end

namespace desktop {

struct AppKitEditorPointer::Impl {
    ProducerEditorPointerView* view = [ProducerEditorPointerView new];
    id gestureMonitor = nil;
    id windowResignObserver = nil;

    void detach() {
        if (gestureMonitor) [NSEvent removeMonitor:std::exchange(gestureMonitor, nil)];
        if (windowResignObserver)
            [NSNotificationCenter.defaultCenter removeObserver:std::exchange(windowResignObserver, nil)];
        view->hovered = false;
        [view removeFromSuperview];
    }

    ~Impl() {
        view->actions = {};
        detach();
        [view release];
    }
};

AppKitEditorPointer::AppKitEditorPointer(const char* label, const char* help, Actions actions, bool takesKeyboardFocus)
    : impl_(std::make_unique<Impl>()) {
    auto* view = impl_->view;
    view->actions = std::move(actions);
    view->takesKeyboardFocus = takesKeyboardFocus;
    view->focusOnPress = true;
    view->enabled = true;
    view->exposesAccessibility = true;
    const bool hasCursor = view->actions.horizontalResizeCursor || view->actions.verticalResizeCursor
        || view->actions.cursorAsset || view->actions.cursor;
    if (view->actions.appearanceChanged || hasCursor) {
        NSTrackingAreaOptions options = NSTrackingMouseEnteredAndExited | NSTrackingMouseMoved
            | NSTrackingActiveInKeyWindow | NSTrackingInVisibleRect;
        if (hasCursor) options |= NSTrackingCursorUpdate;
        [view addTrackingArea:[[[NSTrackingArea alloc] initWithRect:NSZeroRect
            options:options owner:view userInfo:nil] autorelease]];
    }
    [view setAccessibilityLabel:[NSString stringWithUTF8String:label]];
    [view setAccessibilityHelp:[NSString stringWithUTF8String:help]];
    view.toolTip = [NSString stringWithUTF8String:help];
}

AppKitEditorPointer::~AppKitEditorPointer() = default;

void AppKitEditorPointer::attach(void* host, sequence::Rect frame, sequence::Rect visible) {
    auto* parent = static_cast<NSView*>(host);
    auto* view = impl_->view;
    if (!parent || visible.empty()) {
        detach();
        return;
    }
    view.frame = NSMakeRect(frame.x, frame.y, frame.width, frame.height);
    view->visible = NSMakeRect(visible.x, visible.y, visible.width, visible.height);
    if (view.superview == parent) return;
    [parent addSubview:view positioned:NSWindowAbove relativeTo:nil];
    if (view->actions.captureMouseRelease && !impl_->windowResignObserver) {
        impl_->windowResignObserver = [NSNotificationCenter.defaultCenter
            addObserverForName:NSWindowDidResignKeyNotification object:nil queue:nil usingBlock:^(NSNotification* notification) {
                if (notification.object == view.window) [view cancelGesture];
            }];
    }
    if (!impl_->gestureMonitor) {
        NSEventMask mask = NSEventMaskKeyDown;
        if (view->actions.captureMouseRelease) mask |= NSEventMaskLeftMouseUp;
        impl_->gestureMonitor = [NSEvent addLocalMonitorForEventsMatchingMask:mask
            handler:^NSEvent*(NSEvent* event) {
                auto* window = view.window;
                if (!view->tracking || !window || event.window != window || window.attachedSheet || NSApp.modalWindow) return event;
                if (event.type == NSEventTypeLeftMouseUp && !view->rightDown) {
                    // The tracking view owns release even if the pointer now hits a different control.
                    [view mouseUp:event];
                    return nil;
                }
                if (event.type == NSEventTypeKeyDown && event.keyCode == 53) {
                    [view cancelGesture];
                    return nil;
                }
                return event;
            }];
    }
}

void AppKitEditorPointer::detach() {
    impl_->detach();
    [impl_->view cancelGesture];
}

void AppKitEditorPointer::setAccessible(bool enabled) { impl_->view->exposesAccessibility = enabled; }

void AppKitEditorPointer::setButtonState(std::string_view title, bool selected, bool takesKeyboardFocus, std::string_view value) {
    auto* view = impl_->view;
    auto* label = [[[NSString alloc] initWithBytes:title.data() length:title.size() encoding:NSUTF8StringEncoding] autorelease];
    if (![view.accessibilityLabel isEqual:label]) view.accessibilityLabel = label;
    auto* nextValue = value.empty() ? nil :
        [[[NSString alloc] initWithBytes:value.data() length:value.size() encoding:NSUTF8StringEncoding] autorelease];
    const bool valueChanged = nextValue != view.accessibilityValue && ![view.accessibilityValue isEqual:nextValue];
    if (valueChanged) view.accessibilityValue = nextValue;
    if (valueChanged || view->selected != selected) {
        view->selected = selected;
        NSAccessibilityPostNotification(view, NSAccessibilityValueChangedNotification);
    }
    view->takesKeyboardFocus = takesKeyboardFocus;
}

void AppKitEditorPointer::configureButton(bool enabled, bool focusOnPress, std::string_view help, bool showsTooltip) {
    auto* view = impl_->view;
    view->enabled = enabled;
    view->focusOnPress = focusOnPress;
    auto* label = [[[NSString alloc] initWithBytes:help.data() length:help.size() encoding:NSUTF8StringEncoding] autorelease];
    if (![view.accessibilityHelp isEqual:label]) [view setAccessibilityHelp:label];
    if (showsTooltip && ![view.toolTip isEqual:label]) view.toolTip = label;
}

void AppKitEditorPointer::setTooltip(std::string_view tooltip) {
    auto* view = impl_->view;
    auto* label = [[[NSString alloc] initWithBytes:tooltip.data() length:tooltip.size() encoding:NSUTF8StringEncoding] autorelease];
    if (![view.toolTip isEqual:label]) view.toolTip = label;
}

void* AppKitEditorPointer::nativeView() const { return impl_->view.superview ? impl_->view : nullptr; }

bool AppKitEditorPointer::focus() const {
    auto* view = impl_->view;
    return view.superview && view->takesKeyboardFocus && [view.window makeFirstResponder:view];
}

bool AppKitEditorPointer::focused() const { return NativeAppKitWindow::viewHasKeyboardFocus(impl_->view); }
bool AppKitEditorPointer::hovered() const { return impl_->view->hovered; }
bool AppKitEditorPointer::pressed() const { return impl_->view->tracking && impl_->view->pressedInside; }
bool AppKitEditorPointer::tracking() const { return impl_->view->tracking; }

} // namespace desktop
