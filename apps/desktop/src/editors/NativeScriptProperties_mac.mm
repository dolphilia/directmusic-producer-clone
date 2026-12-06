#include "NativeScriptProperties.h"

#include "../appearance/ClassicChoicePopup.h"
#include "../appearance/ClassicComboPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {

using Region = desktop::sequence::Rect;
constexpr std::array languages{"AudioVBScript", "VBScript"};
NSRect native(Region r) { return NSMakeRect(r.x, r.y, r.width, r.height); }
NSString* native(const std::string& value) { return [NSString stringWithUTF8String:value.c_str()]; }
NSRect captionAccessibilityBounds(Region r) { return NSInsetRect(native(r), 1, 1); }

}

@interface ProducerScriptPropertiesView : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@interface ProducerScriptPropertiesCheckBox : ProducerClassicDialogCheckBox
@end

@implementation ProducerScriptPropertiesCheckBox
- (NSRect)accessibilityFrame {
    return [self.window convertRectToScreen:[self convertRect:self.bounds toView:nil]];
}
@end

@implementation ProducerScriptPropertiesView
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

namespace desktop {

struct NativeScriptProperties::Impl {
    Labels labels;
    State state;
    Actions actions;
    std::function<bool(Key)> command;
    ProducerScriptPropertiesView* root = [ProducerScriptPropertiesView new];
    std::array<ProducerClassicDialogView*, 2> pages{};
    std::array<ProducerClassicExactButton*, 2> tabs{};
    std::array<Region, 2> tabFrames{};
    std::array<ProducerClassicDialogCheckBox*, 2> checks{};
    std::array<NSView*, 2> infoLabels{};
    std::array<std::unique_ptr<ClassicTextInput>, 2> info;
    NSTextField* nameLabel = nil;
    NSTextField* languageLabel = nil;
    ProducerClassicDialogChoice* choice = nil;
    ClassicTextInput name;
    ClassicChoicePopup popup;
    Region bounds{};
    std::size_t page = 0;
    id keyboard = nil;
    bool updating = false;
    sequence::View background{[this](auto& p) { paint(p); }, {
        .unavailableMessage = "Script Properties unavailable",
        .failureVariable = "PRODUCER_SCRIPT_PROPERTIES_SURFACE_FAILURE",
        .surfaceName = "Script Properties", .stackBelowSubviews = true}};

    Impl(Labels config, Actions edit, std::function<bool(Key)> dispatch)
        : labels(std::move(config)), actions(std::move(edit)), command(std::move(dispatch)),
          name(labels.name, "", ClassicTextInput::Actions{
              .submit = [this](const auto& value) { rename(value); },
              .cancel = [this](bool restore) { if (restore) name.setText(state.name); },
              .tab = [this](bool backwards) {
                  if (backwards) [root.window makeFirstResponder:tabs[page]];
                  else [root.window makeFirstResponder:choice];
              }, .blur = [this](const auto& value) { rename(value); }},
              ClassicTextInput::Style{.textInset = {2, 0}, .editingInset = {1, 0}}) {
        float x = 7;
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto& caption = labels.tabs[i];
            const auto height = classicDialogCaptionHeight(caption, 12, propertyTabJapaneseHeight);
            const auto width = caption == "Script" ? 44.0f : caption == "Info" ? 42.0f :
                std::max(42.0f, std::ceil(sequence::measureText(caption, sequence::Font::caption, height)) + 15);
            tabFrames[i] = {x, 9, width, 23};
            x += width;
            tabs[i] = addButton([ProducerClassicExactButton new], root, caption, [this, i] { setPage(i); });
            tabs[i].frame = native(tabFrames[i]);
        }
        for (auto*& target : pages) {
            auto* panel = [ProducerClassicDialogView new];
            [root addSubview:panel];
            [panel release];
            target = panel;
        }
        nameLabel = addClassicDialogLabel(pages[0], {}, labels.name.c_str());
        languageLabel = addClassicDialogLabel(pages[0], {}, labels.language.c_str());
        choice = addButton([ProducerClassicDialogChoice new], pages[0], labels.language, [this] { openLanguage(false); });
        choice->openOnMouseDown = [this] { openLanguage(true); };
        choice->selectedCaption = [this] { return state.language; };
        for (std::size_t i = 0; i < checks.size(); ++i) {
            checks[i] = addButton([ProducerScriptPropertiesCheckBox new], pages[0], labels.flags[i], [this, i] {
                if (!updating && actions.changeFlag) actions.changeFlag(i, !state.flags[i]);
            });
            infoLabels[i] = addClassicDialogLabel(pages[1], {}, labels.info[i].c_str());
            info[i] = std::make_unique<ClassicTextInput>(labels.info[i], "", ClassicTextInput::Actions{},
                ClassicTextInput::Style{.textInset = {2, 0}, .editingInset = {1, 0},
                    .editable = false, .showEndWhenClipped = i == 1});
        }
        root->layout = [this] { layout(); };
        setPage(0);
    }

    ~Impl() {
        detach();
        root->layout = {};
        [root release];
    }

    template <typename Button>
    Button* addButton(Button* control, NSView* parent, const std::string& title, std::function<void()> action) {
        control.title = native(title);
        control.buttonType = NSButtonTypeMomentaryPushIn;
        control.focusRingType = NSFocusRingTypeNone;
        control.target = control;
        control.action = @selector(invoke:);
        control->activate = std::move(action);
        control->redraw = [this] { redraw(); };
        [parent addSubview:control];
        [control release];
        return control;
    }

    Region captionFrame(float y, float h = 18) const { return {9, y, bounds.width - 34, h}; }
    Region textFrame(float y) const { return {11, y, bounds.width - 38, 26}; }
    Region choiceFrame() const { return captionFrame(110, 22); }
    Region checkFrame(std::size_t i) const { return {12, 140 + 29 * static_cast<float>(i), bounds.width - 42, 26}; }

    void rename(const std::string& value) {
        if (updating || !root.window.isVisible || value == state.name || !actions.rename) return;
        actions.rename(value);
        if (root.superview) name.setText(state.name);
    }

    void setLanguage(int selected) {
        if (selected < 1 || static_cast<std::size_t>(selected) > languages.size()) return;
        const auto* value = languages[static_cast<std::size_t>(selected - 1)];
        if (!updating && root.window.isVisible && value != state.language && actions.changeLanguage)
            actions.changeLanguage(value);
    }

    void openLanguage(bool mouseDown) {
        if (popup.visible() || page != 0) return;
        std::vector<ClassicPopupItem> items;
        int selected = 0;
        for (std::size_t i = 0; i < languages.size(); ++i) {
            const int id = static_cast<int>(i + 1);
            items.push_back({id, languages[i], 11, true});
            if (state.language == languages[i]) selected = id;
        }
        [root.window makeFirstResponder:choice];
        if (popup.open(root, {.anchor = choiceFrame(), .rowHeight = 13,
            .minimumWidth = static_cast<int>(choiceFrame().width), .selectedId = selected,
            .selectionColour = 0xff0066b8, .failureVariable = "PRODUCER_COMBO_POPUP_SURFACE_FAILURE",
            .style = ClassicPopupStyle::list, .maximumVisibleRows = 2, .embedWhenFits = true,
            .accessibilityLabel = labels.language, .onSelectionChange = [this](int id) { setLanguage(id); },
            .openedOnMouseDown = mouseDown}, std::move(items), [this](int id) {
                [choice setChoiceExpanded:NO];
                [root.window makeFirstResponder:choice];
                setLanguage(id);
                redraw();
            })) [choice setChoiceExpanded:YES];
        redraw();
    }

    void setPage(std::size_t index) {
        if (page != index) {
            popup.close();
            [choice setChoiceExpanded:NO];
        }
        page = index;
        for (std::size_t i = 0; i < pages.size(); ++i) {
            pages[i].hidden = i != page;
            tabs[i].state = i == page ? NSControlStateValueOn : NSControlStateValueOff;
            [tabs[i] setAccessibilitySelected:i == page];
        }
        updateKeyViews();
        redraw();
    }

    void update(State next, bool reset) {
        const bool nameChanged = state.name != next.name;
        state = std::move(next);
        updating = true;
        if (reset || nameChanged || !name.focused()) name.setText(state.name);
        info[0]->setText(state.guid);
        info[1]->setText(state.file);
        for (std::size_t i = 0; i < checks.size(); ++i)
            checks[i].state = state.flags[i] ? NSControlStateValueOn : NSControlStateValueOff;
        updating = false;
        if (reset) setPage(0);
        else redraw();
    }

    void updateKeyViews() {
        auto* input = static_cast<NSView*>(name.accessibilityHandle());
        tabs[0].nextKeyView = tabs[1];
        tabs[1].nextKeyView = page == 0 ? input : tabs[0];
        input.nextKeyView = choice;
        choice.nextKeyView = checks[0];
        checks[0].nextKeyView = checks[1];
        checks[1].nextKeyView = tabs[0];
    }

    void layout() {
        if (!root.window) return;
        bounds = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        for (auto* panel : pages) panel.frame = root.bounds;
        nameLabel.frame = captionAccessibilityBounds(captionFrame(40));
        languageLabel.frame = captionAccessibilityBounds(captionFrame(90, 20));
        name.attach(pages[0], textFrame(58), {}, ClassicTextInput::Host::peer);
        choice.frame = native(choiceFrame());
        for (std::size_t i = 0; i < checks.size(); ++i) {
            checks[i].frame = native(checkFrame(i));
            const auto y = 50 * static_cast<float>(i);
            infoLabels[i].frame = captionAccessibilityBounds(captionFrame(40 + y));
            info[i]->attach(pages[1], textFrame(58 + y), {}, ClassicTextInput::Host::peer);
        }
        updateKeyViews();
        background.attach(root, bounds);
        redraw();
    }

    bool handleKey(NSEvent* event) {
        if (event.window != root.window || popup.visible() || event.charactersIgnoringModifiers.length != 1) return false;
        const auto key = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto flags = event.modifierFlags;
        constexpr auto modifiers = NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift;
        const auto responder = root.window.firstResponder;
        if (!(flags & modifiers) && responder == choice &&
            (key == '\r' || key == NSEnterCharacter || key == ' ' || key == NSDownArrowFunctionKey)) {
            openLanguage(false);
            return true;
        }
        if (!(flags & modifiers) && (responder == tabs[0] || responder == tabs[1]) &&
            (key == NSLeftArrowFunctionKey || key == NSRightArrowFunctionKey)) {
            const bool right = key == NSRightArrowFunctionKey;
            if (responder == tabs[right ? 0 : 1]) {
                setPage(right ? 1 : 0);
                [root.window makeFirstResponder:tabs[page]];
            }
            return true;
        }
        const auto shortcut = bool(flags & NSEventModifierFlagCommand);
        if (!command || (key != NSF1FunctionKey && key != NSF11FunctionKey &&
            ((!shortcut && key != 0x1b) || name.focused()))) return false;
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
        updating = true;
        if (keyboard) [NSEvent removeMonitor:std::exchange(keyboard, nil)];
        popup.close();
        [choice setChoiceExpanded:NO];
        name.detach(false);
        for (auto& field : info) field->detach(false);
        background.detach();
        [root removeFromSuperview];
        updating = false;
    }

    void redraw() { background.invalidate(bounds); }
    void paint(sequence::Painter& p) const {
        const auto responder = root.window.firstResponder;
        paintPropertyPage(p, {7, 32, bounds.width - 14, bounds.height - 36});
        p.fill({7, 31, bounds.width - 14, 1}, 0xffffffff);
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto& caption = labels.tabs[i];
            paintPropertyTab(p, tabFrames[i], {caption, classicDialogCaptionHeight(caption, 12, propertyTabJapaneseHeight),
                6, i == page, true, tabs[i]->pressed == YES, responder == tabs[i], false});
        }
        if (page == 0) {
            paintCaption(p, captionFrame(40), labels.name);
            paintCaption(p, captionFrame(90, 20), labels.language);
            paintClassicCombo(p, choiceFrame(), {.caption = state.language,
                .textHeight = classicDialogCaptionHeight(state.language),
                .pressed = choice->pressed == YES, .focused = responder == choice && !popup.visible(),
                .popupOpen = popup.visible(), .placeholder = state.language.empty()});
            for (std::size_t i = 0; i < checks.size(); ++i)
                paintPropertyCheck(p, checkFrame(i), labels.flags[i], classicDialogCaptionHeight(labels.flags[i], 12, 10),
                    true, state.flags[i], checks[i]->pressed == YES, responder == checks[i]);
        } else {
            for (std::size_t i = 0; i < labels.info.size(); ++i)
                paintCaption(p, captionFrame(40 + 50 * static_cast<float>(i)), labels.info[i]);
        }
    }

    static void paintCaption(sequence::Painter& p, Region bounds, const std::string& caption) {
        p.text(bounds, caption, sequence::Font::caption, classicDialogCaptionHeight(caption, 12, 11),
            0xff000000, sequence::TextAlignment::left, 0.7f, true);
    }
};

NativeScriptProperties::NativeScriptProperties(Labels labels, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions),
        [this](Key key) { return commandKey && commandKey(key); })) {}
NativeScriptProperties::~NativeScriptProperties() = default;
void NativeScriptProperties::update(State state, bool reset) { impl_->update(std::move(state), reset); }
bool NativeScriptProperties::snapshotLanguage(const char* path) const {
    return impl_->popup.visible() && impl_->popup.writePNG(path);
}
void* NativeScriptProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativeScriptProperties::detach() { impl_->detach(); }

}
