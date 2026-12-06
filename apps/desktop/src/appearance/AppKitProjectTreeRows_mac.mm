#import <AppKit/AppKit.h>

#include "AppKitProjectTreeRows.h"
#include "../sequence/SequenceView.h"

#include <cmath>
#include <optional>
#include <utility>

namespace {

desktop::sequence::Point screenPoint(NSEvent* event) {
    const auto point = event.window ? [event.window convertPointToScreen:event.locationInWindow] : NSEvent.mouseLocation;
    const auto top = NSMaxY(NSScreen.screens.firstObject.frame);
    return {static_cast<float>(point.x), static_cast<float>(top - point.y)};
}

NSRect rect(desktop::sequence::Rect frame) {
    return NSMakeRect(frame.x, frame.y, frame.width, frame.height);
}

NSString* text(const std::string& value) {
    return [NSString stringWithUTF8String:value.c_str()];
}

std::optional<desktop::AppKitProjectTreeRows::Key> treeKey(NSEvent* event) {
    using Key = desktop::AppKitProjectTreeRows::Key;
    const auto keys = NSEventModifierFlagCommand | NSEventModifierFlagControl | NSEventModifierFlagOption |
                      NSEventModifierFlagShift;
    const auto modifiers = event.modifierFlags & keys;
    const auto code = event.keyCode;
    if (modifiers == NSEventModifierFlagShift) {
        if (code == 109) return Key::menu;
        if (code == 125) return Key::down;
        if (code == 126) return Key::up;
        return std::nullopt;
    }
    if (modifiers) return std::nullopt;
    switch (code) {
        case 122: return Key::help;
        case 120: return Key::rename;
        case 51: case 117: return Key::erase;
        case 36: case 76: return Key::enter;
        case 123: return Key::left;
        case 124: return Key::right;
        case 125: return Key::down;
        case 126: return Key::up;
        case 115: return Key::home;
        case 119: return Key::end;
        case 116: return Key::pageUp;
        case 121: return Key::pageDown;
    }
    return std::nullopt;
}

}

@class ProducerProjectTreeOutline;

@interface ProducerProjectTreeRowElement : NSAccessibilityElement {
@public
    desktop::AppKitProjectTreeRows::Row row;
    ProducerProjectTreeOutline* owner;
}
@end

@interface ProducerProjectTreeOutline : NSView {
@public
    desktop::AppKitProjectTreeRows::Actions actions;
    NSView* peer;
    BOOL acceptsTreeFocus;
@private
    std::optional<desktop::sequence::Point> down;
    NSTrackingArea* tracking;
    NSMutableArray<ProducerProjectTreeRowElement*>* entries;
    NSInteger rowCount;
}
- (void)resetPress;
- (void)press:(NSEvent*)event contextMenu:(BOOL)contextMenu;
- (void)replaceRows:(const std::vector<desktop::AppKitProjectTreeRows::Row>&)rows count:(NSInteger)count;
- (ProducerProjectTreeRowElement*)entryAtIndex:(NSInteger)index;
- (NSArray<ProducerProjectTreeRowElement*>*)childrenOfRow:(NSInteger)index;
- (NSRect)visibleFrameForRow:(const desktop::AppKitProjectTreeRows::Row&)row;
@end

@implementation ProducerProjectTreeRowElement
- (BOOL)isAccessibilityElement { return owner != nil; }
- (BOOL)isAccessibilityEnabled { return owner != nil; }
- (NSAccessibilityRole)accessibilityRole { return NSAccessibilityRowRole; }
- (NSString*)accessibilityLabel { return text(row.title); }
- (NSString*)accessibilityTitle { return text(row.title); }
- (NSString*)accessibilityHelp { return text(row.help); }
- (id)accessibilityParent { return owner; }
- (NSRect)accessibilityFrame {
    if (!owner) return NSZeroRect;
    return [owner.window convertRectToScreen:[owner convertRect:rect(row.bounds) toView:nil]];
}
- (NSInteger)accessibilityIndex { return row.index; }
- (NSInteger)accessibilityDisclosureLevel { return row.level; }
- (BOOL)isAccessibilitySelected { return row.selected; }
- (void)setAccessibilitySelected:(BOOL)selected {
    if (owner && owner->actions.select) owner->actions.select(row.id, selected == YES);
}
- (BOOL)isAccessibilityDisclosed { return row.expandable && row.expanded; }
- (void)setAccessibilityDisclosed:(BOOL)expanded {
    if (owner && row.expandable && owner->actions.disclose) owner->actions.disclose(row.id, expanded == YES);
}
- (id)accessibilityDisclosedByRow { return row.parentIndex < 0 ? nil : [owner entryAtIndex:row.parentIndex]; }
- (NSArray*)accessibilityDisclosedRows { return row.expanded ? [owner childrenOfRow:row.index] : @[]; }
- (BOOL)isAccessibilityFocused {
    return row.selected && owner && owner->actions.focused && owner->actions.focused();
}
- (void)setAccessibilityFocused:(BOOL)focused {
    if (focused && owner && owner->actions.reveal) owner->actions.reveal(row.id);
}
- (BOOL)accessibilityPerformPress {
    if (!owner || !owner->actions.select) return NO;
    owner->actions.select(row.id, true);
    return YES;
}
- (BOOL)accessibilityPerformShowMenu {
    return owner && owner->actions.showMenu && owner->actions.showMenu(row.id);
}
@end

@implementation ProducerProjectTreeOutline
- (instancetype)initWithFrame:(NSRect)frame {
    self = [super initWithFrame:frame];
    if (self) entries = [NSMutableArray new];
    return self;
}
- (BOOL)isFlipped { return YES; }
- (BOOL)acceptsFirstMouse:(NSEvent*)event { (void)event; return YES; }
- (BOOL)acceptsFirstResponder { return acceptsTreeFocus; }
- (BOOL)becomeFirstResponder {
    if (![super becomeFirstResponder]) return NO;
    if (actions.focusChanged) actions.focusChanged();
    if (id row = self.accessibilitySelectedRows.firstObject)
        NSAccessibilityPostNotification(row, NSAccessibilityFocusedUIElementChangedNotification);
    return YES;
}
- (BOOL)resignFirstResponder {
    if (![super resignFirstResponder]) return NO;
    if (actions.focusChanged) actions.focusChanged();
    return YES;
}
- (BOOL)isAccessibilityElement { return !NSIsEmptyRect(self.visibleRect); }
- (NSAccessibilityRole)accessibilityRole { return NSAccessibilityOutlineRole; }
- (NSString*)accessibilityTitle { return @"Project Tree"; }
- (NSString*)accessibilityLabel { return self.accessibilityTitle; }
- (NSInteger)accessibilityRowCount { return rowCount; }
- (NSInteger)accessibilityColumnCount { return 1; }
- (NSArray*)accessibilityRows { return [[entries copy] autorelease]; }
- (NSArray*)accessibilityChildren { return self.accessibilityRows; }
- (NSArray*)accessibilityVisibleRows {
    auto* visible = [NSMutableArray arrayWithCapacity:entries.count];
    for (ProducerProjectTreeRowElement* entry in entries)
        if (!NSIsEmptyRect([self visibleFrameForRow:entry->row])) [visible addObject:entry];
    return visible;
}
- (NSArray*)accessibilitySelectedRows {
    for (ProducerProjectTreeRowElement* entry in entries)
        if (entry->row.selected) return @[entry];
    return @[];
}
- (id)accessibilityFocusedUIElement {
    if (actions.menuAccessibilityFocus)
        if (auto* menuItem = actions.menuAccessibilityFocus()) return static_cast<id>(menuItem);
    return actions.focused && actions.focused() ? self.accessibilitySelectedRows.firstObject : nil;
}
- (ProducerProjectTreeRowElement*)entryAtIndex:(NSInteger)index {
    for (ProducerProjectTreeRowElement* entry in entries)
        if (entry->row.index == index) return entry;
    return nil;
}
- (NSArray*)childrenOfRow:(NSInteger)index {
    auto* children = [NSMutableArray array];
    for (ProducerProjectTreeRowElement* entry in entries)
        if (entry->row.parentIndex == index) [children addObject:entry];
    return children;
}
- (NSRect)visibleFrameForRow:(const desktop::AppKitProjectTreeRows::Row&)row {
    return NSIntersectionRect(rect(row.bounds), NSIntersectionRect(self.bounds, self.visibleRect));
}
- (ProducerProjectTreeRowElement*)entryAtPoint:(NSPoint)point {
    for (ProducerProjectTreeRowElement* entry in entries)
        if (NSMouseInRect(point, [self visibleFrameForRow:entry->row], self.flipped)) return entry;
    return nil;
}
- (id)accessibilityHitTest:(NSPoint)screen {
    const auto local = [self convertPoint:[self.window convertPointFromScreen:screen] fromView:nil];
    if (auto* entry = [self entryAtPoint:local]) return entry;
    return [super accessibilityHitTest:screen];
}
- (NSString*)view:(NSView*)view stringForToolTip:(NSToolTipTag)tag point:(NSPoint)point userData:(void*)data {
    (void)view; (void)tag; (void)data;
    if (auto* entry = [self entryAtPoint:point]) return text(entry->row.help);
    return nil;
}
- (void)replaceRows:(const std::vector<desktop::AppKitProjectTreeRows::Row>&)rows count:(NSInteger)count {
    id previousSelection = self.accessibilitySelectedRows.firstObject;
    auto* previous = [NSMutableDictionary dictionaryWithCapacity:entries.count];
    for (ProducerProjectTreeRowElement* entry in entries) [previous setObject:entry forKey:@(entry->row.id)];
    [entries removeAllObjects];
    [self removeAllToolTips];
    for (const auto& row : rows) {
        auto* identifier = @(row.id);
        auto* entry = static_cast<ProducerProjectTreeRowElement*>([previous objectForKey:identifier]);
        if (!entry) entry = [[[ProducerProjectTreeRowElement alloc] init] autorelease];
        entry->owner = self;
        entry->row = row;
        [entries addObject:entry];
        [previous removeObjectForKey:identifier];
        const auto frame = [self visibleFrameForRow:row];
        if (!row.help.empty() && !NSIsEmptyRect(frame)) [self addToolTipRect:frame owner:self userData:nullptr];
    }
    for (ProducerProjectTreeRowElement* entry in previous.allValues) entry->owner = nil;
    rowCount = count;
    id selection = self.accessibilitySelectedRows.firstObject;
    if (selection != previousSelection) {
        NSAccessibilityPostNotification(self, NSAccessibilitySelectedRowsChangedNotification);
        if (selection && actions.focused && actions.focused())
            NSAccessibilityPostNotification(selection, NSAccessibilityFocusedUIElementChangedNotification);
    }
}
- (void)resetPress { down.reset(); }
- (void)updateTrackingAreas {
    [super updateTrackingAreas];
    if (tracking) {
        [self removeTrackingArea:tracking];
        [tracking release];
    }
    tracking = [[NSTrackingArea alloc] initWithRect:NSZeroRect
        options:NSTrackingInVisibleRect | NSTrackingActiveInKeyWindow | NSTrackingMouseMoved
        owner:self userInfo:nil];
    [self addTrackingArea:tracking];
}
- (void)dealloc {
    for (ProducerProjectTreeRowElement* entry in entries) entry->owner = nil;
    [entries release];
    [tracking release];
    [super dealloc];
}
- (void)press:(NSEvent*)event contextMenu:(BOOL)contextMenu {
    down.reset();
    auto* window = self.window;
    const auto point = [self convertPoint:event.locationInWindow fromView:nil];
    const auto screen = screenPoint(event);
    const desktop::AppKitProjectTreeRows::Press press{{static_cast<float>(point.x), static_cast<float>(point.y)},
        screen, static_cast<int>(event.clickCount), contextMenu == YES};
    [[self retain] autorelease];
    if (actions.press(press) && !contextMenu && self.window == window) down = screen;
}
- (void)mouseDown:(NSEvent*)event {
    [self press:event contextMenu:(event.modifierFlags & NSEventModifierFlagControl) != 0];
}
- (void)rightMouseDown:(NSEvent*)event { [self press:event contextMenu:YES]; }
- (void)mouseDragged:(NSEvent*)event {
    if (!down) return;
    const auto screen = screenPoint(event);
    if (std::hypot(screen.x - down->x, screen.y - down->y) < 5) return;
    down.reset();
    [[self retain] autorelease];
    actions.beginDrag(screen);
}
- (void)mouseUp:(NSEvent*)event { (void)event; down.reset(); }
- (void)mouseMoved:(NSEvent*)event { [peer mouseMoved:event]; }
- (void)keyDown:(NSEvent*)event {
    [[self retain] autorelease];
    if (const auto key = treeKey(event); key && actions.key && actions.key(*key)) return;
    if (peer) [peer keyDown:event];
    else [super keyDown:event];
}
- (void)scrollWheel:(NSEvent*)event {
    const auto flags = event.modifierFlags;
    const auto skip = NSEventModifierFlagOption | NSEventModifierFlagControl | NSEventModifierFlagCommand;
    if (actions.scroll && !(flags & skip)) {
        const auto point = [self convertPoint:event.locationInWindow fromView:nil];
        const auto precise = event.hasPreciseScrollingDeltas;
        const auto scale = precise ? 0.5f / 256.0f : 10.0f / 256.0f;
        const auto x = static_cast<float>(precise ? event.scrollingDeltaX : event.deltaX) * scale;
        const auto y = static_cast<float>(precise ? event.scrollingDeltaY : event.deltaY) * scale;
        if (actions.scroll(x, y, (flags & NSEventModifierFlagShift) != 0, [self entryAtPoint:point] != nil)) return;
    }
    [peer scrollWheel:event];
}
@end

namespace desktop {

struct AppKitProjectTreeRows::Impl {
    ProducerProjectTreeOutline* input = [[ProducerProjectTreeOutline alloc] initWithFrame:NSZeroRect];

    explicit Impl(Actions actions) { input->actions = std::move(actions); }
    ~Impl() {
        [input removeFromSuperview];
        [input release];
    }

    void detach() {
        [input resetPress];
        [input removeFromSuperview];
        [input replaceRows:{} count:0];
        input->peer = nil;
    }
};

AppKitProjectTreeRows::AppKitProjectTreeRows(Actions actions)
    : impl_(std::make_unique<Impl>(std::move(actions))) {}
AppKitProjectTreeRows::~AppKitProjectTreeRows() = default;

void AppKitProjectTreeRows::attach(void* peer, sequence::Rect area) {
    auto* anchor = static_cast<NSView*>(peer);
    if (!anchor.window || area.empty()) {
        impl_->detach();
        return;
    }
    auto* parent = static_cast<NSView*>(sequence::hostForNativeControls(anchor));
    if (!parent) parent = anchor;
    auto* input = impl_->input;
    input->peer = anchor;
    input.frame = [anchor convertRect:rect(area) toView:parent];
    if (input.superview != parent)
        [parent addSubview:input positioned:NSWindowAbove relativeTo:nil];
}

void AppKitProjectTreeRows::setRows(std::vector<Row> rows, int rowCount) {
    [impl_->input replaceRows:rows count:rowCount];
}

bool AppKitProjectTreeRows::focus(bool activate) {
    auto* view = impl_->input;
    auto* window = view.window;
    if (!window.isVisible || NSIsEmptyRect(view.visibleRect)) return false;
    if (activate && !window.isKeyWindow) [window makeKeyAndOrderFront:nil];
    view->acceptsTreeFocus = YES;
    const auto accepted = [window makeFirstResponder:view];
    view->acceptsTreeFocus = NO;
    return accepted == YES;
}

bool AppKitProjectTreeRows::focused() const {
    auto* view = impl_->input;
    return view.window.isKeyWindow && view.window.firstResponder == view;
}

void AppKitProjectTreeRows::detach() { impl_->detach(); }

}
