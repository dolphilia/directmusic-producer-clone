#include <producer/formats/directmusic.h>

#include <algorithm>
#include <set>
#include <stdexcept>
#include <string_view>
#include <tuple>

namespace producer::formats::directmusic {
namespace {
using Mode=music::ArticulationMode;
constexpr std::size_t maximumDefinitions=4096;
constexpr std::size_t maximumPoints=2000000;
constexpr std::size_t pointSize=12;

template<class C> auto* unique(C& parent,std::string_view id,std::string_view type={}) {
    decltype(&parent.children.front()) found=nullptr;
    for(auto& child:parent.children)if(child.id==id&&(type.empty()||child.type==type)){
        if(found)throw std::runtime_error("Duplicate Sequence articulation chunk");
        found=&child;
    }
    return found;
}
const Bytes& data(const Chunk& parent,std::string_view id) {
    if(const auto* child=unique(parent,id))return child->data;
    throw std::runtime_error("Missing Sequence articulation chunk");
}
std::uint64_t programKey(const SequenceArticulation& definition) noexcept {
    return bandProgramKey(definition.patch,definition.program?&*definition.program:nullptr);
}
void validate(const SequenceArticulations& lane) {
    if(lane.definitions.size()>maximumDefinitions||lane.points.size()>maximumPoints)
        throw std::runtime_error("Too many Sequence articulations");
    std::set<std::tuple<std::uint32_t,std::uint64_t,std::string_view>> names;
    for(const auto& item:lane.definitions){
        if(item.pchannel>=bandChannelLimit||(item.patch&~0x807f7f7fu)||item.name.empty()||
            item.name.size()>512||item.name.find('\0')!=std::string::npos||
            item.number>127||item.value>127||(item.mode!=Mode::controller&&item.value==0)||
            (item.mode!=Mode::keySwitch&&item.mode!=Mode::heldKey&&item.mode!=Mode::controller))
            throw std::runtime_error("Invalid Sequence articulation definition");
        if(!names.emplace(item.pchannel,programKey(item),item.name).second)
            throw std::runtime_error("The articulation name is already used for this Program and PChannel");
    }
    for(const auto& point:lane.points)
        if(point.time<INT32_MIN||point.time>INT32_MAX||point.definition>=lane.definitions.size()||
            (point.release&&lane.definitions[point.definition].mode!=Mode::heldKey))
            throw std::runtime_error("Invalid Sequence articulation position");
}
}

SequenceArticulations inspectSequenceArticulations(const Chunk& track) {
    SequenceArticulations result;
    const auto* lane=unique(track,"LIST",sequenceArticulationList);
    if(!lane)return result;
    const auto& version=data(*lane,"harv");
    if(version.size()!=4||read32(version,0)!=1)
        throw std::runtime_error("Unsupported Sequence articulation version");
    for(const auto& child:lane->children)if(child.id=="LIST"&&child.type==sequenceArticulationDefinition){
        if(result.definitions.size()==maximumDefinitions)
            throw std::runtime_error("Too many Sequence articulation definitions");
        const auto& setting=data(child,"hard");
        const auto& name=data(child,"name");
        if(setting.size()!=11||name.size()<2||name.size()>1026||read16(name,name.size()-2)!=0)
            throw std::runtime_error("Invalid Sequence articulation definition");
        SequenceArticulation item{.pchannel=read32(setting,0),.patch=read32(setting,4),
            .name=decodeUtf16le(name),.mode=static_cast<Mode>(setting[8]),.number=setting[9],.value=setting[10]};
        if(const auto* program=unique(child,"LIST","hpgr"))item.program=inspectHalionProgramReference(*program);
        result.definitions.push_back(std::move(item));
    }
    const auto& positions=data(*lane,"hart");
    if(positions.size()%pointSize||positions.size()/pointSize>maximumPoints)
        throw std::runtime_error("Invalid Sequence articulation positions");
    for(std::size_t at=0;at<positions.size();at+=pointSize){
        const auto flags=read32(positions,at+8);
        if(flags>1)throw std::runtime_error("Invalid Sequence articulation action");
        result.points.push_back({readSigned32(positions,at),read32(positions,at+4),flags!=0});
    }
    validate(result);
    return result;
}

void setSequenceArticulations(Chunk& segment,std::size_t index,const SequenceArticulations& lane) {
    validate(lane);
    auto* tracks=unique(segment,"LIST","trkl");
    if(kind(segment)!=Kind::segment||!tracks||index>=tracks->children.size())
        throw std::runtime_error("Expected a Sequence track");
    auto& track=tracks->children[index];
    if(track.id!="RIFF"||track.type!="DMTK"||!unique(track,"seqt"))
        throw std::runtime_error("Expected a Sequence track");
    auto* stored=unique(track,"LIST",sequenceArticulationList);
    if(stored)(void)inspectSequenceArticulations(track);
    if(lane.definitions.empty()){
        if(stored)track.children.erase(track.children.begin()+(stored-track.children.data()));
        return;
    }
    Bytes version(4);
    put32(version,0,1);
    auto next=container("LIST",sequenceArticulationList,{leaf("harv",std::move(version))});
    for(const auto& item:lane.definitions){
        Bytes setting(11);
        put32(setting,0,item.pchannel);
        put32(setting,4,item.patch);
        setting[8]=static_cast<std::uint8_t>(item.mode);
        setting[9]=item.number;
        setting[10]=item.value;
        auto definition=container("LIST",sequenceArticulationDefinition,
            {leaf("hard",std::move(setting)),leaf("name",utf16le(item.name))});
        if(item.program)definition.children.push_back(makeHalionProgramReference(*item.program));
        next.children.push_back(std::move(definition));
    }
    Bytes positions(lane.points.size()*pointSize);
    for(std::size_t index=0;index<lane.points.size();++index){
        const auto& point=lane.points[index];
        const auto at=index*pointSize;
        put32(positions,at,static_cast<std::uint32_t>(point.time));
        put32(positions,at+4,static_cast<std::uint32_t>(point.definition));
        put32(positions,at+8,point.release?1:0);
    }
    next.children.push_back(leaf("hart",std::move(positions)));
    if(stored)*stored=std::move(next);
    else track.children.push_back(std::move(next));
}

std::vector<music::TimedMidi> sequenceArticulationMidi(std::span<const SequenceArticulationTrack> tracks) {
    std::vector<music::TimedMidi> result;
    for(const auto& track:tracks){
        if(!track.groups)continue;
        for(const auto& point:track.articulations.points){
            const auto& item=track.articulations.definitions.at(point.definition);
            const auto mode=point.release?Mode::releaseKey:item.mode;
            const auto status=mode==Mode::releaseKey?0x80:mode==Mode::controller?0xb0:0x90;
            const music::MidiMessage message{item.pchannel,static_cast<std::uint8_t>(status),item.number,
                point.release?std::uint8_t{0}:item.value,programKey(item),mode};
            result.push_back({point.time,message,1,track.groups,track.milliseconds});
        }
    }
    return result;
}
}
