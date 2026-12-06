#include "OutputChannelNameWindow.h"

#include "AppKitModalWindow.h"
#include "ClassicButtonPaint.h"
#include "ClassicDialogControls_mac.h"
#include "ClassicTextInput.h"

#include <array>
#include <utility>

namespace desktop {
namespace {
using sequence::Rect;
constexpr Rect bounds{0, 0, OutputChannelNameWindow::width, OutputChannelNameWindow::height};
constexpr Rect captionFrame{9, 23, 62, 18};
constexpr Rect inputFrame{80, 23, 185, 18};
constexpr std::array buttonFrames{Rect{285, 9, 88, 21}, Rect{285, 34, 88, 21}};
constexpr std::size_t confirm = 0, cancel = 1;

NSRect nativeRect(Rect rect) {
    return NSMakeRect(rect.x, rect.y, rect.width, rect.height);
}

ClassicTextInput::Style fieldStyle() {
    ClassicTextInput::Style style;
    style.size = 11;
    style.textInset = {4, 1};
    style.editingInset = {3, 1};
    style.border = ClassicTextInput::Border::simpleInset;
    style.allowTextPaste = true;
    return style;
}
}

struct OutputChannelNameWindow::Impl {
    Impl(std::string channel, std::string name)
        : caption(channel + ":"), input("PChannel " + channel + " name", std::move(name), {
              [this](std::string value) { accept(std::move(value)); },
              [this](bool requested) { if (requested) window.finish(0); },
              {}, [this](bool backwards) { focusButton(backwards ? cancel : confirm); }
          }, fieldStyle()),
          surface([this](auto& painter) { paint(painter); },
              {.unavailableMessage = "PChannel name unavailable", .failureVariable = "PRODUCER_OUTPUT_RENAME_SURFACE_FAILURE",
               .surfaceName = "Output Status rename caption", .stackBelowSubviews = true}) {
        [root addSubview:inputAnchor];
        addClassicDialogLabel(root, captionFrame, caption.c_str());
        const std::array labels{@"OK", @"Cancel"};
        for (std::size_t index = 0; index < buttons.size(); ++index) {
            auto* button = [ProducerClassicDialogButton new];
            button.title = labels[index];
            button.frame = nativeRect(buttonFrames[index]);
            button.buttonType = NSButtonTypeMomentaryPushIn;
            button.focusRingType = NSFocusRingTypeNone;
            button.target = button;
            button.action = @selector(invoke:);
            button->redraw = [this] { surface.invalidate(bounds); };
            button->activate = [this, index] { activate(index); };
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
        if (!input.attach(inputAnchor, inputFrame)) return false;
        monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return key(event); }];
        input.focus();
        surface.invalidate(bounds);
        return true;
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        input.detach(false);
        surface.detach();
        [root removeFromSuperview];
    }

    NSEvent* key(NSEvent* event) {
        if (event.window != root.window || input.focused()) return event;
        auto* current = root.window.firstResponder;
        if (event.keyCode == 53) window.finish(0);
        else if (event.keyCode == 36 || event.keyCode == 76)
            activate(current == buttons[cancel] ? cancel : confirm);
        else if (event.keyCode == 48) {
            const bool backwards = (event.modifierFlags & NSEventModifierFlagShift) != 0;
            if (current == buttons[backwards ? confirm : cancel]) input.focus();
            else focusButton(backwards ? confirm : cancel);
        } else return event;
        return nil;
    }

    void focusButton(std::size_t index) { [root.window makeFirstResponder:buttons[index]]; }

    void activate(std::size_t index) {
        if (index == cancel) window.finish(0);
        else accept(input.text());
    }

    void accept(std::string value) {
        accepted = std::move(value);
        window.finish(1);
    }

    void paint(sequence::Painter& painter) const {
        painter.fill(bounds, 0xffefefef);
        painter.text(captionFrame, caption, sequence::Font::caption, 11, 0xff000000, sequence::TextAlignment::right);
        const auto current = root.window.firstResponder;
        for (std::size_t index = 0; index < buttons.size(); ++index) {
            auto* button = buttons[index];
            const bool focused = current == button;
            paintClassicButton(painter, buttonFrames[index], {button.title.UTF8String, 11, true, false,
                button->pressed != NO, index == cancel ? focused : current != buttons[cancel], focused});
        }
    }

    std::string caption;
    ClassicTextInput input;
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    ProducerClassicDialogView* inputAnchor = [ProducerClassicDialogView new];
    std::array<ProducerClassicDialogButton*, 2> buttons{};
    id monitor = nil;
    std::string accepted;
    sequence::View surface;
    AppKitModalWindow window;
};

OutputChannelNameWindow::OutputChannelNameWindow(std::string channel, std::string name)
    : impl_(std::make_unique<Impl>(std::move(channel), std::move(name))) {}

OutputChannelNameWindow::~OutputChannelNameWindow() = default;

bool OutputChannelNameWindow::show(void* owner, sequence::Rect screenContentBounds, Completion complete) {
    auto* content = impl_.get();
    return content->window.show(owner, "Edit PChannel Name", width, height,
        [content](void* anchor) { return content->attach(static_cast<NSView*>(anchor)); },
        [content] { content->detach(); },
        [content, complete = std::move(complete)](int result) {
            if (complete) complete(result == 1 ? std::optional(std::move(content->accepted)) : std::nullopt);
        }, AppKitModalCaption::system, screenContentBounds);
}

bool OutputChannelNameWindow::active() const { return impl_->window.active(); }

}
