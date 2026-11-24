#pragma once
#include <producer/formats/riff.h>
#include <producer/music/channel.h>
#include <optional>
#include <span>
#include <utility>

namespace producer::formats::directmusic {
inline constexpr std::uint32_t muteTrackClass=0xd2ac2898;
struct SegmentView;
struct MuteEvent {
    music::Tick time=0;
    std::uint32_t channel=0,target=music::mutedChannel;
    bool operator==(const MuteEvent&) const=default;
};
struct MuteTrack {
    std::size_t index;
    std::vector<MuteEvent> events;
    std::string issue;
    std::vector<std::uint32_t> channels;
    std::string channelIssue;
};
enum class MuteChannelAction {mute,unmute,clear};
MuteTrack inspectMuteTrack(const Chunk&,std::size_t index);
std::size_t setMuteEvent(Chunk&,std::size_t track,std::optional<std::size_t> index,MuteEvent);
void deleteMuteEvent(Chunk&,std::size_t track,std::size_t index);
void setMuteInterval(Chunk&,std::size_t track,std::uint32_t channel,music::Tick begin,music::Tick end,std::uint32_t target);
// Beat ranges are distinct and non-overlapping. The order follows the gesture.
void toggleMuteBeats(Chunk&,std::size_t track,std::uint32_t channel,std::span<const std::pair<music::Tick,music::Tick>>);
void changeMuteChannel(Chunk&,std::size_t track,std::uint32_t channel,MuteChannelAction);
void setMuteChannels(Chunk&,std::size_t track,std::span<const std::uint32_t>);
std::vector<music::ChannelRoute> muteRoutes(const SegmentView&);
}
