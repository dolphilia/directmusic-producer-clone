#pragma once
#include "PlaybackSources.h"
#include <producer/engine/renderer.h>
#include <producer/formats/wave_track.h>
#include <map>
#include <random>
#include <tuple>
namespace desktop {
struct WavePlayback {std::vector<producer::engine::WaveClip> clips;std::vector<std::string> notices;std::vector<std::filesystem::path> externalFiles;};
using WavePartIdentity=std::tuple<std::size_t,std::uint32_t,std::uint32_t>;
struct WavePartAudition {
    producer::formats::directmusic::WavePartAddress part;
    std::uint32_t visibleVariations;
};
// Union of possible masks, keyed by PChannel and Track Groups.
using PatternWaveVariations=std::map<std::pair<std::uint32_t,std::uint32_t>,std::uint32_t>;
struct WaveVariations {
    WaveVariations(std::uint32_t manualMask=1,std::uint32_t seed=std::mt19937::default_seed):mask(manualMask),randomizationSeed(seed){}
    std::uint32_t mask;
    std::uint32_t randomizationSeed;
    std::optional<std::map<WavePartIdentity,std::uint32_t>> automatic;
    std::map<WavePartIdentity,producer::music::SequentialVariations> sequential;
    std::optional<producer::formats::directmusic::WavePartAddress> auditionedPart;
    std::vector<std::string> notices;
    std::uint32_t forItem(const producer::formats::directmusic::WaveItem&) const;
    std::uint32_t displayedForPart(const producer::formats::directmusic::WavePart&,std::uint32_t visible,
                                  std::uint64_t loop) const;
private:
    std::uint32_t forPart(WavePartIdentity,std::uint32_t enabled) const;
};

class WaveVariationState {
public:
    explicit WaveVariationState(std::uint32_t seed=std::mt19937::default_seed):random_(seed),nextRandomizationSeed_(seed){}
    WaveVariations advance(const producer::formats::Chunk&,std::optional<std::uint32_t> manualMask={},
                           std::optional<WavePartAudition> audition={});
private:
    struct History {std::uint32_t mask=0,mode=0;producer::music::VariationHistory selection{};};
    std::map<std::tuple<std::uint32_t,WavePartIdentity>,History> history_;
    std::mt19937 random_;
    std::uint32_t nextRandomizationSeed_;
};

WavePlayback segmentWaves(const producer::project::Document&,const std::vector<std::shared_ptr<producer::project::Document>>&,
                          const WaveVariations& = {});
WavePlayback segmentWaves(const producer::formats::Chunk&,const std::filesystem::path& owner,const std::vector<std::shared_ptr<producer::project::Document>>&,
                          const WaveVariations& = {});
WavePlayback segmentWaves(const producer::formats::Chunk&,const std::filesystem::path& owner,PlaybackCatalog,
                          const WaveVariations& = {},const ScopedLookup& = {},const PatternWaveVariations& = {});
producer::engine::WaveClip auditionWave(const producer::formats::Chunk&,std::size_t begin,std::size_t end,bool useLoop=false);
void validateWavePlacements(const producer::formats::Chunk& source,std::span<const producer::formats::directmusic::WaveItem> referringItems);
}
