#include <producer/project/document.h>
#include <producer/project/references.h>
#include <producer/formats/project.h>
#include <producer/formats/wave_track.h>
#include <producer/formats/wave_edit.h>
#include <producer/formats/style.h>
#include <producer/formats/audio_path.h>
#include <producer/formats/container.h>
#include <producer/formats/tool_graph.h>
#include <producer/formats/script.h>

#include <algorithm>
#include <stdexcept>

namespace producer::project {
namespace {
void initializeLoadedEchoTracks(formats::Chunk& root) {
    namespace dm=formats::directmusic;
    if(dm::kind(root)!=dm::Kind::segment)return;
    auto* tracks=root.find("LIST","trkl");
    if(!tracks)return;
    for(std::size_t index=0;index<tracks->children.size();++index){
        auto& track=tracks->children[index];
        const auto* header=track.find("trkh");
        const auto* flags=track.find("trkx");
        if(!header||header->data.size()<16||formats::readGuid(header->data,0)!=dm::paramTrackIdentity)continue;
        const auto parameter=dm::inspectParamTrack(track,index);
        dm::sortReferenceEchoCurvesByStart(track,parameter);
        if(!flags||flags->data.size()<4||formats::read32(flags->data,0)!=dm::trackClockTime)continue;
        const bool nativeEcho=parameter.issue.empty()&&!parameter.objects.empty()&&
            std::ranges::all_of(parameter.objects,[](const auto& object){
                return !object.parameters.empty()&&std::ranges::all_of(object.parameters,[&](const auto& lane){
                    return dm::echoParameter(object.target,lane);
                });
            });
        // Legacy Echo tracks re-enable playback when the document is loaded from disk.
        if(nativeEcho)dm::setTrackFlag(root,index,dm::trackPlayEnabled,true);
    }
}
}

bool Document::rewriteReferenceFiles(formats::Chunk& root,const ReferenceFileTransform& transform) {
    bool changed=false;
    for(auto& child:root.children){
        if(child.id=="LIST"&&child.type=="DMRF"){
            const auto* header=child.find("refh");
            auto* file=child.find("file");
            if(!file||!header||header->data.size()<20)continue;
            // External Script source also uses DMRF, with an empty class GUID.
            if((formats::read32(header->data,16)&16u)==0&&
                !(root.type=="DMSC"&&formats::readGuid(header->data,0)==formats::Guid{}))continue;
            const auto original=formats::decodeUtf16le(file->data);
            const auto relative=transform(child,original);
            if(relative!=original){file->data=formats::utf16le(relative);changed=true;}
        }else if(child.container())changed|=rewriteReferenceFiles(child,transform);
    }
    return changed;
}
bool Document::rewriteReferenceFiles(formats::Bytes& bytes,const ReferenceFileTransform& transform) {
    if(bytes.empty())return false;
    auto root=formats::Chunk::parse(bytes);
    if(!rewriteReferenceFiles(root,transform))return false;
    bytes=root.encode();
    return true;
}
bool Document::rewriteReferenceFiles(const ReferenceFileTransform& transform) {
    auto root=*root_;
    bool changed=rewriteReferenceFiles(root,transform);
    if(changed){
        validate(root);
        auto bytes=root.encode();
        adopt(std::make_shared<const formats::Chunk>(std::move(root)),std::move(bytes));
    }
    for(auto* history:{&undo_,&redo_})for(auto& entry:*history)changed|=rewriteReferenceFiles(entry.bytes,transform);
    return changed;
}
void Document::validate(const formats::Chunk& root) {
    const auto type = formats::directmusic::kind(root);
    if (type == formats::directmusic::Kind::unknown) throw std::runtime_error("Unsupported Producer document form: " + root.type);
    std::optional<formats::directmusic::SegmentView> segment;
    if (type == formats::directmusic::Kind::segment) {segment=formats::directmusic::inspectSegment(root);(void)formats::directmusic::inspectWaveItems(root);}
    if (type == formats::directmusic::Kind::project) (void)formats::directmusic::inspectProject(root);
    if (type == formats::directmusic::Kind::band) (void)formats::directmusic::inspectBand(root);
    if (type == formats::directmusic::Kind::style) (void)formats::directmusic::inspectStyle(root);
    if (type == formats::directmusic::Kind::chordMap) (void)formats::directmusic::inspectChordMap(root);
    if (type == formats::directmusic::Kind::audioPath) (void)formats::directmusic::inspectAudioPath(root);
    if (type == formats::directmusic::Kind::container) (void)formats::directmusic::inspectContainer(root);
    if (type == formats::directmusic::Kind::toolGraph) (void)formats::directmusic::inspectToolGraph(root);
    if (type == formats::directmusic::Kind::script) (void)formats::directmusic::inspectScript(root);
    // Validate text that current editors actually read. An embedded AudioPath
    // is opaque here: its unedited metadata must not prevent Segment editing.
    (void)formats::directmusic::documentName(root);
    if(type==formats::directmusic::Kind::segment)for(const auto* field:{"UART","USBJ","UCOP","UCMT"})
        (void)formats::directmusic::segmentInfo(root,field);
    const auto validateText=[](auto&& self,const formats::Chunk& chunk)->void {
        const auto kind=formats::directmusic::kind(chunk);
        if(kind==formats::directmusic::Kind::band) {
            (void)formats::directmusic::documentName(chunk);
        }
        for(const auto& child:chunk.children)self(self,child);
    };
    if(type==formats::directmusic::Kind::segment) {
        const auto* tracks=root.find("LIST","trkl");
        for(const auto& track:segment->tracks)if(track.classId==0xd2ac2894)validateText(validateText,tracks->children.at(track.index));
    }
}
Document::Document(formats::Chunk root, bool newlyCreated) {
    formats::directmusic::normalizeTimeSignatureRecords(root);
    root_=std::make_shared<const formats::Chunk>(std::move(root));
    validate(*root_);
    current_ = root_->encode();
    if (!newlyCreated) saved_ = current_;
    dirty_ = current_ != saved_;
}
Document Document::load(const std::filesystem::path& path) {
    auto root=formats::Chunk::parse(formats::readFile(path));
    initializeLoadedEchoTracks(root);
    Document result(std::move(root));
    result.path_ = std::filesystem::absolute(path);
    return result;
}
void Document::save(const std::filesystem::path& path) {
    auto destination=std::filesystem::absolute(path).lexically_normal();
    std::optional<Document> next;
    if(!path_.empty()&&path_.parent_path()!=destination.parent_path()){
        const auto from=std::filesystem::weakly_canonical(path_.parent_path());
        const auto to=std::filesystem::weakly_canonical(destination.parent_path());
        if(from!=to){
            next=*this;
            next->rewriteReferenceFiles([&](const auto&,const auto& stored){return rebaseRelativeReference(from,to,stored);});
        }
    }
    if(auto normalized=(next?*next:*this).normalizedForSave())next=std::move(normalized);
    auto& saved=next?*next:*this;
    auto output=saved.bytes();
    formats::writeFileAtomic(destination, output);
    saved.recordSave(std::move(destination),std::move(output));
    if(next)*this=std::move(*next);
}
std::optional<Document> Document::normalizedForSave() const {
    namespace dm=formats::directmusic;
    if(kind()!=dm::Kind::segment)return {};
    auto root=dm::normalizedChordBeatTimes(*root_);
    if(!root)return {};
    auto normalized=*this;
    auto output=root->encode();
    normalized.adopt(std::make_shared<const formats::Chunk>(std::move(*root)),std::move(output));
    return normalized;
}
void Document::recordSave(std::filesystem::path path,formats::Bytes output) noexcept {
    saved_ = std::move(output);
    savedAsCopy_.reset();
    path_ = std::move(path);
    dirty_ = false;
    ++saveSerial_;
    if(resetHistoryOnSave_){
        undo_.clear();
        redo_.clear();
        resetHistoryOnSave_=false;
    }
}
bool Document::apply(const std::string& label, const std::function<void(formats::Chunk&)>& edit,
    HistoryOnSave historyOnSave,std::optional<std::uint64_t> previousRevision) {
    return applyEdit(label,edit,historyOnSave,true,previousRevision);
}
bool Document::revertToSaved() {
    if(current_==saved_||saved_.empty())return false;
    return apply("Revert to Saved",[this](auto& root){root=formats::Chunk::parse(saved_);});
}
bool Document::renameSegment(const std::string& name) {
    namespace dm=formats::directmusic;
    if(kind()!=dm::Kind::segment||name.empty())throw std::runtime_error("Enter a Segment name");
    if(name==this->name())return false;
    auto renamed=*root_;
    dm::setDocumentName(renamed,name);
    auto undo=undo_,redo=redo_;
    // The name belongs to the document, independently of the musical edit history.
    for(auto* history:{&undo,&redo})for(auto& entry:*history){
        auto root=formats::Chunk::parse(entry.bytes);
        dm::setDocumentName(root,name);
        entry.bytes=root.encode();
    }
    auto bytes=renamed.encode();
    adopt(std::make_shared<const formats::Chunk>(std::move(renamed)),std::move(bytes),false);
    undo_.swap(undo);
    redo_.swap(redo);
    return true;
}
bool Document::setWavePartVisibility(std::span<const formats::directmusic::WavePartVisibility> parts) {
    if(parts.empty())return false;
    return applyEdit("Wave Part Display Variations",[&](auto& root){
        for(const auto& part:parts)formats::directmusic::setWavePartVisibleVariations(root,part);
    },HistoryOnSave::retain,false);
}
bool Document::setPatternDisplayExpanded(std::size_t track,std::size_t partRef,std::size_t display,bool expanded) {
    return applyEdit("Pattern Part Display",[&](auto& root){
        namespace dm=formats::directmusic;
        dm::setEmbeddedPatternDisplayExpanded(dm::patternTrackAt(root,track),partRef,display,expanded);
    },HistoryOnSave::retain,false);
}
bool Document::setParamObjectExpanded(std::size_t track,std::size_t object,bool expanded) {
    return applyEdit("Parameter Control Display",[&](auto& root){
        formats::directmusic::setParamObjectExpanded(root,track,object,expanded);
    },HistoryOnSave::retain,false);
}
bool Document::setPatternControllerLanesExpanded(std::size_t track,std::size_t partRef,std::size_t display,bool expanded) {
    return applyEdit("Pattern CC Display",[&](auto& root){
        namespace dm=formats::directmusic;
        dm::setEmbeddedPatternControllerLanesExpanded(dm::patternTrackAt(root,track),partRef,display,expanded);
    },HistoryOnSave::retain,false);
}
bool Document::setSequenceControllerLanesExpanded(std::size_t track,std::uint32_t channel,bool expanded) {
    return applyEdit("Sequence CC Display",[&](auto& root){
        formats::directmusic::setSequenceControllerLanesExpanded(root,track,channel,expanded);
    },HistoryOnSave::retain,false);
}
void Document::normalizeScriptTrackGroupsForEditing() {
    namespace dm=formats::directmusic;
    if(kind()!=dm::Kind::segment)return;
    std::optional<formats::Chunk> next;
    for(const auto& track:segment().tracks){
        if(track.classId!=dm::scriptTrackClass||track.groups==UINT32_MAX)continue;
        if(!next)next=*root_;
        dm::setTrackGroups(*next,track.index,UINT32_MAX);
    }
    if(next){
        // Authoring opens Script Tracks in every group, with the conversion pending a save.
        // Opening the editor does not add an undo entry.
        auto bytes=next->encode();
        adopt(std::make_shared<const formats::Chunk>(std::move(*next)),std::move(bytes));
    }
}
bool Document::applyEdit(const std::string& label,const std::function<void(formats::Chunk&)>& edit,
    HistoryOnSave historyOnSave,bool affectsPlayback,std::optional<std::uint64_t> previousRevision) {
    auto next = *root_;
    edit(next);
    validate(next);
    auto encoded = next.encode();
    if (encoded == current_) return false;
    auto adopted = std::make_shared<const formats::Chunk>(std::move(next));
    const bool continuesEdit=previousRevision==revision_&&redo_.empty()&&!undo_.empty()&&
        undo_.back().label==label&&undo_.back().affectsPlayback==affectsPlayback;
    if(!continuesEdit){
        undo_.push_back({label, bytes(), waveCloneFrames_, affectsPlayback});
        redo_.clear();
        trimHistory();
    }
    resetHistoryOnSave_|=historyOnSave==HistoryOnSave::reset;
    waveCloneFrames_=0;
    if(continuesEdit&&encoded==undo_.back().bytes){
        waveCloneFrames_=undo_.back().waveCloneFrames;
        undo_.pop_back();
    }
    adopt(std::move(adopted),std::move(encoded),affectsPlayback);
    return true;
}
void Document::adopt(std::shared_ptr<const formats::Chunk> root,formats::Bytes bytes,bool affectsPlayback) noexcept {
    root_=std::move(root);
    current_=std::move(bytes);
    dirty_=current_!=saved_&&(!savedAsCopy_||current_!=*savedAsCopy_);
    ++revision_;
    if(affectsPlayback)++playbackRevision_;
    segmentCache_.reset();
}
bool Document::cloneWaveLoop(const std::function<void(const formats::Chunk&)>& validateEdit) {
    namespace dm=formats::directmusic;
    if(kind()!=dm::Kind::wave)throw std::runtime_error("Select a Wave document to clone a loop");
    const auto frames=waveCloneFrames_?waveCloneFrames_:dm::waveParameters(root()).loopLength;
    if(!apply("Clone Loop",[&](auto& next){
        dm::clonePcmWaveLoop(next,frames);
        if(validateEdit)validateEdit(next);
    }))return false;
    waveCloneFrames_=frames;
    return true;
}
void Document::trimHistory() {
    std::size_t retained = 0;
    for (const auto& entry : undo_) retained += entry.bytes.size();
    while (undo_.size() > 1 && (undo_.size() > 100 || retained > 128 * 1024 * 1024)) {
        retained -= undo_.front().bytes.size(); undo_.erase(undo_.begin());
    }
}
bool Document::undo() {return restoreHistory(false);}
bool Document::redo() {return restoreHistory(true);}
bool Document::restoreHistory(bool redo) {
    auto& source=redo?redo_:undo_;
    auto& destination=redo?undo_:redo_;
    if(source.empty())return false;
    auto& entry=source.back();
    auto next=std::make_shared<const formats::Chunk>(formats::Chunk::parse(entry.bytes));
    validate(*next);
    destination.push_back({entry.label,bytes(),waveCloneFrames_,entry.affectsPlayback});
    waveCloneFrames_=entry.waveCloneFrames;
    adopt(std::move(next),std::move(entry.bytes),entry.affectsPlayback);
    source.pop_back();
    if(redo)trimHistory();
    return true;
}
std::string Document::name() const {
    const auto name = formats::directmusic::documentName(*root_);
    if (name == formats::directmusic::kindName(kind()) && !path_.empty()) return path_.stem().string();
    return name;
}
const formats::directmusic::SegmentView& Document::segment() const {if(!segmentCache_)segmentCache_=formats::directmusic::inspectSegment(*root_);return *segmentCache_;}
const std::string& Document::undoLabel() const { static const std::string empty; return undo_.empty() ? empty : undo_.back().label; }
const std::string& Document::redoLabel() const { static const std::string empty; return redo_.empty() ? empty : redo_.back().label; }
}
