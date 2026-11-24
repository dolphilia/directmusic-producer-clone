#include <producer/formats/style_player.h>
#include <algorithm>
#include <stdexcept>

namespace producer::formats::directmusic {
namespace {
template<class C> auto optionalChunk(C& root,const std::string& id,const std::string& type={}) {
    auto* found=root.find(id,type);
    if(found&&std::count_if(root.children.begin(),root.children.end(),[&](const auto& child){
        return child.id==id&&(type.empty()||type==child.type);})!=1)throw std::runtime_error("Ambiguous "+id+type+" chunk");
    return found;
}
template<class C> auto& required(C& root,const std::string& id,const std::string& type={}) {
    auto* found=optionalChunk(root,id,type);
    if(!found)throw std::runtime_error("Missing "+id+type+" chunk");
    return *found;
}
constexpr Guid dmGuid(std::uint32_t id) {
    return {static_cast<std::uint8_t>(id),static_cast<std::uint8_t>(id>>8),
        static_cast<std::uint8_t>(id>>16),static_cast<std::uint8_t>(id>>24),
        0x9b,0xb3,0xd1,0x11,0x87,4,0,0x60,8,0x93,0xb1,0xbd};
}
constexpr auto styleClass=dmGuid(0xd2ac288a),mapClass=dmGuid(0xd2ac288f),segmentClass=dmGuid(0xd2ac2882);
struct ReferenceLayout {TrackType track;Guid object;const char* list;const char* event;};
ReferenceLayout layout(Kind kind) {
    switch(kind){
        case Kind::style:return {TrackType::styles,styleClass,"sttr","strf"};
        case Kind::chordMap:return {TrackType::chordMaps,mapClass,"pftr","pfrf"};
        default:throw std::runtime_error("Expected a Style or ChordMap reference");
    }
}
Chunk descriptor(const StylePlayerSource& source,const Guid& object) {
    if(!source.identity&&source.filename.empty())throw std::runtime_error("Source needs an identity or filename");
    Bytes header(20);putGuid(header,0,object);
    put32(header,16,2u|(source.identity?1u:0u)|(source.name.empty()?0u:4u)|(source.filename.empty()?0u:16u));
    auto result=container("LIST","DMRF",{leaf("refh",std::move(header))});
    if(source.identity)result.children.push_back(leaf("guid",Bytes(source.identity->begin(),source.identity->end())));
    if(!source.name.empty())result.children.push_back(leaf("name",utf16le(source.name)));
    if(!source.filename.empty())result.children.push_back(leaf("file",utf16le(source.filename)));
    return result;
}
StylePlayerSource readDescriptor(const Chunk& root,const Guid& object) {
    const auto& header=required(root,"refh").data;
    if(readGuid(header,0)!=object)throw std::runtime_error("StylePlayer reference has the wrong class");
    const auto flags=read32(header,16);
    StylePlayerSource source;
    if(flags&1) {
        const auto& id=required(root,"guid").data;
        if(id.size()!=16)throw std::runtime_error("Invalid StylePlayer reference identity");
        source.identity=readGuid(id,0);
    }
    if(flags&4)source.name=decodeUtf16le(required(root,"name").data);
    if(flags&16)source.filename=decodeUtf16le(required(root,"file").data);
    if(!source.identity&&source.filename.empty())throw std::runtime_error("StylePlayer reference has no identity or filename");
    return source;
}
const Chunk& trackHeader(const Chunk& track) {return required(track,"trkh");}
Chunk& appendTrack(Chunk& root,TrackType type,std::uint32_t groups) {
    const auto index=addTrack(root,type,groups);
    return required(root,"LIST","trkl").children.at(index);
}
template<class C> auto& referenceTrack(C& root,std::size_t index,Kind kind) {
    const auto classId=kind==Kind::style?styleTrackClass:chordMapTrackClass;
    auto& tracks=required(root,"LIST","trkl").children;
    if(index>=tracks.size()||readGuid(trackHeader(tracks[index]).data,0)!=dmGuid(classId))
        throw std::runtime_error("Select a "+kindName(kind)+" Track");
    return tracks[index];
}
template<class C> auto& referenceList(C& root,std::size_t index,Kind kind) {
    return required(referenceTrack(root,index,kind),"LIST",layout(kind).list);
}
std::vector<Chunk>& styleItems(Chunk& root,std::size_t index) {
    return referenceList(root,index,Kind::style).children;
}
bool isStyleItem(const Chunk& item) {return item.id=="LIST"&&item.type=="strf";}
auto referenceItemAt(std::vector<Chunk>& items,std::size_t index,const std::string& type) {
    for(auto item=items.begin();item!=items.end();++item)
        if(item->id=="LIST"&&item->type==type&&index--==0)return item;
    throw std::runtime_error("Select an existing reference");
}
void validateStyleTime(const Chunk& root,const std::vector<Chunk>& items,music::Tick time,const Chunk* except) {
    if(time<0||time>=inspectSegment(root).length)throw std::runtime_error("Place the Style inside the Segment");
    for(const auto& item:items)if(&item!=except&&isStyleItem(item)&&readSigned32(required(item,"stmp").data,0)==time)
        throw std::runtime_error("A Style reference already occupies this position");
}
void validateVariationSnapshots(std::span<const music::VariationSnapshot> snapshots){
    if(snapshots.size()>100000)throw std::runtime_error("StylePlayer Variation snapshot capacity exceeded");
    std::size_t channels=0;
    music::Tick previous=-1;
    for(const auto& snapshot:snapshots){
        if(snapshot.time<=previous||snapshot.time>INT32_MAX||snapshot.channels.size()>1000000-channels)
            throw std::runtime_error("Invalid StylePlayer Variation snapshot position or size");
        previous=snapshot.time;channels+=snapshot.channels.size();
        for(std::size_t i=0;i<snapshot.channels.size();++i)
            if(snapshot.channels[i].pchannel>=0xfffffffcu||(i&&snapshot.channels[i-1].pchannel>=snapshot.channels[i].pchannel))
                throw std::runtime_error("Invalid or unordered StylePlayer Variation PChannel");
    }
}
}

void validateStylePlayerSettings(const StylePlayerSettings& settings) {
    if(!settings.measures||settings.measures>1024||settings.activity>3||settings.variation>32||
        static_cast<unsigned>(settings.shape)>static_cast<unsigned>(StyleShape::song)||
        (settings.motif&&(!settings.motifMeasure||settings.motifMeasure>settings.measures))||
        (settings.motif&&*settings.motif>=UINT32_MAX)||(settings.band&&*settings.band>=UINT32_MAX))
        throw std::runtime_error("Invalid StylePlayer measures, Shape, Activity, Variation, or Motif position");
}
StylePlayerSource stylePlayerSource(const Chunk& root,std::string filename) {
    StylePlayerSource source{{},{},documentName(root)};
    if(const auto* guid=optionalChunk(root,"guid")) {
        if(guid->data.size()!=16)throw std::runtime_error("Source has an invalid identity");
        source.identity=readGuid(guid->data,0);
    } else source.filename=std::move(filename);
    if(!source.identity&&source.filename.empty())throw std::runtime_error("Save this source document before generating");
    return source;
}
std::optional<StylePlayerRecipe> stylePlayerRecipe(const Chunk& root) {
    const auto* list=optionalChunk(root,"LIST","sply");
    if(!list)return {};
    const auto& bytes=required(*list,"sphd").data;
    if(bytes.size()<4)throw std::runtime_error("Truncated StylePlayer recipe");
    if(read32(bytes,0)!=1)throw std::runtime_error("Unknown StylePlayer recipe format");
    if(bytes.size()<28)throw std::runtime_error("Truncated StylePlayer settings");
    StylePlayerRecipe recipe;
    recipe.rule=read32(bytes,4);
    auto& settings=recipe.settings;
    settings.seed=read32(bytes,8);settings.measures=read16(bytes,12);
    settings.shape=static_cast<StyleShape>(bytes[14]);settings.activity=bytes[15];settings.variation=bytes[16];
    settings.intro=(bytes[17]&1)!=0;settings.ending=(bytes[17]&2)!=0;
    settings.motifMeasure=read16(bytes,18);
    const auto band=read32(bytes,20),motif=read32(bytes,24);
    if(band!=UINT32_MAX)settings.band=band;
    if(motif!=UINT32_MAX)settings.motif=motif;
    validateStylePlayerSettings(settings);
    recipe.style=readDescriptor(required(required(*list,"LIST","sref"),"LIST","DMRF"),styleClass);
    if(const auto* map=optionalChunk(*list,"LIST","mref"))
        recipe.chordMap=readDescriptor(required(*map,"LIST","DMRF"),mapClass);
    if(const auto* source=optionalChunk(*list,"LIST","tref"))
        recipe.segment=readDescriptor(required(*source,"LIST","DMRF"),segmentClass);
    if(const auto* variations=optionalChunk(*list,"LIST","spvr")){
        for(const auto& entry:variations->children)if(entry.id=="spvc"){
            const auto& data=entry.data;
            if(data.size()<4||(data.size()-4)%8)throw std::runtime_error("Malformed StylePlayer Variation snapshot");
            auto& snapshot=recipe.variations.emplace_back(music::VariationSnapshot{readSigned32(data,0),{}});
            for(std::size_t at=4;at<data.size();at+=8)
                snapshot.channels.push_back({read32(data,at),read32(data,at+4)});
        }
        validateVariationSnapshots(recipe.variations);
    }
    return recipe;
}
void setStylePlayerRecipe(Chunk& root,const StylePlayerRecipe& recipe) {
    validateStylePlayerSettings(recipe.settings);
    validateVariationSnapshots(recipe.variations);
    const auto& settings=recipe.settings;
    Bytes header(28);
    put32(header,0,1);put32(header,4,recipe.rule);put32(header,8,settings.seed);put16(header,12,settings.measures);
    header[14]=static_cast<std::uint8_t>(settings.shape);header[15]=settings.activity;header[16]=settings.variation;
    header[17]=(settings.intro?1:0)|(settings.ending?2:0);
    put16(header,18,settings.motifMeasure);put32(header,20,static_cast<std::uint32_t>(settings.band.value_or(UINT32_MAX)));
    put32(header,24,static_cast<std::uint32_t>(settings.motif.value_or(UINT32_MAX)));
    auto chunk=container("LIST","sply",{leaf("sphd",std::move(header)),
        container("LIST","sref",{descriptor(recipe.style,styleClass)})});
    if(recipe.chordMap)chunk.children.push_back(container("LIST","mref",{descriptor(*recipe.chordMap,mapClass)}));
    if(recipe.segment)chunk.children.push_back(container("LIST","tref",{descriptor(*recipe.segment,segmentClass)}));
    if(!recipe.variations.empty()){
        auto& list=chunk.children.emplace_back(container("LIST","spvr",{}));
        for(const auto& snapshot:recipe.variations){
            Bytes data(4+8*snapshot.channels.size());
            put32(data,0,static_cast<std::uint32_t>(snapshot.time));
            for(std::size_t i=0;i<snapshot.channels.size();++i){
                put32(data,4+8*i,snapshot.channels[i].pchannel);
                put32(data,8+8*i,snapshot.channels[i].mask);
            }
            list.children.push_back(leaf("spvc",std::move(data)));
        }
    }
    if(auto* current=optionalChunk(root,"LIST","sply"))*current=std::move(chunk);
    else root.children.push_back(std::move(chunk));
}
std::vector<TimedStyleReference> inspectStyleReferences(const Chunk& root,std::optional<Kind> filter) {
    std::vector<TimedStyleReference> result;
    const auto& tracks=required(root,"LIST","trkl").children;
    for(std::size_t i=0;i<tracks.size();++i) {
        const auto& track=tracks[i];
        if(track.id!="RIFF"||track.type!="DMTK")continue;
        const auto& header=trackHeader(track).data;
        const auto id=readGuid(header,0);
        if(id!=dmGuid(styleTrackClass)&&id!=dmGuid(chordMapTrackClass))continue;
        const auto kind=id==dmGuid(styleTrackClass)?Kind::style:Kind::chordMap;
        if(filter&&kind!=*filter)continue;
        const auto spec=layout(kind);
        std::size_t index=0;
        for(const auto& event:required(track,"LIST",spec.list).children) {
            if(event.id!="LIST"||event.type!=spec.event)continue;
            const auto at=readSigned32(required(event,"stmp").data,0);
            if(at<0)throw std::runtime_error("Negative Style or ChordMap reference time");
            std::optional<Guid> segmentBand;
            if(kind==Kind::style)if(const auto* band=optionalChunk(event,"sban");band&&band->data.size()>=20&&read32(band->data,0)==1)
                segmentBand=readGuid(band->data,4);
            StylePlayerSource source;
            if(const auto* ref=optionalChunk(event,"LIST","DMRF"))source=readDescriptor(*ref,spec.object);
            result.push_back({i,index++,at,read32(header,20),kind,std::move(source),segmentBand});
        }
    }
    return result;
}
std::size_t insertStyleReference(Chunk& root,std::size_t track,music::Tick time) {
    auto& items=styleItems(root,track);
    validateStyleTime(root,items,time,nullptr);
    const auto index=static_cast<std::size_t>(std::count_if(items.begin(),items.end(),isStyleItem));
    Bytes stamp(4);put32(stamp,0,static_cast<std::uint32_t>(time));
    items.push_back(container("LIST","strf",{leaf("stmp",std::move(stamp))}));
    return index;
}
std::size_t setStyleReference(Chunk& root,std::size_t track,const StylePlayerSource& source,music::Tick time,std::optional<std::size_t> index) {
    auto& items=styleItems(root,track);
    auto* existing=index?&*referenceItemAt(items,*index,"strf"):nullptr;
    validateStyleTime(root,items,time,existing);
    auto ref=descriptor(source,styleClass);
    if(existing){
        auto* current=optionalChunk(*existing,"LIST","DMRF");
        bool sameSource=false;
        try{sameSource=current&&readDescriptor(*current,styleClass)==source;}
        catch(const std::runtime_error&){/* Replacing a broken descriptor is also an edit. */}
        put32(required(*existing,"stmp").data,0,static_cast<std::uint32_t>(time));
        if(!current)existing->children.push_back(std::move(ref));
        else if(!sameSource)*current=std::move(ref);
        return *index;
    }
    const auto appended=static_cast<std::size_t>(std::count_if(items.begin(),items.end(),isStyleItem));
    Bytes stamp(4);put32(stamp,0,static_cast<std::uint32_t>(time));
    items.push_back(container("LIST","strf",{leaf("stmp",std::move(stamp)),std::move(ref)}));
    return appended;
}
std::size_t assignStyleReference(Chunk& root,std::size_t track,const StylePlayerSource& source,music::Tick time,
        std::optional<std::size_t> index,double tempo,std::optional<Chunk> band) {
    auto next=root;
    const auto placed=setStyleReference(next,track,source,time,index);
    const auto view=inspectSegment(next);
    const auto groups=read32(trackHeader(required(next,"LIST","trkl").children.at(track)).data,20);
    constexpr auto tempoClass=0xd2ac2885u;
    // Tempo is global during playback. Insert on the same lane used by the Segment clock.
    const TrackInfo* tempoTrack=nullptr;
    for(const auto& candidate:view.tracks)
        if(candidate.classId==tempoClass&&(!tempoTrack||candidate.position<tempoTrack->position))tempoTrack=&candidate;
    if(!tempoTrack){
        const auto added=addTrack(next,TrackType::tempo,0xffffffffu);
        setTempoEvent(next,added,time==0?std::optional<std::size_t>(0):std::nullopt,{time,tempo});
    }else if(std::none_of(view.tempoEvents.begin(),view.tempoEvents.end(),[&](const auto& event){
        return event.track==tempoTrack->index&&event.tempo.time==time;
    }))setTempoEvent(next,tempoTrack->index,{}, {time,tempo});

    // A Band already placed at the same position belongs to the Segment.
    const BandEvent* existing=nullptr;
    for(const auto& event:view.bands)
        if(event.groups==groups&&event.logical==time){existing=&event;break;}
    if(existing||band){
        Guid id;
        if(existing){
            auto& local=bandAt(next,existing->address);
            if(auto* guid=local.find("guid");guid&&guid->data.size()==16)id=readGuid(guid->data,0);
            else{
                id=newGuid();
                if(guid)guid->data.assign(id.begin(),id.end());
                else local.children.push_back(leaf("guid",Bytes(id.begin(),id.end())));
            }
        }else{
            id=newGuid();
            if(auto* guid=band->find("guid"))guid->data.assign(id.begin(),id.end());
            else band->children.push_back(leaf("guid",Bytes(id.begin(),id.end())));
            const auto lane=std::find_if(view.tracks.begin(),view.tracks.end(),[&](const auto& t){
                return t.classId==bandTrackClass&&t.groups==groups;
            });
            if(lane==view.tracks.end()){
                const auto bandTrack=addTrack(next,TrackType::bands,groups);
                setBandEvent(next,bandTrack,0,time,time,*band);
            }else setBandEvent(next,lane->index,{},time,time,*band);
        }
        auto& event=*referenceItemAt(styleItems(next,track),placed,"strf");
        auto* metadata=optionalChunk(event,"sban");
        if(!metadata)metadata=&event.children.emplace_back(leaf("sban",Bytes(20)));
        else if(metadata->data.size()<20||read32(metadata->data,0)!=1)
            throw std::runtime_error("Unsupported Segment Band binding");
        put32(metadata->data,0,1);
        putGuid(metadata->data,4,id);
    }
    root=std::move(next);
    return placed;
}
StyleSeed styleTrackSeed(const Chunk& root,std::size_t track) {
    const auto& style=referenceTrack(root,track,Kind::style);
    if(const auto* native=optionalChunk(style,"psrd");native&&native->data.size()>=8)
        return {read32(native->data,4)!=0,read32(native->data,0),true};
    const auto* stored=optionalChunk(required(style,"LIST","sttr"),"svrd");
    if(!stored||stored->data.size()<12||read32(stored->data,0)!=1)return {};
    const auto value=read32(stored->data,8);
    return {(read32(stored->data,4)&1u)&&value,value?value:1};
}
void setStyleTrackSeed(Chunk& root,std::size_t track,StyleSeed seed) {
    auto& style=referenceTrack(root,track,Kind::style);
    auto* stored=optionalChunk(style,"psrd");
    if(!stored)stored=&style.children.emplace_back(leaf("psrd",Bytes(8)));
    else if(stored->data.size()<8)
        throw std::runtime_error("Unsupported Style Track Seed data");
    put32(stored->data,0,seed.value);
    put32(stored->data,4,seed.enabled?1u:0u);
}
void moveStyleReference(Chunk& root,std::size_t track,std::size_t index,music::Tick time) {
    auto& items=styleItems(root,track);
    auto& item=*referenceItemAt(items,index,"strf");
    validateStyleTime(root,items,time,&item);
    put32(required(item,"stmp").data,0,static_cast<std::uint32_t>(time));
}
std::size_t copyStyleReference(Chunk& root,std::size_t track,std::size_t index,music::Tick time) {
    auto& items=styleItems(root,track);
    validateStyleTime(root,items,time,nullptr);
    auto copy=*referenceItemAt(items,index,"strf");
    put32(required(copy,"stmp").data,0,static_cast<std::uint32_t>(time));
    const auto result=std::ranges::count_if(items,isStyleItem);
    items.push_back(std::move(copy));
    return static_cast<std::size_t>(result);
}
void exchangeStyleReferences(Chunk& root,std::size_t track,std::size_t first,std::size_t second) {
    auto& items=styleItems(root,track);
    auto& a=required(*referenceItemAt(items,first,"strf"),"stmp").data;
    auto& b=required(*referenceItemAt(items,second,"strf"),"stmp").data;
    const auto aTime=read32(a,0),bTime=read32(b,0);
    put32(a,0,bTime);
    put32(b,0,aTime);
}
void deleteStyleReference(Chunk& root,std::size_t track,std::size_t index) {
    auto& items=styleItems(root,track);
    items.erase(referenceItemAt(items,index,"strf"));
}
std::size_t insertChordMapReference(Chunk& root,std::size_t track) {
    auto& items=referenceList(root,track,Kind::chordMap).children;
    std::size_t index=0;
    for(const auto& item:items)if(item.id=="LIST"&&item.type=="pfrf"){
        if(readSigned32(required(item,"stmp").data,0)==0)
            throw std::runtime_error("A ChordMap reference already occupies the first measure");
        ++index;
    }
    items.push_back(container("LIST","pfrf",{leaf("stmp",Bytes(4))}));
    return index;
}
void setChordMapReference(Chunk& root,std::size_t track,std::size_t index,const StylePlayerSource& source) {
    auto& event=*referenceItemAt(referenceList(root,track,Kind::chordMap).children,index,"pfrf");
    auto fresh=descriptor(source,mapClass);
    if(auto* existing=optionalChunk(event,"LIST","DMRF")){
        if(readDescriptor(*existing,mapClass)==source)return;
        // Preserve extensions in the descriptor while replacing its target fields.
        auto& flags=required(*existing,"refh").data;
        put32(flags,16,(read32(flags,16)&~21u)|read32(required(fresh,"refh").data,16));
        for(const std::string tag:{"guid","name","file"}){
            auto* prior=optionalChunk(*existing,tag);
            const auto* value=fresh.find(tag);
            if(prior&&value)prior->data=value->data;
            else if(value)existing->children.push_back(*value);
        }
    }else event.children.push_back(std::move(fresh));
}
void deleteChordMapReference(Chunk& root,std::size_t track,std::size_t index) {
    auto& items=referenceList(root,track,Kind::chordMap).children;
    items.erase(referenceItemAt(items,index,"pfrf"));
}
void addStyleReference(Chunk& root,Kind kind,const StylePlayerSource& source,music::Tick time,std::uint32_t groups) {
    if(time<0||time>INT32_MAX)throw std::runtime_error("Style reference time exceeds the native range");
    const auto spec=layout(kind);
    Bytes stamp(4);put32(stamp,0,static_cast<std::uint32_t>(time));
    auto event=container("LIST",spec.event,{leaf("stmp",std::move(stamp)),descriptor(source,spec.object)});
    required(appendTrack(root,spec.track,groups),"LIST",spec.list).children.push_back(std::move(event));
}
}
