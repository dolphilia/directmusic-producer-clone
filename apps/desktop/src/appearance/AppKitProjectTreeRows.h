#pragma once

#include "../sequence/SequenceRaster.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace desktop {

class AppKitProjectTreeRows {
public:
    using RowId = std::uintptr_t;
    enum class Key { help, rename, erase, enter, menu, up, down, left, right, home, end, pageUp, pageDown };
    struct Row {
        RowId id;
        int index, parentIndex, level;
        sequence::Rect bounds;
        std::string title, help;
        bool selected, expandable, expanded;
    };
    struct Press {
        sequence::Point local, screen;
        int clicks;
        bool contextMenu;
    };
    struct Actions {
        std::function<bool(const Press&)> press;
        std::function<void(sequence::Point)> beginDrag;
        std::function<bool(float x, float y, bool shift, bool overRow)> scroll;
        std::function<void(RowId, bool)> select, disclose;
        std::function<void(RowId)> reveal;
        std::function<bool(RowId)> showMenu;
        std::function<bool()> focused;
        std::function<bool(Key)> key;
        std::function<void()> focusChanged;
        std::function<void*()> menuAccessibilityFocus;
    };

    explicit AppKitProjectTreeRows(Actions);
    ~AppKitProjectTreeRows();
    void attach(void* peer, sequence::Rect area);
    void setRows(std::vector<Row>, int rowCount);
    bool focus(bool activate = true);
    bool focused() const;
    void detach();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
