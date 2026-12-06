#include "TimeSignatureDialog.h"

#include "../appearance/AppKitModalWindow.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicChoicePopup.h"
#include "../appearance/ClassicComboPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdint>
#include <string_view>
#include <utility>

@interface ProducerMeterGridCombo : ProducerClassicDialogCombo {
@public
    std::function<void()> editValue;
@private
    BOOL trackingEdit;
    NSPoint editStart;
}
@end

@implementation ProducerMeterGridCombo
- (void)mouseDown:(NSEvent*)event {
    const auto point = [self convertPoint:event.locationInWindow fromView:nil];
    if (editValue && self.enabled && !(event.modifierFlags & NSEventModifierFlagControl)
        && point.x < NSWidth(self.bounds) - 15) {
        trackingEdit = YES;
        editStart = point;
    } else [super mouseDown:event];
}
- (void)mouseDragged:(NSEvent*)event {
    if (!trackingEdit) [super mouseDragged:event];
    else {
        const auto point = [self convertPoint:event.locationInWindow fromView:nil];
        const auto x = point.x - editStart.x, y = point.y - editStart.y;
        if (x * x + y * y >= 16) trackingEdit = NO;
    }
}
- (void)mouseUp:(NSEvent*)event {
    if (!std::exchange(trackingEdit, NO)) { [super mouseUp:event]; return; }
    const auto point = [self convertPoint:event.locationInWindow fromView:nil];
    const auto editable = NSMakeRect(0, 0, NSWidth(self.bounds) - 15, NSHeight(self.bounds));
    if (self.enabled && NSPointInRect(point, editable)) editValue();
}
@end

namespace desktop {
namespace {
using sequence::Rect;
constexpr Rect bounds{0, 0, 377, 162}, beatsCaption{47, 32, 110, 16}, beatCaption{47, 55, 110, 17},
    gridCaption{47, 123, 110, 17}, beatsFrame{162, 32, 38, 16}, gridInputFrame{160, 124, 37, 22};
constexpr std::array frames{Rect{162, 55, 54, 18}, Rect{159, 123, 54, 24}, Rect{293, 14, 70, 21},
    Rect{293, 40, 70, 21}, Rect{200, 32, 16, 8}, Rect{200, 40, 16, 8}};
constexpr std::size_t beatField = 0, gridField = 1, accept = 2, cancel = 3, increment = 4, decrement = 5;
constexpr std::array captions{"Beat", "Divide Beat into", "OK", "Cancel", "Increase Beats Per Measure", "Decrease Beats Per Measure"};

ClassicTextInput::Style beatsStyle(bool pattern) {
    ClassicTextInput::Style style;
    style.size = 9.25f;
    style.textInset = {2, 1};
    style.editingInset = {2, 1};
    style.border = ClassicTextInput::Border::simpleInset;
    style.digitLimit = 3;
    if (pattern) {
        style.selection = 0xff0066b8;
        style.selectionInk = 0xffffffff;
    }
    return style;
}

unsigned parseNumber(std::string_view text) {
    const auto first = text.find_first_not_of(" \t\r\n");
    if (first == std::string_view::npos) return 0;
    const auto last = text.find_last_not_of(" \t\r\n");
    const auto* end = text.data() + last + 1;
    unsigned value = 0;
    const auto parsed = std::from_chars(text.data() + first, end, value);
    return parsed.ec == std::errc{} && parsed.ptr == end ? value : 0;
}
}

struct TimeSignatureDialog::Impl {
    Impl(Meter meter, bool pattern)
        : title(pattern ? "Set Part Time Signature and Grid" : "Change Time Signature"), pattern(pattern),
          maximumBeats(std::max(pattern ? 100u : 255u, meter.beats)), denominator(meter.denominator),
          gridText(std::to_string(meter.grids)), additionalGrid(pattern && meter.grids > 9 ? meter.grids : 0),
          beats("Beats Per Measure", std::to_string(meter.beats), {
              [this](std::string) { confirm(); }, [this](bool requested) { if (requested) window.finish(0); },
              [this](std::string) { validate(); }, [this](bool backwards) { focus(backwards ? cancel : beatField); },
              {}, [this](int delta) { step(delta); }
          }, beatsStyle(pattern)),
          gridInput("Divide Beat into", gridText, {
              [this](std::string text) { editGrid(std::move(text)); focus(gridField); },
              [this](bool requested) { if (requested) { editGrid(std::nullopt); focus(gridField); } },
              [this](std::string) { validate(); },
              [this](bool backwards) {
                  editGrid(gridInput.text());
                  focus(backwards ? beatField : buttons[accept].enabled ? accept : cancel);
              },
              [this](std::string text) { editGrid(std::move(text)); }
          }, {.size = 10, .textInset = {3, 0}, .editingInset = {3, 3}, .border = ClassicTextInput::Border::focusOutline}),
          surface([this](auto& painter) { paint(painter); },
              {.unavailableMessage = "Time Signature unavailable",
               .failureVariable = "PRODUCER_TIME_SIGNATURE_FORM_SURFACE_FAILURE", .surfaceName = "Time Signature form",
               .stackBelowSubviews = true}) {
        addClassicDialogLabel(root, beatsCaption, "Beats Per Measure:");
        addClassicDialogLabel(root, beatCaption, "Beat:");
        addClassicDialogLabel(root, gridCaption, "Divide Beat into:");
        const auto selectedDenominator = denominator;
        for (const auto value : {1u, 2u, 4u, 8u, 16u, 32u}) denominators.push_back(value);
        if (selectedDenominator > denominators.back()) denominators.push_back(selectedDenominator);
        for (std::size_t index = 0; index < buttons.size(); ++index) {
            ProducerClassicExactButton* button = nil;
            if (index <= gridField) {
                auto* combo = [ProducerMeterGridCombo new];
                combo->selectedCaption = [this, index] { return index == beatField ? std::to_string(denominator) : gridText; };
                combo->openOnMouseDown = [this, index] { openPopup(index, true); };
                if (index == gridField && !pattern) combo->editValue = [this] { beginGridEdit(); };
                button = combo;
            } else if (index >= increment) button = [ProducerClassicSpinButton new];
            else button = [ProducerClassicExactButton new];
            const auto frame = frames[index];
            button.frame = NSMakeRect(frame.x, frame.y, frame.width, frame.height);
            button.title = [NSString stringWithUTF8String:captions[index]];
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
        [root addSubview:inputAnchor];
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
        if (!beats.attach(inputAnchor, beatsFrame)) return false;
        beats.focus();
        monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return key(event); }];
        current = this;
        return true;
    }

    void detach() {
        if (current == this) current = nullptr;
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        popup.close();
        for (const auto index : {increment, decrement})
            [static_cast<ProducerClassicSpinButton*>(buttons[index]) stopRepeating];
        editGrid(std::nullopt);
        beats.detach(false);
        surface.detach();
        [root removeFromSuperview];
    }

    std::optional<Meter> value() const {
        const auto count = parseNumber(beats.text());
        const auto text = editingGrid ? gridInput.text() : gridText;
        const auto grids = parseNumber(text);
        const auto first = text.find_first_not_of(" \t\r\n");
        const auto last = text.find_last_not_of(" \t\r\n");
        if (count < 1 || count > maximumBeats || denominator < 1 || grids < 1 || grids > 65535 || last - first >= 5)
            return {};
        return Meter{count, denominator, grids};
    }

    void validate() {
        buttons[accept].enabled = value().has_value();
        surface.invalidate(bounds);
    }

    void step(int delta) {
        const auto old = static_cast<std::int64_t>(parseNumber(beats.text()));
        beats.setText(std::to_string(std::clamp<std::int64_t>(old + delta, 1, maximumBeats)));
        beats.focus();
        validate();
    }

    void confirm() {
        accepted = value();
        if (accepted) window.finish(1);
    }

    void beginGridEdit() {
        if (editingGrid || pattern) return;
        editingGrid = true;
        gridInput.setText(gridText);
        if (gridInput.attach(inputAnchor, gridInputFrame)) gridInput.focus();
        else editingGrid = false;
        validate();
    }

    void editGrid(std::optional<std::string> replacement) {
        if (!std::exchange(editingGrid, false)) return;
        if (replacement) gridText = std::move(*replacement);
        gridInput.detach(false);
        NSAccessibilityPostNotification(buttons[gridField], NSAccessibilityValueChangedNotification);
        validate();
    }

    std::vector<ClassicPopupItem> options(std::size_t field) const {
        std::vector<ClassicPopupItem> items;
        if (field == beatField) {
            for (const auto value : denominators)
                items.push_back({static_cast<int>(value), std::to_string(value), 11, true});
        } else {
            for (int count = 1; count <= 9; ++count)
                items.push_back({count, std::to_string(count), 11, true, BeatDivision{count, static_cast<int>(denominator)}});
            if (additionalGrid > 0)
                items.push_back({static_cast<int>(additionalGrid), std::to_string(additionalGrid), 11, true});
        }
        return items;
    }

    void choose(std::size_t field, int id) {
        if (field == beatField) denominator = static_cast<unsigned>(id);
        else gridText = std::to_string(id);
        NSAccessibilityPostNotification(buttons[field], NSAccessibilityValueChangedNotification);
        validate();
    }

    unsigned selected(std::size_t field) const { return field == beatField ? denominator : parseNumber(gridText); }

    void openPopup(std::size_t field, bool fromMouseDown = false) {
        if (popup.visible()) return;
        if (editingGrid) editGrid(gridInput.text());
        const auto frame = frames[field];
        ClassicPopupOptions settings{frame, field == beatField ? 11 : 20, static_cast<int>(frame.width),
            static_cast<int>(selected(field)), field == beatField ? 0xff0066b8u : 0xff000e26u,
            "PRODUCER_COMBO_POPUP_SURFACE_FAILURE"};
        settings.openedOnMouseDown = fromMouseDown;
        settings.accessibilityLabel = captions[field];
        if (field == gridField) {
            settings.style = ClassicPopupStyle::list;
            settings.maximumVisibleRows = 7;
            settings.alignSelectedAtTop = true;
        }
        if (popup.open(root, settings, options(field), [this, field](int id) {
            currentPopup.reset();
            if (id > 0) choose(field, id);
            focus(field);
            validate();
        })) {
            currentPopup = field;
            validate();
        }
    }

    void nudge(std::size_t field, int delta) {
        const auto items = options(field);
        const auto found = std::ranges::find(items, static_cast<int>(selected(field)), &ClassicPopupItem::id);
        const auto index = found == items.end() ? -1 : found - items.begin();
        const auto next = std::clamp(index + delta, std::ptrdiff_t{0}, static_cast<std::ptrdiff_t>(items.size()) - 1);
        if (next != index) choose(field, items[static_cast<std::size_t>(next)].id);
    }

    void activate(std::size_t index) {
        if (index <= gridField) openPopup(index);
        else if (index == accept) confirm();
        else if (index == cancel) window.finish(0);
        else step(index == increment ? 1 : -1);
    }

    void focus(std::size_t index) { [root.window makeFirstResponder:buttons[index]]; }

    void focusGridForTab() {
        if (pattern) focus(gridField);
        else beginGridEdit();
    }

    NSEvent* key(NSEvent* event) {
        if (event.window != root.window || popup.visible()) return event;
        const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift);
        const auto code = event.keyCode;
        if (modifiers == NSEventModifierFlagCommand && code == 13) {
            window.finish(0);
            return nil;
        }
        if (beats.focused() || gridInput.focused()) return event;
        const auto responder = root.window.firstResponder;
        const auto current = static_cast<std::size_t>(std::ranges::find(buttons, responder) - buttons.begin());
        const bool combo = current <= gridField;
        if (code == 48 && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) {
            if (modifiers == NSEventModifierFlagShift) {
                if (current == beatField) beats.focus();
                else if (current == gridField) focus(beatField);
                else if (current == accept || !buttons[accept].enabled) focusGridForTab();
                else focus(accept);
            } else if (current == beatField) focusGridForTab();
            else if (current == gridField) focus(buttons[accept].enabled ? accept : cancel);
            else if (current == accept) focus(cancel);
            else beats.focus();
        } else if (combo && modifiers == NSEventModifierFlagOption && code == 125) openPopup(current);
        else if (modifiers != 0) return event;
        else if (code == 53) window.finish(0);
        else if (code == 36 || code == 76 || code == 49 || (combo && code == 118)) {
            if (current <= cancel) activate(current);
            else confirm();
        } else if (combo && code >= 123 && code <= 126) nudge(current, code == 124 || code == 125 ? 1 : -1);
        else return event;
        return nil;
    }

    void paint(sequence::Painter& painter) const {
        painter.fill(bounds, 0xffefefef);
        painter.fill(beatsFrame, 0xffffffff);
        paintBoundaryFrame(painter, {12, 8, 241, 74}, "Time Signature", 11, 0xffefefef);
        paintBoundaryFrame(painter, {12, 100, 241, 50}, "Grid", 11, 0xffefefef);
        painter.text(beatsCaption, "Beats Per Measure:", sequence::Font::caption, 11, 0xff000000);
        painter.text(beatCaption, "Beat:", sequence::Font::caption, 11, 0xff000000);
        painter.text(gridCaption, "Divide Beat into:", sequence::Font::caption, 11, 0xff000000);
        const auto focused = root.window.firstResponder;
        paintClassicCombo(painter, frames[beatField], {.caption = std::to_string(denominator),
            .focused = focused == buttons[beatField], .popupOpen = currentPopup == beatField});
        const auto grids = parseNumber(gridText);
        paintClassicCombo(painter, frames[gridField], {.caption = editingGrid ? std::string{} : gridText,
            .focused = pattern && focused == buttons[gridField], .popupOpen = currentPopup == gridField,
            .beatDivision = !editingGrid && grids > 0 && grids <= 65535 ? std::optional(BeatDivision{static_cast<int>(grids),
                static_cast<int>(denominator)}) : std::nullopt});
        for (const auto index : {increment, decrement})
            paintPropertySpin(painter, frames[index], index == increment, true, buttons[index]->pressed != NO);
        for (const auto index : {accept, cancel}) {
            auto* button = buttons[index];
            paintClassicButton(painter, frames[index], {captions[index], 11, button.enabled != NO, false,
                button->pressed != NO, index == cancel ? focused == button : focused != buttons[cancel], focused == button});
        }
    }

    static inline Impl* current = nullptr;
    const char* const title;
    const bool pattern;
    const unsigned maximumBeats;
    unsigned denominator;
    std::vector<unsigned> denominators;
    std::string gridText;
    const unsigned additionalGrid;
    bool editingGrid = false;
    std::optional<std::size_t> currentPopup;
    std::optional<Meter> accepted;
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    ProducerClassicDialogView* inputAnchor = [ProducerClassicDialogView new];
    std::array<ProducerClassicExactButton*, 6> buttons{};
    id monitor = nil;
    ClassicTextInput beats, gridInput;
    ClassicChoicePopup popup;
    sequence::View surface;
    AppKitModalWindow window;
};

TimeSignatureDialog::TimeSignatureDialog(Meter meter, bool pattern) : impl_(std::make_unique<Impl>(meter, pattern)) {}
TimeSignatureDialog::~TimeSignatureDialog() = default;

bool TimeSignatureDialog::show(void* owner, Finish finished) {
    auto* content = impl_.get();
    return content->window.show(owner, content->title, static_cast<int>(bounds.width), static_cast<int>(bounds.height),
        [content](void* anchor) { return content->attach(static_cast<NSView*>(anchor)); },
        [content] { content->detach(); }, [content, finished = std::move(finished)](int result) {
            finished(result == 1 ? content->accepted : std::nullopt);
        }, AppKitModalCaption::system);
}

bool TimeSignatureDialog::snapshotCurrent(const char* path) {
    const auto* content = Impl::current;
    return content && content->window.visible() && snapshotClassicDialogView(content->root, path);
}

}
