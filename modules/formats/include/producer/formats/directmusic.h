#pragma once

#include <producer/formats/riff.h>
#include <producer/formats/dls_conditions.h>
#include <producer/music/time.h>
#include <producer/music/curve.h>
#include <producer/music/midi.h>
#include <producer/music/envelope.h>
#include <producer/formats/band.h>
#include <producer/formats/sequence_articulation.h>
#include <producer/formats/sequence_note_expression.h>
#include <producer/formats/chord.h>
#include <producer/formats/chord_map.h>
#include <producer/formats/signpost.h>
#include <producer/formats/command.h>
#include <producer/formats/cues.h>
#include <producer/formats/mute.h>
#include <producer/formats/param_control.h>
#include <producer/formats/segment_trigger.h>
#include <producer/formats/script_track.h>
#include <array>
#include <optional>

namespace producer::formats::directmusic {
enum class Kind { project, segment, style, band, dls, wave, chordMap, audioPath, script, container, toolGraph, unknown };
Kind kind(const Chunk&);
std::string kindName(Kind);
std::string documentName(const Chunk&);
void setDocumentName(Chunk&, const std::string&);
std::string documentInfo(const Chunk&,const std::string& field);
void setDocumentInfo(Chunk&,const std::string& field,const std::string& text);
using DocumentVersion = std::array<std::uint16_t,4>;
std::optional<DocumentVersion> documentVersion(const Chunk&);
void setDocumentVersion(Chunk&,const DocumentVersion&);
Guid newGuid();

struct TrackInfo { std::size_t index; std::uint32_t classId, groups, position; std::string name; };
struct NoteRef { music::Note note; std::size_t track, index; };
struct CurveRef { music::Curve curve; std::size_t track, index; bool supported = true; };
struct TempoRef { music::Tempo tempo; std::size_t track,index; };
struct MeterRef { music::Meter meter; std::size_t track,index; };
inline constexpr std::uint32_t tempoTrackClass=0xd2ac2885;
inline constexpr std::uint32_t meterTrackClass=0xd2ac2888;
inline constexpr std::uint32_t sequenceTrackClass=0xd2ac2886;
struct SegmentView {
    music::Tick length = 0, start = 0, loopStart = 0, loopEnd = 0;
    std::optional<std::uint64_t> referenceLength;
    std::uint64_t referenceStart=0,referenceLoopStart=0,referenceLoopEnd=0;
    bool clockLoop=false;
    bool reversedClockLoop() const noexcept {
        return clockLoop&&referenceLoopEnd!=0&&referenceLoopStart>=referenceLoopEnd;
    }
    std::optional<std::uint64_t> playbackReferenceLength() const noexcept {
        if(referenceLength)return referenceLength;
        if(clockLoop&&referenceLoopEnd&&!reversedClockLoop())return referenceLoopEnd;
        return {};
    }
    music::Tick playbackMusicStart() const noexcept {
        // A Clocktime Segment can store a Start in the unplayed tail of its last bar.
        if(referenceLength.value_or(0) && start >= length)return 0;
        return start>length?length:start;
    }
    std::uint32_t repeats = 0;
    std::uint32_t resolution = 0;
    std::vector<TrackInfo> tracks;
    std::vector<NoteRef> notes;
    std::vector<SequenceNoteExpression> noteExpressions;
    std::vector<CurveRef> curves;
    std::vector<TempoRef> tempoEvents;
    std::optional<std::size_t> primaryTempoTrack;
    std::optional<std::size_t> primaryMeterTrack;
    unsigned propertyMeterGroup = 1;
    bool extendPrimaryTimeSignature = false;
    const TempoRef* primaryTempoAt(music::Tick) const noexcept;
    std::vector<MeterRef> meterEvents;
    std::vector<music::Tempo> tempos;
    std::vector<music::Meter> meters;
    std::vector<music::TimedMidi> midi;
    std::vector<SequenceArticulationTrack> articulations;
    std::vector<BandEvent> bands;
    std::vector<ChordTrack> chords;
    std::vector<SignpostTrack> signposts;
    std::vector<CommandTrack> commands;
    std::vector<MarkerTrack> markers;
    std::vector<LyricTrack> lyrics;
    std::vector<MuteTrack> mutes;
    std::vector<ParamTrack> parameters;
    std::vector<SegmentTriggerTrack> triggers;
    std::vector<ScriptTrack> scripts;
};
enum class TrackType { tempo, meter, sequence, bands, chords, signposts, commands, styles, chordMaps, markers, lyrics, mutes, parameters, segmentRefs, scripts, patterns };
music::MeterMap trackMeter(const SegmentView&,std::size_t track);
music::MeterMap segmentPropertyMeter(const SegmentView&);
music::Tick segmentStartLimit(const SegmentView&,const music::MeterMap&);
struct SegmentSettings { music::Tick length = 49152,start = 0,loopStart = 0,loopEnd = 0; std::uint32_t repeats = 0; };
struct SegmentLoopSettings {
    music::Tick start=0,end=0;
    std::uint64_t clockStart=0,clockEnd=0;
    std::uint32_t repeats=0;
    bool clock=false;
};
SegmentLoopSettings segmentLoop(const SegmentView&) noexcept;
void setSegmentLoop(Chunk&,const SegmentLoopSettings&);
void setSegmentSettings(Chunk&,const SegmentSettings&);
void setSegmentStart(Chunk&,music::Tick);
void setSegmentPropertyMeterGroup(Chunk&,unsigned group);
void setExtendPrimaryTimeSignature(Chunk&,bool);
void setSegmentTiming(Chunk&,std::uint32_t timing);
void setSegmentInvalidation(Chunk&,SegmentInvalidation);
void setSegmentInfo(Chunk&,const std::string& field,const std::string& text);
std::string segmentInfo(const Chunk&,const std::string& field);
using SegmentVersion = DocumentVersion;
SegmentVersion segmentVersion(const Chunk&);
void setSegmentVersion(Chunk&,const SegmentVersion&);
void setSegmentGuid(Chunk&,const Guid&);
std::size_t addTrack(Chunk&,TrackType,std::uint32_t groups = 1);
void setTrackGroups(Chunk&,std::size_t,std::uint32_t);
inline constexpr std::uint32_t trackControlEnabled=0x08,trackPlayEnabled=0x10,trackNotificationEnabled=0x20,trackClockTime=0x40;
std::uint32_t trackFlags(const Chunk&,std::size_t track);
void setTrackFlag(Chunk&,std::size_t track,std::uint32_t flag,bool enabled);
inline constexpr std::uint32_t trackAuditionOnly=0x01;
std::uint32_t trackProducerFlags(const Chunk&,std::size_t track);
void setTrackDesignOnly(Chunk&,std::size_t track,bool enabled);
Chunk runtimeSegment(const Chunk&);
std::size_t setTempoEvent(Chunk&,std::size_t track,std::optional<std::size_t> index,music::Tempo);
void deleteTempoEvent(Chunk&,std::size_t track,std::size_t index);
void setMeterEvent(Chunk&,std::size_t track,std::optional<std::size_t> index,music::Meter);
void exchangeTimingEvents(Chunk&,std::size_t track,std::size_t first,std::size_t second);
struct TimedTrackPlacement {std::size_t index; music::Tick offset;};
std::vector<std::size_t> placeTimedTrackEvents(Chunk&,std::size_t track,std::span<const TimedTrackPlacement>,bool copy);
void changeMeterAtMeasure(Chunk&,std::size_t track,std::optional<std::size_t> index,music::Meter);
void normalizeTimeSignatureRecords(Chunk&);
void deleteMeterEvent(Chunk&,std::size_t track,std::size_t index);
struct NoteChange {std::size_t index; music::Note note; std::optional<music::Tick> belongsTo;};
std::vector<std::size_t> changeNotes(Chunk&,std::size_t track,const std::vector<NoteChange>&);
std::size_t insertCurve(Chunk&,std::size_t track,const music::Curve&);
std::size_t changeCurve(Chunk&,std::size_t track,std::size_t index,const music::Curve&);
struct CurveChange { std::size_t index; music::Curve curve; };
std::vector<std::size_t> changeCurves(Chunk&,std::size_t track,const std::vector<CurveChange>&);
std::vector<CurveRef> inspectSequenceCurves(const Chunk&,std::size_t track);
struct SequenceSelection {std::vector<std::size_t> notes,curves;};
void deleteSequenceSelection(Chunk&,std::size_t track,const SequenceSelection&);
void deleteSequenceRange(Chunk&,std::size_t track,music::Tick begin,music::Tick end,std::optional<std::uint32_t> channel={});
struct SequenceClipboard {Bytes payload; music::Tick anchor = 0,span = 0;bool range=false;};
SequenceClipboard copySequenceSelection(const Chunk&,std::size_t track,const SequenceSelection&);
SequenceClipboard copySequenceRange(const Chunk&,std::size_t track,music::Tick begin,music::Tick end,std::optional<std::uint32_t> channel={});
SequenceSelection pasteSequence(Chunk&,std::size_t track,const SequenceClipboard&,music::Tick at,bool overwrite = false,
    std::optional<std::uint32_t> channel={});
inline constexpr std::uint32_t maxSequenceExtensionBars = 32767;
struct SequencePart {
    std::size_t track;
    std::uint32_t channel,groups;
    std::vector<music::Controller> controllers;
    std::uint32_t extensionBars = 0, pickupBars = 0;
    std::string name = "Sequence";
    std::optional<bool> initiallyExpanded = {};
    std::vector<std::pair<music::Controller,int>> controllerHeights;
    std::optional<bool> nativeControllerLanesExpanded;
};
std::vector<SequencePart> inspectSequenceParts(const Chunk&,const SegmentView&);
void setSequenceControllerLanesExpanded(Chunk&,std::size_t track,std::uint32_t channel,bool expanded);
std::size_t addSequencePart(Chunk&,std::uint32_t groups,std::uint32_t channel);
struct SequenceExtraBarsChange {
    std::optional<std::uint32_t> extensionBars = {};
    std::optional<bool> displayPickupBar = {};
};
void setSequenceExtraBars(Chunk&,std::size_t track,std::uint32_t channel,const SequenceExtraBarsChange&);
void addSequenceControllerLane(Chunk&,std::size_t track,std::uint32_t channel,music::Controller);
bool canDeleteEmptySequenceControllerLane(const Chunk&,const SegmentView&,std::size_t track,
    std::uint32_t channel,music::Controller);
void deleteEmptySequenceControllerLane(Chunk&,std::size_t track,std::uint32_t channel,music::Controller);
SegmentView inspectSegment(const Chunk&);
struct SegmentLengthChoice {
    std::uint32_t measures = 20;
    std::optional<std::uint64_t> milliseconds;
    std::optional<std::uint32_t> extensionBars = {};
    std::optional<bool> displayPickupBar = {};
};
struct SegmentLengthPreview {
    music::Tick ticks;
    std::uint32_t measures;
    std::optional<std::uint64_t> milliseconds;
};
class SegmentLengthModel {
public:
    explicit SegmentLengthModel(const SegmentView&);
    const SegmentLengthChoice& initial() const noexcept {return initial_;}
    bool unchanged(const SegmentLengthChoice&) const noexcept;
    SegmentLengthPreview preview(const SegmentLengthChoice&) const;
private:
    music::MeterMap meter_;
    music::TempoMap tempo_;
    music::Tick length_,start_,loopStart_,loopEnd_;
    bool canSetZeroLength_;
    SegmentLengthChoice initial_;
};
Chunk newBlankSegment(const std::string& name,bool withMeter=true);
void setSegmentLength(Chunk&,const SegmentLengthChoice&);
Chunk newSegment(const std::string& name, bool withDemoNotes = false);
std::size_t changeNote(Chunk&, std::size_t track, std::size_t noteIndex, const music::Note&);
std::size_t insertNote(Chunk&, std::size_t track, const music::Note&);
void fillSequenceTrack(Chunk&,std::size_t track,std::vector<music::Note>);
void deleteNote(Chunk&, std::size_t track, std::size_t noteIndex);
void setInitialTempo(Chunk&, double bpm);

struct PcmWave {
    std::string name;
    std::uint32_t sampleRate = 0;
    std::vector<float> mono;
};
struct Region {
    std::uint32_t bank = 0, program = 0;
    std::uint16_t keyLow = 0, keyHigh = 127, velocityLow = 0, velocityHigh = 127;
    std::uint16_t unityNote = 60;
    std::int16_t fineTune = 0;
    std::int32_t attenuation = 0;
    std::size_t wave = 0;
    std::uint32_t loopStart = 0, loopLength = 0, loopType = 0;
    std::size_t instrument=0,index=0;
    std::uint16_t keyGroup=0,options=0;
    music::Envelope envelope;
    unsigned unsupportedArticulations=0;
    DlsCondition condition=DlsCondition::unconditional;
    bool unresolvedArticulationCondition=false;
};
struct DlsInstrument {std::size_t index=0;std::uint32_t bank=0,program=0;std::string name;};
struct DlsCatalog {std::vector<std::string> waves;std::vector<DlsInstrument> instruments;};
DlsCatalog inspectDlsCatalog(const Chunk&);
struct DlsView { std::vector<PcmWave> waves; std::vector<Region> regions;std::vector<DlsInstrument> instruments; };
DlsView inspectDls(const Chunk&,const DlsQueries* queries=nullptr);
PcmWave inspectWave(const Chunk&);
Region waveParameters(const Chunk&);
}
