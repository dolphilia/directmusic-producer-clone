#include "NativeEchoCurveProperties.h"

#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicChoicePopup.h"
#include "../appearance/ClassicComboPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/PropertyFrame.h"
#include "../appearance/PropertyNumberInput.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {

using Region = desktop::sequence::Rect;
constexpr float left = 11, top = 32;
constexpr std::array<float, 4> columns{101, 164, 229, 293};
constexpr std::array flipFrames{Region{left + 200, top + 110, 74, 18}, Region{left + 284, top + 110, 78, 18}};
constexpr std::array checkFrames{Region{left + 18, top + 131, 160, 16}, Region{left + 18, top + 149, 160, 16}};
constexpr Region typeCaption{left + 205, top + 89, 33, 17}, typeField{left + 238, top + 89, 114, 19};
constexpr std::array valueCaptions{Region{left + 25, top + 89, 58, 17}, Region{left + 25, top + 110, 58, 17}};

constexpr Region columnFrame(std::size_t i) { return {left + columns[i], top + 7, 49, 15}; }
constexpr Region timeFrame(std::size_t i) { return {left + 25, top + 21 + 21 * static_cast<float>(i), 72, 17}; }
constexpr Region fieldFrame(std::size_t i) {
    if (i < desktop::NativeEchoCurveProperties::timeFields)
        return {left + columns[i % 4], top + 23 + 21 * static_cast<float>(i / 4), 34, 15};
    return {left + 83, top + (i == desktop::NativeEchoCurveProperties::timeFields ? 91.0f : 112.0f), 69, 15};
}
constexpr Region spinFrame(std::size_t i, std::size_t side) {
    const auto row = fieldFrame(i);
    return {row.right(), row.y + (side == 0 ? 0.0f : 7.0f), 15, side == 0 ? 7.0f : 8.0f};
}
NSRect native(Region rect) { return NSMakeRect(rect.x, rect.y, rect.width, rect.height); }
NSString* native(const std::string& title) { return [NSString stringWithUTF8String:title.c_str()]; }

}

@interface ProducerEchoCurveView : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerEchoCurveView
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

@interface ProducerEchoCurveCheckBox : ProducerClassicDialogCheckBox
@end

@implementation ProducerEchoCurveCheckBox
- (NSRect)accessibilityFrame {
    return [self.window convertRectToScreen:[self convertRect:self.bounds toView:nil]];
}
@end

namespace desktop {

struct NativeEchoCurveProperties::Impl {
    Labels labels;
    State state;
    Actions actions;
    std::function<bool(Key)> command;
    ProducerEchoCurveView* root = [ProducerEchoCurveView new];
    ProducerClassicExactButton* tab = nil;
    ProducerClassicDialogChoice* type = nil;
    std::array<ProducerClassicExactButton*, 2> flips{};
    std::array<ProducerEchoCurveCheckBox*, 2> modes{};
    std::array<NSTextField*, 4> columnLabels{};
    NSTextField* notice = nil;
    std::array<std::unique_ptr<PropertyNumberInput>, fieldCount> fields;
    std::array<std::array<ProducerClassicSpinButton*, 2>, fieldCount> spins{};
    ClassicChoicePopup popup;
    Region tabFrame{}, bounds{};
    id keyboard = nil;
    bool updating = false;
    sequence::View surface{[this](auto& p) { paint(p); }, {
        .unavailableMessage = "Echo curve properties unavailable",
        .failureVariable = "PRODUCER_ECHO_CURVE_FRAME_SURFACE_FAILURE",
        .surfaceName = "Echo curve property frame", .stackBelowSubviews = true}};

    Impl(Labels config, Actions handlers, std::function<bool(Key)> dispatch)
        : labels(std::move(config)), actions(std::move(handlers)), command(std::move(dispatch)) {
        const auto height = classicDialogCaptionHeight(labels.tab, 12, propertyTabJapaneseHeight);
        tabFrame = {7, 9, labels.tab == "Curve(s)" ? 58.0f :
            std::max(42.0f, std::ceil(sequence::measureText(labels.tab, sequence::Font::caption, height)) + 15), 23};
        tab = button([ProducerClassicExactButton new], tabFrame, labels.tab, [this] { focusFrom(-1, false); });
        tab.state = NSControlStateValueOn;
        [tab setAccessibilitySelected:YES];
        type = button([ProducerClassicDialogChoice new], typeField, labels.shape, [this] { openType(false); });
        type->selectedCaption = [this] { return state.shape; };
        type->openOnMouseDown = [this] { openType(true); };
        addLabel(typeCaption, labels.shapeCaption);
        for (std::size_t i = 0; i < columnLabels.size(); ++i)
            columnLabels[i] = addLabel(columnFrame(i), labels.musicColumns[i]);
        for (std::size_t i = 0; i < labels.times.size(); ++i) addLabel(timeFrame(i), labels.times[i]);
        for (std::size_t i = 0; i < flips.size(); ++i) {
            addLabel(valueCaptions[i], labels.valueCaptions[i]);
            flips[i] = button([ProducerClassicExactButton new], flipFrames[i], labels.flips[i], [this, i] {
                if (!updating && state.canFlip[i] && actions.flip) actions.flip(i == 1);
            });
            modes[i] = button([ProducerEchoCurveCheckBox new], checkFrames[i], labels.startModes[i], [this, i] {
                if (!updating && state.canChangeMode[i] && actions.changeMode) actions.changeMode(i, !state.modes[i]);
            });
        }
        for (std::size_t i = 0; i < fields.size(); ++i) {
            fields[i] = std::make_unique<PropertyNumberInput>(fieldName(i), 12, PropertyNumberInput::Actions{
                .submit = [this, i](const auto& text, int delta) { edit(i, text, delta); },
                .cancel = [this, i] {
                    if (actions.cancel) actions.cancel();
                    fields[i]->update(state.text[i], state.editable[i], false);
                },
                .tab = [this, i](bool backwards) { focusFrom(focusIndex(i), backwards); },
                .focusChanged = [this] { redraw(); }, .handlesTabKey = true},
                i < timeFields ? "0123456789-" : "0123456789.-", 9.5f, sequence::Point{1, -2.5f},
                PropertyNumberInput::Selection::light);
            for (std::size_t side = 0; side < 2; ++side) {
                auto* spin = button([ProducerClassicSpinButton new], spinFrame(i, side), spinName(i, side),
                    [this, i, side] { fields[i]->spin(side == 0 ? 1 : -1); });
                spin.initialDelay = 0;
                spin->preservesMouseFocus = YES;
                spins[i][side] = spin;
            }
        }
        notice = addLabel(noticeFrame(), {});
        notice.hidden = YES;
        root->layout = [this] { layout(); };
    }

    ~Impl() {
        detach();
        root->layout = {};
        [root release];
    }

    NSTextField* addLabel(Region position, const std::string& caption) {
        auto* label = addClassicDialogLabel(root, position, caption.c_str());
        label.frame = NSInsetRect(native(position), 1, 1);
        return label;
    }

    template <typename Button>
    Button* button(Button* control, Region position, const std::string& title, std::function<void()> action) {
        control.frame = native(position);
        control.title = native(title);
        control.buttonType = NSButtonTypeMomentaryPushIn;
        control.focusRingType = NSFocusRingTypeNone;
        control.target = control;
        control.action = @selector(invoke:);
        control->activate = std::move(action);
        control->redraw = [this] { redraw(); };
        [root addSubview:control];
        [control release];
        return control;
    }

    const auto& columnNames() const { return state.clockTime ? labels.clockColumns : labels.musicColumns; }
    Region noticeFrame() const {
        const auto x = tabFrame.right() + 8;
        return {x, 12, std::max(0.0f, bounds.width - x - 7), 17};
    }
    std::string fieldName(std::size_t i) const {
        if (i >= timeFields) return labels.values[i - timeFields];
        return labels.times[i / 4] + " " + columnNames()[i % 4];
    }
    std::string spinName(std::size_t i, std::size_t side) const {
        return (side == 0 ? labels.increase : labels.decrease) + " " + fieldName(i);
    }

    void edit(std::size_t i, const std::string& text, int delta) {
        if (updating || !root.window.isVisible || !state.editable[i] || !actions.edit) return;
        if (delta != 0 || text != state.text[i]) actions.edit(i, text, delta);
        if (root.superview) fields[i]->update(state.text[i], state.editable[i], false);
    }

    void update(State next, bool reset) {
        if (reset) {
            popup.close();
            [type setChoiceExpanded:NO];
        }
        const bool rename = state.clockTime != next.clockTime;
        const auto previous = std::exchange(state, std::move(next));
        updating = true;
        if (rename) {
            for (std::size_t i = 0; i < columnLabels.size(); ++i) columnLabels[i].stringValue = native(columnNames()[i]);
            for (std::size_t i = 0; i < timeFields; ++i) {
                fields[i]->setTitle(fieldName(i));
                for (std::size_t side = 0; side < 2; ++side) spins[i][side].title = native(spinName(i, side));
            }
        }
        for (std::size_t i = 0; i < fields.size(); ++i) {
            fields[i]->update(state.text[i], state.editable[i], !reset && previous.text[i] == state.text[i]);
            for (auto* spin : spins[i]) spin.enabled = state.editable[i];
        }
        type.enabled = state.canChooseShape;
        notice.stringValue = native(state.notice);
        notice.hidden = state.notice.empty();
        for (std::size_t i = 0; i < modes.size(); ++i) {
            flips[i].enabled = state.canFlip[i];
            modes[i].enabled = state.canChangeMode[i];
            modes[i].state = state.modes[i] ? NSControlStateValueOn : NSControlStateValueOff;
        }
        updating = false;
        redraw();
    }

    void openType(bool mouseDown) {
        if (popup.visible() || !state.canChooseShape) return;
        std::vector<ClassicPopupItem> items;
        for (std::size_t i = 0; i < labels.shapes.size(); ++i) {
            const auto& name = labels.shapes[i];
            items.push_back({static_cast<int>(i) + 1, name, classicDialogCaptionHeight(name), true});
        }
        [root.window makeFirstResponder:type];
        if (popup.open(root, {.anchor = typeField, .rowHeight = 11, .minimumWidth = 114,
            .selectedId = state.selectedShape, .selectionColour = 0xff0078d7,
            .failureVariable = "PRODUCER_COMBO_POPUP_SURFACE_FAILURE", .style = ClassicPopupStyle::list,
            .showScrollbarArrows = false, .accessibilityLabel = labels.shape, .openedOnMouseDown = mouseDown},
            std::move(items), [this](int id) {
                [type setChoiceExpanded:NO];
                if (id > 0 && actions.chooseShape) actions.chooseShape(id);
                if (root.window) [root.window makeFirstResponder:type];
                redraw();
            })) [type setChoiceExpanded:YES];
        redraw();
    }

    static int focusIndex(std::size_t field) {
        return field < timeFields ? static_cast<int>(field) : field == timeFields ? 13 : 16;
    }

    std::array<NSControl*, 7> trailingControls() const {
        return {type, nil, flips[0], flips[1], nil, modes[0], modes[1]};
    }

    void focusFrom(int position, bool backwards) {
        const auto rest = trailingControls();
        const auto count = static_cast<int>(timeFields + rest.size());
        const int step = backwards ? -1 : 1;
        for (int i = position + step; i >= 0 && i < count; i += step) {
            const auto slot = i - static_cast<int>(timeFields);
            if (slot >= 0 && rest[static_cast<std::size_t>(slot)]) {
                auto* control = rest[static_cast<std::size_t>(slot)];
                if (control.enabled && [root.window makeFirstResponder:control]) return;
            } else {
                const auto field = slot < 0 ? static_cast<std::size_t>(i) : slot == 1 ? timeFields : timeFields + 1;
                if (!state.editable[field]) continue;
                fields[field]->focus();
                if (fields[field]->focused()) return;
            }
        }
        [root.window makeFirstResponder:tab];
    }

    void layout() {
        if (!root.window) return;
        bounds = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        notice.frame = native(noticeFrame());
        surface.attach(root, bounds);
        for (std::size_t i = 0; i < fields.size(); ++i) fields[i]->attach(root, fieldFrame(i));
        redraw();
    }

    bool handleKey(NSEvent* event) {
        if (event.window != root.window || popup.visible() || event.charactersIgnoringModifiers.length != 1) return false;
        const auto key = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto flags = event.modifierFlags;
        const bool shift = flags & NSEventModifierFlagShift, control = flags & NSEventModifierFlagControl;
        const bool option = flags & NSEventModifierFlagOption, shortcut = flags & NSEventModifierFlagCommand;
        const auto responder = root.window.firstResponder;
        if (!(shift || control || option || shortcut) && responder == type &&
            (key == '\r' || key == NSEnterCharacter || key == ' ' || key == NSDownArrowFunctionKey)) {
            openType(false);
            return true;
        }
        if (!(control || option || shortcut) && (key == '\t' || key == NSBackTabCharacter)) {
            const bool backwards = shift || key == NSBackTabCharacter;
            const auto rest = trailingControls();
            if (responder == tab) {
                focusFrom(backwards ? static_cast<int>(timeFields + rest.size()) : -1, backwards);
                return true;
            }
            const auto next = std::ranges::find_if(rest, [responder](auto* item) { return item && item == responder; });
            if (next != rest.end()) {
                focusFrom(static_cast<int>(timeFields) + static_cast<int>(next - rest.begin()), backwards);
                return true;
            }
        }
        if (!command || (key != NSF1FunctionKey && key != NSF11FunctionKey &&
            ((!shortcut && key != 0x1b) || std::ranges::any_of(fields, [](const auto& item) { return item->focused(); }))))
            return false;
        return command({key, shift, control, option, shortcut});
    }

    void* attach(NSView* host) {
        if (root.superview != host) {
            root.frame = host.bounds;
            root.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
            [host addSubview:root];
        }
        if (!keyboard) keyboard = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return handleKey(event) ? nil : event; }];
        layout();
        return tab;
    }

    void detach() {
        updating = true;
        if (keyboard) [NSEvent removeMonitor:std::exchange(keyboard, nil)];
        popup.close();
        [type setChoiceExpanded:NO];
        for (const auto& pair : spins) for (auto* spin : pair) [spin stopRepeating];
        for (auto& field : fields) field->detach();
        surface.detach();
        [root removeFromSuperview];
        updating = false;
    }

    void redraw() { surface.invalidate(bounds); }

    void paint(sequence::Painter& p) const {
        const auto responder = root.window.firstResponder;
        paintPropertyPage(p, {7, 32, bounds.width - 14, bounds.height - 36});
        p.fill({7, 31, bounds.width - 14, 1}, 0xffffffff);
        paintPropertyTab(p, tabFrame, {labels.tab, classicDialogCaptionHeight(labels.tab, 12, propertyTabJapaneseHeight),
            6, true, true, tab->pressed == YES, responder == tab, false});
        if (!state.notice.empty())
            p.text(noticeFrame(), state.notice, sequence::Font::caption, 11, 0xff000000);
        p.outline({left + 10, top + 6, bounds.width - 38, 79}, 0xffa0a0a0);
        const auto label = [&](Region rect, const std::string& text) {
            p.text(rect, text, sequence::Font::caption, 11, 0xff000000);
        };
        for (std::size_t i = 0; i < columnLabels.size(); ++i) label(columnFrame(i), columnNames()[i]);
        for (std::size_t i = 0; i < labels.times.size(); ++i) label(timeFrame(i), labels.times[i]);
        label(typeCaption, labels.shapeCaption);
        paintClassicCombo(p, typeField, {.caption = state.shape, .textHeight = classicDialogCaptionHeight(state.shape),
            .background = state.canChooseShape ? 0xffffffffu : 0xfff0f0f0u,
            .arrowInk = state.canChooseShape ? 0xff000000u : 0xff808080u, .selection = 0xff0078d7,
            .enabled = state.canChooseShape, .focused = responder == type, .popupOpen = popup.visible()});
        for (std::size_t i = 0; i < fields.size(); ++i) {
            const auto rect = fieldFrame(i);
            paintPropertyNumberBevel(p, rect, state.editable[i], 0xffd4d0c8);
            if (fields[i]->focused()) p.outline({rect.x + 1, rect.y + 1, rect.width - 1, rect.height - 2}, 0xff8681cf);
            for (std::size_t side = 0; side < 2; ++side)
                paintPropertySpin(p, spinFrame(i, side), side == 0, state.editable[i], spins[i][side]->pressed == YES);
        }
        for (std::size_t i = 0; i < flips.size(); ++i) {
            label(valueCaptions[i], labels.valueCaptions[i]);
            paintClassicButton(p, flipFrames[i], {.label = labels.flips[i],
                .labelHeight = classicDialogCaptionHeight(labels.flips[i], 11, 10.6f), .enabled = state.canFlip[i],
                .pressed = flips[i]->pressed == YES, .focused = responder == flips[i]});
            paintPropertyCheck(p, checkFrames[i], labels.startModes[i], classicDialogCaptionHeight(labels.startModes[i], 11, 10.6f),
                state.canChangeMode[i], state.modes[i], modes[i]->pressed == YES, responder == modes[i], i == 0 && state.mixedStart);
        }
    }
};

NativeEchoCurveProperties::NativeEchoCurveProperties(Labels labels, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions),
        [this](Key key) { return commandKey && commandKey(key); })) {}
NativeEchoCurveProperties::~NativeEchoCurveProperties() = default;
void NativeEchoCurveProperties::update(State state, bool reset) { impl_->update(std::move(state), reset); }
void NativeEchoCurveProperties::focusFirst() { impl_->focusFrom(-1, false); }
bool NativeEchoCurveProperties::snapshotChoices(const char* path) const {
    return impl_->popup.visible() && impl_->popup.writePNG(path);
}
bool NativeEchoCurveProperties::snapshotFrame(const char* path) const {
    return impl_->surface.writePNG(path, Region{left, top, impl_->bounds.width - 2 * left, 167});
}
void* NativeEchoCurveProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativeEchoCurveProperties::detach() { impl_->detach(); }

}
