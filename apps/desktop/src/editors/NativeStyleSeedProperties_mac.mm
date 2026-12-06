#include "NativeStyleSeedProperties.h"

#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace {
using Region = desktop::sequence::Rect;
NSRect native(Region r) { return NSMakeRect(r.x, r.y, r.width, r.height); }
NSString* native(const std::string& value) { return [NSString stringWithUTF8String:value.c_str()]; }
}

@interface ProducerStyleSeedRoot : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerStyleSeedRoot
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

@interface ProducerStyleSeedCheckBox : ProducerClassicDialogCheckBox
@end

@implementation ProducerStyleSeedCheckBox
- (NSRect)accessibilityFrame {
    return [self.window convertRectToScreen:[self convertRect:self.bounds toView:nil]];
}
@end

namespace desktop {

struct NativeStyleSeedProperties::Impl {
    Labels labels;
    Actions actions;
    std::function<bool(Key)> command;
    State state;
    ProducerStyleSeedRoot* root = [ProducerStyleSeedRoot new];
    ProducerStyleSeedCheckBox* enable = nil;
    ProducerClassicExactButton* generate = nil;
    ProducerClassicExactButton* edit = nil;
    std::vector<ProducerClassicExactButton*> tabs;
    std::vector<Region> tabFrames;
    Region bounds{}, enableFrame{}, generateFrame{}, editFrame{};
    id keyboard = nil;
    sequence::View face{[this](auto& painter) { paint(painter); }, {
        .unavailableMessage = "Seed Variations unavailable", .failureVariable = "PRODUCER_STYLE_SEED_PROPERTIES_SURFACE_FAILURE",
        .surfaceName = "Style Seed properties", .stackBelowSubviews = true}};

    Impl(Labels config, Actions handlers, std::function<bool(Key)> key)
        : labels(std::move(config)), actions(std::move(handlers)), command(std::move(key)) {
        tabFrames.resize(labels.page.tabs.size());
        for (std::size_t i = 0; i < labels.page.tabs.size(); ++i)
            tabs.push_back(button([ProducerClassicExactButton new], labels.page.tabs[i].title,
                [this, i] { selectTab(i, false); }));
        tabs[labels.page.selectedTab].state = NSControlStateValueOn;
        [tabs[labels.page.selectedTab] setAccessibilitySelected:YES];
        enable = button([ProducerStyleSeedCheckBox new], labels.enable, [this] {
            if (state.editable && actions.toggle) actions.toggle(!state.seedEnabled);
        });
        generate = button([ProducerClassicExactButton new], labels.generate, [this] {
            if (generate.enabled && actions.generate) actions.generate();
        });
        edit = button([ProducerClassicExactButton new], labels.edit, [this] {
            if (edit.enabled && actions.edit) actions.edit(root);
        });
        root->layout = [this] { layout(); };
        update({});
    }

    ~Impl() {
        detach();
        root->layout = {};
        [root release];
    }

    template <typename Button>
    Button* button(Button* control, const std::string& title, std::function<void()> activate) {
        control.title = native(title);
        control.buttonType = NSButtonTypeMomentaryPushIn;
        control.focusRingType = NSFocusRingTypeNone;
        control.target = control;
        control.action = @selector(invoke:);
        control->activate = std::move(activate);
        control->redraw = [this] { redraw(); };
        [root addSubview:control];
        [control release];
        return control;
    }

    void update(State next) {
        state = next;
        enable.hidden = generate.hidden = edit.hidden = !state.hasTrack;
        enable.state = state.seedEnabled ? NSControlStateValueOn : NSControlStateValueOff;
        enable.enabled = state.editable;
        generate.enabled = edit.enabled = state.editable && state.seedEnabled;
        const auto responder = root.window.firstResponder;
        if ((responder == edit && !edit.enabled) || (responder == generate && !generate.enabled))
            focusToggle();
        redraw();
    }

    void focusToggle() {
        [root.window makeFirstResponder:enable.enabled ? static_cast<NSView*>(enable) : tabs[labels.page.selectedTab]];
        redraw();
    }

    void focusEdit() {
        if (edit.enabled) [root.window makeFirstResponder:edit];
        redraw();
    }

    void selectTab(std::size_t index, bool keepTabFocus) {
        if (index == labels.page.selectedTab) [root.window makeFirstResponder:tabs[index]];
        else if (const auto open = actions.openTab) open(index, keepTabFocus);
    }

    void layout() {
        if (!root.window) return;
        bounds = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        float preferred = 0;
        for (const auto& tab : labels.page.tabs) preferred += tab.width;
        const auto scale = preferred > 0 ? std::min(1.0f, (bounds.width - 14) / preferred) : 1.0f;
        float x = 7;
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto width = std::round(labels.page.tabs[i].width * scale);
            tabFrames[i] = {x, 9, width, 23};
            tabs[i].frame = native(tabFrames[i]);
            x += width;
        }
        const float inset = labels.page.arrowNavigation ? 11 : 8;
        enableFrame = {inset + 16, 62, 83, 18};
        generateFrame = {inset + 110, 62, 111, 19};
        editFrame = {inset + 110, 87, 111, 19};
        enable.frame = native(enableFrame);
        generate.frame = native(generateFrame);
        edit.frame = native(editFrame);
        face.attach(root, bounds);
        redraw();
    }

    bool handleKey(NSEvent* event) {
        if (event.window != root.window || event.charactersIgnoringModifiers.length != 1) return false;
        const auto key = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto modifiers = event.modifierFlags;
        const bool shift = modifiers & NSEventModifierFlagShift, control = modifiers & NSEventModifierFlagControl;
        const bool option = modifiers & NSEventModifierFlagOption, shortcut = modifiers & NSEventModifierFlagCommand;
        const auto responder = root.window.firstResponder;
        if (!control && !option && !shortcut) {
            if (key == '\t' || key == NSBackTabCharacter) {
                std::vector<NSView*> order{tabs[labels.page.selectedTab]};
                if (enable.enabled) order.push_back(enable);
                if (generate.enabled) order.push_back(generate);
                if (edit.enabled) order.push_back(edit);
                const auto found = std::ranges::find(order, responder);
                const auto step = shift || key == NSBackTabCharacter ? order.size() - 1 : 1;
                const auto next = found == order.end() ? std::size_t{0}
                    : (static_cast<std::size_t>(found - order.begin()) + step) % order.size();
                [root.window makeFirstResponder:order[next]];
                redraw();
                return true;
            }
            if (!shift && labels.page.arrowNavigation && responder == tabs[labels.page.selectedTab]
                && (key == NSLeftArrowFunctionKey || key == NSRightArrowFunctionKey)) {
                const auto next = static_cast<int>(labels.page.selectedTab) + (key == NSLeftArrowFunctionKey ? -1 : 1);
                if (next >= 0 && static_cast<std::size_t>(next) < tabs.size()) selectTab(static_cast<std::size_t>(next), true);
                return true;
            }
        }
        return command && (shortcut || key == NSF1FunctionKey || key == NSF11FunctionKey || key == 0x1b)
            && command({key, shift, control, option, shortcut});
    }

    void* attach(NSView* parent) {
        if (root.superview != parent) {
            root.frame = parent.bounds;
            root.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
            [parent addSubview:root];
        }
        if (!keyboard) keyboard = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return handleKey(event) ? nil : event; }];
        layout();
        return tabs[labels.page.selectedTab];
    }

    void detach() {
        if (keyboard) [NSEvent removeMonitor:std::exchange(keyboard, nil)];
        face.detach();
        [root removeFromSuperview];
    }

    void redraw() { face.invalidate(bounds); }

    void paint(sequence::Painter& painter) const {
        paintPropertyPage(painter, {7, 32, bounds.width - 14, bounds.height - 36});
        painter.fill({7, 31, bounds.width - 14, 1}, 0xffffffff);
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto& title = labels.page.tabs[i].title;
            paintPropertyTab(painter, tabFrames[i], {title, classicDialogCaptionHeight(title, 12, propertyTabJapaneseHeight),
                6, i == labels.page.selectedTab, true, tabs[i]->pressed == YES, root.window.firstResponder == tabs[i], false});
        }
        if (!state.hasTrack) return;
        paintPropertyCheck(painter, enableFrame, labels.enable, classicDialogCaptionHeight(labels.enable, 11, 9),
            enable.enabled, state.seedEnabled, enable->pressed, root.window.firstResponder == enable);
        const auto paintAction = [&](ProducerClassicExactButton* control, Region frame, const std::string& title) {
            paintClassicButton(painter, frame, {.label = title, .labelHeight = classicDialogCaptionHeight(title, 11, 9),
                .enabled = control.enabled == YES, .pressed = control->pressed == YES, .focused = root.window.firstResponder == control,
                .labelVerticalInset = 0, .embossedDisabledLabel = true});
        };
        paintAction(generate, generateFrame, labels.generate);
        paintAction(edit, editFrame, labels.edit);
    }
};

NativeStyleSeedProperties::NativeStyleSeedProperties(Labels labels, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions), [this](Key key) { return commandKey && commandKey(key); })) {}
NativeStyleSeedProperties::~NativeStyleSeedProperties() = default;
void NativeStyleSeedProperties::update(State state) { impl_->update(state); }
void NativeStyleSeedProperties::focusToggle() { impl_->focusToggle(); }
void NativeStyleSeedProperties::focusEdit() { impl_->focusEdit(); }
void* NativeStyleSeedProperties::attach(void* parent) { return impl_->attach(static_cast<NSView*>(parent)); }
void NativeStyleSeedProperties::detach() { impl_->detach(); }

}
