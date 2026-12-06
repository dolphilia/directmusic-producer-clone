#include "NativePropertyRows.h"

#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicChoicePopup.h"
#include "../appearance/ClassicComboPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/ClassicVerticalScrollArea.h"
#include "../appearance/PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {
using Region = desktop::sequence::Rect;
NSRect native(Region r) { return NSMakeRect(r.x, r.y, r.width, r.height); }
NSString* native(const std::string& title) { return [NSString stringWithUTF8String:title.c_str()]; }
constexpr std::array<Region, 4> sequencePartLabels{{{12, 20, 50, 16}, {12, 45, 50, 16},
    {16, 88, 111, 16}, {16, 108, 111, 16}}};
constexpr Region sequencePartGroup{8, 73, 191, 58}, sequencePartButton{134, 92, 50, 21};
}

@interface ProducerPropertyRowsView : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerPropertyRowsView
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

namespace desktop {

struct NativePropertyRows::Impl {
    struct Controls {
        NSTextField* label = nil;
        NSTextField* readout = nil;
        ProducerClassicDialogChoice* choice = nil;
        std::unique_ptr<ClassicTextInput> text;
        Region labelFrame{}, inputFrame{};
    };

    Labels labels;
    Actions actions;
    std::function<bool(Key)> command;
    UpperSection* upperSection;
    State state;
    ProducerPropertyRowsView* root = [ProducerPropertyRowsView new];
    NSTextField* notice = nil;
    std::vector<ProducerClassicExactButton*> tabs;
    std::vector<Region> tabFrames;
    std::vector<Controls> rows;
    std::array<NSTextField*, sequencePartLabels.size()> partLabels{};
    std::array<std::unique_ptr<ClassicTextInput>, 2> partFields;
    ProducerClassicExactButton* changeExtraBars = nil;
    ProducerClassicExactButton* openFiles = nil;
    Region bounds{}, body{}, noticeFrame{}, fieldGroupFrame{}, filesFrame{};
    ClassicVerticalScrollArea scroll{[this] {
        frame.invalidate(bounds);
        updateUpperSectionLabels();
    }, labels.scrollbar, {}, 0, 18};
    ClassicChoicePopup popup;
    std::optional<std::size_t> openRow;
    id keyboard = nil;
    bool updating = false;
    sequence::View frame{[this](auto& painter) { paintFrame(painter); }, {
        .unavailableMessage = "Properties unavailable", .failureVariable = "PRODUCER_PROPERTY_ROWS_SURFACE_FAILURE",
        .surfaceName = "Property rows", .stackBelowSubviews = true}};
    sequence::View content{[this](auto& painter) { paintContent(painter); }, {
        .surfaceName = "Property rows body", .stackBelowSubviews = true}};
    sequence::View trackGroupContent{[this](auto& painter) { paintContent(painter); }, {
        .unavailableMessage = "Track Group Assignment unavailable", .failureVariable = "PRODUCER_TRACK_GROUP_FORM_SURFACE_FAILURE",
        .surfaceName = "Track group form", .stackBelowSubviews = true}};
    sequence::View objectContent{[this](auto& painter) { paintParameterObject(painter); }, {
        .unavailableMessage = "Parameter Object unavailable", .failureVariable = "PRODUCER_PARAMETER_OBJECT_PROPERTIES_SURFACE_FAILURE",
        .surfaceName = "Parameter Object properties", .stackBelowSubviews = true}};
    sequence::View sequencePartContent{[this](auto& painter) { paintSequencePart(painter); }, {
        .unavailableMessage = "Sequence Part properties unavailable", .failureVariable = "PRODUCER_SEQUENCE_PART_SURFACE_FAILURE",
        .surfaceName = "Sequence Part properties", .stackBelowSubviews = true}};

    Impl(Labels config, Actions handlers, std::function<bool(Key)> dispatch, UpperSection* upper)
        : labels(std::move(config)), actions(std::move(handlers)), command(std::move(dispatch)), upperSection(upper) {
        if (upperSection) scroll.setAccessibleArrows(20);
        tabFrames.resize(labels.tabs.size());
        for (std::size_t i = 0; i < labels.tabs.size(); ++i)
            tabs.push_back(button([ProducerClassicExactButton new], root, labels.tabs[i].title, [this, i] { openTab(i, false); }));
        if (auto* selected = selectedTab()) {
            selected.state = NSControlStateValueOn;
            [selected setAccessibilitySelected:YES];
        }
        auto* parent = static_cast<NSView*>(scroll.documentView());
        notice = addClassicDialogLabel(parent, {}, "");
        if (const auto& part = labels.sequencePart) {
            for (std::size_t i = 0; i < partLabels.size(); ++i)
                partLabels[i] = addClassicDialogLabel(parent, {}, i < part->captions.size() ? part->captions[i].c_str() : "");
            const auto readout = ClassicTextInput::Style{.size = 11, .textInset = {3, 0}, .editingInset = {2, 0},
                .editable = false, .border = ClassicTextInput::Border::inset};
            for (std::size_t i = 0; i < partFields.size(); ++i)
                partFields[i] = std::make_unique<ClassicTextInput>(part->fields[i], "", ClassicTextInput::Actions{}, readout);
            changeExtraBars = button([ProducerClassicExactButton new], parent, part->changeTitle, [this] {
                if (!updating && state.sequencePart && actions.openExtraBars) actions.openExtraBars(root);
            });
        }
        if (!labels.filesAction.empty()) {
            openFiles = button([ProducerClassicExactButton new], parent, labels.filesAction, [this] {
                if (!updating && actions.openFiles) actions.openFiles();
            });
        }
        root->layout = [this] { layout(); };
    }

    ~Impl() {
        detach();
        clearRows();
        root->layout = {};
        [root release];
    }

    ProducerClassicExactButton* selectedTab() const {
        return labels.selectedTab < tabs.size() ? tabs[labels.selectedTab] : nil;
    }

    template <typename Button>
    Button* button(Button* control, NSView* parent, const std::string& title, std::function<void()> activate) {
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

    void clearRows() {
        for (auto& row : rows) {
            if (row.text) row.text->detach(false);
            [row.choice removeFromSuperview];
            [row.readout removeFromSuperview];
            [row.label removeFromSuperview];
        }
        rows.clear();
    }

    void buildRows() {
        auto* parent = static_cast<NSView*>(scroll.documentView());
        rows.reserve(state.rows.size());
        for (std::size_t i = 0; i < state.rows.size(); ++i) {
            const auto& values = state.rows[i];
            Controls row;
            const auto& caption = state.singleTrackGroup ? state.singleTrackGroup->caption
                : labels.referenceCaption.empty() ? values.title : labels.referenceCaption;
            row.label = addClassicDialogLabel(parent, {}, caption.c_str());
            if (state.parameterObjectReadouts) {
                row.readout = addClassicDialogLabel(parent, {}, values.value.c_str());
            } else if (values.choices.empty() && labels.referenceCaption.empty()) {
                const auto style = values.compactText
                    ? ClassicTextInput::Style{.size = 10.5f, .textInset = {4, 1}, .editingInset = {3, 0}, .editable = values.enabled}
                    : ClassicTextInput::Style{.size = 12, .textInset = {2, 0}, .editingInset = {1, 0}, .editable = values.enabled};
                ClassicTextInput::Actions handlers{
                    .submit = [this, i](const auto& value) { edit(i, value); },
                    .tab = [this, i](bool backwards) { focusFrom(static_cast<int>(i), backwards); }};
                if (values.compactText || state.restoreDraftOnEscape) handlers.cancel = [this, i](bool restore) {
                    if (restore) rows[i].text->setText(state.rows[i].value);
                };
                row.text = std::make_unique<ClassicTextInput>(values.title, values.value, std::move(handlers), style);
            } else {
                row.choice = button([ProducerClassicDialogChoice new], parent, values.title, [this, i] { openChoice(i, false); });
                row.choice->openOnMouseDown = [this, i] { openChoice(i, true); };
                row.choice->selectedCaption = [this, i] { return choiceCaption(i); };
            }
            rows.push_back(std::move(row));
        }
    }

    static bool sameControls(const Row& left, const Row& right) {
        return left.key == right.key && left.title == right.title && left.choices.empty() == right.choices.empty()
            && left.compactText == right.compactText;
    }

    void update(State next, bool reset) {
        reset |= state.track != next.track;
        const bool rebuild = reset || state.singleTrackGroup != next.singleTrackGroup
            || state.parameterObjectReadouts != next.parameterObjectReadouts
            || state.restoreDraftOnEscape != next.restoreDraftOnEscape
            || !std::ranges::equal(state.rows, next.rows, sameControls);
        updating = true;
        if (openRow && (rebuild || state.rows[*openRow].choices != next.rows[*openRow].choices
            || state.rows[*openRow].value != next.rows[*openRow].value || !next.rows[*openRow].enabled)) closeChoice();
        const auto previous = std::exchange(state, std::move(next));
        if (rebuild) {
            clearRows();
            buildRows();
        }
        for (std::size_t i = 0; i < rows.size(); ++i) {
            const auto& values = state.rows[i];
            if (auto* readout = rows[i].readout) readout.stringValue = native(values.value);
            else if (auto& text = rows[i].text) {
                text->setEditable(values.enabled);
                if (rebuild || values.value != previous.rows[i].value || !text->focused()) text->setText(values.value);
            } else rows[i].choice.enabled = values.enabled;
        }
        notice.stringValue = native(state.notice);
        notice.hidden = state.notice.empty();
        if (const auto& part = state.sequencePart) {
            partFields[0]->setText(part->name);
            partFields[1]->setText(part->channel);
            partLabels[2].stringValue = native(part->pickup);
            partLabels[3].stringValue = native(part->extension);
        }
        if (reset) scroll.scrollTo(0);
        updating = false;
        layout();
    }

    void openTab(std::size_t index, bool keepTabFocus) {
        if (index == labels.selectedTab) {
            if (state.singleTrackGroup && !state.singleTrackGroup->parameter)
                [root.window makeFirstResponder:tabs[index]];
            else focusFrom(-1, false);
        }
        else if (const auto open = actions.openTab) open(index, keepTabFocus);
    }

    void edit(std::size_t index, const std::string& value) {
        if (updating || index >= state.rows.size() || !root.window.isVisible || !actions.edit) return;
        const auto& row = state.rows[index];
        if (!row.enabled || value == row.value) return;
        const auto field = row.key;
        actions.edit(field, value);
        if (root.superview && index < rows.size() && rows[index].text && state.rows[index].key == field)
            rows[index].text->setText(state.rows[index].value);
    }

    int selectedChoice(std::size_t index) const {
        const auto& row = state.rows[index];
        const auto selected = std::ranges::find(row.choices, row.value, &Choice::value);
        return selected == row.choices.end() ? -1 : static_cast<int>(selected - row.choices.begin());
    }

    std::string choiceCaption(std::size_t index) const {
        const auto selected = selectedChoice(index);
        const auto& row = state.rows[index];
        return selected < 0 ? row.unlistedChoiceCaption.value_or(row.value)
                            : row.choices[static_cast<std::size_t>(selected)].caption;
    }

    void closeChoice() {
        popup.close();
        if (const auto expanded = std::exchange(openRow, std::nullopt))
            [rows[*expanded].choice setChoiceExpanded:NO];
    }

    void openChoice(std::size_t index, bool mouseDown) {
        if (updating || openRow || !state.rows[index].enabled) return;
        const auto& values = state.rows[index];
        const auto& row = rows[index];
        const auto selected = selectedChoice(index);
        const bool reference = !labels.referenceCaption.empty();
        std::vector<ClassicPopupItem> items;
        auto width = static_cast<int>(row.inputFrame.width);
        for (std::size_t i = 0; i < values.choices.size(); ++i) {
            const auto& caption = values.choices[i].caption;
            const auto height = classicDialogCaptionHeight(caption, 11, 10.6f);
            if (!reference)
                width = std::max(width, static_cast<int>(std::ceil(sequence::measureText(caption, sequence::Font::caption, height))) + 4);
            items.push_back({static_cast<int>(i + 1), caption, height, true});
        }
        focus(index);
        const auto& group = state.singleTrackGroup;
        if (popup.open(scroll.documentView(), {.anchor = row.inputFrame, .rowHeight = group || reference ? 11 : 22, .minimumWidth = width,
            .selectedId = selected + 1, .selectionColour = 0xff0066b8, .failureVariable = "PRODUCER_COMBO_POPUP_SURFACE_FAILURE",
            .style = group || reference ? ClassicPopupStyle::list : ClassicPopupStyle::combo,
            .maximumVisibleRows = group ? 8 : reference ? 5 : 0,
            .embedWhenFits = group && group->parameter, .commitOnSelectionChange = group && group->commitOnSelectionChange,
            .emptyListHeight = reference ? 79 : 0, .keepSelectionOnEscape = reference,
            .accessibilityLabel = values.title, .openedOnMouseDown = mouseDown}, std::move(items), [this, index](int item) {
                openRow.reset();
                [rows[index].choice setChoiceExpanded:NO];
                if (!updating && item > 0 && static_cast<std::size_t>(item) <= state.rows[index].choices.size()) {
                    const auto value = state.rows[index].choices[static_cast<std::size_t>(item - 1)].value;
                    edit(index, value);
                }
                if (!updating && root.window.isVisible && index < state.rows.size() && rows[index].choice) focus(index);
                redraw();
            })) {
            openRow = index;
            [row.choice setChoiceExpanded:YES];
            redraw();
        }
    }

    bool focus(std::size_t index) {
        auto& row = rows[index];
        if (!state.rows[index].enabled || row.readout) return false;
        const auto offset = scroll.offset(), bottom = offset + scroll.viewport().height;
        if (row.labelFrame.y < offset) scroll.scrollTo(row.labelFrame.y);
        else if (row.inputFrame.bottom() > bottom) scroll.scrollTo(row.inputFrame.bottom() - scroll.viewport().height);
        return row.text ? row.text->focus() : [root.window makeFirstResponder:row.choice] == YES;
    }

    bool focusUpper(bool backwards) {
        if (!upperSection) return false;
        scroll.scrollTo(0);
        return upperSection->focusFirstOrLast(backwards);
    }

    void focusAfterUpperSection(bool backwards) {
        if (!backwards) {
            focusFrom(-1, false, false);
            return;
        }
        [root.window makeFirstResponder:selectedTab()];
    }

    void focusFiles() {
        if (!openFiles || openFiles.hidden) return;
        scroll.scrollTo(std::max(0.0, filesFrame.bottom() - static_cast<double>(scroll.viewport().height)));
        [root.window makeFirstResponder:openFiles];
    }

    void focusFrom(int index, bool backwards, bool enterUpper = true) {
        if (state.sequencePart && index == -1 && !backwards) {
            [root.window makeFirstResponder:changeExtraBars];
            redraw();
            return;
        }
        if (enterUpper && index < 0 && !backwards && focusUpper(false)) return;
        if (openFiles && backwards && index > static_cast<int>(rows.size())) {
            focusFiles();
            return;
        }
        const auto step = backwards ? -1 : 1;
        for (auto i = index + step; i >= 0 && static_cast<std::size_t>(i) < rows.size(); i += step)
            if (focus(static_cast<std::size_t>(i))) return;
        if (openFiles && !backwards && index < static_cast<int>(rows.size())) {
            focusFiles();
            return;
        }
        if (enterUpper && backwards && focusUpper(true)) return;
        [root.window makeFirstResponder:selectedTab()];
    }

    void updateUpperSectionLabels() {
        if (!upperSection) return;
        const auto top = scroll.offset(), bottom = top + scroll.viewport().height;
        for (auto& row : rows) row.label.hidden = row.labelFrame.bottom() <= top || row.labelFrame.y >= bottom;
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

        const float inset = tabs.empty() ? 3 : labels.arrowNavigation ? 11 : 8;
        const float bodyTop = tabs.empty() ? 3 : 32;
        const float bottom = labels.bottomInset > 0 ? static_cast<float>(labels.bottomInset) : inset;
        const Region area{inset, bodyTop, bounds.width - 2 * inset, std::max(1.0f, bounds.height - bodyTop - bottom)};
        const auto width = std::max(80.0f, area.width - 18);
        const auto& group = state.singleTrackGroup;
        const auto top = static_cast<float>(state.firstRowY);
        const auto rowsEnd = top + 50 * static_cast<float>(rows.size());
        const auto height = labels.sequencePart ? 136.0f : state.parameterObjectReadouts ? area.height
            : group ? 80.0f : !labels.referenceCaption.empty() ? 46.0f : rowsEnd + (openFiles ? 28 : 0);
        noticeFrame = group ? Region{12, group->parameter ? 46.0f : 43.0f, area.width - 24, group->parameter ? 25.0f : 16.0f}
                            : Region{5, 2, area.width - 22, 46};
        fieldGroupFrame = {4, 7, area.width - 4, 72};
        notice.frame = NSInsetRect(native(noticeFrame), 1, 1);
        if (openFiles) {
            filesFrame = {4, rowsEnd - 4, std::min(170.0f, width - 8), 26};
            openFiles.frame = native(filesFrame);
        }
        scroll.setFrame(area, height);
        body = {0, 0, scroll.viewport().width, height};

        auto* parent = static_cast<NSView*>(scroll.documentView());
        frame.attach(root, bounds);
        auto* surface = labels.sequencePart ? &sequencePartContent
            : state.parameterObjectReadouts ? &objectContent : group ? &trackGroupContent : &content;
        for (auto* other : {&content, &trackGroupContent, &objectContent, &sequencePartContent})
            if (other != surface) other->detach();
        surface->attach(parent, body);
        if (upperSection) upperSection->attach(parent, {0, 0, width, top});
        if (labels.sequencePart) {
            const bool shown = state.sequencePart.has_value();
            for (std::size_t i = 0; i < partLabels.size(); ++i) {
                partLabels[i].frame = NSInsetRect(native(sequencePartLabels[i]), 1, 1);
                partLabels[i].hidden = !shown;
            }
            changeExtraBars.frame = native(sequencePartButton);
            changeExtraBars.hidden = !shown;
            if (shown) {
                partFields[0]->attach(parent, {62, 20, std::max(107.0f, width - 62), 16}, {}, ClassicTextInput::Host::peer);
                partFields[1]->attach(parent, {62, 45, 52, 16}, {}, ClassicTextInput::Host::peer);
            } else for (auto& field : partFields) field->detach(false);
        }
        for (std::size_t i = 0; i < rows.size(); ++i) {
            auto& row = rows[i];
            if (row.readout) {
                const auto y = 51 + 32 * static_cast<float>(i);
                row.labelFrame = {13, y, 60, 16};
                row.inputFrame = {73, y + 1, std::max(1.0f, area.width - 83), 17};
                row.label.frame = NSInsetRect(native(row.labelFrame), 1, 1);
                row.readout.frame = NSInsetRect(native(row.inputFrame), 1, 1);
                continue;
            }
            const auto y = top + 50 * static_cast<float>(i);
            row.labelFrame = group ? Region{12, 22, 70, 17} : Region{1, y, width, 18};
            row.inputFrame = group ? Region{group->parameter ? 94.0f : 83.0f, 23, 51, 17} : Region{4, y + 19, width - 6, 24};
            if (!labels.referenceCaption.empty()) {
                row.labelFrame = {36, 9, 65, 16};
                row.inputFrame = {106, 8, std::min(222.0f, std::max(1.0f, area.width - 109)), 18};
            }
            row.label.frame = NSInsetRect(native(row.labelFrame), 1, 1);
            if (row.text) row.text->attach(parent, row.inputFrame, {}, ClassicTextInput::Host::peer);
            else row.choice.frame = native(row.inputFrame);
        }
        updateUpperSectionLabels();
        redraw();
    }

    bool handleChoiceKey(NSEvent* event, std::size_t index, unichar key, bool option) {
        const bool shift = event.modifierFlags & NSEventModifierFlagShift;
        if (!shift && ((!option && (key == '\r' || key == NSEnterCharacter || key == ' ' || key == NSF4FunctionKey))
            || (option && key == NSDownArrowFunctionKey))) {
            openChoice(index, false);
            return true;
        }
        if (!option && (key == '\t' || key == NSBackTabCharacter)) {
            focusFrom(static_cast<int>(index), shift || key == NSBackTabCharacter);
            return true;
        }
        if (option || shift) return false;
        const bool previous = key == NSLeftArrowFunctionKey || key == NSUpArrowFunctionKey;
        const bool next = key == NSRightArrowFunctionKey || key == NSDownArrowFunctionKey;
        if (!previous && !next) return false;
        const auto selected = selectedChoice(index) + (previous ? -1 : 1);
        const auto& choices = state.rows[index].choices;
        if (selected >= 0 && static_cast<std::size_t>(selected) < choices.size()) {
            const auto value = choices[static_cast<std::size_t>(selected)].value;
            edit(index, value);
        }
        return true;
    }

    bool handleKey(NSEvent* event) {
        if (event.window != root.window || openRow || event.charactersIgnoringModifiers.length != 1) return false;
        const auto key = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto flags = event.modifierFlags;
        const bool shift = flags & NSEventModifierFlagShift, control = flags & NSEventModifierFlagControl;
        const bool option = flags & NSEventModifierFlagOption, shortcut = flags & NSEventModifierFlagCommand;
        const auto responder = root.window.firstResponder;
        if (!(control || shortcut)) {
            if (!option && upperSection && (key == '\t' || key == NSBackTabCharacter)
                && upperSection->advanceFocused(shift || key == NSBackTabCharacter)) return true;
            if (openFiles && responder == openFiles && !option && (key == '\t' || key == NSBackTabCharacter)) {
                focusFrom(static_cast<int>(rows.size()), shift || key == NSBackTabCharacter);
                return true;
            }
            if (state.sequencePart && responder == changeExtraBars && !option && (key == '\t' || key == NSBackTabCharacter)) {
                [root.window makeFirstResponder:selectedTab()];
                redraw();
                return true;
            }
            if (!option && selectedTab() && responder == selectedTab()) {
                if (!shift && labels.arrowNavigation && (key == NSLeftArrowFunctionKey || key == NSRightArrowFunctionKey)) {
                    const auto next = static_cast<int>(labels.selectedTab) + (key == NSLeftArrowFunctionKey ? -1 : 1);
                    if (next >= 0 && static_cast<std::size_t>(next) < tabs.size()) openTab(static_cast<std::size_t>(next), true);
                    return true;
                }
                if (key == '\t' || key == NSBackTabCharacter) {
                    const bool backwards = shift || key == NSBackTabCharacter;
                    focusFrom(backwards ? static_cast<int>(rows.size()) + (openFiles ? 1 : 0) : -1, backwards);
                    return true;
                }
            }
            for (std::size_t i = 0; i < rows.size(); ++i)
                if (rows[i].choice && rows[i].choice == responder && handleChoiceKey(event, i, key, option)) return true;
        }
        const bool editing = (upperSection && upperSection->editing())
            || std::ranges::any_of(rows, [](const Controls& row) { return row.text && row.text->focused(); });
        return command && (key == NSF1FunctionKey || key == NSF11FunctionKey || (!editing && (shortcut || key == 0x1b)))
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
        if (auto* selected = selectedTab()) return selected;
        return root;
    }

    void detach() {
        updating = true;
        closeChoice();
        if (keyboard) [NSEvent removeMonitor:std::exchange(keyboard, nil)];
        scroll.stopTracking();
        if (upperSection) upperSection->detach();
        for (auto& row : rows) if (row.text) row.text->detach(false);
        for (auto& field : partFields) if (field) field->detach(false);
        frame.detach();
        content.detach();
        trackGroupContent.detach();
        objectContent.detach();
        sequencePartContent.detach();
        [root removeFromSuperview];
        updating = false;
    }

    void redraw() {
        frame.invalidate(bounds);
        content.invalidate(body);
        trackGroupContent.invalidate(body);
        objectContent.invalidate(body);
        sequencePartContent.invalidate(body);
    }

    void paintFrame(sequence::Painter& p) const {
        if (tabs.empty()) p.fill(bounds, 0xfff0f0f0);
        else {
            paintPropertyPage(p, {7, 32, bounds.width - 14, bounds.height - 36});
            p.fill({7, 31, bounds.width - 14, 1}, 0xffffffff);
        }
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto& title = labels.tabs[i].title;
            paintPropertyTab(p, tabFrames[i], {title, classicDialogCaptionHeight(title, 12, propertyTabJapaneseHeight),
                6, i == labels.selectedTab, true, tabs[i]->pressed == YES, root.window.firstResponder == tabs[i], false});
        }
        scroll.paintBar(p);
    }

    void paintContent(sequence::Painter& p) const {
        const auto& group = state.singleTrackGroup;
        auto label = [&](Region region, const std::string& title) {
            if (group) {
                p.text(region, title, sequence::Font::caption, 11, 0xff000000, sequence::TextAlignment::left, 0.7f, true);
                return;
            }
            const auto height = classicDialogCaptionHeight(title, 12, 11);
            p.text({region.x + 5, region.y + 1, region.width - 10, region.height - 2}, title, sequence::Font::caption,
                height, 0xff000000, sequence::TextAlignment::left, 0.7f, true);
        };
        if (group) {
            paintPropertyFrame(p, fieldGroupFrame, group->frameTitle);
            if (group->parameter) p.paragraph(noticeFrame, state.notice, sequence::Font::caption, 11, 0xff000000);
            else label(noticeFrame, state.notice);
        } else if (!state.notice.empty()) {
            const auto rect = noticeFrame;
            p.paragraph({rect.x + 5, rect.y + 1, rect.width - 10, rect.height - 2}, state.notice,
                sequence::Font::caption, classicDialogCaptionHeight(state.notice, 12, 11), 0xff000000);
        }
        for (std::size_t i = 0; i < rows.size(); ++i) {
            const auto& row = rows[i];
            if (labels.referenceCaption.empty()) label(row.labelFrame, group ? group->caption : state.rows[i].title);
            else p.text(row.labelFrame, labels.referenceCaption, sequence::Font::caption, 11, 0xff000000);
            if (row.choice) {
                const auto caption = choiceCaption(i);
                const auto enabled = state.rows[i].enabled;
                paintClassicCombo(p, row.inputFrame, {.caption = caption,
                    .textHeight = classicDialogCaptionHeight(caption, 11, 10.6f),
                    .background = enabled ? 0xffffffffu : 0xfff0f0f0u, .arrowInk = enabled ? 0xff000000u : 0xff808080u,
                    .enabled = enabled,
                    .pressed = row.choice->pressed == YES, .focused = root.window.firstResponder == row.choice, .popupOpen = openRow == i});
            }
        }
        if (openFiles) paintClassicButton(p, filesFrame, {labels.filesAction, classicDialogCaptionHeight(labels.filesAction, 11, 9),
            true, openFiles->hovered == YES, openFiles->pressed == YES, false, root.window.firstResponder == openFiles});
    }

    void paintParameterObject(sequence::Painter& p) const {
        const Region form{10, 16, body.width - 16, body.height - 16};
        p.fill({form.x, form.y, form.width, 1}, 0xffa0a0a0);
        p.fill({form.x, form.y, 1, form.height}, 0xffa0a0a0);
        p.fill({form.right() - 1, form.y, 1, form.height}, 0xffa0a0a0);
        for (std::size_t i = 0; i < rows.size(); ++i) {
            const auto& row = rows[i];
            const auto& value = state.rows[i];
            p.text(row.labelFrame, value.title, sequence::Font::caption, 11, 0xff000000,
                sequence::TextAlignment::left, 0.7f, true);
            const auto rect = row.inputFrame;
            p.text({rect.x + 2, rect.y, rect.width - 4, rect.height}, value.value, sequence::Font::caption, 11,
                0xff000000, sequence::TextAlignment::left, 0.7f, true);
            paintInsetTextFrame(p, rect, false);
        }
    }

    void paintSequencePart(sequence::Painter& p) const {
        if (!state.sequencePart) return;
        const auto& part = *state.sequencePart;
        const auto& text = *labels.sequencePart;
        const std::array<std::string_view, 4> captions{text.captions[0], text.captions[1], part.pickup, part.extension};
        for (std::size_t i = 0; i < captions.size(); ++i)
            p.text(sequencePartLabels[i], captions[i], sequence::Font::caption, 11, 0xff000000,
                sequence::TextAlignment::left, 0.7f, true);
        paintPropertyFrame(p, sequencePartGroup, text.frameTitle);
        paintClassicButton(p, sequencePartButton, {.label = text.change, .pressed = changeExtraBars->pressed == YES,
            .focused = root.window.firstResponder == changeExtraBars});
    }
};

NativePropertyRows::NativePropertyRows(Labels labels, Actions actions, UpperSection* upper)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions),
        [this](Key key) { return commandKey && commandKey(key); }, upper)) {}
NativePropertyRows::~NativePropertyRows() = default;
void NativePropertyRows::update(State state, bool reset) { impl_->update(std::move(state), reset); }
void NativePropertyRows::focusFirst() { impl_->focusFrom(-1, false); }
void NativePropertyRows::focusFilesOnActivation() {
    if (impl_->state.focusFilesOnActivation) impl_->focusFiles();
}
void NativePropertyRows::focusAfterUpperSection(bool backwards) { impl_->focusAfterUpperSection(backwards); }
bool NativePropertyRows::snapshotChoices(const char* path) const { return impl_->popup.writePNG(path); }
void* NativePropertyRows::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativePropertyRows::detach() { impl_->detach(); }

}
