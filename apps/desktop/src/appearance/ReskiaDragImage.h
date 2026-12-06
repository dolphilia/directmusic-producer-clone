#pragma once

#include "NativeDragPreview.h"
#include "../editors/ProjectTreeDrag.h"
#include <juce_events/juce_events.h>

namespace desktop {

class ProjectTreeRowDrag final : private juce::Timer {
public:
    struct Presentation {
        void* host = nullptr;
        std::function<sequence::Rect()> screenBounds;
        std::function<ProjectTreeDropHit(sequence::Point, const juce::var&)> hitTest;
    };
    ~ProjectTreeRowDrag() override;
    bool active() const noexcept { return tracking_; }
    bool start(Presentation, const juce::var& description, sequence::Point position,
               sequence::Rect row, std::function<void(sequence::Painter&)> paint);

private:
    void updateTarget();
    void movePreview(sequence::Point);
    void finish(bool drop);
    void stop();
    void timerCallback() override;

    NativeDragPreview preview_;
    ProjectTreeDropHit hit_;
    Presentation presentation_;
    juce::var description_;
    sequence::Rect bounds_;
    sequence::Point anchor_, position_, origin_;
    bool tracking_ = false;
};

}
