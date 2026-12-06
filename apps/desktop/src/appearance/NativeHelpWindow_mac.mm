#include "NativeHelpWindow.h"

#include "ClassicButtonPaint.h"
#include "ClassicDialogControls_mac.h"
#include "PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace {
using HelpRect = desktop::sequence::Rect;
constexpr std::uint32_t background = 0xfff2f3f5;
constexpr int tabsHeight = 30;

enum Button { navigation, back, forward, print, smaller, larger, buttonCount };
enum Page { contents, topicIndex, search, pageCount };

HelpRect region(NSRect r) {
    return {static_cast<float>(r.origin.x), static_cast<float>(r.origin.y),
            static_cast<float>(r.size.width), static_cast<float>(r.size.height)};
}

NSString* native(const std::string& value) { return [NSString stringWithUTF8String:value.c_str()]; }
}

@interface ProducerHelpWindowDelegate : NSObject <NSWindowDelegate> {
@public
    std::function<void()> close, resize;
}
@end

@implementation ProducerHelpWindowDelegate
- (BOOL)windowShouldClose:(NSWindow*)sender {
    (void)sender;
    if (auto action = close) action();
    return NO;
}
- (void)windowDidResize:(NSNotification*)notification { (void)notification; if (resize) resize(); }
@end

namespace desktop {

struct NativeHelpWindow::Impl {
    Impl(NSView* owner, HelpRect placement, bool japanese, std::vector<NativeHelpContents::Topic> topics, Actions actions)
        : owner_(owner), japanese_(japanese), actions_(std::move(actions)),
          article_(japanese, {[this](const std::string& id) { openTopic(id); }, [this] { close(); },
              [this] { printArticle(); }, [this](bool backwards) {
                  if (backwards && showNavigation_) focusTab();
                  else if (window_) [window_ makeFirstResponder:buttons_[navigation]];
              }}),
          contents_(japanese, std::move(topics), {[this](const std::string& id) { openTopic(id); },
              [this](bool backwards) { focusBeyondNavigation(backwards); }, [this] { close(); }, [this] { printArticle(); }}),
          index_(japanese, false, listActions(false)), search_(japanese, true, listActions(true)),
          surface_([this](auto& painter) { paint(painter); },
              {.unavailableMessage = label("Help controls unavailable", "ヘルプの操作部を表示できません"),
               .failureVariable = "PRODUCER_HELP_WINDOW_SURFACE_FAILURE", .surfaceName = "Help window background and buttons",
               .stackBelowSubviews = true}),
          tabsBackground_([this](auto& painter) { paintTabBackground(painter); },
              {.failureVariable = "PRODUCER_HELP_NAVIGATION_FRAME_SURFACE_FAILURE",
               .surfaceName = "Help navigation tab frame", .stackBelowSubviews = true}) {
        if (!owner_.window || placement.empty()) return;
        const auto screenTop = NSMaxY(NSScreen.screens.firstObject.frame);
        window_ = [[NSWindow alloc] initWithContentRect:NSMakeRect(placement.x, screenTop - placement.bottom(),
            placement.width, placement.height) styleMask:NSWindowStyleMaskTitled | NSWindowStyleMaskClosable
            | NSWindowStyleMaskResizable backing:NSBackingStoreBuffered defer:NO];
        window_.contentMinSize = NSMakeSize(550, 300);
        window_.contentMaxSize = NSMakeSize(1200, 900);
        window_.releasedWhenClosed = NO;
        window_.restorable = NO;
        window_.excludedFromWindowsMenu = YES;
        window_.colorSpace = NSColorSpace.sRGBColorSpace;
        window_.tabbingMode = NSWindowTabbingModeDisallowed;
        window_.collectionBehavior = NSWindowCollectionBehaviorFullScreenAuxiliary;
        window_.title = native(label("DirectMusic Producer Help", "DirectMusic Producer ヘルプ"));
        delegate_ = [ProducerHelpWindowDelegate new];
        delegate_->close = [this] { close(); };
        delegate_->resize = [this] { layout(); };
        window_.delegate = delegate_;
        root_ = [[ProducerClassicDialogView alloc] initWithFrame:NSMakeRect(0, 0, placement.width, placement.height)];
        root_.appearance = [NSAppearance appearanceNamed:NSAppearanceNameAqua];
        window_.contentView = root_;
        nav_ = [ProducerClassicDialogView new];
        [root_ addSubview:nav_];
        [nav_ release];
        const std::array titles{std::string{}, label("Back", "戻る"), label("Forward", "進む"),
            label("Print article", "記事を印刷"), label("Reduce help text size", "ヘルプの文字を小さくする"),
            label("Increase help text size", "ヘルプの文字を大きくする")};
        captions_ = {std::string{}, titles[back], titles[forward], label("Print...", "印刷…"), "A-", "A+"};
        for (std::size_t i = 0; i < buttons_.size(); ++i)
            buttons_[i] = addButton(root_, titles[i], [this, i] { perform(static_cast<Button>(i)); },
                                    [this] { surface_.invalidate(region(root_.bounds)); });
        tabTitles_ = {label("Contents", "目次"), label("Index", "索引"), label("Search", "検索")};
        for (std::size_t i = 0; i < tabs_.size(); ++i)
            tabs_[i] = addButton(nav_, tabTitles_[i], [this, i] { showPage(static_cast<Page>(i)); },
                                [this] { surface_.invalidate(region(root_.bounds)); });
        updateNavigationButton();
    }

    ~Impl() {
        if (keyMonitor_) [NSEvent removeMonitor:keyMonitor_];
        detachPages();
        article_.detach();
        tabsBackground_.detach();
        surface_.detach();
        window_.delegate = nil;
        [window_.parentWindow removeChildWindow:window_];
        [window_ close];
        [delegate_ release];
        [window_ release];
        [root_ release];
    }

    bool isVisible() const { return window_.isVisible; }
    bool isActive() const { return window_.isKeyWindow; }
    bool snapshot(const char* path) const { return isVisible() && snapshotClassicDialogView(root_, path); }
    double scrollOffset() const { return article_.scrollOffset(); }

    void show() {
        if (!window_) return;
        const auto entering = !isActive();
        if (!isVisible()) {
            [window_ orderFront:nil];
            [owner_.window addChildWindow:window_ ordered:NSWindowAbove];
        }
        [window_ makeKeyAndOrderFront:nil];
        layout();
        if (!keyMonitor_)
            keyMonitor_ = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
                handler:^NSEvent*(NSEvent* event) { return key(event); }];
        if (entering) article_.focus();
    }

    void close() {
        if (!isVisible()) return;
        [window_.parentWindow removeChildWindow:window_];
        [window_ orderOut:nil];
        article_.detach();
        detachPages();
        if (keyMonitor_) {
            [NSEvent removeMonitor:keyMonitor_];
            keyMonitor_ = nil;
        }
        if (auto action = actions_.closed) action();
    }

    void setTopic(const std::string& id, std::string title, std::vector<NativeHelpArticle::Row> rows,
                  const std::string& anchor, std::optional<double> scroll, bool canGoBack, bool canGoForward) {
        const auto reading = article_.hasFocus();
        contents_.select(id);
        article_.setTopic(std::move(title), std::move(rows));
        pendingScroll_ = scroll;
        pendingAnchor_ = anchor;
        applyTopicPosition_ = true;
        buttons_[back].enabled = canGoBack;
        buttons_[forward].enabled = canGoForward;
        if (isVisible()) layout();
        if (reading) article_.focus();
    }

private:
    std::string label(std::string_view en, std::string_view ja) const { return std::string(japanese_ ? ja : en); }

    NativeHelpTopicList::Actions listActions(bool body) {
        return {[this, body](const std::string& query) { return actions_.match(query, body); },
            [this](const std::string& id) { openTopic(id); }, [this](bool backwards) { focusBeyondNavigation(backwards); },
            [this] { close(); }, [this] { printArticle(); }};
    }

    void openTopic(const std::string& id) { if (auto action = actions_.open) action(id); }
    void printArticle() { if (auto action = actions_.print) action(); }

    void focusBeyondNavigation(bool backwards) {
        if (backwards && showNavigation_) focusTab();
        else article_.focus();
    }

    void focusTab() { [window_ makeFirstResponder:tabs_[static_cast<std::size_t>(page_)]]; }

    static ProducerClassicExactButton* addButton(NSView* parent, const std::string& name, std::function<void()> action,
                                                std::function<void()> redraw) {
        auto* button = [ProducerClassicExactButton new];
        button.title = native(name);
        button.buttonType = NSButtonTypeMomentaryPushIn;
        button.focusRingType = NSFocusRingTypeNone;
        button.target = button;
        button.action = @selector(invoke:);
        button->activate = std::move(action);
        button->redraw = std::move(redraw);
        [parent addSubview:button];
        [button release];
        return button;
    }

    void perform(Button button) {
        switch (button) {
            case navigation: showNavigation_ = !showNavigation_; updateNavigationButton(); layout(); break;
            case back: case forward:
                if (auto action = actions_.navigate) action(button == back ? -1 : 1);
                break;
            case print: printArticle(); break;
            case smaller: case larger:
                textSize_ = std::clamp(textSize_ + (button == smaller ? -1 : 1), -1, 4);
                buttons_[smaller].enabled = textSize_ > -1;
                buttons_[larger].enabled = textSize_ < 4;
                layout();
                break;
            default: break;
        }
    }

    void updateNavigationButton() {
        captions_[navigation] = showNavigation_ ? label("Hide", "隠す") : label("Show", "表示");
        buttons_[navigation].title = native(showNavigation_ ? label("Hide help navigation", "ヘルプのナビゲーションを隠す")
            : label("Show help navigation", "ヘルプのナビゲーションを表示"));
    }

    void showPage(Page page) {
        if (page_ == page) return;
        detachPages();
        page_ = page;
        layoutNavigation();
        surface_.invalidate(region(root_.bounds));
    }

    void detachPages() {
        contents_.detach();
        index_.detach();
        search_.detach();
    }

    void layout() {
        if (!root_) return;
        const auto frame = region(root_.bounds);
        for (int i = 0; i < 3; ++i) buttons_[static_cast<std::size_t>(i)].frame = NSMakeRect(10 + i * 76, 6, 72, 28);
        buttons_[print].frame = NSMakeRect(frame.width - 152, 6, 66, 28);
        buttons_[smaller].frame = NSMakeRect(frame.width - 82, 6, 34, 28);
        buttons_[larger].frame = NSMakeRect(frame.width - 44, 6, 34, 28);
        const auto sidebar = showNavigation_ ? std::clamp(std::floor(frame.width / 3), 170.0f, 310.0f) : 0.0f;
        nav_.frame = NSMakeRect(3, 43, std::max(0.0f, sidebar - 6), frame.height - 46);
        nav_.hidden = !showNavigation_;
        layoutNavigation();
        article_.attach(root_, {sidebar + 3, 43, frame.width - sidebar - 6, frame.height - 55},
                        1.0f + static_cast<float>(textSize_) * 0.15f);
        if (applyTopicPosition_) {
            applyTopicPosition_ = false;
            article_.scrollTo(pendingScroll_.value_or(article_.anchorOffset(pendingAnchor_)));
        }
        surface_.attach(root_, frame);
        surface_.invalidate(frame);
    }

    void layoutNavigation() {
        if (!showNavigation_) { detachPages(); return; }
        const auto box = region(nav_.bounds);
        std::array<int, pageCount> widths{};
        int total = 0;
        for (std::size_t i = 0; i < widths.size(); ++i) {
            const auto height = classicDialogCaptionHeight(tabTitles_[i], 12, propertyTabJapaneseHeight);
            widths[i] = std::max(42, static_cast<int>(std::ceil(sequence::measureText(tabTitles_[i], sequence::Font::caption, height))) + 15);
            total += widths[i];
        }
        const auto fraction = std::min(1.0f, box.width / static_cast<float>(total));
        int x = 0;
        for (std::size_t i = 0; i < tabs_.size(); ++i) {
            const auto width = std::round(widths[i] * fraction);
            tabs_[i].frame = NSMakeRect(x, 0, width, tabsHeight);
            x += static_cast<int>(width);
        }
        const HelpRect pageBounds{1, tabsHeight, box.width - 2, box.height - tabsHeight - 1};
        switch (page_) {
            case contents: contents_.attach(nav_, pageBounds); break;
            case topicIndex: index_.attach(nav_, pageBounds); break;
            case search: search_.attach(nav_, pageBounds); break;
            default: break;
        }
        tabsBackground_.attach(nav_, box);
        tabsBackground_.invalidate(box);
    }

    void focusPage() {
        switch (page_) {
            case contents: contents_.focus(); break;
            case topicIndex: index_.focusQuery(); break;
            case search: search_.focusQuery(); break;
            default: break;
        }
    }

    NSEvent* key(NSEvent* event) {
        if (event.window != window_) return event;
        const auto mods = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift);
        if (mods == NSEventModifierFlagCommand) {
            if (event.keyCode == 13) { close(); return nil; }
            if (event.keyCode == 35) { printArticle(); return nil; }
        }
        if (event.keyCode != 48 || (mods != 0 && mods != NSEventModifierFlagShift)) return event;
        const auto backwards = mods == NSEventModifierFlagShift;
        const auto responder = window_.firstResponder;
        const auto firstButton = std::ranges::find(buttons_, responder);
        const auto firstTab = std::ranges::find(tabs_, responder);
        if (firstButton == buttons_.end() && firstTab == tabs_.end()) return event;
        std::vector<ProducerClassicExactButton*> order;
        for (auto* button : buttons_) if (button.enabled) order.push_back(button);
        if (showNavigation_) for (auto* tab : tabs_) order.push_back(tab);
        const auto current = std::ranges::find(order, responder);
        if (current == order.end()) return event;
        if (backwards && current == order.begin()) article_.focus();
        else if (!backwards && std::next(current) == order.end()) {
            if (showNavigation_) focusPage();
            else article_.focus();
        } else {
            [window_ makeFirstResponder:*(backwards ? std::prev(current) : std::next(current))];
        }
        return nil;
    }

    void paint(sequence::Painter& painter) const {
        painter.fill(painter.dirty(), background);
        for (std::size_t i = 0; i < buttons_.size(); ++i) {
            auto* button = buttons_[i];
            const auto bounds = region(button.frame);
            if (bounds.intersect(painter.dirty()).empty()) continue;
            paintClassicButton(painter, bounds, {captions_[i], 11, button.enabled == YES, false,
                button->pressed == YES, false, window_.firstResponder == button});
        }
        if (!showNavigation_) return;
        const auto frame = region(nav_.frame);
        const auto tab = [&](std::size_t i) {
            auto* button = tabs_[i];
            auto bounds = region(button.frame);
            bounds.x += frame.x;
            bounds.y += frame.y;
            paintPropertyTab(painter, bounds, {tabTitles_[i],
                classicDialogCaptionHeight(tabTitles_[i], 12, propertyTabJapaneseHeight), 6,
                i == static_cast<std::size_t>(page_), true, button->pressed == YES, window_.firstResponder == button, false});
        };
        for (std::size_t i = tabs_.size(); i-- > 0;)
            if (i != static_cast<std::size_t>(page_)) tab(i);
        painter.fill({frame.x, frame.y + tabsHeight - 1, frame.width, 1}, 0xffffffff);
        tab(static_cast<std::size_t>(page_));
    }

    void paintTabBackground(sequence::Painter& painter) const {
        const auto area = region(nav_.bounds);
        painter.fill({0, tabsHeight, 1, area.height - tabsHeight}, 0xff808080);
        painter.fill({area.width - 1, tabsHeight, 1, area.height - tabsHeight}, 0xff808080);
        painter.fill({0, area.height - 1, area.width, 1}, 0xff808080);
    }

    NSView* owner_;
    const bool japanese_;
    Actions actions_;
    NSWindow* window_ = nil;
    ProducerHelpWindowDelegate* delegate_ = nil;
    ProducerClassicDialogView* root_ = nil;
    ProducerClassicDialogView* nav_ = nil;
    id keyMonitor_ = nil;
    bool showNavigation_ = true, applyTopicPosition_ = false;
    Page page_ = contents;
    int textSize_ = 0;
    std::array<ProducerClassicExactButton*, buttonCount> buttons_{};
    std::array<ProducerClassicExactButton*, pageCount> tabs_{};
    std::array<std::string, buttonCount> captions_;
    std::array<std::string, pageCount> tabTitles_;
    std::optional<double> pendingScroll_;
    std::string pendingAnchor_;
    NativeHelpArticle article_;
    NativeHelpContents contents_;
    NativeHelpTopicList index_, search_;
    sequence::View surface_, tabsBackground_;
};

NativeHelpWindow::NativeHelpWindow(void* owner, HelpRect placement, bool japanese, std::vector<NativeHelpContents::Topic> topics,
                                  Actions actions)
    : impl_(std::make_unique<Impl>(static_cast<NSView*>(owner), placement, japanese, std::move(topics), std::move(actions))) {}
NativeHelpWindow::~NativeHelpWindow() = default;
bool NativeHelpWindow::isVisible() const { return impl_->isVisible(); }
bool NativeHelpWindow::isActive() const { return impl_->isActive(); }
void NativeHelpWindow::show() { impl_->show(); }
void NativeHelpWindow::close() { impl_->close(); }
bool NativeHelpWindow::snapshot(const char* path) const { return impl_->snapshot(path); }
double NativeHelpWindow::scrollOffset() const { return impl_->scrollOffset(); }
void NativeHelpWindow::setTopic(const std::string& id, std::string title, std::vector<NativeHelpArticle::Row> rows,
                               const std::string& anchor, std::optional<double> scroll, bool back, bool forward) {
    impl_->setTopic(id, std::move(title), std::move(rows), anchor, scroll, back, forward);
}

}
