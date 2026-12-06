#include "NativePatternVariationProperties.h"

#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicVerticalScrollArea.h"
#include "../appearance/PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {
using Region = desktop::sequence::Rect;
NSRect native(Region r) { return NSMakeRect(r.x, r.y, r.width, r.height); }
}

@interface ProducerPatternVariationRoot : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerPatternVariationRoot
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

@interface ProducerPatternVariationCheck : ProducerClassicDialogCheckBox
@end

@implementation ProducerPatternVariationCheck
- (NSRect)accessibilityFrame {
    return [self.window convertRectToScreen:[self convertRect:NSIntersectionRect(self.bounds, self.visibleRect) toView:nil]];
}
@end

namespace desktop {

struct NativePatternVariationProperties::Impl {
    Labels labels;
    Actions actions;
    std::function<bool(Key)> command;
    State state;
    ProducerPatternVariationRoot* root = [ProducerPatternVariationRoot new];
    NSTextField* note = nil;
    std::vector<ProducerClassicExactButton*> tabs;
    std::vector<Region> tabFrames;
    std::array<ProducerPatternVariationCheck*, 32> checks{};
    std::array<Region, 32> checkFrames{};
    Region bounds{}, body{}, groupFrame{}, noteFrame{};
    id keyMonitor = nil;
    ClassicVerticalScrollArea scroll{[this] { background.invalidate(bounds); }, labels.scrollbar, {}, 0, 18};
    sequence::View background{[this](auto& p) { paintTabs(p); }, {
        .surfaceName = "Pattern variation tabs", .stackBelowSubviews = true}};
    sequence::View face{[this](auto& p) { paintBody(p); }, {
        .unavailableMessage = "Pattern variations unavailable", .failureVariable = "PRODUCER_PATTERN_VARIATION_SURFACE_FAILURE",
        .surfaceName = "Pattern variations", .stackBelowSubviews = true}};

    Impl(Labels config, Actions handlers, std::function<bool(Key)> dispatch)
        : labels(std::move(config)), actions(std::move(handlers)), command(std::move(dispatch)) {
        tabFrames.resize(labels.tabs.size());
        for (std::size_t i = 0; i < labels.tabs.size(); ++i)
            tabs.push_back(button([ProducerClassicExactButton new], root, labels.tabs[i].title, [this, i] { openTab(i, false); }));
        tabs[labels.selectedTab].state = NSControlStateValueOn;
        [tabs[labels.selectedTab] setAccessibilitySelected:YES];
        auto* parent = static_cast<NSView*>(scroll.documentView());
        note = addClassicDialogLabel(parent, {}, "");
        for (std::size_t i = 0; i < checks.size(); ++i)
            checks[i] = button([ProducerPatternVariationCheck new], parent, "Variation " + std::to_string(i + 1), [this, i] {
                if (state.mask && actions.edit) actions.edit(*state.mask ^ bit(i));
                checks[i].state = selected(i) ? NSControlStateValueOn : NSControlStateValueOff;
                redraw();
            });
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

    static std::uint32_t bit(std::size_t index) { return std::uint32_t{1} << index; }
    bool selected(std::size_t index) const { return (state.mask.value_or(0) & bit(index)) != 0; }

    void update(State next, bool reset) {
        state = std::move(next);
        if (reset) scroll.scrollTo(0);
        note.hidden = state.noteDescription.empty();
        note.stringValue = [NSString stringWithUTF8String:state.noteDescription.c_str()];
        for (std::size_t i = 0; i < checks.size(); ++i) {
            checks[i].enabled = state.mask.has_value();
            checks[i].state = selected(i) ? NSControlStateValueOn : NSControlStateValueOff;
        }
        layout();
    }

    void openTab(std::size_t index, bool keepTabFocus) {
        if (index == labels.selectedTab) [root.window makeFirstResponder:tabs[index]];
        else if (const auto open = actions.openTab) open(index, keepTabFocus);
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
        const float inset = labels.arrowNavigation ? 11 : 8;
        const Region viewport{inset, 32, bounds.width - 2 * inset, std::max(1.0f, bounds.height - 32 - inset)};
        const auto size = state.noteDescription.empty() ? 112.0f : 125.0f;
        scroll.setFrame(viewport, size);
        body = {0, 0, scroll.viewport().width, size};
        const auto width = std::max(80, static_cast<int>(viewport.width) - 18);
        groupFrame = {4, 3, static_cast<float>(width - 8), state.noteDescription.empty() ? 100.0f : 121.0f};
        noteFrame = {10, 8, static_cast<float>(width - 20), 18};
        note.frame = NSInsetRect(native(noteFrame), 1, 1);
        const auto step = static_cast<float>((width - 20) / 8);
        const auto top = state.noteDescription.empty() ? 12.0f : 32.0f;
        for (std::size_t i = 0; i < checks.size(); ++i) {
            checkFrames[i] = {10 + static_cast<float>(i % 8) * step, top + 22 * static_cast<float>(i / 8), step, 18};
            checks[i].frame = native(checkFrames[i]);
        }
        background.attach(root, bounds);
        face.attach(scroll.documentView(), body);
        redraw();
    }

    void moveFocus(NSResponder* responder, bool backwards) {
        const auto count = static_cast<int>(checks.size());
        auto found = std::ranges::find_if(checks, [responder](auto* check) { return check == responder; });
        const auto from = found == checks.end() ? (backwards ? count : -1) : static_cast<int>(found - checks.begin());
        const auto next = from + (backwards ? -1 : 1);
        if (!state.mask || next < 0 || next >= count) [root.window makeFirstResponder:tabs[labels.selectedTab]];
        else {
            const auto index = static_cast<std::size_t>(next);
            const auto frame = checkFrames[index];
            if (frame.y < scroll.offset()) scroll.scrollTo(frame.y);
            else if (frame.bottom() > scroll.offset() + scroll.viewport().height)
                scroll.scrollTo(frame.bottom() - scroll.viewport().height);
            [root.window makeFirstResponder:checks[index]];
        }
    }

    bool handleKey(NSEvent* event) {
        if (event.window != root.window || event.charactersIgnoringModifiers.length != 1) return false;
        const auto key = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto flags = event.modifierFlags;
        const bool shift = flags & NSEventModifierFlagShift, control = flags & NSEventModifierFlagControl;
        const bool option = flags & NSEventModifierFlagOption, shortcut = flags & NSEventModifierFlagCommand;
        const auto responder = root.window.firstResponder;
        if (!control && !option && !shortcut) {
            if (key == '\t' || key == NSBackTabCharacter) {
                moveFocus(responder, shift || key == NSBackTabCharacter);
                return true;
            }
            if (!shift && labels.arrowNavigation && responder == tabs[labels.selectedTab]
                && (key == NSLeftArrowFunctionKey || key == NSRightArrowFunctionKey)) {
                const auto next = static_cast<int>(labels.selectedTab) + (key == NSLeftArrowFunctionKey ? -1 : 1);
                if (next >= 0 && static_cast<std::size_t>(next) < tabs.size()) openTab(static_cast<std::size_t>(next), true);
                return true;
            }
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
        if (!keyMonitor) keyMonitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return handleKey(event) ? nil : event; }];
        layout();
        return tabs[labels.selectedTab];
    }

    void detach() {
        if (keyMonitor) [NSEvent removeMonitor:std::exchange(keyMonitor, nil)];
        scroll.stopTracking();
        face.detach();
        background.detach();
        [root removeFromSuperview];
    }

    void redraw() {
        background.invalidate(bounds);
        face.invalidate(body);
    }

    void paintTabs(sequence::Painter& p) const {
        paintPropertyPage(p, {7, 32, bounds.width - 14, bounds.height - 36});
        p.fill({7, 31, bounds.width - 14, 1}, 0xffffffff);
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto& title = labels.tabs[i].title;
            paintPropertyTab(p, tabFrames[i], {title, classicDialogCaptionHeight(title, 12, propertyTabJapaneseHeight),
                6, i == labels.selectedTab, true, tabs[i]->pressed == YES, root.window.firstResponder == tabs[i], false});
        }
        scroll.paintBar(p);
    }

    void paintBody(sequence::Painter& p) const {
        p.outline(groupFrame, 0xffa0a0a0);
        if (!state.noteDescription.empty()) p.text(noteFrame, state.noteDescription, sequence::Font::caption, 11, 0xff000000,
            sequence::TextAlignment::left, 0.7f, true);
        for (std::size_t i = 0; i < checks.size(); ++i) {
            auto* check = checks[i];
            paintPropertyCheck(p, checkFrames[i], std::to_string(i + 1), 11, check.enabled, selected(i),
                check->pressed == YES, root.window.firstResponder == check);
        }
    }
};

NativePatternVariationProperties::NativePatternVariationProperties(Labels labels, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions), [this](Key key) { return commandKey && commandKey(key); })) {}
NativePatternVariationProperties::~NativePatternVariationProperties() = default;
void NativePatternVariationProperties::update(State state, bool reset) { impl_->update(std::move(state), reset); }
void* NativePatternVariationProperties::attach(void* parent) { return impl_->attach(static_cast<NSView*>(parent)); }
void NativePatternVariationProperties::detach() { impl_->detach(); }

}
