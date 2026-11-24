#pragma once

#include "PlaybackSources.h"
#include "WavePlayback.h"
#include <producer/engine/renderer.h>
#include <producer/project/script_session.h>
#include <map>
#include <set>
#include <tuple>

namespace desktop {
struct ScriptTrackTarget final : producer::engine::ScriptCueTarget {
    producer::project::DocumentSnapshot source;
    std::shared_ptr<const std::vector<producer::project::DocumentSnapshot>> catalog;
    producer::project::ScriptSession session;
    ScriptTrackTarget(const producer::project::DocumentSnapshot&,
        std::shared_ptr<const std::vector<producer::project::DocumentSnapshot>>);
};
producer::project::DocumentSnapshot resolveScriptTrackSource(const producer::project::DocumentSnapshot&,
    const producer::formats::directmusic::ObjectDescriptor&,PlaybackCatalog);
producer::project::ScriptSession scriptTrackSession(const producer::project::DocumentSnapshot&);

struct PatternVariationPoint {
    producer::music::Tick time;
    std::vector<std::uint32_t> masks;
};
using PatternPlaybackVariations=std::map<std::size_t,std::vector<PatternVariationPoint>>;
using PatternLoopDisplays=std::map<std::size_t,std::vector<producer::music::LoopVariations>>;
struct PatternAuditionChoice {
    std::uint8_t mode;
    producer::music::VariationHistory selection;
};
using PatternAuditionHistory=std::map<std::tuple<std::size_t,std::size_t,producer::formats::Guid,std::uint32_t>,PatternAuditionChoice>;

struct PatternAuditionContext {
    const PatternAuditionHistory* previous=nullptr;
    bool continuing=false;
    std::uint32_t seed=0;
    std::uint64_t loop=0;
    bool partFocused=true;
};

struct PreparedPatternAudition {
    PatternPlaybackVariations variations;
    PatternAuditionHistory history;
    PatternLoopDisplays loopDisplays;
    std::uint32_t seed=0;
};

struct PreparedSegment {
    producer::engine::SegmentPlayback playback;
    std::vector<std::string> notices;
    std::vector<std::filesystem::path> externalFiles;
    PatternPlaybackVariations patternVariations;
    PatternAuditionHistory patternAuditionHistory;
    PatternLoopDisplays patternLoopDisplays;
};
using AppliedStyleSeeds=std::set<std::pair<std::uint32_t,std::uint32_t>>; // Track position and groups
std::optional<producer::formats::directmusic::ChordMapView> segmentCompositionMap(
    const producer::project::DocumentSnapshot&,PlaybackCatalog,std::size_t signpostTrack);
bool composeSegmentChords(producer::project::Document&,PlaybackCatalog,std::size_t signpostTrack,std::uint32_t seed);
enum class RecomposeWhen {play,loop};
std::optional<producer::project::DocumentSnapshot> recomposeSegment(const producer::project::DocumentSnapshot&,
    const producer::formats::directmusic::SegmentView&,PlaybackCatalog,RecomposeWhen,std::uint32_t seed);
std::string playbackDocumentKey(const producer::formats::Chunk&,const std::filesystem::path&);
producer::engine::LaunchBoundary segmentLaunchBoundary(std::uint32_t flags);
std::optional<producer::engine::LaunchAlignment> segmentLaunchAlignment(std::uint32_t flags);
producer::engine::LaunchInvalidation segmentLaunchInvalidation(std::uint32_t flags);
std::shared_ptr<const producer::engine::AudioPathPlan> prepareAudioPath(const producer::formats::Chunk&,
    std::vector<std::string>& notices);
PreparedSegment prepareSegment(const producer::project::DocumentSnapshot&,PlaybackCatalog,
    producer::engine::PlaybackSettings = {},const WaveVariations& = {},const producer::formats::Chunk* defaultAudioPath=nullptr,
    double sampleRate=0,bool transitionPickups=false,bool auditionPatternDisplays=false,
    PatternAuditionContext patternAudition={},bool auditionStyleTracks=false,
    std::span<const std::vector<producer::project::DocumentSnapshot>> referenceProjects={},
    const AppliedStyleSeeds* appliedStyleSeeds=nullptr);
PreparedSegment prepareContainerAlias(const producer::project::DocumentSnapshot&,std::string_view,PlaybackCatalog,
    producer::engine::PlaybackSettings = {},const producer::formats::Chunk* defaultAudioPath=nullptr,const WaveVariations& = {},
    double sampleRate=0,bool auditionStyleTracks=false,
    std::span<const std::vector<producer::project::DocumentSnapshot>> referenceProjects={});
}
