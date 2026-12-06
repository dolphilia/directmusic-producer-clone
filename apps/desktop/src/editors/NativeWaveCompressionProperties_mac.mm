#include "NativeWaveCompressionProperties.h"

#include "NativeWavePropertyTabs_mac.h"
#include "../appearance/ClassicComboPaint.h"
#include "../appearance/PropertyNumberInput.h"
#include "../sequence/SequenceView.h"

namespace {
using Region = desktop::sequence::Rect;
NSRect native(Region area) { return NSMakeRect(area.x, area.y, area.width, area.height); }
NSString* native(const std::string& text) { return [NSString stringWithUTF8String:text.c_str()]; }
Region inset(Region area) { return {area.x + 1, area.y + 1, area.width - 2, area.height - 2}; }
Region place(float x, float y, float width, float height = 18) { return {x+10, y+30, std::max(0.0f, width), height}; }

constexpr std::size_t compressed = 0, streaming = 1, noPreroll = 2, readAhead = 3;
constexpr std::size_t aheadLabel = 5, aheadUnits = 7;
}

@interface ProducerWaveCompressionView : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerWaveCompressionView
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

namespace desktop {

struct NativeWaveCompressionProperties::Impl {
    Labels labels;
    Actions actions;
    State state;
    std::function<bool(Key)> command;
    ProducerWaveCompressionView* root = [ProducerWaveCompressionView new];
    std::array<ProducerClassicDialogCheckBox*, 3> checks{};
    std::array<ProducerClassicDialogCombo*, 2> combos{};
    std::array<NSTextField*, 8> captions{};
    std::array<NSTextField*, 3> readouts{};
    std::array<std::unique_ptr<PropertyNumberInput>, 2> inputs;
    std::array<std::array<ProducerClassicExactButton*, 2>, 2> arrows{};
    std::array<Region, 8> captionFrames{};
    std::array<Region, 3> checkFrames{}, readoutFrames{};
    std::array<Region, 2> comboFrames{}, numberFrames{};
    Region bounds{};
    id monitor = nil;
    sequence::View face{[this](auto& painter) { paint(painter); }, {
        .unavailableMessage = "Wave compression and streaming unavailable",
        .failureVariable = "PRODUCER_WAVE_COMPRESSION_SURFACE_FAILURE", .surfaceName = "Wave compression and streaming",
        .stackBelowSubviews = true}};
    WavePropertyTabStrip tabs{root, labels.tabs, actions.openTab, [this] { redraw(); }};

    Impl(Labels names, Actions callbacks, std::function<bool(Key)> dispatch)
        : labels(std::move(names)), actions(std::move(callbacks)), command(std::move(dispatch)) {
        checks[compressed] = button([ProducerClassicDialogCheckBox new], labels.checks[compressed], {});
        checks[compressed].enabled = NO;
        checks[compressed].toolTip = native(labels.noCodecTooltip);
        checks[streaming] = button([ProducerClassicDialogCheckBox new], labels.checks[streaming],
            [this] { if (actions.stream) actions.stream(!state.streaming); });
        checks[noPreroll] = button([ProducerClassicDialogCheckBox new], labels.checks[noPreroll],
            [this] { if (actions.noPreroll) actions.noPreroll(!state.noPreroll); });
        for (std::size_t i = 0; i < combos.size(); ++i) {
            auto* combo = button([ProducerClassicDialogCombo new], labels.combos[i], {});
            combo.enabled = NO;
            combo->selectedCaption = [this, i] { return i == 0 ? state.codec : labels.noCompression; };
            combos[i] = combo;
        }
        for (std::size_t i = 0; i < captions.size(); ++i)
            captions[i] = addClassicDialogLabel(root, {}, labels.captions[i].c_str());
        for (std::size_t i = 0; i < readouts.size(); ++i) {
            readouts[i] = addClassicDialogLabel(root, {}, "");
            readouts[i].accessibilityLabel = native(labels.readouts[i]);
        }
        constexpr std::array<const char*, 2> fieldNames{"Decompressed Start", "Read Ahead (ms)"};
        for (std::size_t i = 0; i < inputs.size(); ++i) {
            PropertyNumberInput::Actions numbers{};
            if (i == 1) {
                numbers.submit = [this](const auto& value, int delta) {
                    if (bufferEditable() && actions.readAhead && (delta || value != state.readAhead)) actions.readAhead(value, delta);
                    inputs[1]->update(state.readAhead, bufferEditable(), false);
                };
                numbers.cancel = [this] { inputs[1]->update(state.readAhead, bufferEditable(), false); };
                numbers.tab = [this](bool backwards) { advance(readAhead, backwards); };
                numbers.blur = [this](const auto& value) {
                    if (bufferEditable() && actions.readAhead && value != state.readAhead) actions.readAhead(value, 0);
                };
                numbers.submitOnTab = false;
                numbers.handlesTabKey = true;
            }
            numbers.focusChanged = [this] { redraw(); };
            inputs[i] = std::make_unique<PropertyNumberInput>(fieldNames[i], i == 0 ? 10 : 15, std::move(numbers),
                "0123456789", 11, sequence::Point{2, 1});
            for (std::size_t j = 0; j < arrows[i].size(); ++j) {
                auto* spin = button([ProducerClassicExactButton new], std::string(j == 0 ? "Increase " : "Decrease ") + fieldNames[i],
                    [this, i, j] { inputs[i]->spin(j == 0 ? 1 : -1); });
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

    bool bufferEditable() const { return state.available && state.canStream && state.streaming; }
    std::array<std::string, 3> readoutText() const { return {state.size, "1:1.000000", state.sampleCount}; }

    void update(State next, bool reset) {
        const auto previous = std::exchange(state, std::move(next));
        checks[streaming].enabled = state.canStream;
        checks[streaming].state = state.streaming ? NSControlStateValueOn : NSControlStateValueOff;
        checks[streaming].toolTip = native(state.standalone ? labels.streamingTooltip : labels.unavailableTooltip);
        checks[noPreroll].enabled = bufferEditable();
        checks[noPreroll].state = state.noPreroll ? NSControlStateValueOn : NSControlStateValueOff;
        inputs[0]->update("0", false, false);
        inputs[1]->update(state.readAhead, bufferEditable(), !reset && previous.readAhead == state.readAhead);
        for (auto* spin : arrows[0]) spin.enabled = NO;
        for (auto* spin : arrows[1]) spin.enabled = bufferEditable();
        const auto values = readoutText();
        for (std::size_t i = 0; i < values.size(); ++i) readouts[i].stringValue = native(values[i]);
        captions[aheadLabel].enabled = captions[aheadUnits].enabled = readouts[2].enabled = bufferEditable();
        captions[4].enabled = captions[6].enabled = NO;
        if (state.available != previous.available) layout();
        redraw();
    }

    void advance(int position, bool backwards) {
        const int step = backwards ? -1 : 1;
        for (int index = position+step; index >= static_cast<int>(streaming) && index <= static_cast<int>(readAhead); index += step) {
            if (index == static_cast<int>(readAhead)) {
                if (!bufferEditable()) continue;
                inputs[1]->focus();
                return;
            }
            auto* check = checks[static_cast<std::size_t>(index)];
            if (check.enabled && [root.window makeFirstResponder:check]) return;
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
            if (!shift && responder == tabs.active() && (key == NSLeftArrowFunctionKey || key == NSRightArrowFunctionKey)) {
                tabs.move(key == NSLeftArrowFunctionKey);
                return true;
            }
            if (key == '\t' || key == NSBackTabCharacter) {
                const bool backwards = shift || key == NSBackTabCharacter;
                if (responder == tabs.active()) advance(backwards ? readAhead+1 : compressed, backwards);
                else if (responder == checks[streaming]) advance(streaming, backwards);
                else if (responder == checks[noPreroll]) advance(noPreroll, backwards);
                else return false;
                return true;
            }
        }
        return command && (key == NSF1FunctionKey || key == NSF11FunctionKey || (!inputs[1]->focused() && (shortcut || key == 0x1b)))
            && command({key, shift, control, option, shortcut});
    }

    Region spinFrame(std::size_t i, std::size_t j) const {
        const auto field = numberFrames[i];
        return {field.right(), field.y + (j == 0 ? 0 : 9), 15, 9};
    }

    void layout() {
        if (!root.window) return;
        bounds = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        tabs.layout(bounds.width);
        const auto width = bounds.width - 20;
        checkFrames = {place(15, 11, 115), place(15, 109, 85), place(102, 109, 132)};
        comboFrames = {place(188, 11, width - 207), place(188, 33, width - 207)};
        captionFrames = {place(141, 11, 45), place(128, 33, 60), place(15, 55, 54), place(180, 55, 100),
            place(15, 76, 120), place(15, 129, 68), place(228, 76, 60), place(161, 129, 30)};
        readoutFrames = {place(70, 55, 94), place(281, 55, width - 300), place(194, 129, width - 213)};
        numberFrames = {place(136, 76, 69), place(85, 129, 55)};
        const auto position = [this](auto& controls, const auto& frames, bool labels = false) {
            for (std::size_t i = 0; i < controls.size(); ++i) {
                controls[i].frame = native(labels ? inset(frames[i]) : frames[i]);
                controls[i].hidden = !state.available || frames[i].empty();
            }
        };
        position(checks, checkFrames);
        position(combos, comboFrames);
        position(captions, captionFrames, true);
        position(readouts, readoutFrames, true);
        face.attach(root, bounds);
        for (std::size_t i = 0; i < inputs.size(); ++i) {
            for (std::size_t j = 0; j < arrows[i].size(); ++j) {
                arrows[i][j].frame = native(spinFrame(i, j));
                arrows[i][j].hidden = !state.available;
            }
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
        painter.outline(place(8, 10, bounds.width - 36, 88), 0xff9b9b9b);
        painter.outline(place(8, 109, bounds.width - 36, 43), 0xff9b9b9b);
        const auto text = [&](Region area, std::string_view value, bool enabled) {
            painter.text({area.x+5, area.y+1, area.width-10, area.height-2}, value, sequence::Font::caption,
                classicDialogCaptionHeight(value, 11.5f, 11), enabled ? 0xff000000 : 0xff777777,
                sequence::TextAlignment::left, 0.7f, true);
        };
        for (std::size_t i = 0; i < captionFrames.size(); ++i)
            text(captionFrames[i], labels.captions[i], captions[i].enabled);
        const auto values = readoutText();
        for (std::size_t i = 0; i < values.size(); ++i) {
            const auto area = readoutFrames[i];
            painter.fill(area, 0xffe5e5e5);
            painter.outline(area, readouts[i].enabled ? 0xffa0a0a0 : 0x80a0a0a0);
            text(area, values[i], readouts[i].enabled);
        }
        for (std::size_t i = 0; i < checks.size(); ++i) {
            auto* check = checks[i];
            const auto& title = labels.checks[i];
            paintPropertyCheck(painter, checkFrames[i], title, classicDialogCaptionHeight(title, 11, 9), check.enabled,
                check.state == NSControlStateValueOn, check->pressed == YES, root.window.firstResponder == check);
        }
        const std::array comboText{state.codec, labels.noCompression};
        for (std::size_t i = 0; i < comboText.size(); ++i)
            paintClassicCombo(painter, comboFrames[i], {.caption = comboText[i],
                .textHeight = classicDialogCaptionHeight(comboText[i], 11, 10.6f), .background = 0xfff0f0f0,
                .arrowInk = 0xff808080, .enabled = false});
        for (std::size_t i = 0; i < inputs.size(); ++i) {
            const auto enabled = i == 1 && bufferEditable();
            paintPropertyNumberBevel(painter, numberFrames[i], enabled, 0xffd4d0c8);
            for (std::size_t j = 0; j < arrows[i].size(); ++j)
                paintPropertySpin(painter, spinFrame(i, j), j == 0, enabled, arrows[i][j]->pressed == YES);
        }
    }
};

NativeWaveCompressionProperties::NativeWaveCompressionProperties(Labels labels, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions), [this](Key key) { return commandKey && commandKey(key); })) {}
NativeWaveCompressionProperties::~NativeWaveCompressionProperties() = default;
void NativeWaveCompressionProperties::update(State state, bool reset) { impl_->update(std::move(state), reset); }
void* NativeWaveCompressionProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativeWaveCompressionProperties::detach() { impl_->detach(); }

}
