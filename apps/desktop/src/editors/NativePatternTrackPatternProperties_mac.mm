#include "NativePatternTrackPatternProperties.h"

#include "NativeWavePropertyTabs_mac.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicTextInput.h"

namespace {
using Region = desktop::sequence::Rect;
NSRect native(Region area) { return NSMakeRect(area.x, area.y, area.width, area.height); }
NSString* native(const std::string& text) { return [NSString stringWithUTF8String:text.c_str()]; }
constexpr Region place(float x, float y, float width, float height) { return {x + 7, y + 32, width, height}; }
constexpr std::array captions{place(8, 9, 72, 17), place(8, 39, 43, 17), place(89, 39, 64, 17), place(8, 67, 128, 18)};
constexpr auto lengthFrame = place(51, 39, 34, 17);
constexpr auto meterFrame = place(137, 67, 75, 19);
}

@interface ProducerPatternTrackPatternView : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerPatternTrackPatternView
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

namespace desktop {

struct NativePatternTrackPatternProperties::Impl {
    Labels labels;
    Actions actions;
    State state;
    std::function<bool(Key)> command;
    ProducerPatternTrackPatternView* root = [ProducerPatternTrackPatternView new];
    id monitor = nil;
    Region bounds{}, nameFrame{}, resetFrame{}, noticeFrame{};
    std::array<NSTextField*, captions.size()> readouts{};
    NSTextField* notice = nil;
    ProducerClassicExactButton* length = nil;
    ProducerClassicExactButton* meter = nil;
    ProducerClassicDialogCheckBox* resetOrder = nil;
    std::unique_ptr<ClassicTextInput> name;
    sequence::View surface{[this](auto& painter) { paint(painter); }, {
        .unavailableMessage = "Pattern properties unavailable",
        .failureVariable = "PRODUCER_PATTERN_TRACK_PATTERN_SURFACE_FAILURE", .surfaceName = "Pattern Track Pattern properties",
        .stackBelowSubviews = true}};
    WavePropertyTabStrip tabs{root, labels.tabs, actions.openTab, [this] { redraw(); }};

    Impl(Labels names, Actions callbacks, std::function<bool(Key)> dispatch)
        : labels(std::move(names)), actions(std::move(callbacks)), command(std::move(dispatch)) {
        const auto rename = [this](const auto& text) {
            if (state.available && actions.rename && text != state.name) actions.rename(text);
        };
        name = std::make_unique<ClassicTextInput>(labels.name, "", ClassicTextInput::Actions{
            .submit = rename, .cancel = [this](bool restore) { if (restore) name->setText(state.name); },
            .tab = [this](bool backwards) { focus(backwards ? -1 : 1); }, .blur = rename},
            ClassicTextInput::Style{.size = 11, .textInset = {3, 0}, .editingInset = {2, 0},
                .border = ClassicTextInput::Border::simpleInset});
        length = button([ProducerClassicExactButton new], "", [this] {
            if (actions.openLayout) actions.openLayout(true, root);
        });
        meter = button([ProducerClassicExactButton new], "", [this] {
            if (actions.openLayout) actions.openLayout(false, root);
        });
        resetOrder = button([ProducerClassicDialogCheckBox new], labels.resetOrder, [this] {
            if (actions.setResetOrder) actions.setResetOrder(!state.resetOrder);
        });
        for (std::size_t i = 0; i < readouts.size(); ++i)
            readouts[i] = addClassicDialogLabel(root, captions[i], labels.captions[i].c_str());
        notice = addClassicDialogLabel(root, {}, "");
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

    void update(State next, bool reset) {
        state = std::move(next);
        if (reset || !name->focused()) name->setText(state.name);
        length.title = native(state.lengthTitle);
        meter.title = native(state.meterTitle);
        resetOrder.state = state.resetOrder ? NSControlStateValueOn : NSControlStateValueOff;
        notice.stringValue = native(state.notice);
        layout();
    }

    void focus(int stop) {
        if (state.available) {
            if (stop == 0 && name->focus()) return;
            if (stop == 1 && [root.window makeFirstResponder:length]) return;
            if (stop == 2 && [root.window makeFirstResponder:meter]) return;
            if (stop == 3 && [root.window makeFirstResponder:resetOrder]) return;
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
                const int step = shift || key == NSBackTabCharacter ? -1 : 1;
                if (responder == tabs.active()) { focus(step < 0 ? 3 : 0); return true; }
                if (responder == length) { focus(1 + step); return true; }
                if (responder == meter) { focus(2 + step); return true; }
                if (responder == resetOrder) { focus(3 + step); return true; }
            }
        }
        return command && (key == NSF1FunctionKey || key == NSF11FunctionKey || (!name->focused() && (shortcut || key == 0x1b)))
            && command({key, shift, control, option, shortcut});
    }

    void layout() {
        if (!root.window) return;
        bounds = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        const auto width = bounds.width - 14;
        tabs.layout(bounds.width);
        nameFrame = place(80, 10, width - 87, 17);
        resetFrame = place(8, 95, width - 16, 20);
        noticeFrame = place(16, 13, width - 32, 23);
        length.frame = native(lengthFrame);
        meter.frame = native(meterFrame);
        resetOrder.frame = native(resetFrame);
        notice.frame = native(noticeFrame);
        notice.hidden = state.available;
        length.hidden = meter.hidden = resetOrder.hidden = !state.available;
        for (auto* label : readouts) label.hidden = !state.available;
        if (state.available) name->attach(root, nameFrame, bounds, ClassicTextInput::Host::peer);
        else name->detach(false);
        surface.attach(root, bounds);
        redraw();
    }

    void paint(sequence::Painter& painter) const {
        tabs.paint(painter, bounds);
        if (!state.available) {
            painter.text(noticeFrame, state.notice, sequence::Font::caption, 11, 0xff000000);
            return;
        }
        for (std::size_t i = 0; i < captions.size(); ++i) {
            const auto area = captions[i];
            const auto& text = labels.captions[i];
            painter.text({area.x + 5, area.y, area.width - 10, area.height}, text, sequence::Font::caption,
                classicDialogCaptionHeight(text, 11, 9), 0xff000000);
        }
        const auto focus = root.window.firstResponder;
        paintClassicButton(painter, lengthFrame, {state.length, 11, true, length->hovered == YES,
            length->pressed == YES, false, focus == length});
        paintClassicButton(painter, meterFrame, {"", 11, true, meter->hovered == YES,
            meter->pressed == YES, false, focus == meter});
        const auto offset = meter->pressed == YES ? 1.0f : 0.0f;
        const auto x = meterFrame.x + offset, y = meterFrame.y + offset;
        painter.text({x + 5, y, 29, meterFrame.height}, state.meter, sequence::Font::caption, 11, 0xff000000);
        painter.fill({x + 42, y + 3, 1, meterFrame.height - 6}, 0xffa0a0a0);
        paintBeatDivision(painter, {x + 47, y, meterFrame.width - 47, meterFrame.height}, state.division, 0xff000000, 11);
        paintPropertyCheck(painter, resetFrame, labels.resetOrder, classicDialogCaptionHeight(labels.resetOrder, 11, 9),
            true, state.resetOrder, resetOrder->pressed == YES, focus == resetOrder);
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
        name->detach(false);
        surface.detach();
        [root removeFromSuperview];
    }

    void redraw() { surface.invalidate(bounds); }
};

NativePatternTrackPatternProperties::NativePatternTrackPatternProperties(Labels labels, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions), [this](Key key) {
        return commandKey && commandKey(key);
    })) {}
NativePatternTrackPatternProperties::~NativePatternTrackPatternProperties() = default;
void NativePatternTrackPatternProperties::update(State state, bool reset) { impl_->update(std::move(state), reset); }
void NativePatternTrackPatternProperties::focusFirst() { impl_->focus(0); }
void NativePatternTrackPatternProperties::focusLayout(bool length) { impl_->focus(length ? 1 : 2); }
void* NativePatternTrackPatternProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativePatternTrackPatternProperties::detach() { impl_->detach(); }

}
