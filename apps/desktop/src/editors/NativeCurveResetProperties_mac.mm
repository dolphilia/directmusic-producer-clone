#include "NativeCurveResetProperties.h"

#include "../appearance/ClassicDialogControls_mac.h"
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
Region inset(Region r) { return {r.x + 1, r.y + 1, r.width - 2, r.height - 2}; }
constexpr Region enableFrame{12, 5, 100, 16};
constexpr float bodyHeight = 128;
}

@interface ProducerCurveResetPropertiesRoot : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerCurveResetPropertiesRoot
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

@interface ProducerCurveResetCheck : ProducerClassicDialogCheckBox
@end

@implementation ProducerCurveResetCheck
- (NSRect)accessibilityFrame {
    return [self.window convertRectToScreen:[self convertRect:self.bounds toView:nil]];
}
@end

namespace desktop {

struct NativeCurveResetProperties::Impl {
    struct Field {
        std::unique_ptr<PropertyNumberInput> input;
        std::array<ProducerClassicExactButton*, 2> arrows{};
        Region frame{};
        Region spin(std::size_t index) const { return {frame.right(), frame.y + 8 * static_cast<float>(index), 15, 8}; }
    };
    Labels labels;
    Actions actions;
    std::function<bool(Key)> command;
    State state;
    ProducerCurveResetPropertiesRoot* root = [ProducerCurveResetPropertiesRoot new];
    ProducerCurveResetCheck* enable = nil;
    NSTextField* explanation = nil;
    std::array<NSTextField*, 6> captions{};
    std::array<Region, 6> captionFrames{};
    std::vector<ProducerClassicExactButton*> tabs;
    std::vector<Region> tabFrames;
    std::array<Field, 5> fields;
    Region bounds{}, body{}, outline{}, explanationFrame{};
    id monitor = nil;
    bool updating = false;
    ClassicVerticalScrollArea scroll{[this] { background.invalidate(bounds); }, labels.page.scrollbar, {}, 0, 18};
    sequence::View background{[this](auto& p) { paintTabs(p); }, {
        .surfaceName = "Curve Reset tabs", .stackBelowSubviews = true}};
    sequence::View face{[this](auto& p) { paintBody(p); }, {
        .unavailableMessage = "Curve Reset properties unavailable", .failureVariable = "PRODUCER_CURVE_PROPERTIES_SURFACE_FAILURE",
        .surfaceName = "Curve properties", .stackBelowSubviews = true}};

    Impl(Labels config, Actions handlers, std::function<bool(Key)> dispatch)
        : labels(std::move(config)), actions(std::move(handlers)), command(std::move(dispatch)) {
        tabFrames.resize(labels.page.tabs.size());
        for (std::size_t i = 0; i < labels.page.tabs.size(); ++i)
            tabs.push_back(button([ProducerClassicExactButton new], root, labels.page.tabs[i].title,
                [this, i] { selectTab(i, false); }));
        tabs[labels.page.selectedTab].state = NSControlStateValueOn;
        [tabs[labels.page.selectedTab] setAccessibilitySelected:YES];
        auto* parent = static_cast<NSView*>(scroll.documentView());
        for (std::size_t i = 0; i < captions.size(); ++i)
            captions[i] = addClassicDialogLabel(parent, {}, caption(i).c_str());
        enable = button([ProducerCurveResetCheck new], parent, labels.enable, [this] {
            if (state.editable && actions.enable) actions.enable(!state.resetEnabled);
            enable.state = state.resetEnabled ? NSControlStateValueOn : NSControlStateValueOff;
            redraw();
        });
        enable.frame = native(enableFrame);
        explanation = addClassicDialogLabel(parent, {}, "");
        constexpr std::array titles{"Reset Value", "Reset Duration Bar", "Reset Duration Beat", "Reset Duration Grid", "Reset Duration Tick"};
        for (std::size_t i = 0; i < fields.size(); ++i) {
            auto& field = fields[i];
            const auto apply = [this, i](const std::string& value, int delta) { submit(i, value, delta); };
            field.input = std::make_unique<PropertyNumberInput>(titles[i], 12, PropertyNumberInput::Actions{
                .submit = apply, .cancel = [this, i] { fields[i].input->update(state.values[i], numbersEnabled(), false); },
                .tab = [this, i](bool backwards) { advance(static_cast<int>(i + 1), backwards); },
                .focusChanged = [this] { redraw(); }, .blur = [apply](const auto& value) { apply(value, 0); },
                .submitOnTab = false, .handlesTabKey = true}, "0123456789-", 11, sequence::Point{2, 1});
            for (std::size_t j = 0; j < field.arrows.size(); ++j) {
                auto* arrow = button([ProducerClassicExactButton new], parent,
                    std::string(j == 0 ? "Increase " : "Decrease ") + titles[i],
                    [this, i, j] { fields[i].input->spin(j == 0 ? 1 : -1); });
                arrow->preservesMouseFocus = YES;
                field.arrows[j] = arrow;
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

    const std::string& caption(std::size_t index) const {
        if (index == 0) return labels.value;
        if (index == 1) return labels.duration;
        return labels.columns[index - 2];
    }

    bool numbersEnabled() const { return state.editable && state.resetEnabled; }

    void update(State next, bool reset) {
        updating = true;
        const auto previous = std::exchange(state, std::move(next));
        if (reset) scroll.scrollTo(0);
        enable.enabled = state.editable;
        enable.state = state.resetEnabled ? NSControlStateValueOn : NSControlStateValueOff;
        explanation.stringValue = [NSString stringWithUTF8String:state.explanation.c_str()];
        for (std::size_t i = 0; i < fields.size(); ++i) {
            auto& field = fields[i];
            field.input->update(state.values[i], numbersEnabled(), !reset && previous.values[i] == state.values[i]);
            for (auto* arrow : field.arrows) arrow.enabled = numbersEnabled();
        }
        updating = false;
        layout();
    }

    void submit(std::size_t index, const std::string& value, int delta) {
        if (updating || !root.superview || !numbersEnabled() || !actions.edit) return;
        if (delta || value != state.values[index]) actions.edit(index, value, delta);
        fields[index].input->update(state.values[index], numbersEnabled(), false);
        redraw();
    }

    void selectTab(std::size_t index, bool keepFocus) {
        if (index == labels.page.selectedTab) [root.window makeFirstResponder:tabs[index]];
        else if (const auto open = actions.openTab) open(index, keepFocus);
    }

    void advance(int from, bool backwards) {
        const auto step = backwards ? -1 : 1;
        for (auto index = from + step; index >= 0 && static_cast<std::size_t>(index) <= fields.size(); index += step) {
            if (index == 0 && enable.enabled) {
                scroll.scrollTo(0);
                [root.window makeFirstResponder:enable];
                return;
            }
            if (index > 0 && numbersEnabled()) {
                auto& field = fields[static_cast<std::size_t>(index - 1)];
                if (field.frame.y < scroll.offset()) scroll.scrollTo(field.frame.y);
                else if (field.frame.bottom() > scroll.offset() + scroll.viewport().height)
                    scroll.scrollTo(field.frame.bottom() - scroll.viewport().height);
                field.input->focus();
                return;
            }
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
        scroll.setFrame(viewport, bodyHeight);
        body = {0, 0, scroll.viewport().width, bodyHeight};
        const auto width = std::max(80, static_cast<int>(viewport.width) - 18);
        const auto cell = static_cast<float>(std::clamp((width - 101) / 4, 37, 64));
        outline = {4, 3, static_cast<float>(width - 8), 89};
        explanationFrame = {8, 94, static_cast<float>(width - 16), 31};
        explanation.frame = native(inset(explanationFrame));
        captionFrames[0] = {13, 25, 78, 16};
        captionFrames[1] = {13, 59, 78, 16};
        fields[0].frame = {91, 25, 43, 16};
        for (std::size_t column = 0; column < labels.columns.size(); ++column) {
            const auto left = 91 + static_cast<float>(column) * cell;
            captionFrames[column + 2] = {left, 44, cell - 6, 14};
            fields[column + 1].frame = {left, 59, cell - 21, 16};
        }
        auto* parent = static_cast<NSView*>(scroll.documentView());
        background.attach(root, bounds);
        face.attach(parent, body);
        for (std::size_t i = 0; i < captions.size(); ++i) captions[i].frame = native(inset(captionFrames[i]));
        for (auto& field : fields) {
            field.input->attach(parent, inset(field.frame), {}, PropertyNumberInput::Host::parent);
            for (std::size_t j = 0; j < field.arrows.size(); ++j) field.arrows[j].frame = native(field.spin(j));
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
        if (!control && !option && !shortcut) {
            const bool heading = responder == tabs[labels.page.selectedTab];
            if ((heading || responder == enable) && (key == '\t' || key == NSBackTabCharacter)) {
                const bool backwards = shift || key == NSBackTabCharacter;
                advance(heading ? (backwards ? static_cast<int>(fields.size() + 1) : -1) : 0, backwards);
                return true;
            }
            if (heading && !shift && labels.page.arrowNavigation && (key == NSLeftArrowFunctionKey || key == NSRightArrowFunctionKey)) {
                const auto next = static_cast<int>(labels.page.selectedTab) + (key == NSLeftArrowFunctionKey ? -1 : 1);
                if (next >= 0 && static_cast<std::size_t>(next) < tabs.size()) selectTab(static_cast<std::size_t>(next), true);
                return true;
            }
        }
        const bool editing = std::ranges::any_of(fields, [](const auto& field) { return field.input->focused(); });
        return command && (key == NSF1FunctionKey || key == NSF11FunctionKey || (!editing && (shortcut || key == 0x1b)))
            && command({key, shift, control, option, shortcut});
    }

    void* attach(NSView* parent) {
        if (root.superview != parent) {
            root.frame = parent.bounds;
            root.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
            [parent addSubview:root];
            scroll.attach(root);
        }
        if (!monitor) monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return handleKey(event) ? nil : event; }];
        layout();
        return tabs[labels.page.selectedTab];
    }

    void detach() {
        updating = true;
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        for (auto& field : fields) field.input->detach();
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
            const auto& title = labels.page.tabs[i].title;
            paintPropertyTab(p, tabFrames[i], {title, classicDialogCaptionHeight(title, 12, propertyTabJapaneseHeight),
                6, i == labels.page.selectedTab, true, tabs[i]->pressed == YES, root.window.firstResponder == tabs[i], false});
        }
        scroll.paintBar(p);
    }

    void paintBody(sequence::Painter& p) const {
        p.outline(outline, 0xffa0a0a0);
        paintPropertyCheck(p, enableFrame, labels.enable, classicDialogCaptionHeight(labels.enable, 11, 9), state.editable,
            state.resetEnabled, enable->pressed == YES, root.window.firstResponder == enable);
        for (std::size_t i = 0; i < captions.size(); ++i)
            p.text(captionFrames[i], caption(i), sequence::Font::caption, 11, 0xff000000, sequence::TextAlignment::left, 0.7f, true);
        p.paragraph(explanationFrame, state.explanation, sequence::Font::caption, 11, 0xff000000);
        for (const auto& field : fields) {
            paintPropertyNumberBevel(p, field.frame, numbersEnabled(), 0xffd4d0c8);
            for (std::size_t j = 0; j < field.arrows.size(); ++j)
                paintPropertySpin(p, field.spin(j), j == 0, numbersEnabled(), field.arrows[j]->pressed == YES);
        }
    }
};

NativeCurveResetProperties::NativeCurveResetProperties(Labels labels, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions), [this](Key key) { return commandKey && commandKey(key); })) {}
NativeCurveResetProperties::~NativeCurveResetProperties() = default;
void NativeCurveResetProperties::update(State state, bool reset) { impl_->update(std::move(state), reset); }
void* NativeCurveResetProperties::attach(void* parent) { return impl_->attach(static_cast<NSView*>(parent)); }
void NativeCurveResetProperties::detach() { impl_->detach(); }

}
