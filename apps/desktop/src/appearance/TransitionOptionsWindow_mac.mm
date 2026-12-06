#include "TransitionOptionsWindow.h"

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

@interface ProducerTransitionRadio : ProducerClassicExactButton
@end

@implementation ProducerTransitionRadio
- (NSString*)accessibilityRole { return NSAccessibilityRadioButtonRole; }
- (id)accessibilityValue { return @(self.state == NSControlStateValueOn); }
@end

@interface ProducerTransitionCombo : ProducerClassicDialogCombo {
@public
    BOOL expanded;
}
@end

@implementation ProducerTransitionCombo
- (BOOL)isAccessibilityExpanded { return expanded; }
@end

@interface ProducerTransitionNumberReadout : NSTextField
@end

@implementation ProducerTransitionNumberReadout
- (void)drawRect:(NSRect)dirty { (void)dirty; }
- (NSView*)hitTest:(NSPoint)point { (void)point; return nil; }
- (BOOL)isAccessibilityElement { return YES; }
- (NSString*)accessibilityRole { return NSAccessibilityTextFieldRole; }
- (NSString*)accessibilityTitle { return @"Custom"; }
- (id)accessibilityValue { return self.stringValue; }
- (BOOL)isAccessibilityEnabled { return NO; }
- (NSRect)accessibilityFrame { return [self.window convertRectToScreen:[self convertRect:self.bounds toView:nil]]; }
@end

namespace desktop {
namespace {
namespace engine = producer::engine;
using sequence::Rect;
enum class Kind { combo, check, radio, button, spin };
enum Control : std::size_t {
    marker, segmentDefault, boundary, bridge, pattern, anyTime, anyGrid, anyBeat, anyBarline,
    preserve, cutPrimary, cutAll, quick, prepared, entire, oneBar, modulate, toNothing,
    longPattern, entireAdditional, oneBarAdditional, customUp, customDown, ok, cancel, controlCount
};
struct Face {
    Rect frame;
    const char* title;
    Kind kind;
};
constexpr Rect bounds{0, 0, 459, 305}, markerFallback{17, 33, 185, 14}, alignMessage{27, 109, 176, 28},
    customLabel{330, 110, 47, 19}, customValue{377, 110, 42, 19};
constexpr std::array<Face, controlCount> faces{{
    {{17, 17, 187, 17}, "Transition at next marker", Kind::check},
    {{17, 47, 187, 17}, "Use Segment's Default", Kind::check},
    {{22, 68, 178, 18}, "Performance Boundary", Kind::combo},
    {{243, 28, 189, 19}, "Transition Segment", Kind::combo},
    {{243, 85, 189, 19}, "Transition Pattern", Kind::combo},
    {{38, 140, 168, 15}, "at any Time", Kind::radio},
    {{38, 155, 168, 15}, "on any Grid", Kind::radio},
    {{38, 170, 168, 15}, "on any Beat", Kind::radio},
    {{38, 185, 168, 15}, "on any Barline", Kind::radio},
    {{11, 212, 209, 15}, "Don't Cut Off", Kind::radio},
    {{11, 227, 209, 15}, "Don't Cut Off Secondary Segments", Kind::radio},
    {{11, 242, 209, 15}, "Cut Off (Regenerate 2ndary Segs)", Kind::radio},
    {{11, 263, 197, 15}, "Quick Response", Kind::radio},
    {{11, 278, 197, 15}, "After Prepare Time", Kind::radio},
    {{242, 135, 194, 15}, "Play Entire Pattern", Kind::radio},
    {{242, 150, 194, 15}, "Play 1 Bar of Pattern", Kind::radio},
    {{239, 170, 192, 17}, "Modulate", Kind::check},
    {{239, 188, 192, 17}, "Transition to Nothing", Kind::check},
    {{239, 208, 192, 17}, "Long", Kind::check},
    {{244, 225, 195, 15}, "Play Entire Additional Pattern", Kind::radio},
    {{244, 240, 195, 15}, "Play 1 Bar of Additional Pattern", Kind::radio},
    {{419, 110, 13, 10}, "Increase Custom", Kind::spin},
    {{419, 120, 13, 9}, "Decrease Custom", Kind::spin},
    {{213, 273, 88, 21}, "OK", Kind::button},
    {{358, 273, 88, 21}, "Cancel", Kind::button},
}};
constexpr std::array boundaries{"Immediate", "Grid", "Beat", "Barline", "Align to Beat", "Align to Barline",
    "Align to Segment", "End of Segment", "End of Segment Queue"};
constexpr std::array frames{Rect{13, 0, 197, 96}, Rect{17, 97, 195, 109}, Rect{230, 9, 214, 48}, Rect{230, 66, 214, 196}};
constexpr std::array frameTitles{"Performance Boundary", "Align Options", "Transition Segment", "Transition Pattern"};
constexpr std::array validStarts{engine::ValidStart::tick, engine::ValidStart::grid, engine::ValidStart::beat, engine::ValidStart::measure};
constexpr std::array cuts{engine::LaunchInvalidation::preserve, engine::LaunchInvalidation::cutPrimary, engine::LaunchInvalidation::cutAll};
constexpr std::array tabOrder{marker, bridge, segmentDefault, boundary, pattern, anyTime, anyGrid, anyBeat, anyBarline,
    preserve, cutPrimary, cutAll, quick, ok, cancel, prepared};

float labelHeight(std::string_view text, float japaneseHeight = 9) {
    auto* utf16 = [[[NSString alloc] initWithBytes:text.data() length:text.size() encoding:NSUTF8StringEncoding] autorelease];
    for (NSUInteger index = 0; index < utf16.length; ++index) {
        const auto ch = [utf16 characterAtIndex:index];
        if ((ch >= 0x3040 && ch <= 0x30ff) || (ch >= 0x3400 && ch <= 0x9fff) || (ch >= 0xf900 && ch <= 0xfaff)
            || (ch >= 0xff66 && ch <= 0xff9f)) return japaneseHeight;
    }
    return 11;
}

std::vector<ClassicPopupItem> choices(const std::vector<std::string>& labels) {
    std::vector<ClassicPopupItem> result;
    result.reserve(labels.size());
    for (std::size_t index = 0; index < labels.size(); ++index)
        result.push_back({static_cast<int>(index + 1), labels[index], labelHeight(labels[index], 10.6f), true});
    return result;
}
}

struct TransitionOptionsWindow::Impl {
    Impl(TransitionOptions value, std::vector<std::string> bridges, int currentBridge, const Translate& translated)
        : title(translated("Transition Options")), options(value), bridgeId(currentBridge),
          fallbackText(translated("If no markers, transition:")), alignmentText(translated("If no enter switchpoints\n(destination), switch:")),
          customText(translated("Custom:")),
          surface([this](auto& painter) { paint(painter); }, {.unavailableMessage = "Transition Options unavailable",
              .failureVariable = "PRODUCER_TRANSITION_OPTIONS_SURFACE_FAILURE", .surfaceName = "Transition Options",
              .stackBelowSubviews = true}) {
        for (std::size_t index = 0; index < frames.size(); ++index) frameCaptions[index] = translated(frameTitles[index]);
        std::vector<std::string> boundaryLabels;
        for (const auto* label : boundaries) boundaryLabels.push_back(translated(label));
        bridges.insert(bridges.begin(), translated("None"));
        lists = {choices(boundaryLabels), choices(bridges), choices({bridges.front()})};
        if (bridgeId < 1 || bridgeId > static_cast<int>(bridges.size())) bridgeId = 0;
        if (static_cast<std::size_t>(options.boundary) >= boundaries.size()) options.boundary = TransitionOptions::Boundary::barline;
        markerLabel = addClassicDialogLabel(root, markerFallback, fallbackText.c_str());
        addClassicDialogLabel(root, alignMessage, alignmentText.c_str());
        auto* customLabelView = addClassicDialogLabel(root, customLabel, customText.c_str());
        customLabelView.enabled = NO;
        auto* custom = [[ProducerTransitionNumberReadout alloc]
            initWithFrame:NSMakeRect(customValue.x, customValue.y, customValue.width, customValue.height)];
        custom.stringValue = @"100";
        custom.editable = custom.selectable = custom.enabled = NO;
        [root addSubview:custom];
        [custom release];
        for (std::size_t index = 0; index < faces.size(); ++index) addControl(static_cast<Control>(index), translated);
        const auto cut = std::ranges::find(cuts, options.cut);
        if (cut == cuts.end()) options.cut = engine::LaunchInvalidation::cutAll;
        const auto start = std::ranges::find(validStarts, options.validStart);
        if (start == validStarts.end()) options.validStart = engine::ValidStart::tick;
        refresh();
    }

    ~Impl() {
        window.close();
        [root release];
    }

    void addControl(Control field, const Translate& translated) {
        const auto& face = faces[field];
        captions[field] = field == ok || field == customUp || field == customDown ? face.title : translated(face.title);
        ProducerClassicDialogButton* button = nil;
        switch (face.kind) {
        case Kind::combo: {
            auto* combo = [ProducerTransitionCombo new];
            combo->selectedCaption = [this, field] { return selectedCaption(field); };
            combo->openOnMouseDown = [this, field] { openChoices(field, true); };
            button = combo;
            break;
        }
        case Kind::check: button = [ProducerClassicDialogCheckBox new]; break;
        case Kind::radio: button = [ProducerTransitionRadio new]; break;
        case Kind::button:
        case Kind::spin: button = [ProducerClassicExactButton new]; break;
        }
        button.frame = NSMakeRect(face.frame.x, face.frame.y, face.frame.width, face.frame.height);
        button.title = [NSString stringWithUTF8String:captions[field].c_str()];
        button.buttonType = NSButtonTypeMomentaryPushIn;
        button.focusRingType = NSFocusRingTypeNone;
        button.target = button;
        button.action = @selector(invoke:);
        button->redraw = [this, field] { surface.invalidate(faces[field].frame); };
        button->activate = [this, field] { activate(field); };
        [root addSubview:button];
        buttons[field] = button;
        [button release];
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
        if (openField) setExpanded(*openField, false);
        surface.detach();
        [root removeFromSuperview];
    }

    bool aligned() const { return !options.useDefault && TransitionOptions::isAligned(options.boundary); }

    void refresh() {
        if (aligned()) options.marker = false;
        markerLabel.hidden = !options.marker;
        buttons[marker].enabled = !aligned();
        buttons[boundary].enabled = !options.useDefault;
        buttons[bridge].enabled = buttons[pattern].enabled = !aligned();
        for (auto index = anyTime; index <= anyBarline; index = static_cast<Control>(index + 1)) buttons[index].enabled = aligned();
        for (auto index = preserve; index <= prepared; index = static_cast<Control>(index + 1)) buttons[index].enabled = !options.useDefault;
        for (auto index = entire; index <= customDown; index = static_cast<Control>(index + 1)) buttons[index].enabled = NO;
        for (auto index = marker; index <= prepared; index = static_cast<Control>(index + 1)) {
            auto* button = buttons[index];
            const auto state = checked(index) ? NSControlStateValueOn : NSControlStateValueOff;
            if (button.state != state) {
                button.state = state;
                NSAccessibilityPostNotification(button, NSAccessibilityValueChangedNotification);
            }
        }
        surface.invalidate(bounds);
    }

    bool checked(Control field) const {
        if (field == marker) return options.marker;
        if (field == segmentDefault) return options.useDefault;
        if (field >= anyTime && field <= anyBarline) return validStarts[field - anyTime] == options.validStart;
        if (field >= preserve && field <= cutAll) return cuts[field - preserve] == options.cut;
        return field == (options.prepare ? prepared : quick);
    }

    int selected(Control field) const {
        if (field == boundary) return static_cast<int>(options.boundary) + 1;
        if (field == bridge) return bridgeId;
        return 1;
    }

    std::string selectedCaption(Control field) const {
        const auto id = selected(field);
        return id > 0 ? lists[field - boundary][static_cast<std::size_t>(id - 1)].caption : std::string{};
    }

    void updateChoice(Control field, int id) {
        if (field == boundary) options.boundary = static_cast<TransitionOptions::Boundary>(id - 1);
        if (field == bridge) bridgeId = id;
        NSAccessibilityPostNotification(buttons[field], NSAccessibilityValueChangedNotification);
        refresh();
    }

    void setExpanded(Control field, bool expanded) {
        static_cast<ProducerTransitionCombo*>(buttons[field])->expanded = expanded;
        openField = expanded ? std::optional(field) : std::nullopt;
        NSAccessibilityPostNotification(buttons[field], NSAccessibilityLayoutChangedNotification);
        surface.invalidate(faces[field].frame);
    }

    void openChoices(Control field, bool fromMouseDown = false) {
        if (popup.visible() || !buttons[field].enabled) return;
        const auto& items = lists[field - boundary];
        const auto frame = faces[field].frame;
        int width = static_cast<int>(frame.width);
        for (const auto& item : items)
            width = std::max(width, 4 + static_cast<int>(std::ceil(sequence::measureText(item.caption, sequence::Font::caption, item.textHeight))));
        ClassicPopupOptions settings{frame, 11, width, selected(field), 0xff0066b8, "PRODUCER_COMBO_POPUP_SURFACE_FAILURE"};
        settings.accessibilityLabel = captions[field];
        settings.openedOnMouseDown = fromMouseDown;
        if (popup.open(root, settings, items, [this, field](int id) {
            setExpanded(field, false);
            if (id > 0) updateChoice(field, id);
            focus(field);
        })) setExpanded(field, true);
    }

    void focus(Control field) { [root.window makeFirstResponder:buttons[field]]; }

    void advance(Control field, bool backwards) {
        const auto found = std::ranges::find(tabOrder, field);
        const auto size = static_cast<std::ptrdiff_t>(tabOrder.size());
        auto index = found == tabOrder.end() ? (backwards ? 0 : -1) : found - tabOrder.begin();
        do { index = (index + size + (backwards ? -1 : 1)) % size; }
        while (!buttons[tabOrder[static_cast<std::size_t>(index)]].enabled);
        focus(tabOrder[static_cast<std::size_t>(index)]);
    }

    void activate(Control field) {
        if (field == ok || field == cancel) { window.finish(field == ok ? 1 : 0); return; }
        if (faces[field].kind == Kind::combo) { openChoices(field); return; }
        if (field == marker) options.marker = !options.marker;
        else if (field == segmentDefault) options.useDefault = !options.useDefault;
        else if (field >= anyTime && field <= anyBarline) options.validStart = validStarts[field - anyTime];
        else if (field >= preserve && field <= cutAll) options.cut = cuts[field - preserve];
        else if (field == quick || field == prepared) options.prepare = field == prepared;
        refresh();
    }

    void nudge(Control field, int delta) {
        if (faces[field].kind == Kind::combo) {
            const auto size = static_cast<int>(lists[field - boundary].size());
            updateChoice(field, std::clamp(selected(field) + delta, 1, size));
        } else if (faces[field].kind == Kind::radio) {
            const auto first = field <= anyBarline ? anyTime : field <= cutAll ? preserve : quick;
            const auto last = field <= anyBarline ? anyBarline : field <= cutAll ? cutAll : prepared;
            const auto size = static_cast<int>(last - first + 1);
            const auto next = static_cast<Control>(first + (static_cast<int>(field - first) + delta + size) % size);
            focus(next);
            activate(next);
        }
    }

    NSEvent* key(NSEvent* event) {
        if (event.window != root.window || popup.visible()) return event;
        const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift);
        const auto code = event.keyCode;
        const auto found = std::ranges::find(buttons, root.window.firstResponder);
        const auto field = static_cast<Control>(found - buttons.begin());
        const bool combo = field < controlCount && faces[field].kind == Kind::combo;
        if (code == 48 && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) advance(field, modifiers != 0);
        else if (modifiers == NSEventModifierFlagCommand && code == 13) window.finish(0);
        else if (code == 125 && modifiers == NSEventModifierFlagOption && combo) openChoices(field);
        else if (modifiers != 0) return event;
        else if (code == 53) window.finish(0);
        else if (combo && (code == 36 || code == 76 || code == 118)) openChoices(field);
        else if (code == 36 || code == 76) window.finish(field == cancel ? 0 : 1);
        else if (field < controlCount && code == 49) activate(field);
        else if (field < controlCount && code >= 123 && code <= 126
            && (faces[field].kind == Kind::radio || faces[field].kind == Kind::combo)) nudge(field, code == 124 || code == 125 ? 1 : -1);
        else return event;
        return nil;
    }

    void paint(sequence::Painter& painter) const {
        painter.fill(bounds, 0xffefefef);
        for (std::size_t index = 0; index < frames.size(); ++index) paintPropertyFrame(painter, frames[index], frameCaptions[index]);
        if (options.marker) painter.text(markerFallback, fallbackText, sequence::Font::caption, 11, 0xff000000);
        painter.paragraph(alignMessage, alignmentText, sequence::Font::caption, 11, aligned() ? 0xff000000 : 0xff808080);
        painter.text(customLabel, customText, sequence::Font::caption, 11, 0xff808080);
        painter.fill(customValue, 0xffeeeeee);
        paintInsetTextFrame(painter, customValue, false);
        painter.text({customValue.x + 3, customValue.y, customValue.width - 3, customValue.height}, "100",
            sequence::Font::caption, 10, 0xff969696);
        const auto first = root.window.firstResponder;
        for (std::size_t index = 0; index < faces.size(); ++index) {
            const auto field = static_cast<Control>(index);
            const auto& face = faces[index];
            const auto* button = buttons[index];
            const auto& caption = captions[index];
            const auto enabled = button.enabled != NO;
            const auto down = button->pressed != NO;
            const auto focused = first == button;
            switch (face.kind) {
            case Kind::combo: {
                auto value = selectedCaption(field);
                const auto height = labelHeight(value, 10.6f);
                paintClassicCombo(painter, face.frame, {.caption = std::move(value), .textHeight = height,
                    .background = enabled ? 0xffffffffu : 0xfff0f0f0u, .arrowInk = enabled ? 0xff000000u : 0xff808080u,
                    .enabled = enabled, .focused = enabled && focused, .popupOpen = openField == field});
                break;
            }
            case Kind::check: paintPropertyCheck(painter, face.frame, caption, labelHeight(caption), enabled,
                checked(field), down, focused); break;
            case Kind::radio: paintPropertyRadioButton(painter, face.frame, caption, labelHeight(caption), enabled,
                checked(field), down, focused); break;
            case Kind::button: paintClassicButton(painter, face.frame, {caption, labelHeight(caption), enabled, false,
                down, field == cancel ? focused : first != buttons[cancel], focused}); break;
            case Kind::spin: paintPropertySpin(painter, face.frame, field == customUp, enabled, down); break;
            }
        }
    }

    const std::string title;
    TransitionOptions options;
    int bridgeId;
    std::array<std::string, 4> frameCaptions;
    std::array<std::string, controlCount> captions;
    const std::string fallbackText, alignmentText, customText;
    std::array<std::vector<ClassicPopupItem>, 3> lists;
    std::optional<Control> openField;
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    NSTextField* markerLabel = nil;
    std::array<ProducerClassicDialogButton*, controlCount> buttons{};
    id monitor = nil;
    ClassicChoicePopup popup;
    sequence::View surface;
    AppKitModalWindow window;
};

TransitionOptionsWindow::TransitionOptionsWindow(TransitionOptions options, std::vector<std::string> bridges, int bridgeId,
    const Translate& translate) : impl_(std::make_unique<Impl>(options, std::move(bridges), bridgeId, translate)) {}

TransitionOptionsWindow::~TransitionOptionsWindow() = default;

bool TransitionOptionsWindow::show(void* owner, Finish done) {
    auto* content = impl_.get();
    return content->window.show(owner, content->title.c_str(), static_cast<int>(bounds.width), static_cast<int>(bounds.height),
        [content](void* anchor) { return content->attach(static_cast<NSView*>(anchor)); },
        [content] { content->detach(); }, [content, done = std::move(done)](int result) {
            if (result == 1) done(content->options, content->aligned() ? 1 : content->bridgeId);
        }, AppKitModalCaption::system);
}

bool TransitionOptionsWindow::isVisible() const { return impl_->window.visible(); }

bool TransitionOptionsWindow::snapshot(const char* path) const {
    return isVisible() && (impl_->popup.visible() ? impl_->popup.writePNG(path) : snapshotClassicDialogView(impl_->root, path));
}

}
