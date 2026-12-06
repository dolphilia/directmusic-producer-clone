#include "NativeWorkspaceToolbar.h"

#include "ClassicButtonPaint.h"
#include "ClassicDialogControls_mac.h"
#include "NativeIconAssets.h"
#include "NativeToolbarLayout_mac.h"

#include <utility>

namespace {

using Toolbar = desktop::NativeWorkspaceToolbar;
using Control = Toolbar::Control;
using Region = desktop::sequence::Rect;
constexpr auto index(Control control) { return static_cast<std::size_t>(control); }

struct Layout {
    std::array<Region, Toolbar::controlCount> buttons, separators;
    int width;
};

Layout layoutFor(Toolbar::State state) {
    constexpr int iconWidth = 20, buttonHeight = 24, top = 3, spacing = 2, groupGap = 6;
    const int boundaryWidth = state.projectOpen ? 38 : 0;
    const std::array widths{iconWidth, iconWidth, iconWidth, iconWidth,
        boundaryWidth, boundaryWidth, state.projectOpen ? 39 : 0, state.auxiliaryStop ? iconWidth : 0};
    const std::array gaps{0, groupGap, 0, 0, groupGap, 0, 0, state.projectOpen ? 0 : groupGap};
    Layout layout{};
    int x = 0;
    for (std::size_t i = 0; i < widths.size(); ++i) {
        if (widths[i] == 0) continue;
        x += gaps[i];
        if (gaps[i] > 0) layout.separators[i] = {static_cast<float>(x - spacing - gaps[i] / 2), top, 2, buttonHeight};
        layout.buttons[i] = {static_cast<float>(x), top, static_cast<float>(widths[i]), buttonHeight};
        x += widths[i] + spacing;
    }
    layout.width = x - spacing;
    return layout;
}

constexpr std::array<const char*, Toolbar::controlCount> icons{
    "properties", "cascade", "zoom-in", "zoom-out", nullptr, nullptr, nullptr, "stop"};

}

namespace desktop {

struct NativeWorkspaceToolbar::Impl {
    std::function<void(Control)> activate;
    std::array<Label, controlCount> labels{};
    State state{};
    Layout layout = layoutFor(state);
    ProducerClassicDialogView* clip = [ProducerClassicDialogView new];
    ProducerClassicDialogView* body = [ProducerClassicDialogView new];
    std::array<ProducerClassicToolbarButton*, controlCount> buttons{};
    sequence::View surface{[this](auto& painter) { paint(painter); }, {
        .failureVariable = "PRODUCER_WORKSPACE_TOOLBAR_SURFACE_FAILURE", .surfaceName = "Workspace toolbar",
        .stackBelowSubviews = true}};

    Impl() {
        clip.clipsToBounds = YES;
        [clip addSubview:body];
        for (std::size_t i = 0; i < buttons.size(); ++i) {
            auto* button = [ProducerClassicToolbarButton new];
            buttons[i] = button;
            button.buttonType = i == index(Control::properties) ? NSButtonTypePushOnPushOff : NSButtonTypeMomentaryPushIn;
            button.focusRingType = NSFocusRingTypeNone;
            button.target = button;
            button.action = @selector(invoke:);
            button->preservesMouseFocus = i == index(Control::zoomIn) || i == index(Control::zoomOut);
            button->redraw = [this, i] { surface.invalidate(layout.buttons[i]); };
            button->activate = [this, i] { if (activate) activate(static_cast<Control>(i)); };
            [body addSubview:button];
            [button release];
        }
    }

    ~Impl() {
        surface.detach();
        [clip removeFromSuperview];
        for (auto* button : buttons) {
            button->activate = {};
            button->redraw = {};
        }
        [body release];
        [clip release];
    }

    void placeButtons() {
        for (std::size_t i = 0; i < buttons.size(); ++i) {
            auto* button = buttons[i];
            const auto frame = toolbarRect(layout.buttons[i]);
            const auto hidden = NSIsEmptyRect(frame);
            if (button.hidden != hidden) {
                [button resetPointerTracking];
                button.hidden = hidden;
            }
            if (!NSEqualRects(button.frame, frame)) button.frame = frame;
        }
    }

    void paint(sequence::Painter& painter) const {
        for (std::size_t i = 0; i < buttons.size(); ++i) {
            const auto b = layout.buttons[i];
            if (b.empty()) continue;
            if (!layout.separators[i].empty()) paintToolbarSeparator(painter, layout.separators[i]);
            auto* button = buttons[i];
            const bool enabled = button.enabled;
            const bool hovered = enabled && button->hovered;
            const bool pressed = (enabled && button->pressed) || (i == index(Control::properties) && state.properties);
            const bool focused = body.window.firstResponder == button;
            paintToolbarControl(painter, b, icons[i], labels[i].caption, enabled, hovered, pressed, focused);
        }
    }
};

NativeWorkspaceToolbar::NativeWorkspaceToolbar() : impl_(std::make_unique<Impl>()) {}
NativeWorkspaceToolbar::~NativeWorkspaceToolbar() = default;

void NativeWorkspaceToolbar::connect(const std::array<Label, controlCount>& labels, std::function<void(Control)> activate) {
    impl_->labels = labels;
    impl_->activate = std::move(activate);
    for (std::size_t i = 0; i < labels.size(); ++i) {
        auto* button = impl_->buttons[i];
        button.title = [NSString stringWithUTF8String:labels[i].title.c_str()];
        button.toolTip = [NSString stringWithUTF8String:labels[i].tooltip.c_str()];
    }
}

void NativeWorkspaceToolbar::update(State state) {
    const auto before = impl_->state;
    impl_->state = state;
    if (before.projectOpen != state.projectOpen || before.auxiliaryStop != state.auxiliaryStop) {
        impl_->layout = layoutFor(state);
        impl_->placeButtons();
        impl_->surface.invalidate(toolbarRegion(impl_->body.bounds));
    }
    const std::array enabled{true, state.cascade, state.zoomIn, state.zoomOut, state.playing, state.playing, true, true};
    for (std::size_t i = 0; i < enabled.size(); ++i) {
        auto* button = impl_->buttons[i];
        if (button.enabled != enabled[i]) {
            button.enabled = enabled[i];
            impl_->surface.invalidate(impl_->layout.buttons[i]);
        }
    }
    auto* properties = impl_->buttons[index(Control::properties)];
    const auto selection = state.properties ? NSControlStateValueOn : NSControlStateValueOff;
    if (properties.state != selection) properties.state = selection;
    if (state.properties != before.properties) impl_->surface.invalidate(impl_->layout.buttons[index(Control::properties)]);
}

void NativeWorkspaceToolbar::attach(void* host, sequence::Rect frame, sequence::Rect clip, bool insideHost) {
    if (!placeToolbarContent(static_cast<NSView*>(host), impl_->clip, impl_->body, frame, clip, insideHost)) {
        for (auto* button : impl_->buttons) [button resetPointerTracking];
        impl_->surface.detach();
        [impl_->clip removeFromSuperview];
        return;
    }
    impl_->placeButtons();
    impl_->surface.attach(impl_->body, {0, 0, frame.width, frame.height});
}

bool NativeWorkspaceToolbar::hasPlaybackControlFocus() const {
    auto* window = impl_->body.window;
    auto* focus = window.firstResponder;
    return window.isKeyWindow && (focus == impl_->buttons[index(Control::beat)] ||
        focus == impl_->buttons[index(Control::measure)] || focus == impl_->buttons[index(Control::stop)]);
}

int NativeWorkspaceToolbar::contentWidth() const { return impl_->layout.width; }

}
