#import <AppKit/AppKit.h>
#import <ImageIO/ImageIO.h>
#include <mach/mach_time.h>

#include "SequenceView.h"
#include "../appearance/AppKitDocumentHost.h"

#include <libcocoa/drawing.h>
#include <uisurface/uisurface.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <utility>

using desktop::sequence::Painter;
using desktop::sequence::Raster;
using SequenceRect = desktop::sequence::Rect;

namespace {

thread_local bool drawingIntoWindowSnapshot = false;

struct DisplayRequests {
    std::uint64_t first = 0, latest = 0, latestFull = 0;
    unsigned count = 0;

    void add(bool full) {
        latest = mach_absolute_time();
        if (count++ == 0) first = latest;
        if (full) latestFull = latest;
    }
};

SequenceRect toRect(NSRect bounds) {
    return {static_cast<float>(bounds.origin.x), static_cast<float>(bounds.origin.y),
            static_cast<float>(bounds.size.width), static_cast<float>(bounds.size.height)};
}

NSRect toNative(SequenceRect bounds) {
    return NSMakeRect(bounds.x, bounds.y, bounds.width, bounds.height);
}

SequenceRect alignToPixels(SequenceRect rect, double scale) {
    const auto point = [scale](double value) { return static_cast<float>(value / scale); };
    const auto left = point(std::floor(rect.x * scale));
    const auto top = point(std::floor(rect.y * scale));
    return {left, top, point(std::ceil(rect.right() * scale)) - left,
                       point(std::ceil(rect.bottom() * scale)) - top};
}

void present(CGContextRef context, CGImageRef image, SequenceRect region) {
    CGContextSaveGState(context);
    CGContextTranslateCTM(context, region.x, region.bottom());
    CGContextScaleCTM(context, 1, -1);
    CGContextSetInterpolationQuality(context, kCGInterpolationNone);
    CGContextDrawImage(context, CGRectMake(0, 0, region.width, region.height), image);
    CGContextRestoreGState(context);
}

struct RetainedSurfaceDeleter {
    void operator()(uisurface* surface) const { uisurface_destroy(surface); }
};

using RetainedSurface = std::unique_ptr<uisurface, RetainedSurfaceDeleter>;

struct RetainedPresentationTiming {
    std::uint64_t updateTicks = 0;
    std::uint64_t drawingTicks = 0;
};

bool presentRetained(uisurface* surface, const Raster& raster, SequenceRect dirty, bool updated,
                     std::size_t& retainedBytes, std::size_t& presentedBytes, RetainedPresentationTiming* timing) {
    const auto bounds = raster.bounds();
    const auto scale = raster.scale();
    auto metrics = uisurface_get_metrics(surface);
    const bool resized = metrics.width != bounds.width || metrics.height != bounds.height || metrics.scale != scale;
    if (resized) {
        if (uisurface_resize(surface, bounds.width, bounds.height, scale) != UISURFACE_OK)
            return false;
        metrics = uisurface_get_metrics(surface);
    }
    const uisurface_rect damage{dirty.x, dirty.y, dirty.width, dirty.height};
    uisurface_pixels tile;
    if (uisurface_project(surface, damage, &tile) != UISURFACE_OK)
        return false;
    if (resized || (updated && tile.width && tile.height)) {
        const auto source = raster.pixels();
        const auto offset = resized ? 0 : static_cast<std::size_t>(tile.y) * source.stride + tile.x * std::size_t{4};
        if (offset >= source.rgba.size()) return false;
        const auto updateStart = timing ? mach_absolute_time() : 0;
        const auto result = uisurface_update(surface, metrics.generation, resized ? nullptr : &damage,
                                             source.rgba.data() + offset, source.stride, source.rgba.size() - offset);
        if (timing) timing->updateTicks = mach_absolute_time() - updateStart;
        if (result != UISURFACE_OK) return false;
        retainedBytes = resized ? source.rgba.size() : static_cast<std::size_t>(tile.width) * tile.height * 4;
    }
    if (!tile.width || !tile.height)
        return true;
    uisurface_image image;
    if (!uisurface_get_image(surface, &image))
        return false;
    const auto* bytes = image.rgba + static_cast<std::size_t>(tile.y) * image.stride + tile.x * std::size_t{4};
    const libcocoa_drawing_rect destination{tile.x / scale, tile.y / scale, tile.width / scale, tile.height / scale};
    const auto drawStart = timing ? mach_absolute_time() : 0;
    const bool drawn = libcocoa_drawing_rgba8(libcocoa_drawing_current(), destination, bytes, image.stride, tile.width, tile.height);
    if (timing) timing->drawingTicks = mach_absolute_time() - drawStart;
    if (!drawn) return false;
    presentedBytes = static_cast<std::size_t>(tile.width) * tile.height * 4;
    return true;
}

double millisecondsSince(std::chrono::steady_clock::time_point start) {
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
}

}

@interface ProducerSequenceView : NSView {
@public
    std::function<void(Painter&)> renderSequence;
    Raster raster;
    RetainedSurface retained;
    desktop::sequence::ViewOptions options;
    std::optional<std::vector<SequenceRect>> contentClip;
    DisplayRequests displayRequests;
    BOOL failedOnce;
}
- (BOOL)profilesDisplay;
@end

@implementation ProducerSequenceView

- (BOOL)isFlipped { return YES; }

- (BOOL)profilesDisplay {
    return options.sequenceDiagnostics && std::getenv("PRODUCER_NATIVE_SEQUENCE_PROFILE") != nullptr;
}

// The document peer still handles focus, keyboard commands and pointer capture during this migration.
- (NSView*)hitTest:(NSPoint)point {
    (void)point;
    return nil;
}

- (void)viewDidChangeBackingProperties {
    [super viewDidChangeBackingProperties];
    [self setNeedsDisplay:YES];
}

- (void)drawRect:(NSRect)dirtyRect {
    if (self.window == nil || !renderSequence)
        return;
    const auto logical = toRect(self.bounds);
    const auto width = static_cast<int>(std::round(logical.width));
    const auto height = static_cast<int>(std::round(logical.height));
    if (width <= 0 || height <= 0)
        return;

    const auto factor = self.window.backingScaleFactor;
    const auto previous = raster.bounds();
    const bool initial = previous.empty();
    const bool resizing = width != previous.width || height != previous.height || factor != raster.scale();
    const auto* variable = options.failureVariable;
    if (variable == nullptr && options.sequenceDiagnostics)
        variable = "PRODUCER_SEQUENCE_SURFACE_FAILURE";
    const char* mode = variable ? std::getenv(variable) : nullptr;
    const bool inject = !failedOnce && mode
        && (initial ? std::string_view(mode) == "initial" : resizing && std::string_view(mode) == "resize");
    const bool profile = self.profilesDisplay;
    const auto begin = profile ? mach_absolute_time() : 0;
    const auto requests = profile && !drawingIntoWindowSnapshot
        ? std::exchange(displayRequests, DisplayRequests{}) : DisplayRequests{};
    const NSRect* dirtyRects = nullptr;
    NSInteger dirtyCount = 0;
    if (requests.count != 0)
        [self getRectsBeingDrawn:&dirtyRects count:&dirtyCount];
    const auto start = std::chrono::steady_clock::now();
    const auto render = [&](Painter& painter) {
        if (!contentClip) {
            renderSequence(painter);
            return;
        }
        for (const auto& clip : *contentClip)
            if (!clip.intersect(painter.dirty()).empty())
                painter.clip(clip,[&]{renderSequence(painter);});
    };
    const auto updated = raster.update(width, height, factor, toRect(dirtyRect), render, inject);
    const auto drawTime = millisecondsSince(start);
    auto* context = NSGraphicsContext.currentContext.CGContext;
    if (!drawingIntoWindowSnapshot)
        CGContextClearRect(context, dirtyRect);
    CGContextSaveGState(context);
    if (contentClip) {
        if (contentClip->empty()) {
            CGContextClipToRect(context, CGRectZero);
        } else {
            std::vector<CGRect> clips;
            clips.reserve(contentClip->size());
            for (const auto& clip : *contentClip) clips.push_back(toNative(clip));
            CGContextClipToRects(context, clips.data(), clips.size());
        }
    }

    const auto region = alignToPixels(toRect(dirtyRect), raster.scale()).intersect(raster.bounds());
    bool usedRetainedSurface = false;
    std::size_t retainedBytes = 0, presentedBytes = 0;
    RetainedPresentationTiming retainedTiming;
    if (!region.empty()) {
        if (options.retainedPresentation) {
            if (!retained) retained.reset(uisurface_create());
            usedRetainedSurface = retained && presentRetained(retained.get(), raster, region, updated,
                                                               retainedBytes, presentedBytes, profile ? &retainedTiming : nullptr);
            if (!usedRetainedSurface) retained.reset();
        }
        if (!usedRetainedSurface) {
            if (const auto image = raster.copyImage(region)) {
                present(context, image, region);
                presentedBytes = CGImageGetWidth(image) * CGImageGetHeight(image) * 4;
                CGImageRelease(image);
            }
        }
    }
    if (!updated) {
        if (previous.empty() && !options.unavailableMessage.empty()) {
            NSDictionary* attributes = @{NSFontAttributeName: [NSFont systemFontOfSize:12],
                                          NSForegroundColorAttributeName: NSColor.labelColor,
                                          NSBackgroundColorAttributeName: NSColor.windowBackgroundColor};
            NSString* message = [NSString stringWithUTF8String:options.unavailableMessage.c_str()];
            const auto size = [message sizeWithAttributes:attributes];
            const auto statusOrigin = options.unavailableOrigin.value_or(
                desktop::sequence::Point{16, std::max(0.0f, std::min(40.0f, logical.height - 16.0f))});
            auto origin = NSMakePoint(statusOrigin.x, statusOrigin.y);
            if (size.width + origin.x > logical.width || size.height + origin.y > logical.height) {
                message = @"!";
                const auto marker = [message sizeWithAttributes:attributes];
                origin = NSMakePoint(std::max(0.0, (logical.width - marker.width) / 2),
                                     std::max(0.0, (logical.height - marker.height) / 2));
            }
            CGContextSaveGState(context);
            CGContextClipToRect(context, self.bounds);
            [message drawAtPoint:origin withAttributes:attributes];
            CGContextRestoreGState(context);
        }
        if (inject) {
            failedOnce = YES;
            std::fprintf(stderr, "%s surface creation failed (%s), %s\n", options.surfaceName,
                         mode, initial ? "AppKit status" : "previous Reskia frame retained");
            dispatch_after(dispatch_time(DISPATCH_TIME_NOW, 250 * NSEC_PER_MSEC), dispatch_get_main_queue(), ^{
                if (self.superview != nil)
                    [self setNeedsDisplay:YES];
            });
        }
    }
    CGContextRestoreGState(context);
    if (profile) {
        const auto presentTime = millisecondsSince(start) - drawTime;
        const auto end = mach_absolute_time();
        std::fprintf(stderr, "Native Sequence scale=%.2f rect=%.0f,%.0f,%.0f,%.0f draw_ms=%.3f present_ms=%.3f updated=%d"
                     " begin=%llu end=%llu surface=%s retained=%d retained_bytes=%zu presented_bytes=%zu\n",
                     factor, dirtyRect.origin.x, dirtyRect.origin.y, dirtyRect.size.width, dirtyRect.size.height,
                     drawTime, presentTime, updated, static_cast<unsigned long long>(begin),
                     static_cast<unsigned long long>(end), options.surfaceName, usedRetainedSurface,
                     retainedBytes, presentedBytes);
        if (requests.count != 0)
            std::fprintf(stderr, "Native display requests first=%llu latest=%llu latest_full=%llu count=%u"
                         " draw_begin=%llu surface=%s\n",
                         static_cast<unsigned long long>(requests.first), static_cast<unsigned long long>(requests.latest),
                         static_cast<unsigned long long>(requests.latestFull), requests.count,
                         static_cast<unsigned long long>(begin), options.surfaceName);
        if (requests.count != 0)
            std::fprintf(stderr, "Native display damage rects=%ld draw_begin=%llu surface=%s\n",
                         static_cast<long>(dirtyCount), static_cast<unsigned long long>(begin), options.surfaceName);
        if (usedRetainedSurface)
            std::fprintf(stderr, "Native retained presentation update_ticks=%llu drawing_ticks=%llu draw_begin=%llu surface=%s\n",
                         static_cast<unsigned long long>(retainedTiming.updateTicks),
                         static_cast<unsigned long long>(retainedTiming.drawingTicks),
                         static_cast<unsigned long long>(begin), options.surfaceName);
    }
}

@end

@interface ProducerPeerContainer : NSView
@end

@implementation ProducerPeerContainer
@end

namespace desktop::sequence {

void* addPeerContainer(void* windowContent) {
    auto* content = static_cast<NSView*>(windowContent);
    auto* container = [[[ProducerPeerContainer alloc] initWithFrame:content.bounds] autorelease];
    container.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
    [content addSubview:container];
    return container;
}

void* hostForNativeControls(void* peer) {
    auto* anchor = static_cast<NSView*>(peer);
    if (isAppKitDirectEditorView(anchor)) return anchor;
    auto* host = anchor.superview;
    if ([host isKindOfClass:ProducerPeerContainer.class]) {
        // Focusing the embedded peer can raise it within its container.
        return host.superview;
    }
    return host;
}

std::string bundledControlSvg(std::string_view name) {
    if (name.empty()) return {};
    NSString* file = [[[NSString alloc] initWithBytes:name.data() length:name.size() encoding:NSUTF8StringEncoding] autorelease];
    NSURL* url = [[NSBundle mainBundle] URLForResource:file withExtension:@"svg" subdirectory:@"icons/controls"];
    if (!url) return {};
    NSData* bytes = [NSData dataWithContentsOfURL:url];
    if (bytes.length == 0) return {};
    return {static_cast<const char*>(bytes.bytes),bytes.length};
}

void drawIntoWindowSnapshot(const std::function<void()>& draw) {
    struct Restore {
        bool original;
        ~Restore() { drawingIntoWindowSnapshot = original; }
    } restore{std::exchange(drawingIntoWindowSnapshot, true)};
    draw();
}

void compositePeerBackdropsForSnapshot(void* rootView, Rect region, CGContextRef bitmap) {
    if (!bitmap || region.empty()) return;
    auto* root = static_cast<NSView*>(rootView);
    const auto scaleX = CGBitmapContextGetWidth(bitmap) / static_cast<double>(region.width);
    const auto scaleY = CGBitmapContextGetHeight(bitmap) / static_cast<double>(region.height);
    CGContextSaveGState(bitmap);
    CGContextConcatCTM(bitmap, CGAffineTransformInvert(CGContextGetCTM(bitmap)));
    CGContextSetBlendMode(bitmap, kCGBlendModeDestinationOver);
    CGContextSetInterpolationQuality(bitmap, kCGInterpolationNone);
    const auto destination = [&](Rect bounds) {
        const auto y = root.isFlipped ? region.bottom() - bounds.bottom() : bounds.y - region.y;
        return CGRectMake((bounds.x - region.x) * scaleX, y * scaleY, bounds.width * scaleX, bounds.height * scaleY);
    };
    const auto composite = [&](const auto& visit, NSView* parent) -> void {
        for (NSView* child in parent.subviews.reverseObjectEnumerator) {
            if (child.hidden) continue;
            visit(visit, child);
            if (![child isKindOfClass:ProducerSequenceView.class]) continue;
            auto* canvas = static_cast<ProducerSequenceView*>(child);
            if (!canvas->options.stackBelowPeer && !canvas->options.stackBelowSubviews) continue;
            const auto bounds = toRect([parent convertRect:child.frame toView:root]);
            if (bounds.intersect(region).empty()) continue;
            if (const auto image = canvas->raster.copyImage(canvas->raster.bounds())) {
                CGContextSaveGState(bitmap);
                if (canvas->contentClip) {
                    std::vector<CGRect> clips;
                    clips.reserve(canvas->contentClip->size());
                    for (const auto& clip : *canvas->contentClip)
                        clips.push_back(destination(toRect([canvas convertRect:toNative(clip) toView:root])));
                    if (clips.empty()) CGContextClipToRect(bitmap, CGRectZero);
                    else CGContextClipToRects(bitmap, clips.data(), clips.size());
                }
                CGContextDrawImage(bitmap, destination(bounds), image);
                CGContextRestoreGState(bitmap);
                CGImageRelease(image);
            }
        }
    };
    composite(composite, root);
    CGContextRestoreGState(bitmap);
}

View::View(std::function<void(Painter&)> paint, ViewOptions options) : nativeView([ProducerSequenceView new]) {
    auto* view = static_cast<ProducerSequenceView*>(nativeView);
    view.wantsLayer = YES;
    view->renderSequence = std::move(paint);
    view->options = std::move(options);
    if (view->options.retainedPresentation && view.profilesDisplay && std::getenv("PRODUCER_TIMELINE_REFERENCE_PRESENTATION"))
        view->options.retainedPresentation = false;
    if (!view->options.accessibilityLabel.empty()) {
        [view setAccessibilityElement:YES];
        [view setAccessibilityRole:NSAccessibilityGroupRole];
        [view setAccessibilityLabel:[NSString stringWithUTF8String:view->options.accessibilityLabel.c_str()]];
    }
}

View::~View() {
    detach();
    [static_cast<ProducerSequenceView*>(nativeView) release];
}

void View::attach(void* parent, Rect frame, Placement placement) {
    auto* view = static_cast<ProducerSequenceView*>(nativeView);
    auto* anchor = static_cast<NSView*>(parent);
    auto* host = anchor;
    const bool beside = view->options.stackBelowPeer;
    if (beside) {
        host = anchor.superview;
        if (host == nil) {
            detach();
            return;
        }
    } else if (placement == Placement::controlOverlay || !view->options.accessibilityLabel.empty()) {
        if (auto* controlHost = static_cast<NSView*>(hostForNativeControls(anchor)))
            host = controlHost;
    }
    const auto changedParent = view.superview != host;
    if (changedParent)
        [view removeFromSuperview];
    const auto bounds = [anchor convertRect:toNative(frame) toView:host];
    const auto changedFrame = !NSEqualRects(view.frame, bounds);
    if (changedFrame)
        [view setFrame:bounds];
    if (changedParent) {
        const auto below = view->options.stackBelowPeer
            || (placement == Placement::insideHost && view->options.stackBelowSubviews);
        const auto position = below ? NSWindowBelow : NSWindowAbove;
        [host addSubview:view positioned:position relativeTo:beside ? anchor : nil];
    }
    if (changedParent || changedFrame)
        [view setNeedsDisplay:YES];
}

void View::detach() {
    auto* view = static_cast<ProducerSequenceView*>(nativeView);
    view->displayRequests = {};
    [view removeFromSuperview];
}

void View::raise() {
    auto* view = static_cast<ProducerSequenceView*>(nativeView);
    auto* host = view.superview;
    if (host && host.subviews.lastObject != view)
        [host addSubview:view positioned:NSWindowAbove relativeTo:nil];
}

bool View::attached() const {
    return static_cast<ProducerSequenceView*>(nativeView).superview != nil;
}

void View::setContentClip(std::optional<Rect> clip) {
    if (clip) setContentClipRegions(std::vector<Rect>{*clip});
    else setContentClipRegions(std::nullopt);
}

void View::setContentClipRegions(std::optional<std::vector<Rect>> regions) {
    auto* view = static_cast<ProducerSequenceView*>(nativeView);
    if (view->contentClip == regions) return;
    view->contentClip = std::move(regions);
    [view setNeedsDisplay:YES];
}

void View::invalidate(Rect region) {
    auto* view = static_cast<ProducerSequenceView*>(nativeView);
    const auto rect = toNative(region);
    if (view.profilesDisplay && view.window != nil && !NSIsEmptyRect(rect))
        view->displayRequests.add(NSContainsRect(rect, view.bounds));
    [view setNeedsDisplayInRect:rect];
}

bool View::writePNG(const char* path, std::optional<Rect> crop) const {
    auto* view = static_cast<ProducerSequenceView*>(nativeView);
    if (view.window == nil)
        return false;
    [view displayIfNeeded];
    const auto image = view->raster.copyImage(crop.value_or(view->raster.bounds()));
    if (!image)
        return false;
    auto* url = [NSURL fileURLWithPath:[NSString stringWithUTF8String:path]];
    const auto destination = CGImageDestinationCreateWithURL(
        reinterpret_cast<CFURLRef>(url), CFSTR("public.png"), 1, nullptr);
    bool written = false;
    if (destination) {
        CGImageDestinationAddImage(destination, image, nullptr);
        written = CGImageDestinationFinalize(destination);
        CFRelease(destination);
    }
    CGImageRelease(image);
    return written;
}

}
