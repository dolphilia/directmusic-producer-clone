#include <producer/formats/project.h>
#include <producer/formats/container.h>

#include <algorithm>
#include <bitset>
#include <set>
#include <stdexcept>

namespace producer::formats::directmusic {
namespace {
template<class C> auto optional(C& parent, const std::string& id, const std::string& type = "") {
    auto* found = parent.find(id, type);
    if (std::count_if(parent.children.begin(), parent.children.end(), [&](const auto& c) {
        return c.id == id && (type.empty() || c.type == type);
    }) > 1) throw std::runtime_error("Ambiguous Project chunk: " + id + type);
    return found;
}
template<class C> auto& required(C& parent, const std::string& id, const std::string& type = "") {
    auto* result = optional(parent,id,type);
    if (!result) throw std::runtime_error("Missing Project chunk: " + id + type);
    return *result;
}
Chunk& ensure(Chunk& parent, const std::string& id, const std::string& type = "") {
    if (auto* result = optional(parent,id,type)) return *result;
    parent.children.push_back(type.empty() ? leaf(id,{}) : container(id,type,{}));
    return parent.children.back();
}
void checkProject(const Chunk& root) {
    if (kind(root) != Kind::project) throw std::runtime_error("Expected RIFF:JAZP Project");
}
BookmarkTarget readBookmarkTarget(const Chunk& source) {
    const auto& reference=required(source,"LIST","DMRF");
    const auto& id=required(reference,"guid").data;
    if(id.size()!=16)throw std::runtime_error("Invalid Bookmark target identity");
    BookmarkTarget target{readGuid(id,0),decodeUtf16le(required(reference,"name").data),{}};
    if(const auto* motif=optional(source,"motf"))target.motif=decodeUtf16le(motif->data);
    const auto& header=required(reference,"refh").data;
    if(header.size()!=20||read32(header,16)!=7||readGuid(header,0)!=objectClass(target.motif?Kind::style:Kind::segment))
        throw std::runtime_error("Invalid Bookmark target class");
    return target;
}
Chunk writeBookmarkTarget(const BookmarkTarget& target) {
    Bytes header(20);
    putGuid(header,0,objectClass(target.motif?Kind::style:Kind::segment));
    put32(header,16,7); // Class, GUID, name.
    auto result=container("LIST","pbtr",{container("LIST","DMRF",{leaf("refh",std::move(header)),
        leaf("guid",Bytes(target.document.begin(),target.document.end())),leaf("name",utf16le(target.name))})});
    if(target.motif)result.children.push_back(leaf("motf",utf16le(*target.motif)));
    return result;
}
void validateBookmark(const PlaybackBookmark& bookmark,std::set<std::string>& names) {
    if(bookmark.name.empty()||!names.insert(bookmark.name).second||
        !bookmark.rowCount||bookmark.rowCount>PlaybackBookmark::maximumRows||
        (bookmark.primary&&bookmark.primary->motif))
        throw std::runtime_error("Invalid or duplicate Playback Bookmark");
    std::bitset<PlaybackBookmark::maximumRows> used;
    for(const auto& row:bookmark.secondary){
        if(row.row>=bookmark.rowCount||used.test(row.row)||row.boundary>BookmarkSecondary::Boundary::queue||
            row.entry>BookmarkSecondary::Entry::measure||row.cutOff>BookmarkSecondary::CutOff::keep)
            throw std::runtime_error("Invalid or duplicate Bookmark Secondary slot");
        used.set(row.row);
    }
}
}
std::string authoringExtension(Kind type) {
    switch(type) {
        case Kind::project:return ".pro";case Kind::segment:return ".sgp";case Kind::style:return ".stp";
        case Kind::band:return ".bnp";case Kind::dls:return ".dlp";case Kind::wave:return ".wvp";
        case Kind::chordMap:return ".cdp";case Kind::audioPath:return ".aup";case Kind::script:return ".spp";
        case Kind::container:return ".cop";case Kind::toolGraph:return ".tgp";default:throw std::runtime_error("Unknown document extension");
    }
}
std::string runtimeExtension(Kind type) {
    switch(type) {
        case Kind::segment:return ".sgt";case Kind::style:return ".sty";case Kind::band:return ".bnd";
        case Kind::dls:return ".dls";case Kind::wave:return ".wav";case Kind::chordMap:return ".cdm";
        case Kind::audioPath:return ".aud";case Kind::script:return ".spt";case Kind::container:return ".con";
        case Kind::toolGraph:return ".tgr";default:throw std::runtime_error("No runtime extension");
    }
}
std::optional<std::string> findProjectPChannelName(const Chunk& root,std::uint32_t channel) {
    checkProject(root);
    const auto* info=root.find("LIST","proj");
    const auto* names=info?info->find("pjpn"):nullptr;
    if(!names)return {};
    const auto& bytes=names->data;
    for(std::size_t at=0;bytes.size()-at>=8;){
        const auto index=read32(bytes,at);
        const auto chars=read32(bytes,at+4);
        at+=8;
        if(chars>(bytes.size()-at)/2)return {};
        const auto count=static_cast<std::size_t>(chars)*2;
        if(index==channel){
            try{return decodeUtf16le(ByteView(bytes).subspan(at,count));}
            catch(const std::runtime_error&){return {};}
        }
        at+=count;
    }
    return {};
}
std::string projectPChannelName(const Chunk& root,std::uint32_t channel) {
    return findProjectPChannelName(root,channel).value_or("");
}
void setProjectPChannelName(Chunk& root,std::uint32_t channel,const std::string& name) {
    checkProject(root);
    auto& info=required(root,"LIST","proj");
    auto* names=optional(info,"pjpn");
    const ByteView current=names?ByteView(names->data):ByteView{};
    auto begin=current.size(),end=begin;
    for(std::size_t at=0;at<current.size();){
        if(current.size()-at<8)throw std::runtime_error("Truncated Project PChannel names");
        const auto index=read32(current,at);
        const auto count=read32(current,at+4);
        if(count>(current.size()-at-8)/2)throw std::runtime_error("Truncated Project PChannel name");
        const auto next=at+8+static_cast<std::size_t>(count)*2;
        if(index==channel){
            if(begin!=current.size())throw std::runtime_error("Duplicate Project PChannel name");
            begin=at;
            end=next;
        }
        at=next;
    }
    const auto encoded=utf16le(name);
    if(encoded.size()>65536)throw std::runtime_error("PChannel name is too long");
    Bytes replacement(current.begin(),current.begin()+begin);
    replacement.resize(begin+8);
    put32(replacement,begin,channel);
    put32(replacement,begin+4,static_cast<std::uint32_t>(encoded.size()/2));
    replacement.insert(replacement.end(),encoded.begin(),encoded.end());
    replacement.insert(replacement.end(),current.begin()+end,current.end());
    ensure(info,"pjpn").data=std::move(replacement);
}
ProjectView inspectProject(const Chunk& root) {
    checkProject(root); const auto& project=required(root,"LIST","proj"); ProjectView result;
    if(const auto* identity=optional(project,"pjct")) {
        const auto& b=identity->data;
        if(read16(b,0)!=16 || b.size()<20)throw std::runtime_error("Invalid Project identity");
        result.identity=readGuid(b,2);result.author=decodeUtf16le(ByteView(b).subspan(18));
    }
    if(const auto* info=optional(project,"LIST","UNFO"))if(const auto* value=optional(*info,"rdir"))result.runtimeDirectory=decodeUtf16le(value->data);
    for(std::size_t i=0;i<root.children.size();++i) {
        const auto& file=root.children[i]; if(file.id!="LIST"||file.type!="file")continue;
        ProjectReference ref;ref.child=i;ref.filename=decodeUtf16le(required(file,"name").data);
        if(ref.filename.empty())throw std::runtime_error("Empty Project reference");
        if(const auto* header=optional(file,"filh")) {
            if(header->data.size()<44)throw std::runtime_error("Truncated Project file header");
            ref.fileId=readGuid(header->data,0);ref.size=read32(header->data,24);ref.objectId=readGuid(header->data,28);
        }
        if(const auto* info=optional(file,"LIST","UNFO")) {
            if(const auto* value=optional(*info,"rnam"))ref.runtimeName=decodeUtf16le(value->data);
            if(const auto* value=optional(*info,"nnam"))ref.displayName=decodeUtf16le(value->data);
        }
        result.references.push_back(std::move(ref));
    }
    return result;
}
Chunk newProject(const std::string& author) {
    Bytes identity(18);put16(identity,0,16);putGuid(identity,2,newGuid());const auto text=utf16le(author);
    identity.insert(identity.end(),text.begin(),text.end());
    return container("RIFF","JAZP",{container("LIST","proj",{leaf("pjct",identity),
        container("LIST","UNFO",{leaf("rdir",utf16le("..\\RuntimeFiles\\"))}),leaf("pjpn",{}),container("LIST","rfld",{})})});
}
std::vector<PlaybackBookmark> inspectPlaybackBookmarks(const Chunk& root) {
    checkProject(root);
    const auto* list=optional(required(root,"LIST","proj"),"LIST","pbmk");
    if(!list)return {};
    const auto& version=required(*list,"bmvr").data;
    if(version.size()!=2||(read16(version,0)!=1&&read16(version,0)!=2))
        throw std::runtime_error("Unsupported Playback Bookmark version");
    const auto flagMask=read16(version,0)==1?3u:31u;
    std::vector<PlaybackBookmark> bookmarks;
    std::set<std::string> names;
    for(const auto& item:list->children){
        if(item.id!="LIST"||item.type!="pbme")continue;
        const auto& rows=required(item,"rows").data;
        if(rows.size()!=2)throw std::runtime_error("Invalid Bookmark slot count");
        PlaybackBookmark bookmark{decodeUtf16le(required(item,"name").data),{},read16(rows,0),{}};
        if(const auto* primary=optional(item,"LIST","pbtr"))bookmark.primary=readBookmarkTarget(*primary);
        for(const auto& slot:item.children){
            if(slot.id!="LIST"||slot.type!="pbsr")continue;
            const auto& fields=required(slot,"sopt").data;
            if(fields.size()!=4||(fields[3]&~flagMask))throw std::runtime_error("Invalid Bookmark slot options");
            BookmarkSecondary row{fields[0],{},static_cast<BookmarkSecondary::Boundary>(fields[1]),
                static_cast<BookmarkSecondary::Entry>(fields[2]),bool(fields[3]&1u),bool(fields[3]&2u),
                bool(fields[3]&4u),static_cast<BookmarkSecondary::CutOff>(fields[3]>>3)};
            if(const auto* target=optional(slot,"LIST","pbtr"))row.target=readBookmarkTarget(*target);
            bookmark.secondary.push_back(std::move(row));
        }
        validateBookmark(bookmark,names);
        bookmarks.push_back(std::move(bookmark));
    }
    return bookmarks;
}
void setPlaybackBookmarks(Chunk& root,const std::vector<PlaybackBookmark>& bookmarks) {
    // Validate the existing extension before changing it. Unrecognised
    // versions are retained by ordinary Project reads and saves.
    (void)inspectPlaybackBookmarks(root);
    auto replacement=container("LIST","pbmk",{leaf("bmvr",{2,0})});
    std::set<std::string> names;
    for(const auto& bookmark:bookmarks){
        validateBookmark(bookmark,names);
        auto item=container("LIST","pbme",{
            leaf("name",utf16le(bookmark.name)),leaf("rows",{static_cast<std::uint8_t>(bookmark.rowCount),0})});
        if(bookmark.primary)item.children.push_back(writeBookmarkTarget(*bookmark.primary));
        for(const auto& row:bookmark.secondary){
            auto slot=container("LIST","pbsr",{leaf("sopt",{static_cast<std::uint8_t>(row.row),
                static_cast<std::uint8_t>(row.boundary),static_cast<std::uint8_t>(row.entry),
                static_cast<std::uint8_t>((row.marker?1u:0u)|(row.prepare?2u:0u)|(row.controlling?4u:0u)|
                    (static_cast<unsigned>(row.cutOff)<<3))})});
            if(row.target)slot.children.push_back(writeBookmarkTarget(*row.target));
            item.children.push_back(std::move(slot));
        }
        replacement.children.push_back(std::move(item));
    }
    auto& project=required(root,"LIST","proj");
    if(auto* list=optional(project,"LIST","pbmk");list&&!bookmarks.empty())*list=std::move(replacement);
    else if(!bookmarks.empty())project.children.push_back(std::move(replacement));
    else std::erase_if(project.children,[](const auto& chunk){return chunk.id=="LIST"&&chunk.type=="pbmk";});
}
namespace {
std::string runtimeFilename(std::string filename, Kind type) {
    // Keep the spelling of any Windows separators in the reference.
    const auto slash=filename.find_last_of("/\\");
    const auto dot=filename.find_last_of('.');
    if(dot!=std::string::npos&&(slash==std::string::npos||dot>slash))filename.resize(dot);
    return filename+runtimeExtension(type);
}
}
std::size_t setProjectReference(Chunk& root,std::optional<std::size_t> existing,const std::string& filename,
    const Chunk& document,std::uint32_t size,std::uint64_t time) {
    (void)inspectProject(root);
    if(filename.empty())throw std::runtime_error("Empty Project reference");
    const auto type=kind(document);
    if(type==Kind::project||type==Kind::unknown)throw std::runtime_error("Unsupported Project child document");
    const auto& id=required(document,type==Kind::dls?"dlid":"guid").data;
    if(id.size()!=16)throw std::runtime_error("Project child requires a 16-byte document identity");
    Chunk file=existing?root.children.at(*existing):container("LIST","file",{});
    if(file.id!="LIST"||file.type!="file")throw std::runtime_error("Project reference ownership mismatch");
    const auto oldFilename=existing?decodeUtf16le(required(file,"name").data):std::string{};
    ensure(file,"name").data=utf16le(filename);
    auto& header=ensure(file,"filh").data;
    if(header.empty()){header.resize(44);putGuid(header,0,newGuid());}
    if(header.size()<44)throw std::runtime_error("Truncated Project file header");
    put64(header,16,time);put32(header,24,size);putGuid(header,28,readGuid(id,0));
    auto& info=ensure(file,"LIST","UNFO");
    auto& runtime=ensure(info,"rnam");
    const auto preserveDestination=type==Kind::script||type==Kind::container||type==Kind::toolGraph;
    const auto oldRuntime=preserveDestination&&!runtime.data.empty()?decodeUtf16le(runtime.data):std::string{};
    if(oldRuntime.empty()||oldRuntime==runtimeFilename(oldFilename,type))
        runtime.data=utf16le(runtimeFilename(filename,type));
    ensure(info,"nnam").data=utf16le(documentName(document));
    const auto index=existing.value_or(root.children.size());
    if(existing)root.children[*existing]=std::move(file);else root.children.push_back(std::move(file));
    return index;
}
void setProjectRuntimeName(Chunk& root,std::size_t referenceChild,const std::string& name) {
    checkProject(root);
    auto& file=root.children.at(referenceChild);
    if(file.id!="LIST"||file.type!="file")throw std::runtime_error("Project reference ownership mismatch");
    ensure(ensure(file,"LIST","UNFO"),"rnam").data=utf16le(name);
}
}
