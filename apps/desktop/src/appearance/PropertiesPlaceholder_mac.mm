#include "PropertiesPlaceholder.h"
#include "ClassicDialogControls_mac.h"
#include "../sequence/SequenceView.h"

#include <utility>

@interface ProducerPropertiesPlaceholderView : ProducerClassicDialogView {
@public
    std::function<void()> closeWindow, geometryChanged;
    std::function<bool(desktop::PropertiesPlaceholder::Key)> command;
}
@end

@implementation ProducerPropertiesPlaceholderView
- (BOOL)acceptsFirstResponder { return YES; }
- (void)cancelOperation:(id)sender {
    if (auto close = closeWindow) close();
    else [super cancelOperation:sender];
}
- (void)keyDown:(NSEvent*)event {
    const auto characters = event.charactersIgnoringModifiers;
    if (characters.length == 1) {
        const auto flags = event.modifierFlags;
        const auto character = [characters characterAtIndex:0];
        if (command && command({character, bool(flags & NSEventModifierFlagShift), bool(flags & NSEventModifierFlagControl),
            bool(flags & NSEventModifierFlagOption), bool(flags & NSEventModifierFlagCommand)})) return;
    }
    [super keyDown:event];
}
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (geometryChanged) geometryChanged();
}
@end

namespace desktop {

struct PropertiesPlaceholder::Impl {
    std::string caption;
    Style style;
    ProducerPropertiesPlaceholderView* root = [ProducerPropertiesPlaceholderView new];
    NSTextField* label = nil;
    sequence::View panel{[this](auto& painter) {
        if (style.background) painter.fill(painter.dirty(), style.background);
        const auto frame = label.frame;
        painter.text({static_cast<float>(frame.origin.x), static_cast<float>(frame.origin.y),
            static_cast<float>(frame.size.width), static_cast<float>(frame.size.height)},
            caption, sequence::Font::caption, style.textHeight, 0xff000000, sequence::TextAlignment::centre);
    }, {.failureVariable = "PRODUCER_EMPTY_PROPERTIES_SURFACE_FAILURE",
        .surfaceName = "Empty Properties label", .stackBelowSubviews = true}};

    Impl(std::string text, Style options) : caption(std::move(text)), style(options) {
        label = addClassicDialogLabel(root, {}, caption.c_str());
        root->geometryChanged = [this] { layout(); };
    }
    ~Impl() {
        detach();
        root->geometryChanged = {};
        [root release];
    }

    void layout() {
        if (!root.window) return;
        const auto size = root.bounds.size;
        label.frame = NSMakeRect(style.left, style.top, size.width - style.left, size.height - style.top);
        const sequence::Rect bounds{0, 0, static_cast<float>(size.width), static_cast<float>(size.height)};
        panel.attach(root, bounds);
        panel.invalidate(bounds);
    }

    void detach() {
        panel.detach();
        [root removeFromSuperview];
    }
};

PropertiesPlaceholder::PropertiesPlaceholder(std::string caption, Style style)
    : impl_(std::make_unique<Impl>(std::move(caption), style)) {
    impl_->root->closeWindow = [this] { if (close) close(); };
    impl_->root->command = [this](Key event) { return commandKey && commandKey(event); };
}

PropertiesPlaceholder::~PropertiesPlaceholder() = default;

void* PropertiesPlaceholder::attach(void* content) {
    auto* host = static_cast<NSView*>(content);
    auto* root = impl_->root;
    if (root.superview != host) {
        root.frame = host.bounds;
        root.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
        [host addSubview:root];
    }
    impl_->layout();
    return root;
}

void PropertiesPlaceholder::detach() { impl_->detach(); }

}
