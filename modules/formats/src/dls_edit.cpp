#include <producer/formats/dls_edit.h>
#include <producer/formats/wave_edit.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <ranges>
#include <stdexcept>

namespace producer::formats::directmusic {
namespace {
template<class C>auto* optional(C& root,const std::string& id,const std::string& type=""){
    if(std::count_if(root.children.begin(),root.children.end(),[&](const auto& c){return c.id==id&&(type.empty()||c.type==type);})>1)throw std::runtime_error("Ambiguous DLS chunk: "+id+type);
    return root.find(id,type);
}
template<class C>auto& required(C& root,const std::string& id,const std::string& type=""){auto* c=optional(root,id,type);if(!c)throw std::runtime_error("Missing DLS chunk: "+id+type);return *c;}
template<class C>auto& item(C& root,std::size_t index,const std::string& type){for(auto& c:root.children)if(c.id=="LIST"&&(c.type==type||(type=="rgn "&&c.type=="rgn2"))&&index--==0)return c;throw std::runtime_error("DLS item index is stale");}
Chunk& waveAt(Chunk& root,std::size_t index){return item(required(root,"LIST","wvpl"),index,"wave");}
Chunk& instrumentAt(Chunk& root,std::size_t index){return item(required(root,"LIST","lins"),index,"ins ");}
Chunk& regionAt(Chunk& root,std::size_t instrument,std::size_t region){return item(required(instrumentAt(root,instrument),"LIST","lrgn"),region,"rgn ");}
void name(Chunk& root,const std::string& value){
    setDocumentName(root,value); // Unicode authoring metadata; old INFO is retained.
    if(std::all_of(value.begin(),value.end(),[](unsigned char c){return c>=32&&c<127;})){
        auto* info=optional(root,"LIST","INFO");if(!info){root.children.push_back(container("LIST","INFO"));info=&root.children.back();}
        Bytes bytes(value.begin(),value.end());bytes.push_back(0);if(auto* inam=optional(*info,"INAM"))inam->data=std::move(bytes);else info->children.push_back(leaf("INAM",std::move(bytes)));
    }
}
void ensureWaveName(Chunk& root,const std::string& fallback){
    if(const auto* info=optional(root,"LIST","UNFO"))
        if(const auto* text=optional(*info,"UNAM");text&&!decodeUtf16le(text->data).empty())return;
    auto value=sampleName(root);
    try{(void)utf16le(value);}catch(const std::runtime_error&){value.clear();}
    if(value.empty())value=fallback;
    if(!value.empty())setDocumentName(root,value);
}
void renewWaveIdentity(Chunk& root,const char* id,bool create){
    if(auto* identity=optional(root,id)){
        if(identity->data.size()<16)throw std::runtime_error("Truncated Wave identity");
        putGuid(identity->data,0,newGuid());
    }else if(create){
        const auto guid=newGuid();
        root.children.push_back(leaf(id,Bytes(guid.begin(),guid.end())));
    }
}
void locale(std::uint32_t bank,std::uint32_t program){if((bank&~0x80007f7fu)||program>127)throw std::runtime_error("DLS bank/program outside MIDI locale");}
std::vector<std::size_t> offsets(const Chunk& root){std::vector<std::size_t> result;std::size_t at=0;for(const auto& c:required(root,"LIST","wvpl").children){if(c.id=="LIST"&&c.type=="wave")result.push_back(at);at+=c.encode().size();}return result;}
void relocate(Chunk& root,const std::vector<std::size_t>& cues){const auto positions=offsets(root);auto& b=required(root,"ptbl").data;const auto header=read32(b,0);if(read32(b,4)!=cues.size())throw std::runtime_error("DLS cue count changed unexpectedly");for(std::size_t i=0;i<cues.size();++i)put32(b,header+i*4,static_cast<std::uint32_t>(positions.at(cues[i])));}
void sample(Chunk& owner,const Region& value,std::size_t frames,const Chunk* defaults=nullptr,
            std::optional<std::uint32_t> options={}){
    if(value.unityNote>127||value.loopType>1||(value.loopLength&&std::uint64_t(value.loopStart)+value.loopLength>frames))throw std::runtime_error("Invalid DLS sample or loop bounds");
    auto* wsmp=optional(owner,"wsmp");if(!wsmp){if(defaults&&optional(*defaults,"wsmp"))owner.children.push_back(required(*defaults,"wsmp"));else{Bytes b(20);put32(b,0,20);owner.children.push_back(leaf("wsmp",b));}wsmp=&owner.children.back();}
    auto& b=wsmp->data;const auto header=read32(b,0),loops=read32(b,16);if(header<20||header>b.size()||loops>1)throw std::runtime_error("Unsupported DLS sample layout");
    std::size_t stride=0;if(loops){stride=read32(b,header);if(stride<16||stride>b.size()-header)throw std::runtime_error("Truncated DLS loop");}
    Bytes next(b.begin(),b.begin()+header);put16(next,4,value.unityNote);put16(next,6,static_cast<std::uint16_t>(value.fineTune));put32(next,8,static_cast<std::uint32_t>(value.attenuation));put32(next,16,value.loopLength?1:0);
    if(options)put32(next,12,*options);
    if(value.loopLength){if(stride)next.insert(next.end(),b.begin()+header,b.begin()+header+stride);else{next.resize(header+16);put32(next,header,16);}put32(next,header+4,value.loopType);put32(next,header+8,value.loopStart);put32(next,header+12,value.loopLength);}
    next.insert(next.end(),b.begin()+header+stride,b.end());b=std::move(next);
}
// Producer's standalone Wave stores its loop in both sample chunks.
// Match the previous WSMP loop so independent SMPL entries keep their data.
std::optional<Bytes> updatedWaveSamplerLoop(const Chunk& root,const PcmInfo& pcm,
                                            const Region& before,const Region& after) {
    if(root.id!="RIFF"||!before.loopLength||
       (before.loopStart==after.loopStart&&before.loopLength==after.loopLength&&before.loopType==after.loopType))
        return {};

    constexpr std::size_t header=36, stride=24;
    const auto* sampler=optional(root,"smpl");
    const bool addLoop=after.loopLength&&before.loopType!=after.loopType;
    if(!sampler&&!addLoop)return {};

    Bytes data=sampler?sampler->data:Bytes(header);
    if(!sampler){
        put32(data,8,1'000'000'000u/pcm.sampleRate);
        put32(data,12,after.unityNote);
    }
    if(data.size()<header)throw std::runtime_error("Truncated SMPL header");
    const auto count=read32(data,28);
    if(count>(data.size()-header)/stride)throw std::runtime_error("Truncated SMPL loops");
    const auto tail=header+std::size_t(count)*stride;
    if(read32(data,32)>data.size()-tail)throw std::runtime_error("Truncated SMPL sampler data");

    for(auto at=header;at<tail;at+=stride){
        if(read32(data,at+4)!=before.loopType||read32(data,at+8)!=before.loopStart||
           read32(data,at+12)!=before.loopStart+before.loopLength-1)
            continue;
        if(after.loopLength){
            put32(data,at+4,after.loopType);
            put32(data,at+8,after.loopStart);
            put32(data,at+12,after.loopStart+after.loopLength-1);
        }else{
            data.erase(data.begin()+at,data.begin()+at+stride);
            put32(data,28,count-1);
        }
        return data;
    }
    if(!addLoop)return {};
    data.insert(data.begin()+tail,stride,0);
    put32(data,28,count+1);
    put32(data,tail+4,after.loopType);
    put32(data,tail+8,after.loopStart);
    put32(data,tail+12,after.loopStart+after.loopLength-1);
    return data;
}
void writeWaveSample(Chunk& root,const Region& before,const Region& after,const PcmInfo& pcm,
                     bool updateUnityNote,std::optional<std::uint32_t> options={}) {
    auto sampler=updatedWaveSamplerLoop(root,pcm,before,after);
    if(auto* smpl=optional(root,"smpl");updateUnityNote&&smpl&&smpl->data.size()<36)
        throw std::runtime_error("Truncated Wave sampler header");
    sample(root,after,pcm.frames,nullptr,options);
    if(auto* smpl=optional(root,"smpl")){
        if(sampler)smpl->data=std::move(*sampler);
        if(updateUnityNote)put32(smpl->data,12,after.unityNote);
    }else if(sampler){
        root.children.push_back(leaf("smpl",std::move(*sampler)));
    }
}
// DLS stores the entire sample in WSMP. Keep the authoring choice separately
// so identical overrides and inherited loops with independent tuning round-trip.
constexpr auto playbackOverrideChunk="prlp";
void writePlaybackOverride(Chunk& region,DlsPlaybackOverride state){
    Bytes data{'P','R','L','P',1,static_cast<std::uint8_t>(state)};
    if(auto* marker=optional(region,playbackOverrideChunk)){
        if(!dlsPlaybackOverride(region).has_value())throw std::runtime_error("Unrecognized DLS playback override chunk");
        marker->data=std::move(data);
    }
    else region.children.push_back(leaf(playbackOverrideChunk,std::move(data)));
}
void copyPlayback(Region& region,const DlsSamplePlayback& playback){
    region.loopStart=playback.start;
    region.loopLength=playback.length;
    region.loopType=playback.type;
}
struct Connection {std::uint16_t source,control,destination,transform;std::int32_t scale;};
std::vector<Connection> connections(const Chunk& chunk){const auto& b=chunk.data;const auto header=read32(b,0),count=read32(b,4);if(header<8||header>b.size()||count>(b.size()-header)/12)throw std::runtime_error("Invalid DLS articulation");std::vector<Connection> result;for(std::size_t i=0;i<count;++i){const auto at=header+i*12;result.push_back({read16(b,at),read16(b,at+2),read16(b,at+4),read16(b,at+6),readSigned32(b,at+8)});}return result;}
bool envelopeDestination(unsigned d){return d==0x206||d==0x207||d==0x209||d==0x20a;}
double seconds(std::int32_t raw){return raw==INT32_MIN?0:std::exp2(raw/(65536.0*1200));}
std::int32_t timecents(double value){return value==0?INT32_MIN:static_cast<std::int32_t>(std::llround(std::clamp(1200*std::log2(value)*65536,double(INT32_MIN+1),double(INT32_MAX))));}
}
std::string sampleName(const Chunk& root){if(const auto* info=optional(root,"LIST","UNFO"))if(const auto* n=optional(*info,"UNAM"))return decodeUtf16le(n->data);if(const auto* info=optional(root,"LIST","INFO"))if(const auto* n=optional(*info,"INAM")){auto end=std::find(n->data.begin(),n->data.end(),0);return std::string(n->data.begin(),end);}return {};}
Chunk newDls(const std::string& value){const auto id=newGuid();Bytes table(8);put32(table,0,8);auto root=container("RIFF","DLS ",{leaf("dlid",Bytes(id.begin(),id.end())),leaf("colh",Bytes(4)),container("LIST","lins"),leaf("ptbl",table),container("LIST","wvpl")});name(root,value);return root;}
Chunk newPcmWave(const std::string& value,std::uint32_t rate,std::span<const float> mono){
    if(rate<8000||rate>384000||mono.size()>(maxRiffBytes-4096)/2)throw std::runtime_error("PCM Wave capacity or sample rate");Bytes fmt(16),data(mono.size()*2);put16(fmt,0,1);put16(fmt,2,1);put32(fmt,4,rate);put32(fmt,8,rate*2);put16(fmt,12,2);put16(fmt,14,16);
    for(std::size_t i=0;i<mono.size();++i){if(!std::isfinite(mono[i]))throw std::runtime_error("Non-finite PCM");put16(data,i*2,static_cast<std::uint16_t>(static_cast<std::int16_t>(std::lround(std::clamp(double(mono[i]),-1.0,32767.0/32768)*32768))));}
    const auto id=newGuid();auto root=container("RIFF","WAVE",{leaf("fmt ",fmt),leaf("data",data),leaf("guid",Bytes(id.begin(),id.end()))});name(root,value);sample(root,{},mono.size());return root;
}
const Chunk& dlsWaveAt(const Chunk& root,std::size_t i){return item(required(root,"LIST","wvpl"),i,"wave");}
Chunk makeWaveDocument(const Chunk& source,const std::string& value){
    (void)inspectPcm(source);
    auto root=source;root.id="RIFF";root.type="WAVE";
    const auto streaming=waveStreaming(source);
    if(streaming.enabled&&!root.find("wavh"))setWaveStreaming(root,streaming);
    const auto id=newGuid();if(auto* old=optional(root,"guid"))old->data.assign(id.begin(),id.end());else root.children.push_back(leaf("guid",Bytes(id.begin(),id.end())));if(!value.empty())name(root,value);return root;
}
void setPcmWaveSample(Chunk& root,const Region& value,std::optional<std::uint32_t> options){
    const auto pcm=inspectPcm(root);
    writeWaveSample(root,waveParameters(root),value,pcm,true,options);
    (void)waveParameters(root);
}
void setPcmWaveLoop(Chunk& root,std::size_t begin,std::size_t end){
    const auto pcm=inspectPcm(root);
    if(begin>end||end>pcm.frames||end>UINT32_MAX)throw std::runtime_error("Wave loop lies outside the PCM frames");
    const auto before=waveParameters(root);
    auto value=before;
    if(begin==end&&!value.loopLength)return;
    value.loopStart=static_cast<std::uint32_t>(begin);
    value.loopLength=static_cast<std::uint32_t>(end-begin);
    writeWaveSample(root,before,value,pcm,false);
}
const Chunk& dlsInstrumentAt(const Chunk& root,std::size_t i){return item(required(root,"LIST","lins"),i,"ins ");}
const Chunk& dlsRegionAt(const Chunk& root,std::size_t i,std::size_t r){return item(required(dlsInstrumentAt(root,i),"LIST","lrgn"),r,"rgn ");}
std::vector<std::pair<std::uint16_t,std::uint16_t>> dlsRegionKeyRanges(const Chunk& instrument){
    std::vector<std::pair<std::uint16_t,std::uint16_t>> ranges;
    for(const auto& region:required(instrument,"LIST","lrgn").children)
        if(region.id=="LIST"&&(region.type=="rgn "||region.type=="rgn2")){
            const auto& data=required(region,"rgnh").data;
            const auto low=read16(data,0),high=read16(data,2);
            if(low>high||high>127)throw std::runtime_error("Invalid DLS Region range");
            ranges.emplace_back(low,high);
        }
    return ranges;
}
DlsWaveLink dlsWaveLink(const Chunk& region){
    const auto& data=required(region,"wlnk").data;
    if(data.size()<12)throw std::runtime_error("Truncated DLS Wave Link");
    return {read16(data,0),read16(data,2),read32(data,4)};
}
void setDlsWaveLink(Chunk& root,std::size_t instrument,std::size_t region,DlsWaveLink link){
    auto& data=required(regionAt(root,instrument,region),"wlnk").data;
    if(data.size()<12)throw std::runtime_error("Truncated DLS Wave Link");
    put16(data,0,link.options);
    put16(data,2,link.phaseGroup);
    put32(data,4,link.channel);
}
std::vector<std::size_t> dlsCues(const Chunk& root){const auto positions=offsets(root);const auto& b=required(root,"ptbl").data;const auto header=read32(b,0),count=read32(b,4);if(header<8||header>b.size()||count>(b.size()-header)/4)throw std::runtime_error("Invalid DLS pool table");std::vector<std::size_t> result;for(std::size_t i=0;i<count;++i){const auto at=read32(b,header+i*4);const auto found=std::find(positions.begin(),positions.end(),at);if(found==positions.end())throw std::runtime_error("DLS cue is not a Wave boundary");result.push_back(static_cast<std::size_t>(found-positions.begin()));}return result;}
std::size_t appendDlsWave(Chunk& root,const Chunk& wave,const std::string& fallbackName){
    const auto index=inspectDls(root).waves.size();
    (void)waveParameters(wave);
    auto copy=wave;copy.id="LIST";copy.type="wave";
    ensureWaveName(copy,fallbackName);
    renewWaveIdentity(copy,"guid",false);
    renewWaveIdentity(copy,"dlid",true);

    auto cues=dlsCues(root);
    auto next=root;
    required(next,"LIST","wvpl").children.push_back(std::move(copy));
    auto& table=required(next,"ptbl").data;
    const auto header=read32(table,0);
    table.insert(table.begin()+header+cues.size()*4,4,0);
    cues.push_back(index);
    put32(table,4,static_cast<std::uint32_t>(cues.size()));
    relocate(next,cues);
    (void)next.encode();
    root=std::move(next);
    return index;
}
Chunk extractDlsWave(const Chunk& root,std::size_t index){
    if(kind(root)!=Kind::dls)throw std::runtime_error("Expected a DLS collection");
    auto result=makeWaveDocument(dlsWaveAt(root,index),{});
    ensureWaveName(result,"Wave "+std::to_string(index+1));
    renewWaveIdentity(result,"dlid",false);
    (void)waveParameters(result);
    (void)result.encode();
    return result;
}
namespace {
std::size_t appendInstrument(Chunk& root,std::uint32_t bank,std::uint32_t program,const std::string& value,
    std::size_t wave,bool fromProjectTree){
    locale(bank,program);
    const auto view=inspectDls(root);
    for(const auto& instrument:view.instruments)
        if(instrument.bank==bank&&instrument.program==program)throw std::runtime_error("DLS instrument locale already exists");
    const auto cues=dlsCues(root);
    const auto cue=std::find(cues.begin(),cues.end(),wave);
    if(cue==cues.end())throw std::runtime_error("DLS Wave has no pool cue");

    const auto& source=dlsWaveAt(root,wave);
    const bool producerMono=fromProjectTree&&inspectPcm(source).channels==1;
    Bytes header(12),range(producerMono?14:12),link(12);
    put32(header,0,1);put32(header,4,bank);put32(header,8,program);
    put16(range,2,127);put16(range,6,127);
    put32(link,8,static_cast<std::uint32_t>(cue-cues.begin()));
    if(producerMono){
        constexpr std::uint16_t selfNonExclusive=1;
        put16(range,8,selfNonExclusive);
        put32(link,4,1);
    }
    auto region=container("LIST","rgn ",{leaf("rgnh",range)});
    if(producerMono){
        if(const auto* wsmp=optional(source,"wsmp"))region.children.push_back(*wsmp);
        else sample(region,{},view.waves.at(wave).mono.size());
    }
    region.children.push_back(leaf("wlnk",link));
    auto instrument=container("LIST","ins ",{leaf("insh",header)});
    if(producerMono){
        // Preserve the records observed on a newly inserted mono Instrument in Producer.
        region.children.push_back(leaf("dmpr",Bytes{1,0,1,0}));
        writePlaybackOverride(region,DlsPlaybackOverride::inherited);
        instrument.children.push_back(container("LIST","lrgn",{std::move(region)}));
        Bytes connection(20);
        put32(connection,0,8);put32(connection,4,1);
        put16(connection,12,0x0500);put32(connection,16,0x7fffffff);
        instrument.children.push_back(container("LIST","lar2",{leaf("art1",connection)}));
        instrument.children.push_back(container("LIST","INFO",{
            leaf("ICMT",Bytes{0}),leaf("ICOP",Bytes{0}),leaf("IENG",Bytes{0}),leaf("ISBJ",Bytes{0})}));
    }else{
        const auto id=newGuid();
        instrument.children.push_back(leaf("dlid",Bytes(id.begin(),id.end())));
        instrument.children.push_back(container("LIST","lrgn",{std::move(region)}));
        name(instrument,value);
    }
    required(root,"LIST","lins").children.push_back(std::move(instrument));
    put32(required(root,"colh").data,0,static_cast<std::uint32_t>(view.instruments.size()+1));
    (void)inspectDls(root);
    return view.instruments.size();
}
}
std::size_t appendDlsInstrument(Chunk& root,std::uint32_t bank,std::uint32_t program,const std::string& value,std::size_t wave){
    return appendInstrument(root,bank,program,value,wave,false);
}
void changeDlsInstrument(Chunk& root,std::size_t index,std::uint32_t bank,std::uint32_t program,const std::string& value){locale(bank,program);const auto view=inspectDls(root);for(const auto& i:view.instruments)if(i.index!=index&&i.bank==bank&&i.program==program)throw std::runtime_error("DLS instrument locale already exists");auto& instrument=instrumentAt(root,index);auto& h=required(instrument,"insh").data;put32(h,4,bank);put32(h,8,program);if(sampleName(instrument)!=value)name(instrument,value);}
void removeDlsInstrument(Chunk& root,std::size_t index) {
    auto& instruments=required(root,"LIST","lins").children;
    const auto* target=&instrumentAt(root,index);
    auto& header=required(root,"colh").data;
    const auto count=read32(header,0);
    if(count==0)throw std::runtime_error("Invalid DLS instrument count");
    std::erase_if(instruments,[target](const auto& chunk){return &chunk==target;});
    put32(header,0,count-1);
}
void setDlsWaveName(Chunk& root,std::size_t index,const std::string& value) {
    auto& wave=waveAt(root,index);
    if(sampleName(wave)==value)return;
    const auto cues=dlsCues(root);
    name(wave,value);
    relocate(root,cues);
}
std::size_t appendDefaultDlsInstrument(Chunk& root,std::size_t wave,DlsInstrumentDefaults defaults){
    const auto catalog=inspectDlsCatalog(root);
    if(wave>=catalog.waves.size())throw std::runtime_error("Insert a Wave before creating an Instrument. Right-click Waves and choose Insert Wave...");
    const bool fromProjectTree=defaults==DlsInstrumentDefaults::projectTree;
    const auto bank=fromProjectTree?1u:0u;
    std::array<bool,128> used{};
    for(const auto& instrument:catalog.instruments)if(instrument.bank==bank)used[instrument.program]=true;
    const auto available=std::find(used.begin(),used.end(),false);
    if(available==used.end())throw std::runtime_error("Choose a new bank in Instrument Properties before adding another default program");
    const auto program=static_cast<unsigned>(available-used.begin());
    const auto name=fromProjectTree?std::string{}:"Instrument "+std::to_string(program+1);
    return appendInstrument(root,bank,program,name,wave,fromProjectTree);
}
std::size_t appendDlsRegion(Chunk& root,std::size_t i,std::size_t wave){
    (void)inspectDls(root);const auto cues=dlsCues(root);const auto cue=std::find(cues.begin(),cues.end(),wave);
    if(cue==cues.end())throw std::runtime_error("DLS Wave has no pool cue");
    auto& instrument=instrumentAt(root,i);auto& regions=required(instrument,"LIST","lrgn");
    const auto count=read32(required(instrument,"insh").data,0);Bytes range(12),link(12);put16(range,2,127);put16(range,6,127);put32(link,8,static_cast<std::uint32_t>(cue-cues.begin()));
    regions.children.push_back(container("LIST","rgn ",{leaf("rgnh",range),leaf("wlnk",link)}));put32(required(instrument,"insh").data,0,count+1);(void)inspectDls(root);return count;
}
std::size_t duplicateDlsRegion(Chunk& root,std::size_t i,std::size_t r){
    (void)inspectDls(root);auto copy=regionAt(root,i,r);auto& instrument=instrumentAt(root,i);const auto count=read32(required(instrument,"insh").data,0);
    required(instrument,"LIST","lrgn").children.push_back(std::move(copy));put32(required(instrument,"insh").data,0,count+1);(void)inspectDls(root);return count;
}
void removeDlsRegion(Chunk& root,std::size_t i,std::size_t r){
    (void)inspectDls(root);(void)regionAt(root,i,r);auto& instrument=instrumentAt(root,i);auto& regions=required(instrument,"LIST","lrgn").children;
    std::size_t index=0;for(auto at=regions.begin();at!=regions.end();++at)if(at->id=="LIST"&&(at->type=="rgn "||at->type=="rgn2"))if(index++==r){regions.erase(at);break;}
    auto& h=required(instrument,"insh").data;put32(h,0,read32(h,0)-1);(void)inspectDls(root);
}
void scaleDlsWave(Chunk& root,std::size_t index,unsigned percent){
    (void)inspectDls(root);scalePcmWave(waveAt(root,index),percent);(void)inspectDls(root);
}
namespace {
template<class EditWave,class EditRegion>
void editDlsWaveFrames(Chunk& root,std::size_t index,EditWave editWave,EditRegion editRegion){
    const auto view=inspectDls(root);const auto frames=view.waves.at(index).mono.size();
    const auto cues=dlsCues(root);
    auto next=root;
    auto& wave=waveAt(next,index);
    editWave(wave);
    const auto editedFrames=inspectPcm(wave).frames;
    if(editedFrames==frames)return;
    const auto playback=dlsSamplePlayback(wave,editedFrames);
    for(const auto& region:view.regions)if(region.wave==index){
        auto& owner=regionAt(next,region.instrument,region.index);
        if(dlsPlaybackOverride(owner)==DlsPlaybackOverride::inherited){
            auto inherited=region;
            copyPlayback(inherited,playback);
            sample(owner,inherited,editedFrames,&wave,playback.options);
        }else if(optional(owner,"wsmp"))editRegion(owner,frames);
    }
    relocate(next,cues);(void)inspectDls(next);(void)next.encode();root=std::move(next);
}
}
void trimDlsWave(Chunk& root,std::size_t index,std::size_t begin,std::size_t end){
    editDlsWaveFrames(root,index,[&](Chunk& wave){trimPcmWave(wave,begin,end);},
        [&](Chunk& region,std::size_t frames){trimWavePositions(region,begin,end,frames);});
}
void eraseDlsWaveFrames(Chunk& root,std::size_t index,std::size_t begin,std::size_t end){
    editDlsWaveFrames(root,index,[&](Chunk& wave){erasePcmFrames(wave,begin,end);},
        [&](Chunk& region,std::size_t frames){spliceWavePositions(region,begin,end,0,frames);});
}
void insertDlsWaveFrames(Chunk& root,std::size_t index,std::size_t at,const Chunk& clipboard){
    const auto inserted=inspectPcm(clipboard).frames;
    editDlsWaveFrames(root,index,[&](Chunk& wave){insertPcmFrames(wave,at,clipboard);},
        [&](Chunk& region,std::size_t frames){spliceWavePositions(region,at,at,inserted,frames);});
}
void changeDlsRegion(Chunk& root,std::size_t i,std::size_t r,const Region& value){
    const auto view=inspectDls(root);if(value.keyLow>value.keyHigh||value.keyHigh>127||value.velocityLow>value.velocityHigh||value.velocityHigh>127||value.keyGroup>15||value.wave>=view.waves.size())throw std::runtime_error("Invalid DLS Region range or Wave");const auto cues=dlsCues(root);const auto cue=std::find(cues.begin(),cues.end(),value.wave);if(cue==cues.end())throw std::runtime_error("DLS Wave has no cue");auto& region=regionAt(root,i,r);auto& h=required(region,"rgnh").data;put16(h,0,value.keyLow);put16(h,2,value.keyHigh);put16(h,4,value.velocityLow);put16(h,6,value.velocityHigh);put16(h,8,value.options);put16(h,10,value.keyGroup);put32(required(region,"wlnk").data,8,static_cast<std::uint32_t>(cue-cues.begin()));const auto previous=std::find_if(view.regions.begin(),view.regions.end(),[&](const auto& old){return old.instrument==i&&old.index==r;});
    const bool unchanged=previous!=view.regions.end()&&previous->unityNote==value.unityNote&&previous->fineTune==value.fineTune&&previous->attenuation==value.attenuation&&previous->loopStart==value.loopStart&&previous->loopLength==value.loopLength&&previous->loopType==value.loopType;
    const auto& wave=dlsWaveAt(root,value.wave);
    const auto frames=view.waves[value.wave].mono.size();
    if(dlsPlaybackOverride(region)==DlsPlaybackOverride::inherited&&previous!=view.regions.end()){
        if(previous->loopStart!=value.loopStart||previous->loopLength!=value.loopLength||previous->loopType!=value.loopType)
            writePlaybackOverride(region,DlsPlaybackOverride::region);
        else {
            auto inherited=value;
            const auto defaults=dlsSamplePlayback(wave,frames);
            copyPlayback(inherited,defaults);
            sample(region,inherited,frames,&wave,defaults.options);
            (void)inspectDls(root);
            return;
        }
    }
    if(optional(region,"wsmp")||!unchanged)sample(region,value,frames,&wave);
    (void)inspectDls(root);
}
DlsSamplePlayback dlsSamplePlayback(const Chunk& owner,std::size_t frames){
    if(const auto* wsmp=optional(owner,"wsmp")){
        const auto& data=wsmp->data;
        if(data.size()<20)throw std::runtime_error("Truncated DLS sample header");
        const auto header=read32(data,0),loops=read32(data,16);
        if(header<20||header>data.size()||loops>1)throw std::runtime_error("Invalid DLS sample header");
        DlsSamplePlayback playback{0,0,0,read32(data,12)};
        if(loops){
            if(data.size()-header<16||read32(data,header)<16||read32(data,header)>data.size()-header)
                throw std::runtime_error("Invalid DLS sample loop");
            playback.type=read32(data,header+4);playback.start=read32(data,header+8);playback.length=read32(data,header+12);
            if(playback.type>1||!playback.length||std::uint64_t(playback.start)+playback.length>frames)
                throw std::runtime_error("DLS loop outside PCM");
        }
        return playback;
    }
    return {};
}
std::optional<DlsPlaybackOverride> dlsPlaybackOverride(const Chunk& region){
    if(const auto* marker=optional(region,playbackOverrideChunk)){
        const auto& data=marker->data;
        if(data.size()==6&&std::equal(data.begin(),data.begin()+5,"PRLP\x01")
            &&data[5]<=static_cast<std::uint8_t>(DlsPlaybackOverride::armed))
            return static_cast<DlsPlaybackOverride>(data[5]);
    }
    return {};
}
void setDlsRegionPlaybackOverride(Chunk& root,std::size_t instrument,std::size_t index,bool enabled){
    auto& region=regionAt(root,instrument,index);
    const auto state=dlsPlaybackOverride(region);
    if(!enabled&&state==DlsPlaybackOverride::armed){
        writePlaybackOverride(region,DlsPlaybackOverride::inherited);
        return;
    }
    const auto view=inspectDls(root);
    const auto found=std::ranges::find_if(view.regions,[&](const auto& r){return r.instrument==instrument&&r.index==index;});
    if(found==view.regions.end())throw std::runtime_error("DLS Region is no longer available");
    const auto frames=view.waves.at(found->wave).mono.size();
    const auto wavePlayback=dlsSamplePlayback(dlsWaveAt(root,found->wave),frames);
    // Re-enable the Wave controls without committing a different Region loop.
    // An explicit Playback edit replaces the Region values through WSMP.
    if(enabled&&state==DlsPlaybackOverride::inherited&&optional(region,"wsmp")
        &&dlsSamplePlayback(region,frames)!=wavePlayback){
        writePlaybackOverride(region,DlsPlaybackOverride::armed);
        return;
    }
    setDlsRegionPlayback(root,instrument,index,enabled,wavePlayback);
}
void setDlsRegionPlayback(Chunk& root,std::size_t instrument,std::size_t index,bool overrideWave,DlsSamplePlayback playback){
    const auto view=inspectDls(root);
    const auto found=std::find_if(view.regions.begin(),view.regions.end(),[&](const auto& r){return r.instrument==instrument&&r.index==index;});
    if(found==view.regions.end())throw std::runtime_error("DLS Region is no longer available");
    auto value=*found;
    const auto& wave=dlsWaveAt(root,value.wave);
    const auto frames=view.waves.at(value.wave).mono.size();
    if(!overrideWave)playback=dlsSamplePlayback(wave,frames);
    copyPlayback(value,playback);
    auto& region=regionAt(root,instrument,index);
    if(!overrideWave){
        const auto defaults=waveParameters(wave);
        if(value.unityNote==defaults.unityNote&&value.fineTune==defaults.fineTune&&
           value.attenuation==defaults.attenuation&&
           (!optional(region,"wsmp")||(wave.find("wsmp")&&region.find("wsmp")->data==wave.find("wsmp")->data))){
            inheritDlsRegionSample(root,instrument,index);
            return;
        }
    }
    sample(region,value,frames,&wave,playback.options);
    writePlaybackOverride(region,overrideWave?DlsPlaybackOverride::region:DlsPlaybackOverride::inherited);
    (void)inspectDls(root);
}
void setDlsWaveSample(Chunk& root,std::size_t index,const Region& value){
    const auto view=inspectDls(root);
    const auto cues=dlsCues(root);
    auto& wave=waveAt(root,index);
    const auto frames=view.waves.at(index).mono.size();
    sample(wave,value,frames);
    const auto playback=dlsSamplePlayback(wave,frames);
    for(auto region:view.regions)if(region.wave==index){
        auto& owner=regionAt(root,region.instrument,region.index);
        if(dlsPlaybackOverride(owner)==DlsPlaybackOverride::inherited){
            copyPlayback(region,playback);
            sample(owner,region,frames,&wave,playback.options);
        }
    }
    relocate(root,cues);
    (void)inspectDls(root);
}
namespace {
auto waveInfoTags(DlsWaveInfoField field){
    constexpr std::array tags{
        std::pair{"USBJ","ISBJ"},std::pair{"UART","IENG"},
        std::pair{"UCOP","ICOP"},std::pair{"UCMT","ICMT"}};
    return tags.at(static_cast<std::size_t>(field));
}
}
std::string dlsWaveInfo(const Chunk& wave,DlsWaveInfoField field){
    const auto [unicode,legacy]=waveInfoTags(field);
    if(const auto* list=optional(wave,"LIST","UNFO");list&&optional(*list,unicode))
        return segmentInfo(wave,unicode);
    if(const auto* list=optional(wave,"LIST","INFO"))
        if(const auto* text=optional(*list,legacy))
            return {text->data.begin(),std::find(text->data.begin(),text->data.end(),0)};
    return {};
}
void setDlsWaveInfo(Chunk& root,std::size_t index,DlsWaveInfoField field,const std::string& text){
    auto& wave=waveAt(root,index);
    if(dlsWaveInfo(wave,field)==text)return;
    const auto cues=dlsCues(root);
    const auto [unicode,legacy]=waveInfoTags(field);
    setSegmentInfo(wave,unicode,text);
    if(std::ranges::all_of(text,[](unsigned char c){return c>0&&c<128;})){
        if(auto* list=optional(wave,"LIST","INFO"))
            if(auto* value=optional(*list,legacy)){
                value->data.assign(text.begin(),text.end());
                value->data.push_back(0);
            }
    }
    relocate(root,cues);
}
void setDlsWaveGuid(Chunk& root,std::size_t index,const Guid& id){
    if(id==Guid{})throw std::runtime_error("Wave GUID cannot be zero");
    const auto cues=dlsCues(root);
    auto& wave=waveAt(root,index);
    auto* value=optional(wave,"guid");
    if(!value)value=optional(wave,"dlid");
    if(value){
        if(value->data.size()<16)throw std::runtime_error("Wave identity truncated");
        putGuid(value->data,0,id);
    }else wave.children.push_back(leaf("guid",Bytes(id.begin(),id.end())));
    relocate(root,cues);
}
void inheritDlsRegionSample(Chunk& root,std::size_t i,std::size_t r){
    auto& region=regionAt(root,i,r);
    (void)optional(region,"wsmp");
    const bool removeMarker=dlsPlaybackOverride(region).has_value();
    std::erase_if(region.children,[removeMarker](const auto& c){
        return c.id=="wsmp"||(removeMarker&&c.id==playbackOverrideChunk);
    });
    (void)inspectDls(root);
}
music::Envelope dlsEnvelope(const Chunk& instrument,const Chunk* region,unsigned& unsupported,
                           const DlsQueries* audition,bool* unresolvedCondition){
    music::Envelope result;
    const auto apply=[&](const Chunk& owner){
        for(const auto& list:owner.children){
            if(list.id!="LIST"||(list.type!="lart"&&list.type!="lar2"))continue;
            if(audition){
                const auto condition=dlsCondition(list,*audition);
                if(dlsConditionUnresolved(condition)&&unresolvedCondition)*unresolvedCondition=true;
                if(!dlsConditionAllows(condition))continue;
            }
            for(const auto& chunk:list.children)if(chunk.id=="art1"||chunk.id=="art2"){
                for(const auto& connection:connections(chunk)){
                    if(connection.source||connection.control||connection.transform||!envelopeDestination(connection.destination)){++unsupported;continue;}
                    if(connection.destination==0x206)result.attack=seconds(connection.scale);
                    if(connection.destination==0x207)result.decay=seconds(connection.scale);
                    if(connection.destination==0x209)result.release=seconds(connection.scale);
                    if(connection.destination==0x20a)result.sustain=std::clamp(connection.scale/(65536.0*1000),0.0,1.0);
                }
            }
        }
    };
    apply(instrument);if(region)apply(*region);return result;
}
void setDlsEnvelope(Chunk& root,std::size_t i,std::optional<std::size_t> r,const music::Envelope& value){
    for(auto v:{value.attack,value.decay,value.release})if(!std::isfinite(v)||v<0||v>60)throw std::runtime_error("Envelope time must be 0-60 seconds");if(!std::isfinite(value.sustain)||value.sustain<0||value.sustain>1)throw std::runtime_error("Envelope sustain must be 0-100%");
    auto& owner=r?regionAt(root,i,*r):instrumentAt(root,i);
    // Replace only static EG1 connections, retaining modulation and every
    // unrelated record/header/tail. The final block overrides earlier EG1.
    Chunk* target=nullptr;
    for(auto& list:owner.children)if(list.id=="LIST"&&(list.type=="lart"||list.type=="lar2"))for(auto& c:list.children)if(c.id=="art1"||c.id=="art2"){
        if(c.id=="art1"&&!target)target=&c;const auto old=connections(c);const auto header=read32(c.data,0);Bytes b(c.data.begin(),c.data.begin()+header);unsigned count=0;
        for(std::size_t n=0;n<old.size();++n)if(old[n].source||old[n].control||old[n].transform||!envelopeDestination(old[n].destination)){b.insert(b.end(),c.data.begin()+header+n*12,c.data.begin()+header+(n+1)*12);++count;}
        b.insert(b.end(),c.data.begin()+header+old.size()*12,c.data.end());put32(b,4,count);c.data=std::move(b);
    }
    Bytes data(8+4*12);put32(data,0,8);put32(data,4,4);const unsigned destinations[]{0x206,0x207,0x20a,0x209};const std::int32_t scales[]{timecents(value.attack),timecents(value.decay),static_cast<std::int32_t>(std::lround(value.sustain*1000*65536)),timecents(value.release)};
    for(std::size_t n=0;n<4;++n){put16(data,8+n*12+4,static_cast<std::uint16_t>(destinations[n]));put32(data,8+n*12+8,static_cast<std::uint32_t>(scales[n]));}if(target){const auto old=connections(*target);const auto header=read32(target->data,0);target->data.insert(target->data.begin()+header+old.size()*12,data.begin()+8,data.end());put32(target->data,4,static_cast<std::uint32_t>(old.size()+4));}
    else owner.children.push_back(container("LIST","lart",{leaf("art1",data)}));(void)inspectDls(root);
}
void setDlsInstrumentRelease(Chunk& root,std::size_t index,double value){
    if(!std::isfinite(value)||value<0||value>60)
        throw std::runtime_error("Envelope time must be 0-60 seconds");
    constexpr std::uint16_t releaseDestination=0x209;
    const auto scale=static_cast<std::uint32_t>(timecents(value));
    auto& instrument=instrumentAt(root,index);
    // Follow the read order and update the effective static release in place.
    for(auto& list:std::ranges::reverse_view(instrument.children)){
        if(list.id!="LIST"||(list.type!="lart"&&list.type!="lar2"))continue;
        for(auto& chunk:std::ranges::reverse_view(list.children)){
            if(chunk.id!="art1"&&chunk.id!="art2")continue;
            const auto records=connections(chunk);
            for(std::size_t n=records.size();n>0;--n){
                const auto& record=records[n-1];
                if(!record.source&&!record.control&&!record.transform&&record.destination==releaseDestination){
                    put32(chunk.data,read32(chunk.data,0)+(n-1)*12+8,scale);
                    return;
                }
            }
        }
    }
    Bytes data(20);
    put32(data,0,8);
    put32(data,4,1);
    put16(data,12,releaseDestination);
    put32(data,16,scale);
    instrument.children.push_back(container("LIST","lart",{leaf("art1",std::move(data))}));
}
}
