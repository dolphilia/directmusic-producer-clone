#pragma once

#include <producer/formats/directmusic.h>
#include <producer/formats/object_reference.h>

namespace producer::formats::directmusic {
inline constexpr std::uint32_t containerNoLoads = 2, containedKeep = 1;
inline constexpr DocumentVersion initialContainerVersion{1,0,0,0};

struct ContainedObject {
    Kind type;
    Guid classId;
    std::string alias;
    std::uint32_t flags;
    bool referenceAtRuntime;
    std::optional<ObjectDescriptor> reference;
    const Chunk* payload; // Borrows the inspected Container.
};
struct ContainerView {
    std::uint32_t flags;
    std::vector<ContainedObject> objects;
};

Guid objectClass(Kind);
std::optional<Guid> objectIdentity(const Chunk&);
bool sameContainerAlias(std::string_view, std::string_view) noexcept;
ContainerView inspectContainer(const Chunk&);
Chunk newContainer(const std::string& name);
void setContainerNoLoads(Chunk&, bool);
std::size_t appendContainedLink(Chunk&, const Chunk& source, const std::string& filename, const std::string& alias,
                                bool referenceAtRuntime=true);
std::size_t appendContainedCopy(Chunk&, const Chunk& source, const std::string& alias);
void setContainedProperties(Chunk&, std::size_t, const std::string& alias, bool keep, bool referenceAtRuntime);
std::size_t moveContainedObject(Chunk&, std::size_t, bool referenceAtRuntime);
void embedContainedCopy(Chunk&, std::size_t, const Chunk& source);
void removeContainedObject(Chunk&, std::size_t);
void setRuntimeContainedObject(Chunk&,std::size_t,const Chunk& source,const std::optional<std::string>& filename);
const Chunk* embeddedContainer(const Chunk& owner);
void setEmbeddedContainer(Chunk& owner, const Chunk& source);
}
