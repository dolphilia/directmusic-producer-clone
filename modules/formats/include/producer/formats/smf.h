#pragma once
#include <producer/formats/riff.h>

namespace producer::formats::smf {
// Times are absolute ticks in File::division, not seconds or Producer clocks.
// End-of-Track is represented by Track::end. Running status is expanded.
struct Event {
    std::int64_t time = 0;
    std::uint8_t status = 0x90, meta = 0;
    Bytes data;
    bool operator==(const Event&) const = default;
};
struct Track {std::vector<Event> events;std::int64_t end = 0;};
struct ExtraChunk {std::string id;Bytes data;std::size_t beforeTrack = 0;};
struct File {
    std::uint16_t format = 1, division = 768;
    Bytes headerExtension;
    std::vector<Track> tracks;
    std::vector<ExtraChunk> extraChunks;
};
File decode(ByteView);
Bytes encode(const File&);
std::int64_t rescale(std::int64_t tick,unsigned from,unsigned to);
}
