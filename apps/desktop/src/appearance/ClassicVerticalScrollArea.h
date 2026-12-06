#pragma once

#include "../sequence/SequenceRaster.h"

#include <functional>
#include <memory>
#include <string>

namespace desktop {

class ClassicVerticalScrollArea final {
public:
    explicit ClassicVerticalScrollArea(std::function<void()> changed, std::string scrollbarTitle = "Vertical Scroll",
                                       std::string viewportTitle = {}, int scrollbarBottomInset = 0, int scrollbarWidth = 16);
    ~ClassicVerticalScrollArea();

    void attach(void* parentView);
    void setFrame(sequence::Rect, float contentHeight);
    void setAccessibleArrows(int height);
    void scrollTo(double offset);
    void stopTracking();
    void paintBar(sequence::Painter&) const;

    sequence::Rect viewport() const;
    double offset() const;
    double maximumOffset() const;
    void* documentView() const;
    void* nativeViewport() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
