#include "AddParameterWindow.h"

#include "../appearance/AppKitModalWindow.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicChoicePopup.h"
#include "../appearance/ClassicComboPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <utility>

@interface ProducerParameterRadio : ProducerClassicExactButton
@end

@implementation ProducerParameterRadio
- (NSString*)accessibilityRole { return NSAccessibilityRadioButtonRole; }
- (id)accessibilityValue { return @(self.state == NSControlStateValueOn); }
@end

namespace desktop {
namespace {
using sequence::Rect;
constexpr auto title = "Add Parameter";
constexpr Rect bounds{0, 0, 396, 190}, channelsFrame{100, 97, 274, 18};
constexpr std::array frames{Rect{122, 4, 76, 20}, Rect{223, 4, 76, 20}, Rect{97, 37, 277, 19},
    Rect{97, 67, 277, 19}, Rect{97, 127, 277, 19}, Rect{188, 160, 86, 22}, Rect{297, 160, 86, 22}};
constexpr std::size_t dmos = 0, tools = 1, stageField = 2, objectField = 3, parameterField = 4, accept = 5, cancel = 6;
constexpr std::array captions{"DMOs", "Tools", "Stage", "Object", "Parameter", "OK", "Cancel"};
constexpr std::array fieldLabels{"Stage", "Object", "PChannels", "Parameter"};

ClassicTextInput::Style channelStyle() {
    ClassicTextInput::Style style;
    style.size = 9.25f;
    style.textInset = {5, 0};
    style.editingInset = {4, 0};
    style.centreUnfocusedText = true;
    style.editable = false;
    style.border = ClassicTextInput::Border::simpleInset;
    style.background = 0xffefefef;
    return style;
}
}

struct AddParameterWindow::Impl {
    Impl(std::array<Stage, 3> stages, bool startWithTools)
        : stages(std::move(stages)),
          channels("PChannels", "", {[this](std::string) { confirm(); },
              [this](bool requested) { if (requested) window.finish(0); }}, channelStyle()),
          surface([this](auto& painter) { paint(painter); },
              {.unavailableMessage = "Add Parameter unavailable",
               .failureVariable = "PRODUCER_ADD_PARAMETER_FORM_SURFACE_FAILURE",
               .surfaceName = "Add Parameter form", .stackBelowSubviews = true}) {
        [root addSubview:inputAnchor];
        for (std::size_t row = 0; row < fieldLabels.size(); ++row)
            addClassicDialogLabel(root, {26, 37 + 30.0f * static_cast<float>(row), 68, 19}, fieldLabels[row]);
        for (std::size_t index = 0; index < buttons.size(); ++index) {
            ProducerClassicExactButton* button = nil;
            if (index < stageField) button = [ProducerParameterRadio new];
            else if (index <= parameterField) {
                auto* combo = [ProducerClassicDialogCombo new];
                combo->selectedCaption = [this, index] { return displayValue(index); };
                combo->openOnMouseDown = [this, index] { openPopup(index, true); };
                button = combo;
            } else button = [ProducerClassicExactButton new];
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
        selectMode(startWithTools);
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
        if (!channels.attach(inputAnchor, channelsFrame)) return false;
        focus(buttons[accept].enabled ? accept : useTools ? tools : stageField);
        monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return key(event); }];
        return true;
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        popup.close();
        channels.detach(false);
        surface.detach();
        [root removeFromSuperview];
    }

    const std::vector<Object>& objects() const {
        return useTools ? stages[stage].tools : stages[stage].effects;
    }

    const Object* object() const {
        return objectIndex < objects().size() ? &objects()[objectIndex] : nullptr;
    }

    std::string stageName(std::size_t index) const {
        return useTools && index == 1 ? "from toolgraph in this segment's audiopath" : stages[index].name;
    }

    std::string displayValue(std::size_t field) const {
        if (field == stageField) return stageName(stage);
        const auto* current = object();
        if (!current) return {};
        if (field == objectField) return current->name;
        return parameter < current->parameters.size() ? current->parameters[parameter] : std::string{};
    }

    void selectMode(bool next) {
        useTools = next;
        buttons[dmos].state = next ? NSControlStateValueOff : NSControlStateValueOn;
        buttons[tools].state = next ? NSControlStateValueOn : NSControlStateValueOff;
        selectStage(next ? 0 : 1);
    }

    void selectStage(std::size_t index) {
        stage = index;
        const auto& list = objects();
        const auto available = std::ranges::find(list, true, &Object::canAdd);
        objectIndex = available == list.end() ? 0 : static_cast<std::size_t>(available - list.begin());
        selectObject(objectIndex);
    }

    void selectObject(std::size_t index) {
        objectIndex = index;
        parameter = 0;
        const auto* current = object();
        channels.setText(current ? current->channels : std::string{});
        buttons[objectField].enabled = current != nullptr;
        const bool canAdd = current && current->canAdd && !current->parameters.empty();
        buttons[accept].enabled = canAdd;
        buttons[parameterField].enabled = canAdd;
        surface.invalidate(bounds);
    }

    std::vector<ClassicPopupItem> options(std::size_t field) const {
        std::vector<ClassicPopupItem> items;
        if (field == stageField) {
            for (std::size_t index = useTools ? 0 : 1; index < stages.size(); ++index)
                if (!useTools || index != 2 || !stages[index].tools.empty())
                    items.push_back({static_cast<int>(index) + 1, stageName(index), 11, true});
        } else if (field == objectField) {
            for (const auto& entry : objects())
                items.push_back({static_cast<int>(items.size()) + 1, entry.name, 11, true});
        } else if (const auto* current = object()) {
            for (const auto& entry : current->parameters)
                items.push_back({static_cast<int>(items.size()) + 1, entry, 11, true});
        }
        return items;
    }

    std::size_t selected(std::size_t field) const {
        if (field == stageField) return stage;
        if (field == objectField) return objectIndex;
        return parameter;
    }

    void applyChoice(std::size_t field, std::size_t index) {
        if (field == stageField) selectStage(index);
        else if (field == objectField) selectObject(index);
        else parameter = index;
        for (const auto combo : {stageField, objectField, parameterField})
            NSAccessibilityPostNotification(buttons[combo], NSAccessibilityValueChangedNotification);
        surface.invalidate(bounds);
    }

    void openPopup(std::size_t field, bool fromMouseDown = false) {
        auto items = options(field);
        if (items.empty() || popup.visible()) return;
        const auto frame = frames[field];
        ClassicPopupOptions layout{frame, field == objectField ? 11 : 13, static_cast<int>(frame.width),
            static_cast<int>(selected(field)) + 1, 0xff0078d7, "PRODUCER_COMBO_POPUP_SURFACE_FAILURE"};
        layout.embedWhenFits = true;
        layout.openedOnMouseDown = fromMouseDown;
        if (field == parameterField) {
            layout.style = ClassicPopupStyle::list;
            layout.maximumVisibleRows = 8;
        }
        layout.accessibilityLabel = captions[field];
        if (popup.open(root, layout, std::move(items), [this, field](int id) {
            popupField.reset();
            if (id > 0) applyChoice(field, static_cast<std::size_t>(id - 1));
            focus(field);
            surface.invalidate(frames[field]);
        })) {
            popupField = field;
            surface.invalidate(frame);
        }
    }

    void stepChoice(std::size_t field, int direction) {
        const auto items = options(field);
        const auto current = std::ranges::find(items, static_cast<int>(selected(field)) + 1, &ClassicPopupItem::id);
        if (current == items.end()) return;
        const auto index = current - items.begin();
        const auto next = std::clamp(index + direction, std::ptrdiff_t{0}, static_cast<std::ptrdiff_t>(items.size()) - 1);
        if (next != index) applyChoice(field, static_cast<std::size_t>(items[next].id - 1));
    }

    void confirm() {
        if (buttons[accept].enabled) window.finish(1);
    }

    void activate(std::size_t index) {
        if (index < stageField) selectMode(index == tools);
        else if (index <= parameterField) openPopup(index);
        else if (index == accept) confirm();
        else window.finish(0);
    }

    void focus(std::size_t index) { [root.window makeFirstResponder:buttons[index]]; }

    NSEvent* key(NSEvent* event) {
        if (event.window != root.window || popup.visible()) return event;
        const auto windowFocus = root.window.firstResponder;
        const auto current = static_cast<std::size_t>(std::ranges::find(buttons, windowFocus) - buttons.begin());
        const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift);
        const auto code = event.keyCode;
        const bool combo = current >= stageField && current <= parameterField;
        if (code == 48 && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) {
            const auto count = static_cast<int>(buttons.size());
            const int direction = modifiers == NSEventModifierFlagShift ? -1 : 1;
            for (int step = 1; step <= count; ++step) {
                const auto index = static_cast<std::size_t>((static_cast<int>(current) + count + direction * step) % count);
                if (!buttons[index].enabled) continue;
                focus(index);
                break;
            }
        } else if (combo && modifiers == NSEventModifierFlagOption && code == 125) openPopup(current);
        else if (modifiers == NSEventModifierFlagCommand && code == 13) window.finish(0);
        else if (modifiers != 0) return event;
        else if (code == 53) window.finish(0);
        else if (code == 36 || code == 76) {
            if (combo) openPopup(current);
            else if (current == cancel) window.finish(0);
            else confirm();
        } else if (code == 49 && current < buttons.size()) activate(current);
        else if (combo && code == 118) openPopup(current);
        else if (combo && code >= 123 && code <= 126)
            stepChoice(current, code == 124 || code == 125 ? 1 : -1);
        else if (current <= tools && code >= 123 && code <= 126) {
            const auto next = current == dmos ? tools : dmos;
            focus(next);
            activate(next);
        } else return event;
        return nil;
    }

    void paint(sequence::Painter& painter) const {
        painter.fill(bounds, 0xffefefef);
        for (const auto frame : {Rect{12, 4, 374, 20}, Rect{12, 29, 374, 124}}) {
            painter.outline({frame.x + 1, frame.y + 1, frame.width, frame.height}, 0xffffffff);
            painter.outline(frame, 0xffa0a0a0);
        }
        for (std::size_t row = 0; row < fieldLabels.size(); ++row)
            painter.text({26, 37 + 30.0f * static_cast<float>(row), 68, 19}, fieldLabels[row],
                sequence::Font::caption, 11, 0xff000000);
        const auto focus = root.window.firstResponder;
        for (const auto index : {dmos, tools}) {
            const auto frame = frames[index];
            auto* button = buttons[index];
            const auto caption = captions[index];
            paintPropertyRadio(painter, {frame.x - 1, frame.y + 2, frame.width, frame.height - 4}, caption, 11,
                painter.textWidth(caption, sequence::Font::caption, 11), true, useTools == (index == tools),
                button->pressed != NO, focus == button);
        }
        for (const auto index : {stageField, objectField, parameterField}) {
            auto* button = buttons[index];
            const auto caption = displayValue(index);
            const bool enabled = button.enabled;
            const bool open = popupField == index;
            paintClassicCombo(painter, frames[index], {.caption = caption,
                .background = enabled ? 0xffffffffu : 0xfff0f0f0u, .arrowInk = enabled ? 0xff000000u : 0xff808080u,
                .enabled = enabled, .pressed = button->pressed != NO,
                .focused = enabled && focus == button && (!open || index == objectField),
                .popupOpen = open, .placeholder = caption.empty()});
        }
        for (const auto index : {accept, cancel}) {
            auto* button = buttons[index];
            paintClassicButton(painter, frames[index], {captions[index], 11, button.enabled != NO, false,
                button->pressed != NO, index == cancel ? focus == button : focus != buttons[cancel], focus == button});
        }
    }

    const std::array<Stage, 3> stages;
    bool useTools = false;
    std::size_t stage = 0, objectIndex = 0, parameter = 0;
    std::optional<std::size_t> popupField;
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    ProducerClassicDialogView* inputAnchor = [ProducerClassicDialogView new];
    std::array<ProducerClassicExactButton*, 7> buttons{};
    id monitor = nil;
    ClassicTextInput channels;
    ClassicChoicePopup popup;
    sequence::View surface;
    AppKitModalWindow window;
};

AddParameterWindow::AddParameterWindow(std::array<Stage, 3> stages, bool startWithTools)
    : impl_(std::make_unique<Impl>(std::move(stages), startWithTools)) {}
AddParameterWindow::~AddParameterWindow() = default;

bool AddParameterWindow::show(void* owner, Finish finished) {
    auto* content = impl_.get();
    return content->window.show(owner, title, static_cast<int>(bounds.width), static_cast<int>(bounds.height),
        [content](void* anchor) { return content->attach(static_cast<NSView*>(anchor)); },
        [content] { content->detach(); },
        [content, finished = std::move(finished)](int result) {
            finished(result == 1 ? std::optional(Choice{content->stage, content->objectIndex, content->parameter,
                content->useTools}) : std::nullopt);
        }, AppKitModalCaption::system);
}

bool AddParameterWindow::active() const { return impl_->window.active(); }
bool AddParameterWindow::usesTools() const { return impl_->useTools; }
bool AddParameterWindow::snapshot(const char* path) const {
    return impl_->window.visible() && snapshotClassicDialogView(impl_->root, path);
}

}
