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
        bool shared;
        bool sonicGmSounds;
        bool defaultSynthesizer;
        bool namedAutomation;
    };

    struct Choice {
        std::string caption;
        bool canShare;
    };

    struct Actions {
        std::function<void()> scan;
        std::function<void(std::int64_t, int, bool)> assign;
        std::function<void(std::uint32_t)> remove, edit;
        std::function<void(std::uint32_t)> routes, loadMulti, saveMulti, editGmSounds, editAutomation;
    };

    NativePluginAssignmentsWindow(void* ownerView, sequence::Rect placement, Actions);
    ~NativePluginAssignmentsWindow();
    bool isVisible() const;
    void show();
    void focusEditorButton();
    void* nativeView() const;
    void setPlugins(std::vector<Choice>);
    void update(std::vector<Row>, bool busy, bool editable, std::string status);
    bool snapshot(const char* path) const;

    static constexpr int width = 600, height = 352;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
