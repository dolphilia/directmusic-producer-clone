#include <producer/project/references.h>
#include <producer/project/document.h>
#include <producer/formats/container.h>

#include <algorithm>
#include <cctype>
#include <stdexcept>

namespace producer::project {
namespace dm=formats::directmusic;
namespace {
bool windowsAbsolute(const std::string& path) {
    return (path.size()>=2&&std::isalpha(static_cast<unsigned char>(path[0]))&&path[1]==':')||path.starts_with("//");
}
}
Resolution resolveReference(const std::filesystem::path& projectFile,const std::string& stored,const PathMappings& mappings) {
    if(stored.empty()||stored.find('\0')!=std::string::npos)return {{},"Empty or invalid reference"};
    std::filesystem::path candidate;
    if(const auto found=mappings.find(stored);found!=mappings.end())candidate=found->second;
    else {
        auto native=stored;std::replace(native.begin(),native.end(),'\\','/');
        if(windowsAbsolute(native))
            return {{},"Windows absolute reference requires an explicit location mapping"};
        candidate=std::filesystem::path(native);
        if(candidate.is_relative())candidate=std::filesystem::absolute(projectFile).parent_path()/candidate;
    }
    std::error_code error;
    if(!std::filesystem::is_regular_file(candidate,error))return {{},error?error.message():"Referenced file is missing"};
    auto resolved=std::filesystem::weakly_canonical(candidate,error);
    if(error)return {{},error.message()};
    return {std::move(resolved),{}};
}
std::string rebaseRelativeReference(const std::filesystem::path& oldDirectory,
    const std::filesystem::path& newDirectory,const std::string& stored) {
    auto native=stored;
    std::replace(native.begin(),native.end(),'\\','/');
    const std::filesystem::path path(native);
    if(native.empty()||native.find('\0')!=std::string::npos||path.is_absolute()||windowsAbsolute(native))return stored;
    const auto target=std::filesystem::weakly_canonical(oldDirectory/path);
    auto relative=target.lexically_relative(newDirectory).generic_string();
    if(relative.empty())throw std::runtime_error("Cannot rebase relative reference: "+stored);
    std::replace(relative.begin(),relative.end(),'/','\\');
    return relative;
}
int projectSegmentMatch(const std::optional<std::filesystem::path>& referencedPath,
    const dm::SegmentTriggerReference& reference,const DocumentSnapshot& candidate) {
    if(candidate.kind()!=dm::Kind::segment||candidate.isEmbedded()||!candidate.projectFileId())return 0;
    const bool matchingGuid=reference.identity&&(dm::objectIdentity(candidate.root())==reference.identity||
        candidate.duplicateSegmentGuid()==reference.identity);
    if(candidate.projectFileId()==reference.projectFileId()&&(!reference.identity||matchingGuid))return 4;
    std::error_code error;
    const bool matchingPath=referencedPath&&(referencedPath==candidate.path()||
        std::filesystem::equivalent(*referencedPath,candidate.path(),error));
    if(reference.name.empty()||dm::documentName(candidate.root())!=reference.name)
        return matchingGuid&&matchingPath?-1:0;
    if(matchingPath)return 3;
    return matchingGuid?2:1;
}
bool matchesProjectSegmentBinding(const dm::SegmentTriggerReference& reference,const DocumentSnapshot& candidate) {
    return candidate.kind()==dm::Kind::segment&&!candidate.isEmbedded()&&candidate.projectFileId()&&
        candidate.projectFileId()==reference.projectFileId()&&(!reference.identity||
        dm::objectIdentity(candidate.root())==reference.identity||candidate.duplicateSegmentGuid()==reference.identity);
}
}
