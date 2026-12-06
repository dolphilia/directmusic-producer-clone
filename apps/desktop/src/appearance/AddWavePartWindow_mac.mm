#include "AddWavePartWindow.h"

#include "AppKitModalWindow.h"
#include "ClassicButtonPaint.h"
#include "ClassicDialogControls_mac.h"
#include "PropertyFrame.h"
#include "PropertyNumberInput.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <exception>
#include <optional>
#include <utility>

namespace desktop {
namespace {
using sequence::Rect;
constexpr auto title = "Add Wave Part(s)";
constexpr std::uint32_t channelCount = 0xfffffffcu;
constexpr Rect bounds{0, 0, 310, 91};
constexpr Rect caption{10, 9, 74, 18}, nameFrame{157, 9, 140, 18}, statusFrame{10, 31, 287, 18};
constexpr Rect field{86, 9, 52, 18}, inputFrame{87, 10, 35, 16};
constexpr std::array buttonFrames{Rect{12, 54, 157, 22}, Rect{182, 54, 105, 22},
                                  Rect{122, 10, 15, 8}, Rect{122, 18, 15, 8}};
constexpr std::size_t createPart = 0, closeDialog = 1, increment = 2, decrement = 3;

void paintLabel(sequence::Painter& painter, Rect frame, std::string_view text) {
    painter.text({frame.x + 3, frame.y, frame.width - 5, frame.height},
        text, sequence::Font::caption, 11, 0xff000000);
}
}

struct AddWavePartWindow::Impl {
    Impl(std::set<std::uint32_t> occupied, std::function<std::string(std::uint32_t)> channelName,
         std::function<void(std::uint32_t)> create)
        : occupied(std::move(occupied)), channelName(std::move(channelName)), create(std::move(create)),
          input("PChannel", 10, {
              .cancel = [this] { window.finish(0); },
              .tab = [this](bool backwards) { focus(backwards || !buttons[createPart].enabled ? closeDialog : createPart); },
              .focusChanged = [this] { surface.invalidate(field); },
              .change = [this](std::string) { updateChannel(); },
              .returnPressed = [this] { accept(); },
              .submitOnTab = false, .spinsWithArrowKeys = false, .handlesTabKey = true
          }, "0123456789", 10.5f, {1, 0}),
          surface([this](auto& painter) { paint(painter); },
              {.unavailableMessage = "Add Wave Part display unavailable", .sequenceDiagnostics = true,
               .failureVariable = "PRODUCER_ADD_WAVE_PART_SURFACE_FAILURE", .surfaceName = "Add Wave Part form",
               .stackBelowSubviews = true}) {
        [root addSubview:inputAnchor];
        addClassicDialogLabel(root, caption, "PChannel:");
        name = addClassicDialogLabel(root, nameFrame, "");
        name.accessibilityTitle = @"PChannel name";
        status = addClassicDialogLabel(root, statusFrame, "");
        const std::array titles{@"Create New Part", @"Close", @"Increase PChannel", @"Decrease PChannel"};
        for (std::size_t i = 0; i < buttons.size(); ++i) {
            ProducerClassicExactButton* button = i < increment ? [ProducerClassicExactButton new]
                : [ProducerClassicSpinButton new];
            if (i >= increment) static_cast<ProducerClassicSpinButton*>(button).initialDelay = 0;
            const auto frame = buttonFrames[i];
            button.frame = NSMakeRect(frame.x, frame.y, frame.width, frame.height);
            button.title = titles[i];
            button.buttonType = NSButtonTypeMomentaryPushIn;
            button.focusRingType = NSFocusRingTypeNone;
            button.target = button;
            button.action = @selector(invoke:);
            button->activate = [this, i] {
                if (i == createPart) accept();
                else if (i == closeDialog) window.finish(0);
                else step(i == increment ? 1 : -1);
            };
            button->redraw = [this, frame] { surface.invalidate(frame); };
            [root addSubview:button];
            buttons[i] = button;
            [button release];
        }
        setCandidate(this->occupied.empty() ? 0 : std::min(*this->occupied.rbegin(), channelCount - 2) + 1);
    }

    ~Impl() {
        window.close();
        [inputAnchor release];
        [root release];
    }

    bool attach(NSView* owner) {
        root.frame = owner.bounds;
        inputAnchor.frame = root.bounds;
        [owner addSubview:root];
        surface.attach(root, bounds);
        input.attach(inputAnchor, inputFrame);
        monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return key(event); }];
        input.focus();
        return input.attached();
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        for (const auto index : {increment, decrement})
            [static_cast<ProducerClassicSpinButton*>(buttons[index]) stopRepeating];
        input.detach();
        surface.detach();
        [root removeFromSuperview];
    }

    void focus(std::size_t index) { [root.window makeFirstResponder:buttons[index]]; }

    NSEvent* key(NSEvent* event) {
        if (event.window != root.window || root.window.attachedSheet) return event;
        const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift);
        if (modifiers == NSEventModifierFlagCommand && event.keyCode == 13) {
            window.finish(0);
            return nil;
        }
        if (input.focused()) return event;
        const auto current = root.window.firstResponder;
        if (event.keyCode == 48 && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) {
            const auto backwards = modifiers == NSEventModifierFlagShift;
            if (current == buttons[backwards ? createPart : closeDialog] || !buttons[createPart].enabled)
                input.focus();
            else focus(backwards ? createPart : closeDialog);
        } else if (modifiers != 0) return event;
        else if (event.keyCode == 53) window.finish(0);
        else if (event.keyCode == 36 || event.keyCode == 76 || event.keyCode == 49) {
            if (current == buttons[closeDialog]) window.finish(0);
            else accept();
        } else return event;
        return nil;
    }

    std::optional<std::uint32_t> channel() const {
        const auto value = input.text();
        std::uint32_t display = 0;
        const auto* end = value.data() + value.size();
        const auto [ptr, error] = std::from_chars(value.data(), end, display);
        if (error != std::errc{} || ptr != end || display == 0 || display > channelCount) return {};
        return display - 1;
    }

    void updateChannel() {
        const auto value = channel();
        auto channelText = value ? channelName(*value) : std::string{};
        if (value && channelText.empty()) channelText = std::to_string(*value + 1);
        name.stringValue = [NSString stringWithUTF8String:channelText.c_str()];
        status.stringValue = !value ? @"Enter a PChannel number"
            : occupied.contains(*value) ? @"PChannel is used" : @"PChannel is unused";
        buttons[createPart].enabled = value.has_value();
        buttons[increment].enabled = !value || *value + 1 < channelCount;
        buttons[decrement].enabled = value && *value > 0;
        surface.invalidate(bounds);
    }

    void setCandidate(std::uint32_t value) {
        input.update(std::to_string(value + 1), true, false);
        updateChannel();
    }

    void step(int delta) {
        const auto value = static_cast<std::int64_t>(channel().value_or(0)) + delta;
        const auto next = input.text().empty() ? 0 : std::clamp<std::int64_t>(value, 0, channelCount - 1);
        setCandidate(static_cast<std::uint32_t>(next));
        input.focus();
    }

    void accept() {
        const auto value = channel();
        if (!value) return;
        try {
            create(*value);
            occupied.insert(*value);
            setCandidate(std::min(*value + 1, channelCount - 1));
            input.focus();
        } catch (const std::exception& error) {
            status.stringValue = [NSString stringWithUTF8String:error.what()];
            surface.invalidate(statusFrame);
        }
    }

    void paint(sequence::Painter& painter) const {
        painter.fill(bounds, 0xfff0f0f0);
        painter.fill(nameFrame, 0xffeeeeee);
        painter.outline(nameFrame, 0xffa3a3a3);
        paintLabel(painter, caption, "PChannel:");
        paintLabel(painter, nameFrame, name.stringValue.UTF8String);
        paintLabel(painter, statusFrame, status.stringValue.UTF8String);
        paintPropertyNumberBevel(painter, field, true);
        if (input.focused())
            painter.outline({field.x + 1, field.y + 1, field.width - 2, field.height - 2}, 0xff8681cf);
        const auto current = root.window.firstResponder;
        for (const auto index : {createPart, closeDialog}) {
            auto* button = buttons[index];
            paintClassicButton(painter, buttonFrames[index], {button.title.UTF8String, 11, button.enabled != NO,
                false, button->pressed != NO, index == createPart && button.enabled, current == button, 0});
        }
        for (const auto index : {increment, decrement}) {
            auto* button = buttons[index];
            paintPropertySpin(painter, buttonFrames[index], index == increment, button.enabled != NO, button->pressed != NO);
        }
    }

    std::set<std::uint32_t> occupied;
    std::function<std::string(std::uint32_t)> channelName;
    std::function<void(std::uint32_t)> create;
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    ProducerClassicDialogView* inputAnchor = [ProducerClassicDialogView new];
    NSTextField* name = nil;
    NSTextField* status = nil;
    std::array<ProducerClassicExactButton*, 4> buttons{};
    id monitor = nil;
    PropertyNumberInput input;
    sequence::View surface;
    AppKitModalWindow window;
};

AddWavePartWindow::AddWavePartWindow(std::set<std::uint32_t> occupied,
    std::function<std::string(std::uint32_t)> channelName, std::function<void(std::uint32_t)> create)
    : impl_(std::make_unique<Impl>(std::move(occupied), std::move(channelName), std::move(create))) {}
AddWavePartWindow::~AddWavePartWindow() = default;

bool AddWavePartWindow::show(void* owner, std::function<void()> closed) {
    auto* content = impl_.get();
    return content->window.show(owner, title, static_cast<int>(bounds.width), static_cast<int>(bounds.height),
        [content](void* anchor) { return content->attach(static_cast<NSView*>(anchor)); },
        [content] { content->detach(); }, [closed = std::move(closed)](int) { if (closed) closed(); },
        AppKitModalCaption::system);
}

bool AddWavePartWindow::active() const { return impl_->window.active(); }

}
