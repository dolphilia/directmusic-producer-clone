#include "StylePlayerContent.h"

#include "ClassicButtonPaint.h"
#include "ClassicComboPaint.h"
#include "ClassicDialogControls_mac.h"
#include "ClassicTextInput.h"
#include "ProgressPaint.h"
#include "PropertyFrame.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

@interface ProducerStylePlayerButton : ProducerClassicDialogButton {
@public
    BOOL choice;
    BOOL check;
}
@end

@implementation ProducerStylePlayerButton
- (NSString*)accessibilityRole {
    if (choice) return NSAccessibilityPopUpButtonRole;
    if (check) return NSAccessibilityCheckBoxRole;
    return NSAccessibilityButtonRole;
}
- (NSString*)accessibilityTitle { return choice ? self.accessibilityLabel : self.title; }
- (id)accessibilityValue {
    if (choice) return self.title;
    if (check) return @(self.state == NSControlStateValueOn);
    return nil;
}
@end

namespace desktop {
namespace {
using Field = StylePlayerContent::Field;
using sequence::Rect;
using sequence::Font;
using sequence::TextAlignment;

enum class Kind { text, choice, check, button };
struct Placement {
    Rect frame;
    const char* label;
    Kind kind = Kind::button;
};
constexpr auto index(Field field) { return static_cast<std::size_t>(field); }
constexpr std::array<Placement, index(Field::count)> placements{{
    {{57, 116, 456, 22}, "Segment Name", Kind::text},
    {{57, 159, 222, 22}, "Style", Kind::choice}, {{291, 159, 222, 22}, "ChordMap", Kind::choice},
    {{57, 202, 222, 22}, "Band", Kind::choice}, {{291, 202, 222, 22}, "Harmony / Command Template", Kind::choice},
    {{57, 245, 222, 22}, "Shape", Kind::choice}, {{291, 245, 222, 22}, "Harmonic Activity", Kind::choice},
    {{57, 288, 222, 22}, "Length (1 to 1024 measures)", Kind::text},
    {{291, 288, 111, 22}, "Intro", Kind::check}, {{402, 288, 111, 22}, "End", Kind::check},
    {{57, 331, 222, 22}, "Variation", Kind::choice}, {{291, 331, 222, 22}, "Seed", Kind::text},
    {{57, 374, 222, 22}, "Motif", Kind::choice}, {{291, 374, 222, 22}, "Motif Start Measure", Kind::text},
    {{57, 435, 144, 22}, "Recompose Preview"}, {{213, 435, 144, 22}, "Play Preview"}, {{369, 435, 144, 22}, "Stop Preview"},
    {{57, 463, 105, 22}, "No Motif"}, {{174, 463, 105, 22}, "No Motif"},
    {{291, 463, 105, 22}, "No Motif"}, {{408, 463, 105, 22}, "No Motif"},
    {{83, 514, 75, 28}, "Compose"}, {{174, 514, 108, 28}, "Compose & Play"},
    {{298, 514, 61, 28}, "Cancel"}, {{375, 514, 111, 28}, "StylePlayer Menu"},
}};
constexpr Rect progressFrame{57, 417, 456, 12};
constexpr Rect errorFrame{57, 491, 456, 22};
constexpr const char* lengthError = "Enter a length from 1 to 1024 measures to compose.";
constexpr std::uint32_t ink = 0xff000000;

NSString* native(const std::string& value) { return [NSString stringWithUTF8String:value.c_str()]; }
NSRect native(Rect rect) { return NSMakeRect(rect.x, rect.y, rect.width, rect.height); }

NSView* accessibleText(NSView* parent, Rect rect, NSString* role, NSString* title, id value) {
    auto* text = [[ProducerClassicDialogView new] autorelease];
    text.frame = native(rect);
    [text setAccessibilityElement:YES];
    [text setAccessibilityRole:role];
    [text setAccessibilityEnabled:YES];
    [text setAccessibilityTitle:title];
    [text setAccessibilityValue:value];
    [parent addSubview:text];
    return text;
}
}

struct StylePlayerContent::Impl {
    struct Control {
        Placement layout;
        std::unique_ptr<ClassicTextInput> text;
        ProducerStylePlayerButton* button = nil; // Owned by root.
        std::vector<ClassicPopupItem> choices;
        int selected = 0;
    };

    Impl(bool recompose, Actions callbacks, std::string closeLabel, std::string aboutLabel)
        : description(recompose ? "Recompose replaces the generated arrangement in this Segment. Undo restores it."
                                 : "Compose a Segment from a Style, with optional ChordMap, template harmony and Motif."),
          menuItems{{1, std::move(closeLabel), 12, true}, {2, std::move(aboutLabel), 12, true}},
          actions(std::move(callbacks)),
          surface([this](auto& painter) { paint(painter); }, {"StylePlayer display unavailable", {}, false,
              "PRODUCER_STYLEPLAYER_FORM_SURFACE_FAILURE", "StylePlayer form"}) {
        [root addSubview:inputAnchor];
        accessibleText(root, {10, 9, width() - 20, 67}, NSAccessibilityStaticTextRole, nil,
            native("StylePlayer. " + description));
        progressText = accessibleText(root, progressFrame, NSAccessibilityProgressIndicatorRole, @"Preview Progress", @0.0);
        errorText = accessibleText(root, errorFrame, NSAccessibilityStaticTextRole, nil, native(lengthError));
        setLengthError(false);
        for (auto fieldIndex = std::size_t{0}; fieldIndex < controls.size(); ++fieldIndex) {
            const auto field = static_cast<Field>(fieldIndex);
            auto placement = placements[fieldIndex];
            if (recompose) {
                if (field == Field::compose) placement = {{73, 514, 85, 28}, "Recompose"};
                if (field == Field::composePlay) placement = {{174, 514, 118, 28}, "Recompose & Play"};
                if (field == Field::cancel || field == Field::menu) placement.frame.x += 10;
            }
            create(field, placement);
        }
        control(Field::menu).button.toolTip = @"Open StylePlayer menu [Shift+F10]";
        control(Field::stopPreview).button.enabled = NO;
    }

    ~Impl() {
        detach();
        [root release];
        [inputAnchor release];
    }

    Control& control(Field field) { return controls[index(field)]; }
    const Control& control(Field field) const { return controls[index(field)]; }

    void create(Field field, Placement placement) {
        auto& item = control(field);
        item.layout = placement;
        if (placement.kind == Kind::text) {
            ClassicTextInput::Style style;
            style.size = 13;
            style.textInset = {5, 3};
            style.centreUnfocusedText = true;
            style.editingInset = {3, 5};
            style.outlineColour = 0xff999999;
            style.focusedOutlineColour = 0xffa4a4df;
            style.border = ClassicTextInput::Border::bevel;
            ClassicTextInput::Actions callbacks{
                [this](std::string) { actions.activate(Field::composePlay); },
                [this](bool requested) { if (requested) actions.activate(Field::cancel); },
                [this, field](std::string) { if (field == Field::length) setLengthError(false); },
                [this, field](bool backwards) {
                    if (field == Field::length) actions.lengthTab();
                    traverse(field, backwards);
                }, [](std::string) {}
            };
            item.text = std::make_unique<ClassicTextInput>(placement.label, "", std::move(callbacks), std::move(style));
            return;
        }
        auto* button = [[ProducerStylePlayerButton new] autorelease];
        item.button = button;
        button.frame = native(placement.frame);
        button.buttonType = NSButtonTypeMomentaryPushIn;
        button.focusRingType = NSFocusRingTypeNone;
        button.target = button;
        button.action = @selector(invoke:);
        button->choice = placement.kind == Kind::choice;
        button->check = placement.kind == Kind::check;
        button.title = button->choice ? @"" : native(placement.label);
        if (button->choice) [button setAccessibilityLabel:native(placement.label)];
        button->redraw = [this, frame = placement.frame] { surface.invalidate(frame); };
        button->activate = [this, field] { activate(field); };
        [root addSubview:button];
    }

    bool attach(NSView* anchor) {
        auto* host = static_cast<NSView*>(sequence::hostForNativeControls(anchor));
        if (!host || !anchor.window) return false;
        window = anchor.window;
        root.frame = [anchor convertRect:anchor.bounds toView:host];
        if (root.superview != host) [host addSubview:root positioned:NSWindowAbove relativeTo:nil];
        surface.attach(root, {0, 0, width(), height()});
        inputAnchor.frame = root.bounds;
        [root addSubview:inputAnchor positioned:NSWindowAbove relativeTo:nil];
        for (const auto& item : controls) {
            if (item.text && !item.text->attach(inputAnchor, item.layout.frame)) {
                detach();
                return false;
            }
            if (item.button) [root addSubview:item.button positioned:NSWindowAbove relativeTo:nil];
        }
        monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return keyDown(event); }];
        surface.invalidate({0, 0, width(), height()});
        return true;
    }

    void detach() {
        popup.close();
        openField.reset();
        menuFocus.reset();
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        for (auto& item : controls) if (item.text) item.text->detach(false);
        surface.detach();
        [root removeFromSuperview];
        window = nil;
    }

    void paint(sequence::Painter& painter) const {
        painter.fill({0, 0, width(), height()}, 0xff666666);
        painter.fill({1, 1, width() - 2, height() - 2}, 0xffededed);
        painter.text({10, 9, width() - 20, 17}, "StylePlayer", Font::captionBold, 16.5f, ink, TextAlignment::centre);
        painter.paragraph({130, 42, width() - 260, 45}, description, Font::caption, 15, ink, TextAlignment::centre);
        const auto embellishments = control(Field::intro).layout.frame;
        painter.text({embellishments.x, embellishments.y - 15, 222, 15}, "Embellishments", Font::caption, 15, ink);
        for (const auto& item : controls) {
            const auto& [frame, label, kind] = item.layout;
            if (kind == Kind::text || kind == Kind::choice)
                painter.text({frame.x, frame.y - 15, frame.width, 15}, label, Font::caption, 15, ink);
            if (!item.button) continue;
            auto* button = item.button;
            const bool enabled = button.enabled;
            const bool focused = window.firstResponder == button;
            const std::string caption = button.title.UTF8String;
            if (kind == Kind::choice) {
                const auto selected = std::ranges::find(item.choices, item.selected, &ClassicPopupItem::id);
                const auto textHeight = selected == item.choices.end() ? 15 : selected->faceTextHeight.value_or(15);
                ClassicComboState combo{caption, textHeight, 0xffffffff, enabled ? ink : 0xff808080u};
                combo.enabled = enabled;
                combo.pressed = button->pressed;
                combo.focused = focused;
                combo.popupOpen = openField && &control(*openField) == &item;
                combo.highlightFocusedValue = false;
                combo.textInset = 4;
                paintClassicCombo(painter, frame, combo);
            } else if (kind == Kind::check) {
                paintPropertyCheck(painter, frame, caption, 11, enabled, button.state == NSControlStateValueOn,
                    button->pressed, focused);
            } else {
                paintClassicButton(painter, frame, {caption, 12, enabled, button->hovered == YES,
                    button->pressed == YES, false, focused});
            }
        }
        paintClassicProgress(painter, progressFrame, {fraction, 0, 0xffffffff}, {});
        if (!errorText.hidden) painter.text(errorFrame, lengthError, Font::caption, 15, ink);
    }

    void setLengthError(bool show) {
        errorText.hidden = !show;
        surface.invalidate(errorFrame);
    }

    void focus(Field field) {
        auto& item = control(field);
        if (item.text) item.text->focus();
        else [window makeFirstResponder:item.button];
    }

    std::optional<Field> focusedField() const {
        for (std::size_t i = 0; i < controls.size(); ++i) {
            const auto& item = controls[i];
            if (item.text ? item.text->focused() : window.firstResponder == item.button) return static_cast<Field>(i);
        }
        return std::nullopt;
    }

    void traverse(Field from, bool backwards) {
        auto i = index(from);
        do {
            i = (i + (backwards ? controls.size() - 1 : 1)) % controls.size();
        } while (controls[i].button && !controls[i].button.enabled);
        focus(static_cast<Field>(i));
    }

    void select(Field field, int id, bool notify) {
        auto& item = control(field);
        const auto selected = std::ranges::find(item.choices, id, &ClassicPopupItem::id);
        if (selected == item.choices.end() || item.selected == id) return;
        item.selected = id;
        item.button.title = native(selected->caption);
        surface.invalidate(item.layout.frame);
        if (window) NSAccessibilityPostNotification(item.button, NSAccessibilityValueChangedNotification);
        if (notify) actions.activate(field);
    }

    void activate(Field field) {
        auto& item = control(field);
        switch (item.layout.kind) {
            case Kind::choice: openChoices(field); return;
            case Kind::check:
                item.button.state = item.button.state == NSControlStateValueOn ? NSControlStateValueOff : NSControlStateValueOn;
                surface.invalidate(item.layout.frame);
                break;
            default: break;
        }
        if (field == Field::menu) openChoices(field);
        else actions.activate(field);
    }

    void openChoices(Field field) {
        const auto& item = control(field);
        const bool windowMenu = field == Field::menu;
        const auto& rows = windowMenu ? menuItems : item.choices;
        if (popup.visible() || rows.empty() || !item.button.enabled) return;
        auto minimumWidth = static_cast<int>(item.layout.frame.width);
        for (const auto& row : rows) {
            const auto captionWidth = sequence::measureText(row.caption, Font::caption, row.textHeight);
            minimumWidth = std::max(minimumWidth, static_cast<int>(std::ceil(captionWidth)) + 32);
        }
        ClassicPopupOptions options{item.layout.frame, 20, minimumWidth, item.selected, 0xff2d91e8,
            "PRODUCER_COMBO_POPUP_SURFACE_FAILURE", ClassicPopupStyle::compactMenu};
        options.alignSelectionWithAnchor = !windowMenu;
        options.clipAlignedMenuAtScreenBottom = !windowMenu;
        options.accessibilityLabel = item.layout.label;
        if (field == Field::style) options.onHome = [this](int id) { select(Field::style, id, true); };
        const auto previous = focusedField();
        if (popup.open(root, std::move(options), rows, [this, field, previous, windowMenu](int id) {
            openField.reset();
            surface.invalidate(control(field).layout.frame);
            if (previous && focusedField() != previous) focus(*previous);
            if (!windowMenu) select(field, id, true);
            else if (id == 1) actions.activate(Field::cancel);
            else if (id == 2) {
                menuFocus = previous;
                actions.about();
            }
        })) {
            openField = field;
            surface.invalidate(item.layout.frame);
        }
    }

    NSEvent* keyDown(NSEvent* event) {
        if (!window.keyWindow || (event.window && event.window != window) || popup.visible()) return event;
        const auto focused = focusedField();
        const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagOption
            | NSEventModifierFlagControl | NSEventModifierFlagShift);
        if (event.keyCode == 109 && modifiers == NSEventModifierFlagShift) { // Shift+F10
            openChoices(Field::menu);
            return nil;
        }
        if (focused && control(*focused).text) return event;
        const auto kind = focused ? control(*focused).layout.kind : Kind::button;
        const bool choice = kind == Kind::choice;
        const auto code = event.keyCode;
        if (code == 48 && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) {
            if (focused) traverse(*focused, modifiers != 0);
            else focus(modifiers == 0 ? Field::name : Field::menu);
        } else if (choice && code == 125 && modifiers == NSEventModifierFlagOption) {
            openChoices(*focused);
        } else if (modifiers != 0) return event;
        else if (code == 53) actions.activate(Field::cancel);
        else if (code == 36 || code == 76) {
            if (focused) [control(*focused).button invoke:nil];
            else actions.activate(Field::composePlay);
        } else if (code == 49 && focused) {
            [control(*focused).button invoke:nil];
        } else if (choice && (code == 123 || code == 124 || code == 125 || code == 126)) {
            const auto& item = control(*focused);
            const auto current = std::ranges::find(item.choices, item.selected, &ClassicPopupItem::id);
            const auto next = (current - item.choices.begin()) + (code == 124 || code == 125 ? 1 : -1);
            if (next >= 0 && next < static_cast<std::ptrdiff_t>(item.choices.size())) select(*focused, item.choices[next].id, true);
        } else if (choice && code == 118) {
            openChoices(*focused);
        } else return event;
        return nil;
    }

    std::string description;
    std::vector<ClassicPopupItem> menuItems;
    Actions actions;
    std::array<Control, index(Field::count)> controls{};
    double fraction = 0;
    sequence::View surface;
    ClassicChoicePopup popup;
    std::optional<Field> openField;
    std::optional<Field> menuFocus;
    NSView* root = [ProducerClassicDialogView new];
    NSView* inputAnchor = [ProducerClassicDialogView new];
    NSView* progressText = nil;
    NSView* errorText = nil;
    NSWindow* window = nil;
    id monitor = nil;
};

StylePlayerContent::StylePlayerContent(bool recompose, Actions actions, std::string closeLabel, std::string aboutLabel)
    : impl(std::make_unique<Impl>(recompose, std::move(actions), std::move(closeLabel), std::move(aboutLabel))) {}
StylePlayerContent::~StylePlayerContent() = default;
bool StylePlayerContent::attach(void* parent) { return impl->attach(static_cast<NSView*>(parent)); }
void StylePlayerContent::detach() { impl->detach(); }
void StylePlayerContent::focusName() { impl->focus(Field::name); }
void StylePlayerContent::restoreMenuFocus() {
    const auto field = std::exchange(impl->menuFocus, std::nullopt);
    if (field && impl->window) {
        [impl->window makeKeyAndOrderFront:nil];
        impl->focus(*field);
    }
}
bool StylePlayerContent::snapshot(const char* path) const { return snapshotClassicDialogView(impl->root, path); }
bool StylePlayerContent::snapshotChoices(const char* path) const { return impl->popup.writePNG(path); }
const char* StylePlayerContent::label(Field field) const { return impl->control(field).layout.label; }
std::string StylePlayerContent::text(Field field) const { return impl->control(field).text->text(); }
void StylePlayerContent::setText(Field field, const std::string& text) { impl->control(field).text->setText(text); }
void StylePlayerContent::addChoice(Field field, ClassicPopupItem item) { impl->control(field).choices.push_back(std::move(item)); }
void StylePlayerContent::clearChoices(Field field) {
    auto& item = impl->control(field);
    item.choices.clear();
    item.selected = 0;
    item.button.title = @"";
    impl->surface.invalidate(item.layout.frame);
}
int StylePlayerContent::selectedChoice(Field field) const { return impl->control(field).selected; }
int StylePlayerContent::choiceIndex(Field field, int id) const {
    const auto& choices = impl->control(field).choices;
    const auto item = std::ranges::find(choices, id, &ClassicPopupItem::id);
    return item == choices.end() ? -1 : static_cast<int>(item - choices.begin());
}
void StylePlayerContent::setChoice(Field field, int id) { impl->select(field, id, false); }
void StylePlayerContent::setButton(Field field, const std::string& caption, const std::string& tooltip) {
    auto& item = impl->control(field);
    item.button.title = native(caption);
    item.button.toolTip = tooltip.empty() ? nil : native(tooltip);
    impl->surface.invalidate(item.layout.frame);
}
void StylePlayerContent::setEnabled(Field field, bool enabled) {
    auto& item = impl->control(field);
    item.button.enabled = enabled;
    impl->surface.invalidate(item.layout.frame);
}
bool StylePlayerContent::checked(Field field) const { return impl->control(field).button.state == NSControlStateValueOn; }
void StylePlayerContent::setChecked(Field field, bool value) {
    auto& item = impl->control(field);
    item.button.state = value ? NSControlStateValueOn : NSControlStateValueOff;
    impl->surface.invalidate(item.layout.frame);
}
void StylePlayerContent::showLengthError(bool show) { impl->setLengthError(show); }
void StylePlayerContent::setProgress(double fraction) {
    if (impl->fraction == fraction) return;
    impl->fraction = fraction;
    [impl->progressText setAccessibilityValue:@(fraction)];
    impl->surface.invalidate(progressFrame);
}

}
