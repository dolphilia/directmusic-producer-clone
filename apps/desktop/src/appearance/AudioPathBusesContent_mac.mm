#include "AudioPathBusesContent.h"

#include "ClassicButtonPaint.h"
#include "ClassicChoicePopup.h"
#include "ClassicDialogControls_mac.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <utility>

namespace desktop {
namespace {
using sequence::Rect;
constexpr Rect bounds{0, 0, AudioPathBusesContent::width(), AudioPathBusesContent::height()};
constexpr Rect availableLabel{51, 56, 148, 22}, usedLabel{309, 56, 148, 22};
constexpr Rect availableFrame{51, 79, 148, 156}, usedFrame{309, 79, 148, 156};
constexpr auto availableTitle = "Buses available from synth";
constexpr auto usedTitle = "Buses in use";
enum ButtonIndex { accept, cancel, add, remove, reset };
constexpr std::array buttonFrames{Rect{193, 256, 43, 28}, Rect{252, 256, 61, 28},
    Rect{206, 99, 96, 24}, Rect{206, 130, 96, 24}, Rect{206, 211, 96, 24}};
constexpr std::array buttonLabels{"OK", "Cancel", "Add >>", "<< Remove", "Reset"};

NSRect nativeRect(Rect frame) { return NSMakeRect(frame.x, frame.y, frame.width, frame.height); }
NSString* nativeString(const char* text) { return [NSString stringWithUTF8String:text]; }

ClassicChoiceList::Style busListStyle(const char* title, std::string unavailableTooltip = {}) {
    return {title, 21, {.selection = 0xff000080, .inset = 5, .highlightDisabled = true,
        .disabledText = 0xff696969, .selectedDisabledText = 0xffffffff, .ellipsize = true},
        "PRODUCER_AUDIOPATH_BUS_LIST_SURFACE_FAILURE", "AudioPath bus list", "Bus list unavailable",
        std::move(unavailableTooltip)};
}

std::vector<ClassicPopupItem> availableItems() {
    std::vector<ClassicPopupItem> items;
    for (std::size_t i = 0; i < AudioPathBusesContent::availableNames.size(); ++i)
        items.push_back({static_cast<int>(i + 1), AudioPathBusesContent::availableNames[i], 13, i != 2 && i != 3});
    return items;
}
}

struct AudioPathBusesContent::Impl {
    Impl(State initial, Update edit, Finish callback)
        : update(std::move(edit)), finish(std::move(callback)),
          surface([this](auto& painter) { paint(painter); }, {"Add/Remove Buses unavailable", {}, false,
              "PRODUCER_AUDIOPATH_BUSES_SURFACE_FAILURE", "Add/Remove Buses"}),
          available(busListStyle(availableTitle, "This synth bus is unavailable on macOS"), [this](int) { refreshButtons(); }),
          used(busListStyle(usedTitle), [this](int) { refreshButtons(); }) {
        addLabel({10, 9, 487, 25}, "Add/Remove Buses");
        addLabel(availableLabel, "Buses available from synth:");
        addLabel(usedLabel, "Buses in use:");
        for (std::size_t i = 0; i < buttons.size(); ++i) {
            auto* button = [[ProducerClassicDialogButton new] autorelease];
            buttons[i] = button;
            button.frame = nativeRect(buttonFrames[i]);
            button.title = nativeString(buttonLabels[i]);
            button.buttonType = NSButtonTypeMomentaryPushIn;
            button.focusRingType = NSFocusRingTypeNone;
            button.target = button;
            button.action = @selector(invoke:);
            button->redraw = [this, i] { surface.invalidate(buttonFrames[i]); };
            [root addSubview:button];
        }
        buttons[accept]->activate = [this] { finish(value); };
        buttons[cancel]->activate = [this] { finish(std::nullopt); };
        buttons[add]->activate = [this] { updateState(update(Edit::add, available.selectedRow())); };
        buttons[remove]->activate = [this] { updateState(update(Edit::remove, used.selectedRow())); };
        buttons[reset]->activate = [this] { updateState(update(Edit::reset, -1)); };
        available.setItems(availableItems(), 0);
        updateState(std::move(initial));
    }

    ~Impl() {
        detach();
        [root release];
    }

    void addLabel(Rect frame, const char* text) {
        auto* label = [[[ProducerClassicDialogView alloc] initWithFrame:nativeRect(frame)] autorelease];
        [label setAccessibilityElement:YES];
        [label setAccessibilityRole:NSAccessibilityStaticTextRole];
        [label setAccessibilityEnabled:YES];
        [label setAccessibilityValue:nativeString(text)];
        [root addSubview:label];
    }

    bool attach(NSView* anchor) {
        auto* host = hostForClassicDialog(anchor);
        if (!host) return false;
        window = anchor.window;
        root.frame = [anchor convertRect:anchor.bounds toView:host];
        [host addSubview:root positioned:NSWindowAbove relativeTo:nil];
        surface.attach(root, bounds);
        if (!available.attach(root, availableFrame) || !used.attach(root, usedFrame)) return false;
        for (auto* button : buttons) [root addSubview:button positioned:NSWindowAbove relativeTo:nil];
        monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return keyDown(event); }];
        [window makeFirstResponder:buttons[accept].enabled ? buttons[accept] : buttons[cancel]];
        return true;
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        available.detach();
        used.detach();
        surface.detach();
        [root removeFromSuperview];
        window = nil;
    }

    void updateState(State updated) {
        std::vector<ClassicPopupItem> items;
        items.reserve(updated.names.size());
        for (std::size_t i = 0; i < updated.names.size(); ++i)
            items.push_back({static_cast<int>(i + 1), std::move(updated.names[i]), 13, true});
        value = std::move(updated.value);
        canAdd = updated.canAdd;
        canAccept = updated.canAccept;
        used.setItems(std::move(items), 0);
        refreshButtons();
    }

    void refreshButtons() {
        const auto row = available.selectedRow();
        buttons[add].enabled = row >= 0 && canAdd[static_cast<std::size_t>(row)];
        buttons[remove].enabled = used.selectedRow() >= 0;
        buttons[accept].enabled = canAccept;
        for (auto i : {add, remove, accept}) surface.invalidate(buttonFrames[i]);
    }

    void paint(sequence::Painter& painter) const {
        using sequence::Font;
        using sequence::TextAlignment;
        painter.fill(bounds, 0xff666666);
        painter.fill({1, 1, bounds.width - 2, bounds.height - 2}, 0xffededed);
        painter.text({10, 8, 487, 20}, "Add/Remove Buses", Font::captionBold, 16.5f, 0xff000000, TextAlignment::centre);
        const auto label = [&painter](Rect rect, const char* text) {
            painter.text({rect.x + 5, rect.y, rect.width - 10, rect.height}, text, Font::caption, 15, 0xff000000,
                TextAlignment::left, 0.65f);
        };
        label(availableLabel, "Buses available from synth:");
        label(usedLabel, "Buses in use:");
        for (std::size_t i = 0; i < buttons.size(); ++i) {
            auto* button = buttons[i];
            const bool listAction = i >= add;
            paintClassicButton(painter, buttonFrames[i], {buttonLabels[i], listAction ? 11.0f : 12.0f, button.enabled == YES,
                !listAction && button->hovered == YES, button->pressed == YES, false,
                listAction && window.firstResponder == button});
        }
    }

    void traverse(bool backwards) {
        const std::array<NSView*, 7> order{buttons[accept], buttons[cancel], static_cast<NSView*>(available.nativeView()),
            static_cast<NSView*>(used.nativeView()), buttons[add], buttons[remove], buttons[reset]};
        const auto current = std::ranges::find(order, window.firstResponder);
        auto index = current == order.end() ? (backwards ? 0 : static_cast<int>(order.size()) - 1)
                                           : static_cast<int>(current - order.begin());
        const auto count = static_cast<int>(order.size());
        for (int visited = 0; visited < count; ++visited) {
            index = (index + count + (backwards ? -1 : 1)) % count;
            auto* view = order[static_cast<std::size_t>(index)];
            if (view.acceptsFirstResponder && [window makeFirstResponder:view]) return;
        }
    }

    NSEvent* keyDown(NSEvent* event) {
        if (!window.keyWindow || (event.window && event.window != window)) return event;
        const auto mods = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagOption
            | NSEventModifierFlagControl | NSEventModifierFlagShift);
        if (event.keyCode == 48 && (mods == 0 || mods == NSEventModifierFlagShift)) {
            traverse(mods != 0);
            return nil;
        }
        auto* responder = window.firstResponder;
        if ((mods & ~NSEventModifierFlagShift) == 0) {
            if (responder == available.nativeView() && available.handleKey(event.keyCode)) return nil;
            if (responder == used.nativeView() && used.handleKey(event.keyCode)) return nil;
        }
        if (mods != 0) return event;
        if (event.keyCode == 53) {
            finish(std::nullopt);
            return nil;
        }
        const bool enter = event.keyCode == 36 || event.keyCode == 76;
        if (!enter && event.keyCode != 49) return event;
        if (const auto focused = std::ranges::find(buttons, responder); focused != buttons.end()) {
            [*focused invoke:nil];
            return nil;
        }
        if (enter) {
            if ((responder != available.nativeView() || available.selectedRow() < 0)
                && (responder != used.nativeView() || used.selectedRow() < 0)) [buttons[accept] invoke:nil];
            return nil;
        }
        return event;
    }

    Value value{};
    std::array<bool, availableNames.size()> canAdd{};
    bool canAccept = false;
    Update update;
    Finish finish;
    sequence::View surface;
    ClassicChoiceList available, used;
    NSView* root = [ProducerClassicDialogView new];
    std::array<ProducerClassicDialogButton*, buttonFrames.size()> buttons{};
    NSWindow* window = nil;
    id monitor = nil;
};

AudioPathBusesContent::AudioPathBusesContent(State state, Update update, Finish finish)
    : impl(std::make_unique<Impl>(std::move(state), std::move(update), std::move(finish))) {}
AudioPathBusesContent::~AudioPathBusesContent() = default;
bool AudioPathBusesContent::attach(void* parent) { return impl->attach(static_cast<NSView*>(parent)); }
void AudioPathBusesContent::detach() { impl->detach(); }
bool AudioPathBusesContent::snapshot(const char* path) const { return snapshotClassicDialogView(impl->root, path); }

}
