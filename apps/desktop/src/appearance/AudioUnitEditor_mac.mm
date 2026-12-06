#import <AppKit/AppKit.h>
#import <AudioUnit/AUCocoaUIView.h>
#import <AudioUnit/AudioUnit.h>
#import <CoreAudioKit/AUViewController.h>

#include "AudioUnitEditor.h"

#include <juce_audio_processors_headless/juce_audio_processors_headless.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <utility>
#include <vector>

@interface ProducerAudioUnitWindowDelegate : NSObject <NSWindowDelegate> {
@public
    std::function<void()> close;
}
- (void)audioUnitViewResized:(NSNotification*)notification;
@end

@implementation ProducerAudioUnitWindowDelegate

- (BOOL)windowShouldClose:(NSWindow*)window {
    [window.parentWindow removeChildWindow:window];
    [window orderOut:nil];
    [NSNotificationCenter.defaultCenter removeObserver:self];
    window.contentViewController = nil;
    window.contentView = nil;
    if (close) close();
    return NO;
}

- (void)audioUnitViewResized:(NSNotification*)notification {
    NSView* view = notification.object;
    NSWindow* window = view.window;
    if (window == nil) return;
    const auto size = view.frame.size;
    const auto contentSize = [window contentRectForFrameRect:window.frame].size;
    if (std::isfinite(size.width) && std::isfinite(size.height) &&
        size.width > 0 && size.height > 0 && !NSEqualSizes(size, contentSize))
        [window setContentSize:size];
}

@end

namespace desktop {
namespace {

AudioUnit audioUnit(juce::AudioPluginInstance& instance) {
    if (auto* client = instance.getAudioUnitClient()) return client->getAudioUnitHandle();
    return nullptr;
}

NSSize contentSize(NSSize proposed, NSSize alternative) {
    const auto valid = [](NSSize size) {
        return std::isfinite(size.width) && std::isfinite(size.height) && size.width > 0 && size.height > 0;
    };
    if (valid(proposed)) return proposed;
    return valid(alternative) ? alternative : NSMakeSize(100, 100);
}

void watchContent(NSWindow* window, ProducerAudioUnitWindowDelegate* delegate) {
    auto* view = window.contentView;
    view.postsFrameChangedNotifications = YES;
    [NSNotificationCenter.defaultCenter addObserver:delegate selector:@selector(audioUnitViewResized:)
                                               name:NSViewFrameDidChangeNotification object:view];
}

struct PendingController {
    NSWindow* window;
    std::function<void()> unavailable;
};

using ViewControllerCallback = void (^)(AUViewControllerBase*);

bool canRequestViewController(AudioUnit unit) {
    UInt32 size = 0;
    Boolean writable = false;
    return AudioUnitGetPropertyInfo(unit, kAudioUnitProperty_RequestViewController,
        kAudioUnitScope_Global, 0, &size, &writable) == noErr && size == sizeof(ViewControllerCallback) && writable;
}

bool requestViewController(AudioUnit unit, std::weak_ptr<PendingController> pending) {
    ViewControllerCallback reply = ^(AUViewControllerBase* controller) {
        dispatch_async(dispatch_get_main_queue(), ^{
            const auto state = pending.lock();
            if (!state || state->window == nil) return;
            auto* window = std::exchange(state->window, nil);
            auto* view = controller.view;
            if (view == nil) {
                [window orderOut:nil];
                if (state->unavailable) state->unavailable();
                return;
            }
            const auto size = contentSize(controller.preferredContentSize, view.frame.size);
            window.contentViewController = controller;
            [window setContentSize:size];
            watchContent(window, static_cast<ProducerAudioUnitWindowDelegate*>(window.delegate));
        });
        // The completion supplies a borrowed controller. The dispatch block retains it.
    };
    return AudioUnitSetProperty(unit, kAudioUnitProperty_RequestViewController,
        kAudioUnitScope_Global, 0, &reply, sizeof(reply)) == noErr;
}

NSView* pendingContent(NSSize size) {
    auto* view = [[[NSView alloc] initWithFrame:NSMakeRect(0, 0, size.width, size.height)] autorelease];
    auto* progress = [[[NSProgressIndicator alloc] initWithFrame:NSMakeRect(
        (size.width - 24) / 2, (size.height - 24) / 2, 24, 24)] autorelease];
    progress.style = NSProgressIndicatorStyleSpinning;
    [view addSubview:progress];
    [progress startAnimation:nil];
    return view;
}

// An AU may advertise several Cocoa factory classes. Try them in the supplied order.
NSView* makeCocoaView(AudioUnit unit) {
    constexpr auto property = kAudioUnitProperty_CocoaUI;
    constexpr auto scope = kAudioUnitScope_Global;
    constexpr auto maximumPropertySize = 64 * 1024;
    constexpr auto classOffset = offsetof(AudioUnitCocoaViewInfo, mCocoaAUViewClass);
    UInt32 size = 0;
    if (AudioUnitGetPropertyInfo(unit, property, scope, 0, &size, nullptr) != noErr ||
        size < sizeof(AudioUnitCocoaViewInfo) || size > maximumPropertySize)
        return nil;

    const auto capacity = size;
    std::vector<std::byte> storage(capacity);
    if (AudioUnitGetProperty(unit, property, scope, 0, storage.data(), &size) != noErr || size < classOffset)
        return nil;

    const auto* info = reinterpret_cast<const AudioUnitCocoaViewInfo*>(storage.data());
    const auto count = (std::min(size, capacity) - classOffset) / sizeof(CFStringRef);
    const auto* names = reinterpret_cast<const CFStringRef*>(storage.data() + classOffset);
    auto* bundle = info->mCocoaAUViewBundleLocation
        ? [NSBundle bundleWithURL:(NSURL*)info->mCocoaAUViewBundleLocation] : nil;
    NSView* view = nil;
    for (std::size_t index = 0; index < count; ++index) {
        if (names[index] == nullptr) continue;
        if (view == nil) {
            const auto viewClass = [bundle classNamed:(NSString*)names[index]];
            if ([viewClass conformsToProtocol:@protocol(AUCocoaUIBase)]) {
                id<AUCocoaUIBase> factory = [[[viewClass alloc] init] autorelease];
                view = [factory uiViewForAudioUnit:unit withSize:NSMakeSize(100, 100)];
            }
        }
        CFRelease(names[index]);
    }
    if (info->mCocoaAUViewBundleLocation) CFRelease(info->mCocoaAUViewBundleLocation);
    return view;
}

}

struct AudioUnitCocoaEditor::Impl {
    NSWindow* window = nil;
    ProducerAudioUnitWindowDelegate* delegate = nil;
    std::shared_ptr<PendingController> pending;
};

AudioUnitCocoaEditor::AudioUnitCocoaEditor() : impl_(std::make_unique<Impl>()) {}

std::unique_ptr<AudioUnitCocoaEditor> AudioUnitCocoaEditor::open(juce::AudioPluginInstance& instance,
                                                               void* ownerView, const std::string& title,
                                                               std::function<void()> close,
                                                               std::function<void()> unavailable) {
    @autoreleasepool {
        const auto unit = audioUnit(instance);
        if (!unit) return {};
        const bool requestController = canRequestViewController(unit);
        auto* view = requestController ? nil : makeCocoaView(unit);
        if (!requestController && ![view isKindOfClass:NSView.class]) return {};
        const auto size = view ? contentSize(view.frame.size, NSZeroSize) : NSMakeSize(240, 100);
        auto editor = std::unique_ptr<AudioUnitCocoaEditor>(new AudioUnitCocoaEditor());
        auto* host = static_cast<NSView*>(ownerView).window;
        const auto mask = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable;
        auto* window = [[NSWindow alloc] initWithContentRect:NSMakeRect(0, 0, size.width, size.height)
                                                  styleMask:mask backing:NSBackingStoreBuffered defer:NO];
        editor->impl_->window = window;
        window.releasedWhenClosed = NO;
        window.restorable = NO;
        window.tabbingMode = NSWindowTabbingModeDisallowed;
        window.excludedFromWindowsMenu = YES;
        window.collectionBehavior = NSWindowCollectionBehaviorFullScreenAuxiliary;
        window.title = [NSString stringWithUTF8String:title.c_str()];
        auto* delegate = [ProducerAudioUnitWindowDelegate new];
        editor->impl_->delegate = delegate;
        window.delegate = delegate;
        if (requestController) {
            editor->impl_->pending = std::make_shared<PendingController>(PendingController{window, std::move(unavailable)});
            if (requestViewController(unit, editor->impl_->pending)) window.contentView = pendingContent(size);
            else {
                editor->impl_->pending.reset();
                view = makeCocoaView(unit);
                if (![view isKindOfClass:NSView.class]) return {};
            }
        }
        if (view != nil) {
            window.contentView = view;
            [window setContentSize:contentSize(view.frame.size, size)];
            watchContent(window, delegate);
        }
        delegate->close = [pending = std::weak_ptr(editor->impl_->pending), close = std::move(close)] {
            if (const auto state = pending.lock()) state->window = nil;
            if (close) close();
        };
        if (host != nil) {
            const auto ownerFrame = host.frame;
            const auto frame = window.frame;
            [window setFrameOrigin:NSMakePoint(NSMidX(ownerFrame) - NSWidth(frame) / 2,
                                               NSMidY(ownerFrame) - NSHeight(frame) / 2)];
            [host addChildWindow:window ordered:NSWindowAbove];
        } else {
            [window center];
        }
        [window makeKeyAndOrderFront:nil];
        return editor;
    }
}

AudioUnitCocoaEditor::~AudioUnitCocoaEditor() {
    impl_->pending.reset();
    auto* window = impl_->window;
    [NSNotificationCenter.defaultCenter removeObserver:impl_->delegate];
    window.delegate = nil;
    [window.parentWindow removeChildWindow:window];
    [window close];
    [impl_->delegate release];
    [window release];
}

bool AudioUnitCocoaEditor::raiseIfVisible() const {
    auto* window = impl_->window;
    if (!window.visible) return false;
    [window makeKeyAndOrderFront:nil];
    return true;
}

}
