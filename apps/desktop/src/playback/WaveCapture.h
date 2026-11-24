#pragma once

#include <producer/engine/audio_player.h>
#include <atomic>
#include <exception>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <thread>

namespace producer::formats { class PcmWaveOutput; }

namespace desktop {

class WaveCapture final : public producer::engine::AudioOutputCapture {
public:
    enum class Stage { recording, finishing, cancelling, interrupted, overrun, publishing, succeeded, cancelled, failed };

    struct FileOutputStartError final : std::runtime_error {
        FileOutputStartError(const std::filesystem::path& destination,const char* detail);
        std::filesystem::path destination;
    };

    WaveCapture(std::filesystem::path destination,double sampleRate);
    WaveCapture(std::vector<std::filesystem::path> destinations,double sampleRate,
                std::optional<std::uint64_t> pathKey);
    ~WaveCapture() override;

    producer::engine::FileOutputBlock* fileOutputBlock(int count) noexcept override;
    void push(const float* left, const float* right, int count, std::uint64_t firstFrame) noexcept override;
    void outputStopped() noexcept override;
    // The audio callback must be detached before finishing or destroying the capture.
    void finish() noexcept;
    bool cancel() noexcept;
    Stage stage() const noexcept { return stage_.load(std::memory_order_acquire); }
    std::uint64_t frames() const noexcept { return written_.load(std::memory_order_acquire); }
    std::uint64_t startFrame() const noexcept { return startFrame_.load(std::memory_order_relaxed); }
    const auto& destinations() const noexcept {return destinations_;}
    bool bufferCapture() const noexcept {return pathKey_.has_value();}
    void rethrowFailure() const;

private:
    using Outputs=std::vector<std::unique_ptr<producer::formats::PcmWaveOutput>>;
    static constexpr std::size_t callbackFrames=8192;
    Outputs openOutputs(double sampleRate) const;
    void run(double sampleRate,Outputs files) noexcept;
    void overrun() noexcept;

    // Single producer (audio callback), single consumer (file writer).
    const std::vector<std::filesystem::path> destinations_;
    const std::optional<std::uint64_t> pathKey_;
    const std::size_t capacity_;
    std::vector<float> left_, right_;
    std::vector<producer::engine::detail::Stereo> taps_;
    producer::engine::FileOutputBlock block_;
    std::atomic<std::uint64_t> written_{0}, read_{0}, startFrame_{0};
    std::atomic<Stage> stage_{Stage::recording};
    std::exception_ptr failure_;
    std::thread worker_;
};

}
