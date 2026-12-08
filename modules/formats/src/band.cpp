#include <producer/formats/band.h>
#include <producer/formats/directmusic.h>
#include <producer/formats/style.h>
#include <algorithm>
#include <set>
#include <stdexcept>

namespace producer::formats::directmusic {
namespace {
template<class C>auto* unique(C& parent,const std::string& id,const std::string& type="") {
    if(std::count_if(parent.children.begin(),parent.children.end(),[&](const auto& c){return c.id==id&&(type.empty()||c.type==type);})>1)
        throw std::runtime_error("Ambiguous Band chunk: "+id+type);
    return parent.find(id,type);
}
template<class C>auto& required(C& p,const std::string& id,const std::string& type="") {
    auto* c=unique(p,id,type);if(!c)throw std::runtime_error("Missing Band chunk: "+id+type);return *c;
}
template<class C>auto& itemAt(C& parent,const std::string& type,std::size_t index) {
    for(auto& child:parent.children)if(child.id=="LIST"&&child.type==type&&index--==0)return child;
    throw std::runtime_error("Band item index is stale");
}
template<class C>auto& eventsAt(C& segment,std::size_t index) {
    if(kind(segment)!=Kind::segment)throw std::runtime_error("Expected Segment Band owner");
    auto& tracks=required(segment,"LIST","trkl").children;
    if(index>=tracks.size())throw std::runtime_error("Band track index is stale");
    auto& track=tracks[index];const auto& h=required(track,"trkh").data;
    const std::uint8_t tail[]{0x9b,0xb3,0xd1,0x11,0x87,4,0,0x60,8,0x93,0xb1,0xbd};
    if(track.id!="RIFF"||track.type!="DMTK"||h.size()<32||read32(h,0)!=0xd2ac2894||!std::equal(std::begin(tail),std::end(tail),h.begin()+4)||!read32(h,20))
        throw std::runtime_error("Expected grouped Band track");
    return required(required(track,"RIFF","DMBT"),"LIST","lbdl");
}
std::vector<const BandEvent*> chronological(const std::vector<BandEvent>& events){std::vector<const BandEvent*> result;for(const auto& e:events)result.push_back(&e);std::stable_sort(result.begin(),result.end(),[](const auto* a,const auto* b){return a->physical<b->physical;});return result;}
constexpr auto halionReferenceType="hpgr";
constexpr std::size_t maximumReferenceText=16384;

HalionProgramReference halionReference(const Chunk& ref){
    const auto& header=required(ref,"hpgh").data;
    if(header.size()!=8||read32(header,0)!=1||read32(header,4)>1)
        throw std::runtime_error("Invalid HALion Program reference");
    const auto string=[&](const char* id){
        const auto& bytes=required(ref,id).data;
        if(bytes.size()>maximumReferenceText*2||bytes.size()<2||read16(bytes,bytes.size()-2)!=0)
            throw std::runtime_error("Invalid HALion Program reference text");
        return decodeUtf16le(bytes);
    };
    return {static_cast<HalionProgramSource>(read32(header,4)),string("name"),string("libr"),string("file")};
}

Chunk writeHalionReference(const HalionProgramReference& ref){
    Bytes header(8);
    put32(header,0,1);
    put32(header,4,static_cast<std::uint32_t>(ref.source));
    return container("LIST",halionReferenceType,{leaf("hpgh",std::move(header)),
        leaf("name",utf16le(ref.name)),leaf("libr",utf16le(ref.library)),leaf("file",utf16le(ref.location))});
}

void validate(const BandInstrument& i) {
    if(i.pchannel>=bandChannelLimit||(i.patch&~0x807f7f7fu)||i.pan>127||i.volume>127)
        throw std::runtime_error("Invalid Band instrument");
    if(i.collection&&(i.collection->id!="LIST"||i.collection->type!="DMRF"))throw std::runtime_error("Invalid collection descriptor");
    if((i.flags&0x80)&&!i.transpose)throw std::runtime_error("Band transpose is marked valid but its field is absent");
    if(const auto& ref=i.halionProgram){
        const auto validText=[](const std::string& value){
            return value.size()<maximumReferenceText&&value.find('\0')==std::string::npos;
        };
        if(i.collection||ref->name.empty()||ref->location.empty()||
            !validText(ref->name)||!validText(ref->library)||!validText(ref->location)||
            (ref->source!=HalionProgramSource::factory&&ref->source!=HalionProgramSource::localFile)||
            (ref->source==HalionProgramSource::factory&&(!ref->location.starts_with("vstsound://")||
                ref->location.find_first_of("\r\n")!=std::string::npos)))
            throw std::runtime_error("Invalid HALion Program reference");
    }
}
void write(Chunk& item,const BandInstrument& value) {
    auto& b=required(item,"bins").data;if(b.size()<34)throw std::runtime_error("Truncated Band instrument");
    put32(b,0,value.patch);put32(b,24,value.pchannel);put32(b,28,value.flags);
    for(std::size_t i=0;i<4;++i)put32(b,8+i*4,value.keys[i]);b[32]=value.pan;b[33]=value.volume;
    if(value.transpose){if(b.size()<36)b.resize(36);put16(b,34,static_cast<std::uint16_t>(*value.transpose));}
    if(value.priority){if(b.size()<40)b.resize(40);put32(b,36,*value.priority);}
    if(value.pitchBendRange){if(b.size()<42)b.resize(42);put16(b,40,static_cast<std::uint16_t>(*value.pitchBendRange));}
    auto* ref=unique(item,"LIST","DMRF");
    if(value.collection){if(ref)*ref=*value.collection;else item.children.push_back(*value.collection);}
    else if(ref)item.children.erase(std::remove_if(item.children.begin(),item.children.end(),[](const auto& c){return c.id=="LIST"&&c.type=="DMRF";}),item.children.end());
    auto* program=unique(item,"LIST",halionReferenceType);
    if(value.halionProgram){
        if(!program)item.children.push_back(writeHalionReference(*value.halionProgram));
        else if(halionReference(*program)!=*value.halionProgram)*program=writeHalionReference(*value.halionProgram);
    }else if(program)std::erase_if(item.children,[](const auto& c){return c.id=="LIST"&&c.type==halionReferenceType;});
}
Chunk newInstrument(const BandInstrument& value) {
    auto item=container("LIST","lbin",{leaf("bins",Bytes(44))});
    write(item,value);
    return item;
}
template<class Node,class Visit>
bool visitHalionPrograms(Node& root,const Visit& visit) {
    bool matched=false;
    if(kind(root)==Kind::band){
        if(auto* list=unique(root,"LIST","lbil"))for(auto& item:list->children){
            if(item.id=="LIST"&&item.type=="lbin")
                if(auto* program=unique(item,"LIST",halionReferenceType))
                    matched|=visit(*program,halionReference(*program));
        }
    }else if(root.id=="LIST"&&root.type==sequenceArticulationList){
        for(auto& item:root.children)
            if(item.id=="LIST"&&item.type==sequenceArticulationDefinition)
                if(auto* program=unique(item,"LIST",halionReferenceType))
                    matched|=visit(*program,halionReference(*program));
    }else for(auto& child:root.children)
        if(child.container())matched|=visitHalionPrograms(child,visit);
    return matched;
}
}
HalionProgramReference inspectHalionProgramReference(const Chunk& chunk) {
    if(chunk.id!="LIST"||chunk.type!=halionReferenceType)throw std::runtime_error("Expected HALion Program reference");
    auto reference=halionReference(chunk);
    validate(BandInstrument{.halionProgram=reference});
    return reference;
}
Chunk makeHalionProgramReference(const HalionProgramReference& reference) {
    validate(BandInstrument{.halionProgram=reference});
    return writeHalionReference(reference);
}
Chunk newBand(const std::string& name,bool defaults) {
    const auto id=newGuid();auto band=container("RIFF","DMBD",{leaf("guid",Bytes(id.begin(),id.end())),container("LIST","lbil")});setDocumentName(band,name);
    if(defaults)for(std::uint32_t channel=0;channel<16;++channel){BandInstrument i;i.pchannel=channel;if(channel==9)i.patch=0x80000000u;insertBandInstrument(band,i);}
    return band;
}
const Chunk& bandAt(const Chunk& root,BandAddress at) {
    if(at.scope==BandScope::style){
        if(kind(root)!=Kind::style)throw std::runtime_error("Expected Style Band owner");
        for(const auto& child:root.children)if(kind(child)==Kind::band&&at.event--==0)return child;
        throw std::runtime_error("Stale Style Band selection");
    }
    if(at.scope==BandScope::motif)return required(stylePatternAt(root,at.track),"RIFF","DMBD");
    if(at.standalone()){if(kind(root)!=Kind::band)throw std::runtime_error("Expected standalone Band");return root;}
    return required(itemAt(eventsAt(root,at.track),"lbnd",at.event),"RIFF","DMBD");
}
Chunk& bandAt(Chunk& root,BandAddress at){return const_cast<Chunk&>(bandAt(static_cast<const Chunk&>(root),at));}
BandView inspectBand(const Chunk& band) {
    if(kind(band)!=Kind::band)throw std::runtime_error("Expected DMBD Band");BandView view;view.name=documentName(band);
    if(const auto* items=unique(band,"LIST","lbil"))for(const auto& item:items->children)if(item.id=="LIST"&&item.type=="lbin"){
        const auto& b=required(item,"bins").data;if(b.size()<34)throw std::runtime_error("Truncated Band instrument");
        BandInstrument i;i.patch=read32(b,0);i.pchannel=read32(b,24);i.flags=read32(b,28);i.pan=b[32];i.volume=b[33];
        if(b.size()>=36)i.transpose=readSigned16(b,34);
        if(b.size()>=40)i.priority=read32(b,36);
        if(b.size()>=42)i.pitchBendRange=readSigned16(b,40);
        for(std::size_t key=0;key<4;++key)i.keys[key]=read32(b,8+key*4);if(const auto* ref=unique(item,"LIST","DMRF"))i.collection=*ref;
        if(const auto* ref=unique(item,"LIST",halionReferenceType))i.halionProgram=halionReference(*ref);
        validate(i);if(std::any_of(view.instruments.begin(),view.instruments.end(),[&](const auto& p){return p.pchannel==i.pchannel;}))throw std::runtime_error("Duplicate Band PChannel");
        view.instruments.push_back(std::move(i));
    }
    return view;
}
bool rewriteHalionProgramFiles(Chunk& root,const std::function<std::string(const std::string&)>& transform) {
    return visitHalionPrograms(root,[&](Chunk& program,const HalionProgramReference& before){
        if(before.source!=HalionProgramSource::localFile)return false;
        const auto stored=transform(before.location);
        if(stored==before.location)return false;
        if(stored.empty()||stored.size()>=maximumReferenceText||stored.find('\0')!=std::string::npos)
            throw std::runtime_error("Invalid HALion Program file path");
        required(program,"file").data=utf16le(stored);
        return true;
    });
}
bool hasRelativeHalionProgramFiles(const Chunk& root) {
    return visitHalionPrograms(root,[](const Chunk&,const HalionProgramReference& ref){
        return ref.source==HalionProgramSource::localFile&&!std::filesystem::path(ref.location).is_absolute();
    });
}
std::vector<BandEvent> inspectBands(const Chunk& segment) {
    const auto& tracks=required(segment,"LIST","trkl").children;std::vector<BandEvent> result;
    for(std::size_t track=0;track<tracks.size();++track){const auto* h=unique(tracks[track],"trkh");if(!h||h->data.size()<32||read32(h->data,0)!=0xd2ac2894)continue;
        const bool milliseconds=(trackFlags(segment,track)&trackClockTime)!=0;
        std::size_t index=0;for(const auto& entry:eventsAt(segment,track).children)if(entry.id=="LIST"&&entry.type=="lbnd"){
            const auto* old=unique(entry,"bdih");const auto* header=unique(entry,"bd2h");if((old&&header)||(!old&&!header)||(header&&header->data.size()<8)||(old&&old->data.size()<4))throw std::runtime_error("Ambiguous or truncated Band time header");
            const auto logical=readSigned32((header?header:old)->data,0);const auto physical=header?readSigned32(header->data,4):logical;
            result.push_back({{track,index++},logical,physical,inspectBand(required(entry,"RIFF","DMBD")),read32(h->data,20),milliseconds});
        }
    }
    return result;
}
const BandEvent* activeBand(std::span<const BandEvent> bands,music::Tick at,std::uint32_t groups,
    std::optional<std::uint32_t> channel) noexcept {
    const BandEvent* result=nullptr;
    for(const auto& event:bands){
        if(!(event.groups&groups)||event.physical>at||(result&&event.physical<result->physical))continue;
        if(channel&&std::none_of(event.band.instruments.begin(),event.band.instruments.end(),[&](const auto& i){
            return i.pchannel==*channel&&(i.flags&1u);
        }))continue;
        result=&event;
    }
    return result;
}
void changeBandInstrument(Chunk& band,std::size_t index,const BandInstrument& value) {
    validate(value);const auto view=inspectBand(band);if(index>=view.instruments.size())throw std::runtime_error("Band instrument index is stale");
    for(std::size_t i=0;i<view.instruments.size();++i)if(i!=index&&view.instruments[i].pchannel==value.pchannel)throw std::runtime_error("Duplicate Band PChannel");
    write(itemAt(required(band,"LIST","lbil"),"lbin",index),value);
}
std::size_t insertBandInstrument(Chunk& band,const BandInstrument& value) {
    validate(value);const auto view=inspectBand(band);if(std::any_of(view.instruments.begin(),view.instruments.end(),[&](const auto& i){return i.pchannel==value.pchannel;}))throw std::runtime_error("Duplicate Band PChannel");
    auto* items=unique(band,"LIST","lbil");if(!items){band.children.push_back(container("LIST","lbil"));items=&band.children.back();}
    items->children.push_back(newInstrument(value));return view.instruments.size();
}
void deleteBandInstrument(Chunk& band,std::size_t index) {
    (void)inspectBand(band);auto& list=required(band,"LIST","lbil");auto& item=itemAt(list,"lbin",index);const auto at=static_cast<std::size_t>(&item-list.children.data());list.children.erase(list.children.begin()+static_cast<std::ptrdiff_t>(at));
}
void setBandPChannels(Chunk& band,std::span<const std::uint32_t> channels) {
    const auto view=inspectBand(band);
    const std::set<std::uint32_t> requested(channels.begin(),channels.end());
    if(requested.size()!=channels.size()||(!requested.empty()&&*requested.rbegin()>=bandChannelLimit))
        throw std::runtime_error("Invalid or duplicate Band PChannel");
    auto* existing=unique(band,"LIST","lbil");
    if(!existing&&requested.empty())return;
    auto list=existing?*existing:container("LIST","lbil");
    std::erase_if(list.children,[&](const auto& child){
        return child.id=="LIST"&&child.type=="lbin"&&!requested.contains(read32(required(child,"bins").data,24));
    });
    for(const auto channel:requested){
        if(std::any_of(view.instruments.begin(),view.instruments.end(),[channel](const auto& i){return i.pchannel==channel;}))continue;
        BandInstrument value;
        value.pchannel=channel;
        value.patch=channel%16==9?0x80000000u:0u;
        value.volume=64;
        list.children.push_back(newInstrument(value));
    }
    if(existing)*existing=std::move(list);
    else band.children.push_back(std::move(list));
}
std::size_t setBandEvent(Chunk& segment,std::size_t track,std::optional<std::size_t> index,music::Tick logical,music::Tick physical,const Chunk& band) {
    (void)inspectBand(band);if(logical<0||logical>INT32_MAX||physical<INT32_MIN||physical>INT32_MAX)throw std::runtime_error("Band event time outside native range");
    auto& list=eventsAt(segment,track);
    if(index){auto& entry=itemAt(list,"lbnd",*index);auto* old=unique(entry,"bdih");auto* header=unique(entry,"bd2h");
        if((old&&header)||(!old&&!header))throw std::runtime_error("Ambiguous Band time header");
        if(!header){if(old->data.size()<4)throw std::runtime_error("Truncated Band time header");if(logical==physical){put32(old->data,0,static_cast<std::uint32_t>(logical));required(entry,"RIFF","DMBD")=band;return *index;}old->id="bd2h";old->data.insert(old->data.begin()+4,4,0);header=old;}
        if(header->data.size()<8)throw std::runtime_error("Truncated Band time header");put32(header->data,0,static_cast<std::uint32_t>(logical));put32(header->data,4,static_cast<std::uint32_t>(physical));required(entry,"RIFF","DMBD")=band;return *index;
    }
    const auto ordinal=static_cast<std::size_t>(std::count_if(list.children.begin(),list.children.end(),[](const auto& c){return c.id=="LIST"&&c.type=="lbnd";}));
    Bytes h(8);put32(h,0,static_cast<std::uint32_t>(logical));put32(h,4,static_cast<std::uint32_t>(physical));list.children.push_back(container("LIST","lbnd",{leaf("bd2h",h),band}));return ordinal;
}
void deleteBandEvent(Chunk& segment,BandAddress at){auto& list=eventsAt(segment,at.track);auto& item=itemAt(list,"lbnd",at.event);const auto pos=&item-list.children.data();list.children.erase(list.children.begin()+pos);}
std::uint64_t bandProgramKey(const BandInstrument& instrument) noexcept {
    if(instrument.collection)return 0;
    return bandProgramKey(instrument.patch,instrument.halionProgram?&*instrument.halionProgram:nullptr);
}
std::uint64_t bandProgramKey(std::uint32_t patch,const HalionProgramReference* program) noexcept {
    if(!program)return std::uint64_t(patch)+1;
    std::uint64_t hash=14695981039346656037ull;
    for(const unsigned char byte:program->location){
        hash^=byte;
        hash*=1099511628211ull;
    }
    return hash|(std::uint64_t{1}<<63);
}
std::vector<music::TimedMidi> bandMidi(const std::vector<BandEvent>& bands) {
    std::vector<music::TimedMidi> events;
    for(const auto* entry:chronological(bands))for(const auto& i:entry->band.instruments){const auto send=[&](std::uint8_t status,unsigned a,unsigned b=0){if(events.size()>=2000000)throw std::runtime_error("Band MIDI event capacity exceeded");events.push_back({entry->physical,{i.pchannel,status,static_cast<std::uint8_t>(a),static_cast<std::uint8_t>(b)},0,entry->groups,entry->milliseconds});
        if(status==0xc0){
            events.back().percussion=bool(i.patch&0x80000000u);
            events.back().message.instrumentProgram=bandProgramKey(i);
        }
    };
        if(i.flags&2){send(0xb0,0,(i.patch>>16)&127);send(0xb0,32,(i.patch>>8)&127);}if(i.flags&1)send(0xc0,i.patch&127);
        if(i.flags&0x20)send(0xb0,10,i.pan);if(i.flags&0x40)send(0xb0,7,i.volume);
    }
    return events;
}
CollectionReference bandCollection(const Chunk& descriptor){
    if(descriptor.id!="LIST"||descriptor.type!="DMRF")throw std::runtime_error("Expected collection reference");const auto& h=required(descriptor,"refh").data;
    const std::uint8_t cls[]{0xb0,0xf4,0x0f,0x48,0xb2,0x28,0xd1,0x11,0xbe,0xf7,0,0xc0,0x4f,0xbf,0x8f,0xef};
    if(h.size()<20||!std::equal(std::begin(cls),std::end(cls),h.begin()))throw std::runtime_error("Unsupported collection class");const auto flags=read32(h,16);if(!(flags&2)||(flags&(32u|64u|1024u|2048u)))throw std::runtime_error("Unsupported collection reference location");
    CollectionReference ref;if(flags&1){const auto& id=required(descriptor,"guid").data;if(id.size()!=16)throw std::runtime_error("Invalid collection identity");ref.identity=readGuid(id,0);}if(flags&16)ref.filename=decodeUtf16le(required(descriptor,"file").data);
    if(!ref.identity&&ref.filename.empty())throw std::runtime_error("Collection reference has no identity or filename");return ref;
}
std::vector<music::ChannelChange> bandChannels(const std::vector<BandEvent>& bands){std::vector<music::ChannelChange> result;for(const auto* entry:chronological(bands))for(const auto& i:entry->band.instruments)if(i.flags&0x80)result.push_back({entry->physical,i.pchannel,i.transpose,entry->groups,entry->milliseconds});return result;}
void assignBandCollection(Chunk& band,std::size_t index,const Chunk& collection,std::size_t selected){
    const auto& id=required(collection,"dlid").data;if(kind(collection)!=Kind::dls||id.size()!=16)throw std::runtime_error("DLS collection needs a valid identity");const auto dls=inspectDls(collection);const auto& instrument=dls.instruments.at(selected);
    auto i=inspectBand(band).instruments.at(index);Bytes h(20);const std::uint8_t cls[]{0xb0,0xf4,0x0f,0x48,0xb2,0x28,0xd1,0x11,0xbe,0xf7,0,0xc0,0x4f,0xbf,0x8f,0xef};std::copy(std::begin(cls),std::end(cls),h.begin());put32(h,16,3);
    auto descriptor=i.collection.value_or(container("LIST","DMRF"));
    if(auto* old=unique(descriptor,"refh")){
        if(old->data.size()<20)throw std::runtime_error("Truncated collection reference header");
        const auto* oldId=unique(descriptor,"guid");
        const auto flags=read32(old->data,16);
        if((flags&19u)==19u&&std::equal(std::begin(cls),std::end(cls),old->data.begin())&&oldId&&oldId->data==id){
            const auto* file=unique(descriptor,"file");
            if(file&&!decodeUtf16le(file->data).empty())put32(h,16,19);
        }
        std::copy(h.begin(),h.end(),old->data.begin());
    }
    else descriptor.children.push_back(leaf("refh",h));
    if(auto* old=unique(descriptor,"guid"))old->data=id;else descriptor.children.push_back(leaf("guid",id));
    i.halionProgram.reset();i.collection=std::move(descriptor);i.patch=(instrument.bank&0x80000000u)|((instrument.bank&0x7f7f)<<8)|instrument.program;i.flags=(i.flags&~(0x100u|0x200u|0x400u|0x1000u))|3;changeBandInstrument(band,index,i);
}
}
