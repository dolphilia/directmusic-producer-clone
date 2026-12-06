#pragma once

#include "../sequence/SequenceRaster.h"

#include <array>
#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace desktop {

class ContainerFilesWindow final {
public:
    enum List : std::size_t { available, embedded, referenced, listCount };
    enum Action : std::size_t { addEmbed, removeEmbed, addReference, removeReference, reset, accept, cancel, actionCount };

    struct Row {
        std::size_t id;
        std::string label;
    };

    using Rows = std::array<std::vector<Row>, listCount>;
    using Selection = std::array<std::vector<std::size_t>, listCount>;

    ContainerFilesWindow(std::string title, bool allowReferences, std::function<void()> selectionChanged,
                         std::function<void(Action)> action, std::function<void(int)> changeSort);
    ~ContainerFilesWindow();

    bool show(void* owner, sequence::Rect placement, std::function<void(bool)> complete);
    void setRows(Rows, const Selection&);
    Selection selection() const;
    void setAvailableActions(std::array<bool, 4>);
    void setNotice(std::string);
    static bool snapshotActive(const char* path, bool sortPopup = false);

    static constexpr int width = 880, height = 414;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
