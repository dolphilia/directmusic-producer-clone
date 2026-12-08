#pragma once

#include <producer/project/document.h>
#include <producer/project/references.h>
#include <producer/formats/project.h>
#include <map>
#include <memory>
#include <set>
#include <span>

namespace producer::project {
struct ProjectEntry {
    std::shared_ptr<Document> document;
    std::optional<std::size_t> reference;
    std::string storedReference, problem;
    std::uint64_t observedSave = 0;
    bool inPlaceSavePending = false;
    bool waveSavePending = false;
    bool renamePending = false;
    bool segmentCopyPending = false;
    bool segmentOpened = false;
    std::shared_ptr<const formats::Chunk> segmentReplacement{};
    std::vector<formats::directmusic::SegmentTriggerReference> declinedSegmentReferences{};
    std::filesystem::path draftDirectory{};
};
class Session {
public:
    explicit Session(std::string name = "Project1");
    static Session load(const std::filesystem::path&,const PathMappings& = {});
    std::shared_ptr<Document> retryReference(std::size_t child);
    // Recover unavailable Project entries for files resolved by a document editor.
    std::vector<std::shared_ptr<Document>> recoverReferences(std::span<const std::filesystem::path>);
    void add(std::shared_ptr<Document>,const std::filesystem::path& draftDirectory={});
    std::vector<std::shared_ptr<Document>> insertFiles(std::span<const std::filesystem::path> sources,
        const std::filesystem::path& folder={});
    std::shared_ptr<Document> pasteSegment(const DocumentSnapshot&,const std::filesystem::path& folder={});
    std::shared_ptr<Document> pasteDocument(const DocumentSnapshot&,const std::filesystem::path& folder={});
    struct FolderCopy {
        std::filesystem::path directory;
        std::vector<std::shared_ptr<Document>> documents;
    };
    FolderCopy copyProjectFolder(const std::filesystem::path& source,const std::filesystem::path& folder);
    void moveProjectPath(const std::filesystem::path& source,const std::filesystem::path& destination);
    void moveProjectDraft(const Document&,const std::filesystem::path& folder);
    std::vector<std::shared_ptr<Document>> removeProjectPath(const std::filesystem::path&,
        const std::function<void()>& discardFiles);
    std::filesystem::path draftDirectory(const Document&) const;
    std::shared_ptr<Document> importScript(const std::filesystem::path& source,
                                           std::optional<formats::Guid> copiedIdentity = {});
    bool changeSegmentGuid(Document&,const formats::Guid&);
    bool changeDocumentGuid(Document&,const formats::Guid&);
    bool undo(Document&);
    bool redo(Document&);
    void saveDocument(Document&,const std::filesystem::path&,Document::FilePublisher = formats::writeFileAtomic);
    std::shared_ptr<Document> saveSegmentCopy(Document&,const std::filesystem::path&,bool replaceExisting=false);
    bool reloadReplacedSegment(Document&);
    bool openSegmentIdentity(Document&);
    void renameSegmentFile(Document&,std::string filename);
    bool hasCommittedFileChanges() const;
    // Persist already written files when the remaining edits are discarded.
    void saveFileChangesOnDiscard();
    std::shared_ptr<Document> segmentTriggerTarget(const Document&,const formats::directmusic::SegmentTrigger&) const;
    bool attachReferenceProject(std::shared_ptr<const Session>);
    std::vector<std::filesystem::path> filesLinkedFrom(const Session& referenceProject) const;
    void detachReferenceProject(const Session&);
    const std::vector<std::shared_ptr<const Session>>& referenceProjects() const noexcept {return referenceProjects_;}
    bool resumeSegmentLink(Document&,const formats::directmusic::SegmentTriggerReference&);
    void reopenSegmentLinks(Document&);
    bool declinedSegmentReference(const Document&,const formats::directmusic::SegmentTriggerReference&) const;
    void declineSegmentReference(const Document&,const formats::directmusic::SegmentTriggerReference&);
    std::shared_ptr<Document> recoverSegmentFile(const std::filesystem::path&);
    formats::directmusic::SegmentTriggerReference segmentTriggerReferenceFor(const Document& owner,
        const Document& target,formats::directmusic::SegmentTriggerReference current={}) const;
    // Restore the saved revision, or remove a new document with no saved file.
    void discardDocumentChanges(Document&);
    std::shared_ptr<Document> segmentForGuid(const formats::Guid&) const;
    bool setPlaybackBookmarks(const std::vector<formats::directmusic::PlaybackBookmark>&);
    bool setPluginInstrumentState(formats::Bytes);
    void setPluginInstrumentStateAndAddControllerLane(formats::Bytes,Document&,std::size_t track,
        std::uint32_t channel,music::Controller);
    bool setPChannelName(std::uint32_t channel,const std::string& name);
    std::optional<std::string> runtimeName(const Document&) const;
    bool setRuntimeDestination(const Document&,const std::filesystem::path&);
    bool undoProjectEdit() {return project_.undo();}
    bool redoProjectEdit() {return project_.redo();}
    bool needsIdentitySave() const noexcept {return !pendingIdentityDocuments_.empty();}
    bool needsIdentitySave(const Document& document) const {return pendingIdentityDocuments_.contains(&document);}
    bool needsCoordinatedSave() const noexcept {return needsIdentitySave()||!relocatedCheckpoints_.empty();}
    bool needsCoordinatedSave(const Document& document) const {
        return needsIdentitySave(document)||relocatedCheckpoints_.contains(&document);
    }
    // Stage the Project and dirty children together. Keep backups of replaced
    // children until the Project is published.
    void save(const std::filesystem::path&);
    bool canSaveSelectedDocuments() const;
    void saveSelectedDocuments(std::span<const Document* const>);
    bool dirty() const;
    std::string name() const;
    void renameProject(std::string name);
    void duplicateProject(const std::filesystem::path& destination) const;
    const Document& project() const { return project_; }
    const std::vector<ProjectEntry>& entries() const { return entries_; }
private:
    Document project_;
    std::string initialName_;
    std::vector<ProjectEntry> entries_;
    std::vector<std::shared_ptr<const Session>> referenceProjects_;
    PathMappings mappings_;
    // Old IDs address the same owned document for history and queued playback.
    std::map<formats::Guid,Document*> documentAliases_;
    std::set<const Document*> pendingIdentityDocuments_;
    // A document's saved content with incoming Save As updates applied. Used
    // by editor Discard while the matching Project update is still pending.
    std::map<const Document*,formats::Bytes> relocatedCheckpoints_;
    void loadReference(ProjectEntry&,const formats::directmusic::ProjectReference&,const Resolution&);
    void recoverRenamedSegments(const std::vector<formats::directmusic::ProjectReference>&);
    struct CrossProjectLink {
        Document* owner;
        formats::Guid fileId;
        std::filesystem::path path;
    };
    std::vector<CrossProjectLink> linksTo(const Session&) const;
    bool restoreHistory(Document&,bool redo);
    void commitEdit(Document&,Document);
    std::optional<Document> distinctSegmentIdentity(const ProjectEntry&,const Document&) const;
    std::optional<Document> synchronizedTriggerReferences(const Document&) const;
    static void editProjectFileRecords(Document&,const std::function<void(formats::Chunk&)>&);
    void saveProjectFiles(const std::filesystem::path&,bool,const std::vector<std::filesystem::path>&,
                          std::optional<std::span<const Document* const>> selected={},bool copyChildren=false);
};
}
