#pragma once

#include "../sequence/SequenceRaster.h"

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace desktop {

class PatternPartChoiceWindow {
public:
    PatternPartChoiceWindow(bool forDisplay, std::vector<std::string> captions);
    ~PatternPartChoiceWindow();

    bool show(void* owner, sequence::Rect screenContentBounds, std::function<void(int)> closed);
    bool visible() const;
    bool snapshot(const char* path) const;

    static constexpr int width = 328;
    static int height(bool forDisplay) { return forDisplay ? 121 : 142; }

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
