#include "NativePcmButtons.h"

#include "../appearance/ClassicButtonPaint.h"
#include "../appearance/ProducerText.h"
#include "EditCommands.h"

namespace desktop {
namespace {

constexpr std::array commandIDs{editCut, editCopy, editPaste, editDelete};
const std::array<std::string, commandIDs.size()> titles{"Cut", "Copy", "Paste", "Delete"};

}

NativePcmButtons::NativePcmButtons(std::function<void(sequence::Rect)> redrawButton,
                                   std::function<void()> refreshLayout)
    : refreshLayout_(std::move(refreshLayout)),
      buttons_(titles, [this](std::size_t index) {
          if (commands_ && visible_ && enabled_[index])
              commands_->invoke(NativeApplicationCommands::Invocation(commandIDs[index],
                  NativeApplicationCommands::Invocation::fromButton), true);
      }, [this, redraw = std::move(redrawButton)](std::size_t index) {
          if (visible_) redraw(bounds_[index]);
      }, true, std::nullopt, true) {}

NativePcmButtons::~NativePcmButtons() {
    if (commands_) commands_->removeListener(*this);
}

void NativePcmButtons::bind(NativeApplicationCommands& commands) {
    if (commands_) commands_->removeListener(*this);
    commands_ = &commands;
    commands.addListener(*this);
    commandStatusChanged();
}

void NativePcmButtons::commandStatusChanged() {
    const auto previous = enabled_;
    for (std::size_t index = 0; index < commandIDs.size(); ++index) {
        const auto id = commandIDs[index];
        const auto info = commands_->commandInfo(id);
        enabled_[index] = info && (info->flags & NativeApplicationCommands::Description::isDisabled) == 0;
        if (!info) continue;
        auto tooltip = info->description.isNotEmpty() ? info->description : info->shortName;
        for (const auto& shortcut : commands_->registeredCommand(id)->defaultKeypresses) {
            const auto& caption = shortcut.caption;
            tooltip << " [";
            if (caption.length() == 1) tooltip << TRANS("shortcut") << ": '" << caption << "']";
            else tooltip << caption << ']';
        }
        buttons_.setTooltip(index, tooltip.toStdString());
    }
    if (visible_ && enabled_ != previous) refreshLayout_();
}

void NativePcmButtons::layout(sequence::Point origin, bool visible) {
    visible_ = visible;
    for (std::size_t index = 0; index < bounds_.size(); ++index)
        bounds_[index] = {origin.x + static_cast<float>(index) * 68, origin.y, 64, 24};
}

void NativePcmButtons::place(void* host, sequence::Rect frame, sequence::Rect clip) {
    std::array<AppKitControlButtons::Placement, commandIDs.size()> placement{};
    for (std::size_t index = 0; index < placement.size(); ++index) {
        auto bounds = bounds_[index];
        bounds.x += frame.x;
        bounds.y += frame.y;
        if (host && visible_) placement[index] = {bounds, bounds.intersect(clip), enabled_[index]};
        attached_[index] = placement[index].enabled && !placement[index].clip.empty();
    }
    buttons_.attachInView(host, placement);
}

std::array<void*, 4> NativePcmButtons::keyViews() const {
    std::array<void*, 4> views{};
    for (std::size_t index = 0; index < views.size(); ++index)
        if (attached_[index]) views[index] = buttons_.nativeButton(index);
    return views;
}

void NativePcmButtons::paint(sequence::Painter& painter) const {
    if (!visible_) return;
    for (std::size_t index = 0; index < bounds_.size(); ++index) {
        const auto bounds = bounds_[index];
        if (bounds.intersect(painter.dirty()).empty()) continue;
        paintClassicButton(painter, bounds, {titles[index], producerActionTextHeight(titles[index].c_str()),
            enabled_[index], buttons_.hovered(index), buttons_.pressed(index), false, false, 4, 0.7f});
    }
}

}
