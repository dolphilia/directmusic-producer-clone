#include <producer/formats/directmusic.h>
#include <algorithm>
#include <stdexcept>

namespace producer::formats::directmusic {
namespace {
constexpr std::size_t nativeSize=12,minSize=11;

template<class C> auto& unique(C& parent,const std::string& id,const std::string& type={}) {
    auto* found=parent.find(id,type);
    if(!found||std::count_if(parent.children.begin(),parent.children.end(),[&](const auto& child){
        return child.id==id&&(type.empty()||child.type==type);})!=1)
        throw std::runtime_error("Missing or ambiguous "+id+type+" chunk");
    return *found;
}
std::size_t stride(ByteView bytes) {
    if(bytes.size()<4)throw std::runtime_error("Truncated Command Track header");
    const auto size=read32(bytes,0);
    if(size<minSize||size>maxRiffBytes-4||bytes.size()>maxRiffBytes||(bytes.size()-4)%size)
        throw std::runtime_error("Invalid Command Track record size");
    return size;
}
auto& eventChunk(Chunk& segment,std::size_t track) {
    auto& tracks=unique(segment,"LIST","trkl").children;
    if(track>=tracks.size())throw std::runtime_error("Select a Command Track");
    auto& item=tracks[track];
    if(item.id!="RIFF"||item.type!="DMTK"||readGuid(unique(item,"trkh").data,0)!=commandTrackIdentity)
        throw std::runtime_error("Select a Command Track");
    return unique(item,"cmnd");
}
CommandEvent readEvent(ByteView bytes,std::size_t at) {
    return {readSigned32(bytes,at),read16(bytes,at+4),bytes[at+6],static_cast<StyleCommand>(bytes[at+7]),
        bytes[at+8],bytes[at+9],bytes[at+10]};
}
void writeEvent(Bytes& bytes,std::size_t at,const CommandEvent& value) {
    put32(bytes,at,static_cast<std::uint32_t>(value.time));
    put16(bytes,at+4,value.measure);
    bytes[at+6]=value.beat;bytes[at+7]=static_cast<std::uint8_t>(value.command);
    bytes[at+8]=value.groove;bytes[at+9]=value.range;bytes[at+10]=value.repeat;
}
void validate(const CommandEvent& event,const CommandEvent* previous=nullptr) {
    if((!commandName(event.command)&&(!previous||event.command!=previous->command))
        ||(event.groove>100&&(!previous||event.groove!=previous->groove))
        ||(event.range>100&&(!previous||event.range!=previous->range))
        ||(!commandRepeatName(event.repeat)&&(!previous||event.repeat!=previous->repeat)))
        throw std::runtime_error("Choose a known Command and Repeat mode, and Groove and Range from 0 to 100");
}
std::vector<CommandEvent> readEvents(const Chunk& track) {
    const auto& bytes=unique(track,"cmnd").data;
    const auto size=stride(bytes);
    std::vector<CommandEvent> events;
    events.reserve((bytes.size()-4)/size);
    for(std::size_t at=4;at<bytes.size();at+=size)events.push_back(readEvent(bytes,at));
    return events;
}
}

const char* commandName(StyleCommand command) {
    constexpr const char* names[]{"Groove","Fill","Intro","Break","End","End and Intro"};
    const auto index=static_cast<unsigned>(command);
    return index<std::size(names)?names[index]:nullptr;
}
const char* commandRepeatName(unsigned repeat) {
    constexpr const char* names[]{"Random","Repeat","Sequential","Random Start","No Repeat","Random Row"};
    return repeat<std::size(names)?names[repeat]:nullptr;
}
CommandTrack inspectCommandTrack(const Chunk& track,std::size_t index) {
    try{return {index,readEvents(track),{}};}
    catch(const std::runtime_error& e){return {index,{},e.what()};}
}
std::vector<CommandEvent> inspectCommands(const Chunk& root,std::uint32_t groups) {
    const Chunk* selected=nullptr;
    auto position=UINT32_MAX;
    for(const auto& track:unique(root,"LIST","trkl").children) {
        if(track.id!="RIFF"||track.type!="DMTK")continue;
        const auto& header=unique(track,"trkh").data;
        if(readGuid(header,0)!=commandTrackIdentity||!(groups&read32(header,20)))continue;
        const auto at=read32(header,16);
        if(!selected||at<position){selected=&track;position=at;}
    }
    if(!selected)return {};
    auto events=readEvents(*selected);
    std::stable_sort(events.begin(),events.end(),[](const auto& a,const auto& b){return a.time<b.time;});
    return events;
}
std::size_t setCommandEvent(Chunk& root,std::size_t track,std::optional<std::size_t> index,CommandEvent value) {
    auto& bytes=eventChunk(root,track).data;
    const auto size=stride(bytes),count=(bytes.size()-4)/size;
    if(index&&*index>=count)throw std::runtime_error("Select an existing Command");
    const auto old=4+index.value_or(count)*size;
    const auto previous=index?std::optional(readEvent(bytes,old)):std::nullopt;
    validate(value,previous?&*previous:nullptr);
    if(previous&&value.time==previous->time){
        value.measure=previous->measure;value.beat=previous->beat;
        writeEvent(bytes,old,value);
        return *index;
    }
    const auto view=inspectSegment(root);
    if(value.time<0||value.time>=view.length)throw std::runtime_error("Place the Command inside the Segment");
    const auto position=trackMeter(view,track).position(value.time);
    if(position.measure<1||position.measure>65536)throw std::runtime_error("Command measure exceeds the native range");
    value.time-=position.tick;
    value.measure=static_cast<std::uint16_t>(position.measure-1);
    value.beat=static_cast<std::uint8_t>(position.beat-1);
    for(std::size_t at=4;at<bytes.size();at+=size)
        if(at!=old&&readSigned32(bytes,at)==value.time)throw std::runtime_error("A Command already occupies this beat");
    if(!previous&&size>maxRiffBytes-bytes.size())throw std::runtime_error("Command Track exceeds RIFF capacity");
    Bytes record(size);
    if(previous)std::copy_n(bytes.begin()+old,size,record.begin());
    writeEvent(record,0,value);
    auto edited=bytes;
    if(previous)edited.erase(edited.begin()+old,edited.begin()+old+size);
    std::size_t at=4;
    while(at<edited.size()&&readSigned32(edited,at)<=value.time)at+=size;
    edited.insert(edited.begin()+at,record.begin(),record.end());
    bytes=std::move(edited);
    return (at-4)/size;
}
void deleteCommandEvent(Chunk& root,std::size_t track,std::size_t index) {
    auto& bytes=eventChunk(root,track).data;
    const auto size=stride(bytes);
    if(index>=(bytes.size()-4)/size)throw std::runtime_error("Select an existing Command");
    const auto at=bytes.begin()+4+index*size;
    bytes.erase(at,at+size);
}
void writeCommands(Chunk& root,std::span<const CommandEvent> events,std::uint32_t groups) {
    if(events.size()>(maxRiffBytes-4)/nativeSize)throw std::runtime_error("Command Track exceeds RIFF capacity");
    Bytes bytes(4+nativeSize*events.size());put32(bytes,0,nativeSize);
    music::Tick previous=-1;
    for(std::size_t i=0;i<events.size();++i) {
        const auto& event=events[i];
        validate(event);
        if(event.time<=previous||event.time>INT32_MAX)throw std::runtime_error("Invalid generated Command time");
        previous=event.time;
        writeEvent(bytes,4+i*nativeSize,event);
    }
    const auto track=addTrack(root,TrackType::commands,groups);
    eventChunk(root,track).data=std::move(bytes);
}
}
