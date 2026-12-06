#include "NativeGrooveProperties.h"

#include "../appearance/ClassicChoicePopup.h"
#include "../appearance/ClassicComboPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <utility>

namespace {

using Region = desktop::sequence::Rect;
using Field = desktop::NativeGrooveProperties::Field;
constexpr std::array commands{2, 1, 3, 4, -1, 0, 5};
constexpr int customRow = 4;
constexpr std::array repeatOrder{0, 1, 2, 3, 5, 4};
constexpr Region listFrame{28, 54, 155, 70}, repeatFrame{217, 148, 145, 17}, noneFrame{216, 89, 75, 18};
constexpr std::array inputs{Region{220, 65, 25, 16}, Region{304, 65, 25, 16},
                            Region{142, 146, 25, 16}, Region{14, 195, 347, 26}};
constexpr Region inputFrame(std::size_t i) { return inputs[i]; }
constexpr Region spinFrame(std::size_t i, std::size_t side) {
    const auto field = inputFrame(i);
    return {field.right(), field.y + 8 * static_cast<float>(side), 16, 8};
}
NSRect native(Region r) { return NSMakeRect(r.x, r.y, r.width, r.height); }
NSString* native(const std::string& s) { return [NSString stringWithUTF8String:s.c_str()]; }

}

@interface ProducerGroovePropertiesView : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerGroovePropertiesView
- (BOOL)acceptsFirstResponder { return YES; }
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

namespace desktop {

struct NativeGrooveProperties::Impl {
    Labels labels;
    State state;
    Edit edit;
    std::function<bool(Key)> command;
    ProducerGroovePropertiesView* root = [ProducerGroovePropertiesView new];
    ProducerClassicExactButton* tab = nil;
    ProducerClassicDialogCheckBox* none = nil;
    ProducerClassicDialogChoice* repeat = nil;
    std::array<std::unique_ptr<ClassicTextInput>, 4> fields;
    std::array<std::array<ProducerClassicSpinButton*, 2>, 3> spins{};
    Region bounds{}, tabFrame{};
    ClassicChoicePopup popup;
    ClassicChoiceList list;
    id keyboard = nil;
    bool updating = false;
    sequence::View background{[this](auto& p) { paint(p); }, {
        .failureVariable = "PRODUCER_GROOVE_PROPERTIES_SURFACE_FAILURE",
        .surfaceName = "Groove properties", .stackBelowSubviews = true}};

    Impl(Labels config, Edit apply, std::function<bool(Key)> keys)
        : labels(std::move(config)), edit(std::move(apply)), command(std::move(keys)),
          list({.label = labels.embellishment, .rowHeight = 11, .row = {0xff0078d7, 1},
                .failureVariable = "PRODUCER_EMBELLISHMENT_SURFACE_FAILURE", .surfaceName = "Groove embellishment",
                .unavailableStatus = "Embellishment unavailable", .viewportColour = 0xffffffff,
                .framed = true, .singleSelectionKeyboard = true, .frameColour = 0xffffffff,
                .showScrollbar = false, .frameInset = 2},
                [this](int row) { selectCommand(row); }) {
        const auto height = classicDialogCaptionHeight(labels.tab, 12, propertyTabJapaneseHeight);
        const auto width = labels.tab == "Groove" ? 58.0f
            : std::ceil(sequence::measureText(labels.tab, sequence::Font::caption, height)) + 15;
        tabFrame = {7, 9, width, 23};
        tab = button([ProducerClassicExactButton new], tabFrame, labels.tab,
            [this] { [root.window makeFirstResponder:static_cast<NSView*>(list.nativeView())]; });
        tab.state = NSControlStateValueOn;
        [tab setAccessibilitySelected:YES];
        none = button([ProducerClassicDialogCheckBox new], noneFrame, labels.noGroove,
            [this] { applyValue(Field::noGroove, state.groove == 0 ? "0" : "1"); });
        repeat = button([ProducerClassicDialogChoice new], repeatFrame, labels.repeat, [this] { openRepeat(false); });
        repeat->selectedCaption = [this] { return repeatCaption(); };
        repeat->openOnMouseDown = [this] { openRepeat(true); };
        addClassicDialogLabel(root, {27, 144, 114, 18}, labels.custom.c_str()).enabled = NO;
        addClassicDialogLabel(root, {283, 65, 21, 16}, "+/-:");
        addClassicDialogLabel(root, {210, 129, 162, 17}, labels.repeatHint.c_str());
        addClassicDialogLabel(root, {14, 180, 175, 17}, labels.position.c_str());
        const std::array titles{std::string{"Groove Level"}, std::string{"Groove Range"},
                                std::string{"Custom Embellishment"}, labels.position};
        for (std::size_t i = 0; i < fields.size(); ++i) {
            const auto submit = [this, i](std::string value) { commit(i, value); };
            fields[i] = std::make_unique<ClassicTextInput>(titles[i], "", ClassicTextInput::Actions{
                .submit = submit, .cancel = [this, i](bool restore) { if (restore) fields[i]->setText(value(i)); },
                .tab = [this, i](bool backwards) { focusAdjacent(i, backwards); }, .blur = submit,
                .step = [this, i](int delta) { step(i, delta); }},
                ClassicTextInput::Style{.size = 11, .textInset = {2, 1}, .editingInset = {2, 1},
                    .editable = i != 2, .border = ClassicTextInput::Border::inset,
                    .digitLimit = i < 2 ? std::size_t{3} : 0, .allowTextPaste = i == 3});
            if (i < spins.size()) for (std::size_t side = 0; side < 2; ++side) {
                auto* spin = button([ProducerClassicSpinButton new], spinFrame(i, side),
                    (side ? "Decrease " : "Increase ") + titles[i], [this, i, side] { step(i, side ? -1 : 1); });
                spin->preservesMouseFocus = YES;
                spins[i][side] = spin;
            }
        }
        root->layout = [this] { layout(); };
    }

    ~Impl() {
        detach();
        root->layout = {};
        [root release];
    }

    template <typename Button>
    Button* button(Button* control, Region frame, const std::string& title, std::function<void()> action) {
        control.frame = native(frame);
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

    void applyValue(Field field, const std::string& text) {
        if (!updating && root.window.isVisible && edit) edit(field, text);
    }

    std::string value(std::size_t i) const {
        if (i == 0) return std::to_string(state.groove);
        if (i == 1) return std::to_string(state.range / 2);
        if (i == 3) return state.position;
        return {};
    }

    bool enabled(std::size_t i) const {
        return i == 3 || (state.groove != 0 && (i == 0 || (i == 1 && state.range <= 100)));
    }

    void commit(std::size_t i, const std::string& text) {
        if (enabled(i) && text != value(i))
            applyValue(i == 0 ? Field::level : i == 1 ? Field::range : Field::position, text);
        if (root.superview) fields[i]->setText(value(i));
    }

    void step(std::size_t i, int delta) {
        if (i > 1 || !enabled(i)) return;
        const auto text = fields[i]->text();
        auto number = i == 0 ? state.groove : state.range / 2;
        std::from_chars(text.data(), text.data() + text.size(), number);
        commit(i, std::to_string(std::clamp(number + delta, i == 0 ? 1 : 0, i == 0 ? 100 : 50)));
    }

    std::string repeatCaption() const {
        return state.repeat < static_cast<int>(labels.repeats.size()) ? labels.repeats[state.repeat]
            : "Preserved: " + std::to_string(state.repeat);
    }

    void openRepeat(bool mouseDown) {
        if (popup.visible()) return;
        std::vector<ClassicPopupItem> rows;
        for (const auto mode : repeatOrder) {
            const auto& caption = labels.repeats[mode];
            rows.push_back({mode + 1, caption, classicDialogCaptionHeight(caption, 11, 9), true});
        }
        [root.window makeFirstResponder:repeat];
        if (popup.open(root, {.anchor = repeatFrame, .rowHeight = 11, .minimumWidth = 147,
            .selectedId = state.repeat + 1, .selectionColour = 0xff0078d7,
            .failureVariable = "PRODUCER_COMBO_POPUP_SURFACE_FAILURE", .style = ClassicPopupStyle::compactList,
            .maximumVisibleRows = 6, .accessibilityLabel = labels.repeat, .openedOnMouseDown = mouseDown},
            std::move(rows), [this](int selection) {
                [repeat setChoiceExpanded:NO];
                redraw();
                if (selection > 0) applyValue(Field::repeat, std::to_string(selection - 1));
            })) [repeat setChoiceExpanded:YES];
        redraw();
    }

    int commandRow() const {
        return static_cast<int>(std::ranges::find(commands, state.command) - commands.begin());
    }

    void showCommands() {
        std::vector<ClassicPopupItem> rows;
        for (std::size_t i = 0; i < commands.size(); ++i)
            rows.push_back({static_cast<int>(i), labels.commands[i],
                classicDialogCaptionHeight(labels.commands[i], 11, 13), commands[i] >= 0});
        const auto selected = commandRow();
        if (selected == static_cast<int>(commands.size()))
            rows.push_back({selected, "Preserved: " + std::to_string(state.command), 11, false});
        list.setItems(std::move(rows), selected);
    }

    void selectCommand(int row) {
        if (updating || row == commandRow()) return;
        if (row < 0 || row == customRow || row >= static_cast<int>(commands.size())) {
            showCommands();
            return;
        }
        applyValue(Field::type, std::to_string(commands[static_cast<std::size_t>(row)]));
    }

    void update(State next, bool reset) {
        const auto old = state;
        state = std::move(next);
        updating = true;
        if (reset || old.command != state.command) showCommands();
        for (std::size_t i = 0; i < fields.size(); ++i) {
            const auto active = enabled(i);
            fields[i]->setEnabled(active);
            fields[i]->setEditable(active);
            fields[i]->setColours(0xff000000, active ? 0xffffffff : 0xffeeeeee);
            if (reset || !fields[i]->focused() || !active) fields[i]->setText(value(i));
            if (i < spins.size()) for (auto* spin : spins[i]) spin.enabled = active;
        }
        none.state = state.groove == 0 ? NSControlStateValueOn : NSControlStateValueOff;
        updating = false;
        focusOrder();
        redraw();
    }

    void focusOrder() {
        auto* choices = static_cast<NSView*>(list.nativeView());
        const auto view = [this](std::size_t i) { return static_cast<NSView*>(fields[i]->accessibilityHandle()); };
        std::vector<NSView*> order{tab, choices};
        for (std::size_t i = 0; i < 2; ++i) if (enabled(i)) order.push_back(view(i));
        order.insert(order.end(), {none, repeat, view(3)});
        for (std::size_t i = 0; i < order.size(); ++i) order[i].nextKeyView = order[(i + 1) % order.size()];
        root.nextKeyView = choices;
    }

    void focusAdjacent(std::size_t i, bool backwards) {
        auto* view = static_cast<NSView*>(fields[i]->accessibilityHandle());
        auto* next = backwards ? view.previousValidKeyView : view.nextValidKeyView;
        if (next) [root.window makeFirstResponder:next];
    }

    void layout() {
        if (!root.window) return;
        bounds = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        background.attach(root, bounds);
        if (!list.nativeView()) list.attach(root, listFrame);
        for (std::size_t i = 0; i < fields.size(); ++i)
            fields[i]->attach(root, inputFrame(i), {}, ClassicTextInput::Host::peer);
        focusOrder();
        redraw();
    }

    bool handleKey(NSEvent* event) {
        if (event.window != root.window || popup.visible() ||
            event.charactersIgnoringModifiers.length != 1) return false;
        const auto key = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto flags = event.modifierFlags;
        constexpr auto modifiers = NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift;
        if (!(flags & modifiers) && root.window.firstResponder == repeat
            && (key == '\r' || key == NSEnterCharacter || key == ' ' || key == NSDownArrowFunctionKey)) {
            openRepeat(false);
            return true;
        }
        if (!(flags & modifiers) && root.window.firstResponder == static_cast<NSView*>(list.nativeView())
            && (key == NSUpArrowFunctionKey || key == NSDownArrowFunctionKey)) {
            const int direction = key == NSUpArrowFunctionKey ? -1 : 1;
            auto next = commandRow() + direction;
            if (next == customRow) next += direction;
            selectCommand(next);
            return true;
        }
        if (!command) return false;
        const auto shortcut = bool(flags & NSEventModifierFlagCommand);
        if (key != NSF1FunctionKey && key != NSF11FunctionKey &&
            ((!shortcut && key != 0x1b) || std::ranges::any_of(fields, [](const auto& field) { return field->focused(); }))) return false;
        return command({key, bool(flags & NSEventModifierFlagShift), bool(flags & NSEventModifierFlagControl),
            bool(flags & NSEventModifierFlagOption), shortcut});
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
        return list.nativeView();
    }

    void detach() {
        updating = true;
        if (keyboard) [NSEvent removeMonitor:std::exchange(keyboard, nil)];
        popup.close();
        [repeat setChoiceExpanded:NO];
        for (const auto& pair : spins) for (auto* spin : pair) [spin stopRepeating];
        for (auto& field : fields) field->detach(false);
        list.detach();
        background.detach();
        [root removeFromSuperview];
        updating = false;
    }

    void redraw() { background.invalidate(bounds); }
    void paint(sequence::Painter& p) const {
        paintPropertyPage(p, {7, 32, bounds.width - 14, bounds.height - 36});
        p.fill({7, 31, bounds.width - 14, 1}, 0xffffffff);
        const auto responder = root.window.firstResponder;
        paintPropertyTab(p, tabFrame, {labels.tab, classicDialogCaptionHeight(labels.tab, 12, propertyTabJapaneseHeight),
            6, true, true, tab->pressed == YES, responder == tab, false});
        paintPropertyFrame(p, {21, 42, 170, 127}, labels.embellishment);
        paintPropertyFrame(p, {207, 42, 167, 77}, labels.groove);
        paintPropertyFrame(p, {207, 120, 167, 49}, labels.repeat);
        p.text({27, 144, 114, 18}, labels.custom, sequence::Font::caption, 11, 0xff777777);
        p.text({283, 65, 21, 16}, "+/-:", sequence::Font::caption, 11, 0xff000000);
        p.text({210, 129, 162, 17}, labels.repeatHint, sequence::Font::caption, 11, 0xff000000);
        p.text({14, 180, 175, 17}, labels.position, sequence::Font::caption, 11, 0xff000000);
        paintPropertyCheck(p, noneFrame, labels.none, 11, true, state.groove == 0, none->pressed == YES, responder == none);
        const auto repeated = repeatCaption();
        paintClassicCombo(p, repeatFrame, {.caption = repeated, .textHeight = classicDialogCaptionHeight(repeated, 11, 9),
            .selection = 0xff0078d7,
            .pressed = repeat->pressed == YES, .focused = responder == repeat, .popupOpen = popup.visible()});
        for (std::size_t row = 0; row < spins.size(); ++row)
            for (std::size_t side = 0; side < 2; ++side)
                paintPropertySpin(p, spinFrame(row, side), side == 0, enabled(row), spins[row][side]->pressed == YES);
    }
};

NativeGrooveProperties::NativeGrooveProperties(Labels labels, Edit edit)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(edit),
        [this](Key key) { return commandKey && commandKey(key); })) {}
NativeGrooveProperties::~NativeGrooveProperties() = default;
void NativeGrooveProperties::update(State state, bool reset) { impl_->update(std::move(state), reset); }
bool NativeGrooveProperties::snapshotRepeat(const char* path) const { return impl_->popup.visible() && impl_->popup.writePNG(path); }
bool NativeGrooveProperties::snapshotEmbellishment(const char* path) const {
    return snapshotClassicDialogView(static_cast<NSView*>(impl_->list.nativeView()), path);
}
void* NativeGrooveProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativeGrooveProperties::detach() { impl_->detach(); }

}
