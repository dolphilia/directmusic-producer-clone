#include "WavePlayback.h"
#include <producer/formats/wave_edit.h>
#include <producer/project/references.h>
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <deque>
#include <map>
#include <stdexcept>
namespace desktop {
using namespace producer;namespace dm=formats::directmusic;
namespace {
engine::WaveClip clip(const formats::Chunk& root,const dm::WaveStreaming& settings){
    engine::WaveClip w;
    if(settings.enabled){
        const auto info=dm::inspectPcm(root);
        const auto ahead=std::clamp(std::ceil(static_cast<long double>(settings.readAhead)*info.sampleRate/10000000),0.0L,static_cast<long double>(info.frames));
        w.sampleRate=info.sampleRate;
        w.stream=std::make_shared<const engine::WaveStream>(root.find("data")->data,info.channels,info.bits,
                                                            static_cast<std::size_t>(ahead),settings.noPreroll);
    }else{
        auto pcm=dm::decodePcmAudio(root);
        w.sampleRate=pcm.sampleRate;
        w.left=std::make_shared<const std::vector<float>>(std::move(pcm.left));
        if(!pcm.right.empty())w.right=std::make_shared<const std::vector<float>>(std::move(pcm.right));
    }
    return w;
}
std::uint32_t lowest(std::uint32_t mask){return mask&(0u-mask);}

std::uint32_t mixSeed(std::uint32_t seed) noexcept {
    seed=(seed^(seed>>16))*0x85ebca6bu;
    seed=(seed^(seed>>13))*0xc2b2ae35u;
    return seed^(seed>>16);
}
std::int32_t randomOffset(std::uint32_t seed,std::uint16_t range) noexcept {
    const auto choices=std::uint64_t(range)*2+1;
    return static_cast<std::int32_t>((std::uint64_t(mixSeed(seed))*choices)>>32)-range;
}
}
std::uint32_t WaveVariations::forItem(const dm::WaveItem& item) const {
    return forPart({item.address.track,item.pchannel,item.partIndex},item.partVariations);
}
std::uint32_t WaveVariations::displayedForPart(const dm::WavePart& part,std::uint32_t visible,std::uint64_t loop) const {
    const WavePartIdentity id{part.address.track,part.settings.pchannel,part.index};
    const auto cycle=sequential.find(id);
    if(cycle==sequential.end())return forPart(id,part.settings.variations)&part.settings.variations;
    auto bit=cycle->second.at(loop);
    // The strip follows a visibility change immediately. Scheduled audio can still differ.
    if(auditionedPart==part.address&&!(bit&visible))bit=lowest(cycle->second.mask&visible&part.settings.variations);
    return bit&part.settings.variations;
}
std::uint32_t WaveVariations::forPart(WavePartIdentity identity,std::uint32_t enabled) const {
    if(!automatic)return mask;
    const auto chosen=automatic->find(identity);
    return chosen==automatic->end()?lowest(enabled):chosen->second;
}

WaveVariations WaveVariationState::advance(const formats::Chunk& root,std::optional<std::uint32_t> manualMask,
        std::optional<WavePartAudition> audition) {
    WaveVariations result(manualMask.value_or(1),nextRandomizationSeed_);
    if(manualMask){++nextRandomizationSeed_;return result;}
    const auto parts=dm::inspectWaveParts(root);
    const bool auditionLoops=audition&&dm::inspectSegment(root).repeats;
    struct Group {
        const dm::WavePart* leader;
        std::uint32_t common;
        std::vector<WavePartIdentity> members;
        bool auditioned=false;
    };
    std::map<std::tuple<std::uint32_t,WavePartIdentity>,Group> groups;
    for(const auto& part:parts) {
        const WavePartIdentity id{part.address.track,part.settings.pchannel,part.index};
        const auto lock=part.variation.lock;
        const auto key=std::tuple{lock,lock?WavePartIdentity{}:id};
        auto& group=groups.try_emplace(key,Group{&part,part.settings.variations,{}}).first->second;
        group.common&=part.settings.variations;
        group.members.push_back(id);
        group.auditioned|=audition&&part.address==audition->part;
    }
    auto& choices=result.automatic.emplace();
    decltype(history_) next;
    for(const auto& [key,group]:groups) {
        const auto& leader=*group.leader;
        auto mask=group.common;
        if(!mask&&group.members.size()>1){
            mask=leader.settings.variations;
            result.notices.push_back("Wave Variation Lock "+std::to_string(leader.variation.lock)+
                " has no shared enabled Variation; the first Part determines the selection.");
        }
        if(group.auditioned)mask&=audition->visibleVariations;
        auto mode=leader.variation.mode;
        if(mode>static_cast<std::uint32_t>(dm::WaveVariationMode::randomRow)){
            result.notices.push_back("Unknown Wave Variation mode "+std::to_string(mode)+"; using Sequential.");
            mode=static_cast<std::uint32_t>(dm::WaveVariationMode::sequential);
        }
        History current{mask,mode};
        const bool persist=(leader.trackFlags&dm::waveTrackPersistControl)!=0;
        const auto previous=history_.find(key);
        if(persist&&previous!=history_.end()&&previous->second.mask==mask&&previous->second.mode==mode)
            current=previous->second;
        const auto bit=music::chooseVariation(mask,static_cast<music::VariationMode>(mode),current.selection,random_);
        if(persist)next.emplace(key,current);
        // Keep the auditioned sequence available at the renderer's loop boundary.
        const bool cycle=auditionLoops&&group.auditioned
            &&mode==static_cast<std::uint32_t>(dm::WaveVariationMode::sequential)&&std::popcount(mask)>1;
        if(cycle)result.auditionedPart=audition->part;
        for(const auto& id:group.members){
            choices.emplace(id,bit);
            if(cycle)result.sequential.emplace(id,music::SequentialVariations{mask,bit});
        }
    }
    history_=std::move(next);
    ++nextRandomizationSeed_;
    return result;
}

engine::WaveClip auditionWave(const formats::Chunk& root,std::size_t begin,std::size_t end,bool useLoop){
    auto wave=clip(root,dm::waveStreaming(root));
    if(begin>=end||end>wave.frames())throw std::runtime_error("Select a nonempty Wave frame range");
    wave.offset=std::llround(begin*10000000.0/wave.sampleRate);
    wave.duration=std::llround((end-begin)*10000000.0/wave.sampleRate);
    if(useLoop){
        const auto sample=dm::waveParameters(root);
        wave.loopStart=sample.loopStart;
        wave.loopLength=sample.loopLength;
    }
    return wave;
}
void validateWavePlacements(const formats::Chunk& root,std::span<const dm::WaveItem> items){
    const auto info=dm::inspectPcm(root);
    for(const auto& item:items){
        if(item.placement.offset<0||static_cast<long double>(item.placement.offset)*info.sampleRate>=static_cast<long double>(info.frames)*10000000)
            throw std::runtime_error("A Segment source offset lies outside the Wave PCM. Adjust Offset By before applying this change.");
        if((item.loopStart||item.loopEnd)&&item.loopEnd>=info.frames)
            throw std::runtime_error("A Segment loop extends past the end of the Wave PCM. Adjust the placement loop before applying this change.");
    }
}
WavePlayback segmentWaves(const project::Document& source,const std::vector<std::shared_ptr<project::Document>>& catalog,const WaveVariations& variation){
    return segmentWaves(source.root(),source.path(),catalog,variation);
}
WavePlayback segmentWaves(const formats::Chunk& root,const std::filesystem::path& owner,const std::vector<std::shared_ptr<project::Document>>& catalog,const WaveVariations& variation){
    return segmentWaves(root,owner,PlaybackCatalog(snapshotCatalog(catalog)),variation);
}
WavePlayback segmentWaves(const formats::Chunk& root,const std::filesystem::path& owner,PlaybackCatalog catalog,
        const WaveVariations& variation,const ScopedLookup& scoped,const PatternWaveVariations& patterns){
    WavePlayback out;out.notices=variation.notices;
    auto documentSeed=variation.randomizationSeed;
    if(const auto id=dm::objectIdentity(root))for(auto byte:*id)documentSeed=(documentSeed^byte)*16777619u;
    std::deque<project::DocumentSnapshot> external;
    std::map<const project::DocumentSnapshot*,std::array<engine::WaveClip,2>> decoded;
    for(const auto& item:dm::inspectWaveItems(root)){
        if(!item.hasSource())continue;
        std::optional<std::uint32_t> pattern;
        if(item.trackFlags&dm::waveTrackSyncVariations){
            for(auto choice=patterns.lower_bound({item.pchannel,0});choice!=patterns.end()&&choice->first.first==item.pchannel;++choice)
                if(choice->first.second&item.groups)pattern=pattern.value_or(0)|choice->second;
            if(!pattern)out.notices.push_back("Wave Track has no matching Pattern PChannel and Track Groups. Using Wave Part selection.");
        }
        if((item.flags&~(dm::waveItemStreaming|dm::waveItemIgnoreLoops|dm::waveItemNoInvalidate))||(item.trackFlags&~(dm::waveTrackSyncVariations|dm::waveTrackPersistControl))
            ||(item.partFlags&~dm::waveVariationModeMask))
            out.notices.push_back("Unsupported Wave flags are retained.");
        const auto variations=item.variations&item.partVariations;
        const auto cycle=variation.sequential.find({item.address.track,item.pchannel,item.partIndex});
        const auto sequential=cycle!=variation.sequential.end()?cycle->second:music::SequentialVariations{};
        const bool fallback=(variations&variation.forItem(item))!=0;
        if(!fallback&&!(variations&(pattern.value_or(0)|sequential.mask)))continue;
        const auto& ref=item.reference;const project::DocumentSnapshot* found=nullptr;
        if(scoped)found=scoped(dm::Kind::wave,{ref.identity,ref.filename,{}},owner);
        if(!found)for(const auto& d:catalog)if(d.kind()==dm::Kind::wave&&ref.identity){const auto* id=d.root().find("guid");if(id&&id->data.size()==16&&formats::readGuid(id->data,0)==*ref.identity){if(found)throw std::runtime_error("Ambiguous Wave identity in this Project");found=&d;}}
        if(!found){
            if(ref.filename.empty()||owner.empty())throw std::runtime_error("Referenced Wave is not owned by this Project");
            const auto path=project::resolveReference(owner,ref.filename);
            if(!path.path)throw std::runtime_error("Wave reference '"+ref.filename+"': "+path.problem);
            for(const auto& d:catalog)if(d.path()==*path.path){found=&d;break;}
            if(!found)for(const auto& d:external)if(d.path()==*path.path){found=&d;break;}
            if(!found){
                external.push_back(project::Document::load(*path.path).snapshot());
                found=&external.back();
                out.externalFiles.push_back(found->path());
            }
        }
        if(found->kind()!=dm::Kind::wave)throw std::runtime_error("Wave reference resolved to another document type");
        if(ref.identity){const auto* id=found->root().find("guid");if(!id||id->data.size()!=16||formats::readGuid(id->data,0)!=*ref.identity)throw std::runtime_error("Wave reference identity mismatch");}
        auto settings=dm::waveStreaming(found->root());
        settings.enabled=settings.enabled||(item.flags&dm::waveItemStreaming);
        auto& cached=decoded[found][settings.enabled];
        if(!cached.stream&&!cached.left)cached=clip(found->root(),settings);
        auto w=cached;const auto& p=item.placement;
        w.time=p.time;w.duration=p.duration;w.offset=p.offset;w.clockTime=item.clockTime;w.pchannel=item.pchannel;
        w.groups=item.groups;
        w.patternVariations=pattern?variations:0;
        w.fallbackVariation=fallback;
        w.sequentialVariations=sequential;
        w.variationMembership=variations;
        w.ignoreSegmentLoops=(item.flags&dm::waveItemIgnoreLoops)!=0;
        w.noInvalidate=(item.flags&dm::waveItemNoInvalidate)!=0;
        // Match an already sounding placement after a live plan replacement.
        std::uint64_t key=0xcbf29ce484222325ull;
        const auto combine=[&](std::uint64_t value){key=(key^value)*0x100000001b3ull;};
        for(const auto index:{item.address.track,item.address.part,item.address.item})combine(index);
        combine(p.time);combine(p.offset);combine(item.pchannel);
        if(ref.identity)for(const auto byte:*ref.identity)combine(byte);
        else for(const auto byte:ref.filename)combine(static_cast<unsigned char>(byte));
        w.placementKey=key?key:1;
        auto volume=double(p.volume);
        w.pitch=p.pitch;
        if(item.volumeRange||item.pitchRange){
            auto seed=documentSeed;
            for(const auto index:{item.address.track,item.address.part,item.address.item})
                seed=mixSeed(seed^static_cast<std::uint32_t>(index));
            volume=std::min(0.0,volume+randomOffset(seed^0x85ebca6bu,item.volumeRange));
            if(p.pitch>=-12000&&p.pitch<=12000)
                w.pitch=std::clamp(p.pitch+randomOffset(seed^0xc2b2ae35u,item.pitchRange),-12000,12000);
        }
        w.gain=std::pow(10.0,(volume+item.partVolume+item.trackVolume)/2000.0);if(item.partVolume>0||item.trackVolume>0)throw std::runtime_error("Wave track/part volume exceeds 0 dB");
        if(item.loopStart||item.loopEnd){if(item.loopEnd>=w.frames())throw std::runtime_error("Wave item loop exceeds source PCM");w.loopStart=item.loopStart;w.loopLength=item.loopEnd-item.loopStart+1;}
        out.clips.push_back(std::move(w));
    }
    std::sort(out.notices.begin(),out.notices.end());out.notices.erase(std::unique(out.notices.begin(),out.notices.end()),out.notices.end());return out;
}
}
