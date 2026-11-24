#include <producer/formats/container.h>

#include <algorithm>
#include <stdexcept>

namespace producer::formats::directmusic {
namespace {
constexpr Guid dmClass(std::uint8_t low) {
    return {low,0x28,0xac,0xd2,0x9b,0xb3,0xd1,0x11,0x87,4,0,0x60,8,0x93,0xb1,0xbd};
}
constexpr std::pair<Kind, Guid> classes[] = {
    {Kind::segment, dmClass(0x82)}, {Kind::style, dmClass(0x8a)},
    {Kind::chordMap, dmClass(0x8f)}, {Kind::toolGraph, dmClass(0x84)},
    {Kind::band, {0,0x9e,0xba,0x79,0xee,0xb6,0xd1,0x11,0x86,0xbe,0,0xc0,0x4f,0xbf,0x8f,0xef}},
    {Kind::dls, {0xb0,0xf4,0x0f,0x48,0xb2,0x28,0xd1,0x11,0xbe,0xf7,0,0xc0,0x4f,0xbf,0x8f,0xef}},
    {Kind::wave, {0x54,0x71,0x66,0x8a,0xcb,0xf9,0xd2,0x11,0xad,0x8a,0,0x60,0xb0,0x57,0x5a,0xbc}},
    {Kind::audioPath, {0xa0,0x9c,0x0b,0xee,0x1e,0xa8,0xd3,0x11,0x9b,0xd1,0,0x80,0xc7,0x15,0x0a,0x74}},
    {Kind::script, {0x13,0x50,0x0b,0x81,0x8d,0xe8,0xd2,0x11,0x8b,0xc1,0,0x60,8,0x93,0xb1,0xb6}},
    {Kind::container, {0x80,0xe3,1,0x93,0x22,0x1f,0xd3,0x11,0x82,0x26,0xd2,0xfa,0x76,0x25,0x5d,0x47}},
};
constexpr std::uint32_t descriptorGuid=1, descriptorClass=2, descriptorName=4, descriptorFile=16;
template<class C> auto* one(C& parent, const char* id, const char* type="") {
    auto* field=parent.find(id,type);
    if(field&&std::count_if(parent.children.begin(),parent.children.end(),[&](const auto& c){
        return c.id==id&&(!*type||c.type==type);
    })>1)throw std::runtime_error(std::string("Ambiguous Container field ")+id+type);
    return field;
}
template<class C> auto& required(C& parent, const char* id) {
    auto* field=one(parent,id);
    if(!field)throw std::runtime_error(std::string("Missing Container field ")+id);
    return *field;
}
std::string stringField(const Chunk& parent,const char* id) {
    const auto* field=one(parent,id);
    return field?decodeUtf16le(field->data):std::string{};
}
void setString(Chunk& parent,const char* id,const std::string& text) {
    if(auto* field=one(parent,id))field->data=utf16le(text);
    else if(!text.empty())parent.children.push_back(leaf(id,utf16le(text)));
}
bool entry(const Chunk& chunk){return chunk.id=="LIST"&&chunk.type=="cobl";}
Chunk& objectAt(Chunk& root,std::size_t index) {
    if(auto* list=one(root,"LIST","cosl"))for(auto& item:list->children)
        if(entry(item)&&index--==0)return item;
    throw std::runtime_error("Select an existing Container object");
}
void checkAlias(const ContainerView& view,const std::string& alias,std::size_t except=SIZE_MAX) {
    if(alias.find('\0')!=std::string::npos)throw std::runtime_error("Alias contains an embedded NUL");
    for(std::size_t i=0;i<view.objects.size();++i)
        if(i!=except&&!alias.empty()&&sameContainerAlias(view.objects[i].alias,alias))
            throw std::runtime_error("This Container already contains that alias");
}
void updateForm(Bytes& header,const Chunk& source) {
    std::copy(source.id.begin(),source.id.end(),header.begin()+20);
    std::copy(source.type.begin(),source.type.end(),header.begin()+24);
}
std::size_t appendObject(Chunk& root,const Chunk& source,Chunk payload,const std::string& alias) {
    const auto view=inspectContainer(root);
    checkAlias(view,alias);
    Bytes header(28);
    putGuid(header,0,objectClass(kind(source)));
    updateForm(header,payload);
    auto item=container("LIST","cobl",{leaf("cobh",std::move(header)),std::move(payload)});
    if(!alias.empty())item.children.insert(item.children.begin(),leaf("coba",utf16le(alias)));
    auto* list=one(root,"LIST","cosl");
    if(!list){root.children.push_back(container("LIST","cosl"));list=&root.children.back();}
    list->children.push_back(std::move(item));
    return view.objects.size();
}
Chunk objectLink(const Chunk& source,const std::string& filename) {
    const auto guid=objectIdentity(source);
    Bytes header(20);
    putGuid(header,0,objectClass(kind(source)));
    put32(header,16,descriptorClass|(guid?descriptorGuid:0)|(filename.empty()?0:descriptorFile)|descriptorName);
    auto link=container("LIST","DMRF",{leaf("refh",std::move(header))});
    if(guid)link.children.push_back(leaf("guid",Bytes(guid->begin(),guid->end())));
    setString(link,"name",documentName(source));
    setString(link,"file",filename);
    return link;
}
}

Guid objectClass(Kind type) {
    for(const auto& [known,id]:classes)if(type==known)return id;
    throw std::runtime_error("This document class cannot be added to a Container");
}
std::optional<Guid> objectIdentity(const Chunk& root) {
    const auto* field=root.find("guid");
    if(!field)field=root.find("dlid");
    if(!field||field->data.size()!=16)return {};
    const auto id=readGuid(field->data,0);
    return id==Guid{}?std::nullopt:std::optional(id);
}
bool sameContainerAlias(std::string_view a,std::string_view b) noexcept {
    const auto lower=[](char c){return c>='A'&&c<='Z'?static_cast<char>(c-'A'+'a'):c;};
    return std::ranges::equal(a,b,[&](char x,char y){return lower(x)==lower(y);});
}
ContainerView inspectContainer(const Chunk& root) {
    if(kind(root)!=Kind::container)throw std::runtime_error("Expected DMCN Container");
    ContainerView result{read32(required(root,"conh").data,0),{}};
    const auto* list=one(root,"LIST","cosl");
    if(!list)return result;
    for(const auto& item:list->children){
        if(!entry(item))continue;
        const auto& header=required(item,"cobh").data;
        if(header.size()<28)throw std::runtime_error("Truncated contained object header");
        ContainedObject object{Kind::unknown,readGuid(header,0),stringField(item,"coba"),read32(header,16),false,{},nullptr};
        for(const auto& [type,id]:classes)if(id==object.classId){object.type=type;break;}
        const std::string id(header.begin()+20,header.begin()+24),type(header.begin()+24,header.begin()+28),zero(4,'\0');
        const auto* link=one(item,"LIST","DMRF");
        for(const auto& child:item.children){
            if(&child==link)continue;
            const auto matches=id==zero?(child.container()&&child.type==type):
                (child.id==id&&(!child.container()||child.type==type));
            if(!matches)continue;
            if(object.payload||link)throw std::runtime_error("Ambiguous contained object payload");
            object.payload=&child;
        }
        if(!object.payload&&!link)throw std::runtime_error("Container object payload does not match its header");
        object.referenceAtRuntime=link!=nullptr;
        if(const auto* producerFlags=one(item,"cobu")){
            if(producerFlags->data.empty())throw std::runtime_error("Missing Container membership flags");
            object.referenceAtRuntime=producerFlags->data.front()&1;
        }
        if(link){
            const auto& descriptor=required(*link,"refh").data;
            if(readGuid(descriptor,0)!=object.classId)throw std::runtime_error("Contained reference class mismatch");
            const auto flags=read32(descriptor,16);
            auto& ref=object.reference.emplace();
            if(flags&descriptorGuid){
                const auto& guid=required(*link,"guid").data;
                if(guid.size()!=16)throw std::runtime_error("Invalid Container reference GUID size");
                ref.identity=readGuid(guid,0);
            }
            if(flags&descriptorName)ref.name=stringField(*link,"name");
            if(flags&descriptorFile)ref.filename=stringField(*link,"file");
        }
        result.objects.push_back(std::move(object));
    }
    return result;
}
Chunk newContainer(const std::string& name) {
    const auto id=newGuid();
    auto result=container("RIFF","DMCN",{leaf("conh",Bytes(4)),leaf("guid",Bytes(id.begin(),id.end())),container("LIST","cosl")});
    setDocumentName(result,name);
    return result;
}
void setContainerNoLoads(Chunk& root,bool enabled) {
    const auto view=inspectContainer(root);
    put32(required(root,"conh").data,0,(view.flags&~containerNoLoads)|(enabled?containerNoLoads:0));
}
std::size_t appendContainedLink(Chunk& root,const Chunk& source,const std::string& filename,const std::string& alias,
                               bool referenceAtRuntime) {
    const auto index=appendObject(root,source,objectLink(source,filename),alias);
    if(!referenceAtRuntime)objectAt(root,index).children.push_back(leaf("cobu",Bytes(4)));
    return index;
}
std::size_t appendContainedCopy(Chunk& root,const Chunk& source,const std::string& alias) {
    return appendObject(root,source,source,alias);
}
void setContainedProperties(Chunk& root,std::size_t index,const std::string& alias,bool keep,bool runtime) {
    const auto view=inspectContainer(root);
    if(index>=view.objects.size())throw std::runtime_error("Select an existing Container object");
    if(view.objects[index].alias!=alias)checkAlias(view,alias,index);
    auto& item=objectAt(root,index);
    auto& header=required(item,"cobh").data;
    put32(header,16,(view.objects[index].flags&~containedKeep)|(keep?containedKeep:0));
    if(auto* field=one(item,"cobu"))field->data.front()=(field->data.front()&~1u)|(runtime?1u:0u);
    else if(runtime!=view.objects[index].reference.has_value())
        item.children.push_back(leaf("cobu",{static_cast<std::uint8_t>(runtime),0,0,0}));
    if(view.objects[index].alias!=alias){
        if(alias.empty())std::erase_if(item.children,[](const auto& child){return child.id=="coba";});
        else if(auto* field=one(item,"coba"))field->data=utf16le(alias);
        else item.children.insert(item.children.begin(),leaf("coba",utf16le(alias)));
    }
}
std::size_t moveContainedObject(Chunk& root,std::size_t index,bool referenceAtRuntime) {
    const auto view=inspectContainer(root);
    const auto& object=view.objects.at(index);
    if(object.referenceAtRuntime==referenceAtRuntime)return index;
    setContainedProperties(root,index,object.alias,(object.flags&containedKeep)!=0,referenceAtRuntime);
    auto& entries=root.find("LIST","cosl")->children;
    const auto position=entries.begin()+(&objectAt(root,index)-entries.data());
    std::rotate(position,position+1,entries.end());
    return view.objects.size()-1;
}
void embedContainedCopy(Chunk& root,std::size_t index,const Chunk& source) {
    const auto view=inspectContainer(root);
    if(index>=view.objects.size()||!view.objects[index].reference||view.objects[index].type!=kind(source))
        throw std::runtime_error("Select a linked object of the same class");
    auto& item=objectAt(root,index);
    auto copy=source;
    updateForm(required(item,"cobh").data,copy);
    *one(item,"LIST","DMRF")=std::move(copy);
}
void removeContainedObject(Chunk& root,std::size_t index) {
    (void)inspectContainer(root);
    const auto& item=objectAt(root,index);
    auto& objects=root.find("LIST","cosl")->children;
    objects.erase(objects.begin()+(&item-objects.data()));
}
void setRuntimeContainedObject(Chunk& root,std::size_t index,const Chunk& source,const std::optional<std::string>& filename) {
    const auto current=inspectContainer(root).objects.at(index);
    auto& item=objectAt(root,index);
    auto* payload=current.payload?const_cast<Chunk*>(current.payload):one(item,"LIST","DMRF");
    if(filename&&current.reference){
        auto& flags=required(*payload,"refh").data;
        put32(flags,16,read32(flags,16)|descriptorFile);
        setString(*payload,"file",*filename);
    }else{
        if(kind(source)!=current.type)throw std::runtime_error("Container runtime object class mismatch");
        auto replacement=filename?objectLink(source,*filename):source;
        updateForm(required(item,"cobh").data,replacement);
        *payload=std::move(replacement);
    }
    std::erase_if(item.children,[](const auto& child){return child.id=="cobu";});
}
const Chunk* embeddedContainer(const Chunk& owner) {
    return one(owner,"RIFF","DMCN");
}
void setEmbeddedContainer(Chunk& owner,const Chunk& source) {
    if(kind(owner)!=Kind::segment&&kind(owner)!=Kind::script)throw std::runtime_error("Expected a Segment or Script");
    (void)inspectContainer(source);
    auto copy=source;
    if(auto* current=one(owner,"RIFF","DMCN"))*current=std::move(copy);
    else owner.children.push_back(std::move(copy));
}
}
