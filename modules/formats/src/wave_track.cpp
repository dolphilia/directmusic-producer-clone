#include <producer/formats/wave_track.h>
#include <producer/formats/container.h>
#include <producer/formats/wave_edit.h>
#include <algorithm>
#include <bit>
#include <cmath>
#include <set>
#include <stdexcept>
#include <tuple>

namespace producer::formats::directmusic {
namespace {
constexpr Guid waveClass{0x54,0x71,0x66,0x8a,0xcb,0xf9,0xd2,0x11,0xad,0x8a,0,0x60,0xb0,0x57,0x5a,0xbc};
constexpr Guid layerDesign{0x7f,0x6e,0xd3,0x50,0x9d,0xc0,0x4c,0x4a,0xa2,0xf2,0xf5,0x3e,0xb7,0xe8,0xa4,0x38};
template<class C> auto* optional(C& c,const std::string& id,const std::string& type="") {
    if(std::count_if(c.children.begin(),c.children.end(),[&](const auto& n){return n.id==id&&(type.empty()||n.type==type);})>1)throw std::runtime_error("Ambiguous Wave field: "+id+type);
    return c.find(id,type);
}
template<class C> auto& required(C& c,const std::string& id,const std::string& type="") {auto* n=optional(c,id,type);if(!n)throw std::runtime_error("Missing Wave field: "+id+type);return *n;}
template<class C> auto& nth(C& c,const std::string& type,std::size_t index) {for(auto& n:c.children)if(n.id=="LIST"&&n.type==type&&index--==0)return n;throw std::runtime_error("Stale Wave selection");}
template<class C> auto& track(C& root,std::size_t index) {auto& tracks=required(root,"LIST","trkl").children;if(index>=tracks.size())throw std::runtime_error("Stale Wave track");auto& t=tracks[index];const auto& h=required(t,"trkh").data;if(h.size()<32||readGuid(h,0)!=waveTrackIdentity())throw std::runtime_error("Expected a Wave track");return t;}
template<class C> auto& part(C& root,std::size_t t,std::size_t p){return nth(required(track(root,t),"LIST","wavt"),"wavp",p);}
template<class C> auto& item(C& root,WaveAddress at){return nth(required(part(root,at.track,at.part),"LIST","wavi"),"wave",at.item);}
bool clockTime(const Chunk& t) {
    if(const auto* config=optional(t,"trkx")){
        if(config->data.size()<8)throw std::runtime_error("Truncated Wave track config");
        return (read32(config->data,0)&0x40)!=0;
    }
    return false;
}
const Bytes& partData(const Chunk& pr) {
    const auto& data=required(pr,"waph").data;
    if(data.size()<24)throw std::runtime_error("Truncated Wave part header");
    return data;
}
bool waveEvent(const Chunk& c){return c.id=="LIST"&&c.type=="wave";}
// Producer stores the zero-based layer followed by the editor's inclusive
// loop points in wvcu. The runtime waih has its own loop fields.
constexpr std::size_t waveDesignSize=28;
std::optional<WaveLoopRange> readDesignLoop(const Chunk& event){
    const auto* design=event.find("wvcu");
    if(!design||design->data.size()<12)return {};
    const WaveLoopRange range{read32(design->data,4),read32(design->data,8)};
    if(range.end<=range.start)return {};
    return range;
}
Bytes& waveDesign(Chunk& event,std::size_t minimumSize){
    auto* design=optional(event,"wvcu");
    if(!design){
        Bytes payload(waveDesignSize);
        put32(payload,20,1);
        put32(payload,24,1);
        event.children.push_back(leaf("wvcu",std::move(payload)));
        design=&event.children.back();
    }
    // Producer accepts shorter versions too. Preserve their other fields
    // and any trailing bytes from later versions.
    if(design->data.size()<minimumSize)design->data.resize(minimumSize);
    return design->data;
}
void writeDesignLoop(Chunk& event,WaveLoopRange range){
    if(range.end<=range.start)throw std::runtime_error("Invalid Wave design loop endpoints");
    auto& design=waveDesign(event,12);
    put32(design,4,range.start);
    put32(design,8,range.end);
}
// Mac authoring metadata keeps the Part's layer count, including empty layers.
// Earlier Mac versions also stored each item's layer here.
bool knownLayerDesign(const Chunk& chunk){
    return chunk.data.size()==24&&readGuid(chunk.data,0)==layerDesign&&read32(chunk.data,16)==1;
}
std::uint32_t layerValue(const Chunk& root,std::uint32_t fallback,std::uint32_t max){
    const auto* design=root.find("qWLd");
    if(!design||!knownLayerDesign(*design))return fallback;
    const auto value=read32(design->data,20);
    return value<=max?value:fallback;
}
void setLayerValue(Chunk& root,std::uint32_t value){
    if(auto* design=optional(root,"qWLd")){
        if(!knownLayerDesign(*design))throw std::runtime_error("Unsupported Wave layer metadata");
        put32(design->data,20,value);
        return;
    }
    Bytes bytes(24);putGuid(bytes,0,layerDesign);put32(bytes,16,1);put32(bytes,20,value);
    root.children.push_back(leaf("qWLd",std::move(bytes)));
}
std::uint32_t itemLayer(const Chunk& item){
    const auto* design=item.find("wvcu");
    const auto native=design&&design->data.size()>=4?read32(design->data,0):0;
    return layerValue(item,native<waveLayerLimit?native:0,waveLayerLimit-1);
}
void setItemLayer(Chunk& item,std::uint32_t layer){
    if(auto* legacy=optional(item,"qWLd")){
        if(!knownLayerDesign(*legacy))throw std::runtime_error("Unsupported Wave layer metadata");
        put32(legacy->data,20,layer);
    }
    put32(waveDesign(item,4),0,layer);
}
std::uint32_t partLayers(const Chunk& part){
    auto count=std::max(1u,layerValue(part,1,waveLayerLimit));
    for(const auto& event:required(part,"LIST","wavi").children)
        if(waveEvent(event))count=std::max(count,itemLayer(event)+1);
    return count;
}
auto waveKey(WaveAddress at){return std::tuple(at.track,at.part,at.item);}
bool emptyPart(const Chunk& pr) {
    const auto& h=partData(pr);
    // Empty native lists can still contain metadata that this editor does not
    // understand. Do not discard it as a side effect of removing a lane.
    const auto* design=pr.find("qWLd");
    const bool knownChildren=pr.children.size()==(design?3u:2u)&&(!design||knownLayerDesign(*design));
    return knownChildren&&h.size()==24&&read32(h,16)<=static_cast<std::uint32_t>(WaveVariationMode::randomRow)
        &&required(pr,"LIST","wavi").children.empty();
}
std::uint32_t availableIndex(const Chunk& payload,std::uint32_t channel,std::uint32_t prefer,const Chunk* ignore=nullptr){
    std::set<std::uint32_t> used;
    for(const auto& pr:payload.children)if(pr.id=="LIST"&&pr.type=="wavp"&& &pr!=ignore){
        const auto& h=partData(pr);if(read32(h,8)==channel)used.insert(read32(h,20));
    }
    if(!used.contains(prefer))return prefer;
    std::uint32_t result=0;for(auto i:used){if(i!=result)break;++result;}return result;
}
void validatePartSettings(const WavePartSettings& settings){
    if(settings.pchannel>=0xfffffffcu||!settings.variations||settings.volume>0||settings.volume< -9600)
        throw std::runtime_error("Wave Part needs a valid PChannel, at least one variation and volume from -96 to 0 dB");
}
std::int64_t signed64(ByteView bytes,std::size_t at){return std::bit_cast<std::int64_t>(read64(bytes,at));}
void validate(const WavePlacement& p,bool hasSource) {
    if(p.time<0||p.offset<0||p.duration<(hasSource?1:0)||p.time>INT64_MAX-p.duration||p.volume>0)
        throw std::runtime_error("Invalid Wave placement timing or volume");
}
void write(Chunk& c,const WavePlacement& p) {validate(p,c.find("LIST","DMRF")!=nullptr);auto& h=required(c,"waih").data;if(h.size()<64)throw std::runtime_error("Truncated Wave item header");put32(h,0,static_cast<std::uint32_t>(p.volume));put32(h,4,static_cast<std::uint32_t>(p.pitch));put64(h,16,static_cast<std::uint64_t>(p.time));put64(h,24,static_cast<std::uint64_t>(p.offset));put64(h,40,static_cast<std::uint64_t>(p.duration));}
WavePlacement readPlacement(ByteView h,bool hasSource){
    if(h.size()<64)throw std::runtime_error("Truncated Wave item header");
    WavePlacement result{signed64(h,16),signed64(h,24),signed64(h,40),readSigned32(h,0),readSigned32(h,4)};
    validate(result,hasSource);return result;
}
CollectionReference reference(const Chunk& c) {
    const auto* descriptor=optional(c,"LIST","DMRF");
    if(!descriptor)return {};
    const auto& ref=*descriptor;const auto& h=required(ref,"refh").data;
    if(h.size()<20||readGuid(h,0)!=waveClass)throw std::runtime_error("Wave reference class mismatch");
    const auto flags=read32(h,16);if(!(flags&2)||(flags&(32u|64u|1024u|2048u)))throw std::runtime_error("Unsupported Wave reference location");
    CollectionReference result;if(flags&1){const auto& b=required(ref,"guid").data;if(b.size()!=16)throw std::runtime_error("Invalid Wave reference identity");result.identity=readGuid(b,0);}
    if(flags&16)result.filename=decodeUtf16le(required(ref,"file").data);
    if(!result.identity&&result.filename.empty())throw std::runtime_error("Wave reference has no identity or filename");return result;
}
Chunk waveReference(const Bytes& identity){
    Bytes header(20);
    putGuid(header,0,waveClass);
    put32(header,16,3);
    return container("LIST","DMRF",{leaf("refh",std::move(header)),leaf("guid",identity)});
}
std::size_t appendWaveItem(Chunk& pr,Chunk entry,std::uint32_t variations){
    if(!variations||(variations&read32(partData(pr),4))!=variations)
        throw std::runtime_error("Select variations belonging to the Wave part");
    auto& list=required(pr,"LIST","wavi").children;
    const auto index=std::count_if(list.begin(),list.end(),waveEvent);
    list.push_back(std::move(entry));
    return static_cast<std::size_t>(index);
}
}
Guid waveTrackIdentity(){return {0x61,0x64,0xd3,0xee,0xa5,0x9e,0xd3,0x11,0x9b,0xd1,0,0x80,0xc7,0x15,0x0a,0x74};}
std::vector<WaveItem> inspectWaveItems(const Chunk& root) {
    if(kind(root)!=Kind::segment)throw std::runtime_error("Expected Segment for Wave items");
    std::vector<WaveItem> result;const auto& tracks=required(root,"LIST","trkl").children;
    for(std::size_t t=0;t<tracks.size();++t){const auto& tr=tracks[t];if(tr.id!="RIFF"||tr.type!="DMTK")continue;const auto& th=required(tr,"trkh").data;if(th.size()<32)throw std::runtime_error("Truncated track header");if(readGuid(th,0)!=waveTrackIdentity())continue;
        const bool clock=clockTime(tr);
        const auto& payload=required(tr,"LIST","wavt");const auto& trackHeader=required(payload,"wath").data;
        if(trackHeader.size()<8)throw std::runtime_error("Truncated Wave track header");
        std::size_t p=0;for(const auto& pr:payload.children)if(pr.id=="LIST"&&pr.type=="wavp"){const auto& ph=required(pr,"waph").data;if(ph.size()<24)throw std::runtime_error("Truncated Wave part header");std::size_t i=0;
            for(const auto& it:required(pr,"LIST","wavi").children)if(waveEvent(it)){
                const auto& h=required(it,"waih").data;
                WaveItem value;
                value.reference=reference(it);
                value.placement=readPlacement(h,value.hasSource());value.address={t,p,i++};value.clockTime=clock;
                value.groups=read32(th,20);
                value.pchannel=read32(ph,8);value.partIndex=read32(ph,20);value.partVariations=read32(ph,4);
                value.partVolume=readSigned32(ph,0);value.trackVolume=readSigned32(trackHeader,0);
                value.trackFlags=read32(trackHeader,4);value.partFlags=read32(ph,16);value.lockToPart=read32(ph,12);
                value.flags=read32(h,60);value.variations=read32(h,8);
                value.logicalTime=readSigned32(h,48);
                if(h.size()>=68){value.volumeRange=read16(h,64);value.pitchRange=read16(h,66);}
                value.loopStart=read32(h,52);value.loopEnd=read32(h,56);
                value.designLoop=readDesignLoop(it);
                value.layer=itemLayer(it);
                if((value.loopStart||value.loopEnd)&&value.loopEnd<=value.loopStart)throw std::runtime_error("Unsupported Wave loop endpoints");
                result.push_back(std::move(value));
            }
            ++p;
        }
    }return result;
}
std::vector<WavePart> inspectWaveParts(const Chunk& root) {
    if(kind(root)!=Kind::segment)throw std::runtime_error("Expected Segment for Wave parts");
    std::vector<WavePart> result;const auto& tracks=required(root,"LIST","trkl").children;
    for(std::size_t t=0;t<tracks.size();++t){
        const auto& tr=tracks[t];if(tr.id!="RIFF"||tr.type!="DMTK")continue;
        const auto& h=required(tr,"trkh").data;if(h.size()<32)throw std::runtime_error("Truncated track header");
        if(readGuid(h,0)!=waveTrackIdentity())continue;
        const bool clock=clockTime(tr);
        std::size_t p=0;
        const auto& payload=required(tr,"LIST","wavt");
        const auto flags=read32(required(payload,"wath").data,4);
        for(const auto& pr:payload.children)if(pr.id=="LIST"&&pr.type=="wavp"){
            const auto& ph=partData(pr);const auto& events=required(pr,"LIST","wavi").children;
            WavePartView view;
            std::string name;
            if(const auto* design=pr.find("LIST","wplu")){
                if(const auto* label=design->find("UNAM")){
                    try{name=decodeUtf16le(label->data);}
                    catch(const std::runtime_error&){/* Keep opaque design metadata readable by the document. */}
                }
                if(const auto* ui=design->find("wpcu")){
                    if(ui->data.size()>=4)view.visibleVariations=read32(ui->data,0);
                    if(ui->data.size()>=16){
                        const auto zoom=readDouble(ui->data,8);
                        if(std::isfinite(zoom)&&zoom>=0.07&&zoom<=4.0)
                            view.layerHeight=static_cast<int>(std::lround(zoom*100.0));
                    }
                    if(ui->data.size()>=28){
                        // Original WaveStripMgr stores 0 for expanded and 1 for minimized.
                        const auto mode=read32(ui->data,24);
                        if(mode<=1)view.expanded=mode==0;
                    }
                }
            }
            result.push_back({{t,p++},{read32(ph,8),read32(ph,4),readSigned32(ph,0)},read32(ph,20),
                static_cast<std::size_t>(std::count_if(events.begin(),events.end(),waveEvent)),clock,emptyPart(pr),
                {read32(ph,12),read32(ph,16)&waveVariationModeMask},flags,partLayers(pr),view,std::move(name)});
        }
    }
    return result;
}
std::int32_t waveTrackAttenuation(const Chunk& root,std::size_t at){
    return readSigned32(required(required(track(root,at),"LIST","wavt"),"wath").data,0);
}
void setWaveTrackAttenuation(Chunk& root,std::size_t at,std::int32_t attenuation){
    if(attenuation < -9600 || attenuation > 0)throw std::runtime_error("Wave Track attenuation is outside the supported range");
    auto& header=required(required(track(root,at),"LIST","wavt"),"wath").data;
    put32(header,0,static_cast<std::uint32_t>(attenuation));
}
void setWavePartName(Chunk& root,WavePartAddress at,const std::string& name){
    auto data=utf16le(name);
    if(data.size()>65536)throw std::runtime_error("Wave Part name is too long");
    auto& target=part(root,at.track,at.part);
    auto* design=optional(target,"LIST","wplu");
    if(!design)design=&target.children.emplace_back(container("LIST","wplu"));
    if(auto* label=optional(*design,"UNAM"))label->data=std::move(data);
    else design->children.push_back(leaf("UNAM",std::move(data)));
}
void setWavePartVisibleVariations(Chunk& root,WavePartVisibility visibility){
    const auto [at,mask,expanded]=visibility;
    auto& target=part(root,at.track,at.part);
    auto* design=optional(target,"LIST","wplu");
    if(!design)design=&target.children.emplace_back(container("LIST","wplu"));
    auto* ui=optional(*design,"wpcu");
    if(!ui){
        // The 56-byte layout and defaults come from the shipped FarmGame SGP.
        Bytes data(56);
        putDouble(data,8,0.4);
        put32(data,20,112);
        put32(data,24,expanded?0u:1u);
        put16(data,28,401);
        put16(data,30,401);
        put32(data,36,UINT32_MAX);
        put32(data,44,1);
        put16(data,48,1);
        put16(data,52,1);
        ui=&design->children.emplace_back(leaf("wpcu",std::move(data)));
    }
    if(ui->data.size()<4)ui->data.resize(4);
    put32(ui->data,0,mask);
    // The original strip caches the all-enabled state in byte 40.
    if(ui->data.size()>40&&ui->data[40]<=1){
        const auto available=read32(partData(target),4);
        ui->data[40]=(mask&available)==available;
    }
}
std::size_t addWaveTrack(Chunk& root,bool clock,std::uint32_t channel,std::uint32_t groups) {
    if(kind(root)!=Kind::segment||!groups||channel>=0xfffffffcu)throw std::runtime_error("Invalid Wave track settings");auto& tracks=required(root,"LIST","trkl").children;std::uint32_t position=0;
    for(const auto& t:tracks)if(const auto* h=optional(t,"trkh")){if(h->data.size()<32||read32(h->data,16)==UINT32_MAX)throw std::runtime_error("Track position capacity");position=std::max(position,read32(h->data,16)+1);}
    Bytes h(32),config(8),ph(24);putGuid(h,0,waveTrackIdentity());put32(h,16,position);put32(h,20,groups);std::copy_n("wavt",4,h.begin()+28);put32(config,0,clock?0x40u:0u);put32(ph,4,UINT32_MAX);put32(ph,8,channel);
    tracks.push_back(container("RIFF","DMTK",{leaf("trkh",h),leaf("trkx",config),container("LIST","wavt",{leaf("wath",Bytes(8)),container("LIST","wavp",{leaf("waph",ph),container("LIST","wavi")})})}));
    (void)inspectWaveItems(root);return tracks.size()-1;
}
WavePartAddress addWavePart(Chunk& root,std::size_t t,WavePartSettings settings) {
    validatePartSettings(settings);(void)inspectWaveItems(root);
    auto& payload=required(track(root,t),"LIST","wavt");
    const auto ordinal=std::count_if(payload.children.begin(),payload.children.end(),[](const auto& c){return c.id=="LIST"&&c.type=="wavp";});
    Bytes ph(24);put32(ph,0,static_cast<std::uint32_t>(settings.volume));put32(ph,4,settings.variations);
    put32(ph,8,settings.pchannel);put32(ph,20,availableIndex(payload,settings.pchannel,0));
    payload.children.push_back(container("LIST","wavp",{leaf("waph",std::move(ph)),container("LIST","wavi")}));
    return {t,static_cast<std::size_t>(ordinal)};
}
void changeWavePart(Chunk& root,WavePartAddress at,WavePartSettings settings,std::optional<WaveVariationSettings> variation){
    validatePartSettings(settings);(void)inspectWaveItems(root);
    auto& payload=required(track(root,at.track),"LIST","wavt");auto& pr=nth(payload,"wavp",at.part);
    auto& h=required(pr,"waph").data;
    const auto flags=read32(h,16);
    if(variation&&variation->mode!=(flags&waveVariationModeMask)
        &&variation->mode>static_cast<std::uint32_t>(WaveVariationMode::randomRow))
        throw std::runtime_error("Unsupported Wave Variation mode");
    if(read32(h,8)!=settings.pchannel)
        put32(h,20,availableIndex(payload,settings.pchannel,read32(h,20),&pr));
    put32(h,0,static_cast<std::uint32_t>(settings.volume));put32(h,4,settings.variations);put32(h,8,settings.pchannel);
    if(variation){
        put32(h,12,variation->lock);
        put32(h,16,(flags&~waveVariationModeMask)|variation->mode);
    }
}
void setWaveTrackPersistControl(Chunk& root,std::size_t at,bool enabled){
    auto& header=required(required(track(root,at),"LIST","wavt"),"wath").data;
    const auto flags=read32(header,4)&~waveTrackPersistControl;
    put32(header,4,flags|(enabled?waveTrackPersistControl:0));
}
void setWaveTrackSyncVariations(Chunk& root,std::size_t at,bool enabled){
    auto& header=required(required(track(root,at),"LIST","wavt"),"wath").data;
    const auto flags=read32(header,4)&~waveTrackSyncVariations;
    put32(header,4,flags|(enabled?waveTrackSyncVariations:0));
}
void deleteEmptyWavePart(Chunk& root,WavePartAddress at){
    auto& payload=required(track(root,at.track),"LIST","wavt");auto& pr=nth(payload,"wavp",at.part);
    if(!emptyPart(pr))throw std::runtime_error("Only a Wave Part without events or retained metadata can be removed");
    const auto it=std::find_if(payload.children.begin(),payload.children.end(),[&](const auto& c){return &c==&pr;});
    payload.children.erase(it);
}
void insertWaveLayer(Chunk& root,WavePartAddress at,std::uint32_t before){
    auto& existing=part(root,at.track,at.part);
    auto next=existing;
    const auto count=partLayers(next);
    if(before>count||count>=waveLayerLimit)throw std::runtime_error("Invalid Wave layer position or capacity");
    for(auto& event:required(next,"LIST","wavi").children)if(waveEvent(event)){
        const auto layer=itemLayer(event);
        if(layer>=before)setItemLayer(event,layer+1);
    }
    setLayerValue(next,count+1);
    existing=std::move(next);
}
void setWaveItemLayer(Chunk& root,WaveAddress at,std::uint32_t layer){
    auto& existing=part(root,at.track,at.part);
    const auto count=partLayers(existing);
    if(layer>=waveLayerLimit||layer>count)throw std::runtime_error("Select an existing or trailing empty Wave layer");
    auto next=existing;
    auto& event=nth(required(next,"LIST","wavi"),"wave",at.item);
    if(itemLayer(event)==layer)return;
    setItemLayer(event,layer);
    if(std::max(count,layer+1)>1)setLayerValue(next,std::max(count,layer+1));
    existing=std::move(next);
}
std::size_t insertWaveItem(Chunk& root,std::size_t t,std::size_t p,const Chunk& wave,const WavePlacement& placement,
                           std::uint32_t variations,std::optional<WaveLoopRange> loop,std::optional<std::int32_t> logicalTime) {
    (void)inspectWaveItems(root);if(kind(wave)!=Kind::wave)throw std::runtime_error("Expected owned Wave document");const auto& id=required(wave,"guid").data;if(id.size()!=16)throw std::runtime_error("Wave needs an authoring identity");
    Bytes h(64);put32(h,8,variations);
    if(logicalTime)put32(h,48,static_cast<std::uint32_t>(*logicalTime));
    if(loop){
        if(loop->end>=inspectPcm(wave).frames)throw std::runtime_error("Wave item loop exceeds source PCM");
        put32(h,52,loop->start);put32(h,56,loop->end);
    }
    auto entry=container("LIST","wave",{leaf("waih",std::move(h)),waveReference(id)});write(entry,placement);
    if(loop)writeDesignLoop(entry,*loop);
    return appendWaveItem(part(root,t,p),std::move(entry),variations);
}
std::size_t insertEmptyWaveItem(Chunk& root,WavePartAddress at,music::Tick tick,std::uint32_t variations){
    (void)inspectWaveItems(root);
    const auto view=inspectSegment(root);
    if(tick<0||tick>=view.length)throw std::runtime_error("Place the Wave item inside the Segment");
    const auto clock=clockTime(track(root,at.track));
    Bytes header(64);
    put32(header,8,variations);
    if(!clock){
        const auto beat=trackMeter(view,at.track).boundaryAtOrBefore(tick,music::Pulse::beat);
        put32(header,48,static_cast<std::uint32_t>(beat));
    }
    auto event=container("LIST","wave",{leaf("waih",std::move(header))});
    const auto time=clock?music::TempoMap(view.tempos).sample(tick,10000000):tick;
    write(event,{time,0,0});
    return appendWaveItem(part(root,at.track,at.part),std::move(event),variations);
}
void assignWaveItemSource(Chunk& root,WaveAddress at,const Chunk& wave){
    const auto identity=objectIdentity(wave);
    if(kind(wave)!=Kind::wave||!identity)throw std::runtime_error("Wave needs an authoring identity");
    auto& event=item(root,at);
    if(reference(event).identity==identity)return;
    auto* descriptor=optional(event,"LIST","DMRF");
    if(!descriptor){
        (void)readPlacement(required(event,"waih").data,true);
        event.children.push_back(waveReference(Bytes(identity->begin(),identity->end())));
        return;
    }
    auto& header=required(*descriptor,"refh").data;
    // Keep opaque descriptor data. Invalidate the old name, category, file,
    // version, date and loaded state when selecting a different object.
    constexpr std::uint32_t oldObjectFields=4|8|16|128|256|512;
    put32(header,16,(read32(header,16)&~oldObjectFields)|3u);
    Bytes id(identity->begin(),identity->end());
    if(auto* existing=optional(*descriptor,"guid"))existing->data=std::move(id);
    else descriptor->children.push_back(leaf("guid",std::move(id)));
}
std::optional<WaveLoopRange> waveSourceLoop(const Chunk& wave){
    const auto sample=waveParameters(wave);
    if(sample.loopLength<2)return {};
    const auto end=static_cast<std::uint64_t>(sample.loopStart)+sample.loopLength-1;
    if(end>UINT32_MAX)return {};
    return WaveLoopRange{sample.loopStart,static_cast<std::uint32_t>(end)};
}
void setWaveItemDesignLoop(Chunk& root,WaveAddress at,WaveLoopRange range){
    writeDesignLoop(item(root,at),range);
}
void setWaveItemVariations(Chunk& root,WaveAddress at,std::uint32_t enabled){
    const auto mask=read32(partData(part(root,at.track,at.part)),4);
    if(!enabled||(enabled&mask)!=enabled)
        throw std::runtime_error("Select variations belonging to the Wave Part");
    auto& header=required(item(root,at),"waih").data;
    put32(header,8,(read32(header,8)&~mask)|enabled);
}
void mergeWaveVariations(Chunk& root,WavePartAddress at,std::uint32_t active){
    const auto enabled=read32(partData(part(root,at.track,at.part)),4);
    if((active&enabled)!=active||std::popcount(active)<2)
        throw std::runtime_error("Select at least two enabled Wave variations to merge");
    // Validate the list before changing any of its event headers.
    (void)inspectWaveItems(root);
    auto& events=required(part(root,at.track,at.part),"LIST","wavi").children;
    for(auto& event:events)if(waveEvent(event)){
        auto& header=required(event,"waih").data;
        const auto membership=read32(header,8);
        if(membership&active)put32(header,8,membership|active);
    }
}
void changeWaveItem(Chunk& root,WaveAddress at,const WavePlacement& p,std::uint32_t start,std::uint32_t end,
                    std::optional<std::uint32_t> variations,std::optional<WaveRandomization> randomization,
                    std::optional<std::int32_t> logicalTime) {
    (void)inspectWaveItems(root);
    if((start||end)&&end<=start)throw std::runtime_error("Loop end must be after start (0/0 disables)");
    auto& c=item(root,at);auto& h=required(c,"waih").data;
    if(variations&&*variations!=read32(h,8)) {
        const auto mask=read32(partData(part(root,at.track,at.part)),4);
        if(!*variations||(*variations&mask)!=*variations)throw std::runtime_error("Select variations belonging to the Wave Part");
    }
    write(c,p);put32(h,52,start);put32(h,56,end);
    if(logicalTime)put32(h,48,static_cast<std::uint32_t>(*logicalTime));
    if(variations)put32(h,8,*variations);
    if(randomization&&(h.size()>=68||randomization->volume||randomization->pitch)){
        if(h.size()<68)h.resize(68);
        put16(h,64,randomization->volume);put16(h,66,randomization->pitch);
    }
}
void deleteWaveItem(Chunk& root,WaveAddress at) {
    deleteWaveItems(root,{&at,1});
}
void setWaveItemInvalidation(Chunk& root,WaveAddress at,bool ignoreLoops,bool noInvalidate){
    auto& header=required(item(root,at),"waih").data;
    const auto flags=read32(header,60)&~(waveItemIgnoreLoops|waveItemNoInvalidate);
    put32(header,60,flags|(ignoreLoops?waveItemIgnoreLoops:0)|(noInvalidate?waveItemNoInvalidate:0));
}
void setWaveItemStreaming(Chunk& root,WaveAddress at,bool enabled){
    auto& header=required(item(root,at),"waih").data;
    const auto flags=read32(header,60)&~waveItemStreaming;
    put32(header,60,flags|(enabled?waveItemStreaming:0));
}
void deleteWaveItems(Chunk& root,std::span<const WaveAddress> addresses) {
    if(addresses.empty())return;
    (void)inspectWaveItems(root);
    std::vector<WaveAddress> ordered(addresses.begin(),addresses.end());
    std::sort(ordered.begin(),ordered.end(),[](auto a,auto b){return waveKey(a)>waveKey(b);});
    ordered.erase(std::unique(ordered.begin(),ordered.end()),ordered.end());
    for(const auto at:ordered)(void)item(root,at);
    for(const auto at:ordered) {
        auto& list=required(part(root,at.track,at.part),"LIST","wavi");
        const auto& event=nth(list,"wave",at.item);
        list.children.erase(list.children.begin()+(&event-list.children.data()));
    }
}

std::pair<music::Tick,music::Tick> waveTimelineSpan(const WaveItem& value,const music::TempoMap& tempo) {
    const auto& p=value.placement;
    validate(p,value.hasSource());
    return value.clockTime
        ? std::pair{tempo.ticks(p.time/10000000.0),tempo.ticks((p.time+p.duration)/10000000.0)}
        : std::pair{p.time,p.time+p.duration};
}

std::pair<music::Tick,music::Tick> waveDisplaySpan(const WaveItem& item,const music::TempoMap& tempo) {
    const auto [begin,end]=waveTimelineSpan(item,tempo);
    if(item.clockTime||!item.hasSource()||!item.placement.offset)return {begin,end};
    // The design view removes the source offset from the saved Music Time length.
    const auto seconds=tempo.seconds(end)-item.placement.offset/10000000.0;
    return {begin,seconds<=tempo.seconds(begin)?begin:tempo.ticks(seconds)};
}

std::int32_t waveLogicalTimeAfterMove(const WaveItem& item,const music::MeterMap& meter,music::Tick start) {
    const auto from=meter.boundaryAtOrBefore(item.placement.time,music::Pulse::beat);
    const auto to=meter.boundaryAtOrBefore(start,music::Pulse::beat);
    const auto delta=to-from;
    const auto minimum=static_cast<music::Tick>(INT32_MIN)-item.logicalTime;
    const auto maximum=static_cast<music::Tick>(INT32_MAX)-item.logicalTime;
    return static_cast<std::int32_t>(item.logicalTime+std::clamp(delta,minimum,maximum));
}

WavePlacement wavePlacementAt(const WaveItem& value,const music::TempoMap& tempo,music::Tick anchor,
                              bool resizeEnd,bool preserveSubTick) {
    auto p=value.placement;
    const auto span=waveTimelineSpan(value,tempo);
    anchor=std::clamp<music::Tick>(anchor,0,INT32_MAX);
    auto position=anchor;
    if(value.clockTime) {
        position=tempo.sample(anchor,10000000);
        if(preserveSubTick&&anchor>0) {
            const auto original=resizeEnd?p.time+p.duration:p.time;
            const auto rounded=tempo.sample(resizeEnd?span.second:span.first,10000000);
            const auto remainder=original-rounded;
            if(remainder>0&&position>INT64_MAX-remainder)throw std::runtime_error("Wave position exceeds native time");
            position=std::max<std::int64_t>(0,position+remainder);
        }
    }
    if(resizeEnd&&value.hasSource())p.duration=std::max<std::int64_t>(1,position-p.time);
    else if(resizeEnd)return p;
    else p.time=position;
    validate(p,value.hasSource());
    return p;
}

namespace {
music::Tick waveEndTick(const WaveItem& value,const music::TempoMap& tempo) {
    auto end=waveTimelineSpan(value,tempo).second;
    if(end>INT32_MAX)throw std::runtime_error("Wave placement exceeds the Segment length limit");
    if(value.clockTime&&value.placement.duration&&tempo.sample(end,10000000)<value.placement.time+value.placement.duration)++end;
    if(end>INT32_MAX)throw std::runtime_error("Wave placement exceeds the Segment length limit");
    return end;
}
void extendForWave(Chunk& root,const SegmentView& view,music::Tick end) {
    if(end>view.length)setSegmentSettings(root,{end,view.start,view.loopStart,view.loopEnd,view.repeats});
}
}
void placeWaveOnTimeline(Chunk& root,WaveAddress at,std::int64_t time,std::int64_t duration) {
    const WavePosition position{at,time,duration};
    placeWavesOnTimeline(root,{&position,1});
}
WaveAddress moveWaveToPart(Chunk& root,WaveAddress source,WavePartAddress destination,std::uint32_t layer,
                           const WavePlacement& placement,std::optional<std::int32_t> logicalTime) {
    if(WavePartAddress{source.track,source.part}==destination)
        throw std::runtime_error("Select a different Wave Part");
    const auto view=inspectSegment(root);
    const music::TempoMap tempo(view.tempos);
    auto edited=root;
    auto& from=part(edited,source.track,source.part);
    auto& to=part(edited,destination.track,destination.part);
    const auto fromLayers=partLayers(from),toLayers=partLayers(to);
    if(layer>=waveLayerLimit||layer>toLayers)
        throw std::runtime_error("Select an existing or trailing empty Wave layer");
    auto event=item(edited,source);
    WaveItem moved;
    moved.reference=reference(event);
    moved.placement=placement;
    moved.clockTime=clockTime(track(edited,destination.track));
    const auto end=waveEndTick(moved,tempo);
    write(event,placement);
    auto& header=required(event,"waih").data;
    if(logicalTime)put32(header,48,static_cast<std::uint32_t>(*logicalTime));
    const auto variations=read32(header,8);
    if(itemLayer(event)!=layer)setItemLayer(event,layer);
    const auto index=appendWaveItem(to,std::move(event),variations);
    if(layer>=toLayers)setLayerValue(to,layer+1);
    deleteWaveItem(edited,source);
    if(partLayers(from)<fromLayers)setLayerValue(from,fromLayers);
    extendForWave(edited,view,end);
    root=std::move(edited);
    return {destination.track,destination.part,index};
}
void placeWavesOnTimeline(Chunk& root,std::span<const WavePosition> positions) {
    if(positions.empty())return;
    const auto view=inspectSegment(root);
    const auto items=inspectWaveItems(root);
    const music::TempoMap tempo(view.tempos);
    std::set<decltype(waveKey(WaveAddress{}))> seen;
    std::vector<std::pair<Bytes*,WavePosition>> changes;
    auto end=view.length;
    for(const auto& position:positions) {
        const auto key=waveKey(position.address);
        const auto selected=std::lower_bound(items.begin(),items.end(),key,[](const auto& v,const auto& k){return waveKey(v.address)<k;});
        if(selected==items.end()||selected->address!=position.address||!seen.insert(key).second)
            throw std::runtime_error("Invalid Wave selection");
        if(selected->placement.time==position.time&&selected->placement.duration==position.duration
            &&(!position.logicalTime||selected->logicalTime==*position.logicalTime))continue;
        auto value=*selected;
        value.placement.time=position.time;value.placement.duration=position.duration;
        end=std::max(end,waveEndTick(value,tempo));
        changes.emplace_back(&required(item(root,position.address),"waih").data,position);
    }
    extendForWave(root,view,end);
    for(const auto& [header,position]:changes) {
        put64(*header,16,static_cast<std::uint64_t>(position.time));
        put64(*header,40,static_cast<std::uint64_t>(position.duration));
        if(position.logicalTime)put32(*header,48,static_cast<std::uint32_t>(*position.logicalTime));
    }
}
WaveClipboard copyWaveItem(const Chunk& root,WaveAddress at) {
    return std::move(copyWaveItems(root,{&at,1}).front());
}
std::vector<WaveClipboard> copyWaveItems(const Chunk& root,std::span<const WaveAddress> addresses) {
    (void)inspectWaveItems(root);
    std::vector<WaveClipboard> result;
    result.reserve(addresses.size());
    for(const auto at:addresses) {
        auto& entry=result.emplace_back();
        const auto& tr=track(root,at.track);
        entry.clockTime_=clockTime(tr);
        entry.track_=required(required(tr,"LIST","wavt"),"wath");
        entry.part_=required(part(root,at.track,at.part),"waph");
        entry.event_=item(root,at);
        entry.reference_=reference(entry.event_);
    }
    return result;
}
WaveAddress pasteWaveItem(Chunk& root,WavePartAddress at,const WaveClipboard& clipboard,music::Tick cursor) {
    return pasteWaveItems(root,at,{&clipboard,1},cursor).front();
}
std::vector<WaveAddress> pasteWaveItems(Chunk& root,WavePartAddress at,std::span<const WaveClipboard> clipboard,music::Tick cursor) {
    if(clipboard.empty())return {};
    if(cursor<0||cursor>INT32_MAX)throw std::runtime_error("Wave paste position is outside the Segment time range");
    (void)inspectWaveItems(root);const auto view=inspectSegment(root);
    const auto& tr=track(root,at.track);auto& pr=part(root,at.track,at.part);
    const auto clock=clockTime(tr);
    auto destinationPart=required(pr,"waph");
    // Index distinguishes Part instances on the same channel.
    put32(destinationPart.data,20,0);
    const auto destinationHeader=destinationPart.encode();
    const auto trackHeader=required(required(tr,"LIST","wavt"),"wath").encode();
    auto earliest=INT64_MAX;
    for(const auto& entry:clipboard) {
        if(clock!=entry.clockTime_)throw std::runtime_error("Wave paste needs the same time format (clock or music time)");
        auto sourcePart=entry.part_;
        put32(sourcePart.data,20,0);
        if(destinationHeader!=sourcePart.encode()||trackHeader!=entry.track_.encode())
            throw std::runtime_error("Wave paste needs matching PChannel, Part and track settings for every selected event");
        earliest=std::min(earliest,readPlacement(required(entry.event_,"waih").data,
            entry.event_.find("LIST","DMRF")!=nullptr).time);
    }
    const music::TempoMap tempo(view.tempos);
    const auto start=clock?tempo.sample(cursor,10000000):cursor;
    auto end=view.length;
    std::vector<Chunk> events;
    events.reserve(clipboard.size());
    for(const auto& entry:clipboard) {
        auto event=entry.event_;auto& h=required(event,"waih").data;
        WaveItem v;v.clockTime=clock;v.reference=entry.reference_;v.placement=readPlacement(h,v.hasSource());
        const auto offset=v.placement.time-earliest;
        if(offset>INT64_MAX-start)throw std::runtime_error("Wave paste exceeds the native time range");
        v.placement.time=start+offset;
        put64(h,16,static_cast<std::uint64_t>(v.placement.time));
        end=std::max(end,waveEndTick(v,tempo));
        events.push_back(std::move(event));
    }
    auto& list=required(pr,"LIST","wavi").children;
    auto index=static_cast<std::size_t>(std::count_if(list.begin(),list.end(),waveEvent));
    std::vector<WaveAddress> pasted;
    pasted.reserve(events.size());
    list.reserve(list.size()+events.size());
    extendForWave(root,view,end);
    for(auto& event:events) {
        list.push_back(std::move(event));
        pasted.push_back({at.track,at.part,index++});
    }
    return pasted;
}
}
