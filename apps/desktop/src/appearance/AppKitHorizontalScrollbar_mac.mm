#include "AppKitHorizontalScrollbar.h"

#include "ClassicDialogControls_mac.h"
#include "NativeAppKitWindow.h"
#include "ScrollbarPaint.h"
#include "../sequence/SequenceView.h"

#import <AppKit/AppKit.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

@interface ProducerClassicScrollbarView : NSView <ProducerDocumentKeyEquivalent> {
@public
    std::function<void(float)> press, move, release;
    std::function<void()> leave, repaint;
    std::function<double()> current, maximum, extent;
    std::function<void(double)> scrollTo;
    std::optional<NSRect> visibleClip;
    double lineStep, minimumValue;
    BOOL vertical, documentFocus, trackInput;
@private
    NSTrackingArea* tracking;
}
@end

@implementation ProducerClassicScrollbarView
- (BOOL)isFlipped { return YES; }
- (NSView*)hitTest:(NSPoint)point {
    if (visibleClip && !NSPointInRect([self convertPoint:point fromView:self.superview], *visibleClip)) return nil;
    return [super hitTest:point];
}
- (NSRect)accessibilityFrame {
    if (!visibleClip) return [super accessibilityFrame];
    return [self.window convertRectToScreen:[self convertRect:*visibleClip toView:nil]];
}
- (NSArray*)accessibilityChildren {
    auto* children = [super accessibilityChildren];
    if (!visibleClip) return children;
    auto* visible = [NSMutableArray arrayWithCapacity:children.count];
    for (id child in children) {
        if (![child isKindOfClass:NSView.class] || NSIntersectsRect(static_cast<NSView*>(child).frame, *visibleClip))
            [visible addObject:child];
    }
    return visible;
}
- (BOOL)acceptsFirstMouse:(NSEvent*)event { (void)event; return YES; }
- (BOOL)acceptsFirstResponder {
    if (!documentFocus || ![self isAccessibilityEnabled]) return NO;
    if (!trackInput) return YES;
    auto* event = NSApp.currentEvent;
    if (event.window != self.window || event.type != NSEventTypeLeftMouseDown) return YES;
    const auto point = [self convertPoint:event.locationInWindow fromView:nil];
    return !NSPointInRect(point, visibleClip.value_or(self.bounds));
}
- (BOOL)becomeFirstResponder {
    const auto accepted = [super becomeFirstResponder];
    if (accepted && repaint) repaint();
    return accepted;
}
- (BOOL)resignFirstResponder {
    const auto accepted = [super resignFirstResponder];
    if (accepted && repaint) repaint();
    return accepted;
}
- (BOOL)performDocumentKeyEquivalent:(NSEvent*)event {
    const auto modifiers = event.modifierFlags
        & (NSEventModifierFlagShift | NSEventModifierFlagControl | NSEventModifierFlagOption | NSEventModifierFlagCommand);
    if (!documentFocus || self.window.firstResponder != self || !scrollTo || modifiers != 0) return NO;
    switch (event.keyCode) {
        case 123: case 126: scrollTo(current() - lineStep); return YES;
        case 124: case 125: scrollTo(current() + lineStep); return YES;
        case 116: scrollTo(current() - extent()); return YES;
        case 121: scrollTo(current() + extent()); return YES;
        case 115: scrollTo(0); return YES;
        case 119: scrollTo(maximum()); return YES;
        default: return NO;
    }
}
- (void)keyDown:(NSEvent*)event {
    if ([self performDocumentKeyEquivalent:event]) return;
    const auto modifiers = event.modifierFlags
        & (NSEventModifierFlagShift | NSEventModifierFlagControl | NSEventModifierFlagOption | NSEventModifierFlagCommand);
    if (documentFocus && event.keyCode == 48 && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) {
        desktop::NativeAppKitWindow::focusSiblingView(self, modifiers != 0);
        return;
    }
    [super keyDown:event];
}
- (BOOL)isAccessibilityElement { return YES; }
- (BOOL)isAccessibilityEnabled { return maximum && maximum() > 0; }
- (NSString*)accessibilityRole { return NSAccessibilityScrollBarRole; }
- (NSString*)accessibilityTitle { return self.accessibilityLabel; }
- (NSAccessibilityOrientation)accessibilityOrientation { return vertical ? NSAccessibilityOrientationVertical : NSAccessibilityOrientationHorizontal; }
- (id)accessibilityValue { return @(minimumValue + (current ? current() : 0)); }
- (id)accessibilityMinValue { return @(minimumValue); }
- (id)accessibilityMaxValue { return @(minimumValue + (maximum ? maximum() : 0)); }
- (void)setAccessibilityValue:(id)value {
    if (scrollTo && [value isKindOfClass:NSNumber.class]) {
        const auto next = [static_cast<NSNumber*>(value) doubleValue];
        if (std::isfinite(next)) {
            const auto position = std::clamp(next - minimumValue, 0.0, maximum());
            scrollTo(trackInput ? position : std::round(position));
        }
    }
}
- (BOOL)accessibilityPerformIncrement { if (!scrollTo || ![self isAccessibilityEnabled]) return NO; scrollTo(current() + lineStep); return YES; }
- (BOOL)accessibilityPerformDecrement { if (!scrollTo || ![self isAccessibilityEnabled]) return NO; scrollTo(current() - lineStep); return YES; }
- (void)updateTrackingAreas {
    [super updateTrackingAreas];
    if (tracking) [self removeTrackingArea:tracking];
    tracking = [[[NSTrackingArea alloc] initWithRect:NSZeroRect
        options:NSTrackingInVisibleRect | NSTrackingActiveInKeyWindow | NSTrackingMouseEnteredAndExited | NSTrackingMouseMoved
        owner:self userInfo:nil] autorelease];
    [self addTrackingArea:tracking];
}
- (float)position:(NSEvent*)event {
    const auto point = [self convertPoint:event.locationInWindow fromView:nil];
    return static_cast<float>(vertical ? point.y : point.x);
}
- (void)mouseEntered:(NSEvent*)event { if (move) move([self position:event]); }
- (void)mouseMoved:(NSEvent*)event { if (move) move([self position:event]); }
- (void)mouseExited:(NSEvent*)event { (void)event; if (leave) leave(); }
- (void)mouseDown:(NSEvent*)event { if (press) press([self position:event]); }
- (void)mouseDragged:(NSEvent*)event { if (move) move([self position:event]); }
- (void)mouseUp:(NSEvent*)event { if (release) release([self position:event]); }
@end

namespace desktop {
namespace {
NSRect nativeRect(sequence::Rect rect) { return NSMakeRect(rect.x, rect.y, rect.width, rect.height); }
}

namespace {
struct AppKitScrollbar {
    using Move = AppKitHorizontalScrollbar::Move;
    using Range = AppKitHorizontalScrollbar::Range;
    using WheelAxis = AppKitHorizontalScrollbar::WheelAxis;
    using ArrowExtent = AppKitHorizontalScrollbar::ArrowExtent;
    using TrackInput = AppKitVerticalScrollbar::TrackInput;

    AppKitScrollbar(const std::string& title, Move moveOffset, WheelAxis wheelAxis,
                    const char* surfaceName, bool vertical, ArrowExtent arrowExtent, int step,
                    std::optional<TrackInput> trackInput = {})
        : moveOffset(std::move(moveOffset)), wheelAxis(wheelAxis), vertical(vertical), arrowExtent(arrowExtent),
          defaultStep(std::max(1, step)), trackInput(std::move(trackInput)),
          surface([this](auto& painter) { paint(painter, {0, 0, bar.width, bar.height}); },
              {.unavailableMessage = "Unavailable", .failureVariable = "PRODUCER_SCROLLBAR_SURFACE_FAILURE",
                  .surfaceName = surfaceName}) {
        view->vertical = vertical;
        view->trackInput = this->trackInput.has_value();
        view.accessibilityLabel = [NSString stringWithUTF8String:title.c_str()];
        view->press = [this](float x) {
            if (maximumOffset() <= 0) return;
            if (this->trackInput && this->trackInput->mousePress) this->trackInput->mousePress();
            pointer = x;
            dragging = thumbContains(x);
            if (dragging) {
                dragStart = x;
                dragOffset = range.offset;
            } else {
                page();
                repeatAfterDelay();
            }
            refresh();
        };
        view->move = [this](float x) {
            pointer = x;
            const auto travel = length(track()) - length(thumb());
            if (dragging && travel > 0) {
                const auto distance = (x - dragStart) * maximumOffset() / travel;
                moveTo(dragOffset + (view->trackInput ? distance : std::round(distance)));
            }
            refresh();
        };
        view->leave = [this] {
            if (!dragging) pointer = -1;
            refresh();
        };
        view->release = [this](float x) {
            stopRepeat();
            dragging = false;
            pointer = x;
            refresh();
        };
        view->current = [this] { return range.offset; };
        view->maximum = [this] { return maximumOffset(); };
        view->extent = [this] { return pageStep(); };
        view->scrollTo = [this](double next) { moveTo(next); };
        view->repaint = [this] { refresh(); };
        for (std::size_t i = 0; i < arrows.size(); ++i) {
            auto* button = [ProducerClassicSpinButton new];
            arrows[i] = button;
            if (vertical) button.title = i == 0 ? @"Scroll Up" : @"Scroll Down";
            else button.title = i == 0 ? @"Scroll Left" : @"Scroll Right";
            button.buttonType = NSButtonTypeMomentaryPushIn;
            button.target = button;
            button.action = @selector(invoke:);
            button.enabled = NO;
            button->preservesMouseFocus = YES;
            button->activatesOnMouseDown = this->trackInput.has_value();
            if (this->trackInput) button->mousePress = this->trackInput->mousePress;
            button.initialDelay = 0.1;
            button.repeatInterval = 0.05;
            button->activate = [this, i] { moveTo(range.offset + (i == 0 ? -range.lineStep : range.lineStep)); };
            button->redraw = [this] { refresh(); };
            [view addSubview:button];
            [button release];
        }
    }

    ~AppKitScrollbar() {
        detach();
        view->press = {};
        view->move = {};
        view->leave = {};
        view->release = {};
        view->current = {};
        view->maximum = {};
        view->extent = {};
        view->scrollTo = {};
        view->repaint = {};
        for (auto* button : arrows) {
            button->redraw = {};
            button->activate = {};
            button->mousePress = {};
        }
        [view release];
    }

    void attach(NSView* nextPeer, sequence::Rect nextViewport, sequence::Rect nextBar, int content, int position,
                std::optional<sequence::Rect> clip) {
        const auto extent = length(nextBar);
        if (content <= extent) {
            detach();
            return;
        }
        attachToRange(nextPeer, nextViewport, nextBar, {double(content), extent, double(position), double(defaultStep)},
                      clip, sequence::View::Placement::insideHost);
    }

    void attachToRange(NSView* nextPeer, sequence::Rect nextViewport, sequence::Rect nextBar, Range nextRange,
                       std::optional<sequence::Rect> clip, sequence::View::Placement placement) {
        auto* host = static_cast<NSView*>(sequence::hostForNativeControls(nextPeer));
        const auto visible = clip ? nextBar.intersect(*clip) : nextBar;
        if (!host || visible.empty()) {
            detach();
            return;
        }
        const auto changedPlacement = peer != nextPeer || bar != nextBar || !surface.attached();
        peer = nextPeer;
        viewport = nextViewport;
        bar = nextBar;
        const auto localClip = visible == bar ? std::nullopt : std::optional(sequence::Rect{
            visible.x - bar.x, visible.y - bar.y, visible.width, visible.height});
        const auto changedClip = contentClip != localClip;
        if (changedClip) {
            contentClip = localClip;
            view->visibleClip = localClip ? std::optional(nativeRect(*localClip)) : std::nullopt;
            surface.setContentClip(localClip);
        }
        view->documentFocus = placement == sequence::View::Placement::controlOverlay;
        auto* peerLayer = host == nextPeer ? nil : nextPeer;
        while (peerLayer.superview && peerLayer.superview != host)
            peerLayer = peerLayer.superview;
        const auto frame = [nextPeer convertRect:nativeRect(bar) toView:host];
        const auto changedFrame = !NSEqualRects(view.frame, frame);
        if (changedFrame) view.frame = frame;
        for (std::size_t i = 0; i < arrows.size(); ++i) {
            auto* arrow = arrows[i];
            const auto bounds = nativeRect(arrowBounds(i));
            if (!NSEqualRects(arrow.frame, bounds)) arrow.frame = bounds;
        }
        const auto layers = host.subviews;
        const auto peerIndex = [layers indexOfObjectIdenticalTo:peerLayer];
        const auto viewIndex = [layers indexOfObjectIdenticalTo:view];
        if (viewIndex == NSNotFound || (peerIndex != NSNotFound && viewIndex <= peerIndex))
            [host addSubview:view positioned:NSWindowAbove relativeTo:peerIndex != NSNotFound ? peerLayer : nil];
        surface.attach(peer, bar, placement);
        if (!wheelMonitor) {
            wheelMonitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskScrollWheel
                handler:^NSEvent*(NSEvent* event) { return wheel(event); }];
        }
        const auto changedRange = updateRange(nextRange);
        if (changedRange || changedPlacement || changedClip || changedFrame) refresh();
    }

    bool updateRange(Range next) {
        if (range == next) return false;
        const auto positionChanged = range.minimumValue + range.offset != next.minimumValue + next.offset;
        range = next;
        view->lineStep = range.lineStep;
        view->minimumValue = range.minimumValue;
        const bool enabled = maximumOffset() > 0;
        for (auto* arrow : arrows)
            if ((arrow.enabled != NO) != enabled) arrow.enabled = enabled;
        if (positionChanged)
            NSAccessibilityPostNotification(view, NSAccessibilityValueChangedNotification);
        return true;
    }

    void detach() {
        if (wheelMonitor) [NSEvent removeMonitor:std::exchange(wheelMonitor, nil)];
        stopRepeat();
        for (auto* button : arrows) {
            [button stopRepeating];
            [button resetPointerTracking];
        }
        dragging = false;
        pointer = -1;
        peer = nil;
        [view removeFromSuperview];
        surface.detach();
    }

    float length(sequence::Rect bounds) const { return vertical ? bounds.height : bounds.width; }
    float thickness() const { return vertical ? bar.width : bar.height; }
    float minimumThumbExtent() const {
        return trackInput && trackInput->minimumThumb > 0 ? trackInput->minimumThumb : thickness() * 2;
    }
    float origin(sequence::Rect bounds) const { return vertical ? bounds.y : bounds.x; }
    sequence::Rect segment(float start, float extent) const {
        return vertical ? sequence::Rect{0, start, thickness(), extent} : sequence::Rect{start, 0, extent, thickness()};
    }

    double maximumOffset() const { return std::max(0.0, range.length - range.extent); }
    double pageStep() const { return range.extent * range.pageFraction; }

    sequence::Rect arrowBounds(std::size_t index) const {
        const auto padding = arrowExtent == ArrowExtent::extended ? 2 : 0;
        const auto extent = std::min(thickness() + padding, std::floor(length(bar) / 2));
        return segment(index == 0 ? 0 : length(bar) - extent, extent);
    }

    sequence::Rect track() const {
        const auto extent = length(arrowBounds(0));
        return length(bar) >= 32 + minimumThumbExtent() ? segment(extent, length(bar) - 2 * extent) : sequence::Rect{};
    }

    sequence::Rect thumb() const {
        const auto area = track();
        if (area.empty()) return {};
        // Track bars retain the editor's nearest-even pixel placement at half points.
        const auto roundPixel = [this](double value) {
            return trackInput ? std::nearbyint(value) : std::round(value);
        };
        const auto fraction = range.length > 0 ? range.extent / range.length : 1.0;
        const auto extent = std::clamp(static_cast<float>(roundPixel(length(area) * fraction)),
                                       std::min(minimumThumbExtent(), length(area)), length(area));
        const auto position = roundPixel(range.offset * (length(area) - extent) / std::max(1.0, maximumOffset()));
        return segment(origin(area) + static_cast<float>(position), extent);
    }

    bool thumbContains(float position) const {
        const auto knob = thumb();
        return position >= origin(knob) && position < origin(knob) + length(knob);
    }

    void moveTo(double next) {
        next = std::clamp(next, 0.0, maximumOffset());
        if (next != range.offset) moveOffset(next);
    }

    void page() {
        const auto knob = thumb();
        if (pointer >= 0 && pointer < origin(knob)) moveTo(range.offset - pageStep());
        if (pointer >= origin(knob) + length(knob)) moveTo(range.offset + pageStep());
    }

    void repeatAfterDelay() {
        stopRepeat();
        repeat = [NSTimer scheduledTimerWithTimeInterval:0.4 repeats:NO block:^(NSTimer*) {
            page();
            repeat = [NSTimer scheduledTimerWithTimeInterval:0.04 repeats:YES block:^(NSTimer*) { page(); }];
        }];
    }

    void stopRepeat() {
        [repeat invalidate];
        repeat = nil;
    }

    NSEvent* wheel(NSEvent* event) {
        if (!peer || peer.window != event.window || maximumOffset() <= 0) return event;
        const auto point = [peer convertPoint:event.locationInWindow fromView:nil];
        if (!NSPointInRect(point, nativeRect(viewport))) return event;
        if (view->trackInput && contentClip
            && !NSPointInRect(NSMakePoint(point.x - bar.x, point.y - bar.y), nativeRect(*contentClip))) return event;
        if (event.modifierFlags & (NSEventModifierFlagOption | NSEventModifierFlagControl | NSEventModifierFlagCommand))
            return event;
        const bool overBar = NSPointInRect(point, nativeRect(bar));
        const bool precise = event.hasPreciseScrollingDeltas;
        const auto x = precise ? event.scrollingDeltaX : event.deltaX;
        const auto y = precise ? event.scrollingDeltaY : event.deltaY;
        const bool useVertical = wheelAxis == WheelAxis::both || (event.modifierFlags & NSEventModifierFlagShift);
        const auto delta = vertical ? y : x != 0 ? x : (useVertical && !overBar ? y : 0);
        if (delta == 0 || !std::isfinite(delta)) return event;
        const double scale = (precise ? 0.5 : 10.0) / 256.0;
        const auto distance = std::abs(delta) * scale * (overBar ? 10 : 14) * range.lineStep;
        const auto travel = std::min(maximumOffset(), std::max(1.0, view->trackInput ? distance : std::round(distance)));
        moveTo(range.offset - std::copysign(travel, delta));
        return nil;
    }

    void paint(sequence::Painter& painter, sequence::Rect bounds) const {
        const auto position = [bounds](sequence::Rect part) {
            return sequence::Rect{bounds.x + part.x, bounds.y + part.y, part.width, part.height};
        };
        ScrollbarPaint state;
        state.vertical = vertical;
        state.enabled = maximumOffset() > 0;
        state.focused = view->documentFocus && view.window.firstResponder == view;
        const auto trackArea = track();
        state.track = position(trackArea);
        if (!trackInput || length(trackArea) > minimumThumbExtent())
            state.thumb = {position(thumb()), thumbContains(pointer), dragging && thumbContains(pointer)};
        for (std::size_t i = 0; i < arrows.size(); ++i) {
            const auto* button = arrows[i];
            state.arrows[i] = {position(arrowBounds(i)), button->hovered != NO, button->pressed != NO};
        }
        paintScrollbar(painter, state);
    }

    void refresh() { surface.invalidate({0, 0, bar.width, bar.height}); }

    Move moveOffset;
    const WheelAxis wheelAxis;
    const bool vertical;
    const ArrowExtent arrowExtent;
    const int defaultStep;
    const std::optional<TrackInput> trackInput;
    sequence::View surface;
    ProducerClassicScrollbarView* view = [ProducerClassicScrollbarView new];
    std::array<ProducerClassicSpinButton*, 2> arrows{};
    NSView* peer = nil;
    id wheelMonitor = nil;
    NSTimer* repeat = nil;
    sequence::Rect viewport, bar;
    std::optional<sequence::Rect> contentClip;
    Range range{1, 1, 0, 1};
    double dragOffset = 0;
    bool dragging = false;
    float pointer = -1, dragStart = 0;
};

} // namespace

struct AppKitHorizontalScrollbar::Impl final : AppKitScrollbar { using AppKitScrollbar::AppKitScrollbar; };
struct AppKitVerticalScrollbar::Impl final : AppKitScrollbar { using AppKitScrollbar::AppKitScrollbar; };

AppKitHorizontalScrollbar::AppKitHorizontalScrollbar(std::string title, Move move, WheelAxis axis,
                                                       const char* surfaceName, ArrowExtent extent, int lineStep)
    : impl_(std::make_unique<Impl>(title, std::move(move), axis, surfaceName, false, extent, lineStep)) {}
AppKitHorizontalScrollbar::~AppKitHorizontalScrollbar() = default;

void AppKitHorizontalScrollbar::attach(void* peer, sequence::Rect viewport, sequence::Rect bar, int contentLength, int offset,
                                       std::optional<sequence::Rect> clip) {
    impl_->attach(static_cast<NSView*>(peer), viewport, bar, contentLength, offset, clip);
}
void AppKitHorizontalScrollbar::attachRange(void* peer, sequence::Rect bar, Range range, sequence::Rect clip) {
    impl_->attachToRange(static_cast<NSView*>(peer), bar, bar, range, clip, sequence::View::Placement::controlOverlay);
}
void AppKitHorizontalScrollbar::detach() { impl_->detach(); }
bool AppKitHorizontalScrollbar::attached() const { return impl_->surface.attached(); }
void* AppKitHorizontalScrollbar::nativeView() const { return impl_->view; }
void AppKitHorizontalScrollbar::paintPreview(sequence::Painter& painter, sequence::Rect bounds) const {
    if (attached()) impl_->paint(painter, bounds);
}

AppKitVerticalScrollbar::AppKitVerticalScrollbar(std::string title, AppKitHorizontalScrollbar::Move move,
    const char* surfaceName, AppKitHorizontalScrollbar::ArrowExtent extent, int lineStep, std::optional<TrackInput> trackInput)
    : impl_(std::make_unique<Impl>(title, std::move(move), AppKitHorizontalScrollbar::WheelAxis::both,
          surfaceName, true, extent, lineStep, std::move(trackInput))) {}
AppKitVerticalScrollbar::~AppKitVerticalScrollbar() = default;
void AppKitVerticalScrollbar::attach(void* peer, sequence::Rect viewport, sequence::Rect bar, int contentHeight, int offset,
                                     std::optional<sequence::Rect> clip) {
    impl_->attach(static_cast<NSView*>(peer), viewport, bar, contentHeight, offset, clip);
}
void AppKitVerticalScrollbar::attachRange(void* peer, sequence::Rect bar, AppKitHorizontalScrollbar::Range range,
                                         sequence::Rect clip) {
    impl_->attachToRange(static_cast<NSView*>(peer), bar, bar, range, clip, sequence::View::Placement::controlOverlay);
}
void AppKitVerticalScrollbar::setRange(AppKitHorizontalScrollbar::Range range) {
    if (impl_->updateRange(range)) impl_->refresh();
}
void AppKitVerticalScrollbar::detach() { impl_->detach(); }
bool AppKitVerticalScrollbar::attached() const { return impl_->surface.attached(); }
void* AppKitVerticalScrollbar::nativeView() const { return impl_->view; }
void AppKitVerticalScrollbar::paintPreview(sequence::Painter& painter, sequence::Rect bounds) const {
    if (attached()) impl_->paint(painter, bounds);
}

}
