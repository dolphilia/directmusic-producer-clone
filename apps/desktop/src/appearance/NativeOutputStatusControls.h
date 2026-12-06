#pragma once

#include "../sequence/SequenceRaster.h"

#include <cstdint>
#include <memory>
#include <optional>
#include <string>

namespace desktop {

class NativeOutputStatusControls {
public:
    static constexpr int rowHeight = 30;
    static constexpr int buttonWidth = 52;
    static constexpr int scrollbarHeight = 11;

    struct Status {
        float peak;
        bool muted, blocked, solo;
    };
    struct Actions {
        std::function<void()> allNotesOff, clear;
        std::function<void(std::uint32_t)> mute, solo, rename;
    };

    explicit NativeOutputStatusControls(Actions);
    ~NativeOutputStatusControls();

    void attach(void* host, sequence::Rect, sequence::Rect clip, bool insideHost);
    void detach();
    void addChannel(std::uint32_t, std::string name);
    void setChannelName(std::uint32_t, std::string);
    void setStatus(std::uint32_t, Status, bool discard);
    void layoutChannels();
    void clear();
    std::optional<std::uint32_t> focusedChannel() const;
    void restoreChannelFocus(std::uint32_t);
    void* ownerView() const;
    bool displayed() const;
    bool allNotesOffHovered() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
