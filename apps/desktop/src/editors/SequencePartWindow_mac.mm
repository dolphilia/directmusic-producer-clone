#include "SequencePartWindow.h"

#include "../appearance/AppKitModalWindow.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/PropertyFrame.h"
#include "../appearance/PropertyNumberInput.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <exception>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

namespace desktop {
namespace {
using sequence::Rect;
constexpr auto title = "Add New Part";
constexpr std::uint32_t channelCount = 0xfffffffcu;
constexpr Rect bounds{0, 0, 350, 184}, caption{35, 89, 280, 16};
constexpr Rect field{35, 104, 280, 22};
constexpr std::array buttonFrames{Rect{85, 147, 107, 28}, Rect{208, 147, 56, 28}};
enum Button : std::size_t {createPart, closeDialog};

Rect centreOnTimeline(NSView* owner, Rect anchor) {
    auto* screen = owner.window.screen;
    if (!screen) screen = NSScreen.mainScreen;
    const auto visible = screen.visibleFrame;
    const auto left = NSMinX(visible);
    const auto top = NSMaxY(NSScreen.screens.firstObject.frame) - NSMaxY(visible);
    const auto x = std::floor(anchor.x + (anchor.width - bounds.width) / 2);
    const auto y = std::floor(anchor.y + (anchor.height - bounds.height) / 2);
    return {static_cast<float>(std::clamp<CGFloat>(x, left, std::max(left, NSMaxX(visible) - bounds.width))),
            static_cast<float>(std::clamp<CGFloat>(y, top, std::max(top, top + NSHeight(visible) - bounds.height))),
            bounds.width, bounds.height};
}

std::uint32_t nextUnused(const std::set<std::uint32_t>& occupied, std::uint32_t start) {
    const auto advance = [&occupied](std::uint32_t channel) {
        for (auto position = occupied.lower_bound(channel); position != occupied.end() && *position == channel; ++position)
            ++channel;
        return channel;
    };
    auto channel = advance(start);
    if (channel >= channelCount) channel = advance(0);
    if (channel >= channelCount) throw std::runtime_error("No unused PChannel in this Track Group");
    return channel;
}
}

struct SequencePartWindow::Impl {
    Impl(OccupiedChannels occupied, CreatePart create)
        : occupied_(std::move(occupied)), create_(std::move(create)),
          input_("PChannel", 10, {
              .cancel = [this] { window_.finish(0); },
              .tab = [this](bool backwards) { focus(backwards || !buttons_[createPart].enabled ? closeDialog : createPart); },
              .focusChanged = [this] { surface_.invalidate(field); },
              .change = [this](std::string) { refresh(); },
              .returnPressed = [this] { accept(); },
              .submitOnTab = false, .spinsWithArrowKeys = false, .handlesTabKey = true
          }, "0123456789", 13, {5, 4}, PropertyNumberInput::Selection::light),
          surface_([this](auto& painter) { paint(painter); },
              {.unavailableMessage = "Add New Part display unavailable",
               .failureVariable = "PRODUCER_SEQUENCE_PART_SURFACE_FAILURE", .surfaceName = "Add New Part form",
               .stackBelowSubviews = true}) {
        [root_ addSubview:inputAnchor_];
        status_ = addClassicDialogLabel(root_, {10, 10, 330, 174}, "");
        addClassicDialogLabel(root_, caption, "PChannel");
        const std::array titles{@"Create New Part", @"Close"};
        for (std::size_t index = 0; index < buttons_.size(); ++index) {
            auto* button = [ProducerClassicExactButton new];
            const auto frame = buttonFrames[index];
            button.frame = NSMakeRect(frame.x, frame.y, frame.width, frame.height);
            button.title = titles[index];
            button.buttonType = NSButtonTypeMomentaryPushIn;
            button.focusRingType = NSFocusRingTypeNone;
            button.target = button;
            button.action = @selector(invoke:);
            button->activate = [this, index] {
                if (index == createPart) accept();
                else window_.finish(0);
            };
            button->redraw = [this, frame] { surface_.invalidate(frame); };
            [root_ addSubview:button];
            buttons_[index] = button;
            [button release];
        }
    }

    ~Impl() {
        window_.close();
        [inputAnchor_ release];
        [root_ release];
    }

    bool show(void* owner, Rect anchor, std::function<void()> closed) {
        if (window_.active()) return false;
        setChannel(nextUnused(occupied_(), 0));
        return window_.show(owner, title, static_cast<int>(bounds.width), static_cast<int>(bounds.height),
            [this](void* view) { return attach(static_cast<NSView*>(view)); }, [this] { detach(); },
            [closed = std::move(closed)](int) { if (closed) closed(); }, AppKitModalCaption::custom,
            centreOnTimeline(static_cast<NSView*>(owner), anchor));
    }

    bool active() const { return window_.active(); }

private:
    bool attach(NSView* owner) {
        root_.frame = owner.bounds;
        inputAnchor_.frame = root_.bounds;
        [owner addSubview:root_];
        surface_.attach(root_, bounds);
        input_.attach(inputAnchor_, field);
        monitor_ = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return key(event); }];
        input_.focus();
        return input_.attached();
    }

    void detach() {
        if (monitor_) [NSEvent removeMonitor:std::exchange(monitor_, nil)];
        input_.detach();
        surface_.detach();
        [root_ removeFromSuperview];
    }

    void focus(Button button) { [root_.window makeFirstResponder:buttons_[button]]; }

    NSEvent* key(NSEvent* event) {
        if (event.window != root_.window) return event;
        const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift);
        if (modifiers == NSEventModifierFlagCommand && event.keyCode == 13) {
            window_.finish(0);
            return nil;
        }
        if (input_.focused()) return event;
        const auto current = root_.window.firstResponder;
        if (event.keyCode == 48 && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) {
            const auto backwards = modifiers == NSEventModifierFlagShift;
            if (current == buttons_[backwards ? createPart : closeDialog] || !buttons_[createPart].enabled)
                input_.focus();
            else focus(backwards ? createPart : closeDialog);
        } else if (modifiers != 0) return event;
        else if (event.keyCode == 53) window_.finish(0);
        else if (event.keyCode == 36 || event.keyCode == 76 || event.keyCode == 49) {
            if (current == buttons_[closeDialog]) window_.finish(0);
            else accept();
        } else return event;
        return nil;
    }

    std::optional<std::uint32_t> channel() const {
        const auto text = input_.text();
        std::uint32_t number = 0;
        const auto end = text.data() + text.size();
        const auto [position, error] = std::from_chars(text.data(), end, number);
        if (error != std::errc{} || position != end || number == 0 || number > channelCount) return {};
        return number - 1;
    }

    std::optional<std::uint32_t> refresh() {
        const auto value = channel();
        const auto available = value && !occupied_().contains(*value);
        setStatus(!value ? "Enter a PChannel number" : available ? "PChannel is unused" : "PChannel is used");
        buttons_[createPart].enabled = available;
        return available ? value : std::nullopt;
    }

    void setStatus(std::string text) {
        message_ = std::move(text);
        const auto accessible = std::string(title) + ". " + message_;
        status_.stringValue = [NSString stringWithUTF8String:accessible.c_str()];
        surface_.invalidate(bounds);
    }

    void setChannel(std::uint32_t value) {
        input_.update(std::to_string(value + 1), true, false);
        refresh();
    }

    void accept() {
        try {
            const auto value = refresh();
            if (!value) return;
            create_(*value);
            setChannel(nextUnused(occupied_(), *value + 1));
            input_.focus();
        } catch (const std::exception& error) {
            setStatus(error.what());
        }
    }

    void paint(sequence::Painter& painter) const {
        using sequence::Font;
        using sequence::TextAlignment;
        constexpr auto ink = 0xff000000u;
        painter.fill(bounds, 0xffededed);
        painter.outline(bounds, 0xff666666);
        painter.text({20, 8, 310, 22}, title, Font::captionBold, 17, ink, TextAlignment::centre);
        painter.paragraph({20, 42, 310, 42}, message_, Font::caption, 15, ink, TextAlignment::centre);
        painter.text(caption, "PChannel", Font::caption, 12, ink);
        paintTimedPositionNumber(painter, field, {}, 13, input_.focused());

        const auto current = root_.window.firstResponder;
        for (std::size_t index = 0; index < buttons_.size(); ++index) {
            const auto* button = buttons_[index];
            paintClassicButton(painter, buttonFrames[index], {button.title.UTF8String, 12, button.enabled != NO,
                button->hovered != NO, button->pressed != NO, false, current == button});
        }
    }

    OccupiedChannels occupied_;
    CreatePart create_;
    ProducerClassicDialogView* root_ = [ProducerClassicDialogView new];
    ProducerClassicDialogView* inputAnchor_ = [ProducerClassicDialogView new];
    NSTextField* status_ = nil;
    std::string message_;
    std::array<ProducerClassicExactButton*, 2> buttons_{};
    id monitor_ = nil;
    PropertyNumberInput input_;
    sequence::View surface_;
    AppKitModalWindow window_;
};

SequencePartWindow::SequencePartWindow(OccupiedChannels occupied, CreatePart create)
    : impl_(std::make_unique<Impl>(std::move(occupied), std::move(create))) {}

SequencePartWindow::~SequencePartWindow() = default;

bool SequencePartWindow::show(void* owner, sequence::Rect anchor, std::function<void()> closed) {
    return impl_->show(owner, anchor, std::move(closed));
}

bool SequencePartWindow::active() const { return impl_->active(); }

}
