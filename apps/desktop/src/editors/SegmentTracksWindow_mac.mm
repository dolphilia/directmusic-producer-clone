#include "SegmentTracksWindow.h"

#include "../appearance/AppKitModalWindow.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <array>
#include <utility>

namespace desktop {
namespace {
using sequence::Rect;
constexpr Rect bounds{0, 0, 310, 266};
constexpr Rect listFrame{13, 9, 175, 246};
constexpr Rect buttonColumn{208, 9, 88, 48};
constexpr std::array buttonFrames{Rect{208, 9, 88, 21}, Rect{208, 36, 88, 21}};
constexpr std::size_t accept = 0, cancel = 1;
}

struct SegmentTracksWindow::Impl {
    Impl(std::string title, std::string listLabel, std::string cancelLabel, std::vector<ClassicPopupItem> tracks)
        : title(std::move(title)), tracks(std::move(tracks)),
          list({.label = std::move(listLabel), .rowHeight = 12, .row = {},
                .failureVariable = "PRODUCER_TRACK_CHOICES_SURFACE_FAILURE", .surfaceName = "Segment track choices",
                .unavailableStatus = "Track choices unavailable", .multipleSelection = true, .framed = true,
                .reversibleKeyboardRange = true},
               [this](int) { updateButtons(); }),
          surface([this](auto& painter) { paint(painter); },
              {.surfaceName = "Segment track choices form", .stackBelowSubviews = true}) {
        const std::array captions{"OK", cancelLabel.c_str()};
        for (std::size_t index = 0; index < buttons.size(); ++index) {
            auto* button = [ProducerClassicExactButton new];
            const auto frame = buttonFrames[index];
            button.frame = NSMakeRect(frame.x, frame.y, frame.width, frame.height);
            button.title = [NSString stringWithUTF8String:captions[index]];
            button.buttonType = NSButtonTypeMomentaryPushIn;
            button.focusRingType = NSFocusRingTypeNone;
            button.target = button;
            button.action = @selector(invoke:);
            button->redraw = [this] { surface.invalidate(buttonColumn); };
            button->activate = [this, index] { window.finish(index == accept ? 1 : 0); };
            [root addSubview:button];
            buttons[index] = button;
            [button release];
        }
        const auto initial = std::ranges::find(this->tracks, true, &ClassicPopupItem::enabled) - this->tracks.begin();
        list.setItems(this->tracks, static_cast<int>(initial));
        updateButtons();
    }

    ~Impl() {
        window.close();
        [root release];
    }

    bool attach(NSView* owner) {
        root.frame = owner.bounds;
        [owner addSubview:root];
        surface.attach(root, bounds);
        if (!list.attach(root, listFrame)) return false;
        [root.window makeFirstResponder:static_cast<NSView*>(list.nativeView())];
        monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return key(event); }];
        return true;
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        list.detach();
        surface.detach();
        [root removeFromSuperview];
    }

    std::vector<int> selection() const {
        auto rows = list.selectedRows();
        std::erase_if(rows, [this](auto row) { return !tracks[static_cast<std::size_t>(row)].enabled; });
        return rows;
    }

    void updateButtons() {
        buttons[accept].enabled = !selection().empty();
        surface.invalidate(buttonFrames[accept]);
    }

    void moveFocus(bool backwards) {
        auto* rows = static_cast<NSView*>(list.nativeView());
        const std::array<NSView*, 3> order{rows, buttons[accept], buttons[cancel]};
        const auto current = std::ranges::find(order, root.window.firstResponder) - order.begin();
        const int direction = backwards ? -1 : 1;
        for (int step = 1; step <= 3; ++step) {
            auto* target = order[static_cast<std::size_t>((current + 3 + direction * step) % 3)];
            if ([root.window makeFirstResponder:target]) return;
        }
    }

    NSEvent* key(NSEvent* event) {
        if (event.window != root.window) return event;
        const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift);
        const auto current = root.window.firstResponder;
        if (event.keyCode == 48 && (modifiers == 0 || modifiers == NSEventModifierFlagShift))
            moveFocus(modifiers == NSEventModifierFlagShift);
        else if (modifiers == NSEventModifierFlagCommand && event.keyCode == 13)
            window.finish(0);
        else if (modifiers != 0) return event;
        else if (event.keyCode == 53) window.finish(0);
        else if (event.keyCode == 36 || event.keyCode == 76 || (event.keyCode == 49 && current != list.nativeView()))
            [buttons[current == buttons[cancel] ? cancel : accept] invoke:nil];
        else return event;
        return nil;
    }

    void paint(sequence::Painter& painter) const {
        painter.fill(bounds, 0xffefefef);
        const auto focus = root.window.firstResponder;
        for (const auto index : {accept, cancel}) {
            auto* button = buttons[index];
            paintClassicButton(painter, buttonFrames[index], {button.title.UTF8String, 11, button.enabled != NO,
                false, button->pressed != NO, index == cancel ? focus == button : focus != buttons[cancel], focus == button});
        }
    }

    const std::string title;
    const std::vector<ClassicPopupItem> tracks;
    ClassicChoiceList list;
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    std::array<ProducerClassicExactButton*, 2> buttons{};
    id monitor = nil;
    sequence::View surface;
    AppKitModalWindow window;
};

SegmentTracksWindow::SegmentTracksWindow(std::string title, std::string listLabel, std::string cancelLabel,
    std::vector<ClassicPopupItem> trackTypes)
    : impl_(std::make_unique<Impl>(std::move(title), std::move(listLabel), std::move(cancelLabel), std::move(trackTypes))) {}
SegmentTracksWindow::~SegmentTracksWindow() = default;

bool SegmentTracksWindow::show(void* owner, Finish finished) {
    auto* content = impl_.get();
    return content->window.show(owner, content->title.c_str(), static_cast<int>(bounds.width), static_cast<int>(bounds.height),
        [content](void* anchor) { return content->attach(static_cast<NSView*>(anchor)); },
        [content] { content->detach(); },
        [content, finished = std::move(finished)](int result) {
            finished(result == 1 ? std::optional(content->selection()) : std::nullopt);
        }, AppKitModalCaption::system);
}

bool SegmentTracksWindow::active() const { return impl_->window.active(); }
bool SegmentTracksWindow::snapshot(const char* path) const {
    return impl_->window.visible() && snapshotClassicDialogView(impl_->root, path);
}

}
