#include <producer/formats/directmusic.h>
#include <algorithm>
#include <bit>
#include <stdexcept>

namespace producer::formats::directmusic {
namespace {
std::size_t stride(ByteView bytes) {
    const auto size=read32(bytes,0);
    if(size<10||(bytes.size()-4)%size)throw std::runtime_error("Invalid SignPost record size");
    return size;
}
template<class Segment>
auto& signpostTrack(Segment& root,std::size_t track) {
    auto* tracks=root.find("LIST","trkl");
    if(!tracks)throw std::runtime_error("Segment track list is missing");
    auto& item=tracks->children.at(track);
    const auto* header=item.find("trkh");
    if(item.id!="RIFF"||item.type!="DMTK"||!header||readGuid(header->data,0)!=signpostTrackIdentity)
        throw std::runtime_error("Select a SignPost Track");
    return item;
}
Chunk& eventChunk(Chunk& root,std::size_t track) {
    auto* events=signpostTrack(root,track).find("sgnp");
    if(!events)throw std::runtime_error("SignPost Track has no event chunk");
    return *events;
}
}
std::vector<SignpostEvent> inspectSignposts(const Chunk& events) {
    const auto& bytes=events.data;
    const auto size=stride(bytes);
    std::vector<SignpostEvent> result;
    for(std::size_t at=4;at<bytes.size();at+=size)
        result.push_back({readSigned32(bytes,at),read32(bytes,at+4),read16(bytes,at+8)});
    return result;
}
std::size_t setSignpost(Chunk& root,std::size_t track,std::optional<std::size_t> index,SignpostEvent value) {
    auto& chunk=eventChunk(root,track);
    auto& bytes=chunk.data;
    const auto size=stride(bytes);
    const auto events=inspectSignposts(chunk);
    const auto* previous=index?&events.at(*index):nullptr;
    const auto groups=value.chords&~signpostCadence;
    if((!std::has_single_bit(groups)||(groups&~signpostGroupMask))
        &&(!previous||groups!=(previous->chords&~signpostCadence)))
        throw std::runtime_error("Choose one SignPost group A–F or 1–7");
    const auto changedTime=!previous||previous->time!=value.time;
    if(changedTime) {
        const auto view=inspectSegment(root);
        if(value.time<0||value.time>=view.length)throw std::runtime_error("Place the SignPost inside the Segment");
        const auto map=trackMeter(view,track);
        const auto position=map.position(value.time);
        if(position.measure<1||position.measure>65536)throw std::runtime_error("SignPost measure exceeds the native range");
        value.measure=static_cast<std::uint16_t>(position.measure-1);
        value.time=map.measureStart(value.time);
        for(std::size_t i=0;i<events.size();++i)
            if((!index||*index!=i)&&(events[i].time==value.time||events[i].measure==value.measure))
                throw std::runtime_error("A SignPost already occupies this measure");
    }else value.measure=previous->measure;
    const auto old=4+index.value_or(events.size())*size;
    Bytes record(size);
    if(previous)std::copy_n(bytes.begin()+old,size,record.begin());
    put32(record,0,static_cast<std::uint32_t>(value.time));
    put32(record,4,value.chords);put16(record,8,value.measure);
    if(!changedTime) {
        std::copy(record.begin(),record.end(),bytes.begin()+old);
        return *index;
    }
    Bytes edited=bytes;
    if(previous)edited.erase(edited.begin()+old,edited.begin()+old+size);
    std::size_t at=4;
    while(at<edited.size()&&readSigned32(edited,at)<=value.time)at+=size;
    edited.insert(edited.begin()+at,record.begin(),record.end());
    bytes=std::move(edited);
    return (at-4)/size;
}
void deleteSignpost(Chunk& root,std::size_t track,std::size_t index) {
    auto& bytes=eventChunk(root,track).data;
    const auto size=stride(bytes);
    if(index>=(bytes.size()-4)/size)throw std::runtime_error("Select an existing SignPost");
    const auto at=bytes.begin()+4+index*size;
    bytes.erase(at,at+size);
}
std::string signpostGroups(std::uint32_t mask) {
    std::string names;
    for(unsigned i=0;i<15;++i)if((mask&signpostGroupMask)&(std::uint32_t{1}<<i)) {
        if(!names.empty())names+=", ";
        names+=static_cast<char>(i<6?'A'+i:'1'+i-8);
    }
    return names;
}
std::optional<SignpostActivity> signpostActivity(const Chunk& root,std::size_t track) {
    const auto* design=signpostTrack(root,track).find("pspd");
    if(!design)return SignpostActivity::bypass;
    const auto& bytes=design->data;
    if(bytes.size()!=2&&bytes.size()<4)return {};
    const auto value=bytes.size()==2?read16(bytes,0):read32(bytes,0);
    if(value>static_cast<unsigned>(SignpostActivity::bypass))return {};
    return static_cast<SignpostActivity>(value);
}
void setSignpostActivity(Chunk& root,std::size_t track,SignpostActivity activity) {
    const auto value=static_cast<std::uint32_t>(activity);
    if(value>static_cast<unsigned>(SignpostActivity::bypass))
        throw std::runtime_error("Choose a Signpost Activity Level");
    auto& item=signpostTrack(root,track);
    auto* design=item.find("pspd");
    if(!design){
        if(activity==SignpostActivity::bypass)return;
        design=&item.children.emplace_back(leaf("pspd",Bytes(4)));
    }
    auto& bytes=design->data;
    if(bytes.size()==2)put16(bytes,0,static_cast<std::uint16_t>(value));
    else if(bytes.size()>=4)put32(bytes,0,value);
    else throw std::runtime_error("Unsupported Signpost Activity data");
}
}
