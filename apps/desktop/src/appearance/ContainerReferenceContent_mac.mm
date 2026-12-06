#include "ContainerReferenceContent.h"

#include "ClassicButtonPaint.h"
#include "ClassicDialogControls_mac.h"
#include "ClassicTextInput.h"
#include "PropertyFrame.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace desktop {
namespace {
using sequence::Font;
using sequence::Rect;
using sequence::TextAlignment;
constexpr Rect bounds{0, 0, ContainerReferenceContent::width(), ContainerReferenceContent::height()};
constexpr Rect page{60, 82, 430, 116};
constexpr Rect titleFrame{10, 9, 530, 17};
constexpr Rect nameFrame{69, 91, 412, 25}, sourceFrame{69, 116, 412, 25};
constexpr Rect aliasLabel{69, 141, 125, 25}, aliasField{194, 141, 287, 25};
constexpr Rect keepFrame{69, 91, 412, 28}, noteFrame{69, 119, 412, 25};
constexpr std::array<Rect, 2> buttons{{{215, 219, 43, 28}, {274, 219, 61, 28}}};
constexpr std::array<const char*, 2> buttonCaptions{"OK", "Cancel"};
constexpr std::uint32_t ink = 0xff000000;
enum Page : std::size_t { design, runtime, cache };
enum Button : std::size_t { accept, cancel };

NSString* native(const std::string& text) { return [NSString stringWithUTF8String:text.c_str()]; }
NSRect native(Rect rect) { return NSMakeRect(rect.x, rect.y, rect.width, rect.height); }

Rect insetLabel(Rect frame) {
    frame.x += 5;
    frame.width -= 10;
    return frame;
}

ClassicTextInput::Style aliasStyle(bool readOnly) {
    ClassicTextInput::Style style;
    style.editable = !readOnly;
    style.size = 13;
    style.border = ClassicTextInput::Border::bevel;
    style.textInset = {4, 3};
    style.editingInset = {1, 3};
    style.outlineColour = 0xffa0a0a0;
    style.centreUnfocusedText = true;
    return style;
}
}

struct ContainerReferenceContent::Impl {
    Impl(Labels text, Value value, bool readOnlyAlias, Finish completion)
        : labels(std::move(text)), finish(std::move(completion)),
          alias(labels.alias, std::move(value.alias), {
              [this](std::string) { commit(); },
              [this](bool requested) { if (requested) finish(std::nullopt); },
              {}, [this](bool backwards) { focus(backwards ? tabs[design] : actions[accept]); },
              [](std::string) {}
          }, aliasStyle(readOnlyAlias)),
          surface([this](auto& painter) { paint(painter); }, {"Container Reference Properties display unavailable", {}, false,
              "PRODUCER_CONTAINER_REFERENCE_SURFACE_FAILURE", "Container Reference Properties"}) {
        [root addSubview:inputAnchor];
        label(root, titleFrame, labels.title);
        label(designLabels, nameFrame, labels.name);
        label(designLabels, sourceFrame, labels.source).toolTip = native(labels.source);
        label(designLabels, aliasLabel, labels.alias);
        label(runtimeLabels, nameFrame, labels.membership);
        label(cacheLabels, noteFrame, labels.cacheNote);
        for (auto* group : {designLabels, runtimeLabels, cacheLabels}) [root addSubview:group];

        auto left = page.x;
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            const auto width = std::max(42.0f, std::ceil(sequence::measureText(labels.tabs[i], Font::caption,
                labels.tabTextHeights[i])) + 15);
            tabFrames[i] = {left, 60, width, 23};
            left += width;
            tabs[i] = button([ProducerClassicDialogButton new], root, tabFrames[i], labels.tabs[i], [this, i] { selectPage(i); });
        }
        for (std::size_t i = 0; i < buttons.size(); ++i) {
            actions[i] = button([ProducerClassicDialogButton new], root, buttons[i], buttonCaptions[i], [this, i] {
                if (i == accept) commit();
                else finish(std::nullopt);
            });
        }
        keepButton = button([ProducerClassicDialogCheckBox new], cacheLabels, keepFrame, labels.keep, [this] {
            keepButton.state = keepButton.state == NSControlStateValueOn ? NSControlStateValueOff : NSControlStateValueOn;
            NSAccessibilityPostNotification(keepButton, NSAccessibilityValueChangedNotification);
            surface.invalidate(keepFrame);
        });
        keepButton.state = value.keep ? NSControlStateValueOn : NSControlStateValueOff;
    }

    ~Impl() {
        detach();
        [inputAnchor release];
        [designLabels release];
        [runtimeLabels release];
        [cacheLabels release];
        [root release];
    }

    NSView* label(NSView* parent, Rect frame, const std::string& text) {
        auto* view = [[ProducerClassicDialogView new] autorelease];
        view.frame = native(frame);
        [view setAccessibilityElement:YES];
        [view setAccessibilityRole:NSAccessibilityStaticTextRole];
        [view setAccessibilityEnabled:YES];
        [view setAccessibilityValue:native(text)];
        [parent addSubview:view];
        return view;
    }

    ProducerClassicDialogButton* button(ProducerClassicDialogButton* view, NSView* parent, Rect frame,
                                        const std::string& text, std::function<void()> action) {
        view.frame = native(frame);
        view.title = native(text);
        view.buttonType = NSButtonTypeMomentaryPushIn;
        view.focusRingType = NSFocusRingTypeNone;
        view.target = view;
        view.action = @selector(invoke:);
        view->activate = std::move(action);
        view->redraw = [this, frame] { surface.invalidate(frame); };
        [parent addSubview:view];
        [view release];
        return view;
    }

    bool attach(NSView* anchor) {
        auto* host = hostForClassicDialog(anchor);
        if (!host) return false;
        window = anchor.window;
        root.frame = [anchor convertRect:anchor.bounds toView:host];
        for (auto* child : {inputAnchor, designLabels, runtimeLabels, cacheLabels}) child.frame = root.bounds;
        [host addSubview:root positioned:NSWindowAbove relativeTo:nil];
        surface.attach(root, bounds);
        selectPage(design);
        monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return keyDown(event); }];
        focus(actions[accept]);
        return true;
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        alias.detach(false);
        surface.detach();
        [root removeFromSuperview];
        window = nil;
    }

    void focus(NSResponder* responder) { [window makeFirstResponder:responder]; }

    void selectPage(std::size_t next) {
        selected = next;
        designLabels.hidden = selected != design;
        runtimeLabels.hidden = selected != runtime;
        cacheLabels.hidden = selected != cache;
        for (std::size_t i = 0; i < tabs.size(); ++i) [tabs[i] setAccessibilitySelected:i == selected];
        if (selected == design) {
            if (!alias.attached()) alias.attach(inputAnchor, aliasField);
        } else {
            alias.detach();
        }
        surface.invalidate(bounds);
    }

    void commit() { finish(Value{alias.text(), keepButton.state == NSControlStateValueOn}); }

    NSEvent* keyDown(NSEvent* event) {
        if (!window.keyWindow || (event.window && event.window != window)) return event;
        const auto modifiers = event.modifierFlags & NSEventModifierFlagDeviceIndependentFlagsMask;
        const bool backwards = modifiers & NSEventModifierFlagShift;
        const auto nextTab = [this](bool reverse) { return (selected + (reverse ? tabs.size() - 1 : 1)) % tabs.size(); };
        if (event.keyCode == 48 && (modifiers & NSEventModifierFlagControl)) {
            focus(tabs[selected]);
            selectPage(nextTab(backwards));
            focus(tabs[selected]);
            return nil;
        }
        if (alias.focused()) return event;
        auto* responder = window.firstResponder;
        const bool tabFocused = std::ranges::find(tabs, responder) != tabs.end();
        if (tabFocused && (event.keyCode == 123 || event.keyCode == 124)) {
            selectPage(nextTab(event.keyCode == 123));
            focus(tabs[selected]);
            return nil;
        }
        if (event.keyCode == 48 && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) {
            if (responder == actions[accept]) {
                if (backwards && selected == design) alias.focus();
                else focus(backwards ? (selected == cache ? keepButton : tabs[selected]) : actions[cancel]);
            } else if (responder == actions[cancel]) {
                focus(backwards ? actions[accept] : tabs[selected]);
            } else if (tabFocused) {
                if (!backwards && selected == design) alias.focus();
                else focus(backwards ? actions[cancel] : selected == cache ? keepButton : actions[accept]);
            } else {
                focus(backwards ? tabs[selected] : actions[accept]);
            }
            return nil;
        }
        if (event.keyCode == 53) { finish(std::nullopt); return nil; }
        if (event.keyCode == 36 || event.keyCode == 76) {
            if (responder == actions[cancel]) finish(std::nullopt);
            else commit();
            return nil;
        }
        if (event.keyCode == 49) {
            for (auto* button : {actions[accept], actions[cancel], keepButton, tabs[selected]}) {
                if (responder != button) continue;
                [button invoke:nil];
                return nil;
            }
        }
        return event;
    }

    void paint(sequence::Painter& painter) const {
        painter.fill(bounds, 0xff666666);
        painter.fill({1, 1, bounds.width - 2, bounds.height - 2}, 0xffc7c7c7);
        painter.text(titleFrame, labels.title, Font::captionBold, 16.5f, ink, TextAlignment::centre);
        painter.fill(page, 0xfff0f0f0);
        painter.fill({page.x, page.y, page.width, 1}, 0xffffffff);
        painter.fill({page.x, page.y, 1, page.height}, 0xffffffff);
        painter.fill({page.x, page.bottom() - 1, page.width, 1}, 0xffa0a0a0);
        painter.fill({page.right() - 1, page.y + 1, 1, page.height - 1}, 0xffa0a0a0);
        for (std::size_t i = 0; i < tabs.size(); ++i) {
            paintPropertyTab(painter, tabFrames[i], {labels.tabs[i], labels.tabTextHeights[i], 6, i == selected,
                true, tabs[i]->pressed == YES, window.firstResponder == tabs[i], false});
        }
        if (selected == design) {
            painter.text(insetLabel(nameFrame), labels.name, Font::caption, 15, ink, TextAlignment::left, 1, true);
            painter.text(insetLabel(sourceFrame), labels.source, Font::caption, 15, ink, TextAlignment::left, 0.75f, true);
            painter.text(insetLabel(aliasLabel), labels.alias, Font::caption, 15, ink);
        } else if (selected == runtime) {
            painter.text(insetLabel(nameFrame), labels.membership, Font::caption, 15, ink);
        } else {
            paintPropertyCheck(painter, keepFrame, labels.keep, 15, true, keepButton.state == NSControlStateValueOn,
                keepButton->pressed == YES, window.firstResponder == keepButton);
            painter.text(insetLabel(noteFrame), labels.cacheNote, Font::caption, 12, ink, TextAlignment::left, 1, true);
        }
        for (std::size_t i = 0; i < buttons.size(); ++i) {
            const auto* button = actions[i];
            paintClassicButton(painter, buttons[i], {buttonCaptions[i], 12, true, button->hovered == YES,
                button->pressed == YES, false, window.firstResponder == button});
        }
    }

    Labels labels;
    Finish finish;
    ClassicTextInput alias;
    sequence::View surface;
    NSView* root = [ProducerClassicDialogView new];
    NSView* inputAnchor = [ProducerClassicDialogView new];
    NSView* designLabels = [ProducerClassicDialogView new];
    NSView* runtimeLabels = [ProducerClassicDialogView new];
    NSView* cacheLabels = [ProducerClassicDialogView new];
    std::array<Rect, 3> tabFrames{};
    std::array<ProducerClassicDialogButton*, 3> tabs{};
    std::array<ProducerClassicDialogButton*, 2> actions{};
    ProducerClassicDialogButton* keepButton = nil;
    std::size_t selected = design;
    NSWindow* window = nil;
    id monitor = nil;
};

ContainerReferenceContent::ContainerReferenceContent(Labels labels, Value value, bool readOnlyAlias, Finish finish)
    : impl(std::make_unique<Impl>(std::move(labels), std::move(value), readOnlyAlias, std::move(finish))) {}
ContainerReferenceContent::~ContainerReferenceContent() = default;
bool ContainerReferenceContent::attach(void* peer) { return impl->attach(static_cast<NSView*>(peer)); }
void ContainerReferenceContent::detach() { impl->detach(); }
bool ContainerReferenceContent::snapshot(const char* path) const { return snapshotClassicDialogView(impl->root, path); }
}
