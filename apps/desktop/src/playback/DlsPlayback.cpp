#include "DlsPlayback.h"
#include <producer/project/references.h>
#include <producer/formats/dls_edit.h>
#include <algorithm>
#include <cmath>
#include <deque>
#include <map>
#include <stdexcept>
namespace desktop {
using namespace producer;namespace dm=formats::directmusic;
namespace {
struct Decoded {dm::DlsView view;std::vector<std::shared_ptr<const std::vector<float>>> waves;};
Decoded decode(const formats::Chunk& root,const dm::DlsQueries* queries=nullptr){Decoded d;d.view=dm::inspectDls(root,queries);for(auto& wave:d.view.waves)d.waves.push_back(std::make_shared<const std::vector<float>>(std::move(wave.mono)));return d;}
engine::Sample sample(const Decoded& d,const dm::Region& r){engine::Sample s;s.sharedPcm=d.waves.at(r.wave);s.sampleRate=d.view.waves.at(r.wave).sampleRate;s.unityNote=r.unityNote;s.fineTune=r.fineTune;s.keyLow=r.keyLow;s.keyHigh=r.keyHigh;s.velocityLow=r.velocityLow;s.velocityHigh=r.velocityHigh;s.loopStart=r.loopStart;s.loopLength=r.loopLength;s.loopType=r.loopType;s.gain=std::pow(10.0,-r.attenuation/(65536.0*200));s.envelope=r.envelope;s.keyGroup=r.keyGroup;s.selfNonExclusive=(r.options&1)!=0;return s;}
}
dm::DlsQueries softwareDlsQueries(double sampleRate){
    dm::DlsQueries queries{{dm::dlsGmHardware,0},{dm::dlsGsHardware,0},{dm::dlsXgHardware,0},
        {dm::dlsSupportsLevel1,0},{dm::dlsSupportsLevel2,0}};
    if(sampleRate>=1&&sampleRate<=UINT32_MAX)
        queries.emplace(dm::dlsSamplePlaybackRate,static_cast<std::uint32_t>(std::round(sampleRate)));
    return queries;
}
std::vector<engine::Sample> auditionDls(const formats::Chunk& root,std::size_t instrument,
    std::optional<std::size_t> region,const dm::DlsQueries* audition){
    const auto d=decode(root,audition);
    std::vector<engine::Sample> samples;
    bool excluded=false;
    for(const auto& r:d.view.regions)if(r.instrument==instrument&&(!region||r.index==*region)){
        if(!dm::dlsConditionAllows(r.condition)){excluded=true;continue;}
        if(!d.waves[r.wave]->empty())samples.push_back(sample(d,r));
    }
    if(samples.empty()&&!excluded)throw std::runtime_error("Instrument has no playable Region");
    return samples;
}
std::vector<engine::Sample> auditionDlsWave(const formats::Chunk& root,std::size_t wave){const auto d=decode(root);if(d.waves.at(wave)->empty())throw std::runtime_error("The selected DLS Wave has no PCM frames");auto r=dm::waveParameters(dm::dlsWaveAt(root,wave));r.wave=wave;return {sample(d,r)};}
DlsPlayback segmentDls(const project::Document& source,const std::vector<std::shared_ptr<project::Document>>& catalog){
    return segmentDls(source.segment(),source.path(),snapshotCatalog(catalog));
}
DlsPlayback segmentDls(const dm::SegmentView& source,const std::filesystem::path& owner,PlaybackCatalog catalog,
    const ScopedLookup& scoped,const dm::DlsQueries* queries){
    static const auto unknownRate=softwareDlsQueries();
    DlsPlayback result;std::map<const project::DocumentSnapshot*,Decoded> decoded;std::deque<project::DocumentSnapshot> external;
    const auto resolve=[&](const formats::Chunk& descriptor)->const project::DocumentSnapshot*{
        const auto ref=dm::bandCollection(descriptor);const project::DocumentSnapshot* found=nullptr;
        if(scoped)if(const auto* local=scoped(dm::Kind::dls,{ref.identity,ref.filename,{}},owner))return local;
        for(const auto& item:catalog)if(item.kind()==dm::Kind::dls&&ref.identity){const auto* id=item.root().find("dlid");if(id&&id->data.size()==16&&formats::readGuid(id->data,0)==*ref.identity){if(found)throw std::runtime_error("More than one collection has the referenced DLS identity");found=&item;}}
        if(found)return found;
        if(ref.filename.empty())throw std::runtime_error("Referenced DLS collection is not in this Project");
        if(owner.empty())throw std::runtime_error("Save the document or open its DLS collection before playback");const auto path=project::resolveReference(owner,ref.filename);if(!path.path)throw std::runtime_error("DLS collection: "+path.problem);
        for(const auto& item:catalog)if(item.path()==*path.path){found=&item;break;}
        if(!found)for(const auto& item:external)if(item.path()==*path.path){found=&item;break;}
        if(!found){external.push_back(project::Document::load(*path.path).snapshot());found=&external.back();result.externalFiles.push_back(found->path());}
        if(found->kind()!=dm::Kind::dls)throw std::runtime_error("Collection reference resolved to another document type");if(ref.identity){const auto* id=found->root().find("dlid");if(!id||id->data.size()!=16||formats::readGuid(id->data,0)!=*ref.identity)throw std::runtime_error("DLS collection identity mismatch");}return found;
    };
    struct Route {const project::DocumentSnapshot* collection=nullptr;bool drums=false;music::Tick begin=0;std::optional<music::KeyMask> keys;bool milliseconds=false;};std::map<std::uint32_t,Route> routes;
    const auto emit=[&](std::uint32_t channel,const Route& route,const dm::BandEvent* next){if(!route.collection)return;
        const auto end=next?std::optional(next->physical):std::nullopt;
        const bool endMilliseconds=next&&next->milliseconds;auto [it,inserted]=decoded.try_emplace(route.collection);if(inserted)it->second=decode(route.collection->root(),queries?queries:&unknownRate);const auto& d=it->second;
        auto& interval=result.routes.emplace_back(engine::SamplerRoute{channel,route.begin,end});
        interval.beginMilliseconds=route.milliseconds;
        interval.endMilliseconds=endMilliseconds;bool any=false;for(const auto& r:d.view.regions)if(bool(r.bank&0x80000000u)==route.drums){any=true;if(route.keys&&!music::intersects(*route.keys,r.keyLow,r.keyHigh))continue;
            if(dm::dlsConditionUnresolved(r.condition))result.notices.push_back("An unresolved DLS condition makes its Region silent.");
            if(!dm::dlsConditionAllows(r.condition))continue;
            if(r.unresolvedArticulationCondition)result.notices.push_back("DLS articulation with an unresolved condition is omitted.");
            if(d.waves[r.wave]->empty()){result.notices.push_back("A DLS Region references an empty Wave and is silent.");continue;}
            auto s=sample(d,r);s.pchannel=channel;s.bank=r.bank&0x7f7f;s.program=r.program;s.routeBegin=route.begin;s.routeEnd=end;s.routeBeginMilliseconds=route.milliseconds;s.routeEndMilliseconds=endMilliseconds;result.samples.push_back(std::move(s));if(r.unsupportedArticulations)result.notices.push_back("DLS modulation/articulation outside the static EG1 subset is retained but not applied.");}
        if(!any&&(!route.keys||*route.keys!=music::KeyMask{}))throw std::runtime_error("The assigned DLS collection has no Regions for this melodic/percussion route");
    };
    std::vector<const dm::BandEvent*> bands;for(const auto& band:source.bands)bands.push_back(&band);
    const bool timed=std::ranges::any_of(source.bands,&dm::BandEvent::milliseconds);
    const music::TempoMap clock(timed?source.tempos:std::vector<music::Tempo>{});
    const auto seconds=[&](const auto& event){return event.milliseconds?event.physical/1000.0:clock.seconds(event.physical);};
    std::stable_sort(bands.begin(),bands.end(),[&](auto a,auto b){
        return timed?seconds(*a)<seconds(*b):a->physical<b->physical;
    });
    const music::ChannelRouting mutes(dm::muteRoutes(source));
    for(const auto* event:bands)for(const auto& instrument:event->band.instruments){
        const auto tick=event->milliseconds?clock.ticks(seconds(*event)):event->physical;
        if(mutes.at(instrument.pchannel,event->groups,tick)==music::mutedChannel)continue;
        auto& previous=routes[instrument.pchannel];const auto* collection=previous.collection;if(instrument.collection)collection=resolve(*instrument.collection);else if(instrument.flags&(0x100u|0x200u|0x400u))collection=nullptr;const bool drums=instrument.flags&1?bool(instrument.patch&0x80000000u):previous.drums;
        const auto keys=instrument.flags&0x10?std::optional<music::KeyMask>(instrument.keys):previous.keys;if(collection==previous.collection&&drums==previous.drums&&keys==previous.keys)continue;emit(instrument.pchannel,previous,event);previous={collection,drums,event->physical,keys,event->milliseconds};
    }
    for(const auto& [channel,route]:routes)emit(channel,route,nullptr);
    std::sort(result.notices.begin(),result.notices.end());result.notices.erase(std::unique(result.notices.begin(),result.notices.end()),result.notices.end());return result;
}
engine::SegmentPlayback sequenceAudition(const project::Document& source,PlaybackCatalog catalog,
    std::uint32_t channel,std::uint32_t groups,std::span<const std::uint8_t> pitches,music::Tick cursor,
    const dm::DlsQueries* audition,std::vector<std::string>* notices,std::uint8_t velocity){
    dm::SegmentView bands;
    for(const auto& event:source.segment().bands)if(event.physical<=cursor&&(event.groups&groups)){
        auto& band=bands.bands.emplace_back(event);
        band.milliseconds=false;
        std::erase_if(band.band.instruments,[channel](const auto& instrument){return instrument.pchannel!=channel;});
    }
    project::ContainerResolver containers(catalog);
    const auto owner=source.snapshot();
    auto sounds=segmentDls(bands,source.path(),catalog,[&](dm::Kind kind,const auto& descriptor,const auto& base){
        return containers.dependency(owner,kind,descriptor,base);
    },audition);
    if(notices)*notices=std::move(sounds.notices);
    engine::SegmentPlayback result;
    result.length=music::clocksPerQuarter;
    for(auto pitch:pitches) {
        result.notes.push_back({0,music::clocksPerQuarter/2,channel,pitch,velocity});
        result.notes.back().groups=groups;
    }
    result.midi=dm::bandMidi(bands.bands);
    result.channels=dm::bandChannels(bands.bands);
    for(auto& change:result.midi)change.time=0;
    for(auto& change:result.channels)change.time=0;
    // The current Band state applies to the entire short audition.
    for(auto& sample:sounds.samples)if(!sample.routeEnd){
        sample.routeBegin.reset();
        result.samples.push_back(std::move(sample));
    }
    for(auto& route:sounds.routes)if(!route.end){
        route.begin.reset();
        result.routes.push_back(std::move(route));
    }
    return result;
}
engine::SegmentPlayback sequenceKeyAudition(const project::Document& source,PlaybackCatalog catalog,
    std::uint32_t channel,std::uint32_t groups,std::uint8_t pitch,music::Tick cursor,
    const dm::DlsQueries* audition,std::vector<std::string>* notices){
    return sequenceAudition(source,catalog,channel,groups,std::span(&pitch,1),cursor,audition,notices);
}
}
