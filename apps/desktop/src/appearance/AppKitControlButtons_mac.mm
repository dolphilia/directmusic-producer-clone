#include "AppKitControlButtons.h"

#include "ClassicDialogControls_mac.h"
#include "../sequence/SequenceView.h"

#include <utility>
#include <vector>

@interface ProducerControlStatusText : ProducerClassicDialogView
@end

@implementation ProducerControlStatusText
- (NSView*)hitTest:(NSPoint)point { (void)point; return nil; }
@end

namespace desktop {
namespace {
NSRect toNative(sequence::Rect rect) { return NSMakeRect(rect.x, rect.y, rect.width, rect.height); }
}

struct AppKitControlButtons::Impl {
    Impl(std::span<const std::string> titles, ButtonAction activate, ButtonAction redraw,
         bool showsTooltips, std::optional<std::size_t> checkBox, bool supportsDocumentFocus,
         std::span<const Role> roles, ButtonAction openChoiceOnPress)
        : entries(titles.size()), activate(std::move(activate)), redraw(std::move(redraw)),
          showsTooltips(showsTooltips) {
        for (std::size_t index = 0; index < entries.size(); ++index) {
            auto& entry = entries[index];
            entry.clip = [ProducerClassicDialogView new];
            entry.clip.clipsToBounds = YES;
            const auto role = index < roles.size() ? roles[index] : checkBox == index ? Role::checkBox : Role::push;
            if (role == Role::choice) {
                entry.choice = [ProducerClassicDialogChoice new];
                entry.button = entry.choice;
                entry.choice->selectedCaption = [this, index] { return entries[index].caption; };
                entry.choice->openOnMouseDown = [this, index, openChoiceOnPress] {
                    if (openChoiceOnPress) openChoiceOnPress(index);
                    else this->activate(index);
                };
            } else if (role == Role::checkBox) entry.button = [ProducerClassicDialogCheckBox new];
            else entry.button = [ProducerClassicExactButton new];
            setTitle(index, titles[index]);
            entry.button.buttonType = role == Role::checkBox ? NSButtonTypeSwitch : NSButtonTypeMomentaryPushIn;
            entry.button.focusRingType = NSFocusRingTypeNone;
            entry.button.target = entry.button;
            entry.button.action = @selector(invoke:);
            entry.button->preservesMouseFocus = !supportsDocumentFocus;
            entry.button->cyclesDocumentKeyViews = supportsDocumentFocus;
            entry.button->activate = [this, index] { this->activate(index); };
            entry.button->redraw = [this, index] { this->redraw(index); };
            [entry.clip addSubview:entry.button];
            [entry.button release];
        }
    }

    void setTitle(std::size_t index, const std::string& title) {
        const auto& entry = entries[index];
        entry.button.title = [NSString stringWithUTF8String:title.c_str()];
        if (showsTooltips) entry.button.toolTip = entry.button.title;
    }

    ~Impl() {
        setLabels(nil, {});
        for (const auto& entry : entries) {
            entry.button->redraw = {};
            entry.button->activate = {};
            if (entry.choice) {
                entry.choice->selectedCaption = {};
                entry.choice->openOnMouseDown = {};
                entry.choice->choiceKey = {};
                entry.choice->choiceContextMenu = {};
            }
            [entry.clip removeFromSuperview];
            [entry.clip release];
        }
    }

    void attach(NSView* anchor, NSView* host, std::span<const Placement> placement) {
        if (placement.size() != entries.size()) {
            detach();
            return;
        }
        auto* peerLayer = anchor == host ? nil : anchor;
        while (peerLayer.superview && peerLayer.superview != host)
            peerLayer = peerLayer.superview;
        for (std::size_t index = 0; index < entries.size(); ++index) {
            const auto& entry = entries[index];
            const auto& item = placement[index];
            const auto visible = item.bounds.intersect(item.clip);
            if (!host || visible.empty()) {
                [entry.button resetPointerTracking];
                [entry.clip removeFromSuperview];
                continue;
            }
            const auto frame = [anchor convertRect:toNative(visible) toView:host];
            const auto local = NSMakeRect(item.bounds.x - visible.x, item.bounds.y - visible.y,
                item.bounds.width, item.bounds.height);
            if (!NSEqualRects(entry.clip.frame, frame)) entry.clip.frame = frame;
            if (!NSEqualRects(entry.button.frame, local)) entry.button.frame = local;
            if ((entry.button.enabled != NO) != item.enabled) entry.button.enabled = item.enabled;
            const auto layers = host.subviews;
            const auto peerIndex = peerLayer ? [layers indexOfObjectIdenticalTo:peerLayer] : NSNotFound;
            const auto clipIndex = [layers indexOfObjectIdenticalTo:entry.clip];
            if (clipIndex == NSNotFound || (peerIndex != NSNotFound && clipIndex <= peerIndex)) {
                if (entry.clip.superview != host) [entry.button resetPointerTracking];
                [host addSubview:entry.clip positioned:NSWindowAbove relativeTo:peerIndex != NSNotFound ? peerLayer : nil];
            }
        }
    }

    void detach() {
        for (auto* label : labels) [label removeFromSuperview];
        for (const auto& entry : entries) {
            [entry.button resetPointerTracking];
            [entry.clip removeFromSuperview];
        }
    }

    void setLabels(NSView* parent, std::span<const Label> placement) {
        while (labels.size() > placement.size()) {
            [labels.back() removeFromSuperview];
            [labels.back() release];
            labels.pop_back();
        }
        labels.resize(placement.size(), nil);
        for (std::size_t index = 0; index < labels.size(); ++index) {
            const auto& item = placement[index];
            auto*& label = labels[index];
            if (!parent || item.bounds.empty() || item.text.empty()) {
                [label removeFromSuperview];
                continue;
            }
            if (!label) {
                label = [ProducerControlStatusText new];
                [label setAccessibilityElement:YES];
                [label setAccessibilityEnabled:YES];
            }
            [label setAccessibilityRole:item.columnHeading ? NSAccessibilityColumnRole : NSAccessibilityStaticTextRole];
            label.frame = toNative(item.bounds);
            if (label.superview != parent) [parent addSubview:label];
            auto* text = [[[NSString alloc] initWithBytes:item.text.data() length:item.text.size()
                                                encoding:NSUTF8StringEncoding] autorelease];
            if (![label.accessibilityValue isEqual:text]) {
                [label setAccessibilityValue:text];
                NSAccessibilityPostNotification(label, NSAccessibilityValueChangedNotification);
            }
            if (item.columnHeading) [label setAccessibilityTitle:text];
        }
    }

    struct Entry {
        ProducerClassicDialogView* clip;
        ProducerClassicDialogButton* button;
        ProducerClassicDialogChoice* choice = nil;
        std::string caption;
    };
    std::vector<Entry> entries;
    ButtonAction activate, redraw;
    const bool showsTooltips;
    std::vector<ProducerControlStatusText*> labels;
};

AppKitControlButtons::AppKitControlButtons(std::span<const std::string> titles, ButtonAction activate, ButtonAction redraw,
                                           bool showsTooltips, std::optional<std::size_t> checkBox,
                                           bool supportsDocumentFocus, std::span<const Role> roles,
                                           ButtonAction openChoiceOnPress)
    : impl_(std::make_unique<Impl>(titles, std::move(activate), std::move(redraw), showsTooltips,
          checkBox, supportsDocumentFocus, roles, std::move(openChoiceOnPress))) {}
AppKitControlButtons::~AppKitControlButtons() = default;
void AppKitControlButtons::attach(void* peer, std::span<const Placement> placement) {
    impl_->attach(static_cast<NSView*>(peer), static_cast<NSView*>(sequence::hostForNativeControls(peer)), placement);
}
void AppKitControlButtons::attachInView(void* view, std::span<const Placement> placement) {
    auto* host = static_cast<NSView*>(view);
    impl_->attach(host, host, placement);
}
void AppKitControlButtons::detach() { impl_->detach(); }
void AppKitControlButtons::setTitle(std::size_t index, const std::string& title) { impl_->setTitle(index, title); }
void AppKitControlButtons::setTooltip(std::size_t index, const std::string& text) {
    impl_->entries[index].button.toolTip = [NSString stringWithUTF8String:text.c_str()];
}
void AppKitControlButtons::setChecked(std::size_t index, bool checked) {
    auto* button = impl_->entries[index].button;
    const auto state = checked ? NSControlStateValueOn : NSControlStateValueOff;
    if (button.state == state) return;
    button.state = state;
    NSAccessibilityPostNotification(button, NSAccessibilityValueChangedNotification);
}
void AppKitControlButtons::setChoice(std::size_t index, std::string caption, bool expanded) {
    auto& entry = impl_->entries[index];
    if (!entry.choice) return;
    [entry.choice setChoiceExpanded:expanded];
    if (entry.caption == caption) return;
    entry.caption = std::move(caption);
    NSAccessibilityPostNotification(entry.choice, NSAccessibilityValueChangedNotification);
}
void AppKitControlButtons::setChoiceKeyAction(std::size_t index, std::function<bool(unsigned, bool)> key) {
    if (auto* choice = impl_->entries[index].choice) choice->choiceKey = std::move(key);
}
void AppKitControlButtons::setChoiceContextMenu(std::size_t index, std::function<void(sequence::Rect)> action) {
    if (auto* choice = impl_->entries[index].choice) choice->choiceContextMenu = std::move(action);
}
void AppKitControlButtons::setPreservesMouseFocus(std::size_t index, bool preserve) {
    impl_->entries[index].button->preservesMouseFocus = preserve;
}
void AppKitControlButtons::setLabels(void* view, std::span<const Label> labels) {
    impl_->setLabels(static_cast<NSView*>(view), labels);
}
void AppKitControlButtons::setStatusText(void* view, sequence::Rect bounds, std::string_view caption) {
    const Label label{bounds, caption};
    setLabels(view, {&label, 1});
}
void* AppKitControlButtons::nativeButton(std::size_t index) const { return impl_->entries[index].button; }
bool AppKitControlButtons::focus(std::size_t index) {
    auto* button = impl_->entries[index].button;
    return button.enabled && [button.window makeFirstResponder:button];
}
bool AppKitControlButtons::focused(std::size_t index) const {
    auto* button = impl_->entries[index].button;
    return button.window.firstResponder == button;
}
bool AppKitControlButtons::hovered(std::size_t index) const { return impl_->entries[index].button->hovered; }
bool AppKitControlButtons::pressed(std::size_t index) const { return impl_->entries[index].button->pressed; }

}
