#include <producer/project/references.h>
#include <producer/project/document.h>
#include <producer/project/reference_path.h>
#include <producer/formats/container.h>

#include <stdexcept>

namespace producer::project {
namespace dm=formats::directmusic;
namespace fs=std::filesystem;
Resolution resolveReference(const std::filesystem::path& projectFile,const std::string& stored,const PathMappings& mappings) {
    auto native=stored;
    const auto kind=producer_reference_path_normalize(native.data(),native.size());
    if(kind==PRODUCER_REFERENCE_PATH_INVALID)return {{},"Empty or invalid reference"};
    std::filesystem::path candidate;
    if(const auto found=mappings.find(stored);found!=mappings.end())candidate=found->second;
    else {
        if(kind==PRODUCER_REFERENCE_PATH_WINDOWS_ABSOLUTE)
            return {{},"Windows absolute reference requires an explicit location mapping"};
        candidate=std::filesystem::path(native);
        if(kind==PRODUCER_REFERENCE_PATH_RELATIVE)candidate=std::filesystem::absolute(projectFile).parent_path()/candidate;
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
    if(producer_reference_path_normalize(native.data(),native.size())!=PRODUCER_REFERENCE_PATH_RELATIVE)return stored;
    const auto target=std::filesystem::weakly_canonical(oldDirectory/std::filesystem::path(native)).generic_string();
    const auto base=newDirectory.generic_string();
    const auto size=producer_reference_path_relative(target.c_str(),base.c_str(),nullptr,0);
    if(!size)throw std::runtime_error("Cannot rebase relative reference: "+stored);
    std::string relative(size,'\0');
    producer_reference_path_relative(target.c_str(),base.c_str(),relative.data(),relative.size());
    relative.pop_back();
    return relative;
}
fs::path resolveHalionProgramPath(const fs::path& projectFile,const fs::path& stored) {
    if(stored.empty()||(!stored.is_absolute()&&!projectFile.is_absolute()))return {};
    return stored.is_absolute()?stored:projectFile.parent_path()/stored;
}
std::string storeHalionProgramPath(const fs::path& projectFile,const fs::path& selected) {
    if(!selected.is_absolute())throw std::runtime_error("Choose a HALion Program file with an absolute path");
    if(projectFile.is_absolute()){
        const auto relative=selected.lexically_relative(projectFile.parent_path());
        if(!relative.empty()&&relative!="."&&*relative.begin()!="..")return relative.generic_string();
    }
    return selected.string();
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
