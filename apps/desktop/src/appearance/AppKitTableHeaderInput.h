#pragma once

#include "../sequence/SequenceRaster.h"

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace desktop {

class AppKitTableHeaderInput final {
public:
    struct Column {
        sequence::Rect bounds;
        std::string title;
        bool operator==(const Column&) const = default;
    };
    enum class Phase { move, exit, press, drag, release };
    struct Event {
        Phase phase;
        sequence::Point local, screen;
        bool contextMenu, moved;
        int clicks;
        float deltaX;
    };
    struct Actions {
        std::function<void(const Event&)> pointer;
        std::function<bool(float)> resizeCursor;
        std::function<bool()> cancelDrag;
        bool focusOnPress = true;
    };

    AppKitTableHeaderInput(std::string label, Actions);
    ~AppKitTableHeaderInput();
    void attach(void* host, sequence::Rect frame);
    void setColumns(const std::vector<Column>&);
    bool focus();
    bool focused() const;
    void stopWatchingEscape();
    void detach();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace desktop
