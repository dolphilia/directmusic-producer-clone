#include "NativeSegmentBoundaryProperties.h"

#include "../appearance/ClassicChoicePopup.h"
#include "../appearance/ClassicComboPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicVerticalScrollArea.h"
#include "../appearance/PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {
using Region = desktop::sequence::Rect;
constexpr float panelHeight = 110;
constexpr std::uint32_t pageColour = 0xfff0f0f0;
NSRect native(Region r) { return NSMakeRect(r.x, r.y, r.width, r.height); }
NSString* native(const std::string& title) { return [NSString stringWithUTF8String:title.c_str()]; }
}

@interface ProducerSegmentBoundaryView : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerSegmentBoundaryView
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

@interface ProducerSegmentBoundaryCheckBox : ProducerClassicDialogCheckBox
@end

@implementation ProducerSegmentBoundaryCheckBox
- (NSRect)accessibilityFrame {
    return [self.window convertRectToScreen:[self convertRect:self.bounds toView:nil]];
}
@end

@interface ProducerSegmentBoundaryRadio : ProducerClassicDialogRadio {
@public
    std::function<void()> focusSelection;
}
@end

@implementation ProducerSegmentBoundaryRadio
- (void)mouseDown:(NSEvent*)event {
    if (self.enabled && focusSelection) focusSelection();
    [super mouseDown:event];
}
@end

namespace desktop {

struct NativeSegmentBoundaryProperties::Impl {
    struct Choice {
        std::string title;
        Region frame{};
        float textHeight, textWidth;
        ProducerClassicDialogRadio* button;
    };
    struct Group {
        Field field;
        std::string title;
        bool framed, compact;
        std::vector<Choice> choices{};
        Region frame{};
        int selected = -1;
        bool enabled = false;
    };

    Labels labels;
    Actions actions;
    std::function<bool(Key)> command;
    State state;
    ProducerSegmentBoundaryView* root = [ProducerSegmentBoundaryView new];
    std::vector<ProducerClassicExactButton*> tabs;
    std::vector<Region> tabFrames;
    ProducerSegmentBoundaryCheckBox* marker = nil;
    ProducerSegmentBoundaryCheckBox* useDefault = nil;
    ProducerClassicDialogChoice* mode = nil;
    NSTextField* name = nil;
    NSTextField* notice = nil;
    NSTextField* markerFallback = nil;
    std::array<Group, 3> groups;
    Region bounds{}, body{}, performanceFrame{}, noticeFrame{}, nameFrame{}, markerFrame{}, fallbackFrame{}, defaultFrame{}, modeFrame{};
    ClassicVerticalScrollArea scroll{[this] { frame.invalidate(bounds); }, labels.scrollbar, {}, 0, 18};
    ClassicChoicePopup popup;
    id keyboard = nil;
    bool detaching = false;
    sequence::View frame{[this](auto& painter) { paintFrame(painter); }, {
        .unavailableMessage = "Performance Boundary unavailable",
        .failureVariable = labels.motif ? "PRODUCER_MOTIF_BOUNDARY_SURFACE_FAILURE" : "PRODUCER_BOUNDARY_SURFACE_FAILURE",
        .surfaceName = labels.motif ? "Motif Boundary properties" : "Segment Boundary", .stackBelowSubviews = true}};
    sequence::View content{[this](auto& painter) { paintContent(painter); }, {
        .surfaceName = "Segment Boundary body", .stackBelowSubviews = true}};

    Impl(Labels config, Actions handlers, std::function<bool(Key)> dispatch)
        : labels(std::move(config)), actions(std::move(handlers)), command(std::move(dispatch)),
          groups{{{Field::alignment, labels.align, true, true}, {Field::cutOff, {}, false, false},
                  {Field::timing, labels.timing, true, false}}} {
        tabFrames.resize(labels.tabs.size());
        for (std::size_t i = 0; i < labels.tabs.size(); ++i)
            tabs.push_back(addButton([ProducerClassicExactButton new], root, labels.tabs[i].title,
                [this, i] { openTab(i, false); }));
        tabs[labels.boundaryTab].state = NSControlStateValueOn;
        [tabs[labels.boundaryTab] setAccessibilitySelected:YES];

        auto* parent = static_cast<NSView*>(scroll.documentView());
        name = addClassicDialogLabel(parent, {}, "");
        notice = addClassicDialogLabel(parent, {}, "");
        if (labels.motif) markerFallback = addClassicDialogLabel(parent, {}, labels.markerFallback.c_str());
        marker = addButton([ProducerSegmentBoundaryCheckBox new], parent, labels.marker, [this] {
            focus(marker, markerFrame);
            edit(Field::marker, !state.marker);
        });
        useDefault = addButton([ProducerSegmentBoundaryCheckBox new], parent, labels.useDefault, [this] {
            if (labels.motif) edit(Field::useDefault, !state.useDefault);
        });
        useDefault.enabled = labels.motif;
        mode = addButton([ProducerClassicDialogChoice new], parent, labels.modeTitle, [this] { showModes(false); });
        mode->openOnMouseDown = [this] { showModes(true); };
        mode->selectedCaption = [this] { return state.modeCaption; };
        addChoices(groups[0], labels.alignOptions, parent);
        addChoices(groups[1], labels.cutOffOptions, parent);
        addChoices(groups[2], labels.timingOptions, parent);
        root->layout = [this] { layout(); };
    }

    ~Impl() {
        detach();
        root->layout = {};
        [root release];
    }

    template <typename Button>
    Button* addButton(Button* button, NSView* parent, const std::string& title, std::function<void()> activate) {
        button.title = native(title);
        button.buttonType = NSButtonTypeMomentaryPushIn;
        button.focusRingType = NSFocusRingTypeNone;
        button.target = button;
        button.action = @selector(invoke:);
        button->activate = std::move(activate);
        button->redraw = [this] { redraw(); };
        [parent addSubview:button];
        [button release];
        return button;
    }

    template <std::size_t Count>
    void addChoices(Group& group, const std::array<std::string, Count>& labels, NSView* parent) {
        for (std::size_t i = 0; i < labels.size(); ++i) {
            const auto& title = labels[i];
            const auto height = classicDialogCaptionHeight(title, 11, 13);
            const auto width = std::ceil(sequence::measureText(title, sequence::Font::caption, height));
            auto* button = addButton([ProducerSegmentBoundaryRadio new], parent, title, [this, &group, i] {
                select(group, static_cast<int>(i));
            });
            button->preservesMouseFocus = YES;
            button->focusSelection = [this, &group] {
                focus(group.choices[std::max(0, group.selected)].button, group.frame);
            };
            group.choices.push_back({title, {}, height, width, button});
        }
    }

    void edit(Field field, int value) {
        if (!detaching && root.window.isVisible && actions.edit) actions.edit(field, value);
    }

    void select(Group& group, int index) {
        if (!group.enabled) return;
        if (group.selected != index) edit(group.field, index);
        if (group.selected == index) focus(group.choices[index].button, group.frame);
    }

    void update(State next, bool reset) {
        if (popup.visible() && (reset || !next.modeEnabled || state.mode != next.mode)) closeModes();
        state = std::move(next);
        name.stringValue = native(state.name);
        notice.stringValue = native(state.notice);
        notice.hidden = state.notice.empty();
        marker.state = state.marker ? NSControlStateValueOn : NSControlStateValueOff;
        marker.enabled = state.markerEnabled;
        if (markerFallback) markerFallback.hidden = !state.marker;
        useDefault.state = state.useDefault ? NSControlStateValueOn : NSControlStateValueOff;
        mode.enabled = state.modeEnabled;
        updateGroup(groups[0], state.alignment, state.alignmentEnabled);
        updateGroup(groups[1], state.cutOff, labels.motif || state.cutOff >= 0);
        updateGroup(groups[2], state.timing, true);
        if (reset) scroll.scrollTo(0);
        layout();
    }

    void updateGroup(Group& group, int selected, bool enabled) {
        const auto responder = root.window.firstResponder;
        const bool hadFocus = std::ranges::any_of(group.choices, [responder](const Choice& choice) { return choice.button == responder; });
        group.selected = selected;
        group.enabled = enabled;
        for (std::size_t i = 0; i < group.choices.size(); ++i) {
            auto* button = group.choices[i].button;
            const bool checked = static_cast<int>(i) == selected;
            button.state = checked ? NSControlStateValueOn : NSControlStateValueOff;
            button.enabled = enabled;
            [button setAccessibilitySelected:checked];
        }
        if (hadFocus && enabled) focus(group.choices[std::max(0, selected)].button, group.frame);
    }

    void openTab(std::size_t tab, bool keepTabFocus) {
        if (tab == labels.boundaryTab) focusFirst();
        else if (actions.openTab) actions.openTab(tab, keepTabFocus);
    }

    void focus(NSView* view, Region reveal) {
        const auto offset = scroll.offset();
        const auto height = scroll.viewport().height;
        if (reveal.y < offset) scroll.scrollTo(reveal.y);
        else if (reveal.bottom() > offset + height) scroll.scrollTo(std::min<double>(reveal.y, reveal.bottom() - height));
        [root.window makeFirstResponder:view];
    }

    void focusFirst() {
        if (state.markerEnabled) focus(marker, performanceFrame);
        else if (useDefault.enabled) focus(useDefault, performanceFrame);
        else if (state.modeEnabled) focus(mode, performanceFrame);
        else [root.window makeFirstResponder:tabs[labels.boundaryTab]];
    }

    void showModes(bool mouseDown) {
        if (detaching || popup.visible() || !state.modeEnabled) return;
        focus(mode, performanceFrame);
        std::vector<ClassicPopupItem> items;
        int width = static_cast<int>(modeFrame.width);
        for (std::size_t i = 0; i < labels.modes.size(); ++i) {
            const auto& title = labels.modes[i];
            const auto textHeight = classicDialogCaptionHeight(title, 11, 10.6f);
            width = std::max(width, static_cast<int>(std::ceil(sequence::measureText(title, sequence::Font::caption, textHeight))) + 4);
            items.push_back({static_cast<int>(i + 1), title, textHeight, true});
        }
        if (popup.open(scroll.documentView(), {.anchor = modeFrame, .rowHeight = 11, .minimumWidth = width,
            .selectedId = state.mode + 1, .selectionColour = 0xff0066b8,
            .failureVariable = "PRODUCER_COMBO_POPUP_SURFACE_FAILURE", .accessibilityLabel = labels.modeTitle,
            .openedOnMouseDown = mouseDown}, std::move(items), [this](int item) {
                [mode setChoiceExpanded:NO];
                if (!detaching) {
                    if (item > 0 && state.mode != item - 1) edit(Field::mode, item - 1);
                    if (root.window.isVisible && mode.enabled) focus(mode, performanceFrame);
                    redraw();
                }
            })) [mode setChoiceExpanded:YES];
        redraw();
    }

    void closeModes() {
        popup.close();
        [mode setChoiceExpanded:NO];
    }

    float layoutGroup(Group& group, float x, float y, float width, float frameHeight = 0) {
        const auto choiceWidth = std::max(0.0f, width - (group.framed ? 24 : 2));
        const auto start = group.compact ? 38 : group.framed ? 11 : 0;
        auto top = y + start;
        for (auto& choice : group.choices) {
            const auto height = choice.textWidth <= choiceWidth - 19 ? (group.compact ? 13 : 16) : 28;
            choice.frame = {x + (group.framed ? 20 : 0), top, choiceWidth, static_cast<float>(height)};
            choice.button.frame = native(choice.frame);
            top += height;
        }
        const auto height = top - y + (group.framed ? 3 : 2);
        group.frame = {x, y, width, frameHeight ? frameHeight : height};
        return height;
    }

    void layout() {
        if (!root.window) return;
        bounds = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        float total = 0;
        for (const auto& tab : labels.tabs) total += tab.width;
        const auto scale = total > 0 ? std::min(1.0f, (bounds.width - 14) / total) : 1.0f;
        float x = 7;
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto width = std::round(labels.tabs[i].width * scale);
            tabFrames[i] = {x, 9, width, 23};
            tabs[i].frame = native(tabFrames[i]);
            x += width;
        }
        const float inset = labels.motif ? 7 : 11;
        const float bottom = labels.motif ? 5 : inset;
        const Region area{inset, 32, bounds.width - 2 * inset, std::max(1.0f, bounds.height - 32 - bottom)};
        const auto height = labels.motif ? layoutMotifBody(area.width) : layoutSegmentBody(area.width);
        name.frame = native(nameFrame);
        notice.frame = native(noticeFrame);
        marker.frame = native(markerFrame);
        if (markerFallback) markerFallback.frame = native(fallbackFrame);
        useDefault.frame = native(defaultFrame);
        mode.frame = native(modeFrame);
        scroll.setFrame(area, height);
        body = {0, 0, scroll.viewport().width, height};
        frame.attach(root, bounds);
        content.attach(scroll.documentView(), body);
        redraw();
    }

    float layoutSegmentBody(float areaWidth) {
        const auto width = std::max(80.0f, areaWidth - 18);
        const auto top = state.notice.empty() ? 0.0f : 52.0f;
        const auto left = std::min(191.0f, std::floor(width / 2) + 16);
        const auto right = std::max(8.0f, std::min(std::floor(width / 2) + 22, width - 136));
        performanceFrame = {1, top, width, panelHeight};
        noticeFrame = {5, 2, width - 4, 46};
        nameFrame = {2, top, width - 1, 16};
        markerFrame = {10, top + 32, left - 15, 18};
        defaultFrame = {10, top + 64, left - 15, 18};
        modeFrame = {14, top + 86, left - 25, 16};
        layoutGroup(groups[0], left + 8, top + 14, width - left - 7, panelHeight - 14);
        const auto cutOffHeight = layoutGroup(groups[1], 1, top + panelHeight, right - 7);
        const auto timingHeight = layoutGroup(groups[2], right, top + panelHeight, width - right);
        return top + panelHeight + std::max(cutOffHeight, timingHeight) + 4;
    }

    float layoutMotifBody(float width) {
        constexpr float right = 203;
        performanceFrame = {6, 15, 191, 96};
        nameFrame = {6, 2, width - 12, 14};
        markerFrame = {14, 31, 182, 20};
        fallbackFrame = {22, 51, 164, 14};
        defaultFrame = {14, 63, 182, 20};
        modeFrame = {18, 85, 167, 18};
        layoutGroup(groups[0], right, 15, width - right - 7, 96);
        const auto cutOffHeight = layoutGroup(groups[1], 5, 108, right - 9);
        const auto timingHeight = layoutGroup(groups[2], right, 110, width - right - 7);
        return std::max(160.0f, std::max(108 + cutOffHeight, 110 + timingHeight));
    }

    bool handleKey(NSEvent* event) {
        if (event.window != root.window || popup.visible() || event.charactersIgnoringModifiers.length != 1) return false;
        const auto key = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto flags = event.modifierFlags;
        const bool shift = flags & NSEventModifierFlagShift, control = flags & NSEventModifierFlagControl;
        const bool option = flags & NSEventModifierFlagOption, shortcut = flags & NSEventModifierFlagCommand;
        const auto responder = root.window.firstResponder;
        if (responder == mode && state.modeEnabled && !(shift || control || shortcut)) {
            if ((!option && (key == '\r' || key == NSEnterCharacter || key == ' ' || key == NSF4FunctionKey))
                || (option && key == NSDownArrowFunctionKey)) {
                showModes(false);
                return true;
            }
            if (!option) {
                const bool previous = key == NSLeftArrowFunctionKey || key == NSUpArrowFunctionKey;
                const bool next = key == NSRightArrowFunctionKey || key == NSDownArrowFunctionKey;
                if (previous || next) {
                    const auto choice = state.mode + (previous ? -1 : 1);
                    if (choice >= 0 && static_cast<std::size_t>(choice) < labels.modes.size()) edit(Field::mode, choice);
                    return true;
                }
            }
        }
        if (!(control || option || shortcut)) {
            const bool backward = key == NSLeftArrowFunctionKey || key == NSUpArrowFunctionKey;
            const bool forward = key == NSRightArrowFunctionKey || key == NSDownArrowFunctionKey;
            if (!shift && (backward || forward)) {
                const auto step = backward ? -1 : 1;
                if (responder == tabs[labels.boundaryTab] && (key == NSLeftArrowFunctionKey || key == NSRightArrowFunctionKey)) {
                    const auto next = static_cast<int>(labels.boundaryTab) + step;
                    if (next >= 0 && static_cast<std::size_t>(next) < tabs.size()) openTab(static_cast<std::size_t>(next), true);
                    return true;
                }
                for (auto& group : groups) {
                    const auto found = std::ranges::find(group.choices, responder, &Choice::button);
                    if (found == group.choices.end() || !group.enabled) continue;
                    const auto count = static_cast<int>(group.choices.size());
                    select(group, (static_cast<int>(found - group.choices.begin()) + step + count) % count);
                    return true;
                }
            }
            if (key == '\t' || key == NSBackTabCharacter) {
                struct Stop { NSView* view; Region frame; };
                std::vector<Stop> stops{{tabs[labels.boundaryTab], {}}};
                if (marker.enabled) stops.push_back({marker, performanceFrame});
                if (useDefault.enabled) stops.push_back({useDefault, performanceFrame});
                if (mode.enabled) stops.push_back({mode, performanceFrame});
                auto current = std::ranges::find(stops, responder, &Stop::view) - stops.begin();
                for (const auto& group : groups) {
                    if (!group.enabled) continue;
                    if (std::ranges::find(group.choices, responder, &Choice::button) != group.choices.end()) current = stops.size();
                    stops.push_back({group.choices[std::max(0, group.selected)].button, group.frame});
                }
                const auto count = static_cast<int>(stops.size());
                const auto step = shift || key == NSBackTabCharacter ? -1 : 1;
                const auto& next = stops[(current + step + count) % count];
                if (next.frame.empty()) [root.window makeFirstResponder:next.view];
                else focus(next.view, next.frame);
                return true;
            }
        }
        return command && (shortcut || key == NSF1FunctionKey || key == NSF11FunctionKey || key == 0x1b)
            && command({key, shift, control, option, shortcut});
    }

    void* attach(NSView* host) {
        if (root.superview != host) {
            root.frame = host.bounds;
            root.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
            [host addSubview:root];
            scroll.attach(root);
        }
        if (!keyboard) keyboard = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return handleKey(event) ? nil : event; }];
        layout();
        return tabs[labels.boundaryTab];
    }

    void detach() {
        detaching = true;
        closeModes();
        if (keyboard) [NSEvent removeMonitor:std::exchange(keyboard, nil)];
        scroll.stopTracking();
        content.detach();
        frame.detach();
        [root removeFromSuperview];
        detaching = false;
    }

    void redraw() { frame.invalidate(bounds); content.invalidate(body); }

    void paintFrame(sequence::Painter& painter) const {
        paintPropertyPage(painter, {7, 32, bounds.width - 14, bounds.height - 36});
        painter.fill({7, 31, bounds.width - 14, 1}, 0xffffffff);
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto& title = labels.tabs[i].title;
            paintPropertyTab(painter, tabFrames[i], {title, classicDialogCaptionHeight(title, 12, propertyTabJapaneseHeight),
                labels.motif ? 7.0f : 6.0f, i == labels.boundaryTab, true, tabs[i]->pressed == YES,
                root.window.firstResponder == tabs[i], false});
        }
        scroll.paintBar(painter);
    }

    void paintContent(sequence::Painter& painter) const {
        using sequence::Font;
        const auto responder = root.window.firstResponder;
        const auto captionHeight = [](const auto& title) { return classicDialogCaptionHeight(title, 11, 13); };
        const auto& align = groups[0].frame;
        painter.text(nameFrame, state.name, Font::caption, captionHeight(state.name), 0xff000000);
        if (labels.motif) painter.outline(nameFrame, 0xffa0a0a0);
        if (!state.notice.empty())
            painter.paragraph({noticeFrame.x + 5, noticeFrame.y + 1, noticeFrame.width - 10, noticeFrame.height - 2},
                state.notice, Font::caption, classicDialogCaptionHeight(state.notice, 12, 11), 0xff000000);
        const Region performance = labels.motif ? performanceFrame
            : Region{performanceFrame.x, align.y, align.x - performanceFrame.x - 7, align.height};
        paintBoundaryFrame(painter, performance, labels.performance, captionHeight(labels.performance), pageColour);
        paintPropertyCheck(painter, markerFrame, labels.marker, classicDialogCaptionHeight(labels.marker, 11, 10.5f),
            state.markerEnabled, state.marker, marker->pressed, responder == marker);
        paintPropertyCheck(painter, defaultFrame, labels.useDefault, classicDialogCaptionHeight(labels.useDefault, 11, 10.5f),
            useDefault.enabled, state.useDefault, useDefault->pressed == YES, responder == useDefault);
        if (markerFallback && state.marker)
            painter.text(fallbackFrame, labels.markerFallback, Font::caption, 11, 0xff000000);
        paintClassicCombo(painter, modeFrame, {.caption = state.modeCaption,
            .textHeight = classicDialogCaptionHeight(state.modeCaption, 11, 10.6f),
            .background = state.modeEnabled ? 0xffffffffu : 0xfff0f0f0u,
            .arrowInk = state.modeEnabled ? 0xff000000u : 0xff808080u, .enabled = state.modeEnabled,
            .pressed = mode->pressed == YES, .focused = responder == mode, .popupOpen = popup.visible()});
        for (const auto& group : groups) {
            const auto area = group.frame;
            if (group.framed) paintBoundaryFrame(painter, area, group.title, captionHeight(group.title), pageColour);
            if (group.compact)
                painter.paragraph({area.x + 10, area.y + 14, area.width - 20, 23}, state.alignmentExplanation,
                    Font::caption, 11, group.enabled ? 0xff000000 : 0xff808080);
            for (std::size_t i = 0; i < group.choices.size(); ++i) {
                const auto& choice = group.choices[i];
                paintPropertyRadio(painter, choice.frame, choice.title, choice.textHeight, choice.textWidth,
                    group.enabled, static_cast<int>(i) == group.selected, choice.button->pressed == YES, responder == choice.button);
            }
        }
    }
};

NativeSegmentBoundaryProperties::NativeSegmentBoundaryProperties(Labels labels, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions),
        [this](Key key) { return commandKey && commandKey(key); })) {}
NativeSegmentBoundaryProperties::~NativeSegmentBoundaryProperties() = default;
void NativeSegmentBoundaryProperties::update(State state, bool reset) { impl_->update(std::move(state), reset); }
void NativeSegmentBoundaryProperties::focusFirst() { impl_->focusFirst(); }
bool NativeSegmentBoundaryProperties::snapshotChoices(const char* path) const { return impl_->popup.writePNG(path); }
void* NativeSegmentBoundaryProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativeSegmentBoundaryProperties::detach() { impl_->detach(); }

}
