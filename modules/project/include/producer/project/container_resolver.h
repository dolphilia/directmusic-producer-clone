#pragma once

#include <producer/formats/container.h>
#include <producer/project/document.h>
#include <deque>

namespace producer::project {
bool containerObjectMatchesDocument(const formats::directmusic::ContainedObject&,const Document&);
bool containsContainerDocument(const formats::Chunk&,const Document& source,bool referenceAtRuntime,bool scriptContent);
std::size_t addContainerDesignLink(formats::Chunk&,const Document& owner,const Document& source,bool referenceAtRuntime);
formats::Chunk runtimeContainer(const DocumentSnapshot&,std::span<const DocumentSnapshot> catalog,
                                const std::filesystem::path& destination);
formats::Chunk runtimeSegment(const DocumentSnapshot&,std::span<const DocumentSnapshot> catalog,
                              const std::filesystem::path& destination);
formats::Chunk runtimeScript(const DocumentSnapshot&,std::span<const DocumentSnapshot> catalog,
                             const std::filesystem::path& destination);

// Resolves against one project revision. Snapshots keep the original file as
// the base for relative references, including for nested embedded objects.
class ContainerResolver {
public:
    explicit ContainerResolver(std::span<const DocumentSnapshot> catalog):catalog_(catalog){}
    const DocumentSnapshot& entry(const DocumentSnapshot& owner,std::size_t index);
    const DocumentSnapshot& alias(const DocumentSnapshot& owner,std::string_view name);
    const DocumentSnapshot* dependency(const DocumentSnapshot& owner,formats::directmusic::Kind,
        const formats::directmusic::ObjectDescriptor&,const std::filesystem::path& referenceBase);
    const std::vector<std::filesystem::path>& externalFiles() const noexcept {return files_;}
private:
    const DocumentSnapshot& resolve(const DocumentSnapshot&,const formats::directmusic::ContainedObject&);
    std::span<const DocumentSnapshot> catalog_;
    std::deque<DocumentSnapshot> owned_;
    std::vector<std::filesystem::path> files_;
};
}
