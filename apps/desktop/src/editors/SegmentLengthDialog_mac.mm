#include "SegmentLengthDialog.h"

#include "../appearance/AppKitModalWindow.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/PropertyFrame.h"
#include "../appearance/PropertyNumberInput.h"
#include "../sequence/SequenceView.h"
#include <producer/formats/style.h>

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <utility>

@interface ProducerLengthModeButton : ProducerClassicExactButton
@end

@implementation ProducerLengthModeButton
- (NSString*)accessibilityRole { return NSAccessibilityRadioButtonRole; }
- (id)accessibilityValue { return @(self.state == NSControlStateValueOn); }
@end

namespace desktop {
namespace dm = producer::formats::directmusic;
namespace {
using sequence::Rect;
constexpr std::size_t measures = 0, minutes = 1, seconds = 2, milliseconds = 3, extension = 4;
constexpr std::size_t numberMode = 5, clockMode = 6, pickup = 7, ok = 8, cancel = 9;
constexpr std::array focusOrder{numberMode, measures, clockMode, minutes, seconds, milliseconds, extension, pickup, ok, cancel};
constexpr std::array names{"Measures", "Minute", "Second", "Millisecond", "Extension bars"};
constexpr std::array buttonNames{"Number Measures", "Clocktime", "Display pick-up bar", "OK", "Cancel"};
constexpr std::array<std::int64_t, 3> clockUnits{60000, 1000, 1};
constexpr std::int64_t maximumClock = 59'999'999;
constexpr auto mixedBars = "---";

std::vector<dm::PatternExtraBars> collectExtraBars(const producer::formats::Chunk& segment, const dm::SegmentView& view) {
    std::vector<dm::PatternExtraBars> result;
    for (const auto& part : dm::inspectSequenceParts(segment, view))
        result.push_back({part.extensionBars, part.pickupBars != 0});
    for (const auto& track : view.tracks) {
        if (track.classId != dm::patternTrackClass) continue;
        for (const auto& part : dm::inspectStyle(dm::patternTrackAt(segment, track.index)).parts)
            result.push_back(part.extraBars);
    }
    return result;
}

std::string commonExtension(const std::vector<dm::PatternExtraBars>& parts) {
    std::uint32_t bars = 0;
    for (const auto& part : parts) {
        if (!part.extension) continue;
        if (bars && bars != part.extension) return mixedBars;
        bars = part.extension;
    }
    return std::to_string(bars);
}

NSRect nativeRect(Rect frame) { return NSMakeRect(frame.x, frame.y, frame.width, frame.height); }

std::int64_t parseNumber(const std::string& text) {
    std::int64_t value = 0;
    const auto parsed = std::from_chars(text.data(), text.data() + text.size(), value);
    return parsed.ec == std::errc{} ? value : 0;
}
}

struct SegmentLengthDialog::Impl {
    struct NumberField {
        Rect frame{};
        std::string draft;
        std::unique_ptr<PropertyNumberInput> input;
        ProducerClassicSpinButton* up = nil;
        ProducerClassicSpinButton* down = nil;
        bool enabled = true;
    };

    Impl(const dm::SegmentView& view, const std::vector<dm::PatternExtraBars>& parts, std::optional<PartLength> part)
        : title(!part ? "Segment Length" : part->measures ? "Set Part Length" : "Set Extra Bar Length"),
          partOnly(part.has_value()), patternMeasures(part ? part->measures : 0), model(view),
          clockLimit(std::max(maximumClock, static_cast<std::int64_t>(model.initial().milliseconds.value_or(0)))),
          bounds{0, 0, partOnly ? 252.f : 506.f, patternMeasures ? 98.f : partOnly ? 75.f : 202.f},
          initialExtension(part ? std::to_string(part->extensionBars) : commonExtension(parts)),
          initialPickup(part ? part->pickup : std::ranges::any_of(parts, &dm::PatternExtraBars::pickup)),
          clock(!part && model.initial().milliseconds.has_value()), showPickup(initialPickup),
          surface([this](auto& painter) { paint(painter); }, {.unavailableMessage = "Length controls unavailable",
              .failureVariable = "PRODUCER_SEGMENT_LENGTH_SURFACE_FAILURE", .surfaceName = "Segment length controls",
              .stackBelowSubviews = true}) {
        const auto& initial = model.initial();
        fields[measures].draft = std::to_string(patternMeasures ? patternMeasures : clock ? std::min(999u, initial.measures) : initial.measures);
        fields[extension].draft = initialExtension;
        showClock(static_cast<std::int64_t>(initial.milliseconds.value_or(0)));
        if (clock) {
            try { showMeasureDuration(model.preview({static_cast<std::uint32_t>(number(measures)), {}}).milliseconds); }
            catch (const std::runtime_error&) {} // An imported Clocktime length can fit when its last full bar cannot.
        }
        layout();
        validate(true);
    }

    ~Impl() {
        window.close();
        [root release];
    }

    void layout() {
        const int offset = patternMeasures ? 23 : 0;
        for (std::size_t index = 0; index < fields.size(); ++index) {
            if (partOnly && index != extension && !(patternMeasures && index == measures)) continue;
            if (index == extension) {
                setupField(index, 104, partOnly ? 13 + offset : 151, 61,
                    {9, partOnly ? 10.f + offset : 148.f, 95, 22});
            } else if (partOnly) setupField(index, 104, 13, 61, {9, 10, 95, 22});
            else {
                const int x = index == measures ? 150 : 106 + static_cast<int>(index - 1) * 79;
                const int y = index == measures ? 39 : 97;
                setupField(index, x, y, 69, {static_cast<float>(x), static_cast<float>(y - 19), 79, 17});
            }
        }
        if (!partOnly) {
            addButton(numberMode, {8, 34, 136, 24}, [this] { chooseMode(false); });
            addButton(clockMode, {8, 93, 98, 24}, [this] { chooseMode(true); });
        }
        addButton(pickup, partOnly ? Rect{8, 38.f + offset, 166, 24} : Rect{8, 172, 180, 24}, [this] {
            showPickup = !showPickup;
            updateButton(pickup, showPickup);
            validate();
        });
        addButton(ok, partOnly ? Rect{173, 7, 69, 21} : Rect{405, 7, 88, 21}, [this] { confirm(); });
        addButton(cancel, partOnly ? Rect{173, 34, 69, 21} : Rect{405, 34, 88, 21}, [this] { window.finish(0); });
        if (!partOnly) {
            updateButton(numberMode, !clock);
            updateButton(clockMode, clock);
            readouts[0] = addClassicDialogLabel(root, {226, 39, 145, 18}, "");
            readouts[1] = addClassicDialogLabel(root, {338, 97, 149, 18}, "");
            readouts[2] = addClassicDialogLabel(root, {183, 148, 311, 43}, "");
        }
        updateButton(pickup, showPickup);
    }

    void setupField(std::size_t index, int x, int y, int width, Rect label) {
        auto& field = fields[index];
        field.frame = {static_cast<float>(x), static_cast<float>(y), static_cast<float>(width - 16), 16};
        labelFrames[index] = label;
        const auto caption = index == extension ? "Extension bars:" : names[index];
        addClassicDialogLabel(root, label, caption);
        const std::array digits{patternMeasures ? 5 : 3, 3, 2, 3, 12};
        PropertyNumberInput::Actions actions;
        actions.change = [this, index](std::string text) {
            if (updateDraft(index, std::move(text))) validate();
        };
        actions.blur = [this, index](std::string text) {
            if (detaching || !fields[index].enabled) return;
            if (updateDraft(index, std::move(text))) finishNumberEdit(index);
            else syncField(index);
        };
        actions.submit = [this, index](std::string text, int delta) {
            updateDraft(index, std::move(text));
            if (delta) step(index, delta);
        };
        actions.tab = [this, index](bool backwards) { advance(index, backwards); };
        actions.returnPressed = [this] { confirm(); };
        actions.cancel = [this] { window.finish(0); };
        actions.focusChanged = [this] { surface.invalidate(bounds); };
        actions.handlesTabKey = true;
        field.input = std::make_unique<PropertyNumberInput>(names[index], digits[index], std::move(actions),
            index == extension ? "-0123456789" : "0123456789", 10.0f, sequence::Point{2, -1.5f},
            PropertyNumberInput::Selection::blue, false);
        syncField(index);
        const auto addSpin = [&](int delta) {
            auto* button = [ProducerClassicSpinButton new];
            const auto title = std::string(delta > 0 ? "Increase " : "Decrease ") + names[index];
            const Rect frame{field.frame.right(), field.frame.y + (delta > 0 ? 0 : 8), 16, 8};
            configure(button, frame, title.c_str(), [this, index, delta] { step(index, delta); });
            button->preservesMouseFocus = YES;
            return button;
        };
        field.up = addSpin(1);
        field.down = addSpin(-1);
    }

    void configure(ProducerClassicDialogButton* button, Rect frame, const char* caption, std::function<void()> activate) {
        button.frame = nativeRect(frame);
        button.title = [NSString stringWithUTF8String:caption];
        button.buttonType = NSButtonTypeMomentaryPushIn;
        button.focusRingType = NSFocusRingTypeNone;
        button.target = button;
        button.action = @selector(invoke:);
        button->redraw = [this] { surface.invalidate(bounds); };
        button->activate = std::move(activate);
        [root addSubview:button];
        [button release];
    }

    void addButton(std::size_t index, Rect frame, std::function<void()> activate) {
        ProducerClassicDialogButton* button = index < pickup ? [ProducerLengthModeButton new]
            : index == pickup ? [ProducerClassicDialogCheckBox new] : [ProducerClassicExactButton new];
        buttons[index - numberMode] = button;
        buttonFrames[index - numberMode] = frame;
        configure(button, frame, buttonNames[index - numberMode], std::move(activate));
    }

    ProducerClassicDialogButton* button(std::size_t index) const { return buttons[index - numberMode]; }

    void updateButton(std::size_t index, bool on) {
        auto* control = button(index);
        control.state = on ? NSControlStateValueOn : NSControlStateValueOff;
        NSAccessibilityPostNotification(control, NSAccessibilityValueChangedNotification);
    }

    bool attach(NSView* owner) {
        root.frame = owner.bounds;
        [owner addSubview:root];
        surface.attach(root, bounds);
        for (auto& field : fields) {
            if (field.input) field.input->attach(root, field.frame);
        }
        monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return key(event); }];
        current = this;
        focus(partOnly && !patternMeasures ? extension : clock ? minutes : measures);
        return true;
    }

    void detach() {
        if (current == this) current = nullptr;
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        detaching = true;
        for (auto& field : fields) {
            if (!field.input) continue;
            [field.up stopRepeating];
            [field.down stopRepeating];
            field.input->detach();
        }
        detaching = false;
        surface.detach();
        [root removeFromSuperview];
    }

    void chooseMode(bool useClock) {
        clock = useClock;
        updateButton(numberMode, !clock);
        updateButton(clockMode, clock);
        validate();
    }

    bool canFocus(std::size_t index) const {
        return index < numberMode ? fields[index].input != nullptr && fields[index].enabled
            : button(index) != nil && button(index).enabled;
    }

    void focus(std::size_t index) {
        if (index < numberMode) fields[index].input->focus();
        else [root.window makeFirstResponder:button(index)];
    }

    void advance(std::size_t index, bool backwards) {
        const auto found = std::ranges::find(focusOrder, index);
        const auto count = static_cast<std::ptrdiff_t>(focusOrder.size());
        auto position = found == focusOrder.end() ? (backwards ? 0 : -1) : found - focusOrder.begin();
        do { position = (position + count + (backwards ? -1 : 1)) % count; }
        while (!canFocus(focusOrder[static_cast<std::size_t>(position)]));
        focus(focusOrder[static_cast<std::size_t>(position)]);
    }

    NSEvent* key(NSEvent* event) {
        if (event.window != root.window) return event;
        const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift);
        const auto code = event.keyCode;
        if (modifiers == NSEventModifierFlagCommand && code == 13) { window.finish(0); return nil; }
        if (std::ranges::any_of(fields, [](const auto& field) { return field.input && field.input->focused(); })) return event;
        const auto found = std::ranges::find(buttons, root.window.firstResponder);
        const auto current = numberMode + static_cast<std::size_t>(found - buttons.begin());
        if (code == 48 && (modifiers == 0 || modifiers == NSEventModifierFlagShift))
            advance(current, modifiers == NSEventModifierFlagShift);
        else if (modifiers != 0) return event;
        else if (code == 53) window.finish(0);
        else if (code == 36 || code == 76) {
            if (current == cancel) window.finish(0);
            else confirm();
        } else if (code == 49 && found != buttons.end()) [*found invoke:*found];
        else return event;
        return nil;
    }

    static bool clockField(std::size_t index) { return index > measures && index < extension; }

    bool updateDraft(std::size_t index, std::string text) {
        if (index != extension && text.find_first_not_of("0123456789") != std::string::npos) return false;
        if (index == extension && text.find_first_not_of("-0123456789") != std::string::npos) return false;
        fields[index].draft = std::move(text);
        return true;
    }

    void syncField(std::size_t index) {
        auto& field = fields[index];
        if (field.input) field.input->update(field.draft, field.enabled, false);
    }

    void setValue(std::size_t index, std::int64_t value) {
        auto& field = fields[index];
        const auto text = std::to_string(value);
        if (field.draft == text) return;
        field.draft = text;
        syncField(index);
    }

    std::int64_t maximum(std::size_t index) const {
        return std::array<std::int64_t, 5>{999, clockLimit / clockUnits[0], 99, 999, dm::maxSequenceExtensionBars}[index];
    }

    std::int64_t number(std::size_t index) const {
        const auto entered = parseNumber(fields[index].draft);
        if (index == measures) {
            if (patternMeasures) return std::clamp<std::int64_t>(entered, 1, UINT16_MAX);
            if (!model.initial().milliseconds && entered == model.initial().measures) return entered;
        }
        return std::clamp<std::int64_t>(entered, index == measures ? 1 : 0, maximum(index));
    }

    bool hasClockFields() const {
        return std::all_of(fields.begin() + minutes, fields.begin() + extension,
            [](const auto& field) { return !field.draft.empty(); });
    }

    std::int64_t clockMilliseconds() const {
        return std::min(number(minutes) * clockUnits[0] + number(seconds) * clockUnits[1] + number(milliseconds), clockLimit);
    }

    void showClock(std::int64_t value) {
        setValue(minutes, value / clockUnits[0]);
        setValue(seconds, value / clockUnits[1] % 60);
        setValue(milliseconds, value % clockUnits[1]);
    }

    void showMeasureDuration(std::optional<std::uint64_t> value) {
        clockPreview = value ? "( " + formatSegmentClock(*value) + " )" : std::string{};
    }

    void finishNumberEdit(std::size_t index) {
        const auto& draft = fields[index].draft;
        if (draft.empty() && index != extension) return;
        if (draft == mixedBars && index == extension) return;
        if (clockField(index) && hasClockFields()) showClock(clockMilliseconds());
        else setValue(index, number(index));
        validate();
    }

    void step(std::size_t index, int delta) {
        if (!fields[index].input->focused()) fields[index].input->focus();
        const auto value = number(index);
        const auto limit = maximum(index);
        if (clockField(index))
            showClock(std::clamp<std::int64_t>(clockMilliseconds() + delta * clockUnits[index - 1], 0, clockLimit));
        else if (index == extension) setValue(index, (value + delta + limit + 1) % (limit + 1));
        else if (value <= limit || delta < 0) setValue(index, std::clamp<std::int64_t>(value + delta, 1, limit));
        fields[index].input->selectAll();
        validate();
    }

    void setEnabled(std::size_t index, bool enabled) {
        auto& field = fields[index];
        if (field.enabled == enabled) return;
        field.enabled = enabled;
        field.up.enabled = field.down.enabled = enabled;
        syncField(index);
    }

    std::optional<Choice> evaluate(bool opening) {
        Choice value = partOnly ? model.initial() : Choice{};
        const auto& extensionText = fields[extension].draft;
        if (extensionText != initialExtension && extensionText != mixedBars)
            value.extensionBars = static_cast<std::uint32_t>(number(extension));
        if (showPickup != initialPickup) value.displayPickupBar = showPickup;
        if (partOnly) {
            if (patternMeasures) {
                const auto count = parseNumber(fields[measures].draft);
                if (count < 1 || count > UINT16_MAX) return {};
                value.measures = static_cast<std::uint32_t>(count);
                value.milliseconds.reset();
            }
            return value;
        }
        for (std::size_t index = 0; index < extension; ++index) setEnabled(index, index == measures ? !clock : clock);
        try {
            value.measures = static_cast<std::uint32_t>(number(measures));
            if (clock) {
                if (!hasClockFields()) throw std::runtime_error("Enter a time value in each field");
                value.milliseconds = static_cast<std::uint64_t>(clockMilliseconds());
            } else if (fields[measures].draft.empty()) throw std::runtime_error("Enter a number of measures");
            const auto preview = model.preview(value);
            if (clock || opening) measurePreview = "( " + std::to_string(preview.measures)
                + (preview.measures == 1 ? " Measure )" : " Measures )");
            if (!clock) {
                if (number(measures) == parseNumber(fields[measures].draft)) showMeasureDuration(preview.milliseconds);
                if (opening) showClock(static_cast<std::int64_t>(std::min<std::uint64_t>(preview.milliseconds.value_or(0), clockLimit)));
            }
            validation.clear();
            return value;
        } catch (const std::exception& error) {
            if (!clock) showMeasureDuration(std::nullopt);
            if (clock || opening) measurePreview.clear();
            validation = error.what();
            return {};
        }
    }

    std::optional<Choice> validate(bool opening = false) {
        const auto result = evaluate(opening);
        button(ok).enabled = result.has_value();
        if (!partOnly) {
            readouts[0].stringValue = [NSString stringWithUTF8String:clockPreview.c_str()];
            readouts[1].stringValue = [NSString stringWithUTF8String:measurePreview.c_str()];
            readouts[2].stringValue = [NSString stringWithUTF8String:validation.c_str()];
        }
        surface.invalidate(bounds);
        return result;
    }

    void confirm() {
        for (auto& field : fields) {
            if (field.input && field.input->focused()) field.input->commit();
        }
        accepted = validate();
        if (accepted) window.finish(1);
    }

    void paint(sequence::Painter& painter) const {
        const auto label = [&](Rect frame, std::string_view text, std::uint32_t colour = 0xff000000) {
            painter.text({frame.x + 5, frame.y + 1, frame.width - 10, frame.height - 2}, text, sequence::Font::caption,
                11, colour, sequence::TextAlignment::left, 1, true);
        };
        painter.fill(bounds, 0xffefefef);
        for (std::size_t index = 0; index < fields.size(); ++index) {
            const auto& field = fields[index];
            if (!field.input) continue;
            label(labelFrames[index], index == extension ? "Extension bars:" : names[index]);
            paintPropertyNumberBevel(painter, field.frame, field.enabled);
            if (!field.enabled) painter.text({field.frame.x + 3, field.frame.y, field.frame.width - 3, field.frame.height},
                field.draft, sequence::Font::caption, 11, 0xff000000);
            paintPropertySpin(painter, {field.frame.right(), field.frame.y, 16, 8}, true, field.enabled, field.up->pressed != NO);
            paintPropertySpin(painter, {field.frame.right(), field.frame.y + 8, 16, 8}, false, field.enabled, field.down->pressed != NO);
        }
        const auto focused = root.window.firstResponder;
        if (!partOnly) {
            label({226, 39, 145, 18}, clockPreview);
            label({338, 97, 149, 18}, measurePreview);
            label({183, 148, 311, 43}, validation, 0xff861d14);
            for (const auto index : {numberMode, clockMode}) {
                const auto frame = buttonFrames[index - numberMode];
                const auto* control = button(index);
                paintPropertyRadioIndicator(painter, {frame.x + 5, frame.y + (frame.height - 11) / 2, 11, 11},
                    true, clock == (index == clockMode), control->pressed != NO);
                const auto x = frame.x + 21;
                constexpr auto ink = 0xff000000;
                const auto width = painter.text({x, frame.y, frame.width - 21, frame.height}, buttonNames[index - numberMode],
                    sequence::Font::caption, 11, ink);
                if (focused != control || width <= 0) continue;
                const auto top = frame.y + 3;
                const auto bottom = frame.bottom() - 4;
                const auto right = std::min(frame.right(), x + std::ceil(width)) - 1;
                for (auto column = x; column <= right; column += 2) {
                    painter.fill({column, top, 1, 1}, ink);
                    painter.fill({column, bottom, 1, 1}, ink);
                }
                for (auto row = top + 2; row < bottom; row += 2) {
                    painter.fill({x, row, 1, 1}, ink);
                    painter.fill({right, row, 1, 1}, ink);
                }
            }
        }
        paintPropertyCheck(painter, buttonFrames[pickup - numberMode], buttonNames[pickup - numberMode], 11,
            true, showPickup, button(pickup)->pressed != NO, focused == button(pickup));
        for (const auto index : {ok, cancel}) {
            auto* control = button(index);
            paintClassicButton(painter, buttonFrames[index - numberMode], {buttonNames[index - numberMode], 11, control.enabled != NO,
                false, control->pressed != NO, index == cancel ? focused == control : focused != button(cancel), focused == control});
        }
    }

    static inline Impl* current = nullptr;
    const char* const title;
    const bool partOnly;
    const unsigned patternMeasures;
    dm::SegmentLengthModel model;
    const std::int64_t clockLimit;
    const Rect bounds;
    const std::string initialExtension;
    const bool initialPickup;
    bool clock, showPickup, detaching = false;
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    std::array<NumberField, 5> fields{};
    std::array<Rect, 5> labelFrames{}, buttonFrames{};
    std::array<ProducerClassicDialogButton*, 5> buttons{};
    std::array<NSTextField*, 3> readouts{};
    std::string clockPreview, measurePreview, validation;
    std::optional<Choice> accepted;
    id monitor = nil;
    sequence::View surface;
    AppKitModalWindow window;
};

SegmentLengthDialog::SegmentLengthDialog(const producer::formats::Chunk& segment, std::optional<PartLength> part) {
    const auto view = dm::inspectSegment(segment);
    impl_ = std::make_unique<Impl>(view, part ? std::vector<dm::PatternExtraBars>{} : collectExtraBars(segment, view), part);
}

SegmentLengthDialog::~SegmentLengthDialog() = default;

bool SegmentLengthDialog::show(void* owner, Finish finished) {
    auto* content = impl_.get();
    return content->window.show(owner, content->title, static_cast<int>(content->bounds.width), static_cast<int>(content->bounds.height),
        [content](void* anchor) { return content->attach(static_cast<NSView*>(anchor)); },
        [content] { content->detach(); }, [content, finished = std::move(finished)](int result) {
            finished(result == 1 ? content->accepted : std::nullopt);
        }, AppKitModalCaption::system);
}

bool SegmentLengthDialog::snapshotCurrent(const char* path) {
    const auto* content = Impl::current;
    return content && content->window.visible() && snapshotClassicDialogView(content->root.superview, path);
}

}
