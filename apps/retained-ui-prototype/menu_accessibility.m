#include "menu_accessibility.h"

@interface RetainedMenuElement : NSAccessibilityElement
@property(nonatomic, weak) NSView *host;
@property(nonatomic, copy) BOOL (^press)(UiId item);
@property(nonatomic) UiId item, parentItem;
@property(nonatomic) uint64_t popupGeneration;
@property(nonatomic) NSRect clip;
@property(nonatomic) BOOL active, opensMenu;
- (void)invalidate;
@end

@implementation RetainedMenuElement
- (BOOL)isAccessibilityElement { return self.active && self.host.window != nil; }
- (NSRect)accessibilityFrame {
    return self.isAccessibilityElement ? NSAccessibilityFrameInView(self.host, self.clip) : NSZeroRect;
}
- (BOOL)accessibilityPerformPress {
    BOOL (^press)(UiId) = self.press;
    return self.isAccessibilityElement && self.isAccessibilityEnabled && press && press(self.item);
}
- (BOOL)accessibilityPerformShowMenu { return self.opensMenu && [self accessibilityPerformPress]; }
- (void)invalidate {
    self.active = NO;
    self.accessibilityEnabled = NO;
    self.accessibilityFocused = NO;
    self.accessibilityExpanded = NO;
    self.accessibilityParent = nil;
    self.accessibilityChildren = nil;
    self.press = nil;
}
@end

@implementation RetainedMenuAccessibility {
    __weak NSView *_host;
    BOOL (^_press)(UiId item);
    NSDictionary<NSNumber *, RetainedMenuElement *> *_visible;
    NSAccessibilityElement *_root, *_focused;
}

- (instancetype)initWithHost:(NSView *)host press:(BOOL (^)(UiId item))press {
    self = [super init];
    if (self) {
        _host = host;
        _press = [press copy];
    }
    return self;
}

- (NSAccessibilityElement *)root { return _root; }
- (NSAccessibilityElement *)focused { return _focused; }
- (NSAccessibilityElement *)elementFor:(UiId)item { return _visible[@(item)]; }

- (void)updateFromFrame:(const UiFrame *)frame {
    NSAccessibilityElement *oldRoot = _root;
    NSAccessibilityElement *oldFocus = _focused;
    _root = nil;
    _focused = nil;
    NSView *host = _host;
    NSMutableDictionary<NSNumber *, RetainedMenuElement *> *next = [NSMutableDictionary dictionary];
    if (host.window && frame) {
        for (size_t i = 0; i < frame->count; ++i) {
            const UiEntry entry = frame->entries[i];
            if (!entry.layer || (entry.role != UI_MENU && entry.role != UI_MENU_ITEM)) continue;
            const BOOL panel = entry.role == UI_MENU;
            const BOOL root = panel && entry.layer == 1;
            RetainedMenuElement *parent = root ? nil : next[@(entry.parent)];
            if (!root && !parent) continue;
            RetainedMenuElement *item = _visible[@(entry.id)];
            if (!item || item.parentItem != entry.parent || item.popupGeneration != entry.popup_generation) {
                item = [RetainedMenuElement new];
                item.item = entry.id;
                item.parentItem = entry.parent;
                item.popupGeneration = entry.popup_generation;
                item.host = host;
                item.accessibilityRole = panel ? NSAccessibilityMenuRole : NSAccessibilityMenuItemRole;
                if (!panel) item.press = _press;
            }
            next[@(entry.id)] = item;
            item.active = YES;
            item.opensMenu = entry.opens_menu;
            item.clip = NSMakeRect(entry.clip.x, entry.clip.y, entry.clip.width, entry.clip.height);
            item.accessibilityEnabled = entry.enabled;
            item.accessibilityFocused = entry.focused;
            item.accessibilityExpanded = NO;
            item.accessibilityValue = entry.checked ? @1 : nil;
            item.accessibilityParent = root ? host : parent;
            item.accessibilityChildren = nil;
            if (entry.text) item.accessibilityLabel = [NSString stringWithUTF8String:entry.text];
            if (panel) {
                if (root) {
                    _root = item;
                    for (size_t p = 0; p < i; ++p)
                        if (frame->entries[p].id == entry.parent && frame->entries[p].text) {
                            item.accessibilityLabel = [NSString stringWithUTF8String:frame->entries[p].text];
                            break;
                        }
                } else {
                    item.accessibilityLabel = parent.accessibilityLabel;
                    parent.accessibilityExpanded = YES;
                }
            }
            if (parent) parent.accessibilityChildren = [(parent.accessibilityChildren ?: @[]) arrayByAddingObject:item];
            if (entry.focused) _focused = item;
        }
    }
    for (NSNumber *key in _visible) {
        RetainedMenuElement *old = _visible[key];
        if (old != next[key]) [old invalidate];
    }
    _visible = next;
    if (host.window.isKeyWindow) {
        if (oldRoot != _root) NSAccessibilityPostNotification(host, NSAccessibilityLayoutChangedNotification);
        if (oldFocus != _focused && _focused)
            NSAccessibilityPostNotification(_focused, NSAccessibilityFocusedUIElementChangedNotification);
    }
}

@end
