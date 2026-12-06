#include "SecondaryAuditionWindow.h"

#include "AppKitModalWindow.h"
#include "ClassicButtonPaint.h"
#include "ClassicChoicePopup.h"
#include "ClassicComboPaint.h"
#include "ClassicDialogControls_mac.h"
#include "PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace desktop {
namespace {

using Boundary = SecondaryAuditionOptions::Boundary;
using CutOff = SecondaryAuditionOptions::CutOff;
using ValidStart = producer::engine::ValidStart;
using sequence::Rect;

enum Field : std::size_t {
    marker, boundary, anyTime, anyGrid, anyBeat, anyBar, controlling, keep, cutPrimary, regenerate,
    quick, prepare, ok, cancel, fieldCount
};
enum class Kind { check, choice, radio, button };
struct Face { Rect frame; const char* caption; Kind kind; };
constexpr std::array<Face, fieldCount> faces{{
    {{21, 30, 194, 17}, "Start at next marker", Kind::check},
    {{25, 75, 194, 18}, "Performance Boundary", Kind::choice},
    {{260, 57, 166, 15}, "at any Time", Kind::radio},
    {{260, 72, 166, 15}, "on any Grid", Kind::radio},
    {{260, 87, 166, 15}, "on any Beat", Kind::radio},
    {{260, 102, 166, 15}, "on any Barline", Kind::radio},
    {{8, 132, 218, 17}, "Controlling Segment", Kind::check},
    {{11, 150, 220, 15}, "Don't Cut Off", Kind::radio},
    {{11, 165, 220, 15}, "Don't Cut Off Secondary Segs", Kind::radio},
    {{11, 180, 220, 15}, "Cut Off (Regenerate 2ndary Segs)", Kind::radio},
    {{248, 140, 177, 15}, "Quick Response", Kind::radio},
    {{248, 155, 177, 15}, "After Prepare Time", Kind::radio},
    {{238, 183, 88, 21}, "OK", Kind::button},
    {{347, 183, 88, 21}, "Cancel", Kind::button},
}};
constexpr std::array focusOrder{marker, anyTime, anyGrid, boundary, anyBeat, anyBar, controlling,
    quick, keep, prepare, cutPrimary, regenerate, ok, cancel};
constexpr Rect alignmentCaption{248, 26, 176, 28};
constexpr Rect bounds{0, 0, SecondaryAuditionWindow::width, SecondaryAuditionWindow::height};
constexpr std::array groups{Rect{12, 12, 214, 109}, Rect{238, 12, 195, 109}, Rect{238, 126, 195, 47}};
constexpr std::array starts{ValidStart::tick, ValidStart::grid, ValidStart::beat, ValidStart::measure};
constexpr std::array cuts{CutOff::keep, CutOff::primary, CutOff::regenerate};

constexpr std::array boundaryChoices{
    std::pair{Boundary::saved, "Segment's Default"}, std::pair{Boundary::immediate, "Immediate"},
    std::pair{Boundary::grid, "Grid"}, std::pair{Boundary::beat, "Beat"}, std::pair{Boundary::barline, "Barline"},
    std::pair{Boundary::alignBeat, "Align to Beat"}, std::pair{Boundary::alignBarline, "Align to Barline"},
    std::pair{Boundary::alignEnd, "Align to Segment"}, std::pair{Boundary::end, "End of Segment"},
    std::pair{Boundary::queue, "End of Segment Queue"},
};

int boundaryId(Boundary value) { return static_cast<int>(value) + 1; }
NSRect nativeRect(Rect rect) { return NSMakeRect(rect.x, rect.y, rect.width, rect.height); }

}

struct SecondaryAuditionWindow::Impl {
    Impl(SecondaryAuditionOptions initial, const Translate& translate)
        : options(initial), title(translate("Secondary Segment Audition Options")),
          explanation(translate("If no enter switchpoints\n(destination), switch:")),
          groupTitles{translate("Performance Boundary"), translate("Align Options"), translate("Timing")},
          surface([this](auto& painter) { paint(painter); }, {.unavailableMessage = "Secondary Audition unavailable",
              .failureVariable = "PRODUCER_SECONDARY_AUDITION_SURFACE_FAILURE", .surfaceName = "Secondary Audition background",
              .stackBelowSubviews = true}) {
        for (std::size_t index = 0; index < groups.size(); ++index) {
            const auto frame = groups[index];
            addClassicDialogLabel(root, {frame.x + 8, frame.y, frame.width - 16, 14}, groupTitles[index].c_str());
        }
        addClassicDialogLabel(root, alignmentCaption, explanation.c_str());
        for (const auto& [choice, label] : boundaryChoices) {
            auto caption = translate(label);
            const auto height = classicDialogCaptionHeight(caption);
            choices.push_back({boundaryId(choice), std::move(caption), height, true});
        }
        for (auto field : focusOrder) {
            captions[field] = translate(faces[field].caption);
            addControl(field);
        }
        refresh();
    }

    ~Impl() { window.close(); [root release]; }

    bool aligned() const {
        return options.boundary >= Boundary::alignBeat && options.boundary <= Boundary::alignEnd;
    }

    bool enabled(Field field) const {
        if (field == marker) return !aligned() && options.boundary != Boundary::queue;
        if (field >= anyTime && field <= anyBar) return aligned();
        return true;
    }

    bool checked(Field field) const {
        if (field == marker) return options.marker;
        if (field == controlling) return options.controlling;
        if (field >= anyTime && field <= anyBar) {
            if (field == anyTime && std::ranges::find(starts, options.validStart) == starts.end()) return true;
            return starts[field - anyTime] == options.validStart;
        }
        if (field >= keep && field <= regenerate) return cuts[field - keep] == options.cutOff;
        if (field == quick || field == prepare) return options.prepare == (field == prepare);
        return false;
    }

    std::string choiceCaption() const {
        const auto choice = std::ranges::find(choices, boundaryId(options.boundary), &ClassicPopupItem::id);
        return choice == choices.end() ? std::string{} : choice->caption;
    }

    void addControl(Field field) {
        const auto& face = faces[field];
        ProducerClassicDialogButton* control = nil;
        switch (face.kind) {
        case Kind::check: control = [ProducerClassicDialogCheckBox new]; break;
        case Kind::radio: control = [ProducerClassicDialogRadio new]; break;
        case Kind::choice: {
            auto* choice = [ProducerClassicDialogChoice new];
            choice->selectedCaption = [this] { return choiceCaption(); };
            choice->openOnMouseDown = [this] { openChoices(true); };
            control = choice;
            break;
        }
        case Kind::button: control = [ProducerClassicExactButton new]; break;
        }
        control.frame = nativeRect(face.frame);
        control.title = [NSString stringWithUTF8String:captions[field].c_str()];
        control.buttonType = NSButtonTypeMomentaryPushIn;
        control.focusRingType = NSFocusRingTypeNone;
        control.target = control;
        control.action = @selector(invoke:);
        control->redraw = [this, field] { surface.invalidate(faces[field].frame); };
        control->activate = [this, field] { activate(field); };
        if (field == prepare) control.toolTip = @"Use the next eligible boundary after the preparation interval";
        buttons[field] = control;
        [root addSubview:control];
        [control release];
    }

    bool attach(NSView* owner) {
        root.frame = owner.bounds;
        [owner addSubview:root];
        surface.attach(root, bounds);
        monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return key(event); }];
        focus(ok);
        return true;
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        popup.close();
        surface.detach();
        [root removeFromSuperview];
    }

    void refresh() {
        for (auto field : focusOrder) {
            auto* control = buttons[field];
            control.enabled = enabled(field);
            if (faces[field].kind == Kind::check || faces[field].kind == Kind::radio) {
                const auto state = checked(field) ? NSControlStateValueOn : NSControlStateValueOff;
                if (control.state != state) {
                    control.state = state;
                    NSAccessibilityPostNotification(control, NSAccessibilityValueChangedNotification);
                }
            }
        }
        surface.invalidate(bounds);
    }

    void selectBoundary(int choice) {
        options.boundary = static_cast<Boundary>(choice - 1);
        if (aligned() && options.validStart == ValidStart::boundary) options.validStart = ValidStart::tick;
        NSAccessibilityPostNotification(buttons[boundary], NSAccessibilityValueChangedNotification);
        refresh();
    }

    void setExpanded(bool expanded) {
        [static_cast<ProducerClassicDialogChoice*>(buttons[boundary]) setChoiceExpanded:expanded];
        NSAccessibilityPostNotification(buttons[boundary], NSAccessibilityLayoutChangedNotification);
        surface.invalidate(faces[boundary].frame);
    }

    void openChoices(bool mouseDown = false) {
        if (popup.visible()) return;
        const auto frame = faces[boundary].frame;
        auto width = static_cast<int>(frame.width);
        for (const auto& choice : choices) width = std::max(width, 4 + static_cast<int>(std::ceil(
            sequence::measureText(choice.caption, sequence::Font::caption, choice.textHeight))));
        ClassicPopupOptions config{frame, 12, width, boundaryId(options.boundary), 0xff0066b8,
            "PRODUCER_COMBO_POPUP_SURFACE_FAILURE"};
        config.accessibilityLabel = captions[boundary];
        config.openedOnMouseDown = mouseDown;
        if (popup.open(root, std::move(config), choices, [this](int choice) {
            setExpanded(false);
            if (choice > 0) selectBoundary(choice);
            focus(boundary);
        })) setExpanded(true);
    }

    void activate(Field field) {
        if (!enabled(field)) return;
        switch (field) {
        case marker: options.marker = !options.marker; break;
        case boundary: openChoices(); return;
        case anyTime: case anyGrid: case anyBeat: case anyBar: options.validStart = starts[field - anyTime]; break;
        case controlling: options.controlling = !options.controlling; break;
        case keep: case cutPrimary: case regenerate: options.cutOff = cuts[field - keep]; break;
        case quick: case prepare: options.prepare = field == prepare; break;
        case ok: window.finish(1); return;
        case cancel: window.finish(0); return;
        default: return;
        }
        refresh();
    }

    void focus(Field field) { [root.window makeFirstResponder:buttons[field]]; }

    void advance(Field field, bool backwards) {
        auto next = static_cast<std::size_t>(std::ranges::find(focusOrder, field) - focusOrder.begin());
        if (next == focusOrder.size()) next = backwards ? 0 : focusOrder.size() - 1;
        do { next = (next + (backwards ? focusOrder.size() - 1 : 1)) % focusOrder.size(); }
        while (!enabled(focusOrder[next]));
        focus(focusOrder[next]);
    }

    void nudge(Field field, int delta) {
        if (field == boundary) {
            const auto found = std::ranges::find(choices, boundaryId(options.boundary), &ClassicPopupItem::id) - choices.begin();
            const auto next = std::clamp(found + delta, std::ptrdiff_t{0}, static_cast<std::ptrdiff_t>(choices.size() - 1));
            selectBoundary(choices[static_cast<std::size_t>(next)].id);
            return;
        }
        constexpr std::array radioGroups{std::pair{anyTime, anyBar}, std::pair{keep, regenerate}, std::pair{quick, prepare}};
        for (const auto& [first, last] : radioGroups) {
            if (field < first || field > last || !enabled(field)) continue;
            const auto count = static_cast<int>(last - first) + 1;
            const auto next = static_cast<Field>(first + (static_cast<int>(field - first) + delta + count) % count);
            activate(next);
            focus(next);
            return;
        }
    }

    NSEvent* key(NSEvent* event) {
        if (event.window != root.window || popup.visible()) return event;
        const auto code = event.keyCode;
        const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift);
        const auto found = std::ranges::find(buttons, root.window.firstResponder);
        const auto field = found == buttons.end() ? fieldCount : static_cast<Field>(found - buttons.begin());
        if (code == 48 && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) advance(field, modifiers != 0);
        else if (field == boundary && code == 125 && modifiers == NSEventModifierFlagOption) openChoices();
        else if (modifiers != 0) return event;
        else if (code == 53) window.finish(0);
        else if (field == boundary && (code == 36 || code == 76 || code == 118)) openChoices();
        else if (code == 36 || code == 76) activate(field == cancel ? cancel : ok);
        else if (field < fieldCount && code == 49) activate(field);
        else if (field < fieldCount && code >= 123 && code <= 126) nudge(field, code == 124 || code == 125 ? 1 : -1);
        else return event;
        return nil;
    }

    void paint(sequence::Painter& painter) const {
        painter.fill(bounds, 0xffefefef);
        for (std::size_t index = 0; index < groups.size(); ++index) paintPropertyFrame(painter, groups[index], groupTitles[index]);
        painter.paragraph(alignmentCaption, explanation, sequence::Font::caption, 11, aligned() ? 0xff000000 : 0xff808080);
        const auto first = root.window.firstResponder;
        for (const auto field : focusOrder) {
            const auto& face = faces[field];
            const auto* control = buttons[field];
            const auto& caption = captions[field];
            const auto focused = first == control;
            const auto textSize = classicDialogCaptionHeight(caption);
            switch (face.kind) {
            case Kind::check: paintPropertyCheck(painter, face.frame, caption, textSize, enabled(field), checked(field),
                control->pressed, focused); break;
            case Kind::radio: paintPropertyRadioButton(painter, face.frame, caption, textSize, enabled(field), checked(field),
                control->pressed, focused); break;
            case Kind::choice: {
                const auto value = choiceCaption();
                paintClassicCombo(painter, face.frame, {.caption = value, .textHeight = classicDialogCaptionHeight(value),
                    .focused = focused, .popupOpen = popup.visible()});
                break;
            }
            case Kind::button: paintClassicButton(painter, face.frame, {caption, textSize, true, false,
                control->pressed != NO, field == ok ? first != buttons[cancel] : focused, focused}); break;
            }
        }
    }

    SecondaryAuditionOptions options;
    const std::string title, explanation;
    const std::array<std::string, groups.size()> groupTitles;
    std::array<std::string, fieldCount> captions;
    std::array<ProducerClassicDialogButton*, fieldCount> buttons{};
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    std::vector<ClassicPopupItem> choices;
    id monitor = nil;
    ClassicChoicePopup popup;
    sequence::View surface;
    AppKitModalWindow window;
};

SecondaryAuditionWindow::SecondaryAuditionWindow(SecondaryAuditionOptions options, const Translate& translate)
    : impl_(std::make_unique<Impl>(options, translate)) {}

SecondaryAuditionWindow::~SecondaryAuditionWindow() = default;

bool SecondaryAuditionWindow::show(void* owner, Rect screenBounds, Apply apply) {
    auto* dialog = impl_.get();
    return dialog->window.show(hostForClassicDialog(static_cast<NSView*>(owner)), dialog->title.c_str(), width, height,
        [dialog](void* view) { return dialog->attach(static_cast<NSView*>(view)); }, [dialog] { dialog->detach(); },
        [dialog, apply = std::move(apply)](int result) { if (result == 1 && apply) apply(dialog->options); },
        AppKitModalCaption::system, screenBounds);
}

bool SecondaryAuditionWindow::active() const { return impl_->window.active(); }

bool SecondaryAuditionWindow::snapshot(const char* path) const {
    if (!impl_->window.visible()) return false;
    return impl_->popup.visible() ? impl_->popup.writePNG(path) : snapshotClassicDialogView(impl_->root, path);
}

}
