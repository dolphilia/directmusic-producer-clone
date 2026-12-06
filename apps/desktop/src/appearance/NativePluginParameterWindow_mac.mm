#include "NativePluginParameterWindow.h"

#include "ClassicButtonPaint.h"
#include "ClassicChoicePopup.h"
#include "ClassicComboPaint.h"
#include "ClassicDialogControls_mac.h"
#include "ClassicVerticalScrollArea.h"
#include "PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <numbers>
#include <utility>

namespace {
using ViewRect = desktop::sequence::Rect;
constexpr int parameterHeight = 40;
constexpr int groupHeight = 22;
constexpr int indent = 20;

ViewRect region(NSRect area) {
    return {static_cast<float>(area.origin.x), static_cast<float>(area.origin.y),
            static_cast<float>(area.size.width), static_cast<float>(area.size.height)};
}

NSString* native(const std::string& value) { return [NSString stringWithUTF8String:value.c_str()]; }

}

@interface ProducerParameterContentView : ProducerClassicDialogView
@end

@implementation ProducerParameterContentView
- (BOOL)acceptsFirstResponder { return YES; }
@end

@interface ProducerParameterDelegate : NSObject <NSWindowDelegate> {
@public
    std::function<void()> closeWindow, resizeWindow;
}
@end

@implementation ProducerParameterDelegate
- (BOOL)windowShouldClose:(NSWindow*)sender {
    (void)sender;
    if (auto close = closeWindow) close();
    return NO;
}
- (void)windowDidResize:(NSNotification*)note {
    (void)note;
    if (resizeWindow) resizeWindow();
}
@end

@interface ProducerParameterSlider : NSView {
@public
    std::function<void(double)> updateValue;
    std::function<void()> startGesture, endGesture, redraw;
    double normalized, interval, defaultValue, position, pointer;
    BOOL dragging;
}
@end

@implementation ProducerParameterSlider
- (BOOL)isFlipped { return YES; }
- (BOOL)acceptsFirstResponder { return YES; }
- (BOOL)becomeFirstResponder { if (redraw) redraw(); return YES; }
- (BOOL)resignFirstResponder { if (redraw) redraw(); return YES; }
- (BOOL)isAccessibilityElement { return YES; }
- (BOOL)isAccessibilityEnabled { return YES; }
- (NSString*)accessibilityRole { return NSAccessibilitySliderRole; }
- (NSString*)accessibilityTitle { return self.accessibilityLabel; }
- (id)accessibilityValue { return @(normalized); }
- (id)accessibilityMinValue { return @0; }
- (id)accessibilityMaxValue { return @1; }
- (NSAccessibilityOrientation)accessibilityOrientation { return NSAccessibilityOrientationHorizontal; }
- (void)setAccessibilityValue:(id)value {
    if ([value isKindOfClass:NSNumber.class]) [self applyValue:[static_cast<NSNumber*>(value) doubleValue]];
}
- (BOOL)accessibilityPerformIncrement { [self applyValue:normalized + [self step]]; return YES; }
- (BOOL)accessibilityPerformDecrement { [self applyValue:normalized - [self step]]; return YES; }

- (double)step { return interval > 0 ? interval : 0.01; }
- (void)setNormalizedValue:(double)value {
    if (!std::isfinite(value)) return;
    const auto snapped = interval > 0 ? std::round(value / interval) * interval : value;
    const auto next = std::clamp(snapped, 0.0, 1.0);
    if (std::abs(next - normalized) <= std::numeric_limits<double>::epsilon()) return;
    normalized = next;
    NSAccessibilityPostNotification(self, NSAccessibilityValueChangedNotification);
    if (updateValue) updateValue(next);
    if (redraw) redraw();
}

- (void)applyValue:(double)value {
    if (startGesture) startGesture();
    [self setNormalizedValue:value];
    if (endGesture) endGesture();
}

- (double)horizontalPosition:(NSEvent*)event {
    return [self convertPoint:event.locationInWindow fromView:nil].x;
}

- (void)mouseDown:(NSEvent*)event {
    if (self.bounds.size.width <= 20) return;
    [self.window makeFirstResponder:self];
    pointer = [self horizontalPosition:event];
    position = normalized;
    dragging = YES;
    if (startGesture) startGesture();
    if (event.clickCount == 2) [self setNormalizedValue:defaultValue];
    else [self mouseDragged:event];
}

- (void)mouseDragged:(NSEvent*)event {
    constexpr double inset = 10;
    const auto travel = self.bounds.size.width - 2 * inset;
    if (!dragging || travel <= 0) return;
    const auto current = [self horizontalPosition:event];
    const auto delta = current - pointer;
    pointer = current;
    if ((event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagOption | NSEventModifierFlagControl))
         && 1.0 / travel >= interval) {
        const auto scale = std::max(200.0, travel);
        const auto amount = std::clamp((std::min(std::abs(delta), scale) - 1.0) / scale, 0.0, 0.5);
        position += std::copysign(0.2 * (1.0 - std::cos(std::numbers::pi * amount)), delta);
    } else {
        position = (current - inset) / travel;
    }
    position = std::clamp(position, 0.0, 1.0);
    [self setNormalizedValue:position];
}

- (void)mouseUp:(NSEvent*)event {
    (void)event;
    if (!dragging) return;
    dragging = NO;
    if (endGesture) endGesture();
}

- (void)keyDown:(NSEvent*)event {
    const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
        | NSEventModifierFlagOption | NSEventModifierFlagShift);
    if (!modifiers && event.keyCode >= 123 && event.keyCode <= 126) {
        const auto direction = event.keyCode == 124 || event.keyCode == 126 ? 1 : -1;
        [self setNormalizedValue:normalized + direction * [self step]];
    } else {
        [super keyDown:event];
    }
}
@end


namespace desktop {
using sequence::Font;
using sequence::Painter;
using sequence::TextAlignment;

struct NativePluginParameterWindow::Impl {
    struct Row {
        Item item;
        Reading value;
        NSView* group = nil;
        NSTextField* name = nil;
        NSTextField* unit = nil;
        NSTextField* readout = nil;
        ProducerParameterSlider* slider = nil;
        ProducerClassicDialogChoice* menu = nil;
        std::array<ProducerClassicDialogButton*, 2> buttons{};
        bool expanded = true;
    };

    Impl(NSView* owner, ViewRect placement, const std::string& title, std::vector<Item> items,
         Edit edit, std::function<void()> closed)
        : owner_(owner), edit_(std::move(edit)), closed_(std::move(closed)),
          viewport_([this] { if (root_) surface_.invalidate(region(root_.bounds)); }, "Vertical Scroll", {}, 12),
          surface_([this](auto& painter) { paint(painter); },
                   {.unavailableMessage = "Plug-in controls unavailable",
                    .failureVariable = "PRODUCER_PLUGIN_PARAMETER_SURFACE_FAILURE",
                    .surfaceName = "Plug-in parameters", .stackBelowSubviews = true}) {
        if (!owner_.window || placement.empty()) return;
        const auto screenTop = NSMaxY(NSScreen.screens.firstObject.frame);
        window_ = [[NSWindow alloc] initWithContentRect:NSMakeRect(placement.x, screenTop - placement.bottom(),
            placement.width, placement.height) styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable
            | NSWindowStyleMaskResizable backing:NSBackingStoreBuffered defer:NO];
        window_.contentMinSize = NSMakeSize(340, 125);
        window_.contentMaxSize = NSMakeSize(1600, 1000);
        window_.restorable = NO;
        window_.releasedWhenClosed = NO;
        window_.excludedFromWindowsMenu = YES;
        window_.colorSpace = NSColorSpace.sRGBColorSpace;
        window_.tabbingMode = NSWindowTabbingModeDisallowed;
        window_.collectionBehavior = NSWindowCollectionBehaviorFullScreenAuxiliary;
        window_.title = native(title);
        delegate_ = [ProducerParameterDelegate new];
        delegate_->closeWindow = [this] { close(); };
        delegate_->resizeWindow = [this] { layout(); };
        window_.delegate = delegate_;
        root_ = [[ProducerParameterContentView alloc] initWithFrame:NSMakeRect(0, 0, placement.width, placement.height)];
        root_.appearance = [NSAppearance appearanceNamed:NSAppearanceNameAqua];
        window_.contentView = root_;
        window_.initialFirstResponder = root_;
        viewport_.attach(root_);
        content_ = static_cast<NSView*>(viewport_.documentView());

        rows_.reserve(items.size());
        for (auto& item : items) addRow(std::move(item));
        layout();
        [owner_.window addChildWindow:window_ ordered:NSWindowAbove];
        [window_ makeKeyAndOrderFront:nil];
        [window_ makeFirstResponder:root_];
        keyMonitor_ = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return key(event); }];
    }

    ~Impl() {
        if (keyMonitor_) [NSEvent removeMonitor:keyMonitor_];
        viewport_.stopTracking();
        popup_.close();
        surface_.detach();
        window_.delegate = nil;
        [window_.parentWindow removeChildWindow:window_];
        [window_ close];
        [delegate_ release];
        [window_ release];
        viewport_.attach(nullptr);
        [root_ release];
        root_ = nil;
    }

    bool isVisible() const { return window_.isVisible; }
    void raise() { [window_ makeKeyAndOrderFront:nil]; }
    bool snapshot(const char* path) const { return window_.isKeyWindow && snapshotClassicDialogView(root_, path); }

    void update(std::size_t index, Reading reading) {
        if (index >= rows_.size()) return;
        auto& row = rows_[index];
        const auto oldValue = row.value.value;
        const auto oldSelection = row.value.selection;
        row.value = std::move(reading);
        row.name.stringValue = native(row.value.title);
        row.unit.stringValue = native(row.value.unit);
        row.readout.stringValue = native(row.value.text);
        row.slider.accessibilityLabel = native(row.value.title);
        if (row.slider && !row.slider->dragging) row.slider->normalized = row.value.value;
        if (row.slider && oldValue != row.value.value)
            NSAccessibilityPostNotification(row.slider, NSAccessibilityValueChangedNotification);
        if (row.menu) {
            row.menu.title = native(row.value.title);
            if (oldSelection != row.value.selection)
                NSAccessibilityPostNotification(row.menu, NSAccessibilityValueChangedNotification);
        }
        if (row.item.kind == Kind::toggle) {
            row.buttons[0].title = native(row.value.title);
            row.buttons[0].state = row.value.selection == 1 ? NSControlStateValueOn : NSControlStateValueOff;
        } else if (row.item.kind == Kind::radio) {
            for (int i = 0; i < 2; ++i)
                row.buttons[static_cast<std::size_t>(i)].state = i == row.value.selection ? NSControlStateValueOn : NSControlStateValueOff;
        }
        redraw(row);
    }

private:
    void close() {
        viewport_.stopTracking();
        popup_.close();
        [window_.parentWindow removeChildWindow:window_];
        [window_ orderOut:nil];
        if (auto callback = closed_) callback();
    }

    void configure(ProducerClassicDialogButton* control, Row& row, const std::string& label,
                   std::function<void()> activate) {
        control.title = native(label);
        control.focusRingType = NSFocusRingTypeNone;
        control.target = control;
        control.action = @selector(invoke:);
        control->activate = std::move(activate);
        control->redraw = [this, &row] { redraw(row); };
        [row.group addSubview:control];
        [control release];
    }

    void addRow(Item item) {
        const auto index = rows_.size();
        rows_.push_back({std::move(item), {}});
        auto& row = rows_.back();
        row.group = [ProducerClassicDialogView new];
        [content_ addSubview:row.group];
        [row.group release];
        if (row.item.kind == Kind::group) {
            auto* group = [ProducerClassicExactButton new];
            group.buttonType = NSButtonTypePushOnPushOff;
            group.state = NSControlStateValueOn;
            configure(group, row, row.item.title, [this, &row] {
                row.expanded = !row.expanded;
                row.buttons[0].state = row.expanded ? NSControlStateValueOn : NSControlStateValueOff;
                layout();
            });
            row.buttons[0] = group;
            return;
        }
        row.name = addClassicDialogLabel(row.group, {}, row.item.title.c_str());
        row.unit = addClassicDialogLabel(row.group, {}, "");
        if (row.item.kind == Kind::slider) {
            row.readout = addClassicDialogLabel(row.group, {}, "");
            row.slider = [ProducerParameterSlider new];
            row.slider->interval = row.item.interval;
            row.slider->defaultValue = row.item.defaultValue;
            row.slider->startGesture = [this, index] { edit_(index, Change::begin, 0); };
            row.slider->endGesture = [this, index] { edit_(index, Change::end, 0); };
            row.slider->updateValue = [this, index](double value) { edit_(index, Change::value, value); };
            row.slider->redraw = [this, &row] { redraw(row); };
            [row.group addSubview:row.slider];
            [row.slider release];
        } else if (row.item.kind == Kind::toggle) {
            auto* check = [ProducerClassicDialogCheckBox new];
            check.buttonType = NSButtonTypeSwitch;
            configure(check, row, row.item.title, [this, index, &row] { edit_(index, Change::choice, row.value.selection == 0 ? 1 : 0); });
            row.buttons[0] = check;
        } else if (row.item.kind == Kind::radio) {
            for (int i = 0; i < 2; ++i) {
                auto* radio = [ProducerClassicDialogRadio new];
                radio.buttonType = NSButtonTypeRadio;
                configure(radio, row, row.item.choices[static_cast<std::size_t>(i)], [this, index, i] { edit_(index, Change::choice, i); });
                row.buttons[static_cast<std::size_t>(i)] = radio;
            }
        } else if (row.item.kind == Kind::menu) {
            row.menu = [ProducerClassicDialogChoice new];
            row.menu.buttonType = NSButtonTypeMomentaryPushIn;
            row.menu->openOnMouseDown = [this, index] { showMenu(index, true); };
            row.menu->selectedCaption = [&row] { return selectedCaption(row); };
            configure(row.menu, row, row.item.title, [this, index] { showMenu(index, false); });
        }
    }

    static std::string selectedCaption(const Row& row) {
        const auto i = row.value.selection;
        return i >= 0 && static_cast<std::size_t>(i) < row.item.choices.size()
            ? row.item.choices[static_cast<std::size_t>(i)] : std::string{};
    }

    void showMenu(std::size_t index, bool mouseDown) {
        auto& row = rows_[index];
        if (popup_.visible() || row.item.choices.empty()) return;
        const auto anchor = region([root_ convertRect:row.menu.frame fromView:row.group]);
        int width = static_cast<int>(anchor.width);
        std::vector<ClassicPopupItem> items;
        for (const auto& title : row.item.choices) {
            const auto height = classicDialogCaptionHeight(title);
            width = std::max(width, static_cast<int>(std::ceil(sequence::measureText(title, Font::caption, height))) + 4);
            items.push_back({static_cast<int>(items.size()) + 1, title, height, true});
        }
        ClassicPopupOptions options{anchor, 18, width, row.value.selection + 1, 0xff0066b8, "PRODUCER_COMBO_POPUP_SURFACE_FAILURE"};
        options.accessibilityLabel = row.value.title;
        options.openedOnMouseDown = mouseDown;
        [row.menu setChoiceExpanded:popup_.open(root_, options, std::move(items), [this, index](int id) {
            auto& item = rows_[index];
            [item.menu setChoiceExpanded:NO];
            if (id > 0) edit_(index, Change::choice, id - 1);
            redraw(item);
        })];
        redraw(row);
    }

    void layout() {
        if (!root_) return;
        const auto area = region(root_.bounds);
        int closedDepth = std::numeric_limits<int>::max();
        int total = 0;
        for (auto& row : rows_) {
            const auto depth = row.item.depth;
            if (depth <= closedDepth) closedDepth = std::numeric_limits<int>::max();
            row.group.hidden = depth > closedDepth;
            if (row.group.hidden) continue;
            const auto group = row.item.kind == Kind::group;
            total += group ? groupHeight : parameterHeight;
            if (group && !row.expanded) closedDepth = depth;
        }
        viewport_.setFrame(area, static_cast<float>(total));
        const auto width = viewport_.viewport().width;
        float top = 0;
        for (const auto& row : rows_) {
            if (row.group.hidden) continue;
            const auto left = 24 + static_cast<float>(row.item.depth * indent);
            const auto height = row.item.kind == Kind::group ? groupHeight : parameterHeight;
            const auto rowWidth = std::max(0.0f, width - left);
            row.group.frame = NSMakeRect(left, top, rowWidth, height);
            layoutRow(row, rowWidth, height);
            top += height;
        }
        surface_.attach(root_, area);
        surface_.invalidate(area);
    }

    static void layoutRow(const Row& row, float width, float height) {
        if (row.item.kind == Kind::group) {
            row.buttons[0].frame = row.group.bounds;
            return;
        }
        constexpr float nameWidth = 100, unitWidth = 50;
        row.name.frame = NSMakeRect(0, 0, std::min(width, nameWidth), height);
        row.unit.frame = NSMakeRect(std::max(0.0f, width - unitWidth + 3), 0, std::min(width, unitWidth - 3), height);
        const auto controlWidth = std::max(0.0f, width - nameWidth - unitWidth);
        if (row.slider) {
            const auto readoutWidth = std::min(controlWidth, 80.0f);
            row.slider.frame = NSMakeRect(nameWidth + 6, 10, std::max(0.0f, controlWidth - readoutWidth - 6), height - 20);
            row.readout.frame = NSMakeRect(nameWidth + controlWidth - readoutWidth, 10, readoutWidth, height - 20);
        } else if (row.item.kind == Kind::radio) {
            const auto buttonWidth = std::floor(std::clamp((controlWidth - 8) / 2, 0.0f, 80.0f));
            for (int i = 0; i < 2; ++i)
                row.buttons[static_cast<std::size_t>(i)].frame = NSMakeRect(nameWidth + 8 + i * buttonWidth, 8, buttonWidth, height - 16);
        } else {
            auto* control = row.menu ? static_cast<NSView*>(row.menu) : row.buttons[0];
            control.frame = NSMakeRect(nameWidth + 8, 10, std::max(0.0f, controlWidth - 8), height - 20);
        }
    }

    void redraw(const Row& row) {
        if (row.group && !row.group.hidden)
            surface_.invalidate(region([root_ convertRect:row.group.bounds fromView:row.group]));
    }

    NSEvent* key(NSEvent* event) {
        if (event.window != window_ || popup_.visible()) return event;
        const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift);
        if (modifiers == NSEventModifierFlagCommand && event.keyCode == 13) {
            close();
            return nil;
        }
        if (event.keyCode == 48 && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) {
            moveFocus(modifiers == NSEventModifierFlagShift);
            return nil;
        }
        if (modifiers) return event;
        for (std::size_t i = 0; i < rows_.size(); ++i) {
            auto& row = rows_[i];
            if (row.menu && window_.firstResponder == row.menu) {
                if (event.keyCode == 36 || event.keyCode == 49 || event.keyCode == 118) showMenu(i, false);
                else if (event.keyCode >= 123 && event.keyCode <= 126) {
                    const auto delta = event.keyCode == 124 || event.keyCode == 125 ? 1 : -1;
                    const auto target = row.value.selection + delta;
                    if (target >= 0 && static_cast<std::size_t>(target) < row.item.choices.size()) edit_(i, Change::choice, target);
                } else return event;
                return nil;
            }
            if (row.item.kind == Kind::radio && event.keyCode >= 123 && event.keyCode <= 126
                && (window_.firstResponder == row.buttons[0] || window_.firstResponder == row.buttons[1])) {
                const auto other = window_.firstResponder == row.buttons[0] ? 1 : 0;
                [window_ makeFirstResponder:row.buttons[static_cast<std::size_t>(other)]];
                edit_(i, Change::choice, other);
                return nil;
            }
        }
        return event;
    }

    void moveFocus(bool backwards) {
        std::vector<NSView*> controls;
        for (const auto& row : rows_) {
            if (row.group.hidden) continue;
            if (row.slider) controls.push_back(row.slider);
            if (row.menu) controls.push_back(row.menu);
            for (auto* button : row.buttons)
                if (button) controls.push_back(button);
        }
        if (controls.empty()) return;
        const auto current = std::ranges::find(controls, window_.firstResponder);
        const auto count = static_cast<int>(controls.size());
        const auto index = current == controls.end() ? (backwards ? 0 : count - 1)
                                                     : static_cast<int>(current - controls.begin());
        auto* next = controls[static_cast<std::size_t>((index + count + (backwards ? -1 : 1)) % count)];
        [window_ makeFirstResponder:next];
        [next scrollRectToVisible:next.bounds];
    }

    static ViewRect boundsFor(NSView* child, ViewRect area) {
        auto box = region(child.frame);
        box.x += area.x;
        box.y += area.y;
        return box;
    }

    void paint(Painter& painter) const {
        const auto bounds = region(root_.bounds);
        painter.fill(painter.dirty(), 0xffffffff);
        if (rows_.empty())
            painter.text({15, 15, bounds.width - 30, bounds.height - 30}, "No editable parameters", Font::caption,
                         14, 0xff000000, TextAlignment::centre);
        const auto clip = viewport_.viewport();
        painter.clip(clip, [&] {
            for (const auto& row : rows_) {
                if (row.group.hidden) continue;
                const auto area = region([root_ convertRect:row.group.bounds fromView:row.group]);
                if (ViewRect{area.x - 12, area.y, area.width + 12, area.height}.intersect(painter.dirty()).empty()) continue;
                paintRow(painter, row, area);
            }
        });
        viewport_.paintBar(painter);
    }

    void paintRow(Painter& painter, const Row& row, ViewRect area) const {
        const auto middle = area.y + std::floor(area.height / 2);
        painter.fill({area.x - 12, area.y, 1, area.height}, 0xffadadad);
        painter.fill({area.x - 12, middle, 12, 1}, 0xffadadad);
        if (row.item.kind == Kind::group) {
            painter.text({area.x + 16, area.y, area.width - 16, area.height}, row.item.title, Font::caption, 14,
                         0xff000000, TextAlignment::left, 1, true);
            painter.outline({area.x + 2, middle - 4, 9, 9}, 0xff909090);
            painter.fill({area.x + 4, middle, 5, 1}, 0xff202020);
            if (!row.expanded) painter.fill({area.x + 6, middle - 2, 1, 5}, 0xff202020);
            if (window_.firstResponder == row.buttons[0]) painter.outline(area, 0xff7979a0);
            return;
        }
        const auto text = [&](NSView* view, const std::string& caption, float height, TextAlignment align) {
            painter.text(boundsFor(view, area), caption, Font::caption, height, 0xff000000, align, 1, true);
        };
        text(row.name, row.value.title, 14, TextAlignment::right);
        text(row.unit, row.value.unit, 13, TextAlignment::left);
        if (row.slider) {
            const auto slider = boundsFor(row.slider, area);
            paintSlider(painter, slider, row.slider->normalized, window_.firstResponder == row.slider);
            painter.outline(boundsFor(row.readout, area), 0xff929da1);
            text(row.readout, row.value.text, 14, TextAlignment::centre);
        } else if (row.menu) {
            paintClassicCombo(painter, boundsFor(row.menu, area), {.caption = selectedCaption(row),
                .focused = window_.firstResponder == row.menu, .popupOpen = row.menu.accessibilityExpanded == YES});
        } else if (row.item.kind == Kind::toggle) {
            const auto* button = row.buttons[0];
            paintPropertyCheck(painter, boundsFor(row.buttons[0], area), {}, 11, true, row.value.selection == 1,
                               button->pressed, window_.firstResponder == button);
        } else if (row.item.kind == Kind::radio) {
            for (std::size_t i = 0; i < row.buttons.size(); ++i) {
                auto* button = row.buttons[i];
                paintClassicButton(painter, boundsFor(button, area), {row.item.choices[i], 12, true, false,
                    button->pressed || static_cast<int>(i) == row.value.selection, false, window_.firstResponder == button});
            }
        }
    }

    static void paintSlider(Painter& painter, ViewRect area, double value, bool focused) {
        if (area.width < 24) return;
        const auto centre = area.y + std::floor(area.height / 2);
        const auto start = area.x + 10;
        const auto travel = area.width - 20;
        const auto knob = std::round(start + static_cast<float>(value) * travel);
        painter.fill({start, centre, travel, 1}, 0xff909090);
        const ViewRect handle{knob - 3, centre - 7, 6, 14};
        painter.fill(handle, 0xffdddddd);
        painter.fill({handle.x, handle.y, handle.width, 1}, 0xffffffff);
        painter.fill({handle.x, handle.y, 1, handle.height}, 0xffffffff);
        painter.fill({handle.right() - 1, handle.y, 1, handle.height}, 0xff888888);
        painter.fill({handle.x, handle.bottom() - 1, handle.width, 1}, 0xff888888);
        if (focused) painter.outline(area, 0xff7979a0);
    }

    NSView* owner_;
    Edit edit_;
    std::function<void()> closed_;
    NSWindow* window_ = nil;
    ProducerParameterDelegate* delegate_ = nil;
    ProducerParameterContentView* root_ = nil;
    NSView* content_ = nil;
    id keyMonitor_ = nil;
    std::vector<Row> rows_;
    ClassicVerticalScrollArea viewport_;
    sequence::View surface_;
    ClassicChoicePopup popup_;
};

ViewRect NativePluginParameterWindow::initialSize(const std::vector<Item>& items) {
    int depth = 0;
    int height = 0;
    for (const auto& item : items) {
        depth = std::max(depth, item.depth);
        height += item.kind == Kind::group ? groupHeight : parameterHeight;
    }
    return {0, 0, static_cast<float>(428 + indent * depth), static_cast<float>(std::clamp(height, 125, 400))};
}

NativePluginParameterWindow::NativePluginParameterWindow(void* owner, ViewRect placement, std::string title,
    std::vector<Item> items, Edit edit, std::function<void()> closed)
    : impl_(std::make_unique<Impl>(static_cast<NSView*>(owner), placement, title, std::move(items),
                                   std::move(edit), std::move(closed))) {}
NativePluginParameterWindow::~NativePluginParameterWindow() = default;
bool NativePluginParameterWindow::isVisible() const { return impl_->isVisible(); }
void NativePluginParameterWindow::raise() { impl_->raise(); }
void NativePluginParameterWindow::update(std::size_t item, Reading reading) { impl_->update(item, std::move(reading)); }
bool NativePluginParameterWindow::snapshot(const char* path) const { return impl_->snapshot(path); }

}
