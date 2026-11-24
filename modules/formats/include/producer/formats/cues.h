#pragma once

#include <producer/formats/riff.h>
#include <producer/music/time.h>
#include <optional>
#include <span>

namespace producer::formats::directmusic {
inline constexpr std::uint32_t markerTrackClass=0x55a8fd00,lyricTrackClass=0x995c1cf5;
inline constexpr Guid markerTrackIdentity{0,0xfd,0xa8,0x55,0x88,0x42,0xd3,0x11,0x9b,0xd1,0x8a,0x0d,0x61,0xc8,0x88,0x35};
inline constexpr Guid lyricTrackIdentity{0xf5,0x1c,0x5c,0x99,0xff,0x54,0xd3,0x11,0x8b,0xda,0,0x60,8,0x93,0xb1,0xb6};

enum class MarkerKind {play,enter};
struct MarkerEvent {music::Tick time=0;MarkerKind kind=MarkerKind::play;};
struct LyricEvent {
    music::Tick time=0,logical=0;
    std::uint32_t timing=16;
    std::string text;
};
struct MarkerTrack {std::size_t index;std::vector<MarkerEvent> events;std::string issue;};
struct LyricTrack {std::size_t index;std::vector<LyricEvent> events;std::string issue;};

MarkerTrack inspectMarkerTrack(const Chunk&,std::size_t);
LyricTrack inspectLyricTrack(const Chunk&,std::size_t);
std::size_t setMarkerEvent(Chunk&,std::size_t track,std::optional<std::size_t>,MarkerEvent);
std::size_t exchangeMarkerEvents(Chunk&,std::size_t track,std::size_t first,std::size_t second);
std::vector<std::size_t> pasteMarkerRange(Chunk&,std::size_t track,std::span<const MarkerEvent>,
    music::Tick at,music::Tick length,music::Tick halfGrid,bool overwrite);
std::size_t setLyricEvent(Chunk&,std::size_t track,std::optional<std::size_t>,LyricEvent);
void exchangeLyricEvents(Chunk&,std::size_t track,std::size_t first,std::size_t second);
void deleteMarkerEvent(Chunk&,std::size_t track,std::size_t index);
void setMarkerRange(Chunk&,std::size_t track,MarkerKind,music::Tick begin,music::Tick end,music::Pulse,bool mark);
void deleteLyricEvent(Chunk&,std::size_t track,std::size_t index);
struct SegmentView;
std::vector<music::Tick> markerTimes(const SegmentView&,MarkerKind,std::uint32_t groups=1);
}
