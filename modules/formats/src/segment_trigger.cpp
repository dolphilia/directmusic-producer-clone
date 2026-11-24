#include <producer/formats/directmusic.h>

#include <algorithm>
#include <set>
#include <stdexcept>

namespace producer::formats::directmusic {
namespace {
constexpr Guid segmentClass{0x82,0x28,0xac,0xd2,0x9b,0xb3,0xd1,0x11,0x87,4,0,0x60,8,0x93,0xb1,0xbd};
constexpr Guid styleClass{0x8a,0x28,0xac,0xd2,0x9b,0xb3,0xd1,0x11,0x87,4,0,0x60,8,0x93,0xb1,0xbd};
template<class C> auto* optional(C& parent,const char* tag,const char* type="") {
    auto* value=parent.find(tag,type);
    if(value&&std::count_if(parent.children.begin(),parent.children.end(),[&](const auto& c){return c.id==tag&&(!*type||c.type==type);})>1)
        throw std::runtime_error(std::string("Ambiguous SegmentRef field ")+tag+type);
    return value;
}
template<class C> auto& required(C& parent,const char* tag,const char* type="") {
    if(auto* value=optional(parent,tag,type))return *value;
    throw std::runtime_error(std::string("Missing SegmentRef field ")+tag+type);
}
bool item(const Chunk& c){return c.id=="LIST"&&c.type=="lseg";}
Chunk& trackAt(Chunk& segment,std::size_t index) {
    auto& tracks=required(segment,"LIST","trkl").children;
    if(index>=tracks.size()||tracks[index].id!="RIFF"||tracks[index].type!="DMTK"||
        readGuid(required(tracks[index],"trkh").data,0)!=segmentTriggerIdentity)
        throw std::runtime_error("Select a SegmentRef Track");
    return tracks[index];
}
auto at(Chunk& entries,std::size_t index) {
    for(auto i=entries.children.begin();i!=entries.children.end();++i)if(item(*i)&&index--==0)return i;
    throw std::runtime_error("Select a SegmentRef event");
}
SegmentTrigger read(const Chunk& entry) {
    SegmentTrigger event;
    try {
        const auto& data=required(entry,"sgih").data;
        event.logical=readSigned32(data,0);event.time=readSigned32(data,4);
        event.playFlags=read32(data,8);event.itemFlags=read32(data,12);
        if(const auto* motif=optional(entry,"snam"))event.motif=decodeUtf16le(motif->data);
        if(const auto* ref=optional(entry,"LIST","DMRF")){
            const auto& header=required(*ref,"refh").data;
            const auto flags=read32(header,16);
            if(!(flags&2)||readGuid(header,0)!=(event.itemFlags&triggerMotif?styleClass:segmentClass))
                throw std::runtime_error("SegmentRef class does not match its item type");
            SegmentTriggerReference reference;
            if(flags&1){
                const auto& guid=required(*ref,"guid").data;
                if(guid.size()!=16)throw std::runtime_error("Invalid SegmentRef GUID");
                reference.identity=readGuid(guid,0);
            }
            if(flags&4)reference.name=decodeUtf16le(required(*ref,"name").data);
            if(flags&16)reference.filename=decodeUtf16le(required(*ref,"file").data);
            if(const auto* association=optional(*ref,"jzfr"))reference.projectAssociation=association->data;
            event.reference=std::move(reference);
        }
    }catch(const std::runtime_error& e){event.issue=e.what();}
    return event;
}
void field(Chunk& owner,const char* name,Bytes data) {
    if(auto* chunk=optional(owner,name))chunk->data=std::move(data);
    else owner.children.push_back(leaf(name,std::move(data)));
}
void checkTime(music::Tick tick,music::Tick length) {
    if(tick<0||tick>=length)throw std::runtime_error("Place SegmentRef inside the Segment");
}
void writeReference(Chunk& entry,const SegmentTrigger& value) {
    auto* reference=optional(entry,"LIST","DMRF");
    if(!value.reference){
        if(reference)std::erase_if(entry.children,[](const auto& child){return child.id=="LIST"&&child.type=="DMRF";});
        return;
    }
    const auto& selected=*value.reference;
    if((!selected.identity&&selected.filename.empty()&&selected.name.empty())||(selected.identity&&*selected.identity==Guid{}))
        throw std::runtime_error("SegmentRef requires a usable identity or filename");
    if(!reference){entry.children.push_back(container("LIST","DMRF"));reference=&entry.children.back();}
    if(!reference->find("refh"))reference->children.push_back(leaf("refh",Bytes(20)));
    auto& header=required(*reference,"refh").data;
    putGuid(header,0,value.itemFlags&triggerMotif?styleClass:segmentClass);
    put32(header,16,(read32(header,16)&~(1u|4u|16u|32u))|2u|
        (selected.identity?1u:0u)|(!selected.name.empty()?4u:0u)|(!selected.filename.empty()?16u:0u));
    if(selected.identity)field(*reference,"guid",Bytes(selected.identity->begin(),selected.identity->end()));
    if(!selected.filename.empty())field(*reference,"file",utf16le(selected.filename));
    if(!selected.name.empty())field(*reference,"name",utf16le(selected.name));
    if(!selected.projectAssociation.empty())field(*reference,"jzfr",selected.projectAssociation);
    else std::erase_if(reference->children,[](const auto& child){return child.id=="jzfr";});
}
}

std::optional<Guid> SegmentTriggerReference::projectFileId() const {
    if(projectAssociation.size()<32)return {};
    const auto identity=readGuid(projectAssociation,0);
    return identity==Guid{}?std::nullopt:std::optional(identity);
}

SegmentTriggerTrack inspectSegmentTriggerTrack(const Chunk& track,std::size_t index) {
    SegmentTriggerTrack result{index,{},{},{}};
    try{
        if(const auto* payload=optional(track,"LIST","segt")){
            if(const auto* header=optional(*payload,"sgth"))result.flags=read32(header->data,0);
            const auto& entries=required(*payload,"LIST","lsgl");
            for(const auto& entry:entries.children)if(item(entry))result.events.push_back(read(entry));
        }
    }catch(const std::runtime_error& e){result.issue=e.what();}
    return result;
}
std::size_t setSegmentTrigger(Chunk& segment,std::size_t track,std::optional<std::size_t> index,const SegmentTrigger& value) {
    auto& current=trackAt(segment,track);
    auto next=current;
    auto* payload=optional(next,"LIST","segt");
    if(!payload){next.children.push_back(container("LIST","segt",{leaf("sgth",Bytes(4)),container("LIST","lsgl")}));payload=&next.children.back();}
    auto& entries=required(*payload,"LIST","lsgl");
    const auto found=index?at(entries,*index):entries.children.end();
    const auto old=index?std::optional(read(*found)):std::nullopt;
    if(old&&!old->issue.empty())throw std::runtime_error(old->issue);
    const auto length=readSigned32(required(segment,"segh").data,4);
    if(!old||value.logical!=old->logical)checkTime(value.logical,length);
    if(!old||value.time!=old->time)checkTime(value.time,length);
    if((!old||value.itemFlags!=old->itemFlags)&&(value.itemFlags&~triggerMotif))
        throw std::runtime_error("Unsupported new SegmentRef item type");
    if((!old||value.playFlags!=old->playFlags)&&((value.playFlags&~(0x0fffff80u|triggerInvalidatePrimary))||
        ((value.playFlags&triggerControl)&&!(value.playFlags&triggerSecondary))||
        ((value.playFlags&triggerQueue)&&(value.playFlags&triggerSecondary))||!validQueueTiming(value.playFlags)||
        ((value.playFlags&segmentInvalidationMask)!=(old?old->playFlags&segmentInvalidationMask:0)&&
            !segmentInvalidation(value.playFlags))))
        throw std::runtime_error("Invalid SegmentRef playback flags");
    const bool motifChanged=!old||value.motif!=old->motif||value.itemFlags!=old->itemFlags;
    if(motifChanged&&!(value.itemFlags&triggerMotif)&&!value.motif.empty())
        throw std::runtime_error("A Segment reference cannot name a Motif");
    if(old&&*old==value)return *index;
    auto entry=index?*found:container("LIST","lseg",{leaf("sgih",Bytes(16))});
    auto& data=required(entry,"sgih").data;
    put32(data,0,static_cast<std::uint32_t>(value.logical));put32(data,4,static_cast<std::uint32_t>(value.time));
    put32(data,8,value.playFlags);put32(data,12,value.itemFlags);
    if(!old||value.reference!=old->reference||((value.itemFlags^old->itemFlags)&triggerMotif))writeReference(entry,value);
    if(motifChanged){
        if(!value.motif.empty())field(entry,"snam",utf16le(value.motif));
        else std::erase_if(entry.children,[](const auto& c){return c.id=="snam";});
    }
    const auto result=index.value_or(static_cast<std::size_t>(std::count_if(entries.children.begin(),entries.children.end(),item)));
    if(index)*found=std::move(entry);else entries.children.push_back(std::move(entry));
    current=std::move(next);
    return result;
}
std::vector<std::size_t> moveSegmentTriggers(Chunk& segment,std::size_t track,std::span<const std::size_t> indices,
        music::Tick delta,bool copy) {
    if(indices.empty()||!delta)return {};
    auto& current=trackAt(segment,track);
    auto next=current;
    auto& entries=required(required(next,"LIST","segt"),"LIST","lsgl").children;
    const auto length=readSigned32(required(segment,"segh").data,4);
    if(delta<=-static_cast<music::Tick>(length)||delta>=length)
        throw std::runtime_error("Place SegmentRef inside the Segment");
    const auto meter=trackMeter(inspectSegment(segment),track);
    const auto destination=[&](music::Tick logical,music::Tick time){
        return std::pair{meter.boundaryAtOrBefore(logical,music::Pulse::beat),time};
    };
    std::vector<Chunk> placed;
    placed.reserve(indices.size());
    std::set<std::pair<music::Tick,music::Tick>> occupied;
    auto remaining=indices;
    std::size_t index=0;
    for(const auto& entry:entries){
        if(!item(entry)||index++!=remaining.front())continue;
        const auto event=read(entry);
        if(!event.issue.empty())throw std::runtime_error(event.issue);
        const auto logical=event.logical+delta,time=event.time+delta;
        checkTime(logical,length);checkTime(time,length);
        occupied.insert(destination(logical,time));
        auto& header=required(placed.emplace_back(entry),"sgih").data;
        put32(header,0,static_cast<std::uint32_t>(logical));put32(header,4,static_cast<std::uint32_t>(time));
        remaining=remaining.subspan(1);
        if(remaining.empty())break;
    }
    if(!remaining.empty())throw std::runtime_error("Select SegmentRef events in order");
    index=0;
    std::erase_if(entries,[&](const auto& entry){
        if(!item(entry))return false;
        if(!copy&&std::ranges::binary_search(indices,index++))return true;
        const auto event=read(entry);
        return event.issue.empty()&&occupied.contains(destination(event.logical,event.time));
    });
    index=static_cast<std::size_t>(std::ranges::count_if(entries,item));
    std::vector<std::size_t> result;
    result.reserve(placed.size());
    for(auto& entry:placed){
        entries.push_back(std::move(entry));
        result.push_back(index++);
    }
    current=std::move(next);
    return result;
}
void deleteSegmentTrigger(Chunk& segment,std::size_t track,std::size_t index) {
    auto& entries=required(required(trackAt(segment,track),"LIST","segt"),"LIST","lsgl");
    entries.children.erase(at(entries,index));
}
void deleteSegmentTriggerTrack(Chunk& segment,std::size_t track) {
    (void)trackAt(segment,track);
    auto& tracks=required(segment,"LIST","trkl").children;
    tracks.erase(tracks.begin()+static_cast<std::ptrdiff_t>(track));
}
}
