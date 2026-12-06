#include "NativeLyricProperties.h"

#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <utility>

namespace {

using Region = desktop::sequence::Rect;
const desktop::NativeTimedPositionControls::Values positionTitles{"Start Time Bar", "Start Time Beat", "Start Time Tick",
    "Belongs To Bar", "Belongs To Beat"};

NSRect native(Region r) { return NSMakeRect(r.x, r.y, r.width, r.height); }
NSString* native(const std::string& s) { return [NSString stringWithUTF8String:s.c_str()]; }

constexpr Region lyricCaption{6, 7, 65, 17};
constexpr Region timingFrame{73, 90, 194, 55};
constexpr Region savedTimingFrame{73, 147, 194, 17};
constexpr Region timingBounds(std::size_t i) { return {121, 102 + 14 * static_cast<float>(i), 141, 14}; }

}

@interface ProducerLyricRoot : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerLyricRoot
- (BOOL)acceptsFirstResponder { return YES; }
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

namespace desktop {

struct NativeLyricProperties::Impl {
    Labels labels;
    Actions actions;
    State saved;
    std::function<bool(Key)> key;
    ProducerLyricRoot* root = [ProducerLyricRoot new];
    ProducerClassicDialogView* body = nil;
    ProducerClassicExactButton* tab = nil;
    ProducerClassicDialogView* savedTiming = nil;
    std::array<ProducerClassicDialogRadio*, 3> delivery{};
    NativeTimedPositionControls positions;
    ClassicTextInput text;
    id keyboard = nil;
    bool updating = false;
    Region extent{}, pageBounds{};
    sequence::View backdrop{[this](auto& p) { paintBackdrop(p); }, {
        .failureVariable = "PRODUCER_TABBED_PROPERTY_PAGE_SURFACE_FAILURE",
        .surfaceName = "Tabbed Properties page background", .stackBelowSubviews = true}};
    sequence::View face{[this](auto& p) { paintPage(p); }, {
        .unavailableMessage = "Lyric properties unavailable", .failureVariable = "PRODUCER_LYRIC_PROPERTIES_SURFACE_FAILURE",
        .surfaceName = "Lyric Properties form", .stackBelowSubviews = true}};

    Impl(Labels config, Actions handlers, std::function<bool(Key)> command)
        : labels(std::move(config)), actions(std::move(handlers)), key(std::move(command)),
          positions({labels.positionLabels, positionTitles}, {
              .commit = {}, .leave = [this](bool backwards) {
                  if (backwards) text.focus();
                  else [root.window makeFirstResponder:delivery.front()];
              }, .commitField = [this](auto field, const auto& value, int delta) {
                  if (updating || !actions.changePosition) return;
                  actions.changePosition(field, value, delta);
                  positions.update(saved.position, true);
              }}, false, NativeTimedPositionControls::Layout::lyric),
          text(labels.text, {}, {
              .submit = [this](auto value) { submitText(std::move(value)); },
              .cancel = [this](bool restore) { if (restore) text.setText(saved.text); },
              .tab = [this](bool backwards) {
                  if (backwards) [root.window makeFirstResponder:delivery.back()];
                  else positions.focusFirst();
              }, .blur = [this](auto value) { submitText(std::move(value)); }},
              {.placeholder = "Empty", .size = 9.5f, .textInset = {3, 0}, .editingInset = {2, 1},
                  .placeholderInk = 0xff000000, .border = ClassicTextInput::Border::inset}) {
        body = [ProducerClassicDialogView new];
        [root addSubview:body];
        [body release];
        tab = insert([ProducerClassicExactButton new], root, {5, 4, 58, 23}, labels.tab, [this] { text.focus(); });
        tab.state = NSControlStateValueOn;
        [tab setAccessibilitySelected:YES];
        addClassicDialogLabel(body, lyricCaption, labels.textLabel.c_str());
        savedTiming = [[ProducerClassicDialogView alloc] initWithFrame:native(savedTimingFrame)];
        [savedTiming setAccessibilityElement:YES];
        [savedTiming setAccessibilityRole:NSAccessibilityStaticTextRole];
        [savedTiming setAccessibilityEnabled:YES];
        [body addSubview:savedTiming];
        [savedTiming release];
        for (std::size_t i = 0; i < delivery.size(); ++i)
            delivery[i] = insert([ProducerClassicDialogRadio new], body, timingBounds(i), labels.delivery[i],
                [this, i] { if (!updating && actions.changeTiming) actions.changeTiming(timingFlags[i]); });
        root->layout = [this] { layout(); };
    }

    ~Impl() {
        detach();
        root->layout = {};
        [root release];
    }

    template <typename Button>
    Button* insert(Button* button, NSView* parent, Region frame, const std::string& caption, std::function<void()> action) {
        button.frame = native(frame);
        button.title = native(caption);
        button.buttonType = NSButtonTypeMomentaryPushIn;
        button.focusRingType = NSFocusRingTypeNone;
        button.target = button;
        button.action = @selector(invoke:);
        button->activate = std::move(action);
        button->redraw = [this] { redraw(); };
        [parent addSubview:button];
        [button release];
        return button;
    }

    void submitText(std::string value) {
        if (!updating && value != saved.text && actions.changeText) actions.changeText(std::move(value));
    }

    bool unusualTiming() const {
        return std::ranges::find(timingFlags, saved.timing) == timingFlags.end();
    }

    std::string savedTimingText() const { return "Saved timing: " + std::to_string(saved.timing); }

    void update(State state, bool resetInput) {
        updating = true;
        const auto textChanged = state.text != saved.text;
        const auto timeChanged = state.position != saved.position;
        saved = std::move(state);
        if (resetInput || textChanged) text.setText(saved.text);
        if (resetInput || timeChanged || !positions.hasFocus()) positions.update(saved.position, true);
        for (std::size_t i = 0; i < delivery.size(); ++i)
            delivery[i].state = saved.timing == timingFlags[i] ? NSControlStateValueOn : NSControlStateValueOff;
        savedTiming.hidden = !unusualTiming();
        [savedTiming setAccessibilityValue:native(savedTimingText())];
        updating = false;
        redraw();
    }

    void layout() {
        if (!root.window) return;
        extent = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        pageBounds = {9, 27, std::max(0.0f, extent.width - 17), std::max(0.0f, extent.height - 32)};
        body.frame = native(pageBounds);
        backdrop.attach(root, extent);
        face.attach(body, {0, 0, pageBounds.width, pageBounds.height});
        positions.attach(body, {6, 28, 274, 57});
        text.attach(body, {72, 6, std::max(58.0f, pageBounds.width - 84), 19}, {}, ClassicTextInput::Host::peer);
        auto* field = static_cast<NSView*>(text.accessibilityHandle());
        tab.nextKeyView = field;
        delivery[0].nextKeyView = delivery[1];
        delivery[1].nextKeyView = delivery[2];
        delivery[2].nextKeyView = field;
        root.nextKeyView = field;
        redraw();
    }

    bool handleKey(NSEvent* event) {
        if (event.window != root.window) return false;
        const auto flags = event.modifierFlags & (NSEventModifierFlagShift | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagCommand);
        const auto radio = std::ranges::find(delivery, root.window.firstResponder);
        if (radio != delivery.end()) {
            if (event.keyCode == 48 && flags == NSEventModifierFlagShift && radio == delivery.begin()) {
                positions.focusLast();
                return true;
            }
            if (!flags && event.keyCode >= 123 && event.keyCode <= 126) {
                const auto count = static_cast<std::ptrdiff_t>(delivery.size());
                const auto step = event.keyCode == 123 || event.keyCode == 126 ? count - 1 : 1;
                const auto next = static_cast<std::size_t>((radio - delivery.begin() + step) % count);
                [root.window makeFirstResponder:delivery[next]];
                if (actions.changeTiming) actions.changeTiming(timingFlags[next]);
                return true;
            }
        }
        if (!key || event.charactersIgnoringModifiers.length != 1) return false;
        const auto c = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto command = bool(flags & NSEventModifierFlagCommand);
        if (c != NSF1FunctionKey && c != NSF11FunctionKey &&
            ((!command && c != 0x1b) || text.focused() || positions.hasFocus())) return false;
        return key({c, bool(flags & NSEventModifierFlagShift), bool(flags & NSEventModifierFlagControl),
            bool(flags & NSEventModifierFlagOption), command});
    }

    void* attach(NSView* parent) {
        if (root.superview != parent) {
            root.frame = parent.bounds;
            root.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
            [parent addSubview:root];
        }
        if (!keyboard) keyboard = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return handleKey(event) ? nil : event; }];
        layout();
        return root;
    }

    void detach() {
        updating = true;
        if (keyboard) [NSEvent removeMonitor:std::exchange(keyboard, nil)];
        positions.detach();
        text.detach(false);
        face.detach();
        backdrop.detach();
        [root removeFromSuperview];
        updating = false;
    }

    void redraw() {
        backdrop.invalidate(extent);
        face.invalidate({0, 0, pageBounds.width, pageBounds.height});
    }

    void paintBackdrop(sequence::Painter& painter) const {
        paintPropertyPage(painter, {5, 27, extent.width - 10, pageBounds.height + 1});
        painter.fill({5, 26, extent.width - 10, 1}, 0xffffffff);
        paintPropertyTab(painter, {5, 4, 58, 23}, {labels.tab,
            classicDialogCaptionHeight(labels.tab, 12, propertyTabJapaneseHeight), 6, true, true,
            tab->pressed == YES, root.window.firstResponder == tab, false});
    }

    void paintPage(sequence::Painter& painter) const {
        painter.text(lyricCaption, labels.textLabel, sequence::Font::caption, 11, 0xff000000);
        paintPropertyFrame(painter, timingFrame, labels.timing);
        for (std::size_t i = 0; i < delivery.size(); ++i) {
            auto* button = delivery[i];
            const auto& caption = labels.delivery[i];
            paintPropertyRadioButton(painter, timingBounds(i), caption, classicDialogCaptionHeight(caption, 11, 10),
                true, saved.timing == timingFlags[i], button->pressed == YES, root.window.firstResponder == button);
        }
        if (unusualTiming()) painter.text(savedTimingFrame, savedTimingText(), sequence::Font::caption, 11, 0xff000000);
    }
};

NativeLyricProperties::NativeLyricProperties(Labels labels, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions),
        [this](Key key) { return commandKey && commandKey(key); })) {}
NativeLyricProperties::~NativeLyricProperties() = default;
void NativeLyricProperties::update(State state, bool resetInput) { impl_->update(std::move(state), resetInput); }
void* NativeLyricProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativeLyricProperties::detach() { impl_->detach(); }

}
