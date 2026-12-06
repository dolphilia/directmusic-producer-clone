#pragma once

#include "../appearance/ClassicChoicePopup.h"

namespace desktop {

class SegmentTracksWindow {
public:
    using Finish = std::function<void(std::optional<std::vector<int>>)>;

    SegmentTracksWindow(std::string title, std::string listLabel, std::string cancelLabel,
                        std::vector<ClassicPopupItem> trackTypes);
    ~SegmentTracksWindow();

    bool show(void* owner, Finish finished);
    bool active() const;
    bool snapshot(const char* path) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
