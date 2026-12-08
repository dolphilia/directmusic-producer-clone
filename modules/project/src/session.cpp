#include <producer/project/session.h>
#include <producer/formats/atomic_output.h>
#include <producer/formats/container.h>
#include <producer/formats/tool_graph.h>

#include <algorithm>
#include <cctype>
#include <cerrno>
#include <set>
#include <stdexcept>
#include <system_error>
#include <type_traits>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>

namespace dm=producer::formats::directmusic;
namespace producer::project {
namespace {
std::optional<formats::Guid> identity(const Document& document) {
    const auto* id=document.root().find(document.kind()==dm::Kind::dls?"dlid":"guid");
    if(!id)return {};
    if(id->data.size()!=16)throw std::runtime_error("Invalid document identity");
    return formats::readGuid(id->data,0);
}
void assignCopyIdentity(formats::Chunk& root,dm::Kind kind,const formats::Guid& id) {
    if(kind==dm::Kind::segment){
        dm::setSegmentGuid(root,id);
        return;
    }
    const auto key=kind==dm::Kind::dls?"dlid":"guid";
    auto bytes=formats::Bytes(id.begin(),id.end());
    if(auto* chunk=root.find(key))chunk->data=std::move(bytes);
    else root.children.insert(root.children.begin(),formats::leaf(key,std::move(bytes)));
}
std::uint64_t fileTime(const std::filesystem::path& path) {
    struct stat metadata{};
    if(::stat(path.c_str(),&metadata)!=0)throw std::runtime_error("Cannot read saved document metadata");
#if defined(__APPLE__)
    const auto seconds=metadata.st_mtimespec.tv_sec,nanoseconds=metadata.st_mtimespec.tv_nsec;
#else
    const auto seconds=metadata.st_mtim.tv_sec,nanoseconds=metadata.st_mtim.tv_nsec;
#endif
    constexpr std::int64_t windowsEpoch=11644473600LL;
    if(seconds < -windowsEpoch)throw std::runtime_error("Document timestamp precedes FILETIME epoch");
    return static_cast<std::uint64_t>(seconds+windowsEpoch)*10000000ULL+static_cast<std::uint64_t>(nanoseconds)/100ULL;
}
std::string safeStem(std::string text) {
    for(auto& c:text)if(c=='/'||c=='\\'||c==':'||static_cast<unsigned char>(c)<32)c='_';
    if(text.empty()||text=="."||text=="..")text="Untitled";
    return text;
}
bool sameFile(const std::filesystem::path& first,const std::filesystem::path& second) {
    if(first.empty()||second.empty())return false;
    std::error_code error;
    return std::filesystem::equivalent(first,second,error)||
        std::filesystem::weakly_canonical(first)==std::filesystem::weakly_canonical(second);
}
bool within(const std::filesystem::path& path,const std::filesystem::path& folder) {
    if(path.empty()||folder.empty())return false;
    const auto relative=path.lexically_relative(folder);
    return !relative.empty()&&*relative.begin()!="..";
}
std::filesystem::path projectFolder(const std::filesystem::path& project,const std::filesystem::path& requested) {
    const auto folder=std::filesystem::canonical(requested);
    if(project.empty()||!std::filesystem::is_directory(folder)||
       !within(folder,std::filesystem::weakly_canonical(project.parent_path())))
        throw std::runtime_error("Choose a folder in the current Project");
    return folder;
}
std::filesystem::path entryPath(const ProjectEntry& entry,const std::filesystem::path& project,const PathMappings& mappings) {
    if(entry.document&&!entry.document->path().empty())return std::filesystem::weakly_canonical(entry.document->path());
    if(entry.storedReference.empty())return {};
    if(const auto resolved=resolveReference(project,entry.storedReference,mappings).path)return *resolved;
    auto name=entry.storedReference;
    std::replace(name.begin(),name.end(),'\\','/');
    if(name.find(':')!=std::string::npos||name.starts_with("//"))return {};
    return std::filesystem::weakly_canonical(project.parent_path()/name);
}
void renameNewFile(const std::filesystem::path&,const std::filesystem::path&);
void renameTreePath(const std::filesystem::path& from,const std::filesystem::path& to) {
#if !defined(__APPLE__)
    if(std::filesystem::is_directory(from)) {
        if(!std::filesystem::create_directory(to))throw std::runtime_error("A folder already exists with that name");
        try{std::filesystem::rename(from,to);}
        catch(...){std::error_code ignored;std::filesystem::remove(to,ignored);throw;}
        return;
    }
#endif
    renameNewFile(from,to);
}
bool isSegmentFilename(const std::filesystem::path& path) {
    auto extension=path.extension().string();
    std::ranges::transform(extension,extension.begin(),[](unsigned char c){return std::tolower(c);});
    return extension==".sgp"||extension==".sgt";
}

template<class Chunk,class Visit>
void visitCatalogLinks(Chunk& owner,const Visit& visit,std::vector<formats::Guid>& localCopies) {
    const auto scope=localCopies.size();
    // A SegmentRef inside a Container scope can resolve an embedded copy
    // before the Project catalog. Direct Container links use the catalog.
    if(const auto* container=owner.find("RIFF","DMCN"))
        if(const auto* list=container->find("LIST","cosl"))
            for(const auto& item:list->children)
                if(item.id=="LIST"&&item.type=="cobl")
                    if(const auto* copy=item.find("RIFF","DMSG"))
                        if(const auto id=dm::objectIdentity(*copy))localCopies.push_back(*id);
    for(auto& child:owner.children){
        if(child.id=="LIST"&&child.type=="DMRF"){
            const auto* header=child.find("refh");
            auto* id=child.find("guid");
            if(header&&header->data.size()>=20&&id&&id->data.size()==16&&
                (formats::read32(header->data,16)&3u)==3u){
                const auto type=formats::readGuid(header->data,0);
                const auto value=formats::readGuid(id->data,0);
                if(type==dm::objectClass(dm::Kind::segment)){
                    if(owner.type=="cobl"||std::find(localCopies.begin(),localCopies.end(),value)==localCopies.end())
                        visit(id->data,value,dm::Kind::segment);
                }else if(type==dm::objectClass(dm::Kind::toolGraph)&&owner.type=="cobl"){
                    visit(id->data,value,dm::Kind::toolGraph);
                }
            }
        } else if(child.container())visitCatalogLinks(child,visit,localCopies);
    }
    localCopies.resize(scope);
}

template<class Replace>
std::optional<formats::Chunk> rewrittenLinks(const formats::Chunk& root,const Replace& replace) {
    bool affected=false;
    std::vector<formats::Guid> scope;
    visitCatalogLinks(root,[&](const auto&,const auto& id,dm::Kind kind){affected|=replace(id,kind).has_value();},scope);
    if(!affected)return {};
    auto next=root;
    visitCatalogLinks(next,[&](auto& bytes,const auto& id,dm::Kind kind){
        if(const auto update=replace(id,kind))formats::putGuid(bytes,0,*update);
    },scope);
    return next;
}

void updateReference(formats::Chunk& project,ProjectEntry& entry,const formats::Chunk& document,
    const std::filesystem::path& destination,const std::filesystem::path& projectPath,
    const std::filesystem::path& metadata,std::uint64_t saveSerial) {
    const auto parent=std::filesystem::weakly_canonical(destination.parent_path());
    const auto projectDirectory=std::filesystem::weakly_canonical(projectPath.parent_path());
    auto relative=(parent/destination.filename()).lexically_relative(projectDirectory).generic_string();
    if(relative.empty())throw std::runtime_error("Cannot create Project relative reference");
    std::replace(relative.begin(),relative.end(),'/','\\');
    const auto size=std::filesystem::file_size(metadata);
    if(size>UINT32_MAX)throw std::runtime_error("Project child exceeds size field");
    entry.reference=dm::setProjectReference(project,entry.reference,relative,document,
        static_cast<std::uint32_t>(size),fileTime(metadata));
    if(entry.document->projectFileId())
        formats::putGuid(project.children.at(*entry.reference).find("filh")->data,0,*entry.document->projectFileId());
    entry.storedReference=relative;
    entry.observedSave=saveSerial;
    entry.inPlaceSavePending=false;
    entry.waveSavePending=false;
    entry.renamePending=false;
    entry.segmentCopyPending=false;
}

bool hasCommittedFileChange(const ProjectEntry& entry) {
    return entry.renamePending||entry.segmentCopyPending||(entry.inPlaceSavePending&&!entry.waveSavePending);
}

void renameNewFile(const std::filesystem::path& from,const std::filesystem::path& to) {
#if defined(__APPLE__)
    if(::renamex_np(from.c_str(),to.c_str(),RENAME_EXCL)!=0)
        throw std::system_error(errno,std::generic_category(),"Rename "+from.filename().string());
#else
    if(::link(from.c_str(),to.c_str())!=0)
        throw std::system_error(errno,std::generic_category(),"Rename "+from.filename().string());
    if(::unlink(from.c_str())!=0){
        const auto failure=errno;
        if(::unlink(to.c_str())!=0)
            throw std::system_error(errno,std::generic_category(),"Remove uncommitted rename "+to.filename().string());
        throw std::system_error(failure,std::generic_category(),"Rename "+from.filename().string());
    }
#endif
}

class StagedFile {
public:
    StagedFile(std::filesystem::path path,formats::Bytes content)
        : destination(std::move(path)),bytes(std::move(content)),output(destination) {
        output.append(bytes);
        output.seal();
    }
    ~StagedFile() {
        if(!backupDir.empty()&&!keepBackup){
            std::error_code error;
            std::filesystem::remove(backup,error);
            std::filesystem::remove(backupDir,error);
        }
    }
    void prepareBackup() {
        std::error_code error;
        const auto status=std::filesystem::symlink_status(destination,error);
        if(error&&error!=std::errc::no_such_file_or_directory)
            throw std::system_error(error,"Inspect Project destination");
        if(!std::filesystem::exists(status))return;
        if(std::filesystem::is_directory(status))throw std::runtime_error("Project destination is a directory: "+destination.string());
        auto pattern=(destination.parent_path()/".producer-backup-XXXXXX").string();
        if(!::mkdtemp(pattern.data()))throw std::system_error(errno,std::generic_category(),"Create Project backup");
        backupDir=std::move(pattern);
        backup=backupDir/"original";
        std::filesystem::create_hard_link(destination,backup,error);
        if(error){
            if(std::filesystem::is_symlink(status))std::filesystem::copy_symlink(destination,backup);
            else {
                std::filesystem::copy_file(destination,backup);
                std::filesystem::last_write_time(backup,std::filesystem::last_write_time(destination));
            }
        }
    }
    void publish(bool newFile=false){
        if(newFile)output.publishNew();else output.publish();
        published=true;
    }
    std::error_code rollback() {
        std::error_code error;
        if(published){
            if(backup.empty())std::filesystem::remove(destination,error);
            else std::filesystem::rename(backup,destination,error);
            keepBackup=static_cast<bool>(error);
        }
        return error;
    }
    std::filesystem::path destination,backupDir;
    formats::Bytes bytes;
    formats::AtomicOutput output;
private:
    std::filesystem::path backup;
    bool published=false,keepBackup=false;
};
}
Session::Session(std::string name) : project_(dm::newProject()),initialName_(std::move(name)) {}
std::string Session::name() const { return project_.path().empty()?initialName_:project_.path().stem().string(); }
void Session::renameProject(std::string name) {
    if(name.empty()||name!=safeStem(name))throw std::runtime_error("Enter a valid Project name");
    if(name==this->name())return;
    if(project_.path().empty()){
        initialName_=std::move(name);
        return;
    }
    auto destination=project_.path().parent_path()/(name+project_.path().extension().string());
    if(std::filesystem::exists(destination)&&!sameFile(project_.path(),destination))
        throw std::runtime_error("A Project with that name already exists");
    if(sameFile(project_.path(),destination))std::filesystem::rename(project_.path(),destination);
    else renameNewFile(project_.path(),destination);
    project_.path_=std::move(destination);
}
void Session::editProjectFileRecords(Document& project,const std::function<void(formats::Chunk&)>& edit) {
    const auto rewrite=[&](formats::ByteView bytes)->std::optional<formats::Bytes>{
        if(bytes.empty())return {};
        auto root=formats::Chunk::parse(bytes);
        edit(root);
        return root.encode();
    };
    const auto update=[&](formats::Bytes& bytes){if(auto next=rewrite(bytes))bytes=std::move(*next);};
    update(project.saved_);
    if(project.savedAsCopy_)update(*project.savedAsCopy_);
    project.history_.rewrite(rewrite);
    auto root=project.root();
    edit(root);
    auto bytes=root.encode();
    project.adopt(std::make_shared<const formats::Chunk>(std::move(root)),std::move(bytes),false);
}
std::vector<std::shared_ptr<Document>> Session::removeProjectPath(const std::filesystem::path& requested,
        const std::function<void()>& discardFiles) {
    namespace fs=std::filesystem;
    const auto path=fs::weakly_canonical(requested);
    const bool folder=fs::is_directory(path);
    if(sameFile(path,project_.path())||(folder&&projectFolder(project_.path(),path)==fs::canonical(project_.path().parent_path())))
        throw std::runtime_error("Select a file or folder within the Project Tree");
    for(const auto& other:referenceProjects_)
        if(folder&&within(fs::weakly_canonical(other->project().path()),path))
            throw std::runtime_error("Close the Reference Project in this folder before deleting it");
    const auto contains=[&](const auto& candidate){return candidate==path||(folder&&within(candidate,path));};
    std::vector<std::shared_ptr<Document>> removed;
    std::vector<ProjectEntry> retained;
    std::set<std::string> names;
    for(const auto& entry:entries_){
        const bool draft=entry.document&&entry.document->path().empty();
        if(!contains(entryPath(entry,project_.path(),mappings_))&&!(draft&&contains(entry.draftDirectory))){
            retained.push_back(entry);
            continue;
        }
        if(entry.document)removed.push_back(entry.document);
        if(entry.reference)names.insert(entry.storedReference);
    }
    if(!folder&&removed.empty()&&names.empty())throw std::runtime_error("The file is no longer in the Project");
    auto project=project_;
    std::unique_ptr<StagedFile> output;
    if(!names.empty()) {
        editProjectFileRecords(project,[&](auto& root){
            std::erase_if(root.children,[&](const auto& child){
                if(child.id!="LIST"||child.type!="file")return false;
                const auto* name=child.find("name");
                return name&&names.contains(formats::decodeUtf16le(name->data));
            });
        });
        const auto references=dm::inspectProject(project.root()).references;
        for(auto& entry:retained)if(entry.reference){
            const auto ref=std::ranges::find(references,entry.storedReference,&dm::ProjectReference::filename);
            if(ref==references.end())throw std::runtime_error("Could not locate a retained Project reference");
            entry.reference=ref->child;
        }
        output=std::make_unique<StagedFile>(project.path(),project.saved_);
        output->prepareBackup();
        output->publish();
    }
    try{discardFiles();}
    catch(...){
        if(output)if(const auto error=output->rollback())
            throw std::runtime_error("Could not restore the Project index: "+error.message()+" (backup: "+(output->backupDir/"original").string()+")");
        throw;
    }
    project_=std::move(project);
    entries_=std::move(retained);
    for(const auto& document:removed){
        pendingIdentityDocuments_.erase(document.get());
        relocatedCheckpoints_.erase(document.get());
        std::erase_if(documentAliases_,[&](const auto& alias){return alias.second==document.get();});
    }
    return removed;
}

void Session::moveProjectPath(const std::filesystem::path& source,const std::filesystem::path& requested) {
    namespace fs=std::filesystem;
    if(fs::is_symlink(fs::symlink_status(source)))throw std::runtime_error("Select a Project file or folder directly");
    const auto from=fs::canonical(source);
    const auto base=projectFolder(project_.path(),project_.path().parent_path());
    const auto to=projectFolder(project_.path(),requested.parent_path())/requested.filename();
    const bool folder=fs::is_directory(from);
    if(from==to)return;
    if(!within(from,base)||from==base||sameFile(project_.path(),from)||(folder&&within(to,from)))
        throw std::runtime_error("Move a file or folder within the current Project");
    if(fs::exists(fs::symlink_status(to)))throw std::runtime_error("A file or folder with that name already exists");
    if(needsCoordinatedSave()||std::ranges::any_of(entries_,[](const auto& entry){return entry.segmentReplacement!=nullptr;}))
        throw std::runtime_error("Save Project to commit related references before moving files");
    for(const auto& other:referenceProjects_)
        if(folder&&within(fs::weakly_canonical(other->project().path()),from))
            throw std::runtime_error("Close the Reference Project in this folder before moving it");

    const auto move=[&](const fs::path& path){
        if(path==from)return to;
        return folder&&within(path,from)?to/path.lexically_relative(from):path;
    };
    auto entries=entries_;
    auto project=project_;
    std::map<std::string,std::string> names;
    std::vector<std::pair<Document*,Document>> documents;
    std::vector<std::pair<fs::path,formats::Bytes>> writes;
    for(auto& entry:entries){
        entry.draftDirectory=move(entry.draftDirectory);
        const auto path=entryPath(entry,project_.path(),mappings_);
        const auto destination=move(path);
        if(entry.reference&&path!=destination){
            auto name=destination.lexically_relative(base).generic_string();
            std::replace(name.begin(),name.end(),'/','\\');
            names.emplace(entry.storedReference,name);
            entry.storedReference=std::move(name);
        }
        if(!entry.document||entry.document->path().empty())continue;
        auto& document=*entry.document;
        auto edited=document;
        const auto rewrite=[&](const auto&,const std::string& filename){
            const auto resolved=resolveReference(path,filename,mappings_).path;
            if(resolved&&move(*resolved)!=*resolved){
                const auto redirected=move(*resolved);
                if(fs::path(filename).is_absolute())return redirected.generic_string();
                auto relative=redirected.lexically_relative(destination.parent_path()).generic_string();
                std::replace(relative.begin(),relative.end(),'/','\\');
                return relative;
            }
            return path==destination?filename:rebaseRelativeReference(path.parent_path(),destination.parent_path(),filename);
        };
        const bool changed=edited.rewriteReferenceFiles(rewrite);
        const bool savedChanged=Document::rewriteReferenceFiles(edited.saved_,rewrite);
        if(edited.savedAsCopy_)Document::rewriteReferenceFiles(*edited.savedAsCopy_,rewrite);
        if(savedChanged&&(fs::is_regular_file(path))) {
            auto disk=formats::Chunk::parse(formats::readFile(path));
            if(Document::rewriteReferenceFiles(disk,rewrite))writes.emplace_back(destination,disk.encode());
            ++edited.saveSerial_;
        }
        if(changed||savedChanged||path!=destination){
            edited.path_=destination;
            edited.updateDirty();
            ++edited.playbackRevision_;
            documents.emplace_back(&document,std::move(edited));
        }
    }
    if(!names.empty()){
        editProjectFileRecords(project,[&](auto& root){
            for(const auto& entry:dm::inspectProject(root).references)
                if(const auto name=names.find(entry.filename);name!=names.end())
                    root.children.at(entry.child).find("name")->data=formats::utf16le(name->second);
        });
        writes.emplace_back(project.path(),project.saved_);
    }

    std::vector<std::unique_ptr<StagedFile>> outputs;
    renameTreePath(from,to);
    try{
        for(auto& [path,bytes]:writes){
            auto output=std::make_unique<StagedFile>(path,std::move(bytes));
            output->prepareBackup();
            outputs.push_back(std::move(output));
        }
        for(auto& output:outputs)output->publish();
    }catch(const std::exception& failure){
        std::string recovery;
        for(auto it=outputs.rbegin();it!=outputs.rend();++it)
            if(const auto error=(*it)->rollback())recovery+="\n"+(*it)->destination.string()+": "+error.message();
        outputs.clear();
        try{renameTreePath(to,from);}
        catch(const std::exception& error){recovery+="\n"+std::string(error.what());}
        if(!recovery.empty())throw std::runtime_error(std::string(failure.what())+"\nProject move recovery failed:"+recovery);
        throw;
    }
    for(auto& [document,edited]:documents)*document=std::move(edited);
    project_=std::move(project);
    entries_=std::move(entries);
}
Session Session::load(const std::filesystem::path& path,const PathMappings& mappings) {
    auto project=Document::load(path);
    if(project.kind()!=dm::Kind::project)throw std::runtime_error("Expected a JAZP Project");
    Session next(path.stem().string());next.project_=std::move(project);
    next.mappings_=mappings;
    const auto references=dm::inspectProject(next.project_.root()).references;
    for(const auto& reference:references) {
        ProjectEntry entry;entry.reference=reference.child;entry.storedReference=reference.filename;
        next.loadReference(entry,reference,resolveReference(path,reference.filename,mappings));
        next.entries_.push_back(std::move(entry));
    }
    next.recoverRenamedSegments(references);
    return next;
}
void Session::recoverRenamedSegments(const std::vector<dm::ProjectReference>& references) {
    const auto directory=std::filesystem::weakly_canonical(project_.path().parent_path());
    std::map<formats::Guid,std::vector<std::size_t>> missing;
    for(std::size_t i=0;i<references.size();++i){
        const auto& reference=references[i];
        const auto path=std::filesystem::path(reference.filename).lexically_normal();
        if(entries_[i].document||!reference.objectId||path!=path.filename()||!isSegmentFilename(path)||
            mappings_.contains(reference.filename))continue;
        std::error_code error;
        if(std::filesystem::symlink_status(directory/path,error).type()==std::filesystem::file_type::not_found)
            missing[*reference.objectId].push_back(i);
    }
    if(missing.empty())return;
    std::map<formats::Guid,std::vector<std::filesystem::path>> candidates;
    std::error_code error;
    const std::filesystem::directory_iterator end;
    for(auto it=std::filesystem::directory_iterator(directory,error);!error&&it!=end;it.increment(error)){
        const auto& path=it->path();
        std::error_code statusError;
        if(!isSegmentFilename(path)||!std::filesystem::is_regular_file(it->symlink_status(statusError))||
            std::ranges::any_of(entries_,[&](const auto& entry){return entry.document&&entry.document->path()==path;}))continue;
        try {
            const auto document=Document::load(path);
            if(const auto id=identity(document);document.kind()==dm::Kind::segment&&id&&missing.contains(*id))
                candidates[*id].push_back(path);
        }catch(const std::exception&){/* An unreadable sibling is not a recovery candidate. */}
    }
    if(error)return;
    for(const auto& [id,indices]:missing){
        const auto found=candidates.find(id);
        if(indices.size()!=1||found==candidates.end()||found->second.size()!=1)continue;
        const auto index=indices.front();
        auto& entry=entries_[index];
        loadReference(entry,references[index],{found->second.front(),{}});
        entry.renamePending=static_cast<bool>(entry.document);
    }
}
void Session::loadReference(ProjectEntry& entry,const dm::ProjectReference& reference,const Resolution& resolved) {
    if(!resolved.path){
        entry.problem=resolved.problem;
        return;
    }
    try {
        auto document=std::make_shared<Document>(Document::load(*resolved.path));
        if(document->kind()==dm::Kind::project)throw std::runtime_error("Nested Projects are not supported");
        const auto id=identity(*document);
        if(reference.objectId&&id!=reference.objectId)
            throw std::runtime_error("Referenced document identity differs from Project");
        for(const auto& previous:entries_)if(previous.document){
            if(previous.document->path()==document->path())throw std::runtime_error("Duplicate Project file ownership");
            if(id&&id==identity(*previous.document)&&
               (document->kind()!=dm::Kind::segment||previous.document->kind()!=dm::Kind::segment||
                !reference.fileId||previous.document->projectFileId()==reference.fileId))
                throw std::runtime_error("Ambiguous document identity");
        }
        if(id&&documentAliases_.contains(*id))throw std::runtime_error("Document GUID is retained by Segment history");
        document->projectFileId_=reference.fileId;
        entry.observedSave=document->saveSerial();
        entry.document=std::move(document);
        entry.problem.clear();
    }catch(const std::exception& error){entry.problem=error.what();}
}
std::shared_ptr<Document> Session::retryReference(std::size_t child) {
    const auto entry=std::ranges::find(entries_,std::optional(child),&ProjectEntry::reference);
    if(entry==entries_.end())return {};
    if(!entry->document){
        const auto references=dm::inspectProject(project_.root()).references;
        const auto reference=std::ranges::find(references,child,&dm::ProjectReference::child);
        if(reference!=references.end())
            loadReference(*entry,*reference,resolveReference(project_.path(),reference->filename,mappings_));
    }
    return entry->document;
}
std::vector<std::shared_ptr<Document>> Session::recoverReferences(std::span<const std::filesystem::path> paths) {
    std::vector<std::shared_ptr<Document>> recovered;
    if(paths.empty())return recovered;
    const auto references=dm::inspectProject(project_.root()).references;
    recovered.reserve(std::min(paths.size(),entries_.size()));
    for(auto& entry:entries_)if(!entry.document&&entry.reference){
        const auto reference=std::ranges::find(references,*entry.reference,&dm::ProjectReference::child);
        if(reference==references.end())continue;
        const auto resolved=resolveReference(project_.path(),reference->filename,mappings_);
        if(!resolved.path||std::ranges::find(paths,*resolved.path)==paths.end())continue;
        loadReference(entry,*reference,resolved);
        if(entry.document)recovered.push_back(entry.document);
    }
    return recovered;
}
std::shared_ptr<Document> Session::recoverSegmentFile(const std::filesystem::path& selection) {
    if(project_.path().empty())throw std::runtime_error("Save the Project before locating a Segment file");
    const auto source=std::filesystem::canonical(selection);
    if(!isSegmentFilename(source))throw std::runtime_error("Choose a Segment file (.sgp or .sgt)");
    for(const auto& entry:entries_)if(entry.document&&sameFile(entry.document->path(),source)){
        if(entry.document->kind()!=dm::Kind::segment)throw std::runtime_error("Choose a Segment file");
        return entry.document;
    }
    auto document=std::make_shared<Document>(Document::load(source));
    const auto id=identity(*document);
    if(document->kind()!=dm::Kind::segment||!id||*id==formats::Guid{})
        throw std::runtime_error("Choose a Segment file with a document GUID");
    if(documentAliases_.contains(*id)||std::ranges::any_of(entries_,[&](const auto& entry){
        return entry.document&&identity(*entry.document)==id;
    }))throw std::runtime_error("A different Project file already has this Segment GUID");

    const auto references=dm::inspectProject(project_.root()).references;
    std::optional<std::size_t> missing;
    std::vector<std::size_t> sameIdentity;
    for(std::size_t i=0;i<entries_.size();++i){
        const auto& entry=entries_[i];
        if(entry.document||!entry.reference)continue;
        const auto reference=std::ranges::find(references,*entry.reference,&dm::ProjectReference::child);
        if(reference==references.end())continue;
        if(resolveReference(project_.path(),reference->filename,mappings_).path==source){missing=i;break;}
        if(reference->objectId==id)sameIdentity.push_back(i);
    }
    if(!missing&&sameIdentity.size()==1)missing=sameIdentity.front();
    ProjectEntry recovered=missing?entries_[*missing]:ProjectEntry{};
    if(missing){
        const auto reference=std::ranges::find(references,*recovered.reference,&dm::ProjectReference::child);
        document->projectFileId_=reference->fileId;
    }else entries_.reserve(entries_.size()+1);
    if(!document->projectFileId_||*document->projectFileId_==formats::Guid{})document->projectFileId_=dm::newGuid();
    recovered.document=document;
    recovered.problem.clear();
    recovered.renamePending=missing.has_value();
    recovered.segmentCopyPending=!missing;

    const auto directory=std::filesystem::weakly_canonical(project_.path().parent_path());
    if(source.parent_path()!=directory){
        auto destination=directory/source.filename();
        for(unsigned suffix=2;std::filesystem::exists(std::filesystem::symlink_status(destination));++suffix)
            destination=directory/(source.stem().string()+" "+std::to_string(suffix)+source.extension().string());
        document->rewriteReferenceFiles([&](const auto&,const auto& stored){
            return rebaseRelativeReference(source.parent_path(),directory,stored);
        });
        auto bytes=document->bytes();
        formats::AtomicOutput output(destination);
        output.append(bytes);
        output.seal();
        output.publishNew();
        document->recordSave(std::move(destination),std::move(bytes));
    }
    recovered.observedSave=document->saveSerial();
    if(missing)entries_[*missing]=std::move(recovered);
    else entries_.push_back(std::move(recovered));
    return document;
}
void Session::add(std::shared_ptr<Document> document,const std::filesystem::path& draftFolder) {
    if(!document||document->kind()==dm::Kind::project)throw std::runtime_error("Expected a child document");
    for(const auto& previous:entries_)if(previous.document) {
        if(document==previous.document||(!document->path().empty()&&document->path()==previous.document->path()))
            throw std::runtime_error("Document is already in Project");
        if(identity(*document)&&identity(*document)==identity(*previous.document))throw std::runtime_error("Ambiguous document identity");
    }
    if(const auto id=identity(*document);id&&documentAliases_.contains(*id))
        throw std::runtime_error("Document GUID is retained by Segment history");
    ProjectEntry entry;
    if(!draftFolder.empty())entry.draftDirectory=projectFolder(project_.path(),draftFolder);
    entry.document=std::move(document);
    entries_.push_back(std::move(entry));
}
std::filesystem::path Session::draftDirectory(const Document& document) const {
    const auto entry=std::ranges::find_if(entries_,[&](const auto& item){return item.document.get()==&document;});
    return entry==entries_.end()?std::filesystem::path{}:entry->draftDirectory;
}
void Session::moveProjectDraft(const Document& document,const std::filesystem::path& folder) {
    const auto entry=std::ranges::find_if(entries_,[&](const auto& item){return item.document.get()==&document;});
    if(entry==entries_.end()||!document.path().empty())throw std::runtime_error("Select a new Project document");
    entry->draftDirectory=projectFolder(project_.path(),folder);
}
std::vector<std::shared_ptr<Document>> Session::insertFiles(std::span<const std::filesystem::path> sources,
        const std::filesystem::path& folder) {
    if(sources.empty())return {};
    auto next=*this;
    std::vector<std::shared_ptr<Document>> inserted;
    std::vector<std::unique_ptr<formats::AtomicOutput>> copies;
    std::set<std::filesystem::path> selected, destinations;
    for(const auto& entry:entries_)if(entry.document&&!entry.document->path().empty())
        destinations.insert(entry.document->path());
    const auto directory=!folder.empty()?projectFolder(project_.path(),folder):project_.path().empty()?
        std::filesystem::path{}:std::filesystem::weakly_canonical(project_.path().parent_path());
    for(const auto& source:sources){
        const auto path=std::filesystem::canonical(source);
        if(!selected.insert(path).second)throw std::runtime_error("A file was selected more than once");
        auto document=std::make_shared<Document>(Document::load(path));
        next.add(document);
        if((!folder.empty()||document->kind()==dm::Kind::toolGraph)&&!directory.empty()&&path.parent_path()!=directory){
            const auto id=identity(*document);
            if(!id||*id==formats::Guid{})throw std::runtime_error("The inserted file requires a document GUID");
            const auto stem=safeStem(path.stem().string());
            const auto extension=dm::authoringExtension(document->kind());
            auto destination=directory/(stem+extension);
            for(unsigned suffix=2;std::filesystem::exists(std::filesystem::symlink_status(destination))||
                    destinations.contains(destination);++suffix)
                destination=directory/(stem+" "+std::to_string(suffix)+extension);
            destinations.insert(destination);
            if(!folder.empty())document->rewriteReferenceFiles([&](const auto&,const auto& stored){
                return rebaseRelativeReference(path.parent_path(),directory,stored);
            });
            auto bytes=document->bytes();
            auto output=std::make_unique<formats::AtomicOutput>(destination);
            output->append(bytes);
            output->seal();
            document->recordSave(std::move(destination),std::move(bytes));
            copies.push_back(std::move(output));
        }
        inserted.push_back(std::move(document));
    }
    // The batch is ready in memory. Publish only new copies and roll back
    // any copies published before a later destination collided.
    try{
        for(auto& copy:copies)copy->publishNew();
    }catch(...){
        for(auto& copy:copies)copy->rollbackNew();
        throw;
    }
    *this=std::move(next);
    return inserted;
}
std::shared_ptr<Document> Session::pasteSegment(const DocumentSnapshot& source,const std::filesystem::path& folder) {
    if(source.kind()!=dm::Kind::segment)throw std::runtime_error("Choose a Segment to paste");
    return pasteDocument(source,folder);
}
std::shared_ptr<Document> Session::pasteDocument(const DocumentSnapshot& source,const std::filesystem::path& folder) {
    const auto kind=source.kind();
    if(kind==dm::Kind::unknown||kind==dm::Kind::project)
        throw std::runtime_error("Choose a supported Project document to paste");
    const auto extension=dm::authoringExtension(kind);
    const auto directory=!folder.empty()?projectFolder(project_.path(),folder):project_.path().empty()?
        std::filesystem::path{}:std::filesystem::weakly_canonical(project_.path().parent_path());
    auto root=source.root();
    auto id=dm::newGuid();
    while(documentAliases_.contains(id)||std::ranges::any_of(entries_,[&](const auto& entry){
        return entry.document&&identity(*entry.document)==id;
    }))id=dm::newGuid();
    assignCopyIdentity(root,kind,id);
    if(!source.path().empty()&&!directory.empty())
        Document::rewriteReferenceFiles(root,[&](const auto&,const auto& stored){
            return rebaseRelativeReference(source.path().parent_path(),directory,stored);
        });
    auto document=std::make_shared<Document>(std::move(root),true);
    if(directory.empty()){
        add(document);
        return document;
    }
    const auto stem=safeStem(source.path().empty()?document->name():source.path().stem().string());
    auto path=directory/(stem+extension);
    for(unsigned suffix=2;std::filesystem::exists(std::filesystem::symlink_status(path));++suffix)
        path=directory/(stem+" "+std::to_string(suffix)+extension);
    auto bytes=document->bytes();
    formats::AtomicOutput output(path);
    output.append(bytes);
    output.seal();
    entries_.reserve(entries_.size()+1);
    output.publishNew();
    document->recordSave(std::move(path),std::move(bytes));
    ProjectEntry entry;
    entry.document=document;
    entry.observedSave=document->saveSerial();
    entry.segmentCopyPending=kind==dm::Kind::segment;
    entries_.push_back(std::move(entry));
    return document;
}
Session::FolderCopy Session::copyProjectFolder(const std::filesystem::path& source,const std::filesystem::path& folder) {
    namespace fs=std::filesystem;
    const auto base=projectFolder(project_.path(),project_.path().parent_path());
    const auto from=projectFolder(project_.path(),source);
    const auto directory=projectFolder(project_.path(),folder);
    if(fs::is_symlink(fs::symlink_status(source))||from==base||within(directory,from))
        throw std::runtime_error("Choose a destination outside the source folder");
    auto to=directory/from.filename();
    for(unsigned suffix=2;fs::exists(fs::symlink_status(to));++suffix)
        to=directory/(from.filename().string()+" "+std::to_string(suffix));

    struct Copy {
        const Document* original;
        fs::path relative;
        formats::Guid id,fileId;
    };
    std::vector<Copy> copies;
    std::map<formats::Guid,std::size_t> byIdentity,byFileId;
    std::set<formats::Guid> ids;
    for(const auto& alias:documentAliases_)ids.insert(alias.first);
    for(const auto& entry:entries_)if(entry.document) {
        if(const auto id=identity(*entry.document))ids.insert(*id);
        if(const auto& id=entry.document->projectFileId())ids.insert(*id);
    }
    const auto newId=[&]{
        auto id=dm::newGuid();
        while(!ids.insert(id).second)id=dm::newGuid();
        return id;
    };
    std::set<fs::path> planned;
    for(const auto& entry:entries_)if(entry.document){
        const auto& document=*entry.document;
        const auto saved=!document.path().empty();
        const auto path=saved?fs::weakly_canonical(document.path()):entry.draftDirectory;
        if(!within(path,from))continue;
        auto relative=path.lexically_relative(from);
        if(!saved){
            const auto stem=safeStem(document.name());
            const auto ext=dm::authoringExtension(document.kind());
            auto name=relative/(stem+ext);
            for(unsigned suffix=2;fs::exists(fs::symlink_status(from/name))||planned.contains(name);++suffix)
                name=relative/(stem+" "+std::to_string(suffix)+ext);
            relative=std::move(name);
        }
        planned.insert(relative);
        if(const auto id=identity(document))byIdentity.emplace(*id,copies.size());
        if(const auto& id=document.projectFileId())byFileId.emplace(*id,copies.size());
        copies.push_back({&document,std::move(relative),newId(),newId()});
    }

    FolderCopy result{to,{}};
    std::vector<ProjectEntry> inserted;
    result.documents.reserve(copies.size());
    inserted.reserve(copies.size());
    entries_.reserve(entries_.size()+copies.size());
    auto pattern=(directory/".producer-copy-XXXXXX").string();
    if(!::mkdtemp(pattern.data()))throw std::system_error(errno,std::generic_category(),"Stage Project folder copy");
    const fs::path stage(pattern);
    try{
        fs::copy(from,stage,fs::copy_options::recursive|fs::copy_options::copy_symlinks);
        for(const auto& copy:copies){
            const auto& original=*copy.original;
            auto root=original.root();
            const auto path=to/copy.relative;
            std::map<const formats::Chunk*,fs::path> relocatedReferences;
            const auto remap=[&](auto&& self,formats::Chunk& chunk) -> void {
                if(chunk.id=="LIST"&&chunk.type=="DMRF"){
                    auto* guid=chunk.find("guid");
                    auto* binding=chunk.find("jzfr");
                    const auto* header=chunk.find("refh");
                    if(!header||header->data.size()<20)return;
                    const auto flags=formats::read32(header->data,16);
                    std::optional<std::size_t> target;
                    if(binding&&binding->data.size()>=32){
                        const auto found=byFileId.find(formats::readGuid(binding->data,0));
                        if(found!=byFileId.end())target=found->second;
                    }
                    if(!target&&(flags&1u)&&guid&&guid->data.size()==16){
                        const auto found=byIdentity.find(formats::readGuid(guid->data,0));
                        if(found!=byIdentity.end())target=found->second;
                    }
                    if(target&&formats::readGuid(header->data,0)==dm::objectClass(copies[*target].original->kind())){
                        const auto* file=chunk.find("file");
                        if(file&&(flags&16u)&&!original.path().empty()){
                            const auto linked=resolveReference(original.path(),formats::decodeUtf16le(file->data),mappings_).path;
                            if(linked&&!sameFile(*linked,copies[*target].original->path()))return;
                        }
                        if((flags&1u)&&guid&&guid->data.size()==16)formats::putGuid(guid->data,0,copies[*target].id);
                        if(binding&&binding->data.size()>=32)formats::putGuid(binding->data,0,copies[*target].fileId);
                        relocatedReferences.emplace(&chunk,to/copies[*target].relative);
                    }
                    return;
                }
                for(auto& child:chunk.children)if(child.container())self(self,child);
            };
            remap(remap,root);
            Document::rewriteReferenceFiles(root,[&](const auto& reference,const auto& stored){
                if(const auto found=relocatedReferences.find(&reference);found!=relocatedReferences.end())
                    return found->second.lexically_relative(path.parent_path()).generic_string();
                if(original.path().empty())return stored;
                if(const auto input=resolveReference(original.path(),stored,mappings_).path;input&&within(*input,from))
                    return (to/input->lexically_relative(from)).lexically_relative(path.parent_path()).generic_string();
                return rebaseRelativeReference(original.path().parent_path(),path.parent_path(),stored);
            });
            assignCopyIdentity(root,original.kind(),copy.id);
            auto document=std::make_shared<Document>(std::move(root),true);
            document->projectFileId_=copy.fileId;
            auto bytes=document->bytes();
            formats::writeFileAtomic(stage/copy.relative,bytes);
            document->recordSave(path,std::move(bytes));
            ProjectEntry entry;
            entry.document=document;
            entry.observedSave=document->saveSerial();
            entry.segmentCopyPending=document->kind()==dm::Kind::segment;
            inserted.push_back(std::move(entry));
            result.documents.push_back(std::move(document));
        }
        renameTreePath(stage,to);
    }catch(...){
        std::error_code ignored;
        fs::remove_all(stage,ignored);
        throw;
    }
    for(auto& entry:inserted)entries_.push_back(std::move(entry));
    return result;
}
std::optional<std::string> Session::runtimeName(const Document& document) const {
    const auto kind=document.kind();
    if(kind!=dm::Kind::script&&kind!=dm::Kind::container&&kind!=dm::Kind::toolGraph)return {};
    const auto entry=std::ranges::find_if(entries_,[&](const auto& item){return item.document.get()==&document;});
    if(entry==entries_.end()||!entry->reference)return {};
    for(const auto& ref:dm::inspectProject(project_.root()).references)
        if(ref.child==*entry->reference)return ref.runtimeName;
    return {};
}
bool Session::setRuntimeDestination(const Document& document,const std::filesystem::path& destination) {
    const auto kind=document.kind();
    if((kind!=dm::Kind::script&&kind!=dm::Kind::container&&kind!=dm::Kind::toolGraph)||
        !destination.is_absolute())return false;
    const auto entry=std::ranges::find_if(entries_,[&](const auto& item){return item.document.get()==&document;});
    if(entry==entries_.end()||!entry->reference)return false;
    return project_.apply("Set Runtime Destination",[&](auto& root){
        dm::setProjectRuntimeName(root,*entry->reference,destination.generic_string());
    });
}
std::shared_ptr<Document> Session::importScript(const std::filesystem::path& source,
                                                std::optional<formats::Guid> copiedIdentity) {
    for(const auto& entry:entries_)
        if(entry.document&&entry.document->kind()==dm::Kind::script&&sameFile(entry.document->path(),source))
            return entry.document;
    if(project_.path().empty())throw std::runtime_error("Save the Project before importing a Script");
    const auto script=Document::load(source);
    if(script.kind()!=dm::Kind::script)throw std::runtime_error("Select a Script file");

    const auto directory=project_.path().parent_path();
    const auto stem=safeStem(source.stem().string());
    const auto extension=dm::authoringExtension(dm::Kind::script);
    auto destination=directory/(stem+extension);
    for(unsigned suffix=2;std::filesystem::exists(destination);++suffix)
        destination=directory/(stem+" "+std::to_string(suffix)+extension);

    auto root=script.root();
    const auto sourceIdentity=identity(script);
    auto sourceExtension=source.extension().string();
    std::ranges::transform(sourceExtension,sourceExtension.begin(),[](unsigned char value){
        return static_cast<char>(std::tolower(value));
    });
    // A runtime export represents the original Script. A design copy of the
    // clipboard's source still becomes a separate Script object.
    const bool copyDesignSource=sourceIdentity==copiedIdentity&&sourceExtension!=dm::runtimeExtension(dm::Kind::script);
    if(!sourceIdentity||copyDesignSource||documentAliases_.contains(*sourceIdentity)||
        std::ranges::any_of(entries_,[&](const auto& entry){
            return entry.document&&identity(*entry.document)==sourceIdentity;
        })){
        const auto guid=dm::newGuid();
        if(auto* chunk=root.find("guid"))chunk->data.assign(guid.begin(),guid.end());
        else root.children.push_back(formats::leaf("guid",formats::Bytes(guid.begin(),guid.end())));
    }
    const auto from=std::filesystem::weakly_canonical(script.path().parent_path());
    const auto to=std::filesystem::weakly_canonical(directory);
    if(from!=to)Document::rewriteReferenceFiles(root,[&](const auto&,const auto& stored){
        return rebaseRelativeReference(from,to,stored);
    });
    auto imported=std::make_shared<Document>(std::move(root));
    auto bytes=imported->bytes();
    formats::AtomicOutput output(destination);
    output.append(bytes);
    output.seal();
    imported->recordSave(std::move(destination),std::move(bytes));
    add(imported);
    try{
        output.publishNew();
    }catch(...){
        entries_.pop_back();
        throw;
    }
    return imported;
}
bool Session::changeSegmentGuid(Document& document,const formats::Guid& id) {
    if(document.kind()!=dm::Kind::segment)throw std::runtime_error("Expected a Segment");
    return changeDocumentGuid(document,id);
}
bool Session::changeDocumentGuid(Document& document,const formats::Guid& id) {
    const auto kind=document.kind();
    if(kind!=dm::Kind::segment&&kind!=dm::Kind::toolGraph)
        throw std::runtime_error("Expected a Segment or ToolGraph");
    if(!std::ranges::any_of(entries_,[&](const auto& e){return e.document.get()==&document;}))
        throw std::runtime_error("The document is no longer in this Project");
    auto next=document;
    if(!next.apply("Edit GUID",[&](auto& root){
        if(kind==dm::Kind::segment)dm::setSegmentGuid(root,id);
        else dm::setToolGraphGuid(root,id);
    }))return false;
    commitEdit(document,std::move(next));
    return true;
}
bool Session::undo(Document& document){return restoreHistory(document,false);}
bool Session::redo(Document& document){return restoreHistory(document,true);}
std::optional<Document> Session::distinctSegmentIdentity(const ProjectEntry& entry,const Document& document) const {
    if(document.kind()!=dm::Kind::segment)return {};
    const auto id=identity(document);
    if(!id||!std::ranges::any_of(entries_,[&](const auto& peer){
        return &peer!=&entry&&peer.document&&(peer.segmentOpened||entry.segmentCopyPending)&&identity(*peer.document)==id;
    }))return {};
    auto fresh=dm::newGuid();
    while(documentAliases_.contains(fresh)||std::ranges::any_of(entries_,[&](const auto& peer){
        return peer.document&&identity(*peer.document)==fresh;
    }))fresh=dm::newGuid();
    auto next=document;
    auto root=next.root();
    dm::setSegmentGuid(root,fresh);
    next.history_.rewrite([&](formats::ByteView bytes){
        auto checkpoint=formats::Chunk::parse(bytes);
        dm::setSegmentGuid(checkpoint,fresh);
        return checkpoint.encode();
    });
    auto bytes=root.encode();
    next.adopt(std::make_shared<const formats::Chunk>(std::move(root)),std::move(bytes));
    next.duplicateSegmentGuid_=id;
    return next;
}
bool Session::openSegmentIdentity(Document& document) {
    const auto entry=std::ranges::find_if(entries_,[&](const auto& member){return member.document.get()==&document;});
    if(entry==entries_.end()||document.kind()!=dm::Kind::segment)return false;
    auto distinct=distinctSegmentIdentity(*entry,document);
    if(distinct)document=std::move(*distinct);
    entry->segmentOpened=true;
    return distinct.has_value();
}
std::shared_ptr<Document> Session::saveSegmentCopy(Document& document,const std::filesystem::path& requested,
                                                  bool replaceExisting) {
    if(document.kind()!=dm::Kind::segment||document.path().empty()||
        std::ranges::none_of(entries_,[&](const auto& member){return member.document.get()==&document;}))
        throw std::runtime_error("Select a saved Segment in this Project");
    const auto absolute=std::filesystem::absolute(requested).lexically_normal();
    auto destination=std::filesystem::weakly_canonical(absolute.parent_path())/absolute.filename();
    if(sameFile(project_.path(),destination))
        throw std::runtime_error("The destination is the Project file");
    const auto member=std::ranges::find_if(entries_,[&](const auto& member){
        return member.document&&sameFile(member.document->path(),destination);
    });
    if(std::ranges::any_of(entries_,[&](const auto& entry){
        return !entry.document&&entry.reference&&
            resolveReference(project_.path(),entry.storedReference,mappings_).path==destination;
    }))throw std::runtime_error("Resolve this Project reference before replacing its file");
    if(replaceExisting){
        if(!std::filesystem::is_regular_file(std::filesystem::symlink_status(destination)))
            throw std::runtime_error("The file selected for replacement is unavailable");
        if(member!=entries_.end()&&member->document->path()!=destination&&
           std::filesystem::hard_link_count(destination)>1)
            throw std::runtime_error("Select the Project file directly to replace it");
        if(member!=entries_.end()&&member->document.get()==&document){
            saveDocument(document,document.path());
            return {};
        }
        if(member!=entries_.end()&&member->document->kind()!=dm::Kind::segment)
            throw std::runtime_error("The destination is a different type of Project document");
        if(member!=entries_.end()&&needsCoordinatedSave(*member->document))
            throw std::runtime_error("Save Project to commit the destination's related references first");
    }else if(member!=entries_.end()){
        throw std::runtime_error("The destination belongs to a file in this Project");
    }
    const bool local=!project_.path().empty()&&
        destination.parent_path()==std::filesystem::weakly_canonical(project_.path().parent_path());
    auto draft=synchronizedTriggerReferences(document);
    auto root=draft?draft->root():document.root();
    const auto sourceDirectory=std::filesystem::weakly_canonical(document.path().parent_path());
    if(sourceDirectory!=destination.parent_path())
        Document::rewriteReferenceFiles(root,[&](const auto&,const auto& stored){
            return rebaseRelativeReference(sourceDirectory,destination.parent_path(),stored);
        });
    auto bytes=root.encode();
    std::shared_ptr<Document> copy;
    std::optional<Document> updated;
    std::shared_ptr<const formats::Chunk> replacement;
    const bool existingMember=member!=entries_.end();
    const bool keepEditor=existingMember&&(member->segmentOpened||member->document->dirty());
    if(keepEditor)replacement=std::make_shared<const formats::Chunk>(std::move(root));
    else if(existingMember){
        updated.emplace(std::move(root));
        updated->projectFileId_=member->document->projectFileId_;
        updated->saveSerial_=member->document->saveSerial_;
        updated->revision_=member->document->revision_+1;
        updated->playbackRevision_=member->document->playbackRevision_+1;
        updated->recordSave(member->document->path(),bytes);
    }else if(local){
        copy=std::make_shared<Document>(std::move(root));
        copy->recordSave(destination,bytes);
        entries_.reserve(entries_.size()+1);
    }
    std::optional<formats::Bytes> savedAsCopy;
    if(replaceExisting&&document.current_!=document.saved_)savedAsCopy=document.bytes();
    formats::AtomicOutput output(destination);
    output.append(bytes);
    output.seal();
    if(replaceExisting){
        if(!std::filesystem::is_regular_file(std::filesystem::symlink_status(destination)))
            throw std::runtime_error("The file selected for replacement is unavailable");
        output.publish();
        document.savedAsCopy_=std::move(savedAsCopy);
        document.dirty_=false;
    }else output.publishNew();
    if(existingMember){
        member->segmentReplacement=std::move(replacement);
        member->inPlaceSavePending=true;
        if(keepEditor)return {};
        *member->document=std::move(*updated);
        return member->document;
    }
    if(copy){
        ProjectEntry entry;
        entry.document=copy;
        entry.observedSave=copy->saveSerial();
        entry.segmentCopyPending=true;
        entries_.push_back(std::move(entry));
    }
    return copy;
}
bool Session::reloadReplacedSegment(Document& document) {
    const auto entry=std::ranges::find_if(entries_,[&](const auto& member){return member.document.get()==&document;});
    if(entry==entries_.end()||!entry->segmentReplacement)return false;
    Document next(*entry->segmentReplacement);
    next.projectFileId_=document.projectFileId_;
    next.revision_=document.revision_+1;
    next.playbackRevision_=document.playbackRevision_+1;
    next.saveSerial_=document.saveSerial_;
    next.recordSave(document.path(),next.bytes());
    document=std::move(next);
    if(!entry->inPlaceSavePending)entry->observedSave=document.saveSerial();
    entry->segmentReplacement.reset();
    entry->segmentOpened=false;
    return true;
}
void Session::renameSegmentFile(Document& document,std::string filename) {
    const auto entry=std::ranges::find_if(entries_,[&](const auto& item){return item.document.get()==&document;});
    if(entry==entries_.end()||!entry->reference||document.kind()!=dm::Kind::segment||document.path().empty())
        throw std::runtime_error("Save the Segment in a Project before renaming its file");
    if(filename.empty()||filename=="."||filename==".."||filename.find_first_of("/\\:<>|?*\"")!=std::string::npos||
        std::ranges::any_of(filename,[](unsigned char c){return c<32;}))
        throw std::runtime_error("Enter a valid file name");
    const auto from=document.path();
    auto extension=from.extension().string();
    if(extension.empty())extension=dm::authoringExtension(document.kind());
    auto requested=std::filesystem::path(filename);
    const auto requestedExtension=requested.extension().string();
    const auto equalExtension=[](unsigned char a,unsigned char b){return std::tolower(a)==std::tolower(b);};
    if(requestedExtension.empty())requested+=extension;
    else if(!std::ranges::equal(extension,requestedExtension,equalExtension))
        throw std::runtime_error("Keep the "+extension+" extension");
    auto destination=from.parent_path()/requested;
    if(destination==from)return;
    if(std::ranges::any_of(entries_,[&](const auto& other){
        return other.document&&other.document.get()!=&document&&sameFile(other.document->path(),destination);
    })||sameFile(project_.path(),destination))
        throw std::runtime_error("A file already exists with this name: "+requested.string());
    if(!std::filesystem::is_regular_file(std::filesystem::symlink_status(from)))
        throw std::runtime_error("The Segment file is unavailable: "+from.filename().string());
    renameNewFile(from,destination);
    document.path_=std::move(destination);
    ++document.playbackRevision_;
    entry->renamePending=true;
}
bool Session::hasCommittedFileChanges() const {
    return std::ranges::any_of(entries_,hasCommittedFileChange);
}
void Session::saveFileChangesOnDiscard() {
    if(!hasCommittedFileChanges())return;
    auto savedProject=formats::Chunk::parse(project_.saved_);
    for(const auto& entry:entries_)if(hasCommittedFileChange(entry)){
        auto updated=entry;
        const auto& document=*entry.document;
        const auto savedDocument=entry.segmentReplacement?*entry.segmentReplacement:formats::Chunk::parse(document.saved_);
        updateReference(savedProject,updated,savedDocument,document.path(),project_.path(),document.path(),document.saveSerial());
    }
    formats::writeFileAtomic(project_.path(),savedProject.encode());
}
std::shared_ptr<Document> Session::segmentTriggerTarget(const Document& owner,const dm::SegmentTrigger& event) const {
    if(!event.reference||!event.issue.empty())return {};
    const auto& ref=*event.reference;
    const auto binding=owner.projectFileId()?ref.projectFileId():std::nullopt;
    const auto kind=event.itemFlags&dm::triggerMotif?dm::Kind::style:dm::Kind::segment;
    std::shared_ptr<Document> found;
    if(binding&&kind==dm::Kind::segment){
        if(owner.suspendedSegmentLinks_.contains(*binding))return {};
        for(const auto& entry:entries_){
            const auto& candidate=entry.document;
            if(!candidate||candidate->projectFileId()!=binding||candidate->kind()!=kind)continue;
            if(ref.identity&&identity(*candidate)!=ref.identity&&candidate->duplicateSegmentGuid_!=ref.identity)continue;
            if(found)return {};
            found=candidate;
        }
        for(const auto& reference:referenceProjects_)for(const auto& entry:reference->entries_){
            if(!entry.document||entry.document->projectFileId()!=binding||
               !matchesProjectSegmentBinding(ref,entry.document->snapshot()))continue;
            if(found)return {};
            found=entry.document;
        }
        if(found)return found;
    }
    std::optional<std::filesystem::path> filename;
    if(!ref.filename.empty()&&!owner.path().empty())
        filename=resolveReference(owner.path(),ref.filename).path;
    if(binding&&kind==dm::Kind::segment){
        int best=0;
        for(const auto& entry:entries_)if(entry.document){
            const auto score=projectSegmentMatch(filename,ref,entry.document->snapshot());
            if(score<0)return {};
            if(score>best){found=entry.document;best=score;}
            else if(score&&score==best)found.reset();
        }
        return found;
    }
    for(const auto& entry:entries_){
        const auto& candidate=entry.document;
        if(!candidate||candidate->kind()!=kind||(binding&&candidate->projectFileId()!=binding))continue;
        if(!binding&&ref.identity){
            if(identity(*candidate)!=ref.identity&&
               (!filename||candidate->path()!=filename||candidate->duplicateSegmentGuid_!=ref.identity))continue;
            if(filename&&!candidate->path().empty()&&candidate->path()!=filename)continue;
        }else if(!binding){
            if(!ref.filename.empty()){if(candidate->path()!=filename)continue;}
            else if(ref.name.empty()||candidate->name()!=ref.name)continue;
        }
        if(found)return {};
        found=candidate;
    }
    return found;
}
bool Session::attachReferenceProject(std::shared_ptr<const Session> reference) {
    if(!reference||reference.get()==this||reference->project_.path().empty()||
       sameFile(project_.path(),reference->project_.path())||
       std::ranges::any_of(referenceProjects_,[&](const auto& existing){
           return sameFile(existing->project_.path(),reference->project_.path());
       }))return false;
    referenceProjects_.push_back(std::move(reference));
    return true;
}
std::vector<Session::CrossProjectLink> Session::linksTo(const Session& reference) const {
    std::vector<CrossProjectLink> result;
    for(const auto& member:entries_){
        const auto& owner=member.document;
        if(!owner||owner->kind()!=dm::Kind::segment||!owner->projectFileId())continue;
        for(const auto& track:owner->segment().triggers)for(const auto& event:track.events){
            if(!event.reference||(event.itemFlags&dm::triggerMotif))continue;
            const auto id=event.reference->projectFileId();
            if(!id)continue;
            const auto target=segmentTriggerTarget(*owner,event);
            if(target&&std::ranges::any_of(reference.entries_,[&](const auto& entry){return entry.document==target;}))
                result.push_back({owner.get(),*id,target->path()});
        }
    }
    return result;
}
std::vector<std::filesystem::path> Session::filesLinkedFrom(const Session& reference) const {
    std::set<std::filesystem::path> files;
    for(const auto& link:linksTo(reference))files.insert(link.path);
    return {files.begin(),files.end()};
}
void Session::detachReferenceProject(const Session& reference) {
    const auto attached=std::ranges::find_if(referenceProjects_,[&](const auto& project){return project.get()==&reference;});
    if(attached==referenceProjects_.end())return;
    for(const auto& link:linksTo(reference))
        if(link.owner->suspendedSegmentLinks_.insert(link.fileId).second)++link.owner->playbackRevision_;
    referenceProjects_.erase(attached);
}
bool Session::resumeSegmentLink(Document& owner,const dm::SegmentTriggerReference& reference) {
    const auto id=reference.projectFileId();
    if(!id||!owner.suspendedSegmentLinks_.erase(*id))return false;
    ++owner.playbackRevision_;
    return true;
}
void Session::reopenSegmentLinks(Document& owner) {
    if(owner.suspendedSegmentLinks_.empty())return;
    owner.suspendedSegmentLinks_.clear();
    ++owner.playbackRevision_;
}
bool Session::declinedSegmentReference(const Document& owner,const dm::SegmentTriggerReference& reference) const {
    const auto entry=std::ranges::find_if(entries_,[&](const auto& item){return item.document.get()==&owner;});
    return entry!=entries_.end()&&std::ranges::find(entry->declinedSegmentReferences,reference)!=entry->declinedSegmentReferences.end();
}
void Session::declineSegmentReference(const Document& owner,const dm::SegmentTriggerReference& reference) {
    const auto entry=std::ranges::find_if(entries_,[&](const auto& item){return item.document.get()==&owner;});
    if(entry!=entries_.end()&&std::ranges::find(entry->declinedSegmentReferences,reference)==entry->declinedSegmentReferences.end())
        entry->declinedSegmentReferences.push_back(reference);
}
dm::SegmentTriggerReference Session::segmentTriggerReferenceFor(const Document& owner,
    const Document& target,dm::SegmentTriggerReference reference) const {
    reference.identity=identity(target);
    if(target.duplicateSegmentGuid_&&target.dirty()&&!target.saved_.empty()&&
       dm::objectIdentity(formats::Chunk::parse(target.saved_))==target.duplicateSegmentGuid_)
        reference.identity=target.duplicateSegmentGuid_;
    reference.name=target.name();
    const bool external=std::ranges::any_of(referenceProjects_,[&](const auto& project){
        return std::ranges::any_of(project->entries_,[&](const auto& entry){return entry.document.get()==&target;});
    });
    if(external)reference.filename=target.path().filename().generic_string();
    else if(!target.path().empty()&&!owner.path().empty()&&
       resolveReference(owner.path(),reference.filename).path!=target.path()){
        if(std::filesystem::path(reference.filename).is_absolute())reference.filename=target.path().generic_string();
        else reference.filename=target.path().lexically_relative(owner.path().parent_path()).generic_string();
    }
    if(owner.projectFileId()&&target.projectFileId()){
        if(reference.projectAssociation.size()<32)reference.projectAssociation.resize(32);
        formats::putGuid(reference.projectAssociation,0,*target.projectFileId());
    }else reference.projectAssociation.clear();
    return reference;
}
std::optional<Document> Session::synchronizedTriggerReferences(const Document& document) const {
    if(document.kind()!=dm::Kind::segment)return {};
    std::optional<formats::Chunk> next;
    bool cleared=false;
    for(const auto& track:document.segment().triggers)for(std::size_t index=0;index<track.events.size();++index){
        auto event=track.events[index];
        if(event.itemFlags&dm::triggerMotif||!event.reference||!event.issue.empty())continue;
        const auto target=segmentTriggerTarget(document,event);
        const auto previous=*event.reference;
        if(document.projectFileId()&&previous.projectFileId()){
            if(target){
                auto resolved=segmentTriggerReferenceFor(document,*target,previous);
                // An unchanged reference may carry a Producer association
                // from a Project other than the one that now owns this file.
                if(resolved.identity!=previous.identity||resolved.filename!=previous.filename||resolved.name!=previous.name)
                    event.reference=std::move(resolved);
            }
            else if(document.suspendedSegmentLinks_.contains(*previous.projectFileId())||
                    declinedSegmentReference(document,previous)){event.reference.reset();cleared=true;}
            if(event.reference!=previous){
                if(!next)next=document.root();
                dm::setSegmentTrigger(*next,track.index,index,event);
            }
            continue;
        }
        if(!target)continue;
        auto& reference=*event.reference;
        const auto name=reference.name.empty()?reference.name:target->name();
        auto filename=reference.filename;
        if(!filename.empty()&&!target->path().empty()&&!document.path().empty()&&
            resolveReference(document.path(),filename).path!=target->path()){
            if(std::filesystem::path(filename).is_absolute())filename=target->path().generic_string();
            else {
                const auto relative=target->path().lexically_relative(document.path().parent_path());
                if(!relative.empty())filename=relative.generic_string();
            }
        }
        if(reference.name!=name||reference.filename!=filename){
            reference.name=name;
            reference.filename=std::move(filename);
            if(!next)next=document.root();
            dm::setSegmentTrigger(*next,track.index,index,event);
        }
    }
    if(!next)return {};
    auto updated=document;
    if(cleared)updated.apply("Clear Missing Segment References",[&](auto& root){root=std::move(*next);});
    else {
        auto bytes=next->encode();
        updated.adopt(std::make_shared<const formats::Chunk>(std::move(*next)),std::move(bytes),false);
    }
    return updated;
}
void Session::saveDocument(Document& document,const std::filesystem::path& destination,Document::FilePublisher publish) {
    const auto owns=[&](const auto& entry){return entry.document.get()==&document;};
    const auto entry=std::find_if(entries_.begin(),entries_.end(),owns);
    if(entry==entries_.end())throw std::runtime_error("The document is no longer in this Project");
    if(needsCoordinatedSave(document))throw std::runtime_error("Save Project to commit the related references first");
    if(sameFile(project_.path(),destination)||std::any_of(entries_.begin(),entries_.end(),[&](const auto& entry){
        return entry.document&&!owns(entry)&&sameFile(entry.document->path(),destination);
    }))throw std::runtime_error("The destination belongs to another file in this Project");
    if(document.path().empty()){document.save(destination,publish);return;}
    const auto from=std::filesystem::weakly_canonical(document.path());
    const auto absolute=std::filesystem::absolute(destination).lexically_normal();
    const auto to=std::filesystem::weakly_canonical(absolute.parent_path())/absolute.filename();
    if(from==to){
        // An existing reference remains valid after an in-place save. Its
        // metadata can be refreshed independently of the other child edits.
        const bool inPlace=(entry->reference||entry->segmentCopyPending)&&
            (entry->inPlaceSavePending||entry->observedSave==document.saveSerial());
        const bool pendingWave=inPlace&&document.kind()==dm::Kind::wave&&!document.dirty();
        auto next=synchronizedTriggerReferences(document);
        if(auto distinct=distinctSegmentIdentity(*entry,next?*next:document))next=std::move(distinct);
        if(next){
            next->save(destination,publish);
            document=std::move(*next);
        }else document.save(destination,publish);
        entry->segmentReplacement.reset();
        entry->inPlaceSavePending=inPlace;
        entry->waveSavePending=pendingWave;
        return;
    }

    const auto id=identity(document);
    const auto rewrite=[&](const Document& owner,const formats::Chunk& ref,const std::string& stored){
        const auto& header=ref.find("refh")->data;
        if(formats::readGuid(header,0)!=dm::objectClass(document.kind()))return stored;
        if(formats::read32(header,16)&1u){
            const auto* refId=ref.find("guid");
            if(!refId||refId->data.size()!=16||formats::readGuid(refId->data,0)!=id)return stored;
        }
        const auto original=resolveReference(owner.path(),stored);
        if(original.path!=from)return stored;
        if(std::filesystem::path(stored).is_absolute())return to.generic_string();
        const auto base=std::filesystem::weakly_canonical(owner.path().parent_path());
        auto relative=to.lexically_relative(base).generic_string();
        if(relative.empty())throw std::runtime_error("Cannot update reference to "+to.string());
        std::replace(relative.begin(),relative.end(),'/','\\');
        return relative;
    };
    // Prepare all live and historical references before publishing the copy.
    // The old Project and its children still point to the old file on disk.
    auto checkpoints=relocatedCheckpoints_;
    std::vector<std::pair<Document*,Document>> peers;
    for(const auto& entry:entries_)if(entry.document&&!owns(entry)&&!entry.document->path().empty()){
        auto& peer=*entry.document;
        const auto transform=[&](const auto& ref,const auto& stored){return rewrite(peer,ref,stored);};
        auto updated=peer;
        const bool rewritten=updated.rewriteReferenceFiles(transform);
        const auto existing=checkpoints.find(&peer);
        auto saved=existing==checkpoints.end()?peer.saved_:existing->second;
        const bool checkpointChanged=Document::rewriteReferenceFiles(saved,transform);
        if(peer.revision()!=updated.revision()||checkpointChanged)checkpoints.insert_or_assign(&peer,std::move(saved));
        if(rewritten)peers.emplace_back(&peer,std::move(updated));
    }
    auto next=document;
    next.rewriteReferenceFiles([&](const auto& ref,const auto& stored){return rewrite(document,ref,stored);});
    if(auto synchronized=synchronizedTriggerReferences(next))next=std::move(*synchronized);
    next.save(destination,publish);
    document=std::move(next);
    entry->inPlaceSavePending=false;
    entry->waveSavePending=false;
    entry->segmentReplacement.reset();
    for(auto& [peer,updated]:peers)*peer=std::move(updated);
    relocatedCheckpoints_.swap(checkpoints);
}
void Session::discardDocumentChanges(Document& document) {
    const auto entry=std::find_if(entries_.begin(),entries_.end(),[&](const auto& item){return item.document.get()==&document;});
    if(entry==entries_.end())throw std::runtime_error("The document is no longer in this Project");
    if(document.path().empty()){
        pendingIdentityDocuments_.erase(&document);
        relocatedCheckpoints_.erase(&document);
        std::erase_if(documentAliases_,[&](const auto& alias){return alias.second==&document;});
        entries_.erase(entry);
        return;
    }
    if(!document.dirty())return;
    auto next=document;
    const auto checkpoint=relocatedCheckpoints_.find(&document);
    const auto& saved=checkpoint==relocatedCheckpoints_.end()?document.saved_:checkpoint->second;
    auto root=std::make_shared<const formats::Chunk>(formats::Chunk::parse(saved));
    Document::validate(*root);
    next.adopt(std::move(root),saved);
    producer_document_history_clear(&next.history_.storage);
    next.waveCloneFrames_=0;
    if(next.duplicateSegmentGuid_&&identity(next)==next.duplicateSegmentGuid_){
        next.duplicateSegmentGuid_.reset();
        entry->segmentOpened=false;
        document=std::move(next);
        return;
    }
    commitEdit(document,std::move(next));
}
bool Session::restoreHistory(Document& document,bool redo) {
    if(documentAliases_.empty()||!std::any_of(entries_.begin(),entries_.end(),
        [&](const auto& entry){return entry.document.get()==&document;}))
        return redo?document.redo():document.undo();
    if(!(redo?document.canRedo():document.canUndo()))return false;
    auto next=document;
    if(!(redo?next.redo():next.undo()))return false;
    commitEdit(document,std::move(next));
    return true;
}
std::shared_ptr<Document> Session::segmentForGuid(const formats::Guid& id) const {
    const auto alias=documentAliases_.find(id);
    for(const auto& e:entries_)if(e.document&&e.document->kind()==dm::Kind::segment&&
        ((alias!=documentAliases_.end()&&alias->second==e.document.get())||dm::objectIdentity(e.document->root())==id))
        return e.document;
    return {};
}
bool Session::setPlaybackBookmarks(const std::vector<dm::PlaybackBookmark>& bookmarks) {
    return project_.apply("Edit Playback Bookmarks",[&](auto& root){dm::setPlaybackBookmarks(root,bookmarks);});
}
bool Session::setPluginInstrumentState(formats::Bytes state){
    return project_.apply("Plug-in Instruments",[&](auto& root){
        if(state.empty())std::erase_if(root.children,[](const auto& chunk){return chunk.id=="pvst";});
        else if(auto* chunk=root.find("pvst"))chunk->data=std::move(state);
        else root.children.push_back(formats::leaf("pvst",std::move(state)));
    });
}
void Session::setPluginInstrumentStateAndAddControllerLane(formats::Bytes state,Document& segment,
    std::size_t track,std::uint32_t channel,music::Controller controller){
    if(segment.kind()!=dm::Kind::segment||
        !std::ranges::any_of(entries_,[&](const auto& entry){return entry.document.get()==&segment;}))
        throw std::runtime_error("The Sequence Part is no longer in this Project.");
    auto candidate=segment;
    const bool changed=candidate.apply("Add CC Track",[&](auto& root){
        dm::addSequenceControllerLane(root,track,channel,controller);
    });
    // Complete both edits before publishing the lane.
    static_assert(std::is_nothrow_move_assignable_v<Document>);
    setPluginInstrumentState(std::move(state));
    if(changed)segment=std::move(candidate);
}
bool Session::setPChannelName(std::uint32_t channel,const std::string& name) {
    return project_.apply("PChannel Name",[&](auto& root){dm::setProjectPChannelName(root,channel,name);});
}
void Session::commitEdit(Document& document,Document next) {
    const auto kind=document.kind();
    const bool editableIdentity=kind==dm::Kind::segment||kind==dm::Kind::toolGraph;
    const auto before=editableIdentity?dm::objectIdentity(document.root()):std::nullopt;
    const auto after=editableIdentity?dm::objectIdentity(next.root()):std::nullopt;
    const bool changed=before!=after;
    auto aliases=documentAliases_;
    if(changed){
        if(after){
            for(const auto& e:entries_)if(e.document&&e.document.get()!=&document&&identity(*e.document)==after)
                throw std::runtime_error("Another Project document already has this GUID");
            const auto reserved=aliases.find(*after);
            if(reserved!=aliases.end()&&reserved->second!=&document)
                throw std::runtime_error("This GUID is retained by another document's history");
            aliases.insert_or_assign(*after,&document);
        }
        if(before)aliases.insert_or_assign(*before,&document);
    }
    const auto replace=[&](const formats::Guid& id,dm::Kind referenceKind)->std::optional<formats::Guid>{
        const auto it=aliases.find(id);
        if(it==aliases.end()||it->second->kind()!=referenceKind)return {};
        const auto destination=it->second==&document?after:dm::objectIdentity(it->second->root());
        if(!destination&&changed&&it->second==&document)
            throw std::runtime_error("Remove references to this "+dm::kindName(kind)+" before restoring its missing GUID");
        return destination==id?std::nullopt:destination;
    };
    if(auto root=rewrittenLinks(next.root(),replace)){
        Document::validate(*root);
        auto bytes=root->encode();
        next.adopt(std::make_shared<const formats::Chunk>(std::move(*root)),std::move(bytes));
    }
    std::shared_ptr<const formats::Chunk> projectRoot;
    formats::Bytes projectBytes;
    if(changed)if(const auto* project=project_.root().find("LIST","proj"))
        if(const auto* bookmarks=project->find("LIST","pbmk"))
            if(const auto* version=bookmarks->find("bmvr");version&&
                (version->data==formats::Bytes{1,0}||version->data==formats::Bytes{2,0}))
                if(auto updated=rewrittenLinks(*bookmarks,replace)){
                    auto root=project_.root();
                    *root.find("LIST","proj")->find("LIST","pbmk")=std::move(*updated);
                    projectBytes=root.encode();
                    projectRoot=std::make_shared<const formats::Chunk>(std::move(root));
                }
    struct Replacement {
        Document& document;
        std::shared_ptr<const formats::Chunk> root;
        formats::Bytes bytes;
    };
    std::vector<Replacement> peers;
    if(changed)for(const auto& e:entries_)if(e.document&&e.document.get()!=&document)
        if(auto root=rewrittenLinks(e.document->root(),replace)){
            Document::validate(*root);
            auto bytes=root->encode();
            peers.push_back({*e.document,std::make_shared<const formats::Chunk>(std::move(*root)),std::move(bytes)});
        }
    auto pending=pendingIdentityDocuments_;
    if(changed){
        pending.insert(&document);
        for(const auto& peer:peers)pending.insert(&peer.document);
    }
    if(!next.dirty())pending.erase(&document);
    document=std::move(next);
    for(auto& peer:peers){
        peer.document.adopt(std::move(peer.root),std::move(peer.bytes));
        if(!peer.document.dirty())pending.erase(&peer.document);
    }
    if(projectRoot)project_.adopt(std::move(projectRoot),std::move(projectBytes));
    documentAliases_.swap(aliases);
    pendingIdentityDocuments_.swap(pending);
}
bool Session::dirty() const {
    if(project_.dirty())return true;
    return std::any_of(entries_.begin(),entries_.end(),[](const auto& e) {
        return e.document&&(e.document->dirty()||hasCommittedFileChange(e)||!e.reference||e.observedSave!=e.document->saveSerial());
    });
}
void Session::duplicateProject(const std::filesystem::path& requested) const {
    namespace fs=std::filesystem;
    const auto destination=fs::absolute(requested).lexically_normal();
    const auto folder=destination.parent_path();
    if(fs::exists(fs::symlink_status(folder)))throw std::runtime_error("Choose a new folder for the Project copy");
    const auto sourceFolder=project_.path().empty()?fs::path{}:fs::weakly_canonical(project_.path().parent_path());
    std::map<fs::path,fs::path> copiedPaths;
    std::set<fs::path> occupied{destination.filename()};
    std::vector<fs::path> copies;
    for(const auto& entry:entries_){
        if(!entry.document)throw std::runtime_error("Resolve missing Project files before duplicating the Project");
        const auto& document=*entry.document;
        const auto source=document.path().empty()?fs::path{}:fs::weakly_canonical(document.path());
        auto relative=source.lexically_relative(sourceFolder);
        if(relative.empty()||*relative.begin()=="..")relative=source.filename();
        if(relative.empty())relative=safeStem(document.name())+dm::authoringExtension(document.kind());
        const auto base=relative;
        for(unsigned suffix=2;!occupied.insert(relative).second;++suffix)
            relative=base.parent_path()/(base.stem().string()+" "+std::to_string(suffix)+base.extension().string());
        if(!source.empty())copiedPaths.emplace(source,folder/relative);
        copies.push_back(std::move(relative));
    }

    auto pattern=(folder.parent_path()/".producer-duplicate-XXXXXX").string();
    if(!::mkdtemp(pattern.data()))throw std::system_error(errno,std::generic_category(),"Create Project copy staging directory");
    const fs::path staging(pattern);
    try{
        auto root=project_.root();
        if(auto* info=root.find("LIST","proj"))if(auto* id=info->find("pjct"))
            formats::putGuid(id->data,2,dm::newGuid());
        if(!sourceFolder.empty())
            for(const auto& child:fs::directory_iterator(sourceFolder))
                if(child.is_directory()&&!child.is_symlink()&&!child.path().filename().string().starts_with('.'))
                    fs::create_directory(staging/child.path().filename());
        std::map<fs::path,fs::path> copiedPrograms;
        const auto copyProgram=[&](const std::string& stored){
            if(sourceFolder.empty()||fs::path(stored).is_absolute())return stored;
            const auto source=fs::weakly_canonical(resolveHalionProgramPath(project_.path(),stored));
            if(const auto found=copiedPrograms.find(source);found!=copiedPrograms.end())
                return found->second.generic_string();
            auto relative=source.lexically_relative(sourceFolder);
            if(!within(source,sourceFolder)){
                const auto external=source.lexically_relative(fs::weakly_canonical(folder));
                return external.empty()?source.string():external.generic_string();
            }
            if(!fs::is_regular_file(source))return relative.generic_string();
            const auto base=relative;
            for(unsigned suffix=2;!occupied.insert(relative).second;++suffix)
                relative=base.parent_path()/(base.stem().string()+" "+std::to_string(suffix)+base.extension().string());
            const auto target=staging/relative;
            fs::create_directories(target.parent_path());
            fs::copy_file(source,target);
            copiedPrograms.emplace(source,relative);
            return relative.generic_string();
        };
        for(std::size_t i=0;i<entries_.size();++i){
            auto entry=entries_[i];
            const auto& original=*entry.document;
            const auto synchronized=synchronizedTriggerReferences(original);
            auto content=synchronized?synchronized->root():original.root();
            const auto copy=staging/copies[i];
            const auto base=(folder/copies[i]).parent_path();
            if(!original.path().empty())Document::rewriteReferenceFiles(content,[&](const auto&,const auto& stored){
                const auto source=resolveReference(original.path(),stored,mappings_).path;
                if(source)if(const auto found=copiedPaths.find(*source);found!=copiedPaths.end())
                    return found->second.lexically_relative(base).generic_string();
                return rebaseRelativeReference(original.path().parent_path(),base,stored);
            });
            dm::rewriteHalionProgramFiles(content,copyProgram);
            fs::create_directories(copy.parent_path());
            if(fs::exists(copy))throw std::runtime_error("Project copy contains conflicting file names");
            auto document=Document(std::move(content));
            if(auto normalized=document.normalizedForSave())document=std::move(*normalized);
            StagedFile output(copy,document.bytes());
            output.output.publishNew();
            updateReference(root,entry,document.root(),copy,staging/destination.filename(),copy,0);
        }
        {
            StagedFile output(staging/destination.filename(),root.encode());
            output.output.publishNew();
        }
#if defined(__APPLE__)
        renameNewFile(staging,folder);
#else
        if(!fs::create_directory(folder))throw std::runtime_error("Choose a new folder for the Project copy");
        try{fs::rename(staging,folder);}
        catch(...){std::error_code ignored;fs::remove(folder,ignored);throw;}
#endif
    }catch(...){
        std::error_code ignored;
        fs::remove_all(staging,ignored);
        throw;
    }
}
void Session::save(const std::filesystem::path& requested) {
    const auto output=std::filesystem::absolute(requested).lexically_normal();
    const bool moving=!project_.path().empty()&&project_.path().parent_path()!=output.parent_path()&&
        std::filesystem::weakly_canonical(project_.path().parent_path())!=std::filesystem::weakly_canonical(output.parent_path());
    if(moving)for(const auto& entry:entries_)if(!entry.document)
        throw std::runtime_error("Resolve missing references before saving Project in another directory");
    // Rebasing a Project-relative Program changes its child RIFF bytes.
    // Keep the original Project and its children usable after Save As.
    const bool copyChildren=moving&&std::ranges::any_of(entries_,[](const auto& entry){
        const auto& document=*entry.document;
        return dm::hasRelativeHalionProgramFiles(document.root())||
            (document.dirty()&&!document.saved_.empty()&&dm::hasRelativeHalionProgramFiles(formats::Chunk::parse(document.saved_)));
    });
    // Preflight all destinations and identities before writing any child.
    std::set<std::filesystem::path> occupied{output};std::vector<std::filesystem::path> destinations(entries_.size());
    for(std::size_t i=0;i<entries_.size();++i)if(const auto& document=entries_[i].document) {
        if(!identity(*document))throw std::runtime_error("Save Project requires a document identity");
        auto destination=document->path();
        if(destination.empty()||copyChildren) {
            const auto stem=destination.empty()?safeStem(document->name()):destination.stem().string();
            const auto extension=destination.empty()?dm::authoringExtension(document->kind()):destination.extension().string();
            const auto directory=copyChildren||entries_[i].draftDirectory.empty()?output.parent_path():entries_[i].draftDirectory;
            if(!std::filesystem::is_directory(directory))throw std::runtime_error("The selected Project folder is unavailable");
            destination=directory/(stem+extension);unsigned suffix=2;
            while(occupied.contains(destination)||std::filesystem::exists(std::filesystem::symlink_status(destination)))
                destination=directory/(stem+" "+std::to_string(suffix++)+extension);
        }
        destination=std::filesystem::absolute(destination).lexically_normal();
        if(!occupied.insert(destination).second)throw std::runtime_error("Project and child destinations overlap");
        destinations[i]=destination;
    }
    saveProjectFiles(output,moving,destinations,{},copyChildren);
}
bool Session::canSaveSelectedDocuments() const {
    if(project_.path().empty()||project_.dirty()||needsCoordinatedSave())
        return false;
    return std::ranges::all_of(entries_,[](const auto& entry){
        return !entry.document||((entry.reference||entry.segmentCopyPending)&&!entry.document->path().empty()&&
            (entry.observedSave==entry.document->saveSerial()||entry.inPlaceSavePending));
    });
}
void Session::saveSelectedDocuments(std::span<const Document* const> selected) {
    if(selected.empty()&&!hasCommittedFileChanges())return;
    if(!canSaveSelectedDocuments())
        throw std::runtime_error("Save Project to commit its pending changes together");
    std::vector<std::filesystem::path> destinations(entries_.size());
    std::set<const Document*> owned;
    std::set<std::filesystem::path> occupied{project_.path()};
    for(std::size_t i=0;i<entries_.size();++i){
        const auto& entry=entries_[i];
        if(!entry.document)continue;
        const auto& document=*entry.document;
        if(!identity(document))throw std::runtime_error("Save Project requires a document identity");
        destinations[i]=document.path();
        if(!occupied.insert(destinations[i]).second)
            throw std::runtime_error("Project and child destinations overlap");
        owned.insert(&document);
    }
    for(const auto* document:selected)
        if(!owned.contains(document))throw std::runtime_error("The document is no longer in this Project");
    saveProjectFiles(project_.path(),false,destinations,selected);
}
void Session::saveProjectFiles(const std::filesystem::path& output,bool moving,
    const std::vector<std::filesystem::path>& destinations,std::optional<std::span<const Document* const>> selected,
    bool copyChildren) {
    namespace fs=std::filesystem;
    std::vector<std::unique_ptr<StagedFile>> staged(entries_.size());
    std::vector<std::optional<Document>> prepared(entries_.size());
    std::map<fs::path,fs::path> copied;
    if(copyChildren)for(std::size_t i=0;i<entries_.size();++i){
        const auto& path=entries_[i].document->path();
        if(!path.empty())copied.emplace(fs::weakly_canonical(path),destinations[i]);
    }
    const auto rebaseProgram=[&](const std::string& stored){
        if(fs::path(stored).is_absolute())return stored;
        const auto target=fs::weakly_canonical(resolveHalionProgramPath(project_.path(),stored));
        const auto relative=target.lexically_relative(fs::weakly_canonical(output.parent_path()));
        return relative.empty()?target.string():relative.generic_string();
    };
    for(std::size_t i=0;i<entries_.size();++i){
        const auto& entry=entries_[i];
        const auto& document=entry.document;
        if(!document)continue;
        const bool requested=selected&&std::ranges::find(*selected,document.get())!=selected->end();
        const bool changed=document->dirty()||document->path().empty();
        if(selected&&!requested)continue;
        const auto stageChild=changed||copyChildren||!entry.declinedSegmentReferences.empty()||
            !document->suspendedSegmentLinks_.empty()||(requested&&entry.waveSavePending);
        if(stageChild)
            prepared[i]=synchronizedTriggerReferences(*document);
        const bool publishChild=changed||copyChildren||prepared[i]||(stageChild&&entry.waveSavePending);
        if(moving){
            if(!prepared[i])prepared[i]=*document;
            const bool rewritten=prepared[i]->rewriteCurrentAndHistory([&](auto& root){
                return dm::rewriteHalionProgramFiles(root,rebaseProgram);
            });
            if(!rewritten&&!publishChild)prepared[i].reset();
        }
        if(!publishChild)continue;
        if(project_.path().empty()&&document->path().empty()){
            if(!prepared[i])prepared[i]=*document;
            prepared[i]->rewriteCurrentAndHistory([&](auto& root){
                return dm::rewriteHalionProgramFiles(root,[&](const auto& stored){
                    return fs::path(stored).is_absolute()?storeHalionProgramPath(output,stored):stored;
                });
            });
        }
        if(auto distinct=distinctSegmentIdentity(entry,prepared[i]?*prepared[i]:*document))prepared[i]=std::move(distinct);
        if(copyChildren&&!document->path().empty()){
            const auto base=destinations[i].parent_path();
            prepared[i]->rewriteReferenceFiles([&](const auto&,const auto& stored){
                const auto source=resolveReference(document->path(),stored,mappings_).path;
                if(source)if(const auto found=copied.find(*source);found!=copied.end())
                    return found->second.lexically_relative(base).generic_string();
                return rebaseRelativeReference(document->path().parent_path(),base,stored);
            });
        }
        if(auto normalized=(prepared[i]?*prepared[i]:*document).normalizedForSave())prepared[i]=std::move(normalized);
        staged[i]=std::make_unique<StagedFile>(destinations[i],prepared[i]?prepared[i]->bytes():document->bytes());
    }

    auto next=project_;
    auto updated=entries_;
    next.apply("Update Project references",[&](auto& root){
        for(std::size_t i=0;i<updated.size();++i){
            auto& entry=updated[i];
            if(!entry.document)continue;
            const auto serial=entry.document->saveSerial()+(staged[i]?1u:0u);
            if(entry.reference&&entry.observedSave==serial&&!moving&&!entry.renamePending&&
               !(entry.segmentReplacement&&entry.inPlaceSavePending))continue;
            const auto metadata=staged[i]?std::filesystem::path(staged[i]->output.stagedPath()):destinations[i];
            if(!staged[i]&&entry.segmentReplacement){
                updateReference(root,entry,*entry.segmentReplacement,destinations[i],output,metadata,serial);
            }else if(!staged[i]&&(entry.document->dirty()||entry.document->savedAsCopy_)){
                const auto savedRoot=formats::Chunk::parse(entry.document->saved_);
                updateReference(root,entry,savedRoot,destinations[i],output,metadata,serial);
            }else updateReference(root,entry,prepared[i]?prepared[i]->root():entry.document->root(),destinations[i],output,metadata,serial);
        }
    });
    if(moving){
        const auto from=std::filesystem::weakly_canonical(project_.path().parent_path());
        const auto to=std::filesystem::weakly_canonical(output.parent_path());
        if(from!=to)next.rewriteReferenceFiles([&](const auto&,const auto& stored){
            return rebaseRelativeReference(from,to,stored);
        });
    }
    StagedFile projectFile(output,next.bytes());
    const auto references=dm::inspectProject(next.root()).references;
    if(!copyChildren)for(const auto& file:staged)if(file)file->prepareBackup();
    try{
        for(const auto& file:staged)if(file)file->publish(copyChildren);
        projectFile.publish();
    }catch(const std::exception& failure){
        std::string recovery;
        for(auto it=staged.rbegin();it!=staged.rend();++it)if(*it)
            if(const auto error=(*it)->rollback()){
                const auto& file=**it;
                recovery+="\n"+file.destination.string()+": "+error.message();
                if(!file.backupDir.empty())recovery+=" (backup: "+file.backupDir.string()+"/original)";
            }
        if(!recovery.empty())throw std::runtime_error(std::string(failure.what())+"\nProject rollback failed:"+recovery);
        throw;
    }
    for(std::size_t i=0;i<staged.size();++i){
        auto& entry=updated[i];
        if(!entry.document)continue;
        if(prepared[i])*entry.document=std::move(*prepared[i]);
        if(auto& file=staged[i]){
            entry.document->recordSave(std::move(file->destination),std::move(file->bytes));
            entry.segmentReplacement.reset();
        }
        if(const auto ref=std::ranges::find(references,entry.reference.value(),&dm::ProjectReference::child);ref!=references.end())
            entry.document->projectFileId_=ref->fileId;
    }
    next.recordSave(std::move(projectFile.destination),std::move(projectFile.bytes));
    project_=std::move(next);
    entries_=std::move(updated);
    pendingIdentityDocuments_.clear();
    relocatedCheckpoints_.clear();
}
}
