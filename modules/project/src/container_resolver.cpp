#include <producer/project/container_resolver.h>
#include <producer/project/references.h>

#include <algorithm>
#include <stdexcept>

namespace producer::project {
namespace dm=formats::directmusic;
namespace {
const formats::Chunk& scope(const DocumentSnapshot& owner) {
    if(owner.kind()==dm::Kind::container)return owner.root();
    const auto* root=dm::embeddedContainer(owner.root());
    if(!root)throw std::runtime_error("This document has no Container");
    return *root;
}
std::string referencePath(std::string text) {
    std::replace(text.begin(),text.end(),'\\','/');
    return std::filesystem::path(text).lexically_normal().generic_string();
}
dm::ObjectDescriptor descriptor(const dm::ContainedObject& object) {
    if(object.reference)return *object.reference;
    if(object.payload)return {dm::objectIdentity(*object.payload),{},dm::documentName(*object.payload)};
    return {};
}
}
bool containerObjectMatchesDocument(const dm::ContainedObject& item,const Document& source) {
    if(item.type!=source.kind())return false;
    const auto id=dm::objectIdentity(source.root());
    const auto ref=descriptor(item);
    return id&&ref.identity?id==ref.identity:!ref.name.empty()&&ref.name==source.name();
}
bool containsContainerDocument(const formats::Chunk& container,const Document& source,bool referenceAtRuntime,bool scriptContent) {
    const auto view=dm::inspectContainer(container);
    return std::any_of(view.objects.begin(),view.objects.end(),[&](const auto& item){
        return (scriptContent||item.referenceAtRuntime==referenceAtRuntime)&&containerObjectMatchesDocument(item,source);
    });
}
std::size_t addContainerDesignLink(formats::Chunk& container,const Document& owner,const Document& source,bool referenceAtRuntime) {
    if(&owner==&source)throw std::runtime_error("A Container cannot contain its own document");
    if(containsContainerDocument(container,source,referenceAtRuntime,owner.kind()==dm::Kind::script))
        throw std::runtime_error("This document is already in the selected Container membership");
    auto filename=source.path();
    if(!filename.empty()&&!owner.path().empty()){
        const auto relative=filename.lexically_relative(owner.path().parent_path());
        if(!relative.empty())filename=relative;
    }
    auto alias=source.name();
    if(owner.kind()==dm::Kind::script){
        const auto letter=[](char c){return (c>='A'&&c<='Z')||(c>='a'&&c<='z');};
        for(auto& c:alias)if(!letter(c)&&!(c>='0'&&c<='9'))c='_';
        if(alias.empty()||!letter(alias.front()))alias="Object_"+alias;
    }
    const auto objects=dm::inspectContainer(container).objects;
    const auto base=alias;
    for(unsigned suffix=2;std::any_of(objects.begin(),objects.end(),[&](const auto& object){
        return dm::sameContainerAlias(object.alias,alias);
    });++suffix)alias=base+"_"+std::to_string(suffix);
    return dm::appendContainedLink(container,source.root(),filename.generic_string(),alias,referenceAtRuntime);
}

const DocumentSnapshot& ContainerResolver::entry(const DocumentSnapshot& owner,std::size_t index) {
    const auto view=dm::inspectContainer(scope(owner));
    if(index>=view.objects.size())throw std::runtime_error("Select an existing Container object");
    return resolve(owner,view.objects[index]);
}
const DocumentSnapshot& ContainerResolver::alias(const DocumentSnapshot& owner,std::string_view name) {
    if(name.empty())throw std::runtime_error("Choose a named Container alias");
    const auto view=dm::inspectContainer(scope(owner));
    const dm::ContainedObject* found=nullptr;
    for(const auto& item:view.objects)if(dm::sameContainerAlias(item.alias,name)){
        if(found)throw std::runtime_error("Ambiguous Container alias: "+std::string(name));
        found=&item;
    }
    if(!found)throw std::runtime_error("Unknown Container alias: "+std::string(name));
    return resolve(owner,*found);
}
const DocumentSnapshot* ContainerResolver::dependency(const DocumentSnapshot& owner,dm::Kind type,
    const dm::ObjectDescriptor& ref,const std::filesystem::path& referenceBase) {
    const auto& root=owner.root();
    const auto* container=owner.kind()==dm::Kind::container?&root:dm::embeddedContainer(root);
    if(!container)return nullptr;
    const auto view=dm::inspectContainer(*container);
    const dm::ContainedObject* found=nullptr;
    for(const auto& item:view.objects){
        if(item.type!=type)continue;
        const auto candidate=descriptor(item);
        bool matches=false;
        if(ref.identity)matches=candidate.identity==ref.identity;
        else if(!ref.filename.empty()&&!candidate.filename.empty()){
            const auto a=referencePath(ref.filename),b=referencePath(candidate.filename);
            matches=(referenceBase.parent_path()/a).lexically_normal()==(owner.path().parent_path()/b).lexically_normal();
        }else if(!ref.name.empty())matches=candidate.name==ref.name;
        if(!matches)continue;
        if(found)throw std::runtime_error("Ambiguous Container dependency: "+dm::kindName(type));
        found=&item;
    }
    return found?&resolve(owner,*found):nullptr;
}
const DocumentSnapshot& ContainerResolver::resolve(const DocumentSnapshot& owner,const dm::ContainedObject& object) {
    if(object.type==dm::Kind::unknown)throw std::runtime_error("Unsupported contained object class");
    if(object.payload){
        if(dm::kind(*object.payload)!=object.type)throw std::runtime_error("Embedded Container object class mismatch");
        for(const auto& snapshot:owned_)if(&snapshot.root()==object.payload)return snapshot;
        auto payload=std::shared_ptr<const formats::Chunk>(owner.root_,object.payload);
        owned_.push_back(DocumentSnapshot(std::move(payload),owner.path(),true));
        return owned_.back();
    }
    if(!object.reference)throw std::runtime_error("Missing Container object payload");
    const auto& ref=*object.reference;
    const DocumentSnapshot* found=nullptr;
    if(ref.identity)for(const auto& doc:catalog_){
        if(doc.kind()!=object.type||dm::objectIdentity(doc.root())!=ref.identity)continue;
        if(found)throw std::runtime_error("Ambiguous Container object GUID in this Project");
        found=&doc;
    }
    if(found)return *found;
    if(!ref.filename.empty()){
        if(!owner.path().empty()){
            const auto path=resolveReference(owner.path(),ref.filename);
            if(!path.path)throw std::runtime_error("Container link '"+ref.filename+"': "+path.problem);
            for(const auto& doc:catalog_)if(!doc.path().empty()&&std::filesystem::weakly_canonical(doc.path())==*path.path){
                if(found)throw std::runtime_error("Ambiguous Container object path in this Project");
                found=&doc;
            }
            if(!found)for(const auto& doc:owned_)if(!doc.embedded_&&doc.path()==*path.path){found=&doc;break;}
            if(!found){
                auto loaded=Document::load(*path.path).snapshot();
                if(loaded.kind()!=object.type||(ref.identity&&dm::objectIdentity(loaded.root())!=ref.identity))
                    throw std::runtime_error("Container link class or GUID mismatch");
                owned_.push_back(std::move(loaded));
                files_.push_back(*path.path);
                found=&owned_.back();
            }
        }else if(!ref.identity)throw std::runtime_error("Save the Container before resolving a relative link");
    }else if(!ref.identity&&!ref.name.empty())for(const auto& doc:catalog_){
        if(doc.kind()!=object.type||dm::documentName(doc.root())!=ref.name)continue;
        if(found)throw std::runtime_error("Ambiguous Container object name in this Project");
        found=&doc;
    }
    if(!found)throw std::runtime_error("Container link target is missing");
    if(found->kind()!=object.type||(ref.identity&&dm::objectIdentity(found->root())!=ref.identity))
        throw std::runtime_error("Container link class or GUID mismatch");
    return *found;
}

namespace {
formats::Chunk runtimeDocument(const DocumentSnapshot& document,std::span<const DocumentSnapshot> catalog,
                                const std::filesystem::path& destination) {
    const auto output=std::filesystem::weakly_canonical(std::filesystem::absolute(destination));
    const auto base=output.parent_path();
    ContainerResolver resolver(catalog);
    std::vector<const formats::Chunk*> active;
    const auto protect=[&](const std::filesystem::path& source){
        if(source.empty())return;
        std::error_code error;
        if(std::filesystem::weakly_canonical(source)==output||std::filesystem::equivalent(source,output,error))
            throw std::runtime_error("The runtime export destination is also a source file");
    };
    for(const auto& source:catalog)protect(source.path());
    const auto build=[&](auto&& self,const DocumentSnapshot& owner)->formats::Chunk {
        protect(owner.path());
        if(active.size()>=32||std::ranges::find(active,&owner.root())!=active.end())
            throw std::runtime_error("Recursive Container Embed Runtime dependency");
        active.push_back(&owner.root());
        auto result=owner.kind()==dm::Kind::segment?dm::runtimeSegment(owner.root()):owner.root();
        if(!owner.path().empty())Document::rewriteReferenceFiles(result,[&](const auto&,const auto& stored){
            const auto resolved=resolveReference(owner.path(),stored);
            if(resolved.path)protect(*resolved.path);
            return rebaseRelativeReference(owner.path().parent_path(),base,stored);
        });
        auto* target=owner.kind()==dm::Kind::container?&result:result.find("RIFF","DMCN");
        if(target){
            const auto original=dm::inspectContainer(scope(owner));
            for(std::size_t i=0;i<original.objects.size();++i){
                const auto& item=original.objects[i];
                if(item.type==dm::Kind::unknown)
                    throw std::runtime_error("Cannot export an unsupported Container class: "+item.alias);
                const auto& resolved=resolver.entry(owner,i);
                if(!item.referenceAtRuntime){
                    dm::setRuntimeContainedObject(*target,i,self(self,resolved),std::nullopt);
                    continue;
                }
                const DocumentSnapshot* source=&resolved;
                if(resolved.isEmbedded()){
                    const auto id=dm::objectIdentity(resolved.root());
                    source=nullptr;
                    if(id)for(const auto& candidate:catalog)
                        if(candidate.kind()==item.type&&dm::objectIdentity(candidate.root())==id){
                            if(source)throw std::runtime_error("Ambiguous source for Reference Runtime: "+item.alias);
                            source=&candidate;
                        }
                }
                if(!source||source->path().empty()||!std::filesystem::is_regular_file(source->path()))
                    throw std::runtime_error("Save the source document for Reference Runtime: "+item.alias);
                protect(source->path());
                const auto absolute=std::filesystem::weakly_canonical(source->path());
                const auto relative=absolute.lexically_relative(base);
                dm::setRuntimeContainedObject(*target,i,source->root(),(relative.empty()?absolute:relative).generic_string());
            }
        }
        active.pop_back();
        return result;
    };
    return build(build,document);
}
}
formats::Chunk runtimeContainer(const DocumentSnapshot& document,std::span<const DocumentSnapshot> catalog,
                                const std::filesystem::path& destination) {
    if(document.kind()!=dm::Kind::container)throw std::runtime_error("Choose a standalone Container to export");
    return runtimeDocument(document,catalog,destination);
}
formats::Chunk runtimeSegment(const DocumentSnapshot& document,std::span<const DocumentSnapshot> catalog,
                              const std::filesystem::path& destination) {
    if(document.kind()!=dm::Kind::segment)throw std::runtime_error("Choose a Segment to export");
    return runtimeDocument(document,catalog,destination);
}
formats::Chunk runtimeScript(const DocumentSnapshot& document,std::span<const DocumentSnapshot> catalog,
                             const std::filesystem::path& destination) {
    if(document.kind()!=dm::Kind::script)throw std::runtime_error("Choose a Script to export");
    return runtimeDocument(document,catalog,destination);
}
}
