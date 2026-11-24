#include <producer/formats/directmusic.h>

#include <algorithm>
#include <set>
#include <stdexcept>

namespace producer::formats::directmusic {
namespace {
struct Record {MuteEvent event;Bytes raw;bool selected=false;};

template<class C> auto* payload(C& track) {
    auto* result=track.find("mute");
    if(result&&std::count_if(track.children.begin(),track.children.end(),[](const auto& c){return c.id=="mute";})>1)
        throw std::runtime_error("Ambiguous Mute payload");
    return result;
}
template<class C> auto* channelPayload(C& track) {
    auto* result=track.find("mutu");
    if(result&&std::count_if(track.children.begin(),track.children.end(),[](const auto& c){return c.id=="mutu";})>1)
        throw std::runtime_error("Ambiguous Mute PChannel list");
    return result;
}
std::size_t stride(const Chunk* chunk) {
    if(!chunk)return 12;
    const auto size=read32(chunk->data,0);
    if(size<12||size>maxRiffBytes-4||(chunk->data.size()-4)%size)
        throw std::runtime_error("Invalid Mute record size");
    return size;
}
bool validRoute(std::uint32_t channel,std::uint32_t target) {
    return channel<0xfffffffcu&&(target<0xfffffffcu||target==music::mutedChannel);
}
auto key(const MuteEvent& event){return std::pair(event.channel,event.time);}
std::vector<Record> records(const Chunk& track) {
    const auto* data=payload(track);
    if(!data)return {};
    const auto size=stride(data);
    std::vector<Record> result;
    std::set<std::pair<std::uint32_t,music::Tick>> keys;
    for(std::size_t at=4;at<data->data.size();at+=size){
        const MuteEvent event{readSigned32(data->data,at),read32(data->data,at+4),read32(data->data,at+8)};
        if(event.time<0||!validRoute(event.channel,event.target))throw std::runtime_error("Invalid Mute time or PChannel");
        if(!keys.insert(key(event)).second)throw std::runtime_error("Duplicate Mute time on one PChannel");
        result.push_back({event,Bytes(data->data.begin()+at,data->data.begin()+at+size)});
    }
    return result;
}
std::vector<std::uint32_t> defaultChannels(const std::vector<Record>& list) {
    std::set<std::uint32_t> channels;
    for(std::uint32_t channel=0;channel<16;++channel)channels.insert(channel);
    for(const auto& record:list)channels.insert(record.event.channel);
    return {channels.begin(),channels.end()};
}
std::vector<std::uint32_t> readChannels(const Chunk& chunk) {
    if(chunk.data.size()%4)throw std::runtime_error("Unrecognized Mute PChannel list");
    std::vector<std::uint32_t> channels;
    channels.reserve(chunk.data.size()/4);
    for(std::size_t offset=0;offset<chunk.data.size();offset+=4){
        const auto channel=read32(chunk.data,offset);
        if(!validRoute(channel,channel)||(!channels.empty()&&channels.back()>=channel))
            throw std::runtime_error("Unrecognized Mute PChannel list");
        channels.push_back(channel);
    }
    return channels;
}
Bytes encodeChannels(std::span<const std::uint32_t> channels) {
    if(channels.size()>maxRiffBytes/4)throw std::runtime_error("Mute PChannel list is too large");
    Bytes bytes(channels.size()*4);
    for(std::size_t i=0;i<channels.size();++i){
        if(!validRoute(channels[i],channels[i])||(i&&channels[i-1]>=channels[i]))
            throw std::runtime_error("Choose distinct PChannels in ascending order");
        put32(bytes,i*4,channels[i]);
    }
    return bytes;
}
Chunk& muteAt(Chunk& segment,std::size_t index) {
    auto* tracks=segment.find("LIST","trkl");
    if(!tracks||index>=tracks->children.size())throw std::runtime_error("Select a Mute Track");
    auto& track=tracks->children[index];
    const auto* header=track.find("trkh");
    constexpr Guid identity{0x98,0x28,0xac,0xd2,0x9b,0xb3,0xd1,0x11,0x87,4,0,0x60,8,0x93,0xb1,0xbd};
    if(track.id!="RIFF"||track.type!="DMTK"||!header||readGuid(header->data,0)!=identity)
        throw std::runtime_error("Select a Mute Track");
    return track;
}
void checkTime(const Chunk& segment,music::Tick time) {
    const auto* header=segment.find("segh");
    if(!header||time<0||time>readSigned32(header->data,4))throw std::runtime_error("Place the Mute event inside the Segment or at its end");
}
bool replaceInterval(const Chunk& segment,std::vector<Record>& list,std::size_t recordSize,std::uint32_t channel,
                     music::Tick begin,music::Tick end,std::uint32_t target,std::span<const Record> original={}) {
    checkTime(segment,begin);checkTime(segment,end);
    if(end<=begin||!validRoute(channel,target))throw std::runtime_error("Invalid Mute beat range or PChannel");
    auto before=channel,atEnd=channel;
    music::Tick beforeTime=-1,endTime=-1;
    for(const auto& record:list){
        const auto& event=record.event;
        if(event.channel!=channel)continue;
        if(event.time>begin&&event.time<end)throw std::runtime_error("This beat contains a Mute change. Select it with Option-click to edit its position or destination.");
        if(event.time<begin&&event.time>beforeTime){beforeTime=event.time;before=event.target;}
        if(event.time<=end&&event.time>endTime){endTime=event.time;atEnd=event.target;}
    }
    bool changed=false;
    const auto boundary=[&](music::Tick time,std::uint32_t value,bool needed){
        const auto matches=[&](const auto& record){return key(record.event)==std::pair(channel,time);};
        const auto found=std::find_if(list.begin(),list.end(),matches);
        if(found==list.end()){
            if(needed){
                // Two adjacent edits can temporarily remove their shared boundary.
                const auto previous=std::find_if(original.begin(),original.end(),matches);
                list.push_back({{time,channel,value},previous==original.end()?Bytes(recordSize):previous->raw});
                changed=true;
            }
        }else if(!needed){list.erase(found);changed=true;}
        else if(found->event.target!=value){found->event.target=value;changed=true;}
    };
    boundary(begin,target,target!=before);
    boundary(end,atEnd,atEnd!=target);
    return changed;
}
std::size_t write(Chunk& track,std::vector<Record> list) {
    auto* chunk=payload(track);
    const auto size=stride(chunk);
    if(list.size()>(maxRiffBytes-4)/size)throw std::runtime_error("Mute record capacity exceeded");
    std::stable_sort(list.begin(),list.end(),[](const auto& a,const auto& b){return key(a.event)<key(b.event);});
    Bytes data(4);put32(data,0,static_cast<std::uint32_t>(size));
    data.reserve(4+size*list.size());
    std::size_t selected=SIZE_MAX;
    for(std::size_t i=0;i<list.size();++i){
        auto& record=list[i];
        if(record.selected)selected=i;
        put32(record.raw,0,static_cast<std::uint32_t>(record.event.time));
        put32(record.raw,4,record.event.channel);put32(record.raw,8,record.event.target);
        data.insert(data.end(),record.raw.begin(),record.raw.end());
    }
    std::optional<Chunk> layout;
    if(!track.find("mutu")&&!list.empty())layout=leaf("mutu",encodeChannels(defaultChannels(list)));
    const bool addEvents=!chunk&&!list.empty();
    track.children.reserve(track.children.size()+static_cast<unsigned>(addEvents)+static_cast<unsigned>(layout.has_value()));
    if(auto* existing=payload(track))existing->data=std::move(data);
    else if(addEvents)track.children.push_back(leaf("mute",std::move(data)));
    if(layout)track.children.push_back(std::move(*layout));
    return selected;
}
}

MuteTrack inspectMuteTrack(const Chunk& track,std::size_t index) {
    MuteTrack result{index,{},{},{},{}};
    std::vector<Record> list;
    try {
        list=records(track);
        for(const auto& record:list)result.events.push_back(record.event);
    }catch(const std::runtime_error& error){result.issue=error.what();}
    try {
        if(const auto* layout=channelPayload(track)){
            result.channels=readChannels(*layout);
            return result;
        }
    }catch(const std::runtime_error& error){result.channelIssue=error.what();}
    result.channels=defaultChannels(list);
    return result;
}
std::size_t setMuteEvent(Chunk& segment,std::size_t track,std::optional<std::size_t> index,MuteEvent value) {
    auto& owner=muteAt(segment,track);
    auto list=records(owner);
    if(index&&*index>=list.size())throw std::runtime_error("Select an existing Mute event");
    if(!validRoute(value.channel,value.target))throw std::runtime_error("Invalid Mute PChannel");
    if(!index||list[*index].event.time!=value.time)checkTime(segment,value.time);
    if(index&&list[*index].event==value)return *index;
    for(std::size_t i=0;i<list.size();++i)if(i!=index&&key(list[i].event)==key(value))
        throw std::runtime_error("This PChannel already has a Mute event at that position");
    if(index){list[*index].event=value;list[*index].selected=true;}
    else list.push_back({value,Bytes(stride(payload(owner))),true});
    return write(owner,std::move(list));
}
void deleteMuteEvent(Chunk& segment,std::size_t track,std::size_t index) {
    auto& owner=muteAt(segment,track);
    auto list=records(owner);
    if(index>=list.size())throw std::runtime_error("Select an existing Mute event");
    list.erase(list.begin()+index);
    write(owner,std::move(list));
}
void setMuteInterval(Chunk& segment,std::size_t track,std::uint32_t channel,music::Tick begin,music::Tick end,std::uint32_t target) {
    auto& owner=muteAt(segment,track);
    auto list=records(owner);
    if(replaceInterval(segment,list,stride(payload(owner)),channel,begin,end,target))write(owner,std::move(list));
}
void toggleMuteBeats(Chunk& segment,std::size_t track,std::uint32_t channel,
                     std::span<const std::pair<music::Tick,music::Tick>> beats) {
    auto& owner=muteAt(segment,track);
    auto list=records(owner);
    struct Edit { music::Tick begin,end; std::uint32_t target; };
    std::vector<Edit> edits;
    std::vector<Record> originalBoundaries;
    for(const auto& [begin,end]:beats){
        const MuteEvent* current=nullptr;
        for(const auto& record:list){
            const auto& event=record.event;
            if(event.channel!=channel)continue;
            if(event.time==begin||event.time==end)originalBoundaries.push_back(record);
            if(event.time<=begin&&(!current||current->time<event.time))current=&event;
        }
        edits.push_back({begin,end,current&&current->target==music::mutedChannel?channel:music::mutedChannel});
    }
    const auto recordSize=stride(payload(owner));
    bool changed=false;
    for(const auto& [begin,end,target]:edits)
        changed|=replaceInterval(segment,list,recordSize,channel,begin,end,target,originalBoundaries);
    if(changed)write(owner,std::move(list));
}
void changeMuteChannel(Chunk& segment,std::size_t track,std::uint32_t channel,MuteChannelAction action) {
    if(!validRoute(channel,channel))throw std::runtime_error("Invalid Mute PChannel");
    auto& owner=muteAt(segment,track);
    auto list=records(owner);
    if(action!=MuteChannelAction::mute){
        const auto removed=std::erase_if(list,[&](const auto& record){
            return record.event.channel==channel&&(action==MuteChannelAction::clear||record.event.target==music::mutedChannel);
        });
        if(removed)write(owner,std::move(list));
        return;
    }
    const auto* header=segment.find("segh");
    if(!header)throw std::runtime_error("Missing Segment header");
    const auto length=readSigned32(header->data,4);
    if(length<=0)return;
    bool changed=std::erase_if(list,[&](const auto& record){
        return record.event.channel==channel&&record.event.time>0&&record.event.time<length;
    })>0;
    const auto setBoundary=[&](music::Tick at,std::uint32_t target){
        const auto found=std::find_if(list.begin(),list.end(),[&](const auto& record){
            return key(record.event)==std::pair(channel,at);
        });
        if(found==list.end()){
            list.push_back({{at,channel,target},Bytes(stride(payload(owner)))});
            changed=true;
        }else if(found->event.target!=target){
            found->event.target=target;
            changed=true;
        }
    };
    setBoundary(0,music::mutedChannel);
    setBoundary(length,channel);
    if(changed)write(owner,std::move(list));
}
void setMuteChannels(Chunk& segment,std::size_t track,std::span<const std::uint32_t> channels) {
    auto& owner=muteAt(segment,track);
    auto data=encodeChannels(channels);
    if(auto* existing=channelPayload(owner)){
        (void)readChannels(*existing);
        existing->data=std::move(data);
    }else owner.children.push_back(leaf("mutu",std::move(data)));
}
std::vector<music::ChannelRoute> muteRoutes(const SegmentView& segment) {
    std::vector<const TrackInfo*> tracks;
    for(const auto& track:segment.tracks)if(track.classId==muteTrackClass&&track.groups)tracks.push_back(&track);
    // Later entries win for equal times. Prefer the earlier track position.
    std::sort(tracks.begin(),tracks.end(),[](const auto* a,const auto* b){return std::pair(a->position,a->index)>std::pair(b->position,b->index);});
    std::vector<music::ChannelRoute> result;
    for(const auto* info:tracks){
        const auto track=std::lower_bound(segment.mutes.begin(),segment.mutes.end(),info->index,[](const auto& item,auto index){return item.index<index;});
        if(track==segment.mutes.end()||track->index!=info->index)continue;
        for(const auto& event:track->events)result.push_back({event.time,event.channel,event.target,info->groups});
    }
    return result;
}
}
