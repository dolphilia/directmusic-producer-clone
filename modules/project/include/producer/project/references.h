#pragma once

#include <filesystem>
#include <map>
#include <optional>
#include <string>

namespace producer::formats::directmusic { struct SegmentTriggerReference; }
namespace producer::project {
class DocumentSnapshot;
struct Resolution { std::optional<std::filesystem::path> path; std::string problem; };
using PathMappings = std::map<std::string,std::filesystem::path>;
// Resolve a view of the stored reference; never rewrite the source RIFF.
Resolution resolveReference(const std::filesystem::path& projectFile,const std::string& stored,
    const PathMappings& explicitMappings = {});
std::string rebaseRelativeReference(const std::filesystem::path& oldDirectory,
    const std::filesystem::path& newDirectory,const std::string& stored);
// HALion files use native paths. The Project supplies the base for every
// authored Band, even when the Band is in a separate child directory.
std::filesystem::path resolveHalionProgramPath(const std::filesystem::path& projectFile,
    const std::filesystem::path& stored);
std::string storeHalionProgramPath(const std::filesystem::path& projectFile,
    const std::filesystem::path& selected);
// A positive result ranks a match. A negative result marks a file whose path
// and GUID agree but whose logical name and Project binding do not.
int projectSegmentMatch(const std::optional<std::filesystem::path>& referencedPath,
    const formats::directmusic::SegmentTriggerReference&,const DocumentSnapshot&);
bool matchesProjectSegmentBinding(const formats::directmusic::SegmentTriggerReference&,const DocumentSnapshot&);
}
