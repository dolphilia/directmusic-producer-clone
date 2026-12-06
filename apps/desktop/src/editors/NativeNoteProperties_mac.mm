#include "NativeNoteProperties.h"

#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/ClassicVerticalScrollArea.h"
#include "../appearance/PropertyFrame.h"
#include "../appearance/PropertyNumberInput.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {
using Region = desktop::sequence::Rect;
NSRect native(Region r) { return NSMakeRect(r.x, r.y, r.width, r.height); }
Region inset(Region r) { return {r.x + 1, r.y + 1, r.width - 2, r.height - 2}; }
constexpr float patternHeight = 133, sequenceHeight = 153, extraTop = sequenceHeight + 2;
}

@interface ProducerNotePropertiesRoot : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerNotePropertiesRoot
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

namespace desktop {

struct NativeNoteProperties::Impl {
    struct Control {
        std::unique_ptr<PropertyNumberInput> input;
        std::array<ProducerClassicExactButton*, 2> spins{};
        Region frame{};
        bool spinsOnLeft = false;
        Region spin(std::size_t index) const {
            return {spinsOnLeft ? frame.x - 15 : frame.right(), frame.y + 8 * static_cast<float>(index), 15, 8};
        }
    };
    struct Extra {
        std::unique_ptr<ClassicTextInput> input;
        NSTextField* label = nil;
        Region caption{}, frame{};
    };

    Labels labels;
    Actions actions;
    std::function<bool(Key)> command;
    State state;
    ProducerNotePropertiesRoot* root = [ProducerNotePropertiesRoot new];
    std::vector<ProducerClassicExactButton*> tabs;
    std::vector<Region> tabFrames;
    std::array<NSTextField*, 10> captions{};
    std::array<Region, 10> captionFrames{};
    std::array<Control, fieldCount> numbers;
    std::array<Extra, extraCount> extras;
    Region bounds{}, body{}, form{};
    id monitor = nil;
    bool updating = false;
    ClassicVerticalScrollArea scroll{[this] { background.invalidate(bounds); }, labels.page.scrollbar, {}, 0, 18};
    sequence::View background{[this](auto& p) { paintTabs(p); }, {
        .surfaceName = "Note properties tabs", .stackBelowSubviews = true}};
    sequence::View face{[this](auto& p) { paintBody(p); }, {
        .unavailableMessage = "Note properties unavailable", .failureVariable = "PRODUCER_NOTE_PROPERTIES_SURFACE_FAILURE",
        .surfaceName = "Note properties", .stackBelowSubviews = true}};

    Impl(Labels config, Actions handlers, std::function<bool(Key)> key)
        : labels(std::move(config)), actions(std::move(handlers)), command(std::move(key)) {
        if (labels.sequence) scroll.setAccessibleArrows(20);
        tabFrames.resize(labels.page.tabs.size());
        for (std::size_t i = 0; i < labels.page.tabs.size(); ++i)
            tabs.push_back(button(root, labels.page.tabs[i].title, [this, i] { selectTab(i, false); }));
        if (!tabs.empty()) {
            tabs[labels.page.selectedTab].state = NSControlStateValueOn;
            [tabs[labels.page.selectedTab] setAccessibilitySelected:YES];
        }
        auto* parent = static_cast<NSView*>(scroll.documentView());
        for (std::size_t i = 0; i < captionCount(); ++i)
            captions[i] = addClassicDialogLabel(parent, {}, labels.captions[i].c_str());
        for (std::size_t i = 0; i < numberCount(); ++i) {
            auto& number = numbers[i];
            const auto apply = [this, i](const std::string& value, int delta) { editNumber(i, value, delta); };
            number.input = std::make_unique<PropertyNumberInput>(labels.fields[i], i == pitch ? 3 : 11,
                PropertyNumberInput::Actions{.submit = apply,
                    .cancel = [this, i] { numbers[i].input->update(state.values[i], state.editable, false); },
                    .tab = [this, i](bool backwards) { advance(static_cast<int>(i), backwards); },
                    .focusChanged = [this] { redraw(); }, .blur = [apply](const std::string& value) { apply(value, 0); },
                    .submitOnTab = false, .handlesTabKey = true},
                i == pitch ? "0123456789ABCDEFGabcdefg#" : "0123456789-", 11, sequence::Point{2, 1});
            for (std::size_t j = 0; j < number.spins.size(); ++j) {
                auto* spin = button(parent, std::string(j == 0 ? "Increase " : "Decrease ") + labels.fields[i],
                    [this, i, j] { numbers[i].input->spin(j == 0 ? 1 : -1); });
                spin->preservesMouseFocus = YES;
                number.spins[j] = spin;
            }
        }
        if (labels.sequence) for (std::size_t i = 0; i < extras.size(); ++i) {
            auto& extra = extras[i];
            extra.label = addClassicDialogLabel(parent, {}, labels.extras[i].c_str());
            extra.input = std::make_unique<ClassicTextInput>(labels.extras[i], "", ClassicTextInput::Actions{
                .submit = [this, i](const auto& value) { editExtra(i, value); },
                .cancel = [this, i](bool restore) { if (restore) extras[i].input->setText(state.extras[i]); },
                .tab = [this, i](bool backwards) { advance(static_cast<int>(numberCount() + i), backwards); }},
                ClassicTextInput::Style{.size = 12, .textInset = {2, 0}, .editingInset = {1, 0}});
        }
        root->layout = [this] { layout(); };
    }

    ~Impl() {
        detach();
        root->layout = {};
        [root release];
    }

    std::size_t numberCount() const { return labels.sequence ? fieldCount : belongsBar; }
    std::size_t captionCount() const { return labels.sequence ? captions.size() : captions.size() - 1; }

    ProducerClassicExactButton* button(NSView* parent, const std::string& title, std::function<void()> activate) {
        auto* control = [ProducerClassicExactButton new];
        control.title = [NSString stringWithUTF8String:title.c_str()];
        control.buttonType = NSButtonTypeMomentaryPushIn;
        control.focusRingType = NSFocusRingTypeNone;
        control.target = control;
        control.action = @selector(invoke:);
        control->activate = std::move(activate);
        control->redraw = [this] { redraw(); };
        [parent addSubview:control];
        [control release];
        return control;
    }

    void update(State next, bool reset) {
        updating = true;
        const auto previous = std::exchange(state, std::move(next));
        if (reset) scroll.scrollTo(0);
        for (std::size_t i = 0; i < numberCount(); ++i) {
            auto& control = numbers[i];
            control.input->update(state.values[i], state.editable, !reset && state.values[i] == previous.values[i]);
            for (auto* spin : control.spins) spin.enabled = state.editable;
        }
        if (labels.sequence) for (std::size_t i = 0; i < extras.size(); ++i) {
            auto& input = extras[i].input;
            input->setEnabled(state.editable);
            input->setEditable(state.editable);
            input->setColours(0xff000000, state.editable ? 0xffffffff : 0xffe9e9e9);
            if (reset || state.extras[i] != previous.extras[i] || !input->focused()) input->setText(state.extras[i]);
        }
        updating = false;
        layout();
    }

    void editNumber(std::size_t index, const std::string& value, int delta) {
        if (updating || !root.superview || !state.editable || !actions.edit) return;
        if (delta || value != state.values[index]) actions.edit(index, value, delta);
        numbers[index].input->update(state.values[index], state.editable, false);
        redraw();
    }

    void editExtra(std::size_t index, const std::string& value) {
        if (updating || !root.superview || !state.editable || !actions.editExtra) return;
        if (value != state.extras[index]) actions.editExtra(index, value);
        extras[index].input->setText(state.extras[index]);
    }

    void selectTab(std::size_t index, bool keepFocus) {
        if (index == labels.page.selectedTab) [root.window makeFirstResponder:tabs[index]];
        else if (const auto open = actions.openTab) open(index, keepFocus);
    }

    void advance(int from, bool backwards) {
        const auto next = from + (backwards ? -1 : 1);
        const auto compact = static_cast<int>(numberCount());
        const auto last = compact + (labels.sequence ? static_cast<int>(extraCount) : 0);
        if (!state.editable || next < 0 || next >= last) {
            [root.window makeFirstResponder:tabs.empty() ? nil : tabs[labels.page.selectedTab]];
            return;
        }
        const auto index = static_cast<std::size_t>(next);
        const auto isNumber = next < compact;
        auto frame = isNumber ? numbers[index].frame : extras[index - numberCount()].frame;
        if (!isNumber) { frame.y -= 19; frame.height += 19; }
        if (frame.y < scroll.offset()) scroll.scrollTo(frame.y);
        else if (frame.bottom() > scroll.offset() + scroll.viewport().height)
            scroll.scrollTo(frame.bottom() - scroll.viewport().height);
        if (isNumber) numbers[index].input->focus();
        else extras[index - numberCount()].input->focus();
    }

    void layoutNumbers(float width) {
        const auto place = [this](std::size_t index, float x, float y, float controlWidth, bool left = false) {
            auto& control = numbers[index];
            control.frame = {left ? x + 15 : x, y, controlWidth - 15, 16};
            control.spinsOnLeft = left;
        };
        captionFrames[0] = {16, 13, 78, 17};
        place(pitch, 106, 13, 40, true);
        place(octave, 151, 13, 37);
        const auto velocityX = std::min(264.0f, width - 42);
        captionFrames[1] = {velocityX - 46, 13, 44, 17};
        place(velocity, velocityX, 13, 42);
        constexpr std::array x{99.0f, 155.0f, 198.0f, 248.0f}, widths{51.0f, 37.0f, 43.0f, 43.0f};
        for (std::size_t column = 0; column < x.size(); ++column)
            captionFrames[column + 2] = {x[column], 50, widths[column], 15};
        for (std::size_t row = 0; row < 3; ++row) {
            const auto y = 68 + 20 * static_cast<float>(row);
            captionFrames[row + 6] = {11, y, 86, 16};
            for (std::size_t column = 0; column < x.size(); ++column)
                place(start + row * 4 + column, x[column], y, widths[column]);
        }
        if (labels.sequence) {
            captionFrames[9] = {11, 128, 86, 16};
            place(belongsBar, x[0], 128, widths[0]);
            place(belongsBeat, x[1], 128, widths[1]);
        }
    }

    void layout() {
        if (!root.window) return;
        bounds = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        float total = 0;
        for (const auto& tab : labels.page.tabs) total += tab.width;
        const auto scale = total > 0 ? std::min(1.0f, (bounds.width - 14) / total) : 1.0f;
        float x = 7;
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto width = std::round(labels.page.tabs[i].width * scale);
            tabFrames[i] = {x, 9, width, 23};
            tabs[i].frame = native(tabFrames[i]);
            x += width;
        }
        const float insetX = tabs.empty() ? 3 : labels.page.arrowNavigation ? 11 : 8;
        const float top = tabs.empty() ? 3 : 32;
        const Region viewport{insetX, top, bounds.width - 2 * insetX, std::max(1.0f, bounds.height - top - insetX)};
        const auto height = labels.sequence ? extraTop + 50 * extraCount : patternHeight;
        scroll.setFrame(viewport, height);
        body = {0, 0, scroll.viewport().width, height};
        const auto width = std::max(80.0f, viewport.width - 18);
        form = {0, 0, width, labels.sequence ? sequenceHeight : patternHeight};
        layoutNumbers(width);
        auto* parent = static_cast<NSView*>(scroll.documentView());
        background.attach(root, bounds);
        face.attach(parent, body);
        for (std::size_t i = 0; i < captionCount(); ++i) captions[i].frame = native(inset(captionFrames[i]));
        for (std::size_t i = 0; i < numberCount(); ++i) {
            auto& control = numbers[i];
            control.input->attach(parent, inset(control.frame), {}, PropertyNumberInput::Host::parent);
            for (std::size_t j = 0; j < control.spins.size(); ++j) control.spins[j].frame = native(control.spin(j));
        }
        if (labels.sequence) for (std::size_t i = 0; i < extras.size(); ++i) {
            auto& extra = extras[i];
            const auto y = extraTop + 50 * static_cast<float>(i);
            extra.caption = {1, y, width, 18};
            extra.frame = {4, y + 19, width - 6, 24};
            extra.label.frame = native(inset(extra.caption));
            extra.input->attach(parent, extra.frame, {}, ClassicTextInput::Host::peer);
        }
        redraw();
    }

    bool handleKey(NSEvent* event) {
        if (event.window != root.window || event.charactersIgnoringModifiers.length != 1) return false;
        const auto key = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto flags = event.modifierFlags;
        const bool shift = flags & NSEventModifierFlagShift, control = flags & NSEventModifierFlagControl;
        const bool option = flags & NSEventModifierFlagOption, shortcut = flags & NSEventModifierFlagCommand;
        const auto responder = root.window.firstResponder;
        if (!control && !option && !shortcut && (responder == root.window
            || (!tabs.empty() && responder == tabs[labels.page.selectedTab]))) {
            if (key == '\t' || key == NSBackTabCharacter) {
                const bool backwards = shift || key == NSBackTabCharacter;
                const auto count = static_cast<int>(numberCount() + (labels.sequence ? extraCount : 0));
                advance(backwards ? count : -1, backwards);
                return true;
            }
            if (!shift && labels.page.arrowNavigation && !tabs.empty()
                && (key == NSLeftArrowFunctionKey || key == NSRightArrowFunctionKey)) {
                const auto next = static_cast<int>(labels.page.selectedTab) + (key == NSLeftArrowFunctionKey ? -1 : 1);
                if (next >= 0 && static_cast<std::size_t>(next) < tabs.size()) selectTab(static_cast<std::size_t>(next), true);
                return true;
            }
        }
        const bool editing = std::ranges::any_of(numbers, [](const auto& n) { return n.input && n.input->focused(); })
            || std::ranges::any_of(extras, [](const auto& e) { return e.input && e.input->focused(); });
        return command && (key == NSF1FunctionKey || key == NSF11FunctionKey || (!editing && (shortcut || key == 0x1b)))
            && command({key, shift, control, option, shortcut});
    }

    void* attach(NSView* host) {
        if (root.superview != host) {
            root.frame = host.bounds;
            root.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
            [host addSubview:root];
            scroll.attach(root);
        }
        if (!monitor) monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return handleKey(event) ? nil : event; }];
        layout();
        return labels.sequence && !tabs.empty() ? tabs[labels.page.selectedTab] : nullptr;
    }

    void detach() {
        updating = true;
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        for (auto& number : numbers) if (number.input) number.input->detach();
        for (auto& extra : extras) if (extra.input) extra.input->detach(false);
        scroll.stopTracking();
        face.detach();
        background.detach();
        [root removeFromSuperview];
        updating = false;
    }

    void redraw() {
        background.invalidate(bounds);
        face.invalidate(body);
    }

    void paintTabs(sequence::Painter& p) const {
        if (tabs.empty()) p.fill(bounds, 0xfff0f0f0);
        else {
            paintPropertyPage(p, {7, 32, bounds.width - 14, bounds.height - 36});
            p.fill({7, 31, bounds.width - 14, 1}, 0xffffffff);
            for (std::size_t i = 0; i < tabs.size(); ++i) {
                const auto& title = labels.page.tabs[i].title;
                paintPropertyTab(p, tabFrames[i], {title, classicDialogCaptionHeight(title, 12, propertyTabJapaneseHeight),
                    6, i == labels.page.selectedTab, true, tabs[i]->pressed == YES, root.window.firstResponder == tabs[i], false});
            }
        }
        scroll.paintBar(p);
    }

    void paintBody(sequence::Painter& p) const {
        p.fill(form, 0xfff0f0f0);
        for (std::size_t i = 0; i < captionCount(); ++i)
            p.text(captionFrames[i], labels.captions[i], sequence::Font::caption, 11, 0xff000000,
                sequence::TextAlignment::left, 0.7f, true);
        for (std::size_t i = 0; i < numberCount(); ++i) {
            const auto& control = numbers[i];
            paintPropertyNumberBevel(p, control.frame, state.editable, 0xffd4d0c8);
            for (std::size_t j = 0; j < control.spins.size(); ++j)
                paintPropertySpin(p, control.spin(j), j == 0, state.editable, control.spins[j]->pressed == YES);
        }
        if (labels.sequence) for (std::size_t i = 0; i < extras.size(); ++i) {
            const auto r = extras[i].caption;
            p.text({r.x + 5, r.y + 1, r.width - 10, r.height - 2}, labels.extras[i], sequence::Font::caption,
                classicDialogCaptionHeight(labels.extras[i], 12, 11), 0xff000000, sequence::TextAlignment::left, 0.7f, true);
        }
    }
};

NativeNoteProperties::NativeNoteProperties(Labels labels, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions), [this](Key key) { return commandKey && commandKey(key); })) {}
NativeNoteProperties::~NativeNoteProperties() = default;
void NativeNoteProperties::update(State state, bool reset) { impl_->update(std::move(state), reset); }
void* NativeNoteProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativeNoteProperties::detach() { impl_->detach(); }

}
