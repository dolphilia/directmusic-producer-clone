#pragma once

#include "../sequence/SequenceRaster.h"

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace desktop {

class NativePluginAssignmentsWindow final {
public:
    struct Row {
        std::uint32_t channel;
        std::string caption;
    };

    struct Actions {
        std::function<void()> scan;
        std::function<void(std::int64_t, int)> assign;
        std::function<void(std::uint32_t)> remove, edit;
    };

    NativePluginAssignmentsWindow(void* ownerView, sequence::Rect placement, Actions);
    ~NativePluginAssignmentsWindow();
    bool isVisible() const;
    void show();
    void focusEditorButton();
    void setPlugins(std::vector<std::string>);
    void update(std::vector<Row>, bool busy, bool editable, std::string status);
    bool snapshot(const char* path) const;

    static constexpr int width = 600, height = 324;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
