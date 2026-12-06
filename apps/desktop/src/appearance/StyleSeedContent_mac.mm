#include "StyleSeedContent.h"

#include "ClassicButtonPaint.h"
#include "ClassicDialogControls_mac.h"
#include "ClassicTextInput.h"
#include "PropertyFrame.h"

#include <array>
#include <utility>

namespace desktop {
namespace {
using sequence::Rect;
constexpr Rect captionBounds{0, 0, StyleSeedContent::width(), 24};
constexpr Rect groupBounds{13, 33, 190, 59}, seedBounds{38, 57, 113, 17};
constexpr std::array buttonBounds{Rect{227, 33, 88, 21}, Rect{227, 72, 88, 21}};
constexpr std::size_t ok = 0, cancel = 1;
constexpr auto background = 0xffedededu;

ClassicTextInput::Style fieldStyle() {
    ClassicTextInput::Style style;
    style.size = 11;
    style.selection = 0xff0066b8;
    style.selectionInk = 0xffffffff;
    style.textInset = {3, 1};
    style.editingInset = {1, 0};
    style.border = ClassicTextInput::Border::inset;
    style.digitLimit = 10;
    style.allowTextPaste = true;
    return style;
}
}

struct StyleSeedContent::Impl {
    Impl(std::string value, std::string caption, std::string cancelCaption, Validate validation, Finish callback)
        : validate(std::move(validation)), finish(std::move(callback)),
          groupCaption(std::move(caption)), labels{"OK", std::move(cancelCaption)},
          seed(groupCaption, std::move(value), {
              [this](std::string text) { submit(text); },
              [this](bool requested) { if (requested) finish(std::nullopt); },
              {}, [this](bool backwards) { focusButton(backwards ? cancel : ok); }, [](std::string) {}
          }, fieldStyle()),
          surface([this](auto& painter) { paint(painter); },
              {"Variation Seed display unavailable", {}, false, "PRODUCER_STYLE_SEED_SURFACE_FAILURE", "Edit Variation Seed"}) {
        [root addSubview:inputAnchor];
        auto* title = [[[ProducerClassicDialogView alloc] initWithFrame:NSMakeRect(0, 0, captionBounds.width, captionBounds.height)] autorelease];
        [title setAccessibilityElement:YES];
        [title setAccessibilityRole:NSAccessibilityStaticTextRole];
        [title setAccessibilityValue:[NSString stringWithUTF8String:StyleSeedContent::title]];
        [root addSubview:title];
        for (std::size_t i = 0; i < buttons.size(); ++i) {
            auto* button = [ProducerClassicDialogButton new];
            const auto frame = buttonBounds[i];
            button.frame = NSMakeRect(frame.x, frame.y, frame.width, frame.height);
            button.title = [NSString stringWithUTF8String:labels[i].c_str()];
            button.buttonType = NSButtonTypeMomentaryPushIn;
            button.focusRingType = NSFocusRingTypeNone;
            button.target = button;
            button.action = @selector(invoke:);
            button->activate = [this, i] { activate(i); };
            button->redraw = [this] { redrawButtons(); };
            buttons[i] = button;
            [root addSubview:button];
        }
    }

    ~Impl() {
        detach();
        [root release];
        [inputAnchor release];
        for (auto* button : buttons) [button release];
    }

    bool attach(NSView* anchor) {
        auto* host = static_cast<NSView*>(sequence::hostForNativeControls(anchor));
        if (!anchor.window || !host) return false;
        window = anchor.window;
        root.frame = [anchor convertRect:anchor.bounds toView:host];
        bounds = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        if (root.superview != host) [host addSubview:root positioned:NSWindowAbove relativeTo:nil];
        surface.attach(root, bounds);
        inputAnchor.frame = root.bounds;
        [root addSubview:inputAnchor positioned:NSWindowAbove relativeTo:nil];
        buttons[ok].enabled = seed.attach(inputAnchor, seedBounds);
        for (auto* button : buttons) [root addSubview:button positioned:NSWindowAbove relativeTo:nil];
        if (!monitor)
            monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
                handler:^NSEvent*(NSEvent* event) { return keyDown(event); }];
        if (buttons[ok].enabled) focusSeed();
        surface.invalidate(bounds);
        return true;
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        seed.detach(false);
        surface.detach();
        [root removeFromSuperview];
        window = nil;
    }

    void paint(sequence::Painter& painter) const {
        painter.fill(bounds, background);
        painter.fill(captionBounds, 0xfff4f4f4);
        painter.fill({0, captionBounds.height - 1, captionBounds.width, 1}, 0xffa0a0a0);
        painter.text(captionBounds, StyleSeedContent::title, sequence::Font::caption, 13, 0xff000000, sequence::TextAlignment::centre);
        paintPropertyFrame(painter, groupBounds, groupCaption);
        for (std::size_t i = 0; i < buttons.size(); ++i) {
            auto* button = buttons[i];
            const bool cancelFocused = window.firstResponder == buttons[cancel];
            paintClassicButton(painter, buttonBounds[i], {labels[i], 11, button.enabled == YES,
                button->hovered == YES, button->pressed == YES, i == (cancelFocused ? cancel : ok),
                window.firstResponder == button});
        }
    }

    void redrawButtons() {
        for (const auto& frame : buttonBounds) surface.invalidate(frame);
    }

    void focusSeed() { if (seed.focus()) redrawButtons(); }

    void focusButton(std::size_t index) {
        [window makeFirstResponder:buttons[index]];
        redrawButtons();
    }

    void activate(std::size_t index) {
        if (index == cancel) finish(std::nullopt);
        else if (buttons[ok].enabled) submit(seed.text());
    }

    void submit(const std::string& text) {
        if (auto value = validate(text)) {
            finish(value);
            return;
        }
        if (window.attachedSheet) return;
        auto* alert = [[[NSAlert alloc] init] autorelease];
        alert.alertStyle = NSAlertStyleWarning;
        alert.messageText = [NSString stringWithUTF8String:StyleSeedContent::title];
        alert.informativeText = @"Please enter a number greater than 0.";
        [alert addButtonWithTitle:@"OK"];
        auto* owner = window;
        auto* field = static_cast<NSTextField*>(seed.accessibilityHandle());
        [alert beginSheetModalForWindow:owner completionHandler:^(NSModalResponse) {
            if (field.window == owner) [field selectText:nil];
        }];
    }

    NSEvent* keyDown(NSEvent* event) {
        if (!window.keyWindow || (event.window && event.window != window) || seed.focused()) return event;
        const auto mods = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagOption
            | NSEventModifierFlagControl | NSEventModifierFlagShift);
        const auto current = window.firstResponder;
        if (event.keyCode == 48 && (mods == 0 || mods == NSEventModifierFlagShift)) {
            const bool backwards = mods == NSEventModifierFlagShift;
            if (current == buttons[ok] && !backwards) focusButton(cancel);
            else if (current == buttons[cancel] && backwards) focusButton(ok);
            else focusSeed();
        } else if (mods != 0) return event;
        else if (event.keyCode == 53) activate(cancel);
        else if (event.keyCode == 36 || event.keyCode == 76)
            activate(current == buttons[cancel] ? cancel : ok);
        else if (event.keyCode == 49 && (current == buttons[ok] || current == buttons[cancel]))
            [static_cast<ProducerClassicDialogButton*>(current) performClick:nil];
        else return event;
        return nil;
    }

    Validate validate;
    Finish finish;
    const std::string groupCaption;
    const std::array<std::string, 2> labels;
    ClassicTextInput seed;
    sequence::View surface;
    Rect bounds;
    NSView* root = [ProducerClassicDialogView new];
    NSView* inputAnchor = [ProducerClassicDialogView new];
    std::array<ProducerClassicDialogButton*, 2> buttons{};
    NSWindow* window = nil;
    id monitor = nil;
};

StyleSeedContent::StyleSeedContent(std::string value, std::string caption, std::string cancelCaption, Validate validate, Finish finish)
    : impl(std::make_unique<Impl>(std::move(value), std::move(caption), std::move(cancelCaption), std::move(validate), std::move(finish))) {}
StyleSeedContent::~StyleSeedContent() = default;
bool StyleSeedContent::attach(void* parent) { return impl->attach(static_cast<NSView*>(parent)); }
void StyleSeedContent::detach() { impl->detach(); }
bool StyleSeedContent::snapshot(const char* path) const { return snapshotClassicDialogView(impl->root, path); }

}
