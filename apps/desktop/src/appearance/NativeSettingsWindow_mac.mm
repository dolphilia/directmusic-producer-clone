#include "NativeSettingsWindow.h"

#include "AppKitHorizontalScrollbar.h"
#include "ChoiceListPaint.h"
#include "ClassicButtonPaint.h"
#include "ClassicChoicePopup.h"
#include "ClassicComboPaint.h"
#include "ClassicDialogControls_mac.h"
#include "PropertyFrame.h"
#include "RetainedClassicCheckbox.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include <utility>

@interface ProducerSettingsWindowDelegate : NSObject <NSWindowDelegate> {
@public
    std::function<void()> requestClose;
}
@end

@implementation ProducerSettingsWindowDelegate
- (BOOL)windowShouldClose:(NSWindow*)window {
    (void)window;
    if (auto action = requestClose) action();
    return NO;
}
@end

@interface ProducerSettingsHeaderView : ProducerClassicDialogView {
@public
    std::function<void(NSEvent*)> pointer;
}
@end

@implementation ProducerSettingsHeaderView
- (NSView*)hitTest:(NSPoint)point {
    if (self.hidden || !NSPointInRect([self convertPoint:point fromView:self.superview], self.bounds)) return nil;
    return self;
}
- (void)updateTrackingAreas {
    for (NSTrackingArea* area in self.trackingAreas) [self removeTrackingArea:area];
    [super updateTrackingAreas];
    [self addTrackingArea:[[[NSTrackingArea alloc] initWithRect:NSZeroRect
        options:NSTrackingInVisibleRect | NSTrackingActiveInKeyWindow | NSTrackingMouseEnteredAndExited | NSTrackingMouseMoved
        owner:self userInfo:nil] autorelease]];
}
- (void)mouseEntered:(NSEvent*)event { if (pointer) pointer(event); }
- (void)mouseMoved:(NSEvent*)event { if (pointer) pointer(event); }
- (void)mouseExited:(NSEvent*)event { if (pointer) pointer(event); }
- (void)mouseDown:(NSEvent*)event { if (pointer) pointer(event); }
- (void)mouseUp:(NSEvent*)event { if (pointer) pointer(event); }
- (void)rightMouseDown:(NSEvent*)event { if (pointer) pointer(event); }
- (void)rightMouseUp:(NSEvent*)event { if (pointer) pointer(event); }
@end

namespace desktop {
namespace {
using sequence::Font;
using sequence::Rect;
using sequence::TextAlignment;

constexpr Rect content{0, 0, 614, 310};
constexpr Rect categoryBox{13, 13, 151, 246}, pageFrame{177, 12, 425, 248};
constexpr Rect shortcutTable{189, 24, 401, 174}, shortcutHeader{190, 25, 399, 21};
constexpr Rect shortcutRows{190, 46, 399, 151};
constexpr int shortcutRowHeight = 19;
constexpr int classicScrollbar = 17;
constexpr std::uint32_t background = 0xffefefef, selection = 0xff0066b8;
enum Page { general, experimental, keyboardShortcuts, audio, allPages };
enum Combo { language, playback };

NSRect rect(Rect area) { return NSMakeRect(area.x, area.y, area.width, area.height); }
Rect rect(NSRect area) {
    return {static_cast<float>(NSMinX(area)), static_cast<float>(NSMinY(area)),
        static_cast<float>(NSWidth(area)), static_cast<float>(NSHeight(area))};
}
NSString* text(const std::string& value) { return [NSString stringWithUTF8String:value.c_str()]; }
CGFloat desktopTop() { return NSMaxY(NSScreen.screens.firstObject.frame); }

NSRect constrainToScreen(NSRect bounds, NSRect screen) {
    bounds.origin.x = std::clamp(NSMinX(bounds), NSMinX(screen), std::max(NSMinX(screen), NSMaxX(screen) - NSWidth(bounds)));
    bounds.origin.y = std::clamp(NSMinY(bounds), NSMinY(screen), std::max(NSMinY(screen), NSMaxY(screen) - NSHeight(bounds)));
    return bounds;
}

void paintBevel(sequence::Painter& painter, Rect bounds, std::uint32_t edge, std::uint32_t opposite) {
    painter.fill({bounds.x, bounds.y, bounds.width, 1}, edge);
    painter.fill({bounds.x, bounds.y, 1, bounds.height}, edge);
    painter.fill({bounds.x, bounds.bottom() - 1, bounds.width, 1}, opposite);
    painter.fill({bounds.right() - 1, bounds.y + 1, 1, bounds.height - 1}, opposite);
}

Rect inset(Rect bounds, float amount) {
    return {bounds.x + amount, bounds.y + amount, bounds.width - 2 * amount, bounds.height - 2 * amount};
}
}

struct NativeSettingsWindow::Impl {
    Impl(NSView* owner, bool japanese, Localize localize, const ApplicationSettings& initial,
         std::vector<Shortcut> commands, SettingsChanged change, std::function<void()> close,
         AudioOptions audioOptions)
        : owner_(owner), japanese_(japanese), localize_(std::move(localize)), values_(initial), commands_(std::move(commands)),
          change_(std::move(change)), closed_(std::move(close)),
          surface_([this](auto& painter) { paint(painter); },
              {.failureVariable = "PRODUCER_SETTINGS_FRAME_SURFACE_FAILURE",
               .surfaceName = "Settings page background and frame", .stackBelowSubviews = true}),
          headerSurface_([this](auto& painter) { paintShortcutHeader(painter); },
              {.unavailableMessage = "Unavailable", .failureVariable = "PRODUCER_SETTINGS_HEADER_SURFACE_FAILURE",
               .surfaceName = "Settings shortcut header"}),
          categories_({.label = "Settings categories", .rowHeight = 24, .row = {selection, 6},
              .failureVariable = "PRODUCER_SETTINGS_CATEGORIES_SURFACE_FAILURE", .surfaceName = "Settings categories",
              .unavailableStatus = "Unavailable",
              .paintRow = [this](auto& painter, auto area, int row, bool selected) {
                  const auto& name = pageNames_[static_cast<std::size_t>(row)];
                  const auto japaneseSize = name.ends_with(" / MIDI") ? 12.f : 13.f;
                  paintClassicChoiceRow(painter, area, name, selected, true, {selection, 6},
                      classicDialogCaptionHeight(name, 13, japaneseSize));
              }, .singleSelectionKeyboard = true}, [this](int page) { setPage(page); }),
          shortcuts_({.label = "Keyboard shortcuts", .rowHeight = shortcutRowHeight, .row = {selection, 5},
              .failureVariable = "PRODUCER_SETTINGS_ROWS_SURFACE_FAILURE", .surfaceName = "Settings shortcut rows",
              .unavailableStatus = "Unavailable", .tooltipsForRows = true, .compactScrollbar = true,
              .scrollbarLabel = "Keyboard shortcuts vertical scroll",
              .paintRow = [this](auto& painter, auto area, int row, bool selected) {
                  paintShortcutRow(painter, area, row, selected);
              }, .accessibleCells = [this](int row, Rect area) { return shortcutCells(row, area); },
              .singleSelectionKeyboard = true, .retainedRows = true}, {}),
          horizontal_("Keyboard shortcuts horizontal scroll", [this](int offset) {
              shortcutX_ = offset;
              shortcuts_.refreshPresentation();
              syncShortcutHeader();
              syncShortcutScrollbar();
              invalidateShortcutHeader();
          }, AppKitHorizontalScrollbar::WheelAxis::horizontal) {
        if (!owner_ || !owner_.window) return;
        auto* screen = owner_.window.screen;
        if (!screen) screen = NSScreen.mainScreen;
        const auto ownerBounds = [owner_.window convertRectToScreen:[owner_ convertRect:owner_.bounds toView:nil]];
        const auto centred = NSMakeRect(std::floor(NSMidX(ownerBounds) - content.width / 2),
            std::ceil(NSMidY(ownerBounds) - content.height / 2), content.width, content.height);
        window_ = [[NSWindow alloc] initWithContentRect:constrainToScreen(centred, NSInsetRect(screen.visibleFrame, 12, 12))
            styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable backing:NSBackingStoreBuffered defer:NO];
        window_.releasedWhenClosed = NO;
        window_.restorable = NO;
        window_.excludedFromWindowsMenu = YES;
        window_.hasShadow = YES;
        window_.colorSpace = NSColorSpace.sRGBColorSpace;
        window_.tabbingMode = NSWindowTabbingModeDisallowed;
        window_.collectionBehavior = NSWindowCollectionBehaviorFullScreenAuxiliary;
        window_.title = text(tr("Settings"));
        delegate_ = [ProducerSettingsWindowDelegate new];
        delegate_->requestClose = [this] { hide(); };
        window_.delegate = delegate_;
        root_ = [[ProducerClassicDialogView alloc] initWithFrame:rect(content)];
        root_.appearance = [NSAppearance appearanceNamed:NSAppearanceNameAqua];
        window_.contentView = root_;
        auto* anchor = [[ProducerClassicDialogView alloc] initWithFrame:rect(content)];
        contentAnchor_ = anchor;
        [root_ addSubview:anchor];
        [anchor release];

        pageNames_ = {tr("General"), tr("Experimental Features"), tr("Keyboard Shortcuts"), tr("Audio / MIDI")};
        std::vector<ClassicPopupItem> categoryItems;
        for (const auto& name : pageNames_) categoryItems.push_back({0, name, 13, true});
        categories_.setItems(std::move(categoryItems), general, false);
        categories_.attach(root_, categoryBox);

        label(general, {189, 24, 140, 24}, "Display language:");
        setupCombo(language, general, {329, 24, 168, 24}, "Display language:",
            {tr("Follow System"), "English", "日本語"});
        label(general, {189, 48, 401, 28}, "Language changes take effect after restart.");
        check(general, {189, 88, 401, 24}, "Reopen the last project at startup", &ApplicationSettings::reopenLastProject);

        check(experimental, {189, 24, 401, 24}, "Enable Vertical mode", &ApplicationSettings::verticalEnabled);
        playbackLabel_ = label(experimental, {206, 54, 150, 24}, "Initial playback display:");
        setupCombo(playback, experimental, {356, 54, 155, 24}, "Initial playback display:",
            {tr("Keyboard Follow"), tr("Page Turn")});
        playbackHint_ = label(experimental, {206, 78, 384, 30}, "Applies when a Segment first opens in Vertical mode.");
        check(experimental, {189, 120, 401, 24}, "Enable Workspace Toolbar", &ApplicationSettings::workspaceToolbarEnabled, true);
        check(experimental, {189, 144, 401, 24}, "Enable Sequence Toolbar", &ApplicationSettings::sequenceToolbarEnabled);

        label(keyboardShortcuts, {189, 198, 401, 26}, "Current assignments are shown here.");
        button(keyboardShortcuts, {285, 224, 88, 24}, "Assign...", {}, false);
        button(keyboardShortcuts, {379, 224, 85, 24}, "Remove", {}, false);
        button(keyboardShortcuts, {470, 224, 120, 24}, "Restore Defaults", {}, false);

        label(audio, {189, 24, 401, 24}, "Choose the audio device, buffer size and MIDI devices.");
        button(audio, {189, 56, 208, 24}, "MIDI/Performance Options...", [this, action = std::move(audioOptions)] {
            if (action) action(contentAnchor_);
        });
        button(allPages, {512, 272, 90, 26}, "Close", [this] { hide(); });

        const bool hasVertical = commands_.size() * shortcutRowHeight > static_cast<std::size_t>(shortcutRows.height);
        availableShortcutWidth_ = static_cast<int>(shortcutRows.width) - (hasVertical ? classicScrollbar : 0);
        // Reproduce the two original fitted widths including the rounding at the right edge.
        const auto fitWidth = static_cast<int>(shortcutRows.width) - (hasVertical ? 8 : 0);
        const auto growth = (fitWidth - 376) / 2.0;
        shortcutWidths_ = {static_cast<int>(std::floor(256 + growth)), static_cast<int>(std::floor(120 + growth))};
        shortcutBox_ = shortcutRows;
        if (shortcutContentWidth() > availableShortcutWidth_) shortcutBox_.height -= classicScrollbar;
        std::vector<ClassicPopupItem> shortcutItems;
        for (const auto& item : commands_) shortcutItems.push_back({0, item.command, 12, true});
        shortcuts_.setItems(std::move(shortcutItems), -1, false);
        shortcuts_.attach(root_, shortcutBox_);

        header_ = [[ProducerSettingsHeaderView alloc] initWithFrame:rect(shortcutHeader)];
        header_->pointer = [this](NSEvent* event) { handleShortcutHeader(event); };
        [header_ setAccessibilityElement:YES];
        [header_ setAccessibilityRole:NSAccessibilityGroupRole];
        [root_ addSubview:header_];
        [header_ release];
        headerSurface_.attach(header_, {0, 0, shortcutHeader.width, shortcutHeader.height});
        syncShortcutHeader();
        updatePlaybackEnabled();
        setPage(general);
        surface_.attach(root_, content);
        keyMonitor_ = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown handler:^NSEvent*(NSEvent* event) {
            if (event.window != window_ || popup_.visible() || shortcutMenu_.visible()) return event;
            if (page_ == experimental && event.keyCode == 48 && advanceExperimentalFocus(event)) return nil;
            const bool close = event.keyCode == 53 || ((event.modifierFlags & NSEventModifierFlagCommand) &&
                [event.charactersIgnoringModifiers.lowercaseString isEqualToString:@"w"]);
            if (!close) return event;
            hide();
            return nil;
        }];
    }

    ~Impl() {
        if (keyMonitor_) [NSEvent removeMonitor:keyMonitor_];
        popup_.close();
        shortcutMenu_.close();
        horizontal_.detach();
        shortcuts_.detach();
        categories_.detach();
        headerSurface_.detach();
        surface_.detach();
        if (header_) header_->pointer = {};
        window_.delegate = nil;
        [window_.parentWindow removeChildWindow:window_];
        [window_ close];
        [delegate_ release];
        [window_ release];
        [root_ release];
    }

    bool isVisible() const { return window_.isVisible; }
    void show() {
        if (!window_) return;
        const bool wasVisible = window_.isVisible;
        if (!wasVisible) {
            [window_ orderFront:nil];
            [owner_.window addChildWindow:window_ ordered:NSWindowAbove];
        }
        [window_ makeKeyAndOrderFront:nil];
        if (!wasVisible) [window_ makeFirstResponder:static_cast<NSView*>(categories_.nativeView())];
        syncShortcutScrollbar();
    }
    void hide() {
        if (!window_.isVisible) return;
        if (openCombo_) [choices_[*openCombo_].view setChoiceExpanded:NO];
        popup_.close();
        shortcutMenu_.close();
        horizontal_.detach();
        openCombo_.reset();
        [window_.parentWindow removeChildWindow:window_];
        [window_ orderOut:nil];
        if (auto action = closed_) action();
    }

    Rect placement() const {
        if (!window_) return {};
        const auto actual = [window_ contentRectForFrameRect:window_.frame];
        auto result = rect(actual);
        result.y = static_cast<float>(desktopTop() - NSMaxY(actual));
        return result;
    }

    void restorePlacement(Rect saved) {
        if (!window_ || saved.empty()) return;
        auto bounds = NSMakeRect(saved.x, desktopTop() - saved.y - content.height, content.width, content.height);
        NSScreen* best = window_.screen;
        if (!best) best = owner_.window.screen;
        CGFloat area = 0;
        for (NSScreen* screen in NSScreen.screens) {
            const auto part = NSIntersectionRect(screen.visibleFrame, bounds);
            const CGFloat intersection = part.size.width * part.size.height;
            if (intersection > area) { area = intersection; best = screen; }
        }
        if (best) {
            const auto visible = NSIntersectionRect(best.visibleFrame, bounds);
            if (visible.size.width < 32 || visible.size.height < 32) bounds = constrainToScreen(bounds, best.visibleFrame);
        }
        [window_ setFrame:[window_ frameRectForContentRect:bounds] display:YES];
    }

    bool snapshot(const char* path) const { return isVisible() && snapshotClassicDialogView(root_, path); }

private:
    struct Label { Page page; Rect area; NSTextField* view; std::string caption; };
    struct Button {
        Page page;
        Rect area;
        ProducerClassicDialogButton* view;
        std::string caption;
        bool checkBox;
        std::unique_ptr<RetainedClassicCheckbox> retained{};
    };
    struct Choice { Page page; Rect area; ProducerClassicDialogChoice* view; std::vector<std::string> labels; };

    std::string tr(std::string_view label) const { return localize_(label); }

    NSTextField* label(Page page, Rect area, const char* key) {
        auto caption = tr(key);
        auto* view = addClassicDialogLabel(root_, area, caption.c_str());
        labels_.push_back({page, area, view, std::move(caption)});
        return view;
    }

    void configure(ProducerClassicDialogButton* button, Rect bounds, const std::string& title, std::function<void()> action) {
        button.frame = rect(bounds);
        button.title = text(title);
        button.buttonType = NSButtonTypeMomentaryPushIn;
        button.focusRingType = NSFocusRingTypeNone;
        button.target = button;
        button.action = @selector(invoke:);
        button->redraw = [this, bounds] { surface_.invalidate(bounds); };
        button->activate = std::move(action);
        [root_ addSubview:button];
        [button release];
    }

    void button(Page page, Rect area, const char* key, std::function<void()> action, bool enabled = true) {
        auto* view = [ProducerClassicExactButton new];
        auto caption = tr(key);
        configure(view, area, caption, std::move(action));
        view.enabled = enabled;
        buttons_.push_back({page, area, view, std::move(caption), false});
    }

    void check(Page page, Rect area, const char* key, bool ApplicationSettings::*member, bool useRetained = false) {
        auto* view = useRetained ? [ProducerRetainedClassicCheckBox new] : [ProducerClassicDialogCheckBox new];
        auto caption = tr(key);
        auto retained = useRetained ? std::make_unique<RetainedClassicCheckbox>(area, caption.c_str(), values_.*member) : nullptr;
        configure(view, area, caption, [this, view, member, adapter = retained.get()] {
            if (adapter && (!window_.isVisible || view.hidden || !view.enabled)) return;
            const auto checked = adapter && adapter->available() ? adapter->toggle() : std::optional{!(values_.*member)};
            if (!checked) return;
            values_.*member = *checked;
            view.state = values_.*member ? NSControlStateValueOn : NSControlStateValueOff;
            updatePlaybackEnabled();
            settingsChanged();
        });
        view.state = values_.*member ? NSControlStateValueOn : NSControlStateValueOff;
        buttons_.push_back({page, area, view, std::move(caption), true, std::move(retained)});
    }

    bool advanceExperimentalFocus(NSEvent* event) {
        const auto modifiers = event.modifierFlags & (NSEventModifierFlagShift | NSEventModifierFlagControl |
            NSEventModifierFlagOption | NSEventModifierFlagCommand);
        if (modifiers && modifiers != NSEventModifierFlagShift) return false;
        std::vector<NSView*> order;
        for (const auto& item : buttons_)
            if (!item.view.hidden && item.view.enabled) order.push_back(item.view);
        const auto& playbackChoice = choices_[playback];
        if (playbackChoice.view.enabled) order.push_back(playbackChoice.view);
        std::ranges::sort(order, {}, [](NSView* view) { return NSMinY(view.frame); });
        order.insert(order.begin(), static_cast<NSView*>(categories_.nativeView()));
        const auto current = std::ranges::find(order, window_.firstResponder);
        const auto backward = modifiers == NSEventModifierFlagShift;
        const auto next = backward ? (current == order.begin() ? order.end() - 1 : current - 1)
                                   : (current == order.end() || current + 1 == order.end() ? order.begin() : current + 1);
        return [window_ makeFirstResponder:*next];
    }

    void setupCombo(Combo type, Page page, Rect area, const char* title, std::vector<std::string> labels) {
        auto* view = [ProducerClassicDialogChoice new];
        configure(view, area, tr(title), [this, type] { openChoice(type, false); });
        view->openOnMouseDown = [this, type] { openChoice(type, true); };
        view->selectedCaption = [this, type] { return choices_[type].labels[choiceIndex(type)]; };
        choices_[type] = {page, area, view, std::move(labels)};
    }

    std::size_t choiceIndex(Combo type) const {
        return type == language ? static_cast<std::size_t>(values_.language) - 1
            : static_cast<std::size_t>(values_.verticalPlayback) - 1;
    }

    void openChoice(Combo type, bool pressed) {
        if (popup_.visible()) return;
        auto& choice = choices_[type];
        std::vector<ClassicPopupItem> options;
        for (std::size_t i = 0; i < choice.labels.size(); ++i)
            options.push_back({static_cast<int>(i) + 1, choice.labels[i], classicDialogCaptionHeight(choice.labels[i], 11, 9), true});
        const auto area = choice.area;
        ClassicPopupOptions popupOptions{area, 20, static_cast<int>(area.width), static_cast<int>(choiceIndex(type)) + 1,
            selection, "PRODUCER_COMBO_POPUP_SURFACE_FAILURE"};
        popupOptions.accessibilityLabel = choice.view.title.UTF8String;
        popupOptions.openedOnMouseDown = pressed;
        openCombo_ = type;
        [choice.view setChoiceExpanded:YES];
        if (!popup_.open(root_, popupOptions, std::move(options), [this, type](int id) {
                [choices_[type].view setChoiceExpanded:NO];
                openCombo_.reset();
                if (id > 0) {
                    if (type == language) values_.language = static_cast<DisplayLanguage>(id);
                    else values_.verticalPlayback = static_cast<VerticalPlaybackDisplay>(id);
                    settingsChanged();
                } else surface_.invalidate(choices_[type].area);
            })) {
            [choice.view setChoiceExpanded:NO];
            openCombo_.reset();
        }
        surface_.invalidate(area);
    }

    void updatePlaybackEnabled() {
        choices_[playback].view.enabled = values_.verticalEnabled;
        playbackLabel_.enabled = values_.verticalEnabled;
        playbackHint_.enabled = values_.verticalEnabled;
    }

    void settingsChanged() {
        surface_.invalidate(content);
        if (auto action = change_) action(values_);
    }

    void setPage(int page) {
        if (page < general || page > audio) return;
        if (openCombo_) {
            [choices_[*openCombo_].view setChoiceExpanded:NO];
            popup_.close();
            openCombo_.reset();
        }
        shortcutMenu_.close();
        page_ = static_cast<Page>(page);
        for (const auto& value : labels_) value.view.hidden = value.page != page_;
        for (const auto& value : buttons_) {
            const bool visible = value.page == page_ || value.page == allPages;
            value.view.hidden = !visible;
            if (value.retained) value.retained->setVisible(visible);
        }
        for (const auto& value : choices_) value.view.hidden = value.page != page_;
        [static_cast<NSView*>(shortcuts_.nativeView()) setHidden:page_ != keyboardShortcuts];
        header_.hidden = page_ != keyboardShortcuts;
        headerHover_ = headerPressed_ = -1;
        invalidateShortcutHeader();
        syncShortcutScrollbar();
        surface_.invalidate(content);
    }

    int shortcutContentWidth() const { return shortcutWidths_[0] + shortcutWidths_[1]; }

    Rect shortcutColumn(Rect row, int column) const {
        return {row.x + (column == 0 ? 0 : shortcutWidths_[0]) - shortcutX_, row.y,
            static_cast<float>(shortcutWidths_[static_cast<std::size_t>(column)]), row.height};
    }

    std::vector<ClassicChoiceList::AccessibleCell> shortcutCells(int index, Rect row) const {
        const auto& item = commands_[static_cast<std::size_t>(index)];
        return {{shortcutColumn(row, 0), item.command}, {shortcutColumn(row, 1), item.keys}};
    }

    void paintShortcutRow(sequence::Painter& painter, Rect row, int index, bool selected) const {
        if (selected) painter.fill(row, selection);
        for (const auto& cell : shortcutCells(index, row)) {
            const auto bounds = cell.bounds;
            painter.text({bounds.x + 5, bounds.y, bounds.width - 10, bounds.height}, cell.text, Font::caption,
                classicDialogCaptionHeight(cell.text, 12, 12.75f), selected ? 0xffffffff : 0xff000000);
        }
    }

    void syncShortcutScrollbar() {
        if (page_ != keyboardShortcuts || !isVisible() || shortcutContentWidth() <= availableShortcutWidth_) {
            horizontal_.detach();
            return;
        }
        horizontal_.attach(contentAnchor_, shortcutBox_,
            {shortcutRows.x, shortcutBox_.bottom(), static_cast<float>(availableShortcutWidth_), classicScrollbar},
            shortcutContentWidth(), shortcutX_);
    }

    std::string heading(int index) const { return index == 0 ? tr("Command") : tr("Shortcut"); }

    void invalidateShortcutHeader() {
        headerSurface_.invalidate({0, 0, shortcutHeader.width, shortcutHeader.height});
    }

    void paintShortcutHeader(sequence::Painter& painter) const {
        const Rect bounds{0, 0, shortcutHeader.width, shortcutHeader.height};
        paintClassicHeader(painter, bounds);
        painter.clip(bounds, [&] {
            for (int i = 0; i < 2; ++i) {
                const auto caption = heading(i);
                paintClassicHeaderColumn(painter, shortcutColumn(bounds, i), caption, headerHover_ == i,
                    headerPressed_ == i, classicDialogCaptionHeight(caption, 11, 13));
            }
        });
    }

    void syncShortcutHeader() {
        if (!header_) return;
        auto* children = [NSMutableArray arrayWithCapacity:2];
        const Rect viewport{0, 0, shortcutHeader.width, shortcutHeader.height};
        for (int i = 0; i < 2; ++i) {
            const auto bounds = shortcutColumn(viewport, i).intersect(viewport);
            if (bounds.empty()) continue;
            auto* element = [[[NSAccessibilityElement alloc] init] autorelease];
            [element setAccessibilityParent:header_];
            [element setAccessibilityRole:NSAccessibilityColumnRole];
            [element setAccessibilityFrameInParentSpace:rect(bounds)];
            [element setAccessibilityTitle:text(heading(i))];
            [element setAccessibilityEnabled:YES];
            [children addObject:element];
        }
        [header_ setAccessibilityChildren:children];
    }

    void handleShortcutHeader(NSEvent* event) {
        const auto point = [header_ convertPoint:event.locationInWindow fromView:nil];
        const auto x = point.x + shortcutX_;
        headerHover_ = event.type != NSEventTypeMouseExited && x >= 0 && x < shortcutContentWidth()
            ? x < shortcutWidths_[0] ? 0 : 1 : -1;
        if (event.type == NSEventTypeLeftMouseUp || event.type == NSEventTypeRightMouseUp) headerPressed_ = -1;
        if (event.type == NSEventTypeLeftMouseDown || event.type == NSEventTypeRightMouseDown) {
            headerPressed_ = headerHover_;
            const bool popup = event.type == NSEventTypeRightMouseDown || (event.modifierFlags & NSEventModifierFlagControl);
            if (popup && !shortcutMenu_.visible()) {
                const auto pos = [root_ convertPoint:event.locationInWindow fromView:nil];
                std::vector<ClassicPopupItem> items{{1, tr("Auto-size this column"), 13, headerHover_ >= 0},
                                                    {2, tr("Auto-size all columns"), 13, true}};
                int width = 1;
                for (const auto& item : items)
                    width = std::max(width, static_cast<int>(std::ceil(sequence::measureText(item.caption, Font::caption, item.textHeight))) + 87);
                ClassicPopupOptions options{{static_cast<float>(pos.x), static_cast<float>(pos.y), 1, 1},
                    22, width, 0, 0xff0067b8, "PRODUCER_SETTINGS_HEADER_MENU_SURFACE_FAILURE", ClassicPopupStyle::standardMenu};
                options.escapeClosesMenu = true;
                options.accessibilityLabel = "Settings shortcut header menu";
                options.surfaceName = "Settings shortcut header menu";
                options.retainedMenu = true;
                // The shortcut list's columns have no content-based automatic width.
                shortcutMenu_.open(root_, options, std::move(items), [this](int) {
                    headerPressed_ = -1;
                    invalidateShortcutHeader();
                });
            }
        }
        invalidateShortcutHeader();
    }

    void paint(sequence::Painter& painter) const {
        painter.fill(painter.dirty(), background);
        paintBevel(painter, inset(categoryBox, -1), 0xff808080, 0xffffffff);
        paintBevel(painter, pageFrame, 0xffffffff, 0xff909090);
        if (page_ == keyboardShortcuts) {
            painter.fill(shortcutTable, 0xff808080);
            painter.fill(inset(shortcutTable, 1), 0xffffffff);
        }
        for (const auto& label : labels_)
            if (label.page == page_)
                painter.text(label.area, label.caption, Font::caption, classicDialogCaptionHeight(label.caption, 13, 11),
                    label.view.enabled ? 0xff000000 : 0x80000000, TextAlignment::left, 0, true, sequence::TextBaseline::nearestPoint);
        for (const auto& item : buttons_) {
            if (item.page != page_ && item.page != allPages) continue;
            const auto height = japanese_ ? classicDialogCaptionHeight(item.caption, 11, 9) : 11.f;
            const bool focused = window_.firstResponder == item.view;
            if (item.retained && item.retained->paint(painter, height, item.view.enabled, item.view->pressed, focused)) continue;
            if (item.checkBox)
                paintPropertyCheck(painter, item.area, item.caption, height, item.view.enabled,
                    item.view.state == NSControlStateValueOn, item.view->pressed, focused);
            else
                paintClassicButton(painter, item.area, {item.caption, height, item.view.enabled == YES, false,
                    item.view->pressed == YES, false, focused});
        }
        for (const auto type : {language, playback}) {
            const auto& choice = choices_[type];
            if (choice.page != page_) continue;
            const auto& caption = choice.labels[choiceIndex(type)];
            ClassicComboState face{caption, classicDialogCaptionHeight(caption, 11, 9)};
            face.enabled = choice.view.enabled;
            face.background = face.enabled ? 0xffffffff : 0xfff0f0f0;
            face.arrowInk = face.enabled ? 0xff000000 : 0xff808080;
            face.focused = face.enabled && window_.firstResponder == choice.view;
            face.popupOpen = openCombo_ == type;
            paintClassicCombo(painter, choice.area, face);
        }
    }

    NSView* owner_;
    bool japanese_;
    Localize localize_;
    ApplicationSettings values_;
    std::vector<Shortcut> commands_;
    SettingsChanged change_;
    std::function<void()> closed_;
    NSWindow* window_ = nil;
    ProducerSettingsWindowDelegate* delegate_ = nil;
    ProducerClassicDialogView* root_ = nil;
    ProducerClassicDialogView* contentAnchor_ = nil;
    ProducerSettingsHeaderView* header_ = nil;
    id keyMonitor_ = nil;
    Page page_ = general;
    std::array<std::string, 4> pageNames_;
    std::vector<Label> labels_;
    std::vector<Button> buttons_;
    std::array<Choice, 2> choices_{};
    NSTextField* playbackLabel_ = nil;
    NSTextField* playbackHint_ = nil;
    std::optional<Combo> openCombo_;
    std::array<int, 2> shortcutWidths_{};
    Rect shortcutBox_;
    int shortcutX_ = 0, availableShortcutWidth_ = 0, headerHover_ = -1, headerPressed_ = -1;
    sequence::View surface_;
    sequence::View headerSurface_;
    ClassicChoiceList categories_, shortcuts_;
    AppKitHorizontalScrollbar horizontal_;
    ClassicChoicePopup popup_, shortcutMenu_;
};

NativeSettingsWindow::NativeSettingsWindow(void* ownerView, bool japanese, Localize localize, const ApplicationSettings& values,
        std::vector<Shortcut> commands, SettingsChanged changed, std::function<void()> closed, AudioOptions audioOptions)
    : impl_(std::make_unique<Impl>(static_cast<NSView*>(ownerView), japanese, std::move(localize), values,
          std::move(commands), std::move(changed), std::move(closed), std::move(audioOptions))) {}

NativeSettingsWindow::~NativeSettingsWindow() = default;
bool NativeSettingsWindow::isVisible() const { return impl_->isVisible(); }
void NativeSettingsWindow::show() { impl_->show(); }
sequence::Rect NativeSettingsWindow::placement() const { return impl_->placement(); }
void NativeSettingsWindow::restorePlacement(sequence::Rect saved) { impl_->restorePlacement(saved); }
bool NativeSettingsWindow::snapshot(const char* path) const { return impl_->snapshot(path); }

}
