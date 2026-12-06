#include "ClassicVerticalScrollArea.h"

#include "ClassicDialogControls_mac.h"
#include "ScrollbarPaint.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace {
using ViewRect = desktop::sequence::Rect;
constexpr int lineStep = 16;

ViewRect region(NSRect area) {
    return {static_cast<float>(area.origin.x), static_cast<float>(area.origin.y),
            static_cast<float>(area.size.width), static_cast<float>(area.size.height)};
}

bool contains(ViewRect rect, NSPoint p) {
    return p.x >= rect.x && p.x < rect.right() && p.y >= rect.y && p.y < rect.bottom();
}
}

@interface ProducerClassicVerticalScrollbar : NSView {
@public
    std::function<void(NSPoint)> press, drag, hover;
    std::function<void()> release, leave;
    std::function<void(double)> scrollTo;
    std::function<void(NSEvent*)> wheel;
    double position, limit;
    NSTrackingArea* tracking;
}
@end

@implementation ProducerClassicVerticalScrollbar
- (BOOL)isFlipped { return YES; }
- (BOOL)isAccessibilityElement { return YES; }
- (BOOL)isAccessibilityEnabled { return YES; }
- (NSString*)accessibilityRole { return NSAccessibilityScrollBarRole; }
- (NSString*)accessibilityTitle { return self.accessibilityLabel; }
- (NSAccessibilityOrientation)accessibilityOrientation { return NSAccessibilityOrientationVertical; }
- (id)accessibilityValue { return @(position); }
- (id)accessibilityMinValue { return @0; }
- (id)accessibilityMaxValue { return @(limit); }
- (void)setAccessibilityValue:(id)value {
    if ([value isKindOfClass:NSNumber.class] && scrollTo) scrollTo([static_cast<NSNumber*>(value) doubleValue]);
}
- (BOOL)accessibilityPerformIncrement { if (!scrollTo) return NO; scrollTo(position + lineStep); return YES; }
- (BOOL)accessibilityPerformDecrement { if (!scrollTo) return NO; scrollTo(position - lineStep); return YES; }

- (void)updateTrackingAreas {
    [super updateTrackingAreas];
    if (tracking) [self removeTrackingArea:tracking];
    tracking = [[[NSTrackingArea alloc] initWithRect:NSZeroRect
        options:NSTrackingInVisibleRect | NSTrackingActiveInKeyWindow | NSTrackingMouseEnteredAndExited | NSTrackingMouseMoved
        owner:self userInfo:nil] autorelease];
    [self addTrackingArea:tracking];
}
- (NSPoint)positionOf:(NSEvent*)event { return [self.superview convertPoint:event.locationInWindow fromView:nil]; }
- (void)scrollWheel:(NSEvent*)event { if (wheel) wheel(event); }
- (void)mouseDown:(NSEvent*)event { if (press) press([self positionOf:event]); }
- (void)mouseDragged:(NSEvent*)event { if (drag) drag([self positionOf:event]); }
- (void)mouseMoved:(NSEvent*)event { if (hover) hover([self positionOf:event]); }
- (void)mouseEntered:(NSEvent*)event { [self mouseMoved:event]; }
- (void)mouseExited:(NSEvent*)event { (void)event; if (leave) leave(); }
- (void)mouseUp:(NSEvent*)event { (void)event; if (release) release(); }
@end

@interface ProducerClassicScrollArrow : ProducerClassicExactButton
@end

@implementation ProducerClassicScrollArrow
- (NSView*)hitTest:(NSPoint)point { (void)point; return nil; }
- (BOOL)acceptsFirstResponder { return NO; }
@end

namespace desktop {

struct ClassicVerticalScrollArea::Impl {
    Impl(std::function<void()> changed, const std::string& scrollbarTitle, const std::string& viewportTitle,
         int scrollbarBottomInset, int scrollbarWidth)
        : changed_(std::move(changed)), scrollbarBottomInset_(scrollbarBottomInset), scrollbarWidth_(scrollbarWidth) {
        viewport_ = [NSScrollView new];
        viewport_.drawsBackground = NO;
        viewport_.borderType = NSNoBorder;
        viewport_.verticalScrollElasticity = NSScrollElasticityNone;
        viewport_.horizontalScrollElasticity = NSScrollElasticityNone;
        viewport_.contentView.postsBoundsChangedNotifications = YES;
        if (!viewportTitle.empty()) viewport_.accessibilityLabel = [NSString stringWithUTF8String:viewportTitle.c_str()];
        content_ = [ProducerClassicDialogView new];
        viewport_.documentView = content_;
        [content_ release];
        observer_ = [[NSNotificationCenter defaultCenter] addObserverForName:NSViewBoundsDidChangeNotification
            object:viewport_.contentView queue:nil usingBlock:^(NSNotification*) { scrolled(); }];

        scrollbar_ = [ProducerClassicVerticalScrollbar new];
        scrollbar_.accessibilityLabel = [NSString stringWithUTF8String:scrollbarTitle.c_str()];
        scrollbar_->press = [this](NSPoint p) { scrollPress(p); };
        scrollbar_->drag = [this](NSPoint p) { scrollDrag(p); };
        scrollbar_->hover = [this](NSPoint p) { scrollPointer_ = p; scrolled(); };
        scrollbar_->leave = [this] { if (!scrollPressed_) scrollPointer_ = {}; scrolled(); };
        scrollbar_->release = [this] { stopTracking(); };
        scrollbar_->scrollTo = [this](double y) { scrollTo(y); };
        scrollbar_->wheel = [this](NSEvent* event) { [viewport_ scrollWheel:event]; };
    }

    ~Impl() {
        changed_ = {};
        [[NSNotificationCenter defaultCenter] removeObserver:observer_];
        stopTracking();
        [scrollbar_ removeFromSuperview];
        [viewport_ removeFromSuperview];
        [scrollbar_ release];
        [viewport_ release];
    }

    void attach(NSView* parent) {
        if (viewport_.superview == parent) return;
        [scrollbar_ removeFromSuperview];
        [viewport_ removeFromSuperview];
        [parent addSubview:viewport_];
        [parent addSubview:scrollbar_];
    }

    void setFrame(ViewRect area, float height) {
        const auto previous = offset();
        const auto scroll = scrollbarWidth_ > 0 && height > area.height;
        const auto width = std::max(0.0f, area.width - (scroll ? scrollbarWidth_ : 0));
        viewport_.frame = NSMakeRect(area.x, area.y, width, area.height);
        scrollbar_.frame = NSMakeRect(area.x + width, area.y, scrollbarWidth_,
                                      std::max(0.0f, area.height - scrollbarBottomInset_));
        scrollbar_.hidden = !scroll;
        layoutArrowControls();
        content_.frame = NSMakeRect(0, 0, width, std::max(area.height, height));
        scrollTo(previous);
    }

    void setAccessibleArrows(int height) {
        arrowHeight_ = height;
        const std::array<NSString*, 2> titles{@"Scroll Up", @"Scroll Down"};
        for (std::size_t index = 0; index < arrowControls_.size(); ++index) {
            if (arrowControls_[index]) continue;
            auto* control = [ProducerClassicScrollArrow new];
            control.title = titles[index];
            control.buttonType = NSButtonTypeMomentaryPushIn;
            control.target = control;
            control.action = @selector(invoke:);
            control->activate = [this, index] { scrollTo(offset() + (index == 0 ? -lineStep : lineStep)); };
            [scrollbar_ addSubview:control];
            [control release];
            arrowControls_[index] = control;
        }
        [scrollbar_ setAccessibilityChildren:@[arrowControls_[0], arrowControls_[1]]];
        layoutArrowControls();
    }

    double offset() const { return viewport_.contentView.bounds.origin.y; }
    double maximum() const { return std::max(0.0, content_.bounds.size.height - viewport_.bounds.size.height); }
    ViewRect viewport() const { return region(viewport_.frame); }
    NSView* documentView() const { return content_; }
    NSScrollView* nativeViewport() const { return viewport_; }

    void scrollTo(double y) {
        if (!std::isfinite(y)) return;
        auto* clip = viewport_.contentView;
        [clip scrollToPoint:NSMakePoint(0, std::clamp(std::round(y), 0.0, maximum()))];
        [viewport_ reflectScrolledClipView:clip];
        scrolled();
    }

    void paintBar(sequence::Painter& painter) const {
        if (scrollbar_.hidden) return;
        const auto rail = track();
        const auto handle = thumb();
        const auto arrow = arrows();
        const auto part = [&](ViewRect area, bool pressed) {
            return ScrollbarPart{area, contains(area, scrollPointer_), scrollPressed_ && pressed};
        };
        paintScrollbar(painter, {rail, part(handle, scrollDrag_),
            {part(arrow[0], scrollStep_ == -lineStep), part(arrow[1], scrollStep_ == lineStep)}});
    }

private:
    void scrolled() {
        scrollbar_->position = offset();
        scrollbar_->limit = maximum();
        if (changed_) changed_();
    }

    std::array<ViewRect, 2> arrows() const {
        const auto bar = region(scrollbar_.frame);
        const auto height = arrowHeight_ > 0 ? std::min(static_cast<float>(arrowHeight_), bar.height / 2)
                                            : static_cast<float>(scrollbarWidth_);
        return {ViewRect{bar.x, bar.y, bar.width, height}, ViewRect{bar.x, bar.bottom() - height, bar.width, height}};
    }

    ViewRect track() const {
        const auto bar = region(scrollbar_.frame);
        const auto height = arrows().front().height;
        return {bar.x, bar.y + height, bar.width, std::max(0.0f, bar.height - 2 * height)};
    }

    void layoutArrowControls() {
        const auto areas = arrows();
        const auto bounds = region(scrollbar_.frame);
        for (std::size_t index = 0; index < arrowControls_.size(); ++index) {
            const auto area = areas[index];
            auto* control = arrowControls_[index];
            control.frame = NSMakeRect(area.x - bounds.x, area.y - bounds.y, area.width, area.height);
            control.hidden = scrollbar_.hidden;
        }
    }

    ViewRect thumb() const {
        const auto rail = track();
        if (maximum() <= 0 || rail.height <= 0) return rail;
        const auto size = std::min(rail.height, std::max(17.0f, std::round(rail.height *
            static_cast<float>(viewport_.bounds.size.height / content_.bounds.size.height))));
        const auto y = rail.y + std::round(static_cast<float>(offset() / maximum()) * (rail.height - size));
        return {rail.x, y, rail.width, size};
    }

    void scrollPress(NSPoint point) {
        scrollPressed_ = true;
        scrollPointer_ = point;
        scrollDrag_ = contains(thumb(), point);
        if (scrollDrag_) {
            dragPosition_ = point.y;
            dragOffset_ = offset();
        } else {
            const auto arrowsBounds = arrows();
            scrollStep_ = contains(arrowsBounds[0], point) ? -lineStep : contains(arrowsBounds[1], point) ? lineStep
                : std::copysign(viewport_.bounds.size.height, point.y - thumb().y);
            repeatScroll();
            scrollTimer_ = [[NSTimer scheduledTimerWithTimeInterval:0.32 repeats:NO block:^(NSTimer*) {
                if (scrollTimer_) { [scrollTimer_ release]; scrollTimer_ = nil; }
                repeatScroll();
                if (scrollPressed_) scrollTimer_ = [[NSTimer scheduledTimerWithTimeInterval:0.06 repeats:YES
                    block:^(NSTimer*) { repeatScroll(); }] retain];
            }] retain];
        }
        scrolled();
    }

    void repeatScroll() {
        if (!scrollPressed_ || scrollDrag_) return;
        if (std::abs(scrollStep_) > lineStep && (contains(thumb(), scrollPointer_)
             || (scrollPointer_.y > thumb().bottom()) != (scrollStep_ > 0))) return;
        scrollTo(offset() + scrollStep_);
    }

    void scrollDrag(NSPoint point) {
        scrollPointer_ = point;
        const auto travel = track().height - thumb().height;
        if (scrollDrag_ && travel > 0)
            scrollTo(dragOffset_ + (point.y - dragPosition_) * maximum() / travel);
        else
            scrolled();
    }

public:
    void stopTracking() {
        if (scrollTimer_) {
            [scrollTimer_ invalidate];
            [scrollTimer_ release];
            scrollTimer_ = nil;
        }
        scrollPressed_ = false;
        scrollDrag_ = false;
        scrolled();
    }

private:
    std::function<void()> changed_;
    const int scrollbarBottomInset_;
    const int scrollbarWidth_;
    int arrowHeight_ = 0;
    std::array<ProducerClassicScrollArrow*, 2> arrowControls_{};
    NSScrollView* viewport_ = nil;
    ProducerClassicDialogView* content_ = nil;
    ProducerClassicVerticalScrollbar* scrollbar_ = nil;
    id observer_ = nil;
    NSTimer* scrollTimer_ = nil;
    NSPoint scrollPointer_{};
    double scrollStep_ = 0, dragPosition_ = 0, dragOffset_ = 0;
    bool scrollPressed_ = false, scrollDrag_ = false;
};

ClassicVerticalScrollArea::ClassicVerticalScrollArea(std::function<void()> changed, std::string scrollbarTitle,
                                                     std::string viewportTitle, int scrollbarBottomInset, int scrollbarWidth)
    : impl_(std::make_unique<Impl>(std::move(changed), scrollbarTitle, viewportTitle, scrollbarBottomInset, scrollbarWidth)) {}
ClassicVerticalScrollArea::~ClassicVerticalScrollArea() = default;
void ClassicVerticalScrollArea::attach(void* view) { impl_->attach(static_cast<NSView*>(view)); }
void ClassicVerticalScrollArea::setFrame(ViewRect frame, float height) { impl_->setFrame(frame, height); }
void ClassicVerticalScrollArea::setAccessibleArrows(int height) { impl_->setAccessibleArrows(height); }
void ClassicVerticalScrollArea::scrollTo(double offset) { impl_->scrollTo(offset); }
void ClassicVerticalScrollArea::stopTracking() { impl_->stopTracking(); }
void ClassicVerticalScrollArea::paintBar(sequence::Painter& painter) const { impl_->paintBar(painter); }
ViewRect ClassicVerticalScrollArea::viewport() const { return impl_->viewport(); }
double ClassicVerticalScrollArea::offset() const { return impl_->offset(); }
double ClassicVerticalScrollArea::maximumOffset() const { return impl_->maximum(); }
void* ClassicVerticalScrollArea::documentView() const { return impl_->documentView(); }
void* ClassicVerticalScrollArea::nativeViewport() const { return impl_->nativeViewport(); }

}
