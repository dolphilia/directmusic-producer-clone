#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace producer::engine {

struct OutputChannelStatus {
    std::uint32_t pchannel=0;
    float peak=0;
    bool muted=false,solo=false,blocked=false;
};

// Audio-thread storage. The player serializes reads and controls with the device callback.
class OutputStatus {
public:
    static constexpr std::size_t midiChannels=4096, extraChannels=4096;
    static constexpr std::size_t capacity=midiChannels+extraChannels;
    OutputStatus()=default;
    OutputStatus(const OutputStatus&)=delete;
    OutputStatus& operator=(const OutputStatus&)=delete;

    void toggleMute(std::uint32_t pchannel) noexcept;
    void toggleSolo(std::uint32_t pchannel) noexcept;
    bool blocked(std::uint32_t pchannel) const noexcept;
    std::span<const std::uint32_t> beginBlock() noexcept;
    void observe(std::uint32_t pchannel) noexcept;
    void add(std::uint32_t pchannel,float left,float right) noexcept;
    void endFrame() noexcept;
    void clear() noexcept;
    std::size_t read(std::span<OutputChannelStatus>) noexcept;

private:
    struct Channel {
        std::uint32_t id=UINT32_MAX;
        float left=0,right=0,peak=0;
        bool muted=false,blocked=false,inFrame=false;
    };
    // Direct slots for all Core MIDI/SMF addresses, and a half-full hash
    // table for higher native PChannels. Solo also gates unlisted addresses.
    std::array<Channel,midiChannels+2*extraChannels> channels_{};
    std::array<Channel*,capacity> observed_{},inFrame_{};
    std::array<std::uint32_t,capacity> newlyBlocked_{};
    std::size_t observedCount_=0,extraCount_=0,frameCount_=0,mutedCount_=0;
    std::optional<std::uint32_t> solo_;
    bool changed_=false;

    std::size_t slot(std::uint32_t pchannel) const noexcept;
    Channel* findOrAdd(std::uint32_t pchannel) noexcept;
    bool blocked(const Channel& channel) const noexcept;
};

}
