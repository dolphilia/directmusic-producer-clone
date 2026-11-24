#pragma once

#include <producer/formats/object_reference.h>
#include <producer/music/time.h>
#include <span>

namespace producer::formats::directmusic {
inline constexpr Guid scriptTrackIdentity{0x85,0xfa,0x08,0x41,0x86,0x35,0xd3,0x11,0x8b,0xd7,0,0x60,8,0x93,0xb1,0xb6};
inline constexpr std::uint32_t scriptTrackClass=0x4108fa85;
inline constexpr std::uint32_t scriptPrepare=1,scriptQueue=2,scriptAtTime=4;
struct ScriptTrackEvent {
    music::Tick time=0,logical=0;
    std::uint32_t timing=scriptPrepare;
    std::optional<ObjectDescriptor> reference;
    std::string routine,issue;
    bool operator==(const ScriptTrackEvent&) const=default;
};
struct ScriptTrack {
    std::size_t index;
    std::vector<ScriptTrackEvent> events;
    std::string issue;
    bool referenceTime=false;
};
music::Tick scriptStartBeat(const music::MeterMap&,music::Tick time,music::Tick length);
ScriptTrack inspectScriptTrack(const Chunk&,std::size_t track);
// Supply the track meter when authoring a move between displayed beats.
std::size_t setScriptTrackEvent(Chunk&,std::size_t track,std::optional<std::size_t> index,const ScriptTrackEvent&,
    const music::MeterMap* meter=nullptr);
// Shift the listed event indices together, retaining their RIFF order and other fields.
enum class ScriptTrackRelocation { shift, move, copy };
std::vector<std::size_t> shiftScriptTrackEvents(Chunk&,std::size_t track,std::span<const std::size_t> indices,
    music::Tick delta,ScriptTrackRelocation mode=ScriptTrackRelocation::shift);
void deleteScriptTrackEvent(Chunk&,std::size_t track,std::size_t index);
bool supportedScriptTiming(std::uint32_t) noexcept;
}
