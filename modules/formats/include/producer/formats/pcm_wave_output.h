#pragma once

#include <producer/formats/atomic_output.h>
#include <producer/formats/pcm_wave_encoding.h>
#include <array>
#include <memory>

namespace producer::formats {

class PcmWaveOutput {
public:
    static constexpr std::size_t blockFrames = 4096;
    static constexpr std::uint64_t maximumFrames =
        (std::uint64_t(UINT32_MAX) - 36) / PRODUCER_PCM_WAVE_FRAME_BYTES;

    PcmWaveOutput(const std::filesystem::path& destination, double sampleRate);
    void append(std::span<const float> left, std::span<const float> right);
    void seal();
    void publish() { file_.publish(); }
    void publishNew() { file_.publishNew(); }
    void rollbackNew() noexcept { file_.rollbackNew(); }
    static void publishNewGroup(std::span<const std::unique_ptr<PcmWaveOutput>>);

private:
    std::uint32_t sampleRate_;
    AtomicOutput file_;
    std::uint64_t frames_ = 0;
    std::array<std::uint8_t, blockFrames * PRODUCER_PCM_WAVE_FRAME_BYTES> pcm_{};
};

}
