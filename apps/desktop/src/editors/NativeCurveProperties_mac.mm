#include "NativeCurveProperties.h"

#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicChoicePopup.h"
#include "../appearance/ClassicComboPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/ClassicVerticalScrollArea.h"
#include "../appearance/PropertyFrame.h"
#include "../appearance/PropertyNumberInput.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <cmath>
#include <string_view>
#include <utility>

namespace {
using Region = desktop::sequence::Rect;
NSRect native(Region r) { return NSMakeRect(r.x, r.y, r.width, r.height); }
Region inset(Region r) { return {r.x + 1, r.y + 1, r.width - 2, r.height - 2}; }
constexpr float formHeight = 126;
constexpr float controllerRowHeight = 50;
}

@interface ProducerCurveRoot : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerCurveRoot
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

namespace desktop {

struct NativeCurveProperties::Impl {
    struct Number {
        std::unique_ptr<PropertyNumberInput> input;
        std::array<ProducerClassicExactButton*, 2> arrows{};
        Region frame{};
        Region arrow(std::size_t index) const { return {frame.right(), frame.y + 8 * static_cast<float>(index), 15, 8}; }
    };
    struct ControllerRow {
        NSTextField* label = nil;
        ProducerClassicDialogChoice* choice = nil;
        std::unique_ptr<ClassicTextInput> text;
        Region caption{}, field{};
    };
    Labels labels;
    Actions actions;
    std::function<bool(Key)> command;
    State state;
    ProducerCurveRoot* root = [ProducerCurveRoot new];
    ProducerClassicDialogChoice* shape = nil;
    std::vector<ProducerClassicExactButton*> tabs;
    std::vector<Region> tabFrames;
    std::array<ProducerClassicExactButton*, 2> flips{};
    std::array<NSTextField*, 10> captions{};
    std::array<Region, 10> captionFrames{};
    std::array<Number, fieldCount> numbers;
    std::vector<ControllerRow> controllers;
    std::array<Region, 2> flipFrames{};
    Region bounds{}, body{}, outline{}, shapeFrame{};
    id monitor = nil;
    bool updating = false;
    std::optional<std::size_t> liveField;
    std::optional<std::size_t> openController;
    ClassicVerticalScrollArea scroll{[this] { background.invalidate(bounds); }, labels.page.scrollbar, {}, 0, 18};
    ClassicChoicePopup popup;
    sequence::View background{[this](auto& p) { paintTabs(p); }, {
        .surfaceName = "Curve tabs", .stackBelowSubviews = true}};
    sequence::View face{[this](auto& p) { paintBody(p); }, {
        .unavailableMessage = labels.sequence ? "Curve properties unavailable" : "Pattern curve properties unavailable",
        .failureVariable = "PRODUCER_CURVE_PROPERTIES_SURFACE_FAILURE",
        .surfaceName = labels.sequence ? "Curve properties" : "Pattern curve properties", .stackBelowSubviews = true}};

    Impl(Labels config, Actions handlers, std::function<bool(Key)> dispatch)
        : labels(std::move(config)), actions(std::move(handlers)), command(std::move(dispatch)) {
        tabFrames.resize(labels.page.tabs.size());
        for (std::size_t i = 0; i < labels.page.tabs.size(); ++i)
            tabs.push_back(button([ProducerClassicExactButton new], root, labels.page.tabs[i].title, [this, i] { openTab(i, false); }));
        tabs[labels.page.selectedTab].state = NSControlStateValueOn;
        [tabs[labels.page.selectedTab] setAccessibilitySelected:YES];
        auto* parent = static_cast<NSView*>(scroll.documentView());
        for (std::size_t i = 0; i < captions.size(); ++i)
            captions[i] = addClassicDialogLabel(parent, {}, caption(i).c_str());
        shape = button([ProducerClassicDialogChoice new], parent, labels.type, [this] { openShape(false); });
        shape->openOnMouseDown = [this] { openShape(true); };
        shape->selectedCaption = [this] { return shapeCaption(); };
        for (std::size_t i = 0; i < flips.size(); ++i)
            flips[i] = button([ProducerClassicExactButton new], parent, i == 0 ? labels.vertical : labels.horizontal,
                [this, i] { if (actions.flip) actions.flip(i == 0); });
        constexpr std::array columnNames{"Bar", "Beat", "Grid", "Tick"};
        constexpr std::array rowNames{"Start Time", "End Time", "Duration"};
        for (std::size_t i = 0; i < numbers.size(); ++i) {
            auto& number = numbers[i];
            const auto title = i < startValue ? std::string(rowNames[i / 4]) + " " + columnNames[i % 4]
                                              : i == startValue ? "Start Value" : "End Value";
            const auto apply = [this, i](const std::string& value, int delta) { edit(i, value, delta); };
            std::function<void(std::string)> changed;
            if (labels.sequence && i >= startValue) changed = [this, i](const auto& value) { editLive(i, value); };
            number.input = std::make_unique<PropertyNumberInput>(title, 12, PropertyNumberInput::Actions{
                .submit = apply, .cancel = [this, i] { numbers[i].input->update(state.values[i], state.editable, false); },
                .tab = [this, i](bool backwards) { advance(static_cast<int>(i), backwards); },
                .focusChanged = [this] { redraw(); }, .change = std::move(changed),
                .blur = [apply](const auto& value) { apply(value, 0); },
                .submitOnTab = false, .handlesTabKey = true}, "0123456789-", 11, sequence::Point{2, 1});
            for (std::size_t j = 0; j < number.arrows.size(); ++j) {
                auto* control = button([ProducerClassicExactButton new], parent,
                    std::string(j == 0 ? "Increase " : "Decrease ") + title,
                    [this, i, j] { numbers[i].input->spin(j == 0 ? 1 : -1); });
                control->preservesMouseFocus = YES;
                number.arrows[j] = control;
            }
        }
        root->layout = [this] { layout(); };
    }

    ~Impl() {
        detach();
        clearControllers();
        root->layout = {};
        [root release];
    }

    template <typename Button>
    Button* button(Button* control, NSView* parent, const std::string& title, std::function<void()> action) {
        control.title = [NSString stringWithUTF8String:title.c_str()];
        control.buttonType = NSButtonTypeMomentaryPushIn;
        control.focusRingType = NSFocusRingTypeNone;
        control.target = control;
        control.action = @selector(invoke:);
        control->activate = std::move(action);
        control->redraw = [this] { redraw(); };
        [parent addSubview:control];
        [control release];
        return control;
    }

    const std::string& caption(std::size_t i) const {
        if (i < labels.columns.size()) return labels.columns[i];
        if (i < 7) return labels.rows[i - labels.columns.size()];
        return i == 7 ? labels.start : i == 8 ? labels.end : labels.type;
    }

    std::string shapeCaption() const {
        if (state.shape && *state.shape < labels.shapes.size()) return labels.shapes[*state.shape];
        return state.hasCurve ? "—" : "";
    }

    void update(State next, bool reset) {
        updating = true;
        const bool rebuild = !std::ranges::equal(state.controllerRows, next.controllerRows,
            [](const auto& a, const auto& b) { return a.key == b.key && a.title == b.title && a.choices.empty() == b.choices.empty(); });
        if (reset || !next.editable || rebuild) closeChoice();
        else if (openController) {
            const auto& prior = state.controllerRows[*openController];
            const auto& current = next.controllerRows[*openController];
            if (prior.value != current.value || prior.choices != current.choices || !current.enabled) closeChoice();
        }
        const auto previous = std::exchange(state, std::move(next));
        if (rebuild) {
            clearControllers();
            buildControllers();
        }
        for (std::size_t i = 0; i < controllers.size(); ++i) {
            auto& control = controllers[i];
            const auto& row = state.controllerRows[i];
            if (control.choice) control.choice.enabled = row.enabled;
            else {
                control.text->setEditable(row.enabled);
                if (reset || rebuild || !control.text->focused() || row.value != previous.controllerRows[i].value)
                    control.text->setText(row.value);
            }
        }
        if (reset) scroll.scrollTo(0);
        shape.enabled = state.editable;
        flips[0].enabled = state.flipVertical;
        flips[1].enabled = state.flipHorizontal;
        for (std::size_t i = 0; i < numbers.size(); ++i) {
            auto& number = numbers[i];
            number.input->update(state.values[i], state.editable, !reset && (liveField == i || state.values[i] == previous.values[i]));
            for (auto* arrow : number.arrows) arrow.enabled = state.editable;
        }
        updating = false;
        layout();
    }

    void edit(std::size_t index, const std::string& value, int delta) {
        if (updating || !root.superview || !state.editable || !actions.edit) return;
        if (delta || value != state.values[index]) actions.edit(index, value, delta, false);
        numbers[index].input->update(state.values[index], state.editable, false);
        redraw();
    }

    void editLive(std::size_t index, const std::string& value) {
        if (updating || !root.superview || !state.editable || !actions.edit || value == state.values[index]) return;
        auto digits = std::string_view(value);
        if (digits.starts_with('-')) digits.remove_prefix(1);
        if (digits.empty() || digits.find_first_not_of("0123456789") != digits.npos) return;
        liveField = index;
        actions.edit(index, value, 0, true);
        liveField.reset();
    }

    void openTab(std::size_t index, bool keepFocus) {
        if (index == labels.page.selectedTab) [root.window makeFirstResponder:tabs[index]];
        else if (const auto open = actions.openTab) open(index, keepFocus);
    }

    void openShape(bool mouseDown) {
        if (!state.editable || popup.visible()) return;
        std::vector<ClassicPopupItem> choices;
        for (std::size_t i = 0; i < labels.shapes.size(); ++i) {
            const auto& name = labels.shapes[i];
            choices.push_back({static_cast<int>(i + 1), name, classicDialogCaptionHeight(name, 11, 10.6f), true});
        }
        if (popup.open(scroll.documentView(), {.anchor = shapeFrame, .rowHeight = 11,
            .minimumWidth = static_cast<int>(shapeFrame.width), .selectedId = state.shape ? static_cast<int>(*state.shape + 1) : 0,
            .selectionColour = 0xff0066b8, .failureVariable = "PRODUCER_COMBO_POPUP_SURFACE_FAILURE",
            .style = ClassicPopupStyle::list, .maximumVisibleRows = 5, .accessibilityLabel = labels.type,
            .openedOnMouseDown = mouseDown}, std::move(choices), [this](int picked) {
                [shape setChoiceExpanded:NO];
                if (picked > 0 && state.editable && !updating && actions.changeShape)
                    actions.changeShape(static_cast<std::size_t>(picked - 1));
                if (root.superview && shape.enabled) [root.window makeFirstResponder:shape];
                redraw();
            })) {
            [shape setChoiceExpanded:YES];
            redraw();
        }
    }

    void closeChoice() {
        popup.close();
        [shape setChoiceExpanded:NO];
        if (const auto index = std::exchange(openController, std::nullopt))
            [controllers[*index].choice setChoiceExpanded:NO];
    }

    void clearControllers() {
        for (auto& control : controllers) {
            if (control.text) control.text->detach(false);
            [control.choice removeFromSuperview];
            [control.label removeFromSuperview];
        }
        controllers.clear();
    }

    int controllerPosition(std::size_t index) const { return static_cast<int>(numbers.size() + 3 + index); }

    void buildControllers() {
        auto* parent = static_cast<NSView*>(scroll.documentView());
        for (std::size_t i = 0; i < state.controllerRows.size(); ++i) {
            const auto& row = state.controllerRows[i];
            auto& control = controllers.emplace_back();
            control.label = addClassicDialogLabel(parent, {}, row.title.c_str());
            if (row.choices.empty()) {
                control.text = std::make_unique<ClassicTextInput>(row.title, row.value, ClassicTextInput::Actions{
                    .submit = [this, i](const auto& value) { editController(i, value); },
                    .tab = [this, i](bool backwards) { advance(controllerPosition(i), backwards); }},
                    ClassicTextInput::Style{.size = 12, .textInset = {2, 0}, .editingInset = {1, 0}, .editable = row.enabled});
            } else {
                control.choice = button([ProducerClassicDialogChoice new], parent, row.title, [this, i] { openControllerList(i, false); });
                control.choice->openOnMouseDown = [this, i] { openControllerList(i, true); };
                control.choice->selectedCaption = [this, i] { return controllerCaption(i); };
            }
        }
    }

    void editController(std::size_t index, const std::string& value) {
        if (updating || !root.window.isVisible || !actions.editController || index >= state.controllerRows.size()) return;
        const auto& row = state.controllerRows[index];
        if (!row.enabled || value == row.value) return;
        const auto key = row.key;
        actions.editController(key, value);
        if (index < controllers.size() && controllers[index].text && state.controllerRows[index].key == key)
            controllers[index].text->setText(state.controllerRows[index].value);
    }

    int selectedControllerChoice(std::size_t index) const {
        const auto& row = state.controllerRows[index];
        const auto selected = std::ranges::find(row.choices, row.value, &NativePropertyRows::Choice::value);
        return selected == row.choices.end() ? -1 : static_cast<int>(selected - row.choices.begin());
    }

    std::string controllerCaption(std::size_t index) const {
        const auto selected = selectedControllerChoice(index);
        const auto& row = state.controllerRows[index];
        return selected < 0 ? row.value : row.choices[static_cast<std::size_t>(selected)].caption;
    }

    bool focusController(std::size_t index) {
        if (!state.controllerRows[index].enabled) return false;
        const auto& control = controllers[index];
        const auto offset = scroll.offset(), bottom = offset + scroll.viewport().height;
        if (control.caption.y < offset) scroll.scrollTo(control.caption.y);
        else if (control.field.bottom() > bottom) scroll.scrollTo(control.field.bottom() - scroll.viewport().height);
        return control.text ? control.text->focus() : [root.window makeFirstResponder:control.choice] == YES;
    }

    void openControllerList(std::size_t index, bool mouseDown) {
        if (updating || popup.visible() || !state.controllerRows[index].enabled) return;
        const auto& row = state.controllerRows[index];
        const auto& control = controllers[index];
        std::vector<ClassicPopupItem> choices;
        for (std::size_t i = 0; i < row.choices.size(); ++i) {
            const auto& name = row.choices[i].caption;
            choices.push_back({static_cast<int>(i + 1), name, classicDialogCaptionHeight(name, 11, 10.6f), true});
        }
        if (popup.open(scroll.documentView(), {.anchor = control.field, .rowHeight = 22,
            .minimumWidth = static_cast<int>(control.field.width), .selectedId = selectedControllerChoice(index) + 1,
            .selectionColour = 0xff0066b8, .failureVariable = "PRODUCER_COMBO_POPUP_SURFACE_FAILURE",
            .style = ClassicPopupStyle::combo, .accessibilityLabel = row.title, .openedOnMouseDown = mouseDown},
            std::move(choices), [this, index](int picked) {
                openController.reset();
                [controllers[index].choice setChoiceExpanded:NO];
                if (picked > 0 && static_cast<std::size_t>(picked) <= state.controllerRows[index].choices.size()) {
                    const auto value = state.controllerRows[index].choices[static_cast<std::size_t>(picked - 1)].value;
                    editController(index, value);
                }
                if (root.window.isVisible && index < controllers.size() && controllers[index].choice) focusController(index);
                redraw();
            })) {
            openController = index;
            [control.choice setChoiceExpanded:YES];
            redraw();
        }
    }

    void advance(int from, bool backwards) {
        const auto count = static_cast<int>(numbers.size());
        const auto step = backwards ? -1 : 1;
        for (auto i = from + step; i >= 0 && i < controllerPosition(controllers.size()); i += step) {
            const auto index = static_cast<std::size_t>(i);
            if (i < count && state.editable) {
                if (numbers[index].frame.y < scroll.offset()) scroll.scrollTo(numbers[index].frame.y);
                numbers[index].input->focus();
                return;
            }
            if (i >= count && i < count + 3) {
                auto* target = i == count ? static_cast<NSView*>(shape) : flips[index - numbers.size() - 1];
                if ([target acceptsFirstResponder]) {
                    const auto rect = i == count ? shapeFrame : flipFrames[index - numbers.size() - 1];
                    if (rect.y < scroll.offset()) scroll.scrollTo(rect.y);
                    [root.window makeFirstResponder:target];
                    return;
                }
            }
            if (i >= count + 3 && focusController(index - numbers.size() - 3)) return;
        }
        [root.window makeFirstResponder:tabs[labels.page.selectedTab]];
    }

    void layout() {
        if (!root.window) return;
        bounds = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        float total = 0;
        for (const auto& tab : labels.page.tabs) total += tab.width;
        const auto scale = total > 0 ? std::min(1.0f, (bounds.width - 14) / total) : 1.0f;
        float x = 7;
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto width = std::round(labels.page.tabs[i].width * scale);
            tabFrames[i] = {x, 9, width, 23};
            tabs[i].frame = native(tabFrames[i]);
            x += width;
        }
        const float side = labels.page.arrowNavigation ? 11 : 8;
        const Region viewport{side, 32, bounds.width - 2 * side, std::max(1.0f, bounds.height - 32 - side)};
        const auto height = formHeight + controllerRowHeight * static_cast<float>(controllers.size());
        scroll.setFrame(viewport, height);
        body = {0, 0, scroll.viewport().width, height};
        const auto width = std::max(80, static_cast<int>(viewport.width) - 18);
        const auto cell = static_cast<float>(std::clamp((width - 101) / 4, 37, 64));
        for (std::size_t column = 0; column < labels.columns.size(); ++column) {
            const auto left = 91 + static_cast<float>(column) * cell;
            captionFrames[column] = {left, 5, cell - 6, 14};
            for (std::size_t row = 0; row < labels.rows.size(); ++row) {
                const auto top = 19 + 20 * static_cast<float>(row);
                numbers[row * 4 + column].frame = {left, top, cell - 21, 16};
                captionFrames[row + 4] = {13, top, 78, 16};
            }
        }
        const auto typeLeft = std::clamp(width - 117, 183, 234);
        shapeFrame = {static_cast<float>(typeLeft), 84, static_cast<float>(std::clamp(width - typeLeft - 3, 70, 114)), 16};
        shape.frame = native(shapeFrame);
        captionFrames[7] = {5, 84, 66, 16};
        captionFrames[8] = {5, 104, 66, 16};
        captionFrames[9] = {shapeFrame.x - 42, 84, 40, 16};
        numbers[startValue].frame = {70, 84, 43, 16};
        numbers[endValue].frame = {70, 104, 43, 16};
        flipFrames = {{{static_cast<float>(width - 166), 104, 79, 18}, {static_cast<float>(width - 84), 104, 81, 18}}};
        outline = {4, 3, static_cast<float>(width - 8), 78};
        auto* parent = static_cast<NSView*>(scroll.documentView());
        background.attach(root, bounds);
        face.attach(parent, body);
        for (std::size_t i = 0; i < flips.size(); ++i) flips[i].frame = native(flipFrames[i]);
        for (std::size_t i = 0; i < captions.size(); ++i) captions[i].frame = native(inset(captionFrames[i]));
        for (auto& number : numbers) {
            number.input->attach(parent, inset(number.frame), {}, PropertyNumberInput::Host::parent);
            for (std::size_t j = 0; j < number.arrows.size(); ++j) number.arrows[j].frame = native(number.arrow(j));
        }
        for (std::size_t i = 0; i < controllers.size(); ++i) {
            auto& control = controllers[i];
            const auto top = formHeight + controllerRowHeight * static_cast<float>(i);
            control.caption = {1, top, static_cast<float>(width), 18};
            control.field = {4, top + 19, static_cast<float>(width - 6), 24};
            control.label.frame = native(inset(control.caption));
            if (control.text) control.text->attach(parent, control.field, {}, ClassicTextInput::Host::peer);
            else control.choice.frame = native(control.field);
        }
        redraw();
    }

    bool handleKey(NSEvent* event) {
        if (event.window != root.window || popup.visible() || event.charactersIgnoringModifiers.length != 1) return false;
        const auto key = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto flags = event.modifierFlags;
        const bool shift = flags & NSEventModifierFlagShift, control = flags & NSEventModifierFlagControl;
        const bool option = flags & NSEventModifierFlagOption, shortcut = flags & NSEventModifierFlagCommand;
        const auto responder = root.window.firstResponder;
        const auto selected = std::ranges::find_if(controllers, [responder](const auto& control) {
            return control.choice && control.choice == responder;
        });
        if (!control && !shortcut) {
            const bool heading = responder == tabs[labels.page.selectedTab];
            if (!option && (key == '\t' || key == NSBackTabCharacter)) {
                const bool backwards = shift || key == NSBackTabCharacter;
                const auto count = static_cast<int>(numbers.size());
                if (heading) advance(backwards ? controllerPosition(controllers.size()) : -1, backwards);
                else if (responder == shape) advance(count, backwards);
                else if (responder == flips[0]) advance(count + 1, backwards);
                else if (responder == flips[1]) advance(count + 2, backwards);
                else if (selected != controllers.end()) advance(controllerPosition(static_cast<std::size_t>(selected - controllers.begin())), backwards);
                else return false;
                return true;
            }
            if (heading && !shift && !option && labels.page.arrowNavigation
                && (key == NSLeftArrowFunctionKey || key == NSRightArrowFunctionKey)) {
                const auto next = static_cast<int>(labels.page.selectedTab) + (key == NSLeftArrowFunctionKey ? -1 : 1);
                if (next >= 0 && static_cast<std::size_t>(next) < tabs.size()) openTab(static_cast<std::size_t>(next), true);
                return true;
            }
            if (!shift && ((!option && (key == ' ' || key == '\r' || key == NSEnterCharacter || key == NSF4FunctionKey))
                || (option && key == NSDownArrowFunctionKey))) {
                if (responder == shape) {
                    openShape(false);
                    return true;
                }
                if (selected != controllers.end()) {
                    openControllerList(static_cast<std::size_t>(selected - controllers.begin()), false);
                    return true;
                }
            }
        }
        const bool editing = std::ranges::any_of(numbers, [](const auto& n) { return n.input->focused(); })
            || std::ranges::any_of(controllers, [](const auto& c) { return c.text && c.text->focused(); });
        return command && (key == NSF1FunctionKey || key == NSF11FunctionKey || (!editing && (shortcut || key == 0x1b)))
            && command({key, shift, control, option, shortcut});
    }

    void* attach(NSView* host) {
        if (root.superview != host) {
            root.frame = host.bounds;
            root.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
            [host addSubview:root];
            scroll.attach(root);
        }
        if (!monitor) monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return handleKey(event) ? nil : event; }];
        layout();
        return tabs[labels.page.selectedTab];
    }

    void detach() {
        updating = true;
        closeChoice();
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        for (auto& number : numbers) number.input->detach();
        for (auto& control : controllers) if (control.text) control.text->detach(false);
        scroll.stopTracking();
        face.detach();
        background.detach();
        [root removeFromSuperview];
        updating = false;
    }

    void redraw() {
        background.invalidate(bounds);
        face.invalidate(body);
    }

    void paintTabs(sequence::Painter& p) const {
        paintPropertyPage(p, {7, 32, bounds.width - 14, bounds.height - 36});
        p.fill({7, 31, bounds.width - 14, 1}, 0xffffffff);
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto& text = labels.page.tabs[i].title;
            paintPropertyTab(p, tabFrames[i], {text, classicDialogCaptionHeight(text, 12, propertyTabJapaneseHeight),
                6, i == labels.page.selectedTab, true, tabs[i]->pressed == YES, root.window.firstResponder == tabs[i], false});
        }
        scroll.paintBar(p);
    }

    void paintBody(sequence::Painter& p) const {
        p.outline(outline, 0xffa0a0a0);
        for (std::size_t i = 0; i < captions.size(); ++i)
            p.text(captionFrames[i], caption(i), sequence::Font::caption, 11, 0xff000000, sequence::TextAlignment::left, 0.7f, true);
        for (const auto& number : numbers) {
            paintPropertyNumberBevel(p, number.frame, state.editable, 0xffd4d0c8);
            for (std::size_t i = 0; i < number.arrows.size(); ++i)
                paintPropertySpin(p, number.arrow(i), i == 0, state.editable, number.arrows[i]->pressed == YES);
        }
        const auto selected = shapeCaption();
        paintClassicCombo(p, shapeFrame, {.caption = selected, .textHeight = classicDialogCaptionHeight(selected, 11, 10.6f),
            .background = state.editable ? 0xffffffffu : 0xfff0f0f0u, .arrowInk = state.editable ? 0xff000000u : 0xff808080u,
            .enabled = state.editable, .pressed = shape->pressed == YES, .focused = root.window.firstResponder == shape,
            .popupOpen = popup.visible(), .highlightFocusedValue = false});
        for (std::size_t i = 0; i < flips.size(); ++i) {
            const auto& title = i == 0 ? labels.vertical : labels.horizontal;
            auto* control = flips[i];
            paintClassicButton(p, flipFrames[i], {title, classicDialogCaptionHeight(title, 11, 9), control.enabled,
                control->hovered == YES, control->pressed == YES, false, root.window.firstResponder == control});
        }
        for (std::size_t i = 0; i < controllers.size(); ++i) {
            const auto& control = controllers[i];
            const auto& row = state.controllerRows[i];
            const auto& r = control.caption;
            p.text({r.x + 5, r.y + 1, r.width - 10, r.height - 2}, row.title,
                sequence::Font::caption, classicDialogCaptionHeight(row.title, 12, 11), 0xff000000,
                sequence::TextAlignment::left, 0.7f, true);
            if (!control.choice) continue;
            const auto value = controllerCaption(i);
            paintClassicCombo(p, control.field, {.caption = value, .textHeight = classicDialogCaptionHeight(value, 11, 10.6f),
                .background = row.enabled ? 0xffffffffu : 0xfff0f0f0u,
                .arrowInk = row.enabled ? 0xff000000u : 0xff808080u, .enabled = row.enabled,
                .focused = row.enabled && root.window.firstResponder == control.choice, .popupOpen = openController == i});
        }
    }
};

NativeCurveProperties::NativeCurveProperties(Labels labels, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions), [this](Key key) { return commandKey && commandKey(key); })) {}
NativeCurveProperties::~NativeCurveProperties() = default;
void NativeCurveProperties::update(State state, bool reset) { impl_->update(std::move(state), reset); }
bool NativeCurveProperties::snapshotChoices(const char* path) const { return impl_->popup.writePNG(path); }
void* NativeCurveProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativeCurveProperties::detach() { impl_->detach(); }

}
