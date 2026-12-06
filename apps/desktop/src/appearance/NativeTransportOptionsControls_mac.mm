#include "NativeTransportOptionsControls.h"

#include "ClassicButtonPaint.h"
#include "ClassicDialogControls_mac.h"
#include "NativeIconAssets.h"
#include "NativeToolbarLayout_mac.h"

#include <array>
#include <cmath>
#include <utility>

namespace {

using Region = desktop::sequence::Rect;

constexpr Region choiceFrame{0, 5, 148, 19};
constexpr std::array buttonFrames{Region{150, 5, 22, 20}, Region{173, 5, 22, 20},
    Region{196, 5, 22, 20}, Region{219, 5, 22, 20}};
constexpr std::array titles{"Metronome", "Play Cursor", "Toggle MIDI", "MIDI/Performance..."};
constexpr std::array tooltips{"Toggle Metronome. Right-click to set options.", "Toggle Play Cursor",
    "Toggle MIDI", "MIDI/Performance Options..."};
constexpr std::array icons{"metronome", "play-cursor", "midi-monitor", "midi-performance"};

}

@interface ProducerTransportOptionButton : ProducerClassicExactButton {
@public
    BOOL toggleable, selected;
    std::function<void()> options;
}
@end

@implementation ProducerTransportOptionButton
- (BOOL)isAccessibilityElement {
    return !NSIsEmptyRect(desktop::visibleToolbarControl(self)) && [super isAccessibilityElement];
}
- (NSRect)accessibilityFrame {
    return [self.window convertRectToScreen:[self convertRect:desktop::visibleToolbarControl(self) toView:nil]];
}
- (id)accessibilityValue { return toggleable ? @(selected) : nil; }
- (void)mouseDown:(NSEvent*)event {
    if (!(event.modifierFlags & NSEventModifierFlagControl)) [super mouseDown:event];
    else [self rightMouseDown:event];
}
- (void)rightMouseDown:(NSEvent*)event {
    if (self.enabled && options) options();
    else [super rightMouseDown:event];
}
- (void)keyDown:(NSEvent*)event {
    const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
        | NSEventModifierFlagOption | NSEventModifierFlagShift);
    if (options && self.enabled && event.keyCode == 109 && modifiers == NSEventModifierFlagShift) {
        options();
        return;
    }
    if (event.keyCode == 49 && modifiers == 0 && toggleable) {
        [self invoke:self];
        return;
    }
    [super keyDown:event];
}
@end

namespace desktop {

struct NativeTransportOptionsControls::Impl {
    Actions actions;
    ProducerClassicDialogView* clip = [ProducerClassicDialogView new];
    ProducerClassicDialogView* body = [ProducerClassicDialogView new];
    std::array<ProducerTransportOptionButton*, buttonFrames.size()> buttons{};
    sequence::View surface{[this](auto& painter) { paint(painter); }, {
        .failureVariable = "PRODUCER_TRANSPORT_OPTIONS_SURFACE_FAILURE", .surfaceName = "Transport Options toolbar",
        .stackBelowSubviews = true}};
    NativeToolbarChoice paths{"Default AudioPath", "Select the default AudioPath.",
        [this](int id) { if (actions.audioPath) actions.audioPath(id); },
        [this](auto area) { surface.invalidate(area); }};

    Impl() {
        clip.clipsToBounds = YES;
        [clip addSubview:body];
        for (std::size_t index = 0; index < buttons.size(); ++index) {
            auto* button = [ProducerTransportOptionButton new];
            buttons[index] = button;
            button.title = [NSString stringWithUTF8String:titles[index]];
            button.toolTip = [NSString stringWithUTF8String:tooltips[index]];
            button.buttonType = NSButtonTypeMomentaryPushIn;
            button.focusRingType = NSFocusRingTypeNone;
            button.target = button;
            button.action = @selector(invoke:);
            button->toggleable = index != static_cast<std::size_t>(Control::performance);
            button->redraw = [this, index] { surface.invalidate(buttonFrames[index]); };
            button->activate = [this, index] { activate(static_cast<Control>(index)); };
            button.frame = toolbarRect(buttonFrames[index]);
            [body addSubview:button];
            [button release];
        }
        buttons[0]->options = [this] { if (actions.metronomeOptions) actions.metronomeOptions(); };
    }

    ~Impl() {
        detach();
        [body release];
        [clip release];
    }

    void detach() {
        paths.dismiss();
        surface.detach();
        [clip removeFromSuperview];
    }

    void setToggle(Control control, bool toggled) {
        const auto index = static_cast<std::size_t>(control);
        auto* button = buttons[index];
        if (button->selected == toggled) return;
        button->selected = toggled;
        surface.invalidate(buttonFrames[index]);
    }

    void activate(Control control) {
        if (control == Control::performance) {
            if (actions.performanceOptions) actions.performanceOptions();
        } else {
            const bool next = !buttons[static_cast<std::size_t>(control)]->selected;
            setToggle(control, next);
            if (actions.toggled) actions.toggled(control, next);
        }
    }

    void paint(sequence::Painter& painter) const {
        paths.paint(painter);
        for (std::size_t index = 0; index < buttons.size(); ++index) {
            auto* button = buttons[index];
            const auto b = buttonFrames[index];
            const auto enabled = button.enabled == YES;
            const auto hovered = enabled && button->hovered;
            const auto pressed = (enabled && button->pressed) || button->selected;
            const auto face = Region{b.x + 1, b.y, b.height, b.height};
            if (hovered || pressed)
                paintClassicButtonFace(painter, face, {.enabled = enabled, .hovered = hovered, .pressed = pressed});
            if (button.window.firstResponder == button)
                painter.outline({face.x + 2, face.y + 2, face.width - 4, face.height - 4}, 0xff245887);
            const auto shift = pressed ? 1 : 0;
            paintToolbarIcon(painter, {b.x + 3 + shift, b.y + 2 + shift, 16, 16}, icons[index],
                enabled ? IconState::normal : IconState::disabled);
        }
    }
};

NativeTransportOptionsControls::NativeTransportOptionsControls() : impl_(std::make_unique<Impl>()) {}
NativeTransportOptionsControls::~NativeTransportOptionsControls() = default;
void NativeTransportOptionsControls::connect(Actions actions) { impl_->actions = std::move(actions); }
void NativeTransportOptionsControls::attach(void* host, sequence::Rect frame, sequence::Rect clip, bool insideHost) {
    if (!placeToolbarContent(static_cast<NSView*>(host), impl_->clip, impl_->body, frame, clip, insideHost)) {
        impl_->detach();
        return;
    }
    impl_->paths.place(impl_->body, choiceFrame);
    impl_->surface.attach(impl_->body, {0, 0, frame.width, frame.height});
}
void NativeTransportOptionsControls::setAudioPaths(std::vector<NativeToolbarChoice::Item> items, int selected) {
    impl_->paths.setItems(std::move(items), selected);
}
void NativeTransportOptionsControls::showAudioPaths() { impl_->paths.show(); }
std::string NativeTransportOptionsControls::audioPathCaption() const { return impl_->paths.caption(); }
void NativeTransportOptionsControls::setToggle(Control control, bool toggled) { impl_->setToggle(control, toggled); }
bool NativeTransportOptionsControls::toggle(Control control) const { return impl_->buttons[static_cast<std::size_t>(control)]->selected; }
void NativeTransportOptionsControls::setMetronomeEnabled(bool enabled) {
    if (impl_->buttons[0].enabled == enabled) return;
    impl_->buttons[0].enabled = enabled;
    impl_->surface.invalidate(buttonFrames[0]);
}
bool NativeTransportOptionsControls::displayed() const { return impl_->body.window.isVisible; }
std::string NativeTransportOptionsControls::hoverHelp() const {
    if (!displayed()) return {};
    for (auto* button : impl_->buttons)
        if (button->hovered) return button.toolTip.UTF8String;
    for (auto* button : impl_->buttons)
        if (button.window.firstResponder == button) return button.toolTip.UTF8String;
    return {};
}
void* NativeTransportOptionsControls::ownerView() const { return impl_->body.window ? impl_->body : nullptr; }

}
