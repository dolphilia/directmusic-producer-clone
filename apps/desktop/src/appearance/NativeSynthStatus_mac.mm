#include "NativeSynthStatus.h"

#include "ClassicButtonPaint.h"
#include "ClassicDialogControls_mac.h"
#include "NativeToolbarLayout_mac.h"

#include <cmath>
#include <utility>

namespace {

using desktop::sequence::Rect;

constexpr std::array fields{
    Rect{0, 4, 211, 22}, Rect{217, 4, 208, 22}, Rect{430, 4, 128, 22}, Rect{564, 4, 102, 22}
};
constexpr Rect resetFrame{672, 4, 40, 22};
constexpr std::array captions{"CPU", "Voices", "Memory Use", "Latency"};
constexpr std::array tooltips{
    "Audio callback time as a percentage of its block period. Peak time is measured from the last Reset or device start.",
    "Active voices at the end of each audio callback. Peak time uses Primary elapsed time during playback, or the device clock for standalone voices.",
    "Decoded PCM and Wave stream caches in loaded playback plans. Shared storage is counted once per renderer."
};

}

@interface ProducerSynthReadout : NSView
@property(copy) NSString* statusText;
@end

@interface ProducerSynthResetButton : ProducerClassicExactButton
@end

@implementation ProducerSynthResetButton
- (BOOL)isAccessibilityElement { return !NSIsEmptyRect(desktop::visibleToolbarControl(self)) && [super isAccessibilityElement]; }
- (NSRect)accessibilityFrame {
    return [self.window convertRectToScreen:[self convertRect:desktop::visibleToolbarControl(self) toView:nil]];
}
@end

@implementation ProducerSynthReadout
@synthesize statusText = _statusText;
- (void)dealloc {
    [_statusText release];
    [super dealloc];
}
- (BOOL)isAccessibilityElement { return !NSIsEmptyRect(desktop::visibleToolbarControl(self)); }
- (BOOL)isAccessibilityEnabled { return YES; }
- (NSString*)accessibilityRole { return NSAccessibilityStaticTextRole; }
- (NSString*)accessibilityValue { return self.statusText; }
- (NSString*)accessibilityHelp { return self.toolTip; }
- (NSRect)accessibilityFrame {
    return [self.window convertRectToScreen:[self convertRect:desktop::visibleToolbarControl(self) toView:nil]];
}
- (NSView*)hitTest:(NSPoint)point { (void)point; return nil; }
@end

namespace desktop {

struct NativeSynthStatus::Impl {
    ProducerClassicDialogView* clipView = [ProducerClassicDialogView new];
    ProducerClassicDialogView* content = [ProducerClassicDialogView new];
    std::array<ProducerSynthReadout*, fields.size()> readouts{};
    ProducerSynthResetButton* reset = [ProducerSynthResetButton new];
    SynthStatusReadouts status;
    sequence::View surface{[this](auto& painter) { paint(painter); }, {
        .failureVariable = "PRODUCER_SYNTH_STATUS_SURFACE_FAILURE", .surfaceName = "Synth Status controls",
        .stackBelowSubviews = true}};

    explicit Impl(std::function<void()> onReset) {
        clipView.clipsToBounds = YES;
        [clipView addSubview:content];
        for (std::size_t index = 0; index < readouts.size(); ++index) {
            auto* readout = [[ProducerSynthReadout alloc] initWithFrame:toolbarRect(fields[index])];
            readout.accessibilityLabel = [NSString stringWithUTF8String:captions[index]];
            readout.statusText = @"";
            if (index < tooltips.size()) readout.toolTip = [NSString stringWithUTF8String:tooltips[index]];
            [content addSubview:readout];
            [readout release];
            readouts[index] = readout;
        }
        reset.frame = toolbarRect(resetFrame);
        reset.title = @"Reset";
        reset.toolTip = @"Reset peaks";
        reset.enabled = NO;
        reset.buttonType = NSButtonTypeMomentaryPushIn;
        reset.focusRingType = NSFocusRingTypeNone;
        reset.target = reset;
        reset.action = @selector(invoke:);
        reset->activate = std::move(onReset);
        reset->redraw = [this] { surface.invalidate(resetFrame); };
        [content addSubview:reset];
    }

    ~Impl() {
        surface.detach();
        [clipView removeFromSuperview];
        [reset release];
        [content release];
        [clipView release];
    }

    void paint(sequence::Painter& painter) const {
        for (std::size_t index = 0; index < fields.size(); ++index) {
            const auto rect = fields[index];
            painter.fill(rect, 0xffeeeeee);
            painter.text({rect.x + 3, rect.y + 1, rect.width - 6, rect.height - 2}, status.text[index],
                sequence::Font::caption, 11, 0xff000000, sequence::TextAlignment::centre,
                1, false, sequence::TextBaseline::nearestPoint);
            painter.fill({rect.x, rect.y, rect.width, 1}, 0xff737373);
            painter.fill({rect.x, rect.y, 1, rect.height}, 0xff737373);
            painter.fill({rect.x, rect.bottom() - 1, rect.width, 1}, 0xffffffff);
            painter.fill({rect.right() - 1, rect.y, 1, rect.height}, 0xffffffff);
            const auto next = index + 1 < fields.size() ? fields[index + 1] : resetFrame;
            const auto x = std::floor((rect.right() + next.x - 2) / 2);
            painter.fill({x, next.y + 2, 1, next.height - 4}, 0xffadadad);
            painter.fill({x + 1, next.y + 2, 1, next.height - 4}, 0xfffafafa);
        }
        paintClassicButton(painter, resetFrame, {.label = "Reset", .enabled = reset.enabled == YES,
            .pressed = reset->pressed == YES, .focused = reset.window.firstResponder == reset,
            .labelVerticalInset = 0});
    }

    void setReadout(std::size_t index, std::string text) {
        if (status.text[index] == text) return;
        status.text[index] = std::move(text);
        readouts[index].statusText = [NSString stringWithUTF8String:status.text[index].c_str()];
        surface.invalidate(fields[index]);
    }
};

NativeSynthStatus::NativeSynthStatus(std::function<void()> reset) : impl_(std::make_unique<Impl>(std::move(reset))) {}
NativeSynthStatus::~NativeSynthStatus() = default;

void NativeSynthStatus::attach(void* host, sequence::Rect frame, sequence::Rect clip, bool insideHost) {
    if (!placeToolbarContent(static_cast<NSView*>(host), impl_->clipView, impl_->content, frame, clip, insideHost)) {
        detach();
        return;
    }
    impl_->surface.attach(impl_->content, {0, 0, frame.width, frame.height});
}

void NativeSynthStatus::detach() {
    impl_->surface.detach();
    [impl_->clipView removeFromSuperview];
}

void NativeSynthStatus::clearCpu() { impl_->setReadout(0, {}); }

void NativeSynthStatus::update(SynthStatusReadouts status) {
    for (std::size_t index = 0; index < status.text.size(); ++index)
        impl_->setReadout(index, std::move(status.text[index]));
    if (impl_->status.latencyHelp != status.latencyHelp) {
        impl_->status.latencyHelp = std::move(status.latencyHelp);
        impl_->readouts.back().toolTip = [NSString stringWithUTF8String:impl_->status.latencyHelp.c_str()];
    }
    if (impl_->status.canReset != status.canReset) {
        impl_->status.canReset = status.canReset;
        impl_->reset.enabled = status.canReset;
        impl_->surface.invalidate(resetFrame);
    }
}

}
