#include "NativeDlsAuditionControls.h"

#include "ClassicButtonPaint.h"
#include "ClassicDialogControls_mac.h"
#include "NativeIconAssets.h"
#include "NativeToolbarChoice.h"
#include "NativeToolbarLayout_mac.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {

using Region = desktop::sequence::Rect;
constexpr std::array names{"add-dls-conditions", "delete-dls-conditions", "edit-dls-conditions"};

}

@interface ProducerDlsAuditionButton : ProducerClassicExactButton
@end

@implementation ProducerDlsAuditionButton
- (BOOL)isAccessibilityElement { return !NSIsEmptyRect(desktop::visibleToolbarControl(self)) && [super isAccessibilityElement]; }
- (NSRect)accessibilityFrame { return [self.window convertRectToScreen:[self convertRect:desktop::visibleToolbarControl(self) toView:nil]]; }
@end

namespace desktop {

struct NativeDlsAuditionControls::Impl {
    ProducerClassicDialogView* clip = [ProducerClassicDialogView new];
    ProducerClassicDialogView* body = [ProducerClassicDialogView new];
    std::array<ProducerDlsAuditionButton*, names.size()> buttons{};
    Actions actions;
    sequence::View surface{[this](auto& painter) { paint(painter); }, {
        .failureVariable = "PRODUCER_DLS_AUDITION_TOOLBAR_SURFACE_FAILURE", .surfaceName = "DLS Audition controls",
        .stackBelowSubviews = true}};
    NativeToolbarChoice chooser;

    Impl(const std::string& title, const std::string& help, const std::array<std::string, 3>& titles,
         const std::array<std::string, 3>& tips, Actions perform)
        : actions(std::move(perform)), chooser(title, help,
            [this](int id) { actions.select(id); }, [this](auto area) { surface.invalidate(area); }) {
        clip.clipsToBounds = YES;
        [clip addSubview:body];
        for (std::size_t index = 0; index < buttons.size(); ++index) {
            auto* button = [ProducerDlsAuditionButton new];
            buttons[index] = button;
            configure(button, titles[index], tips[index], [this, index] { actions.edit(static_cast<Action>(index)); });
            [button release];
        }
    }

    ~Impl() {
        detach();
        [body release];
        [clip release];
    }

    void configure(ProducerClassicExactButton* button, const std::string& title, const std::string& tip,
                   std::function<void()> activate) {
        button.title = [NSString stringWithUTF8String:title.c_str()];
        button.toolTip = [NSString stringWithUTF8String:tip.c_str()];
        button.buttonType = NSButtonTypeMomentaryPushIn;
        button.focusRingType = NSFocusRingTypeNone;
        button.target = button;
        button.action = @selector(invoke:);
        button->activate = std::move(activate);
        button->redraw = [this, button] { surface.invalidate(toolbarRegion(button.frame)); };
        [body addSubview:button];
    }

    void select(int selected) {
        chooser.setSelected(selected);
        buttons[1].enabled = selected > 1;
        buttons[2].enabled = selected > 1;
        surface.invalidate(toolbarRegion(body.bounds));
    }

    void detach() {
        chooser.dismiss();
        surface.detach();
        [clip removeFromSuperview];
    }

    void attach(NSView* anchor, Region frame, Region visible, bool insideHost) {
        if (!placeToolbarContent(anchor, clip, body, frame, visible, insideHost)) {
            detach();
            return;
        }
        chooser.place(body, {0, std::floor((frame.height - 19) / 2), std::min(frame.width, 198.f), 19});
        for (std::size_t index = 0; index < buttons.size(); ++index) {
            const auto x = 201.f + 26.f * static_cast<float>(index);
            buttons[index].frame = NSMakeRect(x, std::floor((frame.height - 20) / 2),
                std::clamp(frame.width - x, 0.f, 23.f), 20);
        }
        surface.attach(body, {0, 0, frame.width, frame.height});
    }

    void paint(sequence::Painter& painter) const {
        chooser.paint(painter);
        for (std::size_t index = 0; index < buttons.size(); ++index) {
            auto* button = buttons[index];
            const auto b = toolbarRegion(button.frame);
            if (b.empty()) continue;
            const auto side = std::min(b.width, b.height);
            const auto face = Region{b.x + std::floor((b.width - side) / 2), b.y + std::floor((b.height - side) / 2), side, side};
            const auto enabled = button.enabled == YES;
            const auto pressed = enabled && button->pressed;
            const auto hovered = enabled && button->hovered;
            const auto offset = pressed ? 1 : 0;
            if (pressed || hovered) paintClassicButtonFace(painter, face, {.hovered = hovered, .pressed = pressed});
            if (body.window.firstResponder == button)
                painter.outline({face.x + 2, face.y + 2, side - 4, side - 4}, 0xff245887);
            paintToolbarIcon(painter, {b.x + std::trunc((b.width - 16) / 2) + offset,
                b.y + std::trunc((b.height - 16) / 2) + offset, 16, 16}, names[index],
                enabled ? IconState::normal : IconState::disabled);
        }
    }
};

NativeDlsAuditionControls::NativeDlsAuditionControls(std::string title, std::string help,
    std::array<std::string, 3> labels, std::array<std::string, 3> tips, Actions actions)
    : impl_(std::make_unique<Impl>(title, help, labels, tips, std::move(actions))) {}
NativeDlsAuditionControls::~NativeDlsAuditionControls() = default;

void NativeDlsAuditionControls::attach(void* host, Region frame, Region clip, bool insideHost) {
    impl_->attach(static_cast<NSView*>(host), frame, clip, insideHost);
}
void NativeDlsAuditionControls::detach() { impl_->detach(); }
void NativeDlsAuditionControls::setChoices(std::vector<std::string> choices, int selected) {
    std::vector<NativeToolbarChoice::Item> items;
    items.reserve(choices.size());
    for (std::size_t index = 0; index < choices.size(); ++index)
        items.push_back({static_cast<int>(index) + 1, std::move(choices[index])});
    impl_->chooser.setItems(std::move(items), selected);
    impl_->select(selected);
}
void NativeDlsAuditionControls::setSelected(int selected) { impl_->select(selected); }
void NativeDlsAuditionControls::focus(Action action) const {
    auto* button = impl_->buttons[static_cast<std::size_t>(action)];
    if (!button.enabled || !button.window.isVisible) return;
    if (NSApp.isActive && !button.window.isKeyWindow) [button.window makeKeyAndOrderFront:nil];
    if (button.window.isKeyWindow && button.enabled) [button.window makeFirstResponder:button];
}
void* NativeDlsAuditionControls::profileOwnerView() const {
    // A sheet can extend below a short palette near the edge of the display.
    if (auto* main = impl_->body.window.parentWindow) return main.contentView;
    return impl_->body;
}
bool NativeDlsAuditionControls::displayed() const { return impl_->body.window.isVisible; }

}
