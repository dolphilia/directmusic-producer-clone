#include "NativeChordConnectionProperties.h"

#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/PropertyFrame.h"
#include "../appearance/PropertyNumberInput.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {

using Region = desktop::sequence::Rect;
constexpr std::array fields{Region{65, 88, 43, 18}, Region{254, 94, 43, 18}, Region{254, 125, 43, 18}};
constexpr std::array names{"Connection Weight", "Min Beats", "Max Beats"};
constexpr Region spinFrame(std::size_t i, std::size_t side) {
    const auto field = fields[i];
    return {field.right(), field.y + 9 * static_cast<float>(side), 15, 9};
}
constexpr Region inset(Region field) { return {field.x + 1, field.y + 1, field.width - 2, field.height - 2}; }
NSRect native(Region r) { return NSMakeRect(r.x, r.y, r.width, r.height); }

}

@interface ProducerChordConnectionView : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerChordConnectionView
- (BOOL)acceptsFirstResponder { return YES; }
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

namespace desktop {

struct NativeChordConnectionProperties::Impl {
    Labels labels;
    Values values;
    Edit edit;
    std::function<bool(Key)> command;
    ProducerChordConnectionView* root = [ProducerChordConnectionView new];
    ProducerClassicExactButton* tab = nil;
    NSTextField* hint = nil;
    std::array<std::unique_ptr<PropertyNumberInput>, fieldCount> inputs;
    std::array<std::array<ProducerClassicSpinButton*, 2>, fieldCount> spins{};
    Region bounds{}, tabFrame{};
    id keyboard = nil;
    bool updating = false;
    sequence::View background{[this](auto& p) { paint(p); }, {
        .unavailableMessage = "Connection Properties unavailable",
        .failureVariable = "PRODUCER_CONNECTION_PROPERTIES_SURFACE_FAILURE",
        .surfaceName = "Connection Properties", .stackBelowSubviews = true}};

    Impl(Labels config, Edit apply, std::function<bool(Key)> key)
        : labels(std::move(config)), edit(std::move(apply)), command(std::move(key)) {
        const auto height = classicDialogCaptionHeight(labels.tab, 12, propertyTabJapaneseHeight);
        const auto width = labels.tab == "Connection Properties" ? 134.0f
            : std::ceil(sequence::measureText(labels.tab, sequence::Font::caption, height)) + 15;
        tabFrame = {7, 4, width, 23};
        tab = button([ProducerClassicExactButton new], tabFrame, labels.tab,
            [this] { if (values[weight]) inputs[weight]->focus(); });
        tab.state = NSControlStateValueOn;
        [tab setAccessibilitySelected:YES];
        hint = addClassicDialogLabel(root, {}, labels.hint.c_str());
        addClassicDialogLabel(root, {191, 94, 60, 16}, labels.minimum.c_str());
        addClassicDialogLabel(root, {191, 125, 60, 16}, labels.maximum.c_str());
        for (std::size_t i = 0; i < fields.size(); ++i) {
            inputs[i] = std::make_unique<PropertyNumberInput>(names[i], 10, PropertyNumberInput::Actions{
                .submit = [this, i](const auto& value, int delta) { applyValue(i, value, delta); },
                .cancel = [this, i] { inputs[i]->update(text(i), values[i].has_value(), false); },
                .tab = [this, i](bool backwards) { focusAdjacent(static_cast<int>(i), backwards); },
                .blur = [this, i](const auto& value) { applyValue(i, value, 0); },
                .handlesTabKey = true}, "0123456789", 11, sequence::Point{2, 0});
            for (std::size_t side = 0; side < 2; ++side) {
                auto* spin = button([ProducerClassicSpinButton new], spinFrame(i, side),
                    std::string(side ? "Decrease " : "Increase ") + names[i],
                    [this, i, side] { applyValue(i, inputs[i]->text(), side ? -1 : 1); });
                spin->preservesMouseFocus = YES;
                spin.initialDelay = 0;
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
        control.title = [NSString stringWithUTF8String:title.c_str()];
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

    std::string text(std::size_t i) const { return values[i] ? std::to_string(*values[i]) : std::string{}; }

    void applyValue(std::size_t i, const std::string& value, int delta) {
        if (updating || !root.window.isVisible || !values[i] || !edit) return;
        if (delta != 0 || value != text(i)) edit(static_cast<Field>(i), value, delta);
        if (root.superview) inputs[i]->update(text(i), values[i].has_value(), false);
    }

    void update(Values next, bool reset) {
        const auto previous = std::exchange(values, next);
        updating = true;
        for (std::size_t i = 0; i < fields.size(); ++i) {
            const auto active = values[i].has_value();
            inputs[i]->update(text(i), active, active && !reset && previous[i] == values[i]);
            for (auto* spin : spins[i]) spin.enabled = active;
        }
        updating = false;
        redraw();
    }

    void focusAdjacent(int index, bool backwards) {
        const auto direction = backwards ? -1 : 1;
        for (auto i = index + direction; i >= 0 && i < fieldCount; i += direction) {
            const auto slot = static_cast<std::size_t>(i);
            if (!values[slot]) continue;
            inputs[slot]->focus();
            return;
        }
        [root.window makeFirstResponder:tab];
    }

    void layout() {
        if (!root.window) return;
        bounds = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        hint.frame = native({208, 63, bounds.width - 240, 18});
        background.attach(root, bounds);
        for (std::size_t i = 0; i < inputs.size(); ++i) inputs[i]->attach(root, inset(fields[i]));
        redraw();
    }

    bool handleKey(NSEvent* event) {
        if (event.window != root.window || event.charactersIgnoringModifiers.length != 1) return false;
        const auto key = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto flags = event.modifierFlags;
        constexpr auto modifiers = NSEventModifierFlagCommand | NSEventModifierFlagControl | NSEventModifierFlagOption;
        if (!(flags & modifiers) && (key == '\t' || key == NSBackTabCharacter) && root.window.firstResponder == tab) {
            const bool backwards = (flags & NSEventModifierFlagShift) || key == NSBackTabCharacter;
            focusAdjacent(backwards ? fieldCount : -1, backwards);
            return true;
        }
        if (!command) return false;
        const auto shortcut = bool(flags & NSEventModifierFlagCommand);
        if (key != NSF1FunctionKey && key != NSF11FunctionKey &&
            ((!shortcut && key != 0x1b) || std::ranges::any_of(inputs, [](const auto& input) { return input->focused(); }))) return false;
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
        return tab;
    }

    void detach() {
        updating = true;
        if (keyboard) [NSEvent removeMonitor:std::exchange(keyboard, nil)];
        for (const auto& pair : spins) for (auto* spin : pair) [spin stopRepeating];
        for (auto& input : inputs) input->detach();
        background.detach();
        [root removeFromSuperview];
        updating = false;
    }

    void redraw() { background.invalidate(bounds); }
    void paint(sequence::Painter& p) const {
        paintPropertyPage(p, {7, 27, bounds.width - 14, bounds.height - 31});
        p.fill({7, 26, bounds.width - 14, 1}, 0xffffffff);
        paintPropertyTab(p, tabFrame, {labels.tab, classicDialogCaptionHeight(labels.tab, 12, propertyTabJapaneseHeight),
            6, true, true, tab->pressed == YES, root.window.firstResponder == tab, false});
        paintPropertyFrame(p, {39, 41, 113, bounds.height - 48}, labels.weight);
        paintPropertyFrame(p, {162, 41, bounds.width - 199, bounds.height - 48}, labels.length);
        p.text({208, 63, bounds.width - 240, 18}, labels.hint, sequence::Font::caption,
            classicDialogCaptionHeight(labels.hint, 11, 10), 0xff000000, sequence::TextAlignment::centre);
        p.text({191, 94, 60, 16}, labels.minimum, sequence::Font::caption, 11, 0xff000000,
            sequence::TextAlignment::left, 0.7f, true);
        p.text({191, 125, 60, 16}, labels.maximum, sequence::Font::caption, 11, 0xff000000,
            sequence::TextAlignment::left, 0.7f, true);
        for (std::size_t i = 0; i < fields.size(); ++i) {
            const auto enabled = values[i].has_value();
            paintPropertyNumberBevel(p, fields[i], enabled);
            for (std::size_t side = 0; side < 2; ++side)
                paintPropertySpin(p, spinFrame(i, side), side == 0, enabled, spins[i][side]->pressed == YES);
        }
    }
};

NativeChordConnectionProperties::NativeChordConnectionProperties(Labels labels, Edit edit)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(edit),
        [this](Key key) { return commandKey && commandKey(key); })) {}
NativeChordConnectionProperties::~NativeChordConnectionProperties() = default;
void NativeChordConnectionProperties::update(Values values, bool reset) { impl_->update(values, reset); }
void* NativeChordConnectionProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativeChordConnectionProperties::detach() { impl_->detach(); }

}
