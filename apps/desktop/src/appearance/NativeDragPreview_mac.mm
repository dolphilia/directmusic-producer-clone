#import <AppKit/AppKit.h>
#import <QuartzCore/CAShapeLayer.h>

#include "NativeDragPreview.h"

#include <utility>

@interface ProducerDragPreviewHost : NSView
@end

@implementation ProducerDragPreviewHost
- (BOOL)isFlipped { return YES; }
- (NSView*)hitTest:(NSPoint)point { (void)point; return nil; }
@end

namespace desktop {
namespace {
NSRect localFrame(sequence::Rect bounds) {
    return NSMakeRect(bounds.x, bounds.y, bounds.width, bounds.height);
}

NSRect screenFrame(sequence::Rect bounds) {
    const auto top = NSMaxY(NSScreen.screens.firstObject.frame);
    return NSMakeRect(bounds.x, top - bounds.bottom(), bounds.width, bounds.height);
}
}

struct NativeDragPreview::Window {
    Window(std::function<void(sequence::Painter&)> paint, sequence::ViewOptions options)
        : view(std::move(paint), std::move(options)) {}

    void openPanel(NSWindow* parent, sequence::Rect bounds, CGImageRef image, float imageOpacity) {
        panel = [[NSPanel alloc] initWithContentRect:screenFrame(bounds)
                  styleMask:NSWindowStyleMaskBorderless | NSWindowStyleMaskNonactivatingPanel
                  backing:NSBackingStoreBuffered defer:NO];
        panel.releasedWhenClosed = NO;
        panel.opaque = NO;
        panel.backgroundColor = NSColor.clearColor;
        panel.hasShadow = NO;
        panel.ignoresMouseEvents = YES;
        panel.hidesOnDeactivate = YES;
        panel.animationBehavior = NSWindowAnimationBehaviorNone;
        if (image) {
            auto* picture = [[[NSView alloc] initWithFrame:panel.contentView.bounds] autorelease];
            picture.wantsLayer = YES;
            picture.layer.contents = (id)image;
            picture.layer.contentsGravity = kCAGravityResize;
            picture.alphaValue = imageOpacity;
            [panel.contentView addSubview:picture];
        }
        view.attach(panel.contentView, {0, 0, bounds.width, bounds.height});
        [parent addChildWindow:panel ordered:NSWindowAbove];
        [panel orderFront:nil];
    }

    void openEmbedded(NSView* parent, sequence::Rect viewport, sequence::Rect bounds, sequence::Rect occlusion) {
        clip = [[ProducerDragPreviewHost alloc] initWithFrame:localFrame(viewport)];
        clip.clipsToBounds = YES;
        clip.wantsLayer = YES;
        const auto hidden = occlusion.intersect({0, 0, viewport.width, viewport.height});
        if (!hidden.empty()) {
            auto* mask = [CAShapeLayer layer];
            mask.frame = clip.layer.bounds;
            mask.fillRule = kCAFillRuleEvenOdd;
            const auto path = CGPathCreateMutable();
            CGPathAddRect(path, nullptr, [clip convertRectToLayer:clip.bounds]);
            CGPathAddRect(path, nullptr, [clip convertRectToLayer:localFrame(hidden)]);
            mask.path = path;
            CGPathRelease(path);
            clip.layer.mask = mask;
        }
        imageHost = [[ProducerDragPreviewHost alloc] initWithFrame:localFrame(bounds)];
        [clip addSubview:imageHost];
        view.attach(imageHost, {0, 0, bounds.width, bounds.height});
        [parent addSubview:clip positioned:NSWindowAbove relativeTo:nil];
    }

    ~Window() {
        removeObservers();
        view.detach();
        [panel.parentWindow removeChildWindow:panel];
        [panel orderOut:nil];
        [panel release];
        [clip removeFromSuperview];
        [imageHost release];
        [clip release];
    }

    void observe(NSWindow* parent, std::function<void()> onCancel) {
        cancelled = std::move(onCancel);
        keyMonitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) {
                if (event.keyCode != 53) return event;
                auto callback = cancelled;
                if (callback) callback();
                return nil;
            }];
        auto* notifications = NSNotificationCenter.defaultCenter;
        resign = [notifications addObserverForName:NSApplicationDidResignActiveNotification object:NSApp
            queue:nil usingBlock:^(NSNotification*) {
                auto callback = cancelled;
                if (callback) callback();
            }];
        closing = [notifications addObserverForName:NSWindowWillCloseNotification object:parent
            queue:nil usingBlock:^(NSNotification*) {
                auto callback = cancelled;
                if (callback) callback();
            }];
    }

    void removeObservers() {
        if (keyMonitor) [NSEvent removeMonitor:std::exchange(keyMonitor, nil)];
        if (pointerMonitor) [NSEvent removeMonitor:std::exchange(pointerMonitor, nil)];
        if (resign) [NSNotificationCenter.defaultCenter removeObserver:std::exchange(resign, nil)];
        if (closing) [NSNotificationCenter.defaultCenter removeObserver:std::exchange(closing, nil)];
        cancelled = {};
    }

    NSPanel* panel = nil;
    NSView* clip = nil;
    NSView* imageHost = nil;
    sequence::View view;
    std::function<void()> cancelled;
    id keyMonitor = nil;
    id pointerMonitor = nil;
    id resign = nil;
    id closing = nil;
};

NativeDragPreview::NativeDragPreview() = default;
NativeDragPreview::~NativeDragPreview() = default;

bool NativeDragPreview::show(void* parentView, sequence::Rect bounds, std::function<void(sequence::Painter&)> paint,
                             sequence::ViewOptions options, std::function<void()> cancel, CGImageRef image, float imageOpacity) {
    auto* parent = [static_cast<NSView*>(parentView) window];
    if (!parent || bounds.empty()) return false;
    window_ = std::make_shared<Window>(std::move(paint), std::move(options));
    if (cancel) window_->observe(parent, std::move(cancel));
    window_->openPanel(parent, bounds, image, imageOpacity);
    return true;
}

bool NativeDragPreview::showEmbedded(void* parentView, sequence::Rect viewport, sequence::Rect bounds,
                                     sequence::Rect occlusion,
                                     std::function<void(sequence::Painter&)> paint, sequence::ViewOptions options,
                                     std::function<void()> cancel) {
    auto* anchor = static_cast<NSView*>(parentView);
    if (!anchor.window || viewport.empty() || bounds.empty()) return false;
    window_ = std::make_shared<Window>(std::move(paint), std::move(options));
    window_->observe(anchor.window, std::move(cancel));
    window_->openEmbedded(anchor, viewport, bounds, occlusion);
    return true;
}

void NativeDragPreview::followPointer(std::function<void(sequence::Point, bool)> callback) {
    if (!window_) return;
    auto& monitor = window_->pointerMonitor;
    if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
    if (!callback) return;
    monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskLeftMouseDragged | NSEventMaskLeftMouseUp
        handler:^NSEvent*(NSEvent* event) {
            auto handler = callback;
            const auto point = event.window ? [event.window convertPointToScreen:event.locationInWindow] : NSEvent.mouseLocation;
            const auto top = NSMaxY(NSScreen.screens.firstObject.frame);
            handler({static_cast<float>(point.x), static_cast<float>(top - point.y)}, event.type == NSEventTypeLeftMouseUp);
            return event;
        }];
}

void NativeDragPreview::move(sequence::Rect bounds) {
    if (!window_) return;
    if (window_->imageHost) [window_->imageHost setFrameOrigin:localFrame(bounds).origin];
    else [window_->panel setFrameOrigin:screenFrame(bounds).origin];
}

void NativeDragPreview::setOpacity(float opacity) {
    if (!window_) return;
    if (window_->clip) window_->clip.alphaValue = opacity;
    else window_->panel.alphaValue = opacity;
}

bool NativeDragPreview::writePNG(const char* path) const {
    return window_ && window_->view.writePNG(path);
}

void NativeDragPreview::dismiss(std::optional<sequence::Rect> destination) {
    auto window = std::exchange(window_, {});
    if (!window) return;
    window->removeObservers();
    if (auto* host = window->imageHost) {
        const auto target = destination ? localFrame(*destination) : host.frame;
        [NSAnimationContext runAnimationGroup:^(NSAnimationContext* context) {
            context.duration = 0.12;
            [host.animator setFrame:target];
            [host.animator setAlphaValue:0];
        } completionHandler:^{
            [window->clip removeFromSuperview];
        }];
        return;
    }
    const auto target = destination ? screenFrame(*destination) : window->panel.frame;
    [NSAnimationContext runAnimationGroup:^(NSAnimationContext* context) {
        context.duration = 0.12;
        [window->panel.animator setFrame:target display:YES];
        [window->panel.animator setAlphaValue:0];
    } completionHandler:^{
        [window->panel orderOut:nil];
    }];
}

void NativeDragPreview::close() { window_.reset(); }

}
