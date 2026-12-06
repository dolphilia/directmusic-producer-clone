#include "PatternPartChoiceWindow.h"

#include "../appearance/AppKitModalWindow.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicChoicePopup.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <array>
#include <utility>

namespace desktop {
namespace {
using sequence::Rect;
constexpr Rect captionFrame{9, 2, 208, 19};
constexpr std::array<Rect, 2> buttonFrames{{{229, 6, 88, 23}, {229, 36, 88, 23}}};
enum Button : std::size_t { accept, cancel };

const char* windowTitle(bool forDisplay) {
    return forDisplay ? "Select PartRef to display" : "Link To Existing Part";
}
}

struct PatternPartChoiceWindow::Impl {
    Impl(bool forDisplay, std::vector<std::string> captions)
        : display(forDisplay), bounds{0, 0, width, static_cast<float>(height(display))},
          listBounds{10, 21, display ? 200.0f : 209.0f, display ? 89.0f : 113.0f},
          list({.label = display ? "Existing Part References" : "Existing Pattern Parts", .rowHeight = 13,
              .row = {.selection = 0xff0067b8, .inset = 3, .ellipsize = true},
              .failureVariable = "PRODUCER_PATTERN_PART_LIST_SURFACE_FAILURE", .surfaceName = "Pattern part choices",
              .unavailableStatus = "Pattern parts unavailable", .viewportColour = 0xffffffff, .framed = true,
              .onDoubleClick = [this](int row) { modal.finish(row + 1); }},
              [this](int) { update(); }),
          surface([this](auto& painter) { paint(painter); },
              {.unavailableMessage = "Unavailable", .failureVariable = "PRODUCER_PATTERN_PART_CHOICE_FORM_SURFACE_FAILURE",
               .surfaceName = "Pattern part chooser form", .unavailableOrigin = sequence::Point{229, 67}, .stackBelowSubviews = true}) {
        addClassicDialogLabel(root, captionFrame, caption());
        const std::array titles{@"OK", @"Cancel"};
        for (std::size_t index = 0; index < buttons.size(); ++index) {
            const auto rect = buttonFrames[index];
            auto* button = [ProducerClassicExactButton new];
            button.frame = NSMakeRect(rect.x, rect.y, rect.width, rect.height);
            button.title = titles[index];
            button.buttonType = NSButtonTypeMomentaryPushIn;
            button.focusRingType = NSFocusRingTypeNone;
            button.target = button;
            button.action = @selector(invoke:);
            button->activate = [this, index] { complete(index); };
            button->redraw = [this] { surface.invalidate(bounds); };
            [root addSubview:button];
            buttons[index] = button;
            [button release];
        }
        std::vector<ClassicPopupItem> rows;
        rows.reserve(captions.size());
        for (auto& text : captions) rows.push_back({static_cast<int>(rows.size()) + 1, std::move(text), 11, true});
        list.setItems(std::move(rows), display ? -1 : 0);
        update();
    }

    ~Impl() {
        modal.close();
        [root release];
    }

    const char* caption() const { return display ? "Select an existing Part Reference" : "Select existing part"; }

    void update() {
        buttons[accept].enabled = display || list.selectedRow() >= 0;
        surface.invalidate(bounds);
    }

    void complete(std::size_t index) {
        if (index == cancel) modal.finish(0);
        else if (buttons[accept].enabled) modal.finish(list.selectedRow() + 1);
    }

    bool attach(NSView* anchor) {
        if (!anchor.window) return false;
        root.frame = anchor.bounds;
        [anchor addSubview:root];
        surface.attach(root, bounds);
        if (!list.attach(root, listBounds)) return false;
        [root.window makeFirstResponder:display ? buttons[accept] : static_cast<NSView*>(list.nativeView())];
        keyMonitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return key(event); }];
        return true;
    }

    void detach() {
        if (keyMonitor) [NSEvent removeMonitor:std::exchange(keyMonitor, nil)];
        list.detach();
        surface.detach();
        [root removeFromSuperview];
    }

    void moveFocus(bool backwards) {
        const std::array<NSView*, 3> targets{static_cast<NSView*>(list.nativeView()), buttons[accept], buttons[cancel]};
        const auto first = std::ranges::find(targets, root.window.firstResponder) - targets.begin();
        const auto n = static_cast<int>(targets.size());
        const auto step = backwards ? -1 : 1;
        for (int i = 1; i <= n; ++i)
            if ([root.window makeFirstResponder:targets[static_cast<std::size_t>((first + n + i * step) % n)]]) return;
    }

    NSEvent* key(NSEvent* event) {
        if (event.window != root.window) return event;
        const auto focused = root.window.firstResponder;
        switch (event.keyCode) {
            case 53: modal.finish(0); return nil;
            case 36: case 76: complete(focused == buttons[cancel] ? cancel : accept); return nil;
            case 48: moveFocus((event.modifierFlags & NSEventModifierFlagShift) != 0); return nil;
            default: return focused == static_cast<NSView*>(list.nativeView()) && list.handleKey(event.keyCode) ? nil : event;
        }
    }

    void paint(sequence::Painter& painter) const {
        const auto focused = root.window.firstResponder;
        painter.fill(bounds, 0xffedebe7);
        painter.text(captionFrame, caption(), sequence::Font::caption, 11, 0xff000000);
        for (std::size_t index = 0; index < buttons.size(); ++index) {
            const auto* button = buttons[index];
            paintClassicButton(painter, buttonFrames[index], {button.title.UTF8String, 11, button.enabled != NO, false,
                button->pressed != NO, index == cancel ? focused == button : focused != buttons[cancel], focused == button});
        }
    }

    const bool display;
    const Rect bounds, listBounds;
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    std::array<ProducerClassicDialogButton*, 2> buttons{};
    ClassicChoiceList list;
    id keyMonitor = nil;
    sequence::View surface;
    AppKitModalWindow modal;
};

PatternPartChoiceWindow::PatternPartChoiceWindow(bool forDisplay, std::vector<std::string> captions)
    : impl_(std::make_unique<Impl>(forDisplay, std::move(captions))) {}
PatternPartChoiceWindow::~PatternPartChoiceWindow() = default;

bool PatternPartChoiceWindow::show(void* owner, Rect screenContentBounds, std::function<void(int)> closed) {
    auto* content = impl_.get();
    return content->modal.show(owner, windowTitle(content->display), width, height(content->display),
        [content](void* view) { return content->attach(static_cast<NSView*>(view)); }, [content] { content->detach(); },
        std::move(closed), AppKitModalCaption::system, screenContentBounds, true);
}

bool PatternPartChoiceWindow::snapshot(const char* path) const {
    return visible() && snapshotClassicDialogView(impl_->root, path);
}

bool PatternPartChoiceWindow::visible() const { return impl_->modal.visible(); }

}
