#include "NativeOutputStatusControls.h"

#include "AppKitHorizontalScrollbar.h"
#include "ClassicButtonPaint.h"
#include "ClassicComboPaint.h"
#include "ClassicDialogControls_mac.h"
#include "NativeIconAssets.h"
#include "NativeToolbarLayout_mac.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <utility>
#include <vector>

namespace {

using Region = desktop::sequence::Rect;
using desktop::toolbarRegion;
using desktop::toolbarRect;
using desktop::visibleToolbarControl;
constexpr float leadingWidth = desktop::NativeOutputStatusControls::buttonWidth;
constexpr Region endNotesBounds{0, 4, leadingWidth - 1, 22};

}

@interface ProducerOutputStatusButton : ProducerClassicExactButton {
@public
    std::function<void()> alternate;
}
@end

@implementation ProducerOutputStatusButton
- (BOOL)isAccessibilityElement { return !NSIsEmptyRect(visibleToolbarControl(self)) && [super isAccessibilityElement]; }
- (NSRect)accessibilityFrame { return [self.window convertRectToScreen:[self convertRect:visibleToolbarControl(self) toView:nil]]; }
@end

@interface ProducerAllNotesOffButton : ProducerOutputStatusButton {
    BOOL alternateClick;
}
@end

@implementation ProducerAllNotesOffButton
- (void)mouseDown:(NSEvent*)event {
    if (event.modifierFlags & NSEventModifierFlagControl) {
        [self rightMouseDown:event];
        return;
    }
    [super mouseDown:event];
}
- (void)mouseUp:(NSEvent*)event {
    if (alternateClick) {
        [self rightMouseUp:event];
        return;
    }
    [super mouseUp:event];
}
- (void)rightMouseDown:(NSEvent*)event { (void)event; alternateClick = YES; }
- (void)rightMouseUp:(NSEvent*)event {
    if (alternateClick && NSMouseInRect([self convertPoint:event.locationInWindow fromView:nil], self.bounds, self.flipped))
        alternate();
    alternateClick = NO;
}
- (void)keyDown:(NSEvent*)event {
    if (event.keyCode == 51 || event.keyCode == 117) {
        alternate();
        return;
    }
    [super keyDown:event];
}
@end

@interface ProducerOutputChannelButton : ProducerOutputStatusButton {
@public
    std::function<void()> solo;
    BOOL muted;
@private
    NSTimer* pendingClick;
    BOOL pointerClick;
    NSInteger clickCount;
}
- (void)cancelPendingClick;
- (void)applyClick:(id)sender;
@end

@implementation ProducerOutputChannelButton
- (NSString*)accessibilityRole { return NSAccessibilityButtonRole; }
- (id)accessibilityValue { return @(muted); }
- (void)cancelPendingClick {
    [pendingClick invalidate];
    pendingClick = nil;
}
- (void)rightMouseDown:(NSEvent*)event {
    (void)event;
    [self cancelPendingClick];
    alternate();
}
- (void)mouseDown:(NSEvent*)event {
    pointerClick = !(event.modifierFlags & NSEventModifierFlagControl);
    if (!pointerClick) {
        [self rightMouseDown:event];
        return;
    }
    [super mouseDown:event];
}
- (void)mouseUp:(NSEvent*)event {
    clickCount = event.clickCount;
    [super mouseUp:event];
    pointerClick = NO;
}
- (void)invoke:(id)sender {
    (void)sender;
    if (!pointerClick) {
        activate();
        return;
    }
    if (pendingClick) {
        [self cancelPendingClick];
        if (clickCount > 1) {
            solo();
            return;
        }
        activate();
    }
    pendingClick = [NSTimer scheduledTimerWithTimeInterval:NSEvent.doubleClickInterval target:self
        selector:@selector(applyClick:) userInfo:nil repeats:NO];
}
- (void)applyClick:(id)sender {
    (void)sender;
    pendingClick = nil;
    if (activate) activate();
}
- (void)keyDown:(NSEvent*)event {
    if (event.keyCode == 120) {
        [self rightMouseDown:event];
        return;
    }
    if (event.keyCode == 36 || event.keyCode == 49 || event.keyCode == 76) {
        [self cancelPendingClick];
        if (event.modifierFlags & NSEventModifierFlagOption) solo();
        else activate();
        return;
    }
    [super keyDown:event];
}
@end

namespace desktop {

struct NativeOutputStatusControls::Impl {
    struct Channel {
        ProducerOutputChannelButton* button = [ProducerOutputChannelButton new];
        const std::string number;
        const float numberWidth;
        std::string name;
        Status status{};
        float peak = 0;

        explicit Channel(std::uint32_t channel, std::string nameText)
            : number(std::to_string(static_cast<std::uint64_t>(channel) + 1)),
              numberWidth(std::ceil(sequence::measureText(number, sequence::Font::serif, 12)) + 6),
              name(std::move(nameText)) {}
        ~Channel() {
            [button cancelPendingClick];
            [button removeFromSuperview];
            [button release];
        }
        void updateTitle() const {
            const auto title = "PChannel " + number + (name.empty() ? "" : " " + name)
                + (status.solo ? ", Solo" : status.blocked ? ", Muted" : "");
            button.title = [NSString stringWithUTF8String:title.c_str()];
            button->muted = status.muted;
        }
        void paint(sequence::Painter& painter, Region bounds) const {
            const auto over = button->hovered == YES, down = button->pressed == YES;
            const auto pressed = status.blocked || down;
            const auto bright = pressed ? 0xff737373 : 0xfffefefe;
            const auto dark = pressed ? 0xfffefefe : 0xff686868;
            painter.fill(bounds, over || down ? 0xffc4ddf4 : status.blocked ? 0xffe4e4e4 : 0xffececec);
            painter.fill({bounds.x, bounds.y, bounds.width, 1}, bright);
            painter.fill({bounds.x, bounds.y, 1, bounds.height}, bright);
            painter.fill({bounds.x, bounds.bottom() - 1, bounds.width, 1}, dark);
            painter.fill({bounds.right() - 1, bounds.y, 1, bounds.height}, dark);
            const auto width = std::min(numberWidth, bounds.width - 6);
            const Region numberArea{bounds.x + 3, bounds.y + 3, width, bounds.height - 6};
            const auto level = std::clamp((20.f * std::log10(std::max(peak, 0.001f)) + 60.f) / 60.f, 0.f, 1.f);
            if (level > 0)
                painter.fill({numberArea.x, numberArea.y, std::max(1.f, std::round(width * level)), numberArea.height}, 0xffffff00);
            const auto ink = status.blocked ? 0xfff5f5f5 : 0xff000000;
            painter.text(numberArea, number, sequence::Font::serif, 12, ink);
            if (!name.empty()) painter.text({numberArea.right(), numberArea.y, bounds.right() - 3 - numberArea.right(),
                numberArea.height}, name, sequence::Font::serif, 12, ink);
            if (button.window.firstResponder == button)
                paintClassicFocusDots(painter, {bounds.x + 2, bounds.y + 2, bounds.width - 4, bounds.height - 4}, 0xff000000);
        }
    };

    Actions actions;
    int offset = 0;
    ProducerClassicDialogView* clip = [ProducerClassicDialogView new];
    ProducerClassicDialogView* body = [ProducerClassicDialogView new];
    ProducerClassicDialogView* viewport = [ProducerClassicDialogView new];
    ProducerClassicDialogView* channelStrip = [ProducerClassicDialogView new];
    ProducerAllNotesOffButton* endNotes = [ProducerAllNotesOffButton new];
    std::map<std::uint32_t, std::unique_ptr<Channel>> channels;
    std::vector<const Channel*> ordered;
    id keyMonitor = nil;
    sequence::View surface{[this](auto& painter) { paint(painter); }, {
        .failureVariable = "PRODUCER_OUTPUT_METERS_SURFACE_FAILURE", .surfaceName = "Output Status channel meters",
        .stackBelowSubviews = true}};
    AppKitHorizontalScrollbar scrollbar{"Output Status horizontal scroll",
        [this](int value) { offset = value; layout(); }, AppKitHorizontalScrollbar::WheelAxis::both, "Output Status scrollbar"};

    explicit Impl(Actions handlers) : actions(std::move(handlers)) {
        clip.clipsToBounds = YES;
        viewport.clipsToBounds = YES;
        [clip addSubview:body];
        [body addSubview:viewport];
        [viewport addSubview:channelStrip];
        configure(endNotes, @"All Notes Off", @"All Notes Off. Right-click to remove all status buttons.", actions.allNotesOff);
        endNotes->alternate = actions.clear;
        endNotes.frame = toolbarRect(endNotesBounds);
        endNotes->redraw = [this] { surface.invalidate(endNotesBounds); };
        [body addSubview:endNotes];
    }

    ~Impl() {
        detach();
        channels.clear();
        [endNotes release];
        [channelStrip release];
        [viewport release];
        [body release];
        [clip release];
    }

    static void configure(ProducerOutputStatusButton* button, NSString* title, NSString* tooltip, std::function<void()> fire) {
        button.title = title;
        button.toolTip = tooltip;
        button.buttonType = NSButtonTypeMomentaryPushIn;
        button.focusRingType = NSFocusRingTypeNone;
        button.target = button;
        button.action = @selector(invoke:);
        button->activate = std::move(fire);
    }

    void detach() {
        if (keyMonitor) [NSEvent removeMonitor:std::exchange(keyMonitor, nil)];
        scrollbar.detach();
        surface.detach();
        [clip removeFromSuperview];
    }

    void reflow() {
        ordered.clear();
        ordered.reserve(channels.size());
        for (const auto& [identifier, channel] : channels) {
            (void)identifier;
            channel->button.frame = NSMakeRect(ordered.size() * buttonWidth, 4, buttonWidth - 1, 22);
            ordered.push_back(channel.get());
        }
        layout();
    }

    void layout() {
        const auto area = toolbarRegion(body.bounds);
        if (!body.window || area.empty()) return;
        const auto width = std::max(0.f, area.width - leadingWidth);
        const auto stripWidth = static_cast<int>(channels.size()) * buttonWidth;
        offset = std::clamp(offset, 0, std::max(0, stripWidth - static_cast<int>(width)));
        viewport.frame = NSMakeRect(leadingWidth, 0, width, std::min<float>(rowHeight, area.height));
        channelStrip.frame = NSMakeRect(-offset, 0, stripWidth, rowHeight);
        surface.attach(body, area);
        surface.invalidate(area);
        if (area.height >= rowHeight + scrollbarHeight)
            scrollbar.attach(body, {leadingWidth, 0, width, area.height},
                {leadingWidth, area.height - scrollbarHeight, width, scrollbarHeight}, stripWidth, offset);
        else scrollbar.detach();
    }

    void watchShortcuts() {
        if (keyMonitor) return;
        keyMonitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) {
                auto* current = NSApp.keyWindow;
                if (!current || current != body.window || event.keyCode != 49
                    || !(event.modifierFlags & NSEventModifierFlagOption)) return event;
                auto* responder = current.firstResponder;
                if (![responder isKindOfClass:ProducerOutputChannelButton.class]) return event;
                auto* button = static_cast<ProducerOutputChannelButton*>(responder);
                if (![button isDescendantOf:channelStrip]) return event;
                [button cancelPendingClick];
                button->solo();
                return nil;
            }];
    }

    void refresh(const Channel& channel) {
        const auto clipBounds = toolbarRegion(viewport.frame);
        const auto frame = toolbarRegion(channel.button.frame);
        const auto visible = Region{frame.x + leadingWidth - offset, frame.y, frame.width, frame.height}.intersect(clipBounds);
        if (!visible.empty()) surface.invalidate(visible);
    }

    void paint(sequence::Painter& painter) const {
        const auto area = toolbarRegion(viewport.frame);
        const auto dirty = painter.dirty().intersect(area);
        if (!dirty.empty()) painter.clip(area, [&] {
            const auto count = static_cast<int>(ordered.size());
            const auto first = std::clamp(static_cast<int>(std::floor((dirty.x - leadingWidth + offset) / buttonWidth)), 0, count);
            const auto end = std::clamp(static_cast<int>(std::ceil((dirty.right() - leadingWidth + offset) / buttonWidth)), first, count);
            for (auto index = first; index < end; ++index) {
                const auto channel = ordered[static_cast<std::size_t>(index)];
                auto bounds = toolbarRegion(channel->button.frame);
                bounds.x += leadingWidth - offset;
                channel->paint(painter, bounds);
            }
        });
        const auto pressed = endNotes->pressed == YES, hovered = endNotes->hovered == YES;
        const auto button = endNotesBounds;
        const auto x = button.x + std::floor((button.width - button.height) / 2);
        if (pressed || hovered)
            paintClassicButtonFace(painter, {x, button.y, button.height, button.height}, {.hovered = hovered, .pressed = pressed});
        if (body.window.firstResponder == endNotes)
            painter.outline({x + 2, button.y + 2, button.height - 4, button.height - 4}, 0xff245887);
        const auto shift = pressed ? 1 : 0;
        paintToolbarIcon(painter, {button.x + std::floor((button.width - 16) / 2) + shift,
            button.y + std::floor((button.height - 16) / 2) + shift, 16, 16}, "all-notes-off", IconState::normal);
    }
};

NativeOutputStatusControls::NativeOutputStatusControls(Actions actions) : impl_(std::make_unique<Impl>(std::move(actions))) {}
NativeOutputStatusControls::~NativeOutputStatusControls() = default;
void NativeOutputStatusControls::attach(void* host, Region frame, Region clip, bool insideHost) {
    if (placeToolbarContent(static_cast<NSView*>(host), impl_->clip, impl_->body, frame, clip, insideHost)) {
        impl_->layout();
        impl_->watchShortcuts();
    } else detach();
}
void NativeOutputStatusControls::detach() { impl_->detach(); }
void NativeOutputStatusControls::addChannel(std::uint32_t identifier, std::string name) {
    if (impl_->channels.contains(identifier)) return;
    auto channel = std::make_unique<Impl::Channel>(identifier, std::move(name));
    auto* state = channel.get();
    auto* owner = impl_.get();
    Impl::configure(channel->button, @"", @"Click to mute. Double-click to solo. Right-click to rename. Alt+Space solos and F2 renames.",
        [owner, identifier] { owner->actions.mute(identifier); });
    channel->button->alternate = [owner, identifier] { owner->actions.rename(identifier); };
    channel->button->solo = [owner, identifier] { owner->actions.solo(identifier); };
    channel->button->redraw = [owner, state] { owner->refresh(*state); };
    channel->updateTitle();
    [owner->channelStrip addSubview:channel->button];
    owner->channels.emplace(identifier, std::move(channel));
}
void NativeOutputStatusControls::setChannelName(std::uint32_t id, std::string name) {
    const auto found = impl_->channels.find(id);
    if (found == impl_->channels.end()) return;
    auto& channel = *found->second;
    channel.name = std::move(name);
    channel.updateTitle();
    impl_->refresh(channel);
}
void NativeOutputStatusControls::setStatus(std::uint32_t id, Status status, bool discard) {
    auto& channel = *impl_->channels.at(id);
    const auto peak = status.blocked || discard ? 0.f : std::max(status.peak, channel.peak * .72f);
    const auto displayPeak = peak < .001f ? 0.f : peak;
    const auto changed = channel.status.muted != status.muted || channel.status.blocked != status.blocked || channel.status.solo != status.solo;
    channel.status = status;
    if (changed) channel.updateTitle();
    if (changed || displayPeak != channel.peak) {
        channel.peak = displayPeak;
        impl_->refresh(channel);
    }
}
void NativeOutputStatusControls::layoutChannels() { impl_->reflow(); }
void NativeOutputStatusControls::clear() {
    impl_->ordered.clear();
    impl_->channels.clear();
    impl_->offset = 0;
    impl_->layout();
}
std::optional<std::uint32_t> NativeOutputStatusControls::focusedChannel() const {
    auto* focused = impl_->body.window.firstResponder;
    for (const auto& [id, cell] : impl_->channels)
        if (cell->button == focused) return id;
    return std::nullopt;
}
void NativeOutputStatusControls::restoreChannelFocus(std::uint32_t id) {
    const auto found = impl_->channels.find(id);
    if (found == impl_->channels.end()) return;
    auto* button = found->second->button;
    if (button.window.isKeyWindow && !NSIsEmptyRect(visibleToolbarControl(button)))
        [button.window makeFirstResponder:button];
}
void* NativeOutputStatusControls::ownerView() const { return impl_->body; }
bool NativeOutputStatusControls::displayed() const { return impl_->body.window.isVisible; }
bool NativeOutputStatusControls::allNotesOffHovered() const {
    auto* button = impl_->endNotes;
    return button->hovered || button.window.firstResponder == button;
}

}
