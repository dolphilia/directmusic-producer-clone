#include "NewFileWindow.h"

#include "../appearance/AppKitModalWindow.h"
#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ClassicChoicePopup.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/PropertyFrame.h"
#include "../sequence/SequenceView.h"

#include <algorithm>
#include <array>
#include <utility>

namespace desktop {
namespace {
using sequence::Rect;
constexpr Rect bounds{0, 0, NewFileWindow::width, NewFileWindow::height};
constexpr Rect typesLabel{15, 0, 202, 18}, typesFrame{15, 18, 202, 173};
constexpr Rect nameLabel{15, 201, 202, 17}, nameFrame{15, 219, 202, 20};
constexpr std::array<Rect, 3> buttonFrames{{{11, 240, 206, 22}, {15, 270, 88, 21}, {129, 270, 88, 21}}};
enum Button : std::size_t { defaults, accept, cancel };

ClassicTextInput::Style nameStyle() {
    return {.size = 11, .selection = 0xff0066b8, .selectionInk = 0xffffffff, .textInset = {3, 2},
        .editingInset = {2, 2}, .border = ClassicTextInput::Border::inset};
}

NSRect nativeRect(Rect rect) { return NSMakeRect(rect.x, rect.y, rect.width, rect.height); }
}

struct NewFileWindow::Impl {
    Impl(Labels text, std::vector<std::string> types, NormalizeName normalize)
        : labels(std::move(text)), normalizeName(std::move(normalize)),
          name(labels.name, "", {
              [this](std::string) { finish(); },
              [this](bool requested) { if (requested) modal.finish(0); },
              [this](std::string) { update(); },
              [this](bool backwards) { moveFocus(backwards); },
              [this](std::string) { update(); }
          }, nameStyle()),
          list({labels.types, 12, {.selection = 0xff0066b8u, .inset = 2}, "PRODUCER_NEW_FILE_LIST_SURFACE_FAILURE",
              "New file types", "File types unavailable", {}, 0xffffffff, false, true, true},
              [this](int) { update(); }),
          surface([this](auto& painter) { paint(painter); },
              {.unavailableMessage = "New file form unavailable", .failureVariable = "PRODUCER_NEW_FILE_FORM_SURFACE_FAILURE",
               .surfaceName = "New file form", .stackBelowSubviews = true}) {
        [root addSubview:inputAnchor];
        addClassicDialogLabel(root, typesLabel, labels.typesLabel.c_str());
        addClassicDialogLabel(root, nameLabel, labels.nameLabel.c_str());
        const std::array captions{labels.defaults.c_str(), "OK", labels.cancel.c_str()};
        for (std::size_t index = 0; index < buttons.size(); ++index) {
            auto* button = index == defaults ? [ProducerClassicDialogCheckBox new] : [ProducerClassicDialogButton new];
            button.title = [NSString stringWithUTF8String:captions[index]];
            button.frame = nativeRect(buttonFrames[index]);
            button.buttonType = NSButtonTypeMomentaryPushIn;
            button.focusRingType = NSFocusRingTypeNone;
            button.target = button;
            button.action = @selector(invoke:);
            button->redraw = [this] { surface.invalidate(bounds); };
            button->activate = [this, index] { activate(index); };
            [root addSubview:button];
            buttons[index] = button;
            [button release];
        }
        buttons[defaults].state = NSControlStateValueOn;
        std::vector<ClassicPopupItem> rows;
        rows.reserve(types.size());
        for (auto& type : types) rows.push_back({static_cast<int>(rows.size()) + 1, std::move(type), 12.9f, true});
        list.setItems(std::move(rows), 0);
        update();
    }

    ~Impl() {
        modal.close();
        [inputAnchor release];
        [root release];
    }

    bool attach(NSView* anchor) {
        if (!anchor.window) return false;
        root.frame = anchor.bounds;
        inputAnchor.frame = root.bounds;
        [anchor addSubview:root];
        surface.attach(root, bounds);
        if (!name.attach(inputAnchor, nameFrame) || !list.attach(root, typesFrame)) return false;
        [root.window makeFirstResponder:static_cast<NSView*>(list.nativeView())];
        keyMonitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return key(event); }];
        return true;
    }

    void detach() {
        if (keyMonitor) [NSEvent removeMonitor:std::exchange(keyMonitor, nil)];
        name.detach(false);
        list.detach();
        surface.detach();
        [root removeFromSuperview];
    }

    bool usesDefaultNames() const { return buttons[defaults].state == NSControlStateValueOn; }

    void update() {
        name.setEnabled(!usesDefaultNames());
        buttons[accept].enabled = list.selectedRow() >= 0 && (usesDefaultNames() || !normalizeName(name.text()).empty());
        surface.invalidate(bounds);
    }

    void finish() { if (buttons[accept].enabled) modal.finish(1); }

    void activate(std::size_t button) {
        if (button == defaults) {
            auto* check = buttons[defaults];
            check.state = usesDefaultNames() ? NSControlStateValueOff : NSControlStateValueOn;
            NSAccessibilityPostNotification(check, NSAccessibilityValueChangedNotification);
            update();
            if (!usesDefaultNames()) name.focus();
        } else if (button == accept) finish();
        else modal.finish(0);
    }

    void moveFocus(bool backwards) {
        auto* input = static_cast<NSView*>(name.accessibilityHandle());
        const std::array<NSView*, 5> order{static_cast<NSView*>(list.nativeView()), input,
            buttons[defaults], buttons[accept], buttons[cancel]};
        const auto current = name.focused() ? input : root.window.firstResponder;
        const auto first = std::ranges::find(order, current) - order.begin();
        const auto count = static_cast<int>(order.size());
        const auto direction = backwards ? -1 : 1;
        for (int step = 1; step <= count; ++step) {
            auto* next = order[static_cast<std::size_t>((first + count + direction * step) % count)];
            if (next == input) {
                if (!usesDefaultNames() && name.focus()) return;
            } else if ([root.window makeFirstResponder:next]) return;
        }
    }

    NSEvent* key(NSEvent* event) {
        if (event.window != root.window || name.focused()) return event;
        const auto current = root.window.firstResponder;
        switch (event.keyCode) {
            case 53: modal.finish(0); return nil;
            case 36: case 76: activate(current == buttons[cancel] ? cancel : accept); return nil;
            case 48: moveFocus((event.modifierFlags & NSEventModifierFlagShift) != 0); return nil;
            case 49:
                for (auto* button : buttons) {
                    if (current != button) continue;
                    [button invoke:button];
                    return nil;
                }
                return event;
            default: return event;
        }
    }

    void paint(sequence::Painter& painter) const {
        painter.fill(bounds, 0xffefefef);
        painter.text(typesLabel, labels.typesLabel, sequence::Font::caption, 11, 0xff000000);
        painter.text(nameLabel, labels.nameLabel, sequence::Font::caption, 11, 0xff000000);
        const auto current = root.window.firstResponder;
        auto* check = buttons[defaults];
        paintPropertyCheck(painter, buttonFrames[defaults], labels.defaults, labels.defaultsHeight,
            true, usesDefaultNames(), check->pressed != NO, current == check);
        for (const auto index : {accept, cancel}) {
            auto* button = buttons[index];
            paintClassicButton(painter, buttonFrames[index], {button.title.UTF8String, index == accept ? 11 : labels.cancelHeight,
                button.enabled != NO, false, button->pressed != NO,
                index == cancel ? current == button : current != buttons[cancel], current == button});
        }
    }

    Labels labels;
    NormalizeName normalizeName;
    ClassicTextInput name;
    ClassicChoiceList list;
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    ProducerClassicDialogView* inputAnchor = [ProducerClassicDialogView new];
    std::array<ProducerClassicDialogButton*, 3> buttons{};
    id keyMonitor = nil;
    sequence::View surface;
    AppKitModalWindow modal;
};

NewFileWindow::NewFileWindow(Labels labels, std::vector<std::string> types, NormalizeName normalize)
    : impl_(std::make_unique<Impl>(std::move(labels), std::move(types), std::move(normalize))) {}

NewFileWindow::~NewFileWindow() = default;

bool NewFileWindow::show(void* owner, Rect screenContentBounds, Accept accepted) {
    auto* content = impl_.get();
    return content->modal.show(owner, content->labels.title.c_str(), width, height,
        [content](void* view) { return content->attach(static_cast<NSView*>(view)); },
        [content] { content->detach(); },
        [content, accepted = std::move(accepted)](int result) {
            if (result == 1 && accepted) accepted(content->list.selectedRows(),
                content->normalizeName(content->name.text()), content->usesDefaultNames());
        }, AppKitModalCaption::system, screenContentBounds);
}

bool NewFileWindow::snapshot(const char* path) const {
    return impl_->modal.visible() && snapshotClassicDialogView(impl_->root, path);
}

}
