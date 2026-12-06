#include "NativeSegmentOverviewProperties.h"

#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/ClassicVerticalScrollArea.h"
#include "../appearance/PropertyFrame.h"
#include "../appearance/PropertyNumberInput.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {
using Region = desktop::sequence::Rect;
NSRect native(Region r) { return NSMakeRect(r.x, r.y, r.width, r.height); }
NSString* native(const std::string& title) { return [NSString stringWithUTF8String:title.c_str()]; }
Region inset(Region r, float x, float y) { return {r.x + x, r.y + y, r.width - 2*x, r.height - 2*y}; }
}

@interface ProducerSegmentOverviewView : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerSegmentOverviewView
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

@interface ProducerSegmentOverviewCheckBox : ProducerClassicDialogCheckBox
@end

@implementation ProducerSegmentOverviewCheckBox
- (NSRect)accessibilityFrame {
    return [self.window convertRectToScreen:[self convertRect:self.bounds toView:nil]];
}
@end

namespace desktop {

struct NativeSegmentOverviewProperties::Impl {
    enum Stop { nameStop, lengthStop, firstNumeric, extendStop = firstNumeric + numberFields, pathStop, tempoStop };
    struct Label {
        NSTextField* view = nil;
        std::string text;
        Region frame{};
        float height;
        bool padded;
        void place(Region region, bool enabled = true) {
            frame = region;
            view.frame = NSInsetRect(native(frame), 1, 1);
            view.enabled = enabled;
        }
        void paint(sequence::Painter& p) const {
            p.text(padded ? inset(frame, 5, 1) : frame, text, sequence::Font::caption,
                classicDialogCaptionHeight(text, height, std::min(height, 11.0f)), view.enabled ? 0xff000000 : 0xff777777,
                sequence::TextAlignment::left, 0.7f, true);
        }
    };

    Labels labels;
    Actions actions;
    std::function<bool(Key)> command;
    State state;
    ProducerSegmentOverviewView* root = [ProducerSegmentOverviewView new];
    std::vector<ProducerClassicExactButton*> tabs;
    std::vector<Region> tabFrames;
    ProducerClassicExactButton* length = nil;
    ProducerSegmentOverviewCheckBox* extend = nil;
    ProducerSegmentOverviewCheckBox* path = nil;
    Label nameLabel{}, lengthLabel{}, startAt{}, meterGroup{}, tempoLabel{}, error{};
    std::array<Label, startFields> positionLabels{};
    std::unique_ptr<ClassicTextInput> name, tempo;
    std::array<std::unique_ptr<PropertyNumberInput>, numberFields> numbers;
    std::array<std::array<ProducerClassicSpinButton*, 2>, numberFields> spins{};
    std::array<Region, numberFields> numberFrames{};
    Region bounds{}, body{}, group{}, nameFrame{}, tempoFrame{}, lengthFrame{}, extendFrame{}, pathFrame{};
    ClassicVerticalScrollArea scroll{[this] { frame.invalidate(bounds); }, labels.scrollbar, {}, 0, 18};
    bool updating = false;
    id keyboard = nil;
    sequence::View frame{[this](auto& p) { paintFrame(p); }, {
        .unavailableMessage = "Segment overview unavailable", .failureVariable = "PRODUCER_SEGMENT_OVERVIEW_SURFACE_FAILURE",
        .surfaceName = "Segment overview", .stackBelowSubviews = true}};
    sequence::View content{[this](auto& p) { paintBody(p); }, {
        .unavailableMessage = "Segment Start properties unavailable", .failureVariable = "PRODUCER_SEGMENT_START_SURFACE_FAILURE",
        .surfaceName = "Segment Start properties", .stackBelowSubviews = true}};

    Impl(Labels config, Actions handlers, std::function<bool(Key)> dispatch)
        : labels(std::move(config)), actions(std::move(handlers)), command(std::move(dispatch)) {
        tabFrames.resize(labels.tabs.size());
        for (std::size_t i = 0; i < labels.tabs.size(); ++i)
            tabs.push_back(button([ProducerClassicExactButton new], root, labels.tabs[i].title, [this, i] { openTab(i, false); }));
        tabs[labels.segmentTab].state = NSControlStateValueOn;
        [tabs[labels.segmentTab] setAccessibilitySelected:YES];

        auto* parent = static_cast<NSView*>(scroll.documentView());
        const auto caption = [&](const std::string& text, float height = 12, bool padded = true) {
            return Label{addClassicDialogLabel(parent, {}, text.c_str()), text, {}, height, padded};
        };
        nameLabel = caption(labels.name);
        lengthLabel = caption(labels.length);
        startAt = caption(labels.startAt, 11);
        meterGroup = caption(labels.meterGroup, 11);
        tempoLabel = caption(labels.tempo);
        error = caption({}, 12);
        for (std::size_t i = 0; i < positionLabels.size(); ++i) positionLabels[i] = caption(labels.positions[i], 10.5f, false);
        length = button([ProducerClassicExactButton new], parent, labels.length, [this] {
            if (!updating && state.timingEditable && actions.openLength) {
                focusLength();
                actions.openLength(root);
            }
        });
        extend = button([ProducerSegmentOverviewCheckBox new], parent, labels.extend, [this] {
            if (!updating && state.timingEditable && actions.setExtend) actions.setExtend(!state.extend);
        });
        path = button([ProducerSegmentOverviewCheckBox new], parent, labels.embeddedAudioPath, [this] {
            if (!updating && state.hasEmbeddedAudioPath && actions.setEmbeddedAudioPath)
                actions.setEmbeddedAudioPath(!state.useEmbeddedAudioPath);
        });

        const ClassicTextInput::Style editStyle{.size = 10.5f, .textInset = {5, 0}, .editingInset = {4, 0},
            .border = ClassicTextInput::Border::none, .centreUnfocusedText = true};
        const auto enterName = [this](const std::string& text) { submitText(true, text); };
        name = std::make_unique<ClassicTextInput>(labels.name, "", ClassicTextInput::Actions{
            .submit = enterName, .cancel = [this](bool restore) { if (restore) name->setText(state.name); },
            .tab = [this](bool backwards) { focusFrom(nameStop, backwards); }, .blur = enterName}, editStyle);
        tempo = std::make_unique<ClassicTextInput>(labels.tempo, "", ClassicTextInput::Actions{
            .submit = [this](const auto& text) { submitText(false, text); },
            .cancel = [this](bool restore) { if (restore) tempo->setText(state.tempo); },
            .tab = [this](bool backwards) { focusFrom(tempoStop, backwards); }}, editStyle);
        for (std::size_t i = 0; i < numbers.size(); ++i) {
            numbers[i] = std::make_unique<PropertyNumberInput>(labels.inputs[i], i < startFields ? 10 : 2,
                PropertyNumberInput::Actions{
                    .submit = [this, i](const auto& text, int delta) {
                        if (!updating && root.window.isVisible && state.timingEditable && actions.changeNumber
                            && (delta || text != state.numbers[i])) actions.changeNumber(i, text, delta);
                    },
                    .cancel = [this] { if (!updating && actions.cancel) actions.cancel(); },
                    .tab = [this, i](bool backwards) { focusFrom(firstNumeric + static_cast<int>(i), backwards); },
                    .focusChanged = [this] { redraw(); }, .handlesTabKey = true}, "0123456789", 11, sequence::Point{2, 0});
            for (std::size_t side = 0; side < 2; ++side) {
                auto* spin = button([ProducerClassicSpinButton new], parent, side == 0 ? labels.increase[i] : labels.decrease[i],
                    [this, i, side] { if (focusNumber(i)) numbers[i]->spin(side == 0 ? 1 : -1); });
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
    Button* button(Button* view, NSView* parent, const std::string& title, std::function<void()> activate) {
        view.title = native(title);
        view.buttonType = NSButtonTypeMomentaryPushIn;
        view.focusRingType = NSFocusRingTypeNone;
        view.target = view;
        view.action = @selector(invoke:);
        view->activate = std::move(activate);
        view->redraw = [this] { redraw(); };
        [parent addSubview:view];
        [view release];
        return view;
    }

    void submitText(bool isName, const std::string& text) {
        if (updating || !root.window.isVisible) return;
        auto& submit = isName ? actions.rename : actions.changeTempo;
        const auto& previous = isName ? state.name : state.tempo;
        if (submit && text != previous) submit(text);
        if (root.superview) (isName ? name : tempo)->setText(isName ? state.name : state.tempo);
    }

    void update(State next, bool reset) {
        const auto previous = std::exchange(state, std::move(next));
        updating = true;
        if (reset || previous.name != state.name || !name->focused()) name->setText(state.name);
        if (reset || previous.tempo != state.tempo || !tempo->focused()) tempo->setText(state.tempo);
        for (std::size_t i = 0; i < numbers.size(); ++i) {
            numbers[i]->update(state.numbers[i], state.timingEditable, !reset && previous.numbers[i] == state.numbers[i]);
            for (auto* spin : spins[i]) spin.enabled = state.timingEditable;
        }
        length.title = native("Length " + state.length);
        length.enabled = state.timingEditable;
        extend.state = state.extend ? NSControlStateValueOn : NSControlStateValueOff;
        extend.enabled = state.timingEditable;
        path.state = state.useEmbeddedAudioPath ? NSControlStateValueOn : NSControlStateValueOff;
        path.enabled = state.hasEmbeddedAudioPath;
        error.text = state.error;
        error.view.stringValue = native(error.text);
        error.view.hidden = error.text.empty();
        if (reset) scroll.scrollTo(0);
        updating = false;
        layout();
    }

    void openTab(std::size_t index, bool keepTabFocus) {
        if (index == labels.segmentTab) focusControl(nameStop);
        else if (actions.openTab) actions.openTab(index, keepTabFocus);
    }

    void reveal(Region rect) {
        const auto offset = scroll.offset(), bottom = offset + scroll.viewport().height;
        if (rect.y < offset) scroll.scrollTo(rect.y);
        else if (rect.bottom() > bottom) scroll.scrollTo(rect.bottom() - scroll.viewport().height);
    }

    bool focusNumber(std::size_t field) {
        if (!state.timingEditable || !numbers[field]->attached()) return false;
        reveal(numberFrames[field]);
        numbers[field]->focus();
        return numbers[field]->focused();
    }

    void focusLength() { focusControl(lengthStop); }

    bool focusControl(int stop) {
        switch (stop) {
            case nameStop: reveal(nameFrame); return name->focus();
            case lengthStop:
                if (!length.enabled) return false;
                reveal(lengthFrame);
                return [root.window makeFirstResponder:length];
            case extendStop:
                if (!extend.enabled) return false;
                reveal(extendFrame);
                return [root.window makeFirstResponder:extend];
            case pathStop:
                if (!path.enabled) return false;
                reveal(pathFrame);
                return [root.window makeFirstResponder:path];
            case tempoStop: reveal(tempoFrame); return tempo->focus();
            default: return focusNumber(static_cast<std::size_t>(stop - firstNumeric));
        }
    }

    void focusFrom(int stop, bool backwards) {
        const int step = backwards ? -1 : 1;
        for (int i = stop + step; i >= 0 && i <= tempoStop; i += step)
            if (focusControl(i)) return;
        [root.window makeFirstResponder:tabs[labels.segmentTab]];
    }

    Region spinFrame(std::size_t field, std::size_t side) const {
        const auto area = numberFrames[field];
        return {area.right(), area.y + static_cast<float>(side)*8, 16, 8};
    }

    void layout() {
        if (!root.window) return;
        bounds = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        float total = 0;
        for (const auto& tab : labels.tabs) total += tab.width;
        const auto scale = total > 0 ? std::min(1.0f, (bounds.width - 14) / total) : 1.0f;
        float x = 7;
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto width = std::round(labels.tabs[i].width * scale);
            tabFrames[i] = {x, 9, width, 23};
            tabs[i].frame = native(tabFrames[i]);
            x += width;
        }

        constexpr float startX = 1, startY = 36;
        const float insetWidth = labels.arrowNavigation ? 11 : 8;
        const Region area{insetWidth, 32, bounds.width - 2*insetWidth, std::max(1.0f, bounds.height - 32 - insetWidth)};
        const auto width = std::max(80.0f, area.width - 18);
        const auto lengthWidth = std::min(106.0f, std::floor(width/3));
        nameLabel.place({1, 6, 42, 24});
        nameFrame = {45, 6, width - lengthWidth - 99, 24};
        lengthLabel.place({width - lengthWidth - 48, 6, 48, 24}, state.timingEditable);
        lengthFrame = {width - lengthWidth, 6, lengthWidth, 24};
        length.frame = native(lengthFrame);

        const bool compact = width < 340;
        const auto left = std::min(85.0f, std::floor(width/3));
        const auto cell = std::clamp(std::floor((width-left-12)/4), 26.0f, 60.0f);
        group = {startX + 7, startY + 10, width - 14, compact ? 77.0f : 58.0f};
        startAt.place({startX + 24, startY + 32, left - 26, 18}, state.timingEditable);
        for (std::size_t i = 0; i < positionLabels.size(); ++i) {
            const auto column = startX + left + static_cast<float>(i)*cell;
            positionLabels[i].place({column, startY + 18, cell - 5, 14}, state.timingEditable);
            numberFrames[i] = {column, startY + 32, cell - 24, 16};
        }
        meterGroup.place({startX + 24, startY + 50, 144, 16}, state.timingEditable);
        numberFrames[startFields] = {startX + 169, startY + 50, 22, 16};
        extendFrame = {startX + (compact ? 24 : 215), startY + (compact ? 67 : 47), 146, 20};
        pathFrame = {startX + 4, startY + (compact ? 89 : 70), width - 4, 22};
        extend.frame = native(extendFrame);
        path.frame = native(pathFrame);
        auto bottom = 40.0f + (compact ? 111 : 92);
        if (!state.error.empty()) {
            error.place({5, bottom - 4, area.width - 22, 36});
            bottom += 38;
        }
        tempoLabel.place({1, bottom, width, 18});
        tempoFrame = {4, bottom + 19, width - 6, 24};
        const auto height = bottom + 50;
        scroll.setFrame(area, height);
        body = {0, 0, scroll.viewport().width, height};

        auto* parent = static_cast<NSView*>(scroll.documentView());
        frame.attach(root, bounds);
        content.attach(parent, body);
        name->attach(parent, nameFrame, {}, ClassicTextInput::Host::peer);
        tempo->attach(parent, tempoFrame, {}, ClassicTextInput::Host::peer);
        for (std::size_t i = 0; i < numbers.size(); ++i) {
            numbers[i]->attach(parent, inset(numberFrames[i], 1, 1), {}, PropertyNumberInput::Host::parent);
            for (std::size_t side = 0; side < 2; ++side) spins[i][side].frame = native(spinFrame(i, side));
        }
        redraw();
    }

    bool handleKey(NSEvent* event) {
        if (event.window != root.window || event.charactersIgnoringModifiers.length != 1) return false;
        const auto key = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto flags = event.modifierFlags;
        const bool shift = flags & NSEventModifierFlagShift, control = flags & NSEventModifierFlagControl;
        const bool option = flags & NSEventModifierFlagOption, shortcut = flags & NSEventModifierFlagCommand;
        const auto responder = root.window.firstResponder;
        if (!(control || option || shortcut)) {
            if (labels.arrowNavigation && !shift && responder == tabs[labels.segmentTab]
                && (key == NSLeftArrowFunctionKey || key == NSRightArrowFunctionKey)) {
                const auto next = static_cast<int>(labels.segmentTab) + (key == NSLeftArrowFunctionKey ? -1 : 1);
                if (next >= 0 && static_cast<std::size_t>(next) < tabs.size()) openTab(static_cast<std::size_t>(next), true);
                return true;
            }
            if (!shift && responder == length && (key == '\r' || key == NSEnterCharacter)) {
                [length invoke:length];
                return true;
            }
            if (key == '\t' || key == NSBackTabCharacter) {
                const bool backwards = shift || key == NSBackTabCharacter;
                if (responder == length) focusFrom(lengthStop, backwards);
                else if (responder == extend) focusFrom(extendStop, backwards);
                else if (responder == path) focusFrom(pathStop, backwards);
                else if (responder == tabs[labels.segmentTab]) focusFrom(backwards ? tempoStop + 1 : -1, backwards);
                else return false;
                return true;
            }
        }
        const bool inNumber = std::ranges::any_of(numbers, [](const auto& number) { return number->focused(); });
        const bool inEdit = inNumber || name->focused() || tempo->focused();
        return command && (key == NSF1FunctionKey || key == NSF11FunctionKey ||
            (!inEdit && (shortcut || key == 0x1b))) && command({key, shift, control, option, shortcut});
    }

    void* attach(NSView* host) {
        if (root.superview != host) {
            root.frame = host.bounds;
            root.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
            [host addSubview:root];
            scroll.attach(root);
        }
        if (!keyboard) keyboard = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return handleKey(event) ? nil : event; }];
        layout();
        return tabs[labels.segmentTab];
    }

    void detach() {
        updating = true;
        if (keyboard) [NSEvent removeMonitor:std::exchange(keyboard, nil)];
        scroll.stopTracking();
        for (std::size_t i = 0; i < numbers.size(); ++i) {
            numbers[i]->detach();
            for (auto* spin : spins[i]) [spin stopRepeating];
        }
        name->detach(false);
        tempo->detach(false);
        frame.detach();
        content.detach();
        [root removeFromSuperview];
        updating = false;
    }

    void redraw() { frame.invalidate(bounds); content.invalidate(body); }

    void paintFrame(sequence::Painter& p) const {
        paintPropertyPage(p, {7, 32, bounds.width - 14, bounds.height - 36});
        p.fill({7, 31, bounds.width - 14, 1}, 0xffffffff);
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto& title = labels.tabs[i].title;
            paintPropertyTab(p, tabFrames[i], {title, classicDialogCaptionHeight(title, 12, propertyTabJapaneseHeight),
                6, i == labels.segmentTab, true, tabs[i]->pressed == YES, root.window.firstResponder == tabs[i], false});
        }
        scroll.paintBar(p);
    }

    void paintBody(sequence::Painter& p) const {
        const auto responder = root.window.firstResponder;
        nameLabel.paint(p);
        lengthLabel.paint(p);
        tempoLabel.paint(p);
        paintClassicButton(p, lengthFrame, {state.length, 12, length.enabled, length->hovered, length->pressed, false, responder == length});
        paintPropertyFrame(p, group, labels.start);
        startAt.paint(p);
        meterGroup.paint(p);
        for (const auto& label : positionLabels) label.paint(p);
        for (std::size_t i = 0; i < numbers.size(); ++i) {
            paintPropertyNumberBevel(p, numberFrames[i], state.timingEditable);
            for (std::size_t side = 0; side < 2; ++side)
                paintPropertySpin(p, spinFrame(i, side), side == 0, state.timingEditable, spins[i][side]->pressed == YES);
        }
        paintPropertyCheck(p, extendFrame, labels.extend, classicDialogCaptionHeight(labels.extend, 11, 9),
            extend.enabled, state.extend, extend->pressed, responder == extend);
        paintPropertyCheck(p, pathFrame, labels.embeddedAudioPath, classicDialogCaptionHeight(labels.embeddedAudioPath, 11, 9),
            path.enabled, state.useEmbeddedAudioPath, path->pressed, responder == path);
        if (!state.error.empty()) error.paint(p);
    }
};

NativeSegmentOverviewProperties::NativeSegmentOverviewProperties(Labels labels, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions),
        [this](Key key) { return commandKey && commandKey(key); })) {}
NativeSegmentOverviewProperties::~NativeSegmentOverviewProperties() = default;
void NativeSegmentOverviewProperties::update(State state, bool reset) { impl_->update(std::move(state), reset); }
void NativeSegmentOverviewProperties::focusLength() { impl_->focusLength(); }
void* NativeSegmentOverviewProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativeSegmentOverviewProperties::detach() { impl_->detach(); }

}
