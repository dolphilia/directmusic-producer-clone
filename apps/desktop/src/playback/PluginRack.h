#pragma once

#include "HalionPresetCatalog.h"
#include "PluginOutputs.h"
#include "Vst3MidiPorts.h"
#include <producer/engine/instrument_rack.h>
#include <producer/formats/riff.h>
#include <juce_audio_processors_headless/juce_audio_processors_headless.h>

#include <array>
#include <bitset>
#include <chrono>
#include <filesystem>
#include <map>
#include <optional>
#include <span>

namespace desktop {
inline constexpr std::size_t maximumPluginAssignments = 64;
inline constexpr std::uint32_t maximumPluginPChannel = 0xfffffffbu;
inline constexpr std::uint32_t defaultPluginKey = maximumPluginPChannel + 1;
inline constexpr auto sonicProgramLead=std::chrono::seconds(5);
inline constexpr auto sonicProgramReissueLead=std::chrono::milliseconds(500);
using PluginChannels = std::array<std::optional<std::uint32_t>, 16>;
using PluginPrograms = std::map<std::uint8_t, juce::String>;
struct PluginAutomationRoute {
    std::uint32_t pchannel;
    std::uint8_t controller;
    std::string parameterId;
    std::string name;
    bool operator==(const PluginAutomationRoute&) const=default;
};
struct PluginStereoBus {
    unsigned index;
    std::string name;
    int left,right;
};

struct PreparedSonicGmSound {
    std::uint32_t pchannel;
    std::uint8_t program;
    juce::String name;
};

struct PluginAssignment {
    std::uint32_t pchannel;
    juce::PluginDescription description;
    juce::MemoryBlock state;
    std::optional<PluginChannels> sharedChannels;
    juce::String multiName;
    PluginPrograms programs{};
    std::array<std::string,32> preparedHalionPrograms{};
    std::vector<PluginAutomationRoute> automation{};
    std::optional<std::vector<PluginOutputRoute>> outputs{};
    std::array<std::optional<PreparedSonicGmSound>,16> preparedSonicGmSounds{};
};

using PluginAssignments = std::map<std::uint32_t, PluginAssignment>;
using PluginFormats = std::shared_ptr<juce::AudioPluginFormatManager>;

PluginFormats makePluginFormats();
void scanInstalledInstruments(const PluginFormats&, std::vector<juce::PluginDescription>&);
producer::formats::Bytes encodePluginAssignments(const PluginAssignments&);
PluginAssignments decodePluginAssignments(producer::formats::ByteView);
bool supportsSharedPluginChannels(const juce::PluginDescription&);
bool supportsSonicGmSounds(const juce::PluginDescription&);
std::array<std::uint8_t,16> halionAutomationComponent(HalionProduct) noexcept;
PluginChannels pluginChannels(const PluginAssignment&);
PluginChannels defaultPluginChannels(const PluginAssignments&);
juce::PluginDescription findHalionPlugin(const PluginFormats&,HalionProduct);
juce::AudioProcessorParameter* findHalionProgramLoader(juce::AudioPluginInstance&);
juce::HostedAudioProcessorParameter* findHalionAutomation(juce::AudioPluginInstance&,std::string_view name,std::string_view id={});

class HostedInstrument : private juce::AudioProcessorListener {
public:
    HostedInstrument(std::unique_ptr<juce::AudioPluginInstance>,bool offline,bool shared);
    ~HostedInstrument();
    juce::AudioPluginInstance& processor() noexcept {return *processor_;}
    std::span<const PluginStereoBus> stereoOutputs() const noexcept {return stereoOutputs_;}
    void prepare(double rate,int frames);
    void warmUpBlock();
    bool selectProgram(std::size_t midiChannel,std::uint8_t program) noexcept;
    std::chrono::steady_clock::time_point prepareProgram(std::size_t midiChannel,std::uint8_t program) noexcept;
    std::chrono::steady_clock::time_point programPreparationReadyAt() const noexcept;
    void restoreSelectedProgram(std::size_t midiChannel,std::uint8_t program) noexcept;
    std::optional<std::uint8_t> selectedProgram(std::size_t midiChannel) const noexcept;
    std::optional<std::uint8_t> savableProgram(std::size_t midiChannel) const noexcept;
    void forgetSelectedProgram(std::size_t midiChannel) noexcept;
    std::chrono::steady_clock::time_point programChangedAt(std::size_t midiChannel) const noexcept;
    std::uint64_t parameterRevision() const noexcept { return parameterRevision_.load(std::memory_order_acquire); }
    std::uint64_t nonParameterStateRevision() const noexcept {
        return nonParameterStateRevision_.load(std::memory_order_acquire);
    }
    void setTouchedParameter(std::optional<std::uint32_t> id) noexcept {
        touchedParameter_.store(id.value_or(UINT32_MAX),std::memory_order_relaxed);
    }

private:
    friend class PluginRack;
    struct Note {producer::engine::PerformanceMidiSource source;std::size_t id;std::uint8_t pitch;std::int32_t nativeId=0;};
    struct HeldArticulation {
        producer::engine::PerformanceMidiSource source;
        std::uint64_t program;
        std::uint8_t key;
    };
    struct Channel {
        std::vector<Note> notes;
        std::array<unsigned,128> keys{};
        std::array<std::int32_t,128> groupedNoteIds{};
        std::optional<HeldArticulation> heldArticulation;
        std::uint8_t bankMsb=0,bankLsb=0;
        bool sustained=false;
        bool blocked=false;
    };
    std::unique_ptr<juce::AudioPluginInstance> processor_;
    std::vector<Channel> midiChannels_;
    std::array<juce::AudioProcessorParameter*,16> programParameters_{};
    std::array<std::optional<std::uint8_t>,16> selectedPrograms_{};
    std::bitset<16> savablePrograms_;
    std::array<std::chrono::steady_clock::time_point,16> programChanges_{};
    struct DeferredProgram {
        std::uint8_t program;
        std::chrono::steady_clock::time_point sendAfter;
    };
    std::array<std::optional<DeferredProgram>,16> deferredPrograms_{};
    juce::MidiBuffer midi_;
    juce::MidiBuffer midiPortB_;
    std::vector<Vst3ParameterPoint> parameterPoints_;
    std::vector<Vst3NoteEvent> nativeNotes_;
    std::int32_t nextNativeNoteId_=0;
    juce::AudioBuffer<float> audio_;
    std::vector<PluginStereoBus> stereoOutputs_;
    double rate_=0;
    int frames_=0,channels_=0,mainChannels_=0;
    bool discard_=false,silent_=true,failed_=false;
    std::atomic<std::uint64_t> parameterRevision_{1};
    std::atomic<std::uint64_t> nonParameterStateRevision_{0};
    std::atomic<std::uint32_t> touchedParameter_{UINT32_MAX};
    bool observesParameterInfo_=false;
    bool nativeNoteEvents_=false;
    void audioProcessorParameterChanged(juce::AudioProcessor*,int,float) override {}
    void audioProcessorChanged(juce::AudioProcessor*,const ChangeDetails&) override;
    void send(std::uint8_t slot,std::uint8_t status,std::uint8_t a,std::uint8_t b,int offset) noexcept;
    std::int32_t allocateNoteId() noexcept;
    void sendNative(Vst3NoteEvent) noexcept;
    void serviceProgramPreparation() noexcept;
    std::chrono::steady_clock::time_point programReadyAt(std::size_t,std::chrono::steady_clock::time_point) const noexcept;
    void process(juce::AudioBuffer<float>&);
};

using PluginLoaded = std::function<void(std::shared_ptr<HostedInstrument>, std::string)>;
void loadPluginVoice(const PluginFormats&, PluginAssignment, double rate, int frames, bool offline,
                     PluginLoaded, bool synchronous = false);

struct HalionSlotReload {
    enum class State { scheduled, requested, acknowledged, ready, failed };
    std::uint8_t slot;
    std::uint64_t program;
    double earliest,deadline;
    float value;
    std::filesystem::path directory;
    std::atomic<State> state{State::scheduled};
    int settledFrames=0;
    ~HalionSlotReload();
};

class PluginRack final : public producer::engine::InstrumentRack {
public:
    using Voices=std::map<std::uint32_t,std::shared_ptr<HostedInstrument>>;
    struct HalionSlot {
        std::uint32_t pchannel;
        std::uint64_t program;
        std::uint8_t slot;
        bool operator==(const HalionSlot&) const=default;
    };
    struct SonicRest {
        std::uint8_t slot;
        std::uint8_t number;
        std::uint64_t program;
        double begin,end;
        bool operator==(const SonicRest&) const=default;
    };
    PluginRack(const Voices&,const PluginAssignments&,std::span<const HalionSlot> alternateSlots={},
               std::span<const HalionSlot> reusedSlots={},std::vector<std::shared_ptr<HalionSlotReload>> reloads={},
               std::string scoreKey={},std::vector<HalionSlot> unavailablePrograms={},bool offlineExport=false,
               std::vector<SonicRest> sonicRests={});
    PluginRack(std::shared_ptr<HostedInstrument>,std::uint8_t auditionSlot);
    bool needsRealtimeExport() const noexcept override;
    bool assigned(std::uint32_t) const noexcept override;
    bool overridesAuthoredInstrument(std::uint32_t) const noexcept override;
    void prepare(double,int) override;
    void mix(float*,float*,int,std::uint64_t,producer::engine::OutputStatus*,
        producer::engine::InstrumentBusCapture* capture=nullptr,int captureOffset=0) noexcept override;
    std::span<const producer::engine::InstrumentBus> exportBuses() const noexcept override {return exportBuses_;}
    std::string_view exportBusIssue() const noexcept override;
    bool missingOutputBuses() const noexcept {return missingOutputBuses_;}
    bool failed() const noexcept override {return failed_.load(std::memory_order_relaxed)||late_.load(std::memory_order_relaxed)||
        mismatchedAutomation_.load(std::memory_order_relaxed);}
    std::string_view failureReason() const noexcept override;
    void scorePosition(std::string_view,double,bool,double=1.0) noexcept override;
    void automate(std::uint64_t,const producer::music::InstrumentParameter&,float) noexcept override;
    void pollReloads() noexcept;
    void refreshAutomation();
    void cancelReloads() noexcept;
    std::bitset<16> reloadedSlots() const noexcept;
    void message(producer::engine::PerformanceMidiSource,std::uint64_t,producer::music::MidiMessage,bool,std::size_t) noexcept override;
    void expressNote(producer::engine::PerformanceMidiSource,std::uint64_t,std::size_t,producer::music::NoteExpressionType,double) noexcept override;
    void reset(producer::engine::PerformanceMidiSource,std::uint64_t) noexcept override;
    void muteChannel(std::uint64_t,std::uint32_t) noexcept override;
    void clock(unsigned,std::uint64_t,producer::engine::PerformanceMidiClock) noexcept override {}
    void endBlock(std::uint64_t) noexcept override {}
    void outputStopped() noexcept override;
    void silenceIdle() noexcept override {stopIdle_=true;}
    // Read while audio processing is paused.
    bool hasAppliedPerformance() const noexcept {return hasAppliedPerformance_;}

private:
    enum class Kind {message,reset,mute,automation,noteExpression};
    struct Route {std::size_t instrument;std::uint8_t midiChannel;};
    struct Instrument {
        std::shared_ptr<HostedInstrument> voice;
        std::array<std::optional<std::uint32_t>,32> channels;
        std::array<std::uint64_t,32> programsBySlot{};
        bool shared;
        bool defaultSynthesizer;
        std::bitset<128> programs;
        std::bitset<16> sonicLocalPrograms{};
        std::bitset<16> sonicAlternateSlots{};
        bool firstBlock=true;
        std::vector<std::pair<int,int>> monitors{};
        std::vector<const PluginStereoBus*> captures{};
    };
    struct Event {
        std::uint64_t frame;
        std::size_t order;
        Kind kind;
        producer::engine::PerformanceMidiSource source;
        producer::music::MidiMessage midi;
        std::size_t id;
        Route route;
        std::uint32_t parameterId=0;
        float parameterValue=0;
        std::uint64_t parameterRevision=0;
        bool initialization=false;
        producer::music::NoteExpressionType expressionType=producer::music::NoteExpressionType::volume;
        double expressionValue=0;
    };
    struct AutomationTarget {
        explicit AutomationTarget(PluginAutomationRoute value):route(std::move(value)){}
        PluginAutomationRoute route;
        std::atomic<juce::AudioProcessorParameter*> parameter{nullptr};
    };
    std::vector<Instrument> instruments_;
    std::vector<producer::engine::InstrumentBus> exportBuses_;
    bool missingOutputBuses_=false;
    bool missingExportBuses_=false;
    std::map<std::uint32_t,Route> routes_;
    std::vector<Event> events_;
    std::atomic<bool> failed_{false};
    std::atomic<bool> late_{false};
    std::atomic<bool> mismatchedAutomation_{false};
    std::shared_ptr<HostedInstrument> automationVoice_;
    std::map<std::pair<std::uint32_t,std::uint8_t>,std::unique_ptr<AutomationTarget>> automation_;
    std::atomic<std::uint64_t> verifiedAutomationRevision_{0};
    struct NativeParameterNames {
        std::uint64_t revision;
        std::vector<std::pair<std::uint32_t,std::string>> names;
    };
    std::array<std::uint8_t,16> nativeAutomationComponent_{};
    std::unique_ptr<const NativeParameterNames> nativeParameterNames_;
    std::vector<std::unique_ptr<const NativeParameterNames>> retiredParameterNames_;
    std::atomic<const NativeParameterNames*> publishedParameterNames_{nullptr};
    std::atomic<unsigned> parameterNameReaders_{0};
    std::optional<std::size_t> nativeAutomationInstrument_;
    const bool offlineExport_;
    std::vector<std::shared_ptr<HalionSlotReload>> reloads_;
    std::vector<HalionSlot> unavailablePrograms_;
    std::bitset<16> reusedSlots_;
    std::string scoreKey_;
    double scoreSeconds_=0,scoreSpeed_=1;
    bool scorePlaying_=false;
    bool scoreDiscontinuity_=false;
    struct SonicRestState {
        const SonicRest* window=nullptr;
        std::chrono::steady_clock::time_point quietSince{};
        bool preparing=false;
    };
    std::vector<SonicRest> sonicRests_;
    std::array<SonicRestState,16> sonicRestStates_{};
    int quietFrames_=0;
    juce::AudioProcessorParameter* reloadParameter_=nullptr;
    bool overflow_=false,stopIdle_=false,hasAppliedPerformance_=false;
    void enqueue(Event) noexcept;
    void applyRouted(Instrument&,const Event&,int offset) noexcept;
    const AutomationTarget* automationTarget(const Event&) const noexcept;
    void apply(Instrument&,std::uint8_t midiChannel,const Event&,int offset) noexcept;
    void applyArticulation(Instrument&,std::uint8_t midiChannel,const Event&,int offset) noexcept;
    static void releaseArticulation(HostedInstrument&,std::uint8_t midiChannel,int offset) noexcept;
    void finishReload(Instrument&,int frames) noexcept;
    void requestReload(Instrument&) noexcept;
    bool beginSonicRest(const Instrument&,const Event&) noexcept;
    void serviceSonicRests(HostedInstrument&) noexcept;
    void cancelSonicRests(HostedInstrument&) noexcept;
    static void clear(HostedInstrument&,std::uint8_t midiChannel,int offset) noexcept;
};
}
