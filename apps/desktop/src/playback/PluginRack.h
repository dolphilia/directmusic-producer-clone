#pragma once

#include <producer/engine/instrument_rack.h>
#include <producer/formats/riff.h>
#include <juce_audio_processors_headless/juce_audio_processors_headless.h>

namespace desktop {
inline constexpr std::size_t maximumPluginAssignments = 64;

struct PluginAssignment {
    std::uint32_t pchannel;
    juce::PluginDescription description;
    juce::MemoryBlock state;
};

using PluginAssignments = std::map<std::uint32_t, PluginAssignment>;
using PluginFormats = std::shared_ptr<juce::AudioPluginFormatManager>;

PluginFormats makePluginFormats();
void scanInstalledInstruments(const PluginFormats&, std::vector<juce::PluginDescription>&);
producer::formats::Bytes encodePluginAssignments(const PluginAssignments&);
PluginAssignments decodePluginAssignments(producer::formats::ByteView);

class HostedInstrument {
public:
    HostedInstrument(std::unique_ptr<juce::AudioPluginInstance>,bool offline);
    ~HostedInstrument();
    juce::AudioPluginInstance& processor() noexcept {return *processor_;}
    void prepare(double rate,int frames);

private:
    friend class PluginRack;
    struct Note {producer::engine::PerformanceMidiSource source;std::size_t id;std::uint8_t pitch;};
    std::unique_ptr<juce::AudioPluginInstance> processor_;
    std::vector<Note> notes_;
    std::array<unsigned,128> keys_{};
    juce::MidiBuffer midi_;
    juce::AudioBuffer<float> audio_;
    double rate_=0;
    int frames_=0,channels_=0,mainChannels_=0;
    bool sustained_=false,discard_=false,silent_=true,failed_=false;
};

using PluginLoaded = std::function<void(std::shared_ptr<HostedInstrument>, std::string)>;
void loadPluginVoice(const PluginFormats&, PluginAssignment, double rate, int frames, bool offline,
                     PluginLoaded, bool synchronous = false);

class PluginRack final : public producer::engine::InstrumentRack {
public:
    using Voices=std::map<std::uint32_t,std::shared_ptr<HostedInstrument>>;
    explicit PluginRack(Voices);
    bool assigned(std::uint32_t) const noexcept override;
    void prepare(double,int) override;
    void mix(float*,float*,int,std::uint64_t,producer::engine::OutputStatus*) noexcept override;
    bool failed() const noexcept override {return failed_.load(std::memory_order_relaxed);}
    void message(producer::engine::PerformanceMidiSource,std::uint64_t,producer::music::MidiMessage,bool,std::size_t) noexcept override;
    void reset(producer::engine::PerformanceMidiSource,std::uint64_t) noexcept override;
    void muteChannel(std::uint64_t,std::uint32_t) noexcept override;
    void clock(unsigned,std::uint64_t,producer::engine::PerformanceMidiClock) noexcept override {}
    void endBlock(std::uint64_t) noexcept override {}
    void outputStopped() noexcept override;
    void silenceIdle() noexcept override {stopIdle_=true;}

private:
    enum class Kind {message,reset,mute};
    struct Event {
        std::uint64_t frame;
        std::size_t order;
        Kind kind;
        producer::engine::PerformanceMidiSource source;
        producer::music::MidiMessage midi;
        std::size_t id;
    };
    Voices voices_;
    std::vector<Event> events_;
    std::atomic<bool> failed_{false};
    bool overflow_=false,stopIdle_=false;
    void enqueue(Event) noexcept;
    void apply(HostedInstrument&,const Event&,int offset) noexcept;
    static void clear(HostedInstrument&,int offset) noexcept;
};
}
