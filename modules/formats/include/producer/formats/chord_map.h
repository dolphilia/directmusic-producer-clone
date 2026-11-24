#pragma once

#include <producer/formats/riff.h>
#include <producer/music/harmony.h>

namespace producer::formats::directmusic {
inline constexpr std::uint32_t signpostGroupMask=0x7f3f;
inline constexpr std::uint32_t signpostCadence=0x8000;
// DMUS_IO_CHORDENTRY flags, stored in the graph entry's cheh chunk.
inline constexpr std::uint32_t chordMapStartSignpost=1u<<2;
inline constexpr std::uint32_t chordMapEndSignpost=1u<<3;

struct ChordMapSubChord {
    music::SubChord harmony;
    std::uint16_t flags=0;
};
struct ChordMapChord {
    std::string name;
    std::vector<ChordMapSubChord> subChords;
};
struct CopiedChordMapSignpostChord {
    Chunk chord;
    std::vector<Bytes> subChords;
};
struct ChordMapConnection {
    std::uint32_t flags=0;
    std::uint16_t weight=50,minBeats=1,maxBeats=4,destination=0;
};
enum class ChordMapEditMode { fixed, variable };
struct ChordMapPosition {
    std::int32_t x,y;
};
struct ChordMapNode {
    std::uint16_t id;
    std::uint32_t flags;
    ChordMapChord chord;
    std::vector<ChordMapConnection> connections;
    std::optional<ChordMapPosition> position;
};
struct ChordMapSignpost {
    std::uint32_t groups,flags;
    ChordMapChord chord;
    std::vector<ChordMapChord> cadences;
};
struct ChordMapView {
    std::string name;
    music::ChordKey key;
    std::vector<ChordMapChord> palette;
    std::vector<ChordMapNode> nodes;
    std::vector<ChordMapSignpost> signposts;
};
enum class ChordMapChordOwner {node,palette,signpost};
struct ChordMapChordAddress {
    ChordMapChordOwner owner;
    std::size_t index;
    std::optional<std::size_t> cadence={};
    bool operator==(const ChordMapChordAddress&) const=default;
};

Chunk newChordMap(const std::string&);
ChordMapView inspectChordMap(const Chunk&);
bool sameChordMapHarmony(const ChordMapChord&,const ChordMapChord&);
std::string chordMapName(const Chunk&);
music::ChordKey chordMapKey(const Chunk&);
ChordMapEditMode chordMapEditMode(const Chunk&);
void setChordMapName(Chunk&,const std::string&);
void setChordMapKey(Chunk&,music::ChordKey);
void setChordMapEditMode(Chunk&,ChordMapEditMode);
std::uint16_t addChordMapNode(Chunk&,std::optional<std::size_t> palette={});
std::uint16_t addDefaultChordMapNode(Chunk&);
std::pair<std::uint16_t,std::uint16_t> insertChordMapSignpostPair(Chunk&,std::size_t signpost);
void setChordMapNode(Chunk&,std::uint16_t id,std::uint32_t flags);
void setChordMapNodePosition(Chunk&,std::uint16_t id,ChordMapPosition);
void deleteChordMapNode(Chunk&,std::uint16_t id);
void setChordMapChordName(Chunk&,ChordMapChordAddress,const std::string&);
void setChordMapSubChord(Chunk&,ChordMapChordAddress,std::size_t layer,ChordMapSubChord);
std::size_t setChordMapConnection(Chunk&,std::uint16_t source,std::optional<std::size_t>,ChordMapConnection);
void deleteChordMapConnection(Chunk&,std::uint16_t source,std::size_t);
std::size_t addChordMapSignpost(Chunk&,std::uint16_t node,std::uint32_t groups);
std::size_t addDefaultChordMapSignpost(Chunk&);
CopiedChordMapSignpostChord copyChordMapSignpostChord(const Chunk&,std::size_t signpost);
void pasteChordMapSignpostChord(Chunk&,std::size_t signpost,const CopiedChordMapSignpostChord&);
void setChordMapSignpost(Chunk&,std::size_t,std::uint32_t groups,std::uint32_t flags);
void toggleChordMapSignpostGroup(Chunk&,std::size_t,std::uint32_t group);
void deleteChordMapSignpost(Chunk&,std::size_t);
void addChordMapCadence(Chunk&,std::size_t signpost,std::uint16_t node);
void addDefaultChordMapCadence(Chunk&,std::size_t signpost);
void deleteChordMapCadence(Chunk&,std::size_t signpost,std::size_t cadence);
}
