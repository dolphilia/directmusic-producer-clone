#include "GuidDialogContent.h"

#include "ClassicButtonPaint.h"
#include "ClassicDialogControls_mac.h"
#include "ClassicTextInput.h"

#include <array>
#include <utility>

namespace desktop {
namespace {
using sequence::Rect;
constexpr Rect bounds{0, 0, GuidDialogContent::width(), GuidDialogContent::height()};
constexpr Rect valueBounds{35, 74, 280, 22};
constexpr std::array buttonBounds{Rect{50, 118, 113, 28}, Rect{179, 118, 43, 28}, Rect{238, 118, 61, 28}};
constexpr std::array buttonLabels{"Create New GUID", "OK", "Cancel"};
constexpr std::size_t createButton = 0, confirmButton = 1, cancelButton = 2;

ClassicTextInput::Style valueStyle() {
    ClassicTextInput::Style style;
    style.editable = false;
    style.size = 13;
    style.textInset = {3, 2};
    style.editingInset = {1, 3};
    style.outlineColour = 0xff777777;
    style.border = ClassicTextInput::Border::bevel;
    return style;
}
}

struct GuidDialogContent::Impl {
    Impl(std::string current, Generate generator, Finish completion)
        : generate(std::move(generator)), finish(std::move(completion)), value("GUID", std::move(current), {
            [this](std::string) { activate(confirmButton); },
            [this](bool requested) { if (requested) activate(cancelButton); },
            {}, [this](bool backwards) { focusButton(backwards ? cancelButton : createButton); }
        }, valueStyle()),
          surface([this](auto& painter) { paint(painter); },
              {"Edit GUID display unavailable", {}, false, "PRODUCER_GUID_SURFACE_FAILURE", title}) {
        for (std::size_t i = 0; i < buttons.size(); ++i) {
            auto* button = [ProducerClassicDialogButton new];
            button.title = [NSString stringWithUTF8String:buttonLabels[i]];
            button.buttonType = NSButtonTypeMomentaryPushIn;
            button.focusRingType = NSFocusRingTypeNone;
            button.target = button;
            button.action = @selector(invoke:);
            button.enabled = i != confirmButton;
            button->redraw = [this, i] { surface.invalidate(buttonBounds[i]); };
            button->activate = [this, i] { activate(i); };
            buttons[i] = button;
        }
    }

    ~Impl() {
        detach();
        for (auto* button : buttons) [button release];
        [inputAnchor release];
        [root release];
    }

    bool attach(NSView* anchor) {
        if (!anchor.window) return false;
        window = anchor.window;
        auto* host = static_cast<NSView*>(sequence::hostForNativeControls(anchor));
        if (!host) return false;
        root.frame = [anchor convertRect:anchor.bounds toView:host];
        if (root.superview != host) [host addSubview:root positioned:NSWindowAbove relativeTo:nil];
        surface.attach(root, bounds);
        // The field and its border are siblings of this anchor inside the dialog's AppKit content.
        inputAnchor.frame = root.bounds;
        if (inputAnchor.superview != root) [root addSubview:inputAnchor];
        valueAttached = value.attach(inputAnchor, valueBounds);
        buttons[createButton].enabled = valueAttached;
        for (std::size_t i = 0; i < buttons.size(); ++i) {
            const auto rect = buttonBounds[i];
            auto* button = buttons[i];
            button.frame = NSMakeRect(rect.x, rect.y, rect.width, rect.height);
            if (button.superview != root) [root addSubview:button positioned:NSWindowAbove relativeTo:nil];
        }
        if (!monitor)
            monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
                handler:^NSEvent*(NSEvent* event) { return handleKey(event); }];
        surface.invalidate(bounds);
        return true;
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        value.detach(false);
        for (auto* button : buttons) [button removeFromSuperview];
        surface.detach();
        [inputAnchor removeFromSuperview];
        [root removeFromSuperview];
        window = nil;
    }

    void paint(sequence::Painter& painter) const {
        painter.fill(bounds, 0xff666666);
        painter.fill({1, 1, bounds.width - 2, bounds.height - 2}, 0xffededed);
        painter.text({10, 9, 330, 17}, title, sequence::Font::captionBold, 16.5f, 0xff000000,
            sequence::TextAlignment::centre);
        painter.text({35, 60, 280, 14}, "GUID", sequence::Font::caption, 12, 0xff000000);
        if (!valueAttached)
            painter.text(valueBounds, "GUID field unavailable", sequence::Font::caption, 12, 0xff000000);
        for (std::size_t i = 0; i < buttons.size(); ++i) {
            auto* button = buttons[i];
            paintClassicButton(painter, buttonBounds[i], {buttonLabels[i], 12, button.enabled == YES,
                button->hovered == YES, button->pressed == YES, false});
        }
    }

    void activate(std::size_t index) {
        if (!buttons[index].enabled) return;
        if (index == createButton) {
            auto created = generate();
            candidate = created.value;
            value.setText(std::move(created.caption));
            buttons[confirmButton].enabled = YES;
            surface.invalidate(buttonBounds[confirmButton]);
        } else {
            finish(index == confirmButton ? candidate : std::nullopt);
        }
    }

    void focusButton(std::size_t index) { [window makeFirstResponder:buttons[index]]; }

    void traverse(bool backwards) {
        const auto current = window.firstResponder;
        if (current == buttons[createButton]) {
            if (backwards && valueAttached) value.focus();
            else focusButton(!backwards && buttons[confirmButton].enabled ? confirmButton : cancelButton);
        } else if (current == buttons[confirmButton]) {
            focusButton(backwards ? createButton : cancelButton);
        } else if (current == buttons[cancelButton]) {
            if (!backwards && valueAttached) value.focus();
            else if (valueAttached) focusButton(buttons[confirmButton].enabled ? confirmButton : createButton);
        } else if (backwards || !valueAttached) {
            focusButton(cancelButton);
        } else {
            value.focus();
        }
    }

    NSEvent* handleKey(NSEvent* event) {
        if (!window.keyWindow || (event.window && event.window != window)) return event;
        const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagOption
            | NSEventModifierFlagControl | NSEventModifierFlagShift);
        if (event.keyCode == 48 && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) {
            if (value.focused()) focusButton(modifiers == NSEventModifierFlagShift ? cancelButton : createButton);
            else traverse(modifiers == NSEventModifierFlagShift);
            return nil;
        }
        if (modifiers != 0) return event;
        if (event.keyCode == 53) activate(cancelButton);
        else if (event.keyCode == 36 || event.keyCode == 76) activate(confirmButton);
        else if (event.keyCode == 49 && !value.focused()) {
            for (auto* button : buttons)
                if (window.firstResponder == button) [button performClick:nil];
        } else return event;
        return nil;
    }

    Generate generate;
    Finish finish;
    std::optional<Value> candidate;
    ClassicTextInput value;
    sequence::View surface;
    std::array<ProducerClassicDialogButton*, buttonBounds.size()> buttons{};
    NSView* root = [ProducerClassicDialogView new];
    NSView* inputAnchor = [ProducerClassicDialogView new];
    NSWindow* window = nil;
    id monitor = nil;
    bool valueAttached = false;
};

GuidDialogContent::GuidDialogContent(std::string current, Generate generate, Finish finish)
    : impl(std::make_unique<Impl>(std::move(current), std::move(generate), std::move(finish))) {}
GuidDialogContent::~GuidDialogContent() = default;
bool GuidDialogContent::attach(void* parent) { return impl->attach(static_cast<NSView*>(parent)); }
void GuidDialogContent::detach() { impl->detach(); }
bool GuidDialogContent::snapshot(const char* path) const { return snapshotClassicDialogView(impl->root, path); }
}
