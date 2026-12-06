#include "SequenceControllerWindow.h"
#include "SequenceControllerChoices.h"

#include "../appearance/AppKitModalWindow.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicChoicePopup.h"
#include "../appearance/ClassicComboPaint.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/PropertyFrame.h"
#include "../sequence/SequenceView.h"

namespace desktop {
namespace {
using sequence::Rect;
constexpr auto title = "Add New CC Track";
constexpr auto explanation = "Specify the type of Control Change\nto be used in this track:";
constexpr Rect bounds{0, 0, SequenceControllerWindow::width, SequenceControllerWindow::height};
constexpr Rect explanationFrame{20, 8, 250, 28};
constexpr Rect selectorFrame{20, 39, 244, 18};
constexpr Rect parameterLabelFrame{20, 69, 244, 16};
constexpr Rect parameterFrame{20, 88, 45, 16};
constexpr Rect parameterNameFrame{89, 88, 180, 16};
constexpr std::array buttonFrames{Rect{288, 6, 81, 21}, Rect{288, 36, 81, 21}, Rect{65, 88, 16, 8}, Rect{65, 96, 16, 8}};
constexpr std::size_t confirm = 0, cancel = 1, increment = 2, decrement = 3;

NSRect nativeRect(Rect rect) { return NSMakeRect(rect.x, rect.y, rect.width, rect.height); }

ClassicTextInput::Style parameterStyle() {
    ClassicTextInput::Style style;
    style.size = 9.25f;
    style.textInset = {2, 0};
    style.editingInset = {2, 0};
    style.border = ClassicTextInput::Border::inset;
    style.digitLimit = 5;
    return style;
}

}

struct SequenceControllerWindow::Impl {
    explicit Impl(std::span<const producer::music::Controller> existing)
        : labels(sequenceControllerChoices(existing)), parameter("RPN/NRPN Type", "0", {
              .submit = [](std::string) {},
              .cancel = [this](bool requested) { if (requested) parameter.clearSelection(); },
              .change = [this](std::string) { update(); },
              .tab = [this](bool backwards) { focus(backwards ? selector : nextButton()); },
              .focusChanged = [this] { surface.invalidate(bounds); }
          }, parameterStyle()),
          surface([this](auto& painter) { paint(painter); },
              {.unavailableMessage = "Sequence Controller form unavailable",
               .sequenceDiagnostics = true, .failureVariable = "PRODUCER_SEQUENCE_CONTROLLER_FORM_SURFACE_FAILURE",
               .surfaceName = "Sequence Controller form", .stackBelowSubviews = true}) {
        [root addSubview:inputAnchor];
        addClassicDialogLabel(root, explanationFrame, explanation);
        parameterLabel = addClassicDialogLabel(root, parameterLabelFrame, "RPN/NRPN Type:");
        parameterName = addClassicDialogLabel(root, parameterNameFrame, "");

        auto* popupButton = [ProducerClassicDialogCombo new];
        configure(popupButton, @"Controller", selectorFrame, [this] { openChoices(); });
        popupButton->selectedCaption = [this] { return labels[selectedId - 1]; };
        popupButton->openOnMouseDown = [this] { openChoices(true); };
        selector = popupButton;
        const std::array captions{@"OK", @"Cancel", @"Increase RPN/NRPN Type", @"Decrease RPN/NRPN Type"};
        for (std::size_t i = 0; i < buttons.size(); ++i) {
            ProducerClassicExactButton* button = i < increment ? [ProducerClassicExactButton new]
                : [ProducerClassicSpinButton new];
            configure(button, captions[i], buttonFrames[i], [this, i] {
                if (i == confirm) accept();
                else if (i == cancel) window.finish(0);
                else step(i == increment ? 1 : -1);
            });
            buttons[i] = button;
        }
    }

    ~Impl() {
        window.close();
        [inputAnchor release];
        [root release];
    }

    void configure(ProducerClassicDialogButton* button, NSString* caption, Rect frame, std::function<void()> action) {
        button.title = caption;
        button.frame = nativeRect(frame);
        button.focusRingType = NSFocusRingTypeNone;
        button.buttonType = NSButtonTypeMomentaryPushIn;
        button.target = button;
        button.action = @selector(invoke:);
        button->activate = std::move(action);
        button->redraw = [this] { surface.invalidate(bounds); };
        [root addSubview:button];
        [button release];
    }

    bool attach(NSView* anchor) {
        root.frame = anchor.bounds;
        inputAnchor.frame = root.bounds;
        [anchor addSubview:root];
        surface.attach(root, bounds);
        if (!parameter.attach(inputAnchor, parameterFrame)) return false;
        update();
        monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return key(event); }];
        focus(selector);
        return true;
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        choices.close();
        for (const auto i : {increment, decrement})
            [static_cast<ProducerClassicSpinButton*>(buttons[i]) stopRepeating];
        parameter.detach(false);
        surface.detach();
        [root removeFromSuperview];
    }

    void focus(NSView* view) { [root.window makeFirstResponder:view]; }

    NSView* nextButton() const { return buttons[confirm].enabled ? buttons[confirm] : buttons[cancel]; }

    NSEvent* key(NSEvent* event) {
        if (event.window != root.window || choices.visible() || parameter.focused()) return event;
        const auto current = root.window.firstResponder;
        const auto mods = event.modifierFlags & NSEventModifierFlagDeviceIndependentFlagsMask;
        if (mods & (NSEventModifierFlagCommand | NSEventModifierFlagControl)) return event;
        const bool backwards = (mods & NSEventModifierFlagShift) != 0;
        switch (event.keyCode) {
            case 53: window.finish(0); break;
            case 48:
                if (current == selector && !backwards && sequenceControllerHasParameter(selectedId)) parameter.focus();
                else if (current == buttons[confirm] && backwards && sequenceControllerHasParameter(selectedId)) parameter.focus();
                else if (current == buttons[cancel] && backwards && !buttons[confirm].enabled) parameter.focus();
                else if (current == selector) focus(backwards ? buttons[cancel] : nextButton());
                else if (current == buttons[confirm]) focus(backwards ? selector : buttons[cancel]);
                else focus(backwards ? nextButton() : selector);
                break;
            case 36:
            case 76:
            case 49:
                if (current == selector) openChoices();
                else if (current == buttons[cancel]) window.finish(0);
                else accept();
                break;
            case 118:
                if (current != selector) return event;
                openChoices();
                break;
            case 123:
            case 124:
            case 125:
            case 126:
                if (current != selector) return event;
                if (event.keyCode == 125 && (mods & NSEventModifierFlagOption)) openChoices();
                else choose(std::clamp(selectedId + (event.keyCode == 123 || event.keyCode == 126 ? -1 : 1),
                    1, static_cast<int>(labels.size())));
                break;
            default: return event;
        }
        return nil;
    }

    void openChoices(bool openedOnMouseDown = false) {
        if (choices.visible()) return;
        std::vector<ClassicPopupItem> items;
        items.reserve(labels.size());
        for (std::size_t i = 0; i < labels.size(); ++i)
            items.push_back({static_cast<int>(i) + 1, labels[i], 11, true});
        ClassicPopupOptions options{selectorFrame, 12, static_cast<int>(selectorFrame.width), selectedId, 0xff0066b8,
            "PRODUCER_COMBO_POPUP_SURFACE_FAILURE", ClassicPopupStyle::list, 17};
        options.accessibilityLabel = "Controller";
        options.openedOnMouseDown = openedOnMouseDown;
        if (choices.open(root, options, std::move(items), [this](int id) {
                choices.close();
                if (id) choose(id);
                focus(selector);
                surface.invalidate(bounds);
            })) surface.invalidate(bounds);
    }

    void choose(int id) {
        if (id == selectedId) return;
        selectedId = id;
        update();
        NSAccessibilityPostNotification(selector, NSAccessibilityValueChangedNotification);
    }

    void step(int delta) {
        const auto text = parameter.text();
        int value = 0;
        std::from_chars(text.data(), text.data() + text.size(), value);
        parameter.setText(std::to_string(std::clamp(value + delta, 0, sequenceControllerMaximumParameter)));
        parameter.focus();
        update();
    }

    void update() {
        const bool visible = sequenceControllerHasParameter(selectedId);
        parameterLabel.hidden = parameterName.hidden = buttons[increment].hidden = buttons[decrement].hidden = !visible;
        inputAnchor.hidden = !visible;
        parameter.setEnabled(visible);
        const auto value = sequenceControllerValue(selectedId, parameter.text());
        buttons[confirm].enabled = value.has_value();
        parameterName.stringValue = !value ? @"Enter a number from 0 to 16383" :
            value->type == 7 && value->parameter == 0 ? @"Pitch Bend Range" : @"";
        surface.invalidate(bounds);
    }

    void accept() {
        if (auto value = sequenceControllerValue(selectedId, parameter.text())) {
            accepted = value;
            window.finish(1);
        }
    }

    void paint(sequence::Painter& painter) const {
        painter.fill(bounds, 0xffefefef);
        painter.paragraph({explanationFrame.x, explanationFrame.y + 3, explanationFrame.width, explanationFrame.height - 3},
            explanation, sequence::Font::caption, 11, 0xff000000);
        const auto current = root.window.firstResponder;
        paintClassicCombo(painter, selectorFrame, {.caption = labels[selectedId - 1],
            .pressed = selector->pressed != NO, .focused = current == selector, .popupOpen = choices.visible()});
        for (const auto i : {confirm, cancel}) {
            auto* button = buttons[i];
            const bool focused = current == button;
            paintClassicButton(painter, buttonFrames[i], {button.title.UTF8String, 11, button.enabled != NO,
                false, button->pressed != NO, i == cancel ? focused : current != buttons[cancel], focused});
        }
        if (!inputAnchor.hidden) {
            for (auto* label : {parameterLabel, parameterName}) {
                const auto frame = label == parameterLabel ? parameterLabelFrame : parameterNameFrame;
                painter.text(frame, label.stringValue.UTF8String, sequence::Font::caption, 11, 0xff000000,
                    sequence::TextAlignment::left, 1, true);
            }
            for (const auto i : {increment, decrement})
                paintPropertySpin(painter, buttonFrames[i], i == increment, true, buttons[i]->pressed != NO);
        }
    }

    const std::vector<std::string> labels;
    int selectedId = 1;
    ClassicTextInput parameter;
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    ProducerClassicDialogView* inputAnchor = [ProducerClassicDialogView new];
    ProducerClassicDialogButton* selector = nil;
    NSTextField* parameterLabel = nil;
    NSTextField* parameterName = nil;
    std::array<ProducerClassicDialogButton*, 4> buttons{};
    ClassicChoicePopup choices;
    id monitor = nil;
    std::optional<producer::music::Controller> accepted;
    sequence::View surface;
    AppKitModalWindow window;
};

SequenceControllerWindow::SequenceControllerWindow(std::span<const producer::music::Controller> existing)
    : impl_(std::make_unique<Impl>(existing)) {}

SequenceControllerWindow::~SequenceControllerWindow() = default;

bool SequenceControllerWindow::show(void* owner, Rect screenContentBounds, Completion complete) {
    auto* content = impl_.get();
    return content->window.show(owner, title, width, height,
        [content](void* anchor) { return content->attach(static_cast<NSView*>(anchor)); },
        [content] { content->detach(); },
        [content, complete = std::move(complete)](int result) {
            if (complete) complete(result == 1 ? content->accepted : std::nullopt);
        }, AppKitModalCaption::system, screenContentBounds);
}

bool SequenceControllerWindow::active() const { return impl_->window.active(); }

bool SequenceControllerWindow::snapshot(const char* path, const char* choicesPath) const {
    return impl_->window.visible() && snapshotClassicDialogView(impl_->root, path)
        && (!impl_->choices.visible() || impl_->choices.writePNG(choicesPath));
}

}
