#pragma once

#include <producer/formats/directmusic.h>
#include <producer/project/document_history.h>
#include <functional>
#include <memory>
#include <set>
#include <span>
#include <string_view>

namespace producer::formats::directmusic { struct WavePartVisibility; }
namespace producer::project {
// Capture on the document's owning thread. The resulting value keeps one
// immutable RIFF revision and its reference base, without retaining history.
class DocumentSnapshot {
public:
    const formats::Chunk& root() const noexcept { return *root_; }
    const std::filesystem::path& path() const noexcept { return path_; }
    const std::optional<formats::Guid>& projectFileId() const noexcept {return projectFileId_;}
    const std::optional<formats::Guid>& duplicateSegmentGuid() const noexcept {return duplicateSegmentGuid_;}
    bool segmentLinkSuspended(const formats::Guid& id) const {return suspendedSegmentLinks_.contains(id);}
    bool isEmbedded() const noexcept { return embedded_; }
    formats::directmusic::Kind kind() const { return formats::directmusic::kind(*root_); }
    DocumentSnapshot withRoot(formats::Chunk root) const {
        return {std::make_shared<const formats::Chunk>(std::move(root)),path_,embedded_,projectFileId_,duplicateSegmentGuid_,suspendedSegmentLinks_};
    }

private:
    friend class Document;
    friend class ContainerResolver;
    DocumentSnapshot(std::shared_ptr<const formats::Chunk> root, std::filesystem::path path,bool embedded=false,
        std::optional<formats::Guid> projectFileId={},std::optional<formats::Guid> duplicateSegmentGuid={},
        std::set<formats::Guid> suspendedSegmentLinks={})
        : root_(std::move(root)), path_(std::move(path)), embedded_(embedded), projectFileId_(projectFileId),
          duplicateSegmentGuid_(duplicateSegmentGuid), suspendedSegmentLinks_(std::move(suspendedSegmentLinks)) {}
    std::shared_ptr<const formats::Chunk> root_;
    std::filesystem::path path_;
    bool embedded_;
    std::optional<formats::Guid> projectFileId_;
    std::optional<formats::Guid> duplicateSegmentGuid_;
    std::set<formats::Guid> suspendedSegmentLinks_;
};

// The retained RIFF tree is the editable truth. Views never own another copy
// that can be changed independently of this command/history boundary.
class Document {
public:
    enum class HistoryOnSave { retain, reset };
    // Publish the bytes or throw before the document records the save.
    using FilePublisher = void (*)(const std::filesystem::path&, formats::ByteView);
    explicit Document(formats::Chunk root, bool newlyCreated = false);
    static Document load(const std::filesystem::path&);
    void save(const std::filesystem::path&, FilePublisher = formats::writeFileAtomic);
    // An edit can extend the same command at the supplied document revision.
    bool apply(const std::string& label, const std::function<void(formats::Chunk&)>&,
        HistoryOnSave = HistoryOnSave::retain, std::optional<std::uint64_t> previousRevision = {});
    bool setWavePartVisibility(std::span<const formats::directmusic::WavePartVisibility>);
    bool setPatternDisplayExpanded(std::size_t track,std::size_t partRef,std::size_t display,bool expanded);
    bool setParamObjectExpanded(std::size_t track,std::size_t object,bool expanded);
    bool setPatternControllerLanesExpanded(std::size_t track,std::size_t partRef,std::size_t display,bool expanded);
    bool setSequenceControllerLanesExpanded(std::size_t track,std::uint32_t channel,bool expanded);
    void normalizeScriptTrackGroupsForEditing();
    bool cloneWaveLoop(const std::function<void(const formats::Chunk&)>& validateEdit={});
    bool undo();
    bool redo();
    bool revertToSaved();
    bool renameSegment(const std::string&);
    bool dirty() const noexcept { return dirty_; }
    bool canUndo() const noexcept;
    bool canRedo() const noexcept;
    const formats::Chunk& root() const noexcept { return *root_; }
    DocumentSnapshot snapshot() const { return {root_, path_, false, projectFileId_,duplicateSegmentGuid_,suspendedSegmentLinks_}; }
    formats::Bytes bytes() const { return current_; }
    const std::filesystem::path& path() const noexcept { return path_; }
    const std::optional<formats::Guid>& projectFileId() const noexcept {return projectFileId_;}
    std::string name() const;
    formats::directmusic::Kind kind() const { return formats::directmusic::kind(*root_); }
    const formats::directmusic::SegmentView& segment() const;
    std::uint64_t revision() const noexcept {return revision_;}
    std::uint64_t playbackRevision() const noexcept {return playbackRevision_;}
    // Borrowed until the document's history is changed.
    std::string_view undoLabel() const noexcept;
    std::string_view redoLabel() const noexcept;
    std::uint64_t saveSerial() const noexcept { return saveSerial_; }
    using ReferenceFileTransform=std::function<std::string(const formats::Chunk&,const std::string&)>;
    static bool rewriteReferenceFiles(formats::Chunk&,const ReferenceFileTransform&);
private:
    friend class Session;
    struct History {
        ProducerDocumentHistory storage{};
        History() = default;
        History(const History&);
        History(History&&) noexcept;
        History& operator=(History) noexcept;
        ~History();
        bool rewrite(const std::function<std::optional<formats::Bytes>(formats::ByteView)>&);
    };
    std::shared_ptr<const formats::Chunk> root_;
    formats::Bytes current_, saved_;
    std::optional<formats::Bytes> savedAsCopy_;
    bool dirty_ = false;
    std::uint64_t saveSerial_ = 0;
    std::uint64_t revision_ = 0, playbackRevision_ = 0;
    std::size_t waveCloneFrames_ = 0;
    mutable std::optional<formats::directmusic::SegmentView> segmentCache_;
    std::filesystem::path path_;
    std::optional<formats::Guid> projectFileId_;
    std::optional<formats::Guid> duplicateSegmentGuid_;
    std::set<formats::Guid> suspendedSegmentLinks_;
    History history_;
    static void validate(const formats::Chunk&);
    static bool rewriteReferenceFiles(formats::Bytes&,const ReferenceFileTransform&);
    bool rewriteReferenceFiles(const ReferenceFileTransform&);
    bool rewriteCurrentAndHistory(const std::function<bool(formats::Chunk&)>&);
    bool applyEdit(const std::string&,const std::function<void(formats::Chunk&)>&,HistoryOnSave,bool affectsPlayback,
        std::optional<std::uint64_t> previousRevision = {});
    void adopt(std::shared_ptr<const formats::Chunk>,formats::Bytes,bool affectsPlayback=true) noexcept;
    void updateDirty() noexcept;
    bool restoreHistory(bool redo);
    void recordSave(std::filesystem::path,formats::Bytes) noexcept;
    std::optional<Document> normalizedForSave() const;
};
}
