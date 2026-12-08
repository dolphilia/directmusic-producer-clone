#pragma once

#include "../playback/PluginOutputs.h"

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace desktop {

class HalionMixerWindow {
public:
    static constexpr std::size_t channelCount = 16;
    struct Part {
        std::size_t track;
        std::string title;
    };
    struct Row {
        std::string instrument, band;
        std::optional<int> volume, pan;
        bool routed = false, editable = false;
        std::vector<Part> parts;
    };
    struct State {
        std::uint64_t revision = 0;
        std::string position;
        std::array<Row, channelCount> rows;
        bool editor = false, automation = false, outputs = false;
    };
    struct Actions {
        std::function<std::string(std::uint64_t, std::uint32_t, bool volume, int)> setBandValue;
        std::function<std::string(std::uint64_t, std::uint32_t, std::size_t, std::uint8_t, int, bool)> setController;
        std::function<void(std::uint32_t, bool solo)> toggleOutput;
        std::function<void()> showEditor, showAutomation, showOutputs, visibilityChanged;
    };

    HalionMixerWindow(void* owner, bool japanese, Actions);
    ~HalionMixerWindow();
    void setShown(bool);
    bool shown() const;
    void* contentView() const;
    void update(State);
    void setOutput(std::uint32_t, bool muted, bool solo);
    using SaveOutputs = std::function<std::string(std::vector<PluginOutputRoute>)>;
    void showOutputs(std::vector<PluginOutputRow>, SaveOutputs);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
