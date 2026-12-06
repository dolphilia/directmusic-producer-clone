#import <AppKit/AppKit.h>
#include <mach/mach_time.h>

#include "AppKitApplication.h"
#include <cstdio>
#include <cstdlib>
#include <utility>

@interface ProducerApplicationDelegate : NSObject <NSApplicationDelegate> {
@public
    std::function<void()> launch;
    std::function<void()> requestQuit;
}
@end

@implementation ProducerApplicationDelegate
- (void)applicationDidFinishLaunching:(NSNotification*)notification {
    launch();
}

- (NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication*)sender {
    requestQuit();
    return NSTerminateCancel;
}
@end

namespace desktop {

int runAppKitApplication(std::function<void()> launch, std::function<void()> requestQuit,
                         std::function<int()> shutdown) {
    @autoreleasepool {
        auto* application = [NSApplication sharedApplication];
        [application setActivationPolicy:NSApplicationActivationPolicyRegular];
        auto* delegate = [[ProducerApplicationDelegate alloc] init];
        delegate->launch = std::move(launch);
        delegate->requestQuit = std::move(requestQuit);
        application.delegate = delegate;
        id inputProfile = nil;
        if (std::getenv("PRODUCER_NATIVE_SEQUENCE_PROFILE")) {
            inputProfile = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskLeftMouseUp | NSEventMaskScrollWheel
                handler:^NSEvent*(NSEvent* event) {
                    const auto received = mach_absolute_time();
                    std::fprintf(stderr, "AppKit input kind=%s received=%llu window=%ld\n",
                        event.type == NSEventTypeScrollWheel ? "scroll" : "release",
                        static_cast<unsigned long long>(received), static_cast<long>(event.windowNumber));
                    return event;
                }];
        }
        [application run];
        if (inputProfile) [NSEvent removeMonitor:inputProfile];
        application.delegate = nil;
        [delegate release];
        return shutdown();
    }
}

void stopAppKitApplication() {
    dispatch_async(dispatch_get_main_queue(), ^{
        [NSApp stop:nil];
        NSEvent* wake = [NSEvent otherEventWithType:NSEventTypeApplicationDefined
                                         location:NSZeroPoint modifierFlags:0 timestamp:0
                                     windowNumber:0 context:nil subtype:0 data1:0 data2:0];
        [NSApp postEvent:wake atStart:YES];
    });
}

bool optionKeyIsDown() {
    return (NSEvent.modifierFlags & NSEventModifierFlagOption) != 0;
}

} // namespace desktop
