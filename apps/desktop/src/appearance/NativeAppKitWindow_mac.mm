#include "NativeAppKitWindow.h"
#include "ClassicDialogControls_mac.h"
#include "SequenceView.h"

#import <AppKit/AppKit.h>

#include <windowhost/macos.h>

#include <algorithm>
#include <cmath>
#include <utility>

namespace {

void refreshWindowViews(NSView* view) {
    [view setNeedsDisplay:YES];
    for (NSView* child in view.subviews) refreshWindowViews(child);
}

CGFloat desktopTop() { return NSMaxY(NSScreen.screens.firstObject.frame); }

NSRect fromDesktop(desktop::sequence::Rect bounds) {
    return NSMakeRect(bounds.x, desktopTop() - bounds.bottom(), bounds.width, bounds.height);
}

desktop::sequence::Rect toDesktop(NSRect bounds) {
    return {static_cast<float>(NSMinX(bounds)), static_cast<float>(desktopTop() - NSMaxY(bounds)),
            static_cast<float>(NSWidth(bounds)), static_cast<float>(NSHeight(bounds))};
}

NSBitmapImageRep* captureView(NSView* view, NSRect region) {
    if (!view || NSIsEmptyRect(NSIntersectionRect(view.bounds, region))) return nil;
    [view displayIfNeeded];
    auto* bitmap = [view bitmapImageRepForCachingDisplayInRect:region];
    if (!bitmap) return nil;
    desktop::sequence::drawIntoWindowSnapshot([&] { [view cacheDisplayInRect:region toBitmapImageRep:bitmap]; });
    // Restore the native backdrop where an embedded view leaves transparent pixels in the snapshot.
    const auto context = [NSGraphicsContext graphicsContextWithBitmapImageRep:bitmap].CGContext;
    desktop::sequence::compositePeerBackdropsForSnapshot(view,
        {static_cast<float>(region.origin.x), static_cast<float>(region.origin.y),
            static_cast<float>(region.size.width), static_cast<float>(region.size.height)}, context);
    return bitmap;
}

}

@interface ProducerStandardWindow : NSWindow {
@public
    std::function<bool(desktop::NativeAppKitWindow::KeyAction)> keyAction;
    std::function<void(void*)> responderChanged;
    std::function<bool(desktop::NativeAppKitWindow::KeyStroke)> unhandledKey;
}
@end

@implementation ProducerStandardWindow
- (BOOL)makeFirstResponder:(NSResponder*)responder {
    auto* previous = self.firstResponder;
    const auto accepted = [super makeFirstResponder:responder];
    if (accepted && responderChanged && previous != self.firstResponder)
        responderChanged(self.firstResponder);
    return accepted;
}

- (BOOL)performKeyEquivalent:(NSEvent*)event {
    auto* responder = self.firstResponder;
    if (!self.attachedSheet && !NSApp.modalWindow && [responder conformsToProtocol:@protocol(ProducerDocumentKeyEquivalent)]
        && [(id<ProducerDocumentKeyEquivalent>)responder performDocumentKeyEquivalent:event])
        return YES;
    return [super performKeyEquivalent:event];
}

- (void)sendEvent:(NSEvent*)event {
    // NSTextView can consume function keys before they reach the window's keyDown handler.
    if (event.type == NSEventTypeKeyDown && keyAction && !self.attachedSheet && !NSApp.modalWindow
        && [self.firstResponder isKindOfClass:NSTextView.class]) {
        const auto modifiers = event.modifierFlags
            & (NSEventModifierFlagCommand | NSEventModifierFlagControl | NSEventModifierFlagOption | NSEventModifierFlagShift);
        const auto characters = event.charactersIgnoringModifiers;
        if (!modifiers && characters.length == 1 && [characters characterAtIndex:0] == NSF1FunctionKey
            && keyAction(desktop::NativeAppKitWindow::KeyAction::contextHelp)) return;
    }
    [super sendEvent:event];
}

- (void)keyDown:(NSEvent*)event {
    using Window = desktop::NativeAppKitWindow;
    if (!self.attachedSheet && !NSApp.modalWindow) {
        const auto characters = event.charactersIgnoringModifiers;
        const auto code = characters.length == 1 ? [characters characterAtIndex:0] : 0;
        const auto modifiers = event.modifierFlags;
        const Window::KeyStroke key{static_cast<char16_t>(code),
            (modifiers & NSEventModifierFlagShift) != 0, (modifiers & NSEventModifierFlagControl) != 0,
            (modifiers & NSEventModifierFlagOption) != 0, (modifiers & NSEventModifierFlagCommand) != 0};
        const auto action = Window::actionForKey(key);
        if (keyAction && action && (*action != Window::KeyAction::editMenu
            || ![self.firstResponder isKindOfClass:NSTextView.class]) && keyAction(*action))
            return;
        if (unhandledKey && code && ![self.firstResponder conformsToProtocol:@protocol(NSTextInputClient)]
            && unhandledKey(key))
            return;
    }
    [super keyDown:event];
}
@end

@interface ProducerBorderlessWindow : NSWindow
@end

@implementation ProducerBorderlessWindow
- (BOOL)canBecomeKeyWindow { return YES; }
- (BOOL)canBecomeMainWindow { return NO; }
@end

@interface ProducerWindowMoveCorner : NSView {
    NSPoint windowStart, mouseStart;
}
@end

@implementation ProducerWindowMoveCorner
- (BOOL)acceptsFirstMouse:(NSEvent*)event {
    (void)event;
    return YES;
}
- (BOOL)mouseDownCanMoveWindow { return NO; }
- (void)mouseDown:(NSEvent*)event {
    windowStart = self.window.frame.origin;
    mouseStart = [self.window convertPointToScreen:event.locationInWindow];
}
- (void)mouseDragged:(NSEvent*)event {
    const auto mouse = [self.window convertPointToScreen:event.locationInWindow];
    [self.window setFrameOrigin:NSMakePoint(windowStart.x + mouse.x - mouseStart.x,
                                           windowStart.y + mouse.y - mouseStart.y)];
}
@end

@interface ProducerWindowDelegate : NSObject <NSWindowDelegate> {
@public
    std::function<void()> requestClose, geometryChanged, presentationChanged;
    std::function<void(bool)> keyChanged;
    NSRect normalContentRect;
}
- (void)refreshPresentation:(NSWindow*)window;
@end

@implementation ProducerWindowDelegate
- (BOOL)windowShouldClose:(NSWindow*)sender {
    (void)sender;
    if (requestClose) requestClose();
    return NO;
}
- (void)windowWillEnterFullScreen:(NSNotification*)notification {
    NSWindow* window = notification.object;
    normalContentRect = [window contentRectForFrameRect:window.frame];
}
- (void)windowDidMove:(NSNotification*)notification {
    (void)notification;
    if (geometryChanged) geometryChanged();
}
- (void)windowDidResize:(NSNotification*)notification {
    (void)notification;
    if (geometryChanged) geometryChanged();
}
- (void)windowDidBecomeKey:(NSNotification*)notification {
    (void)notification;
    if (keyChanged) keyChanged(true);
}
- (void)windowDidResignKey:(NSNotification*)notification {
    (void)notification;
    if (keyChanged) keyChanged(false);
}
- (void)windowDidDeminiaturize:(NSNotification*)notification { [self refreshPresentation:notification.object]; }
- (void)windowDidEnterFullScreen:(NSNotification*)notification { [self refreshPresentation:notification.object]; }
- (void)windowDidExitFullScreen:(NSNotification*)notification { [self refreshPresentation:notification.object]; }
- (void)refreshPresentation:(NSWindow*)window {
    refreshWindowViews(window.contentView);
    if (presentationChanged) presentationChanged();
}
@end

@interface ProducerWindowLayoutAnchor : NSView
@end

@implementation ProducerWindowLayoutAnchor
- (BOOL)isFlipped { return YES; }
- (NSView*)hitTest:(NSPoint)point {
    (void)point;
    return nil;
}
@end

namespace desktop {

struct NativeAppKitWindow::Impl {
    NSWindow* window = nil;
    ProducerWindowMoveCorner* moveCorner = nil;
    ProducerWindowDelegate* delegate = [ProducerWindowDelegate new];
    std::unique_ptr<sequence::View> backdrop;
    ProducerWindowLayoutAnchor* layoutAnchor = nil;
    ProducerWindowLayoutAnchor* layoutUnderlay = nil;
    std::unique_ptr<wh_context, decltype(&wh_context_destroy)> hostContext{nullptr, wh_context_destroy};
    std::unique_ptr<wh_window, decltype(&wh_window_destroy)> hostedWindow{nullptr, wh_window_destroy};

    ProducerWindowLayoutAnchor* addLayoutView() {
        auto* client = window.contentView;
        auto* view = [[ProducerWindowLayoutAnchor alloc] initWithFrame:client.bounds];
        [client addSubview:view];
        [view release];
        return view;
    }

    void resizeLayoutViews() {
        const auto bounds = window.contentView.bounds;
        for (auto* view : {layoutUnderlay, layoutAnchor})
            if (view && !NSEqualRects(view.frame, bounds)) view.frame = bounds;
    }

    void resizeBackdrop() {
        if (!backdrop) return;
        auto* client = window.contentView;
        const auto size = client.bounds.size;
        backdrop->attach(client, {0, 0, static_cast<float>(size.width), static_cast<float>(size.height)});
    }
};

NativeAppKitWindow::NativeAppKitWindow(Options options, std::function<void()> requestClose,
                                     std::function<void()> geometryChanged, std::function<void()> presentationChanged)
    : impl_(std::make_unique<Impl>()) {
    const auto borderless = options.style != Style::standard;
    NSWindowStyleMask style = borderless ? NSWindowStyleMaskBorderless : NSWindowStyleMaskTitled | NSWindowStyleMaskClosable;
    if (options.resizable) style |= NSWindowStyleMaskResizable;
    if (!options.auxiliary && !borderless) style |= NSWindowStyleMaskMiniaturizable;
    auto* windowClass = borderless ? ProducerBorderlessWindow.class : ProducerStandardWindow.class;
    impl_->window = [[windowClass alloc] initWithContentRect:fromDesktop(options.bounds)
                                                  styleMask:style backing:NSBackingStoreBuffered defer:NO];
    auto* window = impl_->window;
    window.releasedWhenClosed = NO;
    window.restorable = NO;
    window.tabbingMode = NSWindowTabbingModeDisallowed;
    window.hasShadow = options.shadow;
    if (options.style == Style::palette) window.level = NSFloatingWindowLevel;
    window.colorSpace = NSColorSpace.sRGBColorSpace;
    setContentLimits(options.minimum, options.maximum);
    window.collectionBehavior = options.auxiliary ? NSWindowCollectionBehaviorFullScreenAuxiliary
                                                  : NSWindowCollectionBehaviorFullScreenPrimary;
    window.excludedFromWindowsMenu = options.auxiliary;
    impl_->delegate->requestClose = std::move(requestClose);
    if (options.backdrop) {
        const auto style = *options.backdrop;
        impl_->backdrop = std::make_unique<sequence::View>([colour = style.colour](auto& painter) {
            painter.fill(painter.dirty(), colour);
        }, sequence::ViewOptions{.failureVariable = style.failureVariable,
            .surfaceName = style.surfaceName, .stackBelowSubviews = true});
        impl_->resizeBackdrop();
    }
    // The underlay is added after the window backdrop and before the editor host.
    if (options.layoutUnderlay) impl_->layoutUnderlay = impl_->addLayoutView();
    geometryChanged = [host = impl_.get(), notify = std::move(geometryChanged)] {
        host->resizeLayoutViews();
        host->resizeBackdrop();
        if (notify) notify();
    };
    impl_->delegate->geometryChanged = std::move(geometryChanged);
    impl_->delegate->presentationChanged = std::move(presentationChanged);
    window.delegate = impl_->delegate;
    if (auto* owner = static_cast<NSView*>(options.managedParentView).window) {
        wh_context* context = nullptr;
        if (wh_context_create(&context) == WH_OK) {
            impl_->hostContext.reset(context);
            const wh_window_options hostedOptions{.title = "", .width = options.bounds.width,
                .height = options.bounds.height, .owner = nullptr, .handler = nullptr, .userdata = nullptr};
            wh_window* hosted = nullptr;
            if (wh_macos_attach_child(context, owner, window, &hostedOptions, &hosted) == WH_OK) {
                impl_->hostedWindow.reset(hosted);
                NSLog(@"AppKit auxiliary window: libwindowhost");
            }
        }
    }
}

NativeAppKitWindow::~NativeAppKitWindow() {
    prepareToClose();
    impl_->backdrop.reset();
    [impl_->moveCorner release];
    if (impl_->hostedWindow) impl_->hostedWindow.reset();
    else [impl_->window close];
    [impl_->delegate release];
    [impl_->window release];
}

void* NativeAppKitWindow::contentView() const { return impl_->window.contentView; }

void* NativeAppKitWindow::layoutAnchor() const {
    if (!impl_->layoutAnchor) impl_->layoutAnchor = impl_->addLayoutView();
    // Child layout can run in AppKit's resize pass before the window delegate.
    impl_->resizeLayoutViews();
    return impl_->layoutAnchor;
}

void* NativeAppKitWindow::layoutUnderlay() const { return impl_->layoutUnderlay; }

void NativeAppKitWindow::setResponderChangedCallback(std::function<void(void*)> callback) {
    auto* window = impl_->window;
    if ([window isKindOfClass:ProducerStandardWindow.class])
        static_cast<ProducerStandardWindow*>(window)->responderChanged = std::move(callback);
}

void NativeAppKitWindow::setUnhandledKeyCallback(std::function<bool(KeyStroke)> callback) {
    auto* window = impl_->window;
    if ([window isKindOfClass:ProducerStandardWindow.class])
        static_cast<ProducerStandardWindow*>(window)->unhandledKey = std::move(callback);
}

void NativeAppKitWindow::setTitle(std::string_view title) {
    auto* text = [[[NSString alloc] initWithBytes:title.data() length:title.size() encoding:NSUTF8StringEncoding] autorelease];
    impl_->window.title = text != nil ? text : @"";
}

void NativeAppKitWindow::setShown(bool shown) {
    if (impl_->hostedWindow) {
        wh_window_set_shown(impl_->hostedWindow.get(), shown);
        return;
    }
    auto* window = impl_->window;
    if (shown) [window orderFront:nil];
    else {
        [window.parentWindow removeChildWindow:window];
        [window orderOut:nil];
    }
}

void NativeAppKitWindow::attachToOwner(void* ownerView) {
    if (impl_->hostedWindow) return;
    auto* parent = static_cast<NSView*>(ownerView).window;
    auto* window = impl_->window;
    if (parent && parent != window.parentWindow) [parent addChildWindow:window ordered:NSWindowAbove];
}

void NativeAppKitWindow::placeContentMoveCorner() {
    auto* client = impl_->window.contentView;
    auto*& corner = impl_->moveCorner;
    const auto flipped = [client isFlipped];
    if (!corner) {
        corner = [ProducerWindowMoveCorner new];
        corner.autoresizingMask = NSViewMinXMargin | (flipped ? NSViewMinYMargin : NSViewMaxYMargin);
    }
    if (client.subviews.lastObject != corner) {
        [corner removeFromSuperviewWithoutNeedingDisplay];
        [client addSubview:corner positioned:NSWindowAbove relativeTo:nil];
    }
    const auto bounds = client.bounds;
    corner.frame = NSMakeRect(NSMaxX(bounds) - 10, flipped ? NSMaxY(bounds) - 10 : NSMinY(bounds), 10, 10);
}

void NativeAppKitWindow::focus() {
    if (impl_->hostedWindow) wh_window_request_focus(impl_->hostedWindow.get());
    else [impl_->window makeKeyAndOrderFront:nil];
}

NativeAppKitWindow::FocusReturn NativeAppKitWindow::captureFocus() const {
    auto* window = impl_->window;
    if (!window.isKeyWindow) return {};
    auto* responder = window.firstResponder;
    NSRange selection{NSNotFound, 0};
    if ([responder isKindOfClass:NSTextView.class] && static_cast<NSTextView*>(responder).isFieldEditor) {
        auto* fieldEditor = static_cast<NSTextView*>(responder);
        auto delegate = fieldEditor.delegate;
        if (![delegate isKindOfClass:NSControl.class]) return {};
        responder = static_cast<NSControl*>(delegate);
        selection = fieldEditor.selectedRange;
    }
    if (![responder isKindOfClass:NSView.class]) return {};
    const auto references = std::shared_ptr<NSPointerArray>([[NSPointerArray weakObjectsPointerArray] retain],
        [](NSPointerArray* array) { [array release]; });
    [references.get() addPointer:responder];
    [references.get() addPointer:window];
    return [references, selection](FocusActivation activation) {
        auto* target = static_cast<NSView*>([references.get() pointerAtIndex:0]);
        auto* owner = static_cast<NSWindow*>([references.get() pointerAtIndex:1]);
        if (!owner || target.window != owner || !viewIsShowing(target) || viewBlockedByModal(target)) return false;
        auto* field = [target isKindOfClass:NSControl.class] ? static_cast<NSControl*>(target) : nil;
        if (field && !field.isEnabled) return false;
        if (activation == FocusActivation::activateWindow) [owner makeKeyAndOrderFront:nil];
        if (!owner.isKeyWindow) return false;
        auto* current = owner.firstResponder;
        if (current == target || (field && current == field.currentEditor)) return true;
        if (activation == FocusActivation::preserveKeyWindow && current != owner && current != owner.contentView)
            return false;
        if (![owner makeFirstResponder:target]) return false;
        auto* text = field.currentEditor;
        if (selection.location != NSNotFound && NSMaxRange(selection) <= text.string.length)
            [text setSelectedRange:selection];
        return true;
    };
}

void NativeAppKitWindow::activate(void* responder) {
    focus();
    [impl_->window makeFirstResponder:static_cast<NSView*>(responder)];
}

void NativeAppKitWindow::prepareToClose() {
    auto* window = impl_->window;
    window.delegate = nil;
    if (!impl_->hostedWindow) [window.parentWindow removeChildWindow:window];
}

bool NativeAppKitWindow::isVisible() const { return impl_->window.isVisible; }
bool NativeAppKitWindow::isFullScreen() const { return (impl_->window.styleMask & NSWindowStyleMaskFullScreen) != 0; }
void NativeAppKitWindow::toggleFullScreen() { [impl_->window toggleFullScreen:nil]; }

sequence::Rect NativeAppKitWindow::contentBounds() const {
    auto* window = impl_->window;
    return toDesktop([window contentRectForFrameRect:window.frame]);
}

sequence::Rect NativeAppKitWindow::normalContentBounds() const {
    return isFullScreen() ? toDesktop(impl_->delegate->normalContentRect) : contentBounds();
}

void NativeAppKitWindow::setContentBounds(sequence::Rect bounds) {
    auto* window = impl_->window;
    auto rect = fromDesktop(bounds);
    rect.size.width = std::clamp(rect.size.width, window.contentMinSize.width, window.contentMaxSize.width);
    const auto top = NSMaxY(rect);
    rect.size.height = std::clamp(rect.size.height, window.contentMinSize.height, window.contentMaxSize.height);
    rect.origin.y = top - rect.size.height;
    [window setFrame:[window frameRectForContentRect:rect] display:YES];
}

void NativeAppKitWindow::setContentLimits(sequence::Point minimum, sequence::Point maximum) {
    impl_->window.contentMinSize = NSMakeSize(minimum.x, minimum.y);
    impl_->window.contentMaxSize = NSMakeSize(maximum.x, maximum.y);
}

void NativeAppKitWindow::setKeyWindowChangedCallback(std::function<void(bool)> callback) {
    impl_->delegate->keyChanged = std::move(callback);
}

void NativeAppKitWindow::setKeyAction(std::function<bool(KeyAction)> action) {
    if ([impl_->window isKindOfClass:ProducerStandardWindow.class])
        static_cast<ProducerStandardWindow*>(impl_->window)->keyAction = std::move(action);
}

std::optional<NativeAppKitWindow::Status> NativeAppKitWindow::status(void* contentView) {
    auto* window = static_cast<NSView*>(contentView).window;
    if (!window) return std::nullopt;
    return Status{toDesktop(window.frame), (window.styleMask & NSWindowStyleMaskFullScreen) != 0,
                  window.isMiniaturized == YES, window.isKeyWindow == YES};
}

sequence::Rect NativeAppKitWindow::visibleScreenBounds(void* view) {
    auto* screen = static_cast<NSView*>(view).window.screen;
    if (!screen) screen = NSScreen.mainScreen;
    return screen ? toDesktop(screen.visibleFrame) : sequence::Rect{};
}

sequence::Rect NativeAppKitWindow::visibleScreenBoundsAt(sequence::Point point) {
    const auto location = NSMakePoint(point.x, desktopTop() - point.y);
    NSScreen* nearest = nil;
    CGFloat minimumDistance = 0;
    for (NSScreen* screen in NSScreen.screens) {
        const auto frame = screen.frame;
        if (NSMouseInRect(location, frame, NO)) return toDesktop(screen.visibleFrame);
        const auto distance = std::hypot(location.x - NSMidX(frame), location.y - NSMidY(frame));
        if (!nearest || distance <= minimumDistance) {
            minimumDistance = distance;
            nearest = screen;
        }
    }
    return nearest ? toDesktop(nearest.visibleFrame) : sequence::Rect{};
}

sequence::Rect NativeAppKitWindow::visibleScreenBoundsFor(sequence::Rect bounds) {
    const auto requested = fromDesktop(bounds);
    NSScreen* bestMatch = nil;
    CGFloat maximumOverlap = -1;
    for (NSScreen* screen in NSScreen.screens) {
        const auto overlap = NSIntersectionRect(screen.frame, requested);
        const auto area = NSWidth(overlap) * NSHeight(overlap);
        if (area >= maximumOverlap) {
            maximumOverlap = area;
            bestMatch = screen;
        }
    }
    return bestMatch ? toDesktop(bestMatch.visibleFrame) : sequence::Rect{};
}

sequence::Rect NativeAppKitWindow::centredContentBounds(void* anchor, sequence::Point size) {
    auto* window = static_cast<NSView*>(anchor).window;
    if (!window) return {};
    const auto content = [window contentRectForFrameRect:window.frame];
    auto result = NSMakeRect(std::round(NSMidX(content) - size.x / 2), std::round(NSMidY(content) - size.y / 2),
        size.x, size.y);
    auto* screen = window.screen;
    if (!screen) screen = NSScreen.mainScreen;
    if (screen) {
        const auto visible = NSInsetRect(screen.visibleFrame, 12, 12);
        result.origin.x = std::clamp(result.origin.x, NSMinX(visible), std::max(NSMinX(visible), NSMaxX(visible) - result.size.width));
        result.origin.y = std::clamp(result.origin.y, NSMinY(visible), std::max(NSMinY(visible), NSMaxY(visible) - result.size.height));
    }
    return toDesktop(result);
}

bool NativeAppKitWindow::hasKeyWindow(void* contentView) {
    return static_cast<NSView*>(contentView).window.isKeyWindow;
}

sequence::Point NativeAppKitWindow::pointerScreenPosition() {
    const auto pointer = NSEvent.mouseLocation;
    return {static_cast<float>(pointer.x), static_cast<float>(desktopTop() - pointer.y)};
}

sequence::Point NativeAppKitWindow::viewPointFromScreen(void* view, sequence::Point screen) {
    auto* anchor = static_cast<NSView*>(view);
    const auto point = [anchor.window convertPointFromScreen:NSMakePoint(screen.x, desktopTop() - screen.y)];
    const auto local = [anchor convertPoint:point fromView:nil];
    return {static_cast<float>(local.x), static_cast<float>(local.y)};
}

sequence::Rect NativeAppKitWindow::viewBoundsOnScreen(void* view, sequence::Rect bounds) {
    auto* anchor = static_cast<NSView*>(view);
    if (!anchor.window || bounds.empty()) return {};
    const auto local = NSMakeRect(bounds.x, bounds.y, bounds.width, bounds.height);
    return toDesktop([anchor.window convertRectToScreen:[anchor convertRect:local toView:nil]]);
}

sequence::Rect NativeAppKitWindow::viewBoundsFromTopLeft(void* view, sequence::Rect bounds) {
    auto* anchor = static_cast<NSView*>(view);
    const auto area = anchor.bounds;
    const auto x = NSMinX(area) + bounds.x;
    const auto y = anchor.isFlipped ? NSMinY(area) + bounds.y : NSMaxY(area) - bounds.bottom();
    return {static_cast<float>(x), static_cast<float>(y), bounds.width, bounds.height};
}

bool NativeAppKitWindow::viewIsShowing(void* view) {
    auto* anchor = static_cast<NSView*>(view);
    return anchor.window.isVisible && !anchor.hiddenOrHasHiddenAncestor;
}

bool NativeAppKitWindow::viewBlockedByModal(void* view) {
    auto* window = static_cast<NSView*>(view).window;
    if (!window || window.attachedSheet) return true;
    auto* modal = NSApp.modalWindow;
    return modal && modal != window;
}

bool NativeAppKitWindow::viewHasKeyboardFocus(void* view) {
    auto* anchor = static_cast<NSView*>(view);
    return anchor && anchor.window.firstResponder == anchor;
}

void NativeAppKitWindow::connectKeyViews(std::span<void* const> views) {
    for (std::size_t index = 0; index < views.size(); ++index)
        static_cast<NSView*>(views[index]).nextKeyView = static_cast<NSView*>(views[(index + 1) % views.size()]);
}

void NativeAppKitWindow::focusSiblingView(void* view, bool backwards) {
    auto* anchor = static_cast<NSView*>(view);
    auto* window = anchor.window;
    if (!window) return;
    const auto sibling = [backwards](NSView* candidate) {
        return backwards ? candidate.previousKeyView : candidate.nextKeyView;
    };
    for (auto* next = sibling(anchor); next && next != anchor; next = sibling(next))
        if (next.window == window && !next.hiddenOrHasHiddenAncestor && next.acceptsFirstResponder
            && [window makeFirstResponder:next]) return;
}

bool NativeAppKitWindow::screenPointHitsView(void* view, sequence::Point screen) {
    if (!viewIsShowing(view)) return false;
    auto* anchor = static_cast<NSView*>(view);
    const auto cocoa = NSMakePoint(screen.x, desktopTop() - screen.y);
    if ([NSWindow windowNumberAtPoint:cocoa belowWindowWithWindowNumber:0] != anchor.window.windowNumber) return false;
    const auto local = [anchor convertPoint:[anchor.window convertPointFromScreen:cocoa] fromView:nil];
    return NSMouseInRect(local, anchor.bounds, anchor.flipped);
}

std::optional<sequence::Rect> NativeAppKitWindow::markedTextBounds(void* contentView) {
    auto* responder = static_cast<NSView*>(contentView).window.firstResponder;
    if (![responder conformsToProtocol:@protocol(NSTextInputClient)]) return std::nullopt;
    auto client = static_cast<id<NSTextInputClient>>(responder);
    if (![client hasMarkedText]) return std::nullopt;
    const auto bounds = [client firstRectForCharacterRange:[client markedRange] actualRange:nullptr];
    return NSIsEmptyRect(bounds) ? std::nullopt : std::optional(toDesktop(bounds));
}

bool NativeAppKitWindow::toggleFullScreen(void* contentView) {
    if (auto* window = static_cast<NSView*>(contentView).window) {
        [window toggleFullScreen:nil];
        return true;
    }
    return false;
}

std::optional<NativeAppKitWindow::KeyAction> NativeAppKitWindow::actionForKey(KeyStroke key) {
    if (key == KeyStroke{NSF1FunctionKey, false, false, false, false}) return KeyAction::contextHelp;
    if (key == KeyStroke{u'e', false, false, false, true} || key == KeyStroke{u'E', false, false, false, true})
        return KeyAction::editMenu;
    if (key == KeyStroke{u'\t', false, true, false, false}) return KeyAction::nextDocument;
    return std::nullopt;
}

void NativeAppKitWindow::playAlertSound() { NSBeep(); }

bool NativeAppKitWindow::snapshot(void* contentView, const char* path) {
    @autoreleasepool {
        auto* view = static_cast<NSView*>(contentView).window.contentView;
        auto* destination = [NSString stringWithUTF8String:path];
        if (!view || !destination) return false;
        auto* url = [NSURL fileURLWithPath:destination];
        if (![NSFileManager.defaultManager createDirectoryAtURL:url.URLByDeletingLastPathComponent
                                  withIntermediateDirectories:YES attributes:nil error:nullptr]) return false;
        auto* bitmap = captureView(view, view.bounds);
        if (!bitmap) return false;
        auto* data = [bitmap representationUsingType:NSBitmapImageFileTypePNG properties:@{}];
        return [data writeToURL:url options:NSDataWritingAtomic error:nullptr];
    }
}

CGImageRef NativeAppKitWindow::copyContentRegion(void* contentView, sequence::Rect area) {
    @autoreleasepool {
        auto* anchor = static_cast<NSView*>(contentView);
        auto* view = anchor.window.contentView;
        if (!view || area.empty()) return nullptr;
        const auto region = [anchor convertRect:NSMakeRect(area.x, area.y, area.width, area.height) toView:view];
        const auto image = captureView(view, region).CGImage;
        return image ? CGImageRetain(image) : nullptr;
    }
}

} // namespace desktop
