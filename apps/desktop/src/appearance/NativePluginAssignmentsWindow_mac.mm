#include "NativePluginAssignmentsWindow.h"

#include "ClassicButtonPaint.h"
#include "ClassicChoicePopup.h"
#include "ClassicComboPaint.h"
#include "ClassicDialogControls_mac.h"
#include "PropertyFrame.h"
#include "PropertyNumberInput.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <utility>

@interface ProducerPluginAssignmentsDelegate : NSObject <NSWindowDelegate> {
@public
    std::function<void()> requestClose;
}
@end

@implementation ProducerPluginAssignmentsDelegate
- (BOOL)windowShouldClose:(NSWindow*)window {
    (void)window;
    if (auto close = requestClose) close();
    return NO;
}
@end

namespace desktop {
namespace {
using sequence::Rect;
constexpr Rect bounds{0, 0, NativePluginAssignmentsWindow::width, NativePluginAssignmentsWindow::height};
constexpr Rect assignments{12, 12, 576, 157};
constexpr Rect channelCaption{12, 181, 88, 18}, pluginCaption{100, 181, 488, 18};
constexpr Rect channelBounds{12, 199, 72, 24}, pluginBounds{100, 199, 396, 24};
constexpr Rect statusBounds{12, 295, 576, 47};
constexpr std::array buttonBounds{Rect{504, 199, 84, 24}, Rect{12, 233, 104, 25}, Rect{124, 233, 104, 25},
    Rect{236, 233, 104, 25}, Rect{348, 233, 112, 25}, Rect{468, 233, 120, 25},
    Rect{12, 264, 104, 25}, Rect{124, 264, 128, 25}, Rect{260, 264, 150, 25}, Rect{418, 264, 170, 25}};
constexpr std::array buttonTitles{"Scan", "Assign", "Remove", "Open Editor", "Assign 16 ch", "Edit Routes…",
    "Load Multi…", "Save Multi As…", "GM Sound Names…", "HALion Automation…"};
constexpr auto emptyInstrument = "Select an installed AU or VST3 instrument";
enum Action { scan, assign, remove, edit, share, routes, loadMulti, saveMulti, editGmSounds, editAutomation };

NSRect cocoa(Rect area) { return NSMakeRect(area.x, area.y, area.width, area.height); }
}

struct NativePluginAssignmentsWindow::Impl {
    Impl(NSView* owner, Rect placement, Actions actions)
        : owner_(owner), actions_(std::move(actions)),
          surface_([this](auto& painter) { paint(painter); },
              {.unavailableMessage = "Plug-in assignments unavailable",
               .failureVariable = "PRODUCER_PLUGIN_ASSIGNMENT_SURFACE_FAILURE",
               .surfaceName = "Plug-in assignments", .stackBelowSubviews = true}),
          list_({.label = "PChannel assignments", .rowHeight = 22,
                 .row = {.selection = 0xff0a246a, .inset = 8, .ellipsize = true},
                 .failureVariable = "PRODUCER_PLUGIN_ASSIGNMENT_SURFACE_FAILURE", .surfaceName = "Plug-in assignment rows",
                 .unavailableStatus = "Plug-in assignments unavailable",
                 .viewportColour = 0xffffffff,
                 .singleSelectionKeyboard = true, .classicScrollbar = true},
                [this](int) { updateChannelFromSelection(); }),
          channel_("PChannel", 10, channelActions(), "0123456789", 12, {2, 0}) {
        if (!owner_ || !owner_.window || placement.empty()) return;
        const auto screenTop = NSMaxY(NSScreen.screens.firstObject.frame);
        window_ = [[NSWindow alloc] initWithContentRect:NSMakeRect(placement.x, screenTop - placement.bottom(),
            bounds.width, bounds.height) styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable
            backing:NSBackingStoreBuffered defer:NO];
        window_.releasedWhenClosed = NO;
        window_.restorable = NO;
        window_.excludedFromWindowsMenu = YES;
        window_.hasShadow = YES;
        window_.colorSpace = NSColorSpace.sRGBColorSpace;
        window_.collectionBehavior = NSWindowCollectionBehaviorFullScreenAuxiliary;
        window_.tabbingMode = NSWindowTabbingModeDisallowed;
        window_.title = @"Plug-in Instruments";
        delegate_ = [ProducerPluginAssignmentsDelegate new];
        delegate_->requestClose = [this] { hide(); };
        window_.delegate = delegate_;

        root_ = [[ProducerClassicDialogView alloc] initWithFrame:cocoa(bounds)];
        root_.appearance = [NSAppearance appearanceNamed:NSAppearanceNameAqua];
        window_.contentView = root_;
        auto* anchor = [[ProducerClassicDialogView alloc] initWithFrame:cocoa(bounds)];
        [root_ addSubview:anchor];
        [anchor release];
        addClassicDialogLabel(root_, channelCaption, "PChannel");
        addClassicDialogLabel(root_, pluginCaption, "Instrument");
        statusLabel_ = addClassicDialogLabel(root_, statusBounds, "");
        list_.attach(root_, assignments);
        channel_.attach(anchor, {channelBounds.x + 1, channelBounds.y + 1, channelBounds.width - 2, channelBounds.height - 2});
        channel_.update(channelNumber_, true, false);
        instrument_ = [ProducerClassicDialogChoice new];
        configure(instrument_, pluginBounds, "Instrument", [this] { openPlugins(false); });
        instrument_->openOnMouseDown = [this] { openPlugins(true); };
        instrument_->selectedCaption = [this] { return caption(); };
        for (std::size_t i = 0; i < buttons_.size(); ++i) {
            buttons_[i] = [ProducerClassicExactButton new];
            configure(buttons_[i], buttonBounds[i], buttonTitles[i], [this, i] { perform(static_cast<Action>(i)); });
        }
        surface_.attach(root_, bounds);
        keyMonitor_ = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return key(event); }];
    }

    ~Impl() {
        if (keyMonitor_) [NSEvent removeMonitor:keyMonitor_];
        popup_.close();
        channel_.detach();
        list_.detach();
        surface_.detach();
        window_.delegate = nil;
        [window_.parentWindow removeChildWindow:window_];
        [window_ close];
        [delegate_ release];
        [window_ release];
        [root_ release];
    }

    bool isVisible() const { return window_.isVisible; }
    void* nativeView() const { return root_; }

    void show() {
        if (!window_) return;
        const auto visible = isVisible();
        if (!visible) {
            [window_ orderFront:nil];
            [owner_.window addChildWindow:window_ ordered:NSWindowAbove];
        }
        [window_ makeKeyAndOrderFront:nil];
        if (!visible) [window_ makeFirstResponder:static_cast<NSView*>(list_.nativeView())];
    }

    void hide() {
        if (!isVisible()) return;
        popup_.close();
        [instrument_ setChoiceExpanded:NO];
        [window_.parentWindow removeChildWindow:window_];
        [window_ orderOut:nil];
    }

    void focusEditorButton() {
        if (isVisible()) {
            show();
            if (buttons_[edit].enabled) [window_ makeFirstResponder:buttons_[edit]];
        }
    }

    void setPlugins(std::vector<Choice> values) {
        if (!window_) return;
        popup_.close();
        [instrument_ setChoiceExpanded:NO];
        plugins_ = std::move(values);
        plugin_ = -1;
        refreshButtons();
        surface_.invalidate(pluginBounds);
    }

    void update(std::vector<Row> values, bool busy, bool editable, std::string status) {
        if (!window_) return;
        const auto previous = selectedChannel();
        rows_ = std::move(values);
        std::vector<ClassicPopupItem> items;
        int chosen = -1;
        for (const auto& row : rows_) {
            if (row.channel == previous) chosen = static_cast<int>(items.size());
            items.push_back({0, row.caption, 13, true});
        }
        list_.setItems(std::move(items), chosen);
        busy_ = busy;
        editable_ = editable;
        refreshButtons();
        status_ = std::move(status);
        statusLabel_.stringValue = [NSString stringWithUTF8String:status_.c_str()];
        surface_.invalidate(bounds);
    }

    bool snapshot(const char* path) const { return isVisible() && snapshotClassicDialogView(root_, path); }

private:
    void configure(ProducerClassicDialogButton* button, Rect area, const char* label, std::function<void()> activate) {
        button.frame = cocoa(area);
        button.title = [NSString stringWithUTF8String:label];
        button.buttonType = NSButtonTypeMomentaryPushIn;
        button.focusRingType = NSFocusRingTypeNone;
        button.target = button;
        button.action = @selector(invoke:);
        button->activate = std::move(activate);
        button->redraw = [this, area] { surface_.invalidate(area); };
        [root_ addSubview:button];
        [button release];
    }

    std::optional<std::uint32_t> selectedChannel() const {
        const auto row = list_.selectedRow();
        if (row < 0 || static_cast<std::size_t>(row) >= rows_.size()) return std::nullopt;
        return rows_[static_cast<std::size_t>(row)].channel;
    }

    void updateChannelFromSelection() {
        refreshButtons();
        surface_.invalidate(bounds);
        if (const auto selected = selectedChannel()) {
            const auto value = std::to_string(std::uint64_t{*selected} + 1);
            if (channelNumber_ == value) return;
            channelNumber_ = value;
            channel_.update(channelNumber_, true, false);
        }
    }

    void refreshButtons() {
        const auto editable = !busy_ && editable_;
        const auto selected = selectedChannel();
        const auto* row = selected ? &rows_[static_cast<std::size_t>(list_.selectedRow())] : nullptr;
        buttons_[scan].enabled = editable;
        buttons_[assign].enabled = editable && plugin_ >= 0;
        buttons_[remove].enabled = editable && row && !row->defaultSynthesizer;
        buttons_[edit].enabled = !busy_ && selected.has_value();
        buttons_[share].enabled = editable && plugin_ >= 0 && plugins_[static_cast<std::size_t>(plugin_)].canShare;
        buttons_[routes].enabled = editable && row && row->shared && !row->defaultSynthesizer;
        for (const auto action : {loadMulti, saveMulti}) buttons_[action].enabled = editable && row && row->shared;
        buttons_[editGmSounds].enabled = editable && row && row->sonicGmSounds;
        buttons_[editAutomation].enabled = editable && row && row->namedAutomation;
    }

    PropertyNumberInput::Actions channelActions() {
        PropertyNumberInput::Actions actions;
        actions.submit = [this](std::string value, int) {
            channelNumber_ = std::move(value);
            channel_.update(channelNumber_, true, true);
        };
        actions.tab = [this](bool backwards) {
            [window_ makeFirstResponder:backwards ? static_cast<NSView*>(list_.nativeView()) : instrument_];
        };
        return actions;
    }

    void perform(Action action) {
        switch (action) {
            case scan:
                if (actions_.scan) actions_.scan();
                break;
            case assign: case share: {
                if (!actions_.assign) break;
                if (channel_.focused()) channel_.commit();
                std::int64_t value = 0;
                std::from_chars(channelNumber_.data(), channelNumber_.data() + channelNumber_.size(), value);
                actions_.assign(value, plugin_, action == share);
                break;
            }
            case remove:
                if (const auto selected = selectedChannel(); selected && actions_.remove) actions_.remove(*selected);
                break;
            case edit:
                if (const auto selected = selectedChannel(); selected && actions_.edit) actions_.edit(*selected);
                break;
            case routes:
                if (const auto selected = selectedChannel(); selected && actions_.routes) actions_.routes(*selected);
                break;
            case loadMulti:
                if (const auto selected = selectedChannel(); selected && actions_.loadMulti) actions_.loadMulti(*selected);
                break;
            case saveMulti:
                if (const auto selected = selectedChannel(); selected && actions_.saveMulti) actions_.saveMulti(*selected);
                break;
            case editGmSounds:
                if (const auto selected = selectedChannel(); selected && actions_.editGmSounds) actions_.editGmSounds(*selected);
                break;
            case editAutomation:
                if (const auto selected = selectedChannel(); selected && actions_.editAutomation) actions_.editAutomation(*selected);
                break;
        }
    }

    std::string caption() const { return plugin_ < 0 ? emptyInstrument : plugins_[static_cast<std::size_t>(plugin_)].caption; }

    void choose(int index) {
        if (index < 0 || static_cast<std::size_t>(index) >= plugins_.size() || plugin_ == index) return;
        plugin_ = index;
        refreshButtons();
        surface_.invalidate(bounds);
        NSAccessibilityPostNotification(instrument_, NSAccessibilityValueChangedNotification);
    }

    void openPlugins(bool mouseDown) {
        if (plugins_.empty() || popup_.visible()) return;
        int width = static_cast<int>(pluginBounds.width);
        std::vector<ClassicPopupItem> items;
        for (const auto& plugin : plugins_) {
            width = std::max(width, static_cast<int>(std::ceil(sequence::measureText(plugin.caption, sequence::Font::caption, 11))) + 4);
            items.push_back({static_cast<int>(items.size() + 1), plugin.caption, 11, true});
        }
        ClassicPopupOptions options{pluginBounds, 11, width, plugin_ + 1, 0xff0066b8, "PRODUCER_COMBO_POPUP_SURFACE_FAILURE"};
        options.accessibilityLabel = "Instrument";
        options.openedOnMouseDown = mouseDown;
        [instrument_ setChoiceExpanded:popup_.open(root_, options, std::move(items), [this](int id) {
            [instrument_ setChoiceExpanded:NO];
            if (id > 0) choose(id - 1);
            surface_.invalidate(pluginBounds);
        })];
        surface_.invalidate(pluginBounds);
    }

    void moveFocus(bool backwards) {
        auto* list = static_cast<NSView*>(list_.nativeView());
        const std::array<NSView*, 11> order{list, instrument_, buttons_[scan], buttons_[assign], buttons_[remove], buttons_[edit],
            buttons_[share], buttons_[routes], buttons_[loadMulti], buttons_[saveMulti], buttons_[editGmSounds]};
        const auto count = static_cast<int>(order.size());
        const auto current = std::ranges::find(order, window_.firstResponder);
        const auto position = current == order.end() ? (backwards ? 0 : count - 1) : static_cast<int>(current - order.begin());
        if ((current == order.begin() && !backwards) || (current == order.begin() + 1 && backwards)) {
            channel_.focus();
            return;
        }
        for (int step = 1; step <= count; ++step) {
            auto* next = order[static_cast<std::size_t>((position + count + (backwards ? -step : step)) % count)];
            if ([window_ makeFirstResponder:next]) return;
        }
    }

    NSEvent* key(NSEvent* event) {
        if (event.window != window_ || popup_.visible()) return event;
        const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift);
        if (modifiers == NSEventModifierFlagCommand && event.keyCode == 13) {
            hide();
        } else if (channel_.focused()) {
            return event;
        } else if (event.keyCode == 48 && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) {
            moveFocus(modifiers == NSEventModifierFlagShift);
        } else if (modifiers != 0) {
            return event;
        } else if (event.keyCode == 53) {
            hide();
        } else if (window_.firstResponder == instrument_ && (event.keyCode == 36 || event.keyCode == 49 || event.keyCode == 118)) {
            openPlugins(false);
        } else if (window_.firstResponder == instrument_ && event.keyCode >= 123 && event.keyCode <= 126) {
            choose(plugin_ + (event.keyCode == 124 || event.keyCode == 125 ? 1 : -1));
        } else {
            return event;
        }
        return nil;
    }

    void paint(sequence::Painter& painter) const {
        painter.fill(painter.dirty(), 0xffc0c0c0);
        using sequence::Font;
        using sequence::TextAlignment;
        for (const auto& [area, value] : std::array<std::pair<Rect, const char*>, 3>{
                {{channelCaption, "PChannel"}, {pluginCaption, "Instrument"}, {statusBounds, status_.c_str()}}})
            painter.text({area.x + 2, area.y, area.width - 2, area.height}, value, Font::caption, 14, 0xff000000,
                         TextAlignment::left, 1, true);
        paintPropertyNumberBevel(painter, channelBounds, true);
        paintClassicCombo(painter, pluginBounds, {.caption = caption(), .focused = window_.firstResponder == instrument_,
            .popupOpen = popup_.visible(), .placeholder = plugin_ < 0});
        for (std::size_t i = 0; i < buttons_.size(); ++i) {
            auto* button = buttons_[i];
            paintClassicButton(painter, buttonBounds[i], {buttonTitles[i], 12, button.enabled == YES,
                false, button->pressed == YES, false, window_.firstResponder == button});
        }
    }

    NSView* owner_;
    Actions actions_;
    NSWindow* window_ = nil;
    ProducerPluginAssignmentsDelegate* delegate_ = nil;
    ProducerClassicDialogView* root_ = nil;
    NSTextField* statusLabel_ = nil;
    ProducerClassicDialogChoice* instrument_ = nil;
    id keyMonitor_ = nil;
    std::array<ProducerClassicExactButton*, buttonTitles.size()> buttons_{};
    std::vector<Row> rows_;
    std::vector<Choice> plugins_;
    std::string status_, channelNumber_ = "1";
    int plugin_ = -1;
    bool busy_ = false, editable_ = false;
    sequence::View surface_;
    ClassicChoiceList list_;
    ClassicChoicePopup popup_;
    PropertyNumberInput channel_;
};

NativePluginAssignmentsWindow::NativePluginAssignmentsWindow(void* ownerView, Rect placement, Actions actions)
    : impl_(std::make_unique<Impl>(static_cast<NSView*>(ownerView), placement, std::move(actions))) {}
NativePluginAssignmentsWindow::~NativePluginAssignmentsWindow() = default;
bool NativePluginAssignmentsWindow::isVisible() const { return impl_->isVisible(); }
void NativePluginAssignmentsWindow::show() { impl_->show(); }
void NativePluginAssignmentsWindow::focusEditorButton() { impl_->focusEditorButton(); }
void* NativePluginAssignmentsWindow::nativeView() const { return impl_->nativeView(); }
void NativePluginAssignmentsWindow::setPlugins(std::vector<Choice> items) { impl_->setPlugins(std::move(items)); }
void NativePluginAssignmentsWindow::update(std::vector<Row> rows, bool busy, bool editable, std::string status) {
    impl_->update(std::move(rows), busy, editable, std::move(status));
}
bool NativePluginAssignmentsWindow::snapshot(const char* path) const { return impl_->snapshot(path); }

}
