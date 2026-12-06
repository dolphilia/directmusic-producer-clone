#include "NativeTimedTrackProperties.h"

#include "../appearance/ClassicChoicePopup.h"
#include "../appearance/ClassicComboPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <utility>
#include <vector>

namespace {

using Region = desktop::sequence::Rect;
constexpr std::size_t groupsPage = 0, flagsPage = 1, auditionPage = 2;
constexpr Region singleGroupChoice{83, 23, 51, 17}, activityChoice{35, 27, 97, 17};
constexpr Region groupCaption{12, 22, 68, 18}, groupHint{12, 44, 345, 28};

NSRect native(Region r) { return NSMakeRect(r.x, r.y, r.width, r.height); }
NSString* native(const std::string& s) { return [NSString stringWithUTF8String:s.c_str()]; }

Region groupFrame(std::size_t index) {
    return {24 + 42 * static_cast<float>(index % 8), 19 + 14 * static_cast<float>(index / 8), 39, 14};
}

Region flagFrame(std::size_t index) {
    if (index < 5) return {4, 14 + 14 * static_cast<float>(index), 133, 14};
    if (index < 10) return {144, 14 + 14 * static_cast<float>(index - 5), 224, 14};
    if (index < 12) return {4, 101 + 14 * static_cast<float>(index - 10), 133, 14};
    return {144, 88, 221, 14};
}

Region sourceFrame(std::size_t index, bool parameter) {
    return {146, (parameter ? 101.0f : 102.0f) + 14 * static_cast<float>(index), 218, 14};
}

}

@interface ProducerTimedTrackRoot : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerTimedTrackRoot
- (BOOL)acceptsFirstResponder { return YES; }
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

@interface ProducerTrackExactCheckBox : ProducerClassicDialogCheckBox
@end

@implementation ProducerTrackExactCheckBox
- (NSRect)accessibilityFrame {
    return [self.window convertRectToScreen:[self convertRect:self.bounds toView:nil]];
}
@end

namespace desktop {

struct NativeTimedTrackProperties::Impl {
    Labels labels;
    Actions actions;
    State state{};
    std::function<bool(Key)> command;
    ProducerTimedTrackRoot* root = [ProducerTimedTrackRoot new];
    std::array<ProducerClassicDialogView*, 3> pages{};
    std::vector<ProducerClassicExactButton*> tabs;
    std::vector<Region> tabFrames;
    std::vector<NSView*> focusOrder;
    std::array<ProducerClassicDialogCheckBox*, 32> groups{};
    std::array<ProducerClassicDialogCheckBox*, flagCount> flags{};
    std::array<ProducerClassicDialogRadio*, 3> sources{};
    ProducerClassicDialogChoice* groupChoice = nil;
    ProducerClassicDialogChoice* auditionChoice = nil;
    ClassicChoicePopup popup;
    std::size_t page = groupsPage;
    id keyboard = nil;
    Region outer{}, body{};
    sequence::View background{[this](auto& p) { paintTabs(p); }, {
        .failureVariable = "PRODUCER_TABBED_PROPERTY_PAGE_SURFACE_FAILURE",
        .surfaceName = "Tabbed Properties page background", .stackBelowSubviews = true}};
    sequence::View groupFace{[this](auto& p) { paintGroups(p); }, {
        .unavailableMessage = "Track group properties unavailable", .failureVariable = "PRODUCER_TRACK_GROUP_PAGES_SURFACE_FAILURE",
        .surfaceName = "Track group properties", .stackBelowSubviews = true}};
    sequence::View flagsFace{[this](auto& p) { paintFlags(p); }, {
        .unavailableMessage = "Track flags unavailable", .failureVariable = "PRODUCER_TRACK_FLAGS_SURFACE_FAILURE",
        .surfaceName = "Track flags", .stackBelowSubviews = true}};
    sequence::View auditionFace{[this](auto& p) {
        paintPropertyFrame(p, {10, 10, 146, 44}, labels.signpost->activityFrame);
        paintChoice(p, auditionChoice, activityChoice, activityCaption());
    }, {.failureVariable = "PRODUCER_TRACK_GROUP_PAGES_SURFACE_FAILURE",
        .surfaceName = "Track audition settings", .stackBelowSubviews = true}};

    Impl(Labels config, Actions handlers, std::function<bool(Key)> keys)
        : labels(std::move(config)), actions(std::move(handlers)), command(std::move(keys)) {
        tabs.resize(tabCount());
        tabFrames.resize(tabCount());
        float x = labels.insetTabs ? 7 : 5;
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto& caption = tabCaption(i);
            const auto height = classicDialogCaptionHeight(caption, 12, propertyTabJapaneseHeight);
            constexpr std::array englishWidths{140.0f, 48.0f, 104.0f};
            const auto width = labels.externalTabs ? static_cast<float>(labels.externalTabs->tabs[i].width)
                : labels.tabs[groupsPage] == "Track Group Assignment" ? englishWidths[i]
                    : std::max(42.0f, std::ceil(sequence::measureText(caption, sequence::Font::caption, height)) + 15);
            tabFrames[i] = {x, labels.insetTabs ? 9.0f : 4.0f, width, 23};
            tabs[i] = add([ProducerClassicExactButton new], root, tabFrames[i], caption,
                [this, i] { selectTab(i, false); });
            x += width;
        }
        for (std::size_t i = 0; i < pageCount(); ++i) {
            auto* pane = [ProducerClassicDialogView new];
            pages[i] = pane;
            [root addSubview:pane];
            [pane release];
        }
        if (labels.signpost) buildSignpostChoices();
        else if (labels.patternGroup) buildGroupChoice(labels.patternGroup->field, labels.patternGroup->caption, labels.patternGroup->hint);
        else if (hasGroupPage()) for (std::size_t i = 0; i < groups.size(); ++i) {
            auto* check = labels.externalTabs ? [ProducerTrackExactCheckBox new] : [ProducerClassicDialogCheckBox new];
            groups[i] = add(check, pages[groupsPage], groupFrame(i),
                "Track Group " + std::to_string(i + 1), [this, i] {
                    const auto bit = std::uint32_t{1} << i;
                    const auto next = state.groups ^ bit;
                    if (state.groupsEditable && next != 0 && actions.changeGroups) {
                        actions.changeGroups(next);
                    } else {
                        groups[i].state = (state.groups & bit) ? NSControlStateValueOn : NSControlStateValueOff;
                        redraw();
                    }
                });
        }
        if (hasFlagsPage()) for (std::size_t i = 0; i < flags.size(); ++i) {
            auto* check = labels.externalTabs ? [ProducerTrackExactCheckBox new] : [ProducerClassicDialogCheckBox new];
            flags[i] = add(check, pages[flagsPage], flagBounds(i, 377), labels.flags[i], [this, i] {
                if (state.flags[i].enabled && actions.changeFlag)
                    actions.changeFlag(static_cast<Flag>(i), !state.flags[i].checked);
            });
        }
        if (hasFlagsPage()) for (std::size_t i = 0; i < sources.size(); ++i) {
            sources[i] = add([ProducerClassicDialogRadio new], pages[flagsPage], sourceBounds(i, 377), labels.transitionSources[i], {});
            sources[i].enabled = NO;
        }
        root->layout = [this] { layout(); };
        selectPage(hasGroupPage() ? groupsPage : flagsPage, false);
        update({});
    }

    std::size_t pageCount() const { return labels.signpost ? 3 : 2; }
    std::size_t tabCount() const { return labels.externalTabs ? labels.externalTabs->tabs.size() : pageCount(); }
    std::size_t selectedTab() const { return labels.externalTabs ? labels.externalTabs->selected : page; }
    bool parameter() const { return labels.externalTabs && labels.externalTabs->parameter; }
    bool pattern() const { return labels.externalTabs && labels.externalTabs->pattern; }
    bool hasGroupPage() const { return !labels.externalTabs || labels.externalTabs->showGroups; }
    bool hasFlagsPage() const { return !labels.externalTabs || !labels.externalTabs->showGroups; }
    const std::string& tabCaption(std::size_t index) const {
        if (labels.externalTabs) return labels.externalTabs->tabs[index].title;
        return index == auditionPage ? labels.signpost->tab : labels.tabs[index];
    }

    std::string activityCaption() const {
        return state.activity ? labels.signpost->activities[*state.activity] : "Unknown Activity";
    }

    Region groupChoiceBounds() const { return labels.patternGroup ? Region{98, 21, 50, 17} : singleGroupChoice; }
    Region groupCaptionBounds() const { return labels.patternGroup ? Region{17, 21, 78, 17} : groupCaption; }
    Region groupHintBounds() const { return labels.patternGroup ? Region{17, 44, 245, 28} : groupHint; }

    Region flagBounds(std::size_t index, float width) const {
        if (!pattern()) return flagFrame(index);
        const auto rightWidth = width - 151;
        if (index < 5) return {7, 12 + 14 * static_cast<float>(index), 135, 14};
        if (index < 10) return {148, 12 + 14 * static_cast<float>(index - 5), rightWidth - 1, 14};
        if (index < 12) return {7, 100 + 14 * static_cast<float>(index - 10), 135, 14};
        return {147, 87, rightWidth, 14};
    }

    Region sourceBounds(std::size_t index, float width) const {
        return pattern() ? Region{148, 101 + 14 * static_cast<float>(index), width - 153, 14} : sourceFrame(index, parameter());
    }

    void buildGroupChoice(const std::string& field, const std::string& caption, const std::string& hint) {
        addClassicDialogLabel(pages[groupsPage], groupCaptionBounds(), caption.c_str());
        addClassicDialogLabel(pages[groupsPage], groupHintBounds(), hint.c_str());
        groupChoice = add([ProducerClassicDialogChoice new], pages[groupsPage], groupChoiceBounds(),
            field, [this] { openChoice(false, false); });
        groupChoice->selectedCaption = [this] { return state.groupCaption; };
        groupChoice->openOnMouseDown = [this] { openChoice(false, true); };
    }

    void buildSignpostChoices() {
        buildGroupChoice(labels.signpost->groupField, labels.signpost->groupCaption, labels.signpost->groupHint);
        auditionChoice = add([ProducerClassicDialogChoice new], pages[auditionPage], activityChoice,
            labels.signpost->activityField, [this] { openChoice(true, false); });
        auditionChoice->selectedCaption = [this] { return activityCaption(); };
        auditionChoice->openOnMouseDown = [this] { openChoice(true, true); };
    }

    void openChoice(bool activity, bool mouseDown) {
        auto* choice = activity ? auditionChoice : groupChoice;
        if (!choice.enabled || popup.visible()) return;
        std::vector<ClassicPopupItem> rows;
        if (activity) {
            for (std::size_t i = 0; i < labels.signpost->activities.size(); ++i)
                rows.push_back({static_cast<int>(i + 1), labels.signpost->activities[i], 11, true});
        } else {
            for (int i = 1; i <= 32; ++i) rows.push_back({i, std::to_string(i), 11, true});
        }
        const auto id = activity ? static_cast<int>(*state.activity + 1)
            : std::has_single_bit(state.groups) ? std::countr_zero(state.groups) + 1 : 0;
        [root.window makeFirstResponder:choice];
        if (popup.open(choice.superview, {.anchor = activity ? activityChoice : groupChoiceBounds(),
            .rowHeight = labels.patternGroup ? 14 : 11, .minimumWidth = activity ? 99 : static_cast<int>(groupChoiceBounds().width), .selectedId = id,
            .selectionColour = activity ? 0xff0078d7u : 0xff0066b8u,
            .failureVariable = "PRODUCER_COMBO_POPUP_SURFACE_FAILURE",
            .style = activity ? ClassicPopupStyle::compactList : ClassicPopupStyle::list,
            .maximumVisibleRows = activity ? 5 : labels.patternGroup ? 0 : 8,
            .accessibilityLabel = activity ? labels.signpost->activityField
                : labels.patternGroup ? labels.patternGroup->field : labels.signpost->groupField,
            .openedOnMouseDown = mouseDown}, std::move(rows), [this, choice, activity](int selection) {
                [choice setChoiceExpanded:NO];
                redraw();
                if (selection <= 0) return;
                if (activity) {
                    if (auto change = actions.changeActivity) change(static_cast<std::size_t>(selection - 1));
                } else if (auto change = actions.changeGroups) change(std::uint32_t{1} << (selection - 1));
            })) [choice setChoiceExpanded:YES];
        redraw();
    }

    ~Impl() {
        detach();
        root->layout = {};
        [root release];
    }

    template <typename Button>
    Button* add(Button* button, NSView* parent, Region frame, const std::string& label, std::function<void()> action) {
        button.frame = native(frame);
        button.title = native(label);
        button.buttonType = NSButtonTypeMomentaryPushIn;
        button.focusRingType = NSFocusRingTypeNone;
        button.target = button;
        button.action = @selector(invoke:);
        button->activate = std::move(action);
        button->redraw = [this] { redraw(); };
        [parent addSubview:button];
        [button release];
        return button;
    }

    void update(State next) {
        state = std::move(next);
        if (groupChoice) {
            groupChoice.enabled = state.groupsEditable;
            auditionChoice.enabled = state.activity.has_value();
        } else if (hasGroupPage()) for (std::size_t i = 0; i < groups.size(); ++i) {
            groups[i].enabled = state.groupsEditable;
            groups[i].state = (state.groups & (std::uint32_t{1} << i)) ? NSControlStateValueOn : NSControlStateValueOff;
        }
        for (std::size_t i = 0; i < flags.size(); ++i) {
            flags[i].enabled = state.flags[i].enabled;
            flags[i].state = state.flags[i].checked ? NSControlStateValueOn : NSControlStateValueOff;
        }
        flags[clockTime].toolTip = state.groupsEditable ? nil : native(labels.clockTimeHint);
        flags[designOnly].toolTip = labels.signpost ? nil : native(labels.designOnlyHint);
        for (std::size_t i = 0; i < sources.size(); ++i)
            sources[i].state = state.transitionSources[i] ? NSControlStateValueOn : NSControlStateValueOff;
        rebuildFocusOrder();
        redraw();
    }

    void rebuildFocusOrder() {
        focusOrder.clear();
        if (labels.externalTabs) focusOrder.push_back(tabs[selectedTab()]);
        else for (auto* tab : tabs) focusOrder.push_back(tab);
        const auto addEnabled = [&](const auto& controls) {
            for (auto* control : controls) if (control.enabled) focusOrder.push_back(control);
        };
        if (page == flagsPage) addEnabled(flags);
        else if (!groupChoice) addEnabled(groups);
        else {
            auto* choice = page == auditionPage ? auditionChoice : groupChoice;
            if (choice.enabled) focusOrder.push_back(choice);
        }
        for (std::size_t i = 0; i < focusOrder.size(); ++i) focusOrder[i].nextKeyView = focusOrder[(i + 1) % focusOrder.size()];
        root.nextKeyView = tabs[selectedTab()];
    }

    void selectTab(std::size_t next, bool fromArrow) {
        if (!labels.externalTabs) {
            selectPage(next, !fromArrow);
            if (fromArrow) [root.window makeFirstResponder:tabs[page]];
            return;
        }
        if (next != selectedTab()) {
            if (const auto select = actions.externalTabSelected) select(next, fromArrow);
            return;
        }
        if (page == flagsPage && !parameter() && flags[control].enabled)
            [root.window makeFirstResponder:flags[control]];
        else [root.window makeFirstResponder:tabs[next]];
        redraw();
    }

    void focusTrackFlag() {
        if (page == groupsPage && pattern() && groupChoice.enabled) {
            [root.window makeFirstResponder:groupChoice];
            return;
        }
        if (page != flagsPage) return;
        if (!pattern() && flags[control].enabled) {
            [root.window makeFirstResponder:flags[control]];
            return;
        }
        const auto first = std::ranges::find_if(flags, [](auto* check) { return check.enabled; });
        if (first != flags.end()) [root.window makeFirstResponder:*first];
    }

    void selectPage(std::size_t next, bool focusPage) {
        if (page != next) {
            closePopup();
            if (!labels.externalTabs && actions.pageSelected) actions.pageSelected(next);
        }
        page = next;
        for (std::size_t i = 0; i < pageCount(); ++i) pages[i].hidden = i != page;
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const bool active = i == selectedTab();
            tabs[i].state = active ? NSControlStateValueOn : NSControlStateValueOff;
            [tabs[i] setAccessibilitySelected:active];
        }
        rebuildFocusOrder();
        if (focusPage && page == flagsPage) {
            const auto first = std::ranges::find_if(flags, [](auto* button) { return button.enabled; });
            if (first != flags.end()) [root.window makeFirstResponder:*first];
        }
        else if (focusPage && page == auditionPage && auditionChoice.enabled) [root.window makeFirstResponder:auditionChoice];
        redraw();
    }

    void layout() {
        if (!root.window) return;
        outer = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        const auto inset = pattern() ? 7.0f : labels.externalTabs && !labels.externalTabs->arrowNavigation ? 8.0f
            : labels.insetTabs ? 11.0f : 6.0f;
        const auto top = labels.insetTabs ? 32.0f : 27.0f;
        body = {inset, top, std::max(0.0f, outer.width - 2 * inset), std::max(0.0f, outer.height - top - 5)};
        if (const auto& external = labels.externalTabs) {
            float total = 0;
            for (const auto& tab : external->tabs) total += tab.width;
            const auto scale = total > 0 ? std::min(1.0f, (outer.width - 14) / total) : 1.0f;
            float x = 7;
            for (std::size_t i = 0; i < tabs.size(); ++i) {
                const auto width = std::round(external->tabs[i].width * scale);
                tabFrames[i] = {x, 9, width, 23};
                tabs[i].frame = native(tabFrames[i]);
                x += width;
            }
        }
        for (auto* pane : pages) pane.frame = native(body);
        if (pattern() && hasFlagsPage()) {
            for (std::size_t i = 0; i < flags.size(); ++i) flags[i].frame = native(flagBounds(i, body.width));
            for (std::size_t i = 0; i < sources.size(); ++i) sources[i].frame = native(sourceBounds(i, body.width));
        }
        background.attach(root, outer);
        const Region area{0, 0, body.width, body.height};
        if (hasGroupPage()) groupFace.attach(pages[groupsPage], area);
        if (hasFlagsPage()) flagsFace.attach(pages[flagsPage], area);
        if (labels.signpost) auditionFace.attach(pages[auditionPage], area);
        redraw();
    }

    bool handleKey(NSEvent* event) {
        if (event.window != root.window || popup.visible()) return false;
        const auto mods = event.modifierFlags & (NSEventModifierFlagShift | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagCommand);
        const auto characters = event.charactersIgnoringModifiers;
        const auto key = characters.length == 1 ? [characters characterAtIndex:0] : 0;
        if (labels.externalTabs && (key == '\t' || key == NSBackTabCharacter)
            && !(mods & (NSEventModifierFlagControl | NSEventModifierFlagOption | NSEventModifierFlagCommand))) {
            const auto current = std::ranges::find(focusOrder, root.window.firstResponder);
            const bool backwards = (mods & NSEventModifierFlagShift) || key == NSBackTabCharacter;
            const auto count = focusOrder.size();
            const auto next = current == focusOrder.end() ? std::size_t{0}
                : (static_cast<std::size_t>(current - focusOrder.begin()) + (backwards ? count - 1 : 1)) % count;
            [root.window makeFirstResponder:focusOrder[next]];
            return true;
        }
        if ((event.keyCode == 123 || event.keyCode == 124) && !mods
            && (!labels.externalTabs || labels.externalTabs->arrowNavigation)
            && std::ranges::find(tabs, root.window.firstResponder) != tabs.end()) {
            const auto offset = event.keyCode == 123 ? -1 : 1;
            const auto next = static_cast<int>(selectedTab()) + offset;
            const auto count = static_cast<int>(tabs.size());
            if (!labels.externalTabs || (next >= 0 && next < count))
                selectTab(static_cast<std::size_t>((next + count) % count), true);
            return true;
        }
        if (!command || characters.length != 1) return false;
        const auto shortcut = bool(mods & NSEventModifierFlagCommand);
        if (!shortcut && key != NSF1FunctionKey && key != NSF11FunctionKey && key != 0x1b) return false;
        return command({static_cast<char16_t>(key), bool(mods & NSEventModifierFlagShift), bool(mods & NSEventModifierFlagControl),
            bool(mods & NSEventModifierFlagOption), shortcut});
    }

    void* attach(NSView* parent) {
        if (root.superview != parent) {
            root.frame = parent.bounds;
            root.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
            [parent addSubview:root];
        }
        if (!keyboard) keyboard = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return handleKey(event) ? nil : event; }];
        layout();
        return labels.externalTabs ? tabs[selectedTab()] : static_cast<NSView*>(root);
    }

    void detach() {
        closePopup();
        if (keyboard) [NSEvent removeMonitor:std::exchange(keyboard, nil)];
        auditionFace.detach();
        flagsFace.detach();
        groupFace.detach();
        background.detach();
        [root removeFromSuperview];
    }

    void closePopup() {
        if (!groupChoice) return;
        popup.close();
        [groupChoice setChoiceExpanded:NO];
        [auditionChoice setChoiceExpanded:NO];
    }

    void redraw() {
        background.invalidate(outer);
        auto& surface = page == groupsPage ? groupFace : page == flagsPage ? flagsFace : auditionFace;
        surface.invalidate({0, 0, body.width, body.height});
    }

    void paintTabs(sequence::Painter& painter) const {
        const auto inset = labels.insetTabs ? 7.0f : 5.0f;
        paintPropertyPage(painter, {inset, body.y, outer.width - 2 * inset, body.height + 1});
        painter.fill({inset, body.y - 1, outer.width - 2 * inset, 1}, 0xffffffff);
        const auto paint = [&](std::size_t i) {
            auto* tab = tabs[i];
            const auto& caption = tabCaption(i);
            paintPropertyTab(painter, tabFrames[i], {caption,
                classicDialogCaptionHeight(caption, 12, propertyTabJapaneseHeight), 6, i == selectedTab(), true,
                tab->pressed == YES, tab.window.firstResponder == tab, false});
        };
        for (std::size_t i = 0; i < tabs.size(); ++i) if (i != selectedTab()) paint(i);
        paint(selectedTab());
    }

    void paintGroups(sequence::Painter& painter) const {
        paintPropertyFrame(painter, labels.patternGroup ? Region{8, 5, body.width - 16, 73} : Region{4, 6, 364, 73}, labels.group);
        if (groupChoice) {
            const auto& caption = labels.patternGroup ? labels.patternGroup->caption : labels.signpost->groupCaption;
            const auto& hint = labels.patternGroup ? labels.patternGroup->hint : labels.signpost->groupHint;
            painter.text(groupCaptionBounds(), caption, sequence::Font::caption, 11, 0xff000000);
            painter.paragraph(groupHintBounds(), hint, sequence::Font::caption, 11, 0xff000000);
            paintChoice(painter, groupChoice, groupChoiceBounds(), state.groupCaption);
            return;
        }
        for (std::size_t i = 0; i < groups.size(); ++i) {
            auto* check = groups[i];
            paintPropertyCheck(painter, groupFrame(i), std::to_string(i + 1), 11, check.enabled,
                check.state == NSControlStateValueOn, check->pressed == YES, check.window.firstResponder == check);
        }
    }

    void paintChoice(sequence::Painter& painter, ProducerClassicDialogChoice* choice, Region bounds, std::string caption) const {
        paintClassicCombo(painter, bounds, {.caption = std::move(caption), .textHeight = 11, .enabled = choice.enabled == YES,
            .pressed = choice->pressed == YES, .focused = root.window.firstResponder == choice,
            .popupOpen = page == (choice == groupChoice ? groupsPage : auditionPage) && popup.visible()});
    }

    void paintFlags(sequence::Painter& painter) const {
        const auto parameterTrack = parameter();
        if (pattern()) {
            paintPropertyFrame(painter, {6, 0, 137, 83}, labels.playback);
            paintPropertyFrame(painter, {147, 0, body.width - 151, 83}, labels.control);
            paintPropertyFrame(painter, {6, 86, 137, 50}, labels.compose);
            paintPropertyFrame(painter, {147, 86, body.width - 151, 63}, {});
        } else {
            paintPropertyFrame(painter, {2, 1, 136, 85}, labels.playback);
            paintPropertyFrame(painter, parameterTrack ? Region{143, 1, 226, 85} : Region{142, 1, 225, 85}, labels.control);
            paintPropertyFrame(painter, {2, 88, 136, 50}, labels.compose);
        }
        if (!pattern() && parameterTrack) {
            constexpr Region frame{143, 94, 222, 54};
            constexpr float gapStart = 147;
            const auto& caption = labels.flags[transition];
            const auto captionWidth = painter.textWidth(caption, sequence::Font::caption, classicDialogCaptionHeight(caption, 11, 9));
            const auto gapEnd = std::min(frame.right(), gapStart + std::ceil(captionWidth) + 18);
            constexpr std::uint32_t edge = 0xff9b9b9b;
            painter.fill({frame.x, frame.y, gapStart - frame.x, 1}, edge);
            painter.fill({gapEnd, frame.y, frame.right() - gapEnd, 1}, edge);
            painter.fill({frame.x, frame.y, 1, frame.height}, edge);
            painter.fill({frame.right() - 1, frame.y, 1, frame.height}, edge);
            painter.fill({frame.x, frame.bottom() - 1, frame.width, 1}, edge);
        } else if (!pattern()) paintPropertyFrame(painter, {142, 95, 225, 53}, {});
        for (std::size_t i = 0; i < flags.size(); ++i) {
            auto* check = flags[i];
            const auto& caption = labels.flags[i];
            paintPropertyCheck(painter, flagBounds(i, body.width), caption, classicDialogCaptionHeight(caption, 11, 9), check.enabled,
                check.state == NSControlStateValueOn, check->pressed == YES, check.window.firstResponder == check);
        }
        for (std::size_t i = 0; i < sources.size(); ++i) {
            const auto& caption = labels.transitionSources[i];
            paintPropertyRadioButton(painter, sourceBounds(i, body.width), caption, classicDialogCaptionHeight(caption, 11, 9),
                false, state.transitionSources[i], false, false);
        }
    }
};

NativeTimedTrackProperties::NativeTimedTrackProperties(Labels labels, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions),
        [this](Key key) { return commandKey && commandKey(key); })) {}
NativeTimedTrackProperties::~NativeTimedTrackProperties() = default;
void NativeTimedTrackProperties::update(State state) { impl_->update(std::move(state)); }
void NativeTimedTrackProperties::restorePage(std::size_t page) {
    if (page < impl_->pageCount()) impl_->selectPage(page, false);
}
void NativeTimedTrackProperties::focusTrackFlag() { impl_->focusTrackFlag(); }
bool NativeTimedTrackProperties::snapshotChoices(const char* path) const {
    return impl_->popup.visible() && impl_->popup.writePNG(path);
}
void* NativeTimedTrackProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativeTimedTrackProperties::detach() { impl_->detach(); }

}
