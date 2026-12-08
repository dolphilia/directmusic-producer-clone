#import <AppKit/AppKit.h>

#include "ClassicChoicePopup.h"
#include "ClassicComboPaint.h"
#include "ClassicDialogControls_mac.h"
#include "NativeAppKitWindow.h"
#include "RetainedMenuLayout.h"
#include "ScrollbarPaint.h"
#include "../sequence/SequenceView.h"

#include <accessibilitybridge/accessibilitybridge.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <set>
#include <utility>

@interface ProducerClassicPopupView : NSView <ProducerDocumentKeyEquivalent> {
@public
    std::function<bool(NSEvent*)> onEvent;
    std::function<bool(NSEvent*)> onShortcut;
    std::function<NSString*(NSPoint)> tooltip;
    std::function<id(NSPoint)> accessibilityItemAt;
    std::function<void()> focusChanged;
    std::optional<desktop::sequence::Rect> contentClip;
}
@end

@implementation ProducerClassicPopupView
- (BOOL)isFlipped { return YES; }
- (BOOL)acceptsFirstMouse:(NSEvent*)event {
    (void)event;
    return static_cast<bool>(onEvent);
}
- (NSView*)hitTest:(NSPoint)point {
    if (contentClip) {
        const auto local = [self convertPoint:point fromView:self.superview];
        const auto area = *contentClip;
        if (!NSPointInRect(local, NSMakeRect(area.x, area.y, area.width, area.height))) return nil;
    }
    return [super hitTest:point];
}
- (BOOL)acceptsFirstResponder { return static_cast<bool>(onEvent); }
- (id)accessibilityHitTest:(NSPoint)screenPoint {
    if (accessibilityItemAt && self.window) {
        const auto point = [self convertPoint:[self.window convertPointFromScreen:screenPoint] fromView:nil];
        if (id item = accessibilityItemAt(point)) return item;
    }
    return [super accessibilityHitTest:screenPoint];
}
- (BOOL)becomeFirstResponder {
    const auto accepted = [super becomeFirstResponder];
    if (accepted && focusChanged) focusChanged();
    return accepted;
}
- (BOOL)resignFirstResponder {
    const auto accepted = [super resignFirstResponder];
    if (accepted && focusChanged) focusChanged();
    return accepted;
}
- (BOOL)performDocumentKeyEquivalent:(NSEvent*)event {
    return self.window.firstResponder == self && onShortcut && onShortcut(event);
}
- (void)keyDown:(NSEvent*)event {
    if ([self performDocumentKeyEquivalent:event]) return;
    if (!onEvent || !onEvent(event)) [super keyDown:event];
}
- (void)mouseDown:(NSEvent*)event { if (!onEvent || !onEvent(event)) [super mouseDown:event]; }
- (void)rightMouseDown:(NSEvent*)event { if (!onEvent || !onEvent(event)) [super rightMouseDown:event]; }
- (void)mouseUp:(NSEvent*)event { if (!onEvent || !onEvent(event)) [super mouseUp:event]; }
- (void)mouseDragged:(NSEvent*)event { if (!onEvent || !onEvent(event)) [super mouseDragged:event]; }
- (void)mouseMoved:(NSEvent*)event { if (onEvent) onEvent(event); }
- (void)mouseExited:(NSEvent*)event { if (onEvent) onEvent(event); }
- (void)scrollWheel:(NSEvent*)event { if (!onEvent || !onEvent(event)) [super scrollWheel:event]; }
- (NSString*)view:(NSView*)view stringForToolTip:(NSToolTipTag)tag point:(NSPoint)point userData:(void*)data {
    (void)view; (void)tag; (void)data;
    return tooltip ? tooltip(point) : nil;
}
@end

@interface ProducerClassicPopupElement : NSAccessibilityElement {
@public
    NSRect boundsInHost;
}
@end

@implementation ProducerClassicPopupElement
- (NSRect)accessibilityFrame {
    id host = self.accessibilityParent;
    while ([host isKindOfClass:[ProducerClassicPopupElement class]]) host = [host accessibilityParent];
    if ([host isKindOfClass:[NSView class]]) {
        auto* view = static_cast<NSView*>(host);
        if (view.window) return NSAccessibilityFrameInView(view, boundsInHost);
    }
    return NSZeroRect;
}
@end

@interface ProducerClassicPopupItem : ProducerClassicPopupElement {
@public
    std::function<bool()> choose;
    std::string checkedTitle;
    std::optional<bool> checkedCell;
    BOOL menuChecked;
    BOOL expanded;
    int menuRow;
}
@end

@implementation ProducerClassicPopupItem
- (id)accessibilityValue {
    if (checkedCell) return @(*checkedCell);
    return checkedTitle.empty() ? nil : [NSString stringWithUTF8String:checkedTitle.c_str()];
}
- (BOOL)isAccessibilityExpanded { return expanded; }

// AppKit has no protocol property for the native menu mark attribute.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
- (NSArray<NSAccessibilityAttributeName>*)accessibilityAttributeNames {
    auto* names = [super accessibilityAttributeNames];
    return menuChecked ? [names arrayByAddingObject:(NSString*)kAXMenuItemMarkCharAttribute] : names;
}
- (id)accessibilityAttributeValue:(NSAccessibilityAttributeName)attribute {
    if ([attribute isEqualToString:(NSString*)kAXMenuItemMarkCharAttribute]) return menuChecked ? @"✓" : nil;
    return [super accessibilityAttributeValue:attribute];
}
#pragma clang diagnostic pop

- (BOOL)accessibilityPerformPress {
    if (!choose) return NO;
    const auto action = choose;
    return action();
}
@end

@interface ProducerClassicPopupMenuEdge : ProducerClassicPopupElement {
@public
    std::function<bool()> reveal;
    int direction;
}
@end

@implementation ProducerClassicPopupMenuEdge
- (BOOL)accessibilityPerformPress {
    const auto action = reveal;
    return action && action();
}
@end

@interface ProducerClassicPopupScrollBar : ProducerClassicPopupElement {
@public
    std::function<void(int)> step;
    double position;
}
@end

@implementation ProducerClassicPopupScrollBar
- (id)accessibilityValue { return @(position); }
- (BOOL)accessibilityPerformIncrement {
    if (!step) return NO;
    const auto action = step;
    action(1);
    return YES;
}
- (BOOL)accessibilityPerformDecrement {
    if (!step) return NO;
    const auto action = step;
    action(-1);
    return YES;
}
@end

namespace desktop {

static NSNotificationName const classicMenusDismissNotification = @"ProducerClassicMenusDismiss";

namespace {

// The AppKit panels share one logical coordinate system, with y growing down from the screen top.
UicRect menuRect(NSRect rect, NSRect screen) {
    return {static_cast<float>(NSMinX(rect) - NSMinX(screen)),
        static_cast<float>(NSMaxY(screen) - NSMaxY(rect)),
        static_cast<float>(NSWidth(rect)), static_cast<float>(NSHeight(rect))};
}

struct RetainedMenuPanel {
    std::shared_ptr<UicContext> ui;
    NSRect screen = NSZeroRect;
    UicRect frame{};
    UicId panel = UIC_NONE;
    UicId column = UIC_NONE;
    std::vector<UicId> items;

    ~RetainedMenuPanel() { if (panel) uic_remove(ui.get(), panel); }

    std::optional<UicEntry> entry(UicId id) const {
        UicEntry result{};
        if (uic_inspect(ui.get(), id, &result)) return result;
        return std::nullopt;
    }

    sequence::Rect local(UicRect rect) const {
        return {rect.x - frame.x, rect.y - frame.y, rect.width, rect.height};
    }

    bool containsScreenPoint(NSPoint point) const {
        const auto placement = entry(panel);
        return placement && uic_contains(placement->clip, static_cast<float>(point.x - NSMinX(screen)),
            static_cast<float>(NSMaxY(screen) - point.y));
    }

    int rowAt(NSPoint point) const {
        const auto id = uic_hit(ui.get(), frame.x + static_cast<float>(point.x), frame.y + static_cast<float>(point.y));
        const auto row = std::ranges::find(items, id);
        return row == items.end() ? -1 : static_cast<int>(row - items.begin());
    }
};

// Host commands run after validation returns, since a command can destroy the menu and its context.
const UicBehavior menuItemBehavior{
    [](UicContext*, UicId, UicAction action, void*) { return action == UIC_ACTION_ACTIVATE; }, nullptr};

}

struct ClassicChoicePopup::Window {
    Window(const ClassicPopupOptions& options, std::vector<ClassicPopupItem> items, std::function<void(int)> onClose,
           Window* parent = nullptr)
        : rows(std::move(items)), complete(std::move(onClose)), canActivate(options.canActivate), onHome(options.onHome),
          onSelectionChange(options.onSelectionChange), checkedTitle(options.checkedTitle),
          parentMenu(parent), failureVariable(options.failureVariable), surfaceName(options.surfaceName),
          submenuChevron(options.submenuChevron), shortcutTextHeight(options.shortcutTextHeight), submenuPadding(options.submenuPadding),
          muteParentHighlight(options.muteParentHighlight), escapeClosesMenu(options.escapeClosesMenu),
          menuBarNavigation(options.menuBarNavigation),
          surface([this](auto& painter) { paint(painter); },
              {"Choices unavailable", {}, false, options.failureVariable, options.surfaceName}) {
        if (options.bridgeMenuAccessibility) {
            menuAccessibleName = options.accessibilityLabel;
            menuAccessibility.reset(ab_create([](void* context, ab_id id, ab_action action) {
                const auto& menu = *static_cast<const Window*>(context);
                return menu.host && id >= menuItemId(0) && id < menuItemId(menu.count()) &&
                       action == AB_PRESS && menu.isEnabled(static_cast<int>(id - menuItemId(0)));
            }, this));
        }
    }

    Window(ClassicChoiceList::Style style, std::function<void(int)> onSelection)
        : listSelection(std::move(onSelection)), inlineStyle(std::move(style)),
          surface([this](auto& painter) { paint(painter); }, {inlineStyle->unavailableStatus ? inlineStyle->unavailableStatus : "", {}, false,
              inlineStyle->failureVariable, inlineStyle->surfaceName, std::nullopt, inlineStyle->framed}) {
        list = true;
        rowHeight = inlineStyle->rowHeight;
        padding = sideBorder = inlineStyle->framed ? std::max(1, inlineStyle->frameInset) : 0;
        compactScrollbar = inlineStyle->compactScrollbar;
    }

    ~Window() { close(); }

    void close() {
        rowGesture.reset();
        submenu.reset();
        if (std::exchange(accessibilityMenuOpen, false))
            NSAccessibilityPostNotification(host, (NSString*)kAXMenuClosedNotification);
        menuAccessibility.reset();
        retained.reset();
        stopScrollRepeat();
        setMenuEdgeScroll(0);
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        if (resign) [[NSNotificationCenter defaultCenter] removeObserver:std::exchange(resign, nil)];
        if (parentClosing) [[NSNotificationCenter defaultCenter] removeObserver:std::exchange(parentClosing, nil)];
        if (dismissMenus) [[NSNotificationCenter defaultCenter] removeObserver:std::exchange(dismissMenus, nil)];
        surface.detach();
        clearAccessibilityActions();
        if (host) {
            host->onEvent = {};
            host->onShortcut = {};
            host->tooltip = {};
            host->accessibilityItemAt = {};
            host->focusChanged = {};
        }
        if (panel) {
            [panel orderOut:nil];
            [panel release];
            panel = nil;
        } else {
            [host removeFromSuperview];
        }
        [std::exchange(host, nil) release];
    }

    bool attachList(NSView* parent, sequence::Rect frame) {
        if (!parent.window || frame.empty() || rowHeight <= 0 || frame.height < rowHeight) return false;
        size = {0, 0, frame.width, frame.height};
        visibleRows = viewportHeight() / rowHeight;
        ensureSelectedVisible();
        updateRetainedList();
        host = [[ProducerClassicPopupView alloc] initWithFrame:NSMakeRect(frame.x, frame.y, frame.width, frame.height)];
        host->contentClip = listClip;
        host->onEvent = [this](NSEvent* event) { return handleListEvent(event); };
        if (inlineStyle->onShortcut) host->onShortcut = [this](NSEvent* event) {
            const auto flags = event.modifierFlags;
            return inlineStyle->onShortcut({event.keyCode, (flags & NSEventModifierFlagShift) != 0,
                (flags & NSEventModifierFlagControl) != 0, (flags & NSEventModifierFlagOption) != 0,
                (flags & NSEventModifierFlagCommand) != 0});
        };
        if (inlineStyle->framed) host->focusChanged = [this] { surface.invalidate(size); };
        host->tooltip = [this](NSPoint point) {
            const auto row = rowAt(point);
            if (row < 0 || row >= count()) return static_cast<NSString*>(nil);
            const auto& item = rows[static_cast<std::size_t>(row)];
            const auto& help = item.enabled ? inlineStyle->availableTooltip : inlineStyle->unavailableTooltip;
            return [NSString stringWithUTF8String:(help.empty() ? item.caption : help).c_str()];
        };
        [host setAccessibilityElement:YES];
        [host setAccessibilityRole:inlineStyle->accessibleCells ? NSAccessibilityTableRole : NSAccessibilityOutlineRole];
        [host setAccessibilityTitle:[NSString stringWithUTF8String:inlineStyle->label.c_str()]];
        [host addTrackingArea:[[[NSTrackingArea alloc] initWithRect:NSZeroRect
            options:NSTrackingMouseMoved | NSTrackingMouseEnteredAndExited | NSTrackingActiveInKeyWindow | NSTrackingInVisibleRect
            owner:host userInfo:nil] autorelease]];
        [parent addSubview:host positioned:NSWindowAbove relativeTo:nil];
        surface.attach(host, size);
        updateAccessibility();
        return true;
    }

    void setListFrame(sequence::Rect frame) {
        if (!host || frame.empty() || frame.height < rowHeight) return;
        const auto previous = scrollOffset;
        size = {0, 0, frame.width, frame.height};
        visibleRows = viewportHeight() / rowHeight;
        scrollOffset = std::min(scrollOffset, maximumOffset());
        updateRetainedList();
        host.frame = NSMakeRect(frame.x, frame.y, frame.width, frame.height);
        surface.attach(host, size);
        updateAccessibility();
        publishListScroll(previous);
    }

    void setListClip(std::optional<sequence::Rect> clip) {
        if (listClip == clip) return;
        listClip = clip;
        surface.setContentClip(clip);
        if (!host) return;
        host->contentClip = clip;
        updateAccessibility();
    }

    void setListItems(std::vector<ClassicPopupItem> items, int selectedRow, bool revealSelection) {
        const auto previous = scrollOffset;
        stopScrollRepeat();
        scrollHover = scrollPress = ScrollControl::none;
        rows = std::move(items);
        selected = selectedRow >= 0 && selectedRow < count() ? selectedRow : -1;
        selection.clear();
        keyboardRange.reset();
        if (multipleSelection() && selected >= 0) selection.insert(selected);
        scrollOffset = std::min(scrollOffset, maximumOffset());
        if (host) {
            if (revealSelection) ensureSelectedVisible();
            updateRetainedList();
            surface.invalidate(size);
            updateAccessibility();
            publishListScroll(previous);
        }
    }

    bool open(NSView* anchor, const ClassicPopupOptions& options, std::optional<NSRect> submenuRow = std::nullopt) {
        compactListInsetFocus = options.style == ClassicPopupStyle::compactListInsetFocus;
        compactList = compactListInsetFocus || options.style == ClassicPopupStyle::compactList;
        list = compactList || options.style == ClassicPopupStyle::list;
        const bool emptyList = rows.empty() && list && options.emptyListHeight > 0;
        if (!anchor.window || (rows.empty() && !emptyList) || options.rowHeight <= 0) return false;
        const auto* screen = anchor.window.screen;
        if (!screen) return false;
        const auto frame = [anchor.window convertRectToScreen:[anchor
            convertRect:NSMakeRect(options.anchor.x, options.anchor.y, options.anchor.width, options.anchor.height) toView:nil]];
        auto available = screen.visibleFrame;
        rowHeight = options.rowHeight;
        if (std::ranges::any_of(rows, [](const auto& row) { return row.separator || row.heading; })) {
            rowOffsets.reserve(rows.size() + 1);
            rowOffsets.push_back(0);
            for (const auto& row : rows)
                rowOffsets.push_back(rowOffsets.back() + (row.separator ? 9 : row.heading ? rowHeight + rowHeight / 2 : rowHeight));
        }
        selectionColour = options.selectionColour;
        standardMenu = options.style == ClassicPopupStyle::standardMenu;
        compactMenu = options.style == ClassicPopupStyle::compactMenu;
        alignSelectionWithAnchor = options.alignSelectionWithAnchor;
        showCheckedValue = options.alignSelectionWithAnchor || options.preferOwnerPlacement;
        // The queued popup can open after the button is released but before the mouse-up is dispatched.
        ignoreOpeningMouseUp = options.openedOnMouseDown
            || (alignSelectionWithAnchor && (NSEvent.pressedMouseButtons & 1) != 0);
        if (alignSelectionWithAnchor) initialPointer = NSEvent.mouseLocation;
        sideBorder = list ? 1 : options.sideBorder;
        trailingInset = options.trailingInset;
        compactScrollbar = options.compactScrollbar;
        showScrollbarArrows = compactScrollbar || options.showScrollbarArrows;
        commitOnSelectionChange = options.commitOnSelectionChange;
        keepSelectionOnEscape = options.keepSelectionOnEscape;
        padding = compactMenu || standardMenu ? options.menuPadding : 1;
        const auto current = std::ranges::find(rows, options.selectedId, &ClassicPopupItem::id);
        if (current != rows.end() && (list || current->enabled))
            selected = static_cast<int>(current - rows.begin());
        selectedOnOpen = selected;
        const bool alignSelectedRow = alignSelectionWithAnchor && selected >= 0;
        const auto requestedRows = options.maximumVisibleRows > 0 ? std::min(count(), options.maximumVisibleRows) : count();
        const auto requestedHeight = static_cast<CGFloat>(emptyList ? options.emptyListHeight
                                                                  : offsetForRow(requestedRows) + 2 * padding);
        const auto requestedWidth = options.minimumWidth + 2 * options.sideBorder + trailingInset;
        auto* parentWindow = anchor.window;
        auto* content = parentWindow.contentView;
        if (options.preferOwnerPlacement && content) {
            const auto owner = [parentWindow convertRectToScreen:[content convertRect:content.bounds toView:nil]];
            const auto ownerArea = NSIntersectionRect(owner, available);
            const auto belowAnchor = NSMakeRect(NSMinX(frame), NSMinY(frame) - requestedHeight,
                requestedWidth, requestedHeight);
            if (NSContainsRect(ownerArea, belowAnchor)) available = ownerArea;
        }
        const auto spaceBelow = NSMinY(frame) - NSMinY(available);
        const auto spaceAbove = NSMaxY(available) - NSMaxY(frame);
        const auto bottomClearance = options.preferOwnerPlacement ? 30 : 0;
        const bool below = requestedHeight <= spaceBelow - bottomClearance || spaceBelow >= spaceAbove;
        const bool menuOverlapsAnchor = (standardMenu || compactMenu) && requestedHeight > std::max(spaceBelow, spaceAbove);
        const auto alignedTop = NSMaxY(frame) + padding + offsetForRow(std::max(0, selected));
        const auto clippedHeight = std::floor(alignedTop - NSMinY(available));
        clippedMenu = options.clipAlignedMenuAtScreenBottom && alignSelectedRow && alignedTop <= NSMaxY(available)
            && clippedHeight >= offsetForRow(selected + 1) + 2 * padding + menuScrollZone
            && clippedHeight < requestedHeight;
        const auto usableHeight = std::max(static_cast<CGFloat>(rowHeight + 2 * padding),
            clippedMenu ? clippedHeight : alignSelectedRow || submenuRow || menuOverlapsAnchor
                ? NSHeight(available) : below ? spaceBelow : spaceAbove);
        const auto fits = rowAtOffset(static_cast<int>(usableHeight) - 2 * padding);
        visibleRows = std::min(requestedRows, fits);
        const auto height = clippedMenu || emptyList || !rowOffsets.empty()
            ? std::min(requestedHeight, usableHeight) : offsetForRow(visibleRows) + 2 * padding;
        if (height < requestedHeight && (standardMenu || compactMenu || !rowOffsets.empty())) clippedMenu = true;
        size = {0, 0, static_cast<float>(std::min<CGFloat>(requestedWidth, NSWidth(available))),
                static_cast<float>(height)};
        if (size.width <= 2 * padding) return false;
        auto x = std::clamp(NSMinX(frame) - options.sideBorder, NSMinX(available), NSMaxX(available) - size.width);
        if (options.alignSelectedAtTop && selected >= 0)
            scrollOffset = std::min(offsetForRow(selected), maximumOffset());
        else if (!list || compactScrollbar)
            ensureSelectedVisible();
        auto y = below ? NSMinY(frame) - size.height : NSMaxY(frame);
        if (alignSelectedRow) {
            const auto offset = padding + offsetForRow(selected) - scrollOffset;
            y = std::clamp(NSMaxY(frame) + offset - size.height,
                NSMinY(available), std::max(NSMinY(available), NSMaxY(available) - size.height));
        }
        if (menuOverlapsAnchor)
            y = std::clamp(y, NSMinY(available), std::max(NSMinY(available), NSMaxY(available) - size.height));
        if (submenuRow) {
            const auto parentFrame = parentMenu->screenBounds(parentMenu->size);
            const auto right = NSMaxX(parentFrame);
            const auto left = NSMinX(parentFrame) - size.width;
            x = std::clamp(right + size.width <= NSMaxX(available) ? right : left,
                NSMinX(available), NSMaxX(available) - size.width);
            y = std::clamp(NSMaxY(*submenuRow) + padding - size.height,
                NSMinY(available), NSMaxY(available) - size.height);
        }

        const auto popupFrame = NSMakeRect(x, y, size.width, size.height);
        // A JUCE peer used as the window content exposes only its own accessibility tree.
        const auto inContent = options.embedWhenFits && content != anchor
            ? [content convertRect:[parentWindow convertRectFromScreen:popupFrame] fromView:nil] : NSZeroRect;
        auto* const owner = this;
        if (options.embedWhenFits && !NSIsEmptyRect(inContent) && NSContainsRect(content.bounds, inContent)) {
            host = [[ProducerClassicPopupView alloc] initWithFrame:inContent];
            host.autoresizingMask = NSViewMaxXMargin | (content.isFlipped ? NSViewMaxYMargin : NSViewMinYMargin);
            [content addSubview:host positioned:NSWindowAbove relativeTo:nil];
        } else {
            panel = [[NSPanel alloc] initWithContentRect:popupFrame
                styleMask:NSWindowStyleMaskBorderless | NSWindowStyleMaskNonactivatingPanel
                backing:NSBackingStoreBuffered defer:NO];
            panel.releasedWhenClosed = NO;
            panel.title = list ? @"" : @"menu";
            panel.level = NSPopUpMenuWindowLevel;
            panel.hasShadow = YES;
            panel.acceptsMouseMovedEvents = YES;
            panel.hidesOnDeactivate = YES;
            panel.worksWhenModal = NSApp.modalWindow == parentWindow;
            host = [[ProducerClassicPopupView alloc] initWithFrame:NSMakeRect(0, 0, size.width, size.height)];
            panel.contentView = host;
        }
        [host addTrackingArea:[[[NSTrackingArea alloc] initWithRect:NSZeroRect
            options:NSTrackingMouseMoved | NSTrackingMouseEnteredAndExited | NSTrackingActiveAlways | NSTrackingInVisibleRect
            owner:host userInfo:nil] autorelease]];
        [host setAccessibilityElement:YES];
        [host setAccessibilityRole:list ? NSAccessibilityListRole : NSAccessibilityMenuRole];
        if (!options.accessibilityLabel.empty())
            [host setAccessibilityLabel:[NSString stringWithUTF8String:options.accessibilityLabel.c_str()]];
        activationEnabled = !canActivate || canActivate();
        if (options.retainedMenu) {
            retained = makeRetainedPanel(screen.frame, frame, popupFrame, options.accessibilityLabel.c_str());
            if (parentMenu && !retained) return false;
            if (retained) host->accessibilityItemAt = [this](NSPoint point) -> id {
                const auto edge = menuEdgeAt(point);
                if (edge == 0) return accessibilityItem(rowAt(point));
                for (id child in [host accessibilityChildren])
                    if ([child isKindOfClass:ProducerClassicPopupMenuEdge.class]
                        && static_cast<ProducerClassicPopupMenuEdge*>(child)->direction == edge)
                        return child;
                return nil;
            };
        }
        surface.attach(host, size);
        updateAccessibility();

        if (!parentMenu) {
            monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown | NSEventMaskMouseMoved
                | NSEventMaskMouseEntered | NSEventMaskMouseExited
                | NSEventMaskLeftMouseDown | NSEventMaskLeftMouseUp | NSEventMaskLeftMouseDragged
                | NSEventMaskRightMouseDown | NSEventMaskScrollWheel
                handler:^NSEvent*(NSEvent* event) { return owner->routeEvent(event); }];
            resign = [[NSNotificationCenter defaultCenter] addObserverForName:NSApplicationDidResignActiveNotification
                object:nil queue:nil usingBlock:^(NSNotification*) { owner->dismiss(-1); }];
            dismissMenus = [[NSNotificationCenter defaultCenter] addObserverForName:classicMenusDismissNotification
                object:nil queue:nil usingBlock:^(NSNotification*) { owner->dismiss(-1); }];
            if (retained || !panel || std::ranges::any_of(rows, [](const auto& row) { return !row.submenu.empty(); }))
                parentClosing = [[NSNotificationCenter defaultCenter] addObserverForName:NSWindowWillCloseNotification
                    object:parentWindow queue:nil usingBlock:^(NSNotification*) { owner->dismiss(-1); }];
        }
        [panel orderFront:nil];
        return true;
    }

    int count() const { return static_cast<int>(rows.size()); }

    void announceMenuOpened() {
        if (!retained) return;
        accessibilityMenuOpen = true;
        NSAccessibilityPostNotification(host, (NSString*)kAXMenuOpenedNotification);
        announceMenuFocus();
    }

    id accessibilityFocusedItem() const {
        if (!retained || !host) return nil;
        if (submenu)
            if (id child = submenu->accessibilityFocusedItem()) return child;
        if (id item = accessibilityItem(selected)) return item;
        return [host accessibilityChildren].firstObject;
    }

    id accessibilityItem(int row) const {
        if (row >= 0)
            for (id child in [host accessibilityChildren])
                if ([child isKindOfClass:ProducerClassicPopupItem.class]
                    && static_cast<ProducerClassicPopupItem*>(child)->menuRow == row)
                    return child;
        return nil;
    }

    void announceMenuFocus() const {
        if (!accessibilityMenuOpen) return;
        if (id item = accessibilityFocusedItem()) {
            NSAccessibilityPostNotification(item, NSAccessibilityFocusedUIElementChangedNotification);
            if (selected >= 0) NSAccessibilityPostNotification(item, (NSString*)kAXMenuItemSelectedNotification);
        }
    }

    std::unique_ptr<RetainedMenuPanel> makeRetainedPanel(NSRect screen, NSRect anchor, NSRect popup, const char* label) {
        auto result = std::make_unique<RetainedMenuPanel>();
        UicId owner = UIC_NONE;
        if (parentMenu) {
            const auto& parent = *parentMenu->retained;
            result->ui = parent.ui;
            result->screen = parent.screen;
            owner = parent.items[static_cast<std::size_t>(parentMenu->selected)];
        } else {
            result->screen = screen;
            result->ui = std::shared_ptr<UicContext>(uic_create(static_cast<float>(NSWidth(screen)),
                static_cast<float>(NSHeight(screen))), uic_destroy);
            if (!result->ui) return nullptr;
            owner = uic_add(result->ui.get(), {.bounds = menuRect(anchor, screen)});
        }
        if (!owner) return nullptr;
        result->frame = menuRect(popup, result->screen);
        if (!placeRetainedRows(*result, label, owner)) return nullptr;
        return result;
    }

    void updateRetainedList() {
        if (!inlineStyle->retainedRows) return;
        auto result = std::make_unique<RetainedMenuPanel>();
        result->ui = std::shared_ptr<UicContext>(uic_create(size.width, size.height), uic_destroy);
        result->frame = {0, 0, size.width, size.height};
        if (result->ui && placeRetainedRows(*result, inlineStyle->label.c_str(), UIC_NONE))
            retained = std::move(result);
        else
            retained.reset();
    }

    bool placeRetainedRows(RetainedMenuPanel& layout, const char* label, UicId owner) {
        auto* ui = layout.ui.get();
        layout.panel = uic_add(ui, {.bounds = layout.frame, .label = label, .clip_children = true});
        if (!layout.panel) return false;
        if (owner) uic_set_visible(ui, layout.panel, false);
        const auto viewport = rowViewport();
        if (viewport.empty()) return false;
        const auto clip = uic_add(ui, {.parent = layout.panel,
            .bounds = {viewport.x, viewport.y, viewport.width, viewport.height}, .clip_children = true});
        if (!clip) return false;

        const auto totalHeight = static_cast<float>(offsetForRow(count()));
        layout.column = uic_add(ui, {.parent = clip,
            .bounds = {0, -static_cast<float>(scrollOffset), viewport.width, totalHeight}});
        if (!layout.column) return false;
        std::vector<float> heights(rows.size());
        std::vector<UicRect> positions(rows.size());
        for (int row = 0; row < count(); ++row)
            heights[static_cast<std::size_t>(row)] = static_cast<float>(offsetForRow(row + 1) - offsetForRow(row));
        if (!producer_layout_menu_rows(viewport.width, heights.data(), heights.size(), positions.data())) return false;

        layout.items.reserve(rows.size());
        for (std::size_t i = 0; i < rows.size(); ++i) {
            const auto& row = rows[i];
            const auto node = uic_add(ui, {.parent = layout.column, .bounds = positions[i], .label = row.caption.c_str(),
                .behavior = row.separator || row.heading ? nullptr : &menuItemBehavior});
            if (!node) return false;
            layout.items.push_back(node);
            uic_set_enabled(ui, node, activationEnabled && row.enabled);
        }
        if (owner && !uic_open_popup(ui, owner, layout.panel)) return false;
        uic_set_focus(ui, selected >= 0 ? layout.items[static_cast<std::size_t>(selected)] : UIC_NONE);
        return true;
    }

    void updateRetainedScroll() {
        if (!retained) return;
        const auto viewport = rowViewport();
        uic_set_bounds(retained->ui.get(), retained->column, {0, -static_cast<float>(scrollOffset),
            viewport.width, static_cast<float>(offsetForRow(count()))});
    }

    std::optional<UicEntry> retainedRow(int row) const {
        return retained->entry(retained->items[static_cast<std::size_t>(row)]);
    }

    int offsetForRow(int row) const {
        return rowOffsets.empty() ? row * rowHeight : rowOffsets[static_cast<std::size_t>(row)];
    }
    int rowAtOffset(int offset) const {
        if (rowOffsets.empty()) return offset / rowHeight;
        return static_cast<int>(std::ranges::upper_bound(rowOffsets, offset) - rowOffsets.begin()) - 1;
    }
    int viewportHeight() const {
        return inlineStyle || clippedMenu || !rowOffsets.empty()
            ? static_cast<int>(size.height) - 2 * padding : offsetForRow(visibleRows);
    }
    int maximumOffset() const { return std::max(0, offsetForRow(count()) - viewportHeight()); }
    int firstVisibleRow() const { return rowAtOffset(scrollOffset); }
    int pastVisibleRow() const {
        return viewportHeight() <= 0 ? firstVisibleRow()
            : std::min(count(), rowAtOffset(scrollOffset + viewportHeight() - 1) + 1);
    }
    bool hasScrollbar() const { return list && (!inlineStyle || inlineStyle->showScrollbar) && maximumOffset() > 0; }
    bool isEnabled(int row) const { return activationEnabled && rows[static_cast<std::size_t>(row)].enabled; }
    bool multipleSelection() const { return inlineStyle && inlineStyle->multipleSelection; }
    bool isSelected(int row) const {
        if (multipleSelection()) return selection.contains(row);
        // VoiceOver can visit disabled commands without highlighting them as a selection.
        return row == selected && (!retained || list || rows[static_cast<std::size_t>(row)].enabled);
    }

    void ensureSelectedVisible() {
        if (selected < 0) return;
        const auto top = offsetForRow(selected);
        const auto roomAbove = clippedMenu && selected > 0 ? menuScrollZone - padding : 0;
        const auto roomBelow = clippedMenu && selected + 1 < count() ? menuScrollZone - padding : 0;
        const auto bottom = offsetForRow(selected + 1);
        const auto minimum = bottom + roomBelow - viewportHeight();
        scrollOffset = std::clamp(scrollOffset, minimum, std::max(minimum, top - roomAbove));
        scrollOffset = std::clamp(scrollOffset, 0, maximumOffset());
    }

    static constexpr int menuScrollZone = 24;

    sequence::Rect menuEdgeBounds(int direction) const {
        if (!clippedMenu || (direction < 0 ? scrollOffset == 0 : scrollOffset == maximumOffset()))
            return {};
        return {0, direction < 0 ? 0.0f : size.height - menuScrollZone, size.width, menuScrollZone};
    }

    int menuEdgeAt(NSPoint point) const {
        if (contains(menuEdgeBounds(-1), point)) return -1;
        if (contains(menuEdgeBounds(1), point)) return 1;
        return 0;
    }

    bool revealMenuRows(int direction) {
        const auto edge = menuEdgeBounds(direction);
        if (edge.empty()) return false;
        setMenuEdgeScroll(0);
        const auto boundary = static_cast<int>(direction < 0 ? edge.bottom() : edge.y);
        const auto boundaryRow = rowAtOffset(scrollOffset + boundary - padding - (direction < 0));
        for (int row = boundaryRow; row >= 0 && row < count(); row += direction) {
            if (row != selected && isMenuCommand(row) && accessibleRowBounds(row).empty()) {
                setSelected(row);
                return true;
            }
        }
        scrollTo(scrollOffset + direction * rowHeight);
        return true;
    }

    void addAccessibleMenuEdge(NSMutableArray* children, NSArray* previousItems, int direction) {
        if (!retained) return;
        const auto area = menuEdgeBounds(direction);
        if (area.empty()) return;
        // VoiceOver can stay on the edge while pointer tracking scrolls the menu.
        ProducerClassicPopupMenuEdge* edge = nil;
        for (id previous in previousItems) {
            if (![previous isKindOfClass:ProducerClassicPopupMenuEdge.class]) continue;
            auto* control = static_cast<ProducerClassicPopupMenuEdge*>(previous);
            if (control->direction == direction) {
                edge = control;
                break;
            }
        }
        if (!edge) edge = [[[ProducerClassicPopupMenuEdge alloc] init] autorelease];
        edge->direction = direction;
        edge->boundsInHost = NSMakeRect(area.x, area.y, area.width, area.height);
        edge->reveal = [this, direction] { return revealMenuRows(direction); };
        [edge setAccessibilityParent:host];
        [edge setAccessibilityRole:NSAccessibilityMenuItemRole];
        [edge setAccessibilityLabel:direction < 0 ? @"Scroll Up" : @"Scroll Down"];
        [edge setAccessibilityEnabled:YES];
        [children addObject:edge];
    }

    void paintMenuEdge(sequence::Painter& painter, int direction) const {
        const auto bounds = menuEdgeBounds(direction);
        if (bounds.empty()) return;
        const auto middle = bounds.y + bounds.height * 0.5f;
        const auto half = bounds.height * 0.5f;
        const auto top = direction < 0 ? middle : bounds.y + 1;
        const auto bottom = direction < 0 ? bounds.y + 1 : middle;
        painter.fill({1, bottom, bounds.width - 2, half - 1}, 0xfff0f0f0);
        painter.verticalGradient({1, top, bounds.width - 2, half - 1},
            direction < 0 ? 0xfff0f0f0 : 0x00f0f0f0, direction < 0 ? 0x00f0f0f0 : 0xfff0f0f0);
        const auto centre = bounds.width * 0.5f;
        const auto base = bounds.y + bounds.height * (direction < 0 ? 0.6f : 0.3f);
        const auto tip = bounds.y + bounds.height * (direction < 0 ? 0.3f : 0.6f);
        const std::array<sequence::Point, 3> arrow{{{centre - 7.2f, base}, {centre + 7.2f, base}, {centre, tip}}};
        painter.fillPolygon(arrow, 0x80000000);
    }

    sequence::Rect rowViewport() const {
        const auto border = static_cast<float>(sideBorder);
        return {border, static_cast<float>(padding),
                size.width - 2 * border - trailingInset - (hasScrollbar() ? scrollbarWidth() : 0),
                static_cast<float>(viewportHeight())};
    }

    sequence::Rect rowBounds(int row) const {
        if (retained) {
            if (const auto entry = retainedRow(row)) return retained->local(entry->bounds);
            return {};
        }
        const auto viewport = rowViewport();
        return {viewport.x, static_cast<float>(padding + offsetForRow(row) - scrollOffset),
                viewport.width, static_cast<float>(offsetForRow(row + 1) - offsetForRow(row))};
    }

    NSRect screenBounds(sequence::Rect bounds) const {
        return [host.window convertRectToScreen:[host
            convertRect:NSMakeRect(bounds.x, bounds.y, bounds.width, bounds.height) toView:nil]];
    }

    void clearAccessibilityActions() {
        for (id child in [host accessibilityChildren]) {
            if ([child isKindOfClass:[ProducerClassicPopupItem class]]) {
                auto* item = static_cast<ProducerClassicPopupItem*>(child);
                for (id cell in item.accessibilityChildren) {
                    if ([cell isKindOfClass:ProducerClassicPopupItem.class])
                        static_cast<ProducerClassicPopupItem*>(cell)->choose = {};
                }
                item->choose = {};
                [item setAccessibilityLinkedUIElements:nil];
            } else if ([child isKindOfClass:ProducerClassicPopupMenuEdge.class]) {
                static_cast<ProducerClassicPopupMenuEdge*>(child)->reveal = {};
            } else if ([child isKindOfClass:[ProducerClassicPopupScrollBar class]]) {
                static_cast<ProducerClassicPopupScrollBar*>(child)->step = {};
            }
        }
    }

    static ab_id menuItemId(int row) { return static_cast<ab_id>(row) + 2; }

    sequence::Rect accessibleRowBounds(int row) const {
        const auto entry = retained ? retainedRow(row) : std::nullopt;
        auto area = retained ? (entry ? retained->local(entry->clip) : sequence::Rect{})
            : rowBounds(row).intersect(rowViewport());
        // The scroll controls cover these parts of the row and take their pointer input.
        if (const auto edge = menuEdgeBounds(-1); !edge.empty()) area.removeFromTop(edge.bottom() - area.y);
        if (const auto edge = menuEdgeBounds(1); !edge.empty()) area.removeFromBottom(area.bottom() - edge.y);
        return listClip ? area.intersect(*listClip) : area;
    }

    void publishMenuAccessibility() {
        if (!menuAccessibility) return;
        constexpr ab_id root = 1;
        std::vector<ab_node> nodes{{root, 0, menuAccessibleName.c_str(), AB_MENU,
            {0, 0, size.width, size.height}, 0, 0}};
        nodes.reserve(rows.size() + 1);
        const auto first = firstVisibleRow(), end = pastVisibleRow();
        ab_id focus = root;
        for (int row = 0; row < count(); ++row) {
            const auto& item = rows[static_cast<std::size_t>(row)];
            if (item.separator) continue;
            const auto area = row >= first && row < end ? accessibleRowBounds(row) : sequence::Rect{};
            unsigned state = area.empty() ? AB_HIDDEN : 0;
            if (!isEnabled(row)) state |= AB_DISABLED;
            if (isSelected(row)) state |= AB_SELECTED;
            if (item.checked) state |= AB_CHECKABLE | AB_CHECKED;
            if (submenu && row == selected) state |= AB_EXPANDED;
            const auto id = menuItemId(row);
            if (row == selected && !area.empty()) focus = id;
            nodes.push_back({id, root, item.caption.c_str(), AB_MENU_ITEM,
                {area.x, area.y, area.width, area.height}, state, AB_PRESS});
        }
        if (ab_replace(menuAccessibility.get(), nodes.data(), nodes.size(), root, focus) != AB_OK)
            menuAccessibility.reset();
    }

    bool pressAccessibleMenuRow(int row) {
        refreshActivation();
        if (!isEnabled(row) || (menuAccessibility &&
            ab_request(menuAccessibility.get(), menuItemId(row), AB_PRESS) != AB_OK)) return false;
        // A command may close its menu, so dispatch it after the bridge callback returns.
        activate(row, true);
        return true;
    }

    void updateAccessibility() {
        NSArray* previousItems = retained && !list ? [host accessibilityChildren] : nil;
        clearAccessibilityActions();
        publishMenuAccessibility();
        if (inlineStyle) [host removeAllToolTips];
        NSMutableArray* children = [NSMutableArray arrayWithCapacity:static_cast<NSUInteger>(visibleRows)];
        NSMutableArray* selectedChildren = multipleSelection() ? [NSMutableArray array] : nil;
        addAccessibleMenuEdge(children, previousItems, -1);
        for (int row = firstVisibleRow(); row < pastVisibleRow(); ++row) {
            const auto& item = rows[static_cast<std::size_t>(row)];
            if (item.separator) continue;
            const auto entry = retained ? retainedRow(row) : std::nullopt;
            const auto* node = ab_find(menuAccessibility.get(), menuItemId(row));
            const auto area = node ? sequence::Rect{static_cast<float>(node->bounds.x),
                static_cast<float>(node->bounds.y), static_cast<float>(node->bounds.width),
                static_cast<float>(node->bounds.height)} : accessibleRowBounds(row);
            if (area.empty()) continue;
            ProducerClassicPopupItem* child = nil;
            for (id previous in previousItems)
                if ([previous isKindOfClass:ProducerClassicPopupItem.class]
                    && static_cast<ProducerClassicPopupItem*>(previous)->menuRow == row) {
                    child = static_cast<ProducerClassicPopupItem*>(previous);
                    break;
                }
            if (!child) child = [[[ProducerClassicPopupItem alloc] init] autorelease];
            child->menuRow = row;
            [child setAccessibilityParent:host];
            [child setAccessibilityRole:list ? NSAccessibilityRowRole : NSAccessibilityMenuItemRole];
            child->boundsInHost = NSMakeRect(area.x, area.y, area.width, area.height);
            const auto* label = node ? node->name : entry ? entry->label : item.caption.c_str();
            [child setAccessibilityLabel:[NSString stringWithUTF8String:label]];
            [child setAccessibilityEnabled:node ? !(node->state & AB_DISABLED)
                : inlineStyle || (entry ? entry->enabled : isEnabled(row))];
            [child setAccessibilitySelected:node ? (node->state & AB_SELECTED) != 0 : isSelected(row)];
            if (isSelected(row)) [selectedChildren addObject:child];
            child->expanded = node ? (node->state & AB_EXPANDED) != 0 : submenu && row == selected;
            if (child->expanded) [child setAccessibilityLinkedUIElements:@[submenu->host]];
            child->menuChecked = node ? (node->state & AB_CHECKED) != 0 : retained && !list && item.checked;
            child->checkedTitle = item.checked || (showCheckedValue && row == selectedOnOpen) ? checkedTitle : std::string{};
            if (inlineStyle) {
                [child setAccessibilityTitle:[NSString stringWithUTF8String:item.caption.c_str()]];
                if (inlineStyle->accessibleCells) {
                    auto* cells = [NSMutableArray array];
                    for (const auto& cell : inlineStyle->accessibleCells(row, rowBounds(row))) {
                        const auto visible = cell.bounds.intersect(area);
                        if (visible.empty()) continue;
                        auto* element = [[[ProducerClassicPopupItem alloc] init] autorelease];
                        [element setAccessibilityParent:child];
                        [element setAccessibilityRole:cell.checked ? NSAccessibilityCheckBoxRole
                            : cell.activate ? NSAccessibilityButtonRole : NSAccessibilityCellRole];
                        element->checkedCell = cell.checked;
                        if (cell.activate) {
                            element->choose = [this, action = cell.activate] {
                                [host.window makeFirstResponder:host];
                                action();
                                return true;
                            };
                        }
                        element->boundsInHost = NSMakeRect(visible.x, visible.y, visible.width, visible.height);
                        auto* caption = [NSString stringWithUTF8String:cell.text.c_str()];
                        [element setAccessibilityLabel:caption];
                        [element setAccessibilityTitle:caption];
                        [element setAccessibilityEnabled:YES];
                        [cells addObject:element];
                    }
                    [child setAccessibilityChildren:cells];
                }
                child->choose = [this, row] {
                    [host.window makeFirstResponder:host];
                    selectAndActivateRow(row);
                    return true;
                };
                const auto& help = item.enabled ? inlineStyle->availableTooltip : inlineStyle->unavailableTooltip;
                if (!help.empty() || inlineStyle->tooltipsForRows)
                    [host addToolTipRect:NSMakeRect(area.x, area.y, area.width, area.height) owner:host userData:nullptr];
                if (!help.empty())
                    [child setAccessibilityHelp:[NSString stringWithUTF8String:help.c_str()]];
            } else if (isEnabled(row)) {
                child->choose = [this, row] { return pressAccessibleMenuRow(row); };
            }
            [children addObject:child];
        }
        addAccessibleMenuEdge(children, previousItems, 1);
        if (hasScrollbar()) {
            auto* bar = [[[ProducerClassicPopupScrollBar alloc] init] autorelease];
            [bar setAccessibilityParent:host];
            [bar setAccessibilityRole:NSAccessibilityScrollBarRole];
            [bar setAccessibilityOrientation:NSAccessibilityOrientationVertical];
            [bar setAccessibilityEnabled:YES];
            if (inlineStyle && inlineStyle->scrollbarLabel)
                [bar setAccessibilityTitle:[NSString stringWithUTF8String:inlineStyle->scrollbarLabel]];
            const auto area = scrollbarBounds();
            bar->boundsInHost = NSMakeRect(area.x, area.y, area.width, area.height);
            bar->position = double(scrollOffset) / maximumOffset();
            bar->step = [this](int direction) { scrollTo(scrollOffset + direction * rowHeight); };
            [children addObject:bar];
        }
        [host setAccessibilityChildren:children];
        if (selectedChildren) [host setAccessibilitySelectedChildren:selectedChildren];
    }

    void paint(sequence::Painter& painter) {
        if (inlineStyle) painter.fill(inlineStyle->framed ? size : rowViewport(),
            inlineStyle->viewportColour.value_or(inlineStyle->row.background));
        else {
            painter.fill(size, standardMenu ? 0xffe4e4e4 : compactMenu ? 0xffa0a0a0 : 0xff757575);
            painter.fill({1, 1, size.width - 2, size.height - 2}, standardMenu ? 0xfff9f9f9 : 0xffffffff);
        }
        painter.clip(rowViewport(), [&] {
            for (int row = firstVisibleRow(); row < pastVisibleRow(); ++row) {
                const auto bounds = rowBounds(row);
                if (painter.dirty().intersect(bounds).empty()) continue;
                const auto& item = rows[static_cast<std::size_t>(row)];
                if (item.separator) {
                    const auto inset = standardMenu ? 6.0f : 3.0f;
                    painter.fill({bounds.x + inset, bounds.y + std::floor(bounds.height / 2), bounds.width - 2 * inset, 1},
                        standardMenu ? 0xffd7d7d7 : 0xffa0a0a0);
                    continue;
                }
                if (item.heading) {
                    painter.text({bounds.x + 14, bounds.y, bounds.width - 20, bounds.height}, item.caption,
                        sequence::Font::captionBold, item.textHeight, 0xff000000, sequence::TextAlignment::left, 0.7f, true);
                    continue;
                }
                const bool muted = muteParentHighlight && row == selected && item.enabled && !item.submenu.empty();
                const bool highlighted = isSelected(row) && !muted;
                if (inlineStyle) {
                    if (inlineStyle->paintRow) inlineStyle->paintRow(painter, bounds, row, highlighted);
                    else paintClassicChoiceRow(painter, bounds, item.caption, highlighted, item.enabled,
                             inlineStyle->row, item.textHeight);
                    continue;
                }
                if (highlighted) painter.fill(bounds, selectionColour);
                else if (muted) painter.fill(bounds, 0xfff0f0f0);
                const auto ink = isEnabled(row) ? (highlighted ? 0xffffffff : 0xff000000)
                    : list ? (highlighted ? 0xffd3d3d3 : 0xff696969) : 0xff808080;
                if (item.checked) {
                    const auto x = bounds.x + (standardMenu ? 12 : 4);
                    const auto y = bounds.y + std::floor(bounds.height / 2);
                    const sequence::Point check[]{ {x, y}, {x + 2, y + 3}, {x + 7, y - 3} };
                    painter.stroke(check, 1.25f, ink);
                } else if (!item.icon.empty()) {
                    const sequence::Rect icon{bounds.x + (compactMenu ? 5 : 11),
                        bounds.y + std::floor(bounds.height / 2) - 5, 10, 10};
                    if (item.enabled) painter.svg(icon, item.icon);
                    else painter.withOpacity(icon, 0.5f, [&] { painter.svg(icon, item.icon); });
                }
                if (!item.submenu.empty()) {
                    const auto y = bounds.y + std::floor(bounds.height / 2);
                    if (submenuChevron) {
                        const auto x = bounds.right() - 20;
                        const sequence::Point arrow[]{ {x, y - 3}, {x + 3, y}, {x, y + 3} };
                        painter.stroke(arrow, 1, ink);
                    } else {
                        const auto x = bounds.right() - (compactMenu ? 9 : 13);
                        const sequence::Point arrow[]{ {x, y - 4}, {x + 4, y}, {x, y + 4} };
                        painter.fillPolygon(arrow, ink);
                    }
                }
                if (standardMenu) {
                    sequence::Rect caption{bounds.x + 38, bounds.y, bounds.width - 65, bounds.height};
                    if (!item.shortcut.empty()) {
                        const auto width = std::ceil(painter.textWidth(item.shortcut, sequence::Font::caption, shortcutTextHeight)) + 2;
                        painter.text({caption.right() - width, caption.y, width, caption.height}, item.shortcut,
                            sequence::Font::caption, shortcutTextHeight, ink, sequence::TextAlignment::right);
                        caption.width -= width + 10;
                    }
                    painter.text(caption, item.caption, sequence::Font::caption, item.textHeight, ink,
                        sequence::TextAlignment::left, 0.7f, true);
                    continue;
                }
                if (alignSelectionWithAnchor && row == selectedOnOpen) {
                    static const auto check = sequence::bundledControlSvg("menu-check");
                    static const auto whiteCheck = [] {
                        auto svg = check;
                        if (const auto colour = svg.find("#000000"); colour != std::string::npos)
                            svg.replace(colour, 7, "#ffffff");
                        return svg;
                    }();
                    painter.svg({bounds.x + 4, bounds.y + std::floor(bounds.height / 2) - 4, 10, 8},
                        highlighted ? whiteCheck : check);
                }
                const auto listInset = compactListInsetFocus ? 3.0f : compactList ? 1.0f : 2.0f;
                const auto textLeft = compactMenu ? 18.0f : list ? listInset : 1.0f;
                const auto textRight = compactMenu ? 14.0f : list ? listInset : 0.0f;
                const sequence::Rect caption{bounds.x + textLeft, bounds.y,
                    bounds.width - textLeft - textRight, bounds.height};
                if (item.beatDivision) {
                    paintBeatDivision(painter, caption, *item.beatDivision, ink, item.textHeight);
                    if (highlighted)
                        paintClassicFocusDots(painter, {caption.x + 1, caption.y + 1, caption.width - 2, caption.height - 2}, ink);
                } else {
                    painter.text(caption, item.caption, sequence::Font::caption, item.textHeight, ink,
                                 sequence::TextAlignment::left, 1.0f, item.ellipsize);
                    if (highlighted && compactListInsetFocus)
                        paintClassicFocusDots(painter, {caption.x, caption.y + 1, caption.width, caption.height - 2}, ink);
                    else if (highlighted && compactList) paintClassicFocusDots(painter, bounds, 0xffb9dcf8);
                    else if (highlighted && keepSelectionOnEscape)
                        paintClassicFocusDots(painter, {bounds.x + 1, bounds.y, bounds.width - 2, bounds.height}, ink);
                }
            }
        });
        if (inlineStyle && inlineStyle->frameColour) {
            painter.outline(size, *inlineStyle->frameColour);
        } else if (inlineStyle && inlineStyle->framed) {
            const auto row = selected >= 0 && host.window.firstResponder == host
                ? rowBounds(selected).intersect(rowViewport()) : sequence::Rect{};
            const auto focus = row.width > 2 && row.height > 2
                ? sequence::Rect{row.x + 1, row.y + 1, row.width - 2, row.height - 2} : sequence::Rect{};
            paintClassicChoiceFrame(painter, size, focus);
        }
        paintMenuEdge(painter, -1);
        paintMenuEdge(painter, 1);
        if (hasScrollbar()) {
            const auto bar = scrollbarPaint();
            if (compactScrollbar) {
                paintCompactScrollbar(painter, bar);
            } else if (showScrollbarArrows) {
                paintScrollbar(painter, bar);
            } else {
                const auto thumb = bar.thumb.bounds;
                const sequence::Rect indicator{thumb.x + 1, thumb.y + 1, thumb.width - 2, thumb.height - 2};
                const auto endHeight = std::min(indicator.width, indicator.height);
                const auto colour = bar.thumb.hovered || bar.thumb.pressed ? 0xff72bbd7u : 0xff42a2c8u;
                painter.fill({indicator.x, indicator.y + endHeight / 2,
                              indicator.width, indicator.height - endHeight}, colour);
                painter.ellipse({indicator.x, indicator.y, indicator.width, endHeight}, colour);
                painter.ellipse({indicator.x, indicator.bottom() - endHeight, indicator.width, endHeight}, colour);
            }
        }
    }

    void dismiss(int row) {
        if (!host) return;
        const auto choice = row >= 0 && row < count() && isEnabled(row)
            ? rows[static_cast<std::size_t>(row)].id : 0;
        finish(choice);
    }

    void finish(int choice) {
        if (parentMenu) {
            if (choice) parentMenu->finish(choice);
            else parentMenu->closeSubmenu();
            return;
        }
        auto callback = std::move(complete);
        close();
        if (callback) callback(choice);
    }

    void closeSubmenu(bool restoreFocus = true) {
        submenu.reset();
        updateAccessibility();
        if (restoreFocus) announceMenuFocus();
    }

    bool showSubmenu(int row, bool keyboard) {
        if ((!standardMenu && !compactMenu) || row < 0 || row >= count() || !isEnabled(row)) return false;
        const auto& item = rows[static_cast<std::size_t>(row)];
        if (item.submenu.empty()) return false;
        setSelected(row);
        if (!submenu) {
            ClassicPopupOptions options{{}, rowHeight, item.submenuWidth, 0, selectionColour, failureVariable,
                standardMenu ? ClassicPopupStyle::standardMenu : ClassicPopupStyle::compactMenu};
            options.canActivate = canActivate;
            options.accessibilityLabel = item.caption;
            options.surfaceName = surfaceName;
            options.checkedTitle = checkedTitle;
            options.submenuChevron = submenuChevron;
            options.shortcutTextHeight = shortcutTextHeight;
            options.menuPadding = submenuPadding;
            options.submenuPadding = submenuPadding;
            options.muteParentHighlight = muteParentHighlight;
            options.retainedMenu = retained != nullptr;
            options.bridgeMenuAccessibility = menuAccessibility != nullptr;
            auto child = std::make_unique<Window>(options, item.submenu, nullptr, this);
            if (!child->open(host, options, screenBounds(rowBounds(row)))) return true;
            submenu = std::move(child);
            updateAccessibility();
            submenu->announceMenuOpened();
        }
        if (keyboard && submenu->selected < 0) submenu->navigate(1);
        return true;
    }

    void activate(int row, bool keyboard) {
        if (retained && row >= 0 && !uic_activate(retained->ui.get(), retained->items[static_cast<std::size_t>(row)])) return;
        if (!showSubmenu(row, keyboard)) dismiss(row);
    }

    void setSelected(int row, bool mouseClick = false) {
        if (multipleSelection()) {
            selectListRows(row, false, false);
            return;
        }
        if (selected == row) return;
        if (commitOnSelectionChange && row >= 0 && isEnabled(row)) {
            dismiss(row);
            return;
        }
        const auto previous = selected;
        const auto oldOffset = scrollOffset;
        if (submenu) closeSubmenu(false);
        selected = row;
        const auto firstWhole = (scrollOffset + rowHeight - 1) / rowHeight;
        const auto lastWhole = (scrollOffset + viewportHeight() - 1) / rowHeight;
        const auto rowsOnScreen = lastWhole - firstWhole;
        if (list && selected >= lastWhole && selected >= previous + rowsOnScreen
            && rowsOnScreen < count() - 1 && !mouseClick)
            scrollOffset = std::min(selected * rowHeight, maximumOffset());
        else
            ensureSelectedVisible();
        if (retained) {
            if (oldOffset != scrollOffset) updateRetainedScroll();
            uic_set_focus(retained->ui.get(), selected >= 0 ? retained->items[static_cast<std::size_t>(selected)] : UIC_NONE);
        }
        if (oldOffset != scrollOffset) {
            surface.invalidate(size);
            updateAccessibility();
            publishListScroll(oldOffset);
        } else {
            if (previous >= 0) surface.invalidate(rowBounds(previous));
            if (selected >= 0) surface.invalidate(rowBounds(selected));
            if (menuAccessibility || clippedMenu || !rowOffsets.empty() || listClip) updateAccessibility();
            else {
                const auto* children = [host accessibilityChildren];
                if (previous >= firstVisibleRow() && previous < pastVisibleRow())
                    [children[static_cast<NSUInteger>(previous - firstVisibleRow())] setAccessibilitySelected:NO];
                if (selected >= firstVisibleRow() && selected < pastVisibleRow())
                    [children[static_cast<NSUInteger>(selected - firstVisibleRow())] setAccessibilitySelected:isSelected(selected)];
            }
            NSAccessibilityPostNotification(host, NSAccessibilitySelectedChildrenChangedNotification);
        }
        if (selected >= 0) announceMenuFocus();
        if (listSelection) listSelection(row);
        else if (row >= 0 && isEnabled(row)) {
            // Updating the owner can also close this popup.
            if (auto callback = onSelectionChange) callback(rows[static_cast<std::size_t>(row)].id);
        }
    }

    void selectListRows(int row, bool extend, bool toggle) {
        if (row < 0 || row >= count()) return;
        keyboardRange.reset();
        if (toggle && selection.erase(row) != 0) {
            if (selected == row) selected = selection.empty() ? -1 : *selection.begin();
        } else {
            if (extend && selected >= 0) {
                const auto [first, last] = std::minmax(selected, row);
                for (auto index = first; index <= last; ++index) selection.insert(index);
            } else if (!toggle) selection.clear();
            selection.insert(row);
            selected = row;
        }
        publishListSelection();
    }

    void selectKeyboardRange(int row) {
        if (row == selected) return;
        if (!keyboardRange) keyboardRange = KeyboardRange{selected, selection};
        selection = keyboardRange->initial;
        const auto [first, last] = std::minmax(keyboardRange->anchor, row);
        for (auto index = first; index <= last; ++index) selection.insert(index);
        selected = row;
        publishListSelection();
    }

    void publishListSelection() {
        const auto previous = scrollOffset;
        ensureSelectedVisible();
        if (previous != scrollOffset) updateRetainedScroll();
        surface.invalidate(size);
        updateAccessibility();
        NSAccessibilityPostNotification(host, NSAccessibilitySelectedChildrenChangedNotification);
        publishListScroll(previous);
        if (listSelection) listSelection(selected);
    }

    bool voiceOverMenu() const { return retained && !list && NSWorkspace.sharedWorkspace.voiceOverEnabled; }

    bool isMenuCommand(int row) const {
        if (row < 0 || row >= count()) return false;
        const auto& item = rows[static_cast<std::size_t>(row)];
        return !item.separator && !item.heading;
    }

    void navigate(int step) {
        if (list) {
            setSelected(std::clamp(selected + step, 0, count() - 1));
            return;
        }
        const auto includeDisabled = voiceOverMenu();
        auto row = selected;
        if (row < 0) row = step > 0 ? firstVisibleRow() - 1 : pastVisibleRow();
        for (int visited = 0; visited < count(); ++visited) {
            row = (row + step + count()) % count();
            if (rows[static_cast<std::size_t>(row)].enabled || (includeDisabled && isMenuCommand(row))) {
                setSelected(row);
                return;
            }
        }
    }

    int rowAt(NSPoint p) const {
        if (listClip && !contains(*listClip, p)) return -1;
        if (retained) return retained->rowAt(p);
        if (!contains(rowViewport(), p)) return -1;
        return rowAtOffset(static_cast<int>(p.y - padding + scrollOffset));
    }

    int enabledRowAt(NSPoint p) const {
        if (menuEdgeAt(p) != 0) return -1;
        const auto row = rowAt(p);
        return row >= 0 && row < count() && isEnabled(row) ? row : -1;
    }

    static bool contains(sequence::Rect box, NSPoint point) {
        return NSPointInRect(point, NSMakeRect(box.x, box.y, box.width, box.height));
    }

    enum class ScrollControl { none, up, down, thumb, pageUp, pageDown };

    int scrollbarWidth() const { return compactScrollbar || (inlineStyle && inlineStyle->classicScrollbar) ? 17 : 8; }

    sequence::Rect scrollbarBounds() const {
        const auto width = static_cast<float>(scrollbarWidth());
        if (inlineStyle && !inlineStyle->framed) return {size.width - width, 0, width, size.height};
        return {size.width - 1 - width, 1, width, static_cast<float>(viewportHeight())};
    }

    ScrollbarPaint scrollbarPaint() const {
        const auto bar = scrollbarBounds();
        const auto classic = inlineStyle && inlineStyle->classicScrollbar;
        const auto buttonHeight = inlineStyle ? bar.width + (classic ? 2 : 0) : showScrollbarArrows
            ? static_cast<float>(std::min(compactScrollbar ? 19 : 10, (viewportHeight() - 2) / 2)) : 0.0f;
        const sequence::Rect track{bar.x, bar.y + buttonHeight, bar.width, bar.height - 2 * buttonHeight};
        const auto proportion = inlineStyle ? static_cast<float>(viewportHeight()) / (count() * rowHeight)
                                            : static_cast<float>(visibleRows) / count();
        auto thumbSize = std::round(proportion * track.height);
        const auto minimumThumb = compactScrollbar ? 12.0f : classic ? 2 * bar.width : 16.0f;
        if (thumbSize < minimumThumb) thumbSize = std::min(minimumThumb, track.height - 1);
        const auto thumbStart = track.y + std::round((track.height - thumbSize) * scrollOffset / maximumOffset());
        const auto part = [&](sequence::Rect bounds, ScrollControl control) {
            return ScrollbarPart{bounds, scrollHover == control, scrollPress == control};
        };
        return {track, part({track.x, thumbStart, track.width, thumbSize}, ScrollControl::thumb),
                {part({bar.x, bar.y, bar.width, buttonHeight}, ScrollControl::up),
                 part({bar.x, bar.bottom() - buttonHeight, bar.width, buttonHeight}, ScrollControl::down)}};
    }

    ScrollControl scrollControlAt(NSPoint point) const {
        if (!hasScrollbar() || !contains(scrollbarBounds(), point)) return ScrollControl::none;
        const auto bar = scrollbarPaint();
        if (contains(bar.arrows[0].bounds, point)) return ScrollControl::up;
        if (contains(bar.arrows[1].bounds, point)) return ScrollControl::down;
        if (contains(bar.thumb.bounds, point)) return ScrollControl::thumb;
        return point.y < bar.thumb.bounds.y ? ScrollControl::pageUp : ScrollControl::pageDown;
    }

    void publishListScroll(int previous) {
        if (previous != scrollOffset && inlineStyle && inlineStyle->onScroll)
            inlineStyle->onScroll(scrollOffset);
    }

    void scrollTo(int offset, bool notify = true) {
        const auto next = std::clamp(offset, 0, maximumOffset());
        if (next == scrollOffset) return;
        const auto previous = scrollOffset;
        if (retained && submenu) closeSubmenu();
        scrollOffset = next;
        if (!list) selected = -1;
        if (retained) {
            updateRetainedScroll();
            uic_set_focus(retained->ui.get(), UIC_NONE);
        }
        surface.invalidate(size);
        updateAccessibility();
        if (notify) publishListScroll(previous);
    }

    void setMenuEdgeScroll(int direction) {
        if (menuEdgeDirection == direction) return;
        menuEdgeDirection = direction;
        if (menuEdgeTimer) [std::exchange(menuEdgeTimer, nil) invalidate];
        if (direction == 0) return;
        auto* const owner = this;
        menuEdgeTimer = [NSTimer timerWithTimeInterval:.05 repeats:YES block:^(NSTimer*) {
            owner->scrollTo(owner->scrollOffset + direction * owner->rowHeight);
            if (owner->menuEdgeBounds(direction).empty()) owner->finishMenuEdgeScroll(direction);
        }];
        [[NSRunLoop mainRunLoop] addTimer:menuEdgeTimer forMode:NSRunLoopCommonModes];
    }

    void finishMenuEdgeScroll(int direction) {
        setMenuEdgeScroll(0);
        if (!voiceOverMenu()) return;
        // The VoiceOver cursor can move the pointer onto an edge that scrolls out of view.
        const auto first = firstVisibleRow();
        const auto end = pastVisibleRow();
        for (int row = direction < 0 ? first : end - 1; row >= first && row < end; row -= direction) {
            if (isMenuCommand(row) && !accessibleRowBounds(row).empty()) {
                setSelected(row);
                return;
            }
        }
    }

    void setScrollHover(ScrollControl hover) {
        if (scrollHover == hover) return;
        scrollHover = hover;
        surface.invalidate(scrollbarBounds());
    }

    void refreshActivation() {
        const auto enabled = !canActivate || canActivate();
        if (enabled == activationEnabled) return;
        activationEnabled = enabled;
        if (retained) {
            if (!enabled && submenu) closeSubmenu();
            for (std::size_t row = 0; row < rows.size(); ++row)
                uic_set_enabled(retained->ui.get(), retained->items[row], enabled && rows[row].enabled);
        }
        surface.invalidate(rowViewport());
        updateAccessibility();
    }

    static bool isArrow(ScrollControl control) { return control == ScrollControl::up || control == ScrollControl::down; }

    void stepScrollbar(ScrollControl control) {
        const auto direction = control == ScrollControl::up || control == ScrollControl::pageUp ? -1 : 1;
        scrollTo(scrollOffset + direction * (isArrow(control) ? rowHeight : viewportHeight()));
    }

    void stopScrollRepeat() {
        if (scrollRepeat) [std::exchange(scrollRepeat, nil) invalidate];
    }

    void scheduleScrollRepeat(double delay) {
        auto* const owner = this;
        scrollRepeat = [NSTimer timerWithTimeInterval:delay repeats:NO block:^(NSTimer*) {
            owner->scrollRepeat = nil;
            if (owner->scrollPress == owner->scrollControlAt(owner->scrollPoint)) {
                owner->stepScrollbar(owner->scrollPress);
                owner->didRepeatScroll = true;
            }
            owner->scheduleScrollRepeat(isArrow(owner->scrollPress) ? .05 : .04);
        }];
        [[NSRunLoop mainRunLoop] addTimer:scrollRepeat forMode:NSRunLoopCommonModes];
    }

    void pressScrollbar(ScrollControl control, NSPoint point) {
        scrollPress = control;
        scrollPoint = point;
        didRepeatScroll = false;
        dragOrigin = point.y;
        dragOffset = scrollOffset;
        if (isArrow(control)) {
            scheduleScrollRepeat(.1);
        } else if (control != ScrollControl::thumb) {
            stepScrollbar(control);
            scheduleScrollRepeat(.4);
        }
        surface.invalidate(scrollbarBounds());
    }

    bool handleScrollbarMove(NSEventType type, NSPoint point) {
        if (!hasScrollbar()) return false;
        scrollPoint = point;
        setScrollHover(scrollControlAt(point));
        if (scrollPress == ScrollControl::none) return false;
        if (type == NSEventTypeLeftMouseDragged && scrollPress == ScrollControl::thumb) {
            const auto bar = scrollbarPaint();
            const auto travel = bar.track.height - bar.thumb.bounds.height;
            if (travel > 0) scrollTo(dragOffset + static_cast<int>(std::round((point.y - dragOrigin) * maximumOffset() / travel)));
        }
        if (type == NSEventTypeLeftMouseUp) {
            stopScrollRepeat();
            if (!didRepeatScroll && isArrow(scrollPress) && scrollPress == scrollControlAt(point)) stepScrollbar(scrollPress);
            scrollPress = ScrollControl::none;
            surface.invalidate(scrollbarBounds());
        }
        return type == NSEventTypeLeftMouseDragged || type == NSEventTypeLeftMouseUp;
    }

    void scrollWithWheel(NSEvent* event, NSPoint point) {
        if (!list) {
            scrollTo(scrollOffset + (event.scrollingDeltaY < 0 ? rowHeight : -rowHeight));
            return;
        }
        if (event.modifierFlags & (NSEventModifierFlagOption | NSEventModifierFlagControl | NSEventModifierFlagCommand)) return;
        const bool overBar = hasScrollbar() && contains(scrollbarBounds(), point);
        const double wheel = event.hasPreciseScrollingDeltas ? event.scrollingDeltaY * (0.5 / 256) : event.deltaY * (10.0 / 256);
        const double scaled = wheel * (overBar ? 10 : 14);
        const auto delta = overBar ? std::copysign(std::max(1.0, std::abs(scaled)), scaled) * rowHeight
                                   : std::copysign(std::max(1.0, std::abs(scaled * rowHeight)), scaled);
        if (scaled != 0) scrollTo(scrollOffset - static_cast<int>(std::round(delta)));
    }

    bool handleListKey(unsigned keyCode, NSEventModifierFlags modifiers = 0) {
        if (rows.empty()) return false;
        const auto choose = [this, modifiers, keyCode](int row) {
            row = std::clamp(row, 0, count() - 1);
            const bool extend = (modifiers & NSEventModifierFlagShift) != 0;
            if (!multipleSelection()) setSelected(row);
            else if (inlineStyle->reversibleKeyboardRange && extend && selected >= 0 && (keyCode == 125 || keyCode == 126))
                selectKeyboardRange(row);
            else selectListRows(row, extend, false);
        };
        if (multipleSelection() && keyCode == 0 && (modifiers & NSEventModifierFlagDeviceIndependentFlagsMask) == NSEventModifierFlagCommand) {
            selected = 0;
            selectListRows(count() - 1, true, false);
            return true;
        }
        switch (keyCode) {
            case 125: choose(selected + 1); return true;
            case 126: choose(selected - 1); return true;
            case 115: choose(0); return true;
            case 119: choose(count() - 1); return true;
            case 116: case 121:
                choose(std::max(0, selected) + (keyCode == 116 ? -visibleRows : visibleRows));
                return true;
            default: return false;
        }
    }

    bool handleRowDrag(NSEventType type, NSPoint point) {
        using Phase = ClassicChoiceList::RowDrag::Phase;
        if (!rowGesture || (type != NSEventTypeLeftMouseDragged && type != NSEventTypeLeftMouseUp)) return false;
        const auto ending = type == NSEventTypeLeftMouseUp;
        const auto first = !rowGesture->started;
        if (first && (ending || std::hypot(point.x - rowGesture->origin.x, point.y - rowGesture->origin.y) < 3)) {
            if (ending) rowGesture.reset();
            return false;
        }
        const auto row = rowGesture->row;
        const auto start = rowGesture->origin;
        if (ending) rowGesture.reset();
        else rowGesture->started = true;
        const auto screen = NativeAppKitWindow::viewBoundsOnScreen(host,
            {static_cast<float>(point.x),static_cast<float>(point.y),1,1});
        const auto bounds = NativeAppKitWindow::viewBoundsOnScreen(host,rowBounds(row).intersect(rowViewport()));
        const auto origin = NativeAppKitWindow::viewBoundsOnScreen(host,
            {static_cast<float>(start.x),static_cast<float>(start.y),1,1});
        inlineStyle->onRowDrag({ending ? Phase::end : first ? Phase::begin : Phase::move,row,{screen.x,screen.y},bounds,
            {origin.x,origin.y}});
        return true;
    }

    bool handleListEvent(NSEvent* event) {
        const auto point = [host convertPoint:event.locationInWindow fromView:nil];
        if (handleRowDrag(event.type,point)) return true;
        const auto contextClick = event.type == NSEventTypeRightMouseDown
            || (event.type == NSEventTypeLeftMouseDown && (event.modifierFlags & NSEventModifierFlagControl));
        if (contextClick && inlineStyle->onContextMenu) {
            const auto row = enabledRowAt(point);
            if (row < 0 && !(inlineStyle->contextMenuOnBackground && contains(rowViewport(),point))) return false;
            [host.window makeFirstResponder:host];
            if (row >= 0) {
                if (multipleSelection() && !selection.contains(row)) selectListRows(row, false, false);
                else if (!multipleSelection()) setSelected(row);
            }
            const auto anchor = NativeAppKitWindow::viewBoundsOnScreen(
                host, {static_cast<float>(point.x), static_cast<float>(point.y), 1, 1});
            inlineStyle->onContextMenu(row, {anchor.x, anchor.y});
            return true;
        }
        switch (event.type) {
            case NSEventTypeLeftMouseDown: {
                [host.window makeFirstResponder:host];
                rowGesture.reset();
                const auto control = scrollControlAt(point);
                if (control != ScrollControl::none) pressScrollbar(control, point);
                else if (const auto row = rowAt(point); row >= 0 && row < count()) {
                    const auto flags = event.modifierFlags;
                    if (!contextClick && inlineStyle->onRowDrag && isEnabled(row)) rowGesture = RowGesture{row,point};
                    if (multipleSelection()) selectListRows(row, (flags & NSEventModifierFlagShift) != 0,
                        (flags & NSEventModifierFlagCommand) != 0);
                    else if (isEnabled(row) && inlineStyle->onRowClick) {
                        const auto action = inlineStyle->onRowClick;
                        setSelected(row, true);
                        action(row, {static_cast<float>(point.x), static_cast<float>(point.y)});
                    } else if (inlineStyle->activateOnSingleClick) selectAndActivateRow(row);
                    else setSelected(row,true);
                }
                return true;
            }
            case NSEventTypeKeyDown: {
                const auto modifiers = event.modifierFlags
                    & (NSEventModifierFlagShift | NSEventModifierFlagControl | NSEventModifierFlagOption | NSEventModifierFlagCommand);
                if (inlineStyle->documentKeyLoop && event.keyCode == 48 && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) {
                    NativeAppKitWindow::focusSiblingView(host, modifiers != 0);
                    return true;
                }
                if ((event.keyCode == 36 || event.keyCode == 76) && inlineStyle->onActivate
                    && selected >= 0 && isEnabled(selected)) {
                    auto action = inlineStyle->onActivate;
                    action(selected);
                    return true;
                }
                return (multipleSelection() || inlineStyle->singleSelectionKeyboard)
                    && handleListKey(event.keyCode, event.modifierFlags);
            }
            case NSEventTypeLeftMouseUp:
                if (handleScrollbarMove(event.type, point)) return true;
                if (event.clickCount == 2 && inlineStyle->onDoubleClick) {
                    const auto row = enabledRowAt(point);
                    if (row >= 0) {
                        const auto action = inlineStyle->onDoubleClick;
                        action(row);
                        return true;
                    }
                }
                return false;
            case NSEventTypeScrollWheel: {
                const auto flags = event.modifierFlags;
                const auto skip = NSEventModifierFlagOption | NSEventModifierFlagControl | NSEventModifierFlagCommand;
                if (inlineStyle->onWheel && !(flags & skip)) {
                    const auto precise = event.hasPreciseScrollingDeltas;
                    const auto scale = precise ? 0.5f / 256.0f : 10.0f / 256.0f;
                    const auto x = static_cast<float>(precise ? event.scrollingDeltaX : event.deltaX) * scale;
                    const auto y = static_cast<float>(precise ? event.scrollingDeltaY : event.deltaY) * scale;
                    if (inlineStyle->onWheel(x, y, (flags & NSEventModifierFlagShift) != 0)) return true;
                }
                if (!hasScrollbar()) return false;
                scrollWithWheel(event, point);
                return true;
            }
            default:
                return handleScrollbarMove(event.type, point);
        }
    }

    void selectAndActivateRow(int row) {
        auto action = isEnabled(row) ? inlineStyle->onActivate : std::function<void(int)>{};
        setSelected(row, true);
        if (action) action(row);
    }

    Window* menuAt(NSPoint point) {
        if (submenu)
            if (auto* child = submenu->menuAt(point)) return child;
        const bool inside = retained ? retained->containsScreenPoint(point) : NSPointInRect(point, screenBounds(size));
        return inside ? this : nullptr;
    }

    NSEvent* routeEvent(NSEvent* event) {
        const auto type = event.type;
        if (menuBarNavigation.pointer && (type == NSEventTypeMouseMoved || type == NSEventTypeLeftMouseDragged
            || type == NSEventTypeLeftMouseDown)) {
            const auto point = event.window ? [event.window convertPointToScreen:event.locationInWindow] : NSEvent.mouseLocation;
            if (!menuAt(point) && menuBarNavigation.pointer(
                    {static_cast<float>(point.x), static_cast<float>(NSMaxY(NSScreen.screens.firstObject.frame) - point.y)},
                    type == NSEventTypeLeftMouseDown)) return nil;
        }
        if (!submenu) return handleEvent(event);
        if (event.type == NSEventTypeKeyDown) {
            if (escapeClosesMenu && event.keyCode == 53) {
                dismiss(-1);
                return nil;
            }
            return submenu->routeEvent(event);
        }
        const auto point = event.window ? [event.window convertPointToScreen:event.locationInWindow] : NSEvent.mouseLocation;
        if (auto* child = submenu->menuAt(point)) return child->handleEvent(event);
        return handleEvent(event);
    }

    NSEvent* handleEvent(NSEvent* event) {
        auto* ownerWindow = host.window;
        if (!ownerWindow) {
            dismiss(-1);
            return event;
        }
        const auto type = event.type;
        refreshActivation();
        if (type == NSEventTypeKeyDown) {
            setMenuEdgeScroll(0);
            if (rows.empty()) {
                if (event.keyCode == 53) dismiss(-1);
                return nil;
            }
            switch (event.keyCode) {
                case 53: dismiss(keepSelectionOnEscape && selected != selectedOnOpen ? selected : -1); return nil;
                case 36: case 76:
                    if (!list || (selected >= 0 && isEnabled(selected))) activate(selected, true);
                    return nil;
                case 49:
                    if (!list) activate(selected, true);
                    return nil;
                case 123:
                    if (parentMenu) { parentMenu->closeSubmenu(); return nil; }
                    if (menuBarNavigation.next) { menuBarNavigation.next(-1); return nil; }
                    return event;
                case 124:
                    if (showSubmenu(selected, true)) return nil;
                    if (menuBarNavigation.next) { menuBarNavigation.next(1); return nil; }
                    return event;
                case 125: navigate(1); return nil;
                case 126: navigate(-1); return nil;
                case 115:
                    if (auto home = onHome; home && isEnabled(0)) {
                        const auto firstChoice = rows.front().id;
                        setSelected(0);
                        home(firstChoice);
                        return nil;
                    }
                    if (list) { setSelected(0); return nil; }
                    return event;
                case 119: if (list) { setSelected(count() - 1); return nil; } return event;
                case 116: case 121:
                    if (!list) return event;
                    setSelected(std::clamp(std::max(0, selected) + (event.keyCode == 116 ? -visibleRows : visibleRows), 0, count() - 1));
                    return nil;
                default: return event;
            }
        }
        const bool eventInOwner = event.window == ownerWindow;
        const auto point = eventInOwner ? event.locationInWindow : [ownerWindow convertPointFromScreen:NSEvent.mouseLocation];
        const auto local = [host convertPoint:point fromView:nil];
        if (type == NSEventTypeMouseMoved || type == NSEventTypeMouseEntered || type == NSEventTypeMouseExited
            || type == NSEventTypeLeftMouseDragged || type == NSEventTypeLeftMouseUp) {
            if (type == NSEventTypeLeftMouseDragged) ignoreOpeningMouseUp = false;
            if (type == NSEventTypeLeftMouseUp && std::exchange(ignoreOpeningMouseUp, false)) return event;
            if (handleScrollbarMove(type, local)) return nil;
            setMenuEdgeScroll(menuEdgeAt(local));
            const auto row = enabledRowAt(local);
            if (type == NSEventTypeLeftMouseUp) {
                if (row >= 0) {
                    activate(row, false);
                    return nil;
                }
            } else if (!list) {
                // Installing a tracking area can emit an enter event before the pointer moves.
                if (initialPointer && NSEqualPoints(*initialPointer, NSEvent.mouseLocation)) return event;
                initialPointer.reset();
                const bool inside = NSPointInRect(local, host.bounds);
                const bool trackSelection = inside || mouseWasInMenu;
                mouseWasInMenu = inside;
                if (trackSelection && (inside || !submenu)) {
                    auto focusRow = row;
                    if (focusRow < 0 && menuEdgeAt(local) == 0 && voiceOverMenu()) {
                        const auto hovered = rowAt(local);
                        if (isMenuCommand(hovered)) focusRow = hovered;
                    }
                    if (!showSubmenu(focusRow, false)) setSelected(focusRow);
                }
            }
            return event;
        }
        if (!eventInOwner || (!panel && !NSPointInRect(local, host.bounds))) {
            if (type == NSEventTypeLeftMouseDown || type == NSEventTypeRightMouseDown) {
                dismiss(-1);
                return nil;
            }
            return event;
        }
        if (type == NSEventTypeScrollWheel && event.scrollingDeltaY != 0) {
            scrollWithWheel(event, local);
            return nil;
        }
        if (type == NSEventTypeLeftMouseDown) {
            ignoreOpeningMouseUp = false;
            initialPointer.reset();
            const auto control = scrollControlAt(local);
            if (control != ScrollControl::none) pressScrollbar(control, local);
            else setSelected(list ? rowAt(local) : enabledRowAt(local), true);
        }
        return nil;
    }

    std::vector<ClassicPopupItem> rows;
    std::function<void(int)> complete;
    std::function<bool()> canActivate;
    std::function<void(int)> onHome;
    std::function<void(int)> onSelectionChange;
    std::string checkedTitle;
    std::function<void(int)> listSelection;
    std::optional<ClassicChoiceList::Style> inlineStyle;
    Window* parentMenu = nullptr;
    const char* failureVariable = nullptr;
    const char* surfaceName = nullptr;
    bool submenuChevron = false;
    float shortcutTextHeight = 12;
    int submenuPadding = 2;
    bool muteParentHighlight = false;
    bool escapeClosesMenu = false;
    ClassicMenuBarNavigation menuBarNavigation;
    std::unique_ptr<Window> submenu;
    std::unique_ptr<RetainedMenuPanel> retained;
    std::string menuAccessibleName;
    std::unique_ptr<ab_bridge, decltype(&ab_destroy)> menuAccessibility{nullptr, ab_destroy};
    sequence::View surface;
    std::optional<sequence::Rect> listClip;
    sequence::Rect size;
    NSPanel* panel = nil;
    ProducerClassicPopupView* host = nil;
    id monitor = nil;
    id resign = nil;
    id parentClosing = nil;
    id dismissMenus = nil;
    int rowHeight = 0;
    std::vector<int> rowOffsets;
    int padding = 1;
    int sideBorder = 0;
    int trailingInset = 0;
    int scrollOffset = 0;
    struct RowGesture { int row; NSPoint origin; bool started = false; };
    std::optional<RowGesture> rowGesture;
    int visibleRows = 0;
    int selected = -1;
    int selectedOnOpen = -1;
    std::set<int> selection;
    struct KeyboardRange {
        int anchor;
        std::set<int> initial;
    };
    std::optional<KeyboardRange> keyboardRange;
    std::uint32_t selectionColour = 0;
    bool compactMenu = false;
    bool standardMenu = false;
    bool compactList = false;
    bool compactListInsetFocus = false;
    bool list = false;
    bool clippedMenu = false;
    bool alignSelectionWithAnchor = false;
    bool showCheckedValue = false;
    bool ignoreOpeningMouseUp = false;
    std::optional<NSPoint> initialPointer;
    bool showScrollbarArrows = true;
    bool compactScrollbar = false;
    bool commitOnSelectionChange = false;
    bool keepSelectionOnEscape = false;
    bool activationEnabled = true;
    bool accessibilityMenuOpen = false;
    bool mouseWasInMenu = false;
    ScrollControl scrollHover = ScrollControl::none;
    ScrollControl scrollPress = ScrollControl::none;
    CGFloat dragOrigin = 0;
    int dragOffset = 0;
    NSTimer* scrollRepeat = nil;
    NSTimer* menuEdgeTimer = nil;
    int menuEdgeDirection = 0;
    NSPoint scrollPoint = NSZeroPoint;
    bool didRepeatScroll = false;
};

ClassicChoicePopup::ClassicChoicePopup() = default;
ClassicChoicePopup::~ClassicChoicePopup() = default;

bool ClassicChoicePopup::open(void* parentView, ClassicPopupOptions options, std::vector<ClassicPopupItem> items,
                              std::function<void(int)> onClose) {
    auto next = std::make_unique<Window>(options, std::move(items), std::move(onClose));
    if (!next->open(static_cast<NSView*>(parentView), options)) return false;
    window = std::move(next);
    window->announceMenuOpened();
    return true;
}

bool ClassicChoicePopup::visible() const { return window && window->host; }
bool ClassicChoicePopup::embedded() const { return visible() && !window->panel; }
void* ClassicChoicePopup::accessibilityFocusedItem() const { return visible() ? window->accessibilityFocusedItem() : nil; }
bool ClassicChoicePopup::writePNG(const char* path) const {
    if (!visible()) return false;
    auto* level = window.get();
    while (level->submenu) level = level->submenu.get();
    return level->surface.writePNG(path);
}
void ClassicChoicePopup::close() { window.reset(); }
void ClassicChoicePopup::dismissOpenMenus() {
    [[NSNotificationCenter defaultCenter] postNotificationName:classicMenusDismissNotification object:nil];
}

ClassicChoiceList::ClassicChoiceList(Style style, std::function<void(int)> onSelection)
    : window(std::make_unique<ClassicChoicePopup::Window>(std::move(style), std::move(onSelection))) {}
ClassicChoiceList::~ClassicChoiceList() = default;
bool ClassicChoiceList::attach(void* parent, sequence::Rect frame) {
    return window->attachList(static_cast<NSView*>(parent), frame);
}
void ClassicChoiceList::setFrame(sequence::Rect frame) { window->setListFrame(frame); }
void ClassicChoiceList::setContentClip(std::optional<sequence::Rect> clip) { window->setListClip(clip); }
void ClassicChoiceList::detach() { window->close(); }
void ClassicChoiceList::setItems(std::vector<ClassicPopupItem> items, int selectedRow, bool revealSelection) {
    window->setListItems(std::move(items), selectedRow, revealSelection);
}
void ClassicChoiceList::setSelectedRow(int row, bool revealSelection) {
    if (window->multipleSelection()) return;
    const auto previous = window->scrollOffset;
    window->selected = row >= 0 && row < window->count() ? row : -1;
    if (revealSelection && window->host) window->ensureSelectedVisible();
    refreshPresentation();
    window->publishListScroll(previous);
}
void ClassicChoiceList::setSelectedRows(const std::vector<int>& rows, bool revealSelection) {
    if (!window->multipleSelection()) return;
    const auto previous = window->scrollOffset;
    window->selection.clear();
    for (int row : rows)
        if (row >= 0 && row < window->count()) window->selection.insert(row);
    window->selected = window->selection.empty() ? -1 : *window->selection.begin();
    window->keyboardRange.reset();
    if (window->host && revealSelection && window->selected >= 0) window->ensureSelectedVisible();
    refreshPresentation();
    window->publishListScroll(previous);
}
void ClassicChoiceList::refreshPresentation() {
    if (!window->host) return;
    window->updateAccessibility();
    window->surface.invalidate(window->size);
}
int ClassicChoiceList::selectedRow() const { return window->selected; }
std::vector<int> ClassicChoiceList::selectedRows() const {
    if (window->multipleSelection()) return {window->selection.begin(), window->selection.end()};
    return window->selected < 0 ? std::vector<int>{} : std::vector<int>{window->selected};
}
bool ClassicChoiceList::handleKey(unsigned keyCode) { return window->handleListKey(keyCode); }
void ClassicChoiceList::scrollToEnd() { window->scrollTo(window->maximumOffset()); }
void ClassicChoiceList::setScrollOffset(int offset) { window->scrollTo(offset, false); }
void ClassicChoiceList::focus() { [window->host.window makeFirstResponder:window->host]; }
bool ClassicChoiceList::hasKeyboardFocus() const {
    return NativeAppKitWindow::viewHasKeyboardFocus(window->host);
}
void* ClassicChoiceList::nativeView() const { return window->host; }

}
