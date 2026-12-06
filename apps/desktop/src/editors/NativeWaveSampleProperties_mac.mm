#include "NativeWaveSampleProperties.h"

#include "NativeWavePropertyTabs_mac.h"
#include "../appearance/PropertyNumberInput.h"
#include "../sequence/SequenceView.h"

namespace {
using Region = desktop::sequence::Rect;
NSRect native(Region area) { return NSMakeRect(area.x, area.y, area.width, area.height); }
NSString* native(const std::string& text) { return [NSString stringWithUTF8String:text.c_str()]; }
Region place(float x, float y, float width, float height) { return {x+10, y+30, width, height}; }
Region inset(Region area) { return {area.x + 1, area.y + 1, area.width - 2, area.height - 2}; }

using Sample = desktop::NativeWaveSampleProperties;
using Field = Sample::Field;
using Check = Sample::Check;
constexpr auto index(Field field) { return static_cast<std::size_t>(field); }
constexpr auto index(Check check) { return static_cast<std::size_t>(check); }
constexpr std::array<const char*, Sample::fieldCount> fieldNames{"Attenuation (dB)", "Fine Tune (semitones)", "Root Note",
    "Loop Start", "Loop End", "Loop Length", "Selection Start", "Selection End", "Selection Length"};
constexpr int firstSlider = Sample::fieldCount, firstCheck = firstSlider + 2, firstRadio = firstCheck + Sample::checkCount;
constexpr std::array focusOrder{firstSlider, 0, firstSlider+1, 1, 2, firstCheck, firstRadio, firstRadio+1,
    3, 4, 5, firstCheck+1, 6, 7, 8, firstCheck+2, firstCheck+3, firstCheck+4};
constexpr std::array sliderMin{-24.0, -120.0}, sliderMax{96.0, 120.0}, sliderStep{0.1, 0.01};
constexpr float sliderPaintInset = 9;
}

@interface ProducerWaveSampleView : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerWaveSampleView
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

namespace desktop {

struct NativeWaveSampleProperties::Impl {
    Labels labels;
    Actions actions;
    State state;
    std::function<bool(Key)> command;
    ProducerWaveSampleView* root = [ProducerWaveSampleView new];
    std::array<ProducerClassicDialogCheckBox*, checkCount> checks{};
    std::array<ProducerClassicDialogRadio*, 2> radios{};
    std::array<ProducerClassicPropertySlider*, 2> sliders{};
    std::array<NSTextField*, 10> captions{};
    std::array<std::unique_ptr<PropertyNumberInput>, fieldCount> inputs;
    std::array<std::array<ProducerClassicExactButton*, 2>, fieldCount> arrows{};
    std::array<std::unique_ptr<sequence::View>, 2> sliderFaces;
    std::array<Region, 10> captionFrames{};
    std::array<Region, fieldCount> numberFrames{};
    std::array<Region, checkCount> checkFrames{};
    std::array<Region, 2> sliderFrames{}, radioFrames{};
    Region bounds{};
    id monitor = nil;
    bool updating = false;
    sequence::View face{[this](auto& painter) { paint(painter); }, {
        .unavailableMessage = "Wave sample form unavailable",
        .failureVariable = "PRODUCER_WAVE_SAMPLE_NUMBER_SURFACE_FAILURE", .surfaceName = "Wave sample form",
        .stackBelowSubviews = true}};
    WavePropertyTabStrip tabs{root, labels.tabs, actions.openTab, [this] { redraw(); }};

    Impl(Labels names, Actions callbacks, std::function<bool(Key)> dispatch)
        : labels(std::move(names)), actions(std::move(callbacks)), command(std::move(dispatch)) {
        for (std::size_t i = 0; i < captions.size(); ++i)
            captions[i] = addClassicDialogLabel(root, {}, labels.captions[i].c_str());
        for (std::size_t i = 0; i < checks.size(); ++i)
            checks[i] = button([ProducerClassicDialogCheckBox new], labels.checkTitles[i], [this, i] {
                if (!updating && state.checkEnabled[i] && actions.toggle) actions.toggle(static_cast<Check>(i), !state.checked[i]);
            });
        for (std::size_t i = 0; i < sliders.size(); ++i) {
            radios[i] = button([ProducerClassicDialogRadio new], labels.playback[i], [this, i] { selectPlayback(i); });
            auto* slider = [ProducerClassicPropertySlider new];
            slider.accessibilityLabel = native(fieldNames[i]);
            slider.minValue = sliderMin[i];
            slider.maxValue = sliderMax[i];
            slider->valueStep = sliderStep[i];
            slider->redraw = [this, i] { redrawSlider(i); };
            slider->change = [this, i](double value, bool final) {
                if (final && !updating && state.enabled[i] && value != state.levels[i] && actions.slide)
                    actions.slide(static_cast<Field>(i), value);
            };
            sliders[i] = slider;
            [root addSubview:slider];
            [slider release];
            sliderFaces[i] = std::make_unique<sequence::View>([this, i](auto& painter) { paintSlider(painter, i); },
                sequence::ViewOptions{.unavailableMessage = "Wave sample slider unavailable",
                    .failureVariable = "PRODUCER_WAVE_SAMPLE_SLIDER_SURFACE_FAILURE", .surfaceName = "Wave sample slider",
                    .stackBelowSubviews = true});
        }
        for (std::size_t i = 0; i < inputs.size(); ++i) {
            const bool level = i < 2;
            const bool note = i == index(Field::root);
            inputs[i] = std::make_unique<PropertyNumberInput>(fieldNames[i], level ? 9 : note ? 4 : 10,
                PropertyNumberInput::Actions{
                    .submit = [this, i](const auto& text, int delta) {
                        edit(i, text, delta);
                        inputs[i]->update(state.text[i], state.enabled[i], false);
                    },
                    .cancel = [this, i] { inputs[i]->update(state.text[i], state.enabled[i], false); },
                    .tab = [this, i](bool backwards) { advance(static_cast<int>(i), backwards); },
                    .focusChanged = [this] { redraw(); },
                    .blur = [this, i](const auto& text) {
                        if (state.hasEditor && (i == index(Field::loopStart) || i == index(Field::loopEnd))) edit(i, text, 0);
                    },
                    .submitOnTab = false, .handlesTabKey = true},
                level ? "-0123456789." : note ? "" : "0123456789", 11, sequence::Point{2, 1});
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

    bool visibleField(std::size_t i) const { return state.available && (state.standalone || i < index(Field::selectionStart)); }

    bool visibleCheck(std::size_t i) const {
        if (!state.available) return false;
        if (i == index(Check::loop)) return true;
        return i == index(Check::lockLoop) ? state.hasEditor : state.standalone;
    }

    void edit(std::size_t i, const std::string& text, int delta) {
        if (!updating && root.window.isVisible && state.enabled[i] && actions.edit && (delta || text != state.text[i]))
            actions.edit(static_cast<Field>(i), text, delta);
    }

    void selectPlayback(std::size_t i) {
        if (radios[i].enabled && actions.selectPlayback && state.playback != i) actions.selectPlayback(static_cast<unsigned>(i));
    }

    void update(State next, bool reset) {
        updating = true;
        const auto previous = std::exchange(state, std::move(next));
        for (std::size_t i = 0; i < inputs.size(); ++i) {
            inputs[i]->update(state.text[i], state.enabled[i], !reset && previous.text[i] == state.text[i]);
            for (auto* spin : arrows[i]) spin.enabled = state.enabled[i];
        }
        for (std::size_t i = 0; i < checks.size(); ++i) {
            checks[i].enabled = state.checkEnabled[i];
            checks[i].state = state.checked[i] ? NSControlStateValueOn : NSControlStateValueOff;
        }
        for (std::size_t i = 0; i < sliders.size(); ++i) {
            sliders[i].enabled = state.enabled[i];
            sliders[i].doubleValue = state.levels[i];
            sliders[i]->horizontalTrackInset = state.standalone ? 8 : sliderPaintInset;
            radios[i].enabled = state.enabled[index(Field::loopStart)];
            radios[i].state = state.playback == i ? NSControlStateValueOn : NSControlStateValueOff;
        }
        captions[5].stringValue = native(state.sampleLength);
        if (previous.available != state.available || previous.standalone != state.standalone || previous.hasEditor != state.hasEditor)
            layout();
        updating = false;
        redraw();
    }

    NSControl* controlAt(int id) const {
        if (id >= firstRadio) return radios[static_cast<std::size_t>(id - firstRadio)];
        if (id >= firstCheck) return checks[static_cast<std::size_t>(id - firstCheck)];
        return sliders[static_cast<std::size_t>(id - firstSlider)];
    }

    void advance(int previous, bool backwards) {
        const auto current = std::ranges::find(focusOrder, previous);
        const auto size = static_cast<int>(focusOrder.size());
        const auto position = current == focusOrder.end() ? (backwards ? size : -1) : static_cast<int>(current - focusOrder.begin());
        const int step = backwards ? -1 : 1;
        for (int next = position + step; next >= 0 && next < size; next += step) {
            const auto id = focusOrder[static_cast<std::size_t>(next)];
            if (id < firstSlider) {
                if (!visibleField(static_cast<std::size_t>(id)) || !state.enabled[static_cast<std::size_t>(id)]) continue;
                inputs[static_cast<std::size_t>(id)]->focus();
                return;
            }
            auto* control = controlAt(id);
            if (!control.hidden && control.enabled && [root.window makeFirstResponder:control]) return;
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
            if (!shift && (key == NSLeftArrowFunctionKey || key == NSRightArrowFunctionKey || key == NSUpArrowFunctionKey
                || key == NSDownArrowFunctionKey) && (responder == radios[0] || responder == radios[1])) {
                const auto next = responder == radios[0] ? 1u : 0u;
                selectPlayback(next);
                [root.window makeFirstResponder:radios[next]];
                return true;
            }
            if (key == '\t' || key == NSBackTabCharacter) {
                const bool backwards = shift || key == NSBackTabCharacter;
                if (responder == tabs.active()) { advance(-1, backwards); return true; }
                for (const auto id : focusOrder) if (id >= firstSlider && responder == controlAt(id)) {
                    advance(id, backwards);
                    return true;
                }
            }
        }
        const bool editing = std::ranges::any_of(inputs, [](const auto& field) { return field->focused(); });
        return command && (key == NSF1FunctionKey || key == NSF11FunctionKey || (!editing && (shortcut || key == 0x1b)))
            && command({key, shift, control, option, shortcut});
    }

    Region spinFrame(std::size_t i, std::size_t j) const {
        const auto bounds = numberFrames[i];
        const auto half = std::floor(bounds.height / 2);
        return {bounds.right(), bounds.y + (j ? half : 0), 15, j ? bounds.height - half : half};
    }

    void layout() {
        if (!root.window) return;
        bounds = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        tabs.layout(bounds.width);
        const auto column = state.hasEditor ? std::array{78.0f, 163.0f, 248.0f} : std::array{82.0f, 183.0f, 284.0f};
        const auto numberWidth = state.hasEditor ? 63.0f : 69.0f;
        captionFrames = {place(12, 8, 80, 17), place(12, 28, 80, 17), place(326, 8, 42, 17), place(326, 28, 45, 17),
            place(12, 51, 68, 18), place(192, 51, 155, 18), place(column[0], 94, 82, 16), place(column[1], 94, 82, 16),
            place(column[2], 94, 82, 16), place(12, 131, 68, 17)};
        numberFrames = {place(260, 8, 47, 17), place(260, 28, 47, 17), place(82, 51, 53, 18),
            place(column[0], 111, numberWidth, 19), place(column[1], 111, numberWidth, 19), place(column[2], 111, numberWidth, 19),
            place(column[0], 131, 63, 17), place(column[1], 131, 63, 17), place(column[2], 131, 63, 17)};
        checkFrames = {place(12, 73, 66, 18), place(column[2]+84, 111, 52, 19), place(column[2]+84, 131, 52, 17),
            place(12, 151, 174, 18), place(198, 151, 170, 18)};
        sliderFrames = {place(88, 8, 164, 17), place(88, 28, 164, 17)};
        radioFrames = {place(82, 73, 92, 18), place(180, 73, 136, 18)};
        for (std::size_t i = 0; i < captions.size(); ++i) {
            captions[i].hidden = !state.available || (i == 9 && !state.standalone);
            captions[i].frame = native(inset(captionFrames[i]));
        }
        for (std::size_t i = 0; i < checks.size(); ++i) {
            checks[i].hidden = !visibleCheck(i);
            checks[i].frame = native(checkFrames[i]);
        }
        for (std::size_t i = 0; i < sliders.size(); ++i) {
            sliders[i].hidden = radios[i].hidden = !state.available;
            sliders[i].frame = native(sliderFrames[i]);
            radios[i].frame = native(radioFrames[i]);
            if (state.available) sliderFaces[i]->attach(root, sliderFrames[i]);
            else sliderFaces[i]->detach();
        }
        face.attach(root, bounds);
        for (std::size_t i = 0; i < inputs.size(); ++i) {
            const auto visible = visibleField(i);
            for (std::size_t j = 0; j < arrows[i].size(); ++j) {
                arrows[i][j].frame = native(spinFrame(i, j));
                arrows[i][j].hidden = !visible;
            }
            if (visible) inputs[i]->attach(root, inset(numberFrames[i]), bounds, PropertyNumberInput::Host::parent);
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
        updating = true;
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        for (auto& input : inputs) input->detach();
        for (auto& slider : sliderFaces) slider->detach();
        face.detach();
        [root removeFromSuperview];
        updating = false;
    }

    void redrawSlider(std::size_t i) {
        if (sliderFaces[i]) sliderFaces[i]->invalidate({0, 0, sliderFrames[i].width, sliderFrames[i].height});
    }

    void redraw() {
        face.invalidate(bounds);
        for (std::size_t i = 0; i < sliders.size(); ++i) redrawSlider(i);
    }

    void paintSlider(sequence::Painter& painter, std::size_t i) const {
        auto* slider = sliders[i];
        const auto width = sliderFrames[i].width;
        const auto inset = static_cast<float>(slider->horizontalTrackInset);
        const auto fraction = std::clamp((slider.doubleValue-sliderMin[i])/(sliderMax[i]-sliderMin[i]), 0.0, 1.0);
        const auto x = static_cast<float>(std::round(inset + fraction * (width - 2 * inset)));
        paintPropertySlider(painter, {sliderPaintInset, 0, width-2*sliderPaintInset, sliderFrames[i].height}, x,
            state.standalone ? PropertySliderAppearance::standard : PropertySliderAppearance::standardWithFocus,
            slider.enabled, root.window.firstResponder == slider);
    }

    void paint(sequence::Painter& painter) const {
        tabs.paint(painter, bounds);
        if (!state.available) return;
        for (std::size_t i = 0; i < captions.size(); ++i) {
            if (captions[i].hidden) continue;
            auto area = captionFrames[i];
            const auto& text = i == 5 ? state.sampleLength : labels.captions[i];
            painter.text({area.x+5, area.y+1, area.width-10, area.height-2}, text, sequence::Font::caption,
                classicDialogCaptionHeight(text, 12, 11), 0xff000000, sequence::TextAlignment::left, 0.7f, true);
        }
        for (std::size_t i = 0; i < checks.size(); ++i) if (visibleCheck(i)) {
            auto* control = checks[i];
            const auto& text = labels.checks[i];
            paintPropertyCheck(painter, checkFrames[i], text, classicDialogCaptionHeight(text, 11, 9), control.enabled,
                state.checked[i], control->pressed == YES, root.window.firstResponder == control);
        }
        for (std::size_t i = 0; i < radios.size(); ++i) {
            auto* control = radios[i];
            const auto& text = labels.playback[i];
            paintPropertyRadioButton(painter, radioFrames[i], text, classicDialogCaptionHeight(text, 11, 9), control.enabled,
                state.playback == i, control->pressed == YES, root.window.firstResponder == control);
        }
        for (std::size_t i = 0; i < inputs.size(); ++i) if (visibleField(i)) {
            paintPropertyNumberBevel(painter, numberFrames[i], state.enabled[i], 0xffd4d0c8);
            for (std::size_t j = 0; j < arrows[i].size(); ++j)
                paintPropertySpin(painter, spinFrame(i, j), j == 0, state.enabled[i], arrows[i][j]->pressed == YES);
        }
    }
};

NativeWaveSampleProperties::NativeWaveSampleProperties(Labels labels, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions), [this](Key key) { return commandKey && commandKey(key); })) {}
NativeWaveSampleProperties::~NativeWaveSampleProperties() = default;
void NativeWaveSampleProperties::update(State state, bool reset) { impl_->update(std::move(state), reset); }
void* NativeWaveSampleProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativeWaveSampleProperties::detach() { impl_->detach(); }

}
