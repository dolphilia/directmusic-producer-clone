#include "NativeTransportToolbar.h"

#include "ClassicButtonPaint.h"
#include "ClassicDialogControls_mac.h"
#include "NativeIconAssets.h"
#include "NativeToolbarLayout_mac.h"
#include "PropertyFrame.h"
#include "PropertyNumberInput.h"

#include <array>
#include <utility>

namespace {

using Toolbar = desktop::NativeTransportToolbar;
using Control = Toolbar::Control;
using Region = desktop::sequence::Rect;
constexpr auto index(Control control) { return static_cast<std::size_t>(control); }
constexpr auto controlCount = index(Control::count);
constexpr Region primaryFrame{0, 5, 153, 19};
constexpr Region tempoFrame{261, 3, 48, 24};
constexpr std::array<Region, controlCount> buttonFrames{{{161, 3, 20, 24}, {183, 3, 20, 24}, {205, 3, 20, 24},
    {233, 3, 20, 24}, {309, 4, 16, 11}, {309, 15, 16, 11}, {327, 3, 61, 24}}};
constexpr std::array<Region, 3> separators{{{156, 3, 2, 24}, {228, 3, 2, 24}, {256, 3, 2, 24}}};

}

namespace desktop {

struct NativeTransportToolbar::Impl {
    Actions actions;
    std::array<State, controlCount> states{};
    ProducerClassicDialogView* clip = [ProducerClassicDialogView new];
    ProducerClassicDialogView* body = [ProducerClassicDialogView new];
    std::array<ProducerClassicToolbarOptionButton*, controlCount> buttons{};
    sequence::View surface{[this](auto& painter) { paint(painter); }, {
        .failureVariable = "PRODUCER_TRANSPORT_TOOLBAR_SURFACE_FAILURE", .surfaceName = "Transport Controls toolbar",
        .stackBelowSubviews = true}};
    std::string committedTempo, placeholder;
    std::uint32_t tempoInk = 0xff000000;
    bool tempoEnabled = false;
    NativeToolbarChoice primary{"Primary Segment", "Select Transport",
        [this](int id) { if (actions.choosePrimary) actions.choosePrimary(id); },
        [this](auto area) { surface.invalidate(area); }};
    PropertyNumberInput tempo{"Current Tempo", 9, {
        .submit = [this](auto, int) { if (actions.applyTempo) actions.applyTempo(); },
        .tab = [this](bool backwards) {
            if (backwards) focus(Control::transition);
            else focus(Control::tempoUp);
        },
        .spinsWithArrowKeys = false, .handlesTabKey = true}, "0123456789.", 10.2f};

    Impl() {
        clip.clipsToBounds = YES;
        [clip addSubview:body];
        primary.place(body, primaryFrame);
        for (std::size_t i = 0; i < buttons.size(); ++i) {
            auto* button = [ProducerClassicToolbarOptionButton new];
            buttons[i] = button;
            const auto control = static_cast<Control>(i);
            button.frame = toolbarRect(buttonFrames[i]);
            button.buttonType = control == Control::modifier ? NSButtonTypePushOnPushOff : NSButtonTypeMomentaryPushIn;
            button.focusRingType = NSFocusRingTypeNone;
            button.target = button;
            button.action = @selector(invoke:);
            button->preservesMouseFocus = control == Control::tempoUp || control == Control::tempoDown;
            button->redraw = [this, i] { surface.invalidate(buttonFrames[i]); };
            button->activate = [this, control, i] {
                if (actions.activate && states[i].actionAvailable)
                    actions.activate(control, (NSApp.currentEvent.modifierFlags & NSEventModifierFlagControl) != 0);
            };
            if (control == Control::transition || control == Control::modifier) {
                button->opensOptionsOnRelease = control == Control::modifier;
                button->showOptions = [this, control] { if (actions.showOptions) actions.showOptions(control); };
            }
            [body addSubview:button];
            [button release];
        }
        refreshTempo();
    }

    ~Impl() {
        detach();
        for (auto* button : buttons) {
            button->activate = {};
            button->showOptions = {};
            button->redraw = {};
        }
        [body release];
        [clip release];
    }

    void detach() {
        primary.dismiss();
        tempo.detach();
        for (auto* button : buttons) [button resetPointerTracking];
        surface.detach();
        [clip removeFromSuperview];
    }

    void refreshTempo() {
        tempo.update(committedTempo, tempoEnabled, false);
        tempo.setTextColour(tempoInk);
    }

    void focus(Control control) {
        auto* button = buttons[index(control)];
        if (!button.enabled || !button.window.isVisible || NSIsEmptyRect(visibleToolbarControl(button))) return;
        if (!button.window.isKeyWindow) [button.window makeKeyAndOrderFront:nil];
        [button.window makeFirstResponder:button];
    }

    void paint(sequence::Painter& painter) const {
        for (const auto separator : separators) paintToolbarSeparator(painter, separator);
        primary.paint(painter);
        painter.fill(tempoFrame, 0xffffffff);
        paintInsetTextFrame(painter, tempoFrame, tempoEnabled);
        for (std::size_t i = 0; i < buttons.size(); ++i) {
            auto* button = buttons[i];
            const auto b = buttonFrames[i];
            const auto& state = states[i];
            const bool enabled = state.enabled && state.actionAvailable;
            const bool hovered = enabled && button->hovered;
            const bool pressed = (enabled && button->pressed) || state.selected;
            const bool focused = body.window.firstResponder == button;
            if (i == index(Control::tempoUp) || i == index(Control::tempoDown)) {
                paintPropertySpin(painter, b, i == index(Control::tempoUp), enabled, pressed);
                if (focused) painter.outline({b.x + 2, b.y + 2, b.width - 4, b.height - 4}, enabled ? 0xff202020 : 0xffa0a0a0);
            } else if (!enabled && state.retainIconColour && state.icon) {
                paintToolbarIcon(painter, {b.x + 2, b.y + 4, 16, 16}, state.icon, IconState::disabledWithColour);
            } else {
                paintToolbarControl(painter, b, state.icon, state.caption, enabled, hovered, pressed, focused);
            }
        }
    }
};

NativeTransportToolbar::NativeTransportToolbar() : impl_(std::make_unique<Impl>()) {}
NativeTransportToolbar::~NativeTransportToolbar() = default;

void NativeTransportToolbar::connect(Actions actions, const std::string& tempoTitle, const std::string& tempoTooltip) {
    impl_->actions = std::move(actions);
    impl_->tempo.setTitle(tempoTitle);
    impl_->tempo.setTooltip(tempoTooltip);
    setControl(Control::tempoUp,{"Increase Current Tempo",{},tempoTooltip});
    setControl(Control::tempoDown,{"Decrease Current Tempo",{},tempoTooltip});
}

void NativeTransportToolbar::attach(void* host, sequence::Rect frame, sequence::Rect clip, bool insideHost) {
    if (!placeToolbarContent(static_cast<NSView*>(host), impl_->clip, impl_->body, frame, clip, insideHost)) {
        impl_->detach();
        return;
    }
    const Region visible{clip.x - frame.x, clip.y - frame.y, clip.width, clip.height};
    impl_->tempo.attach(impl_->body, {tempoFrame.x + 1, tempoFrame.y + 1, tempoFrame.width - 2, tempoFrame.height - 2}, visible);
    impl_->surface.attach(impl_->body, {0, 0, frame.width, frame.height});
}

void NativeTransportToolbar::setControl(Control control, State state) {
    const auto i = index(control);
    if (impl_->states[i] == state) return;
    auto* button = impl_->buttons[i];
    button.title = [NSString stringWithUTF8String:state.title.c_str()];
    button.toolTip = [NSString stringWithUTF8String:state.tooltip.c_str()];
    button.enabled = state.enabled;
    button.state = state.selected ? NSControlStateValueOn : NSControlStateValueOff;
    if (control == Control::modifier) button.accessibilityHelp = [NSString stringWithUTF8String:state.caption.c_str()];
    impl_->states[i] = std::move(state);
    impl_->surface.invalidate(buttonFrames[i]);
}

void NativeTransportToolbar::setControlEnabled(Control control, bool enabled) {
    const auto i = index(control);
    if (impl_->states[i].enabled == enabled) return;
    impl_->states[i].enabled = enabled;
    impl_->buttons[i].enabled = enabled;
    impl_->surface.invalidate(buttonFrames[i]);
}

void NativeTransportToolbar::setPrimaryChoices(std::vector<NativeToolbarChoice::Item> items) {
    impl_->primary.setItems(std::move(items), 0);
}

void NativeTransportToolbar::setPrimarySelection(int id, const std::string& placeholder) {
    if (impl_->placeholder != placeholder) {
        impl_->placeholder = placeholder;
        impl_->primary.setPlaceholder(placeholder);
    }
    if (id != impl_->primary.selected()) impl_->primary.setSelected(id);
}

void NativeTransportToolbar::setPrimaryTooltip(const std::string& tooltip) { impl_->primary.setTooltip(tooltip); }
std::string NativeTransportToolbar::tempoText() const { return impl_->tempo.text(); }

void NativeTransportToolbar::setTempoText(const std::string& text) {
    impl_->committedTempo = text;
    impl_->refreshTempo();
}

void NativeTransportToolbar::setTempoAppearance(bool enabled, std::uint32_t ink) {
    if (enabled != impl_->tempoEnabled) {
        impl_->tempoEnabled = enabled;
        impl_->tempoInk = ink;
        impl_->refreshTempo();
        impl_->surface.invalidate(tempoFrame);
        setControlEnabled(Control::tempoUp,enabled);
        setControlEnabled(Control::tempoDown,enabled);
    } else if (ink != impl_->tempoInk) {
        impl_->tempoInk = ink;
        impl_->tempo.setTextColour(ink);
    }
}

void NativeTransportToolbar::focus(Control control) { impl_->focus(control); }

bool NativeTransportToolbar::hovered(Control control) const {
    auto* button = impl_->buttons[index(control)];
    return button.window.isVisible && button.enabled && button->hovered;
}

bool NativeTransportToolbar::hasPlaybackControlFocus() const {
    auto* window = impl_->body.window;
    auto* focus = window.firstResponder;
    return window.isKeyWindow && (focus == impl_->buttons[index(Control::fromStart)] ||
        focus == impl_->buttons[index(Control::play)] || focus == impl_->buttons[index(Control::transition)]);
}

}
