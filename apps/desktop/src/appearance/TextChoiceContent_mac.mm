#include "TextChoiceContent.h"

#include "ClassicButtonPaint.h"
#include "ClassicComboPaint.h"
#include "ClassicDialogControls_mac.h"
#include "ClassicTextInput.h"

#include <algorithm>
#include <cmath>
#include <utility>

@interface ProducerTextChoicePopupButton : ProducerClassicDialogButton
@end

@implementation ProducerTextChoicePopupButton
- (NSString*)accessibilityRole { return NSAccessibilityPopUpButtonRole; }
- (NSString*)accessibilityTitle { return self.accessibilityLabel; }
- (id)accessibilityValue { return self.title; }
@end

namespace desktop {
namespace {
using sequence::Rect;

NSString* nativeString(const std::string& text) {
    return [NSString stringWithUTF8String:text.c_str()];
}

ClassicTextInput::Style fieldStyle(bool centreUnfocusedText) {
    ClassicTextInput::Style style;
    style.size = 13;
    style.textInset = {4, 3};
    style.editingInset = {1, 3};
    style.outlineColour = 0xff999999;
    style.border = ClassicTextInput::Border::bevel;
    if (centreUnfocusedText) {
        style.textInset = {5, 3};
        style.editingInset = {3, 5};
        style.focusedOutlineColour = 0xffa4a4df;
        style.centreUnfocusedText = true;
    }
    return style;
}
}

struct TextChoiceContent::Impl {
    struct Control {
        std::unique_ptr<ClassicTextInput> text;
        ProducerTextChoicePopupButton* button = nil; // Owned by root.
        std::size_t selectedIndex = 0;
    };

    Impl(Form form, std::vector<Field> definitions, Finish callback)
        : layout(std::move(form)),
          bounds{0, 0, static_cast<float>(layout.width), static_cast<float>(layout.height)},
          fields(std::move(definitions)), controls(fields.size()), finish(std::move(callback)),
          surface([this](auto& painter) { paint(painter); },
              {layout.failureStatus, {}, false, layout.failureVariable, layout.surfaceName}) {
        addStaticText({10, 9, bounds.width - 20, layout.descriptionHeight + 24}, layout.title + ". " + layout.description);
        if (layout.note) addStaticText(layout.note->bounds, layout.note->text);
        [root addSubview:inputAnchor];
        for (std::size_t i = 0; i < fields.size(); ++i) createControl(i);
        configure(accept, layout.acceptButton, [this] { submit(); });
        configure(cancel, layout.cancelButton, [this] { finish(std::nullopt); });
        accept.title = nativeString(layout.acceptLabel);
        cancel.title = nativeString(layout.cancelLabel);
    }

    ~Impl() {
        detach();
        [root release];
        [inputAnchor release];
        [accept release];
        [cancel release];
    }

    void addStaticText(Rect rect, const std::string& text) {
        auto* label = [[ProducerClassicDialogView new] autorelease];
        label.frame = NSMakeRect(rect.x, rect.y, rect.width, rect.height);
        [label setAccessibilityElement:YES];
        [label setAccessibilityRole:NSAccessibilityStaticTextRole];
        [label setAccessibilityEnabled:YES];
        [label setAccessibilityValue:nativeString(text)];
        [root addSubview:label];
    }

    void createControl(std::size_t index) {
        auto& field = fields[index];
        auto& control = controls[index];
        const auto& label = field.accessibilityLabel.empty() ? field.label : field.accessibilityLabel;
        if (auto* text = std::get_if<std::string>(&field.initial)) {
            ClassicTextInput::Actions actions{
                [this](std::string) { submit(); },
                [this](bool requested) { if (requested) finish(std::nullopt); },
                {}, [this, index](bool backwards) { traverse(index, backwards); }, [](std::string) {}
            };
            auto style = fieldStyle(field.centreUnfocusedText);
            style.editable = !field.readOnly;
            style.characterLimit = field.characterLimit;
            style.showEndWhenClipped = field.showEndWhenClipped;
            control.text = std::make_unique<ClassicTextInput>(label, std::move(*text), std::move(actions), style);
            return;
        }

        const auto& choices = std::get<Choices>(field.initial);
        control.button = [[ProducerTextChoicePopupButton new] autorelease];
        configure(control.button, field.bounds, [this, index] { openChoices(index); });
        [control.button setAccessibilityLabel:nativeString(label)];
        const auto found = std::ranges::find(choices.items, choices.selectedId, &ClassicPopupItem::id);
        updateChoice(index, found == choices.items.end() ? 0 : static_cast<std::size_t>(found - choices.items.begin()));
    }

    void configure(ProducerClassicDialogButton* button, Rect rect, std::function<void()> action) {
        button.frame = NSMakeRect(rect.x, rect.y, rect.width, rect.height);
        button.buttonType = NSButtonTypeMomentaryPushIn;
        button.focusRingType = NSFocusRingTypeNone;
        button.target = button;
        button.action = @selector(invoke:);
        button->redraw = [this, rect] { surface.invalidate(rect); };
        button->activate = std::move(action);
        [root addSubview:button];
    }

    bool attach(NSView* anchor) {
        auto* host = static_cast<NSView*>(sequence::hostForNativeControls(anchor));
        if (!anchor.window || !host) return false;
        window = anchor.window;
        root.frame = [anchor convertRect:anchor.bounds toView:host];
        if (root.superview != host) [host addSubview:root positioned:NSWindowAbove relativeTo:nil];
        surface.attach(root, bounds);
        inputAnchor.frame = root.bounds;
        [root addSubview:inputAnchor positioned:NSWindowAbove relativeTo:nil];
        bool attached = true;
        for (std::size_t i = 0; i < controls.size(); ++i) {
            auto& control = controls[i];
            if (control.text) {
                if (!control.text->attach(inputAnchor, fields[i].bounds)) attached = false;
            } else {
                [root addSubview:control.button positioned:NSWindowAbove relativeTo:nil];
            }
        }
        accept.enabled = attached;
        [root addSubview:accept positioned:NSWindowAbove relativeTo:nil];
        [root addSubview:cancel positioned:NSWindowAbove relativeTo:nil];
        if (!monitor)
            monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
                handler:^NSEvent*(NSEvent* event) { return keyDown(event); }];
        if (layout.focusAccept) focus(acceptIndex());
        surface.invalidate(bounds);
        return true;
    }

    void detach() {
        menu.close();
        openMenu.reset();
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        for (auto& control : controls)
            if (control.text) control.text->detach(false);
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
        painter.text({10, 9, bounds.width - 20, 17}, layout.title, Font::captionBold, 16.5f, ink, TextAlignment::centre);
        if (layout.descriptionLines.empty()) {
            painter.paragraph({10, 42, bounds.width - 20, layout.descriptionHeight}, layout.description, Font::caption, 15, ink,
                TextAlignment::centre);
        } else {
            for (std::size_t line = 0; line < layout.descriptionLines.size(); ++line) {
                painter.text({10, 42 + static_cast<float>(line) * 15, bounds.width - 20, 15},
                    layout.descriptionLines[line], Font::caption, 15, ink, TextAlignment::centre);
            }
        }
        if (layout.note) painter.paragraph(layout.note->bounds, layout.note->text, Font::caption, 15, ink);
        for (std::size_t i = 0; i < fields.size(); ++i) {
            const auto& field = fields[i];
            const auto frame = field.bounds;
            painter.text({frame.x, frame.y - 14, frame.width, 14}, layout.labelColon ? field.label + ":" : field.label,
                Font::caption, 12, ink);
            if (const auto* choices = std::get_if<Choices>(&field.initial)) {
                const auto& control = controls[i];
                const auto& item = choices->items[control.selectedIndex];
                ClassicComboState combo{item.caption, item.faceTextHeight.value_or(choices->faceTextHeight)};
                combo.pressed = control.button->pressed;
                combo.focused = window.firstResponder == control.button;
                combo.popupOpen = openMenu == i;
                combo.highlightFocusedValue = false;
                combo.textInset = 4;
                paintClassicCombo(painter, frame, combo);
            }
        }
        paintClassicButton(painter, layout.acceptButton, {layout.acceptLabel, 12, accept.enabled == YES, accept->hovered == YES,
            accept->pressed == YES, false, window.firstResponder == accept});
        paintClassicButton(painter, layout.cancelButton, {layout.cancelLabel, 12, true, cancel->hovered == YES,
            cancel->pressed == YES, false, window.firstResponder == cancel});
    }

    std::size_t acceptIndex() const { return fields.size(); }
    std::size_t cancelIndex() const { return fields.size() + 1; }

    void focus(std::size_t index) {
        if (index >= controls.size()) {
            [window makeFirstResponder:index == acceptIndex() && accept.enabled ? accept : cancel];
        } else if (auto& control = controls[index]; control.text) {
            control.text->focus();
        } else {
            [window makeFirstResponder:control.button];
        }
    }

    void traverse(std::size_t index, bool backwards) {
        if (backwards) focus(index == 0 ? cancelIndex() : index - 1);
        else focus(index == cancelIndex() ? 0 : index + 1);
    }

    std::optional<std::size_t> focusedIndex() const {
        for (std::size_t i = 0; i < controls.size(); ++i) {
            const auto& control = controls[i];
            if (control.text ? control.text->focused() : window.firstResponder == control.button) return i;
        }
        if (window.firstResponder == accept) return acceptIndex();
        if (window.firstResponder == cancel) return cancelIndex();
        return std::nullopt;
    }

    void updateChoice(std::size_t index, std::size_t selection) {
        auto& control = controls[index];
        const auto& field = fields[index];
        const auto& items = std::get<Choices>(field.initial).items;
        control.selectedIndex = selection;
        control.button.title = nativeString(items[selection].caption);
        if (control.button.window) NSAccessibilityPostNotification(control.button, NSAccessibilityValueChangedNotification);
        surface.invalidate(field.bounds);
    }

    void openChoices(std::size_t index) {
        if (menu.visible()) return;
        const auto& field = fields[index];
        const auto& items = std::get<Choices>(field.initial).items;
        const auto anchor = field.bounds;
        auto width = static_cast<int>(anchor.width);
        for (const auto& item : items) {
            const auto captionWidth = sequence::measureText(item.caption, sequence::Font::caption, item.textHeight);
            width = std::max(width, static_cast<int>(std::ceil(captionWidth)) + 32);
        }
        ClassicPopupOptions options{anchor, 20, width, items[controls[index].selectedIndex].id, 0xff2d91e8,
            "PRODUCER_COMBO_POPUP_SURFACE_FAILURE"};
        options.style = ClassicPopupStyle::compactMenu;
        options.alignSelectionWithAnchor = true;
        options.accessibilityLabel = field.accessibilityLabel.empty() ? field.label : field.accessibilityLabel;
        if (menu.open(root, options, items, [this, index](int id) {
            openMenu.reset();
            focus(index);
            const auto& entries = std::get<Choices>(fields[index].initial).items;
            const auto picked = std::ranges::find(entries, id, &ClassicPopupItem::id);
            if (picked == entries.end()) surface.invalidate(fields[index].bounds);
            else updateChoice(index, static_cast<std::size_t>(picked - entries.begin()));
        })) {
            openMenu = index;
            surface.invalidate(anchor);
        }
    }

    void submit() {
        if (!accept.enabled) return;
        Value values;
        values.reserve(fields.size());
        for (std::size_t i = 0; i < controls.size(); ++i) {
            const auto& control = controls[i];
            if (control.text)
                values.emplace_back(control.text->text());
            else
                values.emplace_back(std::get<Choices>(fields[i].initial).items[control.selectedIndex].id);
        }
        finish(std::move(values));
    }

    NSEvent* keyDown(NSEvent* event) {
        if (!window.keyWindow || (event.window && event.window != window) || menu.visible()) return event;
        const auto focused = focusedIndex();
        const bool focusedField = focused && *focused < controls.size();
        if (focusedField && controls[*focused].text) return event;
        const auto mods = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagOption
            | NSEventModifierFlagControl | NSEventModifierFlagShift);
        if (event.keyCode == 48 && (mods == 0 || mods == NSEventModifierFlagShift)) {
            const bool backwards = mods == NSEventModifierFlagShift;
            if (focused) traverse(*focused, backwards);
            else focus(backwards ? cancelIndex() : 0);
        } else if (focusedField && event.keyCode == 125 && mods == NSEventModifierFlagOption) {
            openChoices(*focused);
        } else if (mods != 0) {
            return event;
        } else if (event.keyCode == 53) {
            finish(std::nullopt);
        } else if (event.keyCode == 36 || event.keyCode == 76) {
            if (focusedField) openChoices(*focused);
            else if (focused == cancelIndex()) finish(std::nullopt);
            else submit();
        } else if ((event.keyCode == 49 || event.keyCode == 118) && focusedField) {
            openChoices(*focused);
        } else if (event.keyCode == 49 && focused == acceptIndex()) {
            [accept performClick:nil];
        } else if (event.keyCode == 49 && focused == cancelIndex()) {
            [cancel performClick:nil];
        } else if (focusedField && (event.keyCode >= 123 && event.keyCode <= 126)) {
            const auto& items = std::get<Choices>(fields[*focused].initial).items;
            const auto current = static_cast<std::ptrdiff_t>(controls[*focused].selectedIndex);
            const auto last = static_cast<std::ptrdiff_t>(items.size()) - 1;
            const auto forward = event.keyCode == 124 || event.keyCode == 125;
            const auto next = std::clamp(current + (forward ? 1 : -1), std::ptrdiff_t{0}, last);
            updateChoice(*focused, static_cast<std::size_t>(next));
        } else return event;
        return nil;
    }

    Form layout;
    Rect bounds;
    std::vector<Field> fields;
    std::vector<Control> controls;
    Finish finish;
    sequence::View surface;
    ClassicChoicePopup menu;
    std::optional<std::size_t> openMenu;
    NSView* root = [ProducerClassicDialogView new];
    NSView* inputAnchor = [ProducerClassicDialogView new];
    ProducerClassicDialogButton* accept = [ProducerClassicDialogButton new];
    ProducerClassicDialogButton* cancel = [ProducerClassicDialogButton new];
    NSWindow* window = nil;
    id monitor = nil;
};

TextChoiceContent::TextChoiceContent(Form form, std::vector<Field> fields, Finish finish)
    : impl(std::make_unique<Impl>(std::move(form), std::move(fields), std::move(finish))) {}
TextChoiceContent::~TextChoiceContent() = default;
int TextChoiceContent::width() const { return impl->layout.width; }
int TextChoiceContent::height() const { return impl->layout.height; }
bool TextChoiceContent::attach(void* parent) { return impl->attach(static_cast<NSView*>(parent)); }
void TextChoiceContent::detach() { impl->detach(); }
bool TextChoiceContent::snapshot(const char* path) const { return snapshotClassicDialogView(impl->root, path); }
bool TextChoiceContent::snapshotChoices(const char* path) const { return impl->menu.writePNG(path); }

}
