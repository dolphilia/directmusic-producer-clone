#include <producer/formats/script_track.h>
#include <producer/formats/container.h>

#include <algorithm>
#include <set>
#include <stdexcept>

namespace producer::formats::directmusic {
namespace {
template<class C> auto* one(C& root,const char* id,const char* type=""){
    auto* found=root.find(id,type);
    if(found&&std::count_if(root.children.begin(),root.children.end(),[&](const auto& c){
        return c.id==id&&(!*type||c.type==type);
    })>1)throw std::runtime_error(std::string("Ambiguous Script Track field ")+id+type);
    return found;
}
template<class C> auto& required(C& root,const char* id,const char* type=""){
    if(auto* value=one(root,id,type))return *value;
    throw std::runtime_error(std::string("Missing Script Track field ")+id+type);
}
bool isEvent(const Chunk& c){return c.id=="LIST"&&c.type=="scre";}
Chunk& trackAt(Chunk& segment,std::size_t index){
    auto& tracks=required(segment,"LIST","trkl").children;
    if(index>=tracks.size()||tracks[index].id!="RIFF"||tracks[index].type!="DMTK"||
        readGuid(required(tracks[index],"trkh").data,0)!=scriptTrackIdentity)
        throw std::runtime_error("Select a Script Track");
    return tracks[index];
}
auto eventAt(Chunk& list,std::size_t index){
    for(auto i=list.children.begin();i!=list.children.end();++i)if(isEvent(*i)&&index--==0)return i;
    throw std::runtime_error("Select a Script Track event");
}
ScriptTrackEvent readEvent(const Chunk& entry){
    ScriptTrackEvent result;
    try{
        const auto& h=required(entry,"scrh").data;
        result.timing=read32(h,0);
        result.logical=readSigned32(h,4);
        result.time=readSigned32(h,8);
        if(const auto* field=one(entry,"scrn"))result.routine=decodeUtf16le(field->data);
        if(const auto* ref=one(entry,"LIST","DMRF")){
            const auto& h=required(*ref,"refh").data;
            const auto flags=read32(h,16);
            if(!(flags&2)||readGuid(h,0)!=objectClass(Kind::script))throw std::runtime_error("Script Track reference class mismatch");
            auto& descriptor=result.reference.emplace();
            if(flags&1){
                const auto& data=required(*ref,"guid").data;
                if(data.size()!=16)throw std::runtime_error("Invalid Script Track reference GUID");
                descriptor.identity=readGuid(data,0);
            }
            if(flags&4)descriptor.name=decodeUtf16le(required(*ref,"name").data);
            if(flags&16)descriptor.filename=decodeUtf16le(required(*ref,"file").data);
        }
    }catch(const std::runtime_error& e){result.issue=e.what();}
    return result;
}
void setField(Chunk& root,const char* id,Bytes bytes){
    if(auto* field=one(root,id))field->data=std::move(bytes);
    else root.children.push_back(leaf(id,std::move(bytes)));
}
void writeReference(Chunk& entry,const std::optional<ObjectDescriptor>& selected){
    if(!selected||(!selected->identity&&selected->filename.empty()&&selected->name.empty())||
        (selected->identity&&*selected->identity==Guid{}))
        throw std::runtime_error("Select a Script with an identity, filename or name");
    auto* ref=one(entry,"LIST","DMRF");
    if(ref&&ref->find("jzfr"))throw std::runtime_error("The native Project association prevents retargeting this Script reference");
    if(!ref){
        entry.children.push_back(container("LIST","DMRF",{leaf("refh",Bytes(20))}));
        ref=&entry.children.back();
    }
    auto& h=required(*ref,"refh").data;
    putGuid(h,0,objectClass(Kind::script));
    put32(h,16,(read32(h,16)&~(1u|4u|16u|32u))|2u|
        (selected->identity?1u:0u)|(!selected->name.empty()?4u:0u)|(!selected->filename.empty()?16u:0u));
    if(selected->identity)setField(*ref,"guid",Bytes(selected->identity->begin(),selected->identity->end()));
    if(!selected->name.empty())setField(*ref,"name",utf16le(selected->name));
    if(!selected->filename.empty())setField(*ref,"file",utf16le(selected->filename));
}
std::size_t orderScriptEvents(Chunk& list,std::size_t selectedSlot){
    struct Event {music::Tick time;Chunk chunk;bool selected;};
    std::vector<std::size_t> slots;
    std::vector<Event> events;
    for(std::size_t i=0;i<list.children.size();++i){
        auto& child=list.children[i];
        if(!isEvent(child))continue;
        const auto event=readEvent(child);
        if(!event.issue.empty())continue;
        slots.push_back(i);
        events.push_back({event.time,std::move(child),i==selectedSlot});
    }
    std::stable_sort(events.begin(),events.end(),[](const auto& a,const auto& b){return a.time<b.time;});
    for(std::size_t i=0;i<events.size();++i){
        list.children[slots[i]]=std::move(events[i].chunk);
        if(events[i].selected)selectedSlot=slots[i];
    }
    return static_cast<std::size_t>(std::count_if(list.children.begin(),list.children.begin()+selectedSlot,isEvent));
}
}
bool supportedScriptTiming(std::uint32_t flags) noexcept {
    return flags==scriptPrepare||flags==scriptQueue||flags==scriptAtTime;
}
music::Tick scriptStartBeat(const music::MeterMap& meter,music::Tick time,music::Tick length){
    const auto before=meter.boundaryAtOrBefore(time,music::Pulse::beat);
    const auto after=meter.boundaryAtOrAfter(time,music::Pulse::beat);
    // The latter half of a beat is shown as a negative offset from the next beat.
    return after<length&&after-time<=time-before?after:before;
}
ScriptTrack inspectScriptTrack(const Chunk& track,std::size_t index){
    ScriptTrack result{index,{},{}};
    try{
        if(const auto* flags=one(track,"trkx"))result.referenceTime=read32(flags->data,0)&0x40;
        if(const auto* payload=one(track,"LIST","scrt")){
            const auto& entries=required(*payload,"LIST","scrl");
            for(const auto& entry:entries.children)if(isEvent(entry))result.events.push_back(readEvent(entry));
        }
    }catch(const std::runtime_error& e){result.issue=e.what();}
    return result;
}
std::size_t setScriptTrackEvent(Chunk& segment,std::size_t track,std::optional<std::size_t> index,const ScriptTrackEvent& event,
    const music::MeterMap* meter){
    auto& current=trackAt(segment,track);
    auto next=current;
    auto* payload=one(next,"LIST","scrt");
    if(!payload){
        next.children.push_back(container("LIST","scrt",{container("LIST","scrl")}));
        payload=&next.children.back();
    }
    auto& list=required(*payload,"LIST","scrl");
    const auto position=index?eventAt(list,*index):list.children.end();
    const auto old=index?std::optional(readEvent(*position)):std::nullopt;
    if(old&&!old->issue.empty())throw std::runtime_error(old->issue);
    const auto length=readSigned32(required(segment,"segh").data,4);
    const auto inSegment=[length](auto time){return time>=0&&time<length;};
    if(((!old||old->time!=event.time)&&!inSegment(event.time))||
        ((!old||old->logical!=event.logical)&&!inSegment(event.logical)))
        throw std::runtime_error("Set Script Track positions inside the Segment");
    if((!old||old->timing!=event.timing)&&!supportedScriptTiming(event.timing))
        throw std::runtime_error("Choose Prepare, Queue or At Time");
    if(old&&*old==event)return *index;
    const bool unassigned=!event.reference&&event.routine.empty();
    const bool assignmentChanged=!old||old->reference!=event.reference||old->routine!=event.routine;
    if(assignmentChanged&&event.reference&&event.routine.empty())
        throw std::runtime_error("Choose both a Script and a routine");
    auto entry=index?*position:container("LIST","scre",{leaf("scrh",Bytes(12))});
    auto& header=required(entry,"scrh").data;
    put32(header,0,event.timing);
    put32(header,4,static_cast<std::uint32_t>(event.logical));
    put32(header,8,static_cast<std::uint32_t>(event.time));
    if((!old&&event.reference)||(old&&old->reference!=event.reference))writeReference(entry,event.reference);
    if(!event.routine.empty()&&(!old||old->routine!=event.routine)){
        auto name=utf16le(event.routine);
        if(name.size()<4||name.size()>512)throw std::runtime_error("Enter a Script routine name of up to 255 UTF-16 units");
        setField(entry,"scrn",std::move(name));
    }else if(unassigned&&old&&!old->routine.empty()){
        std::erase_if(entry.children,[](const auto& child){return child.id=="scrn";});
    }
    auto result=index.value_or(static_cast<std::size_t>(std::count_if(list.children.begin(),list.children.end(),isEvent)));
    if(index)*position=std::move(entry);
    else list.children.push_back(std::move(entry));
    if(meter&&old&&old->time!=event.time&&
        scriptStartBeat(*meter,old->time,length)!=scriptStartBeat(*meter,event.time,length))
        result=orderScriptEvents(list,static_cast<std::size_t>(position-list.children.begin()));
    current=std::move(next);
    return result;
}
std::vector<std::size_t> shiftScriptTrackEvents(Chunk& segment,std::size_t track,std::span<const std::size_t> indices,
    music::Tick delta,ScriptTrackRelocation mode){
    if(indices.empty()||!delta)return {};
    auto& current=trackAt(segment,track);
    auto next=current;
    if(const auto* flags=one(next,"trkx");flags&&(read32(flags->data,0)&0x40))
        throw std::runtime_error("Select a Music Time Script Track");
    auto& list=required(required(next,"LIST","scrt"),"LIST","scrl");
    const auto length=readSigned32(required(segment,"segh").data,4);
    if(delta<=-static_cast<music::Tick>(length)||delta>=length)
        throw std::runtime_error("Set Script Track positions inside the Segment");
    const auto fits=[length](auto time){return time>=0&&time<length;};
    const bool copy=mode==ScriptTrackRelocation::copy;
    std::vector<Chunk> copies;
    std::set<music::Tick> destinations;
    auto remaining=indices;
    std::size_t index=0;
    for(auto& entry:list.children){
        if(!isEvent(entry))continue;
        if(index++!=remaining.front())continue;
        const auto event=readEvent(entry);
        if(!event.issue.empty())throw std::runtime_error(event.issue);
        if(!fits(event.time+delta)||!fits(event.logical+delta))
            throw std::runtime_error("Set Script Track positions inside the Segment");
        if(mode!=ScriptTrackRelocation::shift)destinations.insert(event.time+delta);
        auto& target=copy?copies.emplace_back(entry):entry;
        auto& header=required(target,"scrh").data;
        put32(header,4,static_cast<std::uint32_t>(event.logical+delta));
        put32(header,8,static_cast<std::uint32_t>(event.time+delta));
        remaining=remaining.subspan(1);
        if(remaining.empty())break;
    }
    if(!remaining.empty())throw std::runtime_error("Select Script Track events in order");
    if(mode==ScriptTrackRelocation::shift){
        current=std::move(next);
        return {indices.begin(),indices.end()};
    }
    std::vector<std::size_t> placed;
    placed.reserve(indices.size());
    index=0;
    std::size_t kept=0;
    std::erase_if(list.children,[&](const auto& entry){
        if(!isEvent(entry))return false;
        if(!copy&&std::ranges::binary_search(indices,index++)){placed.push_back(kept++);return false;}
        const auto event=readEvent(entry);
        if(event.issue.empty()&&destinations.contains(event.time))return true;
        ++kept;
        return false;
    });
    for(auto& entry:copies){
        list.children.push_back(std::move(entry));
        placed.push_back(kept++);
    }
    current=std::move(next);
    return placed;
}
void deleteScriptTrackEvent(Chunk& segment,std::size_t track,std::size_t index){
    auto& list=required(required(trackAt(segment,track),"LIST","scrt"),"LIST","scrl");
    list.children.erase(eventAt(list,index));
}
}
