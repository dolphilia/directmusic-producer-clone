#include "ScriptTrackPlayback.h"
#include "StylePlayback.h"

#include <algorithm>

namespace desktop {
namespace project=producer::project;
namespace engine=producer::engine;
namespace dm=producer::formats::directmusic;
namespace music=producer::music;

namespace {
std::string sessionKey(const project::DocumentSnapshot& source,std::string key) {
    if(!dm::objectIdentity(source.root())){
        key.push_back('\0');
        key+=dm::documentName(source.root());
    }
    return key;
}

unsigned transitionGroove(const engine::SegmentPlayback& target,music::Tick start,std::uint32_t groups) {
    for(const auto& lane:target.commandTracks){
        if(!(lane.groups&groups))continue;
        unsigned level=50;
        bool found=false;
        for(const auto& command:lane.events){
            if(command.time<0||command.time>start||command.level>100)continue;
            if(command.type==music::StyleCommand::groove||command.level)level=command.level;
            found=true;
        }
        if(found)return level;
    }
    return 50;
}

std::shared_ptr<const engine::SegmentPlayback> transitionBand(
    const std::shared_ptr<const engine::SegmentPlayback>& source,music::Tick start) {
    if(!source)return {};
    auto band=std::make_shared<engine::SegmentPlayback>();
    const auto active=[start](auto begin,auto end){return (!begin||*begin<=start)&&(!end||start<*end);};
    const auto initialEvents=[start](auto events){
        std::erase_if(events,[start](const auto& event){return event.time>start;});
        std::stable_sort(events.begin(),events.end(),[](const auto& a,const auto& b){return a.time<b.time;});
        for(auto& event:events)event.time=0;
        return events;
    };
    band->midi=initialEvents(source->midi);
    band->channels=initialEvents(source->channels);
    for(const auto& sample:source->samples)if(active(sample.routeBegin,sample.routeEnd)){
        auto& initial=band->samples.emplace_back(sample);
        initial.routeBegin.reset();initial.routeEnd.reset();
    }
    for(const auto& route:source->routes)if(active(route.begin,route.end))band->routes.push_back({route.pchannel,{},{}});
    return band;
}

std::optional<engine::SegmentPlayback> prepareEmbellishment(const engine::SegmentPlayback& target,
        music::Tick start,music::StyleCommand command) {
    for(const auto& track:target.styleTracks){
        const auto next=std::upper_bound(track.bindings.begin(),track.bindings.end(),start,
            [](auto tick,const auto& binding){return tick<binding.begin;});
        if(next==track.bindings.begin())continue;
        const auto& binding=*std::prev(next);
        const auto groove=transitionGroove(target,start,track.groups);
        const auto distance=[groove,command](const auto& pattern){
            return music::patternDistance(pattern.groove,music::embellishmentFor(command),groove);
        };
        const auto best=std::ranges::min_element(binding.patterns,{},distance);
        if(best==binding.patterns.end()||distance(*best)==UINT_MAX)continue;

        engine::SegmentPlayback transition;
        transition.length=best->phrase->length;
        transition.tempos={{0,music::TempoMap(target.tempos).bpmAt(start)}};
        transition.settings.styleMeters=best->phrase->settings.styleMeters;
        transition.settings.speed=target.settings.speed;
        transition.settings.voiceLimit=target.settings.voiceLimit;
        transition.audioPath=target.audioPath;
        for(const auto& chord:target.chordTracks)if(chord.groups&track.groups)
            transition.chordTracks.push_back({chord.groups,{chord.timeline.key,{{0,chord.timeline.at(start)}}}});

        // The transition is one selected phrase. Reuse the Style renderer for its Parts, Variations and Band.
        auto phrase=*best;
        phrase.groove.embellishment=0;
        phrase.bands=transitionBand(best->bands?best->bands:binding.bands,start);
        transition.styleTracks.push_back({track.groups,{{0,binding.bar,binding.seed,{std::move(phrase)},{},binding.nativeSeed}}});
        return transition;
    }
    return {};
}

const engine::SegmentPlayback* playingSource(const engine::SegmentPlayback& root,std::string_view key) {
    if(key.empty()||root.sourceKey==key)return &root;
    for(const auto& trigger:root.triggers)if(const auto* match=playingSource(*trigger.target,key))return match;
    return nullptr;
}
}

engine::LaunchBoundary scriptLaunchBoundary(project::ScriptBoundary boundary){
    constexpr std::array boundaries{engine::LaunchBoundary::immediate,engine::LaunchBoundary::grid,
        engine::LaunchBoundary::beat,engine::LaunchBoundary::measure,engine::LaunchBoundary::playMarker};
    return boundaries.at(static_cast<std::size_t>(boundary));
}
PreparedScriptSegment prepareScriptSegment(const project::DocumentSnapshot& owner,const project::ScriptAction& action,PlaybackCatalog catalog,
    engine::PlaybackSettings settings,const producer::formats::Chunk* defaultAudioPath,const WaveVariations& variation,double sampleRate,
    std::optional<ScriptTransitionSource> source,std::span<const project::ScriptAction> remaining){
    settings.countInBars=0;
    auto prepared=prepareContainerAlias(owner,action.text,catalog,settings,defaultAudioPath,variation,sampleRate);
    if(!prepared.playback.settings.clockTime&&prepared.playback.authoredStart>=prepared.playback.length)
        throw std::runtime_error("The Script Segment starts at or after its end");
    const auto* transitionSource=&prepared.playback;
    auto origin=transitionSource->settings.clockTime
        ?music::TempoMap(transitionSource->tempos).ticks(transitionSource->settings.referenceStart/10000000.0)
        :transitionSource->authoredStart;
    if(action.ending&&source){
        transitionSource=playingSource(source->playback,source->referenceKey);
        if(!transitionSource)throw std::runtime_error("Cannot find the playing Segment to compose its Ending");
        origin=styleHarmonyOrigin(*transitionSource,source->tick,scriptLaunchBoundary(action.boundary),source->loops);
    }
    // An Intro uses the destination's Style. An Ending requires a playing source.
    auto transition=action.intro||(action.ending&&source)?prepareEmbellishment(*transitionSource,origin,
        action.ending?music::StyleCommand::end:music::StyleCommand::intro):std::nullopt;
    // The composer queues a transition and the requested Segment separately.
    // A Stop in the same routine can remove the destination before publication.
    const bool stopDestination=action.ending&&std::ranges::any_of(remaining,[&](const auto& next){
        return next.kind==project::ScriptActionKind::stop&&(next.instance.id?next.instance==action.instance:
            dm::sameContainerAlias(next.text,action.text));
    });
    auto content=ScriptLaunchContent::segment;
    if(stopDestination&&transition){
        content=ScriptLaunchContent::endingOnly;
        transition->name=transitionSource->name.empty()?"Ending":transitionSource->name+" Ending";
        prepared.playback=std::move(*transition);
        transition.reset();
    }else if(stopDestination)content=ScriptLaunchContent::cancelled;
    // Segment.Play documents NoCutoff for direct replacement only.
    const auto invalidation=action.noCutoff&&!action.intro&&!action.ending&&!action.secondary
        ?std::optional(engine::LaunchInvalidation::preserve):std::nullopt;
    return {std::move(prepared),std::move(transition),invalidation,content};
}

std::vector<std::string> ScriptTrackPlayback::call(Session& current,const std::string& routine,
    const ManualHost& host,const IsPlaying& isPlaying) {
    auto trial=current.script;
    const auto active=[&](auto handle){return isPlaying&&isPlaying(current.context,handle);};
    std::vector<project::ScriptAction> actions;
    if(!trial.initialized())actions=trial.initialize(active);
    const auto activeAfterInit=[&](auto handle){
        for(auto i=actions.rbegin();i!=actions.rend();++i){
            if(i->kind==project::ScriptActionKind::stop&&(i->instance==handle||
                (!i->instance.id&&dm::sameContainerAlias(i->text,handle.alias))))return false;
            if(i->kind==project::ScriptActionKind::play&&i->instance==handle)
                return i->boundary==project::ScriptBoundary::immediate;
        }
        return active(handle);
    };
    auto work=trial.call(routine,activeAfterInit);
    actions.insert(actions.end(),std::make_move_iterator(work.begin()),std::make_move_iterator(work.end()));
    auto messages=host(current.context,actions);
    current.script=std::move(trial);
    return messages;
}

std::vector<std::string> ScriptTrackPlayback::callManually(const project::DocumentSnapshot& source,
    const std::string& routine,const ManualHost& host,const IsPlaying& isPlaying) {
    const auto key=std::pair(source.path(),sessionKey(source,playbackDocumentKey(source.root(),source.path())));
    auto found=manualSessions_.find(key);
    if(found==manualSessions_.end()||(&found->second.source.root()!=&source.root()&&
        found->second.source.root().encode()!=source.root().encode()))
        found=manualSessions_.insert_or_assign(key,Session{source,scriptTrackSession(source),nextContext_++}).first;
    if(const auto* error=found->second.script.firstSyntaxError())
        throw project::ScriptSyntaxError(0,error->issue,error->syntaxPosition);
    return call(found->second,routine,host,isPlaying);
}

std::vector<ScriptTrackReport> ScriptTrackPlayback::dispatch(const engine::ScriptCalls& pending,const Host& host,const IsPlaying& isPlaying){
    std::vector<ScriptTrackReport> reports;
    reports.reserve(pending.calls.size());
    for(const auto& call:pending.calls){
        const auto target=std::dynamic_pointer_cast<const ScriptTrackTarget>(call.cue.target);
        ScriptTrackReport report{target?playbackDocumentKey(target->source.root(),target->source.path()):std::string{},call.cue.routine,call.cue.issue,{},
            call.cue.time,call.cue.logical,call.outputFrame,call.loop,
            target?producer::formats::directmusic::documentName(target->source.root()):std::string{}};
        if(report.error.empty())try{
            if(!target)throw std::runtime_error("Missing Script Track source");
            const auto scope=Key{call.renderer,call.instance,sessionKey(target->source,report.sourceKey)};
            auto found=sessions_.find(scope);
            if(found==sessions_.end())
                found=sessions_.emplace(scope,Session{target->source,target->session,nextContext_++}).first;
            auto& current=found->second;
            if(&current.source.root()!=&target->source.root()){
                current.script=target->session;
                current.source=target->source;
            }
            report.messages=ScriptTrackPlayback::call(current,call.cue.routine,
                [&](auto context,const auto& actions){return host(*target,context,actions,call.launchPosition);},isPlaying);
        }catch(const std::exception& e){report.error=e.what();}
        reports.push_back(std::move(report));
    }
    if(pending.stable)std::erase_if(sessions_,[&](const auto& session){
        const auto& [renderer,instance,source]=session.first;
        (void)source;
        return std::find(pending.active.begin(),pending.active.end(),std::pair(renderer,instance))==pending.active.end();
    });
    return reports;
}
}
