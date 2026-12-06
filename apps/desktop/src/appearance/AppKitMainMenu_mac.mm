#import <AppKit/AppKit.h>

#include "AppKitMainMenu.h"
#include <optional>
#include <utility>

namespace {
using desktop::AppKitMainMenu;

NSString* string(const std::string& text) {
    return [[[NSString alloc] initWithBytes:text.data()
                                     length:text.size()
                                   encoding:NSUTF8StringEncoding] autorelease];
}

NSEventModifierFlags modifiers(const AppKitMainMenu::Shortcut& shortcut) {
    NSEventModifierFlags flags = 0;
    if (shortcut.command) flags |= NSEventModifierFlagCommand;
    if (shortcut.shift) flags |= NSEventModifierFlagShift;
    if (shortcut.option) flags |= NSEventModifierFlagOption;
    if (shortcut.control) flags |= NSEventModifierFlagControl;
    return flags;
}
}

@interface ProducerMainMenuAction : NSObject {
@public
    std::function<void()> invoke;
}
@end

@implementation ProducerMainMenuAction
@end

@interface ProducerMainMenu : NSObject <NSMenuDelegate> {
@public
    NSMenu* mainMenu;
    NSMenu* applicationMenu;
    AppKitMainMenu::ItemsForGroup itemsForGroup;
    AppKitMainMenu::TrackingChanged trackingChanged;
    std::optional<std::vector<AppKitMainMenu::Group>> pendingMenus;
    NSInteger trackingMenus;
}
- (void)performItem:(NSMenuItem*)item;
- (void)applyPendingMenus;
@end

namespace {
NSMenuItem* appendItem(NSMenu* menu, const AppKitMainMenu::Item& entry, ProducerMainMenu* controller) {
    if (entry.separator) {
        NSMenuItem* separator = [NSMenuItem separatorItem];
        [menu addItem:separator];
        return separator;
    }

    NSMenuItem* item = [menu addItemWithTitle:string(entry.title)
                                     action:entry.action ? @selector(performItem:) : nullptr
                              keyEquivalent:string(entry.shortcut.key)];
    item.enabled = entry.enabled;
    item.state = entry.checked ? NSControlStateValueOn : NSControlStateValueOff;
    item.keyEquivalentModifierMask = modifiers(entry.shortcut);
    if (entry.action) {
        auto* receiver = [[[ProducerMainMenuAction alloc] init] autorelease];
        receiver->invoke = entry.action;
        item.target = controller;
        item.representedObject = receiver;
    }
    if (entry.submenu) {
        NSMenu* sub = [[[NSMenu alloc] initWithTitle:item.title] autorelease];
        sub.autoenablesItems = NO;
        for (const auto& child : entry.children)
            appendItem(sub, child, controller);
        [menu setSubmenu:sub forItem:item];
    }
    return item;
}
}

@implementation ProducerMainMenu
- (void)performItem:(NSMenuItem*)item {
    if (NSApp.modalWindow) return;
    auto action = static_cast<ProducerMainMenuAction*>(item.representedObject)->invoke;
    action();
}

- (void)menuWillOpen:(NSMenu*)menu {
    if (trackingMenus++ == 0 && trackingChanged)
        trackingChanged(true);
}

- (void)menuDidClose:(NSMenu*)menu {
    if (trackingMenus > 0 && --trackingMenus == 0) {
        if (trackingChanged)
            trackingChanged(false);
        if (pendingMenus)
            [self performSelector:@selector(applyPendingMenus) withObject:nil afterDelay:0];
    }
}

- (void)menuNeedsUpdate:(NSMenu*)menu {
    if (menu == applicationMenu || trackingMenus != 0 || !itemsForGroup)
        return;
    const auto items = itemsForGroup(menu.title.UTF8String);
    [menu removeAllItems];
    for (const auto& entry : items)
        appendItem(menu, entry, self);
}

- (void)applyPendingMenus {
    if (trackingMenus != 0 || !pendingMenus)
        return;
    auto groups = std::move(*pendingMenus);
    pendingMenus.reset();
    while (mainMenu.numberOfItems > 1)
        [mainMenu removeItemAtIndex:mainMenu.numberOfItems - 1];
    for (const auto& group : groups) {
        NSString* title = string(group.title);
        NSMenuItem* top = [mainMenu addItemWithTitle:title action:nil keyEquivalent:@""];
        NSMenu* submenu = [[[NSMenu alloc] initWithTitle:title] autorelease];
        submenu.autoenablesItems = NO;
        submenu.delegate = self;
        for (const auto& entry : group.items)
            appendItem(submenu, entry, self);
        [mainMenu setSubmenu:submenu forItem:top];
    }
}
@end

namespace desktop {

struct AppKitMainMenu::Impl {
    ProducerMainMenu* controller = [[ProducerMainMenu alloc] init];
    NSMenu* previousMenu = [NSApp.mainMenu retain];
    NSMenu* previousServices = [NSApp.servicesMenu retain];
    NSMenu* mainMenu = [[NSMenu alloc] initWithTitle:@""];
    NSMenu* services = nil;

    Impl(const ApplicationMenu& application, ItemsForGroup items, TrackingChanged tracking) {
        controller->mainMenu = mainMenu;
        controller->itemsForGroup = std::move(items);
        controller->trackingChanged = std::move(tracking);
        NSMenuItem* top = [mainMenu addItemWithTitle:string(application.name) action:nil keyEquivalent:@""];
        NSMenu* app = [[[NSMenu alloc] initWithTitle:string(application.name)] autorelease];
        app.delegate = controller;
        controller->applicationMenu = app;
        [mainMenu setSubmenu:app forItem:top];

        if (!application.settings.title.empty()) {
            appendItem(app, application.settings, controller);
            [app addItem:[NSMenuItem separatorItem]];
        }
        NSMenuItem* serviceItem = [app addItemWithTitle:string(application.services) action:nil keyEquivalent:@""];
        services = [[[NSMenu alloc] initWithTitle:serviceItem.title] autorelease];
        [app setSubmenu:services forItem:serviceItem];
        NSApp.servicesMenu = services;

        [app addItem:[NSMenuItem separatorItem]];
        [app addItemWithTitle:string(application.hide) action:@selector(hide:) keyEquivalent:@"h"];
        NSMenuItem* hideOthers = [app addItemWithTitle:string(application.hideOthers)
                                               action:@selector(hideOtherApplications:)
                                        keyEquivalent:@"h"];
        hideOthers.keyEquivalentModifierMask = NSEventModifierFlagCommand | NSEventModifierFlagOption;
        [app addItemWithTitle:string(application.showAll) action:@selector(unhideAllApplications:) keyEquivalent:@""];
        [app addItem:[NSMenuItem separatorItem]];
        [app addItemWithTitle:string(application.quit) action:@selector(terminate:) keyEquivalent:@"q"];
        NSApp.mainMenu = mainMenu;
    }

    ~Impl() {
        [NSObject cancelPreviousPerformRequestsWithTarget:controller];
        for (NSMenuItem* item in mainMenu.itemArray)
            item.submenu.delegate = nil;
        if (NSApp.mainMenu == mainMenu)
            NSApp.mainMenu = previousMenu;
        if (NSApp.servicesMenu == services)
            NSApp.servicesMenu = previousServices;
        [mainMenu release];
        [previousMenu release];
        [previousServices release];
        [controller release];
    }
};

AppKitMainMenu::AppKitMainMenu(const ApplicationMenu& application, ItemsForGroup items,
                               TrackingChanged tracking)
    : impl_(std::make_unique<Impl>(application, std::move(items), std::move(tracking))) {}

AppKitMainMenu::~AppKitMainMenu() = default;

void AppKitMainMenu::update(std::vector<Group> groups) {
    impl_->controller->pendingMenus = std::move(groups);
    [impl_->controller applyPendingMenus];
}

} // namespace desktop
