#include "MuteRemapWindow.h"

#include "../appearance/AppKitModalWindow.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/PropertyFrame.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <utility>

@interface ProducerMuteRemapSpin : ProducerClassicDialogButton
@end

@implementation ProducerMuteRemapSpin
- (BOOL)acceptsFirstResponder { return NO; }
@end

namespace desktop {
namespace {
using sequence::Rect;
constexpr auto title = "Remap PChannel";
constexpr Rect bounds{0, 0, MuteRemapWindow::width, MuteRemapWindow::height};
constexpr Rect groupFrame{13, 9, 316, 73};
constexpr Rect captionFrame{24, 28, 67, 20};
constexpr Rect numberFrame{92, 28, 35, 20};
constexpr Rect nameFrame{153, 28, 160, 20};
constexpr Rect timingFrame{24, 55, 292, 22};
constexpr std::array buttonFrames{Rect{80, 93, 88, 21}, Rect{174, 93, 88, 21},
    Rect{127, 28, 16, 10}, Rect{127, 38, 16, 10}};
constexpr std::size_t confirm = 0, cancel = 1, increment = 2, decrement = 3;

NSRect nativeRect(Rect rect) {
    return NSMakeRect(rect.x, rect.y, rect.width, rect.height);
}

ClassicTextInput::Style fieldStyle(bool editable) {
    ClassicTextInput::Style style;
    style.size = 9.25f;
    style.textInset = {4, 0};
    style.editingInset = {2, 0};
    style.selection = 0xff0067b8;
    style.selectionInk = 0xffffffff;
    style.border = ClassicTextInput::Border::simpleInset;
    style.centreUnfocusedText = true;
    style.editable = editable;
    style.digitLimit = editable ? 10 : 0;
    style.background = editable ? 0xffffffff : 0xffefefef;
    return style;
}

}

struct MuteRemapWindow::Impl {
    Impl(std::uint32_t source, std::uint32_t maximum, std::string start, ChannelName lookup)
        : limit(maximum), nameFor(std::move(lookup)), timing(std::move(start)),
          group("Remap PChannel " + std::to_string(source + 1) + " (" + channelLabel(source) + ") to:"),
          number("Destination PChannel", "1", {
              [this](std::string) { accept(); },
              [this](bool requested) { if (requested) window.finish(0); },
              [this](std::string) { updateName(); },
              [this](bool backwards) { focusButton(backwards ? cancel : confirm); },
              {}, [this](int delta) { step(delta); }
          }, fieldStyle(true)),
          name("Destination PChannel name", channelLabel(0), {}, fieldStyle(false)),
          surface([this](auto& painter) { paint(painter); },
              {.unavailableMessage = "PChannel remap unavailable",
               .sequenceDiagnostics = true,
               .failureVariable = "PRODUCER_MUTE_REMAP_FORM_SURFACE_FAILURE",
               .surfaceName = "Mute remap form", .stackBelowSubviews = true}) {
        [root addSubview:inputAnchor];
        addClassicDialogLabel(root, captionFrame, "PChannel:");
        addClassicDialogLabel(root, timingFrame, timing.c_str());
        const std::array captions{@"OK", @"Cancel", @"Increase PChannel", @"Decrease PChannel"};
        for (std::size_t index = 0; index < buttons.size(); ++index) {
            ProducerClassicDialogButton* button = index < increment
                ? [ProducerClassicDialogButton new] : [ProducerMuteRemapSpin new];
            button.title = captions[index];
            button.frame = nativeRect(buttonFrames[index]);
            button.buttonType = NSButtonTypeMomentaryPushIn;
            button.focusRingType = NSFocusRingTypeNone;
            button.target = button;
            button.action = @selector(invoke:);
            button->redraw = [this] { surface.invalidate(bounds); };
            button->activate = [this, index] {
                if (index == confirm) accept();
                else if (index == cancel) window.finish(0);
                else step(index == increment ? 1 : -1);
            };
            [root addSubview:button];
            buttons[index] = button;
            [button release];
        }
    }

    ~Impl() {
        window.close();
        [inputAnchor release];
        [root release];
    }

    bool attach(NSView* anchor) {
        if (!anchor.window) return false;
        root.frame = anchor.bounds;
        inputAnchor.frame = root.bounds;
        [anchor addSubview:root];
        surface.attach(root, bounds);
        if (!number.attach(inputAnchor, numberFrame) || !name.attach(inputAnchor, nameFrame)) return false;
        monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return key(event); }];
        number.focus();
        surface.invalidate(bounds);
        return true;
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        number.detach(false);
        name.detach(false);
        surface.detach();
        [root removeFromSuperview];
    }

    NSEvent* key(NSEvent* event) {
        if (event.window != root.window || number.focused()) return event;
        const auto current = root.window.firstResponder;
        if (event.keyCode == 53) window.finish(0);
        else if (event.keyCode == 36 || event.keyCode == 76) {
            if (current == buttons[cancel]) window.finish(0);
            else accept();
        }
        else if (event.keyCode == 48) {
            const bool backwards = (event.modifierFlags & NSEventModifierFlagShift) != 0;
            if (current == buttons[backwards ? confirm : cancel]) number.focus();
            else focusButton(backwards ? confirm : cancel);
        } else return event;
        return nil;
    }

    void focusButton(std::size_t index) { [root.window makeFirstResponder:buttons[index]]; }

    std::string channelLabel(std::uint32_t channel) const {
        auto label = nameFor ? nameFor(channel) : std::string{};
        return label.empty() ? std::to_string(channel + 1) : label;
    }

    std::int64_t destination() const {
        const auto text = number.text();
        std::int64_t value{};
        const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
        return result.ec == std::errc{} ? value : 0;
    }

    void accept() {
        acceptedValue = destination();
        window.finish(1);
    }

    void updateName() {
        const auto value = destination();
        name.setText(value >= 1 && value <= limit ? channelLabel(static_cast<std::uint32_t>(value - 1)) : std::string{});
    }

    void step(int delta) {
        number.setText(std::to_string(std::clamp<std::int64_t>(destination() + delta, 1, limit)));
        updateName();
        number.focus();
    }

    void paint(sequence::Painter& painter) const {
        painter.fill(bounds, 0xffefefef);
        painter.fill(numberFrame, 0xffffffff);
        paintPropertyFrame(painter, groupFrame, group);
        painter.text(captionFrame, "PChannel:", sequence::Font::caption, 11, 0xff000000);
        painter.text(timingFrame, timing, sequence::Font::caption, 11, 0xff000000);
        const auto current = root.window.firstResponder;
        for (const auto index : {confirm, cancel}) {
            auto* button = buttons[index];
            const bool focused = current == button;
            paintClassicButton(painter, buttonFrames[index], {button.title.UTF8String, 11, true,
                false, button->pressed != NO, index == cancel ? focused : current != buttons[cancel], focused});
        }
        for (const auto index : {increment, decrement})
            paintPropertySpin(painter, buttonFrames[index], index == increment, true, buttons[index]->pressed != NO);
    }

    std::uint32_t limit;
    ChannelName nameFor;
    std::string timing, group;
    ClassicTextInput number, name;
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    ProducerClassicDialogView* inputAnchor = [ProducerClassicDialogView new];
    std::array<ProducerClassicDialogButton*, 4> buttons{};
    id monitor = nil;
    std::int64_t acceptedValue = 0;
    sequence::View surface;
    AppKitModalWindow window;
};

MuteRemapWindow::MuteRemapWindow(std::uint32_t source, std::uint32_t channelLimit, std::string timing,
        ChannelName nameFor)
    : impl_(std::make_unique<Impl>(source, channelLimit, std::move(timing), std::move(nameFor))) {}

MuteRemapWindow::~MuteRemapWindow() = default;

bool MuteRemapWindow::show(void* owner, sequence::Rect screenContentBounds, Completion complete) {
    auto* content = impl_.get();
    return content->window.show(owner, title, width, height,
        [content](void* anchor) { return content->attach(static_cast<NSView*>(anchor)); },
        [content] { content->detach(); },
        [content, complete = std::move(complete)](int result) {
            if (complete) complete(result == 1 ? std::optional(content->acceptedValue) : std::nullopt);
        }, AppKitModalCaption::system, screenContentBounds);
}

bool MuteRemapWindow::active() const { return impl_->window.active(); }

bool MuteRemapWindow::snapshot(const char* path) const {
    return impl_->window.visible() && snapshotClassicDialogView(impl_->root, path);
}

}
