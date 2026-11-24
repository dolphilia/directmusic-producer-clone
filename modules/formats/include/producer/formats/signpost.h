#pragma once

#include <producer/formats/riff.h>
#include <producer/music/time.h>
#include <optional>

namespace producer::formats::directmusic {
inline constexpr std::uint32_t signpostTrackClass=0xf17e8672;
inline constexpr Guid signpostTrackIdentity{0x72,0x86,0x7e,0xf1,0xb4,0xc3,0xd1,0x11,0x87,0x0b,0,0x60,8,0x93,0xb1,0xbd};
inline constexpr std::uint32_t signpostRecomposeOnPlay=0x80,signpostRecomposeOnLoop=0x100;

struct SignpostEvent {
    music::Tick time=0;
    std::uint32_t chords=0x100;
    std::uint16_t measure=0;
};
struct SignpostTrack {std::size_t index;std::vector<SignpostEvent> events;};
enum class SignpostActivity : std::uint32_t { high=0, mediumHigh=1, mediumLow=2, low=3, bypass=4 };

std::vector<SignpostEvent> inspectSignposts(const Chunk&);
std::size_t setSignpost(Chunk&,std::size_t track,std::optional<std::size_t>,SignpostEvent);
void deleteSignpost(Chunk&,std::size_t track,std::size_t);
std::string signpostGroups(std::uint32_t);
std::optional<SignpostActivity> signpostActivity(const Chunk&,std::size_t track);
void setSignpostActivity(Chunk&,std::size_t track,SignpostActivity);
}
