#include "SegmentPlayback.h"
#include "DlsPlayback.h"
#include "StylePlayback.h"
#include <producer/formats/audio_path.h>
#include <producer/formats/compose_chords.h>
#include <producer/formats/script.h>
#include <producer/formats/style_player.h>
#include <producer/project/references.h>

#include <algorithm>
#include <cmath>
#include <deque>
#include <map>
#include <set>
#include <stdexcept>
#include <tuple>

namespace desktop {
using namespace producer;
namespace dm=formats::directmusic;

engine::LaunchBoundary segmentLaunchBoundary(std::uint32_t flags){
    using Boundary=engine::LaunchBoundary;
    if(flags&dm::unsupportedSegmentBoundaryMask)throw std::runtime_error("Unsupported Segment boundary flags");
    if(!dm::validQueueTiming(flags))throw std::runtime_error("Queue cannot be combined with another start boundary");
    switch(flags&dm::segmentBoundaryMask){
        case 0:return Boundary::immediate;
        case dm::triggerGrid:return Boundary::grid;
        case dm::triggerBeat:return Boundary::beat;
        case dm::triggerBar:return Boundary::measure;
        case dm::triggerSegmentEnd:return Boundary::end;
        case dm::triggerQueue:return Boundary::queue;
        default:throw std::runtime_error("Conflicting Segment boundaries");
    }
}
std::optional<engine::LaunchAlignment> segmentLaunchAlignment(std::uint32_t flags){
    const auto valid=flags&dm::validStartMask;
    if(!(flags&dm::triggerAlign)){
        if(valid)throw std::runtime_error("Valid Start requires Align");
        return {};
    }
    auto entry=engine::ValidStart::boundary;
    switch(valid){
        case 0:break;
        case dm::triggerValidTick:entry=engine::ValidStart::tick;break;
        case dm::triggerValidGrid:entry=engine::ValidStart::grid;break;
        case dm::triggerValidBeat:entry=engine::ValidStart::beat;break;
        case dm::triggerValidBar:entry=engine::ValidStart::measure;break;
        default:throw std::runtime_error("Conflicting Valid Start settings");
    }
    return engine::LaunchAlignment{segmentLaunchBoundary(flags),entry,(flags&dm::triggerMarker)!=0};
}
engine::LaunchInvalidation segmentLaunchInvalidation(std::uint32_t flags){
    const auto mode=dm::segmentInvalidation(flags);
    if(!mode)throw std::runtime_error("Conflicting Segment invalidation flags");
    switch(*mode){
        case dm::SegmentInvalidation::cutPrimary:return engine::LaunchInvalidation::cutPrimary;
        case dm::SegmentInvalidation::preserve:return engine::LaunchInvalidation::preserve;
        case dm::SegmentInvalidation::cutAll:return engine::LaunchInvalidation::cutAll;
    }
    throw std::runtime_error("Unknown Segment invalidation mode");
}

namespace {
std::optional<formats::Guid> identity(const project::DocumentSnapshot& doc) {
    const auto* value=doc.root().find("guid");
    return value&&value->data.size()==16?std::optional(formats::readGuid(value->data,0)):std::nullopt;
}
const project::DocumentSnapshot& resolvePlaybackSource(const project::DocumentSnapshot& owner,dm::Kind kind,
    const dm::ObjectDescriptor& ref,const std::string& label,PlaybackCatalog catalog,
    const ScopedLookup& lookup,std::deque<project::DocumentSnapshot>& external,
    std::vector<std::filesystem::path>& externalFiles,bool sameProjectSegment=false) {
    if(const auto* local=lookup(kind,ref,owner.path()))return *local;
    const auto& [guid,filename,name]=ref;
    if(sameProjectSegment&&!filename.empty()&&!owner.path().empty()&&owner.projectFileId()){
        const auto path=project::resolveReference(owner.path(),filename).path;
        if(path)for(const auto& document:catalog)
            if(document.kind()==kind&&document.path()==path&&
                (!guid||identity(document)==guid||document.duplicateSegmentGuid()==guid))return document;
    }
    const project::DocumentSnapshot* found=nullptr;
    if(guid)for(const auto& document:catalog)if(document.kind()==kind&&identity(document)==guid){
        if(found)throw std::runtime_error(label+": Ambiguous GUID in this Project");
        found=&document;
    }
    if(!found&&guid)for(const auto& document:external)if(document.kind()==kind&&identity(document)==guid)found=&document;
    if(!filename.empty()&&!owner.path().empty()){
        const auto path=project::resolveReference(owner.path(),filename);
        if(!path.path&&sameProjectSegment&&owner.projectFileId()&&found&&found->projectFileId())return *found;
        if(!path.path)throw std::runtime_error(label+": "+path.problem);
        if(found&&!found->path().empty()&&std::filesystem::weakly_canonical(found->path())!=*path.path)
            throw std::runtime_error(label+": GUID and filename disagree");
        if(!found){
            for(const auto& document:catalog)if(!document.path().empty()&&std::filesystem::weakly_canonical(document.path())==*path.path){
                if(found)throw std::runtime_error(label+": Ambiguous filename in this Project");
                found=&document;
            }
            if(!found)for(const auto& document:external)if(document.path()==*path.path){found=&document;break;}
            if(!found){
                external.push_back(project::Document::load(*path.path).snapshot());
                found=&external.back();
                externalFiles.push_back(*path.path);
            }
        }
    }
    if(!found&&!guid&&filename.empty()&&!name.empty())for(const auto& document:catalog)
        if(document.kind()==kind&&dm::documentName(document.root())==name){
            if(found)throw std::runtime_error(label+": Ambiguous name");
            found=&document;
        }
    if(!found)throw std::runtime_error(label+": Target is missing from this Project");
    if(found->kind()!=kind||(guid&&identity(*found)!=guid))throw std::runtime_error(label+": Target class or GUID mismatch");
    return *found;
}
}

project::ScriptSession scriptTrackSession(const project::DocumentSnapshot& source) {
    const auto data=dm::inspectScript(source.root());
    if(!data.source)throw std::runtime_error("Use inline source in the referenced Script before playback");
    return project::ScriptSession(data.language,*data.source);
}
ScriptTrackTarget::ScriptTrackTarget(const project::DocumentSnapshot& document,
    std::shared_ptr<const std::vector<project::DocumentSnapshot>> sources)
    :source(document),catalog(std::move(sources)),session(scriptTrackSession(source)){}
project::DocumentSnapshot resolveScriptTrackSource(const project::DocumentSnapshot& owner,const dm::ObjectDescriptor& ref,
    PlaybackCatalog catalog) {
    project::ContainerResolver containers(catalog);
    std::deque<project::DocumentSnapshot> external;
    std::vector<std::filesystem::path> files;
    const auto lookup=[&](auto kind,const auto& descriptor,const auto& base){
        return containers.dependency(owner,kind,descriptor,base);
    };
    return resolvePlaybackSource(owner,dm::Kind::script,ref,"Script Track",catalog,lookup,external,files);
}
std::string playbackDocumentKey(const formats::Chunk& root,const std::filesystem::path& path) {
    if(const auto* value=root.find("guid");value&&value->data.size()==16)
        return "guid:"+std::string(value->data.begin(),value->data.end());
    return path.empty()?std::string{}:"path:"+path.lexically_normal().generic_string();
}
namespace {
std::shared_ptr<const engine::AudioPathPlan> prepareAudioPathWithParameters(const formats::Chunk& source,
    std::vector<std::string>& notices,std::span<const dm::EchoAutomation> automation,const music::TempoMap& tempo) {
    const auto path=dm::inspectAudioPath(source);
    if(path.ports.empty()&&path.buffers.empty())return {};
    const auto amplitude=[](int db){
        return db<=-10000?0.0f:static_cast<float>(std::pow(10.0,std::clamp(db,-10000,0)/2000.0));
    };
    engine::AudioPath result;
    engine::FileOutputLayout fileOutput;
    std::vector<bool> hasFileOutput(path.buffers.size());
    std::vector<bool> supported;
    std::map<const dm::AudioPathEffect*,std::pair<std::size_t,std::size_t>> echoLocations;
    for(const auto& buffer:path.buffers){
        const bool stereoOrMono=buffer.channels==1||buffer.channels==2;
        supported.push_back(stereoOrMono);
        if(!stereoOrMono)notices.emplace_back("AudioPath: a buffer has an unsupported channel layout");
        const auto& buses=buffer.buses;
        if(std::any_of(buses.begin(),buses.end(),[](auto bus){return bus!=dm::audioBusLeft&&bus!=dm::audioBusRight;}))
            notices.emplace_back("AudioPath: custom synth bus IDs use the buffer's mono or stereo layout");
        auto input=engine::AudioBusInput::normal;
        if(buses.size()==1&&buses.front()==dm::audioBusRight)input=engine::AudioBusInput::right;
        else if(buffer.channels==2&&buses.size()==1&&buses.front()==dm::audioBusLeft)
            input=engine::AudioBusInput::left;
        else if(buffer.channels==2&&buses.size()==2&&buses.front()==dm::audioBusRight&&buses.back()==dm::audioBusLeft)
            input=engine::AudioBusInput::swapped;
        if((buffer.capabilities&dm::audioBuffer3d)||buffer.id==dm::dry3dBufferId)
            notices.emplace_back("AudioPath: 3-D buffer positions are retained and play without spatialization");
        const auto volume=buffer.capabilities&dm::audioBufferVolume?amplitude(buffer.volume):1;
        const auto pan=buffer.capabilities&dm::audioBufferPan?std::clamp(buffer.pan,-10000,10000):0;
        result.buffers.push_back({stereoOrMono?buffer.channels:2,volume*amplitude(-std::max(0,pan)),
            volume*amplitude(std::min(0,pan)),{},input});
    }
    for(std::size_t i=0;i<path.buffers.size();++i){
        const auto& buffer=path.buffers[i];auto& effects=result.buffers[i].effects;
        for(const auto& effect:buffer.effects)if(effect.classId==dm::fileOutputClass){
            if(hasFileOutput[i])fileOutput.issue="A buffer contains more than one FileOutput effect";
            else if(!supported[i]||effect.flags||effect.nativeState||effect.sendTo!=formats::Guid{})
                fileOutput.issue="A FileOutput effect has unsupported buffer or effect settings";
            hasFileOutput[i]=true;
        }
        if(!supported[i])continue;
        if(buffer.id==dm::environmentalBufferId&&(buffer.flags&dm::audioBufferPredefined)&&buffer.effects.empty())
            effects.emplace_back(engine::AudioReverb{1.49,1,.4f,0,.35f});
        else if(buffer.id==dm::reverbBufferId&&(buffer.flags&dm::audioBufferPredefined)&&buffer.effects.empty())
            effects.emplace_back(engine::AudioReverb{1,1,1,0,.55f});
        for(const auto& effect:buffer.effects){
            if(effect.classId==dm::audioSendClass){
                const auto target=dm::audioPathDestination(path,i,effect.sendTo);
                if(effect.flags||!effect.attenuation||!target||!supported[*target]||!dm::audioPathCanSend(path,i,*target)){
                    notices.emplace_back("AudioPath: an unsupported Send is retained and bypassed");continue;
                }
                effects.emplace_back(engine::AudioSend{*target,amplitude(*effect.attenuation)});
            }else if(effect.classId==dm::wavesReverbClass&&!effect.flags){
                if(effect.nativeState)notices.emplace_back("AudioPath: serialized Windows Waves settings are retained; playback uses the DSP defaults");
                effects.emplace_back(engine::AudioReverb{1,1,1,1,.55f});
            }else if(effect.classId==dm::echoEffectClass&&effect.echo&&!effect.flags&&effect.sendTo==formats::Guid{}){
                const auto& echo=*effect.echo;
                echoLocations.emplace(&effect,std::pair{i,effects.size()});
                effects.emplace_back(engine::AudioEcho{echo.wetDryMix/100,echo.feedback/100,
                    {echo.leftDelayMs/1000.0,echo.rightDelayMs/1000.0}});
            }else if(effect.classId==dm::fileOutputClass)
                effects.emplace_back(engine::AudioFileOutput{});
            else notices.emplace_back("AudioPath: an unsupported effect is retained and bypassed");
        }
    }
    for(const auto& parameters:automation){
        const auto* effect=dm::parameterBufferEffect(path,parameters.target);
        const auto location=echoLocations.find(effect);
        if(location==echoLocations.end()){
            notices.emplace_back("AudioPath: Echo automation target is unavailable");
            continue;
        }
        const auto [buffer,index]=location->second;
        auto& lane=std::get<engine::AudioEcho>(result.buffers[buffer].effects[index]).automation[parameters.lane.index];
        auto& curves=parameters.clockTime?lane.clockTime:lane.musicTime;
        const bool referenceClock=parameters.clockTime&&parameters.target.timeFormat==dm::paramTimeReference;
        for(auto value:parameters.lane.curves){
            // Reference-format Echo uses milliseconds for playback in Clocktime mode.
            // The editor and the existing Music-format files retain their tempo projection.
            const auto seconds=referenceClock?double(value.start)/1000.0:tempo.seconds(value.start);
            const auto endSeconds=referenceClock?double(value.end)/1000.0:tempo.seconds(value.end);
            const auto authoredTick=referenceClock?tempo.ticks(seconds):value.start;
            value.from/=dm::echoParameterMaximum;
            value.to/=dm::echoParameterMaximum;
            curves.push_back({parameters.clockTime?seconds:double(value.start),
                parameters.clockTime?endSeconds:double(value.end),seconds,value,double(authoredTick)});
        }
    }
    for(const auto& port:path.ports)for(const auto& route:port.routes){
        auto& target=result.routes.emplace_back(engine::AudioRoute{route.base,route.count,{}});
        for(const auto index:route.buffers)if(supported[index]&&!path.buffers[index].mixIn())target.buffers.push_back(index);
        if(target.buffers.size()!=route.buffers.size())
            notices.emplace_back("AudioPath: an unsupported input buffer is disconnected");
    }
    if(std::any_of(hasFileOutput.begin(),hasFileOutput.end(),[](bool present){return present;})){
        std::vector<std::size_t> buffers;
        std::vector<bool> seen(path.buffers.size());
        const auto include=[&](std::size_t buffer){
            if(!seen[buffer]){seen[buffer]=true;buffers.push_back(buffer);}
        };
        // Directly routed buffers follow authored route order. Then follow Sends
        // in effect order to enumerate the reachable mix-in buffers.
        for(const auto& route:result.routes)for(auto buffer:route.buffers)include(buffer);
        for(std::size_t at=0;at<buffers.size();++at)
            for(const auto& effect:result.buffers[buffers[at]].effects)
                if(const auto* send=std::get_if<engine::AudioSend>(&effect))include(send->destination);
        if(fileOutput.issue.empty())for(std::size_t i=0;i<seen.size();++i)
            if(hasFileOutput[i]&&!seen[i]){fileOutput.issue="A FileOutput buffer is disconnected";break;}
        if(fileOutput.issue.empty()){
            for(auto buffer:buffers)for(auto& effect:result.buffers[buffer].effects)
                if(auto* tap=std::get_if<engine::AudioFileOutput>(&effect))tap->index=fileOutput.buffers++;
            fileOutput.pathKey=14695981039346656037ULL;
            for(auto byte:source.encode())fileOutput.pathKey=(fileOutput.pathKey^byte)*1099511628211ULL;
        }else notices.push_back("AudioPath: "+fileOutput.issue);
    }
    auto plan=engine::AudioPathPlan::compile(std::move(result));
    plan.fileOutput=std::move(fileOutput);
    return std::make_shared<const engine::AudioPathPlan>(std::move(plan));
}
}
std::shared_ptr<const engine::AudioPathPlan> prepareAudioPath(const formats::Chunk& source,std::vector<std::string>& notices) {
    return prepareAudioPathWithParameters(source,notices,{},music::TempoMap{});
}
namespace {
struct AlignedPatternEntry {
    music::Tick start,origin,request;
    std::uint32_t groups;
    const dm::SegmentView& parent;
    const formats::Chunk& parentRoot;
};

std::optional<music::Tick> firstPatternEnter(const formats::Chunk& root,const dm::SegmentView& view,
    music::Tick minimum,music::Tick limit,std::uint32_t groups){
    std::optional<music::Tick> first;
    for(const auto& track:view.tracks){
        if(track.classId!=dm::patternTrackClass||!(track.groups&groups)||
           !(dm::trackFlags(root,track.index)&dm::trackPlayEnabled))continue;
        const auto style=dm::inspectStyle(dm::patternTrackAt(root,track.index));
        if(style.patterns.empty())continue;
        const auto& pattern=style.patterns.front();
        const auto length=dm::stylePatternLength(pattern.settings.meter,pattern.settings.measures);
        for(const auto& ref:pattern.parts){
            const auto& part=style.parts.at(ref.part);
            const auto period=dm::stylePatternLength(part.meter,part.measures);
            for(const auto& point:part.switchPoints){
                if(!point.enter)continue;
                const auto local=dm::styleGridTime(part.meter,point.grid);
                if(local<0||local>=period||local>=length)continue;
                const auto phrase=minimum/length*length;
                auto at=phrase+local;
                if(at<minimum)at+=((minimum-at+period-1)/period)*period;
                if(at>=phrase+length)at=phrase+length+local;
                if(at<limit&&(!first||at<*first))first=at;
            }
        }
    }
    // Keep the ordinary Marker Track alignment when it supplies an earlier entry.
    if(first)for(const auto& track:view.markers){
        const auto info=std::ranges::find(view.tracks,track.index,&dm::TrackInfo::index);
        if(!track.issue.empty()||info==view.tracks.end()||!(info->groups&groups))continue;
        for(const auto& marker:track.events)
            if(marker.kind==dm::MarkerKind::enter&&marker.time>=minimum&&marker.time<=*first)return {};
    }
    return first;
}

std::optional<music::HarmonyTimeline> sharedEntryHarmony(const AlignedPatternEntry& entry,std::uint32_t groups){
    const auto& parent=entry.parent;
    const dm::TrackInfo* selected=nullptr;
    for(const auto& track:parent.tracks)
        if(track.classId==dm::chordTrackClass&&(track.groups&groups)&&
           (dm::trackFlags(entry.parentRoot,track.index)&dm::trackControlEnabled)&&
           (!selected||track.position<selected->position))selected=&track;
    if(!selected)return {};
    const auto lane=std::ranges::find(parent.chords,selected->index,&dm::ChordTrack::index);
    if(lane==parent.chords.end())return {};
    const auto meter=dm::trackMeter(parent,selected->index);
    music::HarmonyTimeline harmony{lane->key,{}};
    for(const auto& chord:lane->events)
        if(chord.time>=0&&chord.time<parent.length)
            harmony.changes.push_back({meter.boundaryAtOrBefore(chord.time,music::Pulse::beat)-entry.origin,chord.harmony});
    if(harmony.changes.empty())return {};
    std::stable_sort(harmony.changes.begin(),harmony.changes.end(),[](const auto& a,const auto& b){return a.time<b.time;});
    // The first controlling chord seeds the aligned entry when no earlier chord exists.
    harmony.changes.front().time=std::min(harmony.changes.front().time,entry.start);
    return harmony;
}

class Preparation {
public:
    Preparation(PlaybackCatalog catalog,engine::PlaybackSettings options,const formats::Chunk* defaultAudioPath,double sampleRate=0,
                bool transitionPickups=false,bool auditionPatternDisplays=false,PatternAuditionContext patternAudition={},
                bool auditionStyleTracks=false,
                std::span<const std::vector<project::DocumentSnapshot>> referenceProjects={},
                const AppliedStyleSeeds* appliedStyleSeeds=nullptr)
        :containers(catalog),catalog_(catalog),referenceProjects_(referenceProjects),
         options_(std::move(options)),defaultAudioPath_(defaultAudioPath),
         dlsQueries_(softwareDlsQueries(sampleRate)),transitionPickups_(transitionPickups),
         auditionPatternDisplays_(auditionPatternDisplays),patternAudition_(patternAudition),auditionStyleTracks_(auditionStyleTracks),
         appliedStyleSeeds_(appliedStyleSeeds){}
    project::ContainerResolver containers;
    const project::DocumentSnapshot* auditionScope=nullptr;
    std::vector<std::string> notices;
    std::vector<std::filesystem::path> externalFiles;
    void collectContainerFiles() {
        const auto append=[&](const auto& resolver){
            const auto& files=resolver.externalFiles();
            externalFiles.insert(externalFiles.end(),files.begin(),files.end());
        };
        append(containers);
        for(const auto& [scope,resolver]:referenceContainers_)append(resolver);
    }
    PatternPlaybackVariations patternVariations;
    PatternAuditionHistory patternAuditionHistory;
    PatternLoopDisplays patternLoopDisplays;
    std::optional<dm::ChordMapView> compositionMap(const project::DocumentSnapshot& source,
        const dm::SegmentView& view,const dm::TrackInfo& signpost) {
        const auto& root=source.root();
        const auto mapRefs=dm::inspectStyleReferences(root,dm::Kind::chordMap);
        const dm::TimedStyleReference* mapRef=nullptr;
        std::uint32_t mapPosition=0;
        for(const auto& track:view.tracks)if(track.classId==dm::chordMapTrackClass&&
            (track.groups&signpost.groups)&&(dm::trackFlags(root,track.index)&dm::trackControlEnabled)){
            const auto found=std::find_if(mapRefs.begin(),mapRefs.end(),[&](const auto& ref){
                return ref.track==track.index&&ref.time==0&&ref.source.assigned();
            });
            if(found!=mapRefs.end()&&(!mapRef||track.position<mapPosition)){
                mapRef=&*found;mapPosition=track.position;
            }
        }
        if(!mapRef)return {};
        auditionScope=&source;
        const auto playablePattern=std::any_of(view.tracks.begin(),view.tracks.end(),[&](const auto& track){
            return track.classId==dm::patternTrackClass&&(track.groups&signpost.groups)&&
                (dm::trackFlags(root,track.index)&dm::trackPlayEnabled)&&
                !dm::inspectStyle(dm::patternTrackAt(root,track.index)).patterns.empty();
        });
        if(!playablePattern){
            const auto refs=dm::inspectStyleReferences(root,dm::Kind::style);
            const bool hasStyle=std::any_of(refs.begin(),refs.end(),[&](const auto& ref){
                if(!(ref.groups&signpost.groups)||ref.time>=view.length||!ref.source.assigned()||
                    !(dm::trackFlags(root,ref.track)&dm::trackPlayEnabled))return false;
                const auto& style=resolveSource(source,dm::Kind::style,ref.source.identity,ref.source.filename,ref.source.name,"Style Track");
                const auto content=dm::inspectStyle(style.root());
                return std::any_of(content.patterns.begin(),content.patterns.end(),[](const auto& pattern){return !pattern.isMotif();});
            });
            if(!hasStyle)return {};
        }
        const auto& map=mapRef->source;
        return dm::inspectChordMap(resolveSource(source,dm::Kind::chordMap,map.identity,map.filename,map.name,"Chordmap Track").root());
    }
    std::shared_ptr<engine::SegmentPlayback> segment(const project::DocumentSnapshot& source,const WaveVariations& variation,
        bool primary=false,const AlignedPatternEntry* entry=nullptr) {
        const auto* root=&source.root();
        if(std::any_of(stack_.begin(),stack_.end(),[&](const auto* doc){return &doc->root()==root;}))
            throw std::runtime_error("SegmentRef dependency cycle");
        if(stack_.size()>=8)throw std::runtime_error("SegmentRef dependency depth exceeds eight Segments");
        std::vector<const formats::Chunk*> key{root};
        for(const auto* parent:stack_)if(dm::embeddedContainer(parent->root()))key.push_back(&parent->root());
        if(!primary&&!entry)if(const auto found=cache_.find(key);found!=cache_.end())return found->second;
        stack_.push_back(&source);
        auto view=dm::inspectSegment(*root);
        if(view.primaryTempoTrack&&(dm::trackFlags(*root,*view.primaryTempoTrack)&dm::trackClockTime)){
            // TempoMap is indexed in whole score ticks. Integrate each
            // millisecond interval at the preceding tempo before rounding.
            long double position=0;
            auto previous=music::Tick{};
            auto bpm=music::Tempo{}.bpm;
            std::vector<music::Tempo> converted;
            for(auto tempo:view.tempos){
                position+=(tempo.time-previous)*static_cast<long double>(bpm)*music::clocksPerQuarter/60000.0L;
                previous=tempo.time;
                bpm=tempo.bpm;
                tempo.time=std::llround(position);
                if(!converted.empty()&&converted.back().time==tempo.time)converted.back()=tempo;
                else converted.push_back(tempo);
            }
            view.tempos=std::move(converted);
        }
        const auto catalog=catalogFor(source);
        auto sounds=segmentDls(view,source.path(),catalog,lookup(),&dlsQueries_);
        notices.insert(notices.end(),sounds.notices.begin(),sounds.notices.end());
        externalFiles.insert(externalFiles.end(),sounds.externalFiles.begin(),sounds.externalFiles.end());
        auto material=std::make_shared<engine::SegmentPlayback>();
        const auto* audioPath=primary?dm::enabledEmbeddedAudioPath(*root):dm::embeddedAudioPath(*root);
        if(!audioPath&&primary)audioPath=defaultAudioPath_;
        auto parameters=dm::parameterPlayback(*root,view,audioPath);
        if(audioPath)material->audioPath=prepareAudioPathWithParameters(*audioPath,notices,parameters.echo,music::TempoMap(view.tempos));
        else if(!parameters.echo.empty())notices.emplace_back("AudioPath: Echo automation requires a playback AudioPath");
        material->sourceKey=playbackDocumentKey(*root,source.path());
        if(!source.path().empty()&&std::ranges::any_of(catalog,[&](const auto& peer){
            return peer.kind()==dm::Kind::segment&&peer.path()!=source.path()&&identity(peer)==identity(source);
        }))material->sourceKey="path:"+source.path().lexically_normal().generic_string();
        material->name=dm::documentName(*root);
        if(material->name==dm::kindName(source.kind())&&!source.path().empty())material->name=source.path().stem().string();
        const bool preparePickups=primary&&(transitionPickups_||(view.resolution&dm::triggerAfterPrepare));
        auto expression=view.noteExpressions.begin();
        for(const auto& note:view.notes){
            if(preparePickups&&note.note.time<0)material->pickupNotes.push_back(material->notes.size());
            if(expression!=view.noteExpressions.end()&&expression->track==note.track&&expression->index==note.index){
                material->noteExpressions.push_back({material->notes.size(),expression->points});
                ++expression;
            }
            material->notes.push_back(note.note);
        }
        for(const auto& sourceCurve:view.curves)if(sourceCurve.supported){
            auto curve=sourceCurve.curve;
            const auto controller=curve.controller;
            // These Sequence curves hold their last value until another event
            // or an invalidating cut. Reset Duration limits the cut window.
            curve.resetOnCutOnly=controller.type==3||(controller.type==4&&controller.data==11);
            material->curves.push_back(curve);
        }
        material->tempos=view.tempos;material->length=view.length;material->settings=options_;
        switch(view.resolution&dm::segmentBoundaryMask){
            case dm::triggerGrid:material->settings.boundaryStop=engine::StopMode::grid;break;
            case dm::triggerBeat:material->settings.boundaryStop=engine::StopMode::beat;break;
            case dm::triggerBar:material->settings.boundaryStop=engine::StopMode::measure;break;
            case dm::triggerSegmentEnd:material->settings.boundaryStop=engine::StopMode::end;break;
            default:material->settings.boundaryStop=engine::StopMode::immediate;break;
        }
        material->authoredStart=view.playbackMusicStart();
        material->chordTracks=dm::segmentHarmonyTracks(view);
        material->otherControlTracks=!view.mutes.empty();
        if(!primary)material->settings.countInBars=0;
        material->settings.loopStart=view.loopStart;material->settings.loopEnd=view.loopEnd;
        material->settings.repeats=view.repeats;
        material->settings.referenceLength=view.playbackReferenceLength();
        material->settings.clockTime=view.clockLoop;
        material->settings.referenceStart=view.referenceStart;
        material->settings.referenceLoopStart=view.referenceLoopStart;
        material->settings.referenceLoopEnd=view.referenceLoopEnd;
        if(view.reversedClockLoop()){
            material->settings.repeats=0;
            material->settings.referenceLoopStart=0;
            material->settings.referenceLoopEnd=0;
            notices.emplace_back("Clock Time Looping is skipped because Start is at or after End.");
        }
        if(!view.clockLoop&&view.repeats&&view.loopEnd>0&&view.loopStart>=view.loopEnd&&view.loopStart<=view.length){
            // Retain the saved bounds for editing and use one pass for playback.
            material->settings.repeats=0;
            material->settings.loopStart=0;
            material->settings.loopEnd=0;
            notices.emplace_back("Music Time Looping is skipped because Start is at or after End.");
        }
        std::vector<const dm::TrackInfo*> meterTracks;
        for(const auto& track:view.tracks)if(track.classId==dm::meterTrackClass&&track.groups)meterTracks.push_back(&track);
        std::stable_sort(meterTracks.begin(),meterTracks.end(),[](auto a,auto b){return a->position<b->position;});
        for(const auto* track:meterTracks){
            engine::GroupedMeterTrack meter{track->groups,{}};
            for(const auto& item:view.meterEvents)if(item.track==track->index)meter.events.push_back(item.meter);
            if(meter.events.empty())continue;
            try{(void)music::MeterMap(meter.events);material->meterTracks.push_back(std::move(meter));}
            catch(const std::runtime_error& e){notices.push_back(std::string("Time Signature Track: ")+e.what());}
        }
        const auto explicitMeters=material->meterTracks.size();
        if(explicitMeters)material->settings.meters=material->meterTracks.front().events;
        material->samples=std::move(sounds.samples);material->routes=std::move(sounds.routes);
        material->midi=view.midi;material->channels=dm::bandChannels(view.bands);
        const auto articulations=dm::sequenceArticulationMidi(view.articulations);
        material->midi.insert(material->midi.end(),articulations.begin(),articulations.end());
        material->playMarkers=dm::markerTimes(view,dm::MarkerKind::play);material->mutes=dm::muteRoutes(view);
        std::vector<std::pair<std::uint32_t,music::CommandLane>> commands;
        for(const auto& track:view.commands){
            const auto info=std::find_if(view.tracks.begin(),view.tracks.end(),[&](const auto& item){return item.index==track.index;});
            if(!track.issue.empty()){notices.push_back("Command Track: "+track.issue);continue;}
            if(info==view.tracks.end()||!info->groups||track.events.empty())continue;
            auto& lane=commands.emplace_back(info->position,music::CommandLane{info->groups,{}}).second;
            for(const auto& event:track.events)lane.events.push_back({event.time,event.command,event.groove,event.range,event.repeat});
        }
        std::stable_sort(commands.begin(),commands.end(),[](const auto& a,const auto& b){return a.first<b.first;});
        for(auto& [position,track]:commands){(void)position;material->commandTracks.push_back(std::move(track));}
        prepareStyles(source,view,*material,variation);
        preparePatterns(source,view,*material,primary,preparePickups,entry);
        PatternWaveVariations patterns;
        for(const auto& track:material->styleTracks)for(const auto& binding:track.bindings)for(const auto& pattern:binding.patterns)
            for(const auto& channel:pattern.variations)patterns[{channel.pchannel,track.groups}]|=channel.mask;
        for(const auto& snapshot:material->variationSnapshots)
            for(const auto& channel:snapshot.channels)patterns[{channel.pchannel,1}]|=channel.mask;
        auto waves=segmentWaves(*root,source.path(),catalog,variation,lookup(),patterns);
        material->waves=std::move(waves.clips);
        notices.insert(notices.end(),waves.notices.begin(),waves.notices.end());
        externalFiles.insert(externalFiles.end(),waves.externalFiles.begin(),waves.externalFiles.end());
        material->velocityTools=std::move(parameters.tools);
        material->instrumentAutomation=std::move(parameters.instruments);
        for(const auto& text:parameters.notices)notices.push_back("ToolGraph / Param Track: "+text);
        for(const auto& track:view.lyrics){
            if(!track.issue.empty())notices.push_back("Lyric Track: "+track.issue);
            for(const auto& lyric:track.events)material->lyrics.push_back({lyric.time,lyric.text});
        }
        prepareScripts(source,view,*material);
        for(const auto& track:view.markers){
            if(!track.issue.empty()){notices.push_back("Marker Track: "+track.issue);continue;}
            const auto info=std::find_if(view.tracks.begin(),view.tracks.end(),[&](const auto& t){return t.index==track.index;});
            if(info==view.tracks.end()||!info->groups||track.events.empty())continue;
            auto& lane=material->launchMarkers.emplace_back(engine::GroupedLaunchMarkers{info->groups,{},{}});
            for(const auto& event:track.events)
                (event.kind==dm::MarkerKind::play?lane.play:lane.enter).push_back(event.time);
        }
        if(entry)material->launchMarkers.push_back({entry->groups,{}, {entry->start}});
        for(const auto& track:view.mutes)if(!track.issue.empty())notices.push_back("Mute Track: "+track.issue);
        for(const auto& track:view.triggers){
            const auto info=std::find_if(view.tracks.begin(),view.tracks.end(),[&](const auto& t){return t.index==track.index;});
            if(info==view.tracks.end()||!info->groups)continue;
            if(!track.issue.empty()||track.flags){notices.push_back("SegmentRef Track: "+(track.issue.empty()?std::string("Unsupported track flags"):track.issue));continue;}
            bool clockTime=false;
            try {
                const auto config=dm::trackFlags(*root,track.index);
                if(!(config&dm::trackPlayEnabled))continue;
                clockTime=(config&dm::trackClockTime)!=0;
            }catch(const std::exception& e){notices.push_back(std::string("SegmentRef Track: ")+e.what());continue;}
            for(const auto& event:track.events){
                if(!event.issue.empty()){notices.push_back("SegmentRef: "+event.issue);continue;}
                if(event.time>=view.length||!event.reference||((event.itemFlags&dm::triggerMotif)&&event.motif.empty()))continue;
                const bool secondary=event.playFlags&dm::triggerSecondary,control=event.playFlags&dm::triggerControl;
                if((event.playFlags&~dm::supportedTriggerPlayFlags)||(event.itemFlags&~dm::triggerMotif)||(control&&!secondary)){
                    notices.emplace_back("SegmentRef unsupported launch flags are saved for later playback support");continue;
                }
                const auto role=control?engine::TriggerRole::control:secondary?engine::TriggerRole::secondary:engine::TriggerRole::primary;
                const auto meterEnd=material->meterTracks.begin()+explicitMeters;
                const auto meter=std::find_if(material->meterTracks.begin(),meterEnd,
                    [&](const auto& meter){return (meter.groups&info->groups)!=0;});
                const project::DocumentSnapshot* target=nullptr;
                std::optional<dm::StyleView> style;
                auto match=SIZE_MAX;
                const auto loadTarget=[&]{
                    try{target=&resolve(event,source);}
                    catch(const std::runtime_error& e){
                        if(!source.projectFileId()||!event.reference->projectFileId())throw;
                        notices.emplace_back(e.what());
                        return false;
                    }
                    if(!(event.itemFlags&dm::triggerMotif))return true;
                    style=dm::inspectStyle(target->root());
                    for(std::size_t i=0;i<style->patterns.size();++i)if(style->patterns[i].isMotif()&&style->patterns[i].name==event.motif){
                        if(match!=SIZE_MAX)throw std::runtime_error("Ambiguous SegmentRef Motif name");match=i;
                    }
                    if(match==SIZE_MAX)throw std::runtime_error("SegmentRef Motif is missing from the referenced Style");
                    return true;
                };
                auto flags=event.playFlags;
                if((flags&dm::triggerDefault)&&!loadTarget())continue;
                auto timing=engine::LaunchBoundary::immediate;
                std::optional<engine::LaunchAlignment> alignment;
                std::optional<engine::LaunchInvalidation> invalidation;
                try{
                    if(flags&dm::triggerDefault){
                        if(flags&(dm::segmentBoundaryMask|dm::triggerAlign|dm::validStartMask))
                            throw std::runtime_error("Default cannot be combined with another boundary");
                        const auto saved=style?dm::motifPlaybackResolution(
                            style->patterns[match].motif.value_or(dm::StyleMotifSettings{}).resolution,view.resolution):
                            formats::read32(target->root().find("segh")->data,20);
                        (void)segmentLaunchBoundary(saved);
                        flags=(flags&~dm::triggerDefault)|(saved&(dm::segmentTimingMask|dm::triggerUseAudioPath));
                        if(!(flags&dm::segmentInvalidationMask))flags|=saved&dm::segmentInvalidationMask;
                    }
                    alignment=segmentLaunchAlignment(flags);
                    if(!alignment)timing=segmentLaunchBoundary(flags);
                    if(timing==engine::LaunchBoundary::queue&&secondary)
                        throw std::runtime_error("Secondary Queue needs a preceding playback instance; Segment References do not specify one");
                    if(role!=engine::TriggerRole::secondary)invalidation=segmentLaunchInvalidation(flags);
                }catch(const std::runtime_error& e){notices.push_back(std::string("SegmentRef: ")+e.what());continue;}
                const auto [time,boundary]=alignment?
                    std::pair<std::optional<music::Tick>,engine::LaunchBoundary>{std::max<music::Tick>(0,event.time),timing}:
                    launchTime(event.time,flags,timing,view,*info,meter==meterEnd?nullptr:&*meter);
                if(!time)continue;
                if(!target&&!loadTarget())continue;
                if(++triggerCount_>4096)throw std::runtime_error("SegmentRef dependency event capacity exceeded");
                music::Tick start=0;
                std::shared_ptr<const engine::SegmentPlayback> child;
                if(style){
                    StylePreviewOptions options;options.groups=info->groups;options.followPerformanceHarmony=true;
                    options.harmony=dm::segmentHarmony(view,*time,info->groups);
                    options.tempo=music::TempoMap(view.tempos).bpmAt(*time);
                    StyleVariationState state(0x53454754u);
                    auto motif=previewStylePattern(*target,match,catalogFor(*target),options,state,lookup(),&dlsQueries_);
                    motif.playback.settings.speed=options_.speed;start=motif.start;
                    motif.playback.tempoProvidesControl=false;
                    motif.playback.name=dm::documentName(target->root())+" / "+event.motif;
                    motif.playback.sourceKey=material->sourceKey+"/motif:"+playbackDocumentKey(target->root(),target->path())+":"+event.motif+":"+std::to_string(*time);
                    motif.playback.settings.metronome=options_.metronome;
                    motif.playback.settings.voiceLimit=options_.voiceLimit;
                    motif.playback.settings.soundFont=options_.soundFont;
                    notices.insert(notices.end(),motif.notices.begin(),motif.notices.end());
                    externalFiles.insert(externalFiles.end(),motif.externalFiles.begin(),motif.externalFiles.end());
                    child=std::make_shared<const engine::SegmentPlayback>(std::move(motif.playback));
                }else{
                    std::optional<AlignedPatternEntry> patternEntry;
                    // Authored musical Secondary Triggers use the owner's bar phase.
                    if(primary&&role==engine::TriggerRole::secondary&&!clockTime&&alignment&&
                       alignment->anchor==engine::LaunchBoundary::measure&&alignment->entry==engine::ValidStart::beat&&
                       !alignment->playMarker){
                        const auto targetView=dm::inspectSegment(target->root());
                        const auto map=dm::trackMeter(view,info->index);
                        const auto minimum=targetView.playbackMusicStart()+*time-map.measureStart(*time);
                        const auto origin=*time-minimum;
                        if(!targetView.clockLoop&&!targetView.referenceLength){
                            try{
                                if(const auto enter=firstPatternEnter(target->root(),targetView,minimum,
                                    std::min(targetView.length,view.length-origin),info->groups)){
                                    patternEntry.emplace(AlignedPatternEntry{*enter,origin,*time-origin,info->groups,view,*root});
                                    alignment->preferEnter=true;
                                }
                            }catch(const std::runtime_error& e){notices.emplace_back(std::string("Pattern Enter: ")+e.what());}
                        }
                    }
                    child=segment(*target,{1,variation.randomizationSeed},false,patternEntry?&*patternEntry:nullptr);
                    start=child->authoredStart;
                }
                if(!child->settings.clockTime&&(start<0||start>=child->length)){notices.emplace_back("SegmentRef target starts at or after its end");continue;}
                if(control&&(event.itemFlags&dm::triggerMotif))
                    notices.emplace_back("SegmentRef Control Secondary Motif has no controlling track and plays as Secondary.");
                material->triggers.push_back({*time,start,std::move(child),role,boundary,info->groups,bool(flags&dm::triggerUseAudioPath),alignment,!style,invalidation,clockTime});
            }
        }
        stack_.pop_back();
        if(!entry)cache_[std::move(key)]=material;
        return material;
    }
private:
    PlaybackCatalog catalogFor(const project::DocumentSnapshot& owner) const {
        for(const auto& group:referenceProjects_)
            if(std::ranges::any_of(group,[&](const auto& source){
                return &source.root()==&owner.root()||(!owner.path().empty()&&source.path()==owner.path());
            }))return group;
        return catalog_;
    }
    project::ContainerResolver& containersFor(const project::DocumentSnapshot& owner) {
        const auto catalog=catalogFor(owner);
        if(catalog.data()==catalog_.data())return containers;
        return referenceContainers_.try_emplace(catalog.data(),catalog).first->second;
    }
    ScopedLookup lookup() {
        return [this](dm::Kind type,const dm::ObjectDescriptor& ref,const std::filesystem::path& base)
            ->const project::DocumentSnapshot* {
            for(auto i=stack_.rbegin();i!=stack_.rend();++i)
                if(const auto* match=containersFor(**i).dependency(**i,type,ref,base))return match;
            return auditionScope?containersFor(*auditionScope).dependency(*auditionScope,type,ref,base):nullptr;
        };
    }
    void prepareScripts(const project::DocumentSnapshot& owner,const dm::SegmentView& view,engine::SegmentPlayback& material) {
        std::vector<std::pair<const dm::TrackInfo*,const dm::ScriptTrack*>> tracks;
        for(const auto& track:view.scripts){
            const auto info=std::find_if(view.tracks.begin(),view.tracks.end(),[&](const auto& t){return t.index==track.index;});
            if(info==view.tracks.end()||!info->groups)continue;
            if(!track.issue.empty()||track.referenceTime){
                notices.push_back("Script Track: "+(track.issue.empty()?std::string("Reference-time delivery is retained for later playback"):track.issue));
                continue;
            }
            if(!(dm::trackFlags(owner.root(),track.index)&dm::trackPlayEnabled))continue;
            tracks.emplace_back(&*info,&track);
        }
        std::stable_sort(tracks.begin(),tracks.end(),[](const auto& a,const auto& b){return a.first->position<b.first->position;});
        for(const auto& [info,track]:tracks)for(const auto& event:track->events){
            if(event.issue.empty()&&!event.reference&&event.routine.empty())continue;
            if(event.time<0||event.time>=view.length){
                notices.emplace_back("Script Track: event outside the playable Segment range");
                continue;
            }
            engine::ScriptCue cue{event.time,event.logical,engine::ScriptCueTiming::atTime,info->groups,{},event.routine,event.issue};
            if(event.timing==dm::scriptPrepare)cue.timing=engine::ScriptCueTiming::prepare;
            else if(event.timing==dm::scriptQueue)cue.timing=engine::ScriptCueTiming::queue;
            else if(event.timing!=dm::scriptAtTime)cue.issue="Unsupported Script Track delivery flags";
            if(cue.issue.empty())try{
                if(!event.reference||event.routine.empty())throw std::runtime_error("Assign a Script and routine");
                const auto& ref=*event.reference;
                const auto& script=resolveSource(owner,dm::Kind::script,ref.identity,ref.filename,ref.name,"Script Track");
                const auto* key=&script.root();
                auto found=scriptTargets_.find(key);
                if(found==scriptTargets_.end()){
                    const auto catalog=catalogFor(owner);
                    auto& scriptCatalog=scriptCatalogs_[catalog.data()];
                    if(!scriptCatalog)scriptCatalog=std::make_shared<const std::vector<project::DocumentSnapshot>>(catalog.begin(),catalog.end());
                    auto target=std::make_shared<const ScriptTrackTarget>(script,scriptCatalog);
                    found=scriptTargets_.emplace(key,std::move(target)).first;
                }
                cue.target=found->second;
                cue.canAffectAudio=found->second->session.canAffectAudio(cue.routine);
            }catch(const std::exception& e){cue.issue=e.what();}
            material.scripts.push_back(std::move(cue));
        }
    }
    static void appendPatternCurves(const dm::StyleView& style,const dm::StylePattern& pattern,
        const StylePreview& phrase,music::Tick begin,std::uint32_t groups,std::vector<music::Curve>& curves,
        std::set<std::string>& issues,std::span<const std::uint32_t> loopMasks,
        std::vector<engine::LoopVariationEvent>& loopCurves) {
        for(std::size_t i=0;i<pattern.parts.size();++i){
            const auto mask=phrase.variations[i];
            if(!mask)continue;
            const auto& reference=pattern.parts[i];
            const auto& part=style.parts.at(reference.part);
            const auto& changes=phrase.partVariationChanges[i];
            const auto loopMask=i<loopMasks.size()?loopMasks[i]:0;
            auto eligible=loopMask?loopMask:mask;
            for(const auto& change:changes)eligible|=change.mask;
            const auto partLength=dm::stylePatternLength(part.meter,part.measures);
            for(const auto& source:part.curves){
                if(!(source.variations&eligible))continue;
                auto curve=source.curve;
                curve.channel=reference.pchannel.value_or(reference.logicalPart);
                curve.groups=groups;
                if(!music::supportedCurve(curve)){
                    issues.insert("Unsupported controller curve was omitted.");
                    continue;
                }
                const auto grid=curve.time-curve.offset;
                if(grid< -partLength||grid>=partLength)continue;
                const auto start=curve.time;
                for(music::Tick base=0;base<phrase.playback.length&&base+grid<phrase.playback.length&&
                    base+start<phrase.playback.length;base+=partLength){
                    const auto active=loopMask?loopMask:patternVariationAt(mask,changes,base+start);
                    if(!(source.variations&active))continue;
                    curve.time=begin+base+start;
                    if(curve.time+curve.duration<0)continue;
                    if(curves.size()==1000000)throw std::runtime_error("Pattern Track curve capacity exceeded");
                    if(loopMask&&(source.variations&loopMask)!=loopMask)
                        loopCurves.push_back({curves.size(),{static_cast<std::uint32_t>(i),source.variations&loopMask}});
                    // Keep the original duration so a curve clipped at the Segment end retains its shape.
                    curves.push_back(curve);
                }
            }
        }
    }
    static void appendPatternChoices(const StylePreview& phrase,music::Tick begin,
        std::vector<PatternVariationPoint>& choices,std::size_t& count){
        auto current=phrase.variations;
        std::map<music::Tick,std::vector<std::pair<std::size_t,std::uint32_t>>> changes;
        for(std::size_t i=0;i<phrase.partVariationChanges.size();++i)
            for(const auto& change:phrase.partVariationChanges[i])
                changes[change.time].emplace_back(i,change.mask);
        const auto record=[&](music::Tick time){
            if(!choices.empty()&&choices.back().time==time){
                choices.back().masks=current;
                return;
            }
            if(!choices.empty()&&choices.back().masks==current)return;
            if(current.size()>1000000-count)
                throw std::runtime_error("Pattern Track Variation capacity exceeded");
            count+=current.size();
            choices.push_back({time,current});
        };
        record(begin);
        for(const auto& [time,updates]:changes){
            for(const auto& [ref,mask]:updates)current[ref]=mask;
            record(begin+time);
        }
    }
    void preparePatterns(const project::DocumentSnapshot& source,const dm::SegmentView& view,
        engine::SegmentPlayback& material,bool primary,bool preparePickups,const AlignedPatternEntry* entry) {
        constexpr std::size_t noteCapacity=1000000;
        const bool auditionDisplays=primary&&auditionPatternDisplays_;
        for(const auto& track:view.tracks){
            if(track.classId!=dm::patternTrackClass||!track.groups)continue;
            try{
                if(!(dm::trackFlags(source.root(),track.index)&dm::trackPlayEnabled))continue;
                const auto style=dm::inspectStyle(dm::patternTrackAt(source.root(),track.index));
                const auto& pattern=style.patterns.front();
                const auto length=dm::stylePatternLength(pattern.settings.meter,pattern.settings.measures);
                if(pattern.parts.empty()||(!auditionDisplays&&std::none_of(pattern.parts.begin(),pattern.parts.end(),[&](const auto& part){
                    const auto& events=style.parts.at(part.part);
                    return !events.notes.empty()||!events.curves.empty();
                })))continue;
                if(view.length>0&&(view.length-1)/length>=static_cast<music::Tick>(noteCapacity))
                    throw std::runtime_error("Too many Pattern repetitions");
                StylePreviewOptions options;
                options.groups=track.groups;
                options.followPerformanceHarmony=true;
                options.filterChordVariations=true;
                options.embeddedPattern=true;
                options.auditionPatternDisplays=auditionDisplays;
                options.auditionPartFocused=patternAudition_.partFocused;
                options.harmony=dm::segmentHarmony(view,0,track.groups);
                if(entry&&(entry->groups&track.groups)){
                    const auto shared=sharedEntryHarmony(*entry,entry->groups&track.groups);
                    if(shared)options.harmony=*shared;
                    else{
                        // Keep the harmony present at the request through the entry beat.
                        const auto meter=dm::trackMeter(view,track.index);
                        const auto nextBeat=meter.boundaryAtOrAfter(entry->start+1,music::Pulse::beat);
                        std::erase_if(options.harmony.changes,[&](const auto& change){
                            return change.time>entry->request&&change.time<nextBeat;
                        });
                    }
                    options.sharedEntryChord=shared.has_value();
                    options.followPerformanceHarmony=false;
                }
                std::vector<std::uint32_t> orderedChoices;
                std::vector<music::VariationHistory> auditionOrder;
                std::vector<std::uint32_t> switchChoices(pattern.parts.size());
                std::vector<std::uint32_t> loopMasks;
                const auto choiceKey=[&](std::size_t index){
                    const auto& ref=pattern.parts[index];
                    return std::tuple(track.index,index,style.parts.at(ref.part).identity,ref.pchannel.value_or(ref.logicalPart));
                };
                if(auditionDisplays){
                    orderedChoices.resize(pattern.parts.size());
                    auditionOrder.resize(pattern.parts.size());
                    if(patternAudition_.previous&&(!pattern.resetVariationOnPlay||patternAudition_.continuing))
                        for(std::size_t i=0;i<orderedChoices.size();++i){
                            const auto found=patternAudition_.previous->find(choiceKey(i));
                            if(found!=patternAudition_.previous->end()&&found->second.mode==pattern.parts[i].variationMode){
                                orderedChoices[i]=found->second.selection.last;
                                auditionOrder[i]=found->second.selection;
                            }
                        }
                    options.orderedPatternChoices=orderedChoices;
                    if(material.settings.repeats){
                        for(const auto& ref:pattern.parts)loopMasks.push_back(patternLoopMask(style.parts.at(ref.part),ref));
                        options.patternLoopMasks=loopMasks;
                    }
                }
                StyleVariationState state(0x50415454u^track.position^(auditionDisplays?patternAudition_.seed:0u));
                std::vector<music::Note> notes;
                std::vector<music::Curve> curves;
                std::vector<engine::HarmonicNote> harmonic;
                std::vector<std::size_t> pickups,tails;
                std::vector<engine::LoopVariationEvent> loopNotes,loopCurves;
                std::vector<PatternVariationPoint> choices;
                std::size_t choiceCount=0;
                std::set<std::string> issues;
                std::vector<music::VariationHistory> launchOrder;
                for(music::Tick begin=0;begin<view.length;begin+=length){
                    options.harmonyOrigin=begin;
                    if(entry&&(entry->groups&track.groups)&&entry->start>=begin&&entry->start<begin+length){
                        options.enterTime=entry->start-begin;
                        options.variationOrigin=entry->start;
                    }else{
                        options.enterTime.reset();
                        options.variationOrigin.reset();
                    }
                    options.durationLimit=view.length-begin;
                    options.holdPatternAudition=begin!=0||patternAudition_.continuing;
                    options.includePartPickups=begin==0&&preparePickups;
                    options.includePartTail=primary&&!view.clockLoop&&!view.referenceLength&&!view.repeats&&
                        begin+length==view.length;
                    auto phrase=stylePhrase(style,0,options,state,switchChoices,auditionOrder);
                    if(!begin&&auditionDisplays){
                        std::copy(phrase.variations.begin(),phrase.variations.end(),orderedChoices.begin());
                        launchOrder=auditionOrder;
                    }
                    const auto& playback=phrase.playback;
                    if(notes.size()+playback.notes.size()>noteCapacity)
                        throw std::runtime_error("Pattern Track note capacity exceeded");
                    for(auto item:playback.harmonicNotes){
                        item.index+=material.notes.size()+notes.size();
                        harmonic.push_back(item);
                    }
                    const auto baseIndex=material.notes.size()+notes.size();
                    for(auto item:phrase.loopNotes){
                        item.index+=notes.size();
                        loopNotes.push_back(item);
                    }
                    for(auto index:playback.pickupNotes)pickups.push_back(baseIndex+index);
                    for(auto index:playback.patternTailNotes)tails.push_back(baseIndex+index);
                    for(std::size_t i=0;i<playback.notes.size();++i){
                        auto note=playback.notes[i];
                        const bool tail=std::ranges::binary_search(playback.patternTailNotes,i);
                        if(!tail&&note.time+note.duration>playback.length)
                            note.duration=playback.length-note.time;
                        note.time+=begin;note.logicalTime+=begin;
                        notes.push_back(note);
                    }
                    appendPatternCurves(style,pattern,phrase,begin,track.groups,curves,issues,loopMasks,loopCurves);
                    for(auto& message:phrase.notices)issues.insert(std::move(message));
                    if(auditionDisplays)appendPatternChoices(phrase,begin,choices,choiceCount);
                }
                if(std::ranges::any_of(loopMasks,[](auto mask){return mask!=0;})){
                    auto& loops=material.patternLoops;
                    loops.checkpointLoop=patternAudition_.loop;
                    auto& display=patternLoopDisplays.emplace(track.index,std::vector<music::LoopVariations>(loopMasks.size())).first->second;
                    std::vector<std::uint32_t> groupIds(loopMasks.size());
                    for(std::size_t i=0;i<loopMasks.size();++i)if(loopMasks[i]){
                        groupIds[i]=static_cast<std::uint32_t>(loops.groups.size());
                        const auto seed=patternAudition_.seed^track.position^static_cast<std::uint32_t>(i*0x9e3779b9u);
                        display[i]={loopMasks[i],orderedChoices[i],seed,static_cast<music::VariationMode>(pattern.parts[i].variationMode)};
                        loops.groups.push_back(display[i]);
                    }
                    const auto append=[&](auto& target,auto& items,std::size_t offset){
                        for(auto item:items){
                            item.index+=offset;
                            item.member.group=groupIds[item.member.group];
                            target.push_back(item);
                        }
                    };
                    append(loops.notes,loopNotes,material.notes.size());
                    append(loops.curves,loopCurves,material.curves.size());
                }
                material.notes.insert(material.notes.end(),notes.begin(),notes.end());
                material.curves.insert(material.curves.end(),curves.begin(),curves.end());
                material.harmonicNotes.insert(material.harmonicNotes.end(),harmonic.begin(),harmonic.end());
                material.pickupNotes.insert(material.pickupNotes.end(),pickups.begin(),pickups.end());
                material.patternTailNotes.insert(material.patternTailNotes.end(),tails.begin(),tails.end());
                if(auditionDisplays){
                    patternVariations.emplace(track.index,std::move(choices));
                    for(std::size_t i=0;i<orderedChoices.size();++i){
                        const auto& ref=pattern.parts[i];
                        if(ref.variationLock)continue;
                        if(usesPatternAuditionOrder(ref.variationMode)&&i<launchOrder.size()&&launchOrder[i].last){
                            patternAuditionHistory.emplace(choiceKey(i),PatternAuditionChoice{ref.variationMode,launchOrder[i]});
                            continue;
                        }
                        const bool conditioned=hasChordVariationCriteria(style.parts.at(ref.part));
                        const bool forced=!ref.displays.empty()&&std::has_single_bit(ref.displays.front().variations);
                        if(orderedChoices[i]&&
                            ref.variationMode==static_cast<unsigned>(music::VariationMode::sequential)&&
                            (!conditioned||(patternAudition_.partFocused&&!forced)))
                            patternAuditionHistory.emplace(choiceKey(i),PatternAuditionChoice{ref.variationMode,{orderedChoices[i],0}});
                    }
                }
                for(const auto& issue:issues)notices.push_back("Pattern Track: "+issue);
            }catch(const std::exception& e){notices.push_back(std::string("Pattern Track: ")+e.what());}
        }
    }
    void prepareStyles(const project::DocumentSnapshot& source,const dm::SegmentView& view,
        engine::SegmentPlayback& material,const WaveVariations& variation) {
        if(const auto* recipe=source.root().find("LIST","sply")){
            // Generated Sequence owns the notes. Its saved choices still drive synced Waves.
            if(recipe->find("LIST","spvr"))try{
                material.variationSnapshots=std::move(dm::stylePlayerRecipe(source.root())->variations);
            }catch(const std::exception& e){notices.push_back(std::string("StylePlayer Variation: ")+e.what());}
            return;
        }
        std::vector<dm::TimedStyleReference> refs;
        try{refs=dm::inspectStyleReferences(source.root(),dm::Kind::style);}
        catch(const std::exception& e){notices.push_back(std::string("Style Track: ")+e.what());return;}
        std::erase_if(refs,[](const auto& ref){return !ref.source.assigned();});
        std::map<std::size_t,std::uint32_t> positions;
        for(const auto& track:view.tracks)if(track.classId==dm::styleTrackClass)positions.emplace(track.index,track.position);
        std::stable_sort(refs.begin(),refs.end(),[&](const auto& a,const auto& b){
            return std::tuple(positions.at(a.track),a.track,a.time)<std::tuple(positions.at(b.track),b.track,b.time);
        });
        auto previous=SIZE_MAX,displayMeterLane=SIZE_MAX;
        for(auto entry=refs.begin();entry!=refs.end();++entry){
            const auto& ref=*entry;
            if(!ref.groups||ref.time>=view.length||!(dm::trackFlags(source.root(),ref.track)&dm::trackPlayEnabled))continue;
            if(previous!=ref.track){
                material.styleTracks.push_back({ref.groups,{}});material.meterTracks.push_back({ref.groups,{}});previous=ref.track;
            }
            auto& binding=material.styleTracks.back().bindings.emplace_back();
            binding.begin=ref.time;
            binding.seed=0x5354594cu^static_cast<std::uint32_t>(ref.track)^static_cast<std::uint32_t>(ref.time);
            try{
                const auto seed=dm::styleTrackSeed(source.root(),ref.track);
                // The saved Producer Seed is displayed on reopen. Live audition starts
                // using it when the user changes the value or enables the Seed again.
                const bool applied=!appliedStyleSeeds_||stack_.size()!=1||!seed.native||
                    appliedStyleSeeds_->contains({positions.at(ref.track),ref.groups});
                const bool fixed=seed.enabled&&seed.value&&applied;
                if(fixed)binding.seed=seed.value;
                else if(auditionStyleTracks_)binding.seed^=variation.randomizationSeed;
                binding.nativeSeed=seed.native&&fixed;
                const auto& styleDoc=resolveSource(source,dm::Kind::style,ref.source.identity,ref.source.filename,ref.source.name,"Style Track");
                const auto style=dm::inspectStyle(styleDoc.root());
                const dm::BandEvent* localBand=nullptr;
                if(ref.segmentBand){
                    for(const auto& event:view.bands){
                        if(!(event.groups&ref.groups))continue;
                        const auto* guid=dm::bandAt(source.root(),event.address).find("guid");
                        if(guid&&guid->data.size()==16&&formats::readGuid(guid->data,0)==*ref.segmentBand){
                            if(localBand)throw std::runtime_error("Ambiguous Segment Band for the Style reference");
                            localBand=&event;
                        }
                    }
                    if(!localBand)notices.push_back("Style Track: The assigned Segment Band is missing; using the Style Band.");
                }
                const auto next=std::next(entry);
                const auto end=next!=refs.end()&&next->track==ref.track?next->time:view.length;
                std::vector<dm::BandEvent> followingBands;
                for(const auto& event:view.bands)if(&event!=localBand&&(event.groups&ref.groups)&&event.physical>=ref.time&&event.physical<end){
                    followingBands.push_back(event);
                    followingBands.back().groups&=ref.groups;
                }
                const auto prepareBands=[&](std::optional<dm::BandEvent> initial,const std::filesystem::path& owner)
                        ->std::shared_ptr<const engine::SegmentPlayback>{
                    dm::SegmentView lane;
                    if(initial){
                        if(!owner.empty()&&owner!=source.path()){
                            const auto from=std::filesystem::weakly_canonical(owner.parent_path());
                            for(auto& instrument:initial->band.instruments)if(instrument.collection){
                                const auto stored=dm::bandCollection(*instrument.collection).filename;
                                if(stored.empty())continue;
                                auto relative=stored;
                                if(!source.path().empty())relative=project::rebaseRelativeReference(from,
                                    std::filesystem::weakly_canonical(source.path().parent_path()),stored);
                                else if(const auto target=project::resolveReference(owner,stored);target.path)
                                    relative=target.path->generic_string();
                                if(relative!=stored)instrument.collection->find("file")->data=formats::utf16le(relative);
                            }
                        }
                        initial->logical=initial->physical=ref.time;
                        initial->groups=ref.groups;
                        lane.bands.push_back(std::move(*initial));
                    }
                    lane.bands.insert(lane.bands.end(),followingBands.begin(),followingBands.end());
                    if(lane.bands.empty())return {};
                    auto bands=std::make_shared<engine::SegmentPlayback>();
                    auto sounds=segmentDls(lane,source.path(),catalogFor(source),lookup(),&dlsQueries_);
                    bands->samples=std::move(sounds.samples);bands->routes=std::move(sounds.routes);
                    bands->midi=dm::bandMidi(lane.bands);bands->channels=dm::bandChannels(lane.bands);
                    externalFiles.insert(externalFiles.end(),sounds.externalFiles.begin(),sounds.externalFiles.end());
                    notices.insert(notices.end(),sounds.notices.begin(),sounds.notices.end());
                    return bands;
                };
                binding.bands=localBand?prepareBands(*localBand,source.path()):
                    prepareBands(defaultStyleBand(styleDoc.root(),ref.groups),styleDoc.path());
                binding.bar=dm::stylePatternLength(style.settings.meter,1);
                const auto& meter=style.settings.meter;
                if(!ref.time){
                    if(material.tempos.empty()){material.tempos={{0,style.settings.tempo}};material.tempoProvidesControl=false;}
                }
                if(meter.denominator<=128){
                    auto& meters=material.meterTracks.back().events;
                    if(!meters.empty()&&meters.back().time==ref.time)meters.pop_back();
                    meters.push_back({ref.time,static_cast<std::uint8_t>(meter.beats),static_cast<std::uint8_t>(meter.denominator),static_cast<std::uint16_t>(meter.grids)});
                    if(displayMeterLane==SIZE_MAX)displayMeterLane=material.meterTracks.size()-1;
                }
                StylePreviewOptions options;options.groups=ref.groups;options.followPerformanceHarmony=true;
                options.respectChordInversions=true;
                options.harmony=dm::segmentHarmony(view,ref.time,ref.groups);
                for(std::size_t i=0;i<style.patterns.size();++i){
                    const auto& pattern=style.patterns[i];
                    if(pattern.isMotif())continue;
                    if(binding.patterns.size()==engine::stylePatternCapacity)
                        throw std::runtime_error("More than 256 Patterns in one Style");
                    auto prepared=prepareStylePhrase(style,i,options);
                    auto& phrase=prepared.preview;
                    notices.insert(notices.end(),phrase.notices.begin(),phrase.notices.end());
                    const auto& settings=pattern.settings;
                    std::shared_ptr<const engine::SegmentPlayback> ownedBand;
                    if(!localBand&&pattern.hasBand){
                        const auto address=dm::BandAddress::motifBand(i);
                        ownedBand=prepareBands(dm::BandEvent{address,0,0,dm::inspectBand(dm::bandAt(styleDoc.root(),address)),ref.groups},styleDoc.path());
                    }
                    binding.patterns.push_back({{settings.embellishment,settings.grooveLow,settings.grooveHigh},
                        std::make_shared<const engine::SegmentPlayback>(std::move(phrase.playback)),std::move(phrase.channelVariations),
                        std::move(prepared.selection),std::move(ownedBand)});
                }
            }catch(const std::exception& e){binding.patterns.clear();notices.push_back(std::string("Style Track: ")+e.what());}
        }
        if(displayMeterLane!=SIZE_MAX)material.settings.styleMeters=material.meterTracks[displayMeterLane].events;
    }
    const project::DocumentSnapshot& resolve(const dm::SegmentTrigger& event,const project::DocumentSnapshot& owner) {
        if(!event.reference)throw std::runtime_error("Assign a Segment or Motif to this SegmentRef");
        const auto& ref=*event.reference;
        const auto kind=event.itemFlags&dm::triggerMotif?dm::Kind::style:dm::Kind::segment;
        const auto catalog=catalogFor(owner);
        if(const auto file=owner.projectFileId()?ref.projectFileId():std::nullopt){
            if(kind==dm::Kind::segment){
                if(owner.segmentLinkSuspended(*file))throw std::runtime_error("SegmentRef: Reference Project was closed");
                const project::DocumentSnapshot* bound=nullptr;
                const auto matchBinding=[&](PlaybackCatalog group){
                    for(const auto& target:group)if(project::matchesProjectSegmentBinding(ref,target)){
                        if(bound)throw std::runtime_error("SegmentRef: Ambiguous Project file identifier");
                        bound=&target;
                    }
                };
                matchBinding(catalog_);
                for(const auto& group:referenceProjects_)matchBinding(group);
                if(bound)return *bound;
                const auto path=project::resolveReference(owner.path(),ref.filename).path;
                const project::DocumentSnapshot* found=nullptr;
                bool conflict=false;
                int best=0;
                for(const auto& target:catalog){
                    const auto score=project::projectSegmentMatch(path,ref,target);
                    if(score<0)conflict=true;
                    if(score>best){found=&target;best=score;}
                    else if(score>0&&score==best)found=nullptr;
                }
                if(found&&(!conflict||best==4))return *found;
                throw std::runtime_error("SegmentRef: Project file identifier has no matching Segment");
            }
            const project::DocumentSnapshot* found=nullptr;
            for(const auto& target:catalog)if(target.projectFileId()==file&&target.kind()==kind){
                if(found)throw std::runtime_error("SegmentRef: Ambiguous Project file identifier");
                found=&target;
            }
            if(!found)
                throw std::runtime_error("SegmentRef: Project file identifier has no matching target");
            return *found;
        }
        return resolvePlaybackSource(owner,kind,{ref.identity,ref.filename,ref.name},"SegmentRef",
            catalog,lookup(),external_,externalFiles,kind==dm::Kind::segment);
    }
    const project::DocumentSnapshot& resolveSource(const project::DocumentSnapshot& owner,dm::Kind kind,
        const std::optional<formats::Guid>& guid,const std::string& filename,const std::string& name,const std::string& label) {
        return resolvePlaybackSource(owner,kind,{guid,filename,name},label,catalogFor(owner),lookup(),external_,externalFiles);
    }
    std::pair<std::optional<music::Tick>,engine::LaunchBoundary> launchTime(music::Tick time,std::uint32_t flags,
        engine::LaunchBoundary boundary,const dm::SegmentView& view,const dm::TrackInfo& track,const engine::GroupedMeterTrack* meter) {
        time=std::max<music::Tick>(0,time);
        if(flags&dm::triggerMarker){
            const auto markers=dm::markerTimes(view,dm::MarkerKind::play,track.groups);
            if(!markers.empty()){
                const auto next=std::lower_bound(markers.begin(),markers.end(),time);
                if(next!=markers.end())return {*next,engine::LaunchBoundary::immediate};
                notices.emplace_back("SegmentRef has no later Play Marker in this pass");return {};
            }
        }
        using Boundary=engine::LaunchBoundary;
        if(boundary==Boundary::immediate||boundary==Boundary::end||boundary==Boundary::queue||!meter)return {time,boundary};
        const auto pulse=boundary==Boundary::grid?music::Pulse::grid:boundary==Boundary::beat?music::Pulse::beat:music::Pulse::measure;
        const auto aligned=music::MeterMap(meter->events).boundaryAtOrAfter(time,pulse);
        if(aligned>=view.length){notices.emplace_back("SegmentRef boundary falls outside this Segment pass");return {};}
        return {aligned,Boundary::immediate};
    }
    PlaybackCatalog catalog_;
    std::span<const std::vector<project::DocumentSnapshot>> referenceProjects_;
    std::map<const project::DocumentSnapshot*,project::ContainerResolver> referenceContainers_;
    std::map<const formats::Chunk*,std::shared_ptr<const ScriptTrackTarget>> scriptTargets_;
    std::map<const project::DocumentSnapshot*,std::shared_ptr<const std::vector<project::DocumentSnapshot>>> scriptCatalogs_;
    engine::PlaybackSettings options_;
    const formats::Chunk* defaultAudioPath_;
    const dm::DlsQueries dlsQueries_;
    bool transitionPickups_;
    bool auditionPatternDisplays_;
    PatternAuditionContext patternAudition_;
    bool auditionStyleTracks_;
    const AppliedStyleSeeds* appliedStyleSeeds_;
    std::deque<project::DocumentSnapshot> external_;
    std::vector<const project::DocumentSnapshot*> stack_;
    std::map<std::vector<const formats::Chunk*>,std::shared_ptr<engine::SegmentPlayback>> cache_;
    std::size_t triggerCount_=0;
};
PreparedSegment finish(Preparation& prepare,const project::DocumentSnapshot& source,const WaveVariations& variation) {
    auto material=prepare.segment(source,variation,true);
    std::sort(prepare.notices.begin(),prepare.notices.end());
    prepare.notices.erase(std::unique(prepare.notices.begin(),prepare.notices.end()),prepare.notices.end());
    prepare.collectContainerFiles();
    return {std::move(*material),std::move(prepare.notices),std::move(prepare.externalFiles),
            std::move(prepare.patternVariations),std::move(prepare.patternAuditionHistory),std::move(prepare.patternLoopDisplays)};
}
const dm::TrackInfo* signpostLane(const dm::SegmentView& view,std::size_t index) {
    const auto track=std::find_if(view.tracks.begin(),view.tracks.end(),[&](const auto& item){
        return item.index==index&&item.classId==dm::signpostTrackClass;
    });
    return track==view.tracks.end()?nullptr:&*track;
}
const dm::TrackInfo* compositionTarget(const dm::SegmentView& view,std::uint32_t groups) {
    const dm::TrackInfo* target=nullptr;
    for(const auto& item:view.tracks)
        if(item.classId==dm::chordTrackClass&&item.groups==groups&&(!target||item.position<target->position))target=&item;
    return target;
}
std::vector<dm::ChordEvent> composeForTrack(const formats::Chunk& root,const dm::SegmentView& view,
    const dm::ChordMapView& map,std::size_t track,std::uint32_t seed) {
    const auto activity=dm::signpostActivity(root,track);
    const auto density=activity&&*activity!=dm::SignpostActivity::bypass
        ?std::optional(static_cast<unsigned>(*activity)):std::nullopt;
    const auto choiceSeed=map.nodes.empty()?std::nullopt:std::optional(seed);
    const auto route=dm::hasChordMapSignpostRoles(map)?dm::ChordMapRoute::betweenSignposts:dm::ChordMapRoute::continuous;
    return dm::composeChords(view,map,track,choiceSeed,density,route);
}
}
std::optional<dm::ChordMapView> segmentCompositionMap(const project::DocumentSnapshot& source,PlaybackCatalog catalog,
    std::size_t signpostTrack) {
    const auto view=dm::inspectSegment(source.root());
    const auto* lane=signpostLane(view,signpostTrack);
    if(!lane)return {};
    return Preparation(catalog,{},nullptr).compositionMap(source,view,*lane);
}
bool composeSegmentChords(project::Document& document,PlaybackCatalog catalog,std::size_t signpostTrack,std::uint32_t seed) {
    const auto& view=document.segment();
    const auto* signpost=signpostLane(view,signpostTrack);
    if(!signpost)throw std::runtime_error("Select a Signpost Track");
    const auto map=Preparation(catalog,{},nullptr).compositionMap(document.snapshot(),view,*signpost);
    if(!map)throw std::runtime_error("Assign a Chordmap and a Style or Pattern in the Signpost Track's groups");
    const auto progression=composeForTrack(document.root(),view,*map,signpostTrack,seed);
    const auto groups=signpost->groups;
    const auto* target=compositionTarget(view,groups);
    return document.apply("Compose Chords",[&](auto& root){
        const auto index=target?target->index:dm::addTrack(root,dm::TrackType::chords,groups);
        dm::replaceChordEvents(root,index,map->key,progression);
    });
}
std::optional<project::DocumentSnapshot> recomposeSegment(const project::DocumentSnapshot& source,
    const dm::SegmentView& view,PlaybackCatalog catalog,RecomposeWhen when,std::uint32_t seed) {
    if(when==RecomposeWhen::loop&&!view.repeats)return std::nullopt;
    const auto flags=dm::trackPlayEnabled|
        (when==RecomposeWhen::play?dm::signpostRecomposeOnPlay:dm::signpostRecomposeOnLoop);
    Preparation prepare(catalog,{},nullptr);
    std::optional<formats::Chunk> updated;
    std::set<std::size_t> composedTracks;
    for(const auto& lane:view.signposts){
        if(lane.events.empty()||(dm::trackFlags(source.root(),lane.index)&flags)!=flags)continue;
        const auto* signpost=signpostLane(view,lane.index);
        if(!signpost)continue;
        const auto* target=compositionTarget(view,signpost->groups);
        if(!target||composedTracks.contains(target->index))continue;
        const auto map=prepare.compositionMap(source,view,*signpost);
        if(!map)continue;
        const auto progression=composeForTrack(source.root(),view,*map,lane.index,seed);
        if(!updated)updated.emplace(source.root());
        dm::replaceChordEvents(*updated,target->index,map->key,progression);
        composedTracks.insert(target->index);
    }
    if(!updated)return std::nullopt;
    return source.withRoot(std::move(*updated));
}
PreparedSegment prepareSegment(const project::DocumentSnapshot& source,PlaybackCatalog catalog,
    engine::PlaybackSettings options,const WaveVariations& variation,const formats::Chunk* defaultAudioPath,double sampleRate,
    bool transitionPickups,bool auditionPatternDisplays,PatternAuditionContext patternAudition,bool auditionStyleTracks,
    std::span<const std::vector<project::DocumentSnapshot>> referenceProjects,const AppliedStyleSeeds* appliedStyleSeeds) {
    Preparation prepare(catalog,std::move(options),defaultAudioPath,sampleRate,transitionPickups,auditionPatternDisplays,
        patternAudition,auditionStyleTracks,referenceProjects,appliedStyleSeeds);
    return finish(prepare,source,variation);
}
PreparedSegment prepareContainerAlias(const project::DocumentSnapshot& owner,std::string_view alias,PlaybackCatalog catalog,
    engine::PlaybackSettings options,const formats::Chunk* defaultAudioPath,const WaveVariations& variation,double sampleRate,
    bool auditionStyleTracks,std::span<const std::vector<project::DocumentSnapshot>> referenceProjects) {
    Preparation prepare(catalog,std::move(options),defaultAudioPath,sampleRate,false,false,{},auditionStyleTracks,referenceProjects);
    prepare.auditionScope=&owner;
    const auto& source=prepare.containers.alias(owner,alias);
    if(source.kind()!=dm::Kind::segment)throw std::runtime_error("Play Alias requires a Segment");
    return finish(prepare,source,variation);
}
}
