#include <producer/formats/script.h>
#include <producer/formats/container.h>

#include <algorithm>
#include <stdexcept>

namespace producer::formats::directmusic {
namespace {
constexpr std::size_t maxScriptUnits=1024*1024;
template<class C> auto* unique(C& root,const char* id,const char* type="") {
    auto* found=root.find(id,type);
    if(found&&std::count_if(root.children.begin(),root.children.end(),[&](const auto& c){
        return c.id==id&&(!*type||c.type==type);
    })>1)throw std::runtime_error(std::string("Ambiguous Script field ")+id+type);
    return found;
}
const Chunk& required(const Chunk& root,const char* id) {
    const auto* result=unique(root,id);
    if(!result)throw std::runtime_error(std::string("Missing Script field ")+id);
    return *result;
}
std::string readText(const Chunk& chunk,std::size_t limit) {
    if(chunk.data.size()<2||chunk.data.size()/2>limit+1||read16(chunk.data,chunk.data.size()-2)!=0)
        throw std::runtime_error("Invalid Script text length or terminator");
    const auto result=decodeUtf16le(chunk.data);
    return result;
}
Bytes text(const std::string& value,std::size_t limit) {
    if(value.find('\0')!=std::string::npos)throw std::runtime_error("Script text contains an embedded NUL");
    auto encoded=utf16le(value);
    if(encoded.size()/2>limit+1)throw std::runtime_error("Script text exceeds the supported size");
    return encoded;
}
}
ScriptView inspectScript(const Chunk& root) {
    if(kind(root)!=Kind::script)throw std::runtime_error("Expected DMSC Script");
    const auto& header=required(root,"schd").data;
    if(required(root,"scve").data.size()!=8)throw std::runtime_error("Invalid Script version field");
    const auto* content=embeddedContainer(root);
    if(!content)throw std::runtime_error("Missing Script Container");
    (void)inspectContainer(*content);
    ScriptView result{readText(required(root,"scla"),255),read32(header,0),{},{}};
    if(result.language.empty())throw std::runtime_error("Missing Script language");
    const auto* source=unique(root,"scsr");
    const auto* external=unique(root,"LIST","DMRF");
    if(bool(source)==bool(external))throw std::runtime_error("Expected one Script source representation");
    if(source)result.source=readText(*source,maxScriptUnits);
    if(external){
        const auto& ref=required(*external,"refh").data;
        if(ref.size()<20||readGuid(ref,0)!=Guid{})throw std::runtime_error("Invalid external Script source class");
        if(const auto* file=unique(*external,"file"))result.sourceFile=readText(*file,maxScriptUnits);
    }
    if(const auto* id=unique(root,"guid");id&&id->data.size()!=16)throw std::runtime_error("Invalid Script GUID size");
    if(const auto* version=unique(root,"vers");version&&version->data.size()!=8)throw std::runtime_error("Invalid Script document version");
    return result;
}
Chunk newScript(const std::string& name) {
    const auto id=newGuid();
    Bytes version(8);
    put32(version,0,0x80000);
    auto root=container("RIFF","DMSC",{leaf("schd",Bytes(4)),leaf("guid",Bytes(id.begin(),id.end())),
        leaf("scve",std::move(version)),newContainer("Content"),leaf("scla",utf16le("VBScript")),leaf("scsr",utf16le(""))});
    setDocumentName(root,name);
    return root;
}
void setScriptProperties(Chunk& root,const std::string& name,const std::string& language,bool loadAll,bool downloadAll) {
    const auto current=inspectScript(root);
    if(name.empty()||language.empty())throw std::runtime_error("Enter the Script name and language");
    (void)text(name,255);
    auto encoded=text(language,255);
    setDocumentName(root,name);
    root.find("scla")->data=std::move(encoded);
    put32(root.find("schd")->data,0,(current.flags&~(scriptLoadAll|scriptDownloadAll))|
        (loadAll?scriptLoadAll:0)|(downloadAll?scriptDownloadAll:0));
}
void setScriptSource(Chunk& root,const std::string& source) {
    const auto current=inspectScript(root);
    if(current.source==source)return;
    auto encoded=text(source,maxScriptUnits);
    if(auto* inlineSource=root.find("scsr"))inlineSource->data=std::move(encoded);
    else *root.find("LIST","DMRF")=leaf("scsr",std::move(encoded));
}
}
