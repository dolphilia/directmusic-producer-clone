#include "NativeBookmarksToolbar.h"

#include "ClassicButtonPaint.h"
#include "ClassicDialogControls_mac.h"
#include "NativeIconAssets.h"
#include "NativeToolbarLayout_mac.h"

#include <algorithm>
#include <array>
#include <utility>

namespace {

using Region = desktop::sequence::Rect;
constexpr int rowHeight = 30, choiceWidth = 145, buttonWidth = 20, buttonHeight = 24, space = 2, groupGap = 6;
constexpr std::array titles{"Add Bookmark...", "Remove Bookmark", "Remove All Bookmarks..."};
constexpr std::array icons{"add-bookmark", "delete-bookmark", "delete-all-bookmarks"};

struct Layout {
    Region choice, separator;
    std::array<Region, titles.size()> buttons;
    int height;
};

Layout layoutAt(int width) {
    Layout result{};
    result.choice = {0, 5, static_cast<float>(std::min(width, choiceWidth)), 19};
    int x = choiceWidth + space, y = 0;
    for (std::size_t index = 0; index < result.buttons.size(); ++index) {
        const int gap = index == 0 ? groupGap : 0;
        if (x > 0 && x + gap + buttonWidth > width) {
            x = 0;
            y += rowHeight;
        }
        if (x > 0) {
            x += gap;
            if (gap > 0) result.separator = {static_cast<float>(x - 2 - gap / 2), static_cast<float>(y + 3), 2, buttonHeight};
        }
        result.buttons[index] = {static_cast<float>(x), static_cast<float>(y + 3),
            static_cast<float>(std::min(width, buttonWidth)), buttonHeight};
        x += buttonWidth + space;
    }
    result.height = y + rowHeight;
    return result;
}

}

@interface ProducerBookmarkButton : ProducerClassicExactButton
@end

@implementation ProducerBookmarkButton
- (BOOL)isAccessibilityElement {
    return !NSIsEmptyRect(desktop::visibleToolbarControl(self)) && [super isAccessibilityElement];
}
- (NSRect)accessibilityFrame {
    return [self.window convertRectToScreen:[self convertRect:desktop::visibleToolbarControl(self) toView:nil]];
}
@end

namespace desktop {

struct NativeBookmarksToolbar::Impl {
    Actions actions;
    Layout layout{};
    ProducerClassicDialogView* clip = [ProducerClassicDialogView new];
    ProducerClassicDialogView* body = [ProducerClassicDialogView new];
    std::array<ProducerBookmarkButton*, titles.size()> buttons{};
    sequence::View surface{[this](auto& painter) { paint(painter); }, {
        .failureVariable = "PRODUCER_BOOKMARKS_TOOLBAR_SURFACE_FAILURE", .surfaceName = "Bookmarks toolbar",
        .stackBelowSubviews = true}};
    NativeToolbarChoice choice{"Bookmarks", "Go To Bookmark", [this](int id) { actions.recall(id); },
        [this](auto area) { surface.invalidate(area); }};

    Impl() {
        clip.clipsToBounds = YES;
        [clip addSubview:body];
        choice.setPlaceholder("No bookmark selected");
        choice.setModelControlledMenu([this] { return actions.canRecall && actions.canRecall(); },
            [this] { if (actions.context) actions.context(); });
        constexpr std::array handlers{&Actions::add, &Actions::remove, &Actions::removeAll};
        for (std::size_t index = 0; index < buttons.size(); ++index) {
            auto* button = [ProducerBookmarkButton new];
            buttons[index] = button;
            button.title = [NSString stringWithUTF8String:titles[index]];
            button.toolTip = button.title;
            button.buttonType = NSButtonTypeMomentaryPushIn;
            button.focusRingType = NSFocusRingTypeNone;
            button.target = button;
            button.action = @selector(invoke:);
            button->redraw = [this, index] { surface.invalidate(layout.buttons[index]); };
            const auto handler = handlers[index];
            button->activate = [this, handler] { if (const auto& action = actions.*handler) action(); };
            [body addSubview:button];
            [button release];
        }
        buttons[2].toolTip = @"Remove All Bookmarks";
    }

    ~Impl() {
        detach();
        [body release];
        [clip release];
    }

    void detach() {
        choice.dismiss();
        surface.detach();
        [clip removeFromSuperview];
    }

    void paint(sequence::Painter& painter) const {
        choice.paint(painter);
        if (!layout.separator.empty()) paintToolbarSeparator(painter, layout.separator);
        for (std::size_t index = 0; index < buttons.size(); ++index) {
            auto* button = buttons[index];
            const auto b = layout.buttons[index];
            const auto enabled = button.enabled == YES;
            const auto hovered = enabled && button->hovered;
            const auto pressed = enabled && button->pressed;
            const auto face = Region{b.x, b.y + 2, b.width, b.width};
            if (hovered || pressed)
                paintClassicButtonFace(painter, face, {.enabled = enabled, .hovered = hovered, .pressed = pressed});
            if (button.window.firstResponder == button)
                painter.outline({face.x + 2, face.y + 2, face.width - 4, face.height - 4}, 0xff245887);
            const auto shift = pressed ? 1 : 0;
            paintToolbarIcon(painter, {b.x + static_cast<int>(b.width - 16) / 2 + shift, b.y + 4 + shift, 16, 16},
                icons[index], enabled ? IconState::normal : IconState::disabled);
        }
    }
};

NativeBookmarksToolbar::NativeBookmarksToolbar() : impl_(std::make_unique<Impl>()) {}
NativeBookmarksToolbar::~NativeBookmarksToolbar() = default;
int NativeBookmarksToolbar::heightForWidth(int width) { return layoutAt(width).height; }
void NativeBookmarksToolbar::connect(Actions actions) { impl_->actions = std::move(actions); }
void NativeBookmarksToolbar::attach(void* host, sequence::Rect frame, sequence::Rect clip, bool insideHost) {
    if (!placeToolbarContent(static_cast<NSView*>(host), impl_->clip, impl_->body, frame, clip, insideHost)) {
        impl_->detach();
        return;
    }
    impl_->layout = layoutAt(static_cast<int>(frame.width));
    impl_->choice.place(impl_->body, impl_->layout.choice);
    for (std::size_t index = 0; index < impl_->buttons.size(); ++index)
        impl_->buttons[index].frame = toolbarRect(impl_->layout.buttons[index]);
    impl_->surface.attach(impl_->body, {0, 0, frame.width, frame.height});
}
void NativeBookmarksToolbar::setItems(std::vector<NativeToolbarChoice::Item> items, int selected) {
    impl_->choice.setItems(std::move(items), selected);
}
void NativeBookmarksToolbar::setSelected(int id) { impl_->choice.setSelected(id); }
int NativeBookmarksToolbar::selected() const { return impl_->choice.selected(); }
std::string NativeBookmarksToolbar::caption() const { return impl_->choice.caption(); }
void NativeBookmarksToolbar::setControlState(bool canChoose, bool canAdd, bool canRemove,
    std::string choiceTooltip, std::string addTooltip) {
    impl_->choice.setEnabled(canChoose);
    impl_->choice.setTooltip(std::move(choiceTooltip));
    auto* tip = [NSString stringWithUTF8String:addTooltip.c_str()];
    if (![impl_->buttons[0].toolTip isEqualToString:tip]) impl_->buttons[0].toolTip = tip;
    const std::array enabled{canAdd, canRemove, canChoose};
    for (std::size_t index = 0; index < enabled.size(); ++index) {
        if (impl_->buttons[index].enabled == enabled[index]) continue;
        impl_->buttons[index].enabled = enabled[index];
        impl_->surface.invalidate(impl_->layout.buttons[index]);
    }
}
void NativeBookmarksToolbar::showUpdateAction(std::string title, bool enabled, std::function<void()> action) {
    impl_->choice.showContextAction(std::move(title), enabled, std::move(action));
}
void NativeBookmarksToolbar::focusAdd() {
    auto* button = impl_->buttons[0];
    if (!button.enabled || !button.window.isVisible || NSIsEmptyRect(visibleToolbarControl(button))) return;
    [button.window makeKeyAndOrderFront:nil];
    [button.window makeFirstResponder:button];
}
bool NativeBookmarksToolbar::displayed() const { return impl_->choice.displayed(); }

}
