#pragma once

#include <producer/formats/chord.h>
#include <producer/formats/chord_map.h>

namespace producer::formats::directmusic {
enum class ChordMapRoute { continuous, betweenSignposts };
bool hasChordMapSignpostRoles(const ChordMapView&);
// Compose using SignPost anchors and weighted graph links.
// With an empty graph and no seed, select eligible SignPost rows in table order.
std::vector<ChordEvent> composeChords(const SegmentView&,const ChordMapView&,std::optional<std::size_t> signpostTrack,
    std::optional<std::uint32_t> seed,std::optional<unsigned> activity={},ChordMapRoute route=ChordMapRoute::continuous);
}
