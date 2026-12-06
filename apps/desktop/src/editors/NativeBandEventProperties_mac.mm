#include "NativeBandEventProperties.h"

#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <utility>

namespace {
using Region = desktop::sequence::Rect;
const desktop::NativeTimedPositionControls::Values fieldTitles{"Start Time Bar", "Start Time Beat", "Start Time Tick",
    "Belongs To Bar", "Belongs To Beat"};
constexpr Region caption{15, 4, 65, 17};
NSRect native(Region r) { return NSMakeRect(r.x, r.y, r.width, r.height); }
}

@interface ProducerBandEventRoot : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerBandEventRoot
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

namespace desktop {

struct NativeBandEventProperties::Impl {
    Labels labels;
    Actions actions;
    State saved;
    std::function<bool(Key)> command;
    ProducerBandEventRoot* root = [ProducerBandEventRoot new];
    ProducerClassicDialogView* body = nil;
    ProducerClassicExactButton* tab = nil;
    NativeTimedPositionControls position;
    ClassicTextInput name;
    id monitor = nil;
    bool updating = false;
    Region bounds{}, page{}, tabFrame{};
    sequence::View background{[this](auto& painter) { paintTabs(painter); }, {
        .failureVariable = "PRODUCER_TABBED_PROPERTY_PAGE_SURFACE_FAILURE",
        .surfaceName = "Tabbed Properties page background", .stackBelowSubviews = true}};
    sequence::View face{[this](auto& painter) { painter.text(caption, labels.caption, sequence::Font::caption, 11, 0xff000000); }, {
        .unavailableMessage = "Band event properties unavailable", .failureVariable = "PRODUCER_BAND_EVENT_SURFACE_FAILURE",
        .surfaceName = "Band Event Properties", .stackBelowSubviews = true}};

    Impl(Labels captions, Actions handlers, std::function<bool(Key)> key)
        : labels(std::move(captions)), actions(std::move(handlers)), command(std::move(key)),
          position({labels.position, fieldTitles}, {
              .commit = {}, .leave = [this](bool) { name.focus(); },
              .commitField = [this](std::size_t field, const auto& text, int delta) {
                  if (!updating && saved.available && actions.editPosition) actions.editPosition(field, text, delta);
                  position.update(saved.position, saved.available);
              }}, false, NativeTimedPositionControls::Layout::band),
          name(labels.name, "", ClassicTextInput::Actions{
              .submit = [this](const auto& text) { rename(text); },
              .cancel = [this](bool restore) { if (restore) name.setText(saved.name); },
              .tab = [this](bool backwards) { if (backwards) position.focusLast(); else position.focusFirst(); },
              .blur = [this](const auto& text) { rename(text); }},
              {.size = 9.5f, .textInset = {3, 0}, .editingInset = {2, 1}, .border = ClassicTextInput::Border::inset}) {
        body = [ProducerClassicDialogView new];
        [root addSubview:body];
        [body release];
        tab = [ProducerClassicExactButton new];
        tab.title = [NSString stringWithUTF8String:labels.tab.c_str()];
        tab.buttonType = NSButtonTypeMomentaryPushIn;
        tab.focusRingType = NSFocusRingTypeNone;
        tab.target = tab;
        tab.action = @selector(invoke:);
        tab.state = NSControlStateValueOn;
        [tab setAccessibilitySelected:YES];
        tab->activate = [this] { name.focus(); };
        tab->redraw = [this] { background.invalidate(bounds); };
        [root addSubview:tab];
        [tab release];
        addClassicDialogLabel(body, {16, 5, 63, 15}, labels.caption.c_str());
        root->layout = [this] { layout(); };
    }

    ~Impl() {
        detach();
        root->layout = {};
        [root release];
    }

    void rename(const std::string& value) {
        if (!updating && saved.available && value != saved.name && actions.rename) actions.rename(value);
    }

    void update(State state, bool reset) {
        updating = true;
        const auto changedName = state.name != saved.name;
        const auto changedPosition = state.position != saved.position || state.available != saved.available;
        saved = std::move(state);
        name.setEditable(saved.available);
        if (reset || changedName || !name.focused()) name.setText(saved.name);
        if (reset || changedPosition || !position.hasFocus()) position.update(saved.position, saved.available);
        face.invalidate({0, 0, page.width, page.height});
        updating = false;
    }

    void layout() {
        if (!root.window) return;
        bounds = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        tabFrame = {7, 9, labels.tabWidth, 23};
        tab.frame = native(tabFrame);
        page = {12, 32, std::max(1.0f, bounds.width - 25), std::max(1.0f, bounds.height - 43)};
        body.frame = native(page);
        background.attach(root, bounds);
        face.attach(body, {0, 0, page.width, page.height});
        position.attach(body, {15, 28, 265, 56});
        name.attach(body, {85, 4, std::max(58.0f, page.width - 93), 17}, {}, ClassicTextInput::Host::peer);
        background.invalidate(bounds);
    }

    bool handleKey(NSEvent* event) {
        if (event.window != root.window || event.charactersIgnoringModifiers.length != 1) return false;
        const auto key = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto flags = event.modifierFlags;
        const bool shift = flags & NSEventModifierFlagShift, control = flags & NSEventModifierFlagControl;
        const bool option = flags & NSEventModifierFlagOption, shortcut = flags & NSEventModifierFlagCommand;
        if (root.window.firstResponder == tab && !control && !option && !shortcut
            && (key == '\t' || key == NSBackTabCharacter)) {
            if (shift || key == NSBackTabCharacter) position.focusLast();
            else name.focus();
            return true;
        }
        return command && (key == NSF1FunctionKey || key == NSF11FunctionKey
            || (!name.focused() && !position.hasFocus() && (shortcut || key == 0x1b)))
            && command({key, shift, control, option, shortcut});
    }

    void* attach(NSView* parent) {
        if (root.superview != parent) {
            root.frame = parent.bounds;
            root.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
            [parent addSubview:root];
        }
        if (!monitor) monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return handleKey(event) ? nil : event; }];
        layout();
        return tab;
    }

    void detach() {
        updating = true;
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        position.detach();
        name.detach(false);
        face.detach();
        background.detach();
        [root removeFromSuperview];
        updating = false;
    }

    void paintTabs(sequence::Painter& painter) const {
        paintPropertyPage(painter, {7, 32, bounds.width - 14, bounds.height - 36});
        painter.fill({7, 31, bounds.width - 14, 1}, 0xffffffff);
        paintPropertyTab(painter, tabFrame, {labels.tab, classicDialogCaptionHeight(labels.tab, 12, propertyTabJapaneseHeight),
            6, true, true, tab->pressed == YES, root.window.firstResponder == tab, false});
    }
};

NativeBandEventProperties::NativeBandEventProperties(Labels labels, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions), [this](Key key) { return commandKey && commandKey(key); })) {}
NativeBandEventProperties::~NativeBandEventProperties() = default;
void NativeBandEventProperties::update(State state, bool reset) { impl_->update(std::move(state), reset); }
void* NativeBandEventProperties::attach(void* owner) { return impl_->attach(static_cast<NSView*>(owner)); }
void NativeBandEventProperties::detach() { impl_->detach(); }

}
