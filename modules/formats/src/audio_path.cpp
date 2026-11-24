#include <producer/formats/audio_path.h>
#include <producer/formats/directmusic.h>
#include <producer/formats/segment_trigger.h>

#include <algorithm>
#include <bit>
#include <stdexcept>

namespace producer::formats::directmusic {
namespace {
constexpr Guid defaultSynth{0x32,0x94,0xbb,0x26,0xfe,0x45,0xd3,0x48,0xa3,0x75,0x24,0x72,0xc5,0xe3,0xe7,0x86};
constexpr std::uint32_t stereoCaps=0x000180c0;
constexpr auto channelLimit=0xfffffffcu;
constexpr auto embeddedAudioPathDisabled="maof";
bool is(const Chunk& c,const char* id,const char* type="") {return c.id==id&&(!*type||c.type==type);}
template<class C> auto unique(C& root,const char* id,const char* type="") {
    auto* item=root.find(id,type);
    if(item&&std::count_if(root.children.begin(),root.children.end(),[&](const auto& c){return is(c,id,type);})!=1)
        throw std::runtime_error("Ambiguous AudioPath chunk");
    return item;
}
template<class C> auto& required(C& root,const char* id,const char* type="") {
    if(auto* item=unique(root,id,type))return *item;
    throw std::runtime_error("Missing AudioPath "+std::string(id)+type+" chunk");
}
Chunk& ensureList(Chunk& root,const char* type) {
    if(auto* item=unique(root,"LIST",type))return *item;
    root.children.push_back(container("LIST",type));return root.children.back();
}
auto nth(Chunk& root,std::size_t index,const char* id,const char* type="") {
    auto found=root.children.begin();
    for(;found!=root.children.end();++found)if(is(*found,id,type)&&index--==0)return found;
    throw std::runtime_error("Select an existing AudioPath item");
}
std::uint64_t endOf(std::uint32_t base,std::uint32_t count) {return std::uint64_t(base)+count;}
bool overlaps(std::uint32_t a,std::uint32_t n,std::uint32_t b,std::uint32_t m) {return a<endOf(b,m)&&b<endOf(a,n);}
void checkRange(std::uint32_t base,std::uint32_t count) {
    if(!count||endOf(base,count)>channelLimit)throw std::runtime_error("Invalid AudioPath PChannel range");
}
Chunk makePort(std::uint32_t base,std::uint32_t count) {
    Bytes header(28),parameters(36);
    putGuid(header,0,defaultSynth);put32(header,16,base);put32(header,20,count);put32(header,24,2);
    put32(parameters,0,36);put32(parameters,4,2);put32(parameters,12,(count-1)/16+1);
    return container("LIST","pcfl",{leaf("pcfh",std::move(header)),leaf("pprh",std::move(parameters)),container("LIST","pchl")});
}
Chunk attributes(const Guid& id,std::uint32_t flags) {
    Bytes data(20);putGuid(data,0,id);put32(data,16,flags);return leaf("ddah",std::move(data));
}
Chunk descriptor(const Guid& id,unsigned channels,bool mixIn) {
    Bytes data(20);put32(data,0,stereoCaps);put16(data,4,static_cast<std::uint16_t>(channels));
    auto result=container("RIFF","DSBC",{leaf("guid",Bytes(id.begin(),id.end())),leaf("dsbd",std::move(data))});
    if(!mixIn){Bytes buses(channels*4);if(channels==2)put32(buses,4,1);result.children.push_back(leaf("bsid",std::move(buses)));}
    return result;
}
Chunk& portAt(Chunk& root,std::size_t index) {return *nth(required(root,"LIST","pcsl"),index,"LIST","pcfl");}
std::size_t relativeBuffer(const AudioPathView& view,std::size_t buffer) {
    const auto port=view.buffers.at(buffer).port;
    return static_cast<std::size_t>(std::count_if(view.buffers.begin(),view.buffers.begin()+buffer,[&](const auto& b){return b.port==port;}));
}
Chunk& bufferOwner(Chunk& root,const AudioPathBuffer& buffer) {return buffer.port?portAt(root,*buffer.port):root;}
Chunk& bufferAt(Chunk& root,const AudioPathView& view,std::size_t buffer) {
    return *nth(bufferOwner(root,view.buffers.at(buffer)),relativeBuffer(view,buffer),"LIST","dbfl");
}
std::optional<std::size_t> lookupBuffer(const AudioPathView& path,std::optional<std::size_t> port,const Guid& id) {
    std::optional<std::size_t> global;
    for(std::size_t i=0;i<path.buffers.size();++i)if(path.buffers[i].id==id){
        if(port==path.buffers[i].port)return i;
        if(!path.buffers[i].port)global=i;
    }
    return global;
}
AudioPathBuffer readBuffer(const Chunk& entry,std::optional<std::size_t> port) {
    const auto& attr=required(entry,"ddah").data;
    AudioPathBuffer result;
    result.id=readGuid(attr,0);result.port=port;result.flags=read32(attr,16);
    const auto* desc=unique(entry,"RIFF","DSBC");
    if(result.flags&audioBufferPredefined){
        if(result.id==stereoBufferId||result.id==reverbBufferId||result.id==environmentalBufferId)result.channels=2;
        if(result.id==monoBufferId||result.id==dry3dBufferId)result.channels=1;
    }else if(!desc)throw std::runtime_error("Custom AudioPath buffer lacks a DSBC descriptor");
    if(!desc)return result;
    if(const auto* id=unique(*desc,"guid");id&&(id->data.size()!=16||readGuid(id->data,0)!=result.id))
        throw std::runtime_error("AudioPath buffer identities disagree");
    if(const auto* info=unique(*desc,"LIST","UNFO"))if(const auto* name=unique(*info,"UNAM"))
        result.name=decodeUtf16le(name->data);
    const auto& data=required(*desc,"dsbd").data;
    if(data.size()<20)throw std::runtime_error("Truncated AudioPath buffer descriptor");
    result.capabilities=read32(data,0);result.channels=read16(data,4);
    result.volume=readSigned32(data,8);result.pan=readSigned32(data,12);
    if(!result.channels)throw std::runtime_error("AudioPath buffer has no channels");
    if(const auto* buses=unique(*desc,"bsid")){
        if(buses->data.size()%4)throw std::runtime_error("Truncated AudioPath bus list");
        for(std::size_t p=0;p<buses->data.size();p+=4)result.buses.push_back(read32(buses->data,p));
    }
    if(const auto* list=unique(*desc,"LIST","fxls"))for(const auto& chunk:list->children)if(is(chunk,"RIFF","DSFX")){
        const auto& header=required(chunk,"fxhr").data;
        if(header.size()<56)throw std::runtime_error("Truncated AudioPath effect header");
        AudioPathEffect effect{readGuid(header,4),readGuid(header,36),read32(header,0),{},false,{}};
        if(const auto* info=chunk.find("LIST","UNFO"))if(const auto* name=info->find("UNAM"))try{
            effect.name=decodeUtf16le(name->data);
        }catch(const std::runtime_error&){/* Optional authoring text must not prevent playback. */}
        const auto* bytes=unique(chunk,"data");
        effect.nativeState=bytes&&(effect.classId==fileOutputClass||!bytes->data.empty());
        if(effect.classId==audioSendClass){
            if(!bytes)effect.attenuation=0;
            else if(bytes->data.size()==4){
                const auto gain=readSigned32(bytes->data,0);
                if(gain>=-10000&&gain<=0)effect.attenuation=gain;
            }
        }else if(effect.classId==echoEffectClass){
            if(!effect.nativeState)effect.echo=AudioPathEcho{50,50,500,500};
            else if(bytes->data.size()==20&&read32(bytes->data,16)==0){
                const auto value=[&](std::size_t offset){return std::bit_cast<float>(read32(bytes->data,offset));};
                const AudioPathEcho echo{value(0),value(4),value(8),value(12)};
                if(echo.wetDryMix>=0&&echo.wetDryMix<=100&&echo.feedback>=0&&echo.feedback<=100&&
                    echo.leftDelayMs>=1&&echo.leftDelayMs<=2000&&echo.rightDelayMs>=1&&echo.rightDelayMs<=2000)
                    effect.echo=echo;
            }
        }
        result.effects.push_back(effect);
    }
    return result;
}
void validatePortRange(const AudioPathView& view,std::size_t port,std::uint32_t base,std::uint32_t count) {
    checkRange(base,count);
    for(std::size_t i=0;i<view.ports.size();++i)if(i!=port&&overlaps(base,count,view.ports[i].base,view.ports[i].count))
        throw std::runtime_error("AudioPath port ranges overlap");
}
void validateRoute(const AudioPathPort& port,std::size_t index,const AudioPathRoute& route) {
    checkRange(route.base,route.count);
    if(route.base<port.base||endOf(route.base,route.count)>endOf(port.base,port.count))
        throw std::runtime_error("The route must be inside the port range");
    for(std::size_t i=0;i<port.routes.size();++i)
        if(i!=index&&overlaps(route.base,route.count,port.routes[i].base,port.routes[i].count))
            throw std::runtime_error("AudioPath route ranges overlap");
}
Chunk& editableBuffer(Chunk& root,const AudioPathView& path,std::size_t index) {
    const auto& buffer=path.buffers.at(index);
    auto& entry=bufferAt(root,path,index);
    if(!(buffer.flags&audioBufferPredefined))return required(entry,"RIFF","DSBC");
    if((buffer.id!=stereoBufferId&&buffer.id!=monoBufferId)||entry.find("RIFF","DSBC"))
        throw std::runtime_error("This predefined buffer has fixed settings");
    const auto replacement=newGuid();
    auto& attr=required(entry,"ddah").data;
    putGuid(attr,0,replacement);put32(attr,16,buffer.flags&~audioBufferPredefined);
    for(std::size_t p=0;p<path.ports.size();++p)if(auto* list=unique(portAt(root,p),"LIST","pchl")){
        std::size_t indexInPort=0;
        for(auto& route:list->children)if(is(route,"pchh")){
            const auto& resolved=path.ports[p].routes.at(indexInPort++).buffers;
            for(std::size_t i=0;i<resolved.size();++i)if(resolved[i]==index)putGuid(route.data,16+16*i,replacement);
        }
    }
    for(std::size_t b=0;b<path.buffers.size();++b)for(std::size_t i=0;i<path.buffers[b].effects.size();++i){
        const auto& effect=path.buffers[b].effects[i];
        if(effect.classId!=audioSendClass||audioPathDestination(path,b,effect.sendTo)!=index)continue;
        auto& list=required(required(bufferAt(root,path,b),"RIFF","DSBC"),"LIST","fxls");
        auto& header=required(*nth(list,i,"RIFF","DSFX"),"fxhr").data;
        putGuid(header,36,replacement);
    }
    entry.children.push_back(descriptor(replacement,buffer.channels,buffer.mixIn()));return entry.children.back();
}
Chunk& effectList(Chunk& root,const AudioPathView& view,std::size_t index) {
    auto& desc=editableBuffer(root,view,index);
    auto& flags=required(desc,"dsbd").data;put32(flags,0,read32(flags,0)|audioBufferEffects);
    return ensureList(desc,"fxls");
}
Chunk makeEffect(const Guid& id,const Guid& target={},std::optional<std::int32_t> gain={}) {
    Bytes header(56);putGuid(header,4,id);putGuid(header,36,target);
    auto result=container("RIFF","DSFX",{leaf("fxhr",std::move(header))});
    if(gain){Bytes data(4);put32(data,0,static_cast<std::uint32_t>(*gain));result.children.push_back(leaf("data",std::move(data)));}
    return result;
}
void checkSend(const AudioPathView& view,std::size_t source,std::size_t destination,std::int32_t gain) {
    if(gain< -10000||gain>0)throw std::runtime_error("Send attenuation must be between -10000 and 0 hundredths of a decibel");
    if(!audioPathCanSend(view,source,destination))throw std::runtime_error("Choose a compatible mix-in buffer that does not create a Send cycle");
}
}

Chunk newAudioPath(const std::string& name) {
    auto port=makePort(0,16);
    Bytes route(32);put32(route,4,16);put32(route,8,1);putGuid(route,16,stereoBufferId);
    port.find("LIST","pchl")->children.push_back(leaf("pchh",std::move(route)));
    const auto id=newGuid();
    auto root=container("RIFF","DMAP",{leaf("guid",Bytes(id.begin(),id.end())),
        container("LIST","pcsl",{std::move(port)}),
        container("LIST","dbfl",{attributes(stereoBufferId,audioBufferPredefined)})});
    setDocumentName(root,name);return root;
}
Chunk standardAudioPath(StandardAudioPath preset,const std::string& name) {
    auto root=newAudioPath(name);
    auto& bufferAttributes=required(required(root,"LIST","dbfl"),"ddah").data;
    auto& route=required(required(portAt(root,0),"LIST","pchl"),"pchh").data;
    const auto buffer=preset==StandardAudioPath::dry3d?dry3dBufferId:
        preset==StandardAudioPath::mono?monoBufferId:stereoBufferId;
    putGuid(bufferAttributes,0,buffer);
    putGuid(route,16,buffer);
    setAudioPathPortRange(root,0,0,channelLimit);
    put32(route,4,channelLimit);
    if(preset==StandardAudioPath::stereoReverb){
        root.children.push_back(container("LIST","dbfl",{attributes(reverbBufferId,audioBufferPredefined|audioBufferMixIn)}));
        addAudioPathSend(root,0,1,-1800);
    }
    return root;
}
AudioPathView inspectAudioPath(const Chunk& root) {
    if(!is(root,"RIFF","DMAP"))throw std::runtime_error("Expected a DMAP AudioPath");
    if(const auto* guid=unique(root,"guid");guid&&guid->data.size()!=16)throw std::runtime_error("Invalid AudioPath GUID");
    AudioPathView view;
    std::vector<const Chunk*> ports;
    const auto readBuffers=[&](const Chunk& owner,std::optional<std::size_t> port){
        for(const auto& entry:owner.children)if(is(entry,"LIST","dbfl")){
            auto buffer=readBuffer(entry,port);
            if(std::any_of(view.buffers.begin(),view.buffers.end(),[&](const auto& b){return b.port==port&&b.id==buffer.id;}))
                throw std::runtime_error("Duplicate AudioPath buffer identity in the same scope");
            view.buffers.push_back(std::move(buffer));
        }
    };
    readBuffers(root,{});
    if(const auto* list=unique(root,"LIST","pcsl"))for(const auto& entry:list->children)if(is(entry,"LIST","pcfl")){
        const auto& header=required(entry,"pcfh").data;
        const auto& params=required(entry,"pprh").data;
        if(params.size()<32||read32(params,0)<32||read32(params,0)>params.size())
            throw std::runtime_error("Truncated AudioPath port parameters");
        AudioPathPort port{read32(header,16),read32(header,20),read32(header,24),{}};
        validatePortRange(view,SIZE_MAX,port.base,port.count);
        readBuffers(entry,ports.size());ports.push_back(&entry);view.ports.push_back(std::move(port));
    }
    for(std::size_t p=0;p<ports.size();++p)if(const auto* list=unique(*ports[p],"LIST","pchl"))for(const auto& chunk:list->children)if(is(chunk,"pchh")){
        const auto& bytes=chunk.data;
        AudioPathRoute route{read32(bytes,0),read32(bytes,4),read32(bytes,12),{}};
        const auto count=read32(bytes,8);
        if(count>(bytes.size()-16)/16)throw std::runtime_error("Truncated AudioPath route destinations");
        for(std::size_t i=0;i<count;++i){
            const auto found=lookupBuffer(view,p,readGuid(bytes,16+16*i));
            if(!found)throw std::runtime_error("Missing AudioPath route buffer");
            if(std::find(route.buffers.begin(),route.buffers.end(),*found)!=route.buffers.end())
                throw std::runtime_error("Repeated AudioPath route buffer");
            route.buffers.push_back(*found);
        }
        auto& port=view.ports[p];validateRoute(port,SIZE_MAX,route);port.routes.push_back(std::move(route));
    }
    return view;
}
const Chunk* embeddedAudioPath(const Chunk& segment) {return unique(segment,"RIFF","DMAP");}
const Chunk* enabledEmbeddedAudioPath(const Chunk& segment) {
    const auto* path=embeddedAudioPath(segment);
    if(!path)return nullptr;
    const auto& header=required(segment,"segh").data;
    // Earlier Mac documents used the embedded path even without DMUS_SEGF_USE_AUDIOPATH.
    return (read32(header,20)&triggerUseAudioPath)||!segment.find(embeddedAudioPathDisabled)?path:nullptr;
}
void setEmbeddedAudioPathEnabled(Chunk& segment,bool enabled) {
    if(!is(segment,"RIFF","DMSG")||(enabled&&!embeddedAudioPath(segment)))
        throw std::runtime_error("Select a Segment with an embedded AudioPath");
    auto& header=required(segment,"segh").data;
    const auto flags=read32(header,20);
    put32(header,20,enabled?flags|triggerUseAudioPath:flags&~triggerUseAudioPath);
    if(enabled||!embeddedAudioPath(segment))
        std::erase_if(segment.children,[](const auto& child){return child.id==embeddedAudioPathDisabled;});
    else if(!segment.find(embeddedAudioPathDisabled))
        segment.children.push_back(leaf(embeddedAudioPathDisabled,{}));
}
void setEmbeddedAudioPath(Chunk& segment,const Chunk* path) {
    if(!is(segment,"RIFF","DMSG"))throw std::runtime_error("Select a Segment to assign an AudioPath");
    auto* embedded=unique(segment,"RIFF","DMAP");
    if(path){
        (void)inspectAudioPath(*path);
        if(embedded)*embedded=*path;else segment.children.push_back(*path);
    }else if(embedded){
        segment.children.erase(segment.children.begin()+(embedded-segment.children.data()));
    }
    setEmbeddedAudioPathEnabled(segment,path!=nullptr);
}
std::optional<std::size_t> audioPathDestination(const AudioPathView& view,std::size_t source,const Guid& id) {
    return lookupBuffer(view,view.buffers.at(source).port,id);
}
bool audioPathCanSend(const AudioPathView& view,std::size_t source,std::size_t destination) {
    if(source>=view.buffers.size()||destination>=view.buffers.size())return false;
    const auto& from=view.buffers[source];const auto& to=view.buffers[destination];
    if(source==destination||!to.mixIn()||!to.buses.empty()||!from.channels||!to.channels||
        audioPathDestination(view,source,to.id)!=destination)return false;
    for(const auto& port:view.ports)for(const auto& route:port.routes)
        if(std::find(route.buffers.begin(),route.buffers.end(),destination)!=route.buffers.end())return false;
    std::vector<std::size_t> pending{destination};
    std::vector<bool> visited(view.buffers.size());
    while(!pending.empty()){
        const auto at=pending.back();pending.pop_back();
        if(at==source)return false;
        if(visited[at])continue;
        visited[at]=true;
        for(const auto& effect:view.buffers[at].effects)if(effect.classId==audioSendClass)
            if(const auto next=audioPathDestination(view,at,effect.sendTo))pending.push_back(*next);
    }
    return true;
}
std::size_t addAudioPathPort(Chunk& root,std::uint32_t base,std::uint32_t count) {
    const auto view=inspectAudioPath(root);validatePortRange(view,SIZE_MAX,base,count);
    ensureList(root,"pcsl").children.push_back(makePort(base,count));return view.ports.size();
}
void setAudioPathPortRange(Chunk& root,std::size_t port,std::uint32_t base,std::uint32_t count) {
    const auto view=inspectAudioPath(root);validatePortRange(view,port,base,count);
    for(const auto& route:view.ports.at(port).routes)if(route.base<base||endOf(route.base,route.count)>endOf(base,count))
        throw std::runtime_error("The port range must contain its routes");
    auto& entry=portAt(root,port);
    auto& header=required(entry,"pcfh").data;put32(header,16,base);put32(header,20,count);
    auto& params=required(entry,"pprh").data;if(read32(params,4)&2)put32(params,12,(count-1)/16+1);
}
std::size_t setAudioPathRoute(Chunk& root,std::size_t port,std::optional<std::size_t> index,const AudioPathRoute& route) {
    const auto view=inspectAudioPath(root);const auto& selected=view.ports.at(port);
    validateRoute(selected,index.value_or(SIZE_MAX),route);
    std::vector<std::size_t> seen;
    for(const auto i:route.buffers){
        const auto& buffer=view.buffers.at(i);
        if(buffer.mixIn()||lookupBuffer(view,port,buffer.id)!=i||std::find(seen.begin(),seen.end(),i)!=seen.end())
            throw std::runtime_error("Choose distinct input buffers that belong to this port or AudioPath");
        seen.push_back(i);
    }
    auto& list=ensureList(portAt(root,port),"pchl");
    const auto where=index?nth(list,*index,"pchh"):list.children.end();
    Bytes data(16+16*route.buffers.size());
    if(index){
        const auto& old=where->data;std::copy_n(old.begin(),16,data.begin());
        data.insert(data.end(),old.begin()+16+16*read32(old,8),old.end());
    }else put32(data,12,route.flags);
    put32(data,0,route.base);put32(data,4,route.count);put32(data,8,static_cast<std::uint32_t>(route.buffers.size()));
    for(std::size_t i=0;i<route.buffers.size();++i)putGuid(data,16+16*i,view.buffers[route.buffers[i]].id);
    if(index)where->data=std::move(data);else list.children.push_back(leaf("pchh",std::move(data)));
    return index.value_or(selected.routes.size());
}
void deleteAudioPathRoute(Chunk& root,std::size_t port,std::size_t route) {
    auto& list=required(portAt(root,port),"LIST","pchl");list.children.erase(nth(list,route,"pchh"));
}
std::size_t addAudioPathBuffer(Chunk& root,unsigned channels,bool mixIn) {
    if(channels!=1&&channels!=2)throw std::runtime_error("Choose a mono or stereo buffer");
    const auto view=inspectAudioPath(root);
    const auto index=static_cast<std::size_t>(std::count_if(view.buffers.begin(),view.buffers.end(),[](const auto& b){return !b.port;}));
    const auto id=newGuid();
    root.children.push_back(container("LIST","dbfl",{attributes(id,mixIn?audioBufferMixIn:0),descriptor(id,channels,mixIn)}));
    return index;
}
std::size_t addEnvironmentalAudioBuffer(Chunk& root) {
    const auto view=inspectAudioPath(root);
    if(const auto existing=lookupBuffer(view,{},environmentalBufferId))return *existing;
    const auto index=static_cast<std::size_t>(std::count_if(view.buffers.begin(),view.buffers.end(),[](const auto& b){return !b.port;}));
    root.children.push_back(container("LIST","dbfl",{attributes(environmentalBufferId,audioBufferPredefined|audioBufferMixIn)}));return index;
}
void deleteAudioPathBuffer(Chunk& root,std::size_t index) {
    const auto view=inspectAudioPath(root);
    for(const auto& port:view.ports)for(const auto& route:port.routes)
        if(std::find(route.buffers.begin(),route.buffers.end(),index)!=route.buffers.end())
            throw std::runtime_error("Remove the buffer from its PChannel routes first");
    for(std::size_t i=0;i<view.buffers.size();++i)for(const auto& effect:view.buffers[i].effects)
        if(effect.classId==audioSendClass&&audioPathDestination(view,i,effect.sendTo)==index)
            throw std::runtime_error("Remove the Sends to this buffer first");
    auto& owner=bufferOwner(root,view.buffers.at(index));
    owner.children.erase(nth(owner,relativeBuffer(view,index),"LIST","dbfl"));
}
void setAudioPathBufferLevels(Chunk& root,std::size_t index,std::int32_t volume,std::int32_t pan) {
    if(volume< -10000||volume>0||pan< -10000||pan>10000)throw std::runtime_error("Invalid AudioPath buffer volume or pan");
    const auto view=inspectAudioPath(root);
    if((view.buffers.at(index).flags&audioBufferPredefined)&&volume==0&&pan==0)return;
    auto& data=required(editableBuffer(root,view,index),"dsbd").data;
    put32(data,0,read32(data,0)|audioBufferVolume|audioBufferPan);
    put32(data,8,static_cast<std::uint32_t>(volume));put32(data,12,static_cast<std::uint32_t>(pan));
}
std::vector<std::uint32_t> audioPathInputBuses(const AudioPathBuffer& buffer) {
    if(buffer.mixIn()||!buffer.buses.empty())return buffer.buses;
    if(buffer.channels==1)return {audioBusLeft};
    if(buffer.channels==2)return {audioBusLeft,audioBusRight};
    return {};
}
bool validAudioPathInputBuses(unsigned channels,const std::vector<std::uint32_t>& buses) noexcept {
    return (channels==1||channels==2)&&!buses.empty()&&buses.size()<=channels&&
        (buses.size()!=2||buses.front()!=buses.back())&&
        std::all_of(buses.begin(),buses.end(),[](auto id){return id==audioBusLeft||id==audioBusRight;});
}
void setAudioPathBufferBuses(Chunk& root,std::size_t index,unsigned channels,const std::vector<std::uint32_t>& buses) {
    const auto view=inspectAudioPath(root);
    const auto& buffer=view.buffers.at(index);
    if(buffer.mixIn()||(buffer.capabilities&audioBuffer3d))
        throw std::runtime_error("Select a mono or stereo synth input buffer");
    if(channels==buffer.channels&&buses==audioPathInputBuses(buffer))return;
    if(!validAudioPathInputBuses(channels,buses))
        throw std::runtime_error("Choose a supported synth bus assignment");
    Bytes data(buses.size()*4);
    for(std::size_t i=0;i<buses.size();++i)put32(data,i*4,buses[i]);
    auto& desc=editableBuffer(root,view,index);
    auto& header=required(desc,"dsbd").data;
    put16(header,4,static_cast<std::uint16_t>(channels));
    if(auto* list=unique(desc,"bsid"))list->data=std::move(data);
    else desc.children.push_back(leaf("bsid",std::move(data)));
}
std::size_t addAudioPathReverb(Chunk& root,std::size_t buffer) {
    const auto view=inspectAudioPath(root);
    const auto count=view.buffers.at(buffer).effects.size();
    effectList(root,view,buffer).children.push_back(makeEffect(wavesReverbClass));return count;
}
std::size_t insertAudioPathEffect(Chunk& root,std::size_t buffer,std::size_t position,const Guid& type,const std::string& name) {
    if(type!=wavesReverbClass&&type!=fileOutputClass)throw std::runtime_error("Choose a supported effect type");
    const auto view=inspectAudioPath(root);
    const auto& effects=view.buffers.at(buffer).effects;
    if(position>effects.size())throw std::runtime_error("Select an insertion position in the Effects List");
    if(type==fileOutputClass&&std::any_of(effects.begin(),effects.end(),[](const auto& effect){return effect.classId==fileOutputClass;}))
        throw std::runtime_error("The buffer already contains a FileOutput effect");
    auto effect=makeEffect(type);
    if(!name.empty())setDocumentName(effect,name);
    auto& list=effectList(root,view,buffer);
    const auto where=position==effects.size()?list.children.end():nth(list,position,"RIFF","DSFX");
    list.children.insert(where,std::move(effect));
    return position;
}
void setAudioPathEffectName(Chunk& root,std::size_t buffer,std::size_t effect,const std::string& name) {
    const auto view=inspectAudioPath(root);
    if(view.buffers.at(buffer).effects.at(effect).name==name)return;
    auto& list=required(required(bufferAt(root,view,buffer),"RIFF","DSBC"),"LIST","fxls");
    setDocumentName(*nth(list,effect,"RIFF","DSFX"),name);
}
std::size_t addAudioPathSend(Chunk& root,std::size_t buffer,std::size_t destination,std::int32_t gain) {
    const auto view=inspectAudioPath(root);checkSend(view,buffer,destination,gain);
    const auto count=view.buffers.at(buffer).effects.size();
    effectList(root,view,buffer).children.push_back(makeEffect(audioSendClass,view.buffers[destination].id,gain));return count;
}
void setAudioPathSend(Chunk& root,std::size_t buffer,std::size_t effect,std::size_t destination,std::int32_t gain) {
    const auto view=inspectAudioPath(root);checkSend(view,buffer,destination,gain);
    const auto& old=view.buffers.at(buffer).effects.at(effect);
    if(old.classId!=audioSendClass||!old.attenuation)throw std::runtime_error("Select a supported Send effect");
    auto& list=effectList(root,view,buffer);auto& item=*nth(list,effect,"RIFF","DSFX");
    putGuid(required(item,"fxhr").data,36,view.buffers[destination].id);
    if(!item.find("data"))item.children.push_back(leaf("data",Bytes(4)));
    put32(required(item,"data").data,0,static_cast<std::uint32_t>(gain));
}
void moveAudioPathEffect(Chunk& root,std::size_t buffer,std::size_t effect,std::size_t destination) {
    const auto view=inspectAudioPath(root);
    if(destination>=view.buffers.at(buffer).effects.size()||effect>=view.buffers.at(buffer).effects.size())
        throw std::runtime_error("Select an existing effect");
    auto& list=effectList(root,view,buffer);
    const auto from=nth(list,effect,"RIFF","DSFX"),to=nth(list,destination,"RIFF","DSFX");
    for(auto it=from;it!=to;){
        auto next=it;
        do{if(from<to)++next;else --next;}while(!is(*next,"RIFF","DSFX"));
        std::iter_swap(it,next);it=next;
    }
}
void deleteAudioPathEffect(Chunk& root,std::size_t buffer,std::size_t effect) {
    const auto view=inspectAudioPath(root);auto& list=effectList(root,view,buffer);
    list.children.erase(nth(list,effect,"RIFF","DSFX"));
}
}
