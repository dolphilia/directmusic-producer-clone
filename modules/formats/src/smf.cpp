#include <producer/formats/smf.h>
#include <algorithm>
#include <limits>
#include <stdexcept>

namespace producer::formats::smf {
namespace {
constexpr std::size_t maxEvents=2000000,maxTracks=1024;
[[noreturn]] void fail(const char* reason){throw std::runtime_error(std::string("MIDI file: ")+reason);}
struct Reader {
    ByteView bytes;std::size_t at=0;
    std::size_t left() const{return bytes.size()-at;}
    std::uint8_t byte(){if(!left())fail("truncated event or chunk");return bytes[at++];}
    std::uint32_t be(unsigned n){std::uint32_t value=0;while(n--)value=(value<<8)|byte();return value;}
    ByteView take(std::size_t n){if(n>left())fail("length exceeds chunk boundary");auto value=bytes.subspan(at,n);at+=n;return value;}
    std::string id(){const auto value=take(4);return {value.begin(),value.end()};}
    std::uint32_t vlq(){std::uint32_t value=0;for(unsigned i=0;i<4;++i){const auto b=byte();value=(value<<7)|(b&127);if(!(b&128))return value;}fail("delta or length VLQ exceeds four bytes");}
};
void be(Bytes& b,std::uint32_t value,unsigned n){while(n--)b.push_back(static_cast<std::uint8_t>(value>>(n*8)));}
void vlq(Bytes& b,std::uint64_t value){if(value>0x0fffffff)fail("event gap or payload exceeds four-byte VLQ");std::uint8_t bytes[4];unsigned count=0;bytes[count++]=static_cast<std::uint8_t>(value&127);while((value>>=7))bytes[count++]=static_cast<std::uint8_t>((value&127)|128);while(count)b.push_back(bytes[--count]);}
void append(Bytes& b,ByteView value){if(b.size()>maxRiffBytes||value.size()>maxRiffBytes-b.size())fail("file exceeds 64 MiB capacity");b.insert(b.end(),value.begin(),value.end());}
void chunk(Bytes& b,const std::string& id,ByteView data){if(id.size()!=4||data.size()>UINT32_MAX)fail("invalid chunk");if(b.size()>maxRiffBytes-8)fail("file exceeds 64 MiB capacity");b.insert(b.end(),id.begin(),id.end());be(b,static_cast<std::uint32_t>(data.size()),4);append(b,data);}
void validateHeader(const File& f){
    if(f.format>2||f.tracks.empty()||f.tracks.size()>maxTracks||(f.format==0&&f.tracks.size()!=1))fail("invalid format or track count");
    if(f.division&0x8000){const auto fps=256-(f.division>>8);if((fps!=24&&fps!=25&&fps!=29&&fps!=30)||!(f.division&255))fail("invalid SMPTE division");}
    else if(!f.division)fail("zero PPQ division");
}
void validateEvent(const Event& e){
    if(e.time<0)fail("negative event time");
    if(e.status>=0x80&&e.status<=0xef){const auto length=(e.status>>4)==0xc||(e.status>>4)==0xd?1u:2u;if(e.data.size()!=length)fail("invalid channel message length");for(auto b:e.data)if(b>127)fail("channel data must be seven-bit");}
    else if(e.status==0xff){if(e.meta==0x2f)fail("use Track::end for End of Track");}
    else if(e.status!=0xf0&&e.status!=0xf7)fail("system status is not valid in SMF");
}
}
std::int64_t rescale(std::int64_t tick,unsigned from,unsigned to){
    if(tick<0||!from||!to||from>32767||to>32767)fail("invalid tick conversion");
    const auto whole=tick/from,remainder=tick%from;
    if(whole>INT64_MAX/to)fail("tick conversion overflow");
    const auto fraction=(remainder*to+from/2)/from;
    if(whole*to>INT64_MAX-fraction)fail("tick conversion overflow");return whole*to+fraction;
}
File decode(ByteView bytes){
    if(bytes.size()>maxRiffBytes)fail("file exceeds 64 MiB capacity");Reader file{bytes};if(file.id()!="MThd")fail("missing MThd");
    const auto size=file.be(4);if(size<6)fail("short MThd");Reader header{file.take(size)};File result;result.format=static_cast<std::uint16_t>(header.be(2));const auto count=header.be(2);result.division=static_cast<std::uint16_t>(header.be(2));
    const auto extension=header.take(header.left());result.headerExtension.assign(extension.begin(),extension.end());result.tracks.resize(count);validateHeader(result);result.tracks.clear();
    std::size_t events=0,chunks=0;
    while(file.left()){
        if(++chunks>100000)fail("chunk capacity exceeded");const auto id=file.id();const auto length=file.be(4);const auto data=file.take(length);
        if(id=="MThd")fail("duplicate MThd");
        if(id!="MTrk"){result.extraChunks.push_back({id,Bytes(data.begin(),data.end()),result.tracks.size()});continue;}
        if(result.tracks.size()>=count)fail("undeclared MTrk");Reader track{data};Track value;unsigned running=0;std::int64_t tick=0;bool ended=false;
        while(track.left()){
            const auto delta=track.vlq();if(tick>INT64_MAX-delta)fail("event clock overflow");tick+=delta;
            auto status=track.byte();Bytes payload;
            if(status<0x80){if(!running)fail("running status without channel status");payload.push_back(status);status=static_cast<std::uint8_t>(running);}
            Event event;event.time=tick;event.status=status;
            if(status<0xf0){if(status<0x80)fail("invalid status");running=status;const unsigned countBytes=(status>>4)==0xc||(status>>4)==0xd?1:2;while(payload.size()<countBytes)payload.push_back(track.byte());event.data=std::move(payload);}
            else {running=0;if(status==0xff)event.meta=track.byte();else if(status!=0xf0&&status!=0xf7)fail("unexpected system status");
                const auto n=track.vlq();const auto raw=track.take(n);event.data.assign(raw.begin(),raw.end());
                if(status==0xff&&event.meta==0x2f){if(n||track.left())fail("invalid End of Track or trailing track bytes");value.end=tick;ended=true;break;}
            }
            validateEvent(event);if(++events>maxEvents)fail("event capacity exceeded");value.events.push_back(std::move(event));
        }
        if(!ended)fail("End of Track missing");result.tracks.push_back(std::move(value));
    }
    if(result.tracks.size()!=count)fail("declared track missing");return result;
}
Bytes encode(const File& f){
    validateHeader(f);Bytes result,header;be(header,f.format,2);be(header,static_cast<std::uint32_t>(f.tracks.size()),2);be(header,f.division,2);append(header,f.headerExtension);chunk(result,"MThd",header);std::size_t events=0;
    for(const auto& extra:f.extraChunks)if(extra.beforeTrack>f.tracks.size()||extra.id=="MTrk"||extra.id=="MThd")fail("invalid extra chunk placement");
    for(std::size_t index=0;index<=f.tracks.size();++index){
        for(const auto& extra:f.extraChunks)if(extra.beforeTrack==index)chunk(result,extra.id,extra.data);if(index==f.tracks.size())break;
        Bytes track;std::int64_t at=0;
        for(const auto& event:f.tracks[index].events){validateEvent(event);if(event.time<at)fail("events are not sorted");if(++events>maxEvents)fail("event capacity exceeded");vlq(track,static_cast<std::uint64_t>(event.time-at));at=event.time;track.push_back(event.status);
            if(event.status==0xff){track.push_back(event.meta);vlq(track,event.data.size());}else if(event.status==0xf0||event.status==0xf7)vlq(track,event.data.size());append(track,event.data);
        }
        if(f.tracks[index].end<at)fail("End of Track precedes events");vlq(track,static_cast<std::uint64_t>(f.tracks[index].end-at));track.insert(track.end(),{0xff,0x2f,0});chunk(result,"MTrk",track);
    }
    return result;
}
}
