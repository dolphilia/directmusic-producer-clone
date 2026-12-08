#include <producer/formats/audio_path.h>
#include <producer/formats/directmusic.h>
#include <producer/formats/tool_graph.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <numeric>
#include <stdexcept>

namespace producer::formats::directmusic {
namespace {
// Keep the editor's display state separate from the native target and curve fields.
constexpr char paramDisplayChunk[]="pcdv";
constexpr char paramNameChunk[]="qVPN";
constexpr std::array<std::uint8_t,4> expandedParamDisplay{1,0,0,0};
bool isExpandedParamDisplay(const Chunk& chunk) {
    return chunk.id==paramDisplayChunk&&std::ranges::equal(chunk.data,expandedParamDisplay);
}
template<class C> auto* optional(C& parent,const char* tag,const char* type="") {
    auto* result=parent.find(tag,type);
    if(result&&std::count_if(parent.children.begin(),parent.children.end(),[&](const auto& c){return c.id==tag&&(!*type||c.type==type);})>1)
        throw std::runtime_error(std::string("Ambiguous Parameter Control field ")+tag+type);
    return result;
}
template<class C> auto& required(C& parent,const char* tag,const char* type="") {
    auto* result=optional(parent,tag,type);
    if(!result)throw std::runtime_error(std::string("Missing Parameter Control field ")+tag+type);
    return *result;
}
bool listOf(const Chunk& c,const char* type){return c.id=="LIST"&&c.type==type;}
template<class C> auto& at(C& parent,const char* type,std::size_t index){
    for(auto& child:parent.children)if(listOf(child,type)&&index--==0)return child;
    throw std::runtime_error("Select an existing Parameter Control lane");
}
Chunk& trackAt(Chunk& segment,std::size_t index) {
    auto& tracks=required(segment,"LIST","trkl").children;
    if(index>=tracks.size()||tracks[index].id!="RIFF"||tracks[index].type!="DMTK"||
        readGuid(required(tracks[index],"trkh").data,0)!=paramTrackIdentity)
        throw std::runtime_error("Select a Parameter Control Track");
    return tracks[index];
}
ParamTarget readTarget(const Bytes& b) {
    return {readGuid(b,4),readGuid(b,32),read32(b,20),read32(b,24),read32(b,28),read32(b,48),read32(b,0)};
}
Bytes encodeTarget(const ParamTarget& target) {
    Bytes b(52);
    put32(b,0,target.flags);putGuid(b,4,target.timeFormat);put32(b,20,target.channel);put32(b,24,target.stage);
    put32(b,28,target.buffer);putGuid(b,32,target.objectClass);put32(b,48,target.index);
    return b;
}
std::size_t stride(const Bytes& b) {
    const auto size=read32(b,0);
    if(size<24||size>maxRiffBytes-4||(b.size()-4)%size)throw std::runtime_error("Invalid Parameter Control curve stride");
    return size;
}
music::ParameterCurve readCurve(ByteView data,std::size_t i) {
    music::ParameterCurve curve{readSigned32(data,i),readSigned32(data,i+4),std::bit_cast<float>(read32(data,i+8)),
        std::bit_cast<float>(read32(data,i+12)),static_cast<music::ParameterShape>(read32(data,i+16)),read32(data,i+20)};
    if(curve.start>curve.end||!std::isfinite(curve.from)||!std::isfinite(curve.to))throw std::runtime_error("Invalid Parameter Control curve");
    return curve;
}
void writeCurve(Bytes& data,std::size_t i,const music::ParameterCurve& curve) {
    put32(data,i,static_cast<std::uint32_t>(curve.start));
    put32(data,i+4,static_cast<std::uint32_t>(curve.end));
    put32(data,i+8,std::bit_cast<std::uint32_t>(curve.from));
    put32(data,i+12,std::bit_cast<std::uint32_t>(curve.to));
    put32(data,i+16,static_cast<std::uint32_t>(curve.shape));
    put32(data,i+20,curve.flags);
}
ParamLane readLane(const Chunk& lane) {
    const auto& h=required(lane,"prph").data;
    ParamLane result{read32(h,4),read32(h,0),{}};
    if(const auto* name=optional(lane,paramNameChunk))result.name=decodeUtf16le(name->data);
    if(const auto* payload=optional(lane,"prcc")){
        const auto size=stride(payload->data);
        for(std::size_t i=4;i<payload->data.size();i+=size)result.curves.push_back(readCurve(payload->data,i));
    }
    return result;
}
ParamObject readObject(const Chunk& entry) {
    ParamObject result{readTarget(required(entry,"proh").data),{},std::ranges::any_of(entry.children,isExpandedParamDisplay)};
    for(const auto& lane:entry.children)if(listOf(lane,"prpl"))result.parameters.push_back(readLane(lane));
    return result;
}
bool accepts(const ToolInstance& tool,std::uint32_t channel) {
    return tool.enabled&&(channel==paramAllChannels||tool.channels.empty()||
        std::find(tool.channels.begin(),tool.channels.end(),channel)!=tool.channels.end());
}
Chunk newStereoPath(std::uint32_t channel) {
    const auto id=newGuid();
    constexpr Guid synth{0x32,0x94,0xbb,0x26,0xfe,0x45,0xd3,0x48,0xa3,0x75,0x24,0x72,0xc5,0xe3,0xe7,0x86};
    constexpr Guid stereo{0x45,0xc5,0x6c,0x18,0x29,0xdb,0xd3,0x11,0x9b,0xd1,0,0x80,0xc7,0x15,0x0a,0x74};
    const auto count=std::max(16u,channel+1);
    Bytes port(28),route(32),params(36),attributes(20);
    putGuid(port,0,synth);put32(port,20,count);put32(port,24,2);
    put32(route,4,count);put32(route,8,1);putGuid(route,16,stereo);
    put32(params,0,36);put32(params,4,2);put32(params,12,(count-1)/16+1);
    putGuid(attributes,0,stereo);put32(attributes,16,2);
    auto routes=container("LIST","pchl",{leaf("pchh",std::move(route))});
    auto ports=container("LIST","pcsl",{container("LIST","pcfl",{leaf("pcfh",std::move(port)),leaf("pprh",std::move(params)),std::move(routes)})});
    auto buffers=container("LIST","dbfl",{leaf("ddah",std::move(attributes))});
    return container("RIFF","DMAP",{leaf("guid",Bytes(id.begin(),id.end())),std::move(ports),std::move(buffers),newToolGraph()});
}
Chunk newLane(std::uint32_t parameter) {
    Bytes header(8);put32(header,4,parameter);
    Bytes curves(4);put32(curves,0,24);
    return container("LIST","prpl",{leaf("prph",std::move(header)),leaf("prcc",std::move(curves))});
}
Chunk& laneAt(Chunk& segment,ParamAddress address) {
    auto& root=required(trackAt(segment,address.track),"LIST","prmt");
    return at(at(root,"prol",address.object),"prpl",address.parameter);
}
ParamAddress addParameterLane(Chunk& segment,std::size_t track,const ParamTarget& target,std::uint32_t parameter) {
    auto& owner=trackAt(segment,track);
    const auto parsed=inspectParamTrack(owner,track);
    if(!parsed.issue.empty())throw std::runtime_error(parsed.issue);
    auto* root=optional(owner,"LIST","prmt");
    if(!root){owner.children.push_back(container("LIST","prmt"));root=&owner.children.back();}
    for(std::size_t oi=0;oi<parsed.objects.size();++oi){
        const auto& object=parsed.objects[oi];
        if(object.target!=target)continue;
        for(std::size_t pi=0;pi<object.parameters.size();++pi)if(object.parameters[pi].index==parameter){
            if(object.parameters[pi].flags)throw std::runtime_error("The existing parameter uses unsupported flags");
            return {track,oi,pi};
        }
        auto& children=at(*root,"prol",oi).children;
        children.push_back(newLane(parameter));
        std::erase_if(children,isExpandedParamDisplay);
        return {track,oi,object.parameters.size()};
    }
    root->children.push_back(container("LIST","prol",{leaf("proh",encodeTarget(target)),newLane(parameter)}));
    return {track,parsed.objects.size(),0};
}
}

ParamTrack inspectParamTrack(const Chunk& track,std::size_t index) {
    try{
        ParamTrack result{index,{},{}};
        if(const auto* root=optional(track,"LIST","prmt"))
            for(const auto& item:root->children)if(listOf(item,"prol"))result.objects.push_back(readObject(item));
        return result;
    }catch(const std::runtime_error& e){return {index,{},e.what()};}
}
bool velocityParameter(const ParamTarget& target,const ParamLane& lane) noexcept {
    return target.objectClass==velocityToolClass&&target.timeFormat==paramTimeMusic&&(target.stage==paramSegmentTool||target.stage==paramAudioPathTool)&&
        target.channel<0xfffffffcu&&!target.flags&&!lane.flags&&!lane.index;
}
bool velocityCurve(const music::ParameterCurve& curve) noexcept {
    return music::knownParameterShape(curve.shape)&&curve.flags<=2&&
        curve.from>=0&&curve.from<=1&&curve.to>=0&&curve.to<=1;
}
bool instrumentParameter(const ParamTarget& target,const ParamLane& lane) noexcept {
    return target.stage==paramVst3Instrument&&target.timeFormat==paramTimeMusic&&target.objectClass!=Guid{}&&
        target.channel<paramAllChannels&&!target.flags&&!target.buffer&&!target.index&&!lane.flags&&
        lane.index!=UINT32_MAX&&!lane.name.empty()&&lane.name.size()<=512;
}
ParamAddress addInstrumentParameter(Chunk& segment,std::size_t track,const music::InstrumentParameter& parameter) {
    const ParamTarget target{.objectClass=parameter.component,.channel=parameter.channel,.stage=paramVst3Instrument};
    if(!instrumentParameter(target,{parameter.id,0,{},parameter.name}))
        throw std::runtime_error("Invalid instrument parameter");
    auto& owner=trackAt(segment,track);
    const auto existing=inspectParamTrack(owner,track);
    for(const auto& object:existing.objects)if(object.target==target)
        for(const auto& lane:object.parameters)if(lane.index==parameter.id&&lane.name!=parameter.name)
            throw std::runtime_error("This parameter ID already has a different name in the track. Delete its old lane first.");
    const auto address=addParameterLane(segment,track,target,parameter.id);
    auto& lane=laneAt(segment,address);
    if(!lane.find(paramNameChunk))lane.children.push_back(leaf(paramNameChunk,utf16le(parameter.name)));
    return address;
}
ParamAddress addVelocityTarget(Chunk& segment,std::size_t track,std::uint32_t channel) {
    if(channel>=paramAllChannels)throw std::runtime_error("Choose an individual PChannel for a Velocity Tool");
    auto next=segment;
    auto* path=optional(next,"RIFF","DMAP");
    if(!path){next.children.push_back(newStereoPath(channel));path=&next.children.back();}
    auto* graph=optional(*path,"RIFF","DMTG");
    if(!graph){path->children.push_back(newToolGraph());graph=&path->children.back();}
    ParamTarget target;target.channel=channel;
    const auto tools=inspectToolGraph(*graph);
    const auto found=std::find_if(tools.begin(),tools.end(),[&](const auto& tool){return tool.classId==velocityToolClass&&accepts(tool,channel);});
    if(found==tools.end()){
        appendVelocityTool(*graph,{channel});
    }else (void)velocityToolGain(*found);
    const auto address=addParameterLane(next,track,target,0);
    segment=std::move(next);
    return address;
}
ParamAddress addVelocityParameter(Chunk& segment,std::size_t track,std::uint32_t stage,std::size_t index,
    std::uint32_t channel,const Chunk* defaultAudioPath) {
    if(channel>paramAllChannels)throw std::runtime_error("Choose a valid PChannel");
    const Chunk* owner=&segment;
    if(stage==paramAudioPathTool){
        owner=enabledEmbeddedAudioPath(segment);
        if(!owner)owner=defaultAudioPath;
    }else if(stage!=paramSegmentTool)throw std::runtime_error("Choose a ToolGraph stage");
    const auto* graph=owner?embeddedToolGraph(*owner):nullptr;
    const auto tools=graph?inspectToolGraph(*graph):std::vector<ToolInstance>{};
    if(index>=tools.size()||tools[index].classId!=velocityToolClass||!accepts(tools[index],channel))
        throw std::runtime_error("The selected Velocity Tool is unavailable on that PChannel");
    (void)velocityToolGain(tools[index]);
    ParamTarget target;
    target.stage=stage;target.channel=channel;
    target.index=static_cast<std::uint32_t>(std::count_if(tools.begin(),tools.begin()+index,[&](const auto& tool){
        return tool.classId==velocityToolClass&&accepts(tool,channel);
    }));
    return addParameterLane(segment,track,target,0);
}
const AudioPathEffect* parameterBufferEffect(const AudioPathView& view,const ParamTarget& target) {
    if(target.stage!=paramBufferDmo)return nullptr;
    for(const auto& port:view.ports)for(const auto& route:port.routes){
        if(target.channel<route.base||target.channel-route.base>=route.count||target.buffer>=route.buffers.size())continue;
        const auto& effects=view.buffers.at(route.buffers[target.buffer]).effects;
        std::uint32_t index=0;
        for(const auto& effect:effects)
            if(effect.classId==target.objectClass&&index++==target.index)return &effect;
    }
    return nullptr;
}
ParamAddress addEchoParameter(Chunk& segment,std::size_t track,const ParamTarget& target,std::uint32_t parameter) {
    const auto* path=enabledEmbeddedAudioPath(segment);
    if(!path||target.stage!=paramBufferDmo||target.objectClass!=echoEffectClass||parameter>1)
        throw std::runtime_error("Choose WetDryMix or Feedback on an Echo effect in the Segment's AudioPath");
    const auto view=inspectAudioPath(*path);
    if(!parameterBufferEffect(view,target))throw std::runtime_error("The selected Echo effect is unavailable on that PChannel");
    return addParameterLane(segment,track,target,parameter);
}
void setParamObjectExpanded(Chunk& segment,std::size_t track,std::size_t object,bool expanded) {
    auto& params=required(trackAt(segment,track),"LIST","prmt");
    auto& children=at(params,"prol",object).children;
    if(!expanded)std::erase_if(children,isExpandedParamDisplay);
    else if(std::ranges::none_of(children,isExpandedParamDisplay))
        children.push_back(leaf(paramDisplayChunk,Bytes(expandedParamDisplay.begin(),expandedParamDisplay.end())));
}
std::optional<ParamTarget> standardWavesReverbTarget(const AudioPathView& path) {
    if(path.buffers.size()!=2||path.ports.size()!=1||path.ports.front().routes.size()!=1)return {};
    const auto& route=path.ports.front().routes.front();
    const auto& dry=path.buffers[0];
    const auto& wet=path.buffers[1];
    if(route.buffers.size()!=1||route.buffers.front()!=0||dry.channels!=2||dry.mixIn()||
        wet.port||wet.id!=reverbBufferId||!(wet.flags&audioBufferPredefined)||!wet.effects.empty()||
        !audioPathCanSend(path,0,1))return {};
    if(dry.effects.size()!=1)return {};
    const auto& send=dry.effects.front();
    if(send.classId!=audioSendClass||send.flags||!send.attenuation||send.sendTo!=wet.id)return {};
    // The standard DirectMusic path exposes the shared Waves DMO as buffer 1.
    ParamTarget target;
    target.channel=paramAllChannels;
    target.stage=paramBufferDmo;
    target.buffer=1;
    target.objectClass=wavesReverbClass;
    return target;
}
ParamAddress addPerformanceWavesInGain(Chunk& segment,std::size_t track,const ParamTarget& target,const Chunk* activeAudioPath) {
    if(!activeAudioPath||standardWavesReverbTarget(inspectAudioPath(*activeAudioPath))!=target)
        throw std::runtime_error("WavesReverb is unavailable in the Performance's active AudioPath");
    return addParameterLane(segment,track,target,0);
}
std::size_t setParamCurve(Chunk& segment,ParamAddress address,std::optional<std::size_t> index,const music::ParameterCurve& value) {
    auto& lane=laneAt(segment,address);
    const auto* chunk=optional(lane,"prcc");
    const auto size=chunk?stride(chunk->data):24;
    const auto parsed=readLane(lane);
    if(index&&*index>=parsed.curves.size())throw std::runtime_error("Select an existing Parameter Control curve");
    const auto* old=index?&parsed.curves[*index]:nullptr;
    const auto& owner=at(required(trackAt(segment,address.track),"LIST","prmt"),"prol",address.object);
    const auto target=readTarget(required(owner,"proh").data);
    music::Tick length=readSigned32(required(segment,"segh").data,4);
    if(target.timeFormat==paramTimeReference&&echoParameter(target,parsed)&&
        (trackFlags(segment,address.track)&trackClockTime))
        length=music::TempoMap(inspectSegment(segment).tempos).sample(length,1000.0);
    if(value.start>value.end||value.start<INT32_MIN||value.end>INT32_MAX||!std::isfinite(value.from)||!std::isfinite(value.to)||
        ((!old||value.start!=old->start)&&value.start<0)||((!old||value.end!=old->end)&&value.end>length))
        throw std::runtime_error("Use finite values and a curve range inside the Segment");
    if((!old||old->shape!=value.shape)&&!music::knownParameterShape(value.shape))throw std::runtime_error("Choose a known Parameter Control shape");
    if((!old||old->flags!=value.flags)&&value.flags>2)throw std::runtime_error("Choose a known Parameter Control start mode");
    if(velocityParameter(target,parsed)&&!velocityCurve(value)&&(!old||velocityCurve(*old)))
        throw std::runtime_error("Velocity Tool curves require a supported shape and start mode, with values from 0 to 1");
    if(instrumentParameter(target,parsed)&&(!velocityCurve(value)||value.flags))
        throw std::runtime_error("Instrument automation requires fixed start and end values from 0 to 1");
    if(old&&*old==value)return *index;
    if(parsed.curves.size()+(index?0:1)>(maxRiffBytes-4)/size)throw std::runtime_error("Parameter Control curve capacity exceeded");
    Bytes changed(size);
    if(index)std::copy_n(chunk->data.begin()+4+size*(*index),size,changed.begin());
    writeCurve(changed,0,value);
    std::vector<std::pair<music::Tick,std::size_t>> order;
    for(std::size_t i=0;i<parsed.curves.size();++i)order.emplace_back(i==index?value.start:parsed.curves[i].start,i);
    if(!index)order.emplace_back(value.start,parsed.curves.size());
    std::stable_sort(order.begin(),order.end(),[](const auto& a,const auto& b){return a.first<b.first;});
    Bytes data(4);put32(data,0,static_cast<std::uint32_t>(size));data.reserve(4+size*order.size());
    std::size_t selected=0;
    for(const auto& [time,i]:order){
        if(i==index.value_or(parsed.curves.size())){selected=(data.size()-4)/size;data.insert(data.end(),changed.begin(),changed.end());}
        else data.insert(data.end(),chunk->data.begin()+4+size*i,chunk->data.begin()+4+size*(i+1));
    }
    if(auto* current=lane.find("prcc"))current->data=std::move(data);
    else lane.children.push_back(leaf("prcc",std::move(data)));
    return selected;
}
void applyInstrumentParameterTake(Chunk& segment,ParamAddress address,std::span<const music::ParameterCurve> incoming,
        std::span<const std::size_t> replace) {
    auto& object=at(required(trackAt(segment,address.track),"LIST","prmt"),"prol",address.object);
    auto& lane=at(object,"prpl",address.parameter);
    const auto parsed=readLane(lane);
    if(!instrumentParameter(readTarget(required(object,"proh").data),parsed))
        throw std::runtime_error("Select an instrument Parameter Control lane");
    const auto length=readSigned32(required(segment,"segh").data,4);
    for(const auto& curve:incoming)
        if(curve.start<0||curve.start>curve.end||curve.end>length||curve.flags||!velocityCurve(curve))
            throw std::runtime_error("Invalid instrument automation take");
    const auto* chunk=optional(lane,"prcc");
    const auto size=chunk?stride(chunk->data):24;
    const auto count=parsed.curves.size();
    std::vector<bool> removed(count);
    for(const auto i:replace){
        if(i>=count)throw std::runtime_error("Select an existing Parameter Control curve");
        removed[i]=true;
    }
    const auto remaining=static_cast<std::size_t>(std::ranges::count(removed,false));
    if(remaining+incoming.size()>(maxRiffBytes-4)/size)
        throw std::runtime_error("Parameter Control curve capacity exceeded");
    std::vector<std::pair<music::Tick,std::size_t>> order;
    order.reserve(remaining+incoming.size());
    for(std::size_t i=0;i<count;++i)if(!removed[i])order.emplace_back(parsed.curves[i].start,i);
    for(std::size_t i=0;i<incoming.size();++i)order.emplace_back(incoming[i].start,count+i);
    std::stable_sort(order.begin(),order.end(),[](const auto& a,const auto& b){return a.first<b.first;});
    Bytes data(4+size*order.size());
    put32(data,0,static_cast<std::uint32_t>(size));
    for(std::size_t i=0;i<order.size();++i){
        const auto original=order[i].second, offset=4+i*size;
        if(original<count)std::copy_n(chunk->data.begin()+4+original*size,size,data.begin()+offset);
        else writeCurve(data,offset,incoming[original-count]);
    }
    if(auto* current=lane.find("prcc"))current->data=std::move(data);
    else lane.children.push_back(leaf("prcc",std::move(data)));
}
bool echoParameter(const ParamTarget& target,const ParamLane& lane) noexcept {
    return target.objectClass==echoEffectClass&&target.stage==paramBufferDmo&&
        (target.timeFormat==paramTimeMusic||target.timeFormat==paramTimeReference)&&!target.flags&&!lane.flags&&lane.index<=1;
}
bool editableEchoCurve(const music::ParameterCurve& curve) noexcept {
    return curve.flags<=1&&music::knownParameterShape(curve.shape);
}
bool canEditEchoParamCurveGroup(const ParamTarget& target,const ParamLane& lane,std::span<const std::size_t> indices) noexcept {
    if(!echoParameter(target,lane))return false;
    if(indices.empty())return lane.curves.size()>1&&std::ranges::all_of(lane.curves,editableEchoCurve);
    return std::ranges::all_of(indices,[&](auto i){return i<lane.curves.size()&&editableEchoCurve(lane.curves[i]);});
}
void sortReferenceEchoCurvesByStart(Chunk& track,const ParamTrack& view) {
    if(!view.issue.empty())return;
    for(std::size_t oi=0;oi<view.objects.size();++oi){
        const auto& object=view.objects[oi];
        if(object.target.timeFormat!=paramTimeReference)continue;
        for(std::size_t li=0;li<object.parameters.size();++li){
            const auto& lane=object.parameters[li];
            if(!canEditEchoParamCurveGroup(object.target,lane)||std::ranges::is_sorted(lane.curves,{},&music::ParameterCurve::start))continue;
            auto& root=required(track,"LIST","prmt");
            auto& data=required(at(at(root,"prol",oi),"prpl",li),"prcc").data;
            const auto size=stride(data);
            std::vector<std::size_t> indices(lane.curves.size());
            std::iota(indices.begin(),indices.end(),0);
            std::stable_sort(indices.begin(),indices.end(),[&](auto a,auto b){return lane.curves[a].start<lane.curves[b].start;});
            Bytes ordered(data.begin(),data.begin()+4);
            ordered.reserve(data.size());
            for(const auto i:indices){
                const auto record=data.begin()+4+i*size;
                ordered.insert(ordered.end(),record,record+size);
            }
            data=std::move(ordered);
        }
    }
}
ParamCurveMove clampEchoParamMove(std::span<const music::ParameterCurve> curves,ParamCurveMove move) noexcept {
    if(curves.empty()||!std::isfinite(move.value))return {};
    auto first=curves.front().start,last=curves.front().end;
    auto low=std::min(curves.front().from,curves.front().to),high=std::max(curves.front().from,curves.front().to);
    for(const auto& curve:curves){
        first=std::min(first,curve.start);last=std::max(last,curve.end);
        low=std::min({low,curve.from,curve.to});high=std::max({high,curve.from,curve.to});
    }
    move.ticks=std::clamp(move.ticks,std::min<music::Tick>(0,-first),INT32_MAX-last);
    move.value=std::clamp(move.value,std::min(0.0,-double(low)),std::max(0.0,double(echoParameterMaximum)-high));
    return move;
}
music::ParameterCurve shiftedParamCurve(music::ParameterCurve curve,ParamCurveMove move) noexcept {
    curve.start+=move.ticks;curve.end+=move.ticks;
    curve.from=static_cast<float>(curve.from+move.value);curve.to=static_cast<float>(curve.to+move.value);
    return curve;
}
namespace {
std::vector<std::size_t> echoCurveIndices(const ParamTarget& target,const ParamLane& lane,std::span<const std::size_t> indices) {
    if(!canEditEchoParamCurveGroup(target,lane,indices))
        throw std::runtime_error("Select Echo curves with supported shapes and stored values");
    if(indices.empty()){
        std::vector<std::size_t> all(lane.curves.size());
        std::iota(all.begin(),all.end(),0);
        return all;
    }
    std::vector<bool> seen(lane.curves.size());
    for(const auto i:indices){
        if(seen[i])throw std::runtime_error("Select each Echo curve only once");
        seen[i]=true;
    }
    return {indices.begin(),indices.end()};
}
}
void moveEchoParamCurves(Chunk& segment,ParamAddress address,ParamCurveMove move,std::span<const std::size_t> indices,bool copy) {
    auto& object=at(required(trackAt(segment,address.track),"LIST","prmt"),"prol",address.object);
    auto& lane=at(object,"prpl",address.parameter);
    const auto parsed=readLane(lane);
    const auto selected=echoCurveIndices(readTarget(required(object,"proh").data),parsed,indices);
    std::vector<music::ParameterCurve> curves;
    curves.reserve(selected.size());
    for(const auto i:selected)curves.push_back(parsed.curves[i]);
    move=clampEchoParamMove(curves,move);
    if(!move.ticks&&!move.value)return;
    auto& data=required(lane,"prcc").data;
    const auto size=stride(data);
    if(copy){
        if(parsed.curves.size()+selected.size()>(maxRiffBytes-4)/size)
            throw std::runtime_error("Parameter Control curve capacity exceeded");
        Bytes originals;
        originals.reserve(selected.size()*size);
        // Read the original records, including their extensions, before translating them in place.
        for(const auto i:selected){
            const auto record=data.begin()+4+i*size;
            originals.insert(originals.end(),record,record+size);
        }
        data.insert(data.end(),originals.begin(),originals.end());
    }
    for(const auto i:selected){
        const auto curve=shiftedParamCurve(parsed.curves[i],move);
        const auto pos=4+i*size;
        put32(data,pos,static_cast<std::uint32_t>(curve.start));
        put32(data,pos+4,static_cast<std::uint32_t>(curve.end));
        put32(data,pos+8,std::bit_cast<std::uint32_t>(curve.from));
        put32(data,pos+12,std::bit_cast<std::uint32_t>(curve.to));
    }
}
void flipEchoParamCurvesVertically(Chunk& segment,ParamAddress address,std::span<const std::size_t> indices) {
    auto& object=at(required(trackAt(segment,address.track),"LIST","prmt"),"prol",address.object);
    auto& lane=at(object,"prpl",address.parameter);
    const auto parsed=readLane(lane);
    const auto selected=echoCurveIndices(readTarget(required(object,"proh").data),parsed,indices);
    auto& data=required(lane,"prcc").data;
    const auto size=stride(data);
    for(const auto i:selected){
        const auto& curve=parsed.curves[i];
        const auto pos=4+i*size;
        put32(data,pos+8,std::bit_cast<std::uint32_t>(echoParameterMaximum-curve.from));
        put32(data,pos+12,std::bit_cast<std::uint32_t>(echoParameterMaximum-curve.to));
    }
}
void setEchoParamStartFromCurrent(Chunk& segment,ParamAddress address,std::span<const std::size_t> indices,bool enabled) {
    auto& object=at(required(trackAt(segment,address.track),"LIST","prmt"),"prol",address.object);
    auto& lane=at(object,"prpl",address.parameter);
    const auto selected=echoCurveIndices(readTarget(required(object,"proh").data),readLane(lane),indices);
    auto& data=required(lane,"prcc").data;
    const auto size=stride(data);
    for(const auto i:selected)put32(data,4+i*size+20,enabled?1u:0u);
}
void deleteParamCurve(Chunk& segment,ParamAddress address,std::size_t index) {
    auto& data=required(laneAt(segment,address),"prcc").data;
    const auto size=stride(data);
    if(index>=(data.size()-4)/size)throw std::runtime_error("Select an existing Parameter Control curve");
    data.erase(data.begin()+4+size*index,data.begin()+4+size*(index+1));
}
void deleteParamLane(Chunk& segment,ParamAddress address) {
    auto& root=required(trackAt(segment,address.track),"LIST","prmt");
    auto& object=at(root,"prol",address.object);
    auto& lane=at(object,"prpl",address.parameter);
    object.children.erase(object.children.begin()+(&lane-object.children.data()));
    if(std::ranges::none_of(object.children,[](const auto& child){return listOf(child,"prpl");}))
        root.children.erase(root.children.begin()+(&object-root.children.data()));
    else std::erase_if(object.children,isExpandedParamDisplay);
}
void deleteParamTrack(Chunk& segment,std::size_t index) {
    (void)trackAt(segment,index);
    auto& tracks=required(segment,"LIST","trkl").children;
    tracks.erase(tracks.begin()+static_cast<std::ptrdiff_t>(index));
}
void remapToolTargets(Chunk& segment,std::uint32_t stage,std::span<const ToolInstance> previous,
    std::span<const ToolInstance> current,std::span<const std::size_t> oldIndexInCurrentOrder) {
    if(current.size()!=oldIndexInCurrentOrder.size())throw std::runtime_error("Invalid ToolGraph edit mapping");
    const auto matching=[](const ToolInstance& tool,const ParamTarget& target){
        return tool.classId==target.objectClass&&accepts(tool,target.channel);
    };
    auto* tracks=optional(segment,"LIST","trkl");
    if(!tracks)return;
    for(auto& track:tracks->children){
        if(track.id!="RIFF"||track.type!="DMTK")continue;
        const auto* header=optional(track,"trkh");
        if(!header||header->data.size()<16||readGuid(header->data,0)!=paramTrackIdentity)continue;
        auto* params=optional(track,"LIST","prmt");
        if(!params)continue;
        for(auto& object:params->children){
            if(!listOf(object,"prol"))continue;
            auto& data=required(object,"proh").data;
            const auto target=readTarget(data);
            if(target.stage!=stage)continue;
            std::size_t old=SIZE_MAX;
            auto occurrence=target.index;
            for(std::size_t i=0;i<previous.size();++i)
                if(matching(previous[i],target)&&occurrence--==0){old=i;break;}
            if(old==SIZE_MAX)continue;
            const auto newIndex=std::find(oldIndexInCurrentOrder.begin(),oldIndexInCurrentOrder.end(),old);
            if(newIndex==oldIndexInCurrentOrder.end()||!matching(current[newIndex-oldIndexInCurrentOrder.begin()],target))
                throw std::runtime_error("A Parameter Control lane targets this Tool on its current PChannel.");
            const auto end=current.begin()+(newIndex-oldIndexInCurrentOrder.begin());
            put32(data,48,static_cast<std::uint32_t>(std::count_if(current.begin(),end,[&](const auto& tool){
                return matching(tool,target);
            })));
        }
    }
}
ParamPlayback parameterPlayback(const Chunk& segment,const SegmentView& view,const Chunk* defaultAudioPath) {
    ParamPlayback result;
    struct Stage {
        std::vector<ToolInstance> tools;
        std::vector<std::size_t> playable;
    };
    const auto load=[&](const Chunk& owner) {
        Stage stage;
        try {
            if(const auto* graph=embeddedToolGraph(owner))stage.tools=inspectToolGraph(*graph);
        }catch(const std::runtime_error& e){result.notices.push_back(e.what());}
        stage.playable.resize(stage.tools.size(),SIZE_MAX);
        for(std::size_t i=0;i<stage.tools.size();++i){
            const auto& tool=stage.tools[i];
            if(tool.classId!=velocityToolClass){
                result.notices.emplace_back("Unsupported ToolGraph tool is retained and bypassed");
                continue;
            }
            if(!tool.enabled)continue;
            try {
                const auto gain=velocityToolGain(tool);
                stage.playable[i]=result.tools.size();
                result.tools.push_back({tool.channels,gain,{}});
            }catch(const std::runtime_error& e){result.notices.push_back(e.what());}
        }
        return stage;
    };
    const auto segmentGraph=load(segment);
    Stage pathGraph;
    try{
        const auto* path=enabledEmbeddedAudioPath(segment);
        if(!path)path=defaultAudioPath;
        if(path)pathGraph=load(*path);
    }catch(const std::runtime_error& e){result.notices.push_back(e.what());}
    std::vector<const TrackInfo*> tracks;
    for(const auto& track:view.tracks)if(track.classId==paramTrackClass&&track.groups)tracks.push_back(&track);
    std::sort(tracks.begin(),tracks.end(),[](const auto* a,const auto* b){return std::pair(a->position,a->index)>std::pair(b->position,b->index);});
    for(const auto* info:tracks){
        const auto found=std::lower_bound(view.parameters.begin(),view.parameters.end(),info->index,[](const auto& p,auto i){return p.index<i;});
        if(found==view.parameters.end()||found->index!=info->index)continue;
        if(!found->issue.empty()){result.notices.push_back(found->issue);continue;}
        std::uint32_t flags;
        try{
            flags=trackFlags(segment,info->index);
            if(!(flags&trackPlayEnabled))continue;
        }catch(const std::runtime_error& e){result.notices.push_back(e.what());continue;}
        for(const auto& object:found->objects)for(const auto& parameter:object.parameters){
            if(parameter.curves.empty())continue;
            if(instrumentParameter(object.target,parameter)){
                music::InstrumentParameterLane lane{{object.target.objectClass,parameter.index,object.target.channel,parameter.name},{}};
                for(const auto& curve:parameter.curves){
                    if(velocityCurve(curve)&&!curve.flags)lane.curves.push_back(curve);
                    else result.notices.emplace_back("Unsupported instrument automation curve is retained");
                }
                if(!lane.curves.empty())result.instruments.push_back(std::move(lane));
                continue;
            }
            if(echoParameter(object.target,parameter)){
                EchoAutomation automation{object.target,{parameter.index,parameter.flags,{}},bool(flags&trackClockTime)};
                for(const auto& curve:parameter.curves){
                    if(!editableEchoCurve(curve)||curve.from<0||curve.from>echoParameterMaximum||
                        curve.to<0||curve.to>echoParameterMaximum){
                        result.notices.emplace_back("Unsupported Echo curve is retained");
                        continue;
                    }
                    automation.lane.curves.push_back(curve);
                }
                if(!automation.lane.curves.empty())result.echo.push_back(std::move(automation));
                continue;
            }
            if(!velocityParameter(object.target,parameter)){result.notices.push_back("Unsupported Parameter Control target is retained");continue;}
            const auto& stage=object.target.stage==paramSegmentTool?segmentGraph:pathGraph;
            auto index=object.target.index;
            std::size_t tool=SIZE_MAX;
            for(std::size_t i=0;i<stage.tools.size();++i){
                if(stage.tools[i].classId!=object.target.objectClass||!accepts(stage.tools[i],object.target.channel))continue;
                if(index--==0){tool=stage.playable[i];break;}
            }
            if(tool==SIZE_MAX){result.notices.push_back("Velocity Tool target is unavailable in its ToolGraph stage");continue;}
            for(const auto& curve:parameter.curves){
                if(!velocityCurve(curve)){result.notices.push_back("Unsupported Velocity Tool curve is retained");continue;}
                result.tools[tool].envelopes.push_back({info->groups,curve});
            }
        }
    }
    std::sort(result.notices.begin(),result.notices.end());
    result.notices.erase(std::unique(result.notices.begin(),result.notices.end()),result.notices.end());
    return result;
}
}
