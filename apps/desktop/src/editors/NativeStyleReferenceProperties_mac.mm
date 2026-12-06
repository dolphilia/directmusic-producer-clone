#include "NativeStyleReferenceProperties.h"

#include "../appearance/ClassicChoicePopup.h"
#include "../appearance/ClassicComboPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <utility>

namespace {

using Region = desktop::sequence::Rect;
constexpr Region sourceCaption{47, 40, 52, 18}, measureCaption{47, 62, 52, 18};
constexpr Region sourceField{99, 40, 222, 18}, measureField{99, 62, 42, 16};
constexpr std::array spinFrames{Region{141, 62, 16, 8}, Region{141, 70, 16, 8}};
NSRect native(Region rect) { return NSMakeRect(rect.x, rect.y, rect.width, rect.height); }

}

@interface ProducerStyleReferenceView : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerStyleReferenceView
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

namespace desktop {

struct NativeStyleReferenceProperties::Impl {
    Labels labels;
    State state;
    Actions actions;
    std::function<bool(Key)> command;
    ProducerStyleReferenceView* root = [ProducerStyleReferenceView new];
    ProducerClassicExactButton* tab = nil;
    ProducerClassicDialogChoice* choice = nil;
    std::array<ProducerClassicSpinButton*, 2> spins{};
    ClassicTextInput measure;
    ClassicChoicePopup popup;
    Region tabFrame, bounds;
    id keyboard = nil;
    bool updating = false;
    sequence::View background{[this](auto& painter) { paint(painter); }, {
        .unavailableMessage = "Style Properties unavailable",
        .failureVariable = "PRODUCER_STYLE_REFERENCE_SURFACE_FAILURE",
        .surfaceName = "Style reference properties", .stackBelowSubviews = true}};

    Impl(Labels config, Actions handlers, std::function<bool(Key)> dispatch)
        : labels(std::move(config)), actions(std::move(handlers)), command(std::move(dispatch)),
          measure(labels.measure, "", ClassicTextInput::Actions{
              .submit = [this](const auto& value) { commit(value); },
              .cancel = [this](bool restore) { if (restore) measure.setText(state.measure); },
              .tab = [this](bool backwards) { [root.window makeFirstResponder:backwards ? choice : tab]; },
              .blur = [this](const auto& value) { commit(value); }},
              ClassicTextInput::Style{.size = 11, .textInset = {3, 1}, .editingInset = {2, 1},
                  .border = ClassicTextInput::Border::inset}) {
        tabFrame = {7, 9, labels.tab == "Style" ? 58.0f : 59.0f, 23};
        tab = button([ProducerClassicExactButton new], tabFrame, labels.tab, [this] { focusChoice(); });
        tab.state = NSControlStateValueOn;
        [tab setAccessibilitySelected:YES];
        choice = button([ProducerClassicDialogChoice new], sourceField, "Style", [this] { open(false); });
        choice->openOnMouseDown = [this] { open(true); };
        choice->selectedCaption = [this] { return state.source; };
        addClassicDialogLabel(root, {48, 41, 50, 16}, "Style:");
        addClassicDialogLabel(root, {48, 63, 50, 16}, labels.measureCaption.c_str());
        for (std::size_t i = 0; i < spins.size(); ++i) {
            auto* spin = button([ProducerClassicSpinButton new], spinFrames[i], labels.spins[i], [this, i] {
                if (!updating && state.canStep[i] && actions.stepMeasure) actions.stepMeasure(i == 0 ? 1 : -1);
            });
            spin.initialDelay = 0;
            spin->preservesMouseFocus = YES;
            spins[i] = spin;
        }
        root->layout = [this] { layout(); };
    }

    ~Impl() {
        detach();
        root->layout = {};
        [root release];
    }

    template <typename Button>
    Button* button(Button* control, Region frame, const std::string& title, std::function<void()> action) {
        control.frame = native(frame);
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

    void focusChoice() { [root.window makeFirstResponder:choice]; }

    void commit(const std::string& value) {
        if (updating || !state.editable || !root.window.isVisible || value == state.measure || !actions.editMeasure) return;
        actions.editMeasure(value);
        if (root.superview) measure.setText(state.measure);
    }

    void open(bool mouseDown) {
        if (popup.visible()) return;
        std::vector<ClassicPopupItem> items;
        items.reserve(state.choices.size());
        for (std::size_t i = 0; i < state.choices.size(); ++i) {
            const auto& caption = state.choices[i];
            items.push_back({static_cast<int>(i) + 1, caption, classicDialogCaptionHeight(caption), true});
        }
        focusChoice();
        if (popup.open(root, {.anchor = sourceField, .rowHeight = 11, .minimumWidth = 222,
            .selectedId = state.selected, .selectionColour = 0xff0066b8,
            .failureVariable = "PRODUCER_COMBO_POPUP_SURFACE_FAILURE", .style = ClassicPopupStyle::list,
            .maximumVisibleRows = 5, .emptyListHeight = 79, .accessibilityLabel = "Style",
            .openedOnMouseDown = mouseDown}, std::move(items), [this](int id) {
                [choice setChoiceExpanded:NO];
                if (id > 0 && static_cast<std::size_t>(id) <= state.choices.size() && actions.chooseSource) {
                    actions.chooseSource(static_cast<std::size_t>(id - 1));
                    measure.clearSelection();
                }
                focusChoice();
                redraw();
            })) [choice setChoiceExpanded:YES];
        redraw();
    }

    void closeChoices() {
        popup.close();
        [choice setChoiceExpanded:NO];
    }

    void update(State next, bool reset) {
        updating = true;
        if (reset || state.choices != next.choices) closeChoices();
        if (reset || state.measure != next.measure || !measure.focused()) measure.setText(next.measure);
        state = std::move(next);
        measure.setEnabled(state.editable);
        for (std::size_t i = 0; i < spins.size(); ++i) spins[i].enabled = state.canStep[i];
        updating = false;
        redraw();
    }

    void layout() {
        if (!root.window) return;
        bounds = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        background.attach(root, bounds);
        measure.attach(root, measureField, {}, ClassicTextInput::Host::peer);
        redraw();
    }

    bool handleKey(NSEvent* event) {
        if (event.window != root.window || popup.visible() || event.charactersIgnoringModifiers.length != 1) return false;
        const auto key = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto flags = event.modifierFlags;
        const bool shift = flags & NSEventModifierFlagShift;
        const bool control = flags & NSEventModifierFlagControl;
        const bool option = flags & NSEventModifierFlagOption;
        const bool shortcut = flags & NSEventModifierFlagCommand;
        const auto responder = root.window.firstResponder;
        if (!(shift || control || option || shortcut) && responder == choice &&
            (key == '\r' || key == NSEnterCharacter || key == ' ' || key == NSDownArrowFunctionKey)) {
            open(false);
            return true;
        }
        if (!(control || option || shortcut) && (key == '\t' || key == NSBackTabCharacter)) {
            const bool backwards = shift || key == NSBackTabCharacter;
            if (responder == tab) {
                if (backwards && state.editable) measure.focus();
                else focusChoice();
                return true;
            }
            if (responder == choice) {
                if (backwards || !state.editable) [root.window makeFirstResponder:tab];
                else measure.focus();
                return true;
            }
        }
        if (!command || (key != NSF1FunctionKey && key != NSF11FunctionKey &&
            ((!shortcut && key != 0x1b) || measure.focused()))) return false;
        return command({key, shift, control, option, shortcut});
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
        return tab;
    }

    void detach() {
        updating = true;
        if (keyboard) [NSEvent removeMonitor:std::exchange(keyboard, nil)];
        closeChoices();
        for (auto* spin : spins) [spin stopRepeating];
        measure.detach(false);
        background.detach();
        [root removeFromSuperview];
        updating = false;
    }

    void redraw() { background.invalidate(bounds); }

    void paint(sequence::Painter& p) const {
        const auto responder = root.window.firstResponder;
        paintPropertyPage(p, {7, 32, bounds.width - 14, bounds.height - 36});
        p.fill({7, 31, bounds.width - 14, 1}, 0xffffffff);
        paintPropertyTab(p, tabFrame, {labels.tab, classicDialogCaptionHeight(labels.tab, 12, propertyTabJapaneseHeight),
            6, true, true, tab->pressed == YES, responder == tab, false});
        p.text(sourceCaption, "Style:", sequence::Font::caption, 11, 0xff000000,
            sequence::TextAlignment::left, 0.7f, true);
        p.text(measureCaption, labels.measureCaption, sequence::Font::caption, 11, 0xff000000,
            sequence::TextAlignment::left, 0.7f, true);
        paintClassicCombo(p, sourceField, {.caption = state.source, .textHeight = classicDialogCaptionHeight(state.source),
            .focused = responder == choice, .popupOpen = popup.visible(), .placeholder = state.source.empty()});
        for (std::size_t i = 0; i < spins.size(); ++i)
            paintPropertySpin(p, spinFrames[i], i == 0, state.canStep[i], spins[i]->pressed == YES);
    }
};

NativeStyleReferenceProperties::NativeStyleReferenceProperties(Labels labels, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions),
        [this](Key key) { return commandKey && commandKey(key); })) {}
NativeStyleReferenceProperties::~NativeStyleReferenceProperties() = default;
void NativeStyleReferenceProperties::update(State state, bool reset) { impl_->update(std::move(state), reset); }
bool NativeStyleReferenceProperties::snapshotChoices(const char* path) const {
    return impl_->popup.visible() && impl_->popup.writePNG(path);
}
void* NativeStyleReferenceProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativeStyleReferenceProperties::detach() { impl_->detach(); }

}
