#include "NativeToolbarChoice.h"

#include "ClassicChoicePopup.h"
#include "ClassicComboPaint.h"
#include "ClassicDialogControls_mac.h"
#include "ClassicTextInput.h"
#include "NativeToolbarLayout_mac.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {
constexpr auto modifiers = NSEventModifierFlagCommand | NSEventModifierFlagControl
    | NSEventModifierFlagOption | NSEventModifierFlagShift;
}

@interface ProducerToolbarChoice : ProducerClassicDialogChoice {
@public
    std::function<void(int)> stepSelection;
    std::function<void()> contextMenu;
    std::function<void()> editCaption;
    std::function<bool(desktop::NativeToolbarChoice::Key)> unhandledKey;
    bool pressedCaption;
}
@end

@implementation ProducerToolbarChoice
- (BOOL)isAccessibilityElement {
    return !NSIsEmptyRect(desktop::visibleToolbarControl(self)) && [super isAccessibilityElement];
}
- (NSRect)accessibilityFrame {
    return [self.window convertRectToScreen:[self convertRect:desktop::visibleToolbarControl(self) toView:nil]];
}
- (void)mouseDown:(NSEvent*)event {
    if (contextMenu && (event.modifierFlags & NSEventModifierFlagControl)) [self rightMouseDown:event];
    else if (editCaption && self.enabled &&
        [self convertPoint:event.locationInWindow fromView:nil].x < NSWidth(self.bounds) - 16)
        pressedCaption = true;
    else [super mouseDown:event];
}
- (void)mouseUp:(NSEvent*)event {
    if (!std::exchange(pressedCaption, false)) {
        [super mouseUp:event];
        return;
    }
    auto caption = NSInsetRect(self.bounds, 1, 1);
    caption.size.width -= 15;
    if (self.enabled && NSPointInRect([self convertPoint:event.locationInWindow fromView:nil], caption))
        editCaption();
}
- (BOOL)becomeFirstResponder {
    const auto accepted = [super becomeFirstResponder];
    if (accepted && editCaption && NSApp.currentEvent.type == NSEventTypeKeyDown && NSApp.currentEvent.keyCode == 48) {
        dispatch_async(dispatch_get_main_queue(), ^{
            if (self.window.firstResponder == self && self->editCaption) self->editCaption();
        });
    }
    return accepted;
}
- (void)rightMouseDown:(NSEvent*)event {
    if (contextMenu && self.enabled) {
        [self.window makeFirstResponder:self];
        contextMenu();
    } else [super rightMouseDown:event];
}
- (void)keyDown:(NSEvent*)event {
    const auto held = event.modifierFlags & modifiers;
    if (held == 0) {
        switch (event.keyCode) {
            case 36: case 49: case 76: case 118:
                [self invoke:self];
                return;
            case 123: case 126:
                if (contextMenu) [self invoke:self];
                else stepSelection(-1);
                return;
            case 124: case 125:
                if (contextMenu) [self invoke:self];
                else stepSelection(1);
                return;
        }
    } else if (held == NSEventModifierFlagOption && event.keyCode == 125) {
        [self invoke:self];
        return;
    } else if (held == NSEventModifierFlagShift && event.keyCode == 109 && contextMenu && self.enabled) {
        contextMenu();
        return;
    }
    const auto* key = event.charactersIgnoringModifiers;
    if (unhandledKey && key.length == 1 && unhandledKey({
        [key characterAtIndex:0], (held & NSEventModifierFlagShift) != 0,
        (held & NSEventModifierFlagControl) != 0, (held & NSEventModifierFlagOption) != 0,
        (held & NSEventModifierFlagCommand) != 0})) return;
    [super keyDown:event];
}
@end

namespace desktop {

struct NativeToolbarChoice::Impl {
    ProducerToolbarChoice* button = [ProducerToolbarChoice new];
    std::vector<Item> items;
    std::string title, placeholder;
    int selected = 0;
    float latinHeight = 11, japaneseHeight = 10.6f;
    bool choicePopup = false;
    std::function<bool()> canChoose;
    std::function<void(int)> select;
    std::function<void(sequence::Rect)> redraw;
    ClassicChoicePopup popup;
    std::function<void(std::string)> submitText;
    std::function<void(bool)> tabFromText;
    std::unique_ptr<ClassicTextInput> textEntry;
    std::shared_ptr<int> entryGeneration = std::make_shared<int>(0);

    Impl(const std::string& title, const std::string& tooltip, std::function<void(int)> choice,
         std::function<void(sequence::Rect)> invalidation)
        : title(title), select(std::move(choice)), redraw(std::move(invalidation)) {
        button.title = [NSString stringWithUTF8String:title.c_str()];
        button.toolTip = [NSString stringWithUTF8String:tooltip.c_str()];
        button.buttonType = NSButtonTypeMomentaryPushIn;
        button.focusRingType = NSFocusRingTypeNone;
        button.target = button;
        button.action = @selector(invoke:);
        button->activate = [this] { show(false); };
        button->openOnMouseDown = [this] { show(true); };
        button->selectedCaption = [this] {
            auto selectedText = caption();
            return submitText && selectedText.empty() ? placeholder : selectedText;
        };
        button->redraw = [this] { refresh(); };
        button->stepSelection = [this](int direction) {
            const auto match = std::ranges::find(items, selected, &Item::id);
            const auto next = match - items.begin() + direction;
            if (next >= 0 && next < static_cast<std::ptrdiff_t>(items.size()))
                choose(items[static_cast<std::size_t>(next)].id);
        };
    }

    ~Impl() {
        entryGeneration.reset();
        textEntry.reset();
        dismiss();
        [button removeFromSuperview];
        button->editCaption = {};
        button->unhandledKey = {};
        [button release];
    }

    std::string caption() const {
        const auto match = std::ranges::find(items, selected, &Item::id);
        return match == items.end() ? std::string{} : match->caption;
    }

    void refresh() const { redraw(toolbarRegion(button.frame)); }

    bool focus() const {
        if (!canOpen() || !button.window.isVisible) return false;
        if (!button.window.isKeyWindow) [button.window makeKeyAndOrderFront:nil];
        return [button.window makeFirstResponder:button];
    }

    void closeTextEntry() {
        ++*entryGeneration;
        textEntry.reset();
    }

    void positionTextEntry() {
        auto frame = toolbarRegion(NSInsetRect(button.frame, 1, 1));
        frame.width -= 15;
        const auto clip = toolbarRegion(button.superview.visibleRect);
        if (!textEntry->attach(button.superview, frame, clip, ClassicTextInput::Host::peer)) closeTextEntry();
    }

    void startTextEntry() {
        if (textEntry || !canOpen()) return;
        dismiss();
        const auto generation = ++*entryGeneration;
        const auto finish = [this, weak = std::weak_ptr(entryGeneration), generation](
                std::optional<std::string> value, bool restore, std::optional<bool> tab = {}) {
            dispatch_async(dispatch_get_main_queue(), ^{
                auto live = weak.lock();
                if (!live || *live != generation) return;
                live.reset();
                closeTextEntry();
                if (value) submitText(*value);
                if (weak.expired()) return;
                if (tab && tabFromText) tabFromText(*tab);
                else if (restore) focus();
            });
        };
        ClassicTextInput::Actions actions;
        actions.submit = [finish](auto text) { finish(std::move(text), true); };
        actions.cancel = [finish](bool restore) { finish({}, restore); };
        actions.blur = [finish](auto text) { finish(std::move(text), false); };
        actions.tab = [this, finish](bool backwards) { finish(textEntry->text(), true, backwards); };
        ClassicTextInput::Style style;
        style.size = 10;
        style.textInset = {3, 0};
        style.editingInset = {3, 3};
        style.border = ClassicTextInput::Border::focusOutline;
        const auto label = caption();
        textEntry = std::make_unique<ClassicTextInput>(title, label.empty() ? placeholder : label,
            std::move(actions), std::move(style));
        positionTextEntry();
        if (textEntry && !textEntry->focus()) closeTextEntry();
    }

    void choose(int id) {
        if (id <= 0) return;
        if (canChoose) {
            if (!canChoose()) return;
        } else {
            if (id == selected) return;
            selected = id;
            refresh();
        }
        select(id);
    }

    void dismiss() {
        popup.close();
        choicePopup = false;
        [button setChoiceExpanded:NO];
    }

    void show(bool pressed) {
        if (!canOpen() || popup.visible() || items.empty()) return;
        int width = static_cast<int>(button.frame.size.width);
        std::vector<ClassicPopupItem> rows;
        rows.reserve(items.size());
        for (const auto& entry : items) {
            const auto size = classicDialogCaptionHeight(entry.caption, latinHeight, japaneseHeight);
            width = std::max(width, static_cast<int>(std::ceil(sequence::measureText(entry.caption, sequence::Font::caption, size))) + 24);
            rows.push_back({entry.id, entry.caption, size, true});
        }
        ClassicPopupOptions options{toolbarRegion(button.frame), 13, width, selected, 0xff0066b8,
            "PRODUCER_COMBO_POPUP_SURFACE_FAILURE", ClassicPopupStyle::list, 6};
        options.openedOnMouseDown = pressed;
        options.canActivate = canChoose;
        options.accessibilityLabel = title;
        if (!popup.open(button.superview, std::move(options), std::move(rows), [this](int choice) {
            choicePopup = false;
            [button setChoiceExpanded:NO];
            refresh();
            choose(choice);
        })) return;
        choicePopup = true;
        [button setChoiceExpanded:YES];
        refresh();
    }

    bool canOpen() const {
        return button.enabled && button.window && !NSIsEmptyRect(visibleToolbarControl(button));
    }

    void showContextAction(std::string text, bool enabled, std::function<void()> action) {
        dismiss();
        if (!canOpen()) return;
        const auto fontSize = classicDialogCaptionHeight(text, 12, 12.9f);
        const auto width = static_cast<int>(std::ceil(sequence::measureText(text, sequence::Font::caption, fontSize))) + 39;
        ClassicPopupOptions options{toolbarRegion(button.frame), 17, width, 0, 0xff2d91e8,
            "PRODUCER_COMBO_POPUP_SURFACE_FAILURE", ClassicPopupStyle::compactMenu};
        options.accessibilityLabel = title;
        popup.open(button.superview, std::move(options), {{1, std::move(text), fontSize, enabled}},
            [this, action = std::move(action)](int choice) {
                if (choice == 1 && button.enabled) action();
            });
    }
};

NativeToolbarChoice::NativeToolbarChoice(std::string title, std::string tooltip,
    std::function<void(int)> select, std::function<void(sequence::Rect)> redraw)
    : impl_(std::make_unique<Impl>(title, tooltip, std::move(select), std::move(redraw))) {}
NativeToolbarChoice::~NativeToolbarChoice() = default;
void NativeToolbarChoice::place(void* host, sequence::Rect frame) {
    auto* parent = static_cast<NSView*>(host);
    if (!parent || parent != impl_->button.superview) {
        impl_->dismiss();
        impl_->closeTextEntry();
        [impl_->button removeFromSuperview];
        [parent addSubview:impl_->button];
    }
    impl_->button.frame = toolbarRect(frame);
    if (impl_->textEntry) impl_->positionTextEntry();
}
void NativeToolbarChoice::setPlaceholder(std::string text) {
    if (impl_->placeholder == text) return;
    impl_->placeholder = std::move(text);
    impl_->refresh();
}
void NativeToolbarChoice::setEnabled(bool enabled) {
    if (impl_->button.enabled == enabled) return;
    impl_->button.enabled = enabled;
    if (!enabled) impl_->dismiss();
    impl_->refresh();
}
void NativeToolbarChoice::setTooltip(std::string text) {
    auto* tip = [NSString stringWithUTF8String:text.c_str()];
    if (![impl_->button.toolTip isEqualToString:tip]) impl_->button.toolTip = tip;
}
void NativeToolbarChoice::setCaptionHeights(float latin, float japanese) {
    impl_->latinHeight = latin;
    impl_->japaneseHeight = japanese;
    impl_->refresh();
}
void NativeToolbarChoice::setTextEntry(std::function<void(std::string)> submit, std::function<void(bool)> tab) {
    impl_->submitText = std::move(submit);
    impl_->tabFromText = std::move(tab);
    impl_->button->editCaption = [this] { impl_->startTextEntry(); };
}
void NativeToolbarChoice::setUnhandledKey(std::function<bool(Key)> handler) {
    impl_->button->unhandledKey = std::move(handler);
}
void NativeToolbarChoice::setModelControlledMenu(std::function<bool()> canChoose, std::function<void()> context) {
    impl_->canChoose = std::move(canChoose);
    impl_->button->contextMenu = std::move(context);
}
void NativeToolbarChoice::setItems(std::vector<Item> items, int selected) {
    impl_->dismiss();
    impl_->items = std::move(items);
    impl_->selected = selected;
    impl_->refresh();
}
void NativeToolbarChoice::setSelected(int selected) {
    if (impl_->selected == selected) return;
    impl_->selected = selected;
    impl_->refresh();
}
int NativeToolbarChoice::selected() const { return impl_->selected; }
void NativeToolbarChoice::dismiss() { impl_->dismiss(); }
bool NativeToolbarChoice::focus() { return impl_->focus(); }
void NativeToolbarChoice::show() { impl_->show(false); }
void NativeToolbarChoice::showContextAction(std::string text, bool enabled, std::function<void()> action) {
    impl_->showContextAction(std::move(text), enabled, std::move(action));
}
bool NativeToolbarChoice::displayed() const { return impl_->button.window.isVisible; }
std::string NativeToolbarChoice::caption() const { return impl_->caption(); }
void NativeToolbarChoice::paint(sequence::Painter& painter) const {
    const auto text = impl_->caption();
    const auto* button = impl_->button;
    const auto& caption = text.empty() ? impl_->placeholder : text;
    const auto enabled = button.enabled == YES;
    paintClassicCombo(painter, toolbarRegion(button.frame),
        {.caption = caption, .textHeight = classicDialogCaptionHeight(caption, impl_->latinHeight, impl_->japaneseHeight),
         .background = enabled ? 0xffffffffu : 0xfff0f0f0u, .arrowInk = enabled ? 0xff000000u : 0xff808080u,
         .enabled = enabled, .focused = enabled && !impl_->submitText && button.window.firstResponder == button,
         .popupOpen = impl_->choicePopup && impl_->popup.visible(), .placeholder = text.empty()});
}

}
