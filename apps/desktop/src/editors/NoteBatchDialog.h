#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include <memory>
#include <optional>

namespace desktop {

enum class NoteBatchAction {velocity, quantize};
enum class NoteBatchTarget {selected = 1, part, allParts};

struct NoteBatchOptions {
    NoteBatchTarget target = NoteBatchTarget::selected;
    int start = 0, end = 0, minimum = 1, maximum = 127;
    bool limit = false, percent = true;
    int divisions = 4, strength = 100;
    bool starts = false, durations = false;
};

std::unique_ptr<juce::DialogWindow> showNoteBatchDialog(juce::Component&, NoteBatchAction, bool hasSelection,
    const NoteBatchOptions&, std::function<void(std::optional<NoteBatchOptions>)>);

}
