#include "NativeChordInversionProperties.h"

#include "HarmonyKeyboardPaint.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicVerticalScrollArea.h"
#include "../appearance/PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <utility>

namespace {
using Region = desktop::sequence::Rect;
NSRect native(Region r) { return NSMakeRect(r.x, r.y, r.width, r.height); }
NSString* native(const std::string& s) { return [NSString stringWithUTF8String:s.c_str()]; }
Region inset(Region r) { return {r.x + 1, r.y + 1, r.width - 2, r.height - 2}; }

constexpr std::array<Region, 5> headerFrames{{{8, 10, 27, 16}, {40, 10, 130, 16}, {173, 10, 32, 16},
    {204, 10, 106, 16}, {318, 10, 42, 16}}};
constexpr float formHeight = 137;

Region rowFrame(std::size_t level, Region rect) {
    rect.y += 30 + 27 * static_cast<float>(3 - level);
    return rect;
}

void paintSymbol(desktop::sequence::Painter& painter, Region rect, ProducerClassicExactButton* control, bool next) {
    static const auto icons = [] {
        const auto recolour = [](std::string svg, std::string_view ink) {
            for (auto pos = svg.find("#000000"); pos != std::string::npos; pos = svg.find("#000000", pos + 7))
                svg.replace(pos, 7, ink);
            return svg;
        };
        const auto nextSvg = desktop::sequence::bundledControlSvg("next-inversion");
        const auto playSvg = desktop::sequence::bundledControlSvg("play-audition");
        return std::array{std::array{recolour(playSvg, "#808080"), recolour(playSvg, "#078600")},
                          std::array{recolour(nextSvg, "#808080"), nextSvg}};
    }();
    const bool pressed = control->pressed == YES;
    const bool focused = control.window.firstResponder == control;
    desktop::paintClassicButton(painter, rect, {{}, 11, control.enabled, false, pressed, false, focused});
    const auto x = rect.x + 7 + (pressed ? 1 : 0);
    const auto y = rect.y + 7 + (pressed ? 1 : 0);
    const Region artwork = next ? Region{x - 6, y - 8, 12, 13} : Region{x - 3, y - 4, 7, 8};
    painter.clip(rect, [&] { painter.svg(artwork, icons[next][control.enabled]); });
}
}

@interface ProducerChordInversionRoot : ProducerClassicDialogView {
@public
    std::function<void()> layout;
}
@end

@implementation ProducerChordInversionRoot
- (void)setFrameSize:(NSSize)size {
    [super setFrameSize:size];
    if (layout) layout();
}
@end

@interface ProducerChordInversionLegal : ProducerClassicDialogCheckBox
@end

@implementation ProducerChordInversionLegal
- (NSRect)accessibilityFrame {
    const auto visible = NSIntersectionRect(self.bounds, self.visibleRect);
    return [self.window convertRectToScreen:[self convertRect:visible toView:nil]];
}
@end

namespace desktop {

struct NativeChordInversionProperties::Impl {
    struct Controls {
        std::array<NSTextField*, 3> text{};
        ProducerClassicExactButton* next = nil;
        ProducerClassicExactButton* play = nil;
        ProducerClassicDialogCheckBox* legal = nil;
        unsigned first = 0, last = 23;
        std::size_t selected = 0;
    };
    Labels labels;
    Actions actions;
    std::function<bool(Key)> command;
    State state;
    ProducerChordInversionRoot* root = [ProducerChordInversionRoot new];
    std::vector<ProducerClassicExactButton*> tabs;
    std::vector<Region> tabFrames;
    std::array<NSTextField*, headerFrames.size()> headers{};
    std::array<Controls, 4> rows{};
    id monitor = nil;
    Region bounds{}, body{};
    ClassicVerticalScrollArea scroll{[this] { redraw(); }, labels.page.scrollbar, {}, 0, 18};
    sequence::View background{[this](auto& painter) { paintTabs(painter); }, {
        .surfaceName = "Chord inversion tabs", .stackBelowSubviews = true}};
    sequence::View face{[this](auto& painter) { paintBody(painter); }, {
        .unavailableMessage = "Chord inversion unavailable", .failureVariable = "PRODUCER_CHORD_INVERSION_SURFACE_FAILURE",
        .surfaceName = "Chord inversion", .stackBelowSubviews = true}};

    Impl(Labels configuration, Actions handlers, std::function<bool(Key)> dispatch)
        : labels(std::move(configuration)), actions(std::move(handlers)), command(std::move(dispatch)) {
        scroll.setAccessibleArrows(20);
        tabFrames.resize(labels.page.tabs.size());
        for (std::size_t i = 0; i < labels.page.tabs.size(); ++i)
            tabs.push_back(button([ProducerClassicExactButton new], root, labels.page.tabs[i].title, [this, i] { openTab(i, false); }));
        auto* selected = tabs[labels.page.selectedTab];
        selected.state = NSControlStateValueOn;
        [selected setAccessibilitySelected:YES];
        auto* parent = static_cast<NSView*>(scroll.documentView());
        constexpr std::array captions{"", "", "Next", "Select legal inversion", "Legal?"};
        for (std::size_t i = 0; i < headers.size(); ++i)
            headers[i] = addClassicDialogLabel(parent, inset(headerFrames[i]), captions[i]);
        [headers[0] setAccessibilityLabel:native(labels.root)];
        [headers[1] setAccessibilityLabel:native(labels.name)];
        for (std::size_t i = rows.size(); i-- > 0;) {
            auto& row = rows[i];
            const auto level = std::to_string(i + 1);
            row.text[0] = addClassicDialogLabel(parent, inset(rowFrame(i, {8, 0, 12, 12})), level.c_str());
            row.text[1] = addClassicDialogLabel(parent, inset(rowFrame(i, {22, 0, 125, 26})), "");
            row.text[2] = addClassicDialogLabel(parent, inset(rowFrame(i, {187, 0, 125, 26})), "");
            row.next = button([ProducerClassicExactButton new], parent, "Next inversion, Level " + level,
                [this, i] { cycle(i); });
            row.next.frame = native(rowFrame(i, {166, 3, 15, 15}));
            row.next.toolTip = row.next.title;
            row.legal = button([ProducerChordInversionLegal new], parent, "Legal? Level " + level,
                [this, i] { toggleLegal(i); });
            row.legal.frame = native(rowFrame(i, {318, 2, 20, 18}));
            row.play = button([ProducerClassicExactButton new], parent, "Play inversion, Level " + level,
                [this, i] { if (actions.audition && rowCandidate(i).tones) actions.audition(rowCandidate(i).tones); });
            row.play.frame = native(rowFrame(i, {345, 3, 15, 15}));
            row.play.toolTip = row.play.title;
        }
        root->layout = [this] { layout(); };
    }

    ~Impl() {
        detach();
        root->layout = {};
        [root release];
    }

    template <typename Button>
    Button* button(Button* value, NSView* parent, const std::string& title, std::function<void()> invoke) {
        value.title = native(title);
        value.buttonType = NSButtonTypeMomentaryPushIn;
        value.focusRingType = NSFocusRingTypeNone;
        value.target = value;
        value.action = @selector(invoke:);
        value->activate = std::move(invoke);
        value->redraw = [this] { redraw(); };
        [parent addSubview:value];
        [value release];
        return value;
    }

    Candidate rowCandidate(std::size_t index) const {
        const auto& level = state.levels[index];
        return level.candidates.empty() ? Candidate{} : level.candidates[rows[index].selected];
    }

    void update(State next, bool reset) {
        reset |= state.location != next.location;
        state = std::move(next);
        headers[0].stringValue = native(state.root);
        headers[1].stringValue = native(state.name);
        if (reset) scroll.scrollTo(0);
        for (std::size_t i = 0; i < rows.size(); ++i) {
            auto& row = rows[i];
            const auto& options = state.levels[i].candidates;
            if (reset || row.selected >= options.size()) row.selected = 0;
            std::uint64_t tones = 0;
            for (const auto& option : options) tones |= option.tones;
            const auto low = tones ? static_cast<unsigned>(std::countr_zero(tones)) : 0u;
            const auto high = tones ? static_cast<unsigned>(std::bit_width(tones) - 1) : 0u;
            row.first = low + harmonyBlackKey(low);
            const auto twoOctaves = row.first + 23;
            row.last = std::max(twoOctaves - harmonyBlackKey(twoOctaves), high + harmonyBlackKey(high));
            row.text[1].stringValue = native(inversionKeyboardTones(options.empty() ? 0 : options.front().tones, state.flats));
            row.next.enabled = options.size() > 1;
            row.play.enabled = state.canAudition && !options.empty();
            updateCandidate(i);
        }
        redraw();
    }

    void updateCandidate(std::size_t index) {
        auto& row = rows[index];
        const auto& level = state.levels[index];
        const auto candidate = rowCandidate(index);
        row.text[2].stringValue = native(inversionKeyboardTones(candidate.tones, state.flats));
        row.legal.enabled = candidate.points != 0;
        row.legal.state = !level.candidates.empty() && (!candidate.points || (candidate.points & level.allowed))
            ? NSControlStateValueOn : NSControlStateValueOff;
    }

    void cycle(std::size_t index) {
        const auto count = state.levels[index].candidates.size();
        if (count < 2) return;
        auto& row = rows[index];
        row.selected = (row.selected + 1) % count;
        updateCandidate(index);
        redraw();
    }

    void toggleLegal(std::size_t index) {
        const auto candidate = rowCandidate(index);
        if (!candidate.points || !actions.changeLegal) return;
        const auto allowed = state.levels[index].allowed;
        const auto value = (candidate.points & allowed) ? allowed & ~candidate.disablePoints : allowed | candidate.enablePoints;
        if (value != allowed) actions.changeLegal(static_cast<unsigned>(index), value);
    }

    void openTab(std::size_t index, bool keepFocus) {
        if (index == labels.page.selectedTab) [root.window makeFirstResponder:tabs[index]];
        else if (const auto open = actions.openTab) open(index, keepFocus);
    }

    void layout() {
        if (!root.window) return;
        bounds = {0, 0, static_cast<float>(root.bounds.size.width), static_cast<float>(root.bounds.size.height)};
        float total = 0;
        for (const auto& tab : labels.page.tabs) total += tab.width;
        const auto scale = total > 0 ? std::min(1.0f, (bounds.width - 14) / total) : 1.0f;
        float x = 7;
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto width = std::round(labels.page.tabs[i].width * scale);
            tabFrames[i] = {x, 9, width, 23};
            tabs[i].frame = native(tabFrames[i]);
            x += width;
        }
        const float side = labels.page.arrowNavigation ? 11 : 8;
        scroll.setFrame({side, 32, bounds.width - 2 * side, std::max(1.0f, bounds.height - 37)}, formHeight);
        body = {0, 0, scroll.viewport().width, formHeight};
        background.attach(root, bounds);
        face.attach(scroll.documentView(), body);
        redraw();
    }

    bool handleKey(NSEvent* event) {
        if (event.window != root.window || event.charactersIgnoringModifiers.length != 1) return false;
        const auto key = [event.charactersIgnoringModifiers characterAtIndex:0];
        const auto flags = event.modifierFlags;
        const bool shift = flags & NSEventModifierFlagShift, control = flags & NSEventModifierFlagControl;
        const bool option = flags & NSEventModifierFlagOption, shortcut = flags & NSEventModifierFlagCommand;
        const auto responder = root.window.firstResponder;
        const bool heading = responder == tabs[labels.page.selectedTab];
        if (!control && !option && !shortcut) {
            if (key == '\t' || key == NSBackTabCharacter) {
                std::vector<NSView*> order{tabs[labels.page.selectedTab]};
                for (std::size_t i = rows.size(); i-- > 0;)
                    for (auto* button : std::array<ProducerClassicDialogButton*, 3>{rows[i].next, rows[i].legal, rows[i].play})
                        if (button.enabled) order.push_back(button);
                const auto current = std::ranges::find_if(order, [responder](auto* v) { return v == responder; });
                const bool backwards = shift || key == NSBackTabCharacter;
                const auto offset = current == order.end() ? (backwards ? 0 : order.size() - 1)
                    : static_cast<std::size_t>(current - order.begin());
                [root.window makeFirstResponder:order[(offset + (backwards ? order.size() - 1 : 1)) % order.size()]];
                return true;
            }
            if (heading && !shift && labels.page.arrowNavigation
                && (key == NSLeftArrowFunctionKey || key == NSRightArrowFunctionKey)) {
                const auto next = static_cast<int>(labels.page.selectedTab) + (key == NSLeftArrowFunctionKey ? -1 : 1);
                if (next >= 0 && static_cast<std::size_t>(next) < tabs.size()) openTab(static_cast<std::size_t>(next), true);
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
        if (!monitor) monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return handleKey(event) ? nil : event; }];
        layout();
        return tabs[labels.page.selectedTab];
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        scroll.stopTracking();
        face.detach();
        background.detach();
        [root removeFromSuperview];
    }

    void redraw() {
        background.invalidate(bounds);
        face.invalidate(body);
    }

    void paintTabs(sequence::Painter& painter) const {
        paintPropertyPage(painter, {7, 32, bounds.width - 14, bounds.height - 36});
        painter.fill({7, 31, bounds.width - 14, 1}, 0xffffffff);
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto& text = labels.page.tabs[i].title;
            paintPropertyTab(painter, tabFrames[i], {text, classicDialogCaptionHeight(text, 12, propertyTabJapaneseHeight),
                6, i == labels.page.selectedTab, true, tabs[i]->pressed == YES, root.window.firstResponder == tabs[i], false});
        }
        scroll.paintBar(painter);
    }

    void paintBody(sequence::Painter& painter) const {
        for (std::size_t i = 0; i < headers.size(); ++i) {
            auto rect = headerFrames[i];
            if (i < 2) {
                painter.fill(rect, 0xffeeeeee);
                painter.outline(rect, 0xff777777);
            }
            rect.x += 1;
            rect.width -= 2;
            painter.text(rect, headers[i].stringValue.UTF8String, sequence::Font::caption, 11,
                0xff000000, sequence::TextAlignment::left, 0.7f, true);
        }
        for (std::size_t i = 0; i < rows.size(); ++i) {
            const auto& row = rows[i];
            const auto& candidates = state.levels[i].candidates;
            painter.text(rowFrame(i, {8, 0, 12, 12}), std::to_string(i + 1), sequence::Font::caption, 11,
                0xff000000, sequence::TextAlignment::left, 0.7f, true);
            paintInversionKeyboard(painter, rowFrame(i, {22, 0, 125, 26}), candidates.empty() ? 0 : candidates.front().tones, row.first, row.last);
            paintInversionKeyboard(painter, rowFrame(i, {187, 0, 125, 26}), rowCandidate(i).tones, row.first, row.last);
            paintSymbol(painter, rowFrame(i, {166, 3, 15, 15}), row.next, true);
            paintPropertyCheck(painter, rowFrame(i, {318, 2, 20, 18}), {}, 11, row.legal.enabled,
                row.legal.state == NSControlStateValueOn, row.legal->pressed == YES, root.window.firstResponder == row.legal, false, true);
            paintSymbol(painter, rowFrame(i, {345, 3, 15, 15}), row.play, false);
        }
    }
};

NativeChordInversionProperties::NativeChordInversionProperties(Labels labels, Actions actions)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(actions), [this](Key key) { return commandKey && commandKey(key); })) {}
NativeChordInversionProperties::~NativeChordInversionProperties() = default;
void NativeChordInversionProperties::update(State state, bool reset) { impl_->update(std::move(state), reset); }
void* NativeChordInversionProperties::attach(void* owner) { return impl_->attach(static_cast<NSView*>(owner)); }
void NativeChordInversionProperties::detach() { impl_->detach(); }

}
