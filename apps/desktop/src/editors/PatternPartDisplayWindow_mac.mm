#include "PatternPartDisplayWindow.h"

#include "PatternPartChoiceWindow.h"
#include "../appearance/AppKitModalWindow.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <optional>
#include <utility>

namespace desktop {
namespace {
using sequence::Rect;
constexpr Rect bounds{0, 0, PatternPartDisplayWindow::width, PatternPartDisplayWindow::height};
constexpr Rect caption{14, 16, 66, 22}, numberFrame{82, 16, 55, 22}, nameFrame{158, 16, 130, 22}, statusFrame{184, 43, 111, 46};
constexpr std::array<Rect, 4> buttonFrames{{{13, 45, 158, 23}, {13, 74, 158, 23}, {13, 103, 158, 23}, {183, 103, 105, 23}}};
constexpr std::array<Rect, 2> spinFrames{{{137, 16, 15, 11}, {137, 27, 15, 11}}};
enum Button : std::size_t { displayPart, createPart, linkPart, closeWindow };

ClassicTextInput::Style fieldStyle(bool editable) {
    ClassicTextInput::Style style;
    style.size = 9.25f;
    style.textInset = {4, 0};
    style.editingInset = {2, 2};
    style.selection = 0xffc3c3fb;
    style.border = ClassicTextInput::Border::simpleInset;
    style.centreUnfocusedText = true;
    style.editable = editable;
    style.digitLimit = editable ? 10 : 0;
    style.background = editable ? 0xffffffff : 0xffe1dfdb;
    return style;
}

NSRect nativeRect(Rect rect) { return NSMakeRect(rect.x, rect.y, rect.width, rect.height); }

Rect centredChoiceFrame(NSWindow* parent, bool display) {
    const auto whole = NSMaxY(NSScreen.screens.firstObject.frame);
    const auto local = parent.contentView;
    const auto owner = [parent convertRectToScreen:[local convertRect:local.bounds toView:nil]];
    auto* screen = parent.screen;
    if (!screen) screen = NSScreen.mainScreen;
    const auto visible = NSInsetRect(screen.visibleFrame, 12, 12);
    const int width = PatternPartChoiceWindow::width, height = PatternPartChoiceWindow::height(display);
    const auto x = std::floor(NSMidX(owner)) - width / 2;
    const auto y = whole - std::ceil(NSMidY(owner)) - height / 2;
    const auto top = whole - NSMaxY(visible);
    return {static_cast<float>(std::clamp(x, NSMinX(visible), std::max(NSMinX(visible), NSMaxX(visible) - width))),
            static_cast<float>(std::clamp(y, top, std::max(top, top + NSHeight(visible) - height))),
            static_cast<float>(width), static_cast<float>(height)};
}
}

struct PatternPartDisplayWindow::Impl {
    Impl(std::uint32_t first, std::uint32_t maxChannel, bool hasReferences, ChannelName nameFor,
         ReferenceCount countFor, AddDisplay add, PartChoices choicesFor)
        : limit(maxChannel), hasReferences(hasReferences), nameFor(std::move(nameFor)), countFor(std::move(countFor)),
          addDisplay(std::move(add)), choicesFor(std::move(choicesFor)),
          number("PChannel", "", {
              [this](std::string) { apply(Action::create); },
              [this](bool requested) { if (requested) modal.finish(0); },
              [this](std::string) { update(); },
              [this](bool backwards) { moveFocus(backwards); }, {},
              [this](int delta) { step(delta); }
          }, fieldStyle(true)), name("PChannel name", "", {}, fieldStyle(false)),
          surface([this](auto& painter) { paint(painter); },
              {.unavailableMessage = "Pattern part display unavailable", .failureVariable = "PRODUCER_PATTERN_PART_FORM_SURFACE_FAILURE",
               .surfaceName = "Pattern part display form", .stackBelowSubviews = true}) {
        [root addSubview:inputAnchor];
        addClassicDialogLabel(root, caption, "PChannel:");
        status = addClassicDialogLabel(root, statusFrame, "");
        const std::array titles{@"Display Existing PartRef", @"Create New Part", @"Link To Existing Part...", @"Close"};
        for (std::size_t index = 0; index < buttons.size(); ++index) {
            auto* button = [ProducerClassicExactButton new];
            configure(button, titles[index], buttonFrames[index], [this, index] { activate(index); });
            buttons[index] = button;
        }
        for (std::size_t index = 0; index < spins.size(); ++index) {
            auto* button = [ProducerClassicSpinButton new];
            button->preservesMouseFocus = YES;
            button.initialDelay = 0.4;
            button.repeatInterval = 0.08;
            configure(button, index == 0 ? @"Increase PChannel" : @"Decrease PChannel", spinFrames[index],
                [this, index] { step(index == 0 ? 1 : -1); });
            spins[index] = button;
        }
        auto next = first < limit ? first : 0;
        while (this->countFor(next) != 0) {
            if (++next == limit) next = 0;
        }
        setChannel(next);
    }

    ~Impl() {
        if (activeDialog == this) activeDialog = nullptr;
        choice.reset();
        modal.close();
        [inputAnchor release];
        [root release];
    }

    void configure(ProducerClassicDialogButton* button, NSString* title, Rect frame, std::function<void()> action) {
        button.frame = nativeRect(frame);
        button.title = title;
        button.focusRingType = NSFocusRingTypeNone;
        button.buttonType = NSButtonTypeMomentaryPushIn;
        button.target = button;
        button.action = @selector(invoke:);
        button->redraw = [this, frame] { surface.invalidate(frame); };
        button->activate = std::move(action);
        [root addSubview:button];
        [button release];
    }

    bool attach(NSView* anchor) {
        if (!anchor.window) return false;
        root.frame = anchor.bounds;
        inputAnchor.frame = root.bounds;
        [anchor addSubview:root];
        surface.attach(root, bounds);
        if (!number.attach(inputAnchor, numberFrame) || !name.attach(inputAnchor, nameFrame)) return false;
        number.focus();
        keyMonitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return key(event); }];
        return true;
    }

    void detach() {
        if (keyMonitor) [NSEvent removeMonitor:std::exchange(keyMonitor, nil)];
        for (auto* spin : spins) [spin stopRepeating];
        number.detach(false);
        name.detach(false);
        surface.detach();
        [root removeFromSuperview];
    }

    std::uint64_t enteredNumber() const {
        const auto text = number.text();
        std::uint64_t value = 0;
        const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
        return result.ec == std::errc{} ? value : 0;
    }

    std::optional<std::uint32_t> channel() const {
        const auto value = enteredNumber();
        if (value == 0 || value > limit) return std::nullopt;
        return static_cast<std::uint32_t>(value - 1);
    }

    void setChannel(std::uint32_t channel) {
        number.setText(std::to_string(std::uint64_t{channel} + 1));
        if (number.focused()) number.focus();
        update();
    }

    void step(int delta) {
        const auto value = std::clamp<std::int64_t>(static_cast<std::int64_t>(enteredNumber()) + delta, 1, limit);
        setChannel(static_cast<std::uint32_t>(value - 1));
    }

    void update() {
        const auto value = channel();
        const auto references = value ? countFor(*value) : 0;
        name.setText(value ? nameFor(*value) : std::string{});
        const auto label = !value ? "Enter a PChannel" : references == 0 ? "PChannel is unused" : references == 1 ?
            "PChannel has one\nPart Reference" : "PChannel has multiple\nPart References";
        status.stringValue = [NSString stringWithUTF8String:label];
        [status setAccessibilityValue:status.stringValue];
        buttons[displayPart].title = references > 1 ? @"Choose Existing PartRef..." : @"Display Existing PartRef";
        buttons[displayPart].enabled = references != 0;
        buttons[createPart].enabled = value.has_value();
        buttons[linkPart].enabled = value.has_value() && hasReferences;
        surface.invalidate(bounds);
    }

    bool apply(Action action, std::size_t reference = 0) {
        const auto value = channel();
        if (!value || !addDisplay(*value, action, reference)) return false;
        hasReferences = true;
        setChannel(std::min(*value + 1, limit - 1));
        if (action == Action::display) number.focus();
        else [root.window makeFirstResponder:buttons[action == Action::create ? createPart : linkPart]];
        return true;
    }

    void choose(Action action) {
        const auto value = channel();
        if (!value) return;
        auto entries = choicesFor(action, *value);
        if (entries.empty()) return;
        const bool display = action == Action::display;
        if (display && entries.size() == 1) {
            apply(action, entries.front().reference);
            return;
        }
        std::vector<std::string> captions;
        captions.reserve(entries.size());
        for (auto& entry : entries) captions.push_back(std::move(entry.label));
        choice = std::make_unique<PatternPartChoiceWindow>(display, std::move(captions));
        choice->show(root, centredChoiceFrame(root.window, display), [this, action, entries = std::move(entries)](int result) {
            if (result > 0 && apply(action, entries.at(static_cast<std::size_t>(result - 1)).reference)) return;
            [root.window makeFirstResponder:buttons[action == Action::display ? displayPart : linkPart]];
        });
    }

    void activate(std::size_t button) {
        if (button == closeWindow) modal.finish(0);
        else if (button == createPart) apply(Action::create);
        else choose(button == displayPart ? Action::display : Action::link);
    }

    void moveFocus(bool backwards) {
        auto* input = static_cast<NSView*>(number.accessibilityHandle());
        const std::array<NSView*, 5> order{input, buttons[displayPart], buttons[createPart], buttons[linkPart], buttons[closeWindow]};
        const auto focused = number.focused() ? input : root.window.firstResponder;
        const auto first = std::ranges::find(order, focused) - order.begin();
        const auto count = static_cast<int>(order.size());
        const auto direction = backwards ? -1 : 1;
        for (int step = 1; step <= count; ++step) {
            auto* next = order[static_cast<std::size_t>((first + count + direction * step) % count)];
            if (next == input) {
                if (number.focus()) return;
            } else if (static_cast<NSButton*>(next).enabled && [root.window makeFirstResponder:next]) return;
        }
    }

    NSEvent* key(NSEvent* event) {
        if (event.window != root.window || number.focused()) return event;
        switch (event.keyCode) {
            case 53: modal.finish(0); return nil;
            case 36: case 76: apply(Action::create); return nil;
            case 48: moveFocus((event.modifierFlags & NSEventModifierFlagShift) != 0); return nil;
            default: return event;
        }
    }

    void paint(sequence::Painter& painter) const {
        painter.fill(bounds, 0xffedebe7);
        painter.fill(numberFrame, 0xffffffff);
        painter.fill(nameFrame, 0xffe1dfdb);
        painter.text({caption.x + 5, caption.y, caption.width - 10, caption.height}, "PChannel:", sequence::Font::caption, 11, 0xff000000);
        painter.paragraph(statusFrame, status.stringValue.UTF8String, sequence::Font::caption, 11, 0xff000000);
        for (std::size_t index = 0; index < buttons.size(); ++index) {
            const auto* button = buttons[index];
            paintClassicButton(painter, buttonFrames[index], {button.title.UTF8String, 11, button.enabled != NO,
                false, button->pressed != NO, index == createPart && button.enabled,
                root.window.firstResponder == button});
        }
        for (std::size_t index = 0; index < spins.size(); ++index)
            paintPropertySpin(painter, spinFrames[index], index == 0, spins[index].enabled != NO, spins[index]->pressed != NO);
    }

    bool snapshot(const char* path) const {
        if (choice && choice->visible()) return choice->snapshot(path);
        return modal.visible() && snapshotClassicDialogView(root, path);
    }

    static Impl* activeDialog;
    const std::uint32_t limit;
    bool hasReferences;
    ChannelName nameFor;
    ReferenceCount countFor;
    AddDisplay addDisplay;
    PartChoices choicesFor;
    ClassicTextInput number, name;
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    ProducerClassicDialogView* inputAnchor = [ProducerClassicDialogView new];
    NSTextField* status = nil;
    std::array<ProducerClassicDialogButton*, 4> buttons{};
    std::array<ProducerClassicSpinButton*, 2> spins{};
    id keyMonitor = nil;
    sequence::View surface;
    AppKitModalWindow modal;
    std::unique_ptr<PatternPartChoiceWindow> choice;
};

PatternPartDisplayWindow::Impl* PatternPartDisplayWindow::Impl::activeDialog = nullptr;

PatternPartDisplayWindow::PatternPartDisplayWindow(std::uint32_t first, std::uint32_t maxChannel, bool hasReferences,
        ChannelName nameFor, ReferenceCount countFor, AddDisplay add, PartChoices choicesFor)
    : impl_(std::make_unique<Impl>(first, maxChannel, hasReferences, std::move(nameFor), std::move(countFor),
        std::move(add), std::move(choicesFor))) {}
PatternPartDisplayWindow::~PatternPartDisplayWindow() = default;

bool PatternPartDisplayWindow::show(void* owner, Rect screenContentBounds, std::function<void()> closed) {
    auto* content = impl_.get();
    const auto opened = content->modal.show(owner, "Add New Part Display", width, height,
        [content](void* anchor) { return content->attach(static_cast<NSView*>(anchor)); }, [content] { content->detach(); },
        [content, closed = std::move(closed)](int) {
            if (Impl::activeDialog == content) Impl::activeDialog = nullptr;
            if (closed) closed();
        }, AppKitModalCaption::system, screenContentBounds);
    if (opened) Impl::activeDialog = content;
    return opened;
}

bool PatternPartDisplayWindow::active() const { return impl_->modal.active(); }
bool PatternPartDisplayWindow::snapshotActive(const char* path) {
    return Impl::activeDialog && Impl::activeDialog->snapshot(path);
}

}
