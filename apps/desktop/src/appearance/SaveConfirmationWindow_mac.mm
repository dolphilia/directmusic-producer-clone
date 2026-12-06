#include "SaveConfirmationWindow.h"

#include "AppKitModalWindow.h"
#include "ClassicDialogControls_mac.h"
#include "SaveConfirmationPaint.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <array>
#include <utility>

@interface ProducerSaveConfirmationCaption : NSView
@end

@implementation ProducerSaveConfirmationCaption
- (void)mouseDown:(NSEvent*)event {
    if (!(event.modifierFlags & NSEventModifierFlagControl))
        [self.window performWindowDragWithEvent:event];
}
@end

@interface ProducerSaveConfirmationClose : ProducerClassicExactButton
@end

@implementation ProducerSaveConfirmationClose
- (BOOL)acceptsFirstResponder { return NO; }
@end

namespace desktop {
namespace {
using sequence::Rect;
using Choice = DocumentCloseChoice;
constexpr auto title = "DirectMusic Producer";
constexpr float width = 466, frame = 3, captionHeight = 18;
constexpr float bodyTop = frame + captionHeight, messageWidth = width - 2 * frame - 70;
constexpr Rect caption{frame, frame, width - 2 * frame, captionHeight};
constexpr Rect closeBounds{width - frame - 18, caption.y + 2, 16, 14};
constexpr Rect warningBounds{frame + 11, bodyTop + 15, 30, 28};
struct Action {
    const char* label;
    Choice choice;
    int mnemonicIndex;
};
constexpr std::array actions{
    Action{"Yes", Choice::save, 0}, Action{"Yes All", Choice::saveAll, 4},
    Action{"No", Choice::discard, 0}, Action{"No All", Choice::discardAll, 1},
    Action{"Cancel", Choice::cancel, -1}
};

NSRect nativeRect(Rect bounds) { return NSMakeRect(bounds.x, bounds.y, bounds.width, bounds.height); }

}

struct SaveConfirmationWindow::Impl {
    struct Button {
        ProducerClassicExactButton* control = nil;
        Rect bounds;
        Action action{};
    };

    Impl(std::string text, bool batch)
        : message(std::move(text)), messageBounds{frame + 56, bodyTop + 12, messageWidth,
              static_cast<float>(saveConfirmationMessageHeight(message, messageWidth))},
          buttonY(std::max(bodyTop + 61, messageBounds.bottom() + 14)),
          bounds{0, 0, width, buttonY + frame + 30},
          surface([this](auto& painter) { paint(painter); },
              {.unavailableMessage = "Save confirmation unavailable",
               .failureVariable = "PRODUCER_SAVE_CONFIRMATION_SURFACE_FAILURE",
               .surfaceName = "Save confirmation", .stackBelowSubviews = true}) {
        auto* dragView = [[ProducerSaveConfirmationCaption alloc]
            initWithFrame:nativeRect({caption.x, caption.y, closeBounds.x - caption.x, caption.height})];
        [root addSubview:dragView];
        [dragView release];
        addClassicDialogLabel(root, messageBounds, message.c_str());

        closeButton = addButton([ProducerSaveConfirmationClose new], closeBounds, {"Close", Choice::cancel, -1});
        auto x = batch ? frame + 11 : frame + static_cast<int>((width - 2 * frame - (2 * 91 + 77)) / 2);
        for (const auto action : actions) {
            if (!batch && (action.choice == Choice::saveAll || action.choice == Choice::discardAll)) continue;
            buttons[count++] = addButton([ProducerClassicExactButton new], {x, buttonY, 77, 21}, action);
            x += 91;
        }
    }

    ~Impl() { window.close(); [root release]; }

    Button addButton(ProducerClassicExactButton* control, Rect rect, Action action) {
        control.title = [NSString stringWithUTF8String:action.label];
        control.frame = nativeRect(rect);
        control.buttonType = NSButtonTypeMomentaryPushIn;
        control.focusRingType = NSFocusRingTypeNone;
        control.target = control;
        control.action = @selector(invoke:);
        control->activate = [this, choice = action.choice] { window.finish(static_cast<int>(choice)); };
        control->redraw = [this] { surface.invalidate(bounds); };
        [root addSubview:control];
        [control release];
        return {control, rect, action};
    }

    bool attach(NSView* owner) {
        root.frame = owner.bounds;
        [owner addSubview:root];
        surface.attach(root, bounds);
        monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return key(event); }];
        focus(0);
        return true;
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        surface.detach();
        [root removeFromSuperview];
    }

    void focus(std::size_t index) { [root.window makeFirstResponder:buttons[index].control]; }

    std::size_t preferredIndex() const {
        for (std::size_t index = 0; index < count; ++index)
            if (buttons[index].control == root.window.firstResponder) return index;
        return 0;
    }

    NSEvent* key(NSEvent* event) {
        if (event.window != root.window) return event;
        const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift);
        const auto characters = event.charactersIgnoringModifiers.lowercaseString;
        if (event.keyCode == 48 && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) {
            const auto step = modifiers == 0 ? 1 : count - 1;
            focus((preferredIndex() + step) % count);
        } else if (event.keyCode == 53 || (modifiers == NSEventModifierFlagCommand && [characters isEqualToString:@"w"])) {
            window.finish(static_cast<int>(Choice::cancel));
        } else if (modifiers == 0 && (event.keyCode == 36 || event.keyCode == 76 || event.keyCode == 49)) {
            [buttons[preferredIndex()].control invoke:nil];
        } else if (!(modifiers & (NSEventModifierFlagCommand | NSEventModifierFlagControl)) && characters.length == 1) {
            for (const auto& button : std::span(buttons).first(count)) {
                const auto index = button.action.mnemonicIndex;
                if (index < 0) continue;
                auto* mnemonic = [button.control.title.lowercaseString substringWithRange:NSMakeRange(index, 1)];
                if ([characters isEqualToString:mnemonic]) {
                    [button.control invoke:nil];
                    return nil;
                }
            }
            return event;
        } else return event;
        return nil;
    }

    void paint(sequence::Painter& painter) const {
        static const auto warningSvg = sequence::bundledControlSvg("warning");
        static const auto closeSvg = sequence::bundledControlSvg("palette-close");
        const auto preferred = preferredIndex();
        std::array<SaveConfirmationButton, actions.size()> faces{};
        for (std::size_t i = 0; i < count; ++i) {
            const auto& button = buttons[i];
            faces[i] = {button.bounds, button.action.label, button.action.mnemonicIndex, button.control->pressed != NO,
                i == preferred, button.control == root.window.firstResponder, false};
        }
        paintSaveConfirmation(painter, {bounds, caption, messageBounds, warningBounds, title, message,
            std::span(faces).first(count), {closeBounds, {}, -1, closeButton.control->pressed != NO, false, false, true}},
            warningSvg, closeSvg);
    }

    const std::string message;
    const Rect messageBounds;
    const float buttonY;
    const Rect bounds;
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    Button closeButton;
    std::array<Button, actions.size()> buttons{};
    std::size_t count = 0;
    id monitor = nil;
    sequence::View surface;
    AppKitModalWindow window;
};

SaveConfirmationWindow::SaveConfirmationWindow(std::string message, bool batch)
    : impl_(std::make_unique<Impl>(std::move(message), batch)) {}
SaveConfirmationWindow::~SaveConfirmationWindow() = default;

bool SaveConfirmationWindow::show(void* owner, std::function<void(DocumentCloseChoice)> closed) {
    auto* content = impl_.get();
    return content->window.show(owner, title, static_cast<int>(content->bounds.width), static_cast<int>(content->bounds.height),
        [content](void* anchor) { return content->attach(static_cast<NSView*>(anchor)); }, [content] { content->detach(); },
        [closed = std::move(closed)](int result) { if (closed) closed(static_cast<Choice>(result)); },
        AppKitModalCaption::clientDrawn);
}

bool SaveConfirmationWindow::snapshot(const char* path) const {
    return impl_->window.visible() && snapshotClassicDialogView(impl_->root, path);
}

}
