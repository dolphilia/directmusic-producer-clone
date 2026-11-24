#include <producer/formats/chord_map.h>
#include <producer/formats/directmusic.h>
#include <algorithm>
#include <bit>
#include <map>
#include <set>
#include <stdexcept>

namespace producer::formats::directmusic {
namespace {
constexpr std::size_t layoutHeader=4,layoutRecord=12;
constexpr std::int32_t layoutLimit=20000;
constexpr auto layoutTag="mcxy";
constexpr auto editModeTag="mcem"; // Mac authoring mode, separate from the DirectMusic header flags.
constexpr std::uint8_t root2C=12;

template<class C> auto optionalChunk(C& parent,const std::string& id,const std::string& type={}) {
    auto* found=parent.find(id,type);
    if(found&&std::count_if(parent.children.begin(),parent.children.end(),
        [&](const auto& c){return c.id==id&&(type.empty()||c.type==type);})!=1)
        throw std::runtime_error("Ambiguous ChordMap chunk: "+id+type);
    return found;
}
template<class C> auto& required(C& parent,const std::string& id,const std::string& type={}) {
    auto* found=optionalChunk(parent,id,type);
    if(!found)throw std::runtime_error("Missing ChordMap chunk: "+id+type);
    return *found;
}
Chunk& ensureList(Chunk& parent,const std::string& type) {
    if(auto* list=optionalChunk(parent,"LIST",type))return *list;
    parent.children.push_back(container("LIST",type));
    return parent.children.back();
}
bool listOf(const Chunk& child,const char* type) {return child.id=="LIST"&&child.type==type;}
template<class C> auto nth(C& list,const char* type,std::size_t index) {
    for(auto it=list.children.begin();it!=list.children.end();++it)
        if(listOf(*it,type)&&index--==0)return it;
    throw std::runtime_error("ChordMap selection is no longer available");
}
auto findNode(Chunk& graph,std::uint16_t id) {
    return std::find_if(graph.children.begin(),graph.children.end(),[&](const auto& entry){
        return listOf(entry,"choe")&&read16(required(entry,"cheh").data,4)==id;});
}
Chunk& nodeAt(Chunk& root,std::uint16_t id) {
    auto& graph=required(root,"LIST","cmap");
    const auto found=findNode(graph,id);
    if(found==graph.children.end())throw std::runtime_error("ChordMap node does not exist");
    return *found;
}
template<class C> auto& signpostAt(C& root,std::size_t index) {return *nth(required(root,"LIST","spsq"),"spst",index);}
Chunk& chordAt(Chunk& root,ChordMapChordAddress address) {
    if(address.owner==ChordMapChordOwner::signpost){
        auto& signpost=signpostAt(root,address.index);
        if(address.cadence)return *nth(required(signpost,"LIST","cade"),"chrd",*address.cadence);
        return required(signpost,"LIST","chrd");
    }
    if(address.owner==ChordMapChordOwner::palette)return *nth(required(root,"LIST","chpl"),"chrd",address.index);
    if(address.index>UINT16_MAX)throw std::runtime_error("Invalid ChordMap node ID");
    return required(nodeAt(root,static_cast<std::uint16_t>(address.index)),"LIST","chrd");
}
template<class C> auto& nameChunk(C& chord) {
    if(auto* name=optionalChunk(chord,"INAM"))return *name; // Stored by the Windows authoring tool.
    return required(chord,"UNAM");
}
std::string paddedName(ByteView bytes) {
    for(std::size_t i=0;i+1<bytes.size();i+=2)
        if(read16(bytes,i)==0)return decodeUtf16le(bytes.first(i+2));
    throw std::runtime_error("Unterminated ChordMap name");
}
Bytes mapName(const std::string& name,std::size_t limit) {
    auto encoded=utf16le(name);
    if(name.empty()||encoded.size()>limit)throw std::runtime_error("ChordMap name is empty or too long");
    return encoded;
}
std::size_t stride(ByteView bytes,std::size_t minimum) {
    const auto size=read16(bytes,0);
    if(size<minimum||(bytes.size()-2)%size)throw std::runtime_error("Invalid ChordMap record size");
    return size;
}
struct Database {
    ByteView bytes;
    std::size_t recordSize;
    explicit Database(const Chunk& root):bytes(required(root,"chdt").data),recordSize(stride(bytes,20)) {}
    ByteView at(std::uint16_t id) const {
        const auto start=2+id*recordSize;
        if(start>=bytes.size())throw std::runtime_error("ChordMap SubChord index is outside its database");
        return bytes.subspan(start,recordSize);
    }
};
ChordMapSubChord readSubChord(ByteView bytes) {
    return {{read32(bytes,0),read32(bytes,4),read32(bytes,8),read32(bytes,16),bytes[12],bytes[13]},read16(bytes,14)};
}
ChordMapChord readChord(const Chunk& chord,const Database& database) {
    const auto& ids=required(chord,"sbcn").data;
    if(ids.size()%2||ids.size()>64)throw std::runtime_error("Invalid ChordMap SubChord index array");
    ChordMapChord result{paddedName(nameChunk(chord).data),{}};
    for(std::size_t at=0;at<ids.size();at+=2)result.subChords.push_back(readSubChord(database.at(read16(ids,at))));
    return result;
}
Bytes writeSubChord(std::size_t size,ChordMapSubChord sub,ByteView previous) {
    const auto old=previous.empty()?ChordMapSubChord{}:readSubChord(previous);
    const auto& h=sub.harmony;const auto& was=old.harmony;
    if((h.root>23&&h.root!=was.root)||(h.scaleRoot>23&&h.scaleRoot!=was.scaleRoot)
        ||(h.chord>music::harmonyPatternMask&&h.chord!=was.chord)||(h.scale>music::harmonyPatternMask&&h.scale!=was.scale))
        throw std::runtime_error("ChordMap SubChord needs roots from 0 to 23 and 24-bit patterns");
    Bytes record(size);
    std::copy(previous.begin(),previous.end(),record.begin());
    put32(record,0,h.chord);put32(record,4,h.scale);put32(record,8,h.inversions);
    record[12]=h.root;record[13]=h.scaleRoot;put16(record,14,sub.flags);put32(record,16,h.levels);
    return record;
}
std::uint16_t internSubChord(Bytes& bytes,std::size_t size,ByteView record) {
    const auto count=(bytes.size()-2)/size;
    for(std::size_t i=0;i<std::min<std::size_t>(count,65536);++i)
        if(std::equal(record.begin(),record.end(),bytes.begin()+2+i*size))return static_cast<std::uint16_t>(i);
    if(count>UINT16_MAX)throw std::runtime_error("ChordMap SubChord database is full");
    bytes.insert(bytes.end(),record.begin(),record.end());
    return static_cast<std::uint16_t>(count);
}
std::uint16_t appendSubChord(Chunk& root,ChordMapSubChord sub,ByteView previous={}) {
    auto& bytes=required(root,"chdt").data;
    const auto size=stride(bytes,20);
    return internSubChord(bytes,size,writeSubChord(size,sub,previous));
}
Chunk newChord(Chunk& root,std::uint8_t pitch) {
    Bytes ids(8),label=utf16le("M");label.resize(24);
    for(unsigned i=0;i<4;++i) {
        ChordMapSubChord sub{{0x91,0xab5ab5,UINT32_MAX,std::uint32_t{1}<<i,pitch,0},0};
        put16(ids,2*i,appendSubChord(root,sub));
    }
    return container("LIST","chrd",{leaf("INAM",std::move(label)),leaf("sbcn",std::move(ids)),leaf("ched",Bytes(8))});
}
Chunk& cadenceWithSpace(Chunk& root,std::size_t signpost) {
    auto& list=ensureList(signpostAt(root,signpost),"cade");
    if(std::count_if(list.children.begin(),list.children.end(),[](const auto& item){return listOf(item,"chrd");})>=2)
        throw std::runtime_error("A SignPost supports two cadence chords");
    return list;
}
ChordMapConnection readConnection(ByteView bytes,std::size_t at) {
    return {read32(bytes,at),read16(bytes,at+4),read16(bytes,at+6),read16(bytes,at+8),read16(bytes,at+10)};
}
void writeConnection(Bytes& bytes,std::size_t at,ChordMapConnection value) {
    put32(bytes,at,value.flags);put16(bytes,at+4,value.weight);put16(bytes,at+6,value.minBeats);
    put16(bytes,at+8,value.maxBeats);put16(bytes,at+10,value.destination);
}
bool validLayout(ByteView bytes) {
    return bytes.size()>=layoutHeader&&read32(bytes,0)==1&&(bytes.size()-layoutHeader)%layoutRecord==0;
}
std::map<std::uint16_t,ChordMapPosition> positions(const Chunk& root) {
    std::map<std::uint16_t,ChordMapPosition> result;
    if(const auto* layout=optionalChunk(root,layoutTag);layout&&validLayout(layout->data)) {
        const auto& bytes=layout->data;
        for(std::size_t at=layoutHeader;at<bytes.size();at+=layoutRecord) {
            ChordMapPosition p{readSigned32(bytes,at+4),readSigned32(bytes,at+8)};
            if(p.x>=0&&p.x<=layoutLimit&&p.y>=0&&p.y<=layoutLimit)result.emplace(read16(bytes,at),p);
        }
    }
    return result;
}
std::optional<std::size_t> positionRecord(ByteView bytes,std::uint16_t id) {
    if(!validLayout(bytes))return {};
    for(std::size_t at=layoutHeader;at<bytes.size();at+=layoutRecord)
        if(read16(bytes,at)==id)return at;
    return {};
}
void validateGroups(std::uint32_t groups) {
    if(!groups||(groups&~signpostGroupMask))throw std::runtime_error("Choose SignPost groups A–F or 1–7");
}
std::size_t appendSignpost(Chunk& root,Chunk chord,std::uint32_t groups) {
    auto& list=ensureList(root,"spsq");
    const auto index=std::count_if(list.children.begin(),list.children.end(),[](const auto& item){return listOf(item,"spst");});
    Bytes header(8);put32(header,0,groups);
    list.children.push_back(container("LIST","spst",{leaf("spsh",std::move(header)),std::move(chord)}));
    return static_cast<std::size_t>(index);
}
std::set<std::uint16_t> usedNodeIds(const Chunk& graph) {
    std::set<std::uint16_t> ids;
    for(const auto& entry:graph.children)
        if(listOf(entry,"choe"))ids.insert(read16(required(entry,"cheh").data,4));
    return ids;
}
std::uint16_t nextNodeId(const std::set<std::uint16_t>& used,std::uint32_t next=1) {
    while(next<=UINT16_MAX&&used.contains(static_cast<std::uint16_t>(next)))++next;
    if(next>UINT16_MAX)throw std::runtime_error("ChordMap node IDs exhausted");
    return static_cast<std::uint16_t>(next);
}
Chunk graphNode(std::uint16_t id,std::uint32_t flags,Chunk chord) {
    Bytes header(8);
    put32(header,0,flags);put16(header,4,id);
    return container("LIST","choe",{leaf("cheh",std::move(header)),std::move(chord),leaf("ncsq",{12,0})});
}
std::uint16_t appendGraphChord(Chunk& root,std::optional<std::size_t> palette,std::uint8_t defaultRoot) {
    auto& graph=required(root,"LIST","cmap");
    const auto id=nextNodeId(usedNodeIds(graph));
    auto chord=palette?*nth(required(root,"LIST","chpl"),"chrd",*palette):newChord(root,defaultRoot);
    graph.children.push_back(graphNode(id,0,std::move(chord)));
    return id;
}
}

std::string chordMapName(const Chunk& root) {
    const auto& header=required(root,"perh").data;
    if(header.size()<48)throw std::runtime_error("Truncated ChordMap header");
    return paddedName(ByteView(header).first(40));
}
music::ChordKey chordMapKey(const Chunk& root) {
    const auto key=read32(required(root,"perh").data,40);
    return {static_cast<std::uint8_t>(key>>24),key&music::harmonyPatternMask};
}
ChordMapEditMode chordMapEditMode(const Chunk& root) {
    if(const auto* setting=optionalChunk(root,editModeTag);setting&&setting->data.size()>=8
        &&read32(setting->data,0)==1&&read32(setting->data,4)<=1)
        return read32(setting->data,4)==1?ChordMapEditMode::variable:ChordMapEditMode::fixed;
    for(const auto& entry:required(root,"LIST","cmap").children) {
        if(!listOf(entry,"choe"))continue;
        const auto& bytes=required(entry,"ncsq").data;
        const auto size=stride(bytes,12);
        for(std::size_t at=2;at<bytes.size();at+=size) {
            const auto edge=readConnection(bytes,at);
            if(edge.destination&&edge.minBeats!=edge.maxBeats)return ChordMapEditMode::variable;
        }
    }
    return ChordMapEditMode::fixed;
}
void setChordMapEditMode(Chunk& root,ChordMapEditMode mode) {
    if(chordMapEditMode(root)==mode)return;
    auto* setting=optionalChunk(root,editModeTag);
    if(setting&&(setting->data.size()<8||read32(setting->data,0)!=1||read32(setting->data,4)>1))
        throw std::runtime_error("Unsupported ChordMap edit mode record");
    auto& graph=required(root,"LIST","cmap");
    for(const auto& entry:graph.children)
        if(listOf(entry,"choe"))(void)stride(required(entry,"ncsq").data,12);
    for(auto& entry:graph.children) {
        if(!listOf(entry,"choe"))continue;
        auto& bytes=required(entry,"ncsq").data;
        const auto size=read16(bytes,0);
        for(std::size_t at=2;at<bytes.size();at+=size) {
            const auto edge=readConnection(bytes,at);
            if(edge.destination)
                put16(bytes,at+6,mode==ChordMapEditMode::variable?
                    std::min<std::uint16_t>(1,edge.maxBeats):edge.maxBeats);
        }
    }
    if(!setting){
        root.children.push_back(leaf(editModeTag,Bytes(8)));
        setting=&root.children.back();
        put32(setting->data,0,1);
    }
    put32(setting->data,4,mode==ChordMapEditMode::variable?1:0);
}
void setChordMapName(Chunk& root,const std::string& name) {
    if(name==chordMapName(root))return;
    const auto encoded=mapName(name,40);
    auto& header=required(root,"perh").data;
    std::fill_n(header.begin(),40,0);
    std::copy(encoded.begin(),encoded.end(),header.begin());
}
void setChordMapKey(Chunk& root,music::ChordKey key) {
    auto& header=required(root,"perh").data;
    const auto previous=read32(header,40);
    if((key.root>23&&key.root!=(previous>>24))||key.scale>music::harmonyPatternMask)
        throw std::runtime_error("ChordMap key needs a root from 0 to 23 and a 24-bit scale");
    put32(header,40,(std::uint32_t{key.root}<<24)|key.scale);
}
Chunk newChordMap(const std::string& name) {
    const auto encoded=mapName(name,40);
    Bytes header(48);
    std::copy(encoded.begin(),encoded.end(),header.begin());
    put32(header,40,0x0cab5ab5);put32(header,44,1);
    const auto identity=newGuid();
    auto root=container("RIFF","DMPR",{leaf("perh",std::move(header)),leaf("guid",Bytes(identity.begin(),identity.end())),
        leaf("chdt",{20,0}),container("LIST","chpl"),container("LIST","cmap"),container("LIST","spsq")});
    auto& palette=required(root,"LIST","chpl");
    for(std::uint8_t pitch=0;pitch<24;++pitch)palette.children.push_back(newChord(root,pitch));
    return root;
}
ChordMapView inspectChordMap(const Chunk& root) {
    if(root.id!="RIFF"||root.type!="DMPR")throw std::runtime_error("Expected DMPR ChordMap");
    ChordMapView result;
    result.name=chordMapName(root);
    result.key=chordMapKey(root);
    const Database database(root);
    const auto layout=positions(root);
    if(const auto* palette=optionalChunk(root,"LIST","chpl"))
        for(const auto& child:palette->children)if(listOf(child,"chrd"))result.palette.push_back(readChord(child,database));
    std::set<std::uint16_t> ids;
    for(const auto& entry:required(root,"LIST","cmap").children) {
        if(!listOf(entry,"choe"))continue;
        const auto& header=required(entry,"cheh").data;
        const auto id=read16(header,4);
        if(!ids.insert(id).second)throw std::runtime_error("Duplicate ChordMap node ID");
        ChordMapNode node{id,read32(header,0),readChord(required(entry,"LIST","chrd"),database),{},{}};
        if(const auto at=layout.find(id);at!=layout.end())node.position=at->second;
        const auto& bytes=required(entry,"ncsq").data;
        const auto size=stride(bytes,12);
        for(std::size_t at=2;at<bytes.size();at+=size)node.connections.push_back(readConnection(bytes,at));
        result.nodes.push_back(std::move(node));
    }
    if(const auto* list=optionalChunk(root,"LIST","spsq"))for(const auto& entry:list->children) {
        if(!listOf(entry,"spst"))continue;
        const auto& header=required(entry,"spsh").data;
        ChordMapSignpost sign{read32(header,0),read32(header,4),readChord(required(entry,"LIST","chrd"),database),{}};
        if(const auto* cadence=optionalChunk(entry,"LIST","cade"))for(const auto& chord:cadence->children)
            if(listOf(chord,"chrd"))sign.cadences.push_back(readChord(chord,database));
        result.signposts.push_back(std::move(sign));
    }
    return result;
}
std::uint16_t addChordMapNode(Chunk& root,std::optional<std::size_t> palette) {
    return appendGraphChord(root,palette,0);
}
std::uint16_t addDefaultChordMapNode(Chunk& root) {
    return appendGraphChord(root,std::nullopt,root2C);
}
bool sameChordMapHarmony(const ChordMapChord& a,const ChordMapChord& b) {
    return std::equal(a.subChords.begin(),a.subChords.end(),b.subChords.begin(),b.subChords.end(),
        [](const auto& x,const auto& y){return x.harmony==y.harmony;});
}
std::pair<std::uint16_t,std::uint16_t> insertChordMapSignpostPair(Chunk& root,std::size_t signpost) {
    auto& graph=required(root,"LIST","cmap");
    const auto& chord=required(signpostAt(root,signpost),"LIST","chrd");
    const auto used=usedNodeIds(graph);
    const auto start=nextNodeId(used),end=nextNodeId(used,static_cast<std::uint32_t>(start)+1);
    auto first=graphNode(start,chordMapStartSignpost,chord);
    auto last=graphNode(end,chordMapEndSignpost,chord);
    graph.children.reserve(graph.children.size()+2);
    graph.children.push_back(std::move(first));
    graph.children.push_back(std::move(last));
    return {start,end};
}
void setChordMapNode(Chunk& root,std::uint16_t id,std::uint32_t flags) {
    put32(required(nodeAt(root,id),"cheh").data,0,flags);
}
void setChordMapNodePosition(Chunk& root,std::uint16_t id,ChordMapPosition position) {
    (void)nodeAt(root,id);
    if(position.x<0||position.x>layoutLimit||position.y<0||position.y>layoutLimit)
        throw std::runtime_error("ChordMap node position is outside the canvas");
    auto* layout=optionalChunk(root,layoutTag);
    if(!layout) {
        root.children.push_back(leaf(layoutTag,{1,0,0,0}));layout=&root.children.back();
    }
    auto& bytes=layout->data;
    if(!validLayout(bytes))throw std::runtime_error("Unknown ChordMap canvas layout version");
    const auto at=positionRecord(bytes,id).value_or(bytes.size());
    if(at==bytes.size())bytes.resize(at+layoutRecord);
    put16(bytes,at,id);put32(bytes,at+4,static_cast<std::uint32_t>(position.x));put32(bytes,at+8,static_cast<std::uint32_t>(position.y));
}
void deleteChordMapNode(Chunk& root,std::uint16_t id) {
    auto& graph=required(root,"LIST","cmap");
    const auto found=findNode(graph,id);
    if(found==graph.children.end())throw std::runtime_error("ChordMap node does not exist");
    if(id)for(auto& entry:graph.children) {
        if(!listOf(entry,"choe")||&entry==&*found)continue;
        auto& bytes=required(entry,"ncsq").data;
        const auto size=stride(bytes,12);
        Bytes kept(bytes.begin(),bytes.begin()+2);
        for(std::size_t at=2;at<bytes.size();at+=size)
            if(readConnection(bytes,at).destination!=id)kept.insert(kept.end(),bytes.begin()+at,bytes.begin()+at+size);
        bytes=std::move(kept);
    }
    graph.children.erase(found);
    if(auto* layout=optionalChunk(root,layoutTag))
        if(const auto at=positionRecord(layout->data,id))
            layout->data.erase(layout->data.begin()+*at,layout->data.begin()+*at+layoutRecord);
}
void setChordMapChordName(Chunk& root,ChordMapChordAddress address,const std::string& name) {
    auto& bytes=nameChunk(chordAt(root,address)).data;
    if(name==paddedName(bytes))return;
    auto encoded=mapName(name,512);
    encoded.resize(std::max(encoded.size(),bytes.size()));
    bytes=std::move(encoded);
}
void setChordMapSubChord(Chunk& root,ChordMapChordAddress address,std::size_t layer,ChordMapSubChord value) {
    auto& ids=required(chordAt(root,address),"sbcn").data;
    if(layer>=ids.size()/2)throw std::runtime_error("Select an existing SubChord layer");
    const auto index=read16(ids,2*layer);
    const auto previous=Database(root).at(index);
    if(address.owner==ChordMapChordOwner::palette&&value.harmony.root!=readSubChord(previous).harmony.root)
        throw std::runtime_error("The palette's chord root is fixed");
    const auto record=writeSubChord(previous.size(),value,previous);
    if(std::equal(record.begin(),record.end(),previous.begin()))return;
    put16(ids,2*layer,appendSubChord(root,value,previous));
}
std::size_t setChordMapConnection(Chunk& root,std::uint16_t source,std::optional<std::size_t> index,ChordMapConnection value) {
    auto& bytes=required(nodeAt(root,source),"ncsq").data;
    const auto size=stride(bytes,12),count=(bytes.size()-2)/size;
    if(index&&*index>=count)throw std::runtime_error("Select an existing connection");
    if(value.weight>100||value.minBeats>value.maxBeats)
        throw std::runtime_error("Connection needs a weight from 0 to 100 and a valid beat range");
    if(value.destination)(void)nodeAt(root,value.destination);
    if(!index)bytes.resize(bytes.size()+size);
    const auto edited=index.value_or(count);
    writeConnection(bytes,2+edited*size,value);
    return edited;
}
void deleteChordMapConnection(Chunk& root,std::uint16_t source,std::size_t index) {
    auto& bytes=required(nodeAt(root,source),"ncsq").data;
    const auto size=stride(bytes,12);
    if(index>=(bytes.size()-2)/size)throw std::runtime_error("Select an existing connection");
    const auto at=bytes.begin()+2+index*size;
    bytes.erase(at,at+size);
}
std::size_t addChordMapSignpost(Chunk& root,std::uint16_t node,std::uint32_t groups) {
    validateGroups(groups);
    return appendSignpost(root,required(nodeAt(root,node),"LIST","chrd"),groups);
}
std::size_t addDefaultChordMapSignpost(Chunk& root) {
    if(kind(root)!=Kind::chordMap)throw std::runtime_error("Expected DMPR ChordMap");
    return appendSignpost(root,newChord(root,root2C),0);
}
CopiedChordMapSignpostChord copyChordMapSignpostChord(const Chunk& root,std::size_t signpost) {
    CopiedChordMapSignpostChord result{required(signpostAt(root,signpost),"LIST","chrd"),{}};
    const auto& ids=required(result.chord,"sbcn").data;
    const Database database(root);
    for(std::size_t at=0;at<ids.size();at+=2) {
        const auto record=database.at(read16(ids,at));
        result.subChords.emplace_back(record.begin(),record.end());
    }
    return result;
}
void pasteChordMapSignpostChord(Chunk& root,std::size_t signpost,const CopiedChordMapSignpostChord& value) {
    auto& target=required(signpostAt(root,signpost),"LIST","chrd");
    auto& database=required(root,"chdt").data;
    auto records=database;
    const auto size=stride(records,20);
    auto chord=value.chord;
    auto& ids=required(chord,"sbcn").data;
    if(ids.size()!=2*value.subChords.size())throw std::runtime_error("Invalid copied SignPost chord");
    for(std::size_t i=0;i<value.subChords.size();++i) {
        const auto& record=value.subChords[i];
        if(record.size()!=size)throw std::runtime_error("Incompatible SignPost SubChord record size");
        put16(ids,2*i,internSubChord(records,size,record));
    }
    database=std::move(records);
    target=std::move(chord);
}
void setChordMapSignpost(Chunk& root,std::size_t index,std::uint32_t groups,std::uint32_t flags) {
    auto& bytes=required(signpostAt(root,index),"spsh").data;
    if(groups!=read32(bytes,0))validateGroups(groups);
    put32(bytes,0,groups);put32(bytes,4,flags);
}
void toggleChordMapSignpostGroup(Chunk& root,std::size_t index,std::uint32_t group) {
    if(!std::has_single_bit(group)||(group&~signpostGroupMask))
        throw std::runtime_error("Choose one SignPost group A–F or 1–7");
    auto& bytes=required(signpostAt(root,index),"spsh").data;
    put32(bytes,0,read32(bytes,0)^group);
}
void deleteChordMapSignpost(Chunk& root,std::size_t index) {
    auto& list=required(root,"LIST","spsq");
    list.children.erase(nth(list,"spst",index));
}
void addChordMapCadence(Chunk& root,std::size_t index,std::uint16_t node) {
    auto chord=required(nodeAt(root,node),"LIST","chrd");
    cadenceWithSpace(root,index).children.push_back(std::move(chord));
}
void addDefaultChordMapCadence(Chunk& root,std::size_t signpost) {
    auto& list=cadenceWithSpace(root,signpost);
    list.children.push_back(newChord(root,root2C));
}
void deleteChordMapCadence(Chunk& root,std::size_t index,std::size_t cadence) {
    auto& list=required(signpostAt(root,index),"LIST","cade");
    list.children.erase(nth(list,"chrd",cadence));
}
}
