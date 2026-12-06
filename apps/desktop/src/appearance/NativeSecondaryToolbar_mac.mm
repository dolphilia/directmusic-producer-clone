#include "NativeSecondaryToolbar.h"

#include "AppKitHorizontalScrollbar.h"
#include "ClassicComboPaint.h"
#include "ClassicDialogControls_mac.h"
#include "ClassicTextInput.h"
#include "NativeIconAssets.h"
#include "NativeToolbarLayout_mac.h"
#include "PropertyFrame.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <utility>

@interface ProducerSecondaryCount : ProducerClassicDialogView {
@public
    std::function<int()> value;
    std::function<void(int)> change;
    NSString* title;
    int maximum;
}
@end

@implementation ProducerSecondaryCount
- (BOOL)acceptsFirstResponder { return YES; }
- (BOOL)isAccessibilityElement { return YES; }
- (BOOL)isAccessibilityEnabled { return self.window != nil; }
- (NSString*)accessibilityRole { return NSAccessibilitySliderRole; }
- (NSString*)accessibilityTitle { return title; }
- (NSString*)accessibilityLabel { return title; }
- (BOOL)isAccessibilityFocused { return self.window.isKeyWindow && self.window.firstResponder == self; }
- (void)setAccessibilityFocused:(BOOL)focused { if (focused) [self.window makeFirstResponder:self]; }
- (NSNumber*)accessibilityValue { return @(value()); }
- (NSNumber*)accessibilityMinValue { return @1; }
- (NSNumber*)accessibilityMaxValue { return @(maximum); }
- (void)setAccessibilityValue:(id)number {
    if ([number respondsToSelector:@selector(integerValue)])
        change(static_cast<int>(std::clamp<NSInteger>([number integerValue], 1, maximum)));
}
- (BOOL)accessibilityPerformIncrement { change(value() + 1); return YES; }
- (BOOL)accessibilityPerformDecrement { change(value() - 1); return YES; }
- (void)keyDown:(NSEvent*)event {
    constexpr auto modifiers = NSEventModifierFlagCommand | NSEventModifierFlagOption |
        NSEventModifierFlagShift | NSEventModifierFlagControl;
    if (!(event.modifierFlags & modifiers)) {
        switch (event.keyCode) {
            case 124: case 126: [self accessibilityPerformIncrement]; return;
            case 123: case 125: [self accessibilityPerformDecrement]; return;
        }
    }
    [super keyDown:event];
}
- (void)scrollWheel:(NSEvent*)event {
    const auto delta = std::abs(event.scrollingDeltaX) > std::abs(event.scrollingDeltaY)
        ? -event.scrollingDeltaX : event.scrollingDeltaY;
    if (delta != 0) change(value() + (delta > 0 ? 1 : -1));
}
@end

@interface ProducerSecondaryPlay : ProducerClassicToolbarButton {
@public
    std::function<void()> auditionOptions;
}
@end

@implementation ProducerSecondaryPlay
- (void)rightMouseDown:(NSEvent*)event {
    (void)event;
    if (self.enabled) {
        [self.window makeFirstResponder:self];
        auditionOptions();
    }
}
@end

namespace desktop {
namespace {

using Region = sequence::Rect;
using Activity = NativeSecondaryToolbar::Activity;
constexpr int rowWidth = 200, rowHeight = 30, controlsWidth = 42, scrollSize = 11;
constexpr Region countFrame{2, 5, 35, 20};

ClassicTextInput::Style countStyle() {
    ClassicTextInput::Style style;
    style.size = 12;
    style.textInset = {2, 0};
    style.editingInset = {1, 0};
    style.border = ClassicTextInput::Border::none;
    style.allowTextPaste = true;
    return style;
}

Region separator(Region area, bool verticalRows) {
    return verticalRows ? Region{area.x + 3, area.bottom() - 2, area.width - 6, 2}
                        : Region{area.right() - 2, area.y + 5, 2, area.height - 10};
}

void paintSeparator(sequence::Painter& painter, Region frame, bool verticalRows) {
    if (frame.empty()) return;
    painter.fill(frame, 0xfffafafa);
    if (verticalRows) frame.height = 1;
    else frame.width = 1;
    painter.fill(frame, 0xffadadad);
}

}

struct NativeSecondaryToolbar::Impl {
    struct Row {
        Impl& owner;
        std::size_t index;
        std::string number;
        ProducerClassicToolbarButton* slot = [ProducerClassicToolbarButton new];
        ProducerSecondaryPlay* play = [ProducerSecondaryPlay new];
        NativeToolbarChoice choice;
        Region bounds;
        Assignment assignment{};
        Activity activity = Activity::stopped;

        Row(Impl& parent, std::size_t index)
            : owner(parent), index(index), number(std::to_string(index + 1)),
              choice(owner.segmentTitle + " " + number, "Select Segment",
                  [this](int selected) { select(selected); },
                  [this](Region area) { owner.rowsSurface.invalidate(area); }) {
            auto name = owner.numberTitle;
            if (const auto marker = name.find("%s"); marker != std::string::npos) name.replace(marker, 2, number);
            slot.title = [NSString stringWithUTF8String:name.c_str()];
            play.title = @"";
            slot.toolTip = @"Secondary Segment Audition Options";
            slot->activate = [this] { owner.actions.options(this->index); };
            slot->redraw = [this] { owner.rowsSurface.invalidate(toolbarRegion(slot.frame)); };
            play->auditionOptions = slot->activate;
            play->activate = [this] {
                owner.actions.press(this->index, (NSApp.currentEvent.modifierFlags & NSEventModifierFlagControl) != 0);
            };
            play->redraw = [this] { owner.rowsSurface.invalidate(toolbarRegion(play.frame)); };
            for (auto* button : {slot, static_cast<ProducerClassicToolbarButton*>(play)}) {
                button.buttonType = NSButtonTypeMomentaryPushIn;
                button.focusRingType = NSFocusRingTypeNone;
                button.target = button;
                button.action = @selector(invoke:);
                [owner.viewport addSubview:button];
            }
            choice.setCaptionHeights(11, 9);
            choice.setModelControlledMenu([this] { return activity == Activity::stopped; }, [this] {
                if (assignment.selected) choice.showContextAction(owner.clearTitle, true, [this] { clear(); });
            });
            choice.setUnhandledKey([this](auto key) {
                if ((key.character != 0x7f && key.character != 0xf728) ||
                    key.shift || key.control || key.option || key.command) return false;
                clear();
                return true;
            });
            setActivity(Activity::stopped, false);
        }

        ~Row() {
            [slot removeFromSuperview];
            [play removeFromSuperview];
            [slot release];
            [play release];
        }

        void clear() {
            if (assignment.selected && activity == Activity::stopped) select(0);
        }

        void select(int id) {
            if (id == assignment.selected) return;
            owner.assignments[index] = {id, {}};
            setAssignment(owner.assignments[index], false);
            owner.actions.select(index, id);
        }

        void setAssignment(Assignment next, bool choicesChanged) {
            assignment = std::move(next);
            if (choicesChanged) choice.setItems(owner.choices, assignment.selected);
            else choice.setSelected(assignment.selected);
            choice.setPlaceholder(assignment.missing);
            choice.setTooltip(!assignment.missing.empty() ? assignment.missing : assignment.selected == 0
                ? "Select Segment" : "Select Segment. Right-click or press Delete to clear the assignment.");
            choice.setEnabled(activity == Activity::stopped && !owner.choices.empty());
        }

        void setActivity(Activity state, bool canStart) {
            const bool enabled = state == Activity::stopped ? canStart : state != Activity::stopping;
            const bool stateChanged = activity != state || play.title.length == 0;
            if (stateChanged) {
                activity = state;
                choice.setEnabled(state == Activity::stopped && !owner.choices.empty());
                constexpr std::array titles{"Play Secondary", "Cancel Secondary launch", "Stop Secondary at Boundary", "Stopping Secondary"};
                constexpr std::array tips{"Play.", "Cancel launch.", "Stop.", "Stopping."};
                const auto i = static_cast<std::size_t>(state);
                const auto title = std::string(titles[i]) + " " + number;
                auto tip = std::string(tips[i]);
                if (state != Activity::stopping && index < static_cast<std::size_t>(owner.shortcutRows))
                    tip += " (Ctrl+Alt+" + number + ")";
                tip += " Right click to set options.";
                play.title = [NSString stringWithUTF8String:title.c_str()];
                play.toolTip = [NSString stringWithUTF8String:tip.c_str()];
            }
            if (stateChanged || play.enabled != enabled) {
                play.enabled = enabled;
                owner.rowsSurface.invalidate(toolbarRegion(play.frame));
            }
        }

        void place(Region frame, bool visible) {
            bounds = frame;
            slot.hidden = play.hidden = !visible;
            if (!visible) {
                choice.place(nullptr, {});
                [slot resetPointerTracking];
                [play resetPointerTracking];
                return;
            }
            slot.frame = toolbarRect({frame.x + 3, frame.y + 5, 20, 20});
            play.frame = toolbarRect({frame.right() - 28, frame.y + 5, 25, 20});
            choice.place(owner.viewport, {frame.x + 23, frame.y + 5, frame.width - 51, 20});
        }

        void paint(sequence::Painter& painter) const {
            const auto numberBounds = toolbarRegion(slot.frame);
            painter.fill(numberBounds, slot->pressed ? 0xffd5d5d5 : slot->hovered ? 0xfff9f9f9 : 0xffeeeeee);
            paintInsetTextFrame(painter, numberBounds, true);
            painter.text(numberBounds, number, sequence::Font::caption, 12, 0xff000000, sequence::TextAlignment::centre);
            if (slot.window.firstResponder == slot)
                paintClassicFocusDots(painter, {numberBounds.x + 2, numberBounds.y + 2, 16, 16}, 0xff000000);
            choice.paint(painter);
            const auto* icon = activity == Activity::stopped ? "from-start" :
                activity == Activity::waiting ? nullptr : "stop-at-boundary";
            paintToolbarControl(painter, toolbarRegion(play.frame), icon, activity == Activity::waiting ? "◷" : "",
                play.enabled, play->hovered, play->pressed, play.window.firstResponder == play);
        }

        std::string hover() const {
            if (!play.enabled || !play->hovered || NSIsEmptyRect(visibleToolbarControl(play))) return {};
            constexpr std::array messages{"Trigger secondary segment ", "Cancel secondary segment ",
                "Stop secondary segment ", "Stopping secondary segment "};
            auto message = std::string(messages[static_cast<std::size_t>(activity)]) + number;
            if (activity == Activity::stopped) message += ". Right click to set options.";
            return message;
        }
    };

    Actions actions;
    const int shortcutRows;
    std::string numberTitle, segmentTitle, clearTitle;
    int count = 1, offset = 0;
    bool floating = false;
    NSView* host = nil;
    ProducerClassicDialogView* clip = [ProducerClassicDialogView new];
    ProducerClassicDialogView* body = [ProducerClassicDialogView new];
    ProducerClassicDialogView* viewport = [ProducerClassicDialogView new];
    ProducerSecondaryCount* slider = [ProducerSecondaryCount new];
    ProducerClassicSpinButton* up = [ProducerClassicSpinButton new];
    ProducerClassicSpinButton* down = [ProducerClassicSpinButton new];
    ClassicTextInput input{"Number of Secondary slots", "1", {
        .submit = [this](auto text) { applyCount(text); [slider.window makeFirstResponder:slider]; },
        .cancel = [this](bool restore) {
            if (restore) {
                input.setText(std::to_string(count));
                [slider.window makeFirstResponder:slider];
            }
        },
        .tab = [this](bool backwards) {
            applyCount(input.text());
            [slider.window makeFirstResponder:slider];
            if (backwards) [slider.window selectPreviousKeyView:slider];
            else [slider.window selectNextKeyView:slider];
        },
        .blur = [this](auto text) { applyCount(text); }}, countStyle()};
    sequence::View chrome{[this](auto& painter) { paintChrome(painter); }, {
        .failureVariable = "PRODUCER_SECONDARY_CHROME_SURFACE_FAILURE", .surfaceName = "Secondary toolbar frame",
        .stackBelowSubviews = true}};
    sequence::View rowsSurface{[this](auto& painter) { paintRows(painter); }, {
        .failureVariable = "PRODUCER_SECONDARY_CHROME_SURFACE_FAILURE", .surfaceName = "Secondary toolbar rows",
        .stackBelowSubviews = true}};
    AppKitVerticalScrollbar vertical{"Secondary Segment Toolbar vertical scroll", [this](int position) {
        offset = position; layout();
    }, "Secondary Segment Toolbar vertical scrollbar"};
    AppKitHorizontalScrollbar horizontal{"Secondary Segment Toolbar horizontal scroll", [this](int position) {
        offset = position; layout();
    }, AppKitHorizontalScrollbar::WheelAxis::both, "Secondary Segment Toolbar horizontal scrollbar"};
    std::vector<NativeToolbarChoice::Item> choices;
    std::vector<Assignment> assignments;
    std::vector<std::unique_ptr<Row>> rows;

    Impl(int maximum, int shortcuts, Actions callbacks)
        : actions(std::move(callbacks)), shortcutRows(shortcuts), assignments(static_cast<std::size_t>(maximum)) {
        clip.clipsToBounds = viewport.clipsToBounds = YES;
        [clip addSubview:body];
        [body addSubview:slider];
        [body addSubview:viewport];
        slider.frame = toolbarRect(countFrame);
        slider->maximum = maximum;
        slider->value = [this] { return count; };
        slider->change = [this](int value) { changeCount(value); };
        input.setTooltip("Number of Secondary Segments");
        for (auto* spin : {up, down}) {
            const bool increase = spin == up;
            spin.title = increase ? @"Increase" : @"Decrease";
            spin.toolTip = @"Number of Secondary Segments";
            spin->preservesMouseFocus = YES;
            spin.initialDelay = 0.30;
            spin.repeatInterval = 0.10;
            spin.frame = NSMakeRect(20, increase ? 1 : 10, 14, 9);
            spin->activate = [this, increase] { changeCount(count + (increase ? 1 : -1)); };
            spin->redraw = [this] { chrome.invalidate(countFrame); };
            [slider addSubview:spin];
        }
    }

    ~Impl() {
        detach();
        rows.clear();
        [slider->title release];
        [up release];
        [down release];
        [slider release];
        [viewport release];
        [body release];
        [clip release];
    }

    void detach() {
        input.detach(false);
        for (auto& row : rows) row->place({}, false);
        [up stopRepeating];
        [down stopRepeating];
        horizontal.detach();
        vertical.detach();
        rowsSurface.detach();
        chrome.detach();
        [clip removeFromSuperview];
        host = nil;
    }

    void changeCount(int value) {
        const int next = std::clamp(value, 1, slider->maximum);
        if (next != count) actions.changeCount(next);
    }

    void applyCount(const std::string& text) {
        const auto start = text.find_first_not_of(" +\t\r\n");
        const double value = start == std::string::npos ? 0.0 : std::strtod(text.c_str() + start, nullptr);
        if (std::isfinite(value))
            changeCount(static_cast<int>(std::lround(std::clamp(value, 1.0, static_cast<double>(slider->maximum)))));
        input.setText(std::to_string(count));
    }

    void layout() {
        if (!host) return;
        const auto size = toolbarRegion(body.bounds);
        auto area = floating ? Region{0, rowHeight, size.width, size.height - rowHeight}
                             : Region{controlsWidth, 0, size.width - controlsWidth, size.height};
        const bool scroll = (floating ? area.height : area.width) < count * (floating ? rowHeight : rowWidth);
        auto rowArea = area;
        if (scroll && floating) rowArea.width -= scrollSize;
        if (scroll && !floating) rowArea.height -= scrollSize;
        const int extent = floating ? rowHeight : rowWidth;
        const int visible = static_cast<int>(floating ? rowArea.height : rowArea.width);
        offset = std::clamp(offset, 0, std::max(0, count * extent - visible));
        viewport.frame = toolbarRect(rowArea);
        for (std::size_t i = 0; i < rows.size(); ++i) {
            const auto position = static_cast<float>(i * extent) - offset;
            const auto frame = floating ? Region{0, position, rowArea.width, rowHeight}
                                        : Region{position, 0, rowWidth, rowHeight};
            rows[i]->place(frame, static_cast<int>(i) < count && position < visible && position + extent > 0);
        }
        if (scroll && floating)
            vertical.attach(body, rowArea, {rowArea.right(), area.y, scrollSize, area.height}, count * extent, offset);
        else vertical.detach();
        if (scroll && !floating)
            horizontal.attach(body, rowArea, {area.x, rowArea.bottom(), area.width, scrollSize}, count * extent, offset);
        else horizontal.detach();
        input.attach(slider, {1, 1, 19, 18}, std::nullopt, ClassicTextInput::Host::peer);
        chrome.attach(body, size);
        const Region viewportSize{0, 0, rowArea.width, rowArea.height};
        rowsSurface.attach(viewport, viewportSize);
        rowsSurface.invalidate(viewportSize);
        chrome.invalidate(size);
    }

    void paintChrome(sequence::Painter& painter) const {
        const auto bounds = toolbarRegion(body.bounds);
        painter.outline(countFrame, 0xff888888);
        const auto controls = floating ? Region{0, 0, bounds.width, rowHeight} : Region{0, 0, controlsWidth, rowHeight};
        paintSeparator(painter, separator(controls, floating), floating);
        for (auto* spin : {up, down}) {
            auto frame = toolbarRegion(spin.frame);
            frame.x += countFrame.x;
            frame.y += countFrame.y;
            paintPropertySpin(painter, frame, spin == up, spin.enabled, spin->pressed);
        }
    }

    void paintRows(sequence::Painter& painter) const {
        for (int i = 0; i < count && i < static_cast<int>(rows.size()); ++i) {
            const auto& row = *rows[static_cast<std::size_t>(i)];
            if (row.slot.hidden) continue;
            row.paint(painter);
            if (i + 1 < count) paintSeparator(painter, separator(row.bounds, floating), floating);
        }
    }
};

NativeSecondaryToolbar::NativeSecondaryToolbar(int maximumRows, int shortcutRows, Actions actions)
    : impl_(std::make_unique<Impl>(maximumRows, shortcutRows, std::move(actions))) {}
NativeSecondaryToolbar::~NativeSecondaryToolbar() = default;

void NativeSecondaryToolbar::configure(std::string countTitle, std::string numberTitle, std::string segmentTitle, std::string clearTitle) {
    auto& view = *impl_;
    [view.slider->title release];
    view.slider->title = [[NSString alloc] initWithUTF8String:countTitle.c_str()];
    view.input.setTitle(countTitle);
    view.numberTitle = std::move(numberTitle);
    view.segmentTitle = std::move(segmentTitle);
    view.clearTitle = std::move(clearTitle);
}

void NativeSecondaryToolbar::attach(void* host, Region frame, Region clip, bool floating) {
    auto& view = *impl_;
    if (host != view.host) view.detach();
    if (!placeToolbarContent(static_cast<NSView*>(host), view.clip, view.body, frame, clip, floating)) {
        view.detach();
        return;
    }
    if (floating != view.floating) view.offset = 0;
    view.host = static_cast<NSView*>(host);
    view.floating = floating;
    view.layout();
}

void NativeSecondaryToolbar::setRowCount(int count) {
    auto& view = *impl_;
    view.count = std::clamp(count, 1, view.slider->maximum);
    view.input.setText(std::to_string(view.count));
    NSAccessibilityPostNotification(view.slider, NSAccessibilityValueChangedNotification);
    while (view.rows.size() < static_cast<std::size_t>(view.count)) {
        const auto index = view.rows.size();
        auto row = std::make_unique<Impl::Row>(view, index);
        row->setAssignment(view.assignments[index], true);
        view.rows.push_back(std::move(row));
    }
    view.layout();
}

int NativeSecondaryToolbar::rowCount() const { return impl_->count; }
int NativeSecondaryToolbar::dockedWidth() const { return controlsWidth + rowCount() * rowWidth; }
int NativeSecondaryToolbar::dockedHeight(int width) const { return rowHeight + (width < dockedWidth() ? scrollSize : 0); }
void NativeSecondaryToolbar::setChoices(std::vector<NativeToolbarChoice::Item> choices, std::span<const Assignment> assignments) {
    auto& view = *impl_;
    const auto same = [](const auto& a, const auto& b) { return a.id == b.id && a.caption == b.caption; };
    const bool changed = !std::ranges::equal(view.choices, choices, same);
    if (changed) view.choices = std::move(choices);
    std::ranges::copy(assignments, view.assignments.begin());
    for (std::size_t i = 0; i < view.rows.size(); ++i) view.rows[i]->setAssignment(view.assignments[i], changed);
}
void NativeSecondaryToolbar::setActivity(std::size_t row, Activity state, bool canStart) {
    if (row < impl_->rows.size()) impl_->rows[row]->setActivity(state, canStart);
}
std::string NativeSecondaryToolbar::hoverStatus() const {
    if (!displayed()) return {};
    for (int i = 0; i < rowCount(); ++i)
        if (auto label = impl_->rows[static_cast<std::size_t>(i)]->hover(); !label.empty()) return label;
    return {};
}
bool NativeSecondaryToolbar::displayed() const { return impl_->body.window.isVisible; }
void* NativeSecondaryToolbar::nativeView() const { return impl_->body; }

}
