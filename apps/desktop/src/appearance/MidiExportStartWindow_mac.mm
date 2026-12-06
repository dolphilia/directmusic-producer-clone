#include "MidiExportStartWindow.h"

#include "AppKitModalWindow.h"
#include "ClassicButtonPaint.h"
#include "ClassicDialogControls_mac.h"
#include "PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <array>
#include <utility>

@interface ProducerMidiStartChoice : ProducerClassicExactButton
@end

@implementation ProducerMidiStartChoice
- (NSString*)accessibilityRole { return NSAccessibilityRadioButtonRole; }
- (id)accessibilityValue { return @(self.state == NSControlStateValueOn); }
@end

namespace desktop {
namespace {
using sequence::Rect;
constexpr auto title = "Set MIDI Export Start Time";
constexpr Rect bounds{0, 0, 312, 71};
constexpr std::array frames{Rect{18, 11, 182, 21}, Rect{18, 32, 182, 21},
                            Rect{216, 9, 88, 21}, Rect{216, 37, 88, 21}};
constexpr std::size_t leadIn = 0, barOne = 1, confirm = 2, cancel = 3;
}

struct MidiExportStartWindow::Impl {
    explicit Impl(bool includeLeadIn)
        : selected(includeLeadIn ? leadIn : barOne),
          surface([this](auto& painter) { paint(painter); },
              {.unavailableMessage = "MIDI export start unavailable",
               .failureVariable = "PRODUCER_MIDI_EXPORT_START_SURFACE_FAILURE",
               .surfaceName = "MIDI export start form", .stackBelowSubviews = true}) {
        const std::array labels{@"Save lead-in measure", @"Start at bar 1", @"OK", @"Cancel"};
        for (std::size_t i = 0; i < buttons.size(); ++i) {
            ProducerClassicExactButton* button = i < confirm ? [ProducerMidiStartChoice new] : [ProducerClassicExactButton new];
            const auto frame = frames[i];
            button.frame = NSMakeRect(frame.x, frame.y, frame.width, frame.height);
            button.title = labels[i];
            button.focusRingType = NSFocusRingTypeNone;
            button.buttonType = NSButtonTypeMomentaryPushIn;
            button.target = button;
            button.action = @selector(invoke:);
            button->activate = [this, i] { activate(i); };
            button->redraw = [this] { surface.invalidate(bounds); };
            [root addSubview:button];
            buttons[i] = button;
            [button release];
        }
        select(selected);
    }

    ~Impl() { window.close(); [root release]; }

    bool attach(NSView* owner) {
        root.frame = owner.bounds;
        [owner addSubview:root];
        surface.attach(root, bounds);
        monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return key(event); }];
        focus(confirm);
        return true;
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        surface.detach();
        [root removeFromSuperview];
    }

    void select(std::size_t index) {
        selected = index;
        for (const auto choice : {leadIn, barOne}) {
            auto* button = buttons[choice];
            const auto state = index == choice ? NSControlStateValueOn : NSControlStateValueOff;
            if (button.state != state) {
                button.state = state;
                if (button.window) NSAccessibilityPostNotification(button, NSAccessibilityValueChangedNotification);
            }
        }
        surface.invalidate(bounds);
    }

    void focus(std::size_t index) { [root.window makeFirstResponder:buttons[index]]; }

    void activate(std::size_t index) {
        if (index < confirm) select(index);
        else window.finish(index == confirm ? 1 : 0);
    }

    NSEvent* key(NSEvent* event) {
        if (event.window != root.window) return event;
        const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift);
        const auto current = root.window.firstResponder;
        const auto found = std::find(buttons.begin(), buttons.end(), current);
        const auto index = found == buttons.end() ? confirm : static_cast<std::size_t>(found - buttons.begin());
        if (event.keyCode == 48 && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) {
            const auto step = modifiers == 0 ? 1 : buttons.size() - 1;
            focus((index + step) % buttons.size());
        } else if (modifiers != 0) return event;
        else if (event.keyCode == 53) window.finish(0);
        else if (event.keyCode == 36 || event.keyCode == 76) activate(index == cancel ? cancel : confirm);
        else if (event.keyCode == 49) activate(index);
        else if (index < confirm && event.keyCode >= 123 && event.keyCode <= 126) {
            const auto other = index == leadIn ? barOne : leadIn;
            select(other);
            focus(other);
        } else return event;
        return nil;
    }

    void paint(sequence::Painter& painter) const {
        painter.fill(bounds, 0xffefefef);
        const auto current = root.window.firstResponder;
        for (const auto index : {leadIn, barOne}) {
            auto* radio = buttons[index];
            paintPropertyRadioButton(painter, frames[index], radio.title.UTF8String, 11,
                true, selected == index, radio->pressed != NO, current == radio);
        }
        for (const auto index : {confirm, cancel}) {
            auto* button = buttons[index];
            paintClassicButton(painter, frames[index], {button.title.UTF8String, 11, true, false,
                button->pressed != NO, index == cancel ? current == button : current != buttons[cancel], current == button});
        }
    }

    std::size_t selected;
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    std::array<ProducerClassicExactButton*, 4> buttons{};
    id monitor = nil;
    sequence::View surface;
    AppKitModalWindow window;
};

MidiExportStartWindow::MidiExportStartWindow(bool leadIn) : impl_(std::make_unique<Impl>(leadIn)) {}
MidiExportStartWindow::~MidiExportStartWindow() = default;

bool MidiExportStartWindow::show(void* owner, std::function<void(std::optional<bool>)> closed) {
    auto* content = impl_.get();
    return content->window.show(owner, title, static_cast<int>(bounds.width), static_cast<int>(bounds.height),
        [content](void* anchor) { return content->attach(static_cast<NSView*>(anchor)); },
        [content] { content->detach(); },
        [content, closed = std::move(closed)](int result) {
            if (closed) closed(result == 1 ? std::optional{content->selected == leadIn} : std::nullopt);
        }, AppKitModalCaption::system);
}

bool MidiExportStartWindow::active() const { return impl_->window.active(); }

}
