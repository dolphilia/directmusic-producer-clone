#include "NativePatternTrackPartProperties.h"

#include "NativeWavePropertyTabs_mac.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicChoicePopup.h"
#include "../appearance/ClassicComboPaint.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/ClassicVerticalScrollArea.h"
#include "../appearance/PropertyNumberInput.h"

namespace {
using Region = desktop::sequence::Rect;
NSRect native(Region area) { return NSMakeRect(area.x, area.y, area.width, area.height); }
NSString* native(const std::string& text) { return [NSString stringWithUTF8String:text.c_str()]; }
constexpr Region inset(Region area) { return {area.x + 1, area.y + 1, area.width - 2, area.height - 2}; }
constexpr std::array numberFrames{Region{213, 6, 36, 17}, Region{39, 59, 54, 17}, Region{148, 59, 56, 17}};
constexpr std::array buttonFrames{Region{8, 102, 124, 17}, Region{8, 119, 118, 18}, Region{142, 102, 85, 17}, Region{142, 120, 85, 17}};
constexpr std::array captionFrames{Region{8, 6, 35, 17}, Region{162, 6, 51, 17}, Region{11, 59, 28, 17},
    Region{115, 59, 33, 17}, Region{238, 41, 45, 17}, Region{238, 59, 28, 17}};
constexpr Region automaticFrame{10, 40, 214, 17}, meterFrame{8, 85, 124, 17};
constexpr std::array choiceRows{10, 5, 7, 4};
}

@interface ProducerPatternTrackPartView : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerPatternTrackPartView
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

namespace desktop {

struct NativePatternTrackPartProperties::Impl {
    Labels labels;
    Actions actions;
    State state;
    std::function<bool(Key)> command;
    ProducerPatternTrackPartView* root = [ProducerPatternTrackPartView new];
    id monitor = nil;
    Region bounds{}, body{}, noticeFrame{};
    std::array<Region, textCount> textFrames{};
    std::array<Region, choiceCount> choiceFrames{}, groupFrames{};
    std::array<std::unique_ptr<ClassicTextInput>, textCount> names;
    std::array<std::unique_ptr<PropertyNumberInput>, numberCount> numbers;
    std::array<std::array<ProducerClassicExactButton*, 2>, numberCount> spins{};
    std::array<ProducerClassicExactButton*, buttonCount> buttons{};
    std::array<ProducerClassicDialogChoice*, choiceCount> choices{};
    std::array<NSTextField*, captionFrames.size()> captions{};
    ProducerClassicDialogCheckBox* automatic = nil;
    NSTextField* meter = nil;
    NSTextField* notice = nil;
    ClassicChoicePopup popup;
    Choice openChoice = choiceCount;
    ClassicVerticalScrollArea scroll{[this] { border.invalidate(bounds); }, "Vertical Scroll", {}, 0, 18};
    sequence::View border{[this](auto& painter) { tabs.paint(painter, bounds); scroll.paintBar(painter); }, {
        .unavailableMessage = "Pattern Part properties unavailable", .failureVariable = "PRODUCER_PATTERN_PART_INPUT_SURFACE_FAILURE",
        .surfaceName = "Pattern Track Part properties", .stackBelowSubviews = true}};
    sequence::View surface{[this](auto& painter) { paint(painter); }, {
        .surfaceName = "Pattern Track Part body", .stackBelowSubviews = true}};
    WavePropertyTabStrip tabs{root, labels.tabs, actions.openTab, [this] { redraw(); }};

    Impl(Labels namesToUse, Actions callbacks, std::function<bool(Key)> dispatch)
        : labels(std::move(namesToUse)), actions(std::move(callbacks)), command(std::move(dispatch)) {
        for (std::size_t i = 0; i < names.size(); ++i) {
            const auto field = static_cast<Text>(i);
            const auto submit = [this, field](const std::string& text) {
                if (canRename(field) && actions.editText && text != state.names[field]) actions.editText(field, text);
            };
            names[i] = std::make_unique<ClassicTextInput>(labels.names[i], "", ClassicTextInput::Actions{
                .submit = submit, .cancel = [this, i](bool restore) { if (restore) names[i]->setText(state.names[i]); },
                .tab = [this, i](bool backwards) { advance(i ? 2 : 0, backwards); }, .blur = submit},
                ClassicTextInput::Style{.size = 11, .textInset = {3, 0}, .editingInset = {2, 0},
                    .border = ClassicTextInput::Border::simpleInset});
        }
        for (std::size_t i = 0; i < numbers.size(); ++i) {
            const auto field = static_cast<Number>(i);
            const auto submit = [this, field](const std::string& text, int delta) {
                if (numberEnabled(field) && actions.editNumber && (delta || text != state.numbers[field]))
                    actions.editNumber(field, text, delta);
                numbers[field]->update(state.numbers[field], numberEnabled(field), false);
            };
            numbers[i] = std::make_unique<PropertyNumberInput>(labels.numbers[i], i == channel ? 10 : 7,
                PropertyNumberInput::Actions{
                    .submit = submit, .cancel = [this, field] { numbers[field]->update(state.numbers[field], numberEnabled(field), false); },
                    .tab = [this, i](bool backwards) { advance(i == channel ? 1 : static_cast<int>(3 + i), backwards); },
                    .focusChanged = [this] { redraw(); }, .blur = [submit](const auto& text) { submit(text, 0); },
                    .submitOnTab = false, .handlesTabKey = true},
                i == channel ? "0123456789" : "ABCDEFGabcdefbB#0123456789 ", 10.5f, sequence::Point{2, 0});
            for (std::size_t side = 0; side < 2; ++side) {
                auto* spin = button([ProducerClassicExactButton new], (side ? "Decrease " : "Increase ") + labels.numbers[i],
                    [this, i, side] { numbers[i]->spin(side ? -1 : 1); });
                spin->preservesMouseFocus = YES;
                spins[i][side] = spin;
            }
        }
        for (std::size_t i = 0; i < buttons.size(); ++i) {
            buttons[i] = button([ProducerClassicExactButton new], labels.buttons[i], [this, i] {
                if (state.available && actions.open) actions.open(static_cast<Button>(i), root);
            });
        }
        for (std::size_t i = 0; i < choices.size(); ++i) {
            auto* control = button([ProducerClassicDialogChoice new], "", [this, i] { showChoices(static_cast<Choice>(i), false); });
            control->openOnMouseDown = [this, i] { showChoices(static_cast<Choice>(i), true); };
            control->selectedCaption = [this, i] { return state.selections[i].caption; };
            choices[i] = control;
        }
        automatic = button([ProducerClassicDialogCheckBox new], labels.automatic, [this] {
            if (state.available && actions.setAutomatic) actions.setAutomatic(!state.automatic);
        });
        for (std::size_t i = 0; i < captions.size(); ++i)
            captions[i] = addClassicDialogLabel(documentView(), inset(captionFrames[i]), labels.captions[i].c_str());
        meter = addClassicDialogLabel(documentView(), inset(meterFrame), "");
        notice = addClassicDialogLabel(documentView(), {}, "");
        scroll.setAccessibleArrows(20);
        root->layout = [this] { layout(); };
    }

    ~Impl() {
        detach();
        root->layout = {};
        [root release];
    }

    NSView* documentView() const { return static_cast<NSView*>(scroll.documentView()); }

    template<typename Control>
    Control* button(Control* control, const std::string& title, std::function<void()> activate) {
        control.title = native(title);
        control.buttonType = NSButtonTypeMomentaryPushIn;
        control.focusRingType = NSFocusRingTypeNone;
        control.target = control;
        control.action = @selector(invoke:);
        control->activate = std::move(activate);
        control->redraw = [this] { redraw(); };
        [documentView() addSubview:control];
        [control release];
        return control;
    }

    bool canRename(Text field) const { return state.available && (field == name || state.renameChannel); }
    bool numberEnabled(Number field) const { return state.available && (field == channel ? state.numericChannel : !state.automatic); }

    void showChoices(Choice field, bool mouseDown) {
        if (!state.available || popup.visible()) return;
        auto* control = choices[field];
        const auto& selection = state.selections[field];
        if (selection.options.empty()) return;
        std::vector<ClassicPopupItem> rows;
        for (const auto& option : selection.options)
            rows.push_back({option.id, option.name, 11, true});
        const auto area = choiceFrames[field];
        reveal(area);
        [root.window makeFirstResponder:control];
        if (popup.open(documentView(), {.anchor = area, .rowHeight = 13, .minimumWidth = static_cast<int>(area.width),
            .selectedId = selection.selected, .selectionColour = 0xff0078d7, .failureVariable = "PRODUCER_COMBO_POPUP_SURFACE_FAILURE",
            .style = ClassicPopupStyle::compactList, .maximumVisibleRows = choiceRows[field],
            .accessibilityLabel = selection.title, .openedOnMouseDown = mouseDown}, std::move(rows), [this, field, control](int id) {
                openChoice = choiceCount;
                [control setChoiceExpanded:NO];
                if (state.available && root.window.isVisible) {
                    [root.window makeFirstResponder:control];
                    if (id > 0 && id != state.selections[field].selected && actions.choose) actions.choose(field, id);
                }
                redraw();
            })) {
            openChoice = field;
            [control setChoiceExpanded:YES];
        }
        redraw();
    }

    void closeChoices() {
        if (openChoice == choiceCount) return;
        [choices[openChoice] setChoiceExpanded:NO];
        openChoice = choiceCount;
        popup.close();
    }

    void update(State next, bool reset) {
        const auto old = std::exchange(state, std::move(next));
        if (openChoice != choiceCount && (reset || !state.available || state.selections[openChoice] != old.selections[openChoice]))
            closeChoices();
        if (reset) scroll.scrollTo(0);
        for (std::size_t i = 0; i < names.size(); ++i) {
            if (reset || !names[i]->focused() || state.names[i] != old.names[i]) names[i]->setText(state.names[i]);
            names[i]->setEditable(canRename(static_cast<Text>(i)));
        }
        for (std::size_t i = 0; i < numbers.size(); ++i) {
            const auto enabled = numberEnabled(static_cast<Number>(i));
            numbers[i]->update(state.numbers[i], enabled, !reset && state.numbers[i] == old.numbers[i]);
            for (auto* spin : spins[i]) spin.enabled = enabled;
        }
        for (std::size_t i = 0; i < choices.size(); ++i) {
            choices[i].title = native(state.selections[i].title);
            choices[i].enabled = state.available && !state.selections[i].options.empty();
        }
        buttons[length].title = native(state.length);
        buttons[length].toolTip = native(state.lengthTooltip);
        automatic.state = state.automatic ? NSControlStateValueOn : NSControlStateValueOff;
        meter.stringValue = native(state.meter);
        notice.stringValue = native(state.notice);
        if (old.available != state.available) layout();
        redraw();
    }

    void reveal(Region area) {
        const auto offset = scroll.offset();
        const auto height = scroll.viewport().height;
        if (area.y < offset) scroll.scrollTo(area.y);
        else if (area.bottom() > offset + height) scroll.scrollTo(area.bottom() - height);
    }

    static constexpr std::array buttonOrder{unselectedColour, selectedColour, length, details};
    static constexpr int firstChoice = 6, firstButton = 10, stopCount = 14;

    bool focus(int stop) {
        if (!state.available) return false;
        if (stop == 0 || stop == 2) {
            const auto field = stop == 0 ? name : channelName;
            if (!canRename(field)) return false;
            reveal(textFrames[field]);
            return names[field]->focus();
        }
        if (stop == 3) { reveal(automaticFrame); return [root.window makeFirstResponder:automatic]; }
        if (stop < firstChoice) {
            const auto field = stop == 1 ? channel : stop == 4 ? inversionLow : inversionHigh;
            if (!numberEnabled(field)) return false;
            reveal(numberFrames[field]);
            numbers[field]->focus();
            return numbers[field]->focused();
        }
        if (stop < firstButton) {
            const auto field = static_cast<std::size_t>(stop - firstChoice);
            if (!choices[field].enabled) return false;
            reveal(choiceFrames[field]);
            return [root.window makeFirstResponder:choices[field]];
        }
        const auto field = buttonOrder[static_cast<std::size_t>(stop - firstButton)];
        reveal(buttonFrames[field]);
        return [root.window makeFirstResponder:buttons[field]];
    }

    void advance(int stop, bool backwards) {
        const auto step = backwards ? -1 : 1;
        for (auto i = stop + step; i >= 0 && i < stopCount; i += step)
            if (focus(i)) return;
        [root.window makeFirstResponder:tabs.active()];
    }

    bool keyDown(NSEvent* event) {
        if (event.window != root.window || popup.visible() || event.charactersIgnoringModifiers.length != 1) return false;
        const auto key = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto flags = event.modifierFlags;
        const bool shift = flags & NSEventModifierFlagShift, control = flags & NSEventModifierFlagControl;
        const bool option = flags & NSEventModifierFlagOption, shortcut = flags & NSEventModifierFlagCommand;
        const auto responder = root.window.firstResponder;
        if (!control && !shortcut && !shift) {
            if (!option && responder == tabs.active() && (key == NSLeftArrowFunctionKey || key == NSRightArrowFunctionKey)) {
                tabs.move(key == NSLeftArrowFunctionKey);
                return true;
            }
            const auto choice = std::ranges::find(choices, responder);
            if (choice != choices.end() && ((!option && (key == '\r' || key == ' ' || key == NSF4FunctionKey))
                || (option && key == NSDownArrowFunctionKey))) {
                showChoices(static_cast<Choice>(choice - choices.begin()), false);
                return true;
            }
        }
        if (!control && !option && !shortcut && (key == '\t' || key == NSBackTabCharacter)) {
            const bool backwards = shift || key == NSBackTabCharacter;
            if (responder == tabs.active()) { advance(backwards ? stopCount : -1, backwards); return true; }
            if (responder == automatic) { advance(3, backwards); return true; }
            const auto choice = std::ranges::find(choices, responder);
            if (choice != choices.end()) { advance(firstChoice + static_cast<int>(choice - choices.begin()), backwards); return true; }
            for (std::size_t i = 0; i < buttonOrder.size(); ++i) if (responder == buttons[buttonOrder[i]]) {
                advance(firstButton + static_cast<int>(i), backwards);
                return true;
            }
        }
        const auto focused = [](const auto& input) { return input->focused(); };
        const auto editing = std::ranges::any_of(names, focused) || std::ranges::any_of(numbers, focused);
        return command && (key == NSF1FunctionKey || key == NSF11FunctionKey || (!editing && (shortcut || key == 0x1b)))
            && command({key, shift, control, option, shortcut});
    }

    static Region spinFrame(std::size_t field, std::size_t side) {
        const auto frame = numberFrames[field];
        return {frame.right(), frame.y + (side ? 8.0f : 0.0f), 15, side ? 9.0f : 8.0f};
    }

    void layout() {
        if (!root.window) return;
        bounds = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        const auto height = state.available ? 138.0f : 36.0f;
        tabs.layout(bounds.width);
        scroll.setFrame({7, 32, bounds.width - 14, std::max(1.0f, bounds.height - 37)}, height);
        const auto width = scroll.viewport().width;
        body = {0, 0, width, height};
        textFrames = {Region{43, 6, 111, 17}, Region{269, 6, width - 276, 17}};
        groupFrames = {Region{6, 29, 222, 51}, Region{232, 29, width - 234, 51},
            Region{242, 85, width - 244, 53}, Region{134, 85, 101, 53}};
        choiceFrames = {Region{282, 41, width - 289, 17}, Region{263, 59, width - 270, 17},
            Region{248, 102, width - 255, 17}, Region{248, 120, width - 255, 17}};
        noticeFrame = {16, 13, width - 32, 23};
        notice.frame = native(noticeFrame);
        notice.hidden = state.available;
        automatic.frame = native(automaticFrame);
        automatic.hidden = meter.hidden = !state.available;
        for (auto* caption : captions) caption.hidden = !state.available;
        for (std::size_t i = 0; i < buttons.size(); ++i) {
            buttons[i].frame = native(buttonFrames[i]);
            buttons[i].hidden = !state.available;
        }
        for (std::size_t i = 0; i < choices.size(); ++i) {
            choices[i].frame = native(choiceFrames[i]);
            choices[i].hidden = !state.available;
        }
        for (std::size_t i = 0; i < numbers.size(); ++i) {
            for (std::size_t side = 0; side < 2; ++side) {
                spins[i][side].frame = native(spinFrame(i, side));
                spins[i][side].hidden = !state.available;
            }
            if (state.available) numbers[i]->attach(documentView(), inset(numberFrames[i]), body, PropertyNumberInput::Host::parent);
            else numbers[i]->detach();
        }
        for (std::size_t i = 0; i < names.size(); ++i) {
            if (state.available) names[i]->attach(documentView(), textFrames[i], body, ClassicTextInput::Host::peer);
            else names[i]->detach(false);
        }
        border.attach(root, bounds);
        surface.attach(documentView(), body);
        redraw();
    }

    void paint(sequence::Painter& painter) const {
        const auto caption = [&](Region area, const std::string& text) {
            painter.text({area.x + 5, area.y + 1, area.width - 10, area.height - 2}, text, sequence::Font::caption,
                classicDialogCaptionHeight(text, 11, 9), 0xff000000, sequence::TextAlignment::left, 0.7f, true);
        };
        if (!state.available) { caption(noticeFrame, state.notice); return; }
        const auto responder = root.window.firstResponder;
        for (std::size_t i = 0; i < groupFrames.size(); ++i) paintPropertyFrame(painter, groupFrames[i], labels.groups[i]);
        for (std::size_t i = 0; i < captions.size(); ++i) caption(captionFrames[i], labels.captions[i]);
        caption(meterFrame, state.meter);
        paintPropertyCheck(painter, automaticFrame, labels.automatic, classicDialogCaptionHeight(labels.automatic, 11, 9),
            true, state.automatic, automatic->pressed == YES, responder == automatic);
        for (std::size_t i = 0; i < numbers.size(); ++i) {
            const auto active = numberEnabled(static_cast<Number>(i));
            paintPropertyNumberBevel(painter, numberFrames[i], active, 0xffd4d0c8);
            for (std::size_t side = 0; side < 2; ++side)
                paintPropertySpin(painter, spinFrame(i, side), side == 0, active, spins[i][side]->pressed == YES);
        }
        for (std::size_t i = 0; i < choices.size(); ++i) {
            auto* control = choices[i];
            const auto& value = state.selections[i].caption;
            paintClassicCombo(painter, choiceFrames[i], {.caption = value, .textHeight = classicDialogCaptionHeight(value, 11, 10.6f),
                .enabled = control.enabled == YES, .pressed = control->pressed == YES, .focused = responder == control,
                .popupOpen = openChoice == i});
        }
        for (std::size_t i = 0; i < buttons.size(); ++i) {
            const auto& text = i == length ? state.length : labels.buttons[i];
            auto* control = buttons[i];
            paintClassicButton(painter, buttonFrames[i], {text, classicDialogCaptionHeight(text, 11, 9), true,
                control->hovered == YES, control->pressed == YES, false, responder == control});
        }
    }

    void* attach(NSView* host) {
        if (root.superview != host) {
            root.frame = host.bounds;
            root.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
            [host addSubview:root];
            scroll.attach(root);
        }
        if (!monitor) monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return keyDown(event) ? nil : event; }];
        layout();
        return tabs.active();
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        closeChoices();
        for (auto& text : names) text->detach(false);
        for (auto& field : numbers) field->detach();
        scroll.stopTracking();
        surface.detach();
        border.detach();
        [root removeFromSuperview];
    }

    void redraw() { border.invalidate(bounds); surface.invalidate(body); }
};

NativePatternTrackPartProperties::NativePatternTrackPartProperties(Labels labels, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions), [this](Key key) {
        return commandKey && commandKey(key);
    })) {}
NativePatternTrackPartProperties::~NativePatternTrackPartProperties() = default;
void NativePatternTrackPartProperties::update(State state, bool reset) { impl_->update(std::move(state), reset); }
void NativePatternTrackPartProperties::focusFirst() { impl_->advance(-1, false); }
void NativePatternTrackPartProperties::focusButton(Button button) {
    const auto found = std::ranges::find(Impl::buttonOrder, button);
    if (found != Impl::buttonOrder.end()) impl_->focus(Impl::firstButton + static_cast<int>(found - Impl::buttonOrder.begin()));
}
bool NativePatternTrackPartProperties::snapshotChoices(const char* path) const { return impl_->popup.writePNG(path); }
void* NativePatternTrackPartProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativePatternTrackPartProperties::detach() { impl_->detach(); }

}
