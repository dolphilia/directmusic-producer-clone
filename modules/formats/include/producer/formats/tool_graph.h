#pragma once

#include <producer/formats/directmusic.h>
#include <optional>

namespace producer::formats::directmusic {
struct ToolInstance {
    Guid classId;
    std::int32_t index;
    std::vector<std::uint32_t> channels;
    const Chunk* payload=nullptr; // borrows the inspected graph
    bool enabled=true;
    std::string name;
};
inline constexpr DocumentVersion initialToolGraphVersion{1,0,0,0};
using ToolPChannelGroups=std::vector<std::vector<std::uint32_t>>;
std::vector<ToolInstance> inspectToolGraph(const Chunk&);
ToolPChannelGroups toolPChannelGroups(const Chunk&,std::span<const ToolInstance>);
void setToolPChannelGroups(Chunk&,const ToolPChannelGroups&);
Chunk newToolGraph(const std::string& name={});
void setToolGraphGuid(Chunk&,const Guid&);
Chunk runtimeToolGraph(const Chunk&);
std::size_t appendTool(Chunk&,const Guid&,const std::vector<std::uint32_t>&,std::optional<Chunk> payload={});
void moveTool(Chunk&,std::size_t from,std::size_t to);
void removeTool(Chunk&,std::size_t);
void setToolChannels(Chunk&,std::size_t,const std::vector<std::uint32_t>&,bool enabled=true);
void setToolName(Chunk&,std::size_t,const std::string&);
float velocityToolGain(const ToolInstance&);
std::size_t appendVelocityTool(Chunk&,const std::vector<std::uint32_t>& = {});
void setVelocityToolGain(Chunk&,std::size_t,float);
const Chunk* embeddedToolGraph(const Chunk&);
void setEmbeddedToolGraph(Chunk& owner,const Chunk& source);
}
