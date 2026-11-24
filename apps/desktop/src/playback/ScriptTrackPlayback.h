#pragma once

#include "SegmentPlayback.h"
#include <map>
#include <span>
#include <tuple>

namespace desktop {
producer::engine::LaunchBoundary scriptLaunchBoundary(producer::project::ScriptBoundary);
struct ScriptTransitionSource {
    const producer::engine::SegmentPlayback& playback;
    producer::music::Tick tick;
    std::uint64_t loops;
    std::string_view referenceKey={};
};
enum class ScriptLaunchContent { segment, endingOnly, cancelled };
struct PreparedScriptSegment {
    PreparedSegment target;
    std::optional<producer::engine::SegmentPlayback> transition;
    std::optional<producer::engine::LaunchInvalidation> invalidation;
    ScriptLaunchContent content=ScriptLaunchContent::segment;
};
PreparedScriptSegment prepareScriptSegment(const producer::project::DocumentSnapshot&,const producer::project::ScriptAction&,PlaybackCatalog,
    producer::engine::PlaybackSettings,const producer::formats::Chunk* defaultAudioPath,const WaveVariations&,double sampleRate,
    std::optional<ScriptTransitionSource> source={},std::span<const producer::project::ScriptAction> remaining={});

struct ScriptTrackReport {
    std::string sourceKey,routine,error;
    std::vector<std::string> messages;
    producer::music::Tick time,logical;
    std::uint64_t outputFrame,loop;
    std::string sourceName;
};
class ScriptTrackPlayback {
public:
    using Host=std::function<std::vector<std::string>(const ScriptTrackTarget&,std::uint64_t,
        const std::vector<producer::project::ScriptAction>&,std::optional<producer::engine::ScriptLaunchPosition>)>;
    using ManualHost=std::function<std::vector<std::string>(std::uint64_t,const std::vector<producer::project::ScriptAction>&)>;
    using IsPlaying=std::function<bool(std::uint64_t,producer::project::PlayingSegment)>;
    std::vector<ScriptTrackReport> dispatch(const producer::engine::ScriptCalls&,const Host&,const IsPlaying&);
    std::vector<std::string> callManually(const producer::project::DocumentSnapshot&,const std::string& routine,
        const ManualHost&,const IsPlaying&);
    void clear() noexcept {sessions_.clear();manualSessions_.clear();}
private:
    struct Session {
        producer::project::DocumentSnapshot source;
        producer::project::ScriptSession script;
        std::uint64_t context;
    };
    static std::vector<std::string> call(Session&,const std::string& routine,const ManualHost&,const IsPlaying&);
    using Key=std::tuple<std::size_t,std::uint64_t,std::string>;
    std::map<Key,Session> sessions_;
    std::map<std::pair<std::filesystem::path,std::string>,Session> manualSessions_;
    std::uint64_t nextContext_=1;
};
}
