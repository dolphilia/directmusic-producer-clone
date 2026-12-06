#include "PatternLengthDialog.h"

#include "../appearance/AppKitModalWindow.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <utility>

namespace desktop {
namespace {
using sequence::Rect;
constexpr auto title = "Set Pattern Length";
constexpr Rect bounds{0, 0, 270, 68}, caption{10, 24, 61, 17}, inputFrame{73, 24, 31, 16};
constexpr std::array frames{Rect{188, 9, 70, 21}, Rect{188, 34, 70, 21}, Rect{104, 24, 16, 8}, Rect{104, 32, 16, 8}};
constexpr std::size_t accept = 0, cancel = 1, increment = 2, decrement = 3;

ClassicTextInput::Style measuresStyle(unsigned maximum) {
    ClassicTextInput::Style style;
    style.size = 9.25f;
    style.selection = 0xff0066b8;
    style.selectionInk = 0xffffffff;
    style.textInset = {2, 1};
    style.editingInset = {2, 1};
    style.border = ClassicTextInput::Border::simpleInset;
    style.digitLimit = std::to_string(maximum).size();
    return style;
}
}

struct PatternLengthDialog::Impl {
    explicit Impl(unsigned measures)
        : maximum(std::max(999u, measures)),
          input("Measures", std::to_string(measures), {
              [this](std::string) { confirm(); },
              [this](bool requested) { if (requested) window.finish(0); },
              [this](std::string) { validate(); },
              [this](bool backwards) { focus(backwards || !buttons[accept].enabled ? cancel : accept); },
              {}, [this](int delta) { step(delta); }
          }, measuresStyle(maximum)),
          surface([this](auto& painter) { paint(painter); },
              {.unavailableMessage = "Pattern Length unavailable",
               .failureVariable = "PRODUCER_PATTERN_LENGTH_SURFACE_FAILURE", .surfaceName = "Pattern Length",
               .stackBelowSubviews = true}) {
        [root addSubview:inputAnchor];
        addClassicDialogLabel(root, caption, "Measures:");
        const std::array captions{@"OK", @"Cancel", @"Increase Measures", @"Decrease Measures"};
        for (std::size_t index = 0; index < buttons.size(); ++index) {
            ProducerClassicExactButton* button = index < increment ? [ProducerClassicExactButton new]
                : [ProducerClassicSpinButton new];
            const auto frame = frames[index];
            button.frame = NSMakeRect(frame.x, frame.y, frame.width, frame.height);
            button.title = captions[index];
            button.buttonType = NSButtonTypeMomentaryPushIn;
            button.focusRingType = NSFocusRingTypeNone;
            button.target = button;
            button.action = @selector(invoke:);
            button->redraw = [this] { surface.invalidate(bounds); };
            button->activate = [this, index] {
                if (index == accept) confirm();
                else if (index == cancel) window.finish(0);
                else step(index == increment ? 1 : -1);
            };
            [root addSubview:button];
            buttons[index] = button;
            [button release];
        }
        validate();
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
        if (!input.attach(inputAnchor, inputFrame)) return false;
        input.focus();
        monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return key(event); }];
        current = this;
        return true;
    }

    void detach() {
        if (current == this) current = nullptr;
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        for (const auto index : {increment, decrement})
            [static_cast<ProducerClassicSpinButton*>(buttons[index]) stopRepeating];
        input.detach(false);
        surface.detach();
        [root removeFromSuperview];
    }

    void focus(std::size_t index) { [root.window makeFirstResponder:buttons[index]]; }

    NSEvent* key(NSEvent* event) {
        if (event.window != root.window) return event;
        const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift);
        if (modifiers == NSEventModifierFlagCommand && event.keyCode == 13) {
            window.finish(0);
            return nil;
        }
        if (input.focused()) return event;
        const auto focused = root.window.firstResponder;
        if (event.keyCode == 48 && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) {
            const auto backwards = modifiers == NSEventModifierFlagShift;
            if (focused == buttons[backwards ? accept : cancel] || !buttons[accept].enabled) input.focus();
            else focus(backwards ? accept : cancel);
        } else if (modifiers != 0) return event;
        else if (event.keyCode == 53) window.finish(0);
        else if (event.keyCode == 36 || event.keyCode == 76 || event.keyCode == 49) {
            if (focused == buttons[cancel]) window.finish(0);
            else confirm();
        } else return event;
        return nil;
    }

    std::uint64_t number() const {
        const auto text = input.text();
        std::uint64_t result = 0;
        const auto* end = text.data() + text.size();
        const auto parsed = std::from_chars(text.data(), end, result);
        return parsed.ec == std::errc{} && parsed.ptr == end ? result : 0;
    }

    std::optional<unsigned> value() const {
        const auto result = number();
        return result >= 1 && result <= maximum ? std::optional(static_cast<unsigned>(result)) : std::nullopt;
    }

    void validate() {
        buttons[accept].enabled = value().has_value();
        surface.invalidate(bounds);
    }

    void step(int delta) {
        const auto old = static_cast<std::int64_t>(number());
        input.setText(std::to_string(std::clamp<std::int64_t>(old + delta, 1, maximum)));
        input.focus();
        validate();
    }

    void confirm() {
        accepted = value();
        if (accepted) window.finish(1);
    }

    void paint(sequence::Painter& painter) const {
        painter.fill(bounds, 0xffefefef);
        painter.fill(inputFrame, 0xffffffff);
        painter.text(caption, "Measures:", sequence::Font::caption, 11, 0xff000000);
        for (const auto index : {increment, decrement}) {
            const auto* button = buttons[index];
            paintPropertySpin(painter, frames[index], index == increment, button.enabled != NO, button->pressed != NO);
        }
        const auto focused = root.window.firstResponder;
        for (const auto index : {accept, cancel}) {
            auto* button = buttons[index];
            paintClassicButton(painter, frames[index], {button.title.UTF8String, 11, button.enabled != NO, false,
                button->pressed != NO, index == cancel ? focused == button : focused != buttons[cancel], focused == button});
        }
    }

    static inline Impl* current = nullptr;
    const unsigned maximum;
    std::optional<unsigned> accepted;
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    ProducerClassicDialogView* inputAnchor = [ProducerClassicDialogView new];
    std::array<ProducerClassicExactButton*, 4> buttons{};
    id monitor = nil;
    ClassicTextInput input;
    sequence::View surface;
    AppKitModalWindow window;
};

PatternLengthDialog::PatternLengthDialog(unsigned measures) : impl_(std::make_unique<Impl>(measures)) {}
PatternLengthDialog::~PatternLengthDialog() = default;

bool PatternLengthDialog::show(void* owner, Finish finished) {
    auto* content = impl_.get();
    return content->window.show(owner, title, static_cast<int>(bounds.width), static_cast<int>(bounds.height),
        [content](void* anchor) { return content->attach(static_cast<NSView*>(anchor)); },
        [content] { content->detach(); },
        [content, finished = std::move(finished)](int result) {
            finished(result == 1 ? content->accepted : std::nullopt);
        }, AppKitModalCaption::system);
}

bool PatternLengthDialog::snapshotCurrent(const char* path) {
    const auto* content = Impl::current;
    return content && content->window.visible() && snapshotClassicDialogView(content->root, path);
}

}
