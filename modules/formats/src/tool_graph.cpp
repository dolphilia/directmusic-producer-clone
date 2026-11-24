#include <producer/formats/tool_graph.h>
#include <producer/formats/directmusic.h>

#include <algorithm>
#include <bit>
#include <cmath>
#include <set>
#include <stdexcept>

namespace producer::formats::directmusic {
namespace {
template<class C> auto* one(C& parent,const char* tag,const char* form="") {
    auto* result=parent.find(tag,form);
    if(result&&std::count_if(parent.children.begin(),parent.children.end(),[&](const auto& c){return c.id==tag&&(!*form||c.type==form);})>1)
        throw std::runtime_error("Ambiguous ToolGraph field");
    return result;
}
bool isTool(const Chunk& chunk) {return chunk.id=="RIFF"&&chunk.type=="DMTL";}
// Mac design state lives outside the SDK tool payload.
bool usesDesignFormAsPayload(const Chunk& entry) {
    const auto& data=entry.find("tolh")->data;
    const std::string_view id(reinterpret_cast<const char*>(data.data()+24),4);
    const std::string_view form(reinterpret_cast<const char*>(data.data()+28),4);
    return (id=="LIST"||id==std::string_view("\0\0\0\0",4))&&form=="mted";
}
Chunk& toolDesign(Chunk& entry) {
    if(usesDesignFormAsPayload(entry))throw std::runtime_error("This Tool uses the design form for its native payload");
    if(auto* design=one(entry,"LIST","mted"))return *design;
    entry.children.push_back(container("LIST","mted"));
    return entry.children.back();
}
std::vector<Chunk*> toolSlots(Chunk& graph) {
    (void)inspectToolGraph(graph);
    std::vector<Chunk*> result;
    for(auto& entry:graph.find("LIST","toll")->children)if(isTool(entry))result.push_back(&entry);
    return result;
}
void normalize(const std::vector<Chunk*>& tools) {
    for(std::size_t i=0;i<tools.size();++i)put32(tools[i]->find("tolh")->data,16,static_cast<std::uint32_t>(i));
}
Chunk gainPayload(float gain) {
    if(!std::isfinite(gain)||gain<0||gain>1)throw std::runtime_error("Velocity gain must be between 0 and 1");
    Bytes data(8);
    put32(data,0,1);
    put32(data,4,std::bit_cast<std::uint32_t>(gain));
    return leaf("data",std::move(data));
}
}
std::vector<ToolInstance> inspectToolGraph(const Chunk& graph) {
    if(kind(graph)!=Kind::toolGraph)throw std::runtime_error("Expected DMTG ToolGraph");
    const auto* list=one(graph,"LIST","toll");
    if(!list)throw std::runtime_error("Missing ToolGraph tool list");
    std::vector<ToolInstance> result;
    for(const auto& entry:list->children)if(isTool(entry)){
        const auto* header=one(entry,"tolh");
        if(!header||header->data.size()<32)throw std::runtime_error("Missing or truncated Tool header");
        const auto& data=header->data;
        const auto count=read32(data,20);
        if(count>(data.size()-32)/4)throw std::runtime_error("Truncated Tool PChannel list");
        ToolInstance tool{readGuid(data,0),readSigned32(data,16),{},nullptr,true,{}};
        tool.channels.reserve(count);
        for(std::size_t i=0;i<count;++i)tool.channels.push_back(read32(data,32+i*4));
        const std::string tag(data.begin()+24,data.begin()+28),type(data.begin()+28,data.begin()+32),zero(4,'\0');
        if(tag==zero&&type==zero)throw std::runtime_error("Missing Tool data identifier");
        for(const auto& child:entry.children){
            if(&child==header)continue;
            const auto match=tag==zero?(child.container()&&child.type==type):(child.id==tag&&(!child.container()||child.type==type));
            if(!match)continue;
            if(tool.payload)throw std::runtime_error("Ambiguous Tool payload");
            tool.payload=&child;
        }
        if(const auto* design=one(entry,"LIST","mted");design&&design!=tool.payload){
            tool.enabled=!one(*design,"off ");
            if(const auto* name=one(*design,"UNAM"))tool.name=decodeUtf16le(name->data);
        }
        result.push_back(std::move(tool));
    }
    return result;
}
ToolPChannelGroups toolPChannelGroups(const Chunk& graph,std::span<const ToolInstance> tools) {
    ToolPChannelGroups groups;
    std::set<std::uint32_t> used;
    if(const auto* saved=one(graph,"LIST","mpcg"))for(const auto& child:saved->children)if(child.id=="pchn"){
        if(child.data.empty()||child.data.size()%4)throw std::runtime_error("Invalid ToolGraph PChannel group");
        auto& group=groups.emplace_back();
        for(std::size_t i=0;i<child.data.size();i+=4){
            const auto channel=read32(child.data,i);
            if(!used.insert(channel).second)throw std::runtime_error("ToolGraph PChannel groups overlap");
            group.push_back(channel);
        }
        std::ranges::sort(group);
    }
    // Old graphs can carry per-Tool channels without editor group definitions.
    std::set<std::uint32_t> ungrouped;
    for(const auto& tool:tools)for(auto channel:tool.channels)
        if(!used.contains(channel))ungrouped.insert(channel);
    for(auto channel:ungrouped)groups.push_back({channel});
    return groups;
}
void setToolPChannelGroups(Chunk& graph,const ToolPChannelGroups& groups) {
    std::vector<Chunk> rows;
    std::set<std::uint32_t> used;
    for(const auto& group:groups){
        if(group.empty())throw std::runtime_error("Choose at least one PChannel for the group");
        Bytes data;
        for(auto channel:group){
            if(!used.insert(channel).second)throw std::runtime_error("PChannel already belongs to another group");
            const auto at=data.size();
            data.resize(at+4);
            put32(data,at,channel);
        }
        rows.push_back(leaf("pchn",std::move(data)));
    }
    if(auto* saved=one(graph,"LIST","mpcg")){
        std::size_t index=0;
        std::vector<Chunk> updated;
        for(auto& chunk:saved->children){
            if(chunk.id!="pchn")updated.push_back(std::move(chunk));
            else if(index<rows.size())updated.push_back(std::move(rows[index++]));
        }
        updated.insert(updated.end(),std::make_move_iterator(rows.begin()+index),std::make_move_iterator(rows.end()));
        saved->children=std::move(updated);
    }else if(!rows.empty())graph.children.push_back(container("LIST","mpcg",std::move(rows)));
}
Chunk newToolGraph(const std::string& name) {
    const auto id=newGuid();
    auto graph=container("RIFF","DMTG",{leaf("guid",Bytes(id.begin(),id.end())),container("LIST","toll")});
    if(!name.empty())setDocumentName(graph,name);
    return graph;
}
void setToolGraphGuid(Chunk& graph,const Guid& id) {
    if(kind(graph)!=Kind::toolGraph||id==Guid{})throw std::runtime_error("Expected a nonzero ToolGraph GUID");
    if(auto* field=one(graph,"guid")){
        if(field->data.size()!=id.size())throw std::runtime_error("Invalid ToolGraph GUID");
        putGuid(field->data,0,id);
    }else graph.children.push_back(leaf("guid",Bytes(id.begin(),id.end())));
}
Chunk runtimeToolGraph(const Chunk& graph) {
    (void)inspectToolGraph(graph);
    auto result=graph;
    auto& entries=result.find("LIST","toll")->children;
    std::erase_if(entries,[](const auto& entry){
        if(!isTool(entry)||usesDesignFormAsPayload(entry))return false;
        const auto* design=entry.find("LIST","mted");
        return design&&design->find("off ");
    });
    for(auto& entry:entries)if(isTool(entry)&&!usesDesignFormAsPayload(entry))
        std::erase_if(entry.children,[](const auto& child){return child.id=="LIST"&&child.type=="mted";});
    normalize(toolSlots(result));
    std::erase_if(result.children,[](const auto& child){
        return child.id=="tglu"||(child.id=="LIST"&&(child.type=="tglu"||child.type=="mpcg"));
    });
    if(!documentVersion(result))setDocumentVersion(result,initialToolGraphVersion);
    return result;
}
std::size_t appendTool(Chunk& graph,const Guid& cls,const std::vector<std::uint32_t>& channels,std::optional<Chunk> payload) {
    const auto index=inspectToolGraph(graph).size();
    if(cls==Guid{}||channels.size()>(maxRiffBytes-32)/4||index>INT32_MAX)throw std::runtime_error("Invalid Tool or PChannel count");
    if(payload&&(payload->id.size()!=4||payload->id=="tolh"||(payload->container()&&payload->type.size()!=4)))
        throw std::runtime_error("Invalid Tool data identifier");
    Bytes data(32+channels.size()*4);
    putGuid(data,0,cls);put32(data,16,static_cast<std::uint32_t>(index));put32(data,20,static_cast<std::uint32_t>(channels.size()));
    const auto tag=payload?payload->id:std::string("data");
    std::copy(tag.begin(),tag.end(),data.begin()+24);
    if(payload&&payload->container())std::copy(payload->type.begin(),payload->type.end(),data.begin()+28);
    for(std::size_t i=0;i<channels.size();++i)put32(data,32+i*4,channels[i]);
    auto entry=container("RIFF","DMTL",{leaf("tolh",std::move(data))});
    if(payload)entry.children.push_back(std::move(*payload));
    graph.find("LIST","toll")->children.push_back(std::move(entry));
    return index;
}
void moveTool(Chunk& graph,std::size_t from,std::size_t to) {
    const auto tools=toolSlots(graph);
    if(from>=tools.size()||to>=tools.size())throw std::runtime_error("Select an existing Tool");
    if(from==to)return;
    for(auto i=from;i!=to;){
        const auto next=i<to?i+1:i-1;
        std::swap(*tools[i],*tools[next]);
        i=next;
    }
    normalize(tools);
}
void removeTool(Chunk& graph,std::size_t index) {
    auto tools=toolSlots(graph);
    if(index>=tools.size())throw std::runtime_error("Select an existing Tool");
    auto& entries=graph.find("LIST","toll")->children;
    for(std::size_t i=index+1;i<tools.size();++i)put32(tools[i]->find("tolh")->data,16,static_cast<std::uint32_t>(i-1));
    entries.erase(entries.begin()+(tools[index]-entries.data()));
}
void setToolChannels(Chunk& graph,std::size_t index,const std::vector<std::uint32_t>& channels,bool enabled) {
    auto tools=toolSlots(graph);
    if(index>=tools.size())throw std::runtime_error("Select an existing Tool");
    auto& entry=*tools[index];
    const bool nativeDesignForm=usesDesignFormAsPayload(entry);
    if(!enabled&&nativeDesignForm)throw std::runtime_error("This Tool uses the design form for its native payload");
    auto& header=entry.find("tolh")->data;
    const auto end=32+4*std::size_t(read32(header,20));
    if(channels.size()>(maxRiffBytes-32-(header.size()-end))/4)throw std::runtime_error("Tool PChannel capacity exceeded");
    Bytes data(header.begin(),header.begin()+32);
    data.resize(32+channels.size()*4);
    put32(data,20,static_cast<std::uint32_t>(channels.size()));
    for(std::size_t i=0;i<channels.size();++i)put32(data,32+i*4,channels[i]);
    data.insert(data.end(),header.begin()+end,header.end());
    header=std::move(data);
    if(enabled){
        if(auto* design=nativeDesignForm?nullptr:one(entry,"LIST","mted"))
            std::erase_if(design->children,[](const auto& chunk){return chunk.id=="off ";});
    }else{
        auto& design=toolDesign(entry);
        if(!design.find("off "))design.children.push_back(leaf("off ",{}));
    }
}
void setToolName(Chunk& graph,std::size_t index,const std::string& name) {
    auto tools=toolSlots(graph);
    if(index>=tools.size()||name.empty())throw std::runtime_error("Enter a Tool name");
    auto& design=toolDesign(*tools[index]);
    if(auto* field=one(design,"UNAM"))field->data=utf16le(name);
    else design.children.push_back(leaf("UNAM",utf16le(name)));
}
float velocityToolGain(const ToolInstance& tool) {
    if(tool.classId!=velocityToolClass)throw std::runtime_error("Unsupported Tool class");
    if(!tool.payload)return 1;
    const auto& data=tool.payload->data;
    if(tool.payload->id!="data"||data.size()!=8||read32(data,0)!=1)throw std::runtime_error("Unsupported Velocity Tool data");
    const auto gain=std::bit_cast<float>(read32(data,4));
    if(!std::isfinite(gain)||gain<0||gain>1)throw std::runtime_error("Invalid Velocity Tool gain");
    return gain;
}
std::size_t appendVelocityTool(Chunk& graph,const std::vector<std::uint32_t>& channels) {
    return appendTool(graph,velocityToolClass,channels,gainPayload(1));
}
void setVelocityToolGain(Chunk& graph,std::size_t index,float gain) {
    const auto tools=inspectToolGraph(graph);
    if(index>=tools.size())throw std::runtime_error("Select an existing Tool");
    const auto& tool=tools[index];
    const auto previous=velocityToolGain(tool);
    if(previous==gain)return;
    auto payload=gainPayload(gain);
    auto& entry=*toolSlots(graph)[index];
    if(tool.payload)entry.children[tool.payload-entry.children.data()].data=std::move(payload.data);
    else {
        auto& header=entry.find("tolh")->data;
        std::copy_n("data",4,header.begin()+24);
        std::fill_n(header.begin()+28,4,0);
        entry.children.push_back(std::move(payload));
    }
}
const Chunk* embeddedToolGraph(const Chunk& owner) {
    return one(owner,"RIFF","DMTG");
}
void setEmbeddedToolGraph(Chunk& owner,const Chunk& source) {
    if(kind(owner)!=Kind::segment&&kind(owner)!=Kind::audioPath)throw std::runtime_error("Expected a Segment or AudioPath");
    (void)inspectToolGraph(source);
    auto copy=source;
    if(auto* current=one(owner,"RIFF","DMTG"))*current=std::move(copy);
    else owner.children.push_back(std::move(copy));
}
}
