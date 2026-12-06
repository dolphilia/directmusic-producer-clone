#include "NativeWaveItemProperties.h"

#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicComboPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace {

using Region = desktop::sequence::Rect;
NSRect native(Region r) { return NSMakeRect(r.x, r.y, r.width, r.height); }
NSString* native(const std::string& text) { return [NSString stringWithUTF8String:text.c_str()]; }

}

@interface ProducerWaveItemRoot : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerWaveItemRoot
- (BOOL)acceptsFirstResponder { return YES; }
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

namespace desktop {

struct NativeWaveItemProperties::Impl {
    std::array<std::string, 4> tabLabels;
    Actions actions;
    std::function<bool(Key)> command;
    const bool document;
    Content content;
    ProducerWaveItemRoot* root = [ProducerWaveItemRoot new];
    std::array<ProducerClassicExactButton*, 4> tabs{};
    std::unordered_map<Id, NSView*> views;
    std::unordered_set<Id> inputViews;
    std::vector<Id> focusOrder;
    ClassicChoicePopup popup;
    Id expanded = nullptr;
    id keyboard = nil;
    Region bounds{};
    bool inLayout = false;
    sequence::View surface;

    Impl(std::array<std::string, 4> captions, Actions handlers, std::function<bool(Key)> key, bool document)
        : tabLabels(std::move(captions)), actions(std::move(handlers)), command(std::move(key)), document(document),
          surface([this](auto& painter) { paint(painter); }, {
              .unavailableMessage = document ? "Wave Track contents unavailable" : "Wave Properties unavailable",
              .failureVariable = document ? "PRODUCER_WAVE_TRACK_DOCUMENT_SURFACE_FAILURE" : "PRODUCER_WAVE_ITEM_SURFACE_FAILURE",
              .surfaceName = document ? "Wave Track document" : "Wave Properties contents", .stackBelowSubviews = true}) {
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            tabs[i] = button([ProducerClassicExactButton new], [this, i] {
                if (actions.selectPage) actions.selectPage(static_cast<int>(i));
                refresh();
            });
            tabs[i].title = native(tabLabels[i]);
        }
        root->layout = [this] { refresh(); };
    }

    ~Impl() {
        detach();
        root->layout = {};
        [root release];
    }

    template <typename Button>
    Button* button(Button* control, std::function<void()> select) {
        control.buttonType = NSButtonTypeMomentaryPushIn;
        control.focusRingType = NSFocusRingTypeNone;
        control.target = control;
        control.action = @selector(invoke:);
        control->activate = std::move(select);
        control->redraw = [this] { redraw(); };
        [root addSubview:control];
        [control release];
        return control;
    }

    const Control* find(Id id) const {
        const auto item = std::ranges::find(content.controls, id, &Control::id);
        return item == content.controls.end() ? nullptr : &*item;
    }

    NSView* makeView(const Control& item) {
        const auto id = item.id;
        const auto activate = [this, id] { if (actions.activate) actions.activate(id); };
        switch (item.kind) {
            case Kind::label: {
                auto* label = [ProducerClassicDialogView new];
                [label setAccessibilityElement:YES];
                [label setAccessibilityRole:NSAccessibilityStaticTextRole];
                [root addSubview:label];
                [label release];
                return label;
            }
            case Kind::button: return button([ProducerClassicExactButton new], activate);
            case Kind::check: case Kind::lock: return button([ProducerClassicDialogCheckBox new], activate);
            case Kind::spin: {
                auto* view = button([ProducerClassicSpinButton new], activate);
                view->preservesMouseFocus = YES;
                return view;
            }
            case Kind::choice: {
                auto* view = button([ProducerClassicDialogChoice new], [this, id] { openChoice(id, false); });
                view->openOnMouseDown = [this, id] { openChoice(id, true); };
                view->selectedCaption = [this, id] {
                    const auto* current = find(id);
                    return current ? current->caption : std::string{};
                };
                return view;
            }
            case Kind::slider: {
                auto* slider = [ProducerClassicPropertySlider new];
                slider.focusRingType = NSFocusRingTypeNone;
                slider->redraw = [this] { redraw(); };
                slider->change = [this, id](double value, bool final) { if (actions.slide) actions.slide(id, value, final); };
                slider->resetOnControlClick = [this, id] { return actions.resetSlider && actions.resetSlider(id); };
                [root addSubview:slider];
                [slider release];
                return slider;
            }
            case Kind::group: case Kind::input: return nil;
        }
        return nil;
    }

    NSView* updateView(const Control& item) {
        auto [at, inserted] = views.try_emplace(item.id, nil);
        if (inserted) at->second = makeView(item);
        auto* view = at->second;
        view.frame = native(item.bounds);
        view.toolTip = item.tooltip.empty() ? nil : native(item.tooltip);
        if (item.kind == Kind::label) {
            [view setAccessibilityValue:native(item.caption)];
            [view setAccessibilityEnabled:item.enabled];
        } else if (item.kind == Kind::slider) {
            auto* slider = static_cast<ProducerClassicPropertySlider*>(view);
            slider.minValue = item.minimum;
            slider.maxValue = item.maximum;
            slider.doubleValue = item.value;
            slider.enabled = item.enabled;
            slider.accessibilityLabel = native(item.title);
        } else {
            auto* control = static_cast<NSButton*>(view);
            control.title = native(item.title.empty() ? item.caption : item.title);
            control.enabled = item.enabled;
            control.state = item.selected ? NSControlStateValueOn : NSControlStateValueOff;
        }
        return view;
    }

    void releaseView(Id id, NSView* view) {
        if (inputViews.contains(id)) {
            inputViews.erase(id);
            if (actions.detachField) actions.detachField(id);
        } else {
            if ([view isKindOfClass:ProducerClassicSpinButton.class]) [static_cast<ProducerClassicSpinButton*>(view) stopRepeating];
            [view removeFromSuperview];
        }
    }

    void refresh() {
        if (inLayout || !root.window || !actions.layout) return;
        inLayout = true;
        bounds = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        content = actions.layout(static_cast<int>(bounds.width), static_cast<int>(bounds.height));
        for (auto at = views.begin(); at != views.end();) {
            if (find(at->first)) ++at;
            else {
                if (expanded == at->first) closePopup();
                releaseView(at->first, at->second);
                at = views.erase(at);
            }
        }
        std::vector<NSView*> order;
        focusOrder.clear();
        for (std::size_t index = 0; index < tabs.size(); ++index) {
            auto* tab = tabs[index];
            const auto selected = static_cast<int>(index) == content.page;
            tab.hidden = !content.showTabs;
            tab.frame = native(content.tabBounds[index]);
            tab.state = selected ? NSControlStateValueOn : NSControlStateValueOff;
            [tab setAccessibilitySelected:selected];
            if (content.showTabs) order.push_back(tab);
        }
        for (const auto& item : content.controls) {
            if (item.kind == Kind::group) continue;
            NSView* view = nil;
            if (item.kind == Kind::input && actions.attachField) {
                view = static_cast<NSView*>(actions.attachField(item.id, root, item.bounds, item.enabled));
                views.insert_or_assign(item.id, view);
                inputViews.insert(item.id);
            } else view = updateView(item);
            if (view && item.enabled && item.kind != Kind::spin && item.kind != Kind::label) {
                focusOrder.push_back(item.id);
                order.push_back(view);
            }
        }
        for (std::size_t i = 0; i < order.size(); ++i) order[i].nextKeyView = order[(i + 1) % order.size()];
        root.nextKeyView = content.showTabs ? tabs[static_cast<std::size_t>(content.page)]
            : (order.empty() ? nil : order.front());
        surface.attach(root, bounds);
        inLayout = false;
        redraw();
    }

    void moveFocus(Id id, bool backwards) {
        const auto current = std::ranges::find(focusOrder, id);
        if (current == focusOrder.end()) return;
        const auto count = static_cast<std::ptrdiff_t>(focusOrder.size());
        const auto next = static_cast<std::size_t>((current - focusOrder.begin() + (backwards ? count - 1 : 1)) % count);
        const auto target = focusOrder[next];
        if (inputViews.contains(target) && actions.focusField && actions.focusField(target)) return;
        [root.window makeFirstResponder:views.at(target)];
    }

    void openChoice(Id id, bool mouseDown) {
        const auto* item = find(id);
        if (!item || !item->enabled || popup.visible()) return;
        auto* choice = static_cast<ProducerClassicDialogChoice*>(views.at(id));
        [root.window makeFirstResponder:choice];
        auto width = static_cast<int>(item->bounds.width);
        for (const auto& row : item->choices)
            width = std::max(width, static_cast<int>(std::ceil(sequence::measureText(row.caption, sequence::Font::caption, row.textHeight))) + 8);
        if (popup.open(root, {.anchor = item->bounds, .rowHeight = item->choiceRowHeight, .minimumWidth = width, .selectedId = item->selectedItem,
            .selectionColour = 0xff0066b8, .failureVariable = "PRODUCER_COMBO_POPUP_SURFACE_FAILURE",
            .embedWhenFits = true, .accessibilityLabel = item->title, .preferOwnerPlacement = true,
            .openedOnMouseDown = mouseDown}, item->choices, [this, id](int value) {
                if (const auto at = views.find(id); at != views.end()) [static_cast<ProducerClassicDialogChoice*>(at->second) setChoiceExpanded:NO];
                expanded = nullptr;
                redraw();
                if (value && actions.choose) actions.choose(id, value);
            })) {
            expanded = id;
            [choice setChoiceExpanded:YES];
        }
        redraw();
    }

    void closePopup() {
        popup.close();
        if (expanded) {
            if (const auto at = views.find(expanded); at != views.end()) [static_cast<ProducerClassicDialogChoice*>(at->second) setChoiceExpanded:NO];
            expanded = nullptr;
        }
    }

    bool handleKey(NSEvent* event) {
        if (event.window != root.window || popup.visible()) return false;
        if (document && !hasFocus()) return false;
        const auto mods = event.modifierFlags & (NSEventModifierFlagShift | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagCommand);
        if (!mods && (event.keyCode == 123 || event.keyCode == 124)
            && std::ranges::find(tabs, root.window.firstResponder) != tabs.end()) {
            int next = content.page + (event.keyCode == 123 ? -1 : 1);
            if (document && (next < 0 || next >= static_cast<int>(tabs.size()))) return true;
            next = (next + static_cast<int>(tabs.size())) % static_cast<int>(tabs.size());
            if (actions.selectPage) actions.selectPage(next);
            refresh();
            [root.window makeFirstResponder:tabs[static_cast<std::size_t>(next)]];
            return true;
        }
        if (!command || event.charactersIgnoringModifiers.length != 1) return false;
        const auto key = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto cmd = bool(mods & NSEventModifierFlagCommand);
        const auto editing = [root.window.firstResponder isKindOfClass:NSTextView.class];
        if (key != NSF1FunctionKey && key != NSF11FunctionKey && ((!cmd && key != 0x1b) || editing)) return false;
        return command({key, bool(mods & NSEventModifierFlagShift), bool(mods & NSEventModifierFlagControl),
            bool(mods & NSEventModifierFlagOption), cmd});
    }

    bool hasFocus() const {
        auto* responder = root.window.firstResponder;
        return responder == root || ([responder isKindOfClass:NSView.class]
            && [static_cast<NSView*>(responder) isDescendantOf:root]);
    }

    void* attach(NSView* parent) {
        if (root.superview != parent) {
            root.frame = parent.bounds;
            root.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
            [parent addSubview:root];
        }
        if (!keyboard) keyboard = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* e) { return handleKey(e) ? nil : e; }];
        refresh();
        return root;
    }

    void detach() {
        if (keyboard) [NSEvent removeMonitor:std::exchange(keyboard, nil)];
        closePopup();
        for (const auto& [id, view] : views) releaseView(id, view);
        views.clear();
        surface.detach();
        [root removeFromSuperview];
    }

    void redraw() { surface.invalidate(bounds); }

    void paint(sequence::Painter& painter) const {
        painter.fill(bounds, document ? 0xffc0c0c0 : 0xffc7c7c7);
        if (content.showTabs) paintTabs(painter);
        for (const auto& item : content.controls) paintControl(painter, item);
    }

    void paintTabs(sequence::Painter& painter) const {
        auto frame = content.pageBounds;
        painter.fill(frame, content.pageColour);
        painter.outline(frame, content.pageOutline);
        const auto paintTab = [&](std::size_t i) {
            auto* tab = tabs[i];
            const auto& caption = tabLabels[i];
            const auto selected = static_cast<int>(i) == content.page;
            if (document) {
                const auto& box = content.tabBounds[i];
                const Region tabImage{box.x + 4,box.y + 4,box.width - 8,box.height - 4};
                const auto fill = selected ? content.pageColour : (content.pageColour & 0xffffff) | 0xe6000000;
                paintWaveDocumentTab(painter, tabImage, {caption,tabImage.height * 0.6f,0,selected,
                    true,tab->pressed == YES,root.window.firstResponder == tab,false},
                    1 + static_cast<int>(tabImage.height) / 3, fill, selected ? content.selectedTabOutline : content.tabOutline);
                return;
            }
            paintPropertyTab(painter, content.tabBounds[i], {caption,
                classicDialogCaptionHeight(caption, 12, propertyTabJapaneseHeight), 6, selected,
                true, tab->pressed == YES, root.window.firstResponder == tab, true});
        };
        for (std::size_t i = tabs.size(); i-- > 0;)
            if (static_cast<int>(i) != content.page) paintTab(i);
        if (document) painter.fill(content.tabSeparator,0xffffffff);
        paintTab(static_cast<std::size_t>(content.page));
    }

    void paintControl(sequence::Painter& painter, const Control& item) const {
        static const auto locked = sequence::bundledControlSvg("range-locked");
        static const auto unlocked = sequence::bundledControlSvg("range-unlocked");
        const auto at = views.find(item.id);
        auto* view = at == views.end() ? nil : at->second;
        auto* button = [view isKindOfClass:ProducerClassicDialogButton.class] ? static_cast<ProducerClassicDialogButton*>(view) : nil;
        const bool pressed = button && button->pressed;
        const bool focused = view && root.window.firstResponder == view;
        const auto rect = item.bounds;
        switch (item.kind) {
            case Kind::label:
                if (item.framed) paintPropertyNumberBevel(painter, rect, false, 0xffdedede);
                else if (item.background) painter.fill(rect, item.background);
                if (item.caption.find('\n') != std::string::npos) painter.paragraph(rect, item.caption, sequence::Font::caption, item.textHeight, item.ink);
                else painter.text(rect, item.caption, sequence::Font::caption, item.textHeight, item.ink, sequence::TextAlignment::left, 0.7f, true);
                break;
            case Kind::group: paintPropertyFrame(painter, rect, item.caption); break;
            case Kind::input: break;
            case Kind::button:
                paintClassicButton(painter, rect, {item.caption, item.textHeight, item.enabled, button && button->hovered,
                    pressed, focused, false, 4, 0.7f});
                break;
            case Kind::check: paintPropertyCheck(painter, rect, item.caption, item.textHeight, item.enabled, item.selected, pressed, focused); break;
            case Kind::lock: paintPropertyRangeLock(painter, rect, item.selected ? locked : unlocked, item.enabled, pressed, focused); break;
            case Kind::spin: paintPropertySpin(painter, rect, item.selected, item.enabled, pressed); break;
            case Kind::slider: {
                const auto range = item.maximum - item.minimum;
                const auto fraction = range > 0 ? static_cast<float>((item.value - item.minimum) / range) : 0.0f;
                paintPropertySlider(painter, rect, fraction, PropertySliderAppearance::compact, item.enabled, focused);
                break;
            }
            case Kind::choice: paintClassicCombo(painter, rect, {.caption = item.caption, .textHeight = item.textHeight,
                .background = item.enabled ? 0xffffffffu : 0xfff0f0f0u, .enabled = item.enabled,
                .focused = focused, .popupOpen = expanded == item.id}); break;
        }
    }
};

NativeWaveItemProperties::NativeWaveItemProperties(std::array<std::string, 4> tabs, Actions actions, bool document)
    : impl_(std::make_unique<Impl>(std::move(tabs), std::move(actions),
        [this](Key key) { return commandKey && commandKey(key); }, document)) {}
NativeWaveItemProperties::~NativeWaveItemProperties() = default;
void NativeWaveItemProperties::refresh() { impl_->refresh(); }
void NativeWaveItemProperties::moveFocus(Id id, bool backwards) { impl_->moveFocus(id, backwards); }
bool NativeWaveItemProperties::focus() { return [impl_->root.window makeFirstResponder:impl_->root]; }
bool NativeWaveItemProperties::hasInputFocus() const {
    auto* window = impl_->root.window;
    return window.isKeyWindow && impl_->hasFocus() && [window.firstResponder isKindOfClass:NSTextView.class];
}
bool NativeWaveItemProperties::attached() const { return impl_->root.superview != nil; }
bool NativeWaveItemProperties::snapshotChoices(const char* path) const { return impl_->popup.writePNG(path); }
void* NativeWaveItemProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativeWaveItemProperties::detach() { impl_->detach(); }

}
