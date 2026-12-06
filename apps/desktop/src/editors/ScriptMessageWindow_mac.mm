#import <AppKit/AppKit.h>

#include "ScriptMessageWindow.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicChoicePopup.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../sequence/SequenceView.h"

#include <deque>

@interface ProducerScriptMessagePanel : NSPanel <NSWindowDelegate> {
@public
    std::function<bool(NSEvent*)> handleKey;
    std::function<void()> resize;
    std::function<void()> requestClose;
}
@end

@implementation ProducerScriptMessagePanel
- (void)sendEvent:(NSEvent*)event {
    if (event.type != NSEventTypeKeyDown || !handleKey || !handleKey(event)) [super sendEvent:event];
}
- (void)windowDidResize:(NSNotification*)notification {
    (void)notification;
    if (resize) resize();
}
- (BOOL)windowShouldClose:(NSWindow*)sender {
    (void)sender;
    if (requestClose) requestClose();
    return NO;
}
@end

namespace {
NSRect nativeRect(desktop::sequence::Rect rect) { return NSMakeRect(rect.x, rect.y, rect.width, rect.height); }
}

struct ScriptMessageWindow::Impl {
    explicit Impl(NSView* anchor, ScriptMessageWindow& model)
        : owner([anchor.window retain]),
          list({"Messages", 22, {.selection = 0xff000080, .inset = 5, .background = 0xfff4f4f4},
              "PRODUCER_SCRIPT_MESSAGE_ROWS_SURFACE_FAILURE", "Script message rows", "Script rows unavailable",
              {}, 0xffffffff, true}, {}),
          surface([this](auto& painter) { paint(painter); }, {"Script Message Window unavailable", {}, false,
              "PRODUCER_SCRIPT_MESSAGE_SURFACE_FAILURE", "Script Message Window controls", std::nullopt, true}) {
        const auto parent = [owner convertRectToScreen:[anchor convertRect:anchor.bounds toView:nil]];
        const auto initial = NSMakeRect(NSMinX(parent) + 220, NSMaxY(parent) - 210 - 275, 670, 275);
        panel = [[ProducerScriptMessagePanel alloc] initWithContentRect:initial
            styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskResizable
            backing:NSBackingStoreBuffered defer:NO];
        panel.title = @"Message Window";
        panel.hidesOnDeactivate = NO;
        panel.releasedWhenClosed = NO;
        panel.excludedFromWindowsMenu = YES;
        panel.restorable = NO;
        panel.colorSpace = NSColorSpace.sRGBColorSpace;
        panel.contentMinSize = NSMakeSize(350, 160);
        panel.contentMaxSize = NSMakeSize(1200, 800);
        panel.collectionBehavior = NSWindowCollectionBehaviorFullScreenAuxiliary;
        panel->resize = [this] { layout(); };
        panel->requestClose = [&model] { model.closeButtonPressed(); };
        panel->handleKey = [this](NSEvent* event) {
            return panel.firstResponder == list.nativeView()
                && !(event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl | NSEventModifierFlagOption))
                && list.handleKey(event.keyCode);
        };

        root = [[ProducerClassicDialogView alloc] initWithFrame:panel.contentView.bounds];
        root.appearance = [NSAppearance appearanceNamed:NSAppearanceNameAqua];
        panel.contentView = root;
        [root release];

        label = [[ProducerClassicDialogView new] autorelease];
        [label setAccessibilityElement:YES];
        [label setAccessibilityRole:NSAccessibilityStaticTextRole];
        [label setAccessibilityTitle:@"Messages"];
        [label setAccessibilityValue:@"Messages"];
        [root addSubview:label];

        clearButton = [[ProducerClassicDialogButton new] autorelease];
        clearButton.title = @"Clear";
        clearButton.buttonType = NSButtonTypeMomentaryPushIn;
        clearButton.focusRingType = NSFocusRingTypeNone;
        clearButton.target = clearButton;
        clearButton.action = @selector(invoke:);
        clearButton->activate = [&model] { model.clear(); };
        clearButton->redraw = [this] { surface.invalidate(clearBounds); };
        [root addSubview:clearButton];
        layout();
        auto* rows = static_cast<NSView*>(list.nativeView());
        clearButton.nextKeyView = rows;
        rows.nextKeyView = clearButton;
        panel.initialFirstResponder = rows;
        panel.delegate = panel;
    }

    ~Impl() {
        panel.delegate = nil;
        panel->handleKey = {};
        panel->resize = {};
        panel->requestClose = {};
        clearButton->activate = {};
        clearButton->redraw = {};
        hide();
        list.detach();
        surface.detach();
        [panel release];
        [owner release];
    }

    void layout() {
        const auto bounds = root.bounds;
        const auto width = static_cast<float>(NSWidth(bounds));
        const auto height = static_cast<float>(NSHeight(bounds));
        labelBounds = {8, 8, width - 80, 26};
        clearBounds = {width - 70, 10, 60, 22};
        label.frame = nativeRect(labelBounds);
        clearButton.frame = nativeRect(clearBounds);
        surface.attach(root, {0, 0, width, height});
        const desktop::sequence::Rect listBounds{8, 34, width - 16, height - 42};
        if (list.nativeView()) list.setFrame(listBounds);
        else list.attach(root, listBounds);
    }

    void paint(desktop::sequence::Painter& painter) const {
        painter.fill(painter.dirty(), 0xffc0c0c0);
        auto text = labelBounds;
        text.x += 5;
        text.width -= 10;
        painter.text(text, "Messages", desktop::sequence::Font::caption, 15, 0xff000000);
        desktop::paintClassicButton(painter, clearBounds, {"Clear", 11, true, false,
            clearButton->pressed == YES, false, panel.firstResponder == clearButton, 4, 0.7f});
    }

    void refresh(int selected, bool revealSelection) {
        std::vector<desktop::ClassicPopupItem> rows;
        rows.reserve(messages.size());
        for (const auto& message : messages)
            rows.push_back({static_cast<int>(rows.size()) + 1, message, 12, true});
        list.setItems(std::move(rows), selected, revealSelection);
        if (!messages.empty() && selected < 0) list.scrollToEnd();
    }

    void hide() {
        if (panel.parentWindow == owner) [owner removeChildWindow:panel];
        [panel orderOut:nil];
    }

    NSWindow* owner;
    ProducerScriptMessagePanel* panel = nil;
    ProducerClassicDialogView* root = nil;
    ProducerClassicDialogView* label = nil;
    ProducerClassicDialogButton* clearButton = nil;
    desktop::sequence::Rect labelBounds{}, clearBounds{};
    std::deque<std::string> messages;
    desktop::ClassicChoiceList list;
    desktop::sequence::View surface;
};

ScriptMessageWindow::ScriptMessageWindow(void* ownerView)
    : impl_(std::make_unique<Impl>(static_cast<NSView*>(ownerView), *this)) {}
ScriptMessageWindow::~ScriptMessageWindow() = default;

void ScriptMessageWindow::show() {
    if (!impl_->panel.parentWindow) [impl_->owner addChildWindow:impl_->panel ordered:NSWindowAbove];
    [impl_->panel makeKeyAndOrderFront:nil];
}

void ScriptMessageWindow::append(std::string message, bool selectMessage) {
    constexpr std::size_t limit = 512;
    auto selected = impl_->list.selectedRow();
    const bool evict = impl_->messages.size() == limit;
    if (evict) {
        impl_->messages.pop_front();
        if (selected >= 0) --selected;
    }
    impl_->messages.push_back(std::move(message));
    if (selectMessage) selected = static_cast<int>(impl_->messages.size() - 1);
    impl_->refresh(selected, selectMessage || evict);
}

void ScriptMessageWindow::clear() {
    impl_->messages.clear();
    impl_->refresh(-1, false);
}

void ScriptMessageWindow::closeButtonPressed() {
    clear();
    impl_->hide();
    if (closed) closed();
}

bool ScriptMessageWindow::isVisible() const { return impl_->panel.visible; }
bool ScriptMessageWindow::isActiveWindow() const { return impl_->panel.keyWindow; }

desktop::sequence::Rect ScriptMessageWindow::screenBounds() const {
    const auto area = [impl_->panel convertRectToScreen:[impl_->root convertRect:impl_->root.bounds toView:nil]];
    const auto top = NSMaxY(NSScreen.screens.firstObject.frame);
    return {static_cast<float>(NSMinX(area)), static_cast<float>(top - NSMaxY(area)),
        static_cast<float>(NSWidth(area)), static_cast<float>(NSHeight(area))};
}

bool ScriptMessageWindow::snapshot(const char* path) const {
    return isVisible() && desktop::snapshotClassicDialogView(impl_->root, path);
}
