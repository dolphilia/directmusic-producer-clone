#include <producer/formats/wave_edit.h>
#include <algorithm>
#include <array>
#include <cstdlib>
#include <limits>
#include <map>
#include <stdexcept>

namespace producer::formats::directmusic {
namespace {
template<class C> auto* optional(C& root,const std::string& id,const std::string& type="") {
    if(std::count_if(root.children.begin(),root.children.end(),[&](const auto& c){return c.id==id&&(type.empty()||c.type==type);})>1)
        throw std::runtime_error("Ambiguous Wave chunk: "+id+type);
    return root.find(id,type);
}
template<class C> auto& required(C& root,const std::string& id) {
    auto* c=optional(root,id);if(!c)throw std::runtime_error("Missing Wave chunk: "+id);return *c;
}
void checkDerivedPeaks(const Chunk& root) {
    for(const auto* id:{"PEAK","levl"})if(optional(root,id))
        throw std::runtime_error(std::string("PCM editing does not yet rebuild ")+id+" peak metadata");
}
struct PcmFrames {
    PcmInfo info;
    ByteView data;
    explicit PcmFrames(const Chunk& root):info(inspectPcm(root)),data(required(root,"data").data){}
    int sample(std::size_t frame,unsigned channel) const {
        const auto at=frame*info.blockAlign+channel*(info.bits/8);
        return info.bits==8?int(data[at])-128:readSigned16(data,at);
    }
};
}
PcmInfo inspectPcm(const Chunk& root) {
    if(!((root.id=="RIFF"&&root.type=="WAVE")||(root.id=="LIST"&&root.type=="wave")))
        throw std::runtime_error("Expected PCM Wave");
    const auto& f=required(root,"fmt ").data;
    if(f.size()<16||read16(f,0)!=1||read16(f,2)<1||read16(f,2)>32||(read16(f,14)!=8&&read16(f,14)!=16)||!read32(f,4))
        throw std::runtime_error("PCM editing supports 8/16-bit integer Wave");
    PcmInfo result;result.channels=read16(f,2);result.bits=read16(f,14);result.sampleRate=read32(f,4);result.blockAlign=read16(f,12);
    if(result.blockAlign!=result.channels*(result.bits/8)||read32(f,8)!=std::uint64_t(result.sampleRate)*result.blockAlign)
        throw std::runtime_error("Invalid PCM alignment or sample rate");
    const auto bytes=required(root,"data").data.size();if(bytes%result.blockAlign)throw std::runtime_error("Partial PCM frame");
    result.frames=bytes/result.blockAlign;return result;
}
void scalePcmWave(Chunk& root,unsigned percent) {
    if(percent>400)throw std::runtime_error("PCM volume must be 0-400 percent");
    const auto info=inspectPcm(root);checkDerivedPeaks(root);
    auto data=required(root,"data").data;
    for(std::size_t at=0;at<data.size();at+=info.bits/8) {
        const int value=info.bits==8?int(data[at])-128:int(readSigned16(data,at));
        const int scaled=value*static_cast<int>(percent)/100;
        if(info.bits==8)data[at]=static_cast<std::uint8_t>(std::clamp(scaled,-128,127)+128);
        else put16(data,at,static_cast<std::uint16_t>(std::clamp(scaled,-32768,32767)));
    }
    required(root,"data").data=std::move(data);
}
PcmAudio decodePcmAudio(const Chunk& root){
    const auto info=inspectPcm(root);if(info.channels>2)throw std::runtime_error("Wave playback currently supports mono or stereo PCM");
    PcmAudio out;out.sampleRate=info.sampleRate;out.left.resize(info.frames);if(info.channels==2)out.right.resize(info.frames);const auto& data=required(root,"data").data;
    const auto value=[&](std::size_t at){return info.bits==8?(int(data[at])-128)/128.0f:readSigned16(data,at)/32768.0f;};
    for(std::size_t i=0;i<info.frames;++i){out.left[i]=value(i*info.blockAlign);if(info.channels==2)out.right[i]=value(i*info.blockAlign+info.bits/8);}return out;
}
namespace {
constexpr std::uint32_t streamingFlag=0x02,noPrerollFlag=0x08;
}
WaveStreaming waveStreaming(const Chunk& root){
    if(const auto* header=optional(root,"wavh")){
        const auto ahead=read64(header->data,0);
        if(ahead>INT64_MAX)throw std::runtime_error("Negative Wave read-ahead time");
        const auto flags=read32(header->data,8);
        return {static_cast<std::int64_t>(ahead),(flags&streamingFlag)!=0,(flags&noPrerollFlag)!=0};
    }
    const auto info=inspectPcm(root);
    WaveStreaming settings;
    settings.enabled=root.id=="RIFF"&&!root.find("guid")&&info.frames>std::uint64_t(info.sampleRate)*5;
    return settings;
}
void setWaveStreaming(Chunk& root,const WaveStreaming& settings){
    (void)inspectPcm(root);
    if(settings.readAhead<0)throw std::runtime_error("Negative Wave read-ahead time");
    auto* header=optional(root,"wavh");
    if(!header){
        root.children.push_back(leaf("wavh",Bytes(12)));
        header=&root.children.back();
    }
    const auto flags=read32(header->data,8)&~(streamingFlag|noPrerollFlag);
    put64(header->data,0,static_cast<std::uint64_t>(settings.readAhead));
    put32(header->data,8,flags|(settings.enabled?streamingFlag:0)|(settings.noPreroll?noPrerollFlag:0));
}
std::size_t nearestPcmZeroFrame(const Chunk& root,std::size_t frame){
    const PcmFrames pcm(root);
    const auto frames=pcm.info.frames;
    if(frame>frames)throw std::runtime_error("Snap position lies outside the Wave");
    if(!frames)return 0;
    const auto crosses=[&](std::size_t at){
        for(unsigned channel=0;channel<pcm.info.channels;++channel){
            const auto before=pcm.sample(at?at-1:0,channel);
            const auto after=pcm.sample(at<frames?at:frames-1,channel);
            if(before&&after&&(before<0)==(after<0))return false;
        }
        return true;
    };
    for(std::size_t distance=0;distance<=std::max(frame,frames-frame);++distance){
        if(distance<=frame&&crosses(frame-distance))return frame-distance;
        if(distance&&distance<=frames-frame&&crosses(frame+distance))return frame+distance;
    }
    return frame;
}
std::size_t snapWaveSelectionFrame(const Chunk& root,std::size_t frame){
    const PcmFrames pcm(root);
    const auto frames=pcm.info.frames;
    if(pcm.info.channels!=1||frame>=frames)return nearestPcmZeroFrame(root,frame);
    if(frame==0||frame==frames-1)return frame;
    const auto falls=[&](std::size_t at){return pcm.sample(at-1,0)>=0&&pcm.sample(at,0)<0;};
    // The original mono editor scans the adjacent sample pairs outside the clicked frame.
    const auto rightLimit=frames-frame-1;
    for(std::size_t distance=1;distance<=std::max(frame-1,rightLimit);++distance){
        if(distance<rightLimit&&falls(frame+distance+1))return frame+distance+1;
        if(distance<frame&&falls(frame-distance))return frame-distance;
    }
    return frame;
}
std::size_t bestPcmLoopEnd(const Chunk& root,std::size_t begin,std::size_t end){
    const PcmFrames pcm(root);
    const auto loop=waveParameters(root);
    if(!loop.loopLength||begin>=end||end>pcm.info.frames||end<=loop.loopStart)
        throw std::runtime_error("Select a range containing a possible end after the loop start");
    const auto pairAt=[&](std::size_t at,unsigned channel)->std::pair<int,int>{
        if(!at){
            const auto head=pcm.sample(0,channel);
            return {pcm.info.frames>1?2*head-pcm.sample(1,channel):head,head};
        }
        const auto tail=pcm.sample(at-1,channel);
        if(at<pcm.info.frames)return {tail,pcm.sample(at,channel)};
        return {tail,at>1?2*tail-pcm.sample(at-2,channel):tail};
    };
    std::array<std::pair<int,int>,32> target;
    for(unsigned channel=0;channel<pcm.info.channels;++channel)target[channel]=pairAt(loop.loopStart,channel);
    auto best=std::max(begin+1,std::size_t(loop.loopStart)+1);
    std::int64_t bestCost=INT64_MAX;
    for(auto at=best;at<=end;++at){
        std::int64_t cost=0;
        for(unsigned channel=0;channel<pcm.info.channels;++channel){
            const auto [tail,head]=pairAt(at,channel);
            const std::int64_t a=tail-target[channel].first,b=head-target[channel].second;
            cost+=a*a+b*b;
        }
        if(cost<bestCost){best=at;bestCost=cost;if(!cost)break;}
    }
    return best;
}
std::size_t bestWaveLoopEnd(const Chunk& root,std::size_t first,std::size_t last){
    const PcmFrames pcm(root);
    const auto loop=waveParameters(root);
    const auto frames=pcm.info.frames;
    if(!loop.loopLength||first>last||last>=frames)
        throw std::runtime_error("Select a range inside a Wave with a sample loop");

    constexpr std::size_t windowSize=128,halfWindow=windowSize/2;
    const auto start=std::size_t(loop.loopStart);
    // An interval before the loop has no candidates to compare.
    if(first<last&&last<=start)return start+std::min(windowSize+1,frames-start);
    if(first==last)last=frames-1;
    const auto source=start>halfWindow?start-halfWindow:0;
    if(pcm.info.channels!=1||frames-source<windowSize||frames-start<=windowSize+1)
        return bestPcmLoopEnd(root,first,last+1);

    std::array<int,windowSize> reference;
    for(std::size_t i=0;i<reference.size();++i)reference[i]=pcm.sample(source+i,0);
    const auto low=std::max(first,start+halfWindow+1);
    const auto high=std::min(last,frames-halfWindow-1);
    // The original retains its starting candidate when the search interval is empty.
    auto best=std::min(low+halfWindow,frames);
    auto bestCost=std::numeric_limits<int>::max();
    for(auto candidate=low;candidate<=high;++candidate){
        int cost=0;
        for(std::size_t i=0;i<reference.size()&&cost<=bestCost;++i)
            cost+=std::abs(reference[i]-pcm.sample(candidate-halfWindow+i,0));
        if(cost<=bestCost){best=candidate;bestCost=cost;}
    }
    return best;
}
namespace {
template<class MapPoint,class MapEnd>
void editPositions(Chunk& root,std::size_t frames,std::size_t editedFrames,MapPoint mapPoint,MapEnd mapEnd) {
    if(optional(root,"plst"))throw std::runtime_error("Changing the length of a playlist-order Wave is not supported");
    if(optional(root,"bext"))throw std::runtime_error("Changing Broadcast Wave time positions is not supported");
    const auto point=[&](std::uint64_t value){
        if(value>frames)throw std::runtime_error("Wave position exceeds source frames");
        return static_cast<std::uint32_t>(mapPoint(value));
    };
    const auto range=[&](std::uint64_t a,std::uint64_t b) {
        if(a>b||b>frames)throw std::runtime_error("Wave loop or labelled range exceeds source frames");
        return std::pair{point(a),a==b?point(b):static_cast<std::uint32_t>(mapEnd(b))};
    };
    if(auto* fact=optional(root,"fact")) {if(fact->data.size()<4)throw std::runtime_error("Truncated Wave fact");put32(fact->data,0,static_cast<std::uint32_t>(editedFrames));}
    std::map<std::uint32_t,std::uint32_t> cues;
    if(auto* cue=optional(root,"cue ")) {
        auto& b=cue->data;const auto count=read32(b,0);if(count>(b.size()-4)/24)throw std::runtime_error("Truncated Wave cues");
        for(std::size_t i=0;i<count;++i) {
            const auto p=4+i*24;const auto id=read32(b,p),offset=read32(b,p+20);
            if(!cues.emplace(id,offset).second)throw std::runtime_error("Duplicate Wave cue identity");
            if(std::string(b.begin()+p+8,b.begin()+p+12)!="data"||read32(b,p+12)||read32(b,p+16))throw std::runtime_error("Wave cue is not a contiguous PCM data position");
            put32(b,p+4,point(read32(b,p+4)));put32(b,p+20,point(offset));
        }
    }
    if(auto* labels=optional(root,"LIST","adtl"))for(auto& label:labels->children)if(label.id=="ltxt") {
        auto& b=label.data;if(b.size()<20)throw std::runtime_error("Truncated Wave labelled range");
        const auto cue=cues.find(read32(b,0));if(cue==cues.end())throw std::runtime_error("Wave labelled range has no cue");
        const auto r=range(cue->second,std::uint64_t(cue->second)+read32(b,4));put32(b,4,r.second-r.first);
    }
    if(auto* wsmp=optional(root,"wsmp")) {
        const auto& old=wsmp->data;const auto header=read32(old,0),count=read32(old,16);
        if(header<20||header>old.size()||count>(old.size()-header)/16)throw std::runtime_error("Invalid WSMP loop layout");
        Bytes b(old.begin(),old.begin()+header);std::size_t at=header;std::uint32_t kept=0;
        for(std::size_t i=0;i<count;++i) {
            const auto size=read32(old,at);if(size<16||size>old.size()-at)throw std::runtime_error("Truncated WSMP loop");
            const auto a=read32(old,at+8),length=read32(old,at+12);if(!length)throw std::runtime_error("Empty WSMP loop");
            const auto r=range(a,std::uint64_t(a)+length);
            if(r.second>r.first) {const auto p=b.size();b.insert(b.end(),old.begin()+at,old.begin()+at+size);put32(b,p+8,r.first);put32(b,p+12,r.second-r.first);++kept;}
            at+=size;
        }
        b.insert(b.end(),old.begin()+at,old.end());put32(b,16,kept);wsmp->data=std::move(b);
    }
    if(auto* smpl=optional(root,"smpl")) {
        const auto& old=smpl->data;if(old.size()<36)throw std::runtime_error("Truncated SMPL header");
        const auto count=read32(old,28);if(count>(old.size()-36)/24)throw std::runtime_error("Truncated SMPL loops");
        const auto tail=36+std::size_t(count)*24;if(read32(old,32)>old.size()-tail)throw std::runtime_error("Truncated SMPL sampler data");
        Bytes b(old.begin(),old.begin()+36);std::uint32_t kept=0;
        for(std::size_t i=0;i<count;++i) {
            const auto p=36+i*24;const auto r=range(read32(old,p+8),std::uint64_t(read32(old,p+12))+1);
            if(r.second>r.first) {const auto q=b.size();b.insert(b.end(),old.begin()+p,old.begin()+p+24);put32(b,q+8,r.first);put32(b,q+12,r.second-1);++kept;}
        }
        b.insert(b.end(),old.begin()+tail,old.end());put32(b,28,kept);smpl->data=std::move(b);
    }
}
void checkSelection(std::size_t begin,std::size_t end,std::size_t frames){
    if(begin>=end||end>frames)throw std::runtime_error("Select a nonempty PCM frame range inside the Wave");
}
}
void trimWavePositions(Chunk& root,std::size_t begin,std::size_t end,std::size_t frames) {
    checkSelection(begin,end,frames);
    if(frames>UINT32_MAX)throw std::runtime_error("Wave position exceeds 32-bit capacity");
    const auto retain=[&](std::uint64_t value){return std::clamp(value,std::uint64_t(begin),std::uint64_t(end))-begin;};
    editPositions(root,frames,end-begin,retain,retain);
}
void spliceWavePositions(Chunk& root,std::size_t begin,std::size_t end,std::size_t inserted,std::size_t frames){
    if(begin>end||end>frames||(inserted&&begin!=end))throw std::runtime_error("Invalid PCM splice");
    if(frames>UINT32_MAX||inserted>UINT32_MAX-frames)throw std::runtime_error("Wave position exceeds 32-bit capacity");
    if(inserted){
        // At the start of a range the old frames move right. Inserting at
        // its exclusive end leaves the old range unchanged.
        const auto moveStart=[&](std::uint64_t value){return value>=begin?value+inserted:value;};
        const auto moveEnd=[&](std::uint64_t value){return value>begin?value+inserted:value;};
        editPositions(root,frames,frames+inserted,moveStart,moveEnd);
    }else{
        // The amount removed to the left of each position is bounded by [begin, end).
        const auto erase=[&](std::uint64_t value){return value-(std::clamp(value,std::uint64_t(begin),std::uint64_t(end))-begin);};
        editPositions(root,frames,frames-(end-begin),erase,erase);
    }
}
void trimPcmWave(Chunk& root,std::size_t begin,std::size_t end) {
    const auto info=inspectPcm(root);checkDerivedPeaks(root);
    checkSelection(begin,end,info.frames);
    if(!begin&&end==info.frames)return;
    auto next=root;trimWavePositions(next,begin,end,info.frames);
    auto& bytes=required(next,"data").data;
    bytes=Bytes(bytes.begin()+begin*info.blockAlign,bytes.begin()+end*info.blockAlign);
    (void)inspectPcm(next);(void)next.encode();root=std::move(next);
}
bool matchingPcmFormats(const PcmInfo& a,const PcmInfo& b) noexcept {
    return a.sampleRate==b.sampleRate&&a.channels==b.channels&&a.bits==b.bits&&a.blockAlign==b.blockAlign;
}
Chunk copyPcmFrames(const Chunk& root,std::size_t begin,std::size_t end){
    const auto info=inspectPcm(root);
    checkSelection(begin,end,info.frames);
    const auto& data=required(root,"data").data;
    return container("RIFF","WAVE",{required(root,"fmt "),leaf("data",Bytes(data.begin()+begin*info.blockAlign,data.begin()+end*info.blockAlign))});
}
void erasePcmFrames(Chunk& root,std::size_t begin,std::size_t end){
    const auto info=inspectPcm(root);
    checkSelection(begin,end,info.frames);
    checkDerivedPeaks(root);
    auto next=root;
    spliceWavePositions(next,begin,end,0,info.frames);
    auto& data=required(next,"data").data;
    data.erase(data.begin()+begin*info.blockAlign,data.begin()+end*info.blockAlign);
    (void)next.encode();root=std::move(next);
}
namespace {
Chunk withInsertedPcm(const Chunk& root,const PcmInfo& info,std::size_t at,ByteView inserted){
    checkDerivedPeaks(root);
    const auto size=required(root,"data").data.size();
    if(size>maxRiffBytes||inserted.size()>maxRiffBytes-size)throw std::runtime_error("PCM insertion exceeds RIFF capacity");
    auto next=root;
    spliceWavePositions(next,at,at,inserted.size()/info.blockAlign,info.frames);
    auto& data=required(next,"data").data;
    data.insert(data.begin()+at*info.blockAlign,inserted.begin(),inserted.end());
    return next;
}
}
void insertPcmFrames(Chunk& root,std::size_t at,const Chunk& clipboard){
    const auto info=inspectPcm(root),clip=inspectPcm(clipboard);
    if(!matchingPcmFormats(info,clip))throw std::runtime_error("PCM paste requires matching sample rate, channels and bit depth");
    if(at>info.frames||!clip.frames)throw std::runtime_error("Invalid PCM insertion position or empty clipboard");
    auto next=withInsertedPcm(root,info,at,required(clipboard,"data").data);
    (void)next.encode();root=std::move(next);
}
void clonePcmWaveLoop(Chunk& root,std::size_t sourceFrames){
    const PcmFrames pcm(root);
    const auto loop=waveParameters(root);
    if(!sourceFrames||sourceFrames>loop.loopLength)throw std::runtime_error("Select a nonempty sample loop to clone");
    const auto end=std::size_t(loop.loopStart)+loop.loopLength;
    const auto bytes=pcm.data.subspan(std::size_t(loop.loopStart)*pcm.info.blockAlign,sourceFrames*pcm.info.blockAlign);
    auto next=withInsertedPcm(root,pcm.info,end,bytes);
    setPcmWaveLoop(next,loop.loopStart,end+sourceFrames);
    (void)next.encode();root=std::move(next);
}
}
