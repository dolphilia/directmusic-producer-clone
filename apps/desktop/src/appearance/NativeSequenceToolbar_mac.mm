#include "NativeSequenceToolbar.h"

#include "ClassicDialogControls_mac.h"
#include "NativeToolbarLayout_mac.h"

#include <utility>

namespace desktop {

struct NativeSequenceToolbar::Impl {
    Actions actions;
    ProducerClassicDialogView* clip = [ProducerClassicDialogView new];
    ProducerClassicDialogView* body = [ProducerClassicDialogView new];
    NSView* host = nil;
    sequence::View surface{[this](auto& painter) {
        for (auto* field : fields()) field->paint(painter);
    }, {
        .failureVariable = "PRODUCER_SEQUENCE_TOOLBAR_SURFACE_FAILURE",
        .surfaceName = "Sequence Toolbar", .stackBelowSubviews = true}};
    std::unique_ptr<NativeToolbarChoice> part, snap, channel;

    Impl() {
        clip.clipsToBounds = YES;
        [clip addSubview:body];
    }

    ~Impl() {
        detach();
        [body release];
        [clip release];
    }

    std::array<NativeToolbarChoice*, 3> fields() { return {part.get(), snap.get(), channel.get()}; }

    void detach() {
        for (auto* field : fields()) if (field) field->place(nullptr, {});
        surface.detach();
        [clip removeFromSuperview];
        host = nil;
    }
};

NativeSequenceToolbar::NativeSequenceToolbar() : impl_(std::make_unique<Impl>()) {}
NativeSequenceToolbar::~NativeSequenceToolbar() = default;

void NativeSequenceToolbar::connect(Actions actions, std::string partTitle, std::string partTip,
                                   std::string snapTitle, std::string channelTip) {
    auto& view = *impl_;
    view.actions = std::move(actions);
    const auto redraw = [&view](auto area) { view.surface.invalidate(area); };
    view.part = std::make_unique<NativeToolbarChoice>(std::move(partTitle), std::move(partTip), [&view](int id) {
        view.actions.choosePart(id);
    }, redraw);
    view.part->setCaptionHeights(11, 9.4f);
    view.snap = std::make_unique<NativeToolbarChoice>(snapTitle, snapTitle, [&view](int id) {
        view.actions.chooseSnap(id);
    }, redraw);
    view.snap->setCaptionHeights(11, 9);
    view.snap->setModelControlledMenu([] { return true; }, {});
    view.channel = std::make_unique<NativeToolbarChoice>("PChannel", std::move(channelTip), [&view](int id) {
        view.actions.chooseChannel("PChannel " + std::to_string(id));
    }, redraw);
    view.channel->setCaptionHeights(11, 9);
    view.channel->setTextEntry([&view](auto value) { view.actions.chooseChannel(std::move(value)); },
        [&view](bool backwards) {
            if (!backwards || !view.snap->focus()) view.actions.focusEditor();
        });
    for (auto* field : view.fields()) field->setUnhandledKey(view.actions.key);
    std::vector<NativeToolbarChoice::Item> channels;
    for (int i = 1; i <= 16; ++i) channels.push_back({i, "PChannel " + std::to_string(i)});
    view.channel->setItems(std::move(channels), 1);
}

void NativeSequenceToolbar::attach(void* host, sequence::Rect frame, sequence::Rect clip, bool floating) {
    auto& view = *impl_;
    if (host != view.host) view.detach();
    if (!placeToolbarContent(static_cast<NSView*>(host), view.clip, view.body, frame, clip, floating)) {
        view.detach();
        return;
    }
    view.host = static_cast<NSView*>(host);
    const auto fields = view.fields();
    layout(static_cast<int>(frame.width), [&](auto i, int x, int y, int width, int height) {
        fields[i]->place(view.body, {float(x), float(y), float(width), float(height)});
    });
    view.surface.attach(view.body, {0, 0, frame.width, frame.height});
}

void NativeSequenceToolbar::setParts(std::vector<NativeToolbarChoice::Item> items) {
    impl_->part->setItems(std::move(items), 0);
}
void NativeSequenceToolbar::setSnapChoices(std::vector<NativeToolbarChoice::Item> items) {
    impl_->snap->setItems(std::move(items), 0);
}
void NativeSequenceToolbar::setPart(int id) { impl_->part->setSelected(id); }
void NativeSequenceToolbar::setSnap(int id) { impl_->snap->setSelected(id); }
int NativeSequenceToolbar::snap() const { return impl_->snap->selected(); }
void NativeSequenceToolbar::setChannel(std::uint32_t channel) {
    const int id = channel <= 16 ? static_cast<int>(channel) : 0;
    impl_->channel->setPlaceholder("PChannel " + std::to_string(channel));
    impl_->channel->setSelected(id);
}
bool NativeSequenceToolbar::displayed() const { return impl_->part && impl_->part->displayed(); }

}
