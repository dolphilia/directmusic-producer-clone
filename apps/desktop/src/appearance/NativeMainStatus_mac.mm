#include "NativeMainStatus.h"

#include "ClassicDialogControls_mac.h"
#include "NativeAppKitWindow.h"
#include "NativeToolbarLayout_mac.h"

#include <utility>

@interface ProducerStatusReadout : NSView {
@public
    NSString* caption;
}
@end

@implementation ProducerStatusReadout
- (BOOL)isAccessibilityElement { return !self.hidden && self.window != nil; }
- (BOOL)isAccessibilityEnabled { return YES; }
- (NSString*)accessibilityRole { return NSAccessibilityStaticTextRole; }
- (NSString*)accessibilityValue { return caption; }
- (NSString*)accessibilityHelp { return self.toolTip; }
- (void)dealloc { [caption release]; [super dealloc]; }
@end

namespace desktop {
namespace {

using Field = NativeMainStatus::Field;
constexpr auto index(Field field) { return static_cast<std::size_t>(field); }

}

struct NativeMainStatus::Impl {
    ProducerClassicDialogView* root = [ProducerClassicDialogView new];
    std::array<ProducerStatusReadout*, index(Field::count)> fields{};
    std::array<std::string, index(Field::count)> captions{};
    std::array<bool, index(Field::count)> visible{true, false, false, false, false};
    Layout layout{};
    sequence::Rect strip;
    sequence::View surface{[this](auto& painter) { paint(painter); }, {
        .unavailableMessage = "Status unavailable",
        .failureVariable = "PRODUCER_STATUS_BAR_SURFACE_FAILURE", .surfaceName = "Status bar",
        .stackBelowSubviews = true}};

    Impl() {
        root.clipsToBounds = YES;
        for (auto& field : fields) {
            field = [ProducerStatusReadout new];
            [root addSubview:field];
            [field release];
        }
    }

    ~Impl() {
        surface.detach();
        [root removeFromSuperview];
        [root release];
    }

    void paint(sequence::Painter& painter) const {
        painter.fill({0,0,strip.width,1},0xff808080);
        for (std::size_t i = 0; i < fields.size(); ++i) {
            const auto b = layout[i];
            if (b.empty() || !visible[i]) continue;
            if (i != index(Field::message)) {
                painter.fill({b.x,b.y,b.width,1},0xff737373);
                painter.fill({b.x,b.y,1,b.height},0xff737373);
                painter.fill({b.x,b.bottom()-1,b.width,1},0xffffffff);
                painter.fill({b.right()-1,b.y+1,1,b.height-1},0xffffffff);
            }
            const sequence::Rect text{b.x+4,b.y+1,b.width-8,b.height-2};
            constexpr float minimumScale = 0.7f;
            const auto needsFitting = painter.textWidth(captions[i],sequence::Font::caption,fontHeight) > text.width;
            painter.text(text,captions[i],sequence::Font::caption,fontHeight,0xff000000,
                sequence::TextAlignment::left,minimumScale,needsFitting);
        }
    }

    void syncField(std::size_t field) {
        fields[field].frame = toolbarRect(layout[field]);
        fields[field].hidden = !visible[field] || layout[field].empty();
    }
};

NativeMainStatus::NativeMainStatus() : impl_(std::make_unique<Impl>()) {}
NativeMainStatus::~NativeMainStatus() = default;

void NativeMainStatus::attach(void* windowContent, sequence::Rect strip, Layout layout) {
    auto& view = *impl_;
    view.strip = strip;
    view.layout = layout;
    auto* parent = static_cast<NSView*>(windowContent);
    if (!parent || !parent.window || strip.empty()) {
        view.surface.detach();
        [view.root removeFromSuperview];
        return;
    }
    const auto frame = toolbarRect(NativeAppKitWindow::viewBoundsFromTopLeft(parent, strip));
    if (!NSEqualRects(view.root.frame, frame)) view.root.frame = frame;
    if (view.root.superview != parent) [parent addSubview:view.root positioned:NSWindowAbove relativeTo:nil];
    for (std::size_t i = 0; i < layout.size(); ++i) view.syncField(i);
    const sequence::Rect bounds{0,0,strip.width,strip.height};
    view.surface.attach(view.root,bounds);
    view.surface.invalidate(bounds);
}

void NativeMainStatus::setCaption(Field field, std::string caption) {
    auto& view = *impl_;
    const auto i = index(field);
    if (view.captions[i] == caption) return;
    view.captions[i] = std::move(caption);
    [view.fields[i]->caption release];
    view.fields[i]->caption = [[NSString alloc] initWithUTF8String:view.captions[i].c_str()];
    view.surface.invalidate(view.layout[i]);
}
void NativeMainStatus::setVisible(Field field, bool visible) {
    const auto i = index(field);
    if (impl_->visible[i] == visible) return;
    impl_->visible[i] = visible;
    impl_->syncField(i);
    impl_->surface.invalidate(impl_->layout[i]);
}
void NativeMainStatus::setTooltip(std::string tooltip) {
    NSString* text = [NSString stringWithUTF8String:tooltip.c_str()];
    auto* field = impl_->fields[index(Field::message)];
    if (![field.toolTip isEqualToString:text]) field.toolTip = text;
}
const std::string& NativeMainStatus::caption(Field field) const { return impl_->captions[index(field)]; }
sequence::Rect NativeMainStatus::frame(Field field) const {
    const auto area = impl_->layout[index(field)];
    return {area.x + impl_->strip.x, area.y + impl_->strip.y, area.width, area.height};
}

}
