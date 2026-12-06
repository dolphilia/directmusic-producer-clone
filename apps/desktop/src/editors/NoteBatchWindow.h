#pragma once

#include "../sequence/SequenceRaster.h"

#include <functional>
#include <memory>
#include <optional>

namespace desktop {

enum class NoteBatchAction { velocity, quantize };
enum class NoteBatchTarget { selected = 1, part, allParts };

struct NoteBatchOptions {
    NoteBatchTarget target = NoteBatchTarget::selected;
    int start = 0, end = 0, minimum = 1, maximum = 127;
    bool limit = false, percent = true;
    int divisions = 4, strength = 100;
    bool starts = false, durations = false;
};

class NoteBatchWindow {
public:
    using Finished = std::function<void(std::optional<NoteBatchOptions>)>;
    NoteBatchWindow(NoteBatchAction, bool hasSelection, const NoteBatchOptions&);
    ~NoteBatchWindow();
    sequence::Rect contentBounds() const;
    bool show(void* owner, sequence::Rect screenContentBounds, Finished);
    bool active() const;
    bool snapshot(const char* path) const;
    bool snapshotDivisions(const char* path) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
