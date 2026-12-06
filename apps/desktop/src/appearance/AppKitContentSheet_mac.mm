#import <AppKit/AppKit.h>

#include "AppKitContentSheet.h"

@interface ProducerContentSheetAnchor : NSView
@end

@implementation ProducerContentSheetAnchor
- (BOOL)acceptsFirstResponder { return YES; }
@end

namespace desktop {

struct AppKitSheetWindow::Session {
    Session(NSWindow* parent, std::function<void()> onDetach, std::function<void(bool)> onComplete)
        : owner([parent retain]), detach(std::move(onDetach)), complete(std::move(onComplete)) {}

    ~Session() {
        if (detach) detach();
        if (presented && !ending && sheet.sheetParent == owner) [owner endSheet:sheet returnCode:NSModalResponseCancel];
        [sheet release];
        [owner release];
    }

    bool prepare(const char* title, int width, int height, bool focusContent, const std::function<bool(void*)>& attach) {
        sheet = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, width, height) styleMask:NSWindowStyleMaskTitled
            backing:NSBackingStoreBuffered defer:NO];
        sheet.releasedWhenClosed = NO;
        sheet.title = [NSString stringWithUTF8String:title];
        auto* anchor = [[[ProducerContentSheetAnchor alloc] initWithFrame:sheet.contentView.bounds] autorelease];
        anchor.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
        [sheet.contentView addSubview:anchor];
        if (!attach(anchor)) return false;
        if (focusContent) {
            auto* responder = sheet.firstResponder;
            if ([responder isKindOfClass:[NSView class]]) sheet.initialFirstResponder = static_cast<NSView*>(responder);
        } else {
            sheet.initialFirstResponder = anchor;
            [sheet makeFirstResponder:anchor];
        }
        return true;
    }

    void finished(NSModalResponse result) {
        presented = false;
        if (auto close = std::exchange(detach, {})) close();
        [std::exchange(sheet, nil) release];
        [std::exchange(owner, nil) release];
        if (auto callback = std::exchange(complete, {})) callback(result == NSModalResponseOK);
    }

    NSWindow* owner;
    NSWindow* sheet = nil;
    bool presented = false;
    bool ending = false;
    std::function<void()> detach;
    std::function<void(bool)> complete;
};

AppKitSheetWindow::AppKitSheetWindow() = default;
AppKitSheetWindow::~AppKitSheetWindow() = default;

bool AppKitSheetWindow::show(void* ownerView, const char* title, int width, int height, bool focusContent,
                            std::function<bool(void*)> attach, std::function<void()> detach, std::function<void(bool)> complete) {
    auto* owner = static_cast<NSView*>(ownerView).window;
    if (!owner || owner.attachedSheet || active()) return false;
    auto session = std::make_shared<Session>(owner, std::move(detach), std::move(complete));
    if (!session->prepare(title, width, height, focusContent, attach)) return false;

    session_ = session;
    const std::weak_ptr<Session> weak(session);
    session->presented = true;
    [owner beginSheet:session->sheet completionHandler:^(NSModalResponse result) {
        dispatch_async(dispatch_get_main_queue(), ^{
            if (const auto current = weak.lock()) current->finished(result);
        });
    }];
    return true;
}

bool AppKitSheetWindow::active() const { return session_ && session_->presented; }
bool AppKitSheetWindow::acceptsInput() const { return active() && !session_->ending; }

void AppKitSheetWindow::finish(bool accepted) {
    if (!acceptsInput()) return;
    session_->ending = true;
    [session_->owner endSheet:session_->sheet returnCode:accepted ? NSModalResponseOK : NSModalResponseCancel];
}

}
