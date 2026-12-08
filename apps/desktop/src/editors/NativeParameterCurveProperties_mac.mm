#include "NativeParameterCurveProperties.h"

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
constexpr float contentHeight = 430;
constexpr std::array standardWidths{56.0f, 48.0f, 138.0f, 42.0f};
constexpr std::array flipFrames{Region{4, 402, 113, 24}, Region{121, 402, 113, 24}};
NSRect native(Region rect) { return NSMakeRect(rect.x, rect.y, rect.width, rect.height); }
NSString* native(const std::string& caption) { return [NSString stringWithUTF8String:caption.c_str()]; }

}

@interface ProducerParameterCurveView : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerParameterCurveView
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

@interface ProducerParameterCurveChoice : ProducerClassicDialogChoice
@end

@implementation ProducerParameterCurveChoice
- (BOOL)accessibilityPerformPress {
    if (!self.enabled || !activate) return NO;
    [self invoke:self];
    return YES;
}
@end

namespace desktop {

struct NativeParameterCurveProperties::Impl {
    Labels labels;
    State state;
    Actions actions;
    std::function<bool(Key)> command;
    ProducerParameterCurveView* root = [ProducerParameterCurveView new];
    std::array<ProducerClassicExactButton*, 4> tabs{};
    std::array<Region, 4> tabFrames{};
    std::array<NSTextField*, 7> captions{};
    NSTextField* notice = nil;
    std::array<std::unique_ptr<ClassicTextInput>, 5> fields;
    std::array<ProducerClassicDialogChoice*, 2> choices{};
    std::array<ProducerClassicExactButton*, 2> flips{};
    ClassicVerticalScrollArea scroll{[this] { scrolled(); }, labels.scrollbar};
    ClassicChoicePopup popup;
    Region bounds{}, body{};
    id keyboard = nil;
    double lastOffset = 0;
    bool updating = false;
    sequence::View frame{[this](auto& p) { paintFrame(p); }, {
        .unavailableMessage = "Parameter Curve Properties unavailable",
        .failureVariable = "PRODUCER_PARAMETER_CURVE_PROPERTIES_SURFACE_FAILURE",
        .surfaceName = "Parameter Curve Properties", .stackBelowSubviews = true}};
    sequence::View content{[this](auto& p) { paintBody(p); }, {
        .surfaceName = "Parameter Curve Properties body", .stackBelowSubviews = true}};

    Impl(Labels config, Actions handlers, std::function<bool(Key)> dispatch)
        : labels(std::move(config)), actions(std::move(handlers)), command(std::move(dispatch)) {
        float x = 7;
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto& caption = labels.tabs[i];
            const auto height = classicDialogCaptionHeight(caption, 12, propertyTabJapaneseHeight);
            const auto measured = std::ceil(sequence::measureText(caption, sequence::Font::caption, height)) + 15;
            const auto width = std::max(42.0f, height == 12.0f ? standardWidths[i] : measured);
            tabFrames[i] = {x, 9, width, 23};
            x += width;
            tabs[i] = button([ProducerClassicExactButton new], root, caption, [this, i] { openTab(i); });
            tabs[i].frame = native(tabFrames[i]);
        }
        tabs[0].state = NSControlStateValueOn;
        [tabs[0] setAccessibilitySelected:YES];
        auto* document = static_cast<NSView*>(scroll.documentView());
        notice = addClassicDialogLabel(document, {}, "");
        for (std::size_t i = 0; i < captions.size(); ++i)
            captions[i] = addClassicDialogLabel(document, {}, labels.fields[i].c_str());
        for (std::size_t i = 0; i < fields.size(); ++i) {
            fields[i] = std::make_unique<ClassicTextInput>(labels.fields[i], "", ClassicTextInput::Actions{
                .submit = [this, i](const auto& value) { submit(i, value); },
                .cancel = [this, i](bool restore) { if (restore) fields[i]->setText(state.text[i]); },
                .tab = [this, i](bool backwards) { focusNext(static_cast<int>(i), backwards); }},
                ClassicTextInput::Style{.textInset = {2, 0}, .editingInset = {1, 0}});
        }
        for (std::size_t i = 0; i < choices.size(); ++i) {
            auto* choice = button([ProducerParameterCurveChoice new], document, labels.fields[fields.size() + i],
                [this, i] { openChoice(i, false); });
            choice->selectedCaption = [this, i] { return state.choices[i]; };
            choice->openOnMouseDown = [this, i] { openChoice(i, true); };
            choices[i] = choice;
            flips[i] = button([ProducerClassicExactButton new], document, labels.flips[i], [this, i] {
                if (!updating && state.canFlip[i] && actions.flip) actions.flip(i == 1);
            });
            flips[i].frame = native(flipFrames[i]);
        }
        root->layout = [this] { layout(); };
    }

    ~Impl() {
        detach();
        root->layout = {};
        [root release];
    }

    template <typename Button>
    Button* button(Button* control, NSView* parent, const std::string& title, std::function<void()> action) {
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

    const std::string& caption(std::size_t i) const {
        return i < labels.referenceFields.size() && !state.musicalTime ? labels.referenceFields[i] : labels.fields[i];
    }

    Region labelFrame(std::size_t i) const { return {1, 52 + 50 * static_cast<float>(i), bounds.width - 34, 18}; }
    Region fieldFrame(std::size_t i) const {
        const auto label = labelFrame(i);
        return {label.x + 3, label.y + 19, label.width - 6, 24};
    }
    Region noticeFrame() const { return {5, 2, bounds.width - 38, 46}; }

    void submit(std::size_t i, const std::string& value) {
        if (updating || !root.window.isVisible || !state.editable[i] || value == state.text[i] || !actions.edit) return;
        actions.edit(i, value);
        if (root.superview) fields[i]->setText(state.text[i]);
    }

    void openTab(std::size_t i) {
        if (i != 0 && actions.openTab) actions.openTab(i);
        else focusNext(-1, false);
    }

    void update(State next, bool reset) {
        updating = true;
        if (reset || !next.choicesEditable) closeChoices();
        if (reset) scroll.scrollTo(0);
        for (std::size_t i = 0; i < fields.size(); ++i)
            if (reset || state.text[i] != next.text[i] || !fields[i]->focused()) fields[i]->setText(next.text[i]);
        state = std::move(next);
        notice.stringValue = native(state.notice);
        notice.hidden = state.notice.empty();
        for (std::size_t i = 0; i < captions.size(); ++i) captions[i].stringValue = native(caption(i));
        for (std::size_t i = 0; i < fields.size(); ++i) {
            fields[i]->setTitle(caption(i));
            fields[i]->setEditable(state.editable[i]);
        }
        for (std::size_t i = 0; i < choices.size(); ++i) choices[i].enabled = canChoose(i);
        for (std::size_t i = 0; i < flips.size(); ++i) {
            flips[i].hidden = !state.showFlip;
            flips[i].enabled = state.canFlip[i];
        }
        updating = false;
        redraw();
    }

    bool canChoose(std::size_t i) const { return state.choicesEditable && (i == 0 || state.modeEditable); }

    void openChoice(std::size_t i, bool mouseDown) {
        if (!canChoose(i) || popup.visible()) return;
        std::vector<ClassicPopupItem> items;
        const auto fill = [&](const auto& values) {
            for (std::size_t row = 0; row < values.size(); ++row) {
                const auto& name = values[row];
                items.push_back({static_cast<int>(row) + 1, name, classicDialogCaptionHeight(name, 12, 12.9f), true});
            }
        };
        if (i == 0) fill(labels.shapes);
        else fill(labels.modes);
        const auto known = static_cast<int>(items.size());
        if (state.selected[i] > known) {
            const auto& text = state.choices[i];
            items.push_back({state.selected[i], text, classicDialogCaptionHeight(text, 12, 12.9f), true});
        }
        const auto field = fieldFrame(fields.size() + i);
        const auto visibleTop = scroll.offset();
        if (!mouseDown && (field.y >= visibleTop + scroll.viewport().height || field.bottom() <= visibleTop))
            reveal(field);
        [root.window makeFirstResponder:choices[i]];
        if (popup.open(scroll.documentView(), {.anchor = field, .rowHeight = 22, .minimumWidth = static_cast<int>(field.width),
            .selectedId = state.selected[i], .selectionColour = 0xff2d91e8,
            .failureVariable = "PRODUCER_COMBO_POPUP_SURFACE_FAILURE", .style = ClassicPopupStyle::compactMenu,
            .accessibilityLabel = labels.fields[fields.size() + i], .alignSelectionWithAnchor = true,
            .clipAlignedMenuAtScreenBottom = true, .openedOnMouseDown = mouseDown}, std::move(items), [this, i, known](int id) {
                [choices[i] setChoiceExpanded:NO];
                if (id > 0 && id <= known && actions.choose) actions.choose(i, id);
                if (root.window) [root.window makeFirstResponder:choices[i]];
                redraw();
            })) [choices[i] setChoiceExpanded:YES];
        redraw();
    }

    void closeChoices() {
        popup.close();
        for (auto* choice : choices) [choice setChoiceExpanded:NO];
    }

    void scrolled() {
        const auto offset = scroll.offset();
        if (offset != lastOffset) closeChoices();
        lastOffset = offset;
        frame.invalidate(bounds);
    }

    void reveal(Region region) {
        const auto offset = scroll.offset();
        const auto height = scroll.viewport().height;
        if (region.y < offset) scroll.scrollTo(region.y);
        else if (region.bottom() > offset + height) scroll.scrollTo(region.bottom() - height);
    }

    bool focusControl(int index) {
        const auto slot = static_cast<std::size_t>(index);
        if (slot < fields.size()) {
            if (!state.editable[slot]) return false;
            reveal(fieldFrame(slot));
            fields[slot]->focus();
        } else if (slot < captions.size()) {
            if (!canChoose(slot - fields.size())) return false;
            reveal(fieldFrame(slot));
            [root.window makeFirstResponder:choices[slot - fields.size()]];
        } else {
            const auto flip = slot - captions.size();
            if (!state.showFlip || !state.canFlip[flip]) return false;
            reveal(flipFrames[flip]);
            [root.window makeFirstResponder:flips[flip]];
        }
        return true;
    }

    void focusNext(int index, bool backwards) {
        const int count = static_cast<int>(captions.size() + flips.size());
        const int step = backwards ? -1 : 1;
        for (int next = index + step; next >= 0 && next < count; next += step)
            if (focusControl(next)) return;
        [root.window makeFirstResponder:tabs[0]];
    }

    void layout() {
        if (!root.window) return;
        bounds = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        scroll.setFrame({8, 32, bounds.width - 16, std::max(1.0f, bounds.height - 40)}, contentHeight);
        body = {0, 0, scroll.viewport().width, contentHeight};
        auto* document = static_cast<NSView*>(scroll.documentView());
        frame.attach(root, bounds);
        content.attach(document, body);
        notice.frame = native(noticeFrame());
        for (std::size_t i = 0; i < captions.size(); ++i)
            captions[i].frame = NSInsetRect(native(labelFrame(i)), 1, 1);
        for (std::size_t i = 0; i < fields.size(); ++i)
            fields[i]->attach(document, fieldFrame(i), {}, ClassicTextInput::Host::peer);
        for (std::size_t i = 0; i < choices.size(); ++i) choices[i].frame = native(fieldFrame(fields.size() + i));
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
        const auto selected = root.window.firstResponder;
        if (!(shift || control || option || shortcut)) {
            for (std::size_t i = 0; i < choices.size(); ++i) {
                if (selected != choices[i]) continue;
                if (key == '\r' || key == NSEnterCharacter || key == ' ' || key == NSDownArrowFunctionKey) {
                    openChoice(i, false);
                    return true;
                }
            }
            if (selected == tabs[0] && key == NSRightArrowFunctionKey) {
                openTab(1);
                return true;
            }
        }
        if (!(control || option || shortcut) && (key == '\t' || key == NSBackTabCharacter)) {
            const bool backwards = shift || key == NSBackTabCharacter;
            if (selected == tabs[0]) {
                focusNext(backwards ? static_cast<int>(captions.size() + flips.size()) : -1, backwards);
                return true;
            }
            for (std::size_t i = 0; i < choices.size(); ++i) if (selected == choices[i]) {
                focusNext(static_cast<int>(fields.size() + i), backwards);
                return true;
            }
            for (std::size_t i = 0; i < flips.size(); ++i) if (selected == flips[i]) {
                focusNext(static_cast<int>(captions.size() + i), backwards);
                return true;
            }
        }
        if (!command || (key != NSF1FunctionKey && key != NSF11FunctionKey &&
            ((!shortcut && key != 0x1b) || std::ranges::any_of(fields, [](const auto& input) { return input->focused(); }))))
            return false;
        return command({key, shift, control, option, shortcut});
    }

    void* attach(NSView* host) {
        if (root.superview != host) {
            root.frame = host.bounds;
            root.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
            [host addSubview:root];
        }
        scroll.attach(root);
        if (!keyboard) keyboard = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return handleKey(event) ? nil : event; }];
        layout();
        return tabs[0];
    }

    void detach() {
        updating = true;
        if (keyboard) [NSEvent removeMonitor:std::exchange(keyboard, nil)];
        closeChoices();
        scroll.stopTracking();
        for (auto& input : fields) input->detach(false);
        content.detach();
        frame.detach();
        [root removeFromSuperview];
        updating = false;
    }

    void redraw() {
        frame.invalidate(bounds);
        content.invalidate(body);
    }

    void paintFrame(sequence::Painter& p) const {
        paintPropertyPage(p, {7, 32, bounds.width - 14, bounds.height - 36});
        p.fill({7, 31, bounds.width - 14, 1}, 0xffffffff);
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto& name = labels.tabs[i];
            paintPropertyTab(p, tabFrames[i], {name, classicDialogCaptionHeight(name, 12, propertyTabJapaneseHeight),
                6, i == 0, true, tabs[i]->pressed == YES, root.window.firstResponder == tabs[i], false});
        }
        scroll.paintBar(p);
    }

    void paintBody(sequence::Painter& p) const {
        if (!state.notice.empty())
            p.paragraph(noticeFrame(), state.notice, sequence::Font::caption, 12, 0xff000000, sequence::TextAlignment::left);
        for (std::size_t i = 0; i < captions.size(); ++i)
            p.text(labelFrame(i), caption(i), sequence::Font::caption, classicDialogCaptionHeight(caption(i), 12, 11),
                0xff000000, sequence::TextAlignment::left, 0.7f, true);
        for (std::size_t i = 0; i < choices.size(); ++i)
            paintClassicCombo(p, fieldFrame(fields.size() + i), {.caption = state.choices[i],
                .textHeight = classicDialogCaptionHeight(state.choices[i], 15, 12.9f),
                .enabled = canChoose(i),
                .focused = root.window.firstResponder == choices[i], .popupOpen = popup.visible() &&
                    root.window.firstResponder == choices[i], .highlightFocusedValue = false, .textInset = 4});
        if (!state.showFlip) return;
        for (std::size_t i = 0; i < flips.size(); ++i)
            paintClassicButton(p, flipFrames[i], {.label = labels.flips[i],
                .labelHeight = classicDialogCaptionHeight(labels.flips[i], 12, 9), .enabled = state.canFlip[i],
                .hovered = flips[i]->hovered == YES, .pressed = flips[i]->pressed == YES,
                .focused = root.window.firstResponder == flips[i]});
    }
};

NativeParameterCurveProperties::NativeParameterCurveProperties(Labels labels, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions),
        [this](Key key) { return commandKey && commandKey(key); })) {}
NativeParameterCurveProperties::~NativeParameterCurveProperties() = default;
void NativeParameterCurveProperties::update(State state, bool reset) { impl_->update(std::move(state), reset); }
bool NativeParameterCurveProperties::snapshotChoices(const char* path) const {
    return impl_->popup.visible() && impl_->popup.writePNG(path);
}
void* NativeParameterCurveProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativeParameterCurveProperties::detach() { impl_->detach(); }

}
