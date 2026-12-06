#include "NativeSignpostProperties.h"

#include "../appearance/ClassicChoicePopup.h"
#include "../appearance/ClassicComboPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {

using Region = desktop::sequence::Rect;
constexpr Region groupBounds{61, 64, 70, 18};
constexpr Region cadenceBounds{173, 63, 198, 20};
NSRect native(Region r) { return NSMakeRect(r.x, r.y, r.width, r.height); }

}

@interface ProducerSignpostPropertiesView : ProducerClassicDialogView {
@public
    std::function<void()> resized;
}
@end

@implementation ProducerSignpostPropertiesView
- (BOOL)acceptsFirstResponder { return YES; }
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (resized) resized();
}
@end

namespace desktop {

struct NativeSignpostProperties::Impl {
    Settings settings;
    State state;
    std::function<void(std::uint32_t)> changeGroup;
    std::function<void(bool)> changeCadence;
    std::function<bool(Key)> commands;
    ProducerSignpostPropertiesView* root = [ProducerSignpostPropertiesView new];
    ProducerClassicExactButton* tab = nil;
    ProducerClassicDialogChoice* group = nil;
    ProducerClassicDialogCheckBox* cadence = nil;
    id monitor = nil;
    Region extent{}, tabBounds{};
    ClassicChoicePopup popup;
    sequence::View face{[this](auto& p) { paint(p); }, {
        .failureVariable = "PRODUCER_TABBED_PROPERTY_PAGE_SURFACE_FAILURE",
        .surfaceName = "Signpost Group Properties", .stackBelowSubviews = true}};

    Impl(Settings config, std::function<void(std::uint32_t)> groupEdit, std::function<void(bool)> cadenceEdit,
         std::function<bool(Key)> key)
        : settings(std::move(config)), changeGroup(std::move(groupEdit)), changeCadence(std::move(cadenceEdit)),
          commands(std::move(key)) {
        const auto textHeight = classicDialogCaptionHeight(settings.caption, 12, propertyTabJapaneseHeight);
        tabBounds = {7, 9, std::ceil(sequence::measureText(settings.caption, sequence::Font::caption, textHeight)) + 15, 23};
        tab = button([ProducerClassicExactButton new], tabBounds, settings.caption, [this] {
            if (group.enabled) [root.window makeFirstResponder:group];
            else if (cadence.enabled) [root.window makeFirstResponder:cadence];
        });
        tab.state = NSControlStateValueOn;
        [tab setAccessibilitySelected:YES];
        group = button([ProducerClassicDialogChoice new], groupBounds, settings.caption, [this] { open(false); });
        group->selectedCaption = [this] { return groupName(); };
        group->openOnMouseDown = [this] { open(true); };
        cadence = button([ProducerClassicDialogCheckBox new], cadenceBounds, settings.cadence, [this] {
            if (state.enabled && changeCadence) changeCadence(!state.cadence);
        });
        root->resized = [this] { layout(); };
        update({});
    }

    ~Impl() {
        detach();
        root->resized = {};
        [root release];
    }

    template<typename Button>
    Button* button(Button* control, Region bounds, const std::string& title, std::function<void()> action) {
        control.frame = native(bounds);
        control.title = [NSString stringWithUTF8String:title.c_str()];
        control.buttonType = NSButtonTypeMomentaryPushIn;
        control.focusRingType = NSFocusRingTypeNone;
        control.target = control;
        control.action = @selector(invoke:);
        control->activate = std::move(action);
        control->redraw = [this] { redraw(); };
        [root addSubview:control];
        [control release];
        return control;
    }

    std::string groupName() const {
        const auto selected = std::ranges::find(settings.groups, state.group, &Group::mask);
        return selected == settings.groups.end() ? settings.empty : selected->name;
    }

    void open(bool mouseDown) {
        if (!group.enabled || popup.visible()) return;
        std::vector<ClassicPopupItem> rows;
        for (const auto& item : settings.groups)
            rows.push_back({static_cast<int>(item.mask), item.name, 11, true});
        [root.window makeFirstResponder:group];
        if (popup.open(root, {.anchor = groupBounds, .rowHeight = 11, .minimumWidth = 72,
            .selectedId = static_cast<int>(state.group), .selectionColour = 0xff0078d7,
            .failureVariable = "PRODUCER_COMBO_POPUP_SURFACE_FAILURE", .style = ClassicPopupStyle::compactList,
            .maximumVisibleRows = 8, .embedWhenFits = true, .accessibilityLabel = settings.caption,
            .compactScrollbar = true, .openedOnMouseDown = mouseDown}, std::move(rows), [this](int result) {
                [group setChoiceExpanded:NO];
                if (result > 0 && state.groupEditable && changeGroup) changeGroup(static_cast<std::uint32_t>(result));
                redraw();
            })) [group setChoiceExpanded:YES];
        redraw();
    }

    void update(State next) {
        state = next;
        group.enabled = state.enabled;
        cadence.enabled = state.enabled;
        cadence.state = state.cadence ? NSControlStateValueOn : NSControlStateValueOff;
        root.nextKeyView = tab;
        tab.nextKeyView = state.enabled ? static_cast<NSView*>(group) : static_cast<NSView*>(root);
        group.nextKeyView = cadence;
        cadence.nextKeyView = tab;
        redraw();
    }

    void layout() {
        if (!root.window) return;
        extent = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        face.attach(root, extent);
        redraw();
    }

    bool dispatch(NSEvent* event) const {
        if (event.window != root.window || !commands || popup.visible() ||
            event.charactersIgnoringModifiers.length != 1) return false;
        const auto c = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto flags = event.modifierFlags;
        const auto command = bool(flags & NSEventModifierFlagCommand);
        if (!command && c != 0x1b && c != NSF1FunctionKey && c != NSF11FunctionKey) return false;
        return commands({c, bool(flags & NSEventModifierFlagShift), bool(flags & NSEventModifierFlagControl),
            bool(flags & NSEventModifierFlagOption), command});
    }

    void* attach(NSView* host) {
        if (root.superview != host) {
            root.frame = host.bounds;
            root.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
            [host addSubview:root];
        }
        if (!monitor) monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return dispatch(event) ? nil : event; }];
        layout();
        return root;
    }

    void detach() {
        popup.close();
        [group setChoiceExpanded:NO];
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        face.detach();
        [root removeFromSuperview];
    }

    void redraw() { face.invalidate(extent); }
    void paint(sequence::Painter& p) const {
        paintPropertyPage(p, {7, 32, extent.width - 14, extent.height - 36});
        p.fill({7, 31, extent.width - 14, 1}, 0xffffffff);
        const auto responder = root.window.firstResponder;
        paintPropertyTab(p, tabBounds, {settings.caption,
            classicDialogCaptionHeight(settings.caption, 12, propertyTabJapaneseHeight), 6,
            true, true, tab->pressed == YES, responder == tab, false});
        paintClassicCombo(p, groupBounds, {.caption = groupName(), .textHeight = 11,
            .enabled = state.enabled, .pressed = group->pressed == YES, .focused = responder == group,
            .popupOpen = popup.visible()});
        paintPropertyCheck(p, cadenceBounds, settings.cadence, classicDialogCaptionHeight(settings.cadence, 11, 10.5f),
            state.enabled, state.cadence, cadence->pressed == YES, responder == cadence);
    }
};

NativeSignpostProperties::NativeSignpostProperties(Settings settings, std::function<void(std::uint32_t)> group,
                                                   std::function<void(bool)> cadence)
    : impl_(std::make_unique<Impl>(std::move(settings), std::move(group), std::move(cadence),
        [this](Key key) { return commandKey && commandKey(key); })) {}

NativeSignpostProperties::~NativeSignpostProperties() = default;
void NativeSignpostProperties::update(State state) { impl_->update(state); }
bool NativeSignpostProperties::snapshotChoices(const char* path) const {
    return impl_->popup.visible() && impl_->popup.writePNG(path);
}
void* NativeSignpostProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativeSignpostProperties::detach() { impl_->detach(); }

}
