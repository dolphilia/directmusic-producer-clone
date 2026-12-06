#include "NativeScriptRoutineProperties.h"

#include "../appearance/ClassicChoicePopup.h"
#include "../appearance/ClassicComboPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "NativeTimedPositionControls.h"
#include "../appearance/PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {

using Region = desktop::sequence::Rect;
constexpr std::size_t scriptChoice = 0, routineChoice = 1;
const desktop::NativeTimedPositionControls::Values fieldTitles{"Start Time Measure", "Start Time Beat", "Start Time Tick",
    "Belongs To Measure", "Belongs To Beat"};
constexpr std::array timingWidths{105, 132, 130, 200};

NSRect native(Region r) { return NSMakeRect(r.x, r.y, r.width, r.height); }

NSString* native(const std::string& text) { return [NSString stringWithUTF8String:text.c_str()]; }

}

@interface ProducerScriptRoutinePropertyRoot : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerScriptRoutinePropertyRoot
- (BOOL)acceptsFirstResponder { return YES; }
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

namespace desktop {

struct NativeScriptRoutineProperties::Impl {
    Settings settings;
    Values values;
    Commit commit;
    std::function<bool(Key)> key;
    bool explicitRoutine = false;
    ProducerScriptRoutinePropertyRoot* root = [ProducerScriptRoutinePropertyRoot new];
    std::array<ProducerClassicDialogChoice*, 2> choices{};
    std::array<ProducerClassicDialogRadio*, 4> timing{};
    std::array<NSView*, 2> choiceCaptions{};
    NativeTimedPositionControls positions;
    ClassicChoicePopup popup;
    std::optional<std::size_t> expanded;
    id monitor = nil;
    Region extent{};
    sequence::View face{[this](auto& painter) { paintFace(painter); }, {
        .failureVariable = "PRODUCER_SCRIPT_ROUTINE_SURFACE_FAILURE",
        .surfaceName = "Script Routine Properties", .stackBelowSubviews = true}};
    Impl(Settings config, Commit onCommit, std::function<bool(Key)> dispatch)
        : settings(std::move(config)), values(settings.saved), commit(std::move(onCommit)), key(std::move(dispatch)),
          positions({settings.positionLabels, fieldTitles}, {
              .commit = [this] { submit(); },
              .leave = [this](bool backwards) {
                  [root.window makeFirstResponder:backwards ? static_cast<NSResponder*>(timing[timingCount() - 1])
                                                          : static_cast<NSResponder*>(choices[0])];
              }}, false) {
        for (std::size_t i = 0; i < choices.size(); ++i) {
            auto* button = makeButton([ProducerClassicDialogChoice new], settings.choiceLabels[i], [this, i] { open(i, false); });
            button->selectedCaption = [this, i] { return choiceText(i); };
            button->openOnMouseDown = [this, i] { open(i, true); };
            choices[i] = button;
            choiceCaptions[i] = addClassicDialogLabel(root, {}, settings.choiceLabels[i].c_str());
        }
        for (std::size_t i = 0; i < timingCount(); ++i)
            timing[i] = makeButton([ProducerClassicDialogRadio new], settings.deliveryLabels[i], [this, i] { setDelivery(i); });
        root->layout = [this] { layout(); };
        refresh();
    }

    ~Impl() {
        detach();
        root->layout = {};
        [root release];
    }

    template <typename Button>
    Button* makeButton(Button* button, const std::string& title, std::function<void()> action) {
        button.title = native(title);
        button.buttonType = NSButtonTypeMomentaryPushIn;
        button.focusRingType = NSFocusRingTypeNone;
        button.target = button;
        button.action = @selector(invoke:);
        button->activate = std::move(action);
        button->redraw = [this] { redraw(); };
        [root addSubview:button];
        [button release];
        return button;
    }

    std::size_t timingCount() const { return settings.showSavedTiming ? 4 : 3; }
    float positionY() const { return settings.showSavedTiming ? 139.0f : 122.0f; }
    Region choiceBounds(std::size_t i) const { return {85, 8 + 32 * static_cast<float>(i), extent.width - 97, 24}; }
    Region choiceCaptionBounds(std::size_t i) const { return {12, 8 + 32 * static_cast<float>(i), 70, 24}; }
    Region timingBounds(std::size_t i) const {
        float x = 6;
        for (std::size_t j = 0; j < i && i < 3; ++j) x += timingWidths[j];
        return {x, i == 3 ? 107.0f : 81.0f, static_cast<float>(timingWidths[i]), 24};
    }
    const Source* source() const {
        const auto it = std::ranges::find(settings.sources, values.source, &Source::id);
        return it == settings.sources.end() ? nullptr : &*it;
    }
    std::string choiceText(std::size_t i) const {
        if (i == routineChoice) return values.routine;
        if (const auto* selected = source()) return selected->label;
        return settings.enabled ? std::string{} : settings.emptySelection;
    }
    std::vector<ClassicPopupItem> rows(std::size_t choice) const {
        std::vector<ClassicPopupItem> result;
        const auto add = [&](int id, const std::string& caption) {
            result.push_back({id, caption, classicDialogCaptionHeight(caption, 12, 10.6f), true});
        };
        if (choice == scriptChoice) {
            for (const auto& item : settings.sources) add(item.id, item.label);
        } else if (const auto* selected = source()) {
            for (std::size_t i = 0; i < selected->routines.size(); ++i) add(static_cast<int>(i) + 1, selected->routines[i]);
        } else if (values.source == settings.saved.source && !settings.saved.routine.empty()) {
            add(1, settings.saved.routine);
        }
        return result;
    }

    void open(std::size_t choice, bool mouseDown) {
        auto* button = choices[choice];
        if (popup.visible() || !button.enabled) return;
        auto items = rows(choice);
        const auto field = choiceBounds(choice);
        int width = static_cast<int>(field.width);
        int selected = 0;
        for (const auto& item : items) {
            width = std::max(width, static_cast<int>(std::ceil(sequence::measureText(item.caption,
                sequence::Font::caption, item.textHeight))) + 6);
            if (choice == scriptChoice ? item.id == values.source : item.caption == values.routine
                && (explicitRoutine || values.source == settings.saved.source)) selected = item.id;
        }
        [root.window makeFirstResponder:button];
        if (popup.open(root, {.anchor = field, .rowHeight = 15, .minimumWidth = width + 2, .selectedId = selected,
            .selectionColour = 0xff0078d7, .failureVariable = "PRODUCER_COMBO_POPUP_SURFACE_FAILURE",
            .style = ClassicPopupStyle::compactList, .maximumVisibleRows = 7, .embedWhenFits = true,
            .emptyListHeight = 167, .accessibilityLabel = settings.choiceLabels[choice], .compactScrollbar = true,
            .openedOnMouseDown = mouseDown}, std::move(items), [this, choice](int selection) {
                [choices[choice] setChoiceExpanded:NO];
                expanded.reset();
                if (selection > 0) choose(choice, selection);
                refresh();
            })) {
            expanded = choice;
            [button setChoiceExpanded:YES];
        }
        redraw();
    }

    void choose(std::size_t choice, int selection) {
        if (choice == scriptChoice) {
            values.source = selection;
            explicitRoutine = false;
            values.routine = settings.saved.routine;
        } else {
            const auto items = rows(routineChoice);
            const auto match = std::ranges::find(items, selection, &ClassicPopupItem::id);
            if (match == items.end()) return;
            values.routine = match->caption;
            explicitRoutine = true;
            submit();
        }
    }

    void setDelivery(std::size_t i) {
        values.delivery = static_cast<int>(i);
        refresh();
        submit();
    }

    void submit() {
        if (!settings.enabled || !commit) return;
        if (values.source != settings.saved.source && !explicitRoutine) return;
        values.positions = positions.fields();
        if (auto saved = commit(values)) {
            settings.saved = std::move(*saved);
            values = settings.saved;
            explicitRoutine = false;
            positions.update(settings.saved.positions, settings.enabled);
            refresh();
        }
    }

    void refresh() {
        const auto* selected = source();
        choices[scriptChoice].enabled = settings.enabled;
        choices[routineChoice].enabled = settings.enabled && (selected ? selected->available || !selected->routines.empty()
            : values.source == settings.saved.source && !settings.saved.routine.empty());
        for (std::size_t i = 0; i < timingCount(); ++i) {
            timing[i].state = values.delivery == static_cast<int>(i) && settings.enabled ? NSControlStateValueOn : NSControlStateValueOff;
            timing[i].enabled = settings.enabled;
        }
        redraw();
    }

    void layout() {
        if (!root.window) return;
        extent = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        for (std::size_t i = 0; i < choices.size(); ++i) {
            choices[i].frame = native(choiceBounds(i));
            choiceCaptions[i].frame = native(choiceCaptionBounds(i));
        }
        for (std::size_t i = 0; i < timingCount(); ++i) timing[i].frame = native(timingBounds(i));
        choices[0].nextKeyView = choices[1];
        choices[1].nextKeyView = timing[0];
        for (std::size_t i = 1; i < timingCount(); ++i) timing[i - 1].nextKeyView = timing[i];
        root.nextKeyView = choices[0];
        face.attach(root, extent);
        positions.attach(root, {12, positionY(), extent.width - 24, 49});
        redraw();
    }

    bool handleKey(NSEvent* event) {
        if (event.window != root.window || popup.visible()) return false;
        const auto flags = event.modifierFlags;
        const auto arrow = event.keyCode == 123 || event.keyCode == 124 || event.keyCode == 125 || event.keyCode == 126;
        if (arrow && !(flags & (NSEventModifierFlagShift | NSEventModifierFlagControl | NSEventModifierFlagOption | NSEventModifierFlagCommand))) {
            const auto selected = std::find(timing.begin(), timing.end(), root.window.firstResponder);
            if (selected != timing.end()) {
                const auto count = static_cast<int>(timingCount());
                const auto offset = (event.keyCode == 123 || event.keyCode == 126) ? count - 1 : 1;
                const auto index = static_cast<std::size_t>((selected - timing.begin() + offset) % count);
                [root.window makeFirstResponder:timing[index]];
                setDelivery(index);
                return true;
            }
        }
        if (event.keyCode == 48 && root.window.firstResponder == timing[timingCount() - 1]
            && !(flags & NSEventModifierFlagShift) && settings.enabled) {
            positions.focusFirst();
            return true;
        }
        if (!key || event.charactersIgnoringModifiers.length != 1) return false;
        const auto character = [event.charactersIgnoringModifiers characterAtIndex:0];
        const bool command = (flags & NSEventModifierFlagCommand) != 0;
        const bool fieldFocused = positions.hasFocus();
        if (character != NSF1FunctionKey && character != NSF11FunctionKey && (!command || fieldFocused)) return false;
        return key({character, bool(flags & NSEventModifierFlagShift), bool(flags & NSEventModifierFlagControl),
            bool(flags & NSEventModifierFlagOption), command});
    }

    void* attach(NSView* parent) {
        if (root.superview != parent) {
            root.frame = parent.bounds;
            root.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
            [parent addSubview:root];
            positions.update(settings.saved.positions, settings.enabled);
        }
        if (!monitor) monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return handleKey(event) ? nil : event; }];
        layout();
        return root;
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        popup.close();
        positions.detach();
        face.detach();
        [root removeFromSuperview];
    }

    void redraw() {
        face.invalidate(extent);
    }

    void paintFace(sequence::Painter& painter) const {
        for (std::size_t i = 0; i < choices.size(); ++i) {
            const auto frame = choiceBounds(i);
            const auto caption = settings.choiceLabels[i];
            painter.text(choiceCaptionBounds(i), caption, sequence::Font::caption, classicDialogCaptionHeight(caption, 12, 11),
                settings.enabled ? 0xff000000 : 0xff808080);
            auto value = choiceText(i);
            const auto height = classicDialogCaptionHeight(value, 12, 10.6f);
            paintClassicCombo(painter, frame, {.caption = std::move(value), .textHeight = height,
                .background = choices[i].enabled ? 0xffffffffu : 0xfff0f0f0u,
                .enabled = choices[i].enabled == YES, .focused = choices[i].window.firstResponder == choices[i],
                .popupOpen = expanded == i});
        }
        paintPropertyFrame(painter, {4, 68, extent.width - 8, settings.showSavedTiming ? 65.0f : 43.0f}, settings.timingLabel);
        for (std::size_t i = 0; i < timingCount(); ++i) {
            const auto caption = settings.deliveryLabels[i];
            paintPropertyRadioButton(painter, timingBounds(i), caption, classicDialogCaptionHeight(caption, 12, 10),
                settings.enabled, settings.enabled && static_cast<int>(i) == values.delivery,
                timing[i]->pressed == YES, timing[i].window.firstResponder == timing[i]);
        }
    }


};

NativeScriptRoutineProperties::NativeScriptRoutineProperties(Settings settings, Commit commit)
    : impl_(std::make_unique<Impl>(std::move(settings), std::move(commit),
        [this](Key event) { return commandKey && commandKey(event); })) {}
NativeScriptRoutineProperties::~NativeScriptRoutineProperties() = default;
void* NativeScriptRoutineProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativeScriptRoutineProperties::detach() { impl_->detach(); }
bool NativeScriptRoutineProperties::snapshotChoices(const char* path) const { return impl_->popup.visible() && impl_->popup.writePNG(path); }

}
