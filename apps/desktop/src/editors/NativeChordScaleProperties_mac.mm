#include "NativeChordScaleProperties.h"

#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <utility>

namespace {
using Region = desktop::sequence::Rect;
NSRect native(Region r) { return NSMakeRect(r.x, r.y, r.width, r.height); }
NSString* native(const std::string& s) { return [NSString stringWithUTF8String:s.c_str()]; }
constexpr Region rootFrame{24, 5, 27, 19}, nameFrame{88, 5, 132, 19}, playFrame{337, 5, 15, 15};
constexpr std::array<Region, 2> spinFrames{{{51, 5, 15, 9}, {51, 14, 15, 9}}};
constexpr std::array<Region, 2> spellingFrames{{{226, 5, 57, 19}, {287, 5, 53, 19}}};
Region inset(Region r) { return {r.x + 1, r.y + 1, r.width - 2, r.height - 2}; }
}

namespace desktop {

struct NativeChordScaleProperties::Impl : NativePropertyRows::UpperSection {
    Labels labels;
    Actions actions;
    State state;
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    NSTextField* rootLabel = nil;
    std::unique_ptr<ClassicTextInput> rootInput, nameInput;
    std::array<ProducerClassicExactButton*, 2> spins{};
    std::array<ProducerClassicDialogRadio*, 2> spelling{};
    ProducerClassicExactButton* play = nil;
    std::array<NSTextField*, 4> levels{};
    std::array<std::unique_ptr<NativeHarmonyKeyboard>, 8> keyboards;
    std::array<Region, 4> levelFrames{};
    Region bounds{};
    bool updating = false;
    sequence::View face{[this](auto& painter) { paint(painter); }, {
        .unavailableMessage = "Chord and scale unavailable", .failureVariable = "PRODUCER_CHORD_SCALE_SURFACE_FAILURE",
        .surfaceName = "Chord and scale", .stackBelowSubviews = true}};
    std::unique_ptr<NativePropertyRows> page;

    Impl(Labels configuration, Actions handlers, std::function<bool(Key)> dispatch)
        : labels(std::move(configuration)), actions(std::move(handlers)) {
        page = std::make_unique<NativePropertyRows>(labels.page, actions.rows, this);
        page->commandKey = std::move(dispatch);
        rootLabel = addClassicDialogLabel(root, inset(rootFrame), "");
        [rootLabel setAccessibilityLabel:native(labels.root)];
        rootInput = std::make_unique<ClassicTextInput>(labels.root, "", ClassicTextInput::Actions{
            .tab = [this](bool backwards) { step(0, backwards); },
            .step = [this](int delta) { transpose(delta); }},
            ClassicTextInput::Style{.size = 10, .selection = 0xff0066b8, .selectionInk = 0xffffffff,
                .textInset = {2, 0}, .editingInset = {2, 0}, .editable = false, .border = ClassicTextInput::Border::none});
        nameInput = std::make_unique<ClassicTextInput>(labels.name, "", ClassicTextInput::Actions{
            .submit = [this](const std::string& text) {
                if (!updating && state.name != text && actions.rows.edit) actions.rows.edit("chord.name", text);
            },
            .cancel = [this](bool restore) { if (restore) nameInput->setText(state.name); },
            .tab = [this](bool backwards) { step(3, backwards); }},
            ClassicTextInput::Style{.size = 10.5f, .textInset = {2, 0}, .editingInset = {1, 0}});
        for (std::size_t i = 0; i < spins.size(); ++i) {
            spins[i] = button([ProducerClassicExactButton new], i == 0 ? labels.raise : labels.lower, spinFrames[i],
                [this, i] { transpose(i == 0 ? 1 : -1); });
            spelling[i] = button([ProducerClassicDialogRadio new], i == 0 ? labels.sharps : labels.flats, spellingFrames[i],
                [this, i] { if (actions.spellWithFlats) actions.spellWithFlats(i != 0); });
        }
        play = button([ProducerClassicExactButton new], labels.play, playFrame,
            [this] { if (state.canPlay && actions.play) actions.play(); });
        for (std::size_t level = levels.size(); level-- > 0;) {
            const auto title = std::to_string(level + 1);
            levels[level] = addClassicDialogLabel(root, {}, title.c_str());
            keyboards[level * 2] = std::make_unique<NativeHarmonyKeyboard>("Chord Level " + title, 4, labels.on, labels.off,
                [this, level](unsigned note) { toggle(level, note, false); });
            keyboards[level * 2 + 1] = std::make_unique<NativeHarmonyKeyboard>("Scale Level " + title, 1, labels.on, labels.off,
                [this, level](unsigned note) { toggle(level, note, true); });
        }
    }

    ~Impl() override {
        page.reset();
        [root release];
    }

    template <typename Button>
    Button* button(Button* control, const std::string& title, Region bounds, std::function<void()> activate) {
        control.title = native(title);
        control.buttonType = NSButtonTypeMomentaryPushIn;
        control.focusRingType = NSFocusRingTypeNone;
        control.target = control;
        control.action = @selector(invoke:);
        control.frame = native(bounds);
        control->activate = std::move(activate);
        control->redraw = [this] { face.invalidate(this->bounds); };
        [root addSubview:control];
        [control release];
        return control;
    }

    void update(State next, bool reset) {
        updating = true;
        const auto previous = std::exchange(state, std::move(next));
        rootLabel.stringValue = native(state.root);
        rootLabel.hidden = state.signpost;
        rootInput->setText(state.root);
        if (reset || state.name != previous.name || !nameInput->focused()) nameInput->setText(state.name);
        spins[0].enabled = state.canRaise;
        spins[1].enabled = state.canLower;
        spelling[0].state = state.flats ? NSControlStateValueOff : NSControlStateValueOn;
        spelling[1].state = state.flats ? NSControlStateValueOn : NSControlStateValueOff;
        play.hidden = !state.showPlay;
        play.enabled = state.canPlay;
        for (std::size_t level = 0; level < state.levels.size(); ++level) {
            keyboards[level * 2]->update(state.levels[level].chord);
            keyboards[level * 2 + 1]->update(state.levels[level].scale);
        }
        page->update(std::move(state.rows), reset);
        updating = false;
        face.invalidate(bounds);
    }

    void toggle(std::size_t level, unsigned note, bool scale) {
        if (!updating && actions.toggle) actions.toggle(static_cast<unsigned>(level), note, scale);
    }

    void transpose(int delta) {
        if (!updating && actions.transpose && (delta > 0 ? state.canRaise : state.canLower)) actions.transpose(delta);
    }

    void attach(void* owner, Region region) override {
        auto* parent = static_cast<NSView*>(owner);
        root.frame = native(region);
        if (root.superview != parent) [parent addSubview:root];
        bounds = {0, 0, region.width, region.height};
        face.attach(root, bounds);
        const auto rowWidth = static_cast<int>(region.width) - 4;
        const auto scaleWidth = static_cast<float>(rowWidth * 17 / 100);
        const auto chordWidth = static_cast<float>(rowWidth - 48) - scaleWidth;
        for (std::size_t level = 0; level < levels.size(); ++level) {
            const auto top = 28 + 27 * static_cast<float>(3 - level);
            levelFrames[level] = {3, top, 19, 26};
            levels[level].frame = native(inset(levelFrames[level]));
            keyboards[level * 2]->attach(root, {32, top, chordWidth, 26});
            keyboards[level * 2 + 1]->attach(root, {32 + chordWidth + 11, top, scaleWidth, 26});
        }
        if (state.signpost) rootInput->attach(root, inset(rootFrame), {}, ClassicTextInput::Host::peer);
        else rootInput->detach(false);
        nameInput->attach(root, nameFrame, {}, ClassicTextInput::Host::peer);
        face.invalidate(bounds);
    }

    void detach() override {
        rootInput->detach(false);
        nameInput->detach(false);
        for (auto& keyboard : keyboards) keyboard->detach();
        face.detach();
        [root removeFromSuperview];
    }

    bool editing() const override { return nameInput->focused(); }

    bool go(int index) {
        if (index == 0) return state.signpost && rootInput->focus();
        if (index == 3) return nameInput->focus();
        if (index >= 7) return keyboards[static_cast<std::size_t>(index - 7)]->focus();
        auto* control = index < 3 ? static_cast<ProducerClassicDialogButton*>(spins[static_cast<std::size_t>(index - 1)])
             : index < 6 ? static_cast<ProducerClassicDialogButton*>(spelling[static_cast<std::size_t>(index - 4)]) : play;
        return control.enabled && !control.hidden && [root.window makeFirstResponder:control] == YES;
    }

    bool findAndFocus(int index, bool backwards) {
        const auto last = static_cast<int>(keyboards.size()) + 7;
        const auto direction = backwards ? -1 : 1;
        for (auto i = index + direction; i >= 0 && i < last; i += direction)
            if (go(i)) return true;
        return false;
    }

    bool focusFirstOrLast(bool backwards) override {
        return findAndFocus(backwards ? static_cast<int>(keyboards.size()) + 7 : -1, backwards);
    }

    void step(int index, bool backwards) {
        if (!findAndFocus(index, backwards)) page->focusAfterUpperSection(backwards);
    }

    bool advanceFocused(bool backwards) override {
        const auto responder = root.window.firstResponder;
        for (std::size_t i = 0; i < spins.size(); ++i) {
            if (responder == spins[i]) { step(static_cast<int>(i) + 1, backwards); return true; }
            if (responder == spelling[i]) { step(static_cast<int>(i) + 4, backwards); return true; }
        }
        if (responder == play) { step(6, backwards); return true; }
        for (std::size_t i = 0; i < keyboards.size(); ++i)
            if (keyboards[i]->focused()) { step(static_cast<int>(i) + 7, backwards); return true; }
        return false;
    }

    void paint(sequence::Painter& painter) const {
        if (state.signpost) paintPropertyNumberBevel(painter, rootFrame, true);
        else {
            painter.fill(rootFrame, 0xffffffff);
            painter.outline(rootFrame, 0xff777777);
            painter.text({rootFrame.x + 3, rootFrame.y, rootFrame.width - 3, rootFrame.height}, state.root,
                sequence::Font::caption, 11, 0xff000000, sequence::TextAlignment::left, 0.7f, true);
        }
        for (std::size_t i = 0; i < spins.size(); ++i) {
            paintPropertySpin(painter, spinFrames[i], i == 0, spins[i].enabled, spins[i]->pressed == YES);
            const auto& caption = i == 0 ? labels.sharps : labels.flats;
            const auto* control = spelling[i];
            paintPropertyRadioButton(painter, spellingFrames[i], caption, classicDialogCaptionHeight(caption, 11, 9),
                control.enabled, control.state == NSControlStateValueOn, control->pressed == YES, root.window.firstResponder == control);
        }
        for (std::size_t level = 0; level < levels.size(); ++level)
            painter.text(levelFrames[level], std::to_string(level + 1),
                level == state.activeLevel ? sequence::Font::captionBold : sequence::Font::caption, 11,
                0xff000000, sequence::TextAlignment::centre);
        if (state.showPlay) {
            const bool pressed = play->pressed == YES;
            paintClassicButton(painter, playFrame, {{}, 11, play.enabled, false, pressed, false, root.window.firstResponder == play});
            static const auto icons = [] {
                const auto colour = [](std::string svg, std::string_view ink) {
                    for (auto pos = svg.find("#000000"); pos != std::string::npos; pos = svg.find("#000000", pos + 7))
                        svg.replace(pos, 7, ink);
                    return svg;
                };
                const auto svg = sequence::bundledControlSvg("play-audition");
                return std::array{colour(svg, "#808080"), colour(svg, "#078600")};
            }();
            const auto shift = pressed ? 1.0f : 0.0f;
            painter.clip(playFrame, [&] { painter.svg({playFrame.x + 4 + shift, playFrame.y + 3 + shift, 7, 8}, icons[play.enabled]); });
        }
    }
};

NativeChordScaleProperties::NativeChordScaleProperties(Labels labels, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions), [this](Key key) { return commandKey && commandKey(key); })) {}
NativeChordScaleProperties::~NativeChordScaleProperties() = default;
void NativeChordScaleProperties::update(State state, bool reset) { impl_->update(std::move(state), reset); }
void NativeChordScaleProperties::focusSignpostRoot() { if (impl_->state.signpost) impl_->rootInput->focus(); }
bool NativeChordScaleProperties::snapshotChoices(const char* path) const { return impl_->page->snapshotChoices(path); }
void* NativeChordScaleProperties::attach(void* owner) { return impl_->page->attach(owner); }
void NativeChordScaleProperties::detach() { impl_->page->detach(); }

}
