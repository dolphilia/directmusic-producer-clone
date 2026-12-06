#include "NativeExportToolbar.h"

#include "ClassicButtonPaint.h"
#include "ClassicDialogControls_mac.h"
#include "NativeIconAssets.h"
#include "NativeToolbarLayout_mac.h"
#include "NativeToolbarDockFrame.h"
#include "ProgressPaint.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <limits>
#include <utility>

@interface ProducerRangeProgressIndicator : NSView {
@public
    double fraction;
}
@end

@implementation ProducerRangeProgressIndicator
- (BOOL)isAccessibilityElement { return YES; }
- (BOOL)isAccessibilityEnabled { return YES; }
- (NSString*)accessibilityRole { return NSAccessibilityProgressIndicatorRole; }
- (NSString*)accessibilityTitle { return @"Audio export progress"; }
- (NSNumber*)accessibilityValue { return @(fraction); }
- (NSNumber*)accessibilityMinValue { return @0; }
- (NSNumber*)accessibilityMaxValue { return @1; }
- (NSView*)hitTest:(NSPoint)point {
    (void)point;
    return nil;
}
@end

namespace {

using Toolbar = desktop::NativeExportToolbar;
using Control = Toolbar::Control;
using Region = desktop::sequence::Rect;
constexpr auto controlCount = static_cast<std::size_t>(Control::count);
constexpr auto index(Control control) { return static_cast<std::size_t>(control); }

struct Layout {
    std::array<Region, 2> destinations;
    std::array<Region, controlCount> buttons;
    std::array<Region, 3> separators;
    int width, height;
};

Layout layoutFor(bool discard, int available) {
    constexpr int rowHeight = 30, top = 3, height = 24, spacing = 2;
    constexpr std::array gaps{0, 2, 0, 6, 2, 0, 0};
    const std::array widths{102, 28, 20, 102, 28, 20, discard ? 132 : 0};
    std::array<Region, widths.size()> frames{};
    Layout layout{};
    int x = 0, y = 0;
    std::size_t separator = 0;
    for (std::size_t i = 0; i < widths.size(); ++i) {
        if (widths[i] == 0) continue;
        if (x > 0 && x + gaps[i] + widths[i] > available) {
            x = 0;
            y += rowHeight;
        }
        if (x > 0 && gaps[i] > 0) {
            x += gaps[i];
            layout.separators[separator++] = {static_cast<float>(x - spacing - gaps[i] / 2),
                static_cast<float>(y + top), 2, height};
        }
        frames[i] = {static_cast<float>(x), static_cast<float>(y + top),
            static_cast<float>(std::min(widths[i], available)), height};
        x += widths[i] + spacing;
        layout.width = std::max(layout.width, x - spacing);
    }
    layout.destinations = {frames[0], frames[3]};
    layout.buttons = {frames[1], frames[2], frames[4], frames[5], frames[6]};
    layout.height = y + rowHeight;
    return layout;
}

constexpr std::array<const char*, controlCount> icons{"browse", "wave-capture", "browse", "midi-capture", nullptr};

}

namespace desktop {

struct NativeExportToolbar::Impl {
    std::function<void(Control)> activate, showOptions;
    std::array<State, controlCount> states{};
    std::array<std::string, 2> captions{}, tooltips{};
    bool discard = false;
    int contentWidth = 0;
    Layout layout{};
    ProducerClassicDialogView* clip = [ProducerClassicDialogView new];
    ProducerClassicDialogView* body = [ProducerClassicDialogView new];
    std::array<NSTextField*, 2> destinations{};
    std::array<ProducerClassicToolbarOptionButton*, controlCount> buttons{};
    sequence::View surface{[this](auto& painter) { paint(painter); }, {
        .failureVariable = "PRODUCER_EXPORT_TOOLBAR_SURFACE_FAILURE", .surfaceName = "Wave/MIDI Export toolbar",
        .stackBelowSubviews = true}};

    Impl() {
        clip.clipsToBounds = YES;
        [clip addSubview:body];
        constexpr std::array destinationTitles{"WAV capture destination", "MIDI capture destination"};
        for (std::size_t i = 0; i < destinations.size(); ++i) {
            destinations[i] = addClassicDialogLabel(body, {}, "");
            destinations[i].accessibilityLabel = [NSString stringWithUTF8String:destinationTitles[i]];
        }
        for (std::size_t i = 0; i < buttons.size(); ++i) {
            auto* button = [ProducerClassicToolbarOptionButton new];
            buttons[i] = button;
            const auto control = static_cast<Control>(i);
            const bool capture = control == Control::waveCapture || control == Control::midiCapture;
            button.buttonType = capture ? NSButtonTypePushOnPushOff : NSButtonTypeMomentaryPushIn;
            button.focusRingType = NSFocusRingTypeNone;
            button.target = button;
            button.action = @selector(invoke:);
            button->redraw = [this, i] { surface.invalidate(layout.buttons[i]); };
            button->activate = [this, control] { if (activate) activate(control); };
            if (capture) {
                button->opensOptionsOnRelease = control == Control::midiCapture;
                button->showOptions = [this, control] { if (showOptions) showOptions(control); };
            }
            [body addSubview:button];
            [button release];
        }
    }

    ~Impl() {
        detach();
        for (auto* button : buttons) {
            button->activate = {};
            button->showOptions = {};
            button->redraw = {};
        }
        [body release];
        [clip release];
    }

    void detach() {
        for (auto* button : buttons) [button resetPointerTracking];
        surface.detach();
        [clip removeFromSuperview];
    }

    void placeControls() {
        for (std::size_t i = 0; i < destinations.size(); ++i) destinations[i].frame = toolbarRect(layout.destinations[i]);
        for (std::size_t i = 0; i < buttons.size(); ++i) {
            auto* button = buttons[i];
            const auto frame = toolbarRect(layout.buttons[i]);
            const auto hidden = NSIsEmptyRect(frame);
            if (button.hidden != hidden) {
                [button resetPointerTracking];
                button.hidden = hidden;
            }
            if (!NSEqualRects(button.frame, frame)) button.frame = frame;
        }
    }

    void paint(sequence::Painter& painter) const {
        for (const auto separator : layout.separators)
            if (!separator.empty()) paintToolbarSeparator(painter, separator);
        for (std::size_t i = 0; i < captions.size(); ++i) {
            const auto b = layout.destinations[i];
            if (b.empty()) continue;
            painter.fill(b, 0xffeeeeee);
            painter.text({b.x + 3, b.y + 1, b.width - 6, b.height - 2}, captions[i],
                sequence::Font::caption, 11, 0xff000000, sequence::TextAlignment::left, 1, false,
                sequence::TextBaseline::nearestPoint);
            painter.fill({b.x, b.y, b.width, 1}, 0xff737373);
            painter.fill({b.x, b.y, 1, b.height}, 0xff737373);
            painter.fill({b.x, b.bottom() - 1, b.width, 1}, 0xffffffff);
            painter.fill({b.right() - 1, b.y, 1, b.height}, 0xffffffff);
        }
        for (std::size_t i = 0; i < buttons.size(); ++i) {
            const auto b = layout.buttons[i];
            if (b.empty()) continue;
            const auto& state = states[i];
            auto* button = buttons[i];
            const bool hovered = state.enabled && button->hovered;
            const bool pressed = (state.enabled && button->pressed) || state.selected;
            const bool focused = body.window.firstResponder == button;
            paintToolbarControl(painter, b, icons[i], state.title, state.enabled, hovered, pressed, focused);
        }
    }
};

NativeExportToolbar::NativeExportToolbar() : impl_(std::make_unique<Impl>()) {}
NativeExportToolbar::~NativeExportToolbar() = default;

void NativeExportToolbar::connect(std::function<void(Control)> activate, std::function<void(Control)> showOptions) {
    impl_->activate = std::move(activate);
    impl_->showOptions = std::move(showOptions);
}

void NativeExportToolbar::setDestination(Destination destination, std::string caption, std::string tooltip) {
    const auto i = static_cast<std::size_t>(destination);
    if (impl_->captions[i] == caption && impl_->tooltips[i] == tooltip) return;
    impl_->captions[i] = std::move(caption);
    impl_->tooltips[i] = std::move(tooltip);
    auto* label = impl_->destinations[i];
    label.stringValue = [NSString stringWithUTF8String:impl_->captions[i].c_str()];
    label.toolTip = [NSString stringWithUTF8String:impl_->tooltips[i].c_str()];
    impl_->surface.invalidate(impl_->layout.destinations[i]);
}

void NativeExportToolbar::setControl(Control control, State state) {
    const auto i = index(control);
    if (impl_->states[i] == state) return;
    auto* button = impl_->buttons[i];
    button.title = [NSString stringWithUTF8String:state.title.c_str()];
    button.toolTip = [NSString stringWithUTF8String:state.tooltip.c_str()];
    button.enabled = state.enabled;
    button.state = state.selected ? NSControlStateValueOn : NSControlStateValueOff;
    impl_->states[i] = std::move(state);
    impl_->surface.invalidate(impl_->layout.buttons[i]);
}

void NativeExportToolbar::setDiscardVisible(bool visible) {
    if (impl_->discard == visible) return;
    impl_->discard = visible;
    if (impl_->contentWidth > 0) {
        impl_->layout = layoutFor(visible, impl_->contentWidth);
        impl_->placeControls();
        impl_->surface.invalidate(toolbarRegion(impl_->body.bounds));
    }
}

int NativeExportToolbar::contentWidth() const { return layoutFor(impl_->discard, std::numeric_limits<int>::max()).width; }
int NativeExportToolbar::heightForWidth(int width) const { return layoutFor(impl_->discard, width).height; }

void NativeExportToolbar::attach(void* host, sequence::Rect frame, sequence::Rect clip, bool insideHost) {
    if (!placeToolbarContent(static_cast<NSView*>(host), impl_->clip, impl_->body, frame, clip, insideHost)) {
        impl_->detach();
        return;
    }
    impl_->contentWidth = static_cast<int>(frame.width);
    impl_->layout = layoutFor(impl_->discard, impl_->contentWidth);
    impl_->placeControls();
    impl_->surface.attach(impl_->body, {0, 0, frame.width, frame.height});
}

void NativeExportToolbar::focus(Control control) {
    auto* button = impl_->buttons[index(control)];
    if (button.enabled && button.window.isVisible && !NSIsEmptyRect(visibleToolbarControl(button))) {
        if (!button.window.isKeyWindow) [button.window makeKeyAndOrderFront:nil];
        [button.window makeFirstResponder:button];
    }
}

bool NativeExportToolbar::displayed() const { return impl_->body.window.isVisible; }
bool NativeExportToolbar::hovered(Control control) const { return displayed() && impl_->buttons[index(control)]->hovered; }
void* NativeExportToolbar::menuHost() const { return impl_->body; }

sequence::Rect NativeExportToolbar::menuAnchor(Control control) const {
    const auto b = impl_->layout.buttons[index(control)];
    return b.empty() ? sequence::Rect{} : sequence::Rect{b.x, b.bottom() - 1, 1, 1};
}

struct NativeRangeExportToolbar::Impl {
    using Clock = std::chrono::steady_clock;
    static constexpr auto caption = "Cancel Export";

    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    ProducerRangeProgressIndicator* indicator = [ProducerRangeProgressIndicator new];
    ProducerClassicToolbarButton* cancelButton = [ProducerClassicToolbarButton new];
    std::array<sequence::Rect, 2> rows{};
    sequence::Rect progressFrame, cancelFrame;
    std::string message;
    double displayedFraction = -1.0;
    Clock::time_point lastUpdate;
    sequence::View chrome{[this](auto& painter) {
        for (const auto row : rows)
            if (!row.empty()) paintDockedToolbarBevel(painter, row);
        ClassicButtonState state{caption, 12, static_cast<bool>(cancelButton.enabled),
            static_cast<bool>(cancelButton->hovered), static_cast<bool>(cancelButton->pressed),
            false, cancelButton.window.firstResponder == cancelButton};
        state.minimumLabelScale = 0.7f;
        paintClassicButton(painter, cancelFrame, state);
    }, {.surfaceName = "Audio export toolbar", .stackBelowSubviews = true}};
    sequence::View progress{[this](auto& painter) {
        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now().time_since_epoch());
        paintClassicProgress(painter, progressFrame, {displayedFraction, static_cast<std::uint32_t>(elapsed.count() / 40)}, message);
    }, {.unavailableMessage = "Progress unavailable", .failureVariable = "PRODUCER_PROGRESS_SURFACE_FAILURE",
        .surfaceName = "Progress bar"}};

    explicit Impl(std::function<void()> cancel) {
        root.clipsToBounds = YES;
        cancelButton.title = [NSString stringWithUTF8String:caption];
        cancelButton.buttonType = NSButtonTypeMomentaryPushIn;
        cancelButton.focusRingType = NSFocusRingTypeNone;
        cancelButton.target = cancelButton;
        cancelButton.action = @selector(invoke:);
        cancelButton->activate = std::move(cancel);
        cancelButton->preservesMouseFocus = YES;
        cancelButton->redraw = [this] { chrome.invalidate(cancelFrame); };
        [root addSubview:indicator];
        [root addSubview:cancelButton];
    }

    ~Impl() {
        detach();
        cancelButton->activate = {};
        cancelButton->redraw = {};
        [cancelButton release];
        [indicator release];
        [root release];
    }

    void detach() {
        if (!root.superview) return;
        [cancelButton resetPointerTracking];
        progress.detach();
        chrome.detach();
        [root removeFromSuperview];
        displayedFraction = -1;
    }

    int place(NSView* parent, int top, int width) {
        if (!parent || width <= 0) {
            detach();
            return 0;
        }
        constexpr int inset = 4, step = 30, progressWidth = 224, buttonWidth = 106;
        constexpr int buttonStart = inset + progressWidth + 2;
        constexpr int oneRowWidth = buttonStart + buttonWidth + 4;
        const auto wrapped = width < oneRowWidth;
        const auto height = wrapped ? 2 * step : step;
        rows[0] = {0, 0, static_cast<float>(wrapped ? std::min(width, buttonStart + 2) : oneRowWidth), step};
        rows[1] = wrapped ? sequence::Rect{0, step, static_cast<float>(std::min(width, inset + buttonWidth + 4)), step}
                          : sequence::Rect{};
        const auto visibleWidth = std::max(0, width - 2 * inset);
        const auto indicatorFrame = sequence::Rect{inset, 3, static_cast<float>(std::min(progressWidth, visibleWidth)), 24};
        progressFrame = {0, 0, indicatorFrame.width, indicatorFrame.height};
        cancelFrame = {static_cast<float>(wrapped ? inset : buttonStart), static_cast<float>(wrapped ? step + 3 : 3),
            static_cast<float>(std::min(buttonWidth, visibleWidth)), 24};
        const auto bodyWidth = std::max(rows[0].width, rows[1].width);
        const float y = parent.isFlipped ? top : NSMaxY(parent.bounds) - top - height;
        const auto frame = NSMakeRect(0, y, bodyWidth, height);
        if (!NSEqualRects(root.frame, frame)) root.frame = frame;
        if (root.superview != parent) {
            [root removeFromSuperview];
            [parent addSubview:root];
        }
        indicator.frame = toolbarRect(indicatorFrame);
        cancelButton.frame = toolbarRect(cancelFrame);
        chrome.attach(root, {0, 0, bodyWidth, static_cast<float>(height)});
        chrome.invalidate({0, 0, bodyWidth, static_cast<float>(height)});
        progress.attach(indicator, progressFrame);
        progress.invalidate(progressFrame);
        return height;
    }

    void setProgress(double fraction, std::string status, bool cancellable) {
        const auto now = Clock::now();
        const auto elapsed = std::chrono::duration<double>(now - std::exchange(lastUpdate, now)).count();
        const auto next = displayedFraction >= 0 && displayedFraction < fraction && fraction < 1
            ? std::min(fraction, displayedFraction + elapsed * 0.8) : fraction;
        if (next != displayedFraction || next < 0 || message != status) {
            displayedFraction = next;
            message = std::move(status);
            progress.invalidate(progressFrame);
        }
        if (cancelButton.enabled != cancellable) {
            cancelButton.enabled = cancellable;
            chrome.invalidate(cancelFrame);
        }
        if (indicator->fraction != fraction) {
            indicator->fraction = fraction;
            if (indicator.window) NSAccessibilityPostNotification(indicator, NSAccessibilityValueChangedNotification);
        }
    }
};

NativeRangeExportToolbar::NativeRangeExportToolbar(std::function<void()> cancel)
    : impl_(std::make_unique<Impl>(std::move(cancel))) {}
NativeRangeExportToolbar::~NativeRangeExportToolbar() = default;

int NativeRangeExportToolbar::place(void* windowContent, int top, int width) {
    return impl_->place(static_cast<NSView*>(windowContent), top, width);
}
void NativeRangeExportToolbar::detach() { impl_->detach(); }
void NativeRangeExportToolbar::setProgress(double fraction, std::string status, bool cancellable) {
    impl_->setProgress(fraction, std::move(status), cancellable);
}

}
