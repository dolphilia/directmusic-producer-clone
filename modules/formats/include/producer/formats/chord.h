#pragma once

#include <producer/formats/riff.h>
#include <producer/music/harmony.h>

namespace producer::formats::directmusic {
inline constexpr std::uint32_t chordTrackClass = 0xd2ac288b;

struct ChordEvent {
    std::string name = "M";
    music::Tick time = 0;
    std::uint16_t measure = 0; // Native zero-based position.
    std::uint8_t beat = 0;
    music::Harmony harmony;
    bool hiddenFromChordRhythm = false;
};
struct ChordTrack {
    std::size_t index;
    music::ChordKey key;
    std::vector<ChordEvent> events;
};
struct ChordRangeClipboard {
    struct Event {
        music::Tick offset;
        Chunk body;
        bool hidden;
    };
    std::vector<Event> events;
};

struct SegmentView;
Chunk newChordList();
ChordTrack inspectChordList(const Chunk& list,std::size_t index);
music::HarmonyTimeline segmentHarmony(const SegmentView&,music::Tick origin,std::uint32_t groups=1);
std::vector<music::GroupedHarmony> segmentHarmonyTracks(const SegmentView&);
void setChordKey(Chunk& root,std::size_t track,music::ChordKey);
std::size_t setChordEvent(Chunk& root,std::size_t track,std::optional<std::size_t> event,ChordEvent);
void exchangeChordEvents(Chunk&,std::size_t track,std::size_t first,std::size_t second);
void setChordLevel(Chunk& root,std::size_t track,std::size_t event,unsigned level,music::SubChord);
void preserveEmbeddedPatternPitches(Chunk& root,const SegmentView& before,std::size_t chordTrack);
void deleteChordEvent(Chunk& root,std::size_t track,std::size_t event);
ChordRangeClipboard copyChordRange(const Chunk&,std::size_t track,music::Tick begin,music::Tick end);
void pasteChordRange(Chunk&,std::size_t track,const ChordRangeClipboard&,music::Tick begin,music::Tick end);
void replaceChordEvents(Chunk& root,std::size_t track,music::ChordKey,std::span<const ChordEvent>);
std::optional<Chunk> normalizedChordBeatTimes(const Chunk& segment);
}
