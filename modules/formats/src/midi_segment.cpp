#include <producer/formats/midi_segment.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <deque>
#include <map>
#include <optional>
#include <set>
#include <tuple>
#include <stdexcept>

namespace producer::formats {
namespace {
namespace dm=directmusic;
using music::Tick;
[[noreturn]] void fail(const char* why){throw std::runtime_error(std::string("MIDI conversion: ")+why);}
void notice(std::vector<std::string>& list,const std::string& value){if(std::find(list.begin(),list.end(),value)==list.end())list.push_back(value);}
Chunk& required(Chunk& c,const char* id,const char* type=""){auto* p=c.find(id,type);if(!p)fail("required native chunk missing");return *p;}
const Chunk& required(const Chunk& c,const char* id,const char* type=""){const auto* p=c.find(id,type);if(!p)fail("required native chunk missing");return *p;}
Bytes joined(const std::vector<Chunk>& chunks){Bytes value;for(const auto& c:chunks){const auto bytes=c.encode();if(bytes.size()>maxRiffBytes-value.size())fail("native data capacity exceeded");value.insert(value.end(),bytes.begin(),bytes.end());}return value;}
struct NativeRecord {Tick time;std::size_t order;Bytes bytes;};
constexpr std::size_t sequenceRecordSize=28,curveRecordSize=32;
constexpr std::size_t eventOrderOffset=20,curveOrderOffset=curveRecordSize,orderFieldSize=8;
constexpr std::uint32_t patchOrderTag=0x314f506d; // mPO1
bool isBankSelect(unsigned status,unsigned controller){return status==0xb0&&(controller==0||controller==32);}
void writePatchOrder(Bytes& bytes,std::size_t offset,std::uint32_t order){
    put32(bytes,offset,patchOrderTag);
    put32(bytes,offset+4,order);
}
std::optional<std::uint32_t> readPatchOrder(ByteView record,std::size_t offset){
    if(record.size()<offset+orderFieldSize||read32(record,offset)!=patchOrderTag)return {};
    return read32(record,offset+4);
}
Bytes record(Tick time,std::uint32_t channel,unsigned status,unsigned a,unsigned b,Tick duration=0,unsigned release=0){
    if(time<0||time>INT32_MAX||duration<0||duration>INT32_MAX)fail("time exceeds native Segment capacity");Bytes bytes(sequenceRecordSize);put32(bytes,0,static_cast<std::uint32_t>(time));put32(bytes,4,static_cast<std::uint32_t>(duration));put32(bytes,8,channel);bytes[14]=static_cast<std::uint8_t>(status);bytes[15]=static_cast<std::uint8_t>(a);bytes[16]=static_cast<std::uint8_t>(b);
    if(status==0x90&&b){bytes[20]='m';bytes[21]='N';bytes[22]='1';bytes[23]=' ';bytes[24]=static_cast<std::uint8_t>(release);}return bytes;
}
Bytes curveRecord(const music::Curve& c,std::size_t stride){Bytes b(stride);put32(b,0,static_cast<std::uint32_t>(c.time));put32(b,12,c.channel);const auto bias=c.controller.type==3?8192:0;put16(b,18,static_cast<std::uint16_t>(c.start+bias));put16(b,20,static_cast<std::uint16_t>(c.end+bias));put16(b,22,static_cast<std::uint16_t>(c.reset+bias));b[24]=c.controller.type;b[25]=1;b[26]=c.controller.data;return b;}
smf::Event channelEvent(Tick time,unsigned status,std::uint32_t channel,unsigned a,unsigned b=0){if(time<0)fail("negative pickup time must be shifted before MIDI export");if(channel>4095)fail("PChannel exceeds the SMF port/channel range");smf::Event e{time,static_cast<std::uint8_t>(status|(channel%16)),0,{static_cast<std::uint8_t>(a)}};if(status!=0xc0&&status!=0xd0)e.data.push_back(static_cast<std::uint8_t>(b));return e;}
constexpr int programPriority=2;
int priority(const smf::Event& e){if(e.status==0xff)return 0;const auto type=e.status>>4;if(type==0xb&&isBankSelect(0xb0,e.data[0]))return 1;if(type==0xc)return programPriority;if(type==8||(type==9&&!e.data[1]))return 4;return type==9?5:3;}
void sortEvents(smf::Track& track){std::stable_sort(track.events.begin(),track.events.end(),[](const auto& a,const auto& b){return a.time!=b.time?a.time<b.time:priority(a)<priority(b);});if(!track.events.empty())track.end=std::max(track.end,track.events.back().time);}
// A staged channel event retains its port until the final track is ordered.
struct Routed {smf::Event event;std::uint32_t channel;std::optional<std::uint32_t> patchOrder={};};
smf::Track routedTrack(smf::Track extras,std::vector<Routed> events){
    struct Item {smf::Event event;int port;std::optional<std::uint32_t> patchOrder;};
    std::vector<Item> all;all.reserve(extras.events.size()+events.size());
    for(auto& e:extras.events)all.push_back({std::move(e),-1,{}});
    for(auto& e:events)all.push_back({std::move(e.event),static_cast<int>(e.channel/16),e.patchOrder});
    // Imported Bank Selects and Program Changes share one ordering even though
    // the Segment stores them in separate controller and sequence records.
    const auto key=[](const Item& item){
        return std::pair{item.patchOrder?programPriority:priority(item.event),
            item.patchOrder.value_or(UINT32_MAX)};
    };
    std::stable_sort(all.begin(),all.end(),[&](const auto& a,const auto& b){
        return a.event.time!=b.event.time?a.event.time<b.event.time:key(a)<key(b);
    });
    smf::Track result;result.end=extras.end;unsigned port=0;
    for(auto& item:all){if(item.port>=0&&port!=static_cast<unsigned>(item.port)){port=static_cast<unsigned>(item.port);result.events.push_back({item.event.time,0xff,0x21,{static_cast<std::uint8_t>(port)}});}
        if(item.event.status==0xff&&item.event.meta==0x21&&item.event.data.size()==1)port=item.event.data[0];result.events.push_back(std::move(item.event));}
    if(!result.events.empty())result.end=std::max(result.end,result.events.back().time);return result;
}
}
MidiImport importMidi(ByteView bytes,const std::string& name){
    const auto input=smf::decode(bytes);if(input.format==2)fail("format 2 contains independent patterns; import each pattern separately");if(input.division&0x8000)fail("SMPTE timing is not yet mapped to the musical timeline");
    MidiImport result;result.sourceTracks=static_cast<unsigned>(input.tracks.size());
    if(!input.headerExtension.empty()||!input.extraChunks.empty())notice(result.notices,"MIDI header extensions and unknown file chunks are retained with the Segment.");
    struct Input {smf::Event event;std::size_t track,order;std::uint32_t channel;Tick rawTime;};std::vector<Input> events;
    struct ImportedCurve {music::Curve curve;std::optional<std::uint32_t> patchOrder;};
    std::vector<smf::Track> retained(input.tracks.size());std::vector<std::vector<NativeRecord>> records(input.tracks.size());
    std::vector<std::vector<ImportedCurve>> curves(input.tracks.size());
    std::vector<bool> hasChannel(input.tracks.size());Tick length=1;unsigned rounded=0;
    const auto clocks=[&](Tick tick){const auto value=smf::rescale(tick,input.division,768);if(value>INT32_MAX)fail("file exceeds the native 32-bit Segment timeline");if((tick%input.division)*768%input.division)++rounded;return value;};
    for(std::size_t t=0;t<input.tracks.size();++t){unsigned port=0;retained[t].end=clocks(input.tracks[t].end);length=std::max(length,retained[t].end);
        for(std::size_t i=0;i<input.tracks[t].events.size();++i){auto e=input.tracks[t].events[i];e.time=clocks(e.time);if(e.time==INT32_MAX)fail("no room after the last event");length=std::max(length,e.time+1);
            if(e.status==0xff&&e.meta==0x21){if(e.data.size()!=1)fail("invalid MIDI Port meta event");port=e.data[0];}
            if(e.status<0xf0)hasChannel[t]=true;events.push_back({std::move(e),t,i,static_cast<std::uint32_t>(port*16+(input.tracks[t].events[i].status&15)),input.tracks[t].events[i].time});
        }
    }
    if(rounded)notice(result.notices,"MIDI timing was rounded to the Segment's 768 clocks per quarter.");
    std::stable_sort(events.begin(),events.end(),[](const auto& a,const auto& b){return std::tie(a.rawTime,a.track,a.order)<std::tie(b.rawTime,b.track,b.order);});
    std::map<Tick,double> tempos{{0,120}};struct Meter {music::Meter value;std::uint8_t clicks=24,notated=8;};std::map<Tick,Meter> meters{{0,{music::Meter{}}}};
    struct Start {Tick time;unsigned velocity;std::size_t track,order;};using Key=std::pair<std::uint32_t,unsigned>;std::map<Key,std::deque<Start>> pending;
    std::set<std::uint32_t> channels;
    const auto finish=[&](const Key& key,Start start,Tick end,unsigned release){if(end<=start.time){if(start.time==INT32_MAX)fail("no room for a note at the last native tick");end=start.time+1;notice(result.notices,"Notes shorter than one Segment clock were extended to one clock.");}if(end-start.time>INT32_MAX)fail("note duration exceeds native capacity");records[start.track].push_back({start.time,start.order,record(start.time,key.first,0x90,key.second,start.velocity,end-start.time,release)});length=std::max(length,end);++result.notes;};
    for(const auto& in:events){const auto& e=in.event;
        if(e.status>=0xf0){
            if(e.status==0xff&&e.meta==0x51){if(e.data.size()!=3)fail("invalid Tempo meta length");const auto us=(std::uint32_t(e.data[0])<<16)|(std::uint32_t(e.data[1])<<8)|e.data[2];if(!us||60000000.0/us>10000)fail("Tempo is outside the supported range");tempos[e.time]=60000000.0/us;}
            else if(e.status==0xff&&e.meta==0x58){if(e.data.size()!=4||!e.data[0]||e.data[1]>7)fail("Time Signature is outside the supported range");meters[e.time]={{e.time,e.data[0],static_cast<std::uint8_t>(1u<<e.data[1]),4},e.data[2],e.data[3]};}
            else {retained[in.track].events.push_back(e);++result.retainedEvents;}
            continue;
        }
        channels.insert(in.channel);const auto type=e.status>>4;const auto a=e.data[0],b=e.data.size()>1?e.data[1]:std::uint8_t(0);const Key key{in.channel,a};
        if(type==9&&b){pending[key].push_back({e.time,b,in.track,in.order});continue;}
        if(type==8||type==9){auto& starts=pending[key];if(!starts.empty()){const auto start=starts.front();starts.pop_front();finish(key,start,e.time,type==8?b:0);}else records[in.track].push_back({e.time,in.order,record(e.time,in.channel,0x80,a,b)});continue;}
        if(type==0xa){records[in.track].push_back({e.time,in.order,record(e.time,in.channel,0xa0,a,b)});++result.controllers;notice(result.notices,"Key-specific pressure is retained as a MIDI event; the internal synth does not apply pressure yet.");continue;}
        if(type==0xc){
            auto bytes=record(e.time,in.channel,0xc0,a,0);
            writePatchOrder(bytes,eventOrderOffset,static_cast<std::uint32_t>(in.order));
            records[in.track].push_back({e.time,in.order,std::move(bytes)});
            notice(result.notices,"Program changes select SoundFont or assigned DLS patches and are retained for MIDI output and export.");
            continue;
        }
        music::Curve curve;curve.time=e.time;curve.duration=0;curve.shape=1;curve.channel=in.channel;
        if(type==0xb){curve.controller={4,a,0};curve.start=b;}
        else if(type==0xe){curve.controller={3,0,0};curve.start=static_cast<std::int16_t>(a+(b<<7)-8192);}
        else if(type==0xd){curve.controller={5,0,0};curve.start=a;}
        else fail("unsupported channel status");
        curve.end=curve.reset=curve.start;
        const auto patchOrder=isBankSelect(e.status&0xf0,a)?std::optional(static_cast<std::uint32_t>(in.order)):std::nullopt;
        curves[in.track].push_back({curve,patchOrder});
        ++result.controllers;
        if(type!=0xe&&(type!=0xb||(a!=0&&a!=7&&a!=10&&a!=11&&a!=32&&a!=64&&a!=120&&a!=121&&a!=123)))notice(result.notices,"The internal synth handles bank select, volume, pan, expression, sustain, pitch bend and reset controls. Other controls are retained for MIDI export.");
        if(type==0xb&&(a==120||a==123))for(auto& [k,q]:pending)if(k.first==in.channel)while(!q.empty()){const auto start=q.front();q.pop_front();finish(k,start,e.time,0);}
    }
    for(auto& [key,starts]:pending)while(!starts.empty()){const auto start=starts.front();starts.pop_front();finish(key,start,std::max(retained[start.track].end,start.time+1),0);notice(result.notices,"Unterminated notes were closed at their source track end.");}
    if(length>INT32_MAX)fail("Segment length capacity exceeded");
    result.segment=dm::newSegment(name);auto& tracks=required(result.segment,"LIST","trkl").children;tracks.resize(2); // replace factory Sequence and Band, never overwrite imported patches
    Bytes tempoData(4);put32(tempoData,0,16);for(const auto& [at,bpm]:tempos){Bytes r(16);put32(r,0,static_cast<std::uint32_t>(at));putDouble(r,8,bpm);tempoData.insert(tempoData.end(),r.begin(),r.end());}required(tracks[0],"tetr").data=std::move(tempoData);
    Bytes meterData(4);put32(meterData,0,12);for(const auto& [at,m]:meters){Bytes r(12);put32(r,0,static_cast<std::uint32_t>(at));r[4]=m.value.beats;r[5]=m.value.denominator;put16(r,6,m.value.grids);r[8]='m';r[9]='S';r[10]=m.clicks;r[11]=m.notated;meterData.insert(meterData.end(),r.begin(),r.end());}required(required(tracks[1],"LIST","TIMS"),"tims").data=std::move(meterData);
    std::vector<std::size_t> order;for(bool sounding:{true,false})for(std::size_t i=0;i<input.tracks.size();++i)if(hasChannel[i]==sounding&&(hasChannel[i]||!retained[i].events.empty()))order.push_back(i);
    if(order.empty())order.push_back(0);
    for(const auto source:order){const auto target=dm::addTrack(result.segment,dm::TrackType::sequence);auto& track=required(result.segment,"LIST","trkl").children[target];
        auto& list=records[source];std::stable_sort(list.begin(),list.end(),[](const auto& a,const auto& b){return std::tie(a.time,a.order)<std::tie(b.time,b.order);});
        Bytes notes(4);put32(notes,0,sequenceRecordSize);
        for(const auto& r:list)notes.insert(notes.end(),r.bytes.begin(),r.bytes.end());
        const auto curveStride=curveRecordSize+(std::ranges::any_of(curves[source],[](const auto& c){return c.patchOrder.has_value();})?orderFieldSize:0);
        Bytes controls(4);put32(controls,0,static_cast<std::uint32_t>(curveStride));
        for(const auto& c:curves[source]){
            auto bytes=curveRecord(c.curve,curveStride);
            if(c.patchOrder)writePatchOrder(bytes,curveOrderOffset,*c.patchOrder);
            controls.insert(controls.end(),bytes.begin(),bytes.end());
        }
        required(track,"seqt").data=joined({leaf("evtl",std::move(notes)),leaf("curl",std::move(controls))});
        smf::File extra;extra.format=0;extra.division=768;extra.tracks={retained[source]};track.children.push_back(leaf("smfx",smf::encode(extra)));
    }
    if(!input.headerExtension.empty()||!input.extraChunks.empty()){auto copy=input;for(auto& t:copy.tracks){t.events.clear();t.end=0;}result.segment.children.push_back(leaf("smfh",smf::encode(copy)));}
    dm::setSegmentSettings(result.segment,{length,0,0,0,0});(void)dm::inspectSegment(result.segment);
    if(result.retainedEvents)notice(result.notices,"Text, lyrics, markers and SysEx are retained for MIDI export; their timeline and playback support is not complete.");
    if(channels.size()>128)notice(result.notices,"This file uses more than 128 PChannels; internal synth playback exceeds its current capacity.");
    return result;
}
MidiExport exportMidi(const Chunk& root){
    const auto view=dm::inspectSegment(root);MidiExport result;smf::File output;output.division=768;output.format=1;
    if(const auto* header=root.find("smfh")){const auto source=smf::decode(header->data);output.headerExtension=source.headerExtension;output.extraChunks=source.extraChunks;for(auto& extra:output.extraChunks)extra.beforeTrack=0;}
    smf::Track conductor;conductor.end=view.length;
    const music::TempoMap tempoMap(view.tempos);const music::MeterMap meterMap(view.meters);
    for(const auto& t:tempoMap.events()){const auto us=std::llround(60000000.0/t.bpm);if(us<1||us>0xffffff)fail("Tempo cannot be represented by SMF microseconds per quarter");conductor.events.push_back({t.time,0xff,0x51,{static_cast<std::uint8_t>(us>>16),static_cast<std::uint8_t>(us>>8),static_cast<std::uint8_t>(us)}});}
    const auto& nativeTracks=required(root,"LIST","trkl").children;
    const dm::TrackInfo* primaryMeter=nullptr;for(const auto& t:view.tracks)if(t.classId==0xd2ac2888&&(!primaryMeter||t.position<primaryMeter->position))primaryMeter=&t;
    for(const auto& meter:meterMap.events()){unsigned exponent=0;while((1u<<exponent)<meter.denominator)++exponent;std::uint8_t clocks=24,notated=8;
        if(primaryMeter){const auto& data=required(required(nativeTracks[primaryMeter->index],"LIST","TIMS"),"tims").data;const auto stride=read32(data,0);for(std::size_t at=4;at<data.size();at+=stride)if(readSigned32(data,at)==meter.time&&stride>=12&&data[at+8]=='m'&&data[at+9]=='S'){clocks=data[at+10];notated=data[at+11];break;}}
        conductor.events.push_back({meter.time,0xff,0x58,{meter.beats,static_cast<std::uint8_t>(exponent),clocks,notated}});
    }
    sortEvents(conductor);output.tracks.push_back(std::move(conductor));
    if(view.repeats||view.start)notice(result.notices,"MIDI exports the timeline once; Segment start and repeat settings remain in the Producer document.");
    if(std::count_if(view.tracks.begin(),view.tracks.end(),[](const auto& t){return t.classId==0xd2ac2885;})>1||std::count_if(view.tracks.begin(),view.tracks.end(),[](const auto& t){return t.classId==0xd2ac2888;})>1)notice(result.notices,"Only the effective Tempo and Time Signature tracks are exported.");
    std::map<std::uint32_t,std::vector<music::ChannelChange>> transposeChanges;for(const auto& c:dm::bandChannels(view.bands))transposeChanges[c.channel].push_back(c);
    const auto transposePitch=[&](std::uint32_t channel,Tick time,unsigned pitch){const auto found=transposeChanges.find(channel);if(found==transposeChanges.end())return int(pitch);const auto& changes=found->second;const auto at=std::upper_bound(changes.begin(),changes.end(),std::max<Tick>(0,time),[](Tick t,const auto& c){return t<c.time;});return int(pitch)+(at==changes.begin()?0:std::prev(at)->transpose.value_or(0));};
    if(!transposeChanges.empty())notice(result.notices,"Band transpose is baked into MIDI note pitches; other MIDI messages retain their stored values.");
    std::size_t eventCount=0;
    auto ordered=view.tracks;std::stable_sort(ordered.begin(),ordered.end(),[](const auto& a,const auto& b){return (a.classId==0xd2ac2894?0:1)<(b.classId==0xd2ac2894?0:1);});
    for(const auto& t:ordered){if(t.classId==0xd2ac2885||t.classId==0xd2ac2888)continue;
        if(t.classId==0xd2ac2894){
            std::vector<Routed> bandEvents;const auto& bands=required(required(nativeTracks[t.index],"RIFF","DMBT"),"LIST","lbdl");
            for(const auto& entry:bands.children)if(entry.id=="LIST"&&entry.type=="lbnd"){
                const auto* old=entry.find("bdih");const auto* header=entry.find("bd2h");if((old&&header)||(!old&&!header))fail("ambiguous Band time header");
                const Tick time=header?readSigned32(header->data,4):readSigned32(old->data,0);const auto& band=required(entry,"RIFF","DMBD");const auto* instruments=band.find("LIST","lbil");if(!instruments)continue;
                for(const auto& item:instruments->children)if(item.id=="LIST"&&item.type=="lbin"){
                    const auto& data=required(item,"bins").data;if(data.size()<34)fail("truncated Band instrument");const auto patch=read32(data,0),channel=read32(data,24),flags=read32(data,28);
                    const auto send=[&](unsigned status,unsigned a,unsigned b=0){if(++eventCount>2000000)fail("MIDI export event capacity exceeded");bandEvents.push_back({channelEvent(time,status,channel,a,b),channel});};
                    if(flags&2){send(0xb0,0,(patch>>16)&127);send(0xb0,32,(patch>>8)&127);}if(flags&1)send(0xc0,patch&127);
                    if(flags&0x20)send(0xb0,10,data[32]);if(flags&0x40)send(0xb0,7,data[33]);
                    if((patch&0x80000000u)&&channel%16!=9)notice(result.notices,"Percussion patches on channels other than MIDI channel 10 need an external instrument mapping.");
                    if(item.find("LIST","DMRF"))notice(result.notices,"DLS samples are not embedded in MIDI; Band bank and program numbers are exported.");
                }
            }
            smf::Track end;end.end=view.length;output.tracks.push_back(routedTrack(std::move(end),std::move(bandEvents)));continue;
        }
        if(t.classId!=0xd2ac2886){notice(result.notices,"Audio, generated music and other non-MIDI tracks are not included in this MIDI export.");continue;}
        const auto& track=nativeTracks[t.index];smf::Track retained;retained.end=view.length;
        if(const auto* extra=track.find("smfx")){const auto saved=smf::decode(extra->data);if(saved.tracks.size()!=1||saved.division!=768)fail("invalid retained MIDI events");retained=saved.tracks.front();retained.end=std::max(retained.end,view.length);result.retainedEvents+=static_cast<unsigned>(retained.events.size());}
        std::vector<Routed> events;
        const auto add=[&](Tick at,std::uint32_t channel,unsigned status,unsigned a,unsigned b=0,
                           std::optional<std::uint32_t> patchOrder={}){
            if(++eventCount>2000000)fail("MIDI export event capacity exceeded");
            events.push_back({channelEvent(at,status,channel,a,b),channel,patchOrder});
        };
        const auto parts=container("LIST","seqt",Chunk::parseChunks(required(track,"seqt").data));const auto& data=required(parts,"evtl").data;const auto stride=read32(data,0);
        for(std::size_t at=4;at<data.size();at+=stride){const auto time=Tick(readSigned32(data,at))+readSigned16(data,at+12);const auto channel=read32(data,at+8);const auto status=data[at+14]&0xf0;const auto a=data[at+15],b=data[at+16];
            if(status<0x80||status>0xe0)fail("Sequence contains a non-channel record that cannot be exported");const auto pitch=status==0x90&&b?transposePitch(channel,time,a):int(a);if(pitch<0||pitch>127){notice(result.notices,"Notes transposed outside the MIDI pitch range are omitted from MIDI export.");continue;}
            const auto patchOrder=status==0xc0?readPatchOrder(ByteView(data).subspan(at,stride),eventOrderOffset):std::nullopt;
            add(time,channel,status,static_cast<unsigned>(pitch),b,patchOrder);
            if(status==0xa0||status==0xb0||status==0xd0||status==0xe0)++result.controllers;
            if(status==0x90&&b){unsigned release=0;if(stride>=28&&data[at+20]=='m'&&data[at+21]=='N'&&data[at+22]=='1'&&data[at+23]==' ')release=data[at+24];add(time+readSigned32(data,at+4),channel,0x80,static_cast<unsigned>(pitch),release);++result.notes;}
        }
        const auto* curveChunk=parts.find("curl");
        const auto curveStride=curveChunk?read32(curveChunk->data,0):0;
        for(const auto& ref:view.curves)if(ref.track==t.index){
            if(!ref.supported)fail("unsupported controller curve must be resolved before MIDI export");
            const auto& c=ref.curve;
            const auto controller=c.controller;
            const auto patchOrder=controller.type==4&&isBankSelect(0xb0,controller.data)&&curveChunk
                ?readPatchOrder(ByteView(curveChunk->data).subspan(4+ref.index*curveStride,curveStride),curveOrderOffset)
                :std::nullopt;
            const auto send=[&](Tick at,int value){
                if(controller.type==3){const auto bend=value+8192;add(at,c.channel,0xe0,unsigned(bend&127),unsigned(bend>>7));}
                else if(controller.type==4)add(at,c.channel,0xb0,controller.data,unsigned(value),at==c.time?patchOrder:std::nullopt);
                else if(controller.type==5)add(at,c.channel,0xd0,unsigned(value));
                else if(controller.type==6)add(at,c.channel,0xa0,controller.data,unsigned(value));
                else if(controller.type==7||controller.type==8){add(at,c.channel,0xb0,controller.type==7?101:99,controller.parameter>>8);add(at,c.channel,0xb0,controller.type==7?100:98,controller.parameter&127);add(at,c.channel,0xb0,6,unsigned(value>>7));add(at,c.channel,0xb0,38,unsigned(value&127));}
            };
            const auto steps=c.shape==1?Tick(0):std::min<Tick>(65536,std::max<Tick>(1,c.duration/4));int previous=INT32_MIN;
            for(Tick i=0;i<=steps;++i){const auto value=static_cast<int>(std::lround(music::curveValue(c,steps?double(i)/steps:1)));if(value!=previous){send(c.time+(steps?c.duration/steps*i+(c.duration%steps*i)/steps:0),value);previous=value;}}
            if(c.flags&1)send(c.time+c.duration+c.resetDuration,c.reset);if(c.duration&&c.shape!=1)notice(result.notices,"Controller ramps are sampled into MIDI events.");if(c.flags&~1)notice(result.notices,"From Current controller curves use their stored starting value in MIDI export.");++result.controllers;
        }
        output.tracks.push_back(routedTrack(std::move(retained),std::move(events)));
    }
    result.bytes=smf::encode(output);return result;
}
void appendMidiTake(Chunk& root,std::size_t track,const std::vector<music::TimedMidi>& events){
    if(events.empty())return;
    smf::Track messages;unsigned port=0;
    for(const auto& value:events){const auto m=value.message;if(!music::validMidi(m))fail("invalid recorded MIDI message");const auto message=channelEvent(value.time,m.status,m.channel,m.data1,m.data2);
        if(m.channel/16!=port){port=m.channel/16;messages.events.push_back({value.time,0xff,0x21,{static_cast<std::uint8_t>(port)}});}messages.events.push_back(message);messages.end=std::max(messages.end,value.time);
    }
    smf::File file;file.format=0;file.division=768;file.tracks.push_back(std::move(messages));
    auto source=importMidi(smf::encode(file),"Recorded take");const auto view=dm::inspectSegment(source.segment);
    for(const auto& item:view.tracks)if(item.classId==0xd2ac2886){const auto clipboard=dm::copySequenceRange(source.segment,item.index,0,INT32_MAX);dm::pasteSequence(root,track,clipboard,0);}
}
}
