#pragma once

#include "../sequence/SequenceRaster.h"

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace desktop {

class AppKitAssignmentCells final {
public:
    struct Address {
        int row, column;
        bool operator==(const Address&) const = default;
    };
    struct Cell {
        Address address;
        sequence::Rect frame;
        std::string title;
    };
    enum class Navigation { previous, next, left, right, up, down };

    struct Actions {
        std::function<void(Address)> activate;
        std::function<void(Address, sequence::Point)> contextMenu;
        std::function<std::optional<Address>(Address, Navigation)> navigate;
        std::function<void(bool backwards)> leave;
        std::function<bool(float x, float y, bool shift)> scroll;
        std::function<void()> redraw;
    };

    explicit AppKitAssignmentCells(Actions);
    ~AppKitAssignmentCells();
    void attach(void* view, sequence::Rect frame);
    void detach();
    void setCells(std::vector<Cell>);
    void focus();
    bool focused() const;
    void* nativeView() const;
    bool highlighted(Address) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace desktop
