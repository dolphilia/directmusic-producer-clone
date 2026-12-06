#include "InsertEffectContent.h"

#include "ClassicButtonPaint.h"
#include "ClassicComboPaint.h"
#include "ClassicDialogControls_mac.h"
#include "ClassicTextInput.h"

#include <algorithm>
#include <utility>

@interface ProducerEffectTypeButton : ProducerClassicDialogButton
@end

@implementation ProducerEffectTypeButton
- (NSString*)accessibilityRole { return NSAccessibilityPopUpButtonRole; }
- (NSString*)accessibilityTitle { return self.accessibilityLabel; }
- (id)accessibilityValue { return self.title; }
- (void)mouseDown:(NSEvent*)event {
    if ((event.modifierFlags & NSEventModifierFlagControl) != 0) return;
    [self.window makeFirstResponder:self];
    [self invoke:self];
}
@end

namespace desktop {
namespace {
using sequence::Rect;
constexpr Rect bounds{0, 0, InsertEffectContent::width(), InsertEffectContent::height()};
constexpr Rect captionFrame{0, 0, InsertEffectContent::width(), 24};
constexpr Rect typeLabel{13, 33, 253, 17}, typeFrame{13, 52, 255, 19};
constexpr Rect nameLabel{13, 78, 170, 17}, nameFrame{13, 99, 162, 19};
constexpr Rect acceptFrame{13, 143, 74, 23}, cancelFrame{196, 143, 74, 23};
constexpr auto popupFailure = "PRODUCER_COMBO_POPUP_SURFACE_FAILURE";

NSRect nativeRect(Rect rect) { return NSMakeRect(rect.x, rect.y, rect.width, rect.height); }

ClassicTextInput::Style nameStyle() {
    ClassicTextInput::Style style;
    style.size = 9.5f;
    style.textInset = {5, 0};
    style.editingInset = {1, 2};
    style.border = ClassicTextInput::Border::simpleInset;
    style.centreUnfocusedText = true;
    style.characterLimit = 255;
    return style;
}
}

struct InsertEffectContent::Impl {
    Impl(std::vector<Entry> choices, int selectedId, Finish callback)
        : entries(std::move(choices)), finish(std::move(callback)),
          surface([this](auto& painter) { paint(painter); }, {"Insert New Effect unavailable", {}, false,
              "PRODUCER_AUDIOPATH_INSERT_EFFECT_SURFACE_FAILURE", "Insert New Effect"}),
          name("Instance name", "", {[this](std::string) { submit(); },
              [this](bool requested) { if (requested) finish(std::nullopt); }, {},
              [this](bool backwards) { focus(backwards ? type : accept); }, [](std::string) {}}, nameStyle()) {
        [root addSubview:inputAnchor];
        auto* caption = [[[ProducerClassicDialogView alloc] initWithFrame:nativeRect(captionFrame)] autorelease];
        [caption setAccessibilityElement:YES];
        [caption setAccessibilityRole:NSAccessibilityStaticTextRole];
        [caption setAccessibilityValue:[NSString stringWithUTF8String:InsertEffectContent::title]];
        [root addSubview:caption];
        configure(type, typeFrame, [this] { openChoices(); });
        configure(accept, acceptFrame, [this] { submit(); });
        configure(cancel, cancelFrame, [this] { finish(std::nullopt); });
        type.accessibilityLabel = @"Base on existing effect";
        accept.title = @"OK";
        cancel.title = @"Cancel";
        choose(selectedId);
    }

    ~Impl() {
        detach();
        [root release];
        [inputAnchor release];
        [type release];
        [accept release];
        [cancel release];
    }

    void configure(ProducerClassicDialogButton* button, Rect frame, std::function<void()> action) {
        button.frame = nativeRect(frame);
        button.buttonType = NSButtonTypeMomentaryPushIn;
        button.focusRingType = NSFocusRingTypeNone;
        button.target = button;
        button.action = @selector(invoke:);
        button->redraw = [this] { surface.invalidate(bounds); };
        button->activate = std::move(action);
        [root addSubview:button];
    }

    bool attach(NSView* anchor) {
        auto* host = hostForClassicDialog(anchor);
        if (!host) return false;
        window = anchor.window;
        root.frame = [anchor convertRect:anchor.bounds toView:host];
        [host addSubview:root positioned:NSWindowAbove relativeTo:nil];
        surface.attach(root, bounds);
        inputAnchor.frame = root.bounds;
        [root addSubview:inputAnchor positioned:NSWindowAbove relativeTo:nil];
        if (!name.attach(inputAnchor, nameFrame)) return false;
        for (ProducerClassicDialogButton* button : {static_cast<ProducerClassicDialogButton*>(type), accept, cancel})
            [root addSubview:button positioned:NSWindowAbove relativeTo:nil];
        monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return keyDown(event); }];
        focus(type);
        return true;
    }

    void detach() {
        menu.close();
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        name.detach(false);
        surface.detach();
        [root removeFromSuperview];
        window = nil;
    }

    void paint(sequence::Painter& painter) const {
        using sequence::Font;
        painter.fill(bounds, 0xffeeeeee);
        painter.fill(captionFrame, 0xfff4f4f4);
        painter.fill({0, captionFrame.height - 1, captionFrame.width, 1}, 0xffa0a0a0);
        painter.text(captionFrame, InsertEffectContent::title, Font::caption, 13, 0xff000000, sequence::TextAlignment::centre);
        painter.text(typeLabel, "Base on existing effect:", Font::caption, 11, 0xff000000);
        painter.text(nameLabel, "Instance name:", Font::caption, 11, 0xff000000);
        const auto& item = entries[selected].item;
        ClassicComboState combo{item.caption, item.textHeight};
        combo.pressed = type->pressed;
        combo.popupOpen = menu.visible();
        combo.focused = window.firstResponder == type && !combo.popupOpen;
        paintClassicCombo(painter, typeFrame, combo);
        const bool cancelFocus = window.firstResponder == cancel;
        paintClassicButton(painter, acceptFrame, {"OK", 11, accept.enabled == YES, accept->hovered == YES,
            accept->pressed == YES, accept.enabled && !cancelFocus, window.firstResponder == accept});
        paintClassicButton(painter, cancelFrame, {"Cancel", 11, true, cancel->hovered == YES,
            cancel->pressed == YES, cancelFocus, cancelFocus});
    }

    void focus(ProducerClassicDialogButton* button) {
        [window makeFirstResponder:button];
        surface.invalidate(bounds);
    }

    void choose(int id) {
        const auto entry = std::ranges::find_if(entries, [id](const auto& choice) { return choice.item.id == id; });
        if (entry == entries.end()) return;
        selected = static_cast<std::size_t>(entry - entries.begin());
        type.title = [NSString stringWithUTF8String:entry->item.caption.c_str()];
        accept.enabled = entry->item.enabled;
        name.setEnabled(entry->item.enabled);
        name.setText(entry->defaultName);
        if (type.window) NSAccessibilityPostNotification(type, NSAccessibilityValueChangedNotification);
        surface.invalidate(bounds);
    }

    void openChoices() {
        if (menu.visible()) return;
        std::vector<ClassicPopupItem> items;
        items.reserve(entries.size());
        for (const auto& entry : entries) items.push_back(entry.item);
        ClassicPopupOptions options{typeFrame, 12, static_cast<int>(typeFrame.width), entries[selected].item.id,
            0xff0066b8, popupFailure, ClassicPopupStyle::list, 7};
        options.showScrollbarArrows = false;
        options.accessibilityLabel = "Base on existing effect";
        if (menu.open(root, options, std::move(items), [this](int id) {
                focus(type);
                if (id != entries[selected].item.id) choose(id);
            })) surface.invalidate(typeFrame);
    }

    void submit() {
        if (accept.enabled) finish(Choice{entries[selected].item.id, name.text()});
    }

    NSEvent* keyDown(NSEvent* event) {
        if (!window.keyWindow || (event.window && event.window != window) || menu.visible() || name.focused()) return event;
        auto* responder = window.firstResponder;
        const auto mods = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagOption
            | NSEventModifierFlagControl | NSEventModifierFlagShift);
        const auto key = event.keyCode;
        if (key == 48 && (mods == 0 || mods == NSEventModifierFlagShift)) {
            const bool backwards = mods == NSEventModifierFlagShift;
            if (responder == type && !backwards && accept.enabled) name.focus();
            else if (responder == accept && backwards) name.focus();
            else if (responder == cancel && !backwards) focus(type);
            else if (responder == cancel && accept.enabled) focus(accept);
            else if (responder == cancel) focus(type);
            else focus(cancel);
        } else if (responder == type && key == 125 && mods == NSEventModifierFlagOption) {
            openChoices();
        } else if (mods != 0) {
            return event;
        } else if (key == 53) {
            finish(std::nullopt);
        } else if (key == 36 || key == 76 || (key == 49 && (responder == type || responder == accept || responder == cancel))
            || (key == 118 && responder == type)) {
            if (responder == type) openChoices();
            else if (responder == cancel) finish(std::nullopt);
            else submit();
        } else if (responder == type && key >= 123 && key <= 126) {
            const int step = key == 124 || key == 125 ? 1 : -1;
            const auto size = static_cast<int>(entries.size());
            for (auto index = static_cast<int>(selected) + step; index >= 0 && index < size; index += step) {
                const auto& item = entries[static_cast<std::size_t>(index)].item;
                if (!item.enabled) continue;
                choose(item.id);
                break;
            }
        } else return event;
        return nil;
    }

    std::vector<Entry> entries;
    Finish finish;
    sequence::View surface;
    ClassicTextInput name;
    ClassicChoicePopup menu;
    std::size_t selected = 0;
    NSView* root = [ProducerClassicDialogView new];
    NSView* inputAnchor = [ProducerClassicDialogView new];
    ProducerEffectTypeButton* type = [ProducerEffectTypeButton new];
    ProducerClassicDialogButton* accept = [ProducerClassicDialogButton new];
    ProducerClassicDialogButton* cancel = [ProducerClassicDialogButton new];
    NSWindow* window = nil;
    id monitor = nil;
};

InsertEffectContent::InsertEffectContent(std::vector<Entry> entries, int selectedId, Finish finish)
    : impl(std::make_unique<Impl>(std::move(entries), selectedId, std::move(finish))) {}
InsertEffectContent::~InsertEffectContent() = default;
bool InsertEffectContent::attach(void* parent) { return impl->attach(static_cast<NSView*>(parent)); }
void InsertEffectContent::detach() { impl->detach(); }
bool InsertEffectContent::snapshot(const char* path) const { return snapshotClassicDialogView(impl->root, path); }
bool InsertEffectContent::snapshotChoices(const char* path) const { return impl->menu.writePNG(path); }

}
