#include "AppKitMenuHeadings.h"

#include "ClassicDialogControls_mac.h"

#include <utility>
#include <vector>

@interface ProducerMenuHeading : NSView {
@public
    std::function<void(bool)> openMenu;
    BOOL enabled;
}
@end

@implementation ProducerMenuHeading
- (BOOL)isAccessibilityElement { return YES; }
- (NSString*)accessibilityRole { return NSAccessibilityMenuItemRole; }
- (BOOL)isAccessibilityEnabled { return enabled; }
- (BOOL)acceptsFirstMouse:(NSEvent*)event {
    (void)event;
    return YES;
}
- (void)mouseDown:(NSEvent*)event {
    if (enabled && !(event.modifierFlags & NSEventModifierFlagControl) && openMenu) openMenu(true);
}
- (BOOL)accessibilityPerformPress {
    if (!enabled || !openMenu) return NO;
    openMenu(false);
    return YES;
}
- (BOOL)accessibilityPerformShowMenu { return [self accessibilityPerformPress]; }
@end

namespace desktop {
namespace {
NSRect nativeRect(sequence::Rect bounds) {
    return NSMakeRect(bounds.x, bounds.y, bounds.width, bounds.height);
}
}

struct AppKitMenuHeadings::Impl {
    explicit Impl(std::function<void(int, bool)> action) : openMenu(std::move(action)) {
        root.clipsToBounds = YES;
    }

    ~Impl() {
        for (auto* heading : headings) heading->openMenu = {};
        [root removeFromSuperview];
        [root release];
    }

    void* attach(NSView* host, sequence::Rect frame, std::span<const Heading> model, bool enabled) {
        if (!host || frame.empty()) {
            [root removeFromSuperview];
            return nullptr;
        }
        auto bounds = nativeRect(frame);
        if (!host.isFlipped) bounds.origin.y = NSMaxY(host.bounds) - frame.bottom();
        if (!NSEqualRects(bounds, root.frame)) root.frame = bounds;
        if (root.superview != host) {
            [root removeFromSuperview];
            [host addSubview:root];
        }
        while (headings.size() > model.size()) {
            auto* heading = headings.back();
            heading->openMenu = {};
            [heading removeFromSuperview];
            headings.pop_back();
        }
        for (std::size_t index = 0; index < model.size(); ++index) {
            if (index == headings.size()) {
                auto* heading = [ProducerMenuHeading new];
                heading->openMenu = [this, index](bool pressed) { openMenu(static_cast<int>(index), pressed); };
                [root addSubview:heading];
                [heading release];
                headings.push_back(heading);
            }
            auto* heading = headings[index];
            const auto target = nativeRect(model[index].bounds);
            if (!NSEqualRects(target, heading.frame)) heading.frame = target;
            auto* title = [NSString stringWithUTF8String:model[index].title.c_str()];
            if (![title isEqualToString:heading.accessibilityTitle]) heading.accessibilityTitle = title;
            heading->enabled = enabled;
        }
        return root;
    }

    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    std::vector<ProducerMenuHeading*> headings;
    std::function<void(int, bool)> openMenu;
};

AppKitMenuHeadings::AppKitMenuHeadings(std::function<void(int, bool)> action)
    : impl_(std::make_unique<Impl>(std::move(action))) {}

AppKitMenuHeadings::~AppKitMenuHeadings() = default;

void* AppKitMenuHeadings::attach(void* windowContent, sequence::Rect frame, std::span<const Heading> model, bool enabled) {
    return impl_->attach(static_cast<NSView*>(windowContent), frame, model, enabled);
}

void AppKitMenuHeadings::detach() { [impl_->root removeFromSuperview]; }

}
