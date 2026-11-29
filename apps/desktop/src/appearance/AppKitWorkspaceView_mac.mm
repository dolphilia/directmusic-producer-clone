#import <AppKit/AppKit.h>
#import <QuartzCore/CALayer.h>

#include "AppKitWorkspaceView.h"
#include "ReskiaRaster.h"

@interface ProducerDragOverlayView : NSView {
@public
    std::function<void(juce::Graphics&)> paintGuide;
}
@end

@implementation ProducerDragOverlayView
- (BOOL)isFlipped { return YES; }
- (NSView*)hitTest:(NSPoint)point {
    (void)point;
    return nil;
}
- (void)viewDidChangeBackingProperties {
    [super viewDidChangeBackingProperties];
    [self setNeedsDisplay:YES];
}
- (void)drawRect:(NSRect)dirtyRect {
    (void)dirtyRect;
    if (!paintGuide || self.window == nil) return;
    const auto size = self.bounds.size;
    const juce::Rectangle<int> bounds{juce::roundToInt(size.width), juce::roundToInt(size.height)};
    if (bounds.isEmpty()) return;
    const auto scale = static_cast<float>(self.window.backingScaleFactor);
    juce::Image image;
    bool reskia = false;
#if PRODUCER_DESKTOP_RESKIA
    static const bool useReskia = juce::SystemStats::getEnvironmentVariable("PRODUCER_RESKIA_CONTROLS", {}) == "1";
    if (useReskia) {
        const auto* failure = desktop::rasteriseReskiaImage(image, bounds, scale, paintGuide);
        static const char* lastFailure = nullptr;
        static bool reported = false;
        if (!reported || failure != lastFailure) {
            if (failure)
                juce::Logger::writeToLog(juce::String("Workspace drag guide: using JUCE after Reskia failure: ") + failure);
            lastFailure = failure;
            reported = true;
        }
        reskia = failure == nullptr;
    }
#endif
    if (!reskia) {
        const auto device = (bounds.toFloat() * scale).getSmallestIntegerContainer();
        image = juce::Image(juce::Image::ARGB, device.getWidth(), device.getHeight(), true, juce::SoftwareImageType{});
        if (!image.isValid()) return;
        juce::Graphics g(image);
        g.addTransform(juce::AffineTransform::scale(scale));
        paintGuide(g);
    }
    const juce::Image::BitmapData pixels(image, juce::Image::BitmapData::readOnly);
    auto data = CFDataCreate(nullptr, pixels.data, static_cast<CFIndex>(pixels.lineStride) * pixels.height);
    if (!data) return;
    auto provider = CGDataProviderCreateWithCFData(data);
    CFRelease(data);
    if (!provider) return;
    auto colourSpace = CGColorSpaceCreateDeviceRGB();
    const auto format = kCGBitmapByteOrder32Little | static_cast<CGBitmapInfo>(kCGImageAlphaPremultipliedFirst);
    auto frame = CGImageCreate(pixels.width, pixels.height, 8, 32, pixels.lineStride, colourSpace,
                               format, provider, nullptr, false, kCGRenderingIntentDefault);
    CGColorSpaceRelease(colourSpace);
    CGDataProviderRelease(provider);
    if (!frame) return;
    auto context = NSGraphicsContext.currentContext.CGContext;
    CGContextSaveGState(context);
    CGContextTranslateCTM(context, 0, size.height);
    CGContextScaleCTM(context, 1, -1);
    CGContextSetInterpolationQuality(context, kCGInterpolationNone);
    CGContextDrawImage(context, self.bounds, frame);
    CGContextRestoreGState(context);
    CGImageRelease(frame);
    static bool loggedReskia = false;
    static bool loggedJuce = false;
    auto& logged = reskia ? loggedReskia : loggedJuce;
    if (!logged) {
        juce::Logger::writeToLog(reskia ? "Workspace drag guide: Reskia CPU raster presented by AppKit"
                                        : "Workspace drag guide: JUCE CPU raster presented by AppKit");
        logged = true;
    }
}
@end

@interface ProducerWorkspaceView : NSView
@end

@implementation ProducerWorkspaceView
- (BOOL)isFlipped { return YES; }
- (void)didAddSubview:(NSView*)subview {
    [super didAddSubview:subview];
    // Child layers should repaint at their new geometry in AppKit's display pass.
    subview.layer.drawsAsynchronously = NO;
}
- (NSView*)hitTest:(NSPoint)point {
    NSView* hit = [super hitTest:point];
    return hit == self ? nil : hit;
}
@end

namespace desktop {

bool appKitWorkspaceOverlaps(const juce::Component& component, juce::Rectangle<int> screenBounds) {
    auto* anchor = static_cast<NSView*>(component.getWindowHandle());
    auto* window = anchor.window;
    if (window == nil)
        return false;

    const auto desktopTop = NSMaxY(NSScreen.screens.firstObject.frame);
    const auto screenRect = NSMakeRect(screenBounds.getX(), desktopTop - screenBounds.getBottom(),
                                       screenBounds.getWidth(), screenBounds.getHeight());
    const auto windowRect = [window convertRectFromScreen:screenRect];
    for (NSView* view in window.contentView.subviews) {
        if ([view isKindOfClass:ProducerWorkspaceView.class] && !view.hidden && view.subviews.count != 0
            && ![anchor isDescendantOf:view] && NSIntersectsRect(windowRect, [view convertRect:view.bounds toView:nil]))
            return true;
    }
    return false;
}

AppKitWorkspaceView::AppKitWorkspaceView(juce::Component& workspace, std::function<void(void*)> activateDocument)
    : workspace(workspace), view([ProducerWorkspaceView new]) {
    auto* clip = static_cast<ProducerWorkspaceView*>(view);
    clip.clipsToBounds = YES;
    updateFrame();
    mouseMonitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskLeftMouseDown | NSEventMaskRightMouseDown
                                                       handler:^NSEvent*(NSEvent* event) {
        if (event.window != clip.window || clip.superview == nil || clip.hidden)
            return event;

        const auto point = [clip.superview convertPoint:event.locationInWindow fromView:nil];
        auto* hit = [clip hitTest:point];
        while (hit != nil && hit.superview != clip)
            hit = hit.superview;
        if (hit != nil)
            activateDocument(hit);
        return event;
    }];
}

AppKitWorkspaceView::~AppKitWorkspaceView() {
    if (mouseMonitor != nullptr)
        [NSEvent removeMonitor:static_cast<id>(mouseMonitor)];
    auto* clip = static_cast<ProducerWorkspaceView*>(view);
    [static_cast<ProducerDragOverlayView*>(dragOverlay) release];
    [clip removeFromSuperview];
    [clip release];
}

void AppKitWorkspaceView::setDragOverlay(juce::Rectangle<int> bounds, std::function<void(juce::Graphics&)> paint) {
    auto* overlay = static_cast<ProducerDragOverlayView*>(dragOverlay);
    if (bounds.isEmpty()) {
        if (overlay != nil) {
            [overlay removeFromSuperview];
            overlay->paintGuide = {};
        }
        return;
    }
    if (overlay == nil) {
        overlay = [ProducerDragOverlayView new];
        dragOverlay = overlay;
    }
    auto* clip = static_cast<ProducerWorkspaceView*>(view);
    if (clip.subviews.lastObject != overlay)
        [clip addSubview:overlay positioned:NSWindowAbove relativeTo:nil];
    overlay.frame = NSMakeRect(bounds.getX(), bounds.getY(), bounds.getWidth(), bounds.getHeight());
    overlay->paintGuide = std::move(paint);
    [overlay setNeedsDisplay:YES];
}

void AppKitWorkspaceView::updateFrame() {
    auto* clip = static_cast<ProducerWorkspaceView*>(view);
    auto* root = static_cast<NSView*>(workspace.getWindowHandle());
    auto* parent = root.window.contentView;
    if (clip.superview != parent) {
        [clip removeFromSuperview];
        [parent addSubview:clip];
    }
    if (parent == nil)
        return;

    const auto bounds = workspace.getTopLevelComponent()->getLocalArea(&workspace, workspace.getLocalBounds());
    const auto frame = NSMakeRect(bounds.getX(), bounds.getY(), bounds.getWidth(), bounds.getHeight());
    clip.frame = [root convertRect:frame toView:parent];
    clip.hidden = !workspace.isVisible();
}

int AppKitWorkspaceView::stackingIndex(const juce::Component& child) const {
    auto* clip = static_cast<ProducerWorkspaceView*>(view);
    auto* childView = static_cast<NSView*>(child.getWindowHandle());
    const auto index = [clip.subviews indexOfObjectIdenticalTo:childView];
    return index == NSNotFound ? -1 : static_cast<int>(index);
}

}
