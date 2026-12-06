#include "NativeDlsRegionProperties.h"

#include "NativeWavePropertyTabs_mac.h"
#include "../appearance/ClassicChoicePopup.h"
#include "../appearance/ClassicComboPaint.h"
#include "../appearance/PropertyNumberInput.h"
#include "../sequence/SequenceView.h"

#include <limits>

namespace {
using Region = desktop::sequence::Rect;
using Link = desktop::NativeDlsRegionProperties;
using Field = Link::Field;
using Check = Link::Check;
constexpr auto index(Check check) { return static_cast<std::size_t>(check); }
constexpr auto index(Field field) { return static_cast<std::size_t>(field); }
NSRect native(Region area) { return NSMakeRect(area.x, area.y, area.width, area.height); }
NSString* native(const std::string& text) { return [NSString stringWithUTF8String:text.c_str()]; }
constexpr Region place(float x, float y, float width, float height) { return {x+10, y+30, width, height}; }
Region inset(Region area) { return {area.x+1, area.y+1, area.width-2, area.height-2}; }
constexpr std::array checkFrames{place(58, 9, 109, 18), place(232, 9, 68, 18), place(58, 28, 105, 18),
    place(15, 69, 90, 19), place(15, 93, 90, 19), place(15, 117, 94, 19)};
constexpr auto channelFrame = place(167, 28, 128, 18);
constexpr std::array<const char*, Link::fieldCount> fieldNames{"Phase Group ID", "Root Note", "Attenuation (dB)", "Fine Tune (semitones)"};
constexpr std::array sliderMin{-24.0, -120.0}, sliderMax{96.0, 120.0};
constexpr int firstCheck = Link::fieldCount, firstSlider = firstCheck+Link::checkCount, channelControl = firstSlider+2;
constexpr std::array focusOrder{firstCheck, 0, firstCheck+1, firstCheck+2, channelControl,
    firstCheck+3, firstSlider, 2, firstCheck+4, firstSlider+1, 3, firstCheck+5, 1};
constexpr float sliderInset = 9;
}

@interface ProducerDlsRegionView : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerDlsRegionView
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

namespace desktop {

struct NativeDlsRegionProperties::Impl {
    Labels labels;
    Actions actions;
    State state;
    std::function<bool(Key)> command;
    ProducerDlsRegionView* root = [ProducerDlsRegionView new];
    std::array<ProducerClassicDialogCheckBox*, checkCount> checks{};
    std::array<std::unique_ptr<PropertyNumberInput>, fieldCount> inputs;
    std::array<ProducerClassicPropertySlider*, 2> sliders{};
    std::array<std::array<ProducerClassicExactButton*, 2>, 2> arrows{};
    std::array<std::unique_ptr<sequence::View>, 2> sliderFaces;
    std::array<NSTextField*, 2> units{};
    ProducerClassicDialogChoice* channel = nil;
    ClassicChoicePopup popup;
    std::array<Region, fieldCount> numberFrames{};
    std::array<Region, 2> sliderFrames{}, unitFrames{};
    Region bounds{};
    id monitor = nil;
    sequence::View face{[this](auto& painter) { paint(painter); }, {
        .unavailableMessage = "DLS region properties unavailable",
        .failureVariable = "PRODUCER_DLS_REGION_SURFACE_FAILURE", .surfaceName = "DLS region properties",
        .stackBelowSubviews = true}};
    WavePropertyTabStrip tabs{root, labels.tabs, actions.openTab, [this] { redraw(); }};

    Impl(Labels names, Actions callbacks, std::function<bool(Key)> dispatch)
        : labels(std::move(names)), actions(std::move(callbacks)), command(std::move(dispatch)) {
        for (std::size_t i = 0; i < checks.size(); ++i)
            checks[i] = button([ProducerClassicDialogCheckBox new], labels.checks[i], checkFrames[i], [this, i] {
                if (checks[i].enabled && actions.toggle) actions.toggle(static_cast<Check>(i), !state.checked[i]);
            });
        channel = button([ProducerClassicDialogChoice new], labels.channel, channelFrame, [this] { openChannel(false); });
        channel->selectedCaption = [this] { return state.channelCaption; };
        channel->openOnMouseDown = [this] { openChannel(true); };
        for (std::size_t i = 0; i < units.size(); ++i) {
            units[i] = addClassicDialogLabel(root, {}, i == 0 ? "dB" : "S/Tones");
            auto* slider = [ProducerClassicPropertySlider new];
            slider.accessibilityLabel = native(labels.checks[index(Check::attenuation)+i]);
            slider.minValue = sliderMin[i];
            slider.maxValue = sliderMax[i];
            slider->horizontalTrackInset = sliderInset;
            slider->redraw = [this, i] { redrawSlider(i); };
            slider->change = [this, i](double value, bool final) {
                if (final && sliders[i].enabled && value != state.levels[i] && actions.slide)
                    actions.slide(static_cast<Field>(index(Field::attenuation)+i), value);
            };
            sliders[i] = slider;
            [root addSubview:slider];
            [slider release];
            sliderFaces[i] = std::make_unique<sequence::View>([this, i](auto& painter) { paintSlider(painter, i); },
                sequence::ViewOptions{.unavailableMessage = "DLS region slider unavailable",
                    .failureVariable = "PRODUCER_DLS_REGION_SLIDER_SURFACE_FAILURE", .surfaceName = "DLS region slider",
                    .stackBelowSubviews = true});
        }
        for (std::size_t i = 0; i < inputs.size(); ++i) {
            const bool decimal = i >= index(Field::attenuation);
            inputs[i] = std::make_unique<PropertyNumberInput>(fieldNames[i],
                i == index(Field::phase) ? 10 : decimal ? std::numeric_limits<int>::max() : 4,
                PropertyNumberInput::Actions{
                    .submit = [this, i](const auto& text, int delta) {
                        if (enabled(i) && actions.edit && (delta || text != state.text[i])) actions.edit(static_cast<Field>(i), text, delta);
                        inputs[i]->update(state.text[i], enabled(i), false);
                    },
                    .cancel = [this, i] { inputs[i]->update(state.text[i], enabled(i), false); },
                    .tab = [this, i](bool backwards) { advance(static_cast<int>(i), backwards); },
                    .focusChanged = [this] { redraw(); }, .blur = [](const auto&) {},
                    .submitOnTab = false, .spinsWithArrowKeys = !decimal, .handlesTabKey = true},
                i == index(Field::phase) ? "0123456789" : "", 11, sequence::Point{2, 1},
                PropertyNumberInput::Selection::system, !decimal);
            if (!decimal) for (std::size_t j = 0; j < arrows[i].size(); ++j) {
                auto* spin = button([ProducerClassicExactButton new], std::string(j ? "Decrease " : "Increase ") + fieldNames[i],
                    {}, [this, i, j] { inputs[i]->spin(j ? -1 : 1); });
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

    bool enabled(std::size_t field) const {
        constexpr std::array controllingCheck{Check::phase, Check::root, Check::attenuation, Check::tuning};
        return state.available && state.checked[index(controllingCheck[field])];
    }

    void update(State next, bool reset) {
        if (reset || !next.available || !next.checked[index(Check::multichannel)] || next.channel != state.channel)
            closeChannel();
        const auto previous = std::exchange(state, std::move(next));
        for (std::size_t i = 0; i < checks.size(); ++i) {
            checks[i].enabled = state.available && (i != index(Check::master) || state.checked[index(Check::phase)]);
            checks[i].state = state.checked[i] ? NSControlStateValueOn : NSControlStateValueOff;
        }
        channel.enabled = state.available && state.checked[index(Check::multichannel)];
        for (std::size_t i = 0; i < inputs.size(); ++i) {
            inputs[i]->update(state.text[i], enabled(i), !reset && previous.text[i] == state.text[i]);
            if (i < arrows.size()) for (auto* spin : arrows[i]) spin.enabled = enabled(i);
        }
        for (std::size_t i = 0; i < sliders.size(); ++i) {
            sliders[i].enabled = enabled(index(Field::attenuation)+i);
            sliders[i].doubleValue = state.levels[i];
        }
        if (previous.available != state.available) layout();
        redraw();
    }

    void openChannel(bool mouseDown) {
        if (!channel.enabled || popup.visible()) return;
        std::vector<ClassicPopupItem> items;
        auto width = static_cast<int>(channelFrame.width);
        for (std::size_t i = 0; i < labels.channels.size(); ++i) {
            const auto& text = labels.channels[i];
            const auto height = classicDialogCaptionHeight(text, 11, 10.6f);
            width = std::max(width, static_cast<int>(std::ceil(sequence::measureText(text, sequence::Font::caption, height)))+4);
            items.push_back({static_cast<int>(i)+1, text, height, true});
        }
        const auto selected = state.channel <= 2 ? (state.channel == 2 ? 2 : 1) : 0;
        [root.window makeFirstResponder:channel];
        if (popup.open(root, {.anchor = channelFrame, .rowHeight = 11, .minimumWidth = width, .selectedId = selected,
            .selectionColour = 0xff0066b8, .failureVariable = "PRODUCER_COMBO_POPUP_SURFACE_FAILURE",
            .accessibilityLabel = labels.channel, .openedOnMouseDown = mouseDown}, std::move(items), [this](int id) {
                [channel setChoiceExpanded:NO];
                if (channel.enabled && root.window.isVisible) {
                    [root.window makeFirstResponder:channel];
                    if (id > 0 && id <= 2 && actions.chooseChannel) actions.chooseChannel(static_cast<unsigned>(id));
                }
                redraw();
            })) [channel setChoiceExpanded:YES];
        redraw();
    }

    void closeChannel() {
        popup.close();
        [channel setChoiceExpanded:NO];
    }

    NSControl* controlAt(int id) const {
        if (id == channelControl) return channel;
        if (id >= firstSlider) return sliders[static_cast<std::size_t>(id-firstSlider)];
        return checks[static_cast<std::size_t>(id-firstCheck)];
    }

    void advance(int previous, bool backwards) {
        const auto selected = std::ranges::find(focusOrder, previous);
        const auto size = static_cast<int>(focusOrder.size());
        const auto position = selected == focusOrder.end() ? (backwards ? size : -1) : static_cast<int>(selected-focusOrder.begin());
        const int step = backwards ? -1 : 1;
        for (int i = position+step; i >= 0 && i < size; i += step) {
            const auto id = focusOrder[static_cast<std::size_t>(i)];
            if (id < firstCheck) {
                if (!enabled(static_cast<std::size_t>(id))) continue;
                inputs[static_cast<std::size_t>(id)]->focus();
                return;
            }
            auto* control = controlAt(id);
            if (control.enabled && [root.window makeFirstResponder:control]) return;
        }
        [root.window makeFirstResponder:tabs.active()];
    }

    bool keyDown(NSEvent* event) {
        if (event.window != root.window || popup.visible() || event.charactersIgnoringModifiers.length != 1) return false;
        const auto key = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto flags = event.modifierFlags;
        const bool shift = flags & NSEventModifierFlagShift, control = flags & NSEventModifierFlagControl;
        const bool option = flags & NSEventModifierFlagOption, shortcut = flags & NSEventModifierFlagCommand;
        const auto responder = root.window.firstResponder;
        if (!shift && !control && !shortcut && responder == channel && channel.enabled) {
            if ((!option && (key == ' ' || key == '\r' || key == NSEnterCharacter || key == NSF4FunctionKey))
                || (option && key == NSDownArrowFunctionKey)) {
                openChannel(false);
                return true;
            }
            const bool previous = key == NSUpArrowFunctionKey || key == NSLeftArrowFunctionKey;
            const bool next = key == NSDownArrowFunctionKey || key == NSRightArrowFunctionKey;
            if (!option && (previous || next)) {
                const auto selected = state.channel <= 2 ? (state.channel == 2 ? 2 : 1) : 0;
                const auto requested = selected + (previous ? -1 : 1);
                if (requested >= 1 && requested <= 2 && actions.chooseChannel) actions.chooseChannel(static_cast<unsigned>(requested));
                return true;
            }
        }
        if (!control && !option && !shortcut) {
            const bool heading = responder == tabs.active();
            if (!shift && heading && (key == NSLeftArrowFunctionKey || key == NSRightArrowFunctionKey)) {
                tabs.move(key == NSLeftArrowFunctionKey);
                return true;
            }
            if (key == '\t' || key == NSBackTabCharacter) {
                const bool backwards = shift || key == NSBackTabCharacter;
                if (heading) { advance(-1, backwards); return true; }
                for (const auto id : focusOrder) if (id >= firstCheck && responder == controlAt(id)) {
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
        const auto number = numberFrames[i];
        return {number.right(), number.y + (j ? 8 : 0), 15, j ? 9.0f : 8.0f};
    }

    void layout() {
        if (!root.window) return;
        const auto oldWidth = bounds.width;
        bounds = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        if (oldWidth != bounds.width) closeChannel();
        const auto width = bounds.width-20;
        tabs.layout(bounds.width);
        numberFrames = {place(167, 10, 34, 17), place(114, 118, 41, 17),
            place(width-111, 70, 54, 18), place(width-111, 94, 54, 18)};
        sliderFrames = {place(104, 70, width-222, 18), place(104, 94, width-222, 18)};
        unitFrames = {place(width-56, 70, 54, 18), place(width-56, 94, 54, 18)};
        channel.hidden = !state.available;
        for (auto* check : checks) check.hidden = !state.available;
        for (std::size_t i = 0; i < sliders.size(); ++i) {
            sliders[i].hidden = units[i].hidden = !state.available;
            sliders[i].frame = native(sliderFrames[i]);
            units[i].frame = native(inset(unitFrames[i]));
            if (state.available) sliderFaces[i]->attach(root, sliderFrames[i]);
            else sliderFaces[i]->detach();
        }
        face.attach(root, bounds);
        for (std::size_t i = 0; i < inputs.size(); ++i) {
            if (i < arrows.size()) for (std::size_t j = 0; j < arrows[i].size(); ++j) {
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
        closeChannel();
        for (auto& input : inputs) input->detach();
        for (auto& slider : sliderFaces) slider->detach();
        face.detach();
        [root removeFromSuperview];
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
        const auto fraction = std::clamp((slider.doubleValue-sliderMin[i])/(sliderMax[i]-sliderMin[i]), 0.0, 1.0);
        const auto x = static_cast<float>(std::round(sliderInset + fraction * (width - 2 * sliderInset)));
        paintPropertySlider(painter, {sliderInset, 0, width-2*sliderInset, sliderFrames[i].height}, x,
            PropertySliderAppearance::standard, slider.enabled, root.window.firstResponder == slider);
    }

    void paint(sequence::Painter& painter) const {
        tabs.paint(painter, bounds);
        if (!state.available) return;
        painter.outline(place(0, 6, bounds.width-20, 45), 0xff9b9b9b);
        paintPropertyFrame(painter, place(0, 54, bounds.width-20, 86), labels.overrideTitle);
        for (std::size_t i = 0; i < checks.size(); ++i) {
            const auto& text = labels.checks[i];
            auto* check = checks[i];
            paintPropertyCheck(painter, checkFrames[i], text, classicDialogCaptionHeight(text, 11, 9), check.enabled,
                state.checked[i], check->pressed == YES, root.window.firstResponder == check);
        }
        paintClassicCombo(painter, channelFrame, {.caption = state.channelCaption,
            .textHeight = classicDialogCaptionHeight(state.channelCaption, 11, 10.6f),
            .background = channel.enabled ? 0xffffffffu : 0xfff0f0f0u, .arrowInk = channel.enabled ? 0xff000000u : 0xff808080u,
            .enabled = channel.enabled, .focused = root.window.firstResponder == channel, .popupOpen = popup.visible()});
        for (std::size_t i = 0; i < units.size(); ++i) {
            const auto area = unitFrames[i];
            painter.text({area.x+5, area.y+1, area.width-10, area.height-2}, i == 0 ? "dB" : "S/Tones",
                sequence::Font::caption, 11, 0xff000000, sequence::TextAlignment::left, 0.7f, true);
        }
        for (std::size_t i = 0; i < inputs.size(); ++i) {
            const auto area = numberFrames[i];
            const bool decimal = i >= index(Field::attenuation);
            paintPropertyNumberBevel(painter, area, enabled(i), decimal ? 0xffdedede : 0xffd4d0c8);
            if (decimal) {
                if (!enabled(i)) painter.text({area.x+6, area.y, area.width-6, area.height}, state.text[i],
                    sequence::Font::caption, 11, 0xff646464);
            } else {
                for (std::size_t j = 0; j < arrows[i].size(); ++j)
                    paintPropertySpin(painter, spinFrame(i,j), j == 0, enabled(i), arrows[i][j]->pressed == YES);
            }
        }
    }
};

NativeDlsRegionProperties::NativeDlsRegionProperties(Labels labels, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions), [this](Key key) { return commandKey && commandKey(key); })) {}
NativeDlsRegionProperties::~NativeDlsRegionProperties() = default;
void NativeDlsRegionProperties::update(State state, bool reset) { impl_->update(std::move(state), reset); }
bool NativeDlsRegionProperties::snapshotChoices(const char* path) const { return impl_->popup.writePNG(path); }
void* NativeDlsRegionProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativeDlsRegionProperties::detach() { impl_->detach(); }

}
