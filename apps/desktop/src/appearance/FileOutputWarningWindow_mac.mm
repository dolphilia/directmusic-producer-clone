#include "FileOutputWarningWindow.h"

#include "AppKitModalWindow.h"
#include "ClassicDialogControls_mac.h"
#include "ClassicWarningPaint.h"
#include "ScrollbarPaint.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <cmath>
#include <utility>

@interface ProducerFileOutputScroller : NSView {
@public
    std::function<void(float)> mousePressed;
    std::function<void(float)> mouseMoved;
    std::function<void()> mouseLeft;
    std::function<void()> mouseReleased;
    std::function<void(float)> scroll;
    std::function<double()> position;
@private
    NSTrackingArea* tracking;
}
@end

@implementation ProducerFileOutputScroller
- (BOOL)isFlipped { return YES; }
- (BOOL)isAccessibilityElement { return YES; }
- (BOOL)isAccessibilityEnabled { return YES; }
- (NSString*)accessibilityRole { return NSAccessibilityScrollBarRole; }
- (NSString*)accessibilityTitle { return @"Warning message scroll position"; }
- (id)accessibilityValue { return @(position ? position() : 0.0); }
- (BOOL)accessibilityPerformIncrement { if (scroll) scroll(11); return YES; }
- (BOOL)accessibilityPerformDecrement { if (scroll) scroll(-11); return YES; }
- (void)updateTrackingAreas {
    [super updateTrackingAreas];
    if (tracking) [self removeTrackingArea:tracking];
    tracking = [[[NSTrackingArea alloc] initWithRect:NSZeroRect
        options:NSTrackingMouseEnteredAndExited | NSTrackingMouseMoved | NSTrackingActiveInKeyWindow | NSTrackingInVisibleRect
        owner:self userInfo:nil] autorelease];
    [self addTrackingArea:tracking];
}
- (float)pointerOffset:(NSEvent*)event {
    return static_cast<float>([self convertPoint:event.locationInWindow fromView:nil].y);
}
- (void)mouseEntered:(NSEvent*)event { if (mouseMoved) mouseMoved([self pointerOffset:event]); }
- (void)mouseMoved:(NSEvent*)event { if (mouseMoved) mouseMoved([self pointerOffset:event]); }
- (void)mouseExited:(NSEvent*)event { (void)event; if (mouseLeft) mouseLeft(); }
- (void)mouseDown:(NSEvent*)event { if (mousePressed) mousePressed([self pointerOffset:event]); }
- (void)mouseDragged:(NSEvent*)event { if (mouseMoved) mouseMoved([self pointerOffset:event]); }
- (void)mouseUp:(NSEvent*)event {
    if (mouseReleased) mouseReleased();
    [self mouseMoved:event];
}
@end

namespace desktop {
namespace {
using sequence::Rect;
constexpr auto title = "DirectMusic Producer";
constexpr float width = 411, left = 62, top = 24, textWidth = width - left - 18 - 12;
constexpr float scrollWidth = 8, maximumVisibleHeight = 270;

NSRect nativeRect(Rect bounds) { return NSMakeRect(bounds.x, bounds.y, bounds.width, bounds.height); }
}

struct FileOutputWarningWindow::Impl {
    Impl(std::string path, std::string detail)
        : message("Not all FileOutput DMOs were started successfully. The following files may be in use by another "
                  "application or marked as read-only:\n" + std::move(path) + "\n" + std::move(detail)),
          messageHeight(static_cast<float>(fileOutputWarningMessageHeight(message, textWidth))),
          visibleText{left, top, textWidth, std::min(messageHeight, maximumVisibleHeight)},
          bar{width - 18 - scrollWidth, top, scrollWidth, visibleText.height},
          bounds{0, 0, width, visibleText.bottom() + 19 + 42}, button{width - 91, bounds.height - 34, 75, 23},
          surface([this](auto& painter) { paint(painter); },
              {.unavailableMessage = "FileOutput warning unavailable",
               .failureVariable = "PRODUCER_FILE_OUTPUT_WARNING_SURFACE_FAILURE",
               .surfaceName = "FileOutput warning", .stackBelowSubviews = true}) {
        text = addClassicDialogLabel(root, {left, top, textWidth, messageHeight}, message.c_str());
        ok.title = @"OK";
        ok.frame = nativeRect(button);
        ok.buttonType = NSButtonTypeMomentaryPushIn;
        ok.focusRingType = NSFocusRingTypeNone;
        ok.target = ok;
        ok.action = @selector(invoke:);
        ok->activate = [this] { window.finish(0); };
        ok->redraw = [this] { surface.invalidate(button); };
        [root addSubview:ok];
        [ok release];
        if (maximumOffset() > 0) {
            auto* view = [[ProducerFileOutputScroller alloc] initWithFrame:nativeRect(bar)];
            view->mousePressed = [this](float point) { press(point); };
            view->mouseMoved = [this](float point) { move(point); };
            view->mouseLeft = [this] { pointer = -1; refreshScrollbar(); };
            view->mouseReleased = [this] { dragging = false; refreshScrollbar(); };
            view->scroll = [this](float delta) { scrollTo(offset + delta); };
            view->position = [this] { return offset / maximumOffset(); };
            [root addSubview:view];
            scroller = view;
            [view release];
        }
    }

    ~Impl() { window.close(); [root release]; }

    float maximumOffset() const { return messageHeight - visibleText.height; }

    Rect thumb() const {
        const auto height = std::clamp(std::round(visibleText.height * bar.height / messageHeight), 12.0f, bar.height);
        const auto start = maximumOffset() > 0 ? std::round(offset * (bar.height - height) / maximumOffset()) : 0.0f;
        return {bar.x, bar.y + start, bar.width, height};
    }

    bool thumbContains(float y) const {
        const auto knob = thumb();
        return y >= knob.y - bar.y && y < knob.bottom() - bar.y;
    }

    void refreshScrollbar() { surface.invalidate(bar); }

    void scrollTo(float position) {
        const auto next = std::clamp(std::round(position), 0.0f, maximumOffset());
        if (next == offset) return;
        offset = next;
        text.frame = nativeRect(messageBounds());
        surface.invalidate({visibleText.x, visibleText.y, bar.right() - visibleText.x, bar.height});
        if (scroller) NSAccessibilityPostNotification(scroller, NSAccessibilityValueChangedNotification);
    }

    void press(float point) {
        pointer = point;
        dragging = thumbContains(point);
        if (dragging) {
            dragStart = point;
            scrollStart = offset;
        } else scrollTo(offset + (point < thumb().y - bar.y ? -bar.height : bar.height));
        refreshScrollbar();
    }

    void move(float point) {
        pointer = point;
        const auto travel = bar.height - thumb().height;
        if (dragging && travel > 0) scrollTo(scrollStart + (point - dragStart) * maximumOffset() / travel);
        refreshScrollbar();
    }

    Rect messageBounds() const { return {left, top - offset, textWidth, messageHeight}; }

    bool attach(NSView* owner) {
        root.frame = owner.bounds;
        [owner addSubview:root];
        surface.attach(root, bounds);
        monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown | NSEventMaskScrollWheel
            handler:^NSEvent*(NSEvent* event) { return handle(event); }];
        [root.window makeFirstResponder:ok];
        return true;
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        surface.detach();
        [root removeFromSuperview];
    }

    NSEvent* handle(NSEvent* event) {
        if (event.window != root.window) return event;
        if (event.type == NSEventTypeScrollWheel) {
            const Rect range{visibleText.x, visibleText.y, bar.right() - visibleText.x, bar.height};
            const auto point = [root convertPoint:event.locationInWindow fromView:nil];
            if (!scroller || !NSPointInRect(point, nativeRect(range))) return event;
            scrollTo(offset - static_cast<float>(event.scrollingDeltaY * (event.hasPreciseScrollingDeltas ? 1 : 10)));
            return nil;
        }
        switch (event.keyCode) {
            case 36: case 49: case 53: case 76: window.finish(0); break;
            case 115: scrollTo(0); break;
            case 116: scrollTo(offset - bar.height); break;
            case 119: scrollTo(maximumOffset()); break;
            case 121: scrollTo(offset + bar.height); break;
            case 125: scrollTo(offset + 11); break;
            case 126: scrollTo(offset - 11); break;
            default: return event;
        }
        return nil;
    }

    void paint(sequence::Painter& painter) const {
        static const auto warning = sequence::bundledControlSvg("warning");
        paintFileOutputWarning(painter, {bounds, messageBounds(), visibleText, scroller ? bar : Rect{}, message,
            {button, {"OK", 11, true, false, ok->pressed != NO, true, root.window.firstResponder == ok}}}, warning);
        if (scroller) {
            ScrollbarPaint scrollbar{};
            scrollbar.track = bar;
            scrollbar.thumb = {thumb(), thumbContains(pointer), dragging};
            paintCompactScrollbar(painter, scrollbar);
        }
    }

    const std::string message;
    const float messageHeight;
    const Rect visibleText, bar, bounds, button;
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    ProducerClassicExactButton* ok = [ProducerClassicExactButton new];
    ProducerFileOutputScroller* scroller = nil;
    NSTextField* text = nil;
    float offset = 0, pointer = -1, dragStart = 0, scrollStart = 0;
    bool dragging = false;
    id monitor = nil;
    sequence::View surface;
    AppKitModalWindow window;
};

FileOutputWarningWindow::FileOutputWarningWindow(std::string path, std::string detail)
    : impl_(std::make_unique<Impl>(std::move(path), std::move(detail))) {}
FileOutputWarningWindow::~FileOutputWarningWindow() = default;

bool FileOutputWarningWindow::show(void* owner, std::function<void()> closed) {
    auto* content = impl_.get();
    return content->window.show(owner, title, static_cast<int>(content->bounds.width), static_cast<int>(content->bounds.height),
        [content](void* anchor) { return content->attach(static_cast<NSView*>(anchor)); },
        [content] { content->detach(); }, [closed = std::move(closed)](int) { if (closed) closed(); },
        AppKitModalCaption::system);
}

bool FileOutputWarningWindow::snapshot(const char* path) const {
    return impl_->window.visible() && snapshotClassicDialogView(impl_->root, path);
}

}
