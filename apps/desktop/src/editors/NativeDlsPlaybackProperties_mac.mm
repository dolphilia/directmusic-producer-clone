#include "NativeDlsPlaybackProperties.h"

#include "NativeWavePropertyTabs_mac.h"
#include "../appearance/PropertyNumberInput.h"
#include "../sequence/SequenceView.h"

namespace {
using Region = desktop::sequence::Rect;
NSRect native(Region area) { return NSMakeRect(area.x, area.y, area.width, area.height); }
NSString* native(const std::string& text) { return [NSString stringWithUTF8String:text.c_str()]; }
constexpr Region place(float x, float y, float width, float height) { return {x+10, y+30, width, height}; }
Region inset(Region area) { return {area.x+1, area.y+1, area.width-2, area.height-2}; }
constexpr std::array checkFrames{place(40, 4, 176, 19), place(17, 34, 210, 17), place(17, 52, 210, 17), place(17, 94, 69, 17)};
constexpr std::array radioFrames{place(99, 94, 89, 17), place(191, 94, 137, 17)};
constexpr std::array numberFrames{place(137, 116, 65, 18), place(263, 116, 68, 18)};
constexpr std::array captionFrames{place(16, 73, 68, 18), place(98, 73, 87, 18), place(96, 116, 42, 18), place(217, 116, 44, 18)};
constexpr auto readoutFrame = place(187, 74, 68, 16);
constexpr std::array<const char*, 2> numberNames{"Loop Start", "Loop Length"};
constexpr int firstRadio = desktop::NativeDlsPlaybackProperties::checkCount, firstNumber = firstRadio+2, focusCount = firstNumber+2;
constexpr auto loopCheck = static_cast<std::size_t>(desktop::NativeDlsPlaybackProperties::Check::loop);
constexpr Region spinFrame(std::size_t field, std::size_t spin) {
    const auto area = numberFrames[field];
    return {area.right(), area.y + (spin ? 9 : 0), 15, 9};
}
}

@interface ProducerDlsPlaybackView : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerDlsPlaybackView
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

namespace desktop {

struct NativeDlsPlaybackProperties::Impl {
    Labels labels;
    Actions actions;
    State state;
    std::function<bool(Key)> command;
    ProducerDlsPlaybackView* root = [ProducerDlsPlaybackView new];
    std::array<ProducerClassicDialogCheckBox*, checkCount> checks{};
    std::array<ProducerClassicDialogRadio*, 2> radios{};
    std::array<std::unique_ptr<PropertyNumberInput>, 2> inputs;
    std::array<std::array<ProducerClassicExactButton*, 2>, 2> arrows{};
    std::array<NSTextField*, captionFrames.size()> captions{};
    NSTextField* sampleLength = nil;
    Region bounds{};
    id monitor = nil;
    sequence::View face{[this](auto& painter) { paint(painter); }, {
        .unavailableMessage = "DLS region playback unavailable",
        .failureVariable = "PRODUCER_DLS_REGION_PLAYBACK_SURFACE_FAILURE", .surfaceName = "DLS region playback",
        .stackBelowSubviews = true}};
    WavePropertyTabStrip tabs{root, labels.tabs, actions.openTab, [this] { redraw(); }};

    Impl(Labels names, Actions callbacks, std::function<bool(Key)> dispatch)
        : labels(std::move(names)), actions(std::move(callbacks)), command(std::move(dispatch)) {
        for (std::size_t i = 0; i < checks.size(); ++i)
            checks[i] = button([ProducerClassicDialogCheckBox new], labels.checks[i], checkFrames[i], [this, i] {
                if (checks[i].enabled && actions.toggle) actions.toggle(static_cast<Check>(i), checks[i].state != NSControlStateValueOn);
            });
        for (std::size_t i = 0; i < radios.size(); ++i)
            radios[i] = button([ProducerClassicDialogRadio new], labels.playback[i], radioFrames[i], [this, i] { selectPlayback(i); });
        for (std::size_t i = 0; i < captions.size(); ++i)
            captions[i] = addClassicDialogLabel(root, inset(captionFrames[i]), labels.captions[i].c_str());
        sampleLength = addClassicDialogLabel(root, inset(readoutFrame), "");
        sampleLength.accessibilityLabel = native(labels.length);
        for (std::size_t i = 0; i < inputs.size(); ++i) {
            inputs[i] = std::make_unique<PropertyNumberInput>(numberNames[i], 10, PropertyNumberInput::Actions{
                .submit = [this, i](const auto& text, int delta) {
                    if (loopEditable() && actions.edit && (delta || text != state.text[i])) actions.edit(i, text, delta);
                    inputs[i]->update(state.text[i], loopEditable(), false);
                },
                .cancel = [this, i] { inputs[i]->update(state.text[i], loopEditable(), false); },
                .tab = [this, i](bool backwards) { advance(firstNumber+static_cast<int>(i), backwards); },
                .focusChanged = [this] { redraw(); }, .blur = [](const auto&) {},
                .submitOnTab = false, .handlesTabKey = true},
                "0123456789", 11, sequence::Point{2, 1});
            for (std::size_t j = 0; j < arrows[i].size(); ++j) {
                auto* spin = button([ProducerClassicExactButton new], std::string(j ? "Decrease " : "Increase ") + numberNames[i],
                    spinFrame(i, j), [this, i, j] { inputs[i]->spin(j ? -1 : 1); });
                spin->preservesMouseFocus = YES;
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

    template<typename Button>
    Button* button(Button* control, const std::string& title, Region area, std::function<void()> activate) {
        control.title = native(title);
        control.frame = native(area);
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

    bool loopEditable() const { return state.available && state.overridden && state.looping; }

    void update(State next, bool reset) {
        const auto previous = std::exchange(state, std::move(next));
        const std::array checked{state.overridden, state.truncation, state.compression, state.looping};
        for (std::size_t i = 0; i < checks.size(); ++i) {
            checks[i].state = checked[i] ? NSControlStateValueOn : NSControlStateValueOff;
            checks[i].enabled = state.available && (i == 0 || state.overridden) && (i != loopCheck || state.hasFrames);
        }
        for (std::size_t i = 0; i < radios.size(); ++i) {
            radios[i].state = state.playback == i ? NSControlStateValueOn : NSControlStateValueOff;
            radios[i].enabled = loopEditable();
            inputs[i]->update(state.text[i], loopEditable(), !reset && previous.text[i] == state.text[i]);
            for (auto* spin : arrows[i]) spin.enabled = loopEditable();
        }
        captions[2].enabled = captions[3].enabled = loopEditable();
        sampleLength.stringValue = native(state.sampleLength);
        if (previous.available != state.available) layout();
        redraw();
    }

    void selectPlayback(std::size_t i) {
        if (loopEditable() && state.playback != i && actions.selectPlayback) actions.selectPlayback(static_cast<unsigned>(i));
    }

    NSControl* controlAt(int index) const {
        return index < firstRadio ? static_cast<NSControl*>(checks[static_cast<std::size_t>(index)])
            : radios[static_cast<std::size_t>(index - firstRadio)];
    }

    void advance(int previous, bool backwards) {
        const int step = backwards ? -1 : 1;
        for (int i = previous+step; i >= 0 && i < focusCount; i += step) {
            if (i >= firstNumber) {
                if (!loopEditable()) continue;
                inputs[static_cast<std::size_t>(i-firstNumber)]->focus();
                return;
            }
            auto* control = controlAt(i);
            if (control.enabled && [root.window makeFirstResponder:control]) return;
        }
        [root.window makeFirstResponder:tabs.active()];
    }

    bool keyDown(NSEvent* event) {
        if (event.window != root.window || event.charactersIgnoringModifiers.length != 1) return false;
        const auto key = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto flags = event.modifierFlags;
        const bool shift = flags & NSEventModifierFlagShift, control = flags & NSEventModifierFlagControl;
        const bool option = flags & NSEventModifierFlagOption, shortcut = flags & NSEventModifierFlagCommand;
        const auto responder = root.window.firstResponder;
        if (!control && !option && !shortcut) {
            const bool heading = responder == tabs.active();
            if (!shift && heading && (key == NSLeftArrowFunctionKey || key == NSRightArrowFunctionKey)) {
                tabs.move(key == NSLeftArrowFunctionKey);
                return true;
            }
            if (!shift && (key == NSLeftArrowFunctionKey || key == NSRightArrowFunctionKey || key == NSUpArrowFunctionKey
                || key == NSDownArrowFunctionKey)) {
                if (responder == radios[0] || responder == radios[1]) {
                    const auto next = responder == radios[0] ? 1u : 0u;
                    selectPlayback(next);
                    [root.window makeFirstResponder:radios[next]];
                    return true;
                }
            }
            if (key == '\t' || key == NSBackTabCharacter) {
                const bool backwards = shift || key == NSBackTabCharacter;
                if (heading) { advance(backwards ? focusCount : -1, backwards); return true; }
                for (int i = 0; i < firstNumber; ++i) if (responder == controlAt(i)) {
                    advance(i, backwards);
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
        tabs.layout(bounds.width);
        for (auto* check : checks) check.hidden = !state.available;
        for (auto* radio : radios) radio.hidden = !state.available;
        for (auto* label : captions) label.hidden = !state.available;
        sampleLength.hidden = !state.available;
        face.attach(root, bounds);
        for (std::size_t i = 0; i < inputs.size(); ++i) {
            for (auto* spin : arrows[i]) spin.hidden = !state.available;
            if (state.available) inputs[i]->attach(root, inset(numberFrames[i]), bounds, PropertyNumberInput::Host::parent);
            else inputs[i]->detach();
        }
        redraw();
    }

    void* attach(NSView* host) {
        if (root.superview != host) {
            root.frame = host.bounds;
            root.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
            [host addSubview:root];
        }
        if (!monitor) monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return keyDown(event) ? nil : event; }];
        layout();
        return tabs.active();
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        for (auto& input : inputs) input->detach();
        face.detach();
        [root removeFromSuperview];
    }

    void redraw() { face.invalidate(bounds); }

    void paint(sequence::Painter& painter) const {
        tabs.paint(painter, bounds);
        if (!state.available) return;
        painter.outline(place(10, 30, bounds.width-40, 108), 0xff9b9b9b);
        const auto caption = [&](Region area, const std::string& text, bool enabled) {
            painter.text({area.x+5, area.y+1, area.width-10, area.height-2}, text, sequence::Font::caption, 11,
                enabled ? 0xff000000 : 0xff777777, sequence::TextAlignment::left, 0.7f, true);
        };
        for (std::size_t i = 0; i < captions.size(); ++i) caption(captionFrames[i], labels.captions[i], captions[i].enabled);
        painter.fill(readoutFrame, 0xffdedede);
        painter.outline(readoutFrame, 0xffa0a0a0);
        caption(readoutFrame, state.sampleLength, true);
        for (std::size_t i = 0; i < checks.size(); ++i) {
            auto* check = checks[i];
            const auto& name = labels.checks[i];
            paintPropertyCheck(painter, checkFrames[i], name, classicDialogCaptionHeight(name, 11, 9), check.enabled,
                check.state == NSControlStateValueOn, check->pressed == YES, root.window.firstResponder == check);
        }
        for (std::size_t i = 0; i < radios.size(); ++i) {
            auto* radio = radios[i];
            const auto& name = labels.playback[i];
            paintPropertyRadioButton(painter, radioFrames[i], name, classicDialogCaptionHeight(name, 11, 9), radio.enabled,
                radio.state == NSControlStateValueOn, radio->pressed == YES, root.window.firstResponder == radio);
            paintPropertyNumberBevel(painter, numberFrames[i], loopEditable(), 0xffd4d0c8);
            for (std::size_t j = 0; j < arrows[i].size(); ++j)
                paintPropertySpin(painter, spinFrame(i,j), j == 0, loopEditable(), arrows[i][j]->pressed == YES);
        }
    }
};

NativeDlsPlaybackProperties::NativeDlsPlaybackProperties(Labels labels, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions), [this](Key key) { return commandKey && commandKey(key); })) {}
NativeDlsPlaybackProperties::~NativeDlsPlaybackProperties() = default;
void NativeDlsPlaybackProperties::update(State state, bool reset) { impl_->update(std::move(state), reset); }
void* NativeDlsPlaybackProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativeDlsPlaybackProperties::detach() { impl_->detach(); }

}
