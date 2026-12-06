#include "NativeDocumentInfoProperties.h"

#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/ClassicVerticalScrollArea.h"
#include "../appearance/PropertyFrame.h"
#include "../appearance/ScriptSourceInput.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace {
using Region = desktop::sequence::Rect;
NSRect native(Region bounds) { return NSMakeRect(bounds.x, bounds.y, bounds.width, bounds.height); }
NSString* native(const std::string& title) { return [NSString stringWithUTF8String:title.c_str()]; }
Region viewBounds(NSView* view) {
    const auto bounds = view.frame;
    return {static_cast<float>(bounds.origin.x), static_cast<float>(bounds.origin.y),
        static_cast<float>(bounds.size.width), static_cast<float>(bounds.size.height)};
}
}

@interface ProducerDocumentInfoView : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerDocumentInfoView
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

namespace desktop {

struct NativeDocumentInfoProperties::Impl {
    Labels labels;
    Actions actions;
    std::function<bool(Key)> command;
    State state;
    ProducerDocumentInfoView* root = [ProducerDocumentInfoView new];
    std::vector<ProducerClassicExactButton*> tabs;
    std::vector<Region> tabFrames;
    std::array<NSTextField*, 3> captions{};
    NSTextField* version = nil;
    NSTextField* informationLabel = nil;
    NSTextField* notice = nil;
    std::array<NSTextField*, 2> readoutLabels{};
    std::array<std::unique_ptr<ClassicTextInput>, information> fields;
    std::array<std::unique_ptr<ClassicTextInput>, 2> readouts;
    std::unique_ptr<ScriptSourceInput> notes;
    ProducerClassicExactButton* guid = nil;
    Region bounds{}, body{}, guidFrame{}, notesFrame{}, noticeFrame{};
    std::array<Region, information> fieldFrames{};
    std::array<Region, 2> readoutFrames{};
    ClassicVerticalScrollArea scroll{[this] { scrolled(); }, labels.scrollbar, {}, 0, 18};
    bool updating = false;
    id keyboard = nil;
    sequence::View frame{[this](auto& p) { paintFrame(p); }, {
        .unavailableMessage = "Document information unavailable", .failureVariable = "PRODUCER_DOCUMENT_INFO_SURFACE_FAILURE",
        .surfaceName = "Document information", .stackBelowSubviews = true}};
    sequence::View content{[this](auto& p) { paintBody(p); }, {
        .surfaceName = "Document information body", .stackBelowSubviews = true}};

    Impl(Labels config, Actions handlers, std::function<bool(Key)> dispatch)
        : labels(std::move(config)), actions(std::move(handlers)), command(std::move(dispatch)) {
        tabFrames.resize(labels.tabs.size());
        for (std::size_t i = 0; i < labels.tabs.size(); ++i)
            tabs.push_back(button(root, labels.tabs[i].title, [this, i] { openTab(i, false); }));
        tabs[labels.infoTab].state = NSControlStateValueOn;
        [tabs[labels.infoTab] setAccessibilitySelected:YES];

        auto* parent = static_cast<NSView*>(scroll.documentView());
        for (std::size_t i = 0; i < captions.size(); ++i)
            captions[i] = addClassicDialogLabel(parent, {}, labels.fields[i].c_str());
        version = addClassicDialogLabel(parent, {}, labels.version.c_str());
        informationLabel = addClassicDialogLabel(parent, {}, labels.fields[information].c_str());
        notice = addClassicDialogLabel(parent, {}, "");

        for (std::size_t i = 0; i < fields.size(); ++i) {
            ClassicTextInput::Actions input{
                .submit = [this, i](auto value) { submit(i, std::move(value)); },
                .cancel = [this, i](bool restore) { if (restore) fields[i]->setText(state.text[i]); },
                .tab = [this, i](bool backwards) { focusNext(static_cast<int>(i), backwards); }};
            if (i == subject) input.blur = input.submit;
            fields[i] = std::make_unique<ClassicTextInput>(labels.fields[i], "", std::move(input),
                ClassicTextInput::Style{.size = 10.5f, .textInset = {2, 0}, .editingInset = {1, 0}});
        }
        notes = std::make_unique<ScriptSourceInput>(ScriptSourceInput::Actions{
            .submit = [this] { submit(information, notes->text()); },
            .cancel = [this] { notes->setText(state.text[information]); },
            .tab = [this](bool backwards) { focusNext(static_cast<int>(information)+1, backwards); return true; }},
            ScriptSourceInput::Style{labels.fields[information], true, "Command-Return commits. Escape restores."});
        if (labels.editableGuid) guid = button(parent, labels.editGuid, [this] { if (actions.editGuid) actions.editGuid(); });
        else {
            const std::array names{labels.guid, labels.file};
            for (std::size_t i = 0; i < names.size(); ++i) {
                readoutLabels[i] = addClassicDialogLabel(parent, {}, names[i].c_str());
                readouts[i] = std::make_unique<ClassicTextInput>(names[i], "", ClassicTextInput::Actions{
                    .tab = [this, i](bool backwards) { focusNext(static_cast<int>(information + i * 2), backwards); }},
                    ClassicTextInput::Style{.size = 10.5f, .textInset = {2, 0}, .editingInset = {1, 0},
                        .editable = false, .showEndWhenClipped = i == 1});
            }
        }
        root->layout = [this] { layout(); };
    }

    ~Impl() {
        detach();
        root->layout = {};
        [root release];
    }

    ProducerClassicExactButton* button(NSView* parent, const std::string& title, std::function<void()> activate) {
        auto* result = [ProducerClassicExactButton new];
        result.title = native(title);
        result.buttonType = NSButtonTypeMomentaryPushIn;
        result.focusRingType = NSFocusRingTypeNone;
        result.target = result;
        result.action = @selector(invoke:);
        result->activate = std::move(activate);
        result->redraw = [this] { redraw(); };
        [parent addSubview:result];
        [result release];
        return result;
    }

    void openTab(std::size_t tab, bool keepTabFocus) {
        if (tab == labels.infoTab) focusNext(-1, false);
        else if (actions.openTab) actions.openTab(tab, keepTabFocus);
    }

    void submit(std::size_t field, std::string value) {
        if (updating || !root.window.isVisible || value == state.text[field] || !actions.edit) return;
        if (field >= firstVersion && field < information && !state.validVersion) return;
        actions.edit(field, value);
        if (!root.superview) return;
        if (field == information) notes->setText(state.text[field]);
        else fields[field]->setText(state.text[field]);
    }

    void update(State next, bool reset) {
        const auto previous = std::exchange(state, std::move(next));
        updating = true;
        for (std::size_t i = 0; i < fields.size(); ++i) {
            if (reset || previous.text[i] != state.text[i] || !fields[i]->focused()) fields[i]->setText(state.text[i]);
            if (i >= firstVersion) fields[i]->setEditable(state.validVersion);
        }
        if (reset || previous.text[information] != state.text[information] || !notes->focused()) notes->setText(state.text[information]);
        if (!labels.editableGuid) {
            readouts[0]->setText(state.guid);
            readouts[1]->setText(state.file);
        }
        notice.stringValue = native(state.notice);
        notice.hidden = state.notice.empty();
        if (reset) scroll.scrollTo(0);
        updating = false;
        layout();
    }

    void reveal(Region region) {
        const auto offset = scroll.offset();
        const auto height = scroll.viewport().height;
        if (region.y < offset) scroll.scrollTo(region.y);
        else if (region.bottom() > offset + height) scroll.scrollTo(region.bottom() - height);
    }

    void scrolled() {
        frame.invalidate(bounds);
        if (!notes || !root.window || notesFrame.empty()) return;
        const auto visible = scroll.viewport();
        const Region note{visible.x + notesFrame.x, visible.y + notesFrame.y - static_cast<float>(scroll.offset()),
            notesFrame.width, notesFrame.height};
        if (note.intersect(visible).empty()) notes->detach();
        // Keep the multiline input's own AX frame independent of the page's scroll view.
        else notes->attach(root, note, visible, ScriptSourceInput::Host::peer);
    }

    bool focusControl(int position) {
        if (position < static_cast<int>(information)) {
            if (position >= static_cast<int>(firstVersion) && !state.validVersion) return false;
            reveal(fieldFrames[static_cast<std::size_t>(position)]);
            return fields[static_cast<std::size_t>(position)]->focus();
        }
        if (position == static_cast<int>(information)) {
            if (!guid) {
                reveal(readoutFrames[0]);
                return readouts[0]->focus();
            }
            reveal(guidFrame);
            return [root.window makeFirstResponder:guid];
        }
        if (position == static_cast<int>(textFields) + 1) {
            reveal(readoutFrames[1]);
            return readouts[1]->focus();
        }
        reveal(notesFrame);
        notes->focus();
        return notes->focused();
    }

    void focusNext(int position, bool backwards) {
        const auto step = backwards ? -1 : 1;
        const auto last = static_cast<int>(textFields) + (guid ? 0 : 1);
        for (auto i = position + step; i >= 0 && i <= last; i += step)
            if (focusControl(i)) return;
        [root.window makeFirstResponder:tabs[labels.infoTab]];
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

        const float inset = labels.arrowNavigation ? 11 : 8;
        const Region area{inset, 32, bounds.width - 2 * inset, std::max(1.0f, bounds.height - 32 - inset)};
        const auto width = area.width - 18;
        const auto labelFrame = [](float y) { return Region{1, y, 74, 24}; };
        for (std::size_t i = 0; i < captions.size(); ++i) {
            const auto y = 6 + 30 * static_cast<float>(i);
            captions[i].frame = NSInsetRect(native(labelFrame(y)), 1, 1);
            fieldFrames[i] = {77, y, width - 76, 24};
        }
        constexpr float versionY = 96;
        version.frame = NSInsetRect(native(labelFrame(versionY)), 1, 1);
        const bool fitGuid = labels.editableGuid && width >= 344;
        const auto cell = std::clamp(std::floor((width - 76 - (fitGuid ? 108 : 0)) / 4), 36.0f, 48.0f);
        for (std::size_t i = firstVersion; i < fields.size(); ++i)
            fieldFrames[i] = {77 + static_cast<float>(i - firstVersion) * cell, versionY, cell - 4, 24};
        if (guid) {
            guidFrame = {fitGuid ? width - 101 : 77, fitGuid ? versionY : versionY + 30, 102, 24};
            guid.frame = native(guidFrame);
        }

        const auto infoY = versionY + (guid ? (fitGuid ? 30 : 60) : 80);
        informationLabel.frame = NSInsetRect(native(labelFrame(infoY)), 1, 1);
        notesFrame = {77, infoY, width - 76, 92};
        const auto fieldsEnd = infoY + 98 + (guid ? 0 : 50);
        noticeFrame = {5, fieldsEnd + 2, width - 4, 46};
        notice.frame = NSInsetRect(native(noticeFrame), 1, 1);
        const auto height = fieldsEnd + (state.notice.empty() ? 0 : 48);
        scroll.setFrame(area, height);
        body = {0, 0, scroll.viewport().width, height};

        frame.attach(root, bounds);
        auto* parent = static_cast<NSView*>(scroll.documentView());
        content.attach(parent, body);
        for (std::size_t i = 0; i < fields.size(); ++i)
            fields[i]->attach(parent, fieldFrames[i], {}, ClassicTextInput::Host::peer);
        if (!guid) {
            const std::array y{versionY + 30, infoY + 98};
            for (std::size_t i = 0; i < readouts.size(); ++i) {
                readoutLabels[i].frame = NSInsetRect(native(Region{1, y[i], width, 18}), 1, 1);
                readoutFrames[i] = {4, y[i] + 19, width - 6, 24};
                readouts[i]->attach(parent, readoutFrames[i], {}, ClassicTextInput::Host::peer);
            }
        }
        scrolled();
        redraw();
    }

    bool handleKey(NSEvent* event) {
        if (event.window != root.window || event.charactersIgnoringModifiers.length != 1) return false;
        const auto key = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto flags = event.modifierFlags;
        const bool shift = flags & NSEventModifierFlagShift, control = flags & NSEventModifierFlagControl;
        const bool option = flags & NSEventModifierFlagOption, shortcut = flags & NSEventModifierFlagCommand;
        const auto responder = root.window.firstResponder;
        if (!(control || option || shortcut)) {
            if (labels.arrowNavigation && !shift && responder == tabs[labels.infoTab] &&
                (key == NSLeftArrowFunctionKey || key == NSRightArrowFunctionKey)) {
                const auto next = static_cast<int>(labels.infoTab) + (key == NSLeftArrowFunctionKey ? -1 : 1);
                if (next >= 0 && static_cast<std::size_t>(next) < tabs.size()) openTab(static_cast<std::size_t>(next), true);
                return true;
            }
            if (key == '\t' || key == NSBackTabCharacter) {
                const auto backwards = shift || key == NSBackTabCharacter;
                if (guid && responder == guid) focusNext(static_cast<int>(information), backwards);
                else if (responder == tabs[labels.infoTab]) focusNext(backwards ? static_cast<int>(textFields) + (guid ? 1 : 2) : -1, backwards);
                else return false;
                return true;
            }
        }
        if (!command || (key != NSF1FunctionKey && key != NSF11FunctionKey &&
            ((!shortcut && key != 0x1b) || notes->focused() || std::ranges::any_of(fields, [](const auto& item) { return item->focused(); }))))
            return false;
        return command({key, shift, control, option, shortcut});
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
        return tabs[labels.infoTab];
    }

    void detach() {
        updating = true;
        if (keyboard) [NSEvent removeMonitor:std::exchange(keyboard, nil)];
        scroll.stopTracking();
        notes->detach();
        for (auto& input : fields) input->detach(false);
        for (auto& readout : readouts) if (readout) readout->detach(false);
        content.detach();
        frame.detach();
        [root removeFromSuperview];
        updating = false;
    }

    void redraw() { frame.invalidate(bounds); content.invalidate(body); }

    void paintFrame(sequence::Painter& painter) const {
        paintPropertyPage(painter, {7, 32, bounds.width - 14, bounds.height - 36});
        painter.fill({7, 31, bounds.width - 14, 1}, 0xffffffff);
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto& name = labels.tabs[i].title;
            paintPropertyTab(painter, tabFrames[i], {name, classicDialogCaptionHeight(name, 12, propertyTabJapaneseHeight),
                6, i == labels.infoTab, true, tabs[i]->pressed == YES, root.window.firstResponder == tabs[i], false});
        }
        scroll.paintBar(painter);
    }

    void paintBody(sequence::Painter& painter) const {
        const auto paintLabel = [&](NSTextField* label, const std::string& title) {
            auto rect = viewBounds(label);
            rect.x += 4;
            rect.width -= 8;
            painter.text(rect, title, sequence::Font::caption, classicDialogCaptionHeight(title, 12, 11),
                0xff000000, sequence::TextAlignment::left, 0.7f, true);
        };
        for (std::size_t i = 0; i < captions.size(); ++i) paintLabel(captions[i], labels.fields[i]);
        paintLabel(version, labels.version);
        paintLabel(informationLabel, labels.fields[information]);
        if (guid) {
            paintClassicButton(painter, guidFrame, {.label = labels.editGuid,
                .labelHeight = classicDialogCaptionHeight(labels.editGuid, 12, 9),
                .hovered = guid->hovered == YES, .pressed = guid->pressed == YES, .focused = root.window.firstResponder == guid});
        } else {
            paintLabel(readoutLabels[0], labels.guid);
            paintLabel(readoutLabels[1], labels.file);
        }
        if (!state.notice.empty()) painter.paragraph(noticeFrame, state.notice, sequence::Font::caption, 12, 0xff000000);
    }
};

NativeDocumentInfoProperties::NativeDocumentInfoProperties(Labels labels, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions),
        [this](Key key) { return commandKey && commandKey(key); })) {}
NativeDocumentInfoProperties::~NativeDocumentInfoProperties() = default;
void NativeDocumentInfoProperties::update(State state, bool reset) { impl_->update(std::move(state), reset); }
void NativeDocumentInfoProperties::focusFirst() { impl_->focusNext(-1, false); }
void NativeDocumentInfoProperties::focusGuid() { impl_->focusControl(static_cast<int>(information)); }
void* NativeDocumentInfoProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativeDocumentInfoProperties::detach() { impl_->detach(); }

}
