#include "AlternateTempoWindow.h"

#include "AppKitModalWindow.h"
#include "ClassicButtonPaint.h"
#include "ClassicDialogControls_mac.h"
#include "PropertyFrame.h"
#include "PropertyNumberInput.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <locale>
#include <optional>
#include <sstream>
#include <utility>

namespace desktop {
namespace {
using sequence::Rect;
constexpr auto title = "Alternate Tempo";
constexpr Rect bounds{0, 0, 326, 71};
constexpr Rect caption{18, 27, 92, 18};
constexpr Rect unit{180, 27, 14, 18};
constexpr Rect field{115, 27, 60, 18};
constexpr Rect inputFrame{116, 28, 43, 16};
constexpr std::array buttonFrames{Rect{225, 13, 86, 22}, Rect{225, 38, 86, 22},
                                  Rect{159, 28, 15, 8}, Rect{159, 36, 15, 8}};
constexpr std::size_t confirm = 0, cancel = 1, increment = 2, decrement = 3;

std::string percentText(double value) {
    std::ostringstream output;
    output.imbue(std::locale::classic());
    output << std::fixed << std::setprecision(6) << value;
    auto text = output.str();
    text.erase(text.find_last_not_of('0') + 1);
    if (text.ends_with('.')) text.pop_back();
    return text;
}

std::optional<double> parsePercent(const std::string& text, bool requireWholeText) {
    std::istringstream input(text);
    input.imbue(std::locale::classic());
    double value = 0;
    if (!(input >> value) || !std::isfinite(value)) return {};
    if (requireWholeText && !(input >> std::ws).eof()) return {};
    return value;
}

}

struct AlternateTempoWindow::Impl {
    Impl(double percent, int minimum, int maximum, std::function<bool(double)> apply)
        : minimum(minimum), maximum(maximum), apply(std::move(apply)),
          input("Alternate Tempo (%)", 12, {
              .cancel = [this] { window.finish(0); },
              .tab = [this](bool backwards) { focus(backwards ? cancel : confirm); },
              .focusChanged = [this] { surface.invalidate(bounds); },
              .returnPressed = [this] { accept(); },
              .submitOnTab = false, .spinsWithArrowKeys = false, .handlesTabKey = true
          }, "0123456789.-", 10.5f, {1, 0}, PropertyNumberInput::Selection::blue),
          surface([this](auto& painter) { paint(painter); },
              {.unavailableMessage = "Alternate Tempo unavailable", .sequenceDiagnostics = true,
               .failureVariable = "PRODUCER_TRANSPORT_NUMBER_SURFACE_FAILURE",
               .surfaceName = "Alternate Tempo form", .stackBelowSubviews = true}) {
        [root addSubview:inputAnchor];
        addClassicDialogLabel(root, caption, title);
        addClassicDialogLabel(root, unit, "%");
        input.setDrawsUnfocusedText(false);
        input.update(percentText(percent), true, false);
        const std::array captions{@"OK", @"Cancel", @"Increase Alternate Tempo (%)", @"Decrease Alternate Tempo (%)"};
        for (std::size_t i = 0; i < buttons.size(); ++i) {
            ProducerClassicExactButton* button = i < increment ? [ProducerClassicExactButton new]
                : [ProducerClassicSpinButton new];
            if (i >= increment) {
                auto* spin = static_cast<ProducerClassicSpinButton*>(button);
                spin.initialDelay = 0.45;
                spin.repeatInterval = 0.09;
            }
            const auto frame = buttonFrames[i];
            button.frame = NSMakeRect(frame.x, frame.y, frame.width, frame.height);
            button.title = captions[i];
            button.buttonType = NSButtonTypeMomentaryPushIn;
            button.focusRingType = NSFocusRingTypeNone;
            button.target = button;
            button.action = @selector(invoke:);
            button->activate = [this, i] {
                if (i == confirm) accept();
                else if (i == cancel) window.finish(0);
                else step(i == increment ? 1 : -1);
            };
            button->redraw = [this] { surface.invalidate(bounds); };
            [root addSubview:button];
            buttons[i] = button;
            [button release];
        }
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
        if (event.window != root.window || input.focused() || root.window.attachedSheet) return event;
        const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift);
        const auto current = root.window.firstResponder;
        if (event.keyCode == 48 && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) {
            const auto backwards = modifiers == NSEventModifierFlagShift;
            if (current == buttons[backwards ? confirm : cancel]) input.focus();
            else focus(backwards ? confirm : cancel);
        } else if (modifiers != 0) return event;
        else if (event.keyCode == 53) window.finish(0);
        else if (event.keyCode == 36 || event.keyCode == 76 || event.keyCode == 49) {
            if (current == buttons[cancel]) window.finish(0);
            else accept();
        } else return event;
        return nil;
    }

    void step(int delta) {
        const auto value = parsePercent(input.text(), false).value_or(0.0) + delta;
        input.update(percentText(std::clamp(value, double(minimum), double(maximum))), true, false);
        surface.invalidate(field);
    }

    void accept() {
        const auto percent = parsePercent(input.text(), true);
        if (!percent) {
            window.showInformation(title, "Enter a numeric percentage.", [this] { input.focus(); });
            return;
        }
        if (apply(std::clamp(*percent, double(minimum), double(maximum)))) window.finish(1);
    }

    void paint(sequence::Painter& painter) const {
        painter.fill(bounds, 0xffefefef);
        painter.text(caption, title, sequence::Font::caption, 11, 0xff000000, sequence::TextAlignment::left);
        painter.text(unit, "%", sequence::Font::caption, 11, 0xff000000, sequence::TextAlignment::left);
        painter.fill({field.x, field.y, field.width - 15, field.height}, 0xffffffff);
        paintInsetTextFrame(painter, field, true);
        if (!input.focused()) {
            const Rect text{inputFrame.x + 3, inputFrame.y, inputFrame.width - 3, inputFrame.height};
            painter.text(text, input.text(), sequence::Font::caption, 10.5f, 0xff000000, sequence::TextAlignment::left);
        }
        const auto current = root.window.firstResponder;
        for (const auto index : {confirm, cancel}) {
            auto* button = buttons[index];
            paintClassicButton(painter, buttonFrames[index], {button.title.UTF8String, 11, true, false,
                button->pressed != NO, index == cancel ? current == button : current != buttons[cancel], current == button});
        }
        for (const auto index : {increment, decrement})
            paintPropertySpin(painter, buttonFrames[index], index == increment, true, buttons[index]->pressed != NO);
    }

    const int minimum, maximum;
    std::function<bool(double)> apply;
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    ProducerClassicDialogView* inputAnchor = [ProducerClassicDialogView new];
    std::array<ProducerClassicExactButton*, 4> buttons{};
    id monitor = nil;
    PropertyNumberInput input;
    sequence::View surface;
    AppKitModalWindow window;
};

AlternateTempoWindow::AlternateTempoWindow(double percent, int minimum, int maximum, std::function<bool(double)> apply)
    : impl_(std::make_unique<Impl>(percent, minimum, maximum, std::move(apply))) {}
AlternateTempoWindow::~AlternateTempoWindow() = default;

bool AlternateTempoWindow::show(void* owner, std::function<void()> closed) {
    auto* content = impl_.get();
    return content->window.show(owner, title, static_cast<int>(bounds.width), static_cast<int>(bounds.height),
        [content](void* anchor) { return content->attach(static_cast<NSView*>(anchor)); },
        [content] { content->detach(); }, [closed = std::move(closed)](int) { if (closed) closed(); },
        AppKitModalCaption::system);
}

bool AlternateTempoWindow::active() const { return impl_->window.active(); }

}
