#include "ClassicMessageWindow.h"

#include "AppKitModalWindow.h"
#include "ClassicDialogControls_mac.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <ranges>
#include <utility>

@interface ProducerClassicMessageView : ProducerClassicDialogView
@end

@implementation ProducerClassicMessageView
- (void)mouseDown:(NSEvent*)event {
    if (event.modifierFlags & NSEventModifierFlagControl) {
        [super mouseDown:event];
        return;
    }
    [self.window performWindowDragWithEvent:event];
}
@end

namespace desktop {
namespace {

using sequence::Font;
using sequence::Rect;

constexpr int minimumWidth = 350;
constexpr int iconWidth = 80;
constexpr int buttonGap = 16;
constexpr int horizontalMargin = 20;
// The standalone notices leave extra space around the message and beneath the button.
constexpr int standaloneAllowance = 50;

std::vector<std::shared_ptr<class ClassicMessageWindow>>& shownMessages() {
    static std::vector<std::shared_ptr<ClassicMessageWindow>> items;
    return items;
}

float longestLine(std::string_view text, Font font, float size) {
    float longest = 0;
    for (;;) {
        const auto end = text.find('\n');
        longest = std::max(longest, sequence::measureText(text.substr(0, end), font, size));
        if (end == std::string_view::npos) return longest;
        text.remove_prefix(end + 1);
    }
}

class ClassicMessageWindow {
public:
    ClassicMessageWindow(ClassicMessageOptions options, NSView* owner)
        : options_(std::move(options)), surface_([this](auto& painter) { paint(painter); },
              {.unavailableMessage = "Message display unavailable", .failureVariable = "PRODUCER_WARNING_SURFACE_FAILURE",
               .surfaceName = options_.icon == MessageBoxIcon::warning ? "Generated warning" : "Generated message box",
               .stackBelowSubviews = true}) {
        auto* screen = owner.window.screen;
        if (!screen) screen = NSScreen.mainScreen;
        const auto maximumWidth = std::max(minimumWidth, static_cast<int>(NSWidth(screen.visibleFrame) * 0.7));
        const auto maximumHeight = std::max(150, static_cast<int>(NSHeight(screen.visibleFrame)) - 50);
        const auto iconSpace = options_.icon == MessageBoxIcon::none ? 0 : iconWidth;
        const auto titleSize = options_.compactButtons ? 16.5f : 18.f;
        const auto messageSize = options_.compactButtons ? 15.f : 16.f;
        const auto messageGap = options_.compactButtons ? 14.f : 16.f;
        auto textWidth = std::max(longestLine(options_.title, Font::captionBold, titleSize),
                                  longestLine(options_.message, Font::caption, messageSize));
        // Wrap long paths before sizing the window so a single path cannot set the dialog width.
        const auto wrappingWidth = std::min(static_cast<float>(maximumWidth - iconSpace - 2 * horizontalMargin),
                                            300.f + 2 * std::floor(std::sqrt(messageSize * textWidth)));
        if (textWidth > wrappingWidth) {
            textWidth = std::max(sequence::measureParagraphWidth(options_.title, Font::captionBold, titleSize, wrappingWidth),
                                 sequence::measureParagraphWidth(options_.message, Font::caption, messageSize, wrappingWidth));
        }
        const bool manyActions = options_.buttons.size() > 1;
        const auto buttonHeight = options_.compactButtons ? 28 : 40;
        const auto buttonPadding = manyActions ? buttonHeight : 28;
        const auto latinLabelSize = options_.compactButtons ? 12.f : (manyActions ? 16.f : 15.f);
        const auto japaneseLabelSize = !options_.compactButtons && manyActions ? latinLabelSize : 9.f;
        int buttonWidth = -buttonGap;
        for (const auto& item : options_.buttons) {
            const auto labelSize = classicDialogCaptionHeight(item.label, latinLabelSize, japaneseLabelSize);
            const auto width = std::max(60, buttonPadding + static_cast<int>(std::ceil(
                sequence::measureText(item.label, Font::caption, labelSize))));
            faces_.push_back({0, 0, static_cast<float>(width), static_cast<float>(buttonHeight)});
            buttonWidth += width + buttonGap;
        }
        const auto preferredWidth = std::max(minimumWidth, static_cast<int>(textWidth) + iconSpace + 2 * horizontalMargin);
        const auto width = std::max(buttonWidth + 2 * horizontalMargin, std::min(preferredWidth, maximumWidth));
        const auto availableWidth = static_cast<float>(width - iconSpace - 2 * horizontalMargin);
        const auto lineWidth = width >= preferredWidth ? std::max(availableWidth, std::ceil(textWidth)) : availableWidth;
        const auto titleHeight = sequence::measureParagraphHeight(options_.title, Font::captionBold, titleSize, lineWidth);
        const auto messageHeight = options_.message.empty() ? 0.f
            : messageGap + sequence::measureParagraphHeight(options_.message, Font::caption, messageSize, lineWidth);
        const auto preferredHeight = 60 + buttonHeight + static_cast<int>(std::ceil(titleHeight + messageHeight));
        const auto height = std::min(preferredHeight, maximumHeight);
        const auto standalone = options_.centreOnDisplay;
        const auto allowance = standalone ? standaloneAllowance : 0;
        bounds_ = {0, 0, static_cast<float>(width + allowance), static_cast<float>(height + allowance)};
        if (standalone) {
            const auto visible = screen.visibleFrame;
            const auto left = NSMidX(visible) - bounds_.width / 2;
            const auto top = NSMaxY(NSScreen.screens.firstObject.frame) - NSMidY(visible) - bounds_.height / 2;
            placement_ = Rect{static_cast<float>(std::floor(left)), static_cast<float>(std::floor(top)),
                              bounds_.width, bounds_.height};
        }

        const auto label = options_.message.empty() ? options_.title : options_.title + ". " + options_.message;
        addClassicDialogLabel(root_, {11, 11, static_cast<float>(width - 22), static_cast<float>(height - 12)}, label.c_str());
        auto left = static_cast<float>((width + allowance - buttonWidth) / 2);
        const auto top = static_cast<float>(std::nearbyint(height * 0.95)) - (standalone ? 0 : buttonHeight);
        for (std::size_t index = 0; index < faces_.size(); ++index) {
            auto& frame = faces_[index];
            frame.x = left;
            frame.y = top;
            addButton(index);
            left += frame.width + buttonGap;
        }
    }

    ~ClassicMessageWindow() {
        window_.close();
        [root_ release];
    }

    bool show(NSView* owner, std::function<void(int)> complete) {
        return window_.show(owner, options_.title.c_str(), static_cast<int>(bounds_.width), static_cast<int>(bounds_.height),
            [this](void* view) { return attach(static_cast<NSView*>(view)); }, [this] { detach(); },
            std::move(complete), AppKitModalCaption::custom, placement_, true);
    }

    bool snapshot(const char* path) const { return window_.visible() && snapshotClassicDialogView(root_, path); }

private:
    void addButton(std::size_t index) {
        const auto frame = faces_[index];
        auto* control = [ProducerClassicExactButton new];
        control.frame = NSMakeRect(frame.x, frame.y, frame.width, frame.height);
        control.title = [NSString stringWithUTF8String:options_.buttons[index].label.c_str()];
        control.buttonType = NSButtonTypeMomentaryPushIn;
        control.focusRingType = NSFocusRingTypeNone;
        control.target = control;
        control.action = @selector(invoke:);
        control->redraw = [this] { surface_.invalidate(bounds_); };
        control->activate = [this, index] { window_.finish(options_.buttons[index].result); };
        controls_.push_back(control);
        [root_ addSubview:control];
        [control release];
    }

    bool attach(NSView* owner) {
        root_.frame = owner.bounds;
        [owner addSubview:root_];
        surface_.attach(root_, bounds_);
        monitor_ = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return key(event); }];
        [root_.window makeFirstResponder:controls_[options_.preferred]];
        return true;
    }

    void detach() {
        if (monitor_) [NSEvent removeMonitor:std::exchange(monitor_, nil)];
        surface_.detach();
        [root_ removeFromSuperview];
    }

    std::size_t focused() const {
        const auto found = std::ranges::find(controls_, root_.window.firstResponder);
        return found == controls_.end() ? options_.preferred : static_cast<std::size_t>(found - controls_.begin());
    }

    NSEvent* key(NSEvent* event) {
        if (event.window != root_.window) return event;
        const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift);
        if (event.keyCode == 48 && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) {
            const auto count = controls_.size();
            const auto next = (focused() + (modifiers ? count - 1 : 1)) % count;
            [root_.window makeFirstResponder:controls_[next]];
            surface_.invalidate(bounds_);
            return nil;
        }
        if (modifiers != 0) return event;
        if (event.keyCode == 53) {
            if (options_.cancelled) window_.finish(*options_.cancelled);
            return nil;
        }
        if (event.keyCode == 36 || event.keyCode == 76 || event.keyCode == 49) {
            window_.finish(options_.buttons[focused()].result);
            return nil;
        }
        if (options_.buttons.size() > 1 && event.charactersIgnoringModifiers.length == 1) {
            auto* key = event.charactersIgnoringModifiers.lowercaseString;
            for (auto* control : controls_) {
                if ([control.title.lowercaseString hasPrefix:key]) {
                    [control invoke:nil];
                    return nil;
                }
            }
        }
        return event;
    }

    void paint(sequence::Painter& painter) const {
        static const auto artwork = sequence::bundledControlSvg("warning");
        std::vector<ClassicWarningButton> buttons;
        buttons.reserve(faces_.size());
        for (std::size_t index = 0; index < faces_.size(); ++index) {
            const auto* control = controls_[index];
            const auto& label = options_.buttons[index].label;
            buttons.push_back({faces_[index], {label, classicDialogCaptionHeight(label), true,
                control->hovered != NO, control->pressed != NO, index == options_.preferred,
                root_.window.firstResponder == control}});
        }
        paintClassicMessageBox(painter, bounds_, options_.title, options_.message, options_.icon, artwork, buttons);
    }

    const ClassicMessageOptions options_;
    Rect bounds_{};
    std::optional<Rect> placement_;
    ProducerClassicMessageView* root_ = [ProducerClassicMessageView new];
    std::vector<Rect> faces_;
    std::vector<ProducerClassicDialogButton*> controls_;
    sequence::View surface_;
    id monitor_ = nil;
    AppKitModalWindow window_;
};

struct SystemMessage {
    static ClassicMessageOptions orderButtons(ClassicMessageOptions options) {
        const auto preferred = options.buttons.begin() + static_cast<std::ptrdiff_t>(options.preferred);
        std::rotate(options.buttons.begin(), preferred, preferred + 1);
        options.preferred = 0;
        return options;
    }

    SystemMessage(ClassicMessageOptions content, std::function<void(int)> onComplete)
        : options(orderButtons(std::move(content))), completed(std::move(onComplete)) {
        alert.messageText = [NSString stringWithUTF8String:options.title.c_str()];
        alert.informativeText = [NSString stringWithUTF8String:options.message.c_str()];
        alert.alertStyle = options.icon == MessageBoxIcon::warning ? NSAlertStyleWarning : NSAlertStyleInformational;
        for (std::size_t index = 0; index < options.buttons.size(); ++index) {
            const auto& action = options.buttons[index];
            auto* button = [alert addButtonWithTitle:[NSString stringWithUTF8String:action.label.c_str()]];
            button.keyEquivalent = index == options.preferred ? @"\r" : options.cancelled == action.result ? @"\x1b" : @"";
        }
    }

    ~SystemMessage() {
        if (keyMonitor) [NSEvent removeMonitor:keyMonitor];
        [alert release];
    }

    void watchKeys(const std::shared_ptr<SystemMessage>& self) {
        // NSAlert can reserve Escape for a button labelled Cancel even when it is the requested default.
        const std::weak_ptr<SystemMessage> selfWeak(self);
        keyMonitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) {
                if (const auto message = selfWeak.lock()) return message->handleKey(event);
                return event;
            }];
    }

    NSEvent* handleKey(NSEvent* event) {
        if (!presented || dismissed || event.window != alert.window) return event;
        const auto modifiers = NSEventModifierFlagCommand | NSEventModifierFlagOption
            | NSEventModifierFlagControl | NSEventModifierFlagShift;
        if (event.modifierFlags & modifiers) return event;
        if (event.keyCode == 36 || event.keyCode == 76) {
            [alert.buttons[options.preferred] performClick:nil];
            return nil;
        }
        if (event.keyCode != 53 || !options.cancelled) return event;
        const auto match = std::ranges::find(options.buttons, *options.cancelled, &ClassicMessageOptions::Button::result);
        if (match != options.buttons.end()) {
            [alert.buttons[static_cast<std::size_t>(match - options.buttons.begin())] performClick:nil];
        } else if (auto* parent = alert.window.sheetParent) {
            [parent endSheet:alert.window returnCode:NSModalResponseCancel];
        } else if (NSApp.modalWindow == alert.window) {
            [NSApp stopModalWithCode:NSModalResponseCancel];
        }
        return nil;
    }

    void finish(NSModalResponse code) {
        if (dismissed) return;
        auto result = options.cancelled.value_or(0);
        const auto index = code - NSAlertFirstButtonReturn;
        if (index >= 0 && static_cast<std::size_t>(index) < options.buttons.size())
            result = options.buttons[static_cast<std::size_t>(index)].result;
        if (const auto callback = std::exchange(completed, {})) callback(result);
    }

    void dismiss() {
        dismissed = true;
        completed = {};
        if (!presented) return;
        if (auto* parent = alert.window.sheetParent) [parent endSheet:alert.window returnCode:NSModalResponseAbort];
        else if (NSApp.modalWindow == alert.window) [NSApp abortModal];
    }

    const ClassicMessageOptions options;
    std::function<void(int)> completed;
    NSAlert* alert = [NSAlert new];
    id keyMonitor = nil;
    bool presented = false;
    bool dismissed = false;
};

}

bool showClassicMessageWindow(void* ownerView, ClassicMessageOptions options, std::function<void(int)> completed,
                              std::function<void()>* dismiss) {
    auto* owner = static_cast<NSView*>(ownerView);
    if (!owner.window) owner = NSApp.keyWindow.contentView;
    if (!owner.window) owner = NSApp.mainWindow.contentView;
    if (const auto active = NSApp.modalWindow) {
        if (owner.window != active) owner = active.contentView;
        options.centreOnDisplay = false;
    }
    if (const auto sheet = owner.window.attachedSheet) {
        owner = sheet.contentView;
        options.centreOnDisplay = false;
    }
    if (!owner.window || options.buttons.empty() || options.preferred >= options.buttons.size()) return false;
    auto window = std::make_shared<ClassicMessageWindow>(std::move(options), owner);
    const std::weak_ptr<ClassicMessageWindow> pending(window);
    if (!window->show(owner, [pending, completed = std::move(completed)](int result) {
        if (auto closing = pending.lock()) std::erase(shownMessages(), closing);
        if (completed) completed(result);
    })) return false;
    shownMessages().push_back(std::move(window));
    if (dismiss) *dismiss = [pending] {
        if (auto closing = pending.lock()) std::erase(shownMessages(), closing);
    };
    return true;
}

bool showSystemMessageWindow(void* ownerView, ClassicMessageOptions options, std::function<void(int)> completed,
                             std::function<void()>* dismiss) {
    if (!NSApp || options.buttons.empty() || options.preferred >= options.buttons.size()) return false;
    auto message = std::make_shared<SystemMessage>(std::move(options), std::move(completed));
    message->watchKeys(message);
    auto* owner = static_cast<NSView*>(ownerView).window;
    if (!owner) owner = NSApp.keyWindow;
    if (auto* modal = NSApp.modalWindow) owner = modal;
    if (owner.visible && !owner.attachedSheet) {
        message->presented = true;
        [message->alert beginSheetModalForWindow:owner completionHandler:^(NSModalResponse result) {
            message->finish(result);
        }];
    } else {
        [NSRunLoop.mainRunLoop performBlock:^{
            if (message->dismissed) return;
            message->presented = true;
            const auto result = [message->alert runModal];
            [message->alert.window orderOut:nil];
            message->finish(result);
        }];
    }
    if (dismiss) *dismiss = [weak = std::weak_ptr(message)] {
        if (const auto active = weak.lock()) active->dismiss();
    };
    return true;
}

bool showMessageWindow(void* ownerView, ClassicMessageOptions options, std::function<void(int)> completed,
                       std::function<void()>* dismiss) {
    return showClassicMessageWindow(ownerView, options, completed, dismiss) ||
           showSystemMessageWindow(ownerView, std::move(options), std::move(completed), dismiss);
}

bool snapshotClassicMessageWindow(const char* path) {
    return std::ranges::any_of(shownMessages() | std::views::reverse, [path](const auto& window) {
        return window->snapshot(path);
    });
}

}
