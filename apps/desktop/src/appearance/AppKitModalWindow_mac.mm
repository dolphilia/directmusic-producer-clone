#import <AppKit/AppKit.h>

#include "AppKitModalWindow.h"

#include <cmath>
#include <utility>

namespace {
void invalidateViews(NSView* view) {
    [view setNeedsDisplay:YES];
    for (NSView* child in view.subviews)
        invalidateViews(child);
}
}

@interface ProducerModalPanel : NSPanel <NSWindowDelegate> {
@public
    std::function<void()> requestClose;
}
@end

@implementation ProducerModalPanel
- (BOOL)canBecomeKeyWindow { return YES; }
- (BOOL)canBecomeMainWindow { return NO; }
- (BOOL)windowShouldClose:(NSWindow*)sender {
    (void)sender;
    if (requestClose) requestClose();
    return NO;
}
- (void)windowDidChangeBackingProperties:(NSNotification*)notification {
    (void)notification;
    invalidateViews(self.contentView);
}
@end

namespace desktop {

struct AppKitModalWindow::Session : std::enable_shared_from_this<Session> {
    Session(NSView* anchor, const char* title, int width, int height,
            AppKitModalCaption caption, std::optional<sequence::Rect> placement,
            std::function<void()> onDetach, std::function<void(int)> onComplete)
        : owner([anchor.window retain]), customCaption(caption == AppKitModalCaption::custom),
          detach(std::move(onDetach)), complete(std::move(onComplete)) {
        const auto parent = [owner convertRectToScreen:[anchor convertRect:anchor.bounds toView:nil]];
        const auto x = std::floor(NSMidX(parent)) - width / 2;
        const auto y = std::ceil(NSMidY(parent)) + height / 2 - height;
        const auto frame = placement ? NSMakeRect(placement->x,
            NSMaxY(NSScreen.screens.firstObject.frame) - placement->y - placement->height,
            placement->width, placement->height) : NSMakeRect(x, y, width, height);
        const auto style = caption != AppKitModalCaption::system ? NSWindowStyleMaskBorderless
            : NSWindowStyleMaskTitled | NSWindowStyleMaskClosable;
        panel = [[ProducerModalPanel alloc] initWithContentRect:frame styleMask:style backing:NSBackingStoreBuffered defer:NO];
        panel->requestClose = [this] { finish(0); };
        panel.delegate = panel;
        panel.title = [NSString stringWithUTF8String:title];
        panel.releasedWhenClosed = NO;
        panel.excludedFromWindowsMenu = YES;
        panel.restorable = NO;
        panel.hasShadow = caption != AppKitModalCaption::clientDrawn;
        panel.hidesOnDeactivate = NO;
        panel.collectionBehavior = NSWindowCollectionBehaviorFullScreenAuxiliary;
        panel.colorSpace = NSColorSpace.sRGBColorSpace;
        panel.contentView.appearance = [NSAppearance appearanceNamed:NSAppearanceNameAqua];
        panel.contentView.wantsLayer = YES;
        anchorView = [[NSView alloc] initWithFrame:panel.contentView.bounds];
        anchorView.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
        [panel.contentView addSubview:anchorView];
        [anchorView release];
    }

    ~Session() {
        cleanup();
        panel.delegate = nil;
        [panel release];
        [owner release];
    }

    void present() {
        if (ending) return;
        [owner addChildWindow:panel ordered:NSWindowAbove];
        [panel makeKeyAndOrderFront:nil];
        ownerClosing = [[NSNotificationCenter defaultCenter] addObserverForName:NSWindowWillCloseNotification
            object:owner queue:nil usingBlock:^(NSNotification*) { finish(0); }];
        // Only the caption can move the custom dialog. Input controls keep their own mouse handling.
        if (customCaption) dragMonitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskLeftMouseDown
            handler:^NSEvent*(NSEvent* event) {
                if (event.window != panel || (event.modifierFlags & NSEventModifierFlagControl)) return event;
                const auto point = [panel.contentView convertPoint:event.locationInWindow fromView:nil];
                const auto caption = NSInsetRect(NSMakeRect(0, NSHeight(panel.contentView.bounds) - 36,
                    NSWidth(panel.contentView.bounds), 36), 4, 0);
                if (!NSPointInRect(point, caption)) return event;
                [panel performWindowDragWithEvent:event];
                return nil;
            }];
        modal = [NSApp beginModalSessionForWindow:panel];
        const std::weak_ptr<Session> weak = shared_from_this();
        inputMonitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown | NSEventMaskKeyUp
            | NSEventMaskLeftMouseDown | NSEventMaskLeftMouseUp | NSEventMaskLeftMouseDragged
            | NSEventMaskRightMouseDown | NSEventMaskRightMouseUp | NSEventMaskRightMouseDragged
            | NSEventMaskOtherMouseDown | NSEventMaskOtherMouseUp | NSEventMaskOtherMouseDragged | NSEventMaskScrollWheel
            handler:^NSEvent*(NSEvent* event) {
                if (const auto current = weak.lock(); current && !current->acceptsInput(event)) return nil;
                return event;
            }];
        // After presentation the application run loop delivers input to the panel and receives backing changes.
        if (const auto response = [NSApp runModalSession:modal]; response != NSModalResponseContinue)
            finish(response < 0 ? 0 : static_cast<int>(response));
    }

    bool acceptsInput(NSEvent* event) const {
        auto* target = event.window ? event.window : NSApp.keyWindow;
        if ([target isKindOfClass:NSPanel.class] && static_cast<NSPanel*>(target).worksWhenModal) return true;
        while (target) {
            if (target == panel) return true;
            target = target.sheetParent ? target.sheetParent : target.parentWindow;
        }
        return false;
    }

    void finish(int response) {
        if (ending) return;
        ending = true;
        if (panel.attachedSheet) [panel endSheet:panel.attachedSheet returnCode:NSModalResponseCancel];
        const std::weak_ptr<Session> weak = shared_from_this();
        dispatch_async(dispatch_get_main_queue(), ^{
            if (const auto current = weak.lock()) {
                current->cleanup();
                if (auto callback = std::exchange(current->complete, {})) callback(response);
            }
        });
    }

    void cleanup() {
        if (inputMonitor) [NSEvent removeMonitor:std::exchange(inputMonitor, nil)];
        if (modal) [NSApp endModalSession:std::exchange(modal, nullptr)];
        if (dragMonitor) [NSEvent removeMonitor:std::exchange(dragMonitor, nil)];
        if (ownerClosing) [[NSNotificationCenter defaultCenter] removeObserver:std::exchange(ownerClosing, nil)];
        if (auto releaseContent = std::exchange(detach, {})) releaseContent();
        if (panel.parentWindow == owner) {
            [owner removeChildWindow:panel];
            if (NSApp.active && owner.visible) [owner makeKeyWindow];
        }
        [panel orderOut:nil];
    }

    NSWindow* owner;
    ProducerModalPanel* panel;
    NSView* anchorView;
    bool customCaption;
    id dragMonitor = nil;
    id inputMonitor = nil;
    id ownerClosing = nil;
    NSModalSession modal = nullptr;
    bool ending = false;
    std::function<void()> detach;
    std::function<void(int)> complete;
};

AppKitModalWindow::AppKitModalWindow() = default;

AppKitModalWindow::~AppKitModalWindow() { close(); }

bool AppKitModalWindow::show(void* ownerView, const char* title, int width, int height,
        std::function<bool(void*)> attach, std::function<void()> detach, std::function<void(int)> complete,
        AppKitModalCaption caption, std::optional<sequence::Rect> screenContentBounds, bool allowsModalOwner) {
    auto* anchor = static_cast<NSView*>(ownerView);
    auto* modal = NSApp.modalWindow;
    if (!anchor.window || (modal && (!allowsModalOwner || modal != anchor.window)) || anchor.window.attachedSheet || active())
        return false;
    auto next = std::make_shared<Session>(anchor, title, width, height, caption, screenContentBounds,
        std::move(detach), std::move(complete));
    if (!attach(next->anchorView)) return false;
    auto* responder = next->panel.firstResponder;
    if ([responder isKindOfClass:[NSView class]]) next->panel.initialFirstResponder = static_cast<NSView*>(responder);
    session_ = next;
    const std::weak_ptr<Session> session(next);
    dispatch_async(dispatch_get_main_queue(), ^{ if (const auto current = session.lock()) current->present(); });
    return true;
}

void AppKitModalWindow::finish(int result) { if (session_) session_->finish(result); }
void AppKitModalWindow::close() {
    if (const auto current = std::exchange(session_, {})) {
        current->complete = {};
        current->finish(0);
        current->cleanup();
    }
}
bool AppKitModalWindow::active() const { return session_ && !session_->ending; }
bool AppKitModalWindow::visible() const { return session_ && session_->panel.visible; }

sequence::Rect AppKitModalWindow::screenBounds() const {
    if (!session_) return {};
    const auto frame = session_->panel.frame;
    const auto desktop = NSScreen.screens.firstObject.frame;
    return {static_cast<float>(NSMinX(frame)), static_cast<float>(NSMaxY(desktop) - NSMaxY(frame)),
        static_cast<float>(NSWidth(frame)), static_cast<float>(NSHeight(frame))};
}

void AppKitModalWindow::showInformation(const char* title, const char* message, std::function<void()> closed) {
    if (!visible() || session_->panel.attachedSheet) return;
    auto* alert = [[NSAlert new] autorelease];
    alert.messageText = [NSString stringWithUTF8String:title];
    alert.informativeText = [NSString stringWithUTF8String:message];
    [alert addButtonWithTitle:@"OK"];
    const std::weak_ptr<Session> session(session_);
    [alert beginSheetModalForWindow:session_->panel completionHandler:^(NSModalResponse) {
        if (const auto current = session.lock(); current && !current->ending && closed) closed();
    }];
}

}
