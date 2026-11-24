#pragma once

#include <producer/engine/renderer.h>

namespace producer::engine {

// Each slot has its own synthesis state, loops, and stop. No slot owns the
// primary clock or the hardware MIDI sink.
class SecondaryBank {
public:
    static constexpr std::size_t capacity=secondarySlotCapacity;
    void reset(double sampleRate);
    void enableOfflineWaveReads() noexcept;
    // A quantised launch requires a running primary clock. For standalone
    // playback the caller requests LaunchBoundary::immediate.
    void launch(std::size_t slot,RenderPlan,std::int64_t startFrame,LaunchBoundary,std::uint64_t token,
                std::optional<LaunchAlignment> alignment={},std::uint64_t earliestOutputFrame=0,
                std::optional<ScriptLaunchPosition> scriptPosition={});
    void stop(std::size_t slot,bool panic=false);
    void stopAt(std::size_t slot,StopMode);
    void stopAll(bool panic=false) noexcept;
    SecondaryStatus status(std::size_t slot) const;
    bool midiPerformanceRunning() const noexcept;
    std::optional<LyricCue> latestLyric(std::size_t slot) const;
    void collectRetired();
    void takeScriptCalls(ScriptCalls&);
    int scriptBlockSize(int maximum) const noexcept;
    std::uint64_t scriptDrops() const noexcept;
    void mix(float* left,float* right,int count,const LaunchBoundaries&,std::span<const double> tempo={},
             std::span<const PerformanceParameters> parameters={},std::uint64_t outputFrameBase=UINT64_MAX,
             PerformanceMidiSink* performanceMidi=nullptr,FileOutputBlock* fileOutput=nullptr,
             OutputStatus* outputStatus=nullptr,std::span<const std::uint32_t> mutedChannels={},
             InstrumentRack* instruments=nullptr) noexcept;
    unsigned voices() const noexcept;
    std::size_t loadedPcmBytes() const noexcept;
    std::uint64_t waveFrames() const noexcept;
    std::uint64_t waveStreamMisses() const noexcept;
    std::uint64_t dlsFrames() const noexcept;
    std::uint64_t sampleFrames() const noexcept;
    std::uint64_t routingDrops() const noexcept;
private:
    struct Slot {
        Renderer renderer;
        std::atomic<bool> wake{false};
        std::atomic<unsigned> stopRequest{0};
        bool awake=false;
        StopMode primaryStop=StopMode::immediate;
    };
    std::array<Slot,capacity> slots_;
    std::array<float,8192> left_{},right_{};
};

}
