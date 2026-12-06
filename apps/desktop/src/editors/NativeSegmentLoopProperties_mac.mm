#include "NativeSegmentLoopProperties.h"

#include "../appearance/ApplicationWarningWindow.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicVerticalScrollArea.h"
#include "../appearance/PropertyFrame.h"
#include "../appearance/PropertyNumberInput.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {

using Region = desktop::sequence::Rect;
constexpr float stackedClockOffset = 49, musicOffset = 49, musicHeight = 84, errorHeight = 34;
constexpr float repeatWidth = 147, musicLeft = 102, spinWidth = 15;
constexpr std::array<std::string_view, 5> englishTabs{"Segment", "Loop", "Info", "Boundary", "Track"};
constexpr std::array englishTabWidths{58.0f, 42.0f, 42.0f, 62.0f, 43.0f};
constexpr desktop::ApplicationWarningWindow::Layout warningLayout{221, 122, {62, 24, 151, 32}, {20, 26, 30, 28},
    0xffffffff, "invalid-number", 43, 0xfff0f0f0, "PRODUCER_CLOCK_TIME_WARNING_SURFACE_FAILURE",
    "Clock time warning", "Clock time warning unavailable"};

NSRect native(Region rect) { return NSMakeRect(rect.x, rect.y, rect.width, rect.height); }
NSString* native(const std::string& title) { return [NSString stringWithUTF8String:title.c_str()]; }
float clockTop(float width) { return width < 345 ? stackedClockOffset : 0; }

}

@interface ProducerSegmentLoopView : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerSegmentLoopView
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

@interface ProducerSegmentLoopCheckBox : ProducerClassicDialogCheckBox
@end

@implementation ProducerSegmentLoopCheckBox
- (NSRect)accessibilityFrame {
    return [self.window convertRectToScreen:[self convertRect:self.bounds toView:nil]];
}
@end

namespace desktop {

struct NativeSegmentLoopProperties::Impl {
    Labels labels;
    Actions actions;
    std::function<bool(Key)> command;
    State state;
    ProducerSegmentLoopView* root = [ProducerSegmentLoopView new];
    std::vector<ProducerClassicExactButton*> tabs;
    std::vector<Region> tabFrames;
    ProducerClassicDialogCheckBox* infinite = nil;
    ProducerClassicDialogCheckBox* clock = nil;
    ProducerClassicExactButton* resetLoop = nil;
    std::array<NSTextField*, 4> headings{};
    std::array<NSTextField*, 2> clockRows{}, musicRows{};
    NSTextField* notice = nil;
    std::array<std::unique_ptr<PropertyNumberInput>, fieldCount> fields;
    std::array<std::array<ProducerClassicSpinButton*, 2>, fieldCount> spins{};
    std::array<Region, fieldCount> fieldFrames{};
    std::array<Region, 3> groups{};
    std::array<Region, 2> checkFrames{};
    Region bounds{}, body{}, resetFrame{}, errorFrame{};
    ClassicVerticalScrollArea scroll{[this] { frame.invalidate(bounds); }, labels.scrollbar, {}, 0, 18};
    std::unique_ptr<ApplicationWarningWindow> warning;
    id keyboard = nil;
    bool updating = false, warningOpen = false;
    sequence::View frame{[this](auto& p) { paintFrame(p); }, {
        .unavailableMessage = "Loop settings rendering unavailable",
        .failureVariable = "PRODUCER_SEGMENT_LOOP_PROPERTIES_SURFACE_FAILURE", .surfaceName = "Segment Loop Properties",
        .stackBelowSubviews = true}};
    sequence::View content{[this](auto& p) { paintBody(p); }, {
        .surfaceName = "Segment Loop Properties body", .stackBelowSubviews = true}};

    Impl(Labels config, Actions handlers, std::function<bool(Key)> dispatch)
        : labels(std::move(config)), actions(std::move(handlers)), command(std::move(dispatch)) {
        tabFrames.resize(labels.tabs.size());
        for (std::size_t i = 0; i < labels.tabs.size(); ++i)
            tabs.push_back(button([ProducerClassicExactButton new], root, labels.tabs[i], [this, i] { openTab(i, false); }));
        tabs[labels.loopTab].state = NSControlStateValueOn;
        [tabs[labels.loopTab] setAccessibilitySelected:YES];

        auto* document = static_cast<NSView*>(scroll.documentView());
        infinite = button([ProducerSegmentLoopCheckBox new], document, labels.infinite, [this] {
            if (!updating && actions.setInfinite) actions.setInfinite(!state.infinite);
            [root.window makeFirstResponder:infinite];
        });
        clock = button([ProducerSegmentLoopCheckBox new], document, labels.clock, [this] {
            if (!updating && actions.setClock) actions.setClock(!state.clock);
            if (!focusNumber(clockStart)) [root.window makeFirstResponder:clock];
        });
        resetLoop = button([ProducerClassicExactButton new], document, labels.reset, [this] {
            if (!updating && actions.resetLoop) actions.resetLoop();
            if (resetLoop.enabled) [root.window makeFirstResponder:resetLoop];
        });
        for (std::size_t i = 0; i < headings.size(); ++i)
            headings[i] = addClassicDialogLabel(document, {}, labels.timeColumns[i].c_str());
        for (std::size_t i = 0; i < clockRows.size(); ++i) {
            clockRows[i] = addClassicDialogLabel(document, {}, labels.clockRows[i].c_str());
            musicRows[i] = addClassicDialogLabel(document, {}, labels.musicRows[i].c_str());
        }
        notice = addClassicDialogLabel(document, {}, "");

        for (std::size_t i = 0; i < fields.size(); ++i) {
            const bool clockTime = i >= clockStart && i < musicStart;
            fields[i] = std::make_unique<PropertyNumberInput>(labels.fields[i], clockTime ? 20 : 10,
                PropertyNumberInput::Actions{
                    .submit = [this, i](const auto& text, int delta) { submit(i, text, delta); },
                    .cancel = [this, i] { cancel(i); },
                    .tab = [this, i](bool backwards) { focusFrom(numberPosition(i), backwards); },
                    .focusChanged = [this] { redraw(); }, .handlesTabKey = true},
                clockTime ? "-0123456789." : "0123456789", clockTime ? 9.0f : 10.0f);
            if (clockTime) continue;
            for (std::size_t side = 0; side < 2; ++side) {
                const auto name = (side == 0 ? labels.increase : labels.decrease) + " " + labels.fields[i];
                auto* spin = button([ProducerClassicSpinButton new], document, name, [this, i, side] {
                    fields[i]->spin(side == 0 ? 1 : -1);
                });
                spin.initialDelay = 0;
                spin->preservesMouseFocus = YES;
                spins[i][side] = spin;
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
    Button* button(Button* control, NSView* parent, const std::string& title, std::function<void()> action) {
        control.title = native(title);
        control.buttonType = NSButtonTypeMomentaryPushIn;
        control.focusRingType = NSFocusRingTypeNone;
        control.target = control;
        control.action = @selector(invoke:);
        control->activate = std::move(action);
        control->redraw = [this] { redraw(); };
        [parent addSubview:control];
        [control release];
        return control;
    }

    void openTab(std::size_t index, bool keepTabFocus) {
        if (index == labels.loopTab) focusFirst();
        else if (actions.openTab) actions.openTab(index, keepTabFocus);
    }

    bool enabled(std::size_t i) const {
        if (i == 0) return !state.infinite;
        return state.repeating && (state.clock == (i < musicStart));
    }

    void submit(std::size_t i, const std::string& text, int delta) {
        if (updating || !root.window.isVisible || !enabled(i) || warningOpen ||
            (!delta && text == state.text[i])) return;
        if (i >= clockStart && i < musicStart && text.starts_with('-')) {
            warningOpen = true;
            warning = std::make_unique<ApplicationWarningWindow>("Segment Designer", "Enter a nonnegative number.", warningLayout);
            const auto area = actions.warningPlacement ? actions.warningPlacement() : Region{};
            if (!warning->show(root, area, [this, i, text] {
                if (root.window.isVisible && enabled(i) && fields[i]->text() == text) focusNumber(i);
                warningOpen = false;
            })) warningOpen = false;
            return;
        }
        if (actions.edit) actions.edit(i, text, delta);
        if (root.superview) fields[i]->update(state.text[i], enabled(i), false);
    }

    void cancel(std::size_t i) {
        if (actions.cancel) actions.cancel();
        if (root.superview) fields[i]->update(state.text[i], enabled(i), false);
    }

    void update(State next, bool reset) {
        const bool resize = state.error.empty() != next.error.empty();
        const auto previous = std::exchange(state, std::move(next));
        updating = true;
        infinite.state = state.infinite ? NSControlStateValueOn : NSControlStateValueOff;
        clock.state = state.clock ? NSControlStateValueOn : NSControlStateValueOff;
        resetLoop.enabled = state.repeating;
        notice.stringValue = native(state.error);
        notice.hidden = state.error.empty();
        for (std::size_t i = 0; i < fields.size(); ++i) {
            fields[i]->update(state.text[i], enabled(i), !reset && previous.text[i] == state.text[i]);
            for (auto* spin : spins[i]) spin.enabled = enabled(i);
        }
        if (reset) scroll.scrollTo(0);
        updating = false;
        if (resize) layout();
        else redraw();
    }

    static int numberPosition(std::size_t i) { return static_cast<int>(i) + (i == 0 ? 0 : 2); }

    bool focusNumber(std::size_t i) {
        if (!enabled(i)) return false;
        reveal(fieldFrames[i]);
        fields[i]->focus();
        return fields[i]->focused();
    }

    void focusFirst() {
        if (!focusNumber(0)) focusControl(1);
    }

    bool focusControl(int position) {
        if (position == 0) return focusNumber(0);
        if (position > 2 && position < static_cast<int>(fieldCount) + 2)
            return focusNumber(static_cast<std::size_t>(position - 2));
        auto* control = position == 1 ? static_cast<NSButton*>(infinite) : position == 2 ? static_cast<NSButton*>(clock) : resetLoop;
        if (!control.enabled) return false;
        reveal(position == 1 ? checkFrames[0] : position == 2 ? checkFrames[1] : resetFrame);
        return [root.window makeFirstResponder:control];
    }

    void focusFrom(int position, bool backwards) {
        const int count = static_cast<int>(fieldCount) + 3;
        const int step = backwards ? -1 : 1;
        for (int i = position + step; i >= 0 && i < count; i += step)
            if (focusControl(i)) return;
        [root.window makeFirstResponder:tabs[labels.loopTab]];
    }

    void reveal(Region region) {
        const auto offset = scroll.offset();
        const auto height = scroll.viewport().height;
        if (region.y < offset) scroll.scrollTo(region.y);
        else if (region.bottom() > offset + height) scroll.scrollTo(region.bottom() - height);
    }

    Region spinFrame(std::size_t i, std::size_t side) const {
        const auto field = fieldFrames[i];
        const auto upperHeight = std::floor(field.height / 2);
        return {field.right(), field.y + (side == 0 ? 0 : upperHeight), spinWidth,
            side == 0 ? upperHeight : field.height - upperHeight};
    }

    void layoutTabs() {
        std::vector<float> widths;
        float total = 0;
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto& name = labels.tabs[i];
            const auto english = std::ranges::find(englishTabs, name);
            const auto height = classicDialogCaptionHeight(name, 12, propertyTabJapaneseHeight);
            const auto measured = std::ceil(sequence::measureText(name, sequence::Font::caption, height)) + 15;
            const auto width = english != englishTabs.end() ? englishTabWidths[static_cast<std::size_t>(english - englishTabs.begin())]
                : std::max(42.0f, measured);
            widths.push_back(width);
            total += width;
        }
        const auto scale = total > 0 ? std::min(1.0f, (bounds.width - 14) / total) : 1.0f;
        float x = 7;
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto width = std::round(widths[i] * scale);
            tabFrames[i] = {x, 9, width, 23};
            tabs[i].frame = native(tabFrames[i]);
            x += width;
        }
    }

    void layout() {
        if (!root.window) return;
        bounds = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        layoutTabs();
        const float inset = labels.arrowNavigation ? 11 : 8;
        const float bottom = labels.arrowNavigation ? 5 : inset;
        const Region viewport{inset, 32, bounds.width - 2 * inset, std::max(1.0f, bounds.height - 32 - bottom)};
        const auto heightFor = [&](float width) { return 3 + clockTop(width) + musicOffset + musicHeight +
            (state.error.empty() ? 0 : errorHeight); };
        const auto wide = viewport.width - 4;
        const auto width = heightFor(wide) <= viewport.height ? wide : viewport.width - 18;
        const auto height = heightFor(width);
        scroll.setFrame(viewport, height);
        body = {0, 0, scroll.viewport().width, height};
        auto* document = static_cast<NSView*>(scroll.documentView());
        frame.attach(root, bounds);
        content.attach(document, body);

        constexpr float x0 = 1, y0 = 3;
        const auto clockY = clockTop(width), musicY = clockY + musicOffset;
        const auto clockLeft = clockY > 0 ? 0 : repeatWidth + 7;
        groups = {Region{x0 + 6, y0 + 8, repeatWidth - 6, 39}, Region{x0 + clockLeft, y0 + clockY + 8, width - clockLeft, 39},
            Region{x0 + 6, y0 + musicY, width - 6, musicHeight}};
        checkFrames = {Region{x0 + 87, y0 + 21, 58, 20}, Region{x0 + clockLeft + 10, y0 + clockY + 21, 20, 20}};
        infinite.frame = native(checkFrames[0]);
        clock.frame = native(checkFrames[1]);
        fieldFrames[0] = {x0 + 22, y0 + 23, 52 - spinWidth, 16};
        const auto half = std::floor((width - clockLeft - 43) / 2);
        const auto cell = std::min(57.0f, std::floor((width - musicLeft - 9) / 4));
        for (std::size_t row = 0; row < 2; ++row) {
            const auto x = x0 + clockLeft + 33 + static_cast<float>(row) * half;
            const auto labelWidth = row == 0 ? 33 : 26;
            const auto right = row == 0 ? x + half - 2 : x0 + width - 5;
            const auto clockRow = Region{x, y0 + clockY + 23, static_cast<float>(labelWidth), 16};
            clockRows[row].frame = NSInsetRect(native(clockRow), 1, 1);
            fieldFrames[clockStart + row] = {x + labelWidth, clockRow.y, right - x - labelWidth, 16};
            musicRows[row].frame = NSInsetRect(native(Region{x0 + 34, y0 + musicY + 25 + 20 * static_cast<float>(row), musicLeft - 37, 17}), 1, 1);
            for (std::size_t col = 0; col < headings.size(); ++col) {
                const auto column = x0 + musicLeft + static_cast<float>(col) * cell;
                if (row == 0) headings[col].frame = NSInsetRect(native(Region{column, y0 + musicY + 10, cell, 14}), 1, 1);
                fieldFrames[musicStart + row * 4 + col] = {column, y0 + musicY + 25 + static_cast<float>(row) * 20,
                    cell - 10 - spinWidth, 17};
            }
        }
        resetFrame = {x0 + std::floor((width + musicLeft) / 2) - 98, y0 + musicY + 67, 152, 16};
        resetLoop.frame = native(resetFrame);
        errorFrame = {x0 + 2, y0 + musicY + musicHeight, width - 4, errorHeight};
        notice.frame = native(errorFrame);
        for (std::size_t i = 0; i < fields.size(); ++i) {
            fields[i]->attach(document, fieldFrames[i], {}, PropertyNumberInput::Host::parent);
            for (std::size_t side = 0; side < 2; ++side)
                spins[i][side].frame = native(spinFrame(i, side));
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
        if (!(control || option || shortcut)) {
            if (!shift && responder == tabs[labels.loopTab] && (key == NSLeftArrowFunctionKey || key == NSRightArrowFunctionKey)) {
                const auto index = key == NSLeftArrowFunctionKey ? labels.loopTab + tabs.size() - 1 : labels.loopTab + 1;
                openTab(index % tabs.size(), true);
                return true;
            }
            if (key == '\t' || key == NSBackTabCharacter) {
                const bool backwards = shift || key == NSBackTabCharacter;
                if (responder == infinite) focusFrom(1, backwards);
                else if (responder == clock) focusFrom(2, backwards);
                else if (responder == resetLoop) focusFrom(static_cast<int>(fieldCount) + 2, backwards);
                else if (responder == tabs[labels.loopTab]) focusFrom(backwards ? static_cast<int>(fieldCount) + 3 : -1, backwards);
                else return false;
                return true;
            }
        }
        if (!command || (key != NSF1FunctionKey && key != NSF11FunctionKey &&
            ((!shortcut && key != 0x1b) || std::ranges::any_of(fields, [](const auto& item) { return item->focused(); }))))
            return false;
        return command({key, shift, control, option, shortcut});
    }

    void* attach(NSView* host) {
        if (root.superview != host) {
            root.frame = host.bounds;
            root.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
            [host addSubview:root];
            scroll.attach(root);
        }
        if (!keyboard) keyboard = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return handleKey(event) ? nil : event; }];
        layout();
        return tabs[labels.loopTab];
    }

    void detach() {
        updating = true;
        warning.reset();
        warningOpen = false;
        scroll.stopTracking();
        if (keyboard) [NSEvent removeMonitor:std::exchange(keyboard, nil)];
        for (const auto& pair : spins) for (auto* spin : pair) [spin stopRepeating];
        for (auto& field : fields) field->detach();
        content.detach();
        frame.detach();
        [root removeFromSuperview];
        updating = false;
    }

    void redraw() { frame.invalidate(bounds); content.invalidate(body); }

    void paintFrame(sequence::Painter& painter) const {
        paintPropertyPage(painter, {7, 32, bounds.width - 14, bounds.height - 36});
        painter.fill({7, 31, bounds.width - 14, 1}, 0xffffffff);
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto& name = labels.tabs[i];
            paintPropertyTab(painter, tabFrames[i], {name, classicDialogCaptionHeight(name, 12, propertyTabJapaneseHeight),
                6, i == labels.loopTab, true, tabs[i]->pressed == YES, root.window.firstResponder == tabs[i], false});
        }
        scroll.paintBar(painter);
    }

    void paintBody(sequence::Painter& painter) const {
        for (std::size_t i = 0; i < groups.size(); ++i) paintPropertyFrame(painter, groups[i], labels.groups[i]);
        const auto responder = root.window.firstResponder;
        paintPropertyCheck(painter, checkFrames[0], labels.infinite, 11, true, state.infinite, infinite->pressed == YES, responder == infinite);
        paintPropertyCheck(painter, checkFrames[1], "", 11, true, state.clock, clock->pressed == YES, responder == clock);
        const auto label = [&](NSTextField* view, const std::string& text) {
            const auto place = view.frame;
            painter.text({static_cast<float>(place.origin.x) + 4, static_cast<float>(place.origin.y),
                static_cast<float>(place.size.width) - 8, static_cast<float>(place.size.height)}, text,
                sequence::Font::caption, 11, 0xff000000, sequence::TextAlignment::left, 0.7f, true);
        };
        for (std::size_t i = 0; i < headings.size(); ++i) label(headings[i], labels.timeColumns[i]);
        for (std::size_t i = 0; i < clockRows.size(); ++i) {
            label(clockRows[i], labels.clockRows[i]);
            label(musicRows[i], labels.musicRows[i]);
        }
        paintClassicButton(painter, resetFrame, {.label = labels.reset,
            .labelHeight = classicDialogCaptionHeight(labels.reset, 11, 10.6f), .enabled = state.repeating,
            .pressed = resetLoop->pressed == YES, .focused = responder == resetLoop, .labelVerticalInset = 1});
        if (!state.error.empty()) painter.paragraph(errorFrame, state.error, sequence::Font::caption, 11, 0xff821b14);
        for (std::size_t i = 0; i < fields.size(); ++i) {
            if (enabled(i) || i >= musicStart) paintPropertyNumberBevel(painter, fieldFrames[i], enabled(i), 0xffd4d0c8);
            else painter.fill(fieldFrames[i], 0xffd4d0c8);
            for (std::size_t side = 0; side < 2; ++side)
                if (auto* spin = spins[i][side]) paintPropertySpin(painter, spinFrame(i, side), side == 0, enabled(i), spin->pressed == YES);
        }
    }
};

NativeSegmentLoopProperties::NativeSegmentLoopProperties(Labels labels, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions),
        [this](Key key) { return commandKey && commandKey(key); })) {}
NativeSegmentLoopProperties::~NativeSegmentLoopProperties() = default;
void NativeSegmentLoopProperties::update(State state, bool reset) { impl_->update(std::move(state), reset); }
void NativeSegmentLoopProperties::focusFirst() { impl_->focusFirst(); }
bool NativeSegmentLoopProperties::snapshotClockWarning(const char* path) const {
    return impl_->warning && impl_->warning->snapshot(path);
}
void* NativeSegmentLoopProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativeSegmentLoopProperties::detach() { impl_->detach(); }

}
