#include "NativeChordTrackKeyProperties.h"

#include "HarmonyKeyboardPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/ClassicVerticalScrollArea.h"
#include "../appearance/PropertyFrame.h"
#include "../appearance/PropertyNumberInput.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

namespace {
using Region = desktop::sequence::Rect;
NSRect native(Region r) { return NSMakeRect(r.x,r.y,r.width,r.height); }
NSString* native(const std::string& s) { return [NSString stringWithUTF8String:s.c_str()]; }
constexpr std::array<Region, 2> compactFrames{{{82,11,22,16},{82,33,22,16}}};
constexpr std::array<Region, 2> compactLabels{{{9,10,67,17},{5,32,71,17}}};
constexpr std::array<Region, 2> spellingFrames{{{147,7,56,16},{147,23,56,16}}};
constexpr Region unitFrame{126,32,35,17};
Region spinFrame(std::size_t index) {
    return {104,compactFrames[index / 2].y + (index % 2 == 0 ? 0 : 8),15,8};
}
}

@interface ProducerChordTrackKeyRoot : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerChordTrackKeyRoot
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

@interface ProducerChordTrackKeyKeyboard : ProducerClassicDialogView {
@public
    std::function<void()> redraw;
    BOOL editable;
}
@end

@implementation ProducerChordTrackKeyKeyboard
- (BOOL)acceptsFirstResponder { return editable; }
- (BOOL)becomeFirstResponder { if (redraw) redraw(); return editable; }
- (BOOL)resignFirstResponder { if (redraw) redraw(); return YES; }
@end

@interface ProducerChordTrackKeyNote : ProducerClassicExactButton {
@public
    NSString* selectedTitle;
    NSString* unselectedTitle;
}
@end

@implementation ProducerChordTrackKeyNote
- (id)accessibilityValue { return self.state == NSControlStateValueOn ? selectedTitle : unselectedTitle; }
- (void)dealloc {
    [selectedTitle release];
    [unselectedTitle release];
    [super dealloc];
}
@end

namespace desktop {

struct NativeChordTrackKeyProperties::Impl {
    Labels labels;
    Actions actions;
    State state;
    std::function<bool(Key)> command;
    ProducerChordTrackKeyRoot* root = [ProducerChordTrackKeyRoot new];
    ProducerChordTrackKeyKeyboard* keyboard = nil;
    id keyMonitor = nil;
    std::vector<ProducerClassicExactButton*> tabs;
    std::vector<Region> tabFrames;
    std::array<NSTextField*, 4> captions{};
    NSTextField* units = nil;
    std::array<std::unique_ptr<PropertyNumberInput>, 2> compact;
    std::array<std::unique_ptr<ClassicTextInput>, 2> raw;
    std::array<ProducerClassicExactButton*, 4> spins{};
    std::array<ProducerClassicDialogRadio*, 2> spelling{};
    std::array<ProducerChordTrackKeyNote*, 12> notes{};
    std::array<Region, 2> rawLabels{}, rawFrames{};
    std::array<Region, 12> noteFrames{};
    Region bounds{}, body{}, keyboardFrame{};
    unsigned caret = 0;
    bool updating = false;
    ClassicVerticalScrollArea scroll{[this] { updateKeyboardVisibility(); }, labels.page.scrollbar, {}, 0, 0};
    sequence::View background{[this](auto& p) { paintTabs(p); }, {.surfaceName = "Chord track tabs", .stackBelowSubviews = true}};
    sequence::View content{[this](auto& p) { paintBody(p); }, {
        .unavailableMessage = "Chord track key unavailable", .failureVariable = "PRODUCER_CHORD_KEY_SURFACE_FAILURE",
        .surfaceName = "Chord track key", .stackBelowSubviews = true}};
    sequence::View keyFace{[this](auto& p) { paintKeyboard(p); }, {
        .unavailableMessage = "Harmony keyboard unavailable", .failureVariable = "PRODUCER_HARMONY_KEYBOARD_SURFACE_FAILURE",
        .surfaceName = "Harmony keyboard", .stackBelowSubviews = true}};

    Impl(Labels config, Actions handlers, std::function<bool(Key)> key)
        : labels(std::move(config)), actions(std::move(handlers)), command(std::move(key)) {
        tabFrames.resize(labels.page.tabs.size());
        for (std::size_t i = 0; i < labels.page.tabs.size(); ++i)
            tabs.push_back(button([ProducerClassicExactButton new], root, labels.page.tabs[i].title,
                [this, i] { openTab(i,false); }));
        tabs[labels.page.selectedTab].state = NSControlStateValueOn;
        [tabs[labels.page.selectedTab] setAccessibilitySelected:YES];

        auto* parent = static_cast<NSView*>(scroll.documentView());
        for (std::size_t i = 0; i < captions.size(); ++i)
            captions[i] = addClassicDialogLabel(parent,{},labels.fields[i].c_str());
        units = addClassicDialogLabel(parent,{},"");
        for (std::size_t i = 0; i < compact.size(); ++i) {
            compact[i] = std::make_unique<PropertyNumberInput>(labels.fields[i],i == 0 ? 2 : 1,PropertyNumberInput::Actions{
                .submit = [this, i](const auto& value,int delta) { submit(i,value,delta); },
                .tab = [this, i](bool backwards) { advance(static_cast<int>(i),backwards); },
                .focusChanged = [this] { redraw(); }, .submitOnTab = false, .handlesTabKey = true},
                i == 0 ? "ABCDEFGabcdefg#bB" : "01234567",9.5f,sequence::Point{0,-1},PropertyNumberInput::Selection::light);
            spelling[i] = button([ProducerClassicDialogRadio new],parent,labels.spelling[i],[this, i] {
                if (state.hasTrack && actions.changeSpelling) actions.changeSpelling(i != 0);
            });
            raw[i] = std::make_unique<ClassicTextInput>(labels.fields[i + 2],"",ClassicTextInput::Actions{
                .submit = [this, i](const auto& value) { submit(i + 2,value,0); },
                .cancel = [this, i](bool restore) { if (restore) raw[i]->setText(state.values[i + 2]); },
                .tab = [this, i](bool backwards) { advance(static_cast<int>(i + 4),backwards); }},
                ClassicTextInput::Style{.size = 10.5f,.textInset = {4,1},.editingInset = {3,0}});
        }
        for (std::size_t i = 0; i < spins.size(); ++i) {
            spins[i] = button([ProducerClassicExactButton new],parent,labels.spins[i],[this, i] {
                focus(static_cast<int>(i / 2));
                compact[i / 2]->spin(i % 2 == 0 ? 1 : -1);
            });
            spins[i]->preservesMouseFocus = YES;
        }
        keyboard = [ProducerChordTrackKeyKeyboard new];
        keyboard->redraw = [this] { redraw(); };
        [parent addSubview:keyboard];
        [keyboard release];
        for (bool black : {false,true}) for (unsigned note = 0; note < notes.size(); ++note) {
            if (harmonyBlackKey(note) != black) continue;
            auto* keyView = button([ProducerChordTrackKeyNote new],keyboard,"",[this, note] { toggle(note); });
            keyView->preservesMouseFocus = YES;
            keyView->selectedTitle = [native(labels.on) retain];
            keyView->unselectedTitle = [native(labels.off) retain];
            notes[note] = keyView;
        }
        root->layout = [this] { layout(); };
        update({},true);
    }

    ~Impl() {
        detach();
        root->layout = {};
        keyboard->redraw = {};
        [root release];
    }

    template <typename Button>
    Button* button(Button* control,NSView* parent,const std::string& title,std::function<void()> activate) {
        control.title = native(title);
        control.buttonType = NSButtonTypeMomentaryPushIn;
        control.focusRingType = NSFocusRingTypeNone;
        control.target = control;
        control.action = @selector(invoke:);
        control->activate = std::move(activate);
        control->redraw = [this] { redraw(); };
        [parent addSubview:control];
        [control release];
        return control;
    }

    void update(State next,bool reset) {
        updating = true;
        const auto previous = std::exchange(state,std::move(next));
        if (reset) {
            caret = 0;
            scroll.scrollTo(0);
        }
        for (std::size_t i = 0; i < compact.size(); ++i) {
            compact[i]->update(state.values[i],state.hasTrack && state.compactEditable,
                !reset && previous.values[i] == state.values[i]);
            if (reset || previous.values[i + 2] != state.values[i + 2] || !raw[i]->focused())
                raw[i]->setText(state.values[i + 2]);
            spelling[i].hidden = !state.hasTrack;
            spelling[i].state = state.flats == (i != 0) ? NSControlStateValueOn : NSControlStateValueOff;
        }
        for (auto* label : captions) label.hidden = !state.hasTrack;
        for (auto* spin : spins) {
            spin.hidden = !state.hasTrack;
            spin.enabled = state.compactEditable;
        }
        units.hidden = !state.hasTrack;
        units.stringValue = state.flats ? @"b's" : @"#'s";
        keyboard->editable = state.pitches.has_value();
        for (unsigned note = 0; note < notes.size(); ++note) {
            auto* key = notes[note];
            auto title = labels.keyboard + " " + std::string(harmonyPitchName(note,false));
            if (note == state.root % 12) title += " · root";
            key.title = native(title);
            key.toolTip = key.title;
            key.state = isSelected(note) ? NSControlStateValueOn : NSControlStateValueOff;
            key.enabled = keyboard->editable;
        }
        updating = false;
        layout();
    }

    bool isSelected(unsigned note) const { return (state.pitches.value_or(0) & (1u << note)) != 0; }

    void submit(std::size_t index,const std::string& value,int delta) {
        if (!updating && state.hasTrack && actions.edit && (index >= 2 || state.compactEditable)
            && (value != state.values[index] || delta != 0)) actions.edit(index,value,delta);
        if (index >= 2) raw[index - 2]->setText(state.values[index]);
        else compact[index]->update(state.values[index],state.compactEditable,false);
        redraw();
    }

    void toggle(unsigned note) {
        if (!keyboard->editable) return;
        caret = note;
        [root.window makeFirstResponder:keyboard];
        if (actions.toggleTone) actions.toggleTone(note);
        notes[note].state = isSelected(note) ? NSControlStateValueOn : NSControlStateValueOff;
        redraw();
    }

    void openTab(std::size_t index,bool keepFocus) {
        if (index == labels.page.selectedTab) focus(0);
        else if (const auto open = actions.openTab) open(index,keepFocus);
    }

    void reveal(Region region) {
        if (region.y < scroll.offset()) scroll.scrollTo(region.y);
        else if (region.bottom() > scroll.offset() + scroll.viewport().height)
            scroll.scrollTo(region.bottom() - scroll.viewport().height);
    }

    void updateKeyboardVisibility() {
        const auto top = scroll.offset();
        keyboard.hidden = !state.hasTrack || keyboardFrame.bottom() <= top
            || keyboardFrame.y >= top + scroll.viewport().height;
    }

    bool focus(int index) {
        if (!state.hasTrack) return false;
        if (index < 2) {
            if (!state.compactEditable) return false;
            reveal(compactFrames[static_cast<std::size_t>(index)]);
            compact[static_cast<std::size_t>(index)]->focus();
        } else if (index < 4) {
            const auto order = static_cast<std::size_t>(index - 2);
            reveal(spellingFrames[order]);
            [root.window makeFirstResponder:spelling[order]];
        } else if (index < 6) {
            const auto order = static_cast<std::size_t>(index - 4);
            reveal(rawFrames[order]);
            raw[order]->focus();
        } else {
            if (!keyboard->editable) return false;
            reveal(keyboardFrame);
            [root.window makeFirstResponder:keyboard];
        }
        redraw();
        return true;
    }

    void advance(int from,bool backwards) {
        const auto step = backwards ? -1 : 1;
        for (int index = from + step; index >= 0 && index < 7; index += step)
            if (focus(index)) return;
        [root.window makeFirstResponder:tabs[labels.page.selectedTab]];
        redraw();
    }

    void layout() {
        if (!root.window) return;
        bounds = {0,0,static_cast<float>(root.bounds.size.width),static_cast<float>(root.bounds.size.height)};
        float total = 0;
        for (const auto& tab : labels.page.tabs) total += tab.width;
        const auto scale = total > 0 ? std::min(1.0f,(bounds.width - 14) / total) : 1.0f;
        float x = 7;
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto width = std::round(labels.page.tabs[i].width * scale);
            tabFrames[i] = {x,9,width,23};
            tabs[i].frame = native(tabFrames[i]);
            x += width;
        }
        const float inset = labels.page.arrowNavigation ? 11 : 8;
        const Region viewport{inset,32,bounds.width - 2 * inset,std::max(1.0f,bounds.height - 37)};
        scroll.setFrame(viewport,state.hasTrack ? 293 : 1);
        body = {0,0,scroll.viewport().width,state.hasTrack ? 293.0f : 1.0f};
        auto* parent = static_cast<NSView*>(scroll.documentView());
        background.attach(root,bounds);
        content.attach(parent,body);
        const auto width = std::max(80.0f,viewport.width - 18);
        for (std::size_t i = 0; i < compact.size(); ++i) {
            const auto compactRect = compactFrames[i];
            const auto y = 143 + 50 * static_cast<float>(i);
            rawLabels[i] = {1,y,width,18};
            rawFrames[i] = {4,y + 19,width - 6,24};
            captions[i].frame = NSInsetRect(native(compactLabels[i]),1,1);
            captions[i + 2].frame = NSInsetRect(native(rawLabels[i]),1,1);
            spelling[i].frame = native(spellingFrames[i]);
            if (state.hasTrack) {
                compact[i]->attach(parent,{compactRect.x + 1,compactRect.y + 1,compactRect.width - 2,compactRect.height - 2},
                    {},PropertyNumberInput::Host::parent);
                raw[i]->attach(parent,rawFrames[i],{},ClassicTextInput::Host::peer);
            } else {
                compact[i]->detach();
                raw[i]->detach(false);
            }
        }
        for (std::size_t i = 0; i < spins.size(); ++i) spins[i].frame = native(spinFrame(i));
        units.frame = NSInsetRect(native(unitFrame),1,1);
        keyboardFrame = {4,243,width - 8,44};
        keyboard.frame = native(keyboardFrame);
        updateKeyboardVisibility();
        for (unsigned note = 0; note < notes.size(); ++note) {
            noteFrames[note] = harmonyKeyBounds(note,1,static_cast<int>(keyboardFrame.width),44);
            notes[note].frame = native(noteFrames[note]);
        }
        if (state.hasTrack) keyFace.attach(keyboard,{0,0,keyboardFrame.width,keyboardFrame.height});
        else keyFace.detach();
        redraw();
    }

    bool handleKey(NSEvent* event) {
        if (event.window != root.window || event.charactersIgnoringModifiers.length != 1) return false;
        const auto key = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto flags = event.modifierFlags;
        const bool shift = flags & NSEventModifierFlagShift, control = flags & NSEventModifierFlagControl;
        const bool option = flags & NSEventModifierFlagOption, shortcut = flags & NSEventModifierFlagCommand;
        const auto responder = root.window.firstResponder;
        if (!shortcut && !control && !option) {
            if (key == '\t' || key == NSBackTabCharacter) {
                const bool backwards = shift || key == NSBackTabCharacter;
                if (responder == tabs[labels.page.selectedTab]) advance(backwards ? 7 : -1,backwards);
                else if (responder == spelling[0]) advance(2,backwards);
                else if (responder == spelling[1]) advance(3,backwards);
                else if (responder == keyboard) advance(6,backwards);
                else return false;
                return true;
            }
            if (responder == tabs[labels.page.selectedTab] && (key == NSLeftArrowFunctionKey || key == NSRightArrowFunctionKey)) {
                const auto next = static_cast<int>(labels.page.selectedTab) + (key == NSLeftArrowFunctionKey ? -1 : 1);
                if (next >= 0 && static_cast<std::size_t>(next) < tabs.size()) openTab(static_cast<std::size_t>(next),true);
                return true;
            }
            if (responder == keyboard) {
                if (key == '\r' || key == NSEnterCharacter || key == ' ') toggle(caret);
                else if (key == NSLeftArrowFunctionKey && caret > 0) --caret;
                else if (key == NSRightArrowFunctionKey && caret + 1 < notes.size()) ++caret;
                else if (key == NSHomeFunctionKey) caret = 0;
                else if (key == NSEndFunctionKey) caret = static_cast<unsigned>(notes.size() - 1);
                else return false;
                redraw();
                return true;
            }
        }
        const bool editing = std::ranges::any_of(compact,[](const auto& input) { return input->focused(); })
            || std::ranges::any_of(raw,[](const auto& input) { return input->focused(); });
        return command && (key == NSF1FunctionKey || key == NSF11FunctionKey || (!editing && (shortcut || key == 0x1b)))
            && command({key,shift,control,option,shortcut});
    }

    void* attach(NSView* parent) {
        if (root.superview != parent) {
            root.frame = parent.bounds;
            root.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
            [parent addSubview:root];
            scroll.attach(root);
        }
        if (!keyMonitor) keyMonitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return handleKey(event) ? nil : event; }];
        layout();
        return tabs[labels.page.selectedTab];
    }

    void detach() {
        updating = true;
        if (keyMonitor) [NSEvent removeMonitor:std::exchange(keyMonitor,nil)];
        scroll.stopTracking();
        for (auto& input : compact) input->detach();
        for (auto& input : raw) input->detach(false);
        keyFace.detach();
        content.detach();
        background.detach();
        [root removeFromSuperview];
        updating = false;
    }

    void redraw() {
        background.invalidate(bounds);
        content.invalidate(body);
        keyFace.invalidate({0,0,keyboardFrame.width,keyboardFrame.height});
    }

    void paintTabs(sequence::Painter& p) const {
        paintPropertyPage(p,{7,32,bounds.width - 14,bounds.height - 36});
        p.fill({7,31,bounds.width - 14,1},0xffffffff);
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto& title = labels.page.tabs[i].title;
            paintPropertyTab(p,tabFrames[i],{title,classicDialogCaptionHeight(title,12,propertyTabJapaneseHeight),6,
                i == labels.page.selectedTab,true,tabs[i]->pressed == YES,root.window.firstResponder == tabs[i],false});
        }
        scroll.paintBar(p);
    }

    void paintBody(sequence::Painter& p) const {
        if (!state.hasTrack) return;
        for (std::size_t i = 0; i < compact.size(); ++i) {
            p.text(compactLabels[i],labels.fields[i],sequence::Font::caption,11,0xff000000,sequence::TextAlignment::right);
            paintPropertyNumberBevel(p,compactFrames[i],state.compactEditable,0xffe9e9e9);
            const auto r = rawLabels[i];
            p.text({r.x + 5,r.y + 1,r.width - 10,r.height - 2},labels.fields[i + 2],sequence::Font::caption,
                classicDialogCaptionHeight(labels.fields[i + 2],12,11),0xff000000,sequence::TextAlignment::left,0.7f,true);
            const auto caption = i == 0 ? "#'s" : "b's";
            paintPropertyRadioButton(p,spellingFrames[i],caption,11,true,state.flats == (i != 0),
                spelling[i]->pressed == YES,root.window.firstResponder == spelling[i]);
        }
        p.text(unitFrame,state.flats ? "b's" : "#'s",sequence::Font::caption,11,0xff000000,
            sequence::TextAlignment::left,0.7f,true);
        for (std::size_t i = 0; i < spins.size(); ++i)
            paintPropertySpin(p,spinFrame(i),i % 2 == 0,state.compactEditable,spins[i]->pressed == YES);
    }

    void paintKeyboard(sequence::Painter& p) const {
        for (bool black : {false,true}) for (unsigned note = 0; note < notes.size(); ++note)
            if (harmonyBlackKey(note) == black)
                paintHarmonyKey(p,noteFrames[note],{.note = note,.enabled = state.pitches.has_value(),
                    .selected = isSelected(note),.root = state.root % 12 == note,.hovered = notes[note]->hovered == YES,
                    .pressed = notes[note]->pressed == YES,.caret = root.window.firstResponder == keyboard && caret == note});
    }
};

NativeChordTrackKeyProperties::NativeChordTrackKeyProperties(Labels labels,Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels),std::move(actions),[this](Key key) { return commandKey && commandKey(key); })) {}
NativeChordTrackKeyProperties::~NativeChordTrackKeyProperties() = default;
void NativeChordTrackKeyProperties::update(State state,bool reset) { impl_->update(std::move(state),reset); }
void NativeChordTrackKeyProperties::focusRoot() { impl_->focus(0); }
void* NativeChordTrackKeyProperties::attach(void* parent) { return impl_->attach(static_cast<NSView*>(parent)); }
void NativeChordTrackKeyProperties::detach() { impl_->detach(); }

}
