#include "NativeChordMapProperties.h"

#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <cmath>
#include <utility>

namespace {

using Region = desktop::sequence::Rect;
constexpr Region nameLabelFrame{39, 31, 34, 16}, nameFrame{73, 31, 118, 17}, modeFrame{15, 113, 77, 53};
constexpr std::array modeFrames{Region{20, 125, 66, 17}, Region{20, 142, 66, 17}};
NSRect native(Region r) { return NSMakeRect(r.x, r.y, r.width, r.height); }

}

@interface ProducerChordMapPropertiesView : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerChordMapPropertiesView
- (BOOL)acceptsFirstResponder { return YES; }
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

namespace desktop {

struct NativeChordMapProperties::Impl {
    Labels labels;
    Actions actions;
    State state;
    std::function<bool(Key)> command;
    ProducerChordMapPropertiesView* root = [ProducerChordMapPropertiesView new];
    ProducerClassicExactButton* tab = nil;
    std::array<ProducerClassicDialogRadio*, 2> modes{};
    ClassicTextInput name;
    Region bounds{}, tabFrame{};
    id keyboard = nil;
    bool updating = false;
    sequence::View background{[this](auto& p) { paint(p); }, {
        .unavailableMessage = "Chordmap Properties unavailable",
        .failureVariable = "PRODUCER_CHORDMAP_PROPERTIES_SURFACE_FAILURE",
        .surfaceName = "Chordmap Properties", .stackBelowSubviews = true}};

    Impl(Labels config, Actions edit, std::function<bool(Key)> key)
        : labels(std::move(config)), actions(std::move(edit)), command(std::move(key)),
          name(labels.nameField, "", ClassicTextInput::Actions{
              .submit = [this](const auto& text) { rename(text); },
              .cancel = [this](bool restore) { if (restore) name.setText(state.name); },
              .tab = [this](bool backwards) { [root.window makeFirstResponder:backwards ? tab : modes[0]]; },
              .blur = [this](const auto& text) { rename(text); }},
              ClassicTextInput::Style{.size = 11, .textInset = {3, 0}, .editingInset = {2, 0},
                  .border = ClassicTextInput::Border::bevel, .outlineColour = 0}) {
        const auto height = classicDialogCaptionHeight(labels.tab, 12, propertyTabJapaneseHeight);
        tabFrame = {7, 4, std::ceil(sequence::measureText(labels.tab, sequence::Font::caption, height)) + 15, 23};
        tab = attachButton([ProducerClassicExactButton new], tabFrame, labels.tab, [this] { name.focus(); });
        tab.state = NSControlStateValueOn;
        [tab setAccessibilitySelected:YES];
        addClassicDialogLabel(root, nameLabelFrame, labels.name.c_str());
        for (std::size_t i = 0; i < modes.size(); ++i)
            modes[i] = attachButton([ProducerClassicDialogRadio new], modeFrames[i], labels.modeChoices[i],
                [this, i] { changeMode(i == 1); });
        root->layout = [this] { layout(); };
    }

    ~Impl() {
        detach();
        root->layout = {};
        [root release];
    }

    template <typename Button>
    Button* attachButton(Button* control, Region frame, const std::string& title, std::function<void()> activate) {
        control.frame = native(frame);
        control.title = [NSString stringWithUTF8String:title.c_str()];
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

    void rename(const std::string& text) {
        if (updating || !root.window.isVisible || text == state.name || !actions.rename) return;
        actions.rename(text);
        if (root.superview) name.setText(state.name);
    }

    void changeMode(bool variable) {
        if (!updating && root.window.isVisible && state.variable != variable && actions.changeMode)
            actions.changeMode(variable);
    }

    void update(State next, bool reset) {
        const bool nameChanged = state.name != next.name;
        state = std::move(next);
        updating = true;
        if (reset || nameChanged || !name.focused()) name.setText(state.name);
        for (std::size_t i = 0; i < modes.size(); ++i) {
            const bool selected = (i == 1) == state.variable;
            modes[i].state = selected ? NSControlStateValueOn : NSControlStateValueOff;
            [modes[i] setAccessibilitySelected:selected];
        }
        updating = false;
        redraw();
    }

    void layout() {
        if (!root.window) return;
        bounds = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        background.attach(root, bounds);
        if (name.attach(root, nameFrame, {}, ClassicTextInput::Host::peer)) {
            auto* field = static_cast<NSView*>(name.accessibilityHandle());
            root.nextKeyView = tab;
            tab.nextKeyView = field;
            field.nextKeyView = modes[0];
            modes[0].nextKeyView = modes[1];
            modes[1].nextKeyView = tab;
        }
        redraw();
    }

    bool handleKey(NSEvent* event) {
        if (event.window != root.window || event.charactersIgnoringModifiers.length != 1) return false;
        const auto key = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto flags = event.modifierFlags;
        constexpr auto modifiers = NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift;
        const auto responder = root.window.firstResponder;
        if (!(flags & modifiers) && (responder == modes[0] || responder == modes[1]) &&
            (key == NSUpArrowFunctionKey || key == NSDownArrowFunctionKey ||
                key == NSLeftArrowFunctionKey || key == NSRightArrowFunctionKey)) {
            const auto variable = responder == modes[0];
            changeMode(variable);
            [root.window makeFirstResponder:modes[static_cast<std::size_t>(variable)]];
            return true;
        }
        const auto shortcut = bool(flags & NSEventModifierFlagCommand);
        if (!command || (key != NSF1FunctionKey && key != NSF11FunctionKey &&
            ((!shortcut && key != 0x1b) || name.focused()))) return false;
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
        name.detach(false);
        background.detach();
        [root removeFromSuperview];
        updating = false;
    }

    void redraw() { background.invalidate(bounds); }
    void paint(sequence::Painter& p) const {
        paintPropertyPage(p, {7, 27, bounds.width - 14, bounds.height - 31});
        p.fill({7, 26, bounds.width - 14, 1}, 0xffffffff);
        const auto responder = root.window.firstResponder;
        paintPropertyTab(p, tabFrame, {labels.tab, classicDialogCaptionHeight(labels.tab, 12, propertyTabJapaneseHeight),
            6, true, true, tab->pressed == YES, responder == tab, false});
        p.text(nameLabelFrame, labels.name, sequence::Font::caption, 11, 0xff000000,
            sequence::TextAlignment::left, 0.7f, true);
        paintPropertyFrame(p, modeFrame, labels.mode);
        for (std::size_t i = 0; i < modes.size(); ++i) {
            const auto& caption = labels.modeChoices[i];
            paintPropertyRadioButton(p, modeFrames[i], caption, classicDialogCaptionHeight(caption, 11, 10),
                true, (i == 1) == state.variable, modes[i]->pressed == YES, responder == modes[i]);
        }
    }
};

NativeChordMapProperties::NativeChordMapProperties(Labels labels, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions),
        [this](Key key) { return commandKey && commandKey(key); })) {}
NativeChordMapProperties::~NativeChordMapProperties() = default;
void NativeChordMapProperties::update(State state, bool reset) { impl_->update(std::move(state), reset); }
void* NativeChordMapProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativeChordMapProperties::detach() { impl_->detach(); }

}
