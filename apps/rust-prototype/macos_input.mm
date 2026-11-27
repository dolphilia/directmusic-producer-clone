#include "bridge.h"

#import <AppKit/AppKit.h>
#import <AVFoundation/AVFoundation.h>

bool prototype_system_prefers_japanese(void) {
    @autoreleasepool {
        return [[NSLocale preferredLanguages].firstObject hasPrefix:@"ja"];
    }
}

void prototype_deactivate_ime(void* nativeView) {
    @autoreleasepool {
        NSView* view = (__bridge NSView*) nativeView;
        NSTextInputContext* context = view.inputContext;
        [context discardMarkedText];
        [context deactivate];
    }
}

void prototype_route_quit_to_window(void* nativeView) {
    NSView* view = (__bridge NSView*) nativeView;
    if (!view.window) return;
    for (NSMenuItem* item in NSApp.mainMenu.itemArray.firstObject.submenu.itemArray) {
        if (item.action == @selector(terminate:)) {
            item.target = view.window;
            item.action = @selector(performClose:);
            return;
        }
    }
}

void prototype_attach_palette(void* ownerView, void* paletteView) {
    NSView* owner = (__bridge NSView*) ownerView;
    NSView* palette = (__bridge NSView*) paletteView;
    if (owner.window && palette.window) {
        [owner.window addChildWindow:palette.window ordered:NSWindowAbove];
    }
}

void prototype_detach_palette(void* paletteView) {
    NSView* palette = (__bridge NSView*) paletteView;
    NSWindow* window = palette.window;
    [window.parentWindow removeChildWindow:window];
}

PrototypeMicrophoneAccess prototype_request_microphone_access() {
    @autoreleasepool {
        auto status = [AVCaptureDevice authorizationStatusForMediaType:AVMediaTypeAudio];
        if (status == AVAuthorizationStatusNotDetermined) {
            if (NSApp == nil) {
                NSApplication* app = [NSApplication sharedApplication];
                [app setActivationPolicy:NSApplicationActivationPolicyAccessory];
                [app finishLaunching];
            }
            auto response = dispatch_semaphore_create(0);
            [AVCaptureDevice requestAccessForMediaType:AVMediaTypeAudio
                                  completionHandler:^(__unused BOOL granted) {
                dispatch_semaphore_signal(response);
            }];
            NSDate* deadline = [NSDate dateWithTimeIntervalSinceNow:15.0];
            while (dispatch_semaphore_wait(response, DISPATCH_TIME_NOW) != 0) {
                if (deadline.timeIntervalSinceNow <= 0) return PROTOTYPE_MICROPHONE_PENDING;
                [[NSRunLoop currentRunLoop] runUntilDate:[NSDate dateWithTimeIntervalSinceNow:0.05]];
            }
            status = [AVCaptureDevice authorizationStatusForMediaType:AVMediaTypeAudio];
        }
        if (status == AVAuthorizationStatusAuthorized) return PROTOTYPE_MICROPHONE_AUTHORIZED;
        if (status == AVAuthorizationStatusRestricted) return PROTOTYPE_MICROPHONE_RESTRICTED;
        if (status == AVAuthorizationStatusDenied) return PROTOTYPE_MICROPHONE_DENIED;
        return PROTOTYPE_MICROPHONE_PENDING;
    }
}
