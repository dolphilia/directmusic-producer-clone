#import <AppKit/AppKit.h>
#import <QuartzCore/CALayer.h>

#include "AppKitWindow.h"
#include "ReskiaRaster.h"
#include "WindowBackingRepaint.h"
#include <algorithm>
#include <cstdlib>
#include <string_view>
#include <utility>

@interface ProducerWindowDelegate : NSObject <NSWindowDelegate> {
@public
    std::function<void()> requestClose;
    std::function<void()> geometryChanged;
    NSRect normalContentRect;
}
@end

@implementation ProducerWindowDelegate
- (BOOL)windowShouldClose:(NSWindow*)sender {
    if (requestClose)
        requestClose();
    return NO;
}

- (void)windowWillEnterFullScreen:(NSNotification*)notification {
    NSWindow* window = notification.object;
    normalContentRect = [window contentRectForFrameRect:window.frame];
}

- (void)windowDidMove:(NSNotification*)notification {
    if (geometryChanged)
        geometryChanged();
}

- (void)windowDidResize:(NSNotification*)notification {
    if (geometryChanged)
        geometryChanged();
}
@end

namespace desktop {
namespace {

CGFloat desktopTop() {
    return NSMaxY(NSScreen.screens.firstObject.frame);
}

NSRect fromDesktop(juce::Rectangle<int> bounds) {
    return NSMakeRect(bounds.getX(), desktopTop() - bounds.getBottom(),
                      bounds.getWidth(), bounds.getHeight());
}

juce::Rectangle<int> toDesktop(NSRect rect) {
    return juce::Rectangle<double>(NSMinX(rect), desktopTop() - NSMaxY(rect),
                                   NSWidth(rect), NSHeight(rect)).toNearestInt();
}

NSWindow* nativeWindow(const juce::Component& component) {
    auto* view = static_cast<NSView*>(component.getWindowHandle());
    return view.window;
}

}

bool appKitWindowsRequested() {
    const auto* value = std::getenv("PRODUCER_APPKIT_WINDOWS");
    return value != nullptr && std::string_view(value) == "1";
}

void selectAppKitReskiaFrame(juce::Component& component, const char* surface) {
#if PRODUCER_DESKTOP_RESKIA
    if (auto* peer = component.getPeer()) {
        const int engine = peer->getAvailableRenderingEngines().indexOf("Software Renderer");
        if (engine >= 0) {
            peer->setCurrentRenderingEngine(engine);
            observeWindowBackingChanges(component);
            juce::Logger::writeToLog(juce::String(surface) + ": selected AppKit backing image route");
            return;
        }
    }
    juce::Logger::writeToLog(juce::String(surface) + ": could not select AppKit backing image route");
#else
    juce::ignoreUnused(component, surface);
#endif
}

std::optional<AppKitWindowStatus> appKitWindowStatus(const juce::Component& component) {
    if (auto* window = nativeWindow(component))
        return AppKitWindowStatus {
            toDesktop(window.frame),
            (window.styleMask & NSWindowStyleMaskFullScreen) != 0,
            window.isMiniaturized == YES,
            window.isKeyWindow == YES
        };
    return std::nullopt;
}

std::optional<juce::Rectangle<int>> appKitMarkedTextBounds(const juce::Component& component) {
    auto* responder = nativeWindow(component).firstResponder;
    if (![responder conformsToProtocol:@protocol(NSTextInputClient)])
        return std::nullopt;

    id<NSTextInputClient> client = (id<NSTextInputClient>)responder;
    if (![client hasMarkedText])
        return std::nullopt;

    const auto bounds = [client firstRectForCharacterRange:[client markedRange] actualRange:nullptr];
    return NSIsEmptyRect(bounds) ? std::nullopt : std::optional(toDesktop(bounds));
}

bool toggleAppKitWindowFullScreen(const juce::Component& component) {
    if (auto* window = nativeWindow(component)) {
        [window toggleFullScreen:nil];
        return true;
    }
    return false;
}

struct AppKitWindow::Impl {
    juce::Component& content;
    juce::Component::SafePointer<juce::Component> owner;
    NSWindow* window = nil;
    ProducerWindowDelegate* delegate = nil;
};

AppKitWindow::AppKitWindow(juce::TopLevelWindow& content, juce::DesktopWindowOptions peerOptions, juce::Rectangle<int> bounds,
                           juce::Point<int> minimum, juce::Point<int> maximum,
                           std::function<void()> requestClose, juce::Component* owner,
                           std::function<void()> geometryChanged, bool reskiaFrame)
    : impl(std::make_unique<Impl>(Impl{content, owner})) {
    auto style = NSWindowStyleMaskTitled | NSWindowStyleMaskClosable;
    if ((peerOptions.getStyleFlags() & juce::ComponentPeer::windowIsResizable) != 0)
        style |= NSWindowStyleMaskResizable;
    if (owner == nullptr)
        style |= NSWindowStyleMaskMiniaturizable;
    impl->window = [[NSWindow alloc] initWithContentRect:fromDesktop(bounds)
                                             styleMask:style
                                               backing:NSBackingStoreBuffered
                                                 defer:NO];
    auto* window = impl->window;
    window.releasedWhenClosed = NO;
    window.restorable = NO;
    window.tabbingMode = NSWindowTabbingModeDisallowed;
    window.hasShadow = (peerOptions.getStyleFlags() & juce::ComponentPeer::windowHasDropShadow) != 0;
    window.colorSpace = NSColorSpace.sRGBColorSpace;
    setContentLimits(minimum, maximum);
    window.collectionBehavior = owner == nullptr ? NSWindowCollectionBehaviorFullScreenPrimary
                                                  : NSWindowCollectionBehaviorFullScreenAuxiliary;
    window.excludedFromWindowsMenu = owner != nullptr;
    impl->delegate = [ProducerWindowDelegate new];
    impl->delegate->requestClose = std::move(requestClose);
    impl->delegate->geometryChanged = std::move(geometryChanged);
    window.delegate = impl->delegate;

    auto* host = window.contentView;
    if (owner == nullptr) {
        // Keep the main peer's ordering separate from the workspace's AppKit subviews.
        auto* mainContent = [[NSView alloc] initWithFrame:host.bounds];
        mainContent.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
        [host addSubview:mainContent];
        [mainContent release];
        host = mainContent;
    }
    host.appearance = [NSAppearance appearanceNamed:NSAppearanceNameAqua];
    // The host draws the window shadow. An embedded peer has no NSWindow to order JUCE's shadow windows behind.
    content.setDropShadowEnabled(false);
    content.setBounds(bounds.withZeroOrigin());
#if PRODUCER_DESKTOP_RESKIA
    reskiaFrame = reskiaFrame && appKitReskiaFrameRequested();
    // Select an ARGB backing image before adding the peer. Changing opacity later recreates the peer.
    if (reskiaFrame)
        content.setOpaque(false);
#else
    juce::ignoreUnused(reskiaFrame);
#endif
    const auto embeddedFlags = peerOptions.getStyleFlags() & ~juce::ComponentPeer::windowHasDropShadow;
    content.addToDesktop(peerOptions.withStyleFlags(embeddedFlags).withParentNSView(host));
    auto* view = static_cast<NSView*>(content.getWindowHandle());
    // Keep the backing layer but paint it in AppKit's display pass during frame changes.
    view.layer.drawsAsynchronously = NO;
    view.frame = host.bounds;
    view.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
#if PRODUCER_DESKTOP_RESKIA
    if (reskiaFrame)
        selectAppKitReskiaFrame(content, owner == nullptr ? "Main window" : "Floating window");
#endif
    content.addComponentListener(this);
    componentNameChanged(content);
}

AppKitWindow::~AppKitWindow() {
    impl->content.removeComponentListener(this);
    impl->window.delegate = nil;
    [impl->window.parentWindow removeChildWindow:impl->window];
    impl->content.removeFromDesktop();
    [impl->window close];
    [impl->delegate release];
    [impl->window release];
}

void AppKitWindow::show(bool fullScreen) {
    setShown(true);
    activate();
    if (fullScreen)
        [impl->window toggleFullScreen:nil];
}

void AppKitWindow::setShown(bool shown) {
    auto* window = impl->window;
    if (shown) {
        impl->content.setVisible(true);
        if (auto* owner = impl->owner.getComponent()) {
            auto* parent = nativeWindow(*owner);
            if (parent != window.parentWindow)
                [parent addChildWindow:window ordered:NSWindowAbove];
        }
        [window orderFront:nil];
    } else {
        [window.parentWindow removeChildWindow:window];
        [window orderOut:nil];
        impl->content.setVisible(false);
    }
}

void AppKitWindow::activate() {
    auto* window = impl->window;
    [window makeKeyAndOrderFront:nil];
    [window makeFirstResponder:static_cast<NSView*>(impl->content.getWindowHandle())];
}

juce::Rectangle<int> AppKitWindow::contentBounds() const {
    auto* window = impl->window;
    return toDesktop([window contentRectForFrameRect:window.frame]);
}

void AppKitWindow::setContentBounds(juce::Rectangle<int> bounds) {
    auto* window = impl->window;
    const auto minimum = window.contentMinSize;
    const auto maximum = window.contentMaxSize;
    auto rect = fromDesktop(bounds);
    rect.size.width = std::clamp(rect.size.width, minimum.width, maximum.width);
    const auto top = NSMaxY(rect);
    rect.size.height = std::clamp(rect.size.height, minimum.height, maximum.height);
    rect.origin.y = top - rect.size.height;
    [window setFrame:[window frameRectForContentRect:rect] display:YES];
}

void AppKitWindow::setContentLimits(juce::Point<int> minimum, juce::Point<int> maximum) {
    impl->window.contentMinSize = NSMakeSize(minimum.x, minimum.y);
    impl->window.contentMaxSize = NSMakeSize(maximum.x, maximum.y);
}

bool AppKitWindow::restoreContentBounds(const juce::String& value) {
    const auto state = value.trimStart();
    auto bounds = juce::Rectangle<int>::fromString(state.startsWithIgnoreCase("fs ") ? state.substring(3) : state);
    if (bounds.isEmpty())
        return false;

    const auto& displays = juce::Desktop::getInstance().getDisplays();
    if (auto* display = displays.getDisplayForRect(bounds)) {
        const auto screen = display->userBounds.getLargestIntegerWithin();
        const auto visible = screen.getIntersection(bounds);
        if (visible.getWidth() < 32 || visible.getHeight() < 32)
            bounds = bounds.withSize(std::min(bounds.getWidth(), screen.getWidth()),
                                     std::min(bounds.getHeight(), screen.getHeight())).constrainedWithin(screen);
    }
    setContentBounds(bounds);
    return true;
}

juce::String AppKitWindow::windowState() const {
    const bool fullScreen = (impl->window.styleMask & NSWindowStyleMaskFullScreen) != 0;
    const auto bounds = fullScreen ? toDesktop(impl->delegate->normalContentRect) : contentBounds();
    return (fullScreen ? "fs " : "") + bounds.toString();
}

void AppKitWindow::componentNameChanged(juce::Component& component) {
    const auto title = component.getName();
    impl->window.title = [NSString stringWithUTF8String:title.toRawUTF8()];
}

}
