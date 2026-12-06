#include "NativeSwitchPointProperties.h"

#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicVerticalScrollArea.h"
#include "../appearance/PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <utility>

namespace {
using Region = desktop::sequence::Rect;
NSRect native(Region frame) { return NSMakeRect(frame.x, frame.y, frame.width, frame.height); }
constexpr float bodyHeight = 132;
}

@interface ProducerSwitchPointPropertiesRoot : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerSwitchPointPropertiesRoot
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

@interface ProducerSwitchPointCheck : ProducerClassicDialogCheckBox
@end

@implementation ProducerSwitchPointCheck
- (NSRect)accessibilityFrame {
    return [self.window convertRectToScreen:[self convertRect:NSIntersectionRect(self.bounds, self.visibleRect) toView:nil]];
}
@end

namespace desktop {

struct NativeSwitchPointProperties::Impl {
    Labels labels;
    Edit edit;
    std::function<bool(Key)> command;
    State state{};
    ProducerSwitchPointPropertiesRoot* root = [ProducerSwitchPointPropertiesRoot new];
    ProducerClassicExactButton* tab = nil;
    NSTextField* description = nil;
    std::array<ProducerSwitchPointCheck*, std::tuple_size_v<State>> checks{};
    std::array<Region, std::tuple_size_v<State>> checkFrames{};
    Region bounds{}, body{}, tabFrame{}, groupFrame{}, descriptionFrame{};
    id monitor = nil;
    ClassicVerticalScrollArea scroll{[this] { background.invalidate(bounds); }, labels.scrollbar, {}, 0, 18};
    sequence::View background{[this](auto& p) { paintBackground(p); }, {
        .surfaceName = "Switch Point properties tabs", .stackBelowSubviews = true}};
    sequence::View checksFace{[this](auto& p) { paintChecks(p); }, {
        .unavailableMessage = "Checkbox unavailable", .failureVariable = "PRODUCER_CHECKBOX_SURFACE_FAILURE",
        .surfaceName = "Switch Point checkboxes", .stackBelowSubviews = true}};
    sequence::View descriptionFace{[this](auto& p) {
        p.text({0, 0, descriptionFrame.width, descriptionFrame.height}, labels.description, sequence::Font::caption,
            11, 0xff000000, sequence::TextAlignment::left, 0.7f, true);
    }, {.unavailableMessage = "Switch Point description unavailable", .failureVariable = "PRODUCER_SWITCH_POINT_DESCRIPTION_SURFACE_FAILURE",
        .surfaceName = "Switch Point variation description", .stackBelowSubviews = true}};

    Impl(Labels config, Edit apply, std::function<bool(Key)> dispatch)
        : labels(std::move(config)), edit(std::move(apply)), command(std::move(dispatch)) {
        tab = button([ProducerClassicExactButton new], root, labels.tab, [this] { [root.window makeFirstResponder:tab]; });
        tab.state = NSControlStateValueOn;
        [tab setAccessibilitySelected:YES];
        auto* parent = static_cast<NSView*>(scroll.documentView());
        for (std::size_t i = 0; i < checks.size(); ++i) {
            if (i == variationOffset) description = addClassicDialogLabel(parent, {}, labels.description.c_str());
            const auto name = i < variationOffset ? labels.controls[i] : "Variation " + std::to_string(i + 1 - variationOffset);
            checks[i] = button([ProducerSwitchPointCheck new], parent, name, [this, i] {
                if (state[i].enabled && edit) edit(i, !state[i].checked);
                checks[i].state = state[i].checked ? NSControlStateValueOn : NSControlStateValueOff;
                redraw();
            });
        }
        root->layout = [this] { layout(); };
    }

    ~Impl() {
        detach();
        root->layout = {};
        [root release];
    }

    template <typename Button>
    Button* button(Button* control, NSView* parent, const std::string& title, std::function<void()> activate) {
        control.title = [NSString stringWithUTF8String:title.c_str()];
        control.buttonType = NSButtonTypeMomentaryPushIn;
        control.focusRingType = NSFocusRingTypeNone;
        control.target = control;
        control.action = @selector(invoke:);
        control->activate = std::move(activate);
        control->redraw = [this] { redraw(); };
        [parent addSubview:control];
        [control release];
        return control;
    }

    void update(const State& next, bool reset) {
        state = next;
        if (reset) scroll.scrollTo(0);
        for (std::size_t i = 0; i < checks.size(); ++i) {
            auto* check = checks[i];
            check.state = state[i].checked ? NSControlStateValueOn : NSControlStateValueOff;
            check.enabled = state[i].enabled;
            if (!check.enabled && root.window.firstResponder == check) [root.window makeFirstResponder:tab];
        }
        redraw();
    }

    std::string caption(std::size_t i) const {
        if (i < 2) return labels.controls[i];
        if (i < variationOffset) return labels.chordChange;
        return std::to_string(i + 1 - variationOffset);
    }

    void layout() {
        if (!root.window) return;
        bounds = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        tabFrame = {7, 9, std::min(static_cast<float>(labels.tabWidth), bounds.width - 14), 23};
        tab.frame = native(tabFrame);
        const Region viewport{11, 32, bounds.width - 22, std::max(1.0f, bounds.height - 37)};
        scroll.setFrame(viewport, bodyHeight);
        body = {0, 0, scroll.viewport().width, bodyHeight};
        const auto panelWidth = std::max(80, static_cast<int>(viewport.width) - 18);
        const auto half = static_cast<float>(panelWidth / 2);
        for (std::size_t i = 0; i < variationOffset; ++i) {
            const auto right = i % 2 == 1;
            checkFrames[i] = {right ? half + 3 : 9, i < 2 ? 2.0f : 18.0f, half - (right ? 4 : 8), 16};
        }
        const auto groupWidth = std::min(311, panelWidth - 12);
        groupFrame = {4, 34, static_cast<float>(groupWidth), 96};
        descriptionFrame = {11, 45, static_cast<float>(groupWidth - 15), 16};
        description.frame = NSInsetRect(native(descriptionFrame), 1, 1);
        const auto cell = static_cast<float>((groupWidth - 14) / 8);
        for (std::size_t i = variationOffset; i < checks.size(); ++i) {
            const auto variation = i - variationOffset;
            checkFrames[i] = {12 + static_cast<float>(variation % 8) * cell, 62 + static_cast<float>(variation / 8) * 16, cell, 15};
        }
        for (std::size_t i = 0; i < checks.size(); ++i) checks[i].frame = native(checkFrames[i]);
        auto* parent = static_cast<NSView*>(scroll.documentView());
        background.attach(root, bounds);
        checksFace.attach(parent, body);
        descriptionFace.attach(parent, descriptionFrame);
        redraw();
    }

    void moveFocus(bool backwards) {
        const auto responder = root.window.firstResponder;
        const auto found = std::ranges::find_if(checks, [responder](auto* check) { return check == responder; });
        const auto count = static_cast<int>(checks.size());
        const auto step = backwards ? -1 : 1;
        const auto from = found == checks.end() ? (backwards ? count : -1) : static_cast<int>(found - checks.begin());
        for (auto i = from + step; i >= 0 && i < count; i += step) {
            const auto index = static_cast<std::size_t>(i);
            if (!checks[index].enabled) continue;
            const auto frame = checkFrames[index];
            if (frame.y < scroll.offset()) scroll.scrollTo(frame.y);
            else if (frame.bottom() > scroll.offset() + scroll.viewport().height)
                scroll.scrollTo(frame.bottom() - scroll.viewport().height);
            [root.window makeFirstResponder:checks[index]];
            return;
        }
        [root.window makeFirstResponder:tab];
    }

    bool handleKey(NSEvent* event) {
        if (event.window != root.window || event.charactersIgnoringModifiers.length != 1) return false;
        const auto key = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto flags = event.modifierFlags;
        const bool shift = flags & NSEventModifierFlagShift, control = flags & NSEventModifierFlagControl;
        const bool option = flags & NSEventModifierFlagOption, shortcut = flags & NSEventModifierFlagCommand;
        if (!control && !option && !shortcut && (key == '\t' || key == NSBackTabCharacter)) {
            if (root.window.firstResponder == root.window) [root.window makeFirstResponder:tab];
            else moveFocus(shift || key == NSBackTabCharacter);
            return true;
        }
        return command && (shortcut || key == 0x1b || key == NSF1FunctionKey || key == NSF11FunctionKey)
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
        return nullptr;
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        scroll.stopTracking();
        descriptionFace.detach();
        checksFace.detach();
        background.detach();
        [root removeFromSuperview];
    }

    void redraw() {
        background.invalidate(bounds);
        checksFace.invalidate(body);
        descriptionFace.invalidate({0, 0, descriptionFrame.width, descriptionFrame.height});
    }

    void paintBackground(sequence::Painter& p) const {
        paintPropertyPage(p, {7, 32, bounds.width - 14, bounds.height - 36});
        p.fill({7, 31, bounds.width - 14, 1}, 0xffffffff);
        paintPropertyTab(p, tabFrame, {labels.tab, classicDialogCaptionHeight(labels.tab, 12, propertyTabJapaneseHeight),
            6, true, true, tab->pressed == YES, root.window.firstResponder == tab, false});
        scroll.paintBar(p);
    }

    void paintChecks(sequence::Painter& p) const {
        paintPropertyFrame(p, groupFrame, labels.group);
        for (std::size_t i = 0; i < checks.size(); ++i) {
            const auto label = caption(i);
            const auto control = state[i];
            paintPropertyCheck(p, checkFrames[i], label, classicDialogCaptionHeight(label, 11, 9), control.enabled,
                control.checked, checks[i]->pressed == YES, root.window.firstResponder == checks[i], control.mixed);
        }
    }
};

NativeSwitchPointProperties::NativeSwitchPointProperties(Labels labels, Edit edit)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(edit), [this](Key key) { return commandKey && commandKey(key); })) {}
NativeSwitchPointProperties::~NativeSwitchPointProperties() = default;
void NativeSwitchPointProperties::update(const State& state, bool reset) { impl_->update(state, reset); }
void* NativeSwitchPointProperties::attach(void* parent) { return impl_->attach(static_cast<NSView*>(parent)); }
void NativeSwitchPointProperties::detach() { impl_->detach(); }

}
