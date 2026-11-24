#pragma once

#include <producer/formats/riff.h>
#include <producer/music/style_command.h>
#include <optional>

namespace producer::formats::directmusic {
inline constexpr std::uint32_t commandTrackClass=0xd2ac288c;
inline constexpr Guid commandTrackIdentity{0x8c,0x28,0xac,0xd2,0x9b,0xb3,0xd1,0x11,0x87,4,0,0x60,8,0x93,0xb1,0xbd};
using music::StyleCommand;

struct CommandEvent {
    music::Tick time=0;
    std::uint16_t measure=0;
    std::uint8_t beat=0;
    StyleCommand command=StyleCommand::groove;
    std::uint8_t groove=0,range=0,repeat=0;
};
struct CommandTrack {
    std::size_t index;
    std::vector<CommandEvent> events;
    std::string issue;
};

const char* commandName(StyleCommand);
const char* commandRepeatName(unsigned);
CommandTrack inspectCommandTrack(const Chunk& track,std::size_t index);
std::vector<CommandEvent> inspectCommands(const Chunk& segment,std::uint32_t groups=1);
std::size_t setCommandEvent(Chunk&,std::size_t track,std::optional<std::size_t>,CommandEvent);
void deleteCommandEvent(Chunk&,std::size_t track,std::size_t);
void writeCommands(Chunk& segment,std::span<const CommandEvent>,std::uint32_t groups=1);
}
