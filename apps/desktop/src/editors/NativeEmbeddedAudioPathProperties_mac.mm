#include "NativeEmbeddedAudioPathProperties.h"

#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {

using Region = desktop::sequence::Rect;
constexpr Region captionFrame{20, 40, 52, 16};
NSRect native(Region frame) { return NSMakeRect(frame.x, frame.y, frame.width, frame.height); }
NSString* native(const std::string& text) { return [NSString stringWithUTF8String:text.c_str()]; }

}

@interface ProducerEmbeddedAudioPathView : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerEmbeddedAudioPathView
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

namespace desktop {

struct NativeEmbeddedAudioPathProperties::Impl {
    Labels labels;
    std::array<std::string, 2> values;
    std::function<bool(Key)> command;
    ProducerEmbeddedAudioPathView* root = [ProducerEmbeddedAudioPathView new];
    std::array<ProducerClassicExactButton*, 2> tabs{};
    std::array<Region, 2> tabFrames{};
    ProducerClassicDialogView* caption = nil;
    ProducerClassicDialogView* value = nil;
    Region bounds{};
    std::size_t page = 0;
    id keyboard = nil;
    sequence::View background{[this](auto& p) { paint(p); }, {
        .unavailableMessage = "Embedded Audiopath Properties unavailable",
        .failureVariable = "PRODUCER_EMBEDDED_AUDIOPATH_PROPERTIES_SURFACE_FAILURE",
        .surfaceName = "Embedded Audiopath Properties", .stackBelowSubviews = true}};

    Impl(Labels config, std::function<bool(Key)> dispatch)
        : labels(std::move(config)), command(std::move(dispatch)) {
        float x = 7;
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto& name = labels.tabs[i];
            const auto height = classicDialogCaptionHeight(name, 12, propertyTabJapaneseHeight);
            const auto width = name == "Audiopath" ? 69.0f : name == "Info" ? 48.0f :
                std::max(42.0f, std::ceil(sequence::measureText(name, sequence::Font::caption, height)) + 15);
            tabFrames[i] = {x, 9, width, 23};
            x += width;
            auto* tab = [ProducerClassicExactButton new];
            tab.frame = native(tabFrames[i]);
            tab.title = native(name);
            tab.buttonType = NSButtonTypeMomentaryPushIn;
            tab.focusRingType = NSFocusRingTypeNone;
            tab.target = tab;
            tab.action = @selector(invoke:);
            tab->activate = [this, i] { setPage(i); };
            tab->redraw = [this] { redraw(); };
            [root addSubview:tab];
            [tab release];
            tabs[i] = tab;
        }
        tabs[0].nextKeyView = tabs[1];
        tabs[1].nextKeyView = tabs[0];
        caption = addReadout();
        caption.frame = native(captionFrame);
        value = addReadout();
        root->layout = [this] { layout(); };
        setPage(0);
    }

    ~Impl() {
        detach();
        root->layout = {};
        [root release];
    }

    ProducerClassicDialogView* addReadout() {
        auto* label = [ProducerClassicDialogView new];
        [label setAccessibilityElement:YES];
        [label setAccessibilityRole:NSAccessibilityStaticTextRole];
        [label setAccessibilityEnabled:YES];
        [root addSubview:label];
        [label release];
        return label;
    }

    Region valueFrame() const { return {73, 40, std::max(0.0f, bounds.width - 84), 16}; }

    void update(std::array<std::string, 2> next, bool reset) {
        values = std::move(next);
        setPage(reset ? 0 : page);
    }

    void setPage(std::size_t index) {
        page = index;
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            tabs[i].state = i == page ? NSControlStateValueOn : NSControlStateValueOff;
            [tabs[i] setAccessibilitySelected:i == page];
        }
        [caption setAccessibilityValue:native(labels.captions[page])];
        [value setAccessibilityValue:native(values[page])];
        redraw();
    }

    void layout() {
        if (!root.window) return;
        bounds = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        value.frame = native(valueFrame());
        background.attach(root, bounds);
        redraw();
    }

    bool handleKey(NSEvent* event) {
        if (event.window != root.window || event.charactersIgnoringModifiers.length != 1) return false;
        const auto key = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto flags = event.modifierFlags;
        constexpr auto modifiers = NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift;
        const auto responder = root.window.firstResponder;
        if (!(flags & modifiers) && (responder == tabs[0] || responder == tabs[1])
            && (key == NSLeftArrowFunctionKey || key == NSRightArrowFunctionKey)) {
            const bool goRight = key == NSRightArrowFunctionKey;
            if (responder == tabs[goRight ? 0 : 1]) {
                setPage(goRight ? 1 : 0);
                [root.window makeFirstResponder:tabs[page]];
            }
            return true;
        }
        const auto shortcut = bool(flags & NSEventModifierFlagCommand);
        if (!command || (key != NSF1FunctionKey && key != NSF11FunctionKey && key != 0x1b && !shortcut)) return false;
        return command({key, bool(flags & NSEventModifierFlagShift), bool(flags & NSEventModifierFlagControl),
            bool(flags & NSEventModifierFlagOption), shortcut});
    }

    void* attach(NSView* host) {
        if (root.superview != host) {
            root.frame = host.bounds;
            root.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
            [host addSubview:root];
        }
        if (!keyboard) keyboard = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return handleKey(event) ? nil : event; }];
        layout();
        return tabs[page];
    }

    void detach() {
        if (keyboard) [NSEvent removeMonitor:std::exchange(keyboard, nil)];
        background.detach();
        [root removeFromSuperview];
    }

    void redraw() { background.invalidate(bounds); }
    void paint(sequence::Painter& p) const {
        constexpr std::uint32_t pageColour = 0xfff0f0f0;
        paintPropertyPage(p, {7, 32, bounds.width - 14, bounds.height - 36});
        p.fill({7, 31, bounds.width - 14, 1}, 0xffffffff);
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto& name = labels.tabs[i];
            paintPropertyTab(p, tabFrames[i], {name, classicDialogCaptionHeight(name, 12, propertyTabJapaneseHeight),
                6, i == page, true, tabs[i]->pressed == YES, root.window.firstResponder == tabs[i], false});
        }
        p.text(captionFrame, labels.captions[page], sequence::Font::caption, 11, 0xff000000,
            sequence::TextAlignment::left, 0.7f, true);
        auto area = valueFrame();
        paintPropertyNumberBevel(p, area, false, pageColour);
        area.x += 3;
        area.width -= 6;
        p.text(area, values[page], sequence::Font::caption, 11, 0xff686868,
            sequence::TextAlignment::left, 0.7f, true);
    }
};

NativeEmbeddedAudioPathProperties::NativeEmbeddedAudioPathProperties(Labels labels)
    : impl_(std::make_unique<Impl>(std::move(labels), [this](Key key) { return commandKey && commandKey(key); })) {}
NativeEmbeddedAudioPathProperties::~NativeEmbeddedAudioPathProperties() = default;
void NativeEmbeddedAudioPathProperties::update(std::array<std::string, 2> values, bool reset) {
    impl_->update(std::move(values), reset);
}
void* NativeEmbeddedAudioPathProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativeEmbeddedAudioPathProperties::detach() { impl_->detach(); }

}
