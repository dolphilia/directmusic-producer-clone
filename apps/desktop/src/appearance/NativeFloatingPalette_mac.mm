#include "NativeFloatingPalette.h"

#include "ClassicDialogControls_mac.h"
#include "FloatingPalettePaint.h"
#include "../sequence/SequenceView.h"

#include <windowhost/macos.h>

#include <cmath>
#include <cstdio>
#include <utility>

namespace {

constexpr float frameInset = 3;
constexpr float captionHeight = 17;
constexpr float contentX = 6;
constexpr float contentY = frameInset + captionHeight + 2;
constexpr float closeSize = 14;

desktop::sequence::Point screenPoint(NSEvent* event) {
    const auto point = event.window ? [event.window convertPointToScreen:event.locationInWindow] : NSEvent.mouseLocation;
    return {static_cast<float>(std::round(point.x)),
        static_cast<float>(std::round(NSMaxY(NSScreen.screens.firstObject.frame) - point.y))};
}

class FloatingPaletteHost {
public:
    using Window = desktop::NativeAppKitWindow;
    using Rect = desktop::sequence::Rect;

    FloatingPaletteHost(Window::Options options, NSView* parent, const std::string& title,
                        std::function<void()> close, std::function<void()> layout, bool useWindowHost)
        : parent_(parent) {
        if (useWindowHost && createHosted(options.bounds, title, close, layout)) {
            std::fprintf(stderr, "%s palette: libwindowhost\n", title.c_str());
        } else {
            if (useWindowHost) std::fprintf(stderr, "%s palette: libwindowhost creation failed\n", title.c_str());
            appKit_.emplace(options, std::move(close), std::move(layout), std::function<void()>{});
            appKit_->setTitle(title);
        }
    }

    NSView* contentView() const {
        return appKit_ ? static_cast<NSView*>(appKit_->contentView()) : wh_macos_content_view(window_.get());
    }

    Rect contentBounds() const {
        if (appKit_) return appKit_->contentBounds();
        auto* window = wh_macos_window(window_.get());
        if (!window) return {};
        const auto content = [window contentRectForFrameRect:window.frame];
        return {static_cast<float>(NSMinX(content)), static_cast<float>(screenTop() - NSMaxY(content)),
                static_cast<float>(NSWidth(content)), static_cast<float>(NSHeight(content))};
    }

    void setContentBounds(Rect bounds) {
        if (appKit_) {
            appKit_->setContentBounds(bounds);
            return;
        }
        const auto old = contentBounds();
        if (old.width != bounds.width || old.height != bounds.height)
            wh_window_set_content_size(window_.get(), bounds.width, bounds.height);
        wh_macos_set_content_origin(window_.get(), bounds.x, screenTop() - bounds.y - bounds.height);
    }

    void setKeyWindowChangedCallback(std::function<void(bool)> callback) {
        if (appKit_) appKit_->setKeyWindowChangedCallback(std::move(callback));
        else events_->keyChanged = std::move(callback);
    }

    void setShown(bool shown) {
        if (appKit_) {
            appKit_->setShown(shown);
            if (shown) appKit_->attachToOwner(parent_);
        } else {
            wh_window_set_shown(window_.get(), shown);
        }
    }

    bool isVisible() const { return appKit_ ? appKit_->isVisible() : wh_macos_window(window_.get()).visible; }

    void activate(NSView* view) {
        if (appKit_) appKit_->activate(view);
        else if (wh_window_request_focus(window_.get()) == WH_OK)
            [wh_macos_window(window_.get()) makeFirstResponder:view];
    }

    void prepareToClose() {
        if (appKit_) appKit_->prepareToClose();
        else {
            events_->close = {};
            window_.reset();
        }
    }

private:
    struct Events : std::enable_shared_from_this<Events> {
        std::function<void()> close, layout;
        std::function<void(bool)> keyChanged;
        bool key = false;

        static void receive(wh_window* window, const wh_event* event, void* userdata) {
            auto& self = *static_cast<Events*>(userdata);
            if (event->kind == WH_METRICS_CHANGED) self.layout();
            else if (event->kind == WH_STATE_CHANGED && self.key != event->state.focused) {
                self.key = event->state.focused;
                if (self.keyChanged) self.keyChanged(self.key);
            } else if (event->kind == WH_CLOSE_REQUESTED) {
                wh_window_resolve_close(window, event->state.pending_close, WH_CLOSE_CANCEL);
                const auto weak = self.weak_from_this();
                dispatch_async(dispatch_get_main_queue(), ^{
                    if (const auto live = weak.lock(); live && live->close) live->close();
                });
            }
        }
    };

    bool createHosted(Rect bounds, const std::string& title, const std::function<void()>& close,
                      const std::function<void()>& layout) {
        wh_context* context = nullptr;
        if (wh_context_create(&context) != WH_OK) return false;
        context_.reset(context);
        events_ = std::make_shared<Events>();
        events_->close = close;
        events_->layout = layout;
        const wh_window_options options{.title = title.c_str(), .width = bounds.width, .height = bounds.height,
            .owner = nullptr, .handler = Events::receive, .userdata = events_.get()};
        wh_window* window = nullptr;
        if (wh_macos_palette_create(context_.get(), parent_.window, &options, &window) != WH_OK) return false;
        window_.reset(window);
        setContentBounds(bounds);
        return true;
    }

    static CGFloat screenTop() { return NSMaxY(NSScreen.screens.firstObject.frame); }

    NSView* parent_;
    std::optional<Window> appKit_;
    std::shared_ptr<Events> events_;
    std::unique_ptr<wh_context, decltype(&wh_context_destroy)> context_{nullptr, wh_context_destroy};
    std::unique_ptr<wh_window, decltype(&wh_window_destroy)> window_{nullptr, wh_window_destroy};
};

}

@interface ProducerFloatingPaletteView : NSView {
@public
    std::function<bool(NSPoint)> isCaption;
    std::function<bool(NSPoint)> isGrip;
    std::function<void(desktop::sequence::Point)> beginDrag, drag, finishDrag;
    std::function<void()> dock;
    std::function<bool()> cancelDrag;
    BOOL preserveContentFocus;
}
@end

@implementation ProducerFloatingPaletteView
- (BOOL)isFlipped { return YES; }
- (BOOL)acceptsFirstMouse:(NSEvent*)event { (void)event; return YES; }
- (BOOL)acceptsFirstResponder { return YES; }
- (void)resetCursorRects {
    const auto b = self.bounds;
    [self addCursorRect:NSMakeRect(frameInset, frameInset, NSWidth(b) - 2 * frameInset, captionHeight)
                  cursor:NSCursor.openHandCursor];
    [self addCursorRect:NSMakeRect(0, 0, contentX, NSHeight(b)) cursor:NSCursor.openHandCursor];
    [self addCursorRect:NSMakeRect(NSMaxX(b) - contentX, 0, contentX, NSHeight(b)) cursor:NSCursor.openHandCursor];
}
- (void)mouseDown:(NSEvent*)event {
    if (event.modifierFlags & NSEventModifierFlagControl) return;
    const auto point = [self convertPoint:event.locationInWindow fromView:nil];
    if (event.clickCount == 2 && isCaption(point)) {
        dock();
    } else if (isGrip(point)) {
        if (!preserveContentFocus) [self.window makeFirstResponder:self];
        beginDrag(screenPoint(event));
    }
}
- (void)mouseDragged:(NSEvent*)event { drag(screenPoint(event)); }
- (void)mouseUp:(NSEvent*)event { finishDrag(screenPoint(event)); }
- (void)keyDown:(NSEvent*)event {
    if (event.keyCode == 53 && cancelDrag()) return;
    [super keyDown:event];
}
@end

namespace desktop {

struct NativeFloatingPalette::Impl {
    const std::string title;
    Actions actions;
    struct Drag {
        sequence::Rect bounds;
        sequence::Point start;
    };
    std::optional<Drag> drag;
    id dragKeys = nil;
    ProducerFloatingPaletteView* root = [ProducerFloatingPaletteView new];
    ProducerClassicDialogView* content = nil;
    ProducerClassicExactButton* close = [ProducerClassicExactButton new];
    const std::string closeIcon = sequence::bundledControlSvg("palette-close");
    sequence::View surface{[this](auto& painter) { paint(painter); }, {
        .failureVariable = "PRODUCER_FLOATING_PALETTE_SURFACE_FAILURE",
        .surfaceName = "Floating palette frame", .stackBelowSubviews = true}};
    FloatingPaletteHost window;

    Impl(NativeAppKitWindow::Options options, NSView* parent, std::string caption, Actions callbacks)
        : title(std::move(caption)), actions(std::move(callbacks)),
          window(options, parent, title, [this] { actions.close(); }, [this] { layout(); }, actions.useWindowHost) {
        window.setKeyWindowChangedCallback([this](bool) { surface.invalidate(bounds()); });
        auto* host = window.contentView();
        root.frame = host.bounds;
        root.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
        root->isCaption = [this](NSPoint point) { return NSPointInRect(point, cocoaRect(captionBounds())); };
        root->isGrip = [this](NSPoint point) {
            const auto b = root.bounds;
            return root->isCaption(point) || (NSPointInRect(point, b) && !NSPointInRect(point, NSInsetRect(b, contentX, 2)));
        };
        root->beginDrag = [this](sequence::Point start) {
            drag.emplace(Drag{window.contentBounds(), start});
            if (actions.fullContent && !dragKeys) {
                dragKeys = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
                    handler:^NSEvent*(NSEvent* event) {
                        if (event.keyCode == 53 && cancelDrag()) return nil;
                        return event;
                    }];
            }
            [NSCursor.closedHandCursor set];
        };
        root->drag = [this](sequence::Point screen) { move(screen, false); };
        root->finishDrag = [this](sequence::Point screen) { move(screen, true); };
        root->dock = actions.dock;
        root->cancelDrag = [this] { return cancelDrag(); };
        root->preserveContentFocus = actions.fullContent ? YES : NO;
        [host addSubview:root];
        if (actions.fullContent) {
            content = [ProducerClassicDialogView new];
            [root addSubview:content];
        }
        close.title = [NSString stringWithUTF8String:("Close " + title).c_str()];
        close.buttonType = NSButtonTypeMomentaryPushIn;
        close.focusRingType = NSFocusRingTypeNone;
        close.target = close;
        close.action = @selector(invoke:);
        close->activate = actions.close;
        close->redraw = [this] { surface.invalidate(closeBounds()); };
        [root addSubview:close];
        layout();
    }

    ~Impl() {
        stopMonitoringDragKeys();
        window.prepareToClose();
        actions.placeContent(nullptr, {});
        surface.detach();
        [root removeFromSuperview];
        [close release];
        [content release];
        [root release];
    }

    static NSRect cocoaRect(sequence::Rect rect) { return NSMakeRect(rect.x, rect.y, rect.width, rect.height); }

    sequence::Rect bounds() const {
        const auto size = root.bounds.size;
        return {0, 0, static_cast<float>(size.width), static_cast<float>(size.height)};
    }

    sequence::Rect captionBounds() const { return {frameInset, frameInset, bounds().width - 2 * frameInset, captionHeight}; }
    sequence::Rect closeBounds() const {
        const auto caption = captionBounds();
        return {caption.right() - 2 - closeSize, caption.y + std::floor((caption.height - closeSize) / 2),
            closeSize, closeSize};
    }

    sequence::Rect barBounds() const {
        const auto b = bounds();
        return {contentX, contentY, b.width - 2 * contentX, b.height - contentY - frameInset};
    }

    void layout() {
        const auto b = bounds();
        if (b.empty()) return;
        close.frame = cocoaRect(closeBounds());
        surface.attach(root, b);
        const auto bar = barBounds();
        if (content) {
            content.frame = cocoaRect(bar);
            actions.placeContent(content, {0, 0, bar.width, bar.height});
        } else {
            actions.placeContent(root, {bar.x + 6, bar.y, bar.width - 11, bar.height});
        }
        [root.window invalidateCursorRectsForView:root];
    }

    void paint(sequence::Painter& painter) const {
        const auto caption = captionBounds();
        const auto button = closeBounds();
        const auto bar = barBounds();
        paintFloatingPaletteFrame(painter, bounds(), caption,
            {caption.x + 4, caption.y, button.x - 3 - caption.x - 4, caption.height},
            title, NativeAppKitWindow::hasKeyWindow(root));
        paintFloatingPaletteClose(painter, button, closeIcon, close->pressed == YES, close.window.firstResponder == close);
        painter.fill(bar, 0xffeeeeee);
        painter.fill({bar.x, bar.y, bar.width, 1}, 0xfffafafa);
        painter.fill({bar.x, bar.bottom() - 1, bar.width, 1}, 0xffadadad);
        painter.fill({bar.right() - 1, bar.y, 1, bar.height}, 0xffadadad);
        if (content) {
            const sequence::Rect frame{bar.x - 1, bar.y - 1, bar.width + 2, bar.height + 2};
            painter.outline(frame, 0xffd9d9d9);
            painter.fill({frame.x, frame.y, frame.width, 1}, 0xff737373);
            painter.fill({frame.x, frame.y, 1, frame.height}, 0xff737373);
        }
    }

    void stopMonitoringDragKeys() {
        if (dragKeys) [NSEvent removeMonitor:std::exchange(dragKeys, nil)];
    }

    bool cancelDrag() {
        const auto previous = std::exchange(drag, std::nullopt);
        if (!previous) return false;
        stopMonitoringDragKeys();
        [NSCursor.openHandCursor set];
        actions.dragEnded();
        window.setContentBounds(previous->bounds);
        return true;
    }

    void move(sequence::Point screen, bool finished) {
        if (!drag) return;
        const auto state = *drag;
        const auto dx = screen.x - state.start.x, dy = screen.y - state.start.y;
        if (finished) {
            drag.reset();
            stopMonitoringDragKeys();
            [NSCursor.openHandCursor set];
            actions.dragEnded();
        }
        if (dx == 0 && dy == 0 && !finished) return;
        auto rect = state.bounds;
        rect.x += dx;
        rect.y += dy;
        window.setContentBounds(rect);
        const auto gripX = static_cast<int>(state.start.x - state.bounds.x - contentX);
        const auto bar = barBounds();
        const auto offset = static_cast<int>(bar.y + bar.height / 2 - (state.start.y - state.bounds.y));
        if (!finished) actions.dragged(screen, gripX, offset);
        else if (dx != 0 || dy != 0) actions.dropped(screen, gripX, offset);
    }
};

NativeFloatingPalette::NativeFloatingPalette(NativeAppKitWindow::Options options, void* owner, std::string title, Actions actions)
    : impl_(std::make_unique<Impl>(options, static_cast<NSView*>(owner), std::move(title), std::move(actions))) {}
NativeFloatingPalette::~NativeFloatingPalette() = default;
sequence::Rect NativeFloatingPalette::bounds() const { return impl_->window.contentBounds(); }
void NativeFloatingPalette::setBounds(sequence::Rect bounds) { impl_->window.setContentBounds(bounds); }
bool NativeFloatingPalette::visible() const { return impl_->window.isVisible(); }
bool NativeFloatingPalette::active() const { return NativeAppKitWindow::hasKeyWindow(impl_->root); }
bool NativeFloatingPalette::dragging() const { return impl_->drag.has_value(); }
void NativeFloatingPalette::show(bool visible) {
    if (!visible) {
        impl_->cancelDrag();
        impl_->actions.placeContent(nullptr, {});
    }
    impl_->window.setShown(visible);
    if (visible) impl_->layout();
}
void NativeFloatingPalette::activate() { impl_->window.activate(impl_->root); }
void NativeFloatingPalette::refreshContent() { if (visible()) impl_->layout(); }

}
