#pragma once

#include "../sequence/SequenceRaster.h"

#include <array>
#include <functional>
#include <memory>
#include <string>

namespace desktop {

class NativeStandardToolbar final {
public:
    enum class Control { newFile, open, insert, saveAs, save, tree, tile, tileVertically, vertical, settings, count };
    static constexpr auto controlCount = static_cast<std::size_t>(Control::count);

    struct Label {
        std::string title, tooltip;
    };
    struct PlaybackChoices {
        std::string title, keyboardFollow, pageTurn;
        std::function<void(bool)> change;
    };
    struct State {
        bool projectOpen, canSave, hasChildren, treeVisible, verticalEnabled, segmentActive, vertical, pages;
    };

    NativeStandardToolbar();
    ~NativeStandardToolbar();

    void connect(const std::array<Label, controlCount>&, PlaybackChoices, std::function<void(Control)>);
    void update(State);
    void attach(void* host, sequence::Rect frame, sequence::Rect clip, bool insideHost);
    int contentWidth() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
