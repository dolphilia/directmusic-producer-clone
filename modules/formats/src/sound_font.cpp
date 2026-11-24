#include <producer/formats/sound_font.h>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <optional>
#include <set>
#include <stdexcept>

namespace producer::formats {
namespace {
constexpr std::size_t maxSoundFontBytes=256*1024*1024;
enum Generator {
    startOffset=0,endOffset=1,loopStartOffset=2,loopEndOffset=3,
    startCoarse=4,cutoff=8,resonance=9,endCoarse=12,pan=17,
    volDelay=33,volAttack=34,volHold=35,volDecay=36,volSustain=37,volRelease=38,
    keyToVolHold=39,keyToVolDecay=40,instrument=41,keyRange=43,velocityRange=44,
    loopStartCoarse=45,keyNumber=46,velocity=47,attenuation=48,loopEndCoarse=50,
    coarseTune=51,fineTune=52,sampleId=53,sampleMode=54,scaleTuning=56,exclusiveClass=57,rootKey=58
};
using Generators=std::array<std::optional<int>,59>;

const Chunk& required(const Chunk& parent,const char* id,const char* type=""){
    if(const auto* child=parent.find(id,type))return *child;
    throw std::runtime_error(std::string("Missing SoundFont chunk: ")+id+" "+type);
}
std::string name(ByteView bytes){
    const auto end=std::find(bytes.begin(),bytes.end(),0);
    return std::string(bytes.begin(),end);
}
struct Table {
    ByteView bytes;
    std::size_t width;
    Table(const Chunk& chunk,std::size_t recordWidth):bytes(chunk.data),width(recordWidth){
        if(bytes.empty()||bytes.size()%width)
            throw std::runtime_error("Malformed SoundFont table: "+chunk.id);
    }
    std::size_t records() const noexcept {return bytes.size()/width-1;} // Excludes terminal.
    ByteView operator[](std::size_t index) const {
        if(index>records())throw std::runtime_error("SoundFont index outside table");
        return bytes.subspan(index*width,width);
    }
};
struct Zones {
    Generators global{};
    std::vector<Generators> local;
};
Zones zones(std::size_t first,std::size_t end,const Table& bags,const Table& gens,Generator link){
    if(first>end||end>bags.records())throw std::runtime_error("Invalid SoundFont zone range");
    Zones result;
    for(auto b=first;b<end;++b){
        const auto begin=read16(bags[b],0);
        const auto limit=read16(bags[b+1],0);
        if(begin>limit||limit>gens.records())throw std::runtime_error("Invalid SoundFont generator range");
        Generators values{};
        for(auto g=begin;g<limit;++g){
            const auto data=gens[g];
            const auto op=read16(data,0);
            if(op>=values.size())continue;
            values[op]=(op==keyRange||op==velocityRange||op==instrument||op==sampleId)
                ?int(read16(data,2)):int(readSigned16(data,2));
        }
        if(values[link])result.local.push_back(values);
        else if(b==first)result.global=values;
        else throw std::runtime_error("SoundFont zone has no instrument or sample");
    }
    return result;
}
Generators merge(const Generators& global,Generators local){
    for(std::size_t i=0;i<local.size();++i)
        if(!local[i])local[i]=global[i];
    return local;
}
double seconds(int timecents){
    return timecents<=-12000?0:std::exp2(std::min(timecents,8000)/1200.0);
}
std::optional<SoundFontRegion> region(const Generators& preset,const Generators& inst,ByteView header,std::size_t frames){
    const auto amount=[&](Generator g,int fallback=0){return inst[g].value_or(fallback)+preset[g].value_or(0);};
    const auto range=[&](Generator g){
        const unsigned a=inst[g].value_or(0x7f00),b=preset[g].value_or(0x7f00);
        return std::pair(std::max(a&255u,b&255u),std::min({a>>8,b>>8,127u}));
    };
    auto [kl,kh]=range(keyRange);
    auto [vl,vh]=range(velocityRange);
    const auto type=read16(header,44);
    if(kl>kh||vl>vh||(type&0x8000u))return {}; // ROM samples are unavailable.
    if(type!=1&&type!=2&&type!=4&&type!=8)
        throw std::runtime_error("Unsupported SoundFont PCM sample type");
    const auto address=[&](unsigned offset,Generator fine,Generator coarse){
        return std::int64_t(read32(header,offset))+inst[fine].value_or(0)+32768LL*inst[coarse].value_or(0);
    };
    const auto start=address(20,startOffset,startCoarse),end=address(24,endOffset,endCoarse);
    if(start<0||end<=start||std::uint64_t(end)>frames)
        throw std::runtime_error("SoundFont sample lies outside the PCM data");
    SoundFontRegion r;
    r.start=static_cast<std::uint32_t>(start);
    r.length=static_cast<std::uint32_t>(end-start);
    r.rate=read32(header,36);
    if(r.rate<400||r.rate>384000)throw std::runtime_error("Invalid SoundFont sample rate");
    r.keyLow=kl;r.keyHigh=kh;r.velocityLow=vl;r.velocityHigh=vh;
    r.rootKey=inst[rootKey].value_or(header[40]<=127?header[40]:60);
    if(r.rootKey<0||r.rootKey>127)r.rootKey=60;
    r.tune=100*std::clamp(amount(coarseTune),-120,120)+std::clamp(amount(fineTune),-99,99)
        +std::bit_cast<std::int8_t>(header[41]);
    r.scaleTuning=std::clamp(amount(scaleTuning,100),0,1200);
    r.fixedKey=std::clamp(inst[keyNumber].value_or(-1),-1,127);
    r.fixedVelocity=std::clamp(inst[velocity].value_or(-1),-1,127);
    r.exclusiveClass=static_cast<unsigned>(std::clamp(inst[exclusiveClass].value_or(0),0,127));
    r.gain=std::pow(10.0,-std::clamp(amount(attenuation),0,1440)/200.0);
    r.pan=std::clamp(amount(pan)/500.0,-1.0,1.0);
    if(type==2&&r.pan==0)r.pan=1;
    if(type==4&&r.pan==0)r.pan=-1;
    r.delay=amount(volDelay,-12000);
    r.hold=amount(volHold,-12000);
    r.decay=amount(volDecay,-12000);
    r.keyToHold=std::clamp(amount(keyToVolHold),-1200,1200);
    r.keyToDecay=std::clamp(amount(keyToVolDecay),-1200,1200);
    r.filterCutoff=std::clamp(amount(cutoff,13500),1500,13500);
    r.filterQ=std::clamp(amount(resonance),0,960);
    r.envelope={seconds(amount(volAttack,-12000)),0,
        std::pow(10.0,-std::clamp(amount(volSustain),0,1440)/200.0),seconds(amount(volRelease,-12000))};
    const int mode=inst[sampleMode].value_or(0)&3;
    if(mode==1||mode==3){
        const auto from=address(28,loopStartOffset,loopStartCoarse),to=address(32,loopEndOffset,loopEndCoarse);
        if(from>=start&&from<to&&to<=end){
            r.loopStart=static_cast<std::uint32_t>(from-start);
            r.loopLength=static_cast<std::uint32_t>(to-from);
            r.releaseLoop=mode==3;
        }
    }
    return r;
}
}

SoundFontFile decodeSoundFont(ByteView bytes){
    const auto root=Chunk::parse(bytes,maxSoundFontBytes);
    if(root.id!="RIFF"||root.type!="sfbk")throw std::runtime_error("The file is not a SoundFont 2 bank");
    const auto& info=required(root,"LIST","INFO");
    const auto& version=required(info,"ifil").data;
    if(version.size()!=4||read16(version,0)!=2)throw std::runtime_error("Unsupported SoundFont version");
    const auto& sdta=required(root,"LIST","sdta");
    const auto& pcm=required(sdta,"smpl").data;
    if(pcm.empty()||pcm.size()%2)throw std::runtime_error("Invalid SoundFont PCM data");
    const auto* low=sdta.find("sm24");
    if(low&&low->data.size()!=pcm.size()/2)throw std::runtime_error("Invalid SoundFont 24-bit PCM data");
    const auto& pdta=required(root,"LIST","pdta");
    const Table phdr(required(pdta,"phdr"),38),pbag(required(pdta,"pbag"),4),pgen(required(pdta,"pgen"),4);
    const Table inst(required(pdta,"inst"),22),ibag(required(pdta,"ibag"),4),igen(required(pdta,"igen"),4);
    const Table shdr(required(pdta,"shdr"),46);
    SoundFontFile result;
    result.name=name(required(info,"INAM").data);
    std::vector<Zones> instruments;
    for(std::size_t i=0;i<inst.records();++i)
        instruments.push_back(zones(read16(inst[i],20),read16(inst[i+1],20),ibag,igen,sampleId));
    std::set<std::pair<unsigned,unsigned>> used;
    std::size_t regionCount=0;
    for(std::size_t i=0;i<phdr.records();++i){
        const auto header=phdr[i];
        SoundFontPreset preset{read16(header,22),read16(header,20),{}};
        if(preset.bank>128||preset.program>127||!used.emplace(preset.bank,preset.program).second)
            throw std::runtime_error("Invalid or duplicate SoundFont preset number");
        const auto patches=zones(read16(header,24),read16(phdr[i+1],24),pbag,pgen,instrument);
        for(const auto& patch:patches.local){
            const auto& instrumentZones=instruments.at(static_cast<std::size_t>(*patch[instrument]));
            const auto p=merge(patches.global,patch);
            for(const auto& zone:instrumentZones.local){
                if(++regionCount>250000)throw std::runtime_error("SoundFont region capacity exceeded");
                const auto id=static_cast<std::size_t>(*zone[sampleId]);
                if(id>=shdr.records())throw std::runtime_error("Invalid SoundFont sample reference");
                if(auto r=region(p,merge(instrumentZones.global,zone),shdr[id],pcm.size()/2))
                    preset.regions.push_back(*r);
            }
        }
        if(!preset.regions.empty())result.presets.push_back(std::move(preset));
    }
    if(result.presets.empty())throw std::runtime_error("SoundFont has no playable presets");
    result.pcm.resize(pcm.size()/2);
    for(std::size_t i=0;i<result.pcm.size();++i){
        const auto high=readSigned16(pcm,i*2);
        result.pcm[i]=low?(float(high)*256+low->data[i])/8388608.0f:float(high)/32768.0f;
    }
    return result;
}

SoundFontFile readSoundFont(const std::filesystem::path& path){return decodeSoundFont(readFile(path,maxSoundFontBytes));}
}
