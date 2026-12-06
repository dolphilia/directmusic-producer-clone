#include "MetronomeOptionsWindow.h"

#include "AppKitModalWindow.h"
#include "ClassicButtonPaint.h"
#include "ClassicChoicePopup.h"
#include "ClassicComboPaint.h"
#include "ClassicDialogControls_mac.h"
#include "DrumKeyNames.h"
#include "PropertyFrame.h"
#include "PropertyNumberInput.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <utility>

@interface ProducerMetronomeRadioButton : ProducerClassicExactButton
@end

@implementation ProducerMetronomeRadioButton
- (NSString*)accessibilityRole { return NSAccessibilityRadioButtonRole; }
- (id)accessibilityValue { return @(self.state == NSControlStateValueOn); }
@end

@interface ProducerMetronomeNoteCombo : ProducerClassicDialogCombo {
@public
    BOOL expanded;
}
@end

@implementation ProducerMetronomeNoteCombo
- (BOOL)isAccessibilityExpanded { return expanded; }
@end

namespace desktop {
namespace {
using sequence::Rect;
constexpr auto title = "Metronome Options";
constexpr Rect bounds{0, 0, 366, 221};
constexpr std::size_t firstVelocity = 0, beatVelocity = 1, channel = 2, countIn = 3;
constexpr std::size_t firstNote = 4, beatNote = 5, recordOnly = 6, allPlayback = 7, ok = 8, cancel = 9;
constexpr std::array focusOrder{firstVelocity, firstNote, beatVelocity, beatNote, channel, countIn, recordOnly, allPlayback, ok, cancel};
constexpr std::array fieldNames{"Beat One Velocity", "Other Beats Velocity", "PChannel", "Count-In Bars"};
constexpr std::array controlNames{"Beat One Note value", "Other Beats Note value", "Record Only", "All Playback", "OK", "Cancel"};
constexpr std::array fieldFrames{Rect{31, 35, 60, 17}, Rect{31, 93, 60, 17}, Rect{23, 144, 60, 17}, Rect{115, 147, 45, 17}};
constexpr std::array controlFrames{Rect{122, 35, 173, 18}, Rect{122, 93, 173, 18}, Rect{180, 140, 110, 16},
    Rect{180, 156, 110, 16}, Rect{57, 187, 88, 24}, Rect{169, 187, 88, 24}};
constexpr std::array groupTitles{"Beat One", "Velocity", "Note value", "Other Beats", "Velocity", "Note value", "PChannel", "Count-In Bars"};
constexpr std::array groupFrames{Rect{13, 8, 300, 56}, Rect{21, 18, 77, 40}, Rect{113, 18, 192, 40},
    Rect{13, 66, 300, 56}, Rect{21, 76, 77, 40}, Rect{113, 76, 192, 40}, Rect{13, 129, 78, 38}, Rect{106, 129, 193, 45}};
constexpr std::array minimum{0, 0, 1, 0}, maximum{127, 127, 4096, 8};

Rect textFrame(Rect field) { return {field.x + 1, field.y + 1, field.width - 17, field.height - 2}; }

Rect spinFrame(Rect field, bool up) {
    const auto half = static_cast<int>(field.height - 2) / 2;
    return {field.right() - 16, field.y + 1 + (up ? 0 : half), 15, static_cast<float>(up ? half : field.height - 2 - half)};
}

std::string noteName(unsigned note) {
    constexpr std::array tones{"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    auto caption = std::string(tones[note % 12]) + " " + std::to_string(note / 12);
    if (const auto* drum = drumKeyName(static_cast<int>(note)); *drum) caption += " - " + std::string(drum);
    return caption;
}

std::optional<int> integer(const std::string& text) {
    int value = 0;
    const auto* end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, value);
    return result.ec == std::errc{} && result.ptr == end ? std::optional(value) : std::nullopt;
}
}

struct MetronomeOptionsWindow::Impl {
    struct NumberField {
        std::unique_ptr<PropertyNumberInput> input;
        std::array<ProducerClassicSpinButton*, 2> spin{};
    };

    explicit Impl(MetronomeOptions initial)
        : options(initial), notes{initial.sound.downbeat.note, initial.sound.beat.note},
          surface([this](auto& painter) { paint(painter); }, {.unavailableMessage = "Metronome Options unavailable",
              .failureVariable = "PRODUCER_TRANSPORT_NUMBER_SURFACE_FAILURE", .surfaceName = "Metronome Options",
              .stackBelowSubviews = true}) {
        const std::array initialNumbers{initial.sound.downbeat.velocity, initial.sound.beat.velocity,
            initial.sound.pchannel + 1, initial.bars};
        for (std::size_t index = 0; index < numbers.size(); ++index) {
            auto& field = numbers[index];
            PropertyNumberInput::Actions actions;
            actions.returnPressed = [this] { accept(); };
            actions.cancel = [this] { window.finish(0); };
            actions.tab = [this, index](bool backwards) { advance(index, backwards); };
            actions.spinsWithArrowKeys = false;
            actions.handlesTabKey = true;
            field.input = std::make_unique<PropertyNumberInput>(fieldNames[index], 6, std::move(actions),
                "0123456789", 10.5f, sequence::Point{1, 0}, PropertyNumberInput::Selection::blue);
            field.input->update(std::to_string(initialNumbers[index]), true, false);
            for (const auto up : {true, false}) {
                auto* spin = [ProducerClassicSpinButton new];
                spin.initialDelay = 0.45;
                spin.repeatInterval = 0.09;
                spin->preservesMouseFocus = YES;
                const auto caption = std::string(up ? "Increase " : "Decrease ") + fieldNames[index];
                add(spin, spinFrame(fieldFrames[index], up), caption.c_str(), [this, index, up] { step(index, up ? 1 : -1); });
                field.spin[up ? 0 : 1] = spin;
            }
        }
        for (std::size_t index = firstNote; index <= cancel; ++index) {
            ProducerClassicExactButton* control = nil;
            if (index <= beatNote) {
                auto* combo = [ProducerMetronomeNoteCombo new];
                combo->openOnMouseDown = [this, index] { openNotes(index, true); };
                combo->selectedCaption = [this, index] { return noteName(notes[index - firstNote]); };
                control = combo;
            } else if (index <= allPlayback) control = [ProducerMetronomeRadioButton new];
            else control = [ProducerClassicExactButton new];
            add(control, controlFrames[index - firstNote], controlNames[index - firstNote], [this, index] { activate(index); });
            controls[index - firstNote] = control;
        }
        chooseTiming(options.recordOnly);
    }

    ~Impl() {
        window.close();
        [root release];
    }

    void add(ProducerClassicExactButton* control, Rect frame, const char* text, std::function<void()> activate) {
        control.frame = NSMakeRect(frame.x, frame.y, frame.width, frame.height);
        control.title = [NSString stringWithUTF8String:text];
        control.buttonType = NSButtonTypeMomentaryPushIn;
        control.focusRingType = NSFocusRingTypeNone;
        control.target = control;
        control.action = @selector(invoke:);
        control->redraw = [this] { surface.invalidate(bounds); };
        control->activate = std::move(activate);
        [root addSubview:control];
        [control release];
    }

    bool attach(NSView* owner) {
        root.frame = owner.bounds;
        [owner addSubview:root];
        surface.attach(root, bounds);
        for (std::size_t index = 0; index < numbers.size(); ++index)
            numbers[index].input->attach(root, textFrame(fieldFrames[index]));
        monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return key(event); }];
        current = this;
        focus(firstVelocity);
        return true;
    }

    void detach() {
        if (current == this) current = nullptr;
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        popup.close();
        if (openNote) setExpanded(*openNote, false);
        for (auto& field : numbers) {
            for (auto* spin : field.spin) [spin stopRepeating];
            field.input->detach();
        }
        surface.detach();
        [root removeFromSuperview];
    }

    ProducerClassicExactButton* control(std::size_t index) const { return controls[index - firstNote]; }

    void focus(std::size_t index) {
        if (index < firstNote) numbers[index].input->focus();
        else [root.window makeFirstResponder:control(index)];
    }

    void advance(std::size_t index, bool backwards) {
        const auto found = std::ranges::find(focusOrder, index);
        const auto count = static_cast<std::ptrdiff_t>(focusOrder.size());
        const auto position = found == focusOrder.end() ? (backwards ? 0 : -1) : found - focusOrder.begin();
        focus(focusOrder[static_cast<std::size_t>((position + count + (backwards ? -1 : 1)) % count)]);
    }

    void chooseTiming(bool recording) {
        options.recordOnly = recording;
        for (const auto index : {recordOnly, allPlayback}) {
            auto* choice = control(index);
            choice.state = recording == (index == recordOnly) ? NSControlStateValueOn : NSControlStateValueOff;
            NSAccessibilityPostNotification(choice, NSAccessibilityValueChangedNotification);
        }
        surface.invalidate(bounds);
    }

    void chooseNote(std::size_t index, unsigned note) {
        notes[index - firstNote] = note;
        NSAccessibilityPostNotification(control(index), NSAccessibilityValueChangedNotification);
        surface.invalidate(controlFrames[index - firstNote]);
    }

    void setExpanded(std::size_t index, bool expanded) {
        auto* combo = static_cast<ProducerMetronomeNoteCombo*>(control(index));
        combo->expanded = expanded;
        if (expanded) openNote = index;
        else openNote.reset();
        NSAccessibilityPostNotification(combo, NSAccessibilityLayoutChangedNotification);
        surface.invalidate(controlFrames[index - firstNote]);
    }

    void openNotes(std::size_t index, bool mouseDown = false) {
        if (popup.visible()) return;
        std::vector<ClassicPopupItem> items;
        for (int note = 127; note >= 0; --note) items.push_back({note + 1, noteName(static_cast<unsigned>(note)), 11, true});
        const auto frame = controlFrames[index - firstNote];
        ClassicPopupOptions settings{frame, 12, static_cast<int>(frame.width), static_cast<int>(notes[index - firstNote]) + 1,
            0xff0066b8, "PRODUCER_COMBO_POPUP_SURFACE_FAILURE"};
        settings.style = ClassicPopupStyle::list;
        settings.maximumVisibleRows = 7;
        settings.alignSelectedAtTop = true;
        settings.showScrollbarArrows = false;
        settings.openedOnMouseDown = mouseDown;
        settings.accessibilityLabel = controlNames[index - firstNote];
        if (popup.open(root, settings, std::move(items), [this, index](int id) {
            setExpanded(index, false);
            if (id > 0) chooseNote(index, static_cast<unsigned>(id - 1));
            focus(index);
        })) setExpanded(index, true);
    }

    void activate(std::size_t index) {
        if (index <= beatNote) openNotes(index);
        else if (index <= allPlayback) chooseTiming(index == recordOnly);
        else if (index == ok) accept();
        else window.finish(0);
    }

    NSEvent* key(NSEvent* event) {
        if (event.window != root.window || popup.visible() || root.window.attachedSheet) return event;
        const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift);
        const auto code = event.keyCode;
        if (modifiers == NSEventModifierFlagCommand && code == 13) { window.finish(0); return nil; }
        if (std::ranges::any_of(numbers, [](const auto& field) { return field.input->focused(); })) return event;
        const auto found = std::ranges::find(controls, root.window.firstResponder);
        const auto index = firstNote + static_cast<std::size_t>(found - controls.begin());
        if (code == 48 && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) advance(index, modifiers != 0);
        else if (code == 125 && modifiers == NSEventModifierFlagOption && index <= beatNote) openNotes(index);
        else if (modifiers != 0) return event;
        else if (code == 53) window.finish(0);
        else if (index <= beatNote && (code == 36 || code == 76 || code == 118)) openNotes(index);
        else if (code == 36 || code == 76) {
            if (index == cancel) window.finish(0);
            else accept();
        } else if (code == 49 && found != controls.end()) activate(index);
        else if (code >= 123 && code <= 126 && index <= allPlayback) {
            if (index <= beatNote) {
                const auto delta = code == 124 || code == 125 ? -1 : 1;
                chooseNote(index, static_cast<unsigned>(std::clamp(static_cast<int>(notes[index - firstNote]) + delta, 0, 127)));
            } else {
                const auto other = index == recordOnly ? allPlayback : recordOnly;
                focus(other);
                chooseTiming(other == recordOnly);
            }
        } else return event;
        return nil;
    }

    void step(std::size_t index, int delta) {
        auto& input = *numbers[index].input;
        const auto value = integer(input.text()).value_or(0);
        input.update(std::to_string(std::clamp(value + delta, minimum[index], maximum[index])), true, false);
        surface.invalidate(fieldFrames[index]);
    }

    void accept() {
        if (root.window.attachedSheet) return;
        std::array<unsigned, 4> values{};
        for (std::size_t index = 0; index < numbers.size(); ++index) {
            const auto value = integer(numbers[index].input->text());
            if (!value || *value < minimum[index] || *value > maximum[index]) {
                const auto message = std::string(fieldNames[index]) + " must be between " + std::to_string(minimum[index])
                    + " and " + std::to_string(maximum[index]) + ".";
                window.showInformation(title, message.c_str(), [this, index] { focus(index); });
                return;
            }
            values[index] = static_cast<unsigned>(*value);
        }
        options.sound.downbeat = {notes[0], values[firstVelocity]};
        options.sound.beat = {notes[1], values[beatVelocity]};
        options.sound.pchannel = values[channel] - 1;
        options.bars = values[countIn];
        try {
            apply(options);
            window.finish(1);
        } catch (const std::exception& error) {
            window.showInformation(title, error.what(), {});
        }
    }

    void paint(sequence::Painter& painter) const {
        painter.fill(bounds, 0xffefefef);
        for (std::size_t index = 0; index < groupFrames.size(); ++index)
            paintPropertyFrame(painter, groupFrames[index], groupTitles[index]);
        for (std::size_t index = 0; index < numbers.size(); ++index) {
            const auto frame = fieldFrames[index];
            painter.fill({frame.x, frame.y, frame.width - 15, frame.height}, 0xffffffff);
            paintInsetTextFrame(painter, frame, true);
            for (const auto up : {true, false})
                paintPropertySpin(painter, spinFrame(frame, up), up, true, numbers[index].spin[up ? 0 : 1]->pressed != NO);
        }
        const auto focused = root.window.firstResponder;
        for (const auto index : {firstNote, beatNote})
            paintClassicCombo(painter, controlFrames[index - firstNote], {.caption = noteName(notes[index - firstNote]),
                .focused = focused == control(index), .popupOpen = openNote == index});
        for (const auto index : {recordOnly, allPlayback})
            paintPropertyRadioButton(painter, controlFrames[index - firstNote], controlNames[index - firstNote], 11,
                true, options.recordOnly == (index == recordOnly), control(index)->pressed != NO, focused == control(index));
        for (const auto index : {ok, cancel}) {
            auto* button = control(index);
            paintClassicButton(painter, controlFrames[index - firstNote], {controlNames[index - firstNote], 11, true, false,
                button->pressed != NO, index == cancel ? focused == button : focused != control(cancel), focused == button});
        }
    }

    static inline Impl* current = nullptr;
    MetronomeOptions options;
    std::array<unsigned, 2> notes;
    Apply apply;
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    std::array<NumberField, 4> numbers{};
    std::array<ProducerClassicExactButton*, 6> controls{};
    std::optional<std::size_t> openNote;
    id monitor = nil;
    ClassicChoicePopup popup;
    sequence::View surface;
    AppKitModalWindow window;
};

MetronomeOptionsWindow::MetronomeOptionsWindow(MetronomeOptions options) : impl_(std::make_unique<Impl>(options)) {}
MetronomeOptionsWindow::~MetronomeOptionsWindow() = default;

bool MetronomeOptionsWindow::show(void* owner, Apply apply) {
    auto* content = impl_.get();
    content->apply = std::move(apply);
    return content->window.show(owner, title, static_cast<int>(bounds.width), static_cast<int>(bounds.height),
        [content](void* anchor) { return content->attach(static_cast<NSView*>(anchor)); },
        [content] { content->detach(); }, [](int) {}, AppKitModalCaption::system);
}

bool MetronomeOptionsWindow::snapshotChoices(const char* path) {
    const auto* content = Impl::current;
    return content && content->window.visible() && content->popup.writePNG(path);
}

}
