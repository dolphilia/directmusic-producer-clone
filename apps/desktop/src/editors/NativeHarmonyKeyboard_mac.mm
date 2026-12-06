#include "NativeHarmonyKeyboard.h"

#include "HarmonyKeyboardPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/NativeAppKitWindow.h"
#include "../sequence/SequenceView.h"

#include <utility>
#include <vector>

namespace {
NSString* native(const std::string& text) { return [NSString stringWithUTF8String:text.c_str()]; }
NSRect native(desktop::sequence::Rect r) { return NSMakeRect(r.x, r.y, r.width, r.height); }
}

@interface ProducerHarmonyKeyboardView : ProducerClassicDialogView {
@public
    BOOL editable;
    std::function<void()> redraw;
    std::function<bool(NSEvent*)> handleKey;
    std::optional<NSRect> contentClip;
}
@end

@implementation ProducerHarmonyKeyboardView
- (BOOL)acceptsFirstResponder { return editable; }
- (BOOL)becomeFirstResponder { if (redraw) redraw(); return editable; }
- (BOOL)resignFirstResponder { if (redraw) redraw(); return YES; }
- (NSView*)hitTest:(NSPoint)point {
    if (contentClip && !NSPointInRect([self convertPoint:point fromView:self.superview], *contentClip)) return nil;
    return [super hitTest:point];
}
- (void)keyDown:(NSEvent*)event {
    if (!(handleKey && handleKey(event))) [super keyDown:event];
}
@end

@interface ProducerHarmonyKeyButton : ProducerClassicToolbarButton {
@public
    NSString* on;
    NSString* off;
}
@end

@implementation ProducerHarmonyKeyButton
- (BOOL)acceptsFirstResponder { return NO; }
- (NSRect)accessibilityFrame {
    auto* keyboard = static_cast<ProducerHarmonyKeyboardView*>(self.superview);
    if (!keyboard || !keyboard->contentClip) return [super accessibilityFrame];
    const auto visible = NSIntersectionRect(self.frame, *keyboard->contentClip);
    return [keyboard.window convertRectToScreen:[keyboard convertRect:visible toView:nil]];
}
- (id)accessibilityValue { return self.state == NSControlStateValueOn ? on : off; }
- (void)dealloc {
    [on release];
    [off release];
    [super dealloc];
}
@end

namespace desktop {

struct NativeHarmonyKeyboard::Impl {
    std::string title;
    int octaves;
    std::uint32_t selectedColour;
    std::function<void(unsigned)> toggle;
    State state;
    ProducerHarmonyKeyboardView* root = [ProducerHarmonyKeyboardView new];
    std::vector<ProducerHarmonyKeyButton*> keys;
    sequence::Rect bounds{};
    unsigned caret = 0;
    sequence::View face{[this](auto& painter) { paint(painter); }, {
        .unavailableMessage = "Harmony keyboard unavailable", .failureVariable = "PRODUCER_HARMONY_KEYBOARD_SURFACE_FAILURE",
        .surfaceName = "Harmony keyboard", .stackBelowSubviews = true}};

    Impl(std::string name, int octaves, const std::string& on, const std::string& off, std::function<void(unsigned)> action,
         std::uint32_t selectedColour)
        : title(std::move(name)), octaves(octaves), selectedColour(selectedColour), toggle(std::move(action)),
          keys(static_cast<std::size_t>(octaves) * 12) {
        root->redraw = [this] { redraw(); };
        root->handleKey = [this](NSEvent* event) { return handleKey(event); };
        for (const bool black : {false, true}) for (unsigned note = 0; note < keys.size(); ++note) {
            if (harmonyBlackKey(note) != black) continue;
            auto* key = [ProducerHarmonyKeyButton new];
            key.buttonType = NSButtonTypeMomentaryPushIn;
            key.focusRingType = NSFocusRingTypeNone;
            key.target = key;
            key.action = @selector(invoke:);
            key->preservesMouseFocus = YES;
            key->redraw = [this] { redraw(); };
            key->activate = [this, note] { activate(note); };
            key->on = [native(on) retain];
            key->off = [native(off) retain];
            [root addSubview:key];
            [key release];
            keys[note] = key;
        }
        update({}, true);
    }

    ~Impl() {
        detach();
        root->redraw = {};
        root->handleKey = {};
        [root release];
    }

    bool focused() const { return root.window && root.window.firstResponder == root; }
    bool focus() { return state.enabled && [root.window makeFirstResponder:root] == YES; }

    void activate(unsigned note) {
        if (!state.enabled || !root.window) return;
        caret = note;
        focus();
        redraw();
        if (toggle) toggle(note);
    }

    bool handleKey(NSEvent* event) {
        const auto modified = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl | NSEventModifierFlagOption);
        if (modified || event.charactersIgnoringModifiers.length != 1) return false;
        const auto key = [event.charactersIgnoringModifiers characterAtIndex:0];
        if (event.keyCode == 48 && root.nextKeyView) {
            NativeAppKitWindow::focusSiblingView(root, (event.modifierFlags & NSEventModifierFlagShift) != 0);
            return true;
        }
        if (key == ' ' || key == '\r' || key == NSEnterCharacter) {
            activate(caret);
            return true;
        }
        const auto before = caret;
        const auto last = static_cast<unsigned>(keys.size() - 1);
        if (key == NSLeftArrowFunctionKey && caret > 0) --caret;
        else if (key == NSRightArrowFunctionKey && caret < last) ++caret;
        else if (key == NSHomeFunctionKey) caret = 0;
        else if (key == NSEndFunctionKey) caret = last;
        else return false;
        if (before != caret) redraw();
        return true;
    }

    void update(State next, bool reset = false) {
        if (!reset && next == state) return;
        state = next;
        root->editable = next.enabled;
        for (unsigned note = 0; note < keys.size(); ++note) {
            auto* key = keys[note];
            const auto bit = std::uint64_t{1} << note;
            std::string description = title + " ";
            description += harmonyPitchName(note, state.flats);
            if (octaves > 1) description += std::to_string(note / 12 + 1);
            if (static_cast<int>(note) == state.root) description += " · root";
            if (state.outsideScale & bit) description += " · chord tone outside scale";
            key.title = native(description);
            key.toolTip = key.title;
            key.enabled = state.enabled;
            key.state = state.tones & bit ? NSControlStateValueOn : NSControlStateValueOff;
        }
        redraw();
    }

    void attach(void* owner, sequence::Rect rect, std::optional<sequence::Rect> clip) {
        auto* parent = static_cast<NSView*>(owner);
        const auto visible = clip ? rect.intersect(*clip) : rect;
        if (!parent || visible.empty()) {
            detach();
            return;
        }
        const auto localClip = visible == rect ? std::nullopt : std::optional(sequence::Rect{
            visible.x - rect.x, visible.y - rect.y, visible.width, visible.height});
        root->contentClip = localClip ? std::optional(native(*localClip)) : std::nullopt;
        root.frame = native(rect);
        if (root.superview != parent) [parent addSubview:root];
        bounds = {0, 0, rect.width, rect.height};
        for (unsigned note = 0; note < keys.size(); ++note) {
            keys[note].frame = native(harmonyKeyBounds(note, octaves, static_cast<int>(rect.width), static_cast<int>(rect.height)));
            keys[note].hidden = root->contentClip && !NSIntersectsRect(keys[note].frame, *root->contentClip);
        }
        face.setContentClip(localClip);
        face.attach(root, bounds);
        redraw();
    }

    void detach() {
        face.detach();
        [root removeFromSuperview];
    }

    void redraw() { face.invalidate(bounds); }

    void paint(sequence::Painter& painter) const {
        const auto point = [root.superview convertPoint:root.window.mouseLocationOutsideOfEventStream fromView:nil];
        auto* hoveredKey = [root hitTest:point];
        for (const bool black : {false, true}) for (unsigned note = 0; note < keys.size(); ++note) {
            if (harmonyBlackKey(note) != black) continue;
            const auto bit = std::uint64_t{1} << note;
            auto* key = keys[note];
            paintHarmonyKey(painter, harmonyKeyBounds(note, octaves, static_cast<int>(bounds.width), static_cast<int>(bounds.height)),
                {note, octaves, selectedColour, state.enabled, (state.tones & bit) != 0, (state.outsideScale & bit) != 0,
                 static_cast<int>(note) == state.root, key == hoveredKey && key->hovered == YES,
                 key->pressed == YES, focused() && caret == note});
        }
    }
};

NativeHarmonyKeyboard::NativeHarmonyKeyboard(std::string title, int octaves, std::string on, std::string off,
                                             std::function<void(unsigned)> toggle, std::uint32_t selectedColour)
    : impl_(std::make_unique<Impl>(std::move(title), octaves, on, off, std::move(toggle), selectedColour)) {}
NativeHarmonyKeyboard::~NativeHarmonyKeyboard() = default;
bool NativeHarmonyKeyboard::focused() const { return impl_->focused(); }
bool NativeHarmonyKeyboard::focus() { return impl_->focus(); }
void* NativeHarmonyKeyboard::nativeView() const { return impl_->root.superview ? impl_->root : nullptr; }
void NativeHarmonyKeyboard::attach(void* parent, sequence::Rect bounds, std::optional<sequence::Rect> clip) {
    impl_->attach(parent, bounds, clip);
}
void NativeHarmonyKeyboard::detach() { impl_->detach(); }
void NativeHarmonyKeyboard::update(State state) { impl_->update(state); }

}
