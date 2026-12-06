#include "DlsInstrumentWindow.h"

#include "../appearance/AppKitModalWindow.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicChoicePopup.h"
#include "../appearance/ClassicComboPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <array>
#include <exception>
#include <utility>

namespace desktop {
namespace {
using sequence::Rect;
constexpr auto title = "Choose DLS Instrument";
constexpr Rect bounds{0, 0, DlsInstrumentWindow::width, DlsInstrumentWindow::height};
constexpr Rect collectionGroup{45, 8, 265, 45}, collectionFrame{59, 24, 236, 19};
constexpr Rect instrumentGroup{13, 56, 335, 138}, instrumentFrame{24, 73, 315, 113};
constexpr Rect readoutFrame{13, 202, 174, 38}, okFrame{202, 219, 70, 22}, cancelFrame{279, 219, 70, 22};
constexpr std::array readoutNames{"Bank Hi", "Bank Lo", "Patch"};

NSRect nativeRect(Rect frame) { return NSMakeRect(frame.x, frame.y, frame.width, frame.height); }
}

struct DlsInstrumentWindow::Impl {
    Impl(std::vector<std::string> collections, std::uint32_t originalPatch, Load load)
        : collections(std::move(collections)), originalPatch(originalPatch), load(std::move(load)),
          list({.label = "Instruments", .rowHeight = 16,
                .row = {.selection = 0xff0067b8, .inset = 3, .ellipsize = true, .minimumHorizontalScale = 0.7f},
                .failureVariable = "PRODUCER_DLS_CHOOSER_SURFACE_FAILURE", .surfaceName = "DLS instrument choices",
                .unavailableStatus = "Instruments unavailable", .framed = true, .scrollbarLabel = "Instrument list position"},
               [this](int) { updateReadouts(); }),
          groups([this](auto& painter) { paintGroups(painter); },
              {.unavailableMessage = "Instrument groups unavailable", .failureVariable = "PRODUCER_DLS_GROUPS_SURFACE_FAILURE",
               .surfaceName = "DLS chooser groups", .stackBelowSubviews = true}),
          readouts([this](auto& painter) { paintReadouts(painter); },
              {.unavailableMessage = "Instrument values unavailable", .failureVariable = "PRODUCER_DLS_READOUT_SURFACE_FAILURE",
               .surfaceName = "DLS instrument values"}),
          okay([this](auto& painter) { paintButton(painter, ok, okFrame, ok.enabled); },
              {.unavailableMessage = "Button unavailable", .failureVariable = "PRODUCER_DLS_BUTTONS_SURFACE_FAILURE",
               .surfaceName = "DLS chooser OK"}),
          cancelFace([this](auto& painter) { paintButton(painter, cancel, cancelFrame, false); },
              {.unavailableMessage = "Button unavailable", .failureVariable = "PRODUCER_DLS_BUTTONS_SURFACE_FAILURE",
               .surfaceName = "DLS chooser Cancel"}) {
        selector = [ProducerClassicDialogCombo new];
        selector->selectedCaption = [this] { return currentCaption(); };
        selector->openOnMouseDown = [this] { openCollections(true); };
        selector.enabled = !this->collections.empty();
        configure(selector, @"DLS Collections", collectionFrame, [this] { openCollections(); }, [this] { groups.invalidate(bounds); });
        ok = [ProducerClassicExactButton new];
        configure(ok, @"OK", okFrame, [this] { accept(); }, [this] { okay.invalidate({0, 0, okFrame.width, okFrame.height}); });
        cancel = [ProducerClassicExactButton new];
        configure(cancel, @"Cancel", cancelFrame, [this] { window.finish(0); },
                  [this] { cancelFace.invalidate({0, 0, cancelFrame.width, cancelFrame.height}); });
        addClassicDialogLabel(root, {54, 8, 180, 12}, "DLS Collections");
        addClassicDialogLabel(root, {22, 56, 180, 12}, "Instruments");
        for (std::size_t i = 0; i < values.size(); ++i)
            values[i] = addClassicDialogLabel(root, {readoutFrame.x + static_cast<float>(i * 61), 222, 52, 18}, "");
    }

    ~Impl() { window.close(); [root release]; }

    void configure(ProducerClassicDialogButton* button, NSString* caption, Rect frame,
                   std::function<void()> activate, std::function<void()> redraw) {
        button.title = caption;
        button.frame = nativeRect(frame);
        button.buttonType = NSButtonTypeMomentaryPushIn;
        button.focusRingType = NSFocusRingTypeNone;
        button.target = button;
        button.action = @selector(invoke:);
        button->activate = std::move(activate);
        button->redraw = std::move(redraw);
        [root addSubview:button];
        [button release];
    }

    bool attach(NSView* anchor) {
        root.frame = anchor.bounds;
        [anchor addSubview:root];
        groups.attach(root, bounds);
        readouts.attach(root, readoutFrame);
        okay.attach(root, okFrame);
        cancelFace.attach(root, cancelFrame);
        if (!list.attach(root, instrumentFrame)) return false;
        if (collections.empty()) updateReadouts();
        else reloadInstruments(0);
        if (!loadError.empty()) {
            auto* anchor = root;
            keyObserver = [NSNotificationCenter.defaultCenter addObserverForName:NSWindowDidBecomeKeyNotification
                object:root.window queue:nil usingBlock:^(NSNotification*) {
                    dispatch_async(dispatch_get_main_queue(), ^{ if (anchor.window) showLoadError(); });
                }];
        }
        monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return key(event); }];
        focus(collections.empty() ? static_cast<NSView*>(cancel) : selector);
        return true;
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        if (keyObserver) [NSNotificationCenter.defaultCenter removeObserver:std::exchange(keyObserver, nil)];
        popup.close();
        list.detach();
        cancelFace.detach();
        okay.detach();
        readouts.detach();
        groups.detach();
        [root removeFromSuperview];
    }

    void focus(NSView* view) { [root.window makeFirstResponder:view]; }

    void moveFocus(bool backwards) {
        const std::array<NSView*, 4> order{selector.enabled ? selector : nil,
            instruments.empty() ? nil : static_cast<NSView*>(list.nativeView()), ok.enabled ? ok : nil, cancel};
        const auto current = root.window.firstResponder;
        const auto found = std::ranges::find_if(order, [current](NSView* view) { return view == current; });
        int i = found == order.end() ? (backwards ? 0 : -1) : static_cast<int>(found - order.begin());
        constexpr int count = static_cast<int>(order.size());
        do { i = (i + (backwards ? -1 : 1) + count) % count; } while (!order[i]);
        focus(order[i]);
    }

    NSEvent* key(NSEvent* event) {
        if (event.window != root.window || popup.visible()) return event;
        const auto current = root.window.firstResponder;
        const auto modifiers = event.modifierFlags;
        if (modifiers & (NSEventModifierFlagCommand | NSEventModifierFlagControl)) return event;
        switch (event.keyCode) {
            case 53: window.finish(0); return nil;
            case 48: moveFocus((modifiers & NSEventModifierFlagShift) != 0); return nil;
            case 36: case 76: case 49:
                if (current == selector) openCollections();
                else if (current == cancel) window.finish(0);
                else if (event.keyCode != 49 || current == ok) accept();
                return nil;
            case 118:
                if (current != selector) return event;
                openCollections();
                return nil;
            case 123: case 124: case 125: case 126:
                if (current != selector) break;
                if (event.keyCode == 125 && (modifiers & NSEventModifierFlagOption)) openCollections();
                else {
                    const int delta = event.keyCode == 123 || event.keyCode == 126 ? -1 : 1;
                    const auto row = std::clamp(static_cast<int>(selectedCollection) + delta, 0, static_cast<int>(collections.size()) - 1);
                    if (static_cast<std::size_t>(row) != selectedCollection) reloadInstruments(static_cast<std::size_t>(row));
                }
                return nil;
            default: break;
        }
        return current == list.nativeView() && list.handleKey(event.keyCode) ? nil : event;
    }

    std::string currentCaption() const { return collections.empty() ? std::string{} : collections[selectedCollection]; }

    void openCollections(bool openedOnMouseDown = false) {
        if (collections.empty() || popup.visible()) return;
        std::vector<ClassicPopupItem> entries;
        for (std::size_t row = 0; row < collections.size(); ++row)
            entries.push_back({static_cast<int>(row) + 1, collections[row], 11, true});
        ClassicPopupOptions options{collectionFrame, 11, static_cast<int>(collectionFrame.width),
            static_cast<int>(selectedCollection) + 1, 0xff0066b8, "PRODUCER_COMBO_POPUP_SURFACE_FAILURE"};
        options.embedWhenFits = true;
        options.sideBorder = 1;
        options.accessibilityLabel = "DLS Collections";
        options.openedOnMouseDown = openedOnMouseDown;
        if (popup.open(root, options, std::move(entries), [this](int choice) {
                popup.close();
                if (choice > 0 && static_cast<std::size_t>(choice - 1) != selectedCollection)
                    reloadInstruments(static_cast<std::size_t>(choice - 1));
                focus(selector);
                groups.invalidate(bounds);
            })) groups.invalidate(bounds);
    }

    void reloadInstruments(std::size_t collection) {
        selectedCollection = collection;
        try { instruments = load(collection); }
        catch (const std::exception& error) {
            instruments.clear();
            loadError = error.what();
            showLoadError();
        }
        std::vector<ClassicPopupItem> options;
        for (std::size_t row = 0; row < instruments.size(); ++row) {
            const auto& instrument = instruments[row];
            options.push_back({static_cast<int>(row) + 1,
                instrument.name.empty() ? "Instrument " + std::to_string(instrument.program + 1) : instrument.name,
                instrument.textHeight, true});
        }
        list.setItems(std::move(options), instruments.empty() ? -1 : 0);
        updateReadouts();
        groups.invalidate(bounds);
        NSAccessibilityPostNotification(selector, NSAccessibilityValueChangedNotification);
    }

    void showLoadError() {
        if (loadError.empty() || !window.visible()) return;
        const auto message = std::exchange(loadError, {});
        window.showInformation(title, message.c_str(), [this] { focus(selector); });
    }

    const Instrument* chosen() const {
        const auto row = list.selectedRow();
        return row >= 0 && static_cast<std::size_t>(row) < instruments.size() ? &instruments[row] : nullptr;
    }

    void accept() {
        if (const auto* instrument = chosen()) {
            accepted = {selectedCollection, instrument->index};
            window.finish(1);
        }
    }

    void updateReadouts() {
        const auto* instrument = chosen();
        const auto patch = instrument ? ((instrument->bank & 0x7f7f) << 8) | instrument->program : originalPatch;
        for (std::size_t i = 0; i < values.size(); ++i) {
            numbers[i] = std::to_string((patch >> ((2 - i) * 8)) & 127u);
            const auto label = std::string(readoutNames[i]) + " " + numbers[i];
            [values[i] setAccessibilityTitle:[NSString stringWithUTF8String:label.c_str()]];
            NSAccessibilityPostNotification(values[i], NSAccessibilityValueChangedNotification);
        }
        ok.enabled = instrument != nullptr;
        readouts.invalidate({0, 0, readoutFrame.width, readoutFrame.height});
        okay.invalidate({0, 0, okFrame.width, okFrame.height});
    }

    void paintGroups(sequence::Painter& painter) const {
        painter.fill(bounds, 0xffefefef);
        paintPropertyFrame(painter, collectionGroup, "DLS Collections");
        paintPropertyFrame(painter, instrumentGroup, "Instruments");
        const bool enabled = selector.enabled;
        paintClassicCombo(painter, collectionFrame, {.caption = currentCaption(), .background = enabled ? 0xffffffffu : 0xfff0f0f0u,
            .arrowInk = enabled ? 0xff000000u : 0xff808080u, .enabled = enabled, .pressed = selector->pressed != NO,
            .focused = root.window.firstResponder == selector, .popupOpen = popup.visible()});
    }

    void paintReadouts(sequence::Painter& painter) const {
        for (std::size_t i = 0; i < numbers.size(); ++i) {
            const auto x = static_cast<float>(i * 61);
            painter.fill({x, 20, 52, 18}, 0xffffffff);
            painter.outline({x, 20, 52, 18}, 0xffa6a6a6);
            painter.text({x + 3, 0, 47, 17}, readoutNames[i], sequence::Font::caption, 11, 0xff000000);
            painter.text({x + 3, 20, 47, 18}, numbers[i], sequence::Font::caption, 11, 0xff000000);
        }
    }

    void paintButton(sequence::Painter& painter, ProducerClassicDialogButton* button, Rect frame, bool isDefault) const {
        paintClassicButton(painter, {0, 0, frame.width, frame.height}, {button.title.UTF8String, 11, button.enabled != NO,
            false, button->pressed != NO, isDefault, root.window.firstResponder == button});
    }

    const std::vector<std::string> collections;
    const std::uint32_t originalPatch;
    const Load load;
    std::size_t selectedCollection = 0;
    std::vector<Instrument> instruments;
    std::string loadError;
    std::optional<Selection> accepted;
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    ProducerClassicDialogCombo* selector = nil;
    ProducerClassicDialogButton* ok = nil;
    ProducerClassicDialogButton* cancel = nil;
    std::array<NSTextField*, 3> values{};
    std::array<std::string, 3> numbers{};
    ClassicChoiceList list;
    ClassicChoicePopup popup;
    sequence::View groups, readouts, okay, cancelFace;
    AppKitModalWindow window;
    id monitor = nil;
    id keyObserver = nil;
};

DlsInstrumentWindow::DlsInstrumentWindow(std::vector<std::string> collections, std::uint32_t originalPatch, Load load)
    : impl_(std::make_unique<Impl>(std::move(collections), originalPatch, std::move(load))) {}
DlsInstrumentWindow::~DlsInstrumentWindow() = default;

bool DlsInstrumentWindow::show(void* owner, Rect screenContentBounds, Completion complete) {
    auto* content = impl_.get();
    return content->window.show(owner, title, width, height,
        [content](void* anchor) { return content->attach(static_cast<NSView*>(anchor)); },
        [content] { content->detach(); },
        [content, complete = std::move(complete)](int result) {
            if (complete) complete(result == 1 ? content->accepted : std::nullopt);
        }, AppKitModalCaption::system, screenContentBounds);
}

bool DlsInstrumentWindow::active() const { return impl_->window.active(); }

bool DlsInstrumentWindow::snapshot(const char* path) const {
    if (impl_->popup.visible()) return impl_->popup.writePNG(path);
    return impl_->window.visible() && snapshotClassicDialogView(impl_->root, path);
}

}
