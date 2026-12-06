#include "PChannelListWindow.h"
#include "PChannelListValues.h"

#include "../appearance/AppKitModalWindow.h"
#include "../appearance/ClassicChoicePopup.h"
#include "../appearance/ClassicDialogControls_mac.h"
#include "../appearance/ClassicTextInput.h"
#include "../appearance/PChannelFormPaint.h"
#include "../sequence/SequenceView.h"

#include <array>
#include <charconv>

@interface ProducerPChannelStepper : ProducerClassicDialogButton
@end

@implementation ProducerPChannelStepper
- (BOOL)acceptsFirstResponder { return NO; }
@end

namespace desktop {
namespace {
using sequence::Rect;
using Layout = PChannelListWindow::Layout;
constexpr std::size_t add = 0, block = 1, remove = 2, accept = 3, cancel = 4, up = 5, down = 6;

struct FormLayout {
    Rect bounds, list, group, input, inputLabel, listLabel, name;
    std::array<Rect, 7> buttons;
};

constexpr FormLayout bandLayout{{0, 0, 340, 166}, {13, 24, 136, 104}, {161, 9, 165, 77},
    {246, 28, 33, 19}, {177, 27, 67, 20}, {13, 7, 136, 17}, {},
    {{{215, 57, 61, 22}, {}, {19, 133, 126, 22}, {184, 133, 68, 22}, {259, 133, 68, 22},
      {279, 28, 16, 9}, {279, 37, 16, 10}}}};
constexpr FormLayout groupLayout{{0, 0, 448, 199}, {299, 24, 136, 123}, {13, 9, 274, 98},
    {103, 25, 43, 16}, {25, 25, 74, 16}, {304, 5, 130, 18}, {24, 50, 139, 17},
    {{{176, 24, 102, 21}, {176, 51, 102, 21}, {176, 78, 102, 21}, {299, 166, 67, 21},
      {369, 166, 67, 21}, {146, 25, 16, 8}, {146, 33, 16, 8}}}};

NSRect nativeRect(Rect rect) { return NSMakeRect(rect.x, rect.y, rect.width, rect.height); }

ClassicTextInput::Style inputStyle() {
    return {.size = 11, .selection = 0xff0067b8, .selectionInk = 0xffffffff, .textInset = {3, 0},
        .editingInset = {3, 0}, .border = ClassicTextInput::Border::simpleInset, .digitLimit = 10};
}

std::string channelNumber(std::uint32_t value) { return std::to_string(static_cast<std::uint64_t>(value) + 1); }
}

struct PChannelListWindow::Impl {
    Impl(Channels values, std::uint32_t limit, Layout variant, ChannelName lookup, Channels occupied)
        : channels(std::move(values), std::move(occupied), limit), variant(variant),
          layout(variant == Layout::band ? bandLayout : groupLayout), lookup(std::move(lookup)),
          number("PChannel to add", "", {
              [this](std::string) { addChannel(false); },
              [this](bool requested) { if (requested) window.finish(0); },
              [this](std::string) { refreshButtons(); },
              [this](bool backwards) { moveFocus(backwards); },
              {}, [this](int delta) { step(delta); }
          }, inputStyle()),
          list({"PChannels", 12, {.selection = variant == Layout::mute ? 0xff0078d7u : 0xff0067b8u, .inset = 3},
              "PRODUCER_PCHANNEL_SURFACE_FAILURE", "PChannel choices", "Unavailable",
              {}, 0xffffffff, false, true, true, variant != Layout::band, "PChannel list position"},
              [this](int) { refreshButtons(); }),
          surface([this](auto& painter) { paint(painter); },
              {.unavailableMessage = "PChannel form unavailable", .failureVariable = "PRODUCER_PCHANNEL_FORM_SURFACE_FAILURE",
               .surfaceName = "PChannel form", .stackBelowSubviews = true}) {
        [root addSubview:inputAnchor];
        addClassicDialogLabel(root, layout.listLabel, "PChannels:");
        addClassicDialogLabel(root, layout.inputLabel, "PChannel:");
        addClassicDialogLabel(root, layout.group, "Add PChannel");
        if (!layout.name.empty()) {
            name = [[[ProducerClassicDialogView alloc] initWithFrame:nativeRect(layout.name)] autorelease];
            [name setAccessibilityElement:YES];
            [name setAccessibilityRole:NSAccessibilityStaticTextRole];
            [name setAccessibilityTitle:@"PChannel name"];
            [root addSubview:name];
        }
        const std::array captions{variant == Layout::band ? @"Add" : @"Add >>", @"Add Next 16 >>",
            variant == Layout::band ? @"Remove Selected" : @"<< Remove", @"OK", @"Cancel",
            @"Increase PChannel", @"Decrease PChannel"};
        for (std::size_t index = 0; index < buttons.size(); ++index) {
            if (layout.buttons[index].empty()) continue;
            auto* button = index < up ? [ProducerClassicDialogButton new] : [ProducerPChannelStepper new];
            button.title = captions[index];
            button.frame = nativeRect(layout.buttons[index]);
            button.buttonType = NSButtonTypeMomentaryPushIn;
            button.focusRingType = NSFocusRingTypeNone;
            button.target = button;
            button.action = @selector(invoke:);
            button->redraw = [this] { surface.invalidate(layout.bounds); };
            button->activate = [this, index] { perform(index); };
            [root addSubview:button];
            buttons[index] = button;
            [button release];
        }
        setCandidate(0);
        reloadRows(-1);
    }

    ~Impl() {
        window.close();
        [inputAnchor release];
        [root release];
    }

    bool attach(NSView* anchor) {
        if (!anchor.window) return false;
        root.frame = anchor.bounds;
        inputAnchor.frame = root.bounds;
        [anchor addSubview:root];
        surface.attach(root, layout.bounds);
        if (!number.attach(inputAnchor, layout.input) || !list.attach(root, layout.list)) return false;
        monitor = [NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown
            handler:^NSEvent*(NSEvent* event) { return key(event); }];
        if (variant == Layout::band) [root.window makeFirstResponder:static_cast<NSView*>(list.nativeView())];
        else number.focus();
        return true;
    }

    void detach() {
        if (monitor) [NSEvent removeMonitor:std::exchange(monitor, nil)];
        number.detach(false);
        list.detach();
        surface.detach();
        [root removeFromSuperview];
    }

    NSEvent* key(NSEvent* event) {
        if (event.window != root.window || number.focused()) return event;
        const auto current = root.window.firstResponder;
        switch (event.keyCode) {
            case 53: window.finish(0); return nil;
            case 36: case 76:
                if (current == list.nativeView() && list.selectedRow() >= 0) return nil;
                window.finish(current == buttons[cancel] ? 0 : 1);
                return nil;
            case 48: moveFocus((event.modifierFlags & NSEventModifierFlagShift) != 0); return nil;
            case 49:
                for (auto* button : buttons) {
                    if (!button || current != button) continue;
                    [button invoke:button];
                    return nil;
                }
                return event;
            default: return event;
        }
    }

    void moveFocus(bool backwards) {
        auto* input = static_cast<NSView*>(number.accessibilityHandle());
        auto* rows = static_cast<NSView*>(list.nativeView());
        const auto order = variant == Layout::band
            ? std::array<NSView*, 7>{rows, input, buttons[add], buttons[remove], buttons[accept], buttons[cancel], nil}
            : std::array<NSView*, 7>{input, buttons[add], buttons[block], buttons[remove], rows, buttons[accept], buttons[cancel]};
        const auto current = number.focused() ? input : root.window.firstResponder;
        const auto first = std::ranges::find(order, current) - order.begin();
        const int size = static_cast<int>(order.size());
        const auto direction = backwards ? -1 : 1;
        for (int step = 1; step <= size; ++step) {
            auto* next = order[static_cast<std::size_t>((first + size + direction * step) % size)];
            if (next == input) { number.focus(); return; }
            if (next && [root.window makeFirstResponder:next]) return;
        }
    }

    void perform(std::size_t index) {
        switch (index) {
            case add:
                addChannel(false);
                if (variant == Layout::mute && buttons[add].enabled) [root.window makeFirstResponder:buttons[add]];
                break;
            case block: addChannel(true); break;
            case remove: removeSelected(); break;
            case accept: window.finish(1); break;
            case cancel: window.finish(0); break;
            default: step(index == up ? 1 : -1); break;
        }
    }

    std::string channelName(std::uint32_t value) const {
        auto name = lookup ? lookup(value) : std::string{};
        return name.empty() ? channelNumber(value) : name;
    }

    std::int64_t enteredNumber() const {
        const auto text = number.text();
        std::int64_t value{};
        return std::from_chars(text.data(), text.data() + text.size(), value).ec == std::errc{} ? value : 0;
    }

    void refreshButtons() {
        const auto value = enteredNumber();
        const bool enabled = channels.candidate(value).has_value();
        buttons[add].enabled = enabled;
        buttons[block].enabled = enabled;
        buttons[remove].enabled = list.selectedRow() >= 0;
        if (name) {
            nameText = value >= 1 && value <= channels.limit ? channelName(static_cast<std::uint32_t>(value - 1)) : std::string{};
            [name setAccessibilityValue:[NSString stringWithUTF8String:nameText.c_str()]];
        }
        surface.invalidate(layout.bounds);
    }

    void step(int delta) {
        number.setText(std::to_string(std::clamp<std::int64_t>(enteredNumber() + delta, 1, channels.limit)));
        refreshButtons();
    }

    void setCandidate(std::uint32_t start) {
        const auto value = channels.next(start);
        number.setText(value < channels.limit ? channelNumber(value) : std::string{});
        refreshButtons();
    }

    void reloadRows(int selected) {
        std::vector<ClassicPopupItem> rows;
        rows.reserve(channels.values.size());
        for (const auto channel : channels.values) {
            auto caption = channelNumber(channel);
            if (variant != Layout::band) caption += " - " + channelName(channel);
            rows.push_back({static_cast<int>(rows.size()) + 1, std::move(caption), 11, true});
        }
        list.setItems(std::move(rows), selected);
        refreshButtons();
    }

    void addChannel(bool byBlock) {
        const auto value = channels.candidate(enteredNumber());
        if (!value) return;
        const auto row = byBlock ? channels.addBlock(*value, variant == Layout::toolGraph) : channels.add(*value);
        reloadRows(row);
        setCandidate(byBlock ? channels.blockEnd(*value) : *value + 1);
    }

    void removeSelected() {
        channels.remove(list.selectedRows());
        reloadRows(-1);
        if (variant != Layout::toolGraph) setCandidate(0);
        if (root.window.firstResponder == buttons[remove]) [root.window makeFirstResponder:static_cast<NSView*>(list.nativeView())];
    }

    void paint(sequence::Painter& painter) const {
        PChannelFormFace form{layout.bounds, layout.list, {layout.group, "Add PChannel"},
            {layout.inputLabel, "PChannel:"}, {layout.listLabel, "PChannels:"}, {layout.name, nameText}, {}, {}};
        const auto current = root.window.firstResponder;
        for (std::size_t index = 0; index < form.buttons.size(); ++index) {
            auto* button = buttons[index];
            if (!button) continue;
            form.buttons[index] = {layout.buttons[index], {button.title.UTF8String, 11, button.enabled != NO,
                false, button->pressed != NO, index == accept, current == button}};
        }
        form.spins = {{{layout.buttons[up], true, buttons[up]->pressed != NO},
                       {layout.buttons[down], true, buttons[down]->pressed != NO}}};
        paintPChannelForm(painter, form);
    }

    PChannelListValues channels;
    Layout variant;
    const FormLayout& layout;
    ChannelName lookup;
    ClassicTextInput number;
    ClassicChoiceList list;
    std::string nameText;
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    ProducerClassicDialogView* inputAnchor = [ProducerClassicDialogView new];
    ProducerClassicDialogView* name = nil;
    std::array<ProducerClassicDialogButton*, 7> buttons{};
    id monitor = nil;
    sequence::View surface;
    AppKitModalWindow window;
};

PChannelListWindow::PChannelListWindow(Channels channels, std::uint32_t limit, Layout layout,
        ChannelName channelName, Channels occupied)
    : impl_(std::make_unique<Impl>(std::move(channels), limit, layout, std::move(channelName), std::move(occupied))) {}

PChannelListWindow::~PChannelListWindow() = default;

bool PChannelListWindow::show(void* owner, sequence::Point centre, Rect display, const char* title, Completion complete) {
    auto* content = impl_.get();
    auto frame = content->layout.bounds;
    frame.x = std::clamp(centre.x - frame.width / 2, display.x + 12,
        std::max(display.x + 12, display.right() - frame.width - 12));
    frame.y = std::clamp(centre.y - frame.height / 2, display.y + 12,
        std::max(display.y + 12, display.bottom() - frame.height - 12));
    return content->window.show(owner, title, static_cast<int>(frame.width), static_cast<int>(frame.height),
        [content](void* anchor) { return content->attach(static_cast<NSView*>(anchor)); },
        [content] { content->detach(); },
        [content, complete = std::move(complete)](int result) {
            if (!complete) return;
            const auto initial = content->channels.initial;
            if (result == 1) {
                const auto values = content->channels.values;
                complete(initial, values);
            } else complete(initial, initial);
        }, AppKitModalCaption::system, frame);
}

bool PChannelListWindow::active() const { return impl_->window.active(); }

bool PChannelListWindow::snapshot(const char* path) const {
    return impl_->window.visible() && snapshotClassicDialogView(impl_->root, path);
}

}
