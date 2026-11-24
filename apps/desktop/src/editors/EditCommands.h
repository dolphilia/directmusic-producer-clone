#pragma once
#include <producer/formats/directmusic.h>
#include <producer/formats/segment_trigger.h>
#include <producer/formats/script_track.h>
#include <producer/formats/wave_track.h>
#include <map>
#include <optional>
#include <variant>

enum EditorCommand {editCut=500,editCopy,editPaste,editPasteOverwrite,editDelete,editSelectAll,editQuantize,editVelocity,
    editInsertTempo,editInsertMeter,editInsertCurve,editAddSequence,editAddTempo,editAddMeter,editAddBands,
    editAddChord,editInsertChord,editAddSignpost,editInsertSignpost,editAddCommand,editInsertCommand,
    editAddMarker,editInsertMarker,editAddLyric,editInsertLyric,editAddMute,editInsertMute,editAddParam,editInsertParam,
    editAddSegmentRef,editInsertSegmentRef,editAddStyleTrack,editInsertStyleRef,editAddScriptTrack,editInsertScriptCall,editAddTracks,
    editAddSequencePart,editInsertNote,editQuantizeNotes};

struct CopiedWaveEvents {
    std::vector<producer::formats::directmusic::WaveClipboard> items;
    std::filesystem::path owner;
};
struct CopiedPcm {
    producer::formats::Chunk wave;
};
struct CopiedMotif {
    producer::formats::Chunk style;
};
struct CopiedVariationChoices {
    std::vector<std::uint32_t> rows;
};
struct CopiedSegmentTriggers {
    std::vector<producer::formats::directmusic::SegmentTrigger> events;
    std::filesystem::path owner;
};
struct CopiedScriptRoutines {
    std::vector<producer::formats::directmusic::ScriptTrackEvent> events;
    std::filesystem::path owner;
    std::optional<producer::music::Tick> wholeRowLength;
    std::filesystem::path project;
};
struct CopiedTrackRange {
    struct Strip {
        std::uint32_t type;
        std::variant<producer::formats::directmusic::SequenceClipboard,
            std::vector<producer::music::Tempo>,std::vector<producer::music::Meter>,
            std::vector<producer::formats::directmusic::MarkerEvent>,
            producer::formats::directmusic::ChordRangeClipboard> events;
    };
    producer::music::Tick length;
    std::vector<Strip> strips;
};
struct PastedTrackRange {
    std::map<std::size_t,std::vector<std::size_t>> notes,markers;
};
struct CopiedSequence {
    producer::formats::directmusic::SequenceClipboard events;
    std::optional<producer::music::Meter> rulerMeter;
};
using EditorClipboard=std::variant<std::monostate,CopiedSequence,CopiedWaveEvents,
    CopiedPcm,CopiedMotif,CopiedVariationChoices,CopiedSegmentTriggers,CopiedScriptRoutines,CopiedTrackRange>;
