#include "NoteBatchWindow.h"

#include "../appearance/AppKitModalWindow.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicChoicePopup.h"
#include "../appearance/ClassicComboPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/PropertyFrame.h"
#include "../appearance/PropertyNumberInput.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <utility>

namespace desktop {
namespace {

using sequence::Rect;
enum Field : std::size_t {
    selected, part, allParts, ok, cancel, offset, limit, percent, linear, start, end, minimum, maximum,
    starts, durations, divisions, strength, fieldCount
};
enum class Page { common, velocity, quantize };
enum class Kind { radio, button, number, check, choice };
struct Face {
    Rect frame;
    const char* title;
    Page page;
    Kind kind;
};
constexpr std::array<Face, fieldCount> faces{{
    {{24, 23, 220, 22}, "Selected Notes", Page::common, Kind::radio},
    {{24, 46, 220, 22}, "Part", Page::common, Kind::radio},
    {{24, 69, 220, 22}, "All Parts in Sequence", Page::common, Kind::radio},
    {{326, 20, 97, 25}, "OK", Page::common, Kind::button},
    {{326, 51, 97, 25}, "Cancel", Page::common, Kind::button},
    {{12, 109, 103, 22}, "Offset", Page::velocity, Kind::radio},
    {{12, 150, 103, 22}, "Limit Range", Page::velocity, Kind::radio},
    {{345, 104, 77, 22}, "%", Page::velocity, Kind::radio},
    {{345, 126, 77, 22}, "linear", Page::velocity, Kind::radio},
    {{154, 109, 70, 23}, "Start Offset", Page::velocity, Kind::number},
    {{270, 109, 70, 23}, "End Offset", Page::velocity, Kind::number},
    {{154, 150, 70, 23}, "Min Velocity", Page::velocity, Kind::number},
    {{270, 150, 70, 23}, "Max Velocity", Page::velocity, Kind::number},
    {{24, 121, 115, 22}, "Start Time(s)", Page::quantize, Kind::check},
    {{152, 121, 120, 22}, "Duration(s)", Page::quantize, Kind::check},
    {{118, 159, 88, 23}, "Divide Beat into", Page::quantize, Kind::choice},
    {{283, 159, 70, 23}, "Strength", Page::quantize, Kind::number},
}};
struct Caption { Field field; Rect frame; const char* text; };
constexpr std::array captions{
    Caption{start, {116, 109, 38, 23}, "Start"}, Caption{end, {236, 109, 34, 23}, "End"},
    Caption{minimum, {116, 150, 38, 23}, "Min"}, Caption{maximum, {236, 150, 34, 23}, "Max"},
    Caption{divisions, {12, 159, 105, 23}, "Divide Beat into"}, Caption{strength, {221, 159, 62, 23}, "Strength"},
};
constexpr std::array focusOrder{selected, ok, part, cancel, allParts, percent, offset, start, end, linear,
    limit, minimum, maximum, starts, durations, divisions, strength};
constexpr std::uint32_t background = 0xffefefef;
constexpr Rect targetGroup{12, 5, 290, 92};
constexpr Rect changeGroup{12, 101, 290, 49};

NSRect nativeRect(Rect rect) { return NSMakeRect(rect.x, rect.y, rect.width, rect.height); }

std::string divisionCaption(int count) {
    auto caption = std::to_string(count);
    if (count == 1) caption += "   ♩";
    if (count == 2 || count == 3) caption += "   ♪";
    if (count == 4 || count == 6) caption += "   ♬";
    return caption;
}

std::optional<int> integer(std::string_view text) {
    if (text.starts_with('+')) {
        text.remove_prefix(1);
        if (text.starts_with('-')) return std::nullopt;
    }
    if (text.empty()) return std::nullopt;
    int value = 0;
    const auto* end = text.data() + text.size();
    const auto parsed = std::from_chars(text.data(), end, value);
    if (parsed.ec != std::errc{} || parsed.ptr != end) return std::nullopt;
    return value;
}

void paintGroup(sequence::Painter& painter, Rect frame, std::string_view title) {
    const auto width = std::ceil(painter.textWidth(title, sequence::Font::caption, 11)) + 4;
    const Rect caption{frame.x + 7, frame.y, width, 12};
    painter.outline({frame.x, frame.y + 6, frame.width, frame.height - 6}, 0xff9b9b9b);
    painter.fill(caption, background);
    painter.text(caption, title, sequence::Font::caption, 11, 0xff000000, sequence::TextAlignment::centre);
}

}

struct NoteBatchWindow::Impl {
    struct Number {
        int low = 0, high = 0;
        Rect frame;
        std::unique_ptr<PropertyNumberInput> input;
        std::array<ProducerClassicSpinButton*, 2> spin{};

        std::optional<int> value() const {
            if (auto raw = integer(input->text())) return std::clamp(*raw, low, high);
            return std::nullopt;
        }

        void set(int value, bool enabled) {
            const auto prefix = low < 0 && value >= 0 ? "+" : "";
            input->update(prefix + std::to_string(value), enabled, false);
        }
    };

    Impl(NoteBatchAction action, bool selection, const NoteBatchOptions& initial)
        : velocity(action == NoteBatchAction::velocity), hasSelection(selection),
          title(velocity ? "Edit Velocity" : "Quantize"), targetTitle(velocity ? "Edit Velocity Target" : "Quantize Target"),
          bounds{0, 0, 436, velocity ? 185.0f : 194.0f}, options(initial),
          surface([this](auto& painter) { paint(painter); }, {.unavailableMessage = "Batch note controls unavailable",
              .failureVariable = "PRODUCER_NOTE_BATCH_SURFACE_FAILURE", .surfaceName = "Batch note form",
              .stackBelowSubviews = true}) {
        if (options.target < NoteBatchTarget::selected || options.target > NoteBatchTarget::allParts
            || (!hasSelection && options.target == NoteBatchTarget::selected)) options.target = NoteBatchTarget::part;
        if (velocity) {
            options.limit = false;
            options.percent = true;
            addNumber(start, -1000, 1000, initial.start);
            addNumber(end, -1000, 1000, initial.end);
            addNumber(minimum, 1, 127, initial.minimum);
            addNumber(maximum, 1, 127, initial.maximum);
        } else {
            options.divisions = std::clamp(initial.divisions, 1, 24);
            addNumber(strength, 0, 100, initial.strength);
        }
        for (auto field : focusOrder) {
            if (visible(field) && faces[field].kind != Kind::number) addButton(field);
        }
        addClassicDialogLabel(root, {targetGroup.x + 7, targetGroup.y, 155, 12}, targetTitle);
        if (!velocity) addClassicDialogLabel(root, {changeGroup.x + 7, changeGroup.y, 65, 12}, "Change");
        for (std::size_t index = 0; index < captions.size(); ++index) {
            const auto& caption = captions[index];
            if (visible(caption.field)) labels[index] = addClassicDialogLabel(root, caption.frame, caption.text);
        }
        refresh();
    }

    ~Impl() { window.close(); [root release]; }

    bool visible(Field field) const {
        return faces[field].page == Page::common || (faces[field].page == Page::velocity) == velocity;
    }

    bool valid() const {
        if (!velocity) return numbers[strength].value().has_value();
        if (!options.limit) return numbers[start].value().has_value() && numbers[end].value().has_value();
        const auto low = numbers[minimum].value();
        const auto high = numbers[maximum].value();
        return low && high && *low <= *high;
    }

    bool enabled(Field field) const {
        switch (field) {
        case selected: return hasSelection;
        case ok: return valid();
        case start: case end: case percent: case linear: return !options.limit;
        case minimum: case maximum: return options.limit;
        default: return true;
        }
    }

    bool checked(Field field) const {
        switch (field) {
        case selected: return options.target == NoteBatchTarget::selected;
        case part: return options.target == NoteBatchTarget::part;
        case allParts: return options.target == NoteBatchTarget::allParts;
        case offset: return !options.limit;
        case limit: return options.limit;
        case percent: return options.percent;
        case linear: return !options.percent;
        case starts: return options.starts;
        case durations: return options.durations;
        default: return false;
        }
    }

    void addButton(Field field) {
        const auto& face = faces[field];
        ProducerClassicDialogButton* control = nil;
        switch (face.kind) {
        case Kind::radio: control = [ProducerClassicDialogRadio new]; break;
        case Kind::check: control = [ProducerClassicDialogCheckBox new]; break;
        case Kind::choice: {
            auto* choice = [ProducerClassicDialogChoice new];
            choice->selectedCaption = [this] { return divisionCaption(options.divisions); };
            choice->openOnMouseDown = [this] { openDivisions(true); };
            control = choice;
            break;
        }
        default: control = [ProducerClassicExactButton new]; break;
        }
        control.frame = nativeRect(face.frame);
        control.title = [NSString stringWithUTF8String:face.title];
        control.buttonType = NSButtonTypeMomentaryPushIn;
        control.focusRingType = NSFocusRingTypeNone;
        control.target = control;
        control.action = @selector(invoke:);
        control->activate = [this, field] { activate(field); };
        control->redraw = [this, field] { surface.invalidate(faces[field].frame); };
        buttons[field] = control;
        [root addSubview:control];
        [control release];
    }

    void addNumber(Field field, int low, int high, int value) {
        auto& number = numbers[field];
        const auto& face = faces[field];
        number.low = low;
        number.high = high;
        number.frame = {face.frame.x, face.frame.y, face.frame.width - 16, face.frame.height};
        PropertyNumberInput::Actions actions;
        actions.cancel = [this] { window.finish(0); };
        actions.tab = [this, field](bool backwards) { advance(field, backwards); };
        actions.returnPressed = [this] { accept(); };
        actions.change = [this](std::string) { refresh(); };
        actions.submit = [this, field](std::string, int delta) { step(field, delta); };
        actions.focusChanged = [this, field] { surface.invalidate(numbers[field].frame); };
        actions.submitOnTab = false;
        actions.handlesTabKey = true;
        number.input = std::make_unique<PropertyNumberInput>(face.title, 7, std::move(actions),
            low < 0 ? "0123456789+-" : "0123456789", 11.0f, sequence::Point{3, 0}, PropertyNumberInput::Selection::system, false);
        number.set(value, enabled(field));
        for (std::size_t index = 0; index < number.spin.size(); ++index) {
            auto* button = [ProducerClassicSpinButton new];
            const auto upper = index == 0;
            const auto middle = std::floor(face.frame.height / 2);
            const Rect frame{number.frame.right(), face.frame.y + (upper ? 0 : middle),
                16, upper ? middle : face.frame.height - middle};
            button.frame = nativeRect(frame);
            button.title = [[NSString stringWithUTF8String:upper ? "Increase " : "Decrease "]
                stringByAppendingString:[NSString stringWithUTF8String:face.title]];
            button.focusRingType = NSFocusRingTypeNone;
            button.target = button;
            button.action = @selector(invoke:);
            button->preservesMouseFocus = YES;
            button->activate = [this, field, upper] { step(field, upper ? 1 : -1); };
            button->redraw = [this, frame] { surface.invalidate(frame); };
            number.spin[index] = button;
            [root addSubview:button];
            [button release];
        }
    }

    bool attach(NSView* owner) {
        root.frame = owner.bounds;
        [owner addSubview:root];
        surface.attach(root, bounds);
        for (auto& number : numbers) if (number.input) number.input->attach(root, number.frame);
        monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return key(event); }];
        focus(static_cast<Field>(selected + static_cast<int>(options.target) - 1));
        return true;
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        popup.close();
        for (auto& number : numbers) {
            if (!number.input) continue;
            for (auto* spin : number.spin) [spin stopRepeating];
            number.input->detach();
        }
        surface.detach();
        [root removeFromSuperview];
    }

    void refresh() {
        for (const auto field : focusOrder) {
            if (!visible(field)) continue;
            const auto active = enabled(field);
            auto& number = numbers[field];
            if (number.input) {
                number.input->update(number.input->text(), active, true);
                for (auto* spin : number.spin) spin.enabled = active;
            } else {
                auto* button = buttons[field];
                button.enabled = active;
                if (faces[field].kind != Kind::radio && faces[field].kind != Kind::check) continue;
                const auto next = checked(field) ? NSControlStateValueOn : NSControlStateValueOff;
                if (button.state != next) {
                    button.state = next;
                    NSAccessibilityPostNotification(button, NSAccessibilityValueChangedNotification);
                }
            }
        }
        for (std::size_t index = 0; index < captions.size(); ++index)
            if (auto* label = labels[index]) label.enabled = enabled(captions[index].field);
        surface.invalidate(bounds);
    }

    void step(Field field, int delta) {
        auto& number = numbers[field];
        if (delta != 0) number.set(std::clamp(number.value().value_or(0) + delta, number.low, number.high), enabled(field));
        refresh();
    }

    void openDivisions(bool mouseDown = false) {
        if (popup.visible()) return;
        std::vector<ClassicPopupItem> items;
        items.reserve(24);
        for (int count = 1; count <= 24; ++count) items.push_back({count, divisionCaption(count), 12, true});
        ClassicPopupOptions config{faces[divisions].frame, 21, 88, options.divisions, 0xff2d91e8,
            "PRODUCER_COMBO_POPUP_SURFACE_FAILURE", ClassicPopupStyle::compactMenu};
        config.embedWhenFits = true;
        config.alignSelectionWithAnchor = true;
        config.clipAlignedMenuAtScreenBottom = true;
        config.accessibilityLabel = faces[divisions].title;
        config.openedOnMouseDown = mouseDown;
        if (popup.open(root, std::move(config), std::move(items), [this](int choice) {
            setExpanded(false);
            if (choice > 0) selectDivision(choice);
            focus(divisions);
        })) setExpanded(true);
    }

    void setExpanded(bool expanded) {
        [static_cast<ProducerClassicDialogChoice*>(buttons[divisions]) setChoiceExpanded:expanded];
        NSAccessibilityPostNotification(buttons[divisions], NSAccessibilityLayoutChangedNotification);
        surface.invalidate(faces[divisions].frame);
    }

    void selectDivision(int value) {
        options.divisions = std::clamp(value, 1, 24);
        NSAccessibilityPostNotification(buttons[divisions], NSAccessibilityValueChangedNotification);
        surface.invalidate(faces[divisions].frame);
    }

    void activate(Field field) {
        if (!enabled(field)) return;
        switch (field) {
        case selected: case part: case allParts:
            options.target = static_cast<NoteBatchTarget>(static_cast<int>(field - selected) + 1); break;
        case offset: case limit: options.limit = field == limit; break;
        case percent: case linear: options.percent = field == percent; break;
        case starts: options.starts = !options.starts; break;
        case durations: options.durations = !options.durations; break;
        case divisions: openDivisions(); return;
        case ok: accept(); return;
        case cancel: window.finish(0); return;
        default: return;
        }
        refresh();
    }

    void accept() {
        if (!valid()) return;
        if (velocity) {
            options.start = numbers[start].value().value_or(0);
            options.end = numbers[end].value().value_or(0);
            options.minimum = numbers[minimum].value().value_or(1);
            options.maximum = numbers[maximum].value().value_or(127);
        } else options.strength = *numbers[strength].value();
        window.finish(1);
    }

    void focus(Field field) {
        if (auto& number = numbers[field]; number.input) number.input->focus();
        else [root.window makeFirstResponder:buttons[field]];
    }

    void advance(Field field, bool backwards) {
        const auto first = std::ranges::find(focusOrder, field) - focusOrder.begin();
        auto next = static_cast<std::size_t>(first);
        if (next == focusOrder.size()) next = backwards ? 0 : focusOrder.size() - 1;
        do { next = (next + (backwards ? focusOrder.size() - 1 : 1)) % focusOrder.size(); }
        while (!visible(focusOrder[next]) || !enabled(focusOrder[next]));
        focus(focusOrder[next]);
    }

    NSEvent* key(NSEvent* event) {
        if (event.window != root.window || popup.visible()) return event;
        if (std::ranges::any_of(numbers, [](const auto& n) { return n.input && n.input->focused(); })) return event;
        const auto code = event.keyCode;
        const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift);
        const auto found = std::ranges::find(buttons, root.window.firstResponder);
        const auto field = found != buttons.end() && *found ? static_cast<Field>(found - buttons.begin()) : fieldCount;
        if (code == 48 && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) advance(field, modifiers != 0);
        else if (field == divisions && code == 125 && modifiers == NSEventModifierFlagOption) openDivisions();
        else if (modifiers != 0) return event;
        else if (code == 53) window.finish(0);
        else if (field == divisions && (code == 36 || code == 76 || code == 118)) openDivisions();
        else if (code == 36 || code == 76) activate(field == cancel ? cancel : ok);
        else if (field < fieldCount && code == 49) activate(field);
        else if (field == divisions && (code == 125 || code == 126)) selectDivision(options.divisions + (code == 125 ? 1 : -1));
        else return event;
        return nil;
    }

    void paintNumber(sequence::Painter& painter, Field field) const {
        const auto& number = numbers[field];
        paintPropertyNumberBevel(painter, number.frame, enabled(field), 0xffffffff);
        if (!enabled(field))
            painter.text({number.frame.x + 5, number.frame.y, number.frame.width - 5, number.frame.height},
                number.input->text(), sequence::Font::caption, 13, 0xff000000);
        for (std::size_t index = 0; index < number.spin.size(); ++index) {
            auto* spin = number.spin[index];
            const auto rect = spin.frame;
            paintPropertySpin(painter, {static_cast<float>(rect.origin.x), static_cast<float>(rect.origin.y),
                static_cast<float>(rect.size.width), static_cast<float>(rect.size.height)}, index == 0, spin.enabled, spin->pressed);
        }
    }

    void paint(sequence::Painter& painter) const {
        painter.fill(bounds, background);
        paintGroup(painter, targetGroup, targetTitle);
        if (!velocity) paintGroup(painter, changeGroup, "Change");
        for (const auto& label : captions) {
            if (!visible(label.field)) continue;
            auto frame = label.frame;
            frame.x += 3;
            frame.width -= 3;
            painter.text(frame, label.text, sequence::Font::caption, 15, enabled(label.field) ? 0xff000000 : 0xff808080,
                sequence::TextAlignment::left, 1, true);
        }
        for (const auto field : focusOrder) {
            if (!visible(field)) continue;
            const auto& face = faces[field];
            const auto* button = buttons[field];
            const auto first = root.window.firstResponder;
            const auto focused = button && first == button;
            const auto pressed = button && button->pressed;
            switch (face.kind) {
            case Kind::radio: paintPropertyRadioButton(painter, face.frame, face.title, 11,
                enabled(field), checked(field), pressed, focused); break;
            case Kind::number: paintNumber(painter, field); break;
            case Kind::check: paintPropertyCheck(painter, face.frame, face.title, 11,
                enabled(field), checked(field), pressed, focused); break;
            case Kind::choice: {
                const auto caption = divisionCaption(options.divisions);
                paintClassicCombo(painter, face.frame, {.caption = caption, .textHeight = 11,
                    .focused = focused, .popupOpen = popup.visible()});
                break;
            }
            case Kind::button: paintClassicButton(painter, face.frame, {face.title, 11, enabled(field), false,
                pressed, field == ok ? first != buttons[cancel] : focused, focused}); break;
            }
        }
    }

    const bool velocity, hasSelection;
    const char* const title;
    const char* const targetTitle;
    const Rect bounds;
    NoteBatchOptions options;
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    std::array<ProducerClassicDialogButton*, fieldCount> buttons{};
    std::array<Number, fieldCount> numbers;
    std::array<NSTextField*, captions.size()> labels{};
    id monitor = nil;
    ClassicChoicePopup popup;
    sequence::View surface;
    AppKitModalWindow window;
};

NoteBatchWindow::NoteBatchWindow(NoteBatchAction action, bool hasSelection, const NoteBatchOptions& initial)
    : impl_(std::make_unique<Impl>(action, hasSelection, initial)) {}

NoteBatchWindow::~NoteBatchWindow() = default;

sequence::Rect NoteBatchWindow::contentBounds() const { return impl_->bounds; }

bool NoteBatchWindow::show(void* owner, sequence::Rect screenContentBounds, Finished finished) {
    auto* dialog = impl_.get();
    return dialog->window.show(hostForClassicDialog(static_cast<NSView*>(owner)), dialog->title,
        static_cast<int>(dialog->bounds.width), static_cast<int>(dialog->bounds.height),
        [dialog](void* view) { return dialog->attach(static_cast<NSView*>(view)); }, [dialog] { dialog->detach(); },
        [dialog, finished = std::move(finished)](int result) {
            if (finished) finished(result == 1 ? std::optional{dialog->options} : std::nullopt);
        }, AppKitModalCaption::system, screenContentBounds);
}

bool NoteBatchWindow::active() const { return impl_->window.active(); }

bool NoteBatchWindow::snapshot(const char* path) const {
    return impl_->window.visible() && snapshotClassicDialogView(impl_->root, path);
}

bool NoteBatchWindow::snapshotDivisions(const char* path) const {
    return impl_->window.visible() && !impl_->velocity && impl_->popup.visible() && impl_->popup.writePNG(path);
}

}
