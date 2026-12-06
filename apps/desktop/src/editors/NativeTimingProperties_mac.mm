#include "NativeTimingProperties.h"

#include "../appearance/BeatDivisionPaint.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/ClassicVerticalScrollArea.h"
#include "../appearance/PropertyFrame.h"

#include <algorithm>
#include <utility>
#include <vector>

namespace {
using Region = desktop::sequence::Rect;
NSRect native(Region r) { return NSMakeRect(r.x, r.y, r.width, r.height); }
constexpr Region meterLabel{35, 8, 95, 18}, meterButton{131, 8, 74, 18};
Region accessibleLabel(Region r) { return {r.x + 1, r.y + 1, r.width - 2, r.height - 2}; }
}

@interface ProducerTimingPropertiesRoot : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerTimingPropertiesRoot
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

namespace desktop {

struct NativeTimingProperties::Impl {
    struct Field {
        std::unique_ptr<ClassicTextInput> input;
        std::array<ProducerClassicExactButton*, 2> spins;
        Region caption, frame;
        Region spin(std::size_t index) const {
            return {frame.right(), frame.y + 8 * static_cast<float>(index), 16, 8};
        }
    };

    Labels labels;
    Actions actions;
    std::function<bool(Key)> command;
    State state;
    ProducerTimingPropertiesRoot* root = [ProducerTimingPropertiesRoot new];
    ProducerClassicExactButton* tab = nil;
    ProducerClassicExactButton* change = nil;
    std::vector<Field> fields;
    id monitor = nil;
    Region bounds{}, tabFrame{}, body{};
    bool updating = false;
    ClassicVerticalScrollArea scroll{[this] { background.invalidate(bounds); }, labels.scrollbar, {}, 0, 18};
    sequence::View background{[this](auto& p) { paintBackground(p); },
        {.surfaceName = "Timing properties tabs", .stackBelowSubviews = true}};
    sequence::View fieldFace{[this](auto& p) { paintFields(p); }, {
        .unavailableMessage = "Timing properties unavailable", .failureVariable = "PRODUCER_TIMING_PROPERTIES_SURFACE_FAILURE",
        .surfaceName = "Timing properties", .stackBelowSubviews = true}};
    sequence::View meterFace{[this](auto& p) { paintMeter(p); }, {
        .unavailableMessage = "Time Signature selection unavailable", .failureVariable = "PRODUCER_METER_SELECTION_SURFACE_FAILURE",
        .surfaceName = "Time Signature selection", .stackBelowSubviews = true}};

    Impl(Labels config, Actions handlers, std::function<bool(Key)> dispatch)
        : labels(std::move(config)), actions(std::move(handlers)), command(std::move(dispatch)) {
        tab = button(root, labels.tab, [this] { [root.window makeFirstResponder:tab]; });
        tab.state = NSControlStateValueOn;
        [tab setAccessibilitySelected:YES];
        auto* parent = static_cast<NSView*>(scroll.documentView());
        if (isMeter()) {
            addClassicDialogLabel(parent, accessibleLabel(meterLabel), labels.meterCaption.c_str());
            change = button(parent, labels.meterAction, [this] {
                if (state.meter && actions.openMeter) actions.openMeter(root);
            });
            change.frame = native(meterButton);
            change.toolTip = change.title;
        }
        fields.reserve(isMeter() ? 1 : labels.fields.size());
        for (std::size_t i = 0; i < (isMeter() ? 1 : labels.fields.size()); ++i) {
            const auto& title = labels.fields[i];
            const auto y = isMeter() ? 31.0f : 8.0f + 21 * static_cast<float>(i);
            const auto x = isMeter() ? 96.0f : 47.0f;
            const bool bpm = !isMeter() && i == 0;
            const auto caption = Region{35, y, x - 1, 16};
            addClassicDialogLabel(parent, accessibleLabel(caption), (bpm ? labels.tempoCaption : title).c_str());
            const auto submit = [this, i](const std::string& text) { edit(i, text, 0); };
            Field field{std::make_unique<ClassicTextInput>(title, "", ClassicTextInput::Actions{
                .submit = submit, .cancel = [this, i](bool restore) { if (restore) fields[i].input->setText(state.values[i]); },
                .tab = [this, i](bool backwards) { advance(static_cast<int>(i) + (isMeter() ? 2 : 1), backwards); },
                .blur = submit, .step = [this, i](int delta) { step(i, delta); }}, ClassicTextInput::Style{
                    .size = 10.5f, .textInset = {3, 1}, .editingInset = {2, 1}, .border = ClassicTextInput::Border::inset,
                    .digitLimit = bpm ? 0u : 10u, .characterLimit = bpm ? 10u : 0u}), {},
                caption, {35 + x, y, bpm ? 52.0f : 42.0f, 16}};
            for (std::size_t j = 0; j < field.spins.size(); ++j) {
                auto* spin = button(parent, std::string(j == 0 ? "Increase " : "Decrease ") +
                    (isMeter() ? "Measure" : std::array{"Tempo", "Measure", "Beat", "Tick"}[i]),
                    [this, i, j] { step(i, j == 0 ? 1 : -1); });
                spin->preservesMouseFocus = YES;
                spin.frame = native(field.spin(j));
                field.spins[j] = spin;
            }
            fields.push_back(std::move(field));
        }
        root->layout = [this] { layout(); };
    }

    ~Impl() {
        detach();
        root->layout = {};
        [root release];
    }

    bool isMeter() const { return labels.kind == Kind::meter; }

    ProducerClassicExactButton* button(NSView* parent, const std::string& title, std::function<void()> action) {
        auto* control = [ProducerClassicExactButton new];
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

    void update(State next, bool reset) {
        updating = true;
        const auto previous = std::exchange(state, std::move(next));
        if (reset) scroll.scrollTo(0);
        if (change) {
            change.enabled = state.meter.has_value();
            const auto description = state.meter ? meterText() + ", " + std::to_string(state.meter->grids) + " grids per beat"
                                                 : "No time signature at selection";
            [change setAccessibilityHelp:[NSString stringWithUTF8String:description.c_str()]];
        }
        for (std::size_t i = 0; i < fields.size(); ++i) {
            auto& field = fields[i];
            field.input->setEnabled(state.enabled);
            field.input->setEditable(state.enabled);
            field.input->setColours(state.enabled ? 0xff000000 : 0xff666666, state.enabled ? 0xffffffff : 0xffe9e9e9);
            if (reset || state.values[i] != previous.values[i] || !field.input->focused()) field.input->setText(state.values[i]);
            for (auto* spin : field.spins) spin.enabled = state.enabled;
        }
        const auto responder = root.window.firstResponder;
        if (change && responder == change && !change.enabled) [root.window makeFirstResponder:tab];
        updating = false;
        layout();
    }

    void edit(std::size_t i, const std::string& text, int delta) {
        if (updating || !state.enabled || !root.superview || !actions.edit) return;
        if (delta != 0 || text != state.values[i]) actions.edit(i, text, delta);
        fields[i].input->setText(state.values[i]);
    }

    void step(std::size_t i, int delta) { edit(i, fields[i].input->text(), delta); }

    void focusMeter() {
        if (!change.enabled || !root.window.isVisible) return;
        [root.window makeKeyWindow];
        [root.window makeFirstResponder:change];
        redraw();
    }

    void advance(int from, bool backwards) {
        const auto count = static_cast<int>(fields.size()) + (isMeter() ? 2 : 1);
        const auto next = (from + (backwards ? count - 1 : 1)) % count;
        if (next == 0 || !state.enabled) [root.window makeFirstResponder:tab];
        else if (isMeter() && next == 1) focusMeter();
        else {
            auto& field = fields[static_cast<std::size_t>(next - (isMeter() ? 2 : 1))];
            if (field.frame.y < scroll.offset()) scroll.scrollTo(field.frame.y);
            else if (field.frame.bottom() > scroll.offset() + scroll.viewport().height)
                scroll.scrollTo(field.frame.bottom() - scroll.viewport().height);
            field.input->focus();
        }
        redraw();
    }

    void layout() {
        if (!root.window) return;
        bounds = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        tabFrame = {7, 9, std::min(static_cast<float>(labels.tabWidth), bounds.width - 14), 23};
        tab.frame = native(tabFrame);
        const auto height = isMeter() ? 52.0f : 92.0f;
        scroll.setFrame({11, 32, bounds.width - 22, std::max(1.0f, bounds.height - 43)}, height);
        body = {0, 0, scroll.viewport().width, height};
        auto* parent = static_cast<NSView*>(scroll.documentView());
        background.attach(root, bounds);
        fieldFace.attach(parent, body);
        if (isMeter()) meterFace.attach(parent, {35, 8, 170, 18});
        for (auto& field : fields) field.input->attach(parent, field.frame, {}, ClassicTextInput::Host::peer);
        redraw();
    }

    bool handleKey(NSEvent* event) {
        if (event.window != root.window || event.charactersIgnoringModifiers.length != 1) return false;
        const auto key = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto flags = event.modifierFlags;
        const bool shift = flags & NSEventModifierFlagShift, control = flags & NSEventModifierFlagControl;
        const bool option = flags & NSEventModifierFlagOption, shortcut = flags & NSEventModifierFlagCommand;
        const auto responder = root.window.firstResponder;
        const bool windowFocused = responder == root.window;
        if (!control && !option && !shortcut && windowFocused && (key == '\t' || key == NSBackTabCharacter)) {
            [root.window makeFirstResponder:tab];
            return true;
        }
        if (!control && !option && !shortcut && (responder == tab || (change && responder == change))
            && (key == '\t' || key == NSBackTabCharacter)) {
            advance(responder == tab ? 0 : 1, shift || key == NSBackTabCharacter);
            return true;
        }
        if (!control && !option && !shortcut && !shift && change && responder == change
            && (key == '\r' || key == NSEnterCharacter || key == ' ')) {
            [change performClick:nil];
            return true;
        }
        const bool editing = std::ranges::any_of(fields, [](const Field& field) { return field.input->focused(); });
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
        return isMeter() ? nullptr : fields.front().input->accessibilityHandle();
    }

    void detach() {
        updating = true;
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        for (auto& field : fields) field.input->detach(false);
        scroll.stopTracking();
        meterFace.detach();
        fieldFace.detach();
        background.detach();
        [root removeFromSuperview];
        updating = false;
    }

    void redraw() {
        background.invalidate(bounds);
        fieldFace.invalidate(body);
        meterFace.invalidate({0, 0, 170, 18});
    }

    void paintBackground(sequence::Painter& p) const {
        paintPropertyPage(p, {7, 32, bounds.width - 14, bounds.height - 36});
        p.fill({7, 31, bounds.width - 14, 1}, 0xffffffff);
        paintPropertyTab(p, tabFrame, {labels.tab, classicDialogCaptionHeight(labels.tab, 12, propertyTabJapaneseHeight),
            6, true, true, tab->pressed == YES, root.window.firstResponder == tab, false});
        scroll.paintBar(p);
    }

    static void paintLabel(sequence::Painter& p, Region r, const std::string& title) {
        p.text({r.x + 5, r.y + 1, r.width - 10, r.height - 2}, title, sequence::Font::caption, 10.5f, 0xff000000,
            sequence::TextAlignment::left, 0.7f, true);
    }

    void paintFields(sequence::Painter& p) const {
        for (std::size_t i = 0; i < fields.size(); ++i) {
            const auto& field = fields[i];
            const auto& title = labels.fields[i];
            paintLabel(p, field.caption, !isMeter() && i == 0 ? labels.tempoCaption : title);
            for (std::size_t j = 0; j < field.spins.size(); ++j)
                paintPropertySpin(p, field.spin(j), j == 0, state.enabled, field.spins[j]->pressed == YES);
        }
    }

    std::string meterText() const {
        return state.meter ? std::to_string(state.meter->beats) + "/" + std::to_string(state.meter->denominator) : labels.none;
    }

    void paintMeter(sequence::Painter& p) const {
        paintLabel(p, {0, 0, 95, 18}, labels.meterCaption);
        paintClassicButton(p, {96, 0, 74, 18}, {"", 11, change.isEnabled, change->hovered == YES, change->pressed == YES,
            false, root.window.firstResponder == change});
        const auto offset = change->pressed ? 1.0f : 0.0f;
        const auto ink = change.isEnabled ? 0xff000000u : 0xff808080u;
        p.text({101 + offset, offset, 36, 18}, meterText(), sequence::Font::caption, 11, ink);
        if (state.meter) paintBeatDivision(p, {142 + offset, offset, 28, 18}, {state.meter->grids, state.meter->denominator}, ink, 11);
    }
};

NativeTimingProperties::NativeTimingProperties(Labels labels, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions), [this](Key key) { return commandKey && commandKey(key); })) {}
NativeTimingProperties::~NativeTimingProperties() = default;
void NativeTimingProperties::update(State state, bool reset) { impl_->update(std::move(state), reset); }
void NativeTimingProperties::focusMeter() { impl_->focusMeter(); }
void* NativeTimingProperties::attach(void* parent) { return impl_->attach(static_cast<NSView*>(parent)); }
void NativeTimingProperties::detach() { impl_->detach(); }
void NativeTimingProperties::didActivate() {
    if (!impl_->isMeter() && impl_->state.enabled) impl_->fields.front().input->focus();
}

}
