#include <producer/formats/dls_edit.h>
#include <producer/formats/midi_segment.h>
#include <producer/formats/smf.h>
#include <producer/engine/renderer.h>
#include <producer/project/document.h>
#include "../apps/desktop/src/playback/DlsPlayback.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace producer;namespace dm=formats::directmusic;
namespace {
void check(bool v,const char* message){if(!v)throw std::runtime_error(message);}
template<class F>void rejects(F f){try{f();}catch(const std::exception&){return;}throw std::runtime_error("Invalid Band/monitor input accepted");}
struct Sink final:engine::MidiSink {
    struct Wire {music::MidiMessage message;int offset;};std::array<Wire,8192> wire{};std::size_t count=0,captures=0;music::MidiMessage captured{};
    void send(music::MidiMessage m,int offset) noexcept override{if(count<wire.size())wire[count++]={m,offset};}
    void reset(int) noexcept override{}
    bool acceptsInput(std::uint64_t epoch) const noexcept override{return epoch==0;}
    void input(const engine::LiveMidi& m,music::Tick,std::uint64_t,bool recordable,int) noexcept override{if(recordable){++captures;captured=m.message;}}
    void boundary(engine::MidiBoundary,music::Tick,music::Tick,std::uint64_t,int) noexcept override{}
};
auto render(engine::Renderer& r,int frames,std::span<const engine::LiveMidi> input={}){std::pair<std::vector<float>,std::vector<float>> out;out.first.resize(static_cast<std::size_t>(frames));out.second.resize(static_cast<std::size_t>(frames));r.render(out.first.data(),out.second.data(),frames,input);return out;}
double energy(const std::vector<float>& samples,std::size_t begin=0){double e=0;for(auto i=begin;i<samples.size();++i)e+=samples[i]*samples[i];return e;}
std::shared_ptr<project::Document> collection(){
    auto root=dm::newDls("Monitor");for(const auto value:{.5f,-.5f}){const auto w=dm::appendDlsWave(root,dm::newPcmWave("DC",48000,std::vector<float>(1000,value)));dm::Region p;p.loopLength=1000;dm::setDlsWaveSample(root,w,p);const auto i=dm::appendDlsInstrument(root,0,static_cast<unsigned>(w),"Program "+std::to_string(w),w);dm::setDlsEnvelope(root,i,{}, {0,0,1,.01});}return std::make_shared<project::Document>(root);
}
formats::Chunk band(const formats::Chunk& dls){auto b=dm::newBand("Monitor Band",false);dm::BandInstrument i;i.pchannel=32;i.flags=0x63|0x80;i.transpose=12;i.pan=0;i.volume=127;const auto a=dm::insertBandInstrument(b,i);dm::assignBandCollection(b,a,dls,0);i.pchannel=48;i.transpose=0;i.pan=127;const auto c=dm::insertBandInstrument(b,i);dm::assignBandCollection(b,c,dls,1);return b;}
engine::RenderPlan prepared(const formats::Chunk& root,const std::shared_ptr<project::Document>& dls,engine::PlaybackSettings settings={}){project::Document source(root);auto playback=desktop::segmentDls(source,{dls});const auto& s=source.segment();std::vector<music::Note> notes;for(const auto& n:s.notes)notes.push_back(n.note);return engine::RenderPlan::compile(notes,music::TempoMap(s.tempos),s.length,48000,std::move(playback.samples),{},settings,s.midi,{},dm::bandChannels(s.bands),std::move(playback.routes));}
void keys(){
    const auto mask=music::parseKeyRanges("0,31-32,63-64,95-96,127");for(const auto word:mask)check(word==0x80000001u,"Key bit order changed across a DWORD boundary");check(music::parseKeyRanges(music::keyRanges(mask))==mask&&music::parseKeyRanges("all")==music::allKeys&&music::parseKeyRanges(" none ")==music::KeyMask{},"Key range text lost arbitrary masks");for(const auto* invalid:{"","128","-1","60-59","4,","1,,2","1-2-3","6x","0.5"})rejects([&]{music::parseKeyRanges(invalid);});
    auto dls=collection();auto region=dm::inspectDls(dls->root()).regions[0];dls->apply("Region range",[&](auto& r){region.keyLow=48;region.keyHigh=84;dm::changeDlsRegion(r,0,0,region);const auto added=dm::appendDlsRegion(r,0,1);auto other=region;other.wave=1;other.keyLow=36;other.keyHigh=47;dm::changeDlsRegion(r,0,added,other);});
    auto root=dm::newSegment("Download Keys");auto b=band(dls->root());auto i=dm::inspectBand(b).instruments[0];i.transpose=0;i.keys=music::parseKeyRanges("60");i.flags|=0x10;dm::changeBandInstrument(b,0,i);dm::setBandEvent(root,3,0,0,0,b);dm::insertNote(root,2,{0,192,32,64,100});dm::insertNote(root,2,{384,192,32,40,100});
    auto plan=prepared(root,dls);check(std::count_if(plan.samples.begin(),plan.samples.end(),[](const auto& sample){return sample.pchannel==32&&sample.program==0&&sample.keyLow==48&&sample.keyHigh==84;})==1&&std::none_of(plan.samples.begin(),plan.samples.end(),[](const auto& sample){return sample.pchannel==32&&sample.program==0&&sample.keyLow==36;}),"Download mask did not omit a nonintersecting whole Region");engine::Renderer r;r.setPlan(plan);r.start();auto audio=render(r,20000);check(audio.first[1000]>.01f&&energy(audio.first,13000)==0,"Download keys gated individual notes, or an omitted Region fell back to sine");
    auto held=dm::newSegment("Download update");dm::setBandEvent(held,3,0,0,0,b);auto empty=b;for(std::size_t row=0;row<2;++row){auto value=dm::inspectBand(empty).instruments[row];value.keys={};value.flags|=0x10;dm::changeBandInstrument(empty,row,value);}dm::setBandEvent(held,3,{},384,384,empty);dm::insertNote(held,2,{0,768,32,64,100});dm::insertNote(held,2,{384,192,32,64,100});r.setPlan(prepared(held,dls));r.start();auto continuing=render(r,26000);check(continuing.first[22000]>.01f&&energy(continuing.first,25000)==0,"A download update killed the old note, admitted a new one, or lost its Note Off");
    i.keys={};dm::changeBandInstrument(b,0,i);auto j=dm::inspectBand(b).instruments[1];j.keys={};j.flags|=0x10;dm::changeBandInstrument(b,1,j);dm::setBandEvent(root,3,0,0,0,b);plan=prepared(root,dls);check(plan.samples.empty()&&plan.samplerRoutes.size()==2,"Empty download mask was represented by a fake PCM sample");r.setPlan(plan);r.start();audio=render(r,20000);check(energy(audio.first)==0&&energy(audio.second)==0,"Empty explicit DLS route fell back to another synth");
    // A later disabled validity flag leaves an earlier Band setting intact.
    i.flags&=~0x10u;i.keys=music::allKeys;dm::changeBandInstrument(b,0,i);dm::setBandEvent(root,3,{},768,768,b);check(prepared(root,dls).samples.empty(),"Inactive later download keys reset an earlier valid mask");
    auto gm=dm::newSegment("GM fallback");auto gi=dm::inspectBand(dm::bandAt(gm,{3,0})).instruments[0];gi.flags|=0x10;gi.keys={};dm::changeBandInstrument(dm::bandAt(gm,{3,0}),0,gi);dm::insertNote(gm,2,{0,768,0,60,100});r.setPlan(prepared(gm,dls));r.start();check(energy(render(r,1000).first)>1,"A DLS download mask muted ordinary MIDI/GM notes");
}
void transpose(){
    auto b=dm::newBand("Native",false);dm::BandInstrument i;i.flags=0;dm::insertBandInstrument(b,i);auto& bytes=b.find("LIST","lbil")->children[0].find("bins")->data;bytes.resize(34);auto old=dm::inspectBand(b).instruments[0];check(!old.transpose,"An absent transpose was manufactured");old.pan=10;dm::changeBandInstrument(b,0,old);check(bytes.size()==34,"Unrelated edit extended an old Band header");old.transpose=-12;old.flags|=0x80;dm::changeBandInstrument(b,0,old);check(bytes.size()==36&&formats::readSigned16(bytes,34)==-12,"Native signed-short transpose offset wrong");bytes.resize(48,0xab);const auto tail=formats::Bytes(bytes.begin()+36,bytes.end());old=dm::inspectBand(b).instruments[0];old.transpose=12;dm::changeBandInstrument(b,0,old);check(formats::Bytes(bytes.begin()+36,bytes.end())==tail,"Transpose edit changed priority/bend/extension bytes");
    project::Document doc(b);const auto before=doc.bytes();doc.apply("Transpose",[](auto& band){auto v=dm::inspectBand(band).instruments[0];v.transpose=0;dm::changeBandInstrument(band,0,v);});check(doc.undo()&&doc.bytes()==before&&doc.redo()&&dm::inspectBand(doc.root()).instruments[0].transpose==0,"Transpose history or zero value failed");
    auto root=dm::newSegment("Timed Transpose");dm::setBandEvent(root,3,0,0,0,b);auto next=b;auto value=dm::inspectBand(next).instruments[0];value.transpose=-12;dm::changeBandInstrument(next,0,value);dm::setBandEvent(root,3,{},384,384,next);value.flags&=~0x80u;value.transpose=0;dm::changeBandInstrument(next,0,value);dm::setBandEvent(root,3,{},768,768,next);
    dm::insertNote(root,2,{0,1536,0,60,100});dm::insertNote(root,2,{384,768,0,60,100});dm::insertNote(root,2,{768,192,0,60,100});dm::insertNote(root,2,{0,192,0,120,100});const auto s=dm::inspectSegment(root);std::vector<music::Note> notes;for(const auto& n:s.notes)notes.push_back(n.note);auto plan=engine::RenderPlan::compile(notes,music::TempoMap{},s.length,48000,{}, {},{},s.midi,{},dm::bandChannels(s.bands));Sink sink;engine::Renderer r;r.setMidiSink(&sink);r.setPlan(plan);r.start();render(r,50000);
    bool on72=false,off72=false,on48=false,off48=false,bad=false;for(std::size_t n=0;n<sink.count;++n){const auto& e=sink.wire[n];on72|=e.message.status==0x90&&e.message.data1==72&&e.offset==0;off72|=e.message.status==0x80&&e.message.data1==72&&e.offset==48000;on48|=e.message.status==0x90&&e.message.data1==48&&e.offset==12000;off48|=e.message.status==0x80&&e.message.data1==48&&e.offset==36000;bad|=(e.message.status==0x90||e.message.status==0x80)&&e.message.data1==120;}
    check(on72&&off72&&on48&&off48&&!bad,"Transpose used the Note Off's later Band, wrapped out-of-range pitch, or lost sample timing");sink.count=0;r.start(20000);render(r,1);bool chased72=false,chased48=false;for(std::size_t n=0;n<sink.count;++n)if(sink.wire[n].message.status==0x90){chased72|=sink.wire[n].message.data1==72;chased48|=sink.wire[n].message.data1==48;}check(chased72&&chased48,"Transpose chase lost held-note pitches");
    const auto originalBytes=root.encode();const auto midi=formats::exportMidi(root);check(midi.notes==3&&root.encode()==originalBytes,"SMF transpose changed source data or retained an out-of-range note");bool midiOn=false,midiOff=false;for(const auto& track:formats::smf::decode(midi.bytes).tracks)for(const auto& e:track.events){midiOn|=(e.status&0xf0)==0x90&&e.time==0&&e.data[0]==72;midiOff|=(e.status&0xf0)==0x80&&e.time==1536&&e.data[0]==72;}check(midiOn&&midiOff,"SMF did not bake the onset's Band transpose into matching On/Off pitches");
    r.setMidiSink(nullptr);r.setPlan(engine::RenderPlan::compile({{0,1536,0,69,100}},music::TempoMap{},3072,48000,{}, {},{}, {},{},{{0,0,12}}));r.start();const auto pitched=render(r,48000).first;std::vector<int> crossings;for(int n=500;n<48000;++n)if(pitched[static_cast<std::size_t>(n-1)]<0&&pitched[static_cast<std::size_t>(n)]>=0)crossings.push_back(n);check(crossings.size()>800&&std::abs((crossings.size()-1)*48000.0/(crossings.back()-crossings.front())-880)<.1,"Internal Band transpose did not sound one octave above A4");
}
void liveDls(){
    auto dls=collection();auto root=dm::newSegment("Monitor");auto b=band(dls->root());dm::setBandEvent(root,3,0,0,0,b);auto plan=prepared(root,dls);engine::Renderer r;Sink sink;r.setMidiSink(&sink);r.setPlan(plan);
    const engine::LiveMidi stale{{32,0x90,60,100},0,true,1};check(energy(render(r,1000,{&stale,1}).first)==0,"Stale MIDI route generation reached DLS");
    const engine::LiveMidi ons[]{{{32,0x90,60,100},100,true},{{48,0x90,60,100},100,true}};auto audio=render(r,1000,ons);check(audio.first[500]>.01f&&audio.second[500]<-.01f&&r.dlsFrames()>0&&!r.playing(),"Stopped DLS monitor lost Band program/pan or aliased PChannels across ports");for(int n=0;n<100;++n)check(audio.first[static_cast<std::size_t>(n)]==0&&audio.second[static_cast<std::size_t>(n)]==0,"DLS input sounded before its sample offset");
    const engine::LiveMidi off{{32,0x80,60,23},0,true};audio=render(r,1200,{&off,1});check(energy(audio.first,600)<1e-20&&audio.second[1000]<-.01f,"DLS Note Off released the other PChannel");r.panicLive();check(energy(render(r,1000).second)==0,"DLS monitor Panic left PCM sounding");
    auto later=b;auto i=dm::inspectBand(later).instruments[0];i.patch=1;dm::changeBandInstrument(later,0,i);dm::setBandEvent(root,3,{},768,768,later);r.setPlan(prepared(root,dls));r.monitorAt(768);const engine::LiveMidi on{{32,0x90,60,100},0,true};audio=render(r,1000,{&on,1});check(audio.first[500]<-.01f,"Stopped cursor did not choose its timed Band program");r.panicLive();render(r,1000);r.monitorAt(0);audio=render(r,1000,{&on,1});check(audio.first[500]>.01f,"Stopped cursor did not restore an earlier DLS assignment");
    r.panicLive();render(r,1000);r.start();render(r,1000,{&on,1});check(sink.captures&&sink.captured==on.message,"Monitor transpose was written into raw MIDI capture");
    r.stop(true);render(r,1000);engine::PlaybackSettings count;count.countInBars=1;r.setPlan(prepared(root,dls,count));r.start(24000);audio=render(r,1000,{&on,1});check(audio.first[500]<0&&r.countingIn()&&r.position()==24000,"Count-in monitor missed a Band at the start boundary");
    r.stop(true);render(r,1000);r.setPlan(plan);render(r,1000,{&on,1});r.publishPlan(prepared(root,dls),true);audio=render(r,1000);check(energy(audio.first)==0,"Plan replacement retained a live sample index from the retired plan");audio=render(r,1000,{&on,1});check(audio.first[500]>.01f,"DLS monitor did not recover after plan replacement");
}
void fifo(){
    auto dls=collection();auto root=dm::newSegment("FIFO");auto b=band(dls->root());auto v=dm::inspectBand(b).instruments[0];v.transpose=100;dm::changeBandInstrument(b,0,v);dm::setBandEvent(root,3,0,0,0,b);v.transpose=0;dm::changeBandInstrument(b,0,v);dm::setBandEvent(root,3,{},1,1,b);engine::Renderer r;r.setPlan(prepared(root,dls));r.start();
    const engine::LiveMidi overlap[]{{{32,0x90,60,100},0,true},{{32,0x90,60,100},64,true},{{32,0x80,60,0},128,true},{{32,0x80,60,0},512,true}};const auto audio=render(r,2000,overlap);check(audio.first[256]>.01f&&energy(audio.first,1100)==0,"Silent transposed Note On corrupted live FIFO release pairing");
    r.setPlan(prepared(root,dls));r.monitorAt(768);std::vector<engine::LiveMidi> flood;for(unsigned n=0;n<257;++n)flood.push_back({{32,0x90,static_cast<std::uint8_t>(n%128),80},0,true});render(r,1000,flood);check(r.monitorDrops()==1&&energy(render(r,1000).first)==0,"Live key capacity overflow did not report and clear its voices");
    r.panicLive();render(r,1);const engine::LiveMidi on{{32,0x90,60,100},0,true};check(energy(render(r,1000,{&on,1}).first)>1,"Monitor did not recover after bounded capacity overflow");r.panicLive();render(r,1000);
    std::vector<engine::LiveMidi> channels;for(unsigned n=0;n<129;++n)channels.push_back({{1000+n,0x90,60,80},0,true});render(r,1,channels);check(r.monitorDrops()==2,"Excess distinct monitor PChannels were aliased instead of reported");r.panicLive();check(energy(render(r,1000).first)==0,"PChannel capacity Panic left a voice");
}
void sequenceKeyAudition(){
    const auto dls=collection();
    auto root=dm::newSegment("Sequence audition");
    auto first=band(dls->root());
    dm::setBandEvent(root,3,0,0,0,first);
    auto later=first;
    auto instrument=dm::inspectBand(later).instruments.front();
    instrument.patch=1;
    instrument.transpose=-12;
    dm::changeBandInstrument(later,0,instrument);
    dm::setBandEvent(root,3,{},768,768,later);
    const auto otherGroup=dm::addTrack(root,dm::TrackType::bands,2);
    dm::setBandEvent(root,otherGroup,{},384,384,later);
    auto silent=later;
    instrument.keys={};instrument.flags|=0x10;
    dm::changeBandInstrument(silent,0,instrument);
    dm::setBandEvent(root,3,{},1536,1536,silent);

    const project::Document source(root);
    const std::vector catalog{dls->snapshot()};
    engine::Renderer renderer;
    const auto audition=[&](std::uint32_t channel,std::uint32_t groups,music::Tick cursor,int expectedPitch){
        const auto preview=desktop::sequenceKeyAudition(source,catalog,channel,groups,60,cursor);
        auto plan=preview.compile(48000);
        const auto note=std::find_if(plan.events.begin(),plan.events.end(),[](const auto& e){return e.on&&!e.midi;});
        check(note!=plan.events.end()&&note->note.pitch==expectedPitch&&preview.notes.size()==1,
            "Keyboard preview did not apply the active Band transpose");
        renderer.setPlan(std::move(plan));renderer.start();
        return render(renderer,2000);
    };
    const auto early=audition(32,1,500,72);
    check(early.first[500]>.01f&&energy(early.second)==0,"Keyboard ignored the left Band on its own group");
    const auto changed=audition(32,1,768,48);
    check(changed.first[500]<-.01f&&energy(changed.second)==0,"Keyboard missed the timed program change");
    const auto second=audition(48,1,768,60);
    check(second.second[500]<-.01f&&energy(second.first)<1e-12*energy(second.second),
        "Keyboard used another PChannel's patch or pan");
    const auto filtered=audition(32,1,1536,48);
    check(energy(filtered.first)==0&&energy(filtered.second)==0,"An empty DLS key mask was replaced by synth audio");
    const auto fallback=audition(0,1,768,60);
    check(energy(fallback.first)>0&&energy(fallback.second)>0,"A Part with no Band did not audition");
    const std::uint8_t pitch=60;
    const auto edited=desktop::sequenceAudition(source,catalog,32,1,{&pitch,1},768,nullptr,nullptr,55);
    check(edited.notes.front().velocity==55,"Edited note audition lost its Velocity");
    renderer.setPlan(edited.compile(48000));renderer.start();
    const auto quieter=render(renderer,2000);
    check(quieter.first[500]<0&&energy(quieter.first)<energy(changed.first)&&energy(quieter.second)==0,
        "Edited note audition did not use its Velocity and timed Band program");
    auto held=edited;
    held.settings.holdAuditionNotes=true;
    renderer.setPlan(held.compile(48000));renderer.start();
    const auto sustained=render(renderer,48000);
    check(sustained.first.back()<-.01f&&renderer.playing(),"A held key released at the timed audition length");
    renderer.stop();
    const auto released=render(renderer,2000);
    check(released.first.front()<-.01f&&released.first.back()==0&&!renderer.playing(),
        "Releasing a held key did not start and finish the instrument's release");
    check(source.bytes()==root.encode(),"Audition changed the source Segment");
}
}
int main(int argc,char** argv){try{check(argc==2,"Expected case");const std::string name=argv[1];if(name=="band_keys")keys();else if(name=="band_transpose")transpose();else if(name=="live_dls")liveDls();else if(name=="live_fifo")fifo();else if(name=="sequence_key_audition")sequenceKeyAudition();else throw std::runtime_error("Unknown case");std::cout<<"PASS "<<name<<'\n';return 0;}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
