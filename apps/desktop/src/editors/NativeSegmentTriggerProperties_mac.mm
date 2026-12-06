#include "NativeSegmentTriggerProperties.h"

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
enum Page { segmentPage, boundaryPage };
enum Control {
    segmentType, motifType, segmentSource, styleSource, motifSource, primary, secondary, controlling,
    marker, performance, alignTime, alignGrid, alignBeat, alignBar,
    cutSecondary, doNotCut, keepSecondary, quick, afterPrepare, audioPath, controlCount
};
constexpr std::array<Region, controlCount> controlFrames{{
    {14, 14, 72, 18}, {14, 39, 72, 18}, {131, 17, 237, 18}, {132, 17, 236, 18}, {132, 39, 236, 18},
    {54, 72, 91, 19}, {153, 72, 88, 19}, {245, 72, 128, 19}, {17, 45, 175, 17}, {20, 87, 166, 17},
    {222, 52, 145, 11}, {222, 63, 145, 11}, {222, 74, 145, 11}, {222, 85, 145, 11},
    {8, 128, 188, 11}, {8, 106, 188, 11}, {8, 117, 188, 11}, {223, 107, 147, 11}, {223, 118, 147, 11},
    {274, 129, 100, 11}
}};
constexpr std::array choices{segmentSource, styleSource, motifSource, performance, audioPath};
constexpr std::array orderedControls{segmentType, motifType, segmentSource, styleSource, motifSource, primary, secondary,
    controlling, marker, performance, alignTime, alignGrid, alignBeat, alignBar, doNotCut, keepSecondary, cutSecondary,
    quick, afterPrepare, audioPath};
const desktop::NativeTimedPositionControls::Values positionTitles{"Start Time Bar", "Start Time Beat", "Start Time Tick",
    "Belongs To Bar", "Belongs To Beat"};

NSString* native(const std::string& s) { return [NSString stringWithUTF8String:s.c_str()]; }
NSRect native(Region r) { return NSMakeRect(r.x, r.y, r.width, r.height); }
Page pageOf(Control id) { return id < marker ? segmentPage : boundaryPage; }
bool isChoice(Control id) { return std::ranges::find(choices, id) != choices.end(); }
bool isCheck(Control id) { return id == controlling || id == marker; }

}

@interface ProducerTriggerPropertyRoot : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerTriggerPropertyRoot
- (BOOL)acceptsFirstResponder { return YES; }
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

namespace desktop {

struct NativeSegmentTriggerProperties::Impl {
    Settings settings;
    Values values;
    Commit commit;
    std::function<bool(Key)> commandKey;
    Page selectedPage;
    ProducerTriggerPropertyRoot* root = [ProducerTriggerPropertyRoot new];
    std::array<ProducerClassicDialogView*, 2> pages{};
    std::array<ProducerClassicExactButton*, 2> tabs{};
    std::array<Region, 2> tabFrames{};
    std::array<ProducerClassicDialogButton*, controlCount> buttons{};
    ProducerClassicDialogView *sourceCaption = nil, *motifCaption = nil, *referenceName = nil,
        *alignMessage = nil, *pathCaption = nil;
    NativeTimedPositionControls positions;
    ClassicChoicePopup popup;
    Control expanded = controlCount;
    id monitor = nil;
    Region extent{}, body{};
    sequence::View backdrop{[this](auto& p) { paintBackdrop(p); }, {
        .failureVariable = "PRODUCER_TABBED_PROPERTY_PAGE_SURFACE_FAILURE",
        .surfaceName = "Tabbed Properties page background", .stackBelowSubviews = true}};
    sequence::View face{[this](auto& p) { paintPage(p); }, {
        .failureVariable = "PRODUCER_TRIGGER_PROPERTIES_SURFACE_FAILURE",
        .surfaceName = "Segment Trigger Properties", .stackBelowSubviews = true}};

    Impl(Settings config, int initialPage, Commit submit, std::function<bool(Key)> key)
        : settings(std::move(config)), values(settings.saved), commit(std::move(submit)), commandKey(std::move(key)),
          selectedPage(initialPage == boundaryPage ? boundaryPage : segmentPage),
          positions({settings.positionLabels, positionTitles}, {.commit = [this] { save(); },
              .leave = [this](bool backwards) { focus(backwards ? lastSegmentControl() : firstSegmentControl()); }}, true) {
        float x = 5;
        for (std::size_t i = 0; i < pages.size(); ++i) {
            auto* page = [ProducerClassicDialogView new];
            pages[i] = page;
            [root addSubview:page];
            [page release];
            const float width = classicDialogCaptionHeight(settings.tabs[i], 12, 11) == 12 ? (i == 0 ? 58 : 62) : 69;
            tabFrames[i] = {x, 4, width, 23};
            tabs[i] = addButton([ProducerClassicExactButton new], root, tabFrames[i], settings.tabs[i],
                [this, i] { selectPage(static_cast<Page>(i), true); });
            x += width;
        }
        for (auto id : orderedControls) addControl(id);
        sourceCaption = addCaption(segmentPage, {79, 17, 52, 18});
        motifCaption = addCaption(segmentPage, {79, 39, 52, 18});
        referenceName = addCaption(boundaryPage, {6, 6, 372, 14});
        alignMessage = addCaption(boundaryPage, {213, 30, 154, 22});
        pathCaption = addCaption(boundaryPage, {204, 129, 70, 11});
        root->layout = [this] { layout(); };
        positions.update(values.positions, settings.enabled);
        selectPage(selectedPage, false);
        refresh();
    }

    ~Impl() {
        detach();
        root->layout = {};
        [root release];
    }

    template <typename Button>
    Button* addButton(Button* button, NSView* parent, Region frame, const std::string& title, std::function<void()> click) {
        button.frame = native(frame);
        button.title = native(title);
        button.buttonType = NSButtonTypeMomentaryPushIn;
        button.focusRingType = NSFocusRingTypeNone;
        button.target = button;
        button.action = @selector(invoke:);
        button->activate = std::move(click);
        button->redraw = [this] { redraw(); };
        [parent addSubview:button];
        [button release];
        return button;
    }

    ProducerClassicDialogView* addCaption(Page page, Region frame) {
        auto* label = [[ProducerClassicDialogView alloc] initWithFrame:native(frame)];
        [label setAccessibilityElement:YES];
        [label setAccessibilityRole:NSAccessibilityStaticTextRole];
        [pages[page] addSubview:label];
        [label release];
        return label;
    }

    const Boundary& boundary() const { return settings.boundaries[static_cast<std::size_t>(values.boundary)]; }

    const std::string& title(Control id) const {
        switch (id) {
            case segmentType: case motifType: return settings.types[id - segmentType];
            case segmentSource: return settings.types[0];
            case styleSource: return settings.styleCaption;
            case motifSource: return settings.types[1];
            case primary: case secondary: return settings.roles[id - primary];
            case controlling: return settings.controlling;
            case marker: return settings.marker;
            case performance: return settings.performance;
            case alignTime: case alignGrid: case alignBeat: case alignBar: return settings.alignment[id - alignTime];
            case cutSecondary: return boundary().isDefault ? settings.defaultInvalidation : settings.invalidation[0];
            case doNotCut: case keepSecondary: return settings.invalidation[id - cutSecondary];
            case quick: case afterPrepare: return settings.timing[id - quick];
            case audioPath: return settings.audioPath;
            case controlCount: break;
        }
        return settings.performance;
    }

    void addControl(Control id) {
        auto* parent = pages[pageOf(id)];
        const auto frame = controlFrames[id];
        if (isChoice(id)) {
            auto* choice = addButton([ProducerClassicDialogChoice new], parent, frame, title(id), [this, id] { open(id, false); });
            choice->selectedCaption = [this, id] { return choiceLabel(id); };
            choice->openOnMouseDown = [this, id] { open(id, true); };
            buttons[id] = choice;
        } else if (isCheck(id)) {
            buttons[id] = addButton([ProducerClassicDialogCheckBox new], parent, frame, title(id), [this, id] { change(id); });
        } else {
            buttons[id] = addButton([ProducerClassicDialogRadio new], parent, frame, title(id), [this, id] { change(id); });
        }
    }

    const Source* source(Control id) const {
        const auto& list = id == segmentSource ? settings.segments : settings.styles;
        const auto selected = id == segmentSource ? values.segment : values.style;
        return selected > 0 && static_cast<std::size_t>(selected) <= list.size() ? &list[static_cast<std::size_t>(selected - 1)] : nullptr;
    }

    std::string motifName() const {
        const auto* style = source(styleSource);
        return style && values.motifChoice > 0 ? style->motifs[static_cast<std::size_t>(values.motifChoice - 1)] : std::string{};
    }

    std::string choiceLabel(Control id) const {
        if (!settings.enabled) return {};
        if (id == performance) return boundary().caption;
        if (id == audioPath) return settings.paths[values.useAudioPath];
        if (id == motifSource) {
            if (!values.motif) return {};
            if (!source(styleSource)) return settings.chooseStyle;
            return values.motifChoice ? motifName() : settings.noMotif;
        }
        if (const auto* target = source(id)) return target->label;
        return {};
    }

    std::string name() const {
        if (const auto* target = source(values.motif ? styleSource : segmentSource)) {
            if (values.motif && values.motifChoice > 0) return motifName() + " (" + target->name + ")";
            return target->name;
        }
        return {};
    }

    bool enabled(Control id) const {
        if (!settings.enabled) return false;
        if (id == segmentSource) return !settings.segments.empty();
        if (id == styleSource) return !settings.styles.empty();
        if (id == motifSource) return values.motif && source(styleSource);
        if (id == controlling) return values.secondary;
        if (id == marker) return !boundary().aligned && !boundary().queue;
        if (id >= alignTime && id <= alignBar) return boundary().aligned;
        return true;
    }

    bool checked(Control id) const {
        if (!settings.enabled) return false;
        switch (id) {
            case segmentType: case motifType: return values.motif == (id == motifType);
            case primary: case secondary: return values.secondary == (id == secondary);
            case controlling: return values.controlling;
            case marker: return values.marker;
            case alignTime: case alignGrid: case alignBeat: case alignBar: return id - alignTime == values.align;
            case cutSecondary: case doNotCut: case keepSecondary: return id - cutSecondary == values.invalidation;
            case quick: case afterPrepare: return values.afterPrepare == (id == afterPrepare);
            default: return false;
        }
    }

    void change(Control id) {
        if (!enabled(id)) return;
        switch (id) {
            case segmentType: case motifType: values.motif = id == motifType; break;
            case primary: case secondary:
                values.secondary = id == secondary;
                if (!values.secondary) values.controlling = false;
                if (values.secondary && boundary().queue) values.boundary = 1;
                break;
            case controlling: values.controlling = !values.controlling; break;
            case marker: values.marker = !values.marker; break;
            case alignTime: case alignGrid: case alignBeat: case alignBar: values.align = id - alignTime; break;
            case cutSecondary: case doNotCut: case keepSecondary: values.invalidation = id - cutSecondary; break;
            case quick: case afterPrepare: values.afterPrepare = id == afterPrepare; break;
            default: return;
        }
        refresh();
        save();
    }

    std::vector<ClassicPopupItem> rows(Control id) const {
        std::vector<ClassicPopupItem> result;
        const auto add = [&](const std::string& caption, bool available = true, float japaneseHeight = 10.6f) {
            result.push_back({static_cast<int>(result.size()) + 1, caption,
                classicDialogCaptionHeight(caption, 12, japaneseHeight), available});
        };
        if (id == segmentSource || id == styleSource) {
            for (const auto& target : id == segmentSource ? settings.segments : settings.styles) add(target.label);
        } else if (id == motifSource) {
            if (const auto* target = source(styleSource)) {
                add(settings.noMotif);
                for (const auto& motif : target->motifs) add(motif);
            }
        } else if (id == performance) {
            for (const auto& mode : settings.boundaries) add(mode.caption, !mode.queue || !values.secondary);
        } else {
            for (const auto& path : settings.paths) add(path, true, 12.9f);
        }
        return result;
    }

    int selectedChoice(Control id) const {
        if (id == segmentSource) return values.segment;
        if (id == styleSource) return values.style;
        if (id == motifSource) return values.motifChoice + 1;
        if (id == performance) return values.boundary + 1;
        return values.useAudioPath ? 2 : 1;
    }

    void choose(Control id, int item) {
        if (id == segmentSource) values.segment = item;
        else if (id == styleSource) {
            values.style = item;
            values.motifChoice = 0;
        } else if (id == motifSource) values.motifChoice = item - 1;
        else if (id == performance) {
            values.boundary = item - 1;
            if (boundary().aligned || boundary().queue) values.marker = false;
            values.align = boundary().aligned ? std::max(0, values.align) : -1;
        } else values.useAudioPath = item == 2;
        refresh();
        save();
    }

    Region frame(Control id) const {
        if (id == motifSource && !values.motif) return {131, 39, 237, 18};
        return controlFrames[id];
    }

    void open(Control id, bool mouseDown) {
        if (popup.visible() || !enabled(id)) return;
        auto items = rows(id);
        const auto area = frame(id);
        const bool path = id == audioPath;
        const bool list = id == performance || id == styleSource || id == motifSource;
        auto width = static_cast<int>(area.width);
        for (const auto& item : items)
            width = std::max(width, static_cast<int>(std::ceil(sequence::measureText(item.caption, sequence::Font::caption,
                item.textHeight))) + (list ? 6 : 18));
        if (path) width = std::max(width, classicDialogCaptionHeight(settings.audioPath, 12, 11) == 12 ? 146 : 181);
        auto* button = static_cast<ProducerClassicDialogChoice*>(buttons[id]);
        focus(id);
        if (popup.open(pages[pageOf(id)], {.anchor = area, .rowHeight = path ? 9 : 11,
            .minimumWidth = width, .selectedId = selectedChoice(id), .selectionColour = 0xff0078d7,
            .failureVariable = "PRODUCER_COMBO_POPUP_SURFACE_FAILURE",
            .style = id == motifSource ? ClassicPopupStyle::compactListInsetFocus : list ? ClassicPopupStyle::compactList : ClassicPopupStyle::combo,
            .maximumVisibleRows = id == motifSource || id == styleSource ? 8 : 0,
            .showScrollbarArrows = false, .embedWhenFits = true,
            .accessibilityLabel = title(id), .alignSelectionWithAnchor = path, .clipAlignedMenuAtScreenBottom = path,
            .compactScrollbar = list, .openedOnMouseDown = mouseDown}, std::move(items), [this, id](int item) {
                [static_cast<ProducerClassicDialogChoice*>(buttons[id]) setChoiceExpanded:NO];
                expanded = controlCount;
                if (item > 0) choose(id, item);
                redraw();
            })) {
            expanded = id;
            [button setChoiceExpanded:YES];
        }
        redraw();
    }

    void save() {
        if (!settings.editable || !commit) return;
        values.positions = positions.fields();
        if (auto fields = commit(values)) {
            values.positions = *fields;
            positions.update(values.positions, settings.enabled);
        }
    }

    Control firstSegmentControl() const { return values.motif ? motifType : segmentType; }
    Control lastSegmentControl() const { return values.secondary ? controlling : secondary; }
    void focus(Control id) { [root.window makeFirstResponder:buttons[id]]; }

    void refresh() {
        for (auto id : orderedControls) {
            auto* button = buttons[id];
            button.enabled = enabled(id);
            button.state = checked(id) ? NSControlStateValueOn : NSControlStateValueOff;
            button.title = native(title(id));
            if (isChoice(id)) NSAccessibilityPostNotification(button, NSAccessibilityValueChangedNotification);
        }
        buttons[segmentSource].hidden = values.motif;
        buttons[styleSource].hidden = !values.motif;
        buttons[motifSource].frame = native(frame(motifSource));
        const auto caption = [](NSView* view, const std::string& value, bool active) {
            [view setAccessibilityValue:native(value)];
            [view setAccessibilityEnabled:active];
        };
        caption(sourceCaption, values.motif ? settings.styleCaption + ":" : settings.segmentCaption, settings.enabled);
        caption(motifCaption, settings.motifCaption, settings.enabled && values.motif);
        caption(referenceName, name(), settings.enabled);
        caption(alignMessage, settings.alignMessage, settings.enabled && boundary().aligned);
        caption(pathCaption, settings.audioPath, settings.enabled);
        std::vector<NSView*> order{tabs[segmentPage], tabs[boundaryPage]};
        for (auto id : orderedControls) {
            auto* button = buttons[id];
            if (pageOf(id) == selectedPage && button.enabled && !button.hidden) order.push_back(button);
        }
        for (std::size_t i = 0; i < order.size(); ++i) order[i].nextKeyView = order[(i + 1) % order.size()];
        root.nextKeyView = tabs[selectedPage];
        redraw();
    }

    void selectPage(Page page, bool moveFocus) {
        if (page != selectedPage && positions.hasFocus()) [root.window makeFirstResponder:root];
        closePopup();
        selectedPage = page;
        for (std::size_t i = 0; i < pages.size(); ++i) {
            pages[i].hidden = i != page;
            tabs[i].state = i == page ? NSControlStateValueOn : NSControlStateValueOff;
            [tabs[i] setAccessibilitySelected:i == page];
        }
        layout();
        refresh();
        if (moveFocus && settings.enabled) focus(page == segmentPage ? firstSegmentControl() : enabled(marker) ? marker : performance);
    }

    void layout() {
        if (!root.window) return;
        const auto w = static_cast<float>(root.bounds.size.width);
        const auto h = static_cast<float>(root.bounds.size.height);
        extent = {0, 0, w, h};
        body = {6, 27, std::max(0.0f, w - 12), std::max(0.0f, h - 32)};
        for (auto* page : pages) page.frame = native(body);
        backdrop.attach(root, extent);
        face.attach(pages[selectedPage], {0, 0, body.width, body.height});
        if (selectedPage == segmentPage) positions.attach(pages[segmentPage], {10, 95, 365, 46});
        else positions.detach();
        redraw();
    }

    bool handleKey(NSEvent* event) {
        if (event.window != root.window || popup.visible()) return false;
        const auto flags = event.modifierFlags & (NSEventModifierFlagShift | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagCommand);
        if ((event.keyCode == 123 || event.keyCode == 124) && flags == 0
            && std::ranges::find(tabs, root.window.firstResponder) != tabs.end()) {
            selectPage(selectedPage == segmentPage ? boundaryPage : segmentPage, false);
            [root.window makeFirstResponder:tabs[selectedPage]];
            return true;
        }
        if (selectedPage == segmentPage && settings.enabled && event.keyCode == 48 && flags == 0
            && root.window.firstResponder == buttons[lastSegmentControl()]) {
            positions.focusFirst();
            return true;
        }
        if (!commandKey || event.charactersIgnoringModifiers.length != 1) return false;
        const auto c = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto command = (flags & NSEventModifierFlagCommand) != 0;
        if (c != NSF1FunctionKey && c != NSF11FunctionKey && ((!command && c != 0x1b) || positions.hasFocus())) return false;
        return commandKey({c, bool(flags & NSEventModifierFlagShift), bool(flags & NSEventModifierFlagControl),
            bool(flags & NSEventModifierFlagOption), command});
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
        return root;
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        closePopup();
        positions.detach();
        face.detach();
        backdrop.detach();
        [root removeFromSuperview];
    }

    void closePopup() {
        popup.close();
        if (expanded != controlCount) {
            [static_cast<ProducerClassicDialogChoice*>(buttons[expanded]) setChoiceExpanded:NO];
            expanded = controlCount;
        }
    }

    void redraw() {
        backdrop.invalidate(extent);
        face.invalidate({0, 0, body.width, body.height});
    }

    void paintBackdrop(sequence::Painter& painter) const {
        paintPropertyPage(painter, {5, 27, body.width + 2, body.height + 1});
        painter.fill({5, 26, body.width + 2, 1}, 0xffffffff);
        const auto tab = [&](std::size_t i) {
            paintPropertyTab(painter, tabFrames[i], {settings.tabs[i], classicDialogCaptionHeight(settings.tabs[i], 12,
                propertyTabJapaneseHeight), 6, i == selectedPage, true, tabs[i]->pressed == YES,
                tabs[i].window.firstResponder == tabs[i], false});
        };
        tab(selectedPage == segmentPage ? boundaryPage : segmentPage);
        tab(selectedPage);
    }

    void paintPage(sequence::Painter& painter) const {
        const auto draw = [&](Region area, const std::string& caption, bool active, float height = 11.0f,
                              sequence::TextAlignment alignment = sequence::TextAlignment::left) {
            painter.text(area, caption, sequence::Font::caption, classicDialogCaptionHeight(caption, height, height),
                active ? 0xff000000 : 0xff808080, alignment, 0, true);
        };
        if (selectedPage == segmentPage) {
            paintPropertyFrame(painter, {10, 5, 365, 56}, {});
            paintPropertyFrame(painter, {10, 64, 365, 29}, settings.frames[0]);
            draw({79, 17, 52, 18}, values.motif ? settings.styleCaption + ":" : settings.segmentCaption,
                settings.enabled, 11, values.motif ? sequence::TextAlignment::right : sequence::TextAlignment::left);
            draw({79, 39, 52, 18}, settings.motifCaption, settings.enabled && values.motif, 11, sequence::TextAlignment::right);
        } else {
            painter.outline({6, 6, 372, 14}, 0xffc4c4c4);
            draw({8, 6, 368, 14}, name(), settings.enabled);
            paintPropertyFrame(painter, {8, 20, 190, 85}, settings.frames[1]);
            paintPropertyFrame(painter, {204, 20, 170, 76}, settings.frames[2]);
            paintPropertyFrame(painter, {204, 97, 170, 32}, settings.frames[3]);
            painter.paragraph({213, 30, 154, 22}, settings.alignMessage, sequence::Font::caption, 11,
                settings.enabled && boundary().aligned ? 0xff000000 : 0xff808080);
            draw({204, 129, 70, 11}, settings.audioPath, settings.enabled, 10);
        }
        for (auto id : orderedControls) {
            auto* button = buttons[id];
            if (pageOf(id) != selectedPage || button.hidden) continue;
            const auto area = frame(id);
            const auto down = button->pressed == YES;
            const auto focused = button.window.firstResponder == button;
            const auto active = enabled(id);
            const auto& caption = title(id);
            const auto height = classicDialogCaptionHeight(caption, id >= alignTime ? 10 : 11, 10);
            if (isChoice(id)) {
                const auto text = choiceLabel(id);
                paintClassicCombo(painter, area, {.caption = text, .textHeight = classicDialogCaptionHeight(text, 11, 10.6f),
                    .background = active ? 0xffffffffu : 0xfff0f0f0u, .enabled = active, .focused = focused,
                    .popupOpen = expanded == id && id != performance});
            } else if (isCheck(id)) paintPropertyCheck(painter, area, caption, height, active, checked(id), down, focused);
            else paintPropertyRadio(painter, area, caption, height, area.width - 13, active, checked(id), down, focused);
        }
    }
};

NativeSegmentTriggerProperties::NativeSegmentTriggerProperties(Settings settings, int page, Commit commit)
    : impl_(std::make_unique<Impl>(std::move(settings), page, std::move(commit),
        [this](Key key) { return commandKey && commandKey(key); })) {}
NativeSegmentTriggerProperties::~NativeSegmentTriggerProperties() = default;
int NativeSegmentTriggerProperties::selectedPage() const { return impl_->selectedPage; }
bool NativeSegmentTriggerProperties::snapshotChoices(const char* path) const {
    return impl_->popup.visible() && impl_->popup.writePNG(path);
}
void* NativeSegmentTriggerProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativeSegmentTriggerProperties::detach() { impl_->detach(); }

}
