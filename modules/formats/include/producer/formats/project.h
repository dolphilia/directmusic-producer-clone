#pragma once

#include <producer/formats/directmusic.h>
#include <optional>

namespace producer::formats::directmusic {
struct ProjectReference {
    std::size_t child = 0;
    std::string filename, runtimeName, displayName;
    std::optional<Guid> fileId, objectId;
    std::optional<std::uint32_t> size;
};
struct ProjectView {
    std::string author, runtimeDirectory;
    std::optional<Guid> identity;
    std::vector<ProjectReference> references;
};
ProjectView inspectProject(const Chunk&);
std::optional<std::string> findProjectPChannelName(const Chunk&,std::uint32_t channel);
std::string projectPChannelName(const Chunk&,std::uint32_t channel);
void setProjectPChannelName(Chunk&,std::uint32_t channel,const std::string& name);
Chunk newProject(const std::string& author = "Producer");

struct BookmarkTarget {
    Guid document;
    std::string name;
    std::optional<std::string> motif;
    bool operator==(const BookmarkTarget&) const=default;
};
struct BookmarkSecondary {
    // These values are stored in Playback Bookmarks.
    enum class Boundary : std::uint8_t { saved, immediate, grid, beat, barline, end, alignBeat, alignBarline, alignEnd, queue };
    enum class Entry : std::uint8_t { boundary, tick, grid, beat, measure };
    enum class CutOff : std::uint8_t { regenerate, primary, keep };
    unsigned row=0;
    std::optional<BookmarkTarget> target;
    Boundary boundary=Boundary::immediate;
    Entry entry=Entry::boundary;
    bool marker=false;
    bool prepare=false;
    bool controlling=false;
    CutOff cutOff=CutOff::regenerate;
    bool operator==(const BookmarkSecondary&) const=default;
};
struct PlaybackBookmark {
    static constexpr unsigned maximumRows=99;
    std::string name;
    std::optional<BookmarkTarget> primary;
    unsigned rowCount=4;
    std::vector<BookmarkSecondary> secondary;
    bool operator==(const PlaybackBookmark&) const=default;
};
std::vector<PlaybackBookmark> inspectPlaybackBookmarks(const Chunk&);
void setPlaybackBookmarks(Chunk&,const std::vector<PlaybackBookmark>&);

// filh uses a Windows FILETIME value (100 ns since 1601), independent of host ABI.
std::size_t setProjectReference(Chunk&, std::optional<std::size_t> existingChild,
    const std::string& filename, const Chunk& document, std::uint32_t size, std::uint64_t fileTime);
void setProjectRuntimeName(Chunk&, std::size_t referenceChild, const std::string& name);
std::string authoringExtension(Kind);
std::string runtimeExtension(Kind);
}
