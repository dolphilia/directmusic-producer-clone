#include "NativeWaveInfoProperties.h"

#include "NativeWavePropertyTabs_mac.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/ScriptSourceInput.h"

namespace {
using Region = desktop::sequence::Rect;
NSRect native(Region area) { return NSMakeRect(area.x, area.y, area.width, area.height); }
NSString* native(const std::string& text) { return [NSString stringWithUTF8String:text.c_str()]; }
constexpr std::array<const char*, 4> fieldNames{"Subject", "Author", "Copyright", "Information"};
constexpr std::size_t information = 3;
}

@interface ProducerWaveInfoView : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerWaveInfoView
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

namespace desktop {

struct NativeWaveInfoProperties::Impl {
    Labels labels;
    Actions actions;
    State state;
    std::function<bool(Key)> command;
    ProducerWaveInfoView* root = [ProducerWaveInfoView new];
    std::array<Region, 3> pcmFrames{};
    std::array<Region, fieldNames.size()> textFrames{};
    std::array<Region, fieldNames.size() + 3> captionFrames{};
    std::array<std::string, fieldNames.size() + 3> captions{};
    std::array<NSTextField*, fieldNames.size() + 3> accessibleLabels{};
    std::array<std::unique_ptr<ClassicTextInput>, 3> fields, pcm;
    std::unique_ptr<ScriptSourceInput> notes;
    ProducerClassicExactButton* guid = nil;
    Region bounds{}, guidFrame{};
    id monitor = nil;
    bool updating = false;
    sequence::View face{[this](auto& painter) { paint(painter); }, {
        .unavailableMessage = "Wave information unavailable",
        .failureVariable = "PRODUCER_WAVE_INFO_SURFACE_FAILURE", .surfaceName = "Wave information",
        .stackBelowSubviews = true}};
    WavePropertyTabStrip tabs{root, labels.tabs, actions.openTab, [this] { face.invalidate(bounds); }};

    Impl(Labels names, Actions callbacks, std::function<bool(Key)> dispatch)
        : labels(std::move(names)), actions(std::move(callbacks)), command(std::move(dispatch)) {
        for (std::size_t i = 0; i < fields.size(); ++i) {
            captions[i] = std::string(fieldNames[i]) + ":";
            captions[fieldNames.size()+i] = labels.pcmCaptions[i];
            const auto submit = [this, i](auto text) { edit(i, text); };
            fields[i] = entry(fieldNames[i], true, {.submit = submit,
                .cancel = [this, i](bool restore) { if (restore) fields[i]->setText(state.text[i]); },
                .tab = [this, i](bool backwards) { advance(static_cast<int>(i), backwards); }, .blur = submit});
            pcm[i] = entry(labels.pcmFields[i], false, {});
        }
        captions[information] = fieldNames[information];
        for (std::size_t i = 0; i < accessibleLabels.size(); ++i)
            accessibleLabels[i] = addClassicDialogLabel(root, {}, captions[i].c_str());
        const auto applyNotes = [this] { edit(information, notes->text()); };
        notes = std::make_unique<ScriptSourceInput>(ScriptSourceInput::Actions{
            .blurred = applyNotes, .submit = applyNotes, .cancel = [this] { notes->setText(state.text[information]); },
            .tab = [this](bool backwards) { advance(static_cast<int>(information), backwards); return true; }},
            ScriptSourceInput::Style{fieldNames[information], true, {}, true});
        guid = button(labels.editGuid, [this] { if (actions.editGuid) actions.editGuid(); });
        root->layout = [this] { layout(); };
    }

    ~Impl() {
        detach();
        root->layout = {};
        [root release];
    }

    static std::unique_ptr<ClassicTextInput> entry(const std::string& title, bool editable, ClassicTextInput::Actions actions) {
        return std::make_unique<ClassicTextInput>(title, "", std::move(actions), ClassicTextInput::Style{
            .size = 11, .textInset = {3, 0}, .editingInset = {2, 0}, .editable = editable,
            .border = ClassicTextInput::Border::inset, .background = editable ? 0xffffffff : 0xfff0f0f0});
    }

    ProducerClassicExactButton* button(const std::string& title, std::function<void()> action) {
        auto* control = [ProducerClassicExactButton new];
        control.title = native(title);
        control.buttonType = NSButtonTypeMomentaryPushIn;
        control.focusRingType = NSFocusRingTypeNone;
        control.target = control;
        control.action = @selector(invoke:);
        control->activate = std::move(action);
        control->redraw = [this] { face.invalidate(bounds); };
        [root addSubview:control];
        [control release];
        return control;
    }

    void edit(std::size_t i, const std::string& text) {
        if (!updating && state.available && root.superview && root.window.isVisible && state.text[i] != text && actions.edit)
            actions.edit(i, text);
    }

    void update(State next, bool reset) {
        updating = true;
        const auto previous = std::exchange(state, std::move(next));
        for (std::size_t i = 0; i < fields.size(); ++i) {
            if (reset || !fields[i]->focused() || state.text[i] != previous.text[i]) fields[i]->setText(state.text[i]);
            pcm[i]->setText(state.pcm[i]);
        }
        if (reset || !notes->focused() || state.text[information] != previous.text[information])
            notes->setText(state.text[information]);
        guid.enabled = state.canEditGuid;
        if (previous.available != state.available) layout();
        updating = false;
        face.invalidate(bounds);
    }

    bool focusGuid() { return guid.enabled && [root.window makeFirstResponder:guid]; }

    void advance(int previous, bool backwards) {
        if (!state.available) return;
        const int step = backwards ? -1 : 1;
        constexpr auto guidPosition = static_cast<int>(fieldNames.size());
        constexpr std::array order{0, 2, 1, static_cast<int>(information), guidPosition};
        const auto current = std::ranges::find(order, previous);
        const auto position = current == order.end() ? previous : static_cast<int>(current - order.begin());
        for (int i = position + step; i >= 0 && i <= guidPosition; i += step) {
            const auto target = order[static_cast<std::size_t>(i)];
            if (target < static_cast<int>(information)) {
                if (fields[static_cast<std::size_t>(target)]->focus()) return;
            } else if (target == static_cast<int>(information)) {
                notes->focus();
                if (notes->focused()) return;
            } else if (focusGuid()) return;
        }
        [root.window makeFirstResponder:tabs.active()];
    }

    bool keyDown(NSEvent* event) {
        if (event.window != root.window || event.charactersIgnoringModifiers.length != 1) return false;
        const auto key = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto flags = event.modifierFlags;
        const bool shift = flags & NSEventModifierFlagShift, control = flags & NSEventModifierFlagControl;
        const bool option = flags & NSEventModifierFlagOption, shortcut = flags & NSEventModifierFlagCommand;
        const auto responder = root.window.firstResponder;
        const bool tab = responder == tabs.active();
        if (!control && !option && !shortcut) {
            if (tab && !shift && (key == NSLeftArrowFunctionKey || key == NSRightArrowFunctionKey)) {
                tabs.move(key == NSLeftArrowFunctionKey);
                return true;
            }
            if ((tab || responder == guid) && (key == '\t' || key == NSBackTabCharacter)) {
                const bool backwards = shift || key == NSBackTabCharacter;
                advance(tab ? (backwards ? static_cast<int>(fieldNames.size()) + 1 : -1) : static_cast<int>(fieldNames.size()), backwards);
                return true;
            }
        }
        const bool editing = notes->focused() || std::ranges::any_of(fields, [](const auto& input) { return input->focused(); });
        return command && (key == NSF1FunctionKey || key == NSF11FunctionKey || (!editing && (shortcut || key == 0x1b)))
            && command({key, shift, control, option, shortcut});
    }

    void layout() {
        if (!root.window) return;
        bounds = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        tabs.layout(bounds.width);
        const auto width = bounds.width - 20;
        const auto place = [](float x, float y, float width, float height) {
            return Region{x + 10, y + 30, std::max(0.0f, width), height};
        };
        textFrames = {{place(69, 9, 120, 20), place(69, 37, 120, 20),
            place(261, 9, width - 272, 20), place(199, 50, width - 210, 70)}};
        pcmFrames = {{place(69, 65, 120, 20), place(69, 93, 120, 20), place(69, 121, 120, 20)}};
        captionFrames = {{place(10, 9, 58, 20), place(10, 37, 58, 20), place(199, 9, 63, 20), place(199, 32, 120, 17),
            place(10, 65, 58, 20), place(10, 93, 58, 20), place(10, 121, 58, 20)}};
        guidFrame = place(width - 100, 127, 88, 22);
        guid.frame = native(guidFrame);
        guid.hidden = !state.available;
        for (std::size_t i = 0; i < captionFrames.size(); ++i) {
            accessibleLabels[i].frame = NSInsetRect(native(captionFrames[i]), 1, 1);
            accessibleLabels[i].hidden = !state.available;
        }
        face.attach(root, bounds);
        if (!state.available) {
            notes->detach();
            for (auto& input : fields) input->detach(false);
            for (auto& input : pcm) input->detach(false);
            face.invalidate(bounds);
            return;
        }
        for (std::size_t i = 0; i < fields.size(); ++i) {
            fields[i]->attach(root, textFrames[i], bounds, ClassicTextInput::Host::peer);
            pcm[i]->attach(root, pcmFrames[i], bounds, ClassicTextInput::Host::peer);
        }
        auto notesFrame = textFrames[information];
        notesFrame = {notesFrame.x + 1, notesFrame.y + 1, notesFrame.width - 2, notesFrame.height - 2};
        notes->attach(root, notesFrame, bounds, ScriptSourceInput::Host::peer);
        face.invalidate(bounds);
    }

    void* attach(NSView* host) {
        if (root.superview != host) {
            root.frame = host.bounds;
            root.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
            [host addSubview:root];
        }
        if (!monitor) monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return keyDown(event) ? nil : event; }];
        layout();
        return tabs.active();
    }

    void detach() {
        updating = true;
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        notes->detach();
        for (auto& input : fields) input->detach(false);
        for (auto& input : pcm) input->detach(false);
        face.detach();
        [root removeFromSuperview];
        updating = false;
    }

    void paint(sequence::Painter& painter) const {
        tabs.paint(painter, bounds);
        if (!state.available) return;
        for (std::size_t i = 0; i < captions.size(); ++i) {
            auto area = captionFrames[i];
            area = {area.x + 5, area.y + 1, area.width - 10, area.height - 2};
            painter.text(area, captions[i], sequence::Font::caption, classicDialogCaptionHeight(captions[i], 12, 11),
                0xff000000, sequence::TextAlignment::left, 0.7f, true);
        }
        paintPropertyNumberBevel(painter, textFrames[information], true);
        paintClassicButton(painter, guidFrame, {.label = labels.editGuid,
            .labelHeight = classicDialogCaptionHeight(labels.editGuid, 11, 9), .enabled = guid.enabled,
            .hovered = guid->hovered == YES, .pressed = guid->pressed == YES, .focused = root.window.firstResponder == guid});
    }
};

NativeWaveInfoProperties::NativeWaveInfoProperties(Labels labels, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions), [this](Key key) { return commandKey && commandKey(key); })) {}
NativeWaveInfoProperties::~NativeWaveInfoProperties() = default;
void NativeWaveInfoProperties::update(State state, bool reset) { impl_->update(std::move(state), reset); }
void NativeWaveInfoProperties::focusGuid() { impl_->focusGuid(); }
void* NativeWaveInfoProperties::attach(void* host) { return impl_->attach(static_cast<NSView*>(host)); }
void NativeWaveInfoProperties::detach() { impl_->detach(); }

}
