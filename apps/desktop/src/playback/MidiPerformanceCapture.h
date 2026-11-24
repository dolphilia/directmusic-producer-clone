#pragma once

#include <producer/engine/midi_sink.h>
#include <atomic>
#include <exception>
#include <filesystem>
#include <thread>
#include <vector>

namespace desktop {

class MidiPerformanceCapture final : public producer::engine::PerformanceMidiSink {
public:
    enum class Stage { armed, recording, finishing, cancelling, interrupted, overrun, publishing, succeeded, cancelled, failed };

    MidiPerformanceCapture(std::filesystem::path destination,double sampleRate,bool leadIn);
    ~MidiPerformanceCapture() override;

    void message(producer::engine::PerformanceMidiSource,std::uint64_t frame,producer::music::MidiMessage,
                 bool initialization,std::size_t noteId=SIZE_MAX) noexcept override;
    void reset(producer::engine::PerformanceMidiSource,std::uint64_t frame) noexcept override;
    void muteChannel(std::uint64_t frame,std::uint32_t pchannel) noexcept override;
    void clock(unsigned source,std::uint64_t frame,producer::engine::PerformanceMidiClock) noexcept override;
    void loopBoundary(unsigned source,std::uint64_t frame) noexcept override;
    void endBlock(std::uint64_t endFrame) noexcept override;
    void outputStopped() noexcept override;

    // Detach from the audio callback before requesting a manual finish or destroying this object.
    void finish() noexcept;
    bool cancel() noexcept;
    Stage stage() const noexcept {return stage_.load(std::memory_order_acquire);}
    void rethrowFailure() const;

private:
    enum class Kind { message, initialization, reset, channelMute, clock, loop, blockEnd };
    struct Packet {
        std::uint64_t frame;
        producer::engine::PerformanceMidiSource source;
        Kind kind;
        producer::music::MidiMessage message={};
        producer::engine::PerformanceMidiClock clock={};
        std::size_t noteId=SIZE_MAX;
    };
    struct Take;
    void enqueue(Packet) noexcept;
    bool pop(Packet&) noexcept;
    bool request(Stage) noexcept;
    void run(const std::filesystem::path&,double sampleRate,bool leadIn) noexcept;

    // Single audio producer and one consumer. A block marker permits the
    // consumer to merge events from the independently rendered slots.
    std::vector<Packet> queue_;
    std::atomic<std::size_t> read_{0},write_{0};
    bool blockHasEvents_=false;
    std::atomic<std::uint64_t> lastFrame_{0};
    std::atomic<Stage> stage_{Stage::armed};
    std::exception_ptr failure_;
    std::thread worker_;
};

}
