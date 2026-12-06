#include "NativeBandInstrumentProperties.h"

#include "../appearance/ClassicButtonPaint.h"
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
NSString* native(const std::string& s) { return [NSString stringWithUTF8String:s.c_str()]; }
Region inset(Region r) { return {r.x + 1, r.y + 1, r.width - 2, r.height - 2}; }

constexpr float formWidth = 367, formHeight = 134;
constexpr Region patchFrame{8, 42, 122, 22};
constexpr std::array<Region, 5> numbers{{{6, 2, 32, 19}, {45, 86, 33, 17}, {45, 105, 33, 17},
    {127, 86, 39, 17}, {127, 105, 39, 17}}};
constexpr std::array<Region, 7> toggles{{{153, 1, 60, 19}, {8, 23, 84, 17}, {1, 86, 43, 17},
    {1, 105, 43, 17}, {103, 69, 81, 17}, {193, 69, 79, 17}, {282, 69, 73, 17}}};
constexpr std::array<Region, 6> units{{{104, 86, 23, 17}, {104, 105, 23, 17}, {194, 86, 22, 17},
    {194, 105, 22, 17}, {283, 86, 26, 17}, {283, 105, 26, 17}}};
constexpr std::array focusOrder{0, 6, 12, 7, 1, 8, 2, 9, 3, 4, 11};
constexpr std::array<char const*, 5> restrictions{"0123456789", "0123456789", "LlRrCc0123456789", "-0123456789", "-0123456789Nnone"};
constexpr std::array lengths{10, 10, 3, 4, 5};
constexpr bool toggleEditable(std::size_t i) { return i != 0 && i != 5; }
Region arrow(std::size_t i, std::size_t j) {
    const auto number = numbers[i];
    const auto top = std::floor(number.height / 2);
    return {number.right(), number.y + (j ? top : 0), 15, j ? number.height - top : top};
}
}

@interface ProducerBandInstrumentRoot : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerBandInstrumentRoot
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

@interface ProducerBandInstrumentCheck : ProducerClassicDialogCheckBox
@end

@implementation ProducerBandInstrumentCheck
- (NSRect)accessibilityFrame {
    return [self.window convertRectToScreen:[self convertRect:self.bounds toView:nil]];
}
@end

namespace desktop {

struct NativeBandInstrumentProperties::Impl {
    Labels labels;
    Actions actions;
    State state;
    std::function<bool(Key)> command;
    ProducerBandInstrumentRoot* root = [ProducerBandInstrumentRoot new];
    std::vector<ProducerClassicExactButton*> tabs;
    std::vector<Region> tabFrames;
    std::array<ProducerClassicDialogCheckBox*, toggleCount> checks{};
    std::array<NSTextField*, readoutCount> readouts{};
    std::array<NSTextField*, units.size()> unitLabels{};
    std::array<Region, readoutCount> readoutFrames{};
    std::array<std::unique_ptr<PropertyNumberInput>, numberCount> inputs;
    std::array<std::array<ProducerClassicExactButton*, 2>, numberCount> arrows{};
    ProducerClassicExactButton* patch = nil;
    Region bounds{}, body{};
    id monitor = nil;
    bool updating = false;
    ClassicVerticalScrollArea scroll{[this] { redraw(); }, labels.page.scrollbar, {}, 0, 18};
    sequence::View background{[this](auto& painter) { paintTabs(painter); }, {
        .surfaceName = "Band PChannel tabs", .stackBelowSubviews = true}};
    sequence::View face{[this](auto& painter) { paintBody(painter); }, {
        .failureVariable = "PRODUCER_BAND_PCHANNEL_PROPERTIES_SURFACE_FAILURE", .surfaceName = "Band PChannel properties",
        .stackBelowSubviews = true}};

    Impl(Labels configuration, Actions handlers, std::function<bool(Key)> dispatch)
        : labels(std::move(configuration)), actions(std::move(handlers)), command(std::move(dispatch)) {
        scroll.setAccessibleArrows(20);
        tabFrames.resize(labels.page.tabs.size());
        for (std::size_t i = 0; i < labels.page.tabs.size(); ++i)
            tabs.push_back(button([ProducerClassicExactButton new], root, labels.page.tabs[i].title, [this, i] { openTab(i, false); }));
        tabs[labels.page.selectedTab].state = NSControlStateValueOn;
        [tabs[labels.page.selectedTab] setAccessibilitySelected:YES];
        auto* parent = static_cast<NSView*>(scroll.documentView());
        for (std::size_t i = 0; i < checks.size(); ++i) {
            checks[i] = button([ProducerBandInstrumentCheck new], parent, labels.checks[i], [this, i] {
                if (!updating && toggleEditable(i) && actions.toggle) actions.toggle(i, !state.active[i]);
            });
            checks[i].frame = native(toggles[i]);
        }
        for (std::size_t i = 0; i < unitLabels.size(); ++i)
            unitLabels[i] = addClassicDialogLabel(parent, inset(units[i]), labels.units[i].c_str());
        for (std::size_t i = 0; i < readouts.size(); ++i) {
            readouts[i] = addClassicDialogLabel(parent, {}, "");
            if (!labels.readouts[i].empty()) [readouts[i] setAccessibilityLabel:native(labels.readouts[i])];
        }
        patch = button([ProducerClassicExactButton new], parent, labels.instrumentPrefix, [this] {
            if (actions.chooseInstrument && patch.enabled) actions.chooseInstrument(scroll.documentView(), patchFrame);
        });
        patch.frame = native(patchFrame);
        patch.toolTip = native(labels.instrumentTooltip);
        for (std::size_t i = 0; i < inputs.size(); ++i) {
            inputs[i] = std::make_unique<PropertyNumberInput>(labels.fields[i], lengths[i], PropertyNumberInput::Actions{
                .submit = [this, i](const auto& value, int delta) { edit(i, value, delta); },
                .cancel = [this, i] { inputs[i]->update(state.values[i], state.editable[i], false); },
                .tab = [this, i](bool backwards) { advance(static_cast<int>(i), backwards); },
                .focusChanged = [this] { redraw(); }, .blur = [](const auto&) {},
                .submitOnTab = false, .handlesTabKey = true},
                restrictions[i], 11, sequence::Point{2, 1});
            for (std::size_t j = 0; j < arrows[i].size(); ++j) {
                auto* spin = button([ProducerClassicExactButton new], parent,
                    std::string(j ? "Decrease " : "Increase ") + labels.fields[i],
                    [this, i, j] { inputs[i]->spin(j ? -1 : 1); });
                spin->preservesMouseFocus = YES;
                spin.frame = native(arrow(i, j));
                arrows[i][j] = spin;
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
    Button* button(Button* control, NSView* parent, const std::string& label, std::function<void()> action) {
        control.title = native(label);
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

    void update(State next, bool reset) {
        updating = true;
        const auto previous = std::exchange(state, std::move(next));
        if (reset) {
            if (actions.dismissInstrumentMenu) actions.dismissInstrumentMenu();
            scroll.scrollTo(0);
        }
        for (std::size_t i = 0; i < inputs.size(); ++i) {
            inputs[i]->update(state.values[i], state.editable[i], !reset && previous.values[i] == state.values[i]);
            for (auto* spin : arrows[i]) spin.enabled = state.editable[i];
        }
        for (std::size_t i = 0; i < checks.size(); ++i) {
            checks[i].enabled = state.hasInstrument && toggleEditable(i);
            checks[i].state = state.active[i] ? NSControlStateValueOn : NSControlStateValueOff;
        }
        for (std::size_t i = 0; i < readouts.size(); ++i) readouts[i].stringValue = native(state.readouts[i]);
        patch.title = native(labels.instrumentPrefix + state.instrument);
        patch.enabled = state.hasInstrument && state.active[1];
        updating = false;
        redraw();
    }

    void edit(std::size_t index, const std::string& value, int delta) {
        if (updating || !root.window.isVisible || !state.editable[index] || !actions.editField) return;
        if (delta || value != state.values[index]) actions.editField(index, value, delta);
        inputs[index]->update(state.values[index], state.editable[index], false);
        redraw();
    }

    void openTab(std::size_t index, bool keepFocus) {
        if (index == labels.page.selectedTab) [root.window makeFirstResponder:tabs[index]];
        else if (const auto open = actions.openTab) open(index, keepFocus);
    }

    NSControl* buttonFor(int id) const { return id == 12 ? static_cast<NSControl*>(patch) : checks[static_cast<std::size_t>(id) - numberCount]; }

    void advance(int id, bool backwards) {
        const auto selected = std::ranges::find(focusOrder, id);
        const auto size = static_cast<int>(focusOrder.size());
        const auto index = selected == focusOrder.end() ? (backwards ? size : -1) : static_cast<int>(selected - focusOrder.begin());
        const auto step = backwards ? -1 : 1;
        for (auto i = index + step; i >= 0 && i < size; i += step) {
            const auto target = focusOrder[static_cast<std::size_t>(i)];
            if (target < static_cast<int>(numberCount)) {
                if (state.editable[static_cast<std::size_t>(target)]) {
                    inputs[static_cast<std::size_t>(target)]->focus();
                    return;
                }
            } else {
                auto* button = buttonFor(target);
                if (button.enabled && [root.window makeFirstResponder:button]) return;
            }
        }
        [root.window makeFirstResponder:tabs[labels.page.selectedTab]];
    }

    bool handleKey(NSEvent* event) {
        if (event.window != root.window || (actions.instrumentMenuVisible && actions.instrumentMenuVisible())
            || event.charactersIgnoringModifiers.length != 1) return false;
        const auto key = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto flags = event.modifierFlags;
        const bool shift = flags & NSEventModifierFlagShift, control = flags & NSEventModifierFlagControl;
        const bool option = flags & NSEventModifierFlagOption, shortcut = flags & NSEventModifierFlagCommand;
        const auto responder = root.window.firstResponder;
        const bool heading = responder == tabs[labels.page.selectedTab];
        if (!control && !option && !shortcut) {
            if (heading && !shift && labels.page.arrowNavigation
                && (key == NSLeftArrowFunctionKey || key == NSRightArrowFunctionKey)) {
                const auto next = static_cast<int>(labels.page.selectedTab) + (key == NSLeftArrowFunctionKey ? -1 : 1);
                if (next >= 0 && static_cast<std::size_t>(next) < tabs.size()) openTab(static_cast<std::size_t>(next), true);
                return true;
            }
            if (key == '\t' || key == NSBackTabCharacter) {
                const bool backwards = shift || key == NSBackTabCharacter;
                if (heading) {
                    advance(-1, backwards);
                    return true;
                }
                for (const auto id : focusOrder) if (id >= static_cast<int>(numberCount) && responder == buttonFor(id)) {
                    advance(id, backwards);
                    return true;
                }
            }
        }
        const bool editing = std::ranges::any_of(inputs, [](const auto& input) { return input->focused(); });
        return command && (key == NSF1FunctionKey || key == NSF11FunctionKey || (!editing && (shortcut || key == 0x1b)))
            && command({key, shift, control, option, shortcut});
    }

    void layout() {
        if (!root.window) return;
        bounds = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        float sum = 0;
        for (const auto& tab : labels.page.tabs) sum += tab.width;
        const auto ratio = sum > 0 ? std::min(1.0f, (bounds.width - 14) / sum) : 1.0f;
        float x = 7;
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto w = std::round(labels.page.tabs[i].width * ratio);
            tabFrames[i] = {x, 9, w, 23};
            tabs[i].frame = native(tabFrames[i]);
            x += w;
        }
        const float side = labels.page.arrowNavigation ? 11 : 8;
        const Region viewport{side, 32, bounds.width - 2 * side, std::max(1.0f, bounds.height - 32 - side)};
        scroll.setFrame(viewport, formHeight);
        body = {0, 0, std::max(formWidth, viewport.width), formHeight};
        readoutFrames = {{{59, 2, 90, 19}, {214, 2, 81, 18}, {301, 2, body.width - 306, 18}, {137, 42, body.width - 148, 22},
            {217, 86, 51, 17}, {217, 105, 51, 17}, {309, 86, body.width - 314, 17}, {309, 105, body.width - 314, 17}}};
        background.attach(root, bounds);
        auto* parent = static_cast<NSView*>(scroll.documentView());
        face.attach(parent, body);
        for (std::size_t i = 0; i < readouts.size(); ++i) readouts[i].frame = native(inset(readoutFrames[i]));
        for (std::size_t i = 0; i < inputs.size(); ++i)
            inputs[i]->attach(parent, inset(numbers[i]), {}, PropertyNumberInput::Host::parent);
        redraw();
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
        if (root.superview && actions.dismissInstrumentMenu) actions.dismissInstrumentMenu();
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        for (auto& input : inputs) input->detach();
        scroll.stopTracking();
        face.detach();
        background.detach();
        [root removeFromSuperview];
        updating = false;
    }

    void redraw() { background.invalidate(bounds); face.invalidate(body); }

    void paintTabs(sequence::Painter& painter) const {
        paintPropertyPage(painter, {7, 32, bounds.width - 14, bounds.height - 36});
        painter.fill({7, 31, bounds.width - 14, 1}, 0xffffffff);
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto& text = labels.page.tabs[i].title;
            paintPropertyTab(painter, tabFrames[i], {text, classicDialogCaptionHeight(text, 12, propertyTabJapaneseHeight), 6,
                i == labels.page.selectedTab, true, tabs[i]->pressed == YES, root.window.firstResponder == tabs[i], false});
        }
        scroll.paintBar(painter);
    }

    void paintBody(sequence::Painter& painter) const {
        const auto frame = [&](Region rect, Region gap = {}) {
            const auto outline = [&](Region bounds, std::uint32_t ink) {
                if (gap.empty()) { painter.outline(bounds, ink); return; }
                painter.fill({bounds.x, bounds.y, gap.x + 2 - bounds.x, 1}, ink);
                painter.fill({gap.right(), bounds.y, bounds.right() - gap.right(), 1}, ink);
                painter.fill({bounds.x, bounds.y, 1, bounds.height}, ink);
                painter.fill({bounds.right() - 1, bounds.y, 1, bounds.height}, ink);
                painter.fill({bounds.x, bounds.bottom() - 1, bounds.width, 1}, ink);
            };
            outline({rect.x + 1, rect.y + 1, rect.width, rect.height}, 0xffffffff);
            outline(rect, 0xffa0a0a0);
        };
        frame({0, 31, body.width - 1, 37}, toggles[1]);
        frame({0, 78, 97, 52});
        frame({100, 77, 87, 53}, toggles[4]);
        frame({190, 77, 85, 53}, toggles[5]);
        frame({278, 77, body.width - 279, 53}, toggles[6]);
        for (std::size_t i = 0; i < readouts.size(); ++i) {
            const auto rect = readoutFrames[i];
            painter.text(rect, state.readouts[i], sequence::Font::caption, 11, 0xff000000);
            paintInsetTextFrame(painter, rect, i == 0);
        }
        for (std::size_t i = 0; i < unitLabels.size(); ++i)
            painter.text(units[i], labels.units[i], sequence::Font::caption, 11, 0xff000000);
        for (std::size_t i = 0; i < checks.size(); ++i) {
            const auto& caption = labels.captions[i];
            auto* check = checks[i];
            paintPropertyCheck(painter, toggles[i], caption, classicDialogCaptionHeight(caption, 11, 9), check.enabled,
                state.active[i], check->pressed == YES, root.window.firstResponder == check);
        }
        paintClassicButton(painter, patchFrame, {.label = state.instrument, .enabled = patch.enabled,
            .hovered = patch->hovered == YES, .pressed = patch->pressed == YES, .focused = root.window.firstResponder == patch,
            .leftAlignedLabel = true});
        for (std::size_t i = 0; i < inputs.size(); ++i) {
            paintPropertyNumberBevel(painter, numbers[i], state.editable[i], 0xffd4d0c8);
            for (std::size_t j = 0; j < arrows[i].size(); ++j)
                paintPropertySpin(painter, arrow(i, j), j == 0, state.editable[i], arrows[i][j]->pressed == YES);
        }
    }
};

NativeBandInstrumentProperties::NativeBandInstrumentProperties(Labels labels, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions), [this](Key key) { return commandKey && commandKey(key); })) {}
NativeBandInstrumentProperties::~NativeBandInstrumentProperties() = default;
void NativeBandInstrumentProperties::update(State state, bool reset) { impl_->update(std::move(state), reset); }
void* NativeBandInstrumentProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativeBandInstrumentProperties::detach() { impl_->detach(); }

}
