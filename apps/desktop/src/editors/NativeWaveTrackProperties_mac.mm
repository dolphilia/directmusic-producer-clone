#include "NativeWaveTrackProperties.h"

#include "../appearance/ClassicChoicePopup.h"
#include "../appearance/ClassicComboPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <cmath>
#include <utility>

using Region = desktop::sequence::Rect;

namespace {

using Field = desktop::NativeWaveTrackProperties::Field;
using Choice = desktop::NativeWaveTrackProperties::Choice;
constexpr std::size_t groupPage = 0, flagsPage = 1, trackPage = 2, partPage = 3;
constexpr Region pageFrame{7, 27, 377, 179};
constexpr std::array fieldFrames{Region{74, 13, 110, 19}, Region{74, 40, 33, 19}, Region{124, 40, 116, 19},
    Region{259, 74, 40, 19}, Region{260, 14, 40, 19}};
constexpr std::array fieldPages{partPage, partPage, partPage, partPage, trackPage};
constexpr std::array fieldTitles{"Wave Part Name", "Wave Part PChannel", "Project PChannel Name",
    "Wave Part Attenuation (dB)", "Wave Track Attenuation (dB)"};
constexpr std::array choiceFrames{Region{101, 26, 59, 19}, Region{91, 124, 111, 20}, Region{260, 124, 91, 20}};
constexpr std::array choicePages{groupPage, partPage, partPage};
constexpr std::array choiceTitles{"Track Group", "Wave Part Play order", "Wave Part Lock ID"};
constexpr std::array sliderFrames{Region{76, 74, 172, 19}, Region{85, 14, 172, 20}};
constexpr std::array sliderTitles{"Wave Part Attenuation (dB) slider", "Wave Track Attenuation (dB) slider"};
constexpr std::array checkTitles{"Enable Play", "Enable Control", "Send Notifications", "Use Clocktime",
    "Audition (Design) Only", "Override Primary", "Override All", "Fallback",
    "Controlling Segment: Override Primary", "Controlling Segment: Override Notification",
    "Recompose on Play", "Recompose on Loop", "Lock variations to pattern track", "Reset variation order on play"};
constexpr std::array checkFrames{Region{12, 16, 129, 17}, Region{12, 33, 129, 17}, Region{12, 50, 129, 17},
    Region{12, 67, 129, 17}, Region{12, 84, 129, 17}, Region{157, 16, 211, 17}, Region{157, 33, 211, 17},
    Region{157, 50, 211, 17}, Region{157, 67, 211, 17}, Region{157, 84, 211, 17},
    Region{12, 119, 130, 17}, Region{12, 136, 130, 17}, Region{24, 61, 333, 19}, Region{24, 81, 333, 19}};
constexpr std::array spinFields{Field::channel, Field::partGain, Field::trackGain};
struct Caption {
    std::size_t page;
    Region frame;
    const char* text;
    enum { label, group, paragraph } style;
};
constexpr Caption captions[]{
    {groupPage, {8, 9, 363, 92}, "Track Group Assignment", Caption::group},
    {groupPage, {18, 26, 80, 18}, "Track Group:", Caption::label},
    {groupPage, {17, 47, 343, 43}, "(Wave Tracks can belong to only a single\nTrack Group at any given time.)", Caption::paragraph},
    {flagsPage, {6, 4, 140, 101}, "Playback", Caption::group},
    {flagsPage, {151, 4, 220, 101}, "Control", Caption::group},
    {flagsPage, {6, 108, 140, 54}, "Compose", Caption::group},
    {trackPage, {10, 46, 357, 69}, "Flags", Caption::group},
    {trackPage, {10, 14, 75, 20}, "Attenuation:", Caption::label},
    {trackPage, {315, 14, 27, 19}, "dB", Caption::label},
    {partPage, {10, 103, 357, 66}, "Variations", Caption::group},
    {partPage, {10, 13, 62, 19}, "Name:", Caption::label},
    {partPage, {10, 40, 62, 19}, "PChannel:", Caption::label},
    {partPage, {10, 74, 66, 19}, "Attenuation:", Caption::label},
    {partPage, {313, 74, 28, 19}, "dB", Caption::label},
    {partPage, {53, 124, 38, 20}, "Play:", Caption::label},
    {partPage, {212, 124, 48, 20}, "Lock ID:", Caption::label}
};

NSRect cocoaRect(Region r) { return NSMakeRect(r.x, r.y, r.width, r.height); }

NSString* cocoaText(const std::string& text) { return [NSString stringWithUTF8String:text.c_str()]; }

constexpr Region onPage(Region r) { return {r.x + pageFrame.x, r.y + pageFrame.y, r.width, r.height}; }

}

@interface ProducerWaveTrackRoot : ProducerClassicDialogView {
@public
    std::function<void()> closeWindow;
}
@end

@implementation ProducerWaveTrackRoot
- (BOOL)acceptsFirstResponder { return YES; }
- (void)cancelOperation:(id)sender {
    (void)sender;
    if (auto close = closeWindow) close();
}
@end

namespace desktop {

struct NativeWaveTrackProperties::Impl {
    Actions actions;
    State state;
    std::array<std::string, 4> tabTitles;
    std::size_t page = partPage;
    ProducerWaveTrackRoot* root = [[ProducerWaveTrackRoot alloc] initWithFrame:NSMakeRect(0, 0, 391, 211)];
    std::array<ProducerClassicDialogView*, 4> pages{};
    std::array<Region, 4> tabFrames{};
    std::array<ProducerClassicExactButton*, 4> tabs{};
    std::array<ProducerClassicDialogChoice*, choiceFrames.size()> choices{};
    std::array<ProducerClassicDialogCheckBox*, checkFrames.size()> checks{};
    std::array<ProducerClassicSpinButton*, spinFields.size() * 2> spins{};
    std::array<ProducerClassicPropertySlider*, sliderFrames.size()> sliders{};
    std::array<std::unique_ptr<ClassicTextInput>, fieldFrames.size()> fields;
    std::array<ClassicChoicePopup, choiceFrames.size()> popups;
    id keyMonitor = nil;
    sequence::View face{[this](auto& painter) { paint(painter); }, {
        .unavailableMessage = "Wave Track Properties unavailable",
        .failureVariable = "PRODUCER_WAVE_TRACK_PROPERTIES_SURFACE_FAILURE",
        .surfaceName = "Wave Track Properties contents", .stackBelowSubviews = true}};

    Impl(std::array<std::string, 4> titles, Actions onAction)
        : actions(std::move(onAction)), tabTitles(std::move(titles)) {
        root->closeWindow = actions.close;
        for (auto& body : pages) {
            body = [ProducerClassicDialogView new];
            body.frame = cocoaRect(pageFrame);
            [root addSubview:body];
            [body release];
        }
        buildTabs();
        buildInputs();
        buildChoices();
        buildChecksAndSpins();
        buildSliders();
        for (const auto& caption : captions)
            addClassicDialogLabel(pages[caption.page], caption.frame, caption.text);
        setPage(partPage);
    }

    ~Impl() {
        detach();
        fields = {};
        [root release];
    }

    template <typename Button>
    Button* addButton(Button* button, NSView* parent, Region bounds, const std::string& caption, std::function<void()> action) {
        button.title = cocoaText(caption);
        button.frame = cocoaRect(bounds);
        button.target = button;
        button.action = @selector(invoke:);
        button.focusRingType = NSFocusRingTypeNone;
        button->activate = std::move(action);
        button->redraw = [this] { invalidate(); };
        [parent addSubview:button];
        [button release];
        return button;
    }

    void buildTabs() {
        constexpr std::array latinWidths{139, 48, 73, 73};
        constexpr std::array japaneseWidths{49, 46, 79, 66};
        float x = 6;
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto& name = tabTitles[i];
            const auto width = classicDialogCaptionHeight(name, 12, 11) == 12 ? latinWidths[i] : japaneseWidths[i];
            tabFrames[i] = {x, 4, static_cast<float>(width), 23};
            tabs[i] = addButton([ProducerClassicExactButton new], root, tabFrames[i], name, [this, i] { setPage(i); });
            x += width - 8;
        }
    }

    void buildInputs() {
        for (std::size_t i = 0; i < fields.size(); ++i) {
            auto submit = [this, i](std::string value) {
                if (state.available && value != state.text[i] && actions.edit)
                    actions.edit(static_cast<Field>(i), value, 0);
            };
            fields[i] = std::make_unique<ClassicTextInput>(fieldTitles[i], "", ClassicTextInput::Actions{
                .submit = submit,
                .cancel = [this, i](bool) { fields[i]->setText(state.text[i]); },
                .blur = submit,
                .focusChanged = [this] { if (actions.focusChanged) actions.focusChanged(); }},
                ClassicTextInput::Style{.size = 10.5f, .textInset = {2, 0}, .editingInset = {2, 0},
                    .border = ClassicTextInput::Border::simpleInset});
        }
    }

    void buildChoices() {
        for (std::size_t i = 0; i < choices.size(); ++i) {
            auto* choice = addButton([ProducerClassicDialogChoice new], pages[choicePages[i]], choiceFrames[i],
                choiceTitles[i], [this, i] { openChoice(i, false); });
            choices[i] = choice;
            choice->selectedCaption = [this, i] { return caption(i); };
            choice->openOnMouseDown = [this, i] { openChoice(i, true); };
        }
    }

    void buildChecksAndSpins() {
        for (std::size_t i = 0; i < checks.size(); ++i) {
            checks[i] = addButton([ProducerClassicDialogCheckBox new], pages[i < 12 ? flagsPage : trackPage],
                checkFrames[i], checkTitles[i], [this, i] {
                    if (i >= 12 && actions.toggle) actions.toggle(i == 12, !checkValue(i));
                });
        }
        for (std::size_t i = 0; i < spinFields.size(); ++i) {
            const auto field = static_cast<std::size_t>(spinFields[i]);
            const auto fieldFrame = fieldFrames[field];
            const float x = fieldFrame.x + fieldFrame.width;
            for (std::size_t direction = 0; direction < 2; ++direction) {
                auto* button = addButton([ProducerClassicSpinButton new], pages[fieldPages[field]],
                    {x, fieldFrame.y + (direction ? 10 : 0), 12, direction ? 9.0f : 10.0f},
                    std::string(direction ? "Decrease " : "Increase ") + fieldTitles[field],
                    [this, field, direction] {
                        if (actions.edit) actions.edit(static_cast<Field>(field), fields[field]->text(), direction ? -1 : 1);
                    });
                button->preservesMouseFocus = YES;
                spins[i * 2 + direction] = button;
            }
        }
    }

    void buildSliders() {
        for (std::size_t i = 0; i < sliders.size(); ++i) {
            auto* slider = [ProducerClassicPropertySlider new];
            sliders[i] = slider;
            slider.frame = cocoaRect(sliderFrames[i]);
            slider.minValue = -96;
            slider.maxValue = 0;
            slider.focusRingType = NSFocusRingTypeNone;
            slider.accessibilityLabel = cocoaText(sliderTitles[i]);
            slider->redraw = [this] { invalidate(); };
            slider->change = [this, i](double decibels, bool commit) {
                const auto value = static_cast<std::int32_t>(std::lround(decibels * 100));
                if (commit && actions.gain) actions.gain(i == 0, value);
                else {
                    const auto field = static_cast<std::size_t>(i == 0 ? Field::partGain : Field::trackGain);
                    fields[field]->setText(formatGain(value));
                }
            };
            [pages[i == 0 ? partPage : trackPage] addSubview:slider];
            [slider release];
        }
    }

    static std::string formatGain(std::int32_t value) {
        const auto magnitude = std::abs(value);
        auto text = std::string(value < 0 ? "-" : "") + std::to_string(magnitude / 100) + "."
            + std::to_string(magnitude / 10 % 10);
        if (magnitude % 10) text += std::to_string(magnitude % 10);
        return text;
    }

    bool checkValue(std::size_t i) const {
        if (i < state.playback.size()) return state.playback[i];
        return i == 12 ? state.sync : i == 13 && state.reset;
    }

    std::string caption(std::size_t i) const {
        const auto& options = state.options[i];
        const auto match = std::ranges::find(options, state.selected[i], &Option::id);
        if (match != options.end()) return match->caption;
        if (i == static_cast<std::size_t>(Choice::group)) return "Multiple";
        if (i == static_cast<std::size_t>(Choice::lock)) return state.unknownLock;
        return {};
    }

    void openChoice(std::size_t i, bool mouseDown) {
        auto* button = choices[i];
        if (!button.enabled || popups[i].visible()) return;
        std::vector<ClassicPopupItem> rows;
        auto width = static_cast<int>(choiceFrames[i].width);
        for (const auto& option : state.options[i]) {
            const auto textHeight = classicDialogCaptionHeight(option.caption, 12, 10.6f);
            width = std::max(width, static_cast<int>(std::ceil(sequence::measureText(option.caption, sequence::Font::caption, textHeight))) + 4);
            rows.push_back({option.id, option.caption, textHeight, true});
        }
        [button.window makeFirstResponder:button];
        if (popups[i].open(root, {.anchor = onPage(choiceFrames[i]), .rowHeight = 15,
            .minimumWidth = width, .selectedId = state.selected[i],
            .selectionColour = 0xff0066b8, .failureVariable = "PRODUCER_COMBO_POPUP_SURFACE_FAILURE",
            .embedWhenFits = true, .accessibilityLabel = choiceTitles[i], .preferOwnerPlacement = true,
            .openedOnMouseDown = mouseDown}, std::move(rows), [this, i](int selected) {
                [choices[i] setChoiceExpanded:NO];
                invalidate();
                if (selected > 0 && actions.choose) actions.choose(static_cast<Choice>(i), selected);
            }))
            [button setChoiceExpanded:YES];
        invalidate();
    }

    void setPage(std::size_t selected) {
        for (auto& popup : popups) popup.close();
        for (std::size_t i = 0; i < fields.size(); ++i)
            if (fieldPages[i] != selected) fields[i]->detach();
        page = selected;
        for (std::size_t i = 0; i < pages.size(); ++i) {
            pages[i].hidden = i != page;
            tabs[i].state = i == page ? NSControlStateValueOn : NSControlStateValueOff;
        }
        attachInputs();
        invalidate();
    }

    void attachInputs() {
        if (!root.window) return;
        for (std::size_t i = 0; i < fields.size(); ++i)
            if (fieldPages[i] == page) fields[i]->attach(pages[page], fieldFrames[i], {}, ClassicTextInput::Host::peer);
        const auto field = [this](Field id) {
            return static_cast<NSView*>(fields[static_cast<std::size_t>(id)]->accessibilityHandle());
        };
        std::vector<NSView*> focus{tabs.begin(), tabs.end()};
        if (page == groupPage) focus.push_back(choices[0]);
        if (page == trackPage) focus.insert(focus.end(), {sliders[1], field(Field::trackGain), checks[12], checks[13]});
        if (page == partPage) focus.insert(focus.end(), {field(Field::partName), field(Field::channel),
            field(Field::channelName), sliders[0], field(Field::partGain), choices[1], choices[2]});
        for (std::size_t i = 0; i < focus.size(); ++i)
            focus[i].nextKeyView = focus[(i + 1) % focus.size()];
        root.nextKeyView = focus[page];
    }

    bool handleKey(NSEvent* event) {
        if (event.window != root.window || std::ranges::any_of(popups, &ClassicChoicePopup::visible)) return false;
        const auto flags = event.modifierFlags;
        const bool textFocus = std::ranges::any_of(fields, [](const auto& field) { return field->focused(); });
        if (event.keyCode == 53 && !textFocus && actions.close) {
            auto close = actions.close;
            close();
            return true;
        }
        const auto characters = event.charactersIgnoringModifiers;
        if (characters.length != 1) return false;
        const auto character = [characters characterAtIndex:0];
        const bool command = (flags & NSEventModifierFlagCommand) != 0;
        if (character != NSF1FunctionKey && character != NSF11FunctionKey && (!command || textFocus)) return false;
        return actions.key && actions.key({character, bool(flags & NSEventModifierFlagShift),
            bool(flags & NSEventModifierFlagControl), bool(flags & NSEventModifierFlagOption), command});
    }

    void attach(NSView* host) {
        if (!host) { detach(); return; }
        if (root.superview != host) {
            root.frame = host.bounds;
            root.autoresizingMask = NSViewWidthSizable | NSViewHeightSizable;
            [host addSubview:root];
        }
        if (!keyMonitor) keyMonitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return handleKey(event) ? nil : event; }];
        attachInputs();
        face.attach(root, {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)});
        invalidate();
    }

    void detach() {
        if (keyMonitor) {
            [NSEvent removeMonitor:keyMonitor];
            keyMonitor = nil;
        }
        for (auto* spin : spins) {
            [spin stopRepeating];
            [spin resetPointerTracking];
        }
        for (auto& popup : popups) popup.close();
        for (auto& field : fields) field->detach(false);
        face.detach();
        [root removeFromSuperview];
    }

    void update(State next) {
        for (std::size_t i = 0; i < fields.size(); ++i) {
            fields[i]->setText(next.text[i]);
            fields[i]->setEnabled(next.available);
        }
        fields[static_cast<std::size_t>(Field::channelName)]->setEditable(next.channelNameEditable);
        state = std::move(next);
        for (auto* tab : tabs) tab.enabled = state.available;
        for (auto* choice : choices) choice.enabled = state.available;
        for (auto* spin : spins) spin.enabled = state.available;
        for (std::size_t i = 0; i < checks.size(); ++i) {
            checks[i].enabled = state.available && i >= 12;
            checks[i].state = checkValue(i) ? NSControlStateValueOn : NSControlStateValueOff;
        }
        sliders[0].doubleValue = state.partGain / 100.0;
        sliders[1].doubleValue = state.trackGain / 100.0;
        for (auto* slider : sliders) slider.enabled = state.available;
        invalidate();
    }

    void invalidate() { face.invalidate({0, 0, 391, 211}); }

    void paint(sequence::Painter& painter) const {
        painter.fill(painter.dirty(), 0xffc7c7c7);
        const Region panel{6, 27, 379, 180};
        painter.fill(panel, 0xffededed);
        painter.outline(panel, 0xff808080);
        const auto drawTab = [&](std::size_t i) {
            paintPropertyTab(painter, tabFrames[i], {tabTitles[i], 12, 6, i == page, state.available,
                tabs[i]->pressed == YES, tabs[i].window.firstResponder == tabs[i], true});
        };
        for (std::size_t i = tabs.size(); i-- > 0;) if (i != page) drawTab(i);
        painter.fill({6, 26, 379, 1}, 0xffffffff);
        drawTab(page);
        for (std::size_t i = 0; i < choices.size(); ++i) {
            if (choicePages[i] != page) continue;
            auto value = caption(i);
            const auto height = classicDialogCaptionHeight(value, 12, 10.6f);
            paintClassicCombo(painter, onPage(choiceFrames[i]), {.caption = std::move(value), .textHeight = height,
                .enabled = state.available, .pressed = choices[i]->pressed == YES,
                .focused = choices[i].window.firstResponder == choices[i], .popupOpen = popups[i].visible()});
        }
        for (std::size_t i = 0; i < checks.size(); ++i) {
            if (page != (i < 12 ? flagsPage : trackPage)) continue;
            paintPropertyCheck(painter, onPage(checkFrames[i]), checkTitles[i], 12, checks[i].enabled == YES,
                checkValue(i), checks[i]->pressed == YES, checks[i].window.firstResponder == checks[i]);
        }
        for (std::size_t i = 0; i < spins.size(); ++i) {
            if (fieldPages[static_cast<std::size_t>(spinFields[i / 2])] != page) continue;
            const auto frame = spins[i].frame;
            paintPropertySpin(painter, onPage({static_cast<float>(frame.origin.x), static_cast<float>(frame.origin.y),
                static_cast<float>(frame.size.width), static_cast<float>(frame.size.height)}),
                i % 2 == 0, state.available, spins[i]->pressed == YES);
        }
        for (std::size_t i = 0; i < sliders.size(); ++i) {
            if (page != (i == 0 ? partPage : trackPage)) continue;
            const auto frame = onPage(sliderFrames[i]);
            const Region rail{frame.x + 4, frame.y, frame.width - 8, frame.height};
            const auto position = std::round(rail.x + rail.width * (sliders[i].doubleValue + 96) / 96);
            paintPropertySlider(painter, rail, static_cast<float>(position), PropertySliderAppearance::compact,
                state.available, sliders[i].window.firstResponder == sliders[i]);
        }
        paintLabels(painter);
    }

    void paintLabels(sequence::Painter& painter) const {
        for (const auto& caption : captions) {
            if (caption.page != page) continue;
            const auto frame = onPage(caption.frame);
            const auto ink = state.available ? 0xff000000 : 0x80000000;
            if (caption.style == Caption::group) paintPropertyFrame(painter, frame, caption.text);
            else if (caption.style == Caption::paragraph)
                painter.paragraph(frame, caption.text, sequence::Font::caption, 12, ink);
            else painter.text(frame, caption.text, sequence::Font::caption, 12, ink, sequence::TextAlignment::left, 0.7f, true);
        }
    }
};

NativeWaveTrackProperties::NativeWaveTrackProperties(std::array<std::string, 4> tabs, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(tabs), std::move(actions))) {}

NativeWaveTrackProperties::~NativeWaveTrackProperties() = default;
void* NativeWaveTrackProperties::attach(void* host) {
    impl_->attach(static_cast<NSView*>(host));
    return impl_->root;
}
void NativeWaveTrackProperties::detach() { impl_->detach(); }
void NativeWaveTrackProperties::update(State state) { impl_->update(std::move(state)); }
bool NativeWaveTrackProperties::hasInputFocus() const {
    return impl_->root.window.isKeyWindow &&
        std::ranges::any_of(impl_->fields, [](const auto& field) { return field->focused(); });
}
bool NativeWaveTrackProperties::snapshotChoices(const char* path) const {
    return std::ranges::any_of(impl_->popups, [path](const auto& popup) { return popup.visible() && popup.writePNG(path); });
}

} // namespace desktop
