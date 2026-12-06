#include "NativeMotifProperties.h"

#include "NativeWavePropertyTabs_mac.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/ClassicVerticalScrollArea.h"
#include "../appearance/PropertyNumberInput.h"

namespace {
using Region = desktop::sequence::Rect;
constexpr auto columns = desktop::NativeMotifProperties::columns;
constexpr auto timeRows = desktop::NativeMotifProperties::timeRows;
constexpr auto fieldCount = 1 + columns * timeRows;
constexpr std::size_t repeatField = 0;
constexpr auto spinWidth = 15;
NSRect native(Region area) { return NSMakeRect(area.x, area.y, area.width, area.height); }
NSString* native(const std::string& text) { return [NSString stringWithUTF8String:text.c_str()]; }
constexpr Region place(float x, float y, float width, float height) { return {x, y, width, height}; }
constexpr Region inset(Region area) { return {area.x + 1, area.y + 1, area.width - 2, area.height - 2}; }
constexpr std::size_t timeField(std::size_t row, std::size_t column) { return 1 + row * columns + column; }
constexpr std::array<const char*, columns> positionUnits{"Bar", "Beat", "Grid", "Tick"};
}

@interface ProducerMotifPropertyView : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerMotifPropertyView
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

namespace desktop {

struct NativeMotifProperties::Impl {
    Labels labels;
    Actions actions;
    State state;
    std::function<bool(Key)> command;
    ProducerMotifPropertyView* root = [ProducerMotifPropertyView new];
    id monitor = nil;
    Region bounds{}, body{}, nameFrame{}, actionFrame{}, checkFrame{}, groupFrame{};
    std::array<Region, fieldCount> frames{};
    std::unique_ptr<ClassicTextInput> name;
    std::array<std::unique_ptr<PropertyNumberInput>, fieldCount> fields;
    std::array<std::array<ProducerClassicExactButton*, 2>, fieldCount> spins{};
    std::vector<std::pair<NSTextField*, Region>> captions;
    ProducerClassicExactButton* actionButton = nil;
    ProducerClassicDialogCheckBox* check = nil;
    ClassicVerticalScrollArea scroll{[this] { frame.invalidate(bounds); }, "Vertical Scroll", {}, 0, 18};
    sequence::View frame{[this](auto& painter) {
        tabs.paint(painter, bounds);
        scroll.paintBar(painter);
    }, {
        .unavailableMessage = "Motif properties unavailable",
        .failureVariable = "PRODUCER_MOTIF_PROPERTIES_SURFACE_FAILURE", .surfaceName = "Motif properties",
        .stackBelowSubviews = true}};
    sequence::View surface{[this](auto& painter) { paint(painter); }, {
        .surfaceName = "Motif properties body", .stackBelowSubviews = true}};
    WavePropertyTabStrip tabs{root, labels.tabs, actions.openTab, [this] { redraw(); }};

    Impl(Labels names, Actions callbacks, std::function<bool(Key)> dispatch)
        : labels(std::move(names)), actions(std::move(callbacks)), command(std::move(dispatch)) {
        actionButton = button([ProducerClassicExactButton new], loop() ? labels.resetLoop : labels.lengthField, [this] {
            if (!loop() && actions.openLength) actions.openLength(root);
            else if (loop() && actions.resetLoop) actions.resetLoop();
        });
        check = button([ProducerClassicDialogCheckBox new], loop() ? labels.infinite : labels.resetOrder, [this] {
            const bool enabled = check.state != NSControlStateValueOn;
            const auto& edit = loop() ? actions.setInfinite : actions.setResetOrder;
            if (edit) edit(enabled);
        });
        if (loop()) {
            addNumber(repeatField, labels.repeatsField);
        } else {
            const auto rename = [this](const std::string& text) { if (actions.rename && text != state.name) actions.rename(text); };
            name = std::make_unique<ClassicTextInput>(labels.nameField, "", ClassicTextInput::Actions{
                .submit = rename, .cancel = [this](bool restore) { if (restore) name->setText(state.name); },
                .tab = [this](bool backwards) { advance(0, backwards); }, .blur = rename},
                ClassicTextInput::Style{.size = 11, .textInset = {3, 0}, .editingInset = {2, 0},
                    .border = ClassicTextInput::Border::simpleInset});
        }
        for (std::size_t row = loop() ? 1 : 0; row < (loop() ? timeRows : 1); ++row)
            for (std::size_t column = 0; column < columns; ++column)
                addNumber(timeField(row, column), labels.timeTitles[row] + " " + positionUnits[column]);
        const auto label = [this](const std::string& text) {
            captions.emplace_back(addClassicDialogLabel(documentView(), {}, text.c_str()), Region{});
        };
        if (loop()) {
            label(labels.repeats);
            label(labels.rowCaptions[1]);
            label(labels.rowCaptions[2]);
        } else {
            label(labels.name);
            label(labels.length);
            label(labels.measures);
            label(labels.rowCaptions[0]);
        }
        for (const auto& text : labels.timeColumns) label(text);
        scroll.setAccessibleArrows(20);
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
        [documentView() addSubview:control];
        [control release];
        return control;
    }

    bool loop() const { return labels.tabs.selected == 1; }
    bool enabled(std::size_t field) const { return field == repeatField ? !state.infinite : !loop() || state.looping; }
    NSView* documentView() const { return static_cast<NSView*>(scroll.documentView()); }

    void addNumber(std::size_t field, const std::string& title) {
        fields[field] = std::make_unique<PropertyNumberInput>(title, 10, PropertyNumberInput::Actions{
            .submit = [this, field](const auto& text, int delta) {
                if (field == repeatField || delta) submit(field, text, delta);
            },
            .cancel = [this, field] { restore(field); },
            .tab = [this, field](bool backwards) { advance(position(field), backwards); },
            .focusChanged = [this] { redraw(); }, .blur = [this, field](const auto& text) {
                if (field == repeatField && text != state.repeats) submit(field, text, 0);
            },
            .returnPressed = [this, field] { if (field != repeatField) submit(field, fields[field]->text(), 0); },
            .submitOnTab = false, .handlesTabKey = true}, "0123456789", 11, sequence::Point{2, 1});
        for (std::size_t i = 0; i < 2; ++i) {
            auto* spin = button([ProducerClassicExactButton new], (i ? "Decrease " : "Increase ") + title,
                [this, field, i] { fields[field]->spin(i ? -1 : 1); });
            spin->preservesMouseFocus = YES;
            spins[field][i] = spin;
        }
    }

    const std::string& value(std::size_t field) const {
        return field == repeatField ? state.repeats : state.positions[(field - 1) / columns][(field - 1) % columns];
    }

    void restore(std::size_t field) {
        if (field == repeatField) {
            fields[field]->update(value(field), enabled(field), false);
            return;
        }
        const auto start = timeField((field - 1) / columns, 0);
        for (std::size_t i = start; i < start + columns; ++i)
            fields[i]->update(value(i), enabled(i), false);
    }

    void submit(std::size_t field, const std::string& text, int delta) {
        if (!enabled(field)) return;
        if (field == repeatField) {
            if (actions.editRepeats && (delta || text != state.repeats)) actions.editRepeats(text, delta);
        } else if (actions.editTime) {
            const auto row = (field - 1) / columns;
            Position values;
            for (std::size_t column = 0; column < columns; ++column) {
                const auto index = timeField(row, column);
                values[column] = index == field ? text : fields[index]->text();
            }
            if (delta || values != state.positions[row]) actions.editTime(row, (field - 1) % columns, values, delta);
        }
        restore(field);
    }

    void update(State next, bool reset) {
        auto previous = std::exchange(state, std::move(next));
        if (name && (reset || !name->focused())) name->setText(state.name);
        actionButton.title = native(loop() ? labels.resetLoop : labels.lengthField + ": " + state.length);
        actionButton.enabled = !loop() || state.looping;
        check.state = (loop() ? state.infinite : state.resetOrder) ? NSControlStateValueOn : NSControlStateValueOff;
        for (std::size_t i = 0; i < fields.size(); ++i) if (fields[i]) {
            const auto& old = i == repeatField ? previous.repeats : previous.positions[(i - 1) / columns][(i - 1) % columns];
            fields[i]->update(value(i), enabled(i), !reset && old == value(i));
            for (auto* spin : spins[i]) spin.enabled = enabled(i);
        }
        if (reset) scroll.scrollTo(0);
        redraw();
    }

    int position(std::size_t field) const {
        if (field == repeatField) return 0;
        return static_cast<int>(field) + (loop() ? 2 - static_cast<int>(timeField(1, 0)) : 2);
    }

    int stopCount() const { return loop() ? 11 : 7; }

    void reveal(Region area) {
        const auto offset = scroll.offset();
        const auto height = scroll.viewport().height;
        if (area.y < offset) scroll.scrollTo(area.y);
        else if (area.bottom() > offset + height) scroll.scrollTo(area.bottom() - height);
    }

    bool focus(int stop) {
        if (stop == 0 && name) { reveal(nameFrame); return name->focus(); }
        if (stop == (loop() ? 1 : 2)) { reveal(checkFrame); return [root.window makeFirstResponder:check]; }
        if (stop == (loop() ? 10 : 1)) {
            if (!actionButton.enabled) return false;
            reveal(actionFrame);
            return [root.window makeFirstResponder:actionButton];
        }
        const auto field = loop() ? (stop == 0 ? repeatField : timeField(1, 0) + stop - 2)
                                  : timeField(0, 0) + stop - 3;
        if (!fields[field] || !enabled(field)) return false;
        reveal(frames[field]);
        fields[field]->focus();
        return fields[field]->focused();
    }

    void advance(int current, bool backwards) {
        const int step = backwards ? -1 : 1;
        for (int i = current + step; i >= 0 && i < stopCount(); i += step)
            if (focus(i)) return;
        [root.window makeFirstResponder:tabs.active()];
    }

    bool keyDown(NSEvent* event) {
        if (event.window != root.window || event.charactersIgnoringModifiers.length != 1) return false;
        const auto key = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto flags = event.modifierFlags;
        const bool shift = flags & NSEventModifierFlagShift, control = flags & NSEventModifierFlagControl;
        const bool option = flags & NSEventModifierFlagOption, shortcut = flags & NSEventModifierFlagCommand;
        const auto responder = root.window.firstResponder;
        if (!option && !control && !shortcut) {
            if (!shift && responder == tabs.active() && (key == NSLeftArrowFunctionKey || key == NSRightArrowFunctionKey)) {
                tabs.move(key == NSLeftArrowFunctionKey);
                return true;
            }
            if (key == '\t' || key == NSBackTabCharacter) {
                const bool backwards = shift || key == NSBackTabCharacter;
                if (responder == tabs.active()) { advance(backwards ? stopCount() : -1, backwards); return true; }
                if (responder == check) { advance(loop() ? 1 : 2, backwards); return true; }
                if (responder == actionButton) { advance(loop() ? 10 : 1, backwards); return true; }
            }
        }
        const bool editing = (name && name->focused()) || std::ranges::any_of(fields, [](const auto& field) {
            return field && field->focused();
        });
        return command && (key == NSF1FunctionKey || key == NSF11FunctionKey || (!editing && (shortcut || key == 0x1b)))
            && command({key, shift, control, option, shortcut});
    }

    Region spinFrame(std::size_t field, std::size_t side) const {
        const auto& frame = frames[field];
        return {frame.right(), frame.y + (side ? 8.0f : 0.0f), spinWidth, 8};
    }

    void layout() {
        if (!root.window) return;
        bounds = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        constexpr float insetWidth = 7, top = 32, contentHeight = 138;
        const auto width = bounds.width - 2 * insetWidth;
        tabs.layout(bounds.width);
        scroll.setFrame({insetWidth, top, width, std::max(1.0f, bounds.height - top - 5)}, contentHeight);
        body = {0, 0, scroll.viewport().width, contentHeight};
        if (loop()) {
            actionFrame = place((width - 132) / 2 + 3, 117, 132, 19);
            checkFrame = place(151, 10, 78, 20);
            groupFrame = place(23, 33, width - 40, 105);
            captions[0].second = place(26, 12, 49, 16);
            captions[1].second = place(56, 66, 38, 16);
            captions[2].second = place(56, 86, 38, 16);
            frames[repeatField] = place(75, 12, 64 - spinWidth, 16);
            for (std::size_t column = 0; column < columns; ++column) {
                const auto x = 95 + static_cast<float>(column) * 60;
                captions[3 + column].second = place(x - 3, 49, 60, 15);
                frames[timeField(1, column)] = place(x, 66, 44 - spinWidth, 16);
                frames[timeField(2, column)] = place(x, 86, 44 - spinWidth, 16);
            }
        } else {
            nameFrame = place(71, 15, std::max(1.0f, width - 220), 17);
            actionFrame = place(width - 98, 15, 33, 17);
            checkFrame = place(5, 55, width - 13, 20);
            groupFrame = place(9, 85, width - 16, 53);
            captions[0].second = place(5, 15, 66, 17);
            captions[1].second = place(width - 142, 15, 43, 17);
            captions[2].second = place(width - 65, 15, 62, 17);
            captions[3].second = place(47, 117, 49, 16);
            for (std::size_t column = 0; column < columns; ++column) {
                const auto x = 96 + static_cast<float>(column) * 60;
                captions[4 + column].second = place(x - 1, 101, 60, 14);
                frames[timeField(0, column)] = place(x, 117, 44 - spinWidth, 16);
            }
            name->attach(documentView(), nameFrame, body, ClassicTextInput::Host::peer);
        }
        actionButton.frame = native(actionFrame);
        check.frame = native(checkFrame);
        for (auto [label, area] : captions) label.frame = native(inset(area));
        for (std::size_t i = 0; i < fields.size(); ++i) if (fields[i]) {
            fields[i]->attach(documentView(), inset(frames[i]), body, PropertyNumberInput::Host::parent);
            for (std::size_t side = 0; side < 2; ++side) spins[i][side].frame = native(spinFrame(i, side));
        }
        frame.attach(root, bounds);
        surface.attach(scroll.documentView(), body);
        redraw();
    }

    void paint(sequence::Painter& painter) const {
        paintPropertyFrame(painter, groupFrame, loop() ? labels.loopGroup : labels.startGroup);
        for (auto [label, area] : captions)
            painter.text({area.x + 5, area.y + 1, area.width - 10, area.height - 2}, label.stringValue.UTF8String,
                sequence::Font::caption, 11, 0xff000000, sequence::TextAlignment::left, 0.7f, true);
        const auto& checkText = loop() ? labels.infinite : labels.resetOrder;
        paintPropertyCheck(painter, checkFrame, checkText, classicDialogCaptionHeight(checkText, 11, 9), true,
            check.state == NSControlStateValueOn, check->pressed == YES, root.window.firstResponder == check);
        const auto& actionText = loop() ? labels.resetLoop : state.length;
        paintClassicButton(painter, actionFrame, {actionText, classicDialogCaptionHeight(actionText, 11, 9),
            actionButton.enabled == YES, actionButton->hovered == YES, actionButton->pressed == YES, false,
            root.window.firstResponder == actionButton});
        for (std::size_t i = 0; i < fields.size(); ++i) if (fields[i]) {
            paintPropertyNumberBevel(painter, frames[i], enabled(i), 0xffeeeeee);
            for (std::size_t side = 0; side < 2; ++side)
                paintPropertySpin(painter, spinFrame(i, side), side == 0, enabled(i), spins[i][side]->pressed == YES);
        }
    }

    void* attach(NSView* host) {
        if (root.superview != host) {
            root.frame = host.bounds;
            root.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
            [host addSubview:root];
            scroll.attach(root);
        }
        if (!monitor) monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return keyDown(event) ? nil : event; }];
        layout();
        return tabs.active();
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        if (name) name->detach(false);
        for (auto& field : fields) if (field) field->detach();
        scroll.stopTracking();
        frame.detach();
        surface.detach();
        [root removeFromSuperview];
    }

    void redraw() { frame.invalidate(bounds); surface.invalidate(body); }
};

NativeMotifProperties::NativeMotifProperties(Labels labels, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions), [this](Key key) {
        return commandKey && commandKey(key);
    })) {}
NativeMotifProperties::~NativeMotifProperties() = default;
void NativeMotifProperties::update(State state, bool reset) { impl_->update(std::move(state), reset); }
void NativeMotifProperties::focusFirst() { impl_->advance(-1, false); }
void NativeMotifProperties::focusLength() { if (!impl_->loop()) impl_->focus(1); }
void* NativeMotifProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativeMotifProperties::detach() { impl_->detach(); }

}
