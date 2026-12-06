#include "ScriptRoutineWindow.h"

#include "../appearance/AppKitModalWindow.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicChoicePopup.h"
#include "../appearance/ClassicComboPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/PropertyFrame.h"
#include "../appearance/PropertyNumberInput.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

namespace desktop {
namespace {
using sequence::Rect;
enum Control : std::size_t {
    script, routine, quick, prepared, atTime, savedTiming,
    startMeasure, startBeat, startTick, belongsMeasure, belongsBeat, confirm, cancel, controlCount
};
struct ControlFace {
    Rect frame;
    const char* title;
};
constexpr Rect bounds{0, 0, 537, 352};
constexpr Rect timingFrame{58, 124, 419, 43};
constexpr std::array<ControlFace, controlCount> controls{{
    {{153, 64, 324, 24}, "Script"}, {{153, 96, 324, 24}, "Routine"},
    {{60, 137, 122, 24}, "Quick response"}, {{182, 137, 151, 24}, "Before Time Stamp"},
    {{333, 137, 137, 24}, "At Time Stamp"}, {{60, 163, 200, 24}, "Keep Saved Timing"},
    {{159, 219, 81, 24}, "Start Time Measure"}, {{251, 219, 81, 24}, "Start Time Beat"},
    {{343, 219, 81, 24}, "Start Time Tick"}, {{159, 248, 81, 24}, "Belongs To Measure"},
    {{251, 248, 81, 24}, "Belongs To Beat"}, {{208, 306, 43, 28}, "OK"}, {{267, 306, 61, 28}, "Cancel"},
}};
constexpr std::array<ControlFace, 7> labels{{
    {{58, 64, 92, 24}, "Script"}, {{58, 96, 92, 24}, "Routine"},
    {{58, 219, 92, 24}, "Start Time"}, {{58, 248, 92, 24}, "Belongs To"},
    {{159, 195, 60, 22}, "Measure"}, {{251, 195, 60, 22}, "Beat"}, {{343, 195, 60, 22}, "Tick"},
}};

bool isChoice(Control control) { return control == script || control == routine; }
bool isTiming(Control control) { return control >= quick && control <= savedTiming; }
bool isPosition(Control control) { return control >= startMeasure && control <= belongsBeat; }

NSRect nativeRect(Rect bounds) { return NSMakeRect(bounds.x, bounds.y, bounds.width, bounds.height); }
}

struct ScriptRoutineWindow::Impl {
    Impl(Options configuration, const Translate& translate)
        : options(std::move(configuration)), values(options.initial),
          title(translate("Script Routine Properties")), timingCaption(translate("Timing")),
          surface([this](auto& painter) { paint(painter); }, {
              .unavailableMessage = "Script Routine Properties unavailable",
              .failureVariable = "PRODUCER_SCRIPT_ROUTINE_SURFACE_FAILURE", .surfaceName = "Script Routine Properties",
              .stackBelowSubviews = true}) {
        if (options.showNone) scriptItems.push_back({noneId, "<None>", 12, true});
        for (std::size_t index = 0; index < options.scripts.size(); ++index) {
            const auto& label = options.scripts[index].label;
            scriptItems.push_back({firstScriptId + static_cast<int>(index), label, classicDialogCaptionHeight(label, 12, 11), true});
        }
        for (std::size_t index = 0; index < labels.size(); ++index) {
            labelText[index] = translate(labels[index].title);
            addClassicDialogLabel(root, labels[index].frame, labelText[index].c_str());
        }
        for (std::size_t index = 0; index < controls.size(); ++index) {
            const auto id = static_cast<Control>(index);
            if (isPosition(id)) {
                addNumber(id);
                continue;
            }
            if (id == savedTiming && options.initial.delivery != savedTiming - quick) continue;
            addButton(id, translate(controls[id].title));
        }
        updateRoutines();
        const auto saved = std::ranges::find(routineItems, values.routine, &ClassicPopupItem::caption);
        selectedRoutine = saved == routineItems.end() ? 0 : saved->id;
        refresh();
    }

    ~Impl() {
        window.close();
        [root release];
    }

    void addNumber(Control id) {
        PropertyNumberInput::Actions actions;
        actions.cancel = [this] { window.finish(0); };
        actions.tab = [this, id](bool backwards) { advance(id, backwards); };
        actions.submitOnTab = false;
        actions.spinsWithArrowKeys = false;
        actions.handlesTabKey = true;
        actions.focusChanged = [this, id] { surface.invalidate(controls[id].frame); };
        auto& number = numbers[id - startMeasure];
        number = std::make_unique<PropertyNumberInput>(controls[id].title, 11, std::move(actions),
            "0123456789-", 13, sequence::Point{1, 0}, PropertyNumberInput::Selection::light);
        number->setDrawsUnfocusedText(false);
        number->update(values.positions[id - startMeasure], true, false);
    }

    void addButton(Control id, const std::string& titleText) {
        ProducerClassicDialogButton* button;
        if (isChoice(id)) {
            auto* combo = [ProducerClassicDialogChoice new];
            combo->selectedCaption = [this, id] { return caption(id); };
            combo->openOnMouseDown = [this, id] { openChoices(id, true); };
            button = combo;
        } else if (isTiming(id)) button = [ProducerClassicDialogRadio new];
        else button = [ProducerClassicExactButton new];
        button.frame = nativeRect(controls[id].frame);
        button.title = [NSString stringWithUTF8String:titleText.c_str()];
        button.buttonType = NSButtonTypeMomentaryPushIn;
        button.focusRingType = NSFocusRingTypeNone;
        button.target = button;
        button.action = @selector(invoke:);
        button->redraw = [this, id] { surface.invalidate(controls[id].frame); };
        button->activate = [this, id] { activate(id); };
        buttonText[id] = titleText;
        buttons[id] = button;
        [root addSubview:button];
        [button release];
    }

    bool attach(NSView* owner) {
        root.frame = owner.bounds;
        [owner addSubview:root];
        surface.attach(root, bounds);
        for (std::size_t index = 0; index < numbers.size(); ++index) {
            const auto frame = controls[startMeasure + index].frame;
            numbers[index]->attach(root, {frame.x + 1, frame.y + 1, frame.width - 2, frame.height - 2});
        }
        monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return key(event); }];
        focus(script);
        return true;
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        popup.close();
        for (auto& number : numbers) number->detach();
        surface.detach();
        [root removeFromSuperview];
    }

    void updateRoutines() {
        routineItems.clear();
        if (values.scriptId >= firstScriptId) {
            const auto& source = options.scripts.at(static_cast<std::size_t>(values.scriptId - firstScriptId));
            for (std::size_t index = 0; index < source.routines.size(); ++index) {
                const auto& name = source.routines[index];
                routineItems.push_back({static_cast<int>(index + 1), name, classicDialogCaptionHeight(name, 12, 11), true});
            }
        } else if (!options.showNone && values.scriptId == options.initial.scriptId) {
            const auto& name = options.initial.routine;
            routineItems.push_back({1, name, classicDialogCaptionHeight(name, 12, 11), true});
        }
    }

    std::string caption(Control id) const {
        if (id == routine) return values.routine;
        const auto found = std::ranges::find(scriptItems, values.scriptId, &ClassicPopupItem::id);
        return found == scriptItems.end() ? std::string{} : found->caption;
    }

    bool canConfirm() const {
        const bool atInitialSource = values.scriptId == options.initial.scriptId;
        const bool keepsRoutine = atInitialSource && !options.initial.routine.empty() && values.routine == options.initial.routine;
        return options.editable && ((atInitialSource && options.allowUnassigned)
            || (values.scriptId >= firstScriptId && (selectedRoutine > 0 || keepsRoutine)));
    }

    void refresh() {
        buttons[routine].enabled = !routineItems.empty();
        buttons[confirm].enabled = canConfirm();
        for (auto id = quick; id <= savedTiming; id = static_cast<Control>(id + 1)) {
            auto* button = buttons[id];
            const auto state = static_cast<int>(id - quick) == values.delivery ? NSControlStateValueOn : NSControlStateValueOff;
            if (button && button.state != state) {
                button.state = state;
                NSAccessibilityPostNotification(button, NSAccessibilityValueChangedNotification);
            }
        }
        surface.invalidate(bounds);
    }

    void setExpanded(Control id, bool expanded) {
        [static_cast<ProducerClassicDialogChoice*>(buttons[id]) setChoiceExpanded:expanded];
        openChoice = expanded ? std::optional(id) : std::nullopt;
        NSAccessibilityPostNotification(buttons[id], NSAccessibilityLayoutChangedNotification);
        surface.invalidate(controls[id].frame);
    }

    void select(Control id, int choice) {
        if (id == script && choice != values.scriptId) {
            values.scriptId = choice;
            values.routine.clear();
            selectedRoutine = 0;
            updateRoutines();
        } else if (id == routine) {
            const auto selected = std::ranges::find(routineItems, choice, &ClassicPopupItem::id);
            if (selected == routineItems.end()) return;
            selectedRoutine = choice;
            values.routine = selected->caption;
        }
        NSAccessibilityPostNotification(buttons[id], NSAccessibilityValueChangedNotification);
        refresh();
    }

    void openChoices(Control id, bool mouseDown = false) {
        if (popup.visible() || !buttons[id].enabled) return;
        const auto& items = id == script ? scriptItems : routineItems;
        const auto frame = controls[id].frame;
        auto width = static_cast<int>(frame.width);
        for (const auto& item : items)
            width = std::max(width, 32 + static_cast<int>(std::ceil(
                sequence::measureText(item.caption, sequence::Font::caption, item.textHeight))));
        ClassicPopupOptions style{frame, 22, width, id == script ? values.scriptId : selectedRoutine,
            0xff2d91e8, "PRODUCER_COMBO_POPUP_SURFACE_FAILURE", ClassicPopupStyle::compactMenu};
        style.accessibilityLabel = buttonText[id];
        style.embedWhenFits = true;
        style.alignSelectionWithAnchor = true;
        style.openedOnMouseDown = mouseDown;
        if (popup.open(root, std::move(style), items, [this, id](int selected) {
            setExpanded(id, false);
            if (selected > 0) select(id, selected);
            focus(id);
        })) setExpanded(id, true);
    }

    void focus(Control id) {
        if (isPosition(id)) numbers[id - startMeasure]->focus();
        else [root.window makeFirstResponder:buttons[id]];
    }

    void advance(Control id, bool backwards) {
        auto next = id == controlCount ? (backwards ? 0u : static_cast<unsigned>(controlCount - 1))
                                       : static_cast<unsigned>(id);
        do { next = (next + controlCount + (backwards ? controlCount - 1 : 1)) % controlCount; }
        while (!isPosition(static_cast<Control>(next)) && !buttons[next].enabled);
        focus(static_cast<Control>(next));
    }

    void activate(Control id) {
        if (isChoice(id)) openChoices(id);
        else if (isTiming(id)) {
            values.delivery = static_cast<int>(id - quick);
            refresh();
        } else if (id == cancel) window.finish(0);
        else if (id == confirm && canConfirm()) {
            for (std::size_t index = 0; index < numbers.size(); ++index) values.positions[index] = numbers[index]->text();
            window.finish(1);
        }
    }

    void nudge(Control id, int delta) {
        if (isTiming(id)) {
            const auto count = buttons[savedTiming] ? 4 : 3;
            const auto next = static_cast<Control>(quick + (static_cast<int>(id - quick) + delta + count) % count);
            focus(next);
            activate(next);
        } else if (isChoice(id)) {
            const auto& choices = id == script ? scriptItems : routineItems;
            if (choices.empty()) return;
            const auto selected = std::ranges::find(choices, id == script ? values.scriptId : selectedRoutine, &ClassicPopupItem::id);
            const auto count = static_cast<std::ptrdiff_t>(choices.size());
            const auto index = selected == choices.end() ? (delta > 0 ? -1 : count) : selected - choices.begin();
            select(id, choices[static_cast<std::size_t>(std::clamp(index + delta, std::ptrdiff_t{0}, count - 1))].id);
        }
    }

    NSEvent* key(NSEvent* event) {
        if (event.window != root.window || popup.visible()) return event;
        const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift);
        const auto code = event.keyCode;
        auto* first = root.window.firstResponder;
        if (std::ranges::any_of(numbers, [](const auto& number) { return number->focused(); })) return event;
        const auto active = std::ranges::find(buttons, first);
        const auto id = active == buttons.end() ? controlCount : static_cast<Control>(active - buttons.begin());
        if (code == 48 && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) advance(id, modifiers != 0);
        else if (code == 13 && modifiers == NSEventModifierFlagCommand) window.finish(0);
        else if (code == 125 && modifiers == NSEventModifierFlagOption && isChoice(id)) openChoices(id);
        else if (modifiers != 0) return event;
        else if (code == 53) window.finish(0);
        else if (isChoice(id) && (code == 36 || code == 76 || code == 118)) openChoices(id);
        else if (code == 36 || code == 76) activate(id == cancel ? cancel : confirm);
        else if (code == 49 && id < controlCount) activate(id);
        else if (code >= 123 && code <= 126 && (isTiming(id) || isChoice(id)))
            nudge(id, code == 124 || code == 125 ? 1 : -1);
        else return event;
        return nil;
    }

    void paint(sequence::Painter& painter) const {
        painter.fill(bounds, 0xffededed);
        painter.outline(bounds, 0xff666666);
        painter.text({10, 7, 517, 22}, title, sequence::Font::captionBold, classicDialogCaptionHeight(title, 16.5f, 13), 0xff000000,
            sequence::TextAlignment::centre);
        auto group = timingFrame;
        if (buttons[savedTiming]) group.height += 22;
        paintPropertyFrame(painter, group, timingCaption);
        for (std::size_t index = 0; index < labels.size(); ++index) {
            auto frame = labels[index].frame;
            frame.x += 5;
            frame.width -= 10;
            const auto& label = labelText[index];
            painter.text(frame, label, sequence::Font::caption, classicDialogCaptionHeight(label, 14, 11), 0xff000000);
        }
        const auto first = root.window.firstResponder;
        for (std::size_t index = 0; index < controls.size(); ++index) {
            const auto id = static_cast<Control>(index);
            const auto frame = controls[index].frame;
            if (isPosition(id)) {
                const auto& number = numbers[id - startMeasure];
                const auto focused = number->focused();
                paintTimedPositionNumber(painter, frame, focused ? std::string{} : number->text(), 13, focused);
                continue;
            }
            const auto* button = buttons[id];
            if (!button) continue;
            const auto& label = buttonText[id];
            if (isChoice(id)) {
                const auto value = caption(id);
                paintClassicCombo(painter, frame, {.caption = value, .textHeight = 15,
                    .background = button.enabled ? 0xffffffffu : 0xfff0f0f0u,
                    .arrowInk = button.enabled ? 0xff000000u : 0xff808080u,
                    .enabled = button.enabled == YES, .focused = button.enabled && first == button,
                    .popupOpen = openChoice == id, .highlightFocusedValue = false, .textInset = 4});
            } else if (isTiming(id)) {
                paintPropertyRadioButton(painter, frame, label, classicDialogCaptionHeight(label), true,
                    static_cast<int>(id - quick) == values.delivery, button->pressed, first == button);
            } else {
                paintClassicButton(painter, frame, {label, classicDialogCaptionHeight(label, 12, 9), button.enabled == YES,
                    button->hovered == YES, button->pressed == YES, false, first == button});
            }
        }
    }

    Options options;
    Values values;
    const std::string title, timingCaption;
    std::array<std::string, labels.size()> labelText;
    std::array<std::string, controlCount> buttonText;
    std::array<std::unique_ptr<PropertyNumberInput>, PositionFields{}.size()> numbers;
    std::array<ProducerClassicDialogButton*, controlCount> buttons{};
    std::vector<ClassicPopupItem> scriptItems, routineItems;
    int selectedRoutine = 0;
    std::optional<Control> openChoice;
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    id monitor = nil;
    ClassicChoicePopup popup;
    sequence::View surface;
    AppKitModalWindow window;
};

ScriptRoutineWindow::ScriptRoutineWindow(Options options, const Translate& translate)
    : impl_(std::make_unique<Impl>(std::move(options), translate)) {}

ScriptRoutineWindow::~ScriptRoutineWindow() = default;

bool ScriptRoutineWindow::show(void* owner, Apply apply) {
    auto* dialog = impl_.get();
    return dialog->window.show(hostForClassicDialog(static_cast<NSView*>(owner)), dialog->title.c_str(),
        static_cast<int>(bounds.width), static_cast<int>(bounds.height),
        [dialog](void* parent) { return dialog->attach(static_cast<NSView*>(parent)); },
        [dialog] { dialog->detach(); },
        [dialog, apply = std::move(apply)](int result) {
            if (result == 1 && apply) apply(std::move(dialog->values));
        });
}

bool ScriptRoutineWindow::snapshot(const char* path) const {
    return impl_->window.visible() &&
        (impl_->popup.visible() ? impl_->popup.writePNG(path) : snapshotClassicDialogView(impl_->root, path));
}

}
