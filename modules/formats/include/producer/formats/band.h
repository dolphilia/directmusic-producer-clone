#pragma once
#include <producer/formats/riff.h>
#include <producer/music/midi.h>
#include <producer/music/channel.h>
#include <array>
#include <functional>
#include <optional>
#include <span>

namespace producer::formats::directmusic {
inline constexpr std::uint32_t bandTrackClass=0xd2ac2894u;
inline constexpr std::uint32_t bandChannelLimit=0xfffffffcu;
enum class BandScope { segment,style,motif };
struct BandAddress {
    std::size_t track=SIZE_MAX,event=0;
    BandScope scope=BandScope::segment;
    bool standalone() const noexcept{return scope==BandScope::segment&&track==SIZE_MAX;}
    bool segmentEvent() const noexcept{return scope==BandScope::segment&&track!=SIZE_MAX;}
    static BandAddress styleBand(std::size_t index){return {SIZE_MAX,index,BandScope::style};}
    static BandAddress motifBand(std::size_t pattern){return {pattern,0,BandScope::motif};}
    bool operator==(const BandAddress&) const=default;
};
enum class HalionProgramSource : std::uint32_t { factory, localFile };
struct HalionProgramReference {
    HalionProgramSource source=HalionProgramSource::factory;
    std::string name;
    std::string library;
    std::string location; // MediaBay URI, absolute path, or a path relative to the owning Project
    bool operator==(const HalionProgramReference&) const=default;
};
HalionProgramReference inspectHalionProgramReference(const Chunk&);
Chunk makeHalionProgramReference(const HalionProgramReference&);
struct BandInstrument {
    std::uint32_t patch=0,pchannel=0,flags=0x1100;
    std::array<std::uint32_t,4> keys{UINT32_MAX,UINT32_MAX,UINT32_MAX,UINT32_MAX};
    std::uint8_t pan=64,volume=100;
    std::optional<Chunk> collection;
    std::optional<std::int16_t> transpose;
    std::optional<std::uint32_t> priority;
    std::optional<std::int16_t> pitchBendRange;
    std::optional<HalionProgramReference> halionProgram;
};
struct BandView {std::string name;std::vector<BandInstrument> instruments;};
struct BandEvent {
    BandAddress address;
    music::Tick logical=0,physical=0;
    BandView band;
    std::uint32_t groups=1;
    bool milliseconds=false;
};
Chunk newBand(const std::string& name,bool defaultChannels=true);
const Chunk& bandAt(const Chunk&,BandAddress={});
Chunk& bandAt(Chunk&,BandAddress={});
BandView inspectBand(const Chunk&);
// Visit local Program files in all Bands owned by this RIFF, including
// embedded Bands. Factory references and unrelated chunks are unchanged.
bool rewriteHalionProgramFiles(Chunk&,const std::function<std::string(const std::string&)>&);
bool hasRelativeHalionProgramFiles(const Chunk&);
std::vector<BandEvent> inspectBands(const Chunk& segment);
const BandEvent* activeBand(std::span<const BandEvent>,music::Tick,std::uint32_t groups,
    std::optional<std::uint32_t> assignedChannel={}) noexcept;
void changeBandInstrument(Chunk& band,std::size_t,const BandInstrument&);
std::size_t insertBandInstrument(Chunk& band,const BandInstrument&);
void deleteBandInstrument(Chunk& band,std::size_t);
void setBandPChannels(Chunk& band,std::span<const std::uint32_t> channels);
std::size_t setBandEvent(Chunk& segment,std::size_t track,std::optional<std::size_t> index,
    music::Tick logical,music::Tick physical,const Chunk& band);
void deleteBandEvent(Chunk& segment,BandAddress);
std::vector<music::TimedMidi> bandMidi(const std::vector<BandEvent>&);
std::uint64_t bandProgramKey(std::uint32_t patch,const HalionProgramReference*) noexcept;
std::uint64_t bandProgramKey(const BandInstrument&) noexcept;
std::vector<music::ChannelChange> bandChannels(const std::vector<BandEvent>&);
struct CollectionReference {std::optional<Guid> identity;std::string filename;};
CollectionReference bandCollection(const Chunk& descriptor);
void assignBandCollection(Chunk& band,std::size_t instrument,const Chunk& collection,std::size_t collectionInstrument);
}
