#pragma once

#include "PlaybackSources.h"
#include <producer/formats/style_player.h>

namespace desktop {
struct StylePlayerPhrase {
    producer::music::Tick time;
    std::size_t pattern;
    std::vector<std::uint32_t> variations;
};
struct StyleArrangement {
    producer::formats::Chunk segment;
    std::vector<StylePlayerPhrase> phrases;
    std::vector<std::string> notices;
};
StyleArrangement composeStylePlayer(const std::string& name,const producer::project::DocumentSnapshot& style,
    const producer::project::DocumentSnapshot* chordMap,const producer::project::DocumentSnapshot* harmonySegment,
    const producer::formats::directmusic::StylePlayerSettings&,PlaybackCatalog,
    std::optional<producer::formats::Guid> outputIdentity={});
}
