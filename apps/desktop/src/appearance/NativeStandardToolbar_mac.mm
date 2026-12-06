#include "NativeStandardToolbar.h"

#include "ClassicButtonPaint.h"
#include "ClassicDialogControls_mac.h"
#include "NativeIconAssets.h"
#include "NativeToolbarChoice.h"
#include "NativeToolbarLayout_mac.h"

#include <utility>

namespace {

using Toolbar = desktop::NativeStandardToolbar;
using Control = Toolbar::Control;
using Region = desktop::sequence::Rect;
constexpr auto index(Control control) { return static_cast<std::size_t>(control); }

struct Layout {
    std::array<Region, Toolbar::controlCount> buttons, separators;
    Region playback;
    int width;
};

Layout layoutFor(bool verticalEnabled) {
    constexpr int iconWidth = 20, buttonHeight = 24, top = 3, spacing = 2, groupGap = 6;
    const std::array widths{iconWidth, iconWidth, iconWidth, iconWidth, iconWidth, iconWidth,
        iconWidth, iconWidth, verticalEnabled ? 62 : 0, iconWidth};
    constexpr std::array gaps{0, 0, 0, groupGap, 0, groupGap, groupGap, 0, groupGap, groupGap};
    Layout layout{};
    int x = 0;
    for (std::size_t i = 0; i < widths.size(); ++i) {
        if (widths[i] == 0) continue;
        x += gaps[i];
        if (gaps[i] > 0) layout.separators[i] = {static_cast<float>(x - spacing - gaps[i] / 2), top, 2, buttonHeight};
        layout.buttons[i] = {static_cast<float>(x), top, static_cast<float>(widths[i]), buttonHeight};
        x += widths[i] + spacing;
        if (i == index(Control::vertical)) {
            constexpr int choiceWidth = 108;
            x += 2;
            layout.playback = {static_cast<float>(x), 5, choiceWidth, 19};
            x += choiceWidth + spacing;
        }
    }
    layout.width = x - spacing;
    return layout;
}

constexpr std::array<const char*, Toolbar::controlCount> icons{
    "new-file", "open-file", "insert-files", "save-as", "save", "project-tree",
    "tile-horizontal", "tile-vertical", nullptr, "settings"};

}

namespace desktop {

struct NativeStandardToolbar::Impl {
    std::function<void(Control)> activate;
    std::string verticalCaption;
    State state{};
    Layout layout = layoutFor(false);
    ProducerClassicDialogView* clip = [ProducerClassicDialogView new];
    ProducerClassicDialogView* body = [ProducerClassicDialogView new];
    std::array<ProducerClassicToolbarButton*, controlCount> buttons{};
    sequence::View surface{[this](auto& painter) { paint(painter); }, {
        .failureVariable = "PRODUCER_STANDARD_TOOLBAR_SURFACE_FAILURE", .surfaceName = "Standard toolbar",
        .stackBelowSubviews = true}};
    std::unique_ptr<NativeToolbarChoice> playback;

    Impl() {
        clip.clipsToBounds = YES;
        [clip addSubview:body];
        for (std::size_t i = 0; i < buttons.size(); ++i) {
            auto* button = [ProducerClassicToolbarButton new];
            buttons[i] = button;
            const bool toggled = i == index(Control::tree) || i == index(Control::vertical);
            button.buttonType = toggled ? NSButtonTypePushOnPushOff : NSButtonTypeMomentaryPushIn;
            button.focusRingType = NSFocusRingTypeNone;
            button.target = button;
            button.action = @selector(invoke:);
            button->redraw = [this, i] { surface.invalidate(layout.buttons[i]); };
            button->activate = [this, i] { if (activate) activate(static_cast<Control>(i)); };
            [body addSubview:button];
            [button release];
        }
    }

    ~Impl() {
        detach();
        playback.reset();
        for (auto* button : buttons) {
            button->activate = {};
            button->redraw = {};
        }
        [body release];
        [clip release];
    }

    void detach() {
        if (playback) playback->dismiss();
        for (auto* button : buttons) [button resetPointerTracking];
        surface.detach();
        [clip removeFromSuperview];
    }

    void placeControls() {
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
        if (playback) playback->place(body, layout.playback);
    }

    void paint(sequence::Painter& painter) const {
        for (std::size_t i = 0; i < buttons.size(); ++i) {
            const auto b = layout.buttons[i];
            if (b.empty()) continue;
            if (!layout.separators[i].empty()) paintToolbarSeparator(painter, layout.separators[i]);
            auto* button = buttons[i];
            const bool enabled = button.enabled;
            const bool hovered = enabled && button->hovered;
            const bool pressed = (enabled && button->pressed) ||
                (i == index(Control::tree) && state.treeVisible) || (i == index(Control::vertical) && state.vertical);
            const bool focused = body.window.firstResponder == button;
            paintToolbarControl(painter, b, icons[i], verticalCaption, enabled, hovered, pressed, focused);
        }
        if (playback && !layout.playback.empty()) playback->paint(painter);
    }

    void setSelected(Control control, bool old, bool selected) {
        const auto i = index(control);
        auto* button = buttons[i];
        const auto value = selected ? NSControlStateValueOn : NSControlStateValueOff;
        if (button.state != value) button.state = value;
        if (old != selected) surface.invalidate(layout.buttons[i]);
    }
};

NativeStandardToolbar::NativeStandardToolbar() : impl_(std::make_unique<Impl>()) {}
NativeStandardToolbar::~NativeStandardToolbar() = default;

void NativeStandardToolbar::connect(const std::array<Label, controlCount>& labels, PlaybackChoices choices,
                                    std::function<void(Control)> activate) {
    impl_->verticalCaption = labels[index(Control::vertical)].title;
    impl_->activate = std::move(activate);
    for (std::size_t i = 0; i < labels.size(); ++i) {
        auto* button = impl_->buttons[i];
        button.title = [NSString stringWithUTF8String:labels[i].title.c_str()];
        button.toolTip = [NSString stringWithUTF8String:labels[i].tooltip.c_str()];
    }
    auto* toolbar = impl_.get();
    impl_->playback = std::make_unique<NativeToolbarChoice>(choices.title, choices.title,
        [change = std::move(choices.change)](int id) { change(id == 2); },
        [toolbar](auto area) { toolbar->surface.invalidate(area); });
    impl_->playback->setItems({{1, std::move(choices.keyboardFollow)}, {2, std::move(choices.pageTurn)}}, 1);
}

void NativeStandardToolbar::update(State state) {
    const auto before = impl_->state;
    impl_->state = state;
    if (before.verticalEnabled != state.verticalEnabled) {
        impl_->layout = layoutFor(state.verticalEnabled);
        if (!state.verticalEnabled && impl_->playback) impl_->playback->dismiss();
        impl_->placeControls();
        impl_->surface.invalidate(toolbarRegion(impl_->body.bounds));
    }
    const std::array enabled{true, true, state.projectOpen, state.canSave, state.canSave, true,
        state.hasChildren, state.hasChildren, state.segmentActive, true};
    for (std::size_t i = 0; i < enabled.size(); ++i) {
        auto* button = impl_->buttons[i];
        if (button.enabled != enabled[i]) {
            button.enabled = enabled[i];
            impl_->surface.invalidate(impl_->layout.buttons[i]);
        }
    }
    impl_->setSelected(Control::tree, before.treeVisible, state.treeVisible);
    impl_->setSelected(Control::vertical, before.vertical, state.vertical);
    if (impl_->playback) {
        impl_->playback->setEnabled(state.vertical);
        const auto selected = state.pages ? 2 : 1;
        if (impl_->playback->selected() != selected) impl_->playback->setSelected(selected);
    }
}

void NativeStandardToolbar::attach(void* host, sequence::Rect frame, sequence::Rect clip, bool insideHost) {
    if (!placeToolbarContent(static_cast<NSView*>(host), impl_->clip, impl_->body, frame, clip, insideHost)) {
        impl_->detach();
        return;
    }
    impl_->placeControls();
    impl_->surface.attach(impl_->body, {0, 0, frame.width, frame.height});
}

int NativeStandardToolbar::contentWidth() const { return impl_->layout.width; }

}
