#include "NativeProjectProperties.h"

#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicTextInput.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <utility>

@interface ProducerProjectPropertiesView : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerProjectPropertiesView
- (BOOL)acceptsFirstResponder { return YES; }
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

namespace desktop {

struct NativeProjectProperties::Impl {
    std::array<std::string, 2> captions;
    std::array<std::string, 2> values;
    std::function<bool(Key)> key;
    ProducerProjectPropertiesView* root = [ProducerProjectPropertiesView new];
    std::array<NSView*, 2> labels{};
    std::array<std::unique_ptr<ClassicTextInput>, 2> fields;
    id keyboard = nil;
    sequence::Rect extent;
    sequence::View face{[this](auto& painter) { paint(painter); }, {
        .failureVariable = "PRODUCER_PROPERTY_CAPTION_SURFACE_FAILURE",
        .surfaceName = "Properties caption", .stackBelowSubviews = true}};

    Impl(std::array<std::string, 2> titles, std::function<bool(Key)> dispatch)
        : captions(std::move(titles)), key(std::move(dispatch)) {
        for (std::size_t i = 0; i < fields.size(); ++i) {
            auto* label = [ProducerClassicDialogView new];
            [label setAccessibilityElement:YES];
            [label setAccessibilityRole:NSAccessibilityStaticTextRole];
            [label setAccessibilityEnabled:YES];
            [label setAccessibilityValue:[NSString stringWithUTF8String:captions[i].c_str()]];
            [root addSubview:label];
            [label release];
            labels[i] = label;
            fields[i] = std::make_unique<ClassicTextInput>(captions[i], "", ClassicTextInput::Actions{
                .tab = [this, i](bool) { fields[1 - i]->focus(); }},
                ClassicTextInput::Style{.size = 12, .textInset = {2, 0}, .editingInset = {1, 0}, .editable = false});
        }
        root->layout = [this] { resize(); };
    }

    ~Impl() {
        detach();
        root->layout = {};
        [root release];
    }

    sequence::Rect labelBounds(std::size_t i) const {
        return {4, 6 + static_cast<float>(i) * 50, std::max(0.0f, extent.width - 24), 18};
    }

    void resize() {
        if (!root.window) return;
        extent = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        for (std::size_t i = 0; i < fields.size(); ++i) {
            const auto frame = labelBounds(i);
            labels[i].frame = NSMakeRect(frame.x, frame.y, frame.width, frame.height);
            fields[i]->attach(root, {frame.x + 2, frame.y + 18, frame.width - 4, 26}, {}, ClassicTextInput::Host::peer);
        }
        root.nextKeyView = static_cast<NSView*>(fields.front()->accessibilityHandle());
        face.attach(root, extent);
        face.invalidate(extent);
    }

    void update(std::array<std::string, 2> next) {
        for (std::size_t i = 0; i < fields.size(); ++i)
            if (next[i] != values[i]) fields[i]->setText(next[i]);
        values = std::move(next);
    }

    bool handleKey(NSEvent* event) const {
        if (event.window != root.window || !key || event.charactersIgnoringModifiers.length != 1) return false;
        const auto character = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto flags = event.modifierFlags;
        const bool command = (flags & NSEventModifierFlagCommand) != 0;
        if (character != NSF1FunctionKey && character != NSF11FunctionKey && character != 0x1b
            && (!command || std::ranges::any_of(fields, [](const auto& field) { return field->focused(); }))) return false;
        return key({character, bool(flags & NSEventModifierFlagShift), bool(flags & NSEventModifierFlagControl),
            bool(flags & NSEventModifierFlagOption), command});
    }

    void* attach(NSView* content) {
        if (root.superview != content) {
            root.frame = content.bounds;
            root.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
            [content addSubview:root];
        }
        if (!keyboard) keyboard = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return handleKey(event) ? nil : event; }];
        resize();
        return root;
    }

    void detach() {
        if (keyboard) [NSEvent removeMonitor:std::exchange(keyboard, nil)];
        for (const auto& field : fields) field->detach(false);
        face.detach();
        [root removeFromSuperview];
    }

    void paint(sequence::Painter& painter) const {
        for (std::size_t i = 0; i < captions.size(); ++i) {
            auto frame = labelBounds(i);
            frame.x += 2;
            frame.width -= 4;
            painter.text(frame, captions[i], sequence::Font::caption, classicDialogCaptionHeight(captions[i], 12, 11),
                0xff000000, sequence::TextAlignment::left, 0.7f, true);
        }
    }
};

NativeProjectProperties::NativeProjectProperties(std::array<std::string, 2> captions)
    : impl_(std::make_unique<Impl>(std::move(captions), [this](Key key) { return commandKey && commandKey(key); })) {}
NativeProjectProperties::~NativeProjectProperties() = default;
void NativeProjectProperties::update(std::array<std::string, 2> values) { impl_->update(std::move(values)); }
void* NativeProjectProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativeProjectProperties::detach() { impl_->detach(); }

}
