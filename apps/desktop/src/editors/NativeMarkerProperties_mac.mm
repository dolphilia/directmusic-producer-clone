#include "NativeMarkerProperties.h"

#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <limits>
#include <utility>

namespace {

using Region = desktop::sequence::Rect;
constexpr std::size_t type = 0, tick = 4;

NSRect native(Region r) { return NSMakeRect(r.x, r.y, r.width, r.height); }
NSString* native(const std::string& s) { return [NSString stringWithUTF8String:s.c_str()]; }
constexpr float rowY(std::size_t i) { return i == type ? 8 : 40 + 22 * static_cast<float>(i - 1); }
constexpr Region labelFrame(std::size_t i) { return {30, rowY(i), 51, 16}; }
constexpr Region inputFrame(std::size_t i) { return {82, rowY(i), i == type ? 224.0f : 42.0f, 16}; }
constexpr Region spinFrame(std::size_t i, std::size_t side) { return {124, rowY(i) + 8 * static_cast<float>(side), 16, 8}; }

}

@interface ProducerMarkerPropertiesRoot : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerMarkerPropertiesRoot
- (BOOL)acceptsFirstResponder { return YES; }
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

namespace desktop {

struct NativeMarkerProperties::Impl {
    Labels labels;
    State saved;
    Change change;
    std::function<bool(Key)> commands;
    ProducerMarkerPropertiesRoot* root = [ProducerMarkerPropertiesRoot new];
    ProducerClassicDialogView* body = nil;
    ProducerClassicExactButton* tab = nil;
    std::array<std::unique_ptr<ClassicTextInput>, 5> inputs;
    std::array<std::array<ProducerClassicSpinButton*, 2>, 4> spins{};
    Region outer{}, page{}, tabFrame{};
    id monitor = nil;
    bool updating = false;
    sequence::View backdrop{[this](auto& p) { paintTab(p); }, {
        .failureVariable = "PRODUCER_TABBED_PROPERTY_PAGE_SURFACE_FAILURE",
        .surfaceName = "Tabbed Properties page background", .stackBelowSubviews = true}};
    sequence::View face{[this](auto& p) { paintPage(p); }, {
        .unavailableMessage = "Marker properties unavailable", .failureVariable = "PRODUCER_MARKER_PROPERTIES_SURFACE_FAILURE",
        .surfaceName = "Marker Properties form", .stackBelowSubviews = true}};

    Impl(Labels config, Change onChange, std::function<bool(Key)> key)
        : labels(std::move(config)), change(std::move(onChange)), commands(std::move(key)) {
        body = [ProducerClassicDialogView new];
        [root addSubview:body];
        [body release];
        const auto height = classicDialogCaptionHeight(labels.tab, 12, propertyTabJapaneseHeight);
        const auto width = height == 12 ? 153.0f : std::ceil(sequence::measureText(labels.tab, sequence::Font::caption, height)) + 15;
        tabFrame = {7, 9, width, 23};
        tab = add([ProducerClassicExactButton new], root, tabFrame, labels.tab, [this] {
            if (saved.editable) inputs[1]->focus();
        });
        tab.state = NSControlStateValueOn;
        [tab setAccessibilitySelected:YES];
        for (std::size_t i = 0; i < inputs.size(); ++i) {
            addClassicDialogLabel(body, labelFrame(i), labels.captions[i].c_str());
            const auto commit = [this, i](std::string value) { submit(i, value); };
            inputs[i] = std::make_unique<ClassicTextInput>(labels.fields[i], "", ClassicTextInput::Actions{
                .submit = commit, .cancel = [this, i](bool restore) { if (restore) inputs[i]->setText(saved.fields[i]); },
                .tab = [this, i](bool backwards) {
                    if (!saved.editable) return;
                    const auto next = backwards ? (i > 1 ? i - 1 : tick) : (i < tick ? i + 1 : 1);
                    inputs[next]->focus();
                }, .blur = commit, .step = [this, i](int direction) { step(i, direction); }},
                ClassicTextInput::Style{.size = 10.5f, .textInset = {3, 1}, .editingInset = {2, 1},
                    .editable = i != type, .border = ClassicTextInput::Border::inset,
                    .digitLimit = i == type ? std::size_t{0} : std::size_t{10}});
            if (i != type) for (std::size_t side = 0; side < 2; ++side) {
                const auto title = (side ? "Decrease " : "Increase ") + labels.fields[i];
                auto* button = add([ProducerClassicSpinButton new], body, spinFrame(i, side), title,
                    [this, i, side] { step(i, side ? -1 : 1); });
                button->preservesMouseFocus = YES;
                spins[i - 1][side] = button;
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
    Button* add(Button* button, NSView* parent, Region frame, const std::string& title, std::function<void()> action) {
        button.frame = native(frame);
        button.title = native(title);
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

    void submit(std::size_t index, const std::string& value) {
        if (updating || !saved.editable || index == type || !change || value == saved.fields[index]) return;
        change(index, value);
        inputs[index]->setText(saved.fields[index]);
    }

    void step(std::size_t index, int direction) {
        if (!saved.editable || index == type) return;
        const auto text = inputs[index]->text();
        std::int64_t value = 0;
        std::from_chars(text.data(), text.data() + text.size(), value);
        const auto limit = static_cast<std::int64_t>(std::numeric_limits<std::int32_t>::max());
        submit(index, std::to_string(std::clamp(value + direction, index == tick ? std::int64_t{0} : std::int64_t{1}, limit)));
    }

    void update(State next, bool reset) {
        updating = true;
        for (std::size_t i = 0; i < inputs.size(); ++i) {
            auto& input = inputs[i];
            const bool active = i != type && next.editable;
            input->setEnabled(active);
            input->setEditable(active);
            input->setColours(0xff000000, active ? 0xffffffff : 0xffe9e9e9);
            if (reset || !input->focused() || saved.fields[i] != next.fields[i]) input->setText(next.fields[i]);
        }
        for (const auto& pair : spins) for (auto* spin : pair) spin.enabled = next.editable;
        saved = std::move(next);
        updating = false;
        redraw();
    }

    void layout() {
        if (!root.window) return;
        outer = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        page = {11, 32, std::max(0.0f, outer.width - 22), std::max(0.0f, outer.height - 37)};
        body.frame = native(page);
        backdrop.attach(root, outer);
        face.attach(body, {0, 0, page.width, page.height});
        for (std::size_t i = 0; i < inputs.size(); ++i)
            inputs[i]->attach(body, inputFrame(i), {}, ClassicTextInput::Host::peer);
        tab.nextKeyView = static_cast<NSView*>(inputs[1]->accessibilityHandle());
        root.nextKeyView = tab;
        redraw();
    }

    bool handleKey(NSEvent* e) const {
        if (e.window != root.window || !commands || e.charactersIgnoringModifiers.length != 1) return false;
        const auto flags = e.modifierFlags;
        const auto c = [e.charactersIgnoringModifiers characterAtIndex:0];
        const auto cmd = bool(flags & NSEventModifierFlagCommand);
        if (c != NSF1FunctionKey && c != NSF11FunctionKey &&
            ((!cmd && c != 0x1b) || std::ranges::any_of(inputs, [](const auto& input) { return input->focused(); }))) return false;
        return commands({c, bool(flags & NSEventModifierFlagShift), bool(flags & NSEventModifierFlagControl),
            bool(flags & NSEventModifierFlagOption), cmd});
    }

    void* attach(NSView* host) {
        if (root.superview != host) {
            root.frame = host.bounds;
            root.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
            [host addSubview:root];
        }
        if (!monitor) monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* e) { return handleKey(e) ? nil : e; }];
        layout();
        return root;
    }

    void detach() {
        updating = true;
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        for (const auto& pair : spins) for (auto* spin : pair) [spin stopRepeating];
        for (const auto& input : inputs) input->detach(false);
        face.detach();
        backdrop.detach();
        [root removeFromSuperview];
        updating = false;
    }

    void redraw() {
        backdrop.invalidate(outer);
        face.invalidate({0, 0, page.width, page.height});
    }

    void paintTab(sequence::Painter& p) const {
        paintPropertyPage(p, {7, 32, outer.width - 14, page.height + 1});
        p.fill({7, 31, outer.width - 14, 1}, 0xffffffff);
        paintPropertyTab(p, tabFrame, {labels.tab, classicDialogCaptionHeight(labels.tab, 12, propertyTabJapaneseHeight), 6,
            true, true, tab->pressed == YES, root.window.firstResponder == tab, false});
    }

    void paintPage(sequence::Painter& p) const {
        for (std::size_t i = 0; i < labels.fields.size(); ++i)
            p.text(labelFrame(i), labels.captions[i], sequence::Font::caption, 10.5f, 0xff000000);
        for (std::size_t row = 0; row < spins.size(); ++row)
            for (std::size_t side = 0; side < 2; ++side)
                paintPropertySpin(p, spinFrame(row + 1, side), side == 0, saved.editable, spins[row][side]->pressed == YES);
    }
};

NativeMarkerProperties::NativeMarkerProperties(Labels labels, Change change)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(change),
        [this](Key key) { return commandKey && commandKey(key); })) {}
NativeMarkerProperties::~NativeMarkerProperties() = default;
void NativeMarkerProperties::update(State state, bool reset) { impl_->update(std::move(state), reset); }
void* NativeMarkerProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativeMarkerProperties::detach() { impl_->detach(); }

}
