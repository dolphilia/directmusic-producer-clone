#pragma once

#include "../sequence/SequenceRaster.h"

#include <array>
#include <functional>
#include <memory>
#include <string>

namespace desktop {

class NativeWorkspaceToolbar final {
public:
    enum class Control { properties, cascade, zoomIn, zoomOut, beat, measure, panic, stop, count };
    static constexpr auto controlCount = static_cast<std::size_t>(Control::count);

    struct Label {
        std::string title, caption, tooltip;
    };
    struct State {
        bool properties, cascade, zoomIn, zoomOut, playing, projectOpen, auxiliaryStop;
    };

    NativeWorkspaceToolbar();
    ~NativeWorkspaceToolbar();

    void connect(const std::array<Label, controlCount>&, std::function<void(Control)>);
    void update(State);
    void attach(void* host, sequence::Rect frame, sequence::Rect clip, bool insideHost);
    bool hasPlaybackControlFocus() const;
    int contentWidth() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
