#pragma once

#include <producer/engine/renderer.h>
#include <producer/engine/midi_devices.h>
#include <producer/engine/secondary_bank.h>
#include <functional>
#include <memory>
#include <string>

namespace producer::engine {
class AudioOutputCapture {
public:
    virtual ~AudioOutputCapture() = default;
    virtual FileOutputBlock* fileOutputBlock(int) noexcept {return nullptr;}
    virtual void push(const float* left, const float* right, int count, std::uint64_t firstFrame) noexcept = 0;
    virtual void outputStopped() noexcept = 0;
};

struct SynthStatus {
    double callbackPercent = 0, peakCallbackPercent = 0, peakCallbackAtSeconds = 0;
    unsigned voices = 0, peakVoices = 0;
    double peakVoicesAtSeconds = 0;
    std::size_t loadedPcmBytes = 0;
    int outputLatencySamples = 0;
};
struct AudioStats {
    std::uint64_t callbacks = 0, frames = 0, nonzeroFrames = 0,sampleFrames=0,dlsFrames=0,waveFrames=0,monitorDrops=0;
    std::uint64_t waveStreamMisses=0;
    float peak = 0, lastBlockPeak = 0;
    double sampleRate = 0;
    std::string device, error;
    bool outputReady = false;
    bool countingIn = false;
    std::uint64_t loops = 0, generation = 0, outputGeneration = 0;
    std::uint64_t renderDeadlineMisses = 0, externalCallbackDrops = 0;
    double maximumCallbackSeconds = 0;
    unsigned bufferFrames = 0, maximumVoices = 0;
    SynthStatus synth;
    unsigned secondaryPlaying=0,secondaryWaiting=0;
    std::uint64_t secondarySampleFrames=0;
    unsigned triggeredSegments=0;
    std::uint64_t triggerDrops=0;
    std::uint64_t routingDrops=0,scriptDrops=0;
};
class AudioPlayer {
public:
    enum class OutputBackend { juce, external };
    AudioPlayer();
    explicit AudioPlayer(OutputBackend);
    AudioPlayer(OutputBackend, MidiBackend);
    ~AudioPlayer();
    AudioPlayer(const AudioPlayer&) = delete;
    AudioPlayer& operator=(const AudioPlayer&) = delete;
    void setMusic(std::vector<music::Note>, std::vector<music::Tempo>, music::Tick length, std::vector<Sample> samples = {},std::vector<music::Curve> curves = {},PlaybackSettings = {},bool preservePlayback = false,std::vector<music::TimedMidi> midi = {},std::vector<WaveClip> waves = {},std::vector<music::ChannelChange> channels = {},std::vector<SamplerRoute> routes = {});
    std::shared_ptr<const std::atomic_bool> setMusic(SegmentPlayback,bool preservePlayback,
        std::optional<SegmentPlayback> loopMusic={});
    void queueTransition(SegmentPlayback,std::optional<music::Tick> start,LaunchBoundary,std::uint64_t token,
                         std::optional<SegmentPlayback> bridge={},std::optional<LaunchAlignment> alignment={},
                         std::optional<LaunchInvalidation> invalidation={},bool transitionPickups=false,bool afterPrepareTime=false,
                         bool retainMarkerAfterSourceStop=false,bool preferSourceMarker=false);
    std::shared_ptr<const PrimaryQueueStatus> queuePrimary(SegmentPlayback,std::uint64_t token,
                                                          std::optional<SegmentPlayback> bridge={},std::optional<LaunchInvalidation> invalidation={});
    LaunchStatus transitionStatus() const;
    void stopPrimaryLaunch(std::uint64_t token);
    void launchSecondary(std::size_t slot,SegmentPlayback,std::optional<music::Tick> start,LaunchBoundary,std::uint64_t token,
                         std::optional<LaunchAlignment> alignment={},bool afterPrepareTime=false,
                         std::optional<LaunchInvalidation> controlling={},std::optional<ScriptLaunchPosition> scriptPosition={});
    void stopSecondary(std::size_t slot);
    void stopSecondaryAt(std::size_t slot,StopMode);
    SecondaryStatus secondaryStatus(std::size_t slot) const;
    std::optional<LyricCue> latestLyric(std::optional<std::size_t> slot={}) const;
    std::optional<ReferencedPrimary> referencedPrimary() const;
    std::optional<SegmentPlayback> activePrimaryMaterial();
    bool start(std::optional<music::Tick> at = 0,std::optional<std::uint64_t> recording={},bool fromStart=false);
    void setWaveAuditionVisibility(std::uint32_t mask);
    void monitorAt(music::Tick);
    void audition(std::vector<music::Note>,std::vector<Sample>,music::Tick length,std::vector<WaveClip> waves = {},
                  unsigned voiceLimit=maximumSynthVoices);
    void audition(SegmentPlayback);
    void audition(SegmentPlayback,std::shared_ptr<InstrumentRack>);
    // The returned token owns this preview until released or replaced.
    std::uint64_t auditionHeld(SegmentPlayback);
    void releaseHeldAudition(std::uint64_t token);
    bool updateAudition(SegmentPlayback,std::uint64_t run);
    bool auditioning() const;
    TransportPosition auditionPosition() const noexcept;
    void stopAudition();
    void stopIsolatedAudition();
    void auditionMotif(SegmentPlayback);
    TransportPosition motifAuditionPosition() const noexcept;
    void stopMotifAudition();
    void stop(bool panic = false,bool stopFollowers=false);
    void stopAt(StopMode,bool stopFollowers=false);
    void collectRetired();
    ScriptCalls takeScriptCalls();
    std::vector<MidiDevice> audioOutputs() const;
    // A supplied empty name selects the system default. Omit it to keep the device.
    std::string configureOutput(double sampleRate,int bufferFrames,std::optional<std::string> deviceName={});
    std::string prepareExternalOutput(double sampleRate, int maximumFrames, const std::string& deviceName);
    void stopExternalOutput() noexcept;
    // Only the active external device may call this. Surplus channels are silent.
    void renderExternalOutput(float* const* output, int channels, int frames, double playbackLeadSeconds,
                              double outputHostSeconds = 0) noexcept;
    // Attach/detach on the control thread. Detach before destroying the sink.
    void setInstrumentRack(std::shared_ptr<InstrumentRack>);
    void withAudioPaused(const std::function<void()>&);
    bool setOutputCapture(AudioOutputCapture*, double sampleRate = 0);
    std::optional<FileOutputLayout> playingFileOutput() const;
    bool setMidiPerformanceCapture(PerformanceMidiSink*, double sampleRate = 0);
    bool midiPerformanceRunning() const noexcept;
    bool playing() const;
    music::Tick position() const;
    TransportPosition transportPosition() const noexcept;
    music::MusicalPosition musicalPosition() const noexcept;
    double currentTempo() const noexcept;
    double unmodifiedTempo() const noexcept;
    double lastPrimaryTempo() const noexcept;
    bool controlSecondary() const noexcept;
    bool primaryClockRunning() const noexcept;
    std::uint64_t outputGeneration() const noexcept;
    AudioStats stats() const;
    static constexpr std::size_t callbackTimingBucketCount = 129;
    static constexpr double callbackTimingBucketSeconds = 0.0001;
    void setCallbackProfiling(bool enabled) noexcept;
    std::array<std::uint64_t, callbackTimingBucketCount> callbackTiming() const noexcept;
    void resetSynthPeaks() noexcept;
    std::size_t readOutputStatus(std::span<OutputChannelStatus>);
    void clearOutputStatus();
    void toggleOutputMute(std::uint32_t pchannel);
    void toggleOutputSolo(std::uint32_t pchannel);
    MidiDevices& midi();
private:
    std::uint64_t startAudition(SegmentPlayback,bool held);
    class Impl;
    std::unique_ptr<Impl> impl_;
};
}
