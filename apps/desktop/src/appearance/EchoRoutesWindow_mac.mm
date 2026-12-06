#include "EchoRoutesWindow.h"

#include "AppKitModalWindow.h"
#include "ClassicButtonPaint.h"
#include "ClassicChoicePopup.h"
#include "ClassicComboPaint.h"
#include "ClassicDialogControls_mac.h"
#include "PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace desktop {
std::string echoPChannelRange(unsigned port) {
    const auto first = port * 16 + 1;
    return std::to_string(first) + " - " + std::to_string(first + 15);
}

namespace {
using sequence::Rect;
constexpr Rect bounds{0, 0, 404, 244}, inputCaption{12, 7, 228, 17}, rangeCaption{257, 7, 124, 17},
    confirmBounds{12, 207, 88, 21}, cancelBounds{302, 207, 88, 21};
constexpr unsigned maximumPort = 255;
constexpr int firstDeviceId = 2;

enum class Part { input, range };

struct Target {
    std::size_t row;
    Part part;
};

Rect inputBounds(std::size_t row) { return {12, 27 + 22.0f * static_cast<float>(row), 226, 18}; }
Rect rangeBounds(std::size_t row) { return {257, inputBounds(row).y, 101, 18}; }
Rect spinBounds(std::size_t row, bool up) { return {358, rangeBounds(row).y + (up ? 0 : 9), 15, 9}; }
NSRect nativeRect(Rect frame) { return NSMakeRect(frame.x, frame.y, frame.width, frame.height); }
}

struct EchoRoutesWindow::Impl {
    struct Choice {
        std::string caption;
        std::optional<std::string> device;
    };

    struct Row {
        std::vector<Choice> choices;
        unsigned shownPort = 0;
        int choiceId = 1;
        bool selectedRange = false;
        std::string inputTitle, rangeTitle;
        ProducerClassicDialogChoice* input = nil;
        ProducerClassicDialogReadout* range = nil;
        ProducerClassicSpinButton* up = nil;
        ProducerClassicSpinButton* down = nil;
    };

    Impl(Routes initial, const std::vector<Device>& inputs, unsigned inputPort, bool canFollowInput, const Translate& translate)
        : routes(std::move(initial)), rows(routes.size()),
          title(translate("Echo MIDI Input")), inputLabel(translate("Echo MIDI Input Device:")),
          rangeLabel(translate("Output PChannels:")), cancelLabel(translate("Cancel")),
          surface([this](auto& painter){ paint(painter); }, {
              .unavailableMessage = "Echo MIDI Input unavailable",
              .failureVariable = "PRODUCER_ECHO_ROUTES_SURFACE_FAILURE", .surfaceName = "Echo MIDI Input",
              .stackBelowSubviews = true}) {
        addClassicDialogLabel(root, inputCaption, inputLabel.c_str());
        addClassicDialogLabel(root, rangeCaption, rangeLabel.c_str());
        for (std::size_t index = 0; index < rows.size(); ++index)
            addRow(index, inputs, index == 0 ? inputPort : 0, index == 0 && canFollowInput);
        confirm = [ProducerClassicExactButton new];
        cancel = [ProducerClassicExactButton new];
        bind(confirm, confirmBounds, "OK", [this]{ window.finish(1); });
        bind(cancel, cancelBounds, cancelLabel, [this]{ window.finish(0); });
    }

    ~Impl() {
        window.close();
        [root release];
    }

    void bind(ProducerClassicDialogButton* control, Rect frame, const std::string& caption, std::function<void()> activate) {
        control.frame = nativeRect(frame);
        control.title = [NSString stringWithUTF8String:caption.c_str()];
        control.buttonType = NSButtonTypeMomentaryPushIn;
        control.target = control;
        control.action = @selector(invoke:);
        control.focusRingType = NSFocusRingTypeNone;
        control->activate = std::move(activate);
        control->redraw = [this, frame] { surface.invalidate(frame); };
        [root addSubview:control];
        [control release];
    }

    void addRow(std::size_t index, const std::vector<Device>& devices, unsigned defaultPort, bool canFollow) {
        auto& row = rows[index];
        const auto& route = routes[index];
        row.inputTitle = "Echo MIDI Input Device row " + std::to_string(index + 1);
        row.rangeTitle = "Output PChannels row " + std::to_string(index + 1);
        row.choices.push_back({"None", std::string{}});
        for (const auto& device : devices) row.choices.push_back({device.name, device.id});
        if (route.inputId && !route.inputId->empty()) {
            const auto saved = std::ranges::find(devices, *route.inputId, &Device::id);
            if (saved == devices.end()) {
                row.choices.push_back({"Disconnected (saved device)", route.inputId});
                row.choiceId = static_cast<int>(row.choices.size());
            } else row.choiceId = firstDeviceId + static_cast<int>(saved - devices.begin());
        }
        if (canFollow) {
            row.choices.push_back({"Same as MIDI Input", std::nullopt});
            if (!route.inputId) row.choiceId = static_cast<int>(row.choices.size());
        }

        row.input = [ProducerClassicDialogChoice new];
        row.input->selectedCaption = [this, index] { return choice(index).caption; };
        row.input->openOnMouseDown = [this, index] { openChoices(index, true); };
        bind(row.input, inputBounds(index), row.inputTitle, [this, index]{ openChoices(index); });
        row.range = [ProducerClassicDialogReadout new];
        row.range->displayedValue = [this, index] { return echoPChannelRange(rows[index].shownPort); };
        bind(row.range, rangeBounds(index), row.rangeTitle, [this, index] {
            rows[index].selectedRange = false;
            surface.invalidate(rangeBounds(index));
        });
        row.up = [ProducerClassicSpinButton new];
        row.down = [ProducerClassicSpinButton new];
        for (const auto up : {true, false}) {
            auto* spin = up ? row.up : row.down;
            spin.initialDelay = 0.45;
            spin.repeatInterval = 0.09;
            spin->preservesMouseFocus = YES;
            bind(spin, spinBounds(index, up), std::string(up ? "Increase " : "Decrease ") + row.rangeTitle,
                [this, index, up]{ step(index, up ? 1 : -1); });
        }
        row.shownPort = std::min(maximumPort, route.port.value_or(defaultPort));
        updateSpins(row);
    }

    bool attach(NSView* owner) {
        root.frame = owner.bounds;
        [owner addSubview:root];
        surface.attach(root, bounds);
        monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return key(event); }];
        focus(confirm);
        return true;
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        popup.close();
        for (const auto& row : rows) {
            [row.up stopRepeating];
            [row.down stopRepeating];
        }
        surface.detach();
        [root removeFromSuperview];
    }

    const Choice& choice(std::size_t row) const {
        return rows[row].choices[static_cast<std::size_t>(rows[row].choiceId - 1)];
    }

    static void updateSpins(const Row& row) {
        row.up.enabled = row.shownPort < maximumPort;
        row.down.enabled = row.shownPort > 0;
    }

    void focus(NSResponder* control) { [root.window makeFirstResponder:control]; }

    void step(std::size_t index, int delta) {
        auto& row = rows[index];
        const auto port = static_cast<unsigned>(std::clamp(static_cast<int>(row.shownPort) + delta,
            0, static_cast<int>(maximumPort)));
        if (port == row.shownPort) return;
        routes[index].port = port;
        row.shownPort = port;
        row.selectedRange = true;
        updateSpins(row);
        focus(row.range);
        NSAccessibilityPostNotification(row.range, NSAccessibilityValueChangedNotification);
        surface.invalidate({rangeBounds(index).x, rangeBounds(index).y, 116, 18});
    }

    void select(std::size_t index, int id) {
        rows[index].choiceId = id;
        NSAccessibilityPostNotification(rows[index].input, NSAccessibilityValueChangedNotification);
        surface.invalidate(inputBounds(index));
    }

    void setExpanded(std::size_t index, bool expanded) {
        auto* input = rows[index].input;
        [input setChoiceExpanded:expanded];
        openRow = expanded ? std::optional(index) : std::nullopt;
        NSAccessibilityPostNotification(input, NSAccessibilityLayoutChangedNotification);
        surface.invalidate(inputBounds(index));
    }

    void openChoices(std::size_t index, bool mouseDown = false) {
        if (popup.visible()) return;
        const auto& row = rows[index];
        const auto frame = inputBounds(index);
        auto width = static_cast<int>(frame.width);
        std::vector<ClassicPopupItem> items;
        items.reserve(row.choices.size());
        for (const auto& item : row.choices) {
            const auto height = classicDialogCaptionHeight(item.caption, 11, 10.6f);
            width = std::max(width, 4 + static_cast<int>(std::ceil(
                sequence::measureText(item.caption, sequence::Font::caption, height))));
            items.push_back({static_cast<int>(items.size() + 1), item.caption, height, true});
        }
        ClassicPopupOptions settings{frame, 11, width, row.choiceId, 0xff0066b8, "PRODUCER_COMBO_POPUP_SURFACE_FAILURE"};
        settings.accessibilityLabel = row.inputTitle;
        settings.openedOnMouseDown = mouseDown;
        if (popup.open(root, std::move(settings), std::move(items), [this, index](int id) {
            setExpanded(index, false);
            if (id > 0) select(index, id);
            focus(rows[index].input);
        })) setExpanded(index, true);
    }

    std::optional<Target> currentTarget(NSResponder* first) const {
        for (std::size_t index = 0; index < rows.size(); ++index) {
            if (first == rows[index].input) return Target{index, Part::input};
            if (first == rows[index].range) return Target{index, Part::range};
        }
        return {};
    }

    void advance(const std::optional<Target>& field, NSResponder* first, bool backwards) {
        const auto footer = rows.size() * 2;
        const auto count = footer + 2;
        const auto current = field ? field->row * 2 + (field->part == Part::range ? 1 : 0)
            : first == confirm ? footer : first == cancel ? footer + 1 : backwards ? 0u : count - 1;
        const auto next = (current + (backwards ? count - 1 : 1)) % count;
        if (next == footer) focus(confirm);
        else if (next == footer + 1) focus(cancel);
        else if (next % 2 == 0) focus(rows[next / 2].input);
        else {
            rows[next / 2].selectedRange = false;
            focus(rows[next / 2].range);
        }
    }

    NSEvent* key(NSEvent* event) {
        if (event.window != root.window || popup.visible()) return event;
        auto* first = root.window.firstResponder;
        const auto target = currentTarget(first);
        const auto code = event.keyCode;
        const auto modifiers = event.modifierFlags & (NSEventModifierFlagCommand | NSEventModifierFlagControl
            | NSEventModifierFlagOption | NSEventModifierFlagShift);
        const bool device = target && target->part == Part::input;
        if (code == 48 && (modifiers == 0 || modifiers == NSEventModifierFlagShift)) advance(target, first, modifiers != 0);
        else if (code == 13 && modifiers == NSEventModifierFlagCommand) window.finish(0);
        else if (code == 125 && modifiers == NSEventModifierFlagOption && device) openChoices(target->row);
        else if (modifiers != 0) return event;
        else if (code == 53) window.finish(0);
        else if (device && (code == 36 || code == 49 || code == 76 || code == 118)) openChoices(target->row);
        else if (code == 36 || code == 76 || (code == 49 && (first == confirm || first == cancel)))
            window.finish(first == cancel ? 0 : 1);
        else if (target && (code == 125 || code == 126)) {
            if (device) {
                const auto& row = rows[target->row];
                select(target->row, std::clamp(row.choiceId + (code == 125 ? 1 : -1), 1, static_cast<int>(row.choices.size())));
            } else step(target->row, code == 126 ? 1 : -1);
        } else return event;
        return nil;
    }

    void paint(sequence::Painter& painter) const {
        painter.fill(bounds, 0xffefefef);
        painter.text(inputCaption, inputLabel, sequence::Font::caption, classicDialogCaptionHeight(inputLabel), 0xff000000);
        painter.text(rangeCaption, rangeLabel, sequence::Font::caption, classicDialogCaptionHeight(rangeLabel), 0xff000000);
        const auto first = root.window.firstResponder;
        for (std::size_t index = 0; index < rows.size(); ++index) {
            const auto& row = rows[index];
            const auto& value = choice(index).caption;
            paintClassicCombo(painter, inputBounds(index), {.caption = value,
                .textHeight = classicDialogCaptionHeight(value, 11, 10.6f),
                .focused = first == row.input, .popupOpen = openRow == index});
            const auto frame = rangeBounds(index);
            const auto selected = first == row.range && row.selectedRange;
            const auto text = echoPChannelRange(row.shownPort);
            const Rect textBounds{frame.x + 4, frame.y + 1, frame.width - 8, frame.height - 2};
            paintPropertyNumberBevel(painter, frame, true);
            if (selected)
                painter.fill({textBounds.x, textBounds.y + 1, sequence::measureText(text, sequence::Font::caption, 11),
                    textBounds.height - 2}, 0xff0a64ad);
            painter.text(textBounds, text, sequence::Font::caption, 11, selected ? 0xffffffffu : 0xff000000u);
            for (const auto up : {true, false}) {
                const auto* spin = up ? row.up : row.down;
                paintPropertySpin(painter, spinBounds(index, up), up, spin.enabled, spin->pressed);
            }
        }
        paintClassicButton(painter, confirmBounds, {"OK", 11, true, false, confirm->pressed == YES,
            first != cancel, first == confirm});
        paintClassicButton(painter, cancelBounds, {cancelLabel, classicDialogCaptionHeight(cancelLabel), true, false,
            cancel->pressed == YES, first == cancel, first == cancel});
    }

    Routes result() const {
        auto selected = routes;
        for (std::size_t index = 0; index < rows.size(); ++index) selected[index].inputId = choice(index).device;
        return selected;
    }

    Routes routes;
    std::vector<Row> rows;
    const std::string title, inputLabel, rangeLabel, cancelLabel;
    std::optional<std::size_t> openRow;
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    ProducerClassicExactButton* confirm = nil;
    ProducerClassicExactButton* cancel = nil;
    id monitor = nil;
    ClassicChoicePopup popup;
    sequence::View surface;
    AppKitModalWindow window;
};

EchoRoutesWindow::EchoRoutesWindow(Routes routes, std::vector<Device> devices, unsigned inheritedPort, bool canFollowInput,
    const Translate& translate)
    : impl_(std::make_unique<Impl>(std::move(routes), devices, inheritedPort, canFollowInput, translate)) {}

EchoRoutesWindow::~EchoRoutesWindow() = default;

bool EchoRoutesWindow::show(void* owner, Dismiss dismissed) {
    auto* dialog = impl_.get();
    return dialog->window.show(hostForClassicDialog(static_cast<NSView*>(owner)), dialog->title.c_str(),
        static_cast<int>(bounds.width), static_cast<int>(bounds.height),
        [dialog](void* parent) { return dialog->attach(static_cast<NSView*>(parent)); },
        [dialog] { dialog->detach(); },
        [dialog, dismissed = std::move(dismissed)](int result) {
            if (dismissed) dismissed(result == 1 ? std::optional(dialog->result()) : std::nullopt);
        }, AppKitModalCaption::system, std::nullopt, true);
}

bool EchoRoutesWindow::snapshot(const char* path) const {
    return impl_->window.visible() &&
        (impl_->popup.visible() ? impl_->popup.writePNG(path) : snapshotClassicDialogView(impl_->root, path));
}

}
