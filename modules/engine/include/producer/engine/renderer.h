#pragma once

#include <producer/music/time.h>
#include <producer/music/curve.h>
#include <producer/music/envelope.h>
#include <producer/music/channel.h>
#include <producer/music/harmony.h>
#include <producer/music/parameter.h>
#include <producer/music/style_command.h>
#include <producer/music/variation.h>
#include <array>
#include <atomic>
#include <bitset>
#include <map>
#include <optional>
#include <memory>
#include <span>
#include <string>
#include <producer/engine/midi_sink.h>
#include <producer/engine/instrument_rack.h>
#include <producer/engine/audio_path.h>
#include <producer/engine/wave_stream.h>
#include <producer/engine/output_status.h>
#include <producer/engine/playback_clock.h>

namespace producer::engine {
struct Sample {
    std::vector<float> mono;
    std::shared_ptr<const std::vector<float>> sharedPcm;
    std::size_t pcmStart=0,pcmLength=std::dynamic_extent;
    std::span<const float> pcm() const noexcept {
        auto data=sharedPcm?std::span<const float>(*sharedPcm):std::span<const float>(mono);
        return data.subspan(pcmStart,pcmLength);
    }
    std::optional<music::Tick> routeBegin,routeEnd;
    std::int64_t routeBeginFrame=INT64_MIN,routeEndFrame=INT64_MAX;
    double sampleRate = 44100.0;
    int unityNote = 60, fineTune = 0;
    unsigned keyLow = 0, keyHigh = 127, velocityLow = 0, velocityHigh = 127;
    std::uint32_t loopStart = 0, loopLength = 0,loopType=0;
    std::optional<std::uint32_t> pchannel,bank,program;
    double gain=1;
    unsigned keyGroup=0;bool selfNonExclusive=true;
    music::Envelope envelope;
    bool routeBeginMilliseconds=false,routeEndMilliseconds=false;
};
struct SoundFontRegion {
    Sample sample;
    int scaleTuning=100,fixedKey=-1,fixedVelocity=-1;
    int delay=-12000,hold=-12000,decay=-12000,keyToHold=0,keyToDecay=0;
    int filterCutoff=13500,filterQ=0;
    double pan=0;
};
struct SoundFontBank {
    std::string name;
    std::map<unsigned,std::pair<std::size_t,std::size_t>> presets; // bank*128+program, first region/count
    std::vector<SoundFontRegion> regions;
    std::shared_ptr<const std::vector<float>> pcm;
};
struct ControlEvent {
    music::Controller controller;
    int value=0;
    std::int64_t curveBegin=INT64_MAX;
    std::uint32_t instrumentLane=UINT32_MAX;
    float instrumentValue=0;
    std::uint32_t noteExpression=UINT32_MAX;
};
struct InstrumentAutomationPoint {std::int64_t frame;float value;};
struct InstrumentAutomationLane {
    music::InstrumentParameter parameter;
    std::vector<InstrumentAutomationPoint> points;
};
struct SamplerRoute {std::uint32_t pchannel=0;std::optional<music::Tick> begin,end;std::int64_t beginFrame=INT64_MIN,endFrame=INT64_MAX;bool beginMilliseconds=false,endMilliseconds=false;};
struct WaveClip {
    std::shared_ptr<const std::vector<float>> left,right; // absent right = mono
    double sampleRate=48000,gain=1;
    std::int64_t time=0,duration=1,offset=0; // clock time: 100 ns; otherwise time/duration are ticks
    bool clockTime=true;
    std::int32_t pitch=0; // cents, without changing the source PCM
    std::uint32_t pchannel=0,loopStart=0,loopLength=0;
    std::int64_t startFrame=0,endFrame=0;
    double startPhase=0,step=1;
    std::uint32_t groups=1;
    std::uint32_t patternVariations=0;
    bool fallbackVariation=true;
    music::SequentialVariations sequentialVariations;
    std::uint32_t variationMembership=0;
    bool ignoreSegmentLoops=false,noInvalidate=false;
    std::uint64_t placementKey=0;
    std::shared_ptr<const WaveStream> stream;
    std::size_t frames() const noexcept {return stream?stream->frames():left?left->size():0;}
};
struct MusicValue {
    std::uint16_t value=0;
    std::uint8_t mode=0,level=0;
    bool hasFallback=true;
    music::InversionRange inversion={};
    music::InversionPolicy inversionPolicy=music::InversionPolicy::rangeOnly;
};
struct HarmonicNote {std::size_t index;MusicValue pitch;};
struct NoteExpressionLane {std::size_t index;std::vector<music::NoteExpressionPoint> points;};
struct RenderedNoteExpression {
    std::int64_t frame;
    music::NoteExpressionType type;
    double value;
};
struct RenderedNoteExpressionLane {
    std::size_t index;
    std::uint32_t begin,end;
    bool milliseconds;
};
struct EventSource {
    std::uint32_t pchannel=music::mutedChannel,groups=0;
    std::uint8_t pitch=0,velocity=0;
    bool muted=false,bandPatch=false;
    MusicValue musicValue={};
};
struct LoopVariationMember {
    std::uint32_t group=0,mask=0;
};
struct LoopVariationEvent {
    std::size_t index;
    LoopVariationMember member;
};
struct PatternLoopPlayback {
    std::vector<music::LoopVariations> groups;
    std::vector<LoopVariationEvent> notes,curves;
    std::uint64_t checkpointLoop=0;
};
struct Event { std::int64_t frame; std::size_t id; music::Note note; bool on; std::optional<ControlEvent> control;std::uint16_t channel=0;std::optional<music::MidiMessage> midi={};std::uint8_t priority=1;std::optional<std::size_t> wave={};std::optional<std::int16_t> transpose={};bool silent=false;EventSource source={};bool pickupAlreadyStarted=false;bool milliseconds=false;LoopVariationMember loopVariation={};std::optional<bool> percussion={}; };
enum class StopMode { immediate = 1, panic, beat, measure, grid, end, configured };
inline constexpr unsigned maximumSynthVoices=64;
struct MetronomeClick {unsigned note=36,velocity=117;};
struct MetronomeSound {
    MetronomeClick downbeat,beat{37,100};
    std::uint32_t pchannel=9;
};
struct PlaybackSettings {
    static constexpr double minimumSpeed = 0.01, maximumSpeed = 100.0;
    static bool validSpeed(double value) noexcept {return value>=minimumSpeed&&value<=maximumSpeed;}
    music::Tick loopStart = 0, loopEnd = 0;
    std::uint32_t repeats = 0;
    double speed = 1;
    bool metronome = false;
    unsigned countInBars = 0;
    std::vector<music::Meter> meters;
    std::vector<music::Meter> styleMeters;
    StopMode boundaryStop=StopMode::immediate;
    std::optional<std::uint64_t> referenceLength;
    std::uint64_t referenceStart=0,referenceLoopStart=0,referenceLoopEnd=0;
    bool clockTime=false;
    MetronomeSound metronomeSound;
    unsigned voiceLimit=maximumSynthVoices;
    bool captureCountIn=false;
    std::optional<double> inheritedTempo;
    bool inheritBendAndExpression=false;
    std::shared_ptr<const SoundFontBank> soundFont;
    bool holdAuditionNotes=false;
    bool fixedClock() const noexcept {return clockTime||referenceLength.has_value();}
};
enum class TransportPhase { idle, countingIn, playing, stopped, ended };
struct ReplacedPrimaryPosition {
    music::Tick tick=0;
    double elapsed=0,offset=0;
};
struct TransportPosition {
    std::uint64_t run=0;
    music::Tick tick=0;
    double elapsed=0,offset=0;
    TransportPhase phase=TransportPhase::idle;
    double cancelledCountInRemaining=0;
    std::uint64_t loops=0;
    std::optional<ReplacedPrimaryPosition> replacedPrimary;
    bool active() const noexcept {return phase==TransportPhase::playing||phase==TransportPhase::countingIn;}
};
enum class LaunchBoundary : std::uint8_t { immediate, beat, measure, end, playMarker, grid, queue };
enum class LaunchInvalidation : std::uint8_t { cutAll, cutPrimary, preserve };
enum class ValidStart : std::uint8_t { boundary, tick, grid, beat, measure };
struct LaunchAlignment {
    LaunchBoundary anchor;
    ValidStart entry=ValidStart::boundary;
    bool playMarker=false;
    bool preferEnter=false;
};
enum class LaunchPhase : std::uint8_t { idle, waiting, bridge, started, cancelled };
struct LaunchStatus {
    std::uint64_t token=0;
    LaunchPhase phase=LaunchPhase::idle;
    std::optional<music::Tick> sourceTick={};
};
inline constexpr std::size_t secondarySlotCapacity=4;
struct SecondaryStatus {
    LaunchStatus launch;
    bool playing=false;
    music::Tick position=0;
    bool active=false;
    bool countingIn=false;
};
class PrimaryQueueStatus {
public:
    explicit PrimaryQueueStatus(std::uint64_t token):token_(token){}
    LaunchStatus status() const noexcept {return {token_,phase_.load(std::memory_order_acquire)};}
private:
    friend class Renderer;
    std::uint64_t token_;
    std::atomic<LaunchPhase> phase_{LaunchPhase::waiting};
};
struct LaunchBoundaries {
    // Offsets are relative to the current callback. -1 means no boundary.
    int beat=-1,measure=-1,end=-1;
    bool clock=false;
    int marker=-1;
    int grid=-1;
    int stopFollowers=-1;
    // Fall back to the slot's clock at this sample if Primary stopped alone.
    int localStop=-1;
    StopMode localStopMode=StopMode::immediate;
    bool hasPrimaryTrace=false;
};
// Optional observation for a single-pass offline render. Positions use the
// source Segment's nominal-tempo frame coordinate, offsets use the output
// clock. After a Primary replacement the source range advances by one frame
// per output sample, independent of the target's Start and tempo.
struct RenderRange {
    std::int64_t begin,end,position=0;
    int beginOffset=-1,endOffset=-1;
};
struct RenderPlan;
struct TransportClock {
    const RenderPlan* plan=nullptr;
    std::int64_t frame=0;
    std::uint64_t instance=0;
    std::uint32_t generation=0;
    double bpm=0;
    const RenderPlan* meterPlan=nullptr;
    std::int64_t meterFrame=0;
    std::uint64_t meterEpoch=0;
    std::uint64_t loop=0;
};
struct TransportEdges {
    // Clock availability after this sample's stop or replacement. Segment
    // End refers to the outgoing Primary, even if a successor already plays.
    bool clock=false, grid=false, beat=false, measure=false, marker=false, end=false;
};
struct PerformanceParameters {
    const RenderPlan* control=nullptr;
    const RenderPlan* primary=nullptr;
    std::int64_t controlFrame=0,primaryFrame=0;
    std::uint64_t controlEpoch=0;
    TransportClock transport={};
    bool invalidateSecondaries=false;
    TransportEdges edges={};
};
struct RenderTiming {
    std::span<double> outputTempo;
    std::span<const double> inputTempo;
    RenderRange* range=nullptr;
    // Output references remain valid through the following SecondaryBank mix,
    // until the publishing renderer begins another block.
    std::span<PerformanceParameters> outputParameters={};
    std::span<const PerformanceParameters> inputParameters={};
    std::uint64_t outputFrameBase=UINT64_MAX;
    PerformanceMidiSink* performanceMidi=nullptr;
    unsigned performanceSource=0;
    FileOutputBlock* fileOutput=nullptr;
    std::size_t fileOutputOffset=0;
    OutputStatus* outputStatus=nullptr;
    std::span<const std::uint32_t> mutedOutputChannels={};
    InstrumentRack* instruments=nullptr;
};
struct LyricCue {music::Tick time=0;std::string text;};
enum class ScriptCueTiming { prepare,queue,atTime };
class ScriptCueTarget {
public:
    virtual ~ScriptCueTarget()=default;
};
struct ScriptCue {
    music::Tick time=0,logical=0;
    ScriptCueTiming timing=ScriptCueTiming::atTime;
    std::uint32_t groups=1;
    std::shared_ptr<const ScriptCueTarget> target;
    std::string routine,issue;
    bool canAffectAudio=true;
};
struct ScriptLaunchPosition {
    music::Tick tick;
    std::uint64_t instance,loop;
};
struct ScriptCall {
    ScriptCue cue;
    std::uint64_t instance,loop,outputFrame;
    // Renderer 0 is the Primary bank. Renderer N+1 is Secondary slot N.
    std::size_t renderer=0;
    std::optional<ScriptLaunchPosition> launchPosition={};
};
struct ScriptCalls {
    std::vector<ScriptCall> calls;
    std::vector<std::pair<std::size_t,std::uint64_t>> active;
    bool stable=true;
};
struct SegmentPlayback;
enum class TriggerRole { secondary, primary, control };
struct TriggeredPlayback {
    music::Tick time=0,start=0;
    std::shared_ptr<const SegmentPlayback> target;
    TriggerRole role=TriggerRole::secondary;
    LaunchBoundary boundary=LaunchBoundary::immediate;
    std::uint32_t groups=1;
    bool useAudioPath=false;
    std::optional<LaunchAlignment> alignment={};
    bool useAuthoredStart=false;
    std::optional<LaunchInvalidation> invalidation={};
    bool clockTime=false;
};
struct GroupedMeterTrack {std::uint32_t groups;std::vector<music::Meter> events;};
struct GroupedLaunchMarkers {std::uint32_t groups;std::vector<music::Tick> play,enter;};
struct ReferencedPrimary {std::string key,name;music::MusicalPosition position;double tempo;};
inline constexpr std::size_t styleVariationSlots=255+1000;
struct StyleVariationFunctions {
    unsigned chordLevel=0;
    std::array<std::uint32_t,21> candidates{};
};
struct StyleVariationGroup {
    std::uint16_t slot=0;
    music::VariationMode mode=music::VariationMode::sequential;
    std::uint32_t mask=0;
    std::vector<StyleVariationFunctions> functions={};
};
struct StyleVariationNote {std::uint16_t slot=0;std::uint32_t mask=0;};
struct StyleVariationChannel {std::uint32_t pchannel=0;StyleVariationNote member;};
struct StylePatternVariations {
    std::vector<StyleVariationGroup> groups;
    std::vector<StyleVariationNote> notes;
    std::vector<StyleVariationChannel> channels;
};
namespace detail {
struct SampleFilter {
    float b0=1,b1=0,b2=0,a1=0,a2=0,z1=0,z2=0;
    bool enabled=false;
    float process(float input) noexcept {
        const auto output=b0*input+z1;
        z1=b1*input-a1*output+z2;
        z2=b2*input-a2*output;
        return output;
    }
};
struct Voice {
    bool active = false, release = false, keyDown = true;
    std::size_t id = 0, sample = SIZE_MAX;
    std::uint16_t channel = 0,keyGroup=0;
    std::uint8_t pitch=60,velocity=96;
    double phase = 0, step = 0, baseStep = 0;
    float envelope = 0, gain = 0,releaseLevel=0;
    std::int64_t ageFrames=0,releaseFrames=0;
    music::Envelope shape;
    std::size_t wave=SIZE_MAX;
    std::size_t wavePage=SIZE_MAX;
    bool soundFont=false;
    unsigned soundFontPreset=0;
    double delay=0,hold=0;
    float left=1,right=1;
    SampleFilter filter;
    std::uint64_t instrumentProgram=0;
};
inline constexpr unsigned firstEffectSendController=91;
struct Channel {
    float volume=1,expression=1,left=0.70710678f,right=0.70710678f;
    double bend=1;
    bool sustain=false,articulationProgramKnown=false;
    int program=-1,msb=-1,lsb=-1,transpose=0;
    std::optional<bool> percussion;
    std::uint64_t instrumentProgram=0;
    music::ArticulationMode articulation=music::ArticulationMode::none;
    std::uint8_t articulationNumber=0,articulationValue=0;
    std::array<std::optional<std::uint8_t>,4> effectSends{};
    std::array<std::uint8_t,music::lastAssignableController-music::firstAssignableController+1> assignableControllers{};
    std::uint32_t authoredAssignableControllers=0;
};
struct SynthState {
    std::array<Voice,maximumSynthVoices> voices{};
    std::array<Channel,128> channels{};
    std::array<std::uint32_t,128> additionalChannels{};
    std::size_t additionalCount=0;
};
struct VelocityLane {
    std::vector<std::uint32_t> channels;
    double neutral=1;
    std::map<std::uint32_t,std::vector<music::ParameterCurve>> curves;
};
struct Checkpoint {std::int64_t frame;std::size_t event;SynthState state;};
struct Beat {std::int64_t frame;bool accent;};
struct Lyric {std::int64_t frame;LyricCue cue;};
struct ScriptPoint {std::int64_t frame,due;std::size_t order;ScriptCue cue;};
struct ScriptCursor {
    std::array<std::size_t,3> next{};
    std::int64_t start=0;
};
struct Trigger {
    std::int64_t frame,start;
    std::shared_ptr<const RenderPlan> target;
    TriggerRole role;
    music::Tick time,startTick;
    LaunchBoundary boundary;
    std::uint32_t groups;
    bool useAudioPath;
    bool followsTempo;
    std::optional<LaunchInvalidation> invalidation={};
    bool clockTime=false;
    std::size_t sourceIndex=SIZE_MAX;
    std::optional<LaunchAlignment> alignment={};
};
struct CurveReset {std::int64_t due;Event event;};
using TempoPoint = ProducerPlaybackTempoPoint;
struct ChordLane {music::GroupedHarmony track;std::vector<std::int64_t> frames;};
struct CommandPoint {std::int64_t frame;music::GrooveCommand command;};
struct CommandLane {std::uint32_t groups;std::vector<CommandPoint> events;};
struct MeterLane {std::uint32_t groups;music::MeterMap map;std::int64_t firstFrame;};
struct StylePattern {
    music::PatternGroove groove;
    std::shared_ptr<const RenderPlan> phrase;
    std::vector<music::ChannelVariation> variations;
    StylePatternVariations selection;
    std::shared_ptr<const RenderPlan> bands;
};
struct StyleBinding {
    music::Tick begin,bar;
    std::int64_t frame,end;
    std::uint32_t seed;
    std::vector<StylePattern> patterns;
    std::shared_ptr<const RenderPlan> bands;
    std::optional<std::array<std::uint32_t,32>> randomPartNoteAdvance={};
};
struct StyleTrack {
    std::uint32_t groups;
    std::vector<StyleBinding> bindings;
    bool nativeRandomLoop=false;
};
struct VariationPoint {std::int64_t frame;std::vector<music::ChannelVariation> channels;};
struct WaveChasePoint {std::size_t event;std::int64_t latestEnd;};
struct PlaybackClock {
    std::int64_t wallFrame=0;
    double fraction=0;
    std::size_t tempo=0,wallEvent=0,wallTrigger=0;
    bool chaseWaves=false;
    bool loopChase=false;
};
}
struct RenderPlan {
    double sampleRate = 48000.0;
    std::int64_t length = 0;
    std::int64_t patternTailEnd = 0;
    std::vector<Event> events;
    // Lead-in for a prepared start or an eligible rhythmic Transition.
    // Body seeks and loops use the ordinary events and checkpoints.
    std::vector<Event> pickupEvents;
    std::vector<detail::Checkpoint> pickupCheckpoints;
    std::int64_t pickupStart=0;
    std::vector<Sample> samples;
    std::vector<WaveClip> waves;
    std::vector<SamplerRoute> samplerRoutes;
    std::vector<std::uint32_t> channels;
    unsigned unsupportedControllers = 0;
    music::TempoMap tempo;
    music::MeterMap meter;
    music::Tick musicalLength = 0;
    music::Tick authoredStart = 0;
    std::int64_t authoredStartFrame=0;
    PlaybackSettings settings;
    double clockSpeed=1.0;
    std::int64_t loopStart = 0, loopEnd = 0;
    music::Tick loopStartTick=0,loopEndTick=0;
    std::vector<music::LoopVariations> patternLoopVariations;
    std::uint64_t patternCheckpointLoop=0;
    std::vector<detail::Checkpoint> checkpoints;
    std::vector<detail::Beat> beats;
    std::vector<std::int64_t> playMarkers;
    std::vector<GroupedLaunchMarkers> launchMarkers;
    std::vector<detail::Lyric> lyrics;
    std::array<std::vector<detail::ScriptPoint>,3> scripts;
    bool hasLocalScripts=false,hasAudibleScripts=false;
    std::vector<detail::Trigger> triggers;
    std::vector<std::size_t> scoreTriggers,wallTriggers;
    std::vector<std::size_t> triggerBySource;
    bool hasAlignedRefs=false;
    std::vector<detail::TempoPoint> tempoPoints;
    std::vector<std::pair<std::int64_t,music::Meter>> meterPoints;
    std::vector<std::size_t> scoreEvents,wallEvents;
    std::vector<std::pair<std::int64_t,std::int64_t>> curveLifetimes;
    // Prepared for Style phrases so their MIDI releases can outlive short PCM.
    std::vector<std::int64_t> styleNoteEnds;
    std::vector<detail::CurveReset> curveResets;
    std::vector<InstrumentAutomationLane> instrumentAutomation;
    std::vector<RenderedNoteExpressionLane> noteExpressions;
    std::vector<RenderedNoteExpression> noteExpressionPoints;
    music::ChannelRouting muteFrames;
    std::vector<detail::ChordLane> chordLanes;
    std::vector<detail::CommandLane> commandLanes;
    std::vector<detail::MeterLane> meterLanes;
    std::vector<detail::StyleTrack> styleTracks;
    std::vector<detail::VariationPoint> variationPoints;
    std::vector<detail::WaveChasePoint> waveChaseStarts;
    std::vector<detail::VelocityLane> velocityLanes;
    std::shared_ptr<const AudioPathPlan> audioPath;
    std::size_t wireNoteCount=0;
    std::size_t rhythmicTriggers=0;
    bool hasPrimaryRefs=false,hasControlRefs=false,hasStyleTracks=false,hasWaveChase=false,hasAudioPath=false,controlParameters=false;
    std::int64_t controlTempoStart=INT64_MAX;
    std::int64_t controlMeterStart=INT64_MAX;
    std::string sourceKey,name;
    std::uint32_t referenceIndex=0,lyricOffset=0;
    // Index 0 denotes this root. The remaining entries are immutable targets.
    std::vector<std::shared_ptr<const RenderPlan>> referencePlans;
    static RenderPlan compile(const std::vector<music::Note>&, const music::TempoMap&, music::Tick length,
        double sampleRate, std::vector<Sample> samples = {},const std::vector<music::Curve>& curves = {},PlaybackSettings = {},const std::vector<music::TimedMidi>& midi = {},std::vector<WaveClip> waves = {},const std::vector<music::ChannelChange>& channels = {},std::vector<SamplerRoute> routes = {},const std::vector<music::ChannelRoute>& mutes = {},const std::vector<music::VelocityTool>& velocityTools = {},bool keepRouting=false,std::span<const HarmonicNote> harmonicNotes={},std::span<const std::size_t> pickupNotes={},std::span<const std::size_t> patternTailNotes={},const PatternLoopPlayback& patternLoops={},std::span<const music::InstrumentParameterLane> instrumentAutomation={},std::span<const NoteExpressionLane> noteExpressions={});
};

inline constexpr std::size_t stylePatternCapacity=256;
struct StylePatternPlayback {
    music::PatternGroove groove;
    std::shared_ptr<const SegmentPlayback> phrase;
    std::vector<music::ChannelVariation> variations={};
    StylePatternVariations selection={};
    std::shared_ptr<const SegmentPlayback> bands={};
};
struct StyleBindingPlayback {
    music::Tick begin=0,bar=music::clocksPerQuarter*4;
    std::uint32_t seed=0;
    std::vector<StylePatternPlayback> patterns;
    std::shared_ptr<const SegmentPlayback> bands={};
    bool nativeSeed=false;
};
struct StyleTrackPlayback {std::uint32_t groups=1;std::vector<StyleBindingPlayback> bindings;};
struct SegmentPlayback {
    std::vector<music::Note> notes;
    std::vector<std::size_t> pickupNotes;
    std::vector<std::size_t> patternTailNotes;
    std::vector<HarmonicNote> harmonicNotes;
    PatternLoopPlayback patternLoops;
    std::vector<music::GroupedHarmony> chordTracks;
    std::vector<music::CommandLane> commandTracks;
    std::vector<GroupedMeterTrack> meterTracks;
    std::vector<StyleTrackPlayback> styleTracks;
    std::vector<music::Tempo> tempos;
    music::Tick length=0;
    std::vector<Sample> samples;
    std::vector<music::Curve> curves;
    std::vector<music::InstrumentParameterLane> instrumentAutomation;
    std::vector<NoteExpressionLane> noteExpressions;
    PlaybackSettings settings;
    std::vector<music::TimedMidi> midi;
    std::vector<WaveClip> waves;
    std::vector<music::VariationSnapshot> variationSnapshots;
    std::vector<music::ChannelChange> channels;
    std::vector<SamplerRoute> routes;
    std::vector<music::Tick> playMarkers;
    std::vector<GroupedLaunchMarkers> launchMarkers;
    music::Tick authoredStart=0;
    std::vector<LyricCue> lyrics;
    std::vector<ScriptCue> scripts;
    std::vector<music::ChannelRoute> mutes;
    std::vector<music::VelocityTool> velocityTools;
    std::vector<TriggeredPlayback> triggers;
    std::shared_ptr<const AudioPathPlan> audioPath;
    std::string sourceKey,name;
    bool tempoProvidesControl=true,otherControlTracks=false;
    std::int64_t playbackStart(std::optional<music::Tick> position,double rate) const;
    RenderPlan compile(double rate) const;
private:
    using TriggerPlans=std::map<const SegmentPlayback*,std::shared_ptr<const RenderPlan>>;
    RenderPlan compile(double rate,std::vector<const SegmentPlayback*>& stack,TriggerPlans&,std::uint32_t referenceIndex,std::uint32_t& lyricCount) const;
};

class Renderer {
public:
    static constexpr std::size_t primaryQueueCapacity=8;
    // Producer methods run on one non-audio thread. Only setPlan requires a
    // detached callback. Published plans are adopted at a block boundary;
    // retirement and destruction always run on the producer thread.
    void setPlan(RenderPlan);
    std::shared_ptr<const std::atomic_bool> publishPlan(RenderPlan, bool preservePlayback,std::optional<RenderPlan> loopPlan={});
    void queueLaunch(RenderPlan, std::int64_t startFrame, LaunchBoundary, std::uint64_t token,
                     bool followPrimary = false, std::optional<RenderPlan> bridge = {},
                     std::optional<LaunchAlignment> alignment = {},std::optional<LaunchInvalidation> invalidation = {},
                     std::uint64_t earliestOutputFrame=0,bool transitionPickups=false,
                     std::optional<ScriptLaunchPosition> scriptPosition={},bool retainMarkerAfterSourceStop=false,
                     bool preferSourceMarker=false);
    std::shared_ptr<const PrimaryQueueStatus> queuePrimary(RenderPlan,std::int64_t startFrame,std::uint64_t token,
                                                          std::optional<RenderPlan> bridge={},std::optional<LaunchInvalidation> invalidation={});
    LaunchStatus launchStatus() const noexcept;
    void queueControl(std::size_t slot,RenderPlan,std::int64_t start,LaunchBoundary,std::uint64_t token,
        std::optional<LaunchAlignment>,LaunchInvalidation,std::uint64_t earliestOutputFrame=0);
    void stopControl(std::size_t slot,StopMode);
    SecondaryStatus controlStatus(std::size_t slot) const;
    std::optional<LyricCue> controlLyric(std::size_t slot) const;
    // Call on the producer thread, which also owns plan retirement.
    std::optional<LyricCue> latestLyric() const;
    std::optional<ReferencedPrimary> referencedPrimary() const;
    music::MusicalPosition musicalPosition() const noexcept;
    void collectRetired();
    void start(std::int64_t frame = 0,bool withPickup=false) noexcept;
    // Serialize with render, as AudioPlayer does under the device callback lock.
    void setWaveAuditionVisibility(std::uint32_t mask);
    void stop(bool panic = false) noexcept;
    void stopAt(StopMode,bool stopFollowers=false) noexcept;
    void stopLaunch(std::uint64_t token) noexcept;
    void setMidiSink(MidiSink* sink) noexcept {sink_=sink;}
    // Set before offline rendering. Live playback uses the default.
    void enableScriptCalls(bool enabled) noexcept {scriptCallsEnabled_=enabled;}
    void enableOfflineWaveReads() noexcept {offlineWaveReads_=true;}
    void takeScriptCalls(ScriptCalls&,std::size_t renderer=0);
    // Offline, on the render thread. Limit a block so any Script call is
    // observed before rendering the following sample.
    int scriptBlockSize(int maximum,bool followsTempo=false) const noexcept;
    void discardScriptCalls() noexcept;
    std::uint64_t scriptDrops() const noexcept {return scriptDrops_.load(std::memory_order_relaxed);}
    void panicLive() noexcept {livePanic_.store(true,std::memory_order_release);}
    void chaseMidi() noexcept {midiChase_.store(true,std::memory_order_release);}
    void monitorAt(music::Tick tick) noexcept {requestedMonitorTick_.store(tick,std::memory_order_release);}
    void render(float* left, float* right, int count,std::span<const LiveMidi> input = {},
                LaunchBoundaries* observe=nullptr,const LaunchBoundaries* follow=nullptr,RenderTiming timing={}) noexcept;
    bool playing() const noexcept { return playing_.load(std::memory_order_relaxed); }
    // Read under the device callback lock.
    FileOutputLayout currentFileOutput() const {
        return audioPathOwner_&&audioPathOwner_->audioPath?audioPathOwner_->audioPath->fileOutput:FileOutputLayout{};
    }
    bool clockRunning() const noexcept { return clockRunning_.load(std::memory_order_relaxed); }
    std::int64_t position() const noexcept { return publishedFrame_.load(std::memory_order_relaxed); }
    music::Tick tick() const noexcept {return publishedTick_.load(std::memory_order_relaxed);}
    TransportPosition transportPosition() const noexcept;
    double sampleRate() const noexcept { return publishedRate_.load(std::memory_order_relaxed); }
    double currentTempo() const noexcept {return publishedTempo_.load(std::memory_order_relaxed);}
    double unmodifiedTempo() const noexcept {return publishedUnmodifiedTempo_.load(std::memory_order_relaxed);}
    double lastPrimaryTempo() const noexcept {return lastPrimaryTempo_.load(std::memory_order_relaxed);}
    bool controlSecondary() const noexcept {return publishedControl_.load(std::memory_order_relaxed);}
    bool countingIn() const noexcept {return publishedCountIn_.load(std::memory_order_relaxed);}
    std::uint64_t completedLoops() const noexcept {return publishedLoops_.load(std::memory_order_relaxed);}
    std::uint64_t generation() const noexcept {return adopted_.load(std::memory_order_acquire);}
    std::uint64_t sampleFrames() const noexcept{return sampleFrames_.load(std::memory_order_relaxed);}
    std::uint64_t controlSampleFrames() const noexcept{return controlSampleFrames_.load(std::memory_order_relaxed);}
    std::uint64_t dlsFrames() const noexcept{return dlsFrames_.load(std::memory_order_relaxed);}
    std::uint64_t waveFrames() const noexcept{return waveFrames_.load(std::memory_order_relaxed);}
    std::uint64_t waveStreamMisses() const noexcept{return waveStreamMisses_.load(std::memory_order_relaxed);}
    std::uint64_t monitorDrops() const noexcept{return monitorDrops_.load(std::memory_order_relaxed);}
    unsigned activeVoices() const noexcept {return publishedVoices_.load(std::memory_order_relaxed);}
    std::size_t loadedPcmBytes() const noexcept {return publishedPcmBytes_.load(std::memory_order_relaxed);}
    unsigned triggeredSegments() const noexcept {return publishedChildren_.load(std::memory_order_relaxed);}
    std::uint64_t triggerDrops() const noexcept {return triggerDrops_.load(std::memory_order_relaxed);}
    std::uint64_t routingDrops() const noexcept {return routingDrops_.load(std::memory_order_relaxed);}
private:
    struct Launch {
        std::int64_t start;LaunchBoundary boundary;std::uint64_t token;bool followPrimary;
        std::optional<LaunchAlignment> alignment;
        std::optional<LaunchInvalidation> invalidation;
        std::uint64_t earliestOutputFrame=0;
        bool transitionPickups=false;
        std::optional<ScriptLaunchPosition> scriptPosition={};
        bool retainMarkerAfterSourceStop=false;
        bool preferSourceMarker=false;
    };
    struct AlignedLaunch {
        std::uint64_t instance,meterEpoch;
        std::uint32_t generation;
        std::int64_t previous,meterFrame,due,start;
    };
    struct WireNote {std::uint64_t pass=0;std::uint32_t pchannel=0;std::uint8_t pitch=0;std::size_t slot=0;};
    struct PendingReference {
        const detail::Trigger* trigger;
        std::size_t parent;
        const RenderPlan* source=nullptr;
        const music::MeterMap* map=nullptr;
        std::uint64_t epoch=0;
        std::int64_t previous=-1,due=0;
        std::optional<music::Tick> requestTick={};
        music::Tick startTick=0;
    };
    struct PrimaryReference {
        const detail::Trigger* trigger;
        std::uint64_t epoch=0;
    };
    struct Publication {
        RenderPlan plan;std::uint32_t generation;bool preserve;std::optional<Launch> launch;std::optional<RenderPlan> bridge;
        std::optional<RenderPlan> loopPlan;
        std::shared_ptr<std::atomic_bool> loopPlanUsed;
        std::size_t pcmBytes=0,controlSlot=SIZE_MAX;
        mutable std::vector<WireNote> wireNotes={};
        mutable std::vector<std::size_t> activeWireNotes={};
        mutable std::vector<PendingReference> pendingReferences={};
        mutable std::size_t pendingReferenceCount=0;
        mutable std::vector<PrimaryReference> primaryReferenceSlots={};
        mutable std::vector<PrimaryReference*> primaryReferences={};
        mutable std::vector<detail::AudioPathMixer> audioPaths={};
        mutable std::atomic<unsigned> pendingScripts{0};
        mutable std::atomic<unsigned> continuations{0};
        std::shared_ptr<PrimaryQueueStatus> primaryCue;
        mutable std::atomic<bool> inPrimaryQueue{false},inBlockTrace{false};
        Publication(RenderPlan plan,std::uint32_t generation,bool preserve,
            std::optional<Launch> launch={},std::optional<RenderPlan> bridge={})
            :plan(std::move(plan)),generation(generation),preserve(preserve),launch(launch),bridge(std::move(bridge)){}
    };
    std::vector<std::unique_ptr<Publication>> owned_;
    std::atomic<const Publication*> pending_{nullptr};
    const Publication* current_=nullptr;
    const Publication* queued_=nullptr;
    std::uint64_t queuedOutputDeadline_=0;
    bool queuedForMarker_=false;
    struct TransitionPickup {
        const RenderPlan* source=nullptr;
        std::int64_t previous=-1,due=-1;
        std::size_t event=SIZE_MAX;
        std::size_t wireCount=0;
        unsigned midiLayer=0;
        detail::SynthState synth;
    } transitionPickup_;
    std::array<const Publication*,primaryQueueCapacity> primaryQueue_{};
    std::atomic<std::size_t> primaryQueueRead_{0},primaryQueueWrite_{0};
    std::size_t primaryQueueVisible_=0;
    std::uint64_t primaryQueueDiscardBefore_=0;
    std::optional<AlignedLaunch> alignedLaunch_;
    std::int64_t launchStart_=0;
    bool bridgePlaying_=false,fromBridge_=false,fromLoopPlan_=false;
    const RenderPlan* plan_ = nullptr;
    const RenderPlan* audioPathOwner_=nullptr;
    std::int64_t originFrame_=0;
    std::uint32_t serial_ = 0,seen_=0;
    std::atomic<std::uint64_t> adopted_{0};
    std::atomic<std::uint64_t> retained_{0},launchResult_{0};
    std::atomic<std::uint64_t> launchResultVersion_{0};
    std::atomic<music::Tick> launchSourceTick_{-1};
    std::atomic<std::uint32_t> receivedPublication_{0};
    static constexpr std::size_t authoredChildCapacity=8;
    static constexpr std::size_t childCapacity=authoredChildCapacity+secondarySlotCapacity;
    std::array<const Publication*,primaryQueueCapacity+childCapacity+2> blockTrace_{};
    std::size_t blockTraceCount_=0;
    detail::SynthState state_;
    detail::SynthState live_;
    detail::SynthState monitorDefaults_;
    struct TriggerState {
        const RenderPlan* plan=nullptr;
        const Publication* publication=nullptr;
        const AudioPathPlan* audioPath=nullptr;
        std::size_t parent=SIZE_MAX,event=0,trigger=0,lyric=0;
        std::size_t retainedPath=SIZE_MAX;
        std::int64_t frame=0;
        std::int64_t curveCutBefore=0;
        std::uint64_t loops=0;
        std::uint64_t scriptInstance=0;
        detail::ScriptCursor scriptCursor{};
        std::uint64_t meterEpoch=0;
        bool loopEligible=false,previousPrimary=false,controls=false,followsTempo=false,midiChase=false,physicalOrigin=false;
        detail::PlaybackClock clock;
        detail::SynthState synth;
    };
    static unsigned childMidiLayer(std::size_t slot) noexcept {return static_cast<unsigned>(slot+1);}
    static unsigned styleMidiLayer(std::size_t slot) noexcept {return childMidiLayer(childCapacity+slot);}
    std::array<TriggerState,childCapacity> children_{};
    std::array<std::size_t,childCapacity> childOrder_{};
    std::size_t childCount_=0,nextTrigger_=0;
    struct Click {
        int remaining=0;
        double phase=0,step=0;
        float gain=0;
        bool countIn=false;
    };
    struct ControlSlot {
        std::atomic<const Publication*> pending{nullptr};
        const Publication* queued=nullptr;
        std::optional<AlignedLaunch> alignment;
        std::atomic<unsigned> stopRequest{0};
        StopMode stopMode=StopMode::immediate;
        std::int64_t previousFrame=-1;
        Click click;
        std::uint64_t countInStart=0,countInEnd=0,countInBeat=1;
        unsigned countInBeats=4;
        std::size_t beat=0;
        std::int64_t clickFrame=-1;
        std::atomic<std::uint64_t> launch{0},lyric{0};
        std::atomic<music::Tick> position{0};
        std::atomic<bool> active{false},countingIn{false};
    };
    std::array<ControlSlot,secondarySlotCapacity> controls_{};
    unsigned controlMask_=0;
    std::size_t primaryReferenceHead_=0,primaryReferenceCount_=0;
    std::uint64_t primaryReferenceEpoch_=1;
    std::uint64_t meterEpoch_=0;
    struct ContinuedWave {
        const Publication* publication;
        const RenderPlan* plan;
        const WaveClip* clip;
        std::uint64_t instance;
        std::size_t path;
        std::uint32_t pchannel;
        detail::PlaybackClock clock;
        std::int64_t frame;
        double phase,step;
        float gain,left,right;
        std::size_t page;
    };
    struct ContinuedPath {const Publication* publication=nullptr;detail::AudioPathMixer* mixer=nullptr;std::size_t voices=0;};
    std::array<ContinuedWave,64> continuedWaves_{};
    std::array<ContinuedPath,128> continuedPaths_{};
    std::size_t continuedWaveCount_=0,continuedPathCount_=0;
    struct ContinuedScore {
        const Publication* publication=nullptr;
        const RenderPlan* plan=nullptr;
        detail::SynthState synth;
        detail::PlaybackClock clock;
        std::int64_t frame=0,cut=0,curveEnd=0,limit=0;
        std::size_t event=0,path=SIZE_MAX;
        unsigned midiLayer=0;
        std::array<std::pair<std::size_t,WireNote>,256> notes;
        std::size_t noteCount=0;
    };
    std::array<ContinuedScore,4> continuedScores_{};
    std::size_t activeWireCount_=0;
    unsigned rootMidiLayer_=0;
    bool invalidateSecondaries_=false;
    std::int64_t curveCutBefore_=0;
    struct StyleState {
        const detail::StyleTrack* track=nullptr;
        const detail::StyleBinding* binding=nullptr;
        const detail::CommandPoint* lastControl=nullptr;
        const detail::CommandPoint* lastPrimary=nullptr;
        const detail::CommandPoint* lastLocal=nullptr;
        const RenderPlan* phrase=nullptr;
        const RenderPlan* bands=nullptr;
        const StylePatternVariations* variationPlan=nullptr;
        const music::ChordKey* variationKey=nullptr;
        const music::Harmony* variationChord=nullptr;
        std::span<const music::ChannelVariation> variations;
        struct Choice {
            music::VariationHistory history;
            std::uint32_t mask=0;
            music::VariationMode mode=music::VariationMode::sequential;
            std::uint64_t generation=0;
        };
        struct VariationStorage {
            std::array<Choice,styleVariationSlots> choices;
            std::array<music::ChannelVariation,styleVariationSlots> channelChoices;
        };
        std::unique_ptr<VariationStorage> variationStorage=std::make_unique<VariationStorage>();
        std::mt19937 variationRandom;
        std::uint32_t randomPartState=1;
        std::optional<std::uint32_t> loopRandomStart,loopRandomTail;
        std::uint64_t variationGeneration=0;
        bool variationSeeded=false;
        bool followsVariationFunctions=false;
        std::size_t owner=SIZE_MAX,event=0,lastPattern=SIZE_MAX;
        std::size_t bandEvent=0;
        std::int64_t nextFrame=0,nextEventFrame=0,curveCutBefore=0,midiEnd=-1;
        const Publication* retired=nullptr;
        const RenderPlan* retiredOwner=nullptr;
        detail::PlaybackClock retiredClock;
        std::int64_t retiredFrame=0,retiredCurveEnd=0;
        std::size_t retainedPath=SIZE_MAX;
        music::Tick nextTick=0,phraseOrigin=0;
        std::uint32_t random=1;
        std::bitset<stylePatternCapacity> used;
        detail::SynthState synth;
        std::size_t select(std::uint16_t,unsigned,unsigned) noexcept;
        void chooseVariations(const detail::StylePattern&,const music::ChordKey*,const music::Harmony*) noexcept;
        void updateVariationFunctions(const music::ChordKey*,const music::Harmony*) noexcept;
        void publishChannelVariations() noexcept;
        bool includes(const Event&) const noexcept;
    };
    std::array<StyleState,16> styles_{};
    std::atomic<unsigned> publishedChildren_{0};
    std::atomic<std::uint64_t> triggerDrops_{0};
    std::atomic<std::uint64_t> routingDrops_{0};
    std::array<std::uint32_t,128> liveChannels_{};
    struct LiveKey {bool active=false;std::uint32_t channel=0;std::uint8_t pitch=0;std::size_t id=0;};
    std::array<LiveKey,256> liveKeys_{};
    std::atomic<music::Tick> requestedMonitorTick_{0};
    music::Tick monitorTick_=INT64_MIN;
    std::int64_t monitorFrame_=0;
    std::atomic<std::uint64_t> monitorDrops_{0};
    std::size_t liveId_=0;
    std::atomic<bool> livePanic_{false};
    std::atomic<bool> midiChase_{false};
    MidiSink* sink_=nullptr;
    PerformanceMidiSink* performanceMidi_=nullptr;
    InstrumentRack* instruments_=nullptr;
    OutputStatus* outputStatus_=nullptr;
    std::uint64_t performanceMidiBase_=0;
    unsigned performanceMidiSource_=0;
    PerformanceMidiClock performanceMidiClock_{};
    PerformanceMidiClock countInMidiClock_{};
    int outputOffset_=0;
    bool chaseNeeded_=false;
    std::uint64_t wirePass_=0;
    std::int64_t frame_ = 0;
    detail::PlaybackClock clock_;
    std::size_t event_ = 0,marker_=0,lyric_=0;
    struct Pulses {bool grid=false,beat=false,measure=false;};
    struct PulseCursor {
        const RenderPlan* source=nullptr;
        std::int64_t frame=-1,gridFrame=-1;
        std::uint64_t epoch=0;
        std::size_t beat=0;
        music::Tick gridTick=0;
    } pulse_;
    struct MeterClock {const RenderPlan* plan;std::int64_t frame;std::uint64_t epoch;};
    std::uint32_t activeLyric_=0;
    struct PendingScriptCall {
        const Publication* owner;
        const ScriptCue* cue;
        std::uint64_t instance,loop,outputFrame;
        bool primary;
    };
    std::array<PendingScriptCall,512> scriptCalls_{};
    std::atomic<std::uint64_t> scriptRead_{0},scriptWrite_{0},publishedScriptWrite_{0},scriptDiscardBefore_{0},scriptDrops_{0};
    std::array<std::atomic<std::uint64_t>,childCapacity+1> activeScriptInstances_{};
    std::array<std::uint64_t,childCapacity+1> lastScriptInstances_{};
    std::atomic<std::uint64_t> scriptStateVersion_{0};
    detail::ScriptCursor scriptCursor_{};
    bool scriptCallsEnabled_=true;
    std::uint64_t scriptInstance_=0,scriptSerial_=0,scriptOutputFrames_=0;
    void dispatchScripts(const Publication&,const RenderPlan&,detail::ScriptCursor&,std::int64_t frame,std::int64_t end,
        std::uint64_t instance,std::uint64_t loops,std::uint64_t outputFrame,bool primary) noexcept;
    void publishScriptInstances() noexcept;
    std::atomic<std::uint64_t> publishedPrimary_{0},publishedLyric_{0};
    bool running_ = false,loopEligible_ = false;
    std::uint64_t loops_ = 0;
    std::int64_t boundary_ = INT64_MAX,stopAfterFrame_=-1,countIn_ = 0,countBeat_ = 1,countElapsed_ = 0;
    std::int64_t pickupFrame_=0;
    std::size_t pickupEvent_=SIZE_MAX;
    StopMode boundaryMode_ = StopMode::immediate;
    bool stopFollowers_=false;
    unsigned countBeatsPerBar_ = 4;
    Click click_;
    std::atomic<std::int64_t> requestedStart_{-1}, publishedFrame_{0};
    std::atomic<unsigned> stopRequest_{0};
    std::array<std::atomic<std::uint64_t>,2> stopLaunchRequests_{};
    std::atomic<bool> playing_{false},clockRunning_{false},publishedCountIn_{false};
    std::atomic<music::Tick> publishedTick_{0};
    std::atomic<std::uint64_t> publishedPosition_{(1u<<20)|(1u<<12)};
    std::atomic<double> publishedRate_{48000};
    std::atomic<double> publishedTempo_{120};
    std::atomic<double> publishedUnmodifiedTempo_{120};
    std::atomic<double> lastPrimaryTempo_{music::Tempo{}.bpm};
    std::atomic<bool> publishedControl_{false};
    std::atomic<std::uint64_t> publishedLoops_{0};
    std::atomic<unsigned> publishedVoices_{0};
    std::atomic<std::size_t> publishedPcmBytes_{0};
    std::atomic<std::uint64_t> sampleFrames_{0},controlSampleFrames_{0};
    std::atomic<std::uint64_t> dlsFrames_{0},waveFrames_{0};
    std::atomic<std::uint64_t> waveStreamMisses_{0};
    std::uint64_t transportRun_=0,elapsedFrames_=0;
    double elapsedBase_=0,elapsedRate_=48000,cancelledCountInRemaining_=0;
    struct WaveAuditionChange {double elapsed;std::uint32_t mask;};
    std::vector<WaveAuditionChange> waveAuditionChanges_;
    std::uint64_t waveAuditionInstance_=0;
    ReplacedPrimaryPosition replacedPrimaryPosition_;
    bool transportStarted_=false,transportEnded_=false;
    struct {
        std::atomic<std::uint64_t> version{0},run{0},loops{0};
        std::atomic<music::Tick> tick{0},replacedTick{-1};
        std::atomic<double> elapsed{0},offset{0},cancelledCountInRemaining{0};
        std::atomic<double> replacedElapsed{0},replacedOffset{0};
        std::atomic<TransportPhase> phase{TransportPhase::idle};
    } publishedTransport_;
    bool offlineWaveReads_=false;
    void beginTransport() noexcept;
    void transportRate(double) noexcept;
    void publishTransport(TransportPhase,music::Tick) noexcept;
    void allOff(bool panic,bool keepTriggers=false,bool keepMidi=false,bool drainAudioPaths=false) noexcept;
    void seek(std::int64_t,bool keepTriggers=false,const RenderPlan* loopSource=nullptr,bool keepPaths=false,
              std::optional<std::int64_t> physicalFrame={},std::uint64_t patternLoop=0) noexcept;
    void scheduleBoundary(StopMode) noexcept;
    static void startClick(Click&,const RenderPlan&,bool accent,bool countIn=false) noexcept;
    void mixClick(Click&,const RenderPlan&,detail::AudioPathMixer*,float& left,float& right) noexcept;
    void mixControlClicks(float& left,float& right) noexcept;
    void startCountIn() noexcept;
    void prepareCountInBeat(music::Tick tick) noexcept;
    void alignTransport(LaunchBoundaries*) noexcept;
    std::int64_t primaryEndFrame() const noexcept;
    void stopTransport(LaunchBoundaries*,bool panic=false,bool keepTriggers=false) noexcept;
    void wire(const Event&,bool sampledNote=false) noexcept;
    void sendMidi(music::MidiMessage,bool initialization=false,std::size_t note=SIZE_MAX,bool capture=true,
                  bool sampledNote=false) noexcept;
    void sendPerformanceMidi(unsigned layer,music::MidiMessage,bool initialization,std::size_t note,
                             bool sampledNote) noexcept;
    void rememberWire(std::size_t,music::MidiMessage) noexcept;
    void forgetWire(std::size_t) noexcept;
    void resetMidi() noexcept;
    void observePerformanceMidi(bool counting,double bpm,double sharedTempo,const TriggerState*) noexcept;
    void resetNestedMidi(unsigned layer) noexcept;
    void chaseNestedMidi(unsigned layer,const RenderPlan&,const detail::SynthState&,std::int64_t frame,std::int64_t wallFrame) noexcept;
    bool emitInstrumentControl(unsigned layer,const Event&,const RenderPlan&) noexcept;
    void chaseNoteExpression(unsigned layer,const RenderPlan&,std::size_t note,std::int64_t frame,std::int64_t wallFrame) noexcept;
    void chaseInstrumentAutomation(const RenderPlan&,std::int64_t frame) noexcept;
    void captureNestedEvent(unsigned layer,const Event&,const RenderPlan&,const detail::SynthState&,
                            bool sampledNote=false) noexcept;
    void preparePublication(Publication&);
    static detail::AudioPathMixer* pathMixer(const Publication&,const AudioPathPlan*) noexcept;
    void resetAudioPaths() noexcept;
    std::optional<Event> routeEvent(const Event&,const RenderPlan&,detail::SynthState&,const PerformanceParameters&,std::int64_t scoreFrame,
        const RenderPlan* styleOwner=nullptr,std::int64_t ownerFrame=0,std::size_t slot=SIZE_MAX) noexcept;
    bool matchesWaveVariation(const WaveClip&,const RenderPlan&,std::int64_t frame,std::size_t slot) const noexcept;
    void chaseWaves(const RenderPlan&,detail::SynthState&,detail::PlaybackClock&,std::int64_t frame,
        const PerformanceParameters&,std::size_t slot=SIZE_MAX) noexcept;
    void continueWaves(const Publication&,const RenderPlan&,const detail::SynthState&,const detail::PlaybackClock&,std::int64_t,
        const AudioPathPlan*,std::uint64_t instance,bool loop,bool preserve=false) noexcept;
    void continueChildWaves(const TriggerState&,bool loop) noexcept;
    bool continueScore() noexcept;
    void advanceContinuedScore(ContinuedScore&,double sharedTempo) noexcept;
    void releaseContinuedScore(ContinuedScore&,bool stop) noexcept;
    bool continuationHolds(std::uint32_t,std::optional<std::uint8_t> pitch={}) const noexcept;
    bool rootHolds(std::uint32_t,std::optional<std::uint8_t> pitch={}) const noexcept;
    std::size_t holdContinuedPath(const Publication&,detail::AudioPathMixer*) noexcept;
    void dropContinuedPathVoice(std::size_t index,bool stop) noexcept;
    void releaseContinuedPath(std::size_t,bool reset) noexcept;
    void releaseContinuedWave(std::size_t,bool stop=false) noexcept;
    void stopContinuations(std::optional<std::uint64_t> token={},bool keepControls=false) noexcept;
    void invalidateContinuations() noexcept;
    bool waveContinues(const RenderPlan&,const WaveClip&,std::uint64_t instance) const noexcept;
    bool mixContinuedWaves(detail::Stereo&,double sharedTempo,std::uint64_t& streamMisses,
                           FileOutputBlock*,std::size_t outputFrame) noexcept;
    void chaseWire(bool capture=true) noexcept;
    bool permitOutputNote(music::MidiMessage) noexcept;
    void applyOutputMutes(std::span<const std::uint32_t>) noexcept;
    void liveMessage(music::MidiMessage) noexcept;
    void clearLive() noexcept;
    void chaseMonitor(std::int64_t,std::uint64_t patternLoop=0) noexcept;
    void syncLiveChannels() noexcept;
    void mirrorLive(const Event&) noexcept;
    void publish(std::unique_ptr<Publication>);
    Publication* retainPublication(std::unique_ptr<Publication>);
    std::unique_ptr<Publication> prepareLaunch(RenderPlan,std::int64_t,LaunchBoundary,std::uint64_t,bool,
                                              std::optional<RenderPlan>,std::optional<LaunchAlignment>,std::optional<LaunchInvalidation>,
                                              std::uint64_t earliestOutputFrame=0,bool transitionPickups=false,
                                              std::optional<ScriptLaunchPosition> scriptPosition={},bool retainMarkerAfterSourceStop=false,
                                              bool preferSourceMarker=false);
    void acknowledge() noexcept;
    void launchResult(std::uint64_t,LaunchPhase,std::optional<music::Tick> sourceTick={}) noexcept;
    void cancelLaunch() noexcept;
    std::optional<std::uint64_t> nextPlayMarkerDelay() const noexcept;
    void clearTransitionPickup() noexcept;
    void advanceTransitionPickup(const TriggerState*,double sharedTempo,std::uint64_t outputFrame) noexcept;
    void dispatchTransitionPickup(const Event&) noexcept;
    void beginLaunch(bool fromQueue,std::optional<std::int64_t> alignedStart={}) noexcept;
    void activateLaunch(const Publication&,bool fresh,std::optional<std::int64_t> alignedStart) noexcept;
    const Publication* nextPrimaryCue() const noexcept;
    void consumePrimaryCue() noexcept;
    void discardPrimaryQueue(std::uint64_t beforeGeneration=UINT64_MAX) noexcept;
    void setLaunchPhase(const Publication&,LaunchPhase,std::optional<music::Tick> sourceTick={}) noexcept;
    bool advanceAlignedLaunch(TransportClock) noexcept;
    static std::optional<std::int64_t> resolveAlignedLaunch(const Publication&,std::optional<AlignedLaunch>&,TransportClock) noexcept;
    void adoptControls() noexcept;
    void clearControl(std::size_t) noexcept;
    bool updateControls(std::uint64_t,TransportEdges,TransportClock) noexcept;
    void publishControls() noexcept;
    void replacePrimary(const detail::Trigger&) noexcept;
    void invalidateScore() noexcept;
    void invalidateFollowerScores() noexcept;
    void resetCurves(const RenderPlan&,detail::SynthState&,std::int64_t frame,std::int64_t previousCut,
                     std::optional<unsigned> midiLayer={}) noexcept;
    const RenderPlan* findPublishedRoot(std::uint64_t stamp) const;
    bool willLoop() const noexcept;
    void clearTriggers(bool keepControls=false) noexcept;
    void clearDescendants(std::size_t parent) noexcept;
    void compactTriggers(bool stop=false) noexcept;
    void retainChildren() noexcept;
    void tracePublication(const Publication&) noexcept;
    void restoreTriggers(const RenderPlan&,std::int64_t begin,std::int64_t frame,std::size_t parent,bool includeClock=true) noexcept;
    void startTrigger(const detail::Trigger&,std::int64_t elapsed,std::size_t parent,
        std::optional<music::Tick> scoreElapsed={},const Publication* control=nullptr,
        std::optional<music::Tick> entry={}) noexcept;
    void dispatchTriggers(const RenderPlan&,std::int64_t frame,std::size_t& next,detail::PlaybackClock&,std::size_t parent,const detail::Trigger*& primary) noexcept;
    void queueReference(const detail::Trigger&,std::size_t parent,std::optional<music::Tick> request={}) noexcept;
    void queuePrimaryReference(const detail::Trigger&) noexcept;
    const detail::Trigger* takePrimaryReference() noexcept;
    void clearPrimaryReferences() noexcept;
    void clearReferences(std::size_t owner,bool keepEnd=false) noexcept;
    const detail::Trigger* dispatchEndReferences() noexcept;
    void dispatchPendingReferences(const PerformanceParameters&,const detail::Trigger*& primary,bool controlsOnly=false) noexcept;
    void dispatchPendingReferences(const Publication&,const PerformanceParameters&,const detail::Trigger*& primary) noexcept;
    bool alignTrigger(std::size_t slot) noexcept;
    const TriggerState* activeControl() const noexcept;
    MeterClock meterSource(const TriggerState*) const noexcept;
    TransportClock transportClock(const TriggerState*,double bpm=0) const noexcept;
    Pulses transportPulses(const TriggerState*,bool grids) noexcept;
    bool dispatchReferences(const PerformanceParameters&,const detail::Trigger* primary=nullptr,bool controlsOnly=false) noexcept;
    void clearStyles(std::size_t owner,bool loop=false) noexcept;
    void retainPrimaryStyles() noexcept;
    void releaseRetiredStyle(std::size_t slot,bool stop) noexcept;
    void advanceRetiredStyle(std::size_t slot,double sharedTempo) noexcept;
    void renderStyles(const RenderPlan&,std::int64_t frame,std::size_t owner,const PerformanceParameters&) noexcept;
    void applyStyleBands(StyleState&,const RenderPlan&,const PerformanceParameters&,std::int64_t frame,
        unsigned midiLayer,bool capture) noexcept;
};
}
