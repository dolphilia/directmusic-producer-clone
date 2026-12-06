#include "SegmentTriggerWindow.h"

#include "../appearance/AppKitModalWindow.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicChoicePopup.h"
#include "../appearance/ClassicComboPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/PropertyFrame.h"
#include "../appearance/PropertyNumberInput.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <cmath>
#include <optional>
#include <utility>

namespace desktop {
namespace {
using sequence::Rect;
enum class Page { both, segment, boundary };
enum Control : std::size_t {
    segmentTab, boundaryTab, segmentType, segmentSource, motifType, styleSource, motifSource,
    primary, secondary, controlling, startBar, startBeat, startTick, belongsBar, belongsBeat,
    startBoundary, validStart, invalidation, audioPath, confirm, cancel, controlCount
};

struct Face {
    Rect frame;
    const char* title;
    Page page;
};

constexpr Rect bounds{0, 0, 550, 409}, tabStrip{60, 82, 430, 1}, statusBounds{65, 293, 410, 24};
constexpr float tabCaptionInset = 6, tabJapaneseHeight = 12.9f;
constexpr std::array<Face, controlCount> controls{{
    {{60, 60, 58, 23}, "Segment", Page::both}, {{118, 60, 62, 23}, "Boundary", Page::both},
    {{65, 91, 93, 24}, "Segment", Page::segment}, {{162, 91, 313, 24}, "Segment", Page::segment},
    {{65, 122, 93, 24}, "Motif", Page::segment}, {{162, 122, 151, 24}, "Style", Page::segment},
    {{321, 122, 154, 24}, "Motif", Page::segment}, {{123, 161, 87, 24}, "Primary", Page::segment},
    {{212, 161, 102, 24}, "Secondary", Page::segment}, {{315, 161, 164, 24}, "Controlling Segment", Page::segment},
    {{166, 227, 81, 24}, "Start Time Bar", Page::segment}, {{258, 227, 81, 24}, "Start Time Beat", Page::segment},
    {{350, 227, 81, 24}, "Start Time Tick", Page::segment}, {{166, 256, 81, 24}, "Belongs To Bar", Page::segment},
    {{258, 256, 81, 24}, "Belongs To Beat", Page::segment},
    {{182, 93, 293, 24}, "Start Boundary", Page::boundary}, {{182, 127, 293, 24}, "Valid Start", Page::boundary},
    {{182, 161, 293, 24}, "Invalidation", Page::boundary}, {{182, 195, 293, 24}, "AudioPath", Page::boundary},
    {{215, 361, 43, 28}, "OK", Page::both}, {{274, 361, 61, 28}, "Cancel", Page::both},
}};
constexpr std::array<Face, 10> labels{{
    {{65, 161, 56, 24}, "Type", Page::segment},
    {{65, 227, 92, 24}, "Start Time", Page::segment}, {{65, 256, 92, 24}, "Belongs To", Page::segment},
    {{166, 203, 60, 22}, "Bar", Page::segment}, {{258, 203, 60, 22}, "Beat", Page::segment},
    {{350, 203, 60, 22}, "Tick", Page::segment},
    {{65, 93, 116, 24}, "Start Boundary", Page::boundary}, {{65, 127, 116, 24}, "Valid Start", Page::boundary},
    {{65, 161, 116, 24}, "Invalidation", Page::boundary}, {{65, 195, 116, 24}, "AudioPath", Page::boundary},
}};

bool isTab(Control id) { return id == segmentTab || id == boundaryTab; }
bool isPosition(Control id) { return id >= startBar && id <= belongsBeat; }
bool isRadio(Control id) { return id == segmentType || id == motifType || id == primary || id == secondary; }
bool isChoice(Control id) {
    return id == segmentSource || id == styleSource || id == motifSource ||
        (id >= startBoundary && id <= audioPath);
}
bool isBoundaryChoice(Control id) { return id >= startBoundary && id <= audioPath; }

NSRect nativeRect(Rect frame) { return NSMakeRect(frame.x, frame.y, frame.width, frame.height); }

template<class Item>
const Item* selectedItem(const std::vector<Item>& items, int id) {
    return id > 0 && static_cast<std::size_t>(id) <= items.size() ? &items[static_cast<std::size_t>(id - 1)] : nullptr;
}
}

struct SegmentTriggerWindow::Impl {
    Impl(Options configuration, const Translate& translate)
        : options(std::move(configuration)), values(options.initial),
          inherit(translate("Inherit")), targetPath(translate("Use Target AudioPath")),
          targetInvalidation(translate("Use Target Boundary Invalidation")),
          needSegment(translate("Choose a Segment.")), needMotif(translate("Choose a Style and Motif.")),
          surface([this](auto& painter) { paint(painter); }, {
              .unavailableMessage = "Segment Trigger Properties unavailable",
              .failureVariable = "PRODUCER_SEGMENT_TRIGGER_SURFACE_FAILURE", .surfaceName = "Segment Trigger Properties",
              .stackBelowSubviews = true}) {
        for (std::size_t index = 0; index < controls.size(); ++index) {
            const auto id = static_cast<Control>(index);
            if (isPosition(id)) addNumber(id);
            else addButton(id, translate(controls[id].title));
        }
        auto tabX = controls[segmentTab].frame.x;
        for (auto id : {segmentTab, boundaryTab}) {
            auto& frame = faces[id];
            frame.x = tabX;
            const auto fontHeight = classicDialogCaptionHeight(captions[id], 12, tabJapaneseHeight);
            frame.width = std::max(42.0f, std::ceil(sequence::measureText(captions[id],
                sequence::Font::caption, fontHeight)) + 2 * tabCaptionInset + 3);
            buttons[id].frame = nativeRect(frame);
            tabX = frame.right();
        }
        for (std::size_t index = 0; index < labels.size(); ++index) {
            labelText[index] = translate(labels[index].title);
            labelViews[index] = addClassicDialogLabel(root, labels[index].frame, labelText[index].c_str());
        }
        statusLabel = addClassicDialogLabel(root, statusBounds, "");
        refresh();
    }

    ~Impl() {
        window.close();
        [root release];
    }

    void addNumber(Control id) {
        PropertyNumberInput::Actions actions;
        actions.cancel = [this] { window.finish(0); };
        actions.tab = [this, id](bool backwards) { advance(id, backwards); };
        actions.submitOnTab = false;
        actions.spinsWithArrowKeys = false;
        actions.handlesTabKey = true;
        actions.focusChanged = [this, id] { surface.invalidate(faces[id]); };
        auto& input = numbers[id - startBar];
        input = std::make_unique<PropertyNumberInput>(controls[id].title, 11, std::move(actions),
            "0123456789-", 13, sequence::Point{1, 0}, PropertyNumberInput::Selection::light);
        input->setDrawsUnfocusedText(false);
        input->update(values.positions[id - startBar], true, false);
    }

    void addButton(Control id, const std::string& captionText) {
        ProducerClassicDialogButton* button;
        if (isChoice(id)) {
            auto* choice = [ProducerClassicDialogChoice new];
            choice->selectedCaption = [this, id] { return caption(id); };
            choice->openOnMouseDown = [this, id] { openChoices(id, true); };
            button = choice;
        } else if (isRadio(id)) button = [ProducerClassicDialogRadio new];
        else if (id == controlling) button = [ProducerClassicDialogCheckBox new];
        else button = [ProducerClassicExactButton new];
        button.frame = nativeRect(faces[id]);
        button.title = [NSString stringWithUTF8String:captionText.c_str()];
        button.buttonType = NSButtonTypeMomentaryPushIn;
        button.focusRingType = NSFocusRingTypeNone;
        button.target = button;
        button.action = @selector(invoke:);
        button->redraw = [this, id] { surface.invalidate(faces[id]); };
        button->activate = [this, id] { activate(id); };
        captions[id] = captionText;
        buttons[id] = button;
        [root addSubview:button];
        [button release];
    }

    bool attach(NSView* parent) {
        root.frame = parent.bounds;
        [parent addSubview:root];
        surface.attach(root, bounds);
        updateNumbers();
        monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return key(event); }];
        [root.window makeFirstResponder:nil];
        return true;
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        popup.close();
        for (auto& number : numbers) number->detach();
        surface.detach();
        [root removeFromSuperview];
    }

    void updateNumbers() {
        if (root.superview && page == Page::segment) {
            for (std::size_t index = 0; index < numbers.size(); ++index) {
                const auto frame = faces[startBar + index];
                numbers[index]->attach(root, {frame.x + 1, frame.y + 1, frame.width - 2, frame.height - 2});
            }
        } else {
            for (std::size_t index = 0; index < numbers.size(); ++index) {
                if (!numbers[index]->attached()) continue;
                values.positions[index] = numbers[index]->text();
                numbers[index]->detach();
            }
        }
    }

    bool visible(Page target) const { return target == Page::both || target == page; }
    const Style* currentStyle() const { return selectedItem(options.styles, values.styleId); }
    const Boundary* currentBoundary() const { return selectedItem(options.boundaries, values.boundaryId); }

    bool assigned() const {
        return values.motif ? currentStyle() && selectedItem(currentStyle()->motifs, values.motifId)
                            : selectedItem(options.segments, values.segmentId) != nullptr;
    }

    bool enabled(Control id) const {
        switch (id) {
        case segmentSource: return !values.motif && !options.segments.empty();
        case styleSource: return values.motif && !options.styles.empty();
        case motifSource: return values.motif && currentStyle() && !currentStyle()->motifs.empty();
        case controlling: return values.secondary;
        case validStart: return currentBoundary() && currentBoundary()->aligned;
        case invalidation: return !values.secondary || values.controlling;
        case confirm: return options.issue.empty() && assigned();
        default: return true;
        }
    }

    bool checked(Control id) const {
        switch (id) {
        case segmentTab: return page == Page::segment;
        case boundaryTab: return page == Page::boundary;
        case segmentType: return !values.motif;
        case motifType: return values.motif;
        case primary: return !values.secondary;
        case secondary: return values.secondary;
        case controlling: return values.controlling;
        default: return false;
        }
    }

    std::string_view status() const {
        if (!options.issue.empty()) return options.issue;
        if (assigned()) return {};
        return values.motif ? needMotif : needSegment;
    }

    void refresh() {
        for (std::size_t index = 0; index < buttons.size(); ++index) {
            auto* button = buttons[index];
            if (!button) continue;
            button.hidden = !visible(controls[index].page);
            button.enabled = enabled(static_cast<Control>(index));
            const auto state = checked(static_cast<Control>(index)) ? NSControlStateValueOn : NSControlStateValueOff;
            if (button.state != state) {
                button.state = state;
                NSAccessibilityPostNotification(button, NSAccessibilityValueChangedNotification);
            }
        }
        for (std::size_t index = 0; index < labelViews.size(); ++index) labelViews[index].hidden = !visible(labels[index].page);
        const auto message = status();
        statusLabel.hidden = page != Page::segment || message.empty();
        auto* text = [[[NSString alloc] initWithBytes:message.data() length:message.size()
            encoding:NSUTF8StringEncoding] autorelease];
        statusLabel.stringValue = text ? text : @"";
        surface.invalidate(bounds);
    }

    int& selection(Control id) {
        switch (id) {
        case segmentSource: return values.segmentId;
        case styleSource: return values.styleId;
        case motifSource: return values.motifId;
        case startBoundary: return values.boundaryId;
        case validStart: return values.validStartId;
        case invalidation: return values.invalidationId;
        default: return values.audioPathId;
        }
    }

    std::vector<ClassicPopupItem> choices(Control id) const {
        std::vector<ClassicPopupItem> items;
        const auto aligned = isBoundaryChoice(id);
        const auto add = [&](const std::string& text, bool available = true) {
            items.push_back({static_cast<int>(items.size() + 1), text, classicDialogCaptionHeight(text,
                aligned ? 12 : 11, aligned ? 12.9f : 10.6f), available});
        };
        switch (id) {
        case segmentSource:
            for (const auto& segment : options.segments) add(segment);
            break;
        case styleSource:
            for (const auto& style : options.styles) add(style.label);
            break;
        case motifSource:
            if (const auto* style = currentStyle())
                for (const auto& motif : style->motifs) add(motif);
            break;
        case startBoundary:
            for (const auto& boundary : options.boundaries) add(boundary.label, !values.secondary || !boundary.requiresPrimary);
            break;
        case validStart:
            for (const auto& start : options.validStarts) add(start);
            break;
        case invalidation:
            for (const auto& mode : options.invalidations)
                add(items.empty() && currentBoundary() && currentBoundary()->usesTargetInvalidation ? targetInvalidation : mode);
            break;
        default:
            add(inherit);
            add(targetPath);
            break;
        }
        return items;
    }

    std::string caption(Control id) const {
        const auto copy = [](const std::string* item) { return item ? *item : std::string{}; };
        switch (id) {
        case segmentSource: return copy(selectedItem(options.segments, values.segmentId));
        case styleSource: return currentStyle() ? currentStyle()->label : "";
        case motifSource: return currentStyle() ? copy(selectedItem(currentStyle()->motifs, values.motifId)) : "";
        case startBoundary: return currentBoundary() ? currentBoundary()->label : "";
        case validStart: return copy(selectedItem(options.validStarts, values.validStartId));
        case invalidation:
            if (values.invalidationId == 1 && currentBoundary() && currentBoundary()->usesTargetInvalidation)
                return targetInvalidation;
            return copy(selectedItem(options.invalidations, values.invalidationId));
        default: return values.audioPathId == 2 ? targetPath : inherit;
        }
    }

    void setExpanded(Control id, bool expanded) {
        [static_cast<ProducerClassicDialogChoice*>(buttons[id]) setChoiceExpanded:expanded];
        openChoice = expanded ? std::optional(id) : std::nullopt;
        NSAccessibilityPostNotification(buttons[id], NSAccessibilityLayoutChangedNotification);
        surface.invalidate(faces[id]);
    }

    void select(Control id, int choiceId) {
        if (id == styleSource && values.styleId != choiceId) values.motifId = 0;
        selection(id) = choiceId;
        NSAccessibilityPostNotification(buttons[id], NSAccessibilityValueChangedNotification);
        refresh();
    }

    void openChoices(Control id, bool mouseDown = false) {
        if (!enabled(id) || popup.visible()) return;
        auto items = choices(id);
        const auto aligned = isBoundaryChoice(id);
        const auto frame = faces[id];
        auto width = static_cast<int>(frame.width);
        for (const auto& item : items)
            width = std::max(width, (aligned ? 32 : 4) + static_cast<int>(std::ceil(
                sequence::measureText(item.caption, sequence::Font::caption, item.textHeight))));
        ClassicPopupOptions style{frame, aligned ? 22 : 11, width, selection(id), aligned ? 0xff2d91e8u : 0xff0066b8u,
            "PRODUCER_COMBO_POPUP_SURFACE_FAILURE", aligned ? ClassicPopupStyle::compactMenu : ClassicPopupStyle::combo};
        style.accessibilityLabel = captions[id];
        style.embedWhenFits = true;
        style.alignSelectionWithAnchor = aligned;
        style.clipAlignedMenuAtScreenBottom = aligned;
        style.trailingInset = aligned ? 0 : 2;
        style.openedOnMouseDown = mouseDown;
        if (popup.open(root, std::move(style), std::move(items), [this, id](int selected) {
            setExpanded(id, false);
            if (selected > 0) select(id, selected);
            focus(id);
        })) setExpanded(id, true);
    }

    void focus(Control id) {
        if (isPosition(id)) numbers[id - startBar]->focus();
        else [root.window makeFirstResponder:buttons[id]];
    }

    void advance(Control id, bool backwards) {
        auto next = id == controlCount ? (backwards ? 0u : static_cast<unsigned>(controlCount - 1))
                                       : static_cast<unsigned>(id);
        do { next = (next + controlCount + (backwards ? controlCount - 1 : 1)) % controlCount; }
        while (!visible(controls[next].page) || !enabled(static_cast<Control>(next)));
        focus(static_cast<Control>(next));
    }

    void changePage(Control tab) {
        const auto selected = tab == segmentTab ? Page::segment : Page::boundary;
        if (selected != page) {
            page = selected;
            updateNumbers();
            refresh();
        }
        focus(tab);
    }

    void activate(Control id) {
        if (!enabled(id)) return;
        if (isTab(id)) { changePage(id); return; }
        if (isChoice(id)) { openChoices(id); return; }
        if (id == cancel) { window.finish(0); return; }
        if (id == confirm) {
            if (page == Page::segment)
                for (std::size_t index = 0; index < numbers.size(); ++index) values.positions[index] = numbers[index]->text();
            window.finish(1);
            return;
        }
        if (id == segmentType || id == motifType) values.motif = id == motifType;
        if (id == primary || id == secondary) {
            values.secondary = id == secondary;
            if (!values.secondary) values.controlling = false;
            if (values.secondary && currentBoundary() && currentBoundary()->requiresPrimary) values.boundaryId = 1;
        }
        if (id == controlling) values.controlling = !values.controlling;
        refresh();
    }

    void nudge(Control id, int direction) {
        if (isTab(id)) { changePage(id == segmentTab ? boundaryTab : segmentTab); return; }
        if (isRadio(id)) {
            const auto next = id == primary ? secondary : id == secondary ? primary : id == segmentType ? motifType : segmentType;
            focus(next);
            activate(next);
        } else if (isChoice(id)) {
            const auto items = choices(id);
            auto candidate = selection(id);
            if (candidate == 0 && direction < 0) candidate = static_cast<int>(items.size() + 1);
            while (const auto* item = selectedItem(items, candidate += direction)) {
                if (item->enabled) { select(id, candidate); break; }
            }
        }
    }

    NSEvent* key(NSEvent* event) {
        if (event.window != root.window || popup.visible()) return event;
        const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift);
        const auto code = event.keyCode;
        if (std::ranges::any_of(numbers, [](const auto& number) { return number->focused(); })) return event;
        const auto active = std::ranges::find(buttons, root.window.firstResponder);
        const auto id = active == buttons.end() ? controlCount : static_cast<Control>(active - buttons.begin());
        if (code == 48 && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) advance(id, modifiers != 0);
        else if (code == 13 && modifiers == NSEventModifierFlagCommand) window.finish(0);
        else if (code == 125 && modifiers == NSEventModifierFlagOption && isChoice(id)) openChoices(id);
        else if (modifiers != 0) return event;
        else if (code == 53) window.finish(0);
        else if (isChoice(id) && (code == 36 || code == 76 || code == 118)) openChoices(id);
        else if (code == 36 || code == 76) activate(id == cancel ? cancel : confirm);
        else if (code == 49 && id < controlCount) activate(id);
        else if (code >= 123 && code <= 126 && (isTab(id) || isRadio(id) || isChoice(id)))
            nudge(id, code == 124 || code == 125 ? 1 : -1);
        else return event;
        return nil;
    }

    void paint(sequence::Painter& painter) {
        painter.fill(bounds, 0xffc7c7c7);
        painter.outline(bounds, 0xff666666);
        painter.text({10, 7, 530, 22}, options.title, sequence::Font::captionBold,
            classicDialogCaptionHeight(options.title, 16.5f, 13), 0xff000000, sequence::TextAlignment::centre);
        const auto first = root.window.firstResponder;
        const auto selectedTab = page == Page::segment ? segmentTab : boundaryTab;
        const auto paintTab = [&](Control id, bool selected) {
            paintPropertyTab(painter, faces[id], {captions[id], classicDialogCaptionHeight(captions[id], 12, tabJapaneseHeight),
                tabCaptionInset, selected, true, buttons[id]->pressed == YES, first == buttons[id], false});
        };
        paintTab(selectedTab == segmentTab ? boundaryTab : segmentTab, false);
        painter.fill(tabStrip, 0xffffffff);
        paintTab(selectedTab, true);
        for (std::size_t index = 0; index < labels.size(); ++index) {
            if (!visible(labels[index].page)) continue;
            auto frame = labels[index].frame;
            frame.x += 5;
            frame.width -= 10;
            const auto& label = labelText[index];
            painter.text(frame, label, sequence::Font::caption, classicDialogCaptionHeight(label, 14, 11), 0xff000000);
        }
        if (page == Page::segment)
            painter.text({statusBounds.x + 5, statusBounds.y, statusBounds.width - 10, statusBounds.height},
                status(), sequence::Font::caption, 14, 0xff000000);
        for (auto index = static_cast<std::size_t>(segmentType); index < controls.size(); ++index) {
            const auto id = static_cast<Control>(index);
            if (!visible(controls[id].page)) continue;
            const auto frame = faces[id];
            if (isPosition(id)) {
                const auto& number = numbers[id - startBar];
                const auto focused = number->focused();
                paintTimedPositionNumber(painter, frame, focused ? std::string{} : number->text(), 13, focused);
                continue;
            }
            const auto* button = buttons[id];
            const auto active = enabled(id);
            const auto& label = captions[id];
            if (isChoice(id)) {
                const auto value = caption(id);
                const auto aligned = isBoundaryChoice(id);
                const auto empty = value.empty() && !aligned;
                paintClassicCombo(painter, frame, {.caption = empty ? "<None>" : value, .textHeight = classicDialogCaptionHeight(value,
                    aligned ? 15 : 11, aligned ? 12.9f : 10.6f), .background = active ? 0xffffffffu : 0xfff0f0f0u,
                    .arrowInk = active ? 0xff000000u : 0xff808080u, .enabled = active, .focused = active && first == button,
                    .popupOpen = openChoice == id, .placeholder = empty, .highlightFocusedValue = !aligned,
                    .textInset = aligned ? 4.0f : 1.0f});
            } else if (isRadio(id)) {
                paintPropertyRadioButton(painter, frame, label, classicDialogCaptionHeight(label), active,
                    checked(id), button->pressed, first == button);
            } else if (id == controlling) {
                paintPropertyCheck(painter, frame, label, classicDialogCaptionHeight(label), active,
                    checked(id), button->pressed, first == button);
            } else {
                paintClassicButton(painter, frame, {label, classicDialogCaptionHeight(label, 12, 9), active,
                    button->hovered == YES, button->pressed == YES, false, first == button});
            }
        }
    }

    Options options;
    Values values;
    const std::string inherit, targetPath, targetInvalidation, needSegment, needMotif;
    Page page = Page::segment;
    std::array<Rect, controlCount> faces = [] {
        std::array<Rect, controlCount> result;
        std::ranges::transform(controls, result.begin(), &Face::frame);
        return result;
    }();
    std::array<std::string, labels.size()> labelText;
    std::array<std::string, controlCount> captions;
    std::array<std::unique_ptr<PropertyNumberInput>, 5> numbers;
    std::array<ProducerClassicDialogButton*, controlCount> buttons{};
    std::array<NSTextField*, labels.size()> labelViews{};
    NSTextField* statusLabel = nil;
    std::optional<Control> openChoice;
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    id monitor = nil;
    ClassicChoicePopup popup;
    sequence::View surface;
    AppKitModalWindow window;
};

SegmentTriggerWindow::SegmentTriggerWindow(Options options, const Translate& translate)
    : impl_(std::make_unique<Impl>(std::move(options), translate)) {}

SegmentTriggerWindow::~SegmentTriggerWindow() = default;

bool SegmentTriggerWindow::show(void* owner, Apply apply) {
    auto* dialog = impl_.get();
    return dialog->window.show(hostForClassicDialog(static_cast<NSView*>(owner)), dialog->options.title.c_str(),
        static_cast<int>(bounds.width), static_cast<int>(bounds.height),
        [dialog](void* parent) { return dialog->attach(static_cast<NSView*>(parent)); },
        [dialog] { dialog->detach(); },
        [dialog, apply = std::move(apply)](int result) {
            if (result == 1 && apply) apply(std::move(dialog->values));
        });
}

bool SegmentTriggerWindow::snapshot(const char* path) const {
    return impl_->window.visible() &&
        (impl_->popup.visible() ? impl_->popup.writePNG(path) : snapshotClassicDialogView(impl_->root, path));
}

}
