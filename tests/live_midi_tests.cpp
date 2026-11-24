#include <producer/engine/renderer.h>
#include <producer/engine/midi_take.h>
#include <producer/formats/midi_segment.h>
#include <producer/project/document.h>
#include <array>
#include <cmath>
#include <iostream>
#include <stdexcept>
using namespace producer;
namespace dm=formats::directmusic;
namespace {
void check(bool okay,const char* why){if(!okay)throw std::runtime_error(why);}
struct Sink final:engine::MidiSink {
    struct Message {music::MidiMessage midi;int offset;};std::array<Message,4096> sent{};std::array<engine::MidiCapture,4096> captured{};std::size_t messages=0,captures=0,resets=0;
    bool acceptsInput(std::uint64_t generation) const noexcept override{return generation==0;}
    void send(music::MidiMessage m,int offset) noexcept override {if(messages<sent.size())sent[messages++]={m,offset};}
    void reset(int) noexcept override {++resets;}
    void input(const engine::LiveMidi& input,music::Tick tick,std::uint64_t pass,bool recordable,int) noexcept override{if(recordable&&captures<captured.size())captured[captures++]={engine::MidiCapture::Kind::message,1,pass,tick,0,input.message};}
    void boundary(engine::MidiBoundary kind,music::Tick end,music::Tick restart,std::uint64_t pass,int) noexcept override{if(captures<captured.size())captured[captures++]={kind==engine::MidiBoundary::loop?engine::MidiCapture::Kind::loop:engine::MidiCapture::Kind::stop,1,pass,end,restart,{}};}
};
double energy(const std::vector<float>& output,std::size_t begin=0){double value=0;for(std::size_t i=begin;i<output.size();++i)value+=output[i]*output[i];return value;}
std::vector<float> render(engine::Renderer& renderer,int frames,std::span<const engine::LiveMidi> input={}){std::vector<float> output(static_cast<std::size_t>(frames));renderer.render(output.data(),nullptr,frames,input);return output;}
void live(){
    engine::Renderer renderer;Sink sink;renderer.setMidiSink(&sink);renderer.setPlan(engine::RenderPlan::compile({},music::TempoMap{},6144,48000));
    const engine::LiveMidi stale{{36,0x90,69,100},0,true,1};check(energy(render(renderer,1000,{&stale,1}))==0,"Input from a previous device generation reached the synth");
    const engine::LiveMidi on{{36,0x90,69,100},100,true};auto output=render(renderer,2000,{&on,1});check(energy(output)>1&&!renderer.playing(),"Stopped live MIDI did not sound independently of Transport");for(int i=0;i<100;++i)check(output[static_cast<std::size_t>(i)]==0,"Live MIDI sounded before its sample offset");
    const std::array<engine::LiveMidi,2> hold{{{{36,0xb0,64,127},0,true},{{36,0x80,69,23},100,true}}};check(energy(render(renderer,2000,hold))>1,"Live sustain released early");
    const engine::LiveMidi release{{36,0xb0,64,0},0,true};check(energy(render(renderer,3000,{&release,1}),1000)==0,"Live sustain left a stuck note");
    render(renderer,1000,{&on,1});renderer.panicLive();check(energy(render(renderer,1000))==0,"Live Panic left a sounding voice");
    renderer.start();render(renderer,3000,{&on,1});check(sink.captures>0&&sink.captured[0].message.channel==36&&sink.captured[0].time==3,"Input capture did not use the sample clock");
}
void wire(){
    engine::Renderer renderer;Sink sink;renderer.setMidiSink(&sink);music::Note note{0,768,32,60,100};note.releaseVelocity=23;std::vector<music::TimedMidi> raw{{0,{32,0xc0,41,0}},{384,{32,0xa0,60,80}}};
    renderer.setPlan(engine::RenderPlan::compile({note},music::TempoMap{},1536,48000,{}, {},{},raw));renderer.start();render(renderer,25000);
    bool on=false,off=false,program=false,pressure=false;for(std::size_t i=0;i<sink.messages;++i){const auto& m=sink.sent[i];on|=m.midi==music::MidiMessage{32,0x90,60,100}&&m.offset==0;off|=m.midi==music::MidiMessage{32,0x80,60,23}&&m.offset==24000;program|=m.midi==music::MidiMessage{32,0xc0,41,0};pressure|=m.midi==music::MidiMessage{32,0xa0,60,80}&&m.offset==12000;}
    check(on&&off&&program&&pressure,"Wire MIDI lost PChannel, raw data or sample timing");
    sink.messages=0;renderer.start(6000);render(renderer,100);bool chased=false;for(std::size_t i=0;i<sink.messages;++i)chased|=sink.sent[i].midi.status==0x90&&sink.sent[i].midi.data1==60;check(chased,"Seek did not chase held MIDI notes");renderer.stop();render(renderer,1000);check(sink.resets>=3,"Stop did not reset external MIDI voices");
}
void take(){
    engine::MidiTake take(7);const auto message=[&](music::Tick t,unsigned status,unsigned a,unsigned b){take.add({engine::MidiCapture::Kind::message,7,0,t,0,{2,static_cast<std::uint8_t>(status),static_cast<std::uint8_t>(a),static_cast<std::uint8_t>(b)}});};
    message(50,0x80,71,27); // The key was pressed during the count-in.
    message(100,0x90,60,100);message(200,0x90,60,80);message(300,0x80,60,23);take.add({engine::MidiCapture::Kind::loop,7,1,768,0,{}});message(384,0x80,60,45);take.finish(500);
    check(take.passes().size()==2&&take.passes()[0].front().time==100,"Take recorded a release with no recorded onset");
    check(take.passes().size()==2,"Loop pass ownership lost");project::Document document(dm::newSegment("Recorded"));const auto before=document.bytes();document.apply("Record MIDI",[&](auto& root){for(const auto& pass:take.passes())formats::appendMidiTake(root,2,pass);});
    const auto view=document.segment();check(view.notes.size()==3,"Loop recording did not split the held note");bool first=false,held=false,next=false;for(const auto& n:view.notes){first|=n.note.time==100&&n.note.duration==200&&n.note.velocity==100&&n.note.releaseVelocity==23;held|=n.note.time==200&&n.note.duration==568&&n.note.velocity==80;next|=n.note.time==0&&n.note.duration==384&&n.note.velocity==80&&n.note.releaseVelocity==45;}
    check(first&&held&&next,"Overdub changed FIFO pairing between loop passes");check(document.undo()&&document.bytes()==before&&!document.dirty(),"A MIDI take is not one undoable edit");check(document.redo()&&document.segment().notes.size()==3,"MIDI take redo failed");
    engine::MidiTake stopped(1);stopped.add({engine::MidiCapture::Kind::message,1,0,0,0,{0,0xb0,64,127}});stopped.add({engine::MidiCapture::Kind::message,1,0,0,0,{0,0x90,69,96}});stopped.finish(384);auto root=dm::newSegment("Stop");for(const auto& pass:stopped.passes())formats::appendMidiTake(root,2,pass);const auto s=dm::inspectSegment(root);check(s.notes.size()==1&&s.notes[0].note.duration==384&&s.curves.size()==2&&s.curves.back().curve.start==0,"Take stop did not close keys and sustain");
}
}
int main(int argc,char** argv){try{check(argc==2,"Expected case");const std::string name=argv[1];if(name=="live_midi")live();else if(name=="midi_wire")wire();else if(name=="midi_take")take();else throw std::runtime_error("Unknown case");std::cout<<"PASS "<<name<<'\n';return 0;}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
