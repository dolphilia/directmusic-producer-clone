#include "ReskiaDragImage.h"


#include <algorithm>
#include <cmath>
#include <utility>

namespace desktop {
namespace {

sequence::Point pixelPoint(sequence::Point point) {
    return {static_cast<float>(juce::roundToInt(point.x)), static_cast<float>(juce::roundToInt(point.y))};
}

sequence::Point centre(sequence::Rect bounds) {
    return {bounds.x + std::floor(bounds.width / 2), bounds.y + std::floor(bounds.height / 2)};
}

}

ProjectTreeRowDrag::~ProjectTreeRowDrag() { stop(); }

bool ProjectTreeRowDrag::start(Presentation presentation, const juce::var& description, sequence::Point position,
                               sequence::Rect row, std::function<void(sequence::Painter&)> paint) {
    if (active()) return true;
    if (!presentation.host || row.empty()) return false;

    position = pixelPoint(position);
    const sequence::Point anchor{std::clamp(position.x - row.x, 0.0f, row.width),
                                 std::clamp(position.y - row.y, 0.0f, row.height)};
    const sequence::Rect previewBounds{position.x - anchor.x, position.y - anchor.y, row.width, row.height};
    const sequence::ViewOptions options{"Project Tree drag unavailable", {}, false,
        "PRODUCER_PROJECT_TREE_ROW_DRAG_SURFACE_FAILURE", "Project Tree row drag"};
    if (!preview_.show(presentation.host, previewBounds, std::move(paint), options, [this] { finish(false); }))
        return false;

    tracking_ = true;
    description_ = description;
    presentation_ = std::move(presentation);
    origin_ = centre(presentation_.screenBounds());
    position_ = position;
    anchor_ = anchor;
    bounds_ = previewBounds;
    preview_.followPointer([this](sequence::Point point, bool released) {
        movePreview(pixelPoint(point));
        if (released) finish(true);
        else updateTarget();
    });
    startTimer(100);
    return true;
}

void ProjectTreeRowDrag::movePreview(sequence::Point position) {
    position_ = position;
    bounds_.x = position.x - anchor_.x;
    bounds_.y = position.y - anchor_.y;
    preview_.move(bounds_);
}

void ProjectTreeRowDrag::updateTarget() {
    auto next = presentation_.hitTest(position_, description_);
    auto previous = std::exchange(hit_, std::move(next));
    if (previous.target != hit_.target.get()) {
        if (previous.target) previous.target->itemDragExit({description_, previous.local});
        if (hit_.target) hit_.target->itemDragEnter({description_, hit_.local});
    }
    if (hit_.target) hit_.target->itemDragMove({description_, hit_.local});
}

void ProjectTreeRowDrag::finish(bool drop) {
    if (!active()) return;
    const auto sourceBounds = presentation_.screenBounds();
    const auto next = drop && !sourceBounds.empty() ? presentation_.hitTest(position_, description_) : ProjectTreeDropHit{};
    const auto previous = hit_;
    const auto description = description_;
    const auto destination = sourceBounds.empty() ? origin_ : centre(sourceBounds);
    stop();

    if (next.target) preview_.dismiss();
    else preview_.dismiss(sequence::Rect{destination.x - std::floor(bounds_.width / 2),
        destination.y - std::floor(bounds_.height / 2), bounds_.width, bounds_.height});
    juce::Logger::writeToLog(next.target ? "Drag dismissal: fade at drop target" : "Drag dismissal: return to source");

    if (previous.target && previous.target != next.target.get())
        previous.target->itemDragExit({description, previous.local});
    if (next.target) next.target->itemDropped({description, next.local});
}

void ProjectTreeRowDrag::stop() {
    stopTimer();
    tracking_ = false;
    hit_ = {};
    presentation_ = {};
    description_ = juce::var{};
}

void ProjectTreeRowDrag::timerCallback() {
    if (presentation_.screenBounds().empty()) finish(false);
    else updateTarget();
}

}
