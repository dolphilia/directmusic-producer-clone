#include "TextEntryContent.h"

#include "AppKitContentSheet.h"
#include "ClassicButtonPaint.h"
#include "ClassicDialogControls_mac.h"
#include "ClassicTextInput.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace desktop {
namespace {
using sequence::Rect;
constexpr std::size_t accept = 0, cancel = 1;
constexpr float descriptionWidth = 330, descriptionSize = 15;

int dialogHeight(const std::string& description) {
    if (description.empty()) return 154;
    using sequence::Font;
    const auto height = sequence::measureParagraphHeight(description, Font::caption, descriptionSize, descriptionWidth);
    const auto lineHeight = sequence::measureParagraphHeight("M", Font::caption, descriptionSize, descriptionWidth);
    const auto lines = lineHeight > 0 ? std::max(1, static_cast<int>(std::lround(height / lineHeight))) : 1;
    return 184 + 15 * (lines - 1);
}

std::array<Rect, 2> buttonFrames(const TextEntryContent::Layout& layout, float height) {
    constexpr int cancelWidth = 61, gap = 16;
    const auto left = static_cast<float>((TextEntryContent::width() - layout.acceptWidth - gap - cancelWidth) / 2);
    const auto top = std::round(height * 0.95f) - 28.0f;
    return {Rect{left, top, static_cast<float>(layout.acceptWidth), 28},
            Rect{left + layout.acceptWidth + gap, top, cancelWidth, 28}};
}

ClassicTextInput::Style fieldStyle(std::size_t digitLimit) {
    ClassicTextInput::Style style;
    style.size = 13;
    style.textInset = {4, 3};
    style.editingInset = {1, 3};
    style.outlineColour = 0xff999999;
    style.border = ClassicTextInput::Border::bevel;
    style.digitLimit = digitLimit;
    return style;
}
}

struct TextEntryContent::Impl {
    Impl(Layout controls, std::string initialText, Finish callback)
        : layout(std::move(controls)), bounds{0, 0, width(), static_cast<float>(dialogHeight(layout.description))},
          fieldBounds{35, bounds.height - 80, 280, 22}, buttonBounds(buttonFrames(layout, bounds.height)),
          buttonLabels{layout.acceptCaption, "Cancel"},
          finish(std::move(callback)), input(layout.fieldTitle, std::move(initialText), {
              [this](std::string text) { finish(std::move(text)); },
              [this](bool requested) { if (requested) finish(std::nullopt); },
              {}, [this](bool backwards) { focusButton(backwards ? cancel : accept); }, [](std::string) {}
          }, fieldStyle(layout.digitLimit)),
          surface([this](auto& painter) { paint(painter); }, {layout.failureStatus, {}, false,
              layout.failureVariable, layout.title}) {
        summary.frame = NSMakeRect(10, 9, descriptionWidth, layout.description.empty() ? 17 : bounds.height - 132);
        [summary setAccessibilityElement:YES];
        [summary setAccessibilityRole:NSAccessibilityStaticTextRole];
        [summary setAccessibilityEnabled:YES];
        auto description = std::string(layout.title);
        if (!layout.description.empty()) description.append(". ").append(layout.description);
        [summary setAccessibilityValue:[NSString stringWithUTF8String:description.c_str()]];
        [root addSubview:summary];
        [root addSubview:inputAnchor];
        for (std::size_t i = 0; i < buttons.size(); ++i) {
            auto* button = [ProducerClassicDialogButton new];
            button.title = [NSString stringWithUTF8String:buttonLabels[i]];
            button.buttonType = NSButtonTypeMomentaryPushIn;
            button.focusRingType = NSFocusRingTypeNone;
            button.target = button;
            button.action = @selector(invoke:);
            button->redraw = [this, i] { surface.invalidate(buttonBounds[i]); };
            button->activate = [this, i] { activate(i); };
            const auto frame = buttonBounds[i];
            button.frame = NSMakeRect(frame.x, frame.y, frame.width, frame.height);
            buttons[i] = button;
            [root addSubview:button];
        }
    }

    ~Impl() {
        detach();
        [root release];
        [summary release];
        [inputAnchor release];
        for (auto* button : buttons) [button release];
    }

    bool attach(NSView* anchor) {
        auto* host = static_cast<NSView*>(sequence::hostForNativeControls(anchor));
        if (!anchor.window || !host) return false;
        window = anchor.window;
        root.frame = [anchor convertRect:anchor.bounds toView:host];
        if (root.superview != host) [host addSubview:root positioned:NSWindowAbove relativeTo:nil];
        surface.attach(root, bounds);
        inputAnchor.frame = root.bounds;
        // Keep the NSTextField and its border above the Reskia background.
        [root addSubview:inputAnchor positioned:NSWindowAbove relativeTo:nil];
        buttons[accept].enabled = input.attach(inputAnchor, fieldBounds);
        if (buttons[accept].enabled && layout.selectInitialText) input.focus();
        for (auto* button : buttons) [root addSubview:button positioned:NSWindowAbove relativeTo:nil];
        if (!monitor)
            monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
                handler:^NSEvent*(NSEvent* event) { return handleKey(event); }];
        surface.invalidate(bounds);
        return true;
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        input.detach(false);
        surface.detach();
        [root removeFromSuperview];
        window = nil;
    }

    void paint(sequence::Painter& painter) const {
        using sequence::Font;
        using sequence::TextAlignment;
        constexpr auto ink = 0xff000000u;
        painter.fill(bounds, 0xff666666);
        painter.fill({1, 1, bounds.width - 2, bounds.height - 2}, 0xffededed);
        painter.text({10, 9, 330, 17}, layout.title, Font::captionBold, 16.5f, ink, TextAlignment::centre);
        if (!layout.description.empty())
            painter.paragraph({10, 42, descriptionWidth, fieldBounds.y - 76}, layout.description,
                Font::caption, descriptionSize, ink, TextAlignment::centre);
        painter.text({35, fieldBounds.y - 14, 280, 14}, layout.fieldCaption, Font::caption, 12, ink);
        if (!buttons[accept].enabled)
            painter.text(fieldBounds, layout.fieldTitle + " field unavailable", Font::caption, 12, ink);
        for (std::size_t i = 0; i < buttons.size(); ++i) {
            auto* button = buttons[i];
            paintClassicButton(painter, buttonBounds[i], {buttonLabels[i], 12, button.enabled == YES,
                button->hovered == YES, button->pressed == YES, false, window.firstResponder == button});
        }
    }

    void activate(std::size_t index) {
        if (index == cancel) finish(std::nullopt);
        else if (buttons[accept].enabled) finish(input.text());
    }

    void focusButton(std::size_t index) { [window makeFirstResponder:buttons[index]]; }

    void traverse(bool backwards) {
        if (!buttons[accept].enabled) {
            focusButton(cancel);
            return;
        }
        const auto current = window.firstResponder;
        if (current == buttons[accept] && !backwards) focusButton(cancel);
        else if (current == buttons[cancel] && backwards) focusButton(accept);
        else if (current == buttons[accept] || current == buttons[cancel] || !backwards) input.focus();
        else focusButton(cancel);
    }

    NSEvent* handleKey(NSEvent* event) {
        if (!window.keyWindow || (event.window && event.window != window) || input.focused()) return event;
        const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagOption
            | NSEventModifierFlagControl | NSEventModifierFlagShift);
        if (event.keyCode == 48 && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) {
            traverse(modifiers == NSEventModifierFlagShift);
            return nil;
        }
        if (modifiers != 0) return event;
        if (event.keyCode == 53) activate(cancel);
        else if (event.keyCode == 36 || event.keyCode == 76) activate(accept);
        else if (event.keyCode == 49 && window.firstResponder == buttons[accept]) [buttons[accept] performClick:nil];
        else if (event.keyCode == 49 && window.firstResponder == buttons[cancel]) [buttons[cancel] performClick:nil];
        else return event;
        return nil;
    }

    const Layout layout;
    const Rect bounds, fieldBounds;
    const std::array<Rect, 2> buttonBounds;
    const std::array<const char*, 2> buttonLabels;
    Finish finish;
    ClassicTextInput input;
    sequence::View surface;
    std::array<ProducerClassicDialogButton*, 2> buttons{};
    NSView* root = [ProducerClassicDialogView new];
    NSView* summary = [ProducerClassicDialogView new];
    NSView* inputAnchor = [ProducerClassicDialogView new];
    NSWindow* window = nil;
    id monitor = nil;
};

TextEntryContent::TextEntryContent(Layout layout, std::string initialText, Finish finish)
    : impl(std::make_unique<Impl>(std::move(layout), std::move(initialText), std::move(finish))) {}
TextEntryContent::~TextEntryContent() = default;
bool TextEntryContent::attach(void* parent) { return impl->attach(static_cast<NSView*>(parent)); }
void TextEntryContent::detach() { impl->detach(); }
bool TextEntryContent::snapshot(const char* path) const { return snapshotClassicDialogView(impl->root, path); }
int TextEntryContent::height() const { return static_cast<int>(impl->bounds.height); }

struct AppKitTextEntrySheet::Impl {
    AppKitContentSheet<TextEntryContent, std::string> sheet;
};

AppKitTextEntrySheet::AppKitTextEntrySheet() : impl_(std::make_unique<Impl>()) {}
AppKitTextEntrySheet::~AppKitTextEntrySheet() = default;

bool AppKitTextEntrySheet::show(void* ownerView, TextEntryContent::Layout layout, std::string initialText,
                                TextEntryContent::Finish finish) {
    const auto* title = layout.title;
    const auto focusInput = layout.selectInitialText;
    return impl_->sheet.show(ownerView, title, focusInput, std::move(finish), std::move(layout), std::move(initialText));
}

bool AppKitTextEntrySheet::snapshot(const char* title, const char* path) const {
    return impl_->sheet.snapshot(title, path);
}

}
