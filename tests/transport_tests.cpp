#include <producer/engine/renderer.h>
#include <producer/engine/secondary_bank.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <new>
#include <numbers>
#include <semaphore>
#include <stdexcept>
#include <thread>
#include <tuple>

namespace {
thread_local bool audioThread=false;
std::atomic<unsigned> audioAllocations{0},audioDeletions{0};
}
void* operator new(std::size_t size){if(audioThread)++audioAllocations;if(auto* p=std::malloc(size?size:1))return p;throw std::bad_alloc();}
void* operator new[](std::size_t size){return ::operator new(size);}
void operator delete(void* p) noexcept{if(audioThread&&p)++audioDeletions;std::free(p);}
void operator delete[](void* p) noexcept{::operator delete(p);}
void operator delete(void* p,std::size_t) noexcept{::operator delete(p);}
void operator delete[](void* p,std::size_t) noexcept{::operator delete(p);}
using namespace producer;
namespace {
void check(bool yes,const char* message){if(!yes)throw std::runtime_error(message);}
std::vector<float> output(engine::Renderer& r,int frames){std::vector<float> result(static_cast<std::size_t>(frames));r.render(result.data(),nullptr,frames);return result;}
double energy(const std::vector<float>& samples,std::size_t first=0){double sum=0;for(auto i=first;i<samples.size();++i)sum+=samples[i]*samples[i];return sum;}
music::Curve cc(music::Tick time,int number,int value){music::Curve c;c.time=time;c.duration=0;c.shape=1;c.start=c.end=static_cast<std::int16_t>(value);c.controller={4,static_cast<std::uint8_t>(number),0};return c;}
engine::RenderPlan plan(engine::PlaybackSettings settings={}) {return engine::RenderPlan::compile({{0,6144,0,69,100}},music::TempoMap{},6144,48000,{}, {},settings);}
void seek() {
    engine::Sample sample;sample.mono.resize(1000);sample.loopStart=100;sample.loopLength=900;
    for(std::size_t i=0;i<sample.mono.size();++i)sample.mono[i]=static_cast<float>(std::sin(i*0.04));
    std::vector<music::Curve> curves{cc(0,64,127),cc(1536,64,0)};
    for(int i=0;i<600;++i)curves.push_back(cc(i*3,7,80+i%48));
    music::Curve bend;bend.time=768;bend.duration=0;bend.shape=1;bend.controller={3,0,0};bend.start=bend.end=4096;curves.push_back(bend);
    auto p=engine::RenderPlan::compile({{0,384,0,60,100}},music::TempoMap{},3072,48000,{sample},curves);
    check(p.checkpoints.size()>2,"Test did not cross a chase checkpoint");
    engine::Renderer full;full.setPlan(p);full.start();const auto reference=output(full,60000);
    engine::Renderer chased;chased.setPlan(p);chased.start(30000);const auto result=output(chased,1000);
    check(energy(result)>1,"Seek did not chase a sustained sample note");
    for(std::size_t i=0;i<result.size();++i)check(std::abs(result[i]-reference[i+30000])<0.00002f,"Seek phase/controller/sustain differs from continuous playback");
    chased.start(60000);check(energy(output(chased,1000))==0,"Seek revived a released note");
    chased.start(p.length);check(energy(output(chased,1000))==0&&!chased.playing(),"Start at Segment end sounded an old note");
}
void loops() {
    engine::PlaybackSettings settings;settings.loopStart=768;settings.loopEnd=1536;settings.repeats=2;
    engine::Renderer r;r.setPlan(plan(settings));r.start();output(r,96000);
    check(r.position()==48000&&r.completedLoops()==2,"Finite loop did not rewind exactly twice");
    const auto looping=r.transportPosition();
    check(looping.active()&&looping.elapsed==2&&looping.offset==1&&looping.tick==1536,
        "Elapsed did not accumulate across rewinds independently of Offset");
    output(r,144000);output(r,1024);check(!r.playing()&&r.position()==192000,"Finite loop did not finish its outro");
    const auto ended=r.transportPosition();
    check(ended.phase==engine::TransportPhase::ended&&ended.run==looping.run&&ended.elapsed==5&&ended.offset==4,
        "Natural end did not retain final elapsed and Offset");
    settings.repeats=UINT32_MAX;r.setPlan(plan(settings));r.start();output(r,120001);check(r.playing()&&r.completedLoops()==4&&r.position()==24001,"Infinite loop frame accounting incorrect");
    r.stop(true);check(energy(output(r,1024))==0&&!r.playing(),"Panic left loop notes running");
    check(r.transportPosition().phase==engine::TransportPhase::stopped,"Panic looked like a natural end");
    r.start(72000);output(r,1000);check(r.completedLoops()==0&&r.position()==73000,"Start in outro jumped backwards into the loop");
    const auto restarted=r.transportPosition();
    check(restarted.run>ended.run&&std::abs(restarted.elapsed-1000.0/48000)<1e-9&&
        std::abs(restarted.offset-73000.0/48000)<1e-9,"Play from an offset did not reset Elapsed");
    settings.repeats=1;
    const auto chordPlan=[&](int pitch){
        return engine::RenderPlan::compile({{768,384,0,static_cast<std::uint8_t>(pitch),100}},
            music::TempoMap{},6144,48000,{}, {},settings);
    };
    engine::Renderer separate;
    separate.setPlan(chordPlan(60));separate.start();
    const auto before=output(separate,48000);
    const auto used=r.publishPlan(chordPlan(60),false,chordPlan(72));r.start();
    check(output(r,48000)==before&&!used->load(),"The loop plan sounded before the first wrap");
    const auto loopRun=r.transportPosition().run;
    separate.setPlan(chordPlan(72));separate.start(24000);
    const auto expected=output(separate,1024);
    const auto actual=output(r,1024);
    check(energy(actual)>0&&actual==expected&&used->load(),"The replacement did not sound at the wrap");
    const auto after=r.transportPosition();
    check(after.run==loopRun&&after.loops==1&&r.position()==25024&&after.elapsed>1&&after.offset<1,
        "Replacing the loop plan restarted playback or lost a repeat");
}
void boundary() {
    engine::Renderer r;r.setPlan(plan());r.start();output(r,1000);r.stopAt(engine::StopMode::beat);output(r,26000);
    check(r.position()==24000&&!r.playing(),"Beat Stop missed the next beat or left a tail");
    r.start();output(r,24000);r.stopAt(engine::StopMode::measure);output(r,75000);
    check(r.position()==96000&&!r.playing(),"Measure Stop missed the next measure");
    engine::PlaybackSettings s;s.loopStart=192;s.loopEnd=960;s.repeats=UINT32_MAX;
    r.setPlan(plan(s));r.start();output(r,1000);r.stopAt(engine::StopMode::measure);output(r,32000);
    check(r.position()==30000&&!r.playing()&&r.completedLoops()==0,"Boundary Stop was lost at a truncated loop edge");
    s.repeats=0;s.meters={{0,3,8,3},{2304,5,4,4}};r.setPlan(plan(s));r.start(18000);output(r,1000);r.stopAt(engine::StopMode::measure);output(r,22000);
    check(r.position()==36000&&!r.playing(),"Boundary Stop ignored the 3/8 meter");
    check(r.transportPosition().phase==engine::TransportPhase::stopped&&r.transportPosition().elapsed==0.375,
        "Boundary stop reported natural end or counted time after the stop");
    s.meters={{0,6,8,5}};s.boundaryStop=engine::StopMode::grid;
    r.setPlan(plan(s));r.start();output(r,2400);r.stopAt(engine::StopMode::configured);output(r,5000);
    check(r.position()==4781&&r.transportPosition().phase==engine::TransportPhase::stopped,
        "Configured boundary stop missed the next uneven grid");
    s.boundaryStop=engine::StopMode::end;s.loopStart=768;s.loopEnd=1536;s.repeats=1;
    r.setPlan(plan(s));r.start();output(r,1000);r.stopAt(engine::StopMode::configured);output(r,216000);
    check(r.position()==192000&&r.completedLoops()==1&&r.transportPosition().elapsed==4.5&&
        r.transportPosition().phase==engine::TransportPhase::stopped,"Segment End Stop skipped a finite repeat or reset the cursor");
}
struct RealtimeSink final:engine::MidiSink {
    unsigned calls=0;
    void send(music::MidiMessage,int) noexcept override{++calls;}
    void reset(int) noexcept override{++calls;}
    void input(const engine::LiveMidi&,music::Tick,std::uint64_t,bool,int) noexcept override{++calls;}
    void boundary(engine::MidiBoundary,music::Tick,music::Tick,std::uint64_t,int) noexcept override{++calls;}
};
struct NoteSink final:engine::MidiSink {
    struct Note {music::MidiMessage message;int frame;};
    std::array<Note,32> notes{};
    std::size_t count=0;
    void send(music::MidiMessage m,int frame) noexcept override {
        if((m.status==0x90||m.status==0x80)&&count<notes.size())notes[count++]={m,frame};
    }
    void reset(int) noexcept override {}
    void input(const engine::LiveMidi&,music::Tick,std::uint64_t,bool,int) noexcept override {}
    void boundary(engine::MidiBoundary,music::Tick,music::Tick,std::uint64_t,int) noexcept override {}
};
void pickups() {
    engine::SegmentPlayback segment;
    segment.length=12288;
    segment.notes={{-960,96,0,67,100},{-192,96,0,73,100},{-96,192,0,65,100},
                   {768,191,0,60,100},{12672,144,0,69,100}};
    segment.pickupNotes={0,1,2};
    segment.midi={{0,{0,0xc0,17,0},0}};
    segment.channels={{0,0,2,1}};
    engine::Sample sample;
    sample.mono.assign(32,.5f);
    sample.sampleRate=8000;
    sample.loopLength=32;
    sample.pchannel=0;
    sample.program=17;
    sample.routeBegin=0;
    sample.envelope={0,0,1,0};
    segment.samples={sample};
    segment.routes={{0,0,{}}};

    const auto prepared=segment.compile(8000);
    auto renderer=std::make_unique<engine::Renderer>();
    NoteSink midi;
    renderer->setMidiSink(&midi);
    renderer->setPlan(prepared);
    renderer->start(0,true);
    auto prelude=output(*renderer,5000);
    check(prelude[0]>0.01f&&prelude[4000]>0.01f&&prelude.back()>0.01f&&renderer->dlsFrames()==1500,
        "The pickup did not use the initial Band, transpose and sampler route");
    const auto preparing=renderer->transportPosition();
    check(preparing.active()&&preparing.tick==0&&preparing.elapsed==0&&preparing.offset==0,
        "The pickup advanced the body clock");
    auto body=output(*renderer,65000);
    check(body.front()>0.01f&&body[500]==0&&body[4000]>0.01f&&body[63999]==0,
        "The body boundary cut a held pickup or changed the score's audio positions");
    const std::array expected{
        std::tuple{0,0x90,69},std::tuple{500,0x80,69},std::tuple{4000,0x90,75},std::tuple{4500,0x80,75},
        std::tuple{4500,0x90,67},std::tuple{5500,0x80,67},std::tuple{9000,0x90,62},std::tuple{9995,0x80,62}};
    check(midi.count==expected.size(),"Prepared start sent an unexpected note or retriggered a held note at zero");
    for(std::size_t i=0;i<midi.count;++i){
        const auto& [message,frame]=midi.notes[i];
        check(std::tuple{frame+(i<5?0:5000),int(message.status),int(message.data1)}==expected[i],
            "Prepared MIDI note times or pitches differ from the score");
    }
    const auto end=renderer->transportPosition();
    check(end.phase==engine::TransportPhase::ended&&end.elapsed==8&&end.offset==8&&end.tick==12288,
        "Prepared start changed the natural end");

    auto extended=segment;
    extended.patternTailNotes={4};
    renderer->setPlan(extended.compile(8000));
    renderer->start();
    output(*renderer,64000);
    const auto tail=output(*renderer,2100);
    check(tail[1999]==0&&tail[2000]>0.01f&&renderer->playing(),
        "A Pattern tail did not play at its authored time after the Segment");
    const auto duringTail=renderer->transportPosition();
    check(duringTail.tick==12288&&duringTail.elapsed==8&&duringTail.offset==8,
        "A Pattern tail extended the displayed Segment clock");
    output(*renderer,1000);
    check(renderer->transportPosition().phase==engine::TransportPhase::ended,
        "The Pattern tail did not finish naturally");
    renderer->setPlan(prepared);

    midi.count=0;
    renderer->start(0,true);
    output(*renderer,160);
    renderer->stopAt(engine::StopMode::measure);
    check(energy(output(*renderer,11000))==0&&midi.count==1&&renderer->activeVoices()==0&&
        renderer->transportPosition().phase==engine::TransportPhase::stopped,
        "Stop during a pickup allowed the remaining notes or a held voice through");
    renderer->start(0,true);
    output(*renderer,5000);
    renderer->stopAt(engine::StopMode::measure);
    check(energy(output(*renderer,5500))==0&&renderer->position()==0&&
        renderer->transportPosition().phase==engine::TransportPhase::stopped,
        "A stop between the final pickup sample and the first body sample allowed the score through");
    midi.count=0;
    renderer->start();
    output(*renderer,6000);
    check(midi.count==4&&midi.notes[0].frame==0&&midi.notes[0].message.data1==67&&midi.notes[2].frame==4000,
        "Ordinary start did not preserve the clipped score-zero note");

    auto quick=segment;
    quick.pickupNotes.clear();
    midi.count=0;
    renderer->setPlan(quick.compile(8000));
    renderer->start(0,true);
    output(*renderer,6000);
    check(midi.count==4&&midi.notes[0].frame==0&&midi.notes[2].frame==4000,
        "Quick Response scheduled negative-time notes");

    midi.count=0;
    renderer->setPlan(prepared);
    renderer->start(4000,true);
    output(*renderer,1500);
    check(midi.count==2&&midi.notes[0].frame==0&&midi.notes[0].message.data1==62&&renderer->position()==5500,
        "A nonzero Start used the pickup");

    segment.settings.repeats=1;
    midi.count=0;
    renderer->setPlan(segment.compile(8000));
    renderer->start(0,true);
    output(*renderer,134000);
    check(midi.count==12&&midi.notes[8].frame==69000&&midi.notes[8].message.data1==67&&
        renderer->completedLoops()==1&&renderer->transportPosition().elapsed==16,
        "A repeat replayed the lead-in or changed body timing");

    midi.count=0;
    renderer->setPlan(prepared);
    renderer->start(0,true);
    output(*renderer,4510);
    renderer->publishPlan(prepared,true);
    auto resumed=output(*renderer,990);
    check(resumed.front()>0.01f&&resumed[489]>0.01f&&resumed[989]>0.01f&&renderer->position()==500,
        "Publishing a compatible plan during the pickup lost the held voice or moved the body clock");

    segment.settings.repeats=0;
    segment.settings.countInBars=1;
    midi.count=0;
    renderer->setPlan(segment.compile(8000));
    renderer->start(0,true);
    output(*renderer,21501);
    check(midi.count==6&&midi.notes[0].frame==16000&&midi.notes[5].frame==21500&&renderer->position()==501,
        "The pickup did not follow the count-in");
}
constexpr double launchRate=8000;
engine::RenderPlan launchPlan(float pcm,music::Tick ticks=6144,engine::PlaybackSettings settings={}){
    engine::WaveClip clip;
    clip.left=std::make_shared<const std::vector<float>>(64,pcm);
    clip.right=std::make_shared<const std::vector<float>>(64,-pcm);
    clip.sampleRate=launchRate;
    clip.clockTime=false;
    clip.duration=ticks;
    clip.loopLength=64;
    return engine::RenderPlan::compile({},music::TempoMap{},ticks,launchRate,{}, {},settings,{}, {clip});
}
struct LaunchMixer {
    engine::Renderer primary;
    engine::SecondaryBank secondary;
    bool traced;
    engine::PerformanceMidiSink* midi=nullptr;
    std::uint64_t rendered=0;
    explicit LaunchMixer(bool useTrace=false):traced(useTrace){secondary.reset(launchRate);}
    std::vector<float> block(int frames){
        std::vector<float> samples(static_cast<std::size_t>(frames));
        std::vector<engine::PerformanceParameters> trace(traced?samples.size():0);
        engine::LaunchBoundaries clock;
        audioThread=true;
        primary.render(samples.data(),nullptr,frames,{},&clock,nullptr,
            {.outputParameters=trace,.outputFrameBase=rendered,.performanceMidi=midi});
        secondary.mix(samples.data(),nullptr,frames,clock,{},trace,rendered,midi);
        audioThread=false;
        rendered+=static_cast<std::uint64_t>(frames);
        return samples;
    }
};
void secondary(){
    using engine::LaunchBoundary;using engine::LaunchPhase;
    LaunchMixer mixer;
    mixer.primary.setPlan(launchPlan(.25f));
    mixer.primary.start();
    const auto primary=mixer.block(133).back();
    check(primary>0,"Primary PCM was silent");
    mixer.secondary.launch(0,launchPlan(-.5f),0,LaunchBoundary::beat,1);
    const auto before=mixer.block(3790);
    check(std::all_of(before.begin(),before.end(),[&](float s){return s==primary;})
        &&mixer.secondary.status(0).launch.phase==LaunchPhase::waiting,"Secondary sounded before next beat");
    const auto boundary=mixer.block(271);
    check(boundary[76]==primary&&boundary[77]<0&&mixer.secondary.status(0).playing,"Secondary missed exact beat frame 4000");
    const auto secondaryAt=mixer.secondary.status(0).position;
    mixer.primary.stop(true);
    check(mixer.block(211).back()<boundary[77]&&!mixer.primary.playing()
        &&mixer.secondary.status(0).position>secondaryAt,"Stopping Primary interrupted Secondary");
    mixer.secondary.launch(1,launchPlan(.25f),0,LaunchBoundary::immediate,2);
    check(mixer.block(32).back()==boundary[77]&&mixer.secondary.status(1).playing,"Secondary without Primary did not start immediately");
    mixer.secondary.stop(0,true);
    check(mixer.block(32).back()==primary&&mixer.secondary.status(1).playing,"Stopping one Secondary interrupted another");
    mixer.primary.start();
    mixer.block(32);
    mixer.secondary.stop(1,true);
    check(mixer.block(32).back()==primary&&mixer.primary.playing(),"Stopping Secondary interrupted Primary");
    mixer.secondary.stopAll(true);
    mixer.secondary.launch(2,launchPlan(-.5f),0,LaunchBoundary::immediate,3);
    check(mixer.block(32).back()<0&&mixer.secondary.status(2).playing,"Panic on an idle slot blocked a later launch");
    check(audioAllocations.load()==0&&audioDeletions.load()==0,"Secondary mix allocated or freed plan memory");

    engine::PlaybackSettings meter;
    meter.meters={{0,3,8,3}};
    mixer.primary.setPlan(launchPlan(.25f,6144,meter));
    mixer.primary.start();mixer.block(17);
    mixer.secondary.stopAll(true);
    mixer.secondary.launch(3,launchPlan(-.5f),0,LaunchBoundary::measure,4);
    const auto bar=mixer.block(6200);
    check(bar[5982]==primary&&bar[5983]<0,"Secondary ignored the host's 3/8 measure");

    mixer.secondary.stopAll(true);mixer.block(1);
    mixer.primary.setPlan(launchPlan(.25f));mixer.primary.start();
    mixer.secondary.launch(0,launchPlan(-.5f),0,LaunchBoundary::immediate,5);
    mixer.secondary.launch(1,launchPlan(.25f),0,LaunchBoundary::immediate,6);
    mixer.block(133);
    mixer.secondary.stopAt(0,engine::StopMode::beat);
    mixer.block(3867);
    check(mixer.secondary.status(0).active,"Secondary boundary stop acted before the beat");
    mixer.block(1);
    check(!mixer.secondary.status(0).active&&mixer.secondary.status(0).position==768&&mixer.secondary.status(1).active,
        "Secondary boundary stop missed the beat or stopped another slot");
    mixer.secondary.launch(2,launchPlan(-.5f),0,LaunchBoundary::measure,7);
    mixer.primary.stopAt(engine::StopMode::measure,true);
    mixer.block(11999);
    check(mixer.primary.clockRunning()&&mixer.secondary.status(1).active&&
        mixer.secondary.status(2).launch.phase==LaunchPhase::waiting,"Primary boundary stop stopped followers too early");
    mixer.block(1);
    check(!mixer.primary.clockRunning()&&!mixer.secondary.status(1).active&&mixer.secondary.status(1).position==3072&&
        mixer.secondary.status(2).launch.phase==LaunchPhase::cancelled,"Primary boundary stop failed to stop or cancel followers on the same frame");

    mixer.primary.setPlan(launchPlan(.25f,6144,meter));mixer.primary.start();
    mixer.secondary.launch(0,launchPlan(-.5f),0,LaunchBoundary::immediate,8);
    mixer.block(17);
    mixer.secondary.stopAt(0,engine::StopMode::measure);
    mixer.block(5983);
    check(mixer.secondary.status(0).active,"Secondary missed the wait for a different Primary meter");
    mixer.block(1);
    check(mixer.primary.clockRunning()&&!mixer.secondary.status(0).active&&mixer.secondary.status(0).position==1152,
        "Secondary stop used its own 4/4 instead of the Primary's 3/8");

    LaunchMixer prepared(true);
    prepared.primary.setPlan(launchPlan(.25f));prepared.primary.start();
    const auto host=prepared.block(133).back();
    const auto earliest=prepared.rendered+8000;
    prepared.secondary.launch(0,launchPlan(-.5f),0,LaunchBoundary::beat,9,{},earliest);
    const auto waiting=prepared.block(8001);
    check(std::all_of(waiting.begin(),waiting.end(),[&](float sample){return sample==host;})&&
        prepared.secondary.status(0).launch.phase==LaunchPhase::waiting,"Prepare Time allowed a beat before the deadline");
    const auto started=prepared.block(3867);
    check(started[3865]==host&&started[3866]<0&&prepared.secondary.status(0).active,
        "Prepared Secondary did not start on the first eligible beat");
    prepared.primary.stopAt(engine::StopMode::immediate,true);
    prepared.secondary.launch(1,launchPlan(.25f),0,LaunchBoundary::beat,10,{},prepared.rendered+8000);
    prepared.block(1);
    check(prepared.secondary.status(1).launch.phase==LaunchPhase::cancelled,"Full Stop left a prepared launch pending");

    LaunchMixer solo(true);
    solo.secondary.launch(2,launchPlan(.5f),0,LaunchBoundary::immediate,11,{},17);
    const auto standalone=solo.block(18);
    check(standalone[16]==0&&standalone[17]>0&&solo.secondary.status(2).active,
        "Standalone Prepare Time missed its output frame");
    check(audioAllocations.load()==0&&audioDeletions.load()==0,"Secondary boundary stop allocated or freed plan memory");
}
struct OffsetSink final:engine::MidiSink {
    std::array<int,8> resets{};
    std::size_t used=0;
    void send(music::MidiMessage,int) noexcept override{}
    void reset(int at) noexcept override{if(used<resets.size())resets[used++]=at;}
    void input(const engine::LiveMidi&,music::Tick,std::uint64_t,bool,int) noexcept override{}
    void boundary(engine::MidiBoundary,music::Tick,music::Tick,std::uint64_t,int) noexcept override{}
};
void transition(){
    using engine::LaunchBoundary;using engine::LaunchPhase;
    engine::Renderer renderer;
    OffsetSink sink;
    renderer.setPlan(launchPlan(.25f));
    renderer.setMidiSink(&sink);
    renderer.start();const auto primary=output(renderer,133).back();
    auto target=launchPlan(.5f);
    renderer.queueLaunch(std::move(target),4000,LaunchBoundary::measure,1,false,launchPlan(-.5f,384));
    check(output(renderer,1000).back()==primary&&renderer.launchStatus().phase==LaunchPhase::waiting,"Transition switched before the requested measure");
    renderer.publishPlan(launchPlan(.25f),true);
    output(renderer,1000);renderer.collectRetired();
    const auto samples=output(renderer,16000);
    constexpr int start=16000-2133,end=start+2000;
    check(samples[start-1]==primary&&samples[start]<0&&samples[end-1]<0&&samples[end]>primary,"Bridge/destination did not switch at exact callback offsets");
    const auto switched=renderer.launchStatus();
    check(switched.phase==LaunchPhase::started&&renderer.position()==4000+16000-end,"Destination did not use its saved Start");
    check(switched.sourceTick==3072,"Transition lost the source position while playing the bridge");
    for(const int at:{start,end})
        check(std::find(sink.resets.begin(),sink.resets.begin()+static_cast<std::ptrdiff_t>(sink.used),at)!=sink.resets.begin()+static_cast<std::ptrdiff_t>(sink.used),"Primary MIDI reset missed a transition sample offset");

    engine::PlaybackSettings repeat;repeat.loopStart=384;repeat.loopEnd=768;repeat.repeats=2;
    renderer.setPlan(launchPlan(.25f,1536,repeat));renderer.start();output(renderer,37);
    renderer.queueLaunch(launchPlan(-.5f),0,LaunchBoundary::end,2);
    const auto afterLoops=output(renderer,12100);
    check(afterLoops[12000-38]==primary&&afterLoops[12000-37]<0,"Segment End used a loop seam or waited beyond the final pass");

    renderer.setPlan(launchPlan(.25f,384));renderer.start();output(renderer,41);
    renderer.queueLaunch(launchPlan(-.5f),0,LaunchBoundary::measure,3);
    const auto natural=output(renderer,2000);
    check(natural[1958]==primary&&natural[1959]<0,"Measure Transition failed to fall back to natural end");

    engine::SegmentPlayback pickup;
    pickup.length=6144;
    pickup.notes={{-960,96,2,67,100},{-192,96,2,73,100},{-96,192,2,65,100},{768,191,2,60,100}};
    pickup.pickupNotes={0,1,2};
    pickup.midi={{0,{2,0xc0,0,0},0}};
    NoteSink notes;
    renderer.setMidiSink(&notes);
    renderer.setPlan(launchPlan(.25f));renderer.start();
    const auto source=output(renderer,12000).back();
    renderer.queueLaunch(pickup.compile(launchRate),0,LaunchBoundary::measure,4,false,{},{},{},0,true);
    std::vector<float> lead(4000);
    audioThread=true;
    renderer.render(lead.data(),nullptr,static_cast<int>(lead.size()));
    audioThread=false;
    check(renderer.launchStatus().phase==LaunchPhase::waiting&&renderer.position()==16000,
        "Quick Response lead-in moved the Primary boundary");
    check(std::all_of(lead.begin(),lead.begin()+1000,[&](float sample){return sample==source;})&&
        std::any_of(lead.begin()+1001,lead.end(),[&](float sample){return sample!=source;}),
        "A reachable pickup failed to mix with the source, or a missed pickup played");
    check(notes.count==3&&notes.notes[0].frame==3000&&notes.notes[0].message.data1==73&&
        notes.notes[1].frame==3500&&notes.notes[1].message.status==0x80&&notes.notes[2].message.data1==65,
        "Quick Response did not emit the reachable pickup onsets and releases");
    const auto entry=output(renderer,5001);
    check(std::abs(entry.front())>1e-4&&renderer.launchStatus().sourceTick==3072&&
        notes.notes[notes.count-2].frame==4000&&notes.notes[notes.count-2].message.data1==60,
        "The held pickup or destination body missed its scheduled boundary");

    notes.count=0;
    renderer.setPlan(launchPlan(.25f));renderer.start();output(renderer,12000);
    renderer.queueLaunch(pickup.compile(launchRate),0,LaunchBoundary::measure,5,false,{},{},{},0,true);
    output(renderer,3751);
    renderer.stopLaunch(5);
    const auto cancelled=output(renderer,300);
    check(renderer.launchStatus().phase==LaunchPhase::cancelled&&renderer.clockRunning()&&
        std::all_of(cancelled.begin(),cancelled.end(),[&](float sample){return sample==source;})&&
        notes.count==4&&notes.notes[3].message.status==0x80&&notes.notes[3].message.data1==65,
        "Cancelling a waiting Transition leaked its pickup or stopped the source");

    notes.count=0;
    renderer.setPlan(launchPlan(.25f,12288));renderer.start();
    std::array<float,28000> playback{};
    engine::RenderTiming timing;
    timing.outputFrameBase=0;
    renderer.render(playback.data(),nullptr,28000,{},{},{},timing);
    renderer.queueLaunch(pickup.compile(launchRate),0,LaunchBoundary::measure,6,false,{},{},{},36000,true);
    timing.outputFrameBase=28000;
    audioThread=true;
    renderer.render(playback.data(),nullptr,20000,{},{},{},timing);
    audioThread=false;
    check(renderer.launchStatus().phase==LaunchPhase::waiting&&renderer.position()==48000&&
        std::all_of(playback.begin(),playback.begin()+15000,[&](float sample){return sample==source;})&&
        playback[15001]!=source&&playback[19001]!=source,
        "After Prepare Time switched at the first measure or played a pickup for it");
    check(notes.count==5&&notes.notes[0].frame==15000&&notes.notes[0].message.data1==67&&
        notes.notes[2].frame==19000&&notes.notes[2].message.data1==73,
        "After Prepare Time failed to schedule both pickups against the eligible measure");
    timing.outputFrameBase=48000;
    renderer.render(playback.data(),nullptr,4001,{},{},{},timing);
    check(renderer.launchStatus().sourceTick==9216&&renderer.position()==4001&&
        notes.notes[notes.count-1].frame==4000&&notes.notes[notes.count-1].message.data1==60,
        "After Prepare Time missed the eligible boundary or moved the destination body");

    notes.count=0;
    renderer.setPlan(launchPlan(.25f,12288));renderer.start();
    timing.outputFrameBase=0;
    renderer.render(playback.data(),nullptr,28000,{},{},{},timing);
    renderer.queueLaunch(pickup.compile(launchRate),0,LaunchBoundary::immediate,7,false,{},{},{},36000,true);
    timing.outputFrameBase=28000;
    audioThread=true;
    renderer.render(playback.data(),nullptr,12001,{},{},{},timing);
    audioThread=false;
    check(std::all_of(playback.begin(),playback.begin()+3000,[&](float sample){return sample==source;})&&
        playback[3001]!=source&&playback[7001]!=source&&std::abs(playback[8000])>1e-4,
        "Prepared Immediate did not mix both pickups or carry the held note into the body");
    check(renderer.launchStatus().sourceTick==6912&&renderer.position()==4001&&notes.count==8&&
        notes.notes[0].frame==3000&&notes.notes[0].message.data1==67&&
        notes.notes[2].frame==7000&&notes.notes[2].message.data1==73&&
        notes.notes[7].frame==12000&&notes.notes[7].message.data1==60,
        "Prepared Immediate missed its output deadline or the relative note offsets");

    notes.count=0;
    renderer.setPlan(launchPlan(.25f,12288));renderer.start();
    timing.outputFrameBase=0;
    renderer.render(playback.data(),nullptr,28000,{},{},{},timing);
    renderer.queueLaunch(pickup.compile(launchRate),0,LaunchBoundary::immediate,8,false,{},{},{},36000,true);
    timing.outputFrameBase=28000;
    renderer.render(playback.data(),nullptr,7751,{},{},{},timing);
    renderer.stop(true);
    const auto stopped=output(renderer,4500);
    check(renderer.launchStatus().phase==LaunchPhase::cancelled&&!renderer.clockRunning()&&energy(stopped)==0&&
        notes.count==6&&notes.notes[5].message.status==0x80&&notes.notes[5].message.data1==65,
        "Stop during the Prepared Immediate lead-in left a note or destination running");

    notes.count=0;
    renderer.setPlan(launchPlan(.25f,12288));renderer.start();
    timing.outputFrameBase=0;
    renderer.render(playback.data(),nullptr,28000,{},{},{},timing);
    renderer.queueLaunch(pickup.compile(launchRate),0,LaunchBoundary::immediate,9,false,{},{},{},31000,true);
    timing.outputFrameBase=28000;
    renderer.render(playback.data(),nullptr,5001,{},{},{},timing);
    check(renderer.launchStatus().phase==LaunchPhase::started&&renderer.position()==1&&
        notes.notes[0].frame==0&&notes.notes[0].message.data1==67,
        "A late publication clipped the first pickup instead of retaining the full lead-in");
    check(audioAllocations.load()==0&&audioDeletions.load()==0,"Transition pickups allocated or freed callback memory");
}
void primaryQueue(){
    using engine::LaunchBoundary;using engine::LaunchPhase;
    engine::Renderer renderer;
    engine::PlaybackSettings repeat;
    repeat.loopEnd=768;repeat.repeats=1;
    renderer.setPlan(launchPlan(.25f,768,repeat));
    renderer.start();
    const auto primary=output(renderer,37).back();
    const auto first=renderer.queuePrimary(launchPlan(.5f,768),2000,1);
    const auto second=renderer.queuePrimary(launchPlan(.75f,768),0,2,launchPlan(-.5f,384));
    check(output(renderer,7963).back()==primary&&first->status().phase==LaunchPhase::waiting&&
        second->status().phase==LaunchPhase::waiting,"Primary Queue cut into the finite loop");
    const auto firstAudio=output(renderer,2000);
    check(firstAudio.front()>primary&&firstAudio.back()==firstAudio.front()&&
        first->status().phase==LaunchPhase::started&&second->status().phase==LaunchPhase::waiting,
        "First cue missed the natural end or lost its authored start");
    const auto bridge=output(renderer,2000);
    check(bridge.front()<0&&bridge.back()==bridge.front()&&second->status().phase==LaunchPhase::bridge,
        "Second cue did not play its bridge after the first cue");
    const auto destination=output(renderer,1);
    check(destination.front()>firstAudio.front()&&second->status().phase==LaunchPhase::started&&
        std::abs(renderer.transportPosition().elapsed-12001.0/launchRate)<1e-9,
        "Queue or bridge restarted the transport clock or missed the destination");

    repeat.repeats=UINT32_MAX;
    renderer.setPlan(launchPlan(.25f,768,repeat));renderer.start();output(renderer,1);
    const auto waiting=renderer.queuePrimary(launchPlan(-.5f),0,3);
    const auto alsoWaiting=renderer.queuePrimary(launchPlan(-.5f),0,4);
    check(output(renderer,12000).back()==primary&&waiting->status().phase==LaunchPhase::waiting&&
        alsoWaiting->status().phase==LaunchPhase::waiting,"A cue started during an infinite loop");
    renderer.stopAt(engine::StopMode::beat);
    check(output(renderer,8000).back()==0&&waiting->status().phase==LaunchPhase::cancelled&&
        alsoWaiting->status().phase==LaunchPhase::cancelled,"Boundary Stop left Primary cues pending");
    const auto afterStop=renderer.queuePrimary(launchPlan(-.5f),0,5);
    check(output(renderer,1).front()==0&&afterStop->status().phase==LaunchPhase::cancelled,
        "A late cue restarted an explicitly stopped transport");

    renderer.setPlan(launchPlan(.25f));renderer.start();output(renderer,1);
    const auto older=renderer.queuePrimary(launchPlan(-.5f),0,6);
    renderer.queueLaunch(launchPlan(.5f,768),0,LaunchBoundary::immediate,7);
    const auto newer=renderer.queuePrimary(launchPlan(-.25f),0,8);
    check(output(renderer,4000).back()>primary&&renderer.launchStatus().phase==LaunchPhase::started&&
        older->status().phase==LaunchPhase::cancelled&&newer->status().phase==LaunchPhase::waiting,
        "Boundary replacement did not cancel only the older reservations");
    check(output(renderer,1).back()<0&&newer->status().phase==LaunchPhase::started,
        "A cue submitted after the direct launch was lost");

    auto host=launchPlan(.25f,1);host.sourceKey="Host";
    renderer.setPlan(std::move(host));renderer.start();output(renderer,1);
    std::array<std::shared_ptr<const engine::PrimaryQueueStatus>,engine::Renderer::primaryQueueCapacity> full;
    for(std::size_t i=0;i<full.size();++i){
        auto cue=launchPlan(.5f,1);cue.sourceKey="Cue "+std::to_string(i);
        full[i]=renderer.queuePrimary(std::move(cue),0,9+i);
    }
    bool overflow=false;
    try{renderer.queuePrimary(launchPlan(.25f),0,20);}catch(const std::runtime_error&){overflow=true;}
    check(overflow,"The full Primary Queue accepted another cue");
    std::array<float,64> samples{};
    std::array<engine::PerformanceParameters,64> trace{};
    audioThread=true;
    renderer.render(samples.data(),nullptr,static_cast<int>(samples.size()),{},nullptr,nullptr,{.outputParameters=trace});
    audioThread=false;
    renderer.collectRetired();
    check(trace.front().transport.plan&&trace.front().transport.plan->sourceKey=="Host","Queue trace lost the original Primary");
    const auto cueFrames=static_cast<std::size_t>(launchPlan(.5f,1).length);
    for(std::size_t i=0;i<full.size();++i){
        const auto* cue=trace[(i+1)*cueFrames-1].transport.plan;
        check(cue&&cue->sourceKey=="Cue "+std::to_string(i)&&full[i]->status().phase==LaunchPhase::started,
            "Queue trace lost a cue crossing the same block");
    }
    check(audioAllocations.load()==0&&audioDeletions.load()==0,"Primary Queue allocated or reclaimed plans in the callback");
    output(renderer,1);renderer.collectRetired();

    renderer.setPlan(launchPlan(.25f));renderer.start();output(renderer,1);
    const auto reset=renderer.queuePrimary(launchPlan(-.5f),0,21);
    renderer.setPlan(launchPlan(.25f));
    check(reset->status().phase==LaunchPhase::cancelled,"Device plan reset left a cue waiting");

    // Pause while applying a publication. A newer cue cancelled by Stop must
    // not make a still-unread publication eligible for retirement.
    struct PausedReset final:engine::MidiSink {
        std::binary_semaphore entered{0},resume{0};
        bool armed=true;
        void send(music::MidiMessage,int) noexcept override{}
        void reset(int) noexcept override{
            if(!armed)return;
            armed=false;entered.release();resume.acquire();
        }
        void input(const engine::LiveMidi&,music::Tick,std::uint64_t,bool,int) noexcept override{}
        void boundary(engine::MidiBoundary,music::Tick,music::Tick,std::uint64_t,int) noexcept override{}
    } sink;
    renderer.start();output(renderer,1);
    renderer.setMidiSink(&sink);
    renderer.publishPlan(launchPlan(.25f),true);
    renderer.stop(true);
    std::thread callback([&]{float sample;renderer.render(&sample,nullptr,1);});
    const auto paused=sink.entered.try_acquire_for(std::chrono::seconds(5));
    std::shared_ptr<const engine::PrimaryQueueStatus> interrupted;
    if(paused){
        renderer.publishPlan(launchPlan(.75f),false);
        interrupted=renderer.queuePrimary(launchPlan(-.5f),0,22);
    }
    sink.resume.release();callback.join();
    check(paused&&interrupted->status().phase==LaunchPhase::cancelled,"Stop did not cancel a cue published during a block");
    renderer.collectRetired();
    renderer.start();
    check(output(renderer,1).front()>primary,"Cancelling a cue retired a pending render plan");
}
void cancelLaunch(){
    using engine::LaunchBoundary;using engine::LaunchPhase;
    LaunchMixer mixer;
    mixer.primary.setPlan(launchPlan(.25f));
    mixer.primary.start();mixer.block(97);
    mixer.secondary.launch(0,launchPlan(-.5f),0,LaunchBoundary::end,1);
    mixer.block(97);
    mixer.primary.stop(true);
    check(mixer.block(8010).back()==0&&mixer.secondary.status(0).launch.phase==LaunchPhase::cancelled,"Losing Primary clock triggered a queued Secondary");
    mixer.primary.start();mixer.block(97);
    mixer.secondary.launch(0,launchPlan(-.5f),0,LaunchBoundary::beat,5);
    mixer.primary.stop(true);
    check(mixer.block(32).back()==0&&mixer.secondary.status(0).launch.phase==LaunchPhase::cancelled,
        "Stopping Primary in the launch callback started a quantised Secondary");
    mixer.primary.start();mixer.block(97);
    mixer.secondary.launch(0,launchPlan(-.5f),0,LaunchBoundary::beat,2);
    mixer.secondary.stop(0,true);
    check(mixer.block(4100).back()>0&&mixer.secondary.status(0).launch.phase==LaunchPhase::cancelled,"Stopping a queued Secondary started it later");
    mixer.primary.queueLaunch(launchPlan(-.25f),0,LaunchBoundary::measure,3);
    mixer.block(97);
    mixer.primary.stop(true);
    check(mixer.block(128).back()==0&&mixer.primary.launchStatus().phase==LaunchPhase::cancelled,"Stop did not cancel a waiting Transition");
    mixer.primary.start();mixer.block(97);
    mixer.primary.queueLaunch(launchPlan(.5f),0,LaunchBoundary::immediate,4,false,launchPlan(-.5f,768));
    check(mixer.block(97).back()<0&&mixer.primary.launchStatus().phase==LaunchPhase::bridge,"Immediate bridge was not active");
    mixer.primary.stop(true);
    check(mixer.block(4100).back()==0&&mixer.primary.launchStatus().phase==LaunchPhase::cancelled,"Stopping bridge unexpectedly played the destination");

    mixer.primary.start();mixer.block(97);
    mixer.primary.queueLaunch(launchPlan(-.5f),0,LaunchBoundary::beat,6);
    mixer.primary.stopLaunch(6);
    check(mixer.block(4100).back()>0&&mixer.primary.playing()&&mixer.primary.launchStatus().phase==LaunchPhase::cancelled,
        "Stopping a queued Script Primary stopped the current Primary");
    mixer.primary.queueLaunch(launchPlan(.5f),0,LaunchBoundary::immediate,7);
    mixer.secondary.launch(0,launchPlan(-.25f),0,LaunchBoundary::immediate,8);
    check(mixer.block(97).back()>0&&mixer.secondary.status(0).playing,"Script Primary and Secondary did not coexist");
    mixer.primary.stopLaunch(6);
    check(mixer.block(97).back()>0&&mixer.primary.playing(),"A stale Script token stopped another Primary");
    mixer.primary.stopLaunch(7);
    check(mixer.block(3000).back()<0&&!mixer.primary.playing()&&mixer.secondary.status(0).playing,
        "Stopping an active Script Primary interrupted its Secondary");

    engine::SegmentPlayback source;
    source.length=1536;
    source.waves=launchPlan(.25f,source.length).waves;
    source.playMarkers={384};
    source.settings.loopEnd=768;
    source.settings.repeats=1;
    engine::Renderer renderer;
    renderer.setPlan(launchPlan(.25f));
    for(const bool transportStop:{false,true}){
        renderer.queueLaunch(source.compile(launchRate),0,LaunchBoundary::immediate,9);
        check(output(renderer,2050).back()>0,"Script source did not pass its first Marker");
        renderer.queueLaunch(launchPlan(-.5f),0,LaunchBoundary::playMarker,10,false,{},{},{},0,false,{},true);
        renderer.stopLaunch(9);
        const auto gap=output(renderer,3949);
        check(std::all_of(gap.end()-256,gap.end(),[](float sample){return sample==0;})&&
            !renderer.clockRunning()&&renderer.launchStatus().phase==LaunchPhase::waiting,
            "Source Stop did not leave the independent Ending waiting at the wrapped Marker");
        if(transportStop)renderer.stop(true);
        const auto edge=output(renderer,2);
        check(edge.front()==0&&(transportStop?edge.back()==0:edge.back()<0)&&
            renderer.launchStatus().phase==(transportStop?LaunchPhase::cancelled:LaunchPhase::started),
            "Independent Ending ignored the wrapped Marker or the explicit transport Stop");
    }
    source.playMarkers.clear();
    renderer.queueLaunch(source.compile(launchRate),0,LaunchBoundary::immediate,11);
    output(renderer,1);
    renderer.queueLaunch(launchPlan(-.5f),0,LaunchBoundary::playMarker,12,false,{},{},{},0,false,{},true);
    renderer.stopLaunch(11);
    check(output(renderer,256).back()==0&&renderer.launchStatus().phase==LaunchPhase::cancelled,
        "Independent Ending launched without a source Marker");
}
void tempoModifierBounds() {
    engine::SegmentPlayback score;
    score.length=1536;
    score.tempos={{0,120}};
    score.notes={{0,1536,0,69,100}};
    engine::Renderer renderer;
    for(const auto [speed,frames]:{std::pair{.01,25000},std::pair{100.0,80}}){
        score.settings.speed=speed;
        const auto start=speed<1?std::optional<music::Tick>{1488}:std::nullopt;
        auto plan=score.compile(8000);
        const auto position=score.playbackStart(start,8000);
        check(plan.length-position==frames,"Tempo Modifier produced an incorrect duration or start frame");
        renderer.setPlan(std::move(plan));
        renderer.start(position);
        const auto sound=output(renderer,frames+1);
        const auto ended=renderer.transportPosition();
        check(energy(sound)>.01&&ended.phase==engine::TransportPhase::ended&&ended.elapsed==frames/8000.0,
            "Playback did not sound and end at the Tempo Modifier limit");
        check(renderer.currentTempo()==120*speed&&renderer.unmodifiedTempo()==120,
            "Tempo Modifier limit changed the source tempo or lost the effective tempo");
    }
}
void inheritedPrimaryTempo() {
    constexpr double rate=8000;
    engine::SegmentPlayback prime;
    prime.length=1536;
    prime.tempos={{0,90},{768,60}};
    prime.settings.speed=1.5;
    engine::Renderer renderer;
    renderer.setPlan(prime.compile(rate));
    output(renderer,32);
    check(renderer.lastPrimaryTempo()==120,"Preparing an idle Primary changed the performance tempo");
    renderer.start();
    output(renderer,10000);
    check(renderer.transportPosition().phase==engine::TransportPhase::ended&&renderer.lastPrimaryTempo()==90,
        "Performance tempo did not retain the last tempo actually played with its modifier");

    engine::SegmentPlayback target;
    target.length=3072;
    target.settings.speed=1.5;
    target.settings.inheritedTempo=renderer.lastPrimaryTempo();
    auto inherited=target.compile(rate);
    check(inherited.tempo.bpmAt(0)==90&&target.playbackStart(1536,rate)==10667,
        "Inherited tempo was scaled twice or skipped when calculating Start");
    renderer.publishPlan(std::move(inherited),false);
    renderer.start();
    output(renderer,8000);
    check(renderer.transportPosition().offset==.75&&renderer.currentTempo()==90&&renderer.lastPrimaryTempo()==90,
        "The inherited clock did not preserve the default score time for Offset");

    target.settings.inheritedTempo=.9;
    check(target.compile(rate).tempo.bpmAt(0)==.9,"An inherited tempo was restricted to the modifier range");
}
void publication() {
    tempoModifierBounds();
    inheritedPrimaryTempo();
    engine::Renderer r;r.setPlan(plan());r.start();output(r,24000);const auto old=r.generation();
    engine::PlaybackSettings s;s.speed=2;r.publishPlan(plan(s),true);const auto sound=output(r,12000);r.collectRetired();
    check(r.playing()&&energy(sound)>1&&r.tick()==1536&&r.position()==24000&&r.generation()>old,"Live speed update lost position or playback");
    check(r.currentTempo()==240&&r.unmodifiedTempo()==120,"Live speed update changed the displayed score tempo");
    const auto timing=r.transportPosition();
    check(timing.elapsed==0.75&&timing.offset==1,"Speed changed the meaning of Elapsed or the score Offset");
    r.stop(true);output(r,1000);r.publishPlan(plan(),true);check(energy(output(r,1000))==0&&!r.playing(),"Stopped plan update unexpectedly sounded chased notes");
    const auto stopped=r.transportPosition();
    check(stopped.phase==engine::TransportPhase::stopped&&stopped.elapsed==timing.elapsed&&stopped.offset==timing.offset,
        "Publishing a plan while stopped replaced the final Transport position");
    r.start();output(r,1000);r.publishPlan(plan(),false);check(energy(output(r,1000))==0&&!r.playing()&&r.tick()==0,"Changing primary did not clear playback");
    s.speed=1;s.repeats=UINT32_MAX;r.setPlan(plan(s));r.start();output(r,192000);r.publishPlan(plan(s),true);output(r,256);
    check(r.playing()&&r.completedLoops()==1&&r.position()==256,"Publication at the exact loop/end block boundary stopped playback");
    r.setPlan(plan());r.start();output(r,12345);
    for(int i=0;i<100;++i){r.publishPlan(plan(),true);output(r,256);}check(r.position()==37945,"Same-tempo edits accumulated tick quantisation drift");
    r.start(12345);output(r,1);s.speed=2;s.repeats=0;r.publishPlan(plan(s),true);output(r,1);check(r.position()==6174,"Speed update discarded fractional musical position");
    engine::Sample shared;shared.sharedPcm=std::make_shared<const std::vector<float>>(1000,.25f);shared.loopLength=1000;
    auto sharedRegion=shared;
    sharedRegion.keyLow=80;
    r.setPlan(engine::RenderPlan::compile({{0,6144,0,69,100}},music::TempoMap{},6144,48000,{shared,sharedRegion}));
    check(r.loadedPcmBytes()==1000*sizeof(float),"Shared Regions counted their PCM twice");
    r.start();
    float sharedOutput[256];audioThread=true;r.render(sharedOutput,nullptr,256);audioThread=false;check(r.sampleFrames()==256,"Shared PCM was not rendered in the allocation audit");
    engine::WaveClip wave;wave.left=std::make_shared<const std::vector<float>>(1000,.25f);wave.right=std::make_shared<const std::vector<float>>(1000,-.125f);wave.loopLength=1000;wave.duration=40000000;
    const auto wavePlan=[&](engine::PlaybackSettings options){return engine::RenderPlan::compile({},music::TempoMap{},6144,48000,{}, {},options, {},{wave});};
    r.publishPlan(wavePlan({}),false);
    check(r.loadedPcmBytes()==1000*sizeof(float),"Pending plan changed the loaded PCM count before the callback");
    audioThread=true;r.render(sharedOutput,nullptr,256);audioThread=false;
    check(r.loadedPcmBytes()==2000*sizeof(float),"Adopted stereo Wave plan did not publish both PCM channels");
    r.setPlan(wavePlan({}));r.start();audioThread=true;r.render(sharedOutput,nullptr,256);audioThread=false;check(r.sampleFrames()==512,"Stereo Wave PCM was not read in the allocation audit");
    shared.pchannel=34;r.setPlan(engine::RenderPlan::compile({},music::TempoMap{},6144,48000,{shared}));const engine::LiveMidi sampledInput{{34,0x90,60,100},0,true};const auto beforeDls=r.dlsFrames();audioThread=true;r.render(sharedOutput,nullptr,256,{&sampledInput,1});audioThread=false;check(r.dlsFrames()>beforeDls,"DLS MIDI monitor was not exercised in the allocation audit");r.panicLive();
    RealtimeSink sink;r.setMidiSink(&sink);
    const engine::LiveMidi live[]{{{34,0x90,72,80},0,true},{{34,0x80,72,23},128,true}};
    std::atomic<bool> finished{false};
    std::thread callback([&]{float samples[256];audioThread=true;while(!finished.load(std::memory_order_acquire))r.render(samples,nullptr,256,live);audioThread=false;});
    for(unsigned i=0;i<500;++i){
        s.speed=i%2?1:2;
        if(i%3==0)r.queueLaunch(wavePlan(s),0,i%2?engine::LaunchBoundary::immediate:engine::LaunchBoundary::beat,i+1,false,plan(s));
        else r.publishPlan(i%2?wavePlan(s):plan(s),true);
        if(i%4==0){
            auto control=wavePlan(s);
            control.controlParameters=true;control.controlTempoStart=0;
            r.queueControl((i/4)%engine::secondarySlotCapacity,std::move(control),0,engine::LaunchBoundary::immediate,
                i+1000,{},engine::LaunchInvalidation::preserve);
        }else if(i%4==1)r.stopControl((i/4)%engine::secondarySlotCapacity,engine::StopMode::immediate);
        if(i%5==0)r.start(1000);if(i%7==0)r.stopAt(engine::StopMode::beat);if(i%9==0)r.panicLive();if(i%11==0)r.chaseMidi();r.collectRetired();
    }
    finished.store(true,std::memory_order_release);callback.join();r.collectRetired();
    check(sink.calls>0,"Realtime MIDI sink was not exercised");
    check(audioAllocations.load()==0&&audioDeletions.load()==0,"Audio callback allocated or destroyed plan memory");
}
void metronome() {
    engine::PlaybackSettings s;s.metronome=true;s.countInBars=1;
    auto p=engine::RenderPlan::compile({},music::TempoMap{},6144,48000,{}, {},s);
    engine::Renderer r;r.setPlan(p);r.start();const auto lead=output(r,96000);
    check(energy(lead)>1&&r.position()==0&&r.playing(),"Count-in advanced song position or was silent");
    check(lead[23999]==0&&lead[47999]==0,"Metronome click did not decay between beats");
    const auto song=output(r,24000);check(energy(song)>1&&r.position()==24000,"Metronome did not continue into song");
    check(r.transportPosition().elapsed==0.5&&r.transportPosition().offset==0.5,"Count-in was included in song time");
    r.stop();check(energy(output(r,1000))==0&&!r.playing(),"Stop left a click running");
    r.start();output(r,1000);
    check(r.transportPosition().phase==engine::TransportPhase::countingIn&&r.transportPosition().elapsed==0,
        "Transport clock advanced during count-in");
    r.stopAt(engine::StopMode::measure);check(energy(output(r,1000))==0&&!r.playing(),"Boundary Stop did not cancel count-in");
    r.setPlan(plan(s));r.start(30000);output(r,1000);r.stop();check(energy(output(r,1000))==0,"Cancelling count-in exposed a chased note tail");
    r.start();output(r,1000);s.metronome=false;r.publishPlan(plan(s),true);output(r,1000);
    check(r.countingIn()&&r.position()==0,"Editing Options during count-in skipped the remaining count");
    s.speed=2;r.publishPlan(plan(s),true);output(r,1000);check(r.countingIn()&&r.position()==0,"Speed update cancelled count-in");

    engine::PlaybackSettings sixEight;
    sixEight.countInBars=1;sixEight.meters={{0,6,8,4}};
    sixEight.metronomeSound={{69,110},{81,55},11};sixEight.voiceLimit=1;
    engine::Sample pcm;pcm.mono.assign(32,.5f);pcm.loopLength=32;pcm.sampleRate=48000;pcm.envelope={0,0,1,.015};
    const auto counted=engine::RenderPlan::compile({{0,768,0,60,127},{0,768,0,64,127}},music::TempoMap{},2304,
        48000,{pcm},{},sixEight);
    r.setPlan(counted);r.start();
    auto meters=std::make_unique<engine::OutputStatus>();
    std::vector<float> countIn(72000);
    audioThread=true;
    r.render(countIn.data(),nullptr,static_cast<int>(countIn.size()),{},nullptr,nullptr,{.outputStatus=meters.get()});
    audioThread=false;
    check(r.position()==0&&r.sampleFrames()==0&&r.transportPosition().elapsed==0,
        "The 6/8 pre-roll advanced the score or started its samples");
    const auto expected=[](double frequency,unsigned velocity,int sample){
        return std::tanh(std::sin(2*std::numbers::pi*frequency*sample/48000)*(1200-sample)/1200*.28*velocity/127*.45);
    };
    for(int beat=0;beat<6;++beat){
        const auto at=static_cast<std::size_t>(beat)*12000;
        check(countIn[at]==0&&std::abs(countIn[at+11]-expected(beat==0?440:880,beat==0?110:55,11))<1e-6&&
            countIn[at+1200]==0&&countIn[at+11999]==0,"Count-in used the wrong beat, note value or velocity");
    }
    std::array<engine::OutputChannelStatus,2> levels{};
    check(meters->read(levels)==0,"Count-in clicks appeared as a score PChannel");
    const auto firstScoreSample=output(r,1)[0];
    check(firstScoreSample>0.01f&&r.position()==1&&r.activeVoices()==1&&r.sampleFrames()==1,
        "The score did not start at the first sample after the count or ignored the voice limit");

    r.setPlan(counted);r.start();output(r,18000);r.stop();
    check(energy(output(r,48000))==0&&!r.playing(),"Immediate Stop during count-in left audio running");
    const auto cancelled=r.transportPosition();
    check(cancelled.phase==engine::TransportPhase::stopped&&cancelled.tick==0&&cancelled.offset==0&&
        cancelled.elapsed==0&&cancelled.cancelledCountInRemaining==1.125,
        "Immediate Stop did not retain the cancelled count-in duration separately from the score position");
    r.start();output(r,1);
    check(r.transportPosition().cancelledCountInRemaining==0,"The next run kept the cancelled count-in duration");

    auto slots=std::make_unique<engine::SecondaryBank>();
    slots->reset(48000);slots->launch(0,counted,0,engine::LaunchBoundary::immediate,1);
    std::vector<float> standalone(72001);
    slots->mix(standalone.data(),nullptr,24000,{});
    check(slots->status(0).countingIn&&slots->status(0).position==0&&slots->sampleFrames()==0,
        "Standalone Secondary did not count before advancing");
    slots->mix(standalone.data()+24000,nullptr,48001,{});
    check(standalone[72000]>0.01f&&slots->sampleFrames()==1,"Standalone Secondary missed its first score sample after count-in");
}
void cues(){
    using engine::LaunchBoundary;using engine::LaunchPhase;
    engine::SegmentPlayback source;
    source.length=1536;
    source.waves=launchPlan(.25f,source.length).waves;
    source.playMarkers={384};
    source.lyrics={{192,"始まり Ω"},{768,"Second"}};
    auto destination=source;
    destination.waves=launchPlan(-.5f,destination.length).waves;
    destination.playMarkers.clear();
    destination.lyrics={{0,"Before entry"},{576,"Entry 🎹"}};
    engine::Renderer renderer;
    renderer.setPlan(source.compile(launchRate));renderer.start();
    output(renderer,999);
    check(!renderer.latestLyric(),"Lyric fired before its physical sample");
    output(renderer,1);
    check(!renderer.latestLyric(),"Lyric fired at the end of the preceding block");
    output(renderer,1);
    check(renderer.latestLyric()&&renderer.latestLyric()->text=="始まり Ω","Lyric missed its physical sample");
    renderer.queueLaunch(destination.compile(launchRate),3000,LaunchBoundary::playMarker,1);
    const auto boundary=output(renderer,1000);
    check(boundary[998]>0&&boundary[999]<0&&renderer.launchStatus().phase==LaunchPhase::started
        &&renderer.position()==3001&&renderer.latestLyric()&&renderer.latestLyric()->text=="Entry 🎹",
        "Marker transition missed its exact sample or fired a Lyric before destination entry");
    renderer.stop(true);output(renderer,1);
    check(!renderer.latestLyric(),"Stop retained the last Lyric");

    LaunchMixer mixer;
    source.settings.loopEnd=768;source.settings.repeats=1;
    mixer.primary.setPlan(source.compile(launchRate));mixer.primary.start();
    mixer.block(2050);
    mixer.secondary.launch(0,destination.compile(launchRate),3000,LaunchBoundary::playMarker,2);
    const auto loop=mixer.block(4000);
    check(loop[3949]>0&&loop[3950]<0&&mixer.primary.completedLoops()==1
        &&mixer.secondary.latestLyric(0)&&mixer.secondary.latestLyric(0)->text=="Entry 🎹",
        "Secondary missed the next Marker across the loop wrap");
    mixer.secondary.stopAll(true);
    mixer.secondary.launch(1,destination.compile(launchRate),3000,LaunchBoundary::playMarker,3);
    mixer.block(6000);
    check(mixer.secondary.status(1).launch.phase==LaunchPhase::cancelled,
        "A missing later Play Marker launched at the Segment end");

    engine::SegmentPlayback sameBeat;
    sameBeat.length=4608;
    sameBeat.lyrics={{3840,"歌詞 A"},{3841,"Lyric B"}};
    renderer.setPlan(sameBeat.compile(48000));renderer.start();
    output(renderer,120000);
    check(!renderer.latestLyric(),"First same-beat Lyric appeared before its frame");
    output(renderer,1);
    check(renderer.latestLyric()&&renderer.latestLyric()->text=="歌詞 A","First same-beat Lyric was skipped");
    output(renderer,30);
    check(renderer.latestLyric()&&renderer.latestLyric()->text=="歌詞 A","Second same-beat Lyric appeared early");
    output(renderer,1);
    check(renderer.latestLyric()&&renderer.latestLyric()->text=="Lyric B","Second same-beat Lyric missed its frame");
    check(audioAllocations.load()==0&&audioDeletions.load()==0,"Cue playback allocated or destroyed data on the callback");
}
void mutes(){
    NoteSink midi;
    engine::SegmentPlayback segment;
    segment.length=3072;
    segment.notes={{0,768,16,60,127},{768,768,16,60,127},{1536,768,16,60,127},{2304,768,16,60,127}};
    engine::Sample source,destination;
    source.pchannel=16;source.sampleRate=launchRate;source.mono.assign(16,.25f);source.loopLength=16;
    source.envelope={0,0,1,0};
    destination=source;destination.pchannel=0;destination.mono.assign(16,.5f);
    segment.samples={source,destination};
    segment.mutes={{768,16,music::mutedChannel},{1536,16,0},{1920,16,16}};
    segment.midi={{1540,{16,0xc0,10,0},0},{1540,{16,0xb0,11,127},0}};
    const auto plan=segment.compile(launchRate);
    check(std::any_of(plan.events.begin(),plan.events.end(),[](const auto& e){return e.midi&&e.midi->status==0xc0&&e.midi->channel==16;})
        &&std::any_of(plan.events.begin(),plan.events.end(),[](const auto& e){return e.midi&&e.midi->status==0xb0&&e.midi->channel==0;}),
        "Band patch and controller did not retain their respective routes");
    engine::Renderer r;r.setMidiSink(&midi);r.setPlan(plan);r.start();
    std::vector<float> pcm(16000);
    audioThread=true;r.render(pcm.data(),nullptr,static_cast<int>(pcm.size()));audioThread=false;
    const auto dry=std::tanh(.25*.3*.70710678*.45),mapped=std::tanh(.5*.3*.70710678*.45);
    const auto close=[](float actual,double expected){return std::abs(actual-expected)<1e-6;};
    check(close(pcm[0],dry)&&close(pcm[3999],dry)&&pcm[4000]==0&&pcm[7999]==0
        &&close(pcm[8000],mapped)&&close(pcm[11999],mapped)&&close(pcm[12000],dry),
        "Mute and remap did not select the expected DLS voice at the exact frame");
    check(midi.count==5&&midi.notes[0].message.channel==16&&midi.notes[1].frame==4000
        &&midi.notes[2].message==music::MidiMessage{0,0x90,60,127}&&midi.notes[2].frame==8000
        &&midi.notes[3].message==music::MidiMessage{0,0x80,60,0}&&midi.notes[3].frame==12000
        &&midi.notes[4].message.channel==16,"MIDI On/Off routing followed the wrong channel across a remap");
    r.start(9000);check(close(output(r,1)[0],mapped),"Seek did not chase a remapped held note");
    r.start(6000);check(output(r,1)[0]==0,"Seek revived a muted note");
    r.stop(true);output(r,1);
    segment.settings.loopStart=768;segment.settings.loopEnd=2304;segment.settings.repeats=1;
    r.setPlan(segment.compile(launchRate));r.start();const auto loop=output(r,20001);
    check(loop[11999]>0&&loop[12000]==0&&loop[15999]==0&&close(loop[16000],mapped)&&r.completedLoops()==1,
        "Loop did not reapply the Mute interval and remap after rewind");

    engine::SegmentPlayback wave;
    wave.length=3072;
    auto clip=launchPlan(.25f).waves.front();clip.time=768;clip.duration=768;clip.pchannel=16;
    wave.waves={clip};wave.mutes={{768,16,music::mutedChannel,1}};
    r.setPlan(wave.compile(launchRate));r.start();check(energy(output(r,12000))==0,"Music-time Wave ignored its Mute Track");
    clip.clockTime=true;clip.time=5000000;clip.duration=5000000;wave.waves={clip};
    r.setPlan(wave.compile(launchRate));r.start();check(energy(output(r,12000))==0,"Clock-time Wave ignored its Mute Track");
    wave.waves[0].groups=2;r.setPlan(wave.compile(launchRate));r.start();
    check(energy(output(r,12000))>1,"Mute leaked into a Wave in another group");
    segment.notes[1].groups=2;segment.mutes[1].target=17;
    segment.mutes.push_back({1536,17,0});
    auto higher=source;higher.pchannel=17;higher.mono.assign(16,.75f);
    segment.samples.push_back(std::move(higher));
    segment.settings={};
    const auto restored=segment.compile(launchRate);
    check(std::count_if(restored.events.begin(),restored.events.end(),[](const auto& e){return e.on&&e.note.channel==16;})==3&&
        std::count_if(restored.events.begin(),restored.events.end(),[](const auto& e){return e.on&&e.note.channel==17;})==1,
        "A higher remap chained through the destination or changed another group's route");
    r.setPlan(restored);r.start();midi.count=0;
    const auto upward=output(r,16000);
    const auto high=std::tanh(.75*.3*.70710678*.45);
    check(close(upward[4000],dry)&&close(upward[8000],high)&&close(upward[10000],high)&&close(upward[12000],dry),
        "The upward remap did not use the destination DLS or moved a held note");
    check(midi.count==7&&midi.notes[4].message==music::MidiMessage{17,0x90,60,127}&&midi.notes[4].frame==8000&&
        midi.notes[5].message==music::MidiMessage{17,0x80,60,0}&&midi.notes[5].frame==12000,
        "Note Off did not use the upward-remapped Note On's PChannel");
    check(audioAllocations.load()==0&&audioDeletions.load()==0,"Mute routing allocated or freed memory in the audio callback");

    auto status=std::make_unique<engine::OutputStatus>();
    constexpr std::uint32_t leftChannel=4,rightChannel=0x100010,lateChannel=2;
    engine::SegmentPlayback audition;
    audition.length=3072;
    audition.notes={{0,384,leftChannel,60,100},{192,384,rightChannel,67,100},{350,192,lateChannel,72,100},
                    {768,768,leftChannel,60,100},{768,768,rightChannel,67,100}};
    audition.midi={{0,{leftChannel,0xb0,10,0}},{0,{rightChannel,0xb0,10,127}}};
    midi.count=0;
    r.setPlan(audition.compile(launchRate));r.start();
    std::array<float,1000> left{},right{};
    std::array<engine::OutputChannelStatus,3> levels{};
    const auto block=[&](int count){
        audioThread=true;
        r.render(left.data(),right.data(),count,{},nullptr,nullptr,
            {.outputStatus=status.get(),.mutedOutputChannels=status->beginBlock()});
        audioThread=false;
    };
    block(1000);
    check(status->read(levels)==1&&levels[0].pchannel==leftChannel&&levels[0].peak>0.01f,
        "Output Status listed a PChannel before its first note");
    block(500);
    check(status->read(levels)==2&&levels[0].peak>0.01f&&levels[1].peak>0.01f&&levels[1].pchannel==rightChannel,
        "Output Status missed an overlapping high PChannel");
    status->toggleMute(leftChannel);
    block(250);
    check(std::abs(left[100])<1e-7f&&std::abs(right[100])>0.01f&&midi.count==3&&
        midi.notes[2].message==music::MidiMessage{leftChannel,0x80,60,0}&&midi.notes[2].frame==0,
        "Mute did not release the held wire note or muted the wrong output");
    check(status->read(levels)==2&&levels[0].blocked&&levels[0].peak==0&&levels[1].peak>0.01f,
        "Muted PChannel still had a level or disappeared");
    status->toggleSolo(leftChannel);
    block(250);
    check(midi.count==4&&midi.notes[3].message==music::MidiMessage{rightChannel,0x80,67,0}&&
        left[100]==0&&right[100]==0,"Solo revived a terminated note or left the other PChannel active");
    check(status->read(levels)==3&&levels[2].pchannel==lateChannel&&levels[2].blocked&&!levels[2].muted&&
        !levels[2].solo&&levels[2].peak==0,"Solo hid a new PChannel or reported a level for its blocked onset");
    status->toggleSolo(leftChannel);
    block(1000);block(1000);block(500);
    check(midi.count==5&&midi.notes[4].message.channel==rightChannel&&std::abs(left[100])<1e-7f&&std::abs(right[100])>0.01f,
        "Leaving solo discarded the manual mute or replayed a muted onset");
    status->toggleMute(leftChannel);
    block(500);
    check(std::abs(left[100])<1e-7f,"Unmuting revived the middle of a MIDI note");
    r.start();block(500);
    check(std::abs(left[100])>0.01f,"Unmuting failed to play the next onset");
    check(audioAllocations.load()==0&&audioDeletions.load()==0,"Output Status allocated or destroyed memory in the callback");

    status->toggleMute(leftChannel);
    status->toggleSolo(rightChannel);
    status->clear();
    check(status->read(levels)==0&&status->beginBlock().empty()&&
        !status->blocked(leftChannel)&&!status->blocked(rightChannel),
        "Clearing Output Status left rows, pending changes, mute, or solo");
    r.start();block(1000);block(500);
    check(status->read(levels)==2&&levels[0].pchannel==leftChannel&&levels[1].pchannel==rightChannel&&
        !levels[0].muted&&!levels[1].solo&&levels[0].peak>0.01f&&levels[1].peak>0.01f,
        "Output Status did not rediscover direct and hashed PChannels after clearing");

    status->clear();
    status->toggleMute(leftChannel);
    check(status->read(levels)==1&&levels[0].pchannel==leftChannel&&levels[0].muted,
        "Output Status did not accept a mixer mute before the first note");
    r.start();block(500);
    check(std::abs(left[100])<1e-7f,"A mixer mute set before playback did not suppress the first note");
    status->toggleSolo(rightChannel);
    check(status->read(levels)==2&&levels[1].pchannel==rightChannel&&levels[1].solo,
        "Output Status did not accept a mixer solo before the first note on that PChannel");
}
void parameters(){
    using music::ParameterShape;
    engine::SegmentPlayback segment;
    segment.length=3840;
    const std::vector<music::Tick> times{0,768,1152,1536,1920,2304,2688,3072,3456};
    for(const auto time:times)segment.notes.push_back({time,192,16,60,100});
    segment.velocityTools={{{16},.8f,{
        {1,{768,1536,.25f,.75f}},
        {1,{1536,2304,.9f,0,ParameterShape::linear,1}},
        {1,{2304,3072,.2f,.4f,ParameterShape::jump,2}},
        {1,{3456,3456,1,0,ParameterShape::jump,0}},
        {2,{0,3840,.9f,.9f}}
    }}};
    engine::Sample low,high;
    low.sampleRate=launchRate;low.pchannel=16;low.mono.assign(16,.25f);low.loopLength=16;
    low.velocityHigh=49;low.envelope={0,0,1,0};
    high=low;high.velocityLow=50;high.velocityHigh=127;high.mono.assign(16,.5f);
    segment.samples={low,high};
    const auto plan=segment.compile(launchRate);
    const std::vector<unsigned> expected{80,25,50,75,38,40,40,40};
    std::vector<unsigned> notes;
    for(const auto& event:plan.events)if(event.on&&!event.silent)notes.push_back(event.note.velocity);
    check(notes==expected,"Parameter curve shape, current/neutral value, or group isolation changed Note On velocity");
    NoteSink midi;
    engine::Renderer r;r.setMidiSink(&midi);r.setPlan(plan);r.start();
    std::vector<float> pcm(20000);
    audioThread=true;r.render(pcm.data(),nullptr,static_cast<int>(pcm.size()));audioThread=false;
    for(std::size_t i=0;i<expected.size();++i){
        const auto velocity=expected[i];
        const auto level=std::tanh((velocity>=50?.5:.25)*(velocity/127.0)*.3*.70710678*.45);
        const auto at=plan.tempo.sample(times[i],launchRate);
        check((at==0||pcm[at-1]==0)&&std::abs(pcm[at]-level)<1e-6,
            "Parameter-controlled velocity did not choose the DLS velocity region at the onset");
        check(midi.count==expected.size()*2&&midi.notes[i*2].frame==at
            &&midi.notes[i*2].message==music::MidiMessage{16,0x90,60,static_cast<std::uint8_t>(velocity)}
            &&midi.notes[i*2+1].message.status==0x80,"Param velocity did not reach MIDI output at the note onset");
    }
    check(pcm[18000]==0,"Zero velocity produced a voice");
    r.start(4250);check(output(r,1)[0]==pcm[4250],"Seek did not reconstruct the automated DLS note");
    segment.settings.loopStart=768;segment.settings.loopEnd=1536;segment.settings.repeats=1;
    r.setPlan(segment.compile(launchRate));r.start();const auto loop=output(r,10000);
    check(loop[8000]==pcm[4000]&&loop[4000]==pcm[4000]&&r.completedLoops()==1,"Loop did not repeat the Param value");
    segment.notes[1].channel=17;
    segment.notes[2].groups=2;
    segment.mutes={{768,17,16,1}};
    const auto routed=segment.compile(launchRate);
    const auto noteAt=[&](int frame){return std::find_if(routed.events.begin(),routed.events.end(),[&](const auto& e){return e.on&&e.frame==frame;});};
    check(noteAt(4000)!=routed.events.end()&&noteAt(4000)->note.channel==16&&noteAt(4000)->note.velocity==25
        &&noteAt(6000)!=routed.events.end()&&noteAt(6000)->note.velocity==90,
        "Velocity Tool did not follow the remapped PChannel or respect Track Groups");

    engine::SegmentPlayback shaped;
    shaped.length=3072;
    shaped.notes={{192,192,16,60,100},{960,192,16,60,100},{1728,192,16,60,100},{2304,192,16,60,100}};
    shaped.velocityTools={{{16},1,{
        {1,{0,768,.25f,.75f,ParameterShape::square}},
        {1,{768,1536,.25f,.75f,ParameterShape::inverseSquare}},
        {1,{1536,2304,.25f,.75f,ParameterShape::sine}},
        {1,{2304,3072,.25f,.75f,ParameterShape::jump}}
    }}};
    notes.clear();
    for(const auto& event:shaped.compile(launchRate).events)if(event.on&&!event.silent)notes.push_back(event.note.velocity);
    check(notes==std::vector<unsigned>{28,50,32,75},"Nonlinear curve interpolation or instant onset changed Note On velocity");
    check(audioAllocations.load()==0&&audioDeletions.load()==0,"Parameter automation allocated on the callback");
}
void triggers(){
    auto child=std::make_shared<engine::SegmentPlayback>();
    child->length=1536;child->waves=launchPlan(.5f,1536).waves;
    engine::SegmentPlayback parent;parent.length=1536;parent.triggers={{384,192,child}};
    engine::Renderer r;r.setPlan(parent.compile(launchRate));r.start();
    std::vector<float> pcm(9001);
    audioThread=true;r.render(pcm.data(),nullptr,static_cast<int>(pcm.size()));audioThread=false;
    const auto expected=std::tanh(.5*.70710678*.45);
    check(pcm[1999]==0&&std::abs(pcm[2000]-expected)<1e-6&&pcm[8999]>0&&pcm[9000]==0
        &&!r.playing()&&!r.triggeredSegments(),"SegmentRef onset, target Start, independent end, or natural parent completion failed");
    r.start(2500);check(output(r,1)[0]==pcm[2500]&&r.triggeredSegments()==1,"Seek did not reconstruct an already sounding SegmentRef");
    r.stop(true);check(output(r,1)[0]==0&&!r.triggeredSegments(),"Panic did not stop an authored SegmentRef");
    parent.settings.loopEnd=768;parent.settings.repeats=1;
    r.setPlan(parent.compile(launchRate));r.start();const auto loop=output(r,7000);
    check(loop[3999]>0&&loop[4000]==0&&loop[5999]==0&&loop[6000]>0&&r.completedLoops()==1,
        "Parent loop did not repeat SegmentRef at its authored clock");

    auto grandchild=std::make_shared<engine::SegmentPlayback>();
    grandchild->length=768;grandchild->waves=launchPlan(-.25f,768).waves;
    child->triggers={{384,0,grandchild}};
    parent.settings.repeats=0;r.setPlan(parent.compile(launchRate));r.start();const auto nested=output(r,9001);
    check(std::abs(nested[2999]-expected)<1e-6&&std::abs(nested[3000]-std::tanh(.25*.70710678*.45))<1e-6
        &&std::abs(nested[6999]-std::tanh(.25*.70710678*.45))<1e-6&&std::abs(nested[7000]-expected)<1e-6,
        "Nested SegmentRef did not use its parent's playback clock");
    r.start(3500);check(output(r,1)[0]==nested[3500]&&r.triggeredSegments()==2,"Seek lost the nested SegmentRef");
    child->settings.loopStart=384;child->settings.loopEnd=768;child->settings.repeats=1;
    r.setPlan(parent.compile(launchRate));r.start();const auto childLoop=output(r,12001);
    r.start(6000);const auto chased=output(r,1);
    check(chased[0]==childLoop[6000],"Seek and playback disagreed inside a referenced Segment loop");
    child->triggers.clear();child->settings.repeats=0;
    parent.triggers.assign(9,{0,0,child});r.setPlan(parent.compile(launchRate));r.start();
    float sample=0;audioThread=true;r.render(&sample,nullptr,1);audioThread=false;
    check(r.triggeredSegments()==8&&r.triggerDrops()==1,"SegmentRef voice capacity was silently exceeded");
    child->length=768;child->waves=launchPlan(.5f,768).waves;
    parent.triggers.resize(8);parent.triggers.push_back({768,0,child});
    r.setPlan(parent.compile(launchRate));r.start();output(r,4001);
    check(r.triggeredSegments()==1&&r.triggerDrops()==1,"SegmentRef dropped a launch when another ended at exactly the same frame");

    struct Capture final:engine::PerformanceMidiSink {
        struct Note {std::uint64_t frame;unsigned status;};
        std::array<Note,8> notes{};
        std::size_t count=0;
        bool changedTempo=false;
        void message(engine::PerformanceMidiSource,std::uint64_t frame,music::MidiMessage m,bool init,std::size_t) noexcept override {
            if(!init&&m.data1==76&&((m.status&0xf0)==0x90||(m.status&0xf0)==0x80)&&count<notes.size())
                notes[count++]={frame,static_cast<unsigned>(m.status&0xf0)};
        }
        void reset(engine::PerformanceMidiSource,std::uint64_t) noexcept override {}
        void clock(unsigned,std::uint64_t,engine::PerformanceMidiClock clock) noexcept override {
            if(clock.bpm>0&&clock.bpm!=100)changedTempo=true;
        }
        void endBlock(std::uint64_t) noexcept override {}
        void outputStopped() noexcept override {}
        bool saw(std::uint64_t frame,unsigned status) const {
            return std::any_of(notes.begin(),notes.begin()+count,[=](const auto& note){return note.frame==frame&&note.status==status;});
        }
    } capture;
    auto bird=std::make_shared<engine::SegmentPlayback>();
    bird->length=768;bird->tempos={{0,120}};
    bird->notes={{0,192,2,76,100},{384,192,2,76,100}};
    engine::SegmentPlayback dawn;
    dawn.length=4608;dawn.tempos={{0,100}};dawn.triggers={{4140,0,bird}};
    r.setPlan(dawn.compile(launchRate));r.start();
    std::vector<float> shared(32000);
    audioThread=true;
    r.render(shared.data(),nullptr,static_cast<int>(shared.size()),{},nullptr,nullptr,{.outputFrameBase=0,.performanceMidi=&capture});
    audioThread=false;
    check(capture.count==4&&capture.saw(25875,0x90)&&capture.saw(27075,0x80)&&
        capture.saw(28275,0x90)&&capture.saw(29475,0x80)&&!capture.changedTempo,
        "An Immediate Secondary used its own tempo instead of the Primary clock, including after the Primary ended");
    capture.count=0;capture.changedTempo=false;r.start(27000);
    audioThread=true;
    r.render(shared.data(),nullptr,5000,{},nullptr,nullptr,{.outputFrameBase=27000,.performanceMidi=&capture});
    audioThread=false;
    check(capture.saw(27075,0x80)&&capture.saw(28275,0x90)&&capture.saw(29475,0x80)&&!capture.changedTempo,
        "Seeking an Immediate Secondary did not restore its position on the Primary clock");
    struct ClockCapture final:engine::PerformanceMidiSink {
        struct Note {std::uint64_t frame;unsigned status,key;};
        std::array<Note,16> notes{};std::size_t count=0;
        void reset(engine::PerformanceMidiSource,std::uint64_t) noexcept override {}
        void clock(unsigned,std::uint64_t,engine::PerformanceMidiClock) noexcept override {}
        void endBlock(std::uint64_t) noexcept override {}
        void outputStopped() noexcept override {}
        void message(engine::PerformanceMidiSource,std::uint64_t frame,music::MidiMessage m,bool init,std::size_t) noexcept override {
            if(!init&&(m.data1==60||m.data1==61)&&((m.status&0xf0)==0x90||(m.status&0xf0)==0x80)&&count<notes.size())
                notes[count++]={frame,unsigned(m.status&0xf0),m.data1};
        }
        bool saw(std::uint64_t frame,unsigned status,unsigned key) const {
            return std::any_of(notes.begin(),notes.begin()+count,[&](auto n){return n.frame==frame&&n.status==status&&n.key==key;});
        }
    } clockCapture;
    engine::SegmentPlayback clockParent;clockParent.length=3072;clockParent.tempos={{0,100}};clockParent.settings.speed=.5;
    auto clockChild=std::make_shared<engine::SegmentPlayback>();
    clockChild->length=768;clockChild->tempos={{0,100}};clockChild->settings.speed=.5;clockChild->notes={{0,192,0,60,100}};
    auto scoreChild=std::make_shared<engine::SegmentPlayback>(*clockChild);scoreChild->notes[0].pitch=61;
    clockParent.triggers={{768,0,clockChild},{768,0,scoreChild}};clockParent.triggers[0].clockTime=true;
    engine::Renderer clockRenderer;
    clockRenderer.setPlan(clockParent.compile(8000));clockRenderer.start();std::vector<float> clockOutput(40000);
    audioThread=true;clockRenderer.render(clockOutput.data(),nullptr,20000,{},nullptr,nullptr,{.performanceMidi=&clockCapture});audioThread=false;
    check(clockCapture.saw(4800,0x90,60)&&clockCapture.saw(7200,0x80,60)&&
          clockCapture.saw(9600,0x90,61)&&clockCapture.saw(12000,0x80,61),
        "A Clocktime Trigger followed the slowed musical clock or changed the child's shared tempo");
    clockCapture.count=0;clockRenderer.start(10000);
    audioThread=true;clockRenderer.render(clockOutput.data(),nullptr,2500,{},nullptr,nullptr,{.outputFrameBase=10000,.performanceMidi=&clockCapture});audioThread=false;
    check(clockCapture.saw(12000,0x80,61)&&std::none_of(clockCapture.notes.begin(),clockCapture.notes.begin()+clockCapture.count,
        [](auto n){return n.key==60;}),"Seek restored a Clocktime Trigger at its musical rather than physical start");
    clockParent.settings.repeats=1;clockParent.settings.loopEnd=1536;
    engine::Renderer clockLoopRenderer;
    clockLoopRenderer.setPlan(clockParent.compile(8000));clockLoopRenderer.start();clockCapture.count=0;
    audioThread=true;clockLoopRenderer.render(clockOutput.data(),nullptr,40000,{},nullptr,nullptr,{.performanceMidi=&clockCapture});audioThread=false;
    check(clockCapture.saw(4800,0x90,60)&&clockCapture.saw(24000,0x90,60)&&
          clockCapture.saw(9600,0x90,61)&&clockCapture.saw(28800,0x90,61),
        "A loop failed to rearm Clocktime and musical Triggers independently");
    clockParent.settings.speed=clockChild->settings.speed=scoreChild->settings.speed=1;
    clockParent.settings.repeats=0;clockParent.settings.loopEnd=0;
    engine::Renderer sharedClockRenderer;sharedClockRenderer.setPlan(clockParent.compile(8000));sharedClockRenderer.start();
    std::vector<double> sharedClockTempo(20000,50);clockCapture.count=0;
    audioThread=true;sharedClockRenderer.render(clockOutput.data(),nullptr,20000,{},nullptr,nullptr,
        {.inputTempo=sharedClockTempo,.performanceMidi=&clockCapture});audioThread=false;
    check(clockCapture.saw(4800,0x90,60)&&clockCapture.saw(9600,0x90,61),
        "Clocktime and musical Triggers used the same cursor under an external shared tempo");
    clockParent.triggers[0].boundary=engine::LaunchBoundary::beat;
    engine::Renderer clockBoundaryRenderer;clockBoundaryRenderer.setPlan(clockParent.compile(8000));clockBoundaryRenderer.start();
    clockCapture.count=0;
    audioThread=true;clockBoundaryRenderer.render(clockOutput.data(),nullptr,20000,{},nullptr,nullptr,
        {.inputTempo=sharedClockTempo,.performanceMidi=&clockCapture});audioThread=false;
    check(clockCapture.saw(9600,0x90,60)&&clockCapture.saw(9600,0x90,61),
        "A Clocktime Trigger did not resolve its Beat boundary on the current shared musical clock");
    clockParent.triggers[0].boundary=engine::LaunchBoundary::immediate;
    const auto changeClockSpeed=[&](double speed){clockParent.settings.speed=clockChild->settings.speed=scoreChild->settings.speed=speed;};
    const auto tempoChange=[&](int changeFrame){
        changeClockSpeed(.5);
        engine::Renderer renderer;renderer.setPlan(clockParent.compile(8000));renderer.start();clockCapture.count=0;
        audioThread=true;renderer.render(clockOutput.data(),nullptr,changeFrame,{},nullptr,nullptr,{.performanceMidi=&clockCapture});audioThread=false;
        changeClockSpeed(1);renderer.publishPlan(clockParent.compile(8000),true);
        audioThread=true;renderer.render(clockOutput.data(),nullptr,12000,{},nullptr,nullptr,
            {.outputFrameBase=static_cast<std::uint64_t>(changeFrame),.performanceMidi=&clockCapture});audioThread=false;
    };
    tempoChange(2400);
    check(clockCapture.saw(4800,0x90,60)&&clockCapture.saw(6000,0x90,61),
        "Publishing a tempo change moved the physical Trigger deadline");
    tempoChange(6000);
    check(clockCapture.saw(4800,0x90,60)&&clockCapture.saw(6600,0x80,60)&&clockCapture.saw(7800,0x90,61)&&
        std::count_if(clockCapture.notes.begin(),clockCapture.notes.begin()+clockCapture.count,
            [](auto n){return n.key==60&&n.status==0x90;})==1,
        "Publishing a tempo change lost or relaunched an active Clocktime child");
    clockParent.triggers[0].boundary=engine::LaunchBoundary::beat;
    tempoChange(6000);
    check(clockCapture.saw(7800,0x90,60)&&clockCapture.saw(7800,0x90,61),
        "Publishing a tempo change dropped a Clocktime Trigger waiting for a Beat boundary");
    clockParent.triggers[0].boundary=engine::LaunchBoundary::immediate;
    tempoChange(20000);
    check(clockCapture.count==4&&clockCapture.saw(4800,0x90,60)&&clockCapture.saw(7200,0x80,60)&&
        clockCapture.saw(9600,0x90,61)&&clockCapture.saw(12000,0x80,61),
        "A tempo change revived a Clocktime child that had already finished");
    clockParent.settings.loopEnd=1536;clockParent.settings.repeats=1;
    tempoChange(6000);
    check(clockCapture.saw(4800,0x90,60)&&clockCapture.saw(17400,0x90,60)&&clockCapture.saw(17400,0x90,61),
        "A loop failed to rearm a retained physical Trigger on the updated musical clock");
    auto alignedChild=std::make_shared<engine::SegmentPlayback>();
    alignedChild->length=1536;alignedChild->tempos={{0,100}};alignedChild->settings.speed=.5;
    alignedChild->notes={{600,192,0,60,100}};
    engine::SegmentPlayback alignedClock;alignedClock.length=3072;alignedClock.tempos={{0,100}};alignedClock.settings.speed=.5;
    alignedClock.triggers={{960,0,alignedChild}};alignedClock.triggers[0].clockTime=true;
    alignedClock.triggers[0].alignment=engine::LaunchAlignment{engine::LaunchBoundary::beat,engine::ValidStart::tick};
    engine::Renderer physicalAlign;physicalAlign.setPlan(alignedClock.compile(8000));physicalAlign.start();clockCapture.count=0;
    audioThread=true;physicalAlign.render(clockOutput.data(),nullptr,15000,{},nullptr,nullptr,{.performanceMidi=&clockCapture});audioThread=false;
    check(clockCapture.saw(7500,0x90,60)&&clockCapture.saw(9900,0x80,60),
        "Clocktime Align used the authored beat phase instead of the actual shared musical position");
    engine::Renderer seekPhysicalAlign;seekPhysicalAlign.setPlan(alignedClock.compile(8000));seekPhysicalAlign.start(6400);clockCapture.count=0;
    audioThread=true;seekPhysicalAlign.render(clockOutput.data(),nullptr,5000,{},nullptr,nullptr,
        {.outputFrameBase=6400,.performanceMidi=&clockCapture});audioThread=false;
    check(clockCapture.saw(7500,0x90,60)&&clockCapture.saw(9900,0x80,60),
        "Seeking a Clocktime Align lost its actual entry position");
    alignedClock.settings.speed=alignedChild->settings.speed=1;
    engine::Renderer fullSpeedAlign;fullSpeedAlign.setPlan(alignedClock.compile(8000));fullSpeedAlign.start();clockCapture.count=0;
    audioThread=true;fullSpeedAlign.render(clockOutput.data(),nullptr,15000,{},nullptr,nullptr,{.performanceMidi=&clockCapture});audioThread=false;
    check(clockCapture.saw(8550,0x90,60)&&clockCapture.saw(9750,0x80,60),
        "Full-speed Clocktime Align changed its beat phase or note duration");
    engine::Renderer sharedPhysicalAlign;sharedPhysicalAlign.setPlan(alignedClock.compile(8000));sharedPhysicalAlign.start();clockCapture.count=0;
    audioThread=true;sharedPhysicalAlign.render(clockOutput.data(),nullptr,15000,{},nullptr,nullptr,
        {.inputTempo=sharedClockTempo,.performanceMidi=&clockCapture});audioThread=false;
    check(clockCapture.saw(7500,0x90,60)&&clockCapture.saw(9900,0x80,60),
        "Clocktime Align did not use the actual external shared tempo");
    alignedClock.settings.speed=alignedChild->settings.speed=.5;
    alignedChild->notes={{960,192,0,60,100}};alignedClock.triggers[0].alignment->entry=engine::ValidStart::beat;
    engine::Renderer waitPhysicalAlign;waitPhysicalAlign.setPlan(alignedClock.compile(8000));waitPhysicalAlign.start();clockCapture.count=0;
    audioThread=true;waitPhysicalAlign.render(clockOutput.data(),nullptr,15000,{},nullptr,nullptr,{.performanceMidi=&clockCapture});audioThread=false;
    check(clockCapture.saw(12000,0x90,60)&&clockCapture.saw(14400,0x80,60),
        "Clocktime Align failed to wait for the valid target Beat");
    waitPhysicalAlign.start(8000);clockCapture.count=0;
    audioThread=true;waitPhysicalAlign.render(clockOutput.data(),nullptr,7000,{},nullptr,nullptr,
        {.outputFrameBase=8000,.performanceMidi=&clockCapture});audioThread=false;
    check(clockCapture.saw(12000,0x90,60)&&clockCapture.saw(14400,0x80,60),
        "Seek inside a Clocktime Align wait changed the requested entry");
    check(audioAllocations.load()==0&&audioDeletions.load()==0,"SegmentRef allocated or freed callback memory");
}
void primaryRef(){
    auto child=std::make_shared<engine::SegmentPlayback>();
    child->length=1152;child->sourceKey="destination";child->name="New Primary";
    child->tempos={{0,60}};child->settings.meters={{0,3,8,4}};
    child->settings.loopStart=384;child->settings.loopEnd=768;child->settings.repeats=1;
    child->waves=launchPlan(-.5f,1152).waves;
    child->midi={{384,{0,0x90,63,90}}};child->lyrics={{384,"destination cue"}};child->playMarkers={384};
    auto overlay=std::make_shared<engine::SegmentPlayback>();
    overlay->length=1920;overlay->waves=launchPlan(.125f,1920).waves;
    overlay->triggers={{192,384,child,engine::TriggerRole::primary}};
    engine::SegmentPlayback parent;parent.length=768;parent.waves=launchPlan(.5f,768).waves;
    parent.midi={{384,{0,0x90,71,90}}};parent.triggers={{192,0,overlay}};
    auto plan=parent.compile(launchRate);
    check(plan.hasPrimaryRefs,"Nested Primary was absent from the playback graph");
    engine::Renderer r;NoteSink wire;r.setMidiSink(&wire);r.setPlan(std::move(plan));r.start();
    std::vector<float> pcm(4001);
    engine::LaunchBoundaries clock;
    audioThread=true;r.render(pcm.data(),nullptr,static_cast<int>(pcm.size()),{},&clock);audioThread=false;
    const auto signal=[](double value){return std::tanh(value*.70710678*.45);};
    check(std::abs(pcm[999]-signal(.5))<1e-6&&std::abs(pcm[1999]-signal(.625))<1e-6
        &&std::abs(pcm[2000]-signal(-.375))<1e-6&&std::abs(pcm[4000]-signal(-.375))<1e-6,
        "Primary was not replaced at the exact sample while a Secondary continued");
    check(wire.count==1&&wire.notes[0].message.data1==63&&wire.notes[0].frame==2000,
        "The replaced Primary emitted MIDI at the switch or the destination missed MIDI at Start");
    const auto status=r.referencedPrimary();const auto cue=r.latestLyric();
    check(status&&status->name=="New Primary"&&status->position.beat==2&&status->tempo==60
        &&cue&&cue->text=="destination cue"&&clock.marker==2000&&clock.end<0&&r.position()==6001,
        "Destination tempo, meter, lyric, marker or Start was not used");
    const auto handoff=r.transportPosition().replacedPrimary;
    check(handoff&&handoff->tick==384&&handoff->elapsed==2000.0/launchRate&&handoff->offset==handoff->elapsed,
        "Primary replacement did not publish the source position at the exact handoff");
    const auto loops=output(r,4000);
    check(r.completedLoops()==1&&r.triggeredSegments()==1&&std::abs(loops.back()-signal(-.375))<1e-6,
        "The destination loop interrupted an already sounding Secondary");
    const auto loopHandoff=r.transportPosition().replacedPrimary;
    check(loopHandoff&&loopHandoff->tick==384,"Destination looping moved the stopped source position");
    auto edited=std::make_shared<engine::SegmentPlayback>(*child);edited->name="Edited Primary";
    overlay->triggers[0].target=edited;
    r.publishPlan(parent.compile(launchRate),true);
    float frame=0;audioThread=true;r.render(&frame,nullptr,1);audioThread=false;r.collectRetired();
    check(r.referencedPrimary()->name=="Edited Primary"&&r.position()==6002&&std::abs(frame-signal(-.5))<1e-6,
        "Live publication lost the destination or resumed the replaced root");
    r.stop(true);check(output(r,1)[0]==0&&!r.playing(),"Panic left the new Primary sounding");
    r.start(2500);check(output(r,1)[0]>0&&!r.referencedPrimary(),"Live cursor playback replayed an earlier Primary launch");
    check(!r.transportPosition().replacedPrimary,"New playback kept the previous source position");
    auto final=std::make_shared<engine::SegmentPlayback>();final->length=768;final->name="Final";final->waves=launchPlan(-.25f,768).waves;
    edited->triggers={{384,0,final,engine::TriggerRole::primary}};parent.triggers={{384,384,edited,engine::TriggerRole::primary}};
    r.setPlan(parent.compile(launchRate));r.start();const auto chain=output(r,2001);
    check(r.referencedPrimary()->name=="Final"&&r.position()==1&&std::abs(chain.back()-signal(-.25))<1e-6,
        "A Primary at the destination Start did not switch on the same sample");
    check(audioAllocations.load()==0&&audioDeletions.load()==0,"Primary replacement allocated or freed callback memory");
}
void controlRef(){
    using engine::TriggerRole;
    auto controller=std::make_shared<engine::SegmentPlayback>();
    controller->length=960;controller->tempos={{0,60},{384,240}};
    engine::SegmentPlayback source;source.length=2304;source.tempos={{0,120},{1152,80}};
    source.triggers={{384,192,controller,TriggerRole::control}};
    source.midi={{384,{0,0x90,60,90}},{576,{0,0x90,61,90}},{768,{0,0x90,62,90}},
        {1152,{0,0x90,63,90}},{1536,{0,0x90,64,90}}};
    auto musical=launchPlan(.5f).waves.front();musical.time=768;musical.duration=384;
    auto physical=launchPlan(.25f).waves.front();physical.clockTime=true;physical.time=4'000'000;physical.duration=2'000'000;
    source.waves={musical,physical};
    engine::Renderer renderer;NoteSink sink;renderer.setMidiSink(&sink);
    renderer.setPlan(source.compile(launchRate));renderer.start();
    std::vector<double> tempo(8501);
    std::vector<float> samples(8501);
    engine::LaunchBoundaries boundaries;
    audioThread=true;
    renderer.render(samples.data(),nullptr,static_cast<int>(samples.size()),{},&boundaries,nullptr,{tempo,{}});
    audioThread=false;
    const int expected[]{2000,4000,4500,5500,8500};
    check(sink.count==5,"Shared tempo lost MIDI events");
    for(unsigned i=0;i<5;++i)check(sink.notes[i].frame==expected[i],"MIDI did not follow the shared musical clock");
    check(tempo[1999]==0&&tempo[2000]==60&&tempo[3999]==60&&tempo[4000]==240&&tempo[5499]==240&&tempo[5500]==0
        &&renderer.currentTempo()==80&&!renderer.controlSecondary(),"The tempo lane changed at the wrong sample or did not fall back");
    const auto signal=[](double value){return std::tanh(value*.70710678*.45);};
    const auto near=[&](int i,double value){return std::abs(samples[i]-signal(value))<1e-6;};
    check(near(3199,0)&&near(3200,.25)&&near(4499,.25)&&near(4500,.75)&&near(4799,.75)
        &&near(4800,.5)&&near(5499,.5)&&near(5500,0),"Music and reference-time Wave events did not use independent clocks");
    engine::SecondaryBank bank;bank.reset(launchRate);
    bank.launch(0,launchPlan(.125f,768),0,engine::LaunchBoundary::immediate,1);
    std::fill(samples.begin(),samples.end(),0);
    audioThread=true;bank.mix(samples.data(),nullptr,static_cast<int>(samples.size()),boundaries,tempo);audioThread=false;
    check(near(4499,.125)&&samples[4500]<samples[4499]&&!bank.status(0).playing,
        "A manual Secondary did not follow the controlling tempo at exact callback offsets");
    renderer.start(4000);output(renderer,1);
    check(renderer.controlSecondary()&&renderer.currentTempo()==240,"Cursor playback did not reconstruct the control Segment in music time");
    renderer.stop(true);output(renderer,1);
    check(!renderer.controlSecondary()&&!renderer.playing(),"Panic left a control Segment running");

    auto slow=std::make_shared<engine::SegmentPlayback>();slow->length=1536;slow->tempos={{0,60}};
    auto noTempo=std::make_shared<engine::SegmentPlayback>();noTempo->length=384;noTempo->otherControlTracks=true;
    source.tempos={{0,120}};source.waves.clear();source.midi.clear();
    source.triggers={{384,0,slow,TriggerRole::control},{768,0,noTempo,TriggerRole::control}};
    renderer.setPlan(source.compile(launchRate));renderer.start();
    tempo.resize(16001);
    renderer.render(nullptr,nullptr,static_cast<int>(tempo.size()),{},nullptr,nullptr,{tempo,{}});
    check(tempo[5999]==60&&tempo[6000]==120&&tempo[7999]==120&&tempo[8000]==60&&tempo[15999]==60&&tempo[16000]==0,
        "Overlapping control Segments did not use the latest controller and restore the earlier one");
    noTempo->otherControlTracks=false;
    renderer.setPlan(source.compile(launchRate));renderer.start();
    renderer.render(nullptr,nullptr,8001,{},nullptr,nullptr,{tempo,{}});
    check(tempo[6000]==60&&tempo[7999]==60,"A Segment without controlling tracks displaced an active controller");
    source.triggers.resize(1);
    slow->length=768;slow->tempos={{384,60}};
    renderer.setPlan(source.compile(launchRate));renderer.start();
    renderer.render(nullptr,nullptr,8001,{},nullptr,nullptr,{tempo,{}});
    check(tempo[2000]==120&&tempo[3999]==120&&tempo[4000]==60&&tempo[7999]==60&&tempo[8000]==0,
        "The Primary tempo did not apply until the controller's first authored event");
    slow->length=768;slow->tempos={{0,60},{384,240}};slow->settings.loopEnd=384;slow->settings.repeats=1;
    renderer.setPlan(source.compile(launchRate));renderer.start();
    renderer.render(nullptr,nullptr,static_cast<int>(tempo.size()),{},nullptr,nullptr,{tempo,{}});
    check(tempo[5999]==60&&tempo[6000]==60&&tempo[9999]==60&&tempo[10000]==240&&tempo[10999]==240&&tempo[11000]==0,
        "Looping the control Segment did not rewind its tempo lane");
    check(audioAllocations.load()==0&&audioDeletions.load()==0,"Shared tempo allocated or freed callback memory");
}
void sharedMute(){
    using engine::TriggerRole;
    constexpr std::uint32_t destination=32;
    auto control=std::make_shared<engine::SegmentPlayback>();
    control->length=2304;
    control->mutes={{0,16,music::mutedChannel},{768,16,destination},{1536,16,16}};
    engine::SegmentPlayback source;source.length=4608;
    source.triggers={{768,0,control,TriggerRole::control}};
    source.mutes={{1536,16,music::mutedChannel},{3840,16,16}};
    source.notes={{0,1152,16,60,127},{768,384,16,60,127},{1152,384,16,60,127},
        {1536,960,16,60,127},{2304,192,16,60,127},{3072,384,16,60,127},{3840,384,16,60,127}};
    source.notes[2].groups=2;
    engine::Sample base;base.pchannel=16;base.sampleRate=launchRate;base.mono.assign(32,.25f);base.loopLength=32;base.envelope={0,0,1,0};
    auto mapped=base;mapped.pchannel=destination;mapped.unityNote=mapped.keyLow=mapped.keyHigh=72;mapped.mono.assign(32,.75f);
    source.samples={base,mapped};source.channels={{0,destination,12}};
    source.velocityTools={{{destination},.5f,{}}};
    source.midi={{1536,{16,0x90,75,90}},{3072,{16,0x80,75,12}}};
    auto overlay=std::make_shared<engine::SegmentPlayback>();overlay->length=768;
    auto clip=launchPlan(.5f,768).waves.front();clip.pchannel=16;clip.clockTime=true;
    clip.time=0;clip.duration=5000000;overlay->waves={clip};
    source.triggers.push_back({768,0,overlay});

    engine::Renderer renderer;NoteSink sink;renderer.setMidiSink(&sink);
    renderer.setPlan(source.compile(launchRate));renderer.start();
    std::vector<engine::PerformanceParameters> trace(24001);
    std::vector<float> outputPcm(trace.size());
    engine::LaunchBoundaries clock;
    audioThread=true;
    renderer.render(outputPcm.data(),nullptr,static_cast<int>(trace.size()),{},&clock,nullptr,{{},{},nullptr,trace});
    audioThread=false;
    const auto level=[](double gain){return std::tanh(gain*.3*.70710678*.45);};
    const auto at=[&](int frame,double expected){return std::abs(outputPcm[frame]-level(expected))<1e-6;};
    const double remapped=.75*64/127;
    check(at(3999,.25)&&at(4000,.25)&&at(5999,.25)&&at(6000,.25)&&at(7999,.25)
        &&at(8000,remapped)&&at(11999,remapped)&&at(12000,remapped+.25)&&at(12999,remapped+.25)
        &&at(13000,0)&&at(16000,0)&&at(20000,.25),"Shared Mute did not gate new events, use the destination Band and Param, or restore the Primary lane");
    const auto match=[&](int frame,music::MidiMessage message){
        return std::any_of(sink.notes.begin(),sink.notes.begin()+sink.count,[&](auto n){return n.frame==frame&&n.message==message;});
    };
    check(sink.count==12&&match(6000,{16,0x80,60,0})&&match(8000,{destination,0x90,72,64})
        &&match(8000,{destination,0x90,75,90})&&match(13000,{destination,0x80,72,0})&&match(16000,{destination,0x80,75,12}),
        "Shared Mute sent a muted event or failed to release a MIDI note on its original route");

    engine::SegmentPlayback manual;manual.length=3072;manual.samples={base};manual.samples[0].pchannel.reset();
    manual.notes={{768,384,16,60,127},{1536,384,16,60,127},{2304,384,16,60,127}};
    engine::SecondaryBank bank;bank.reset(launchRate);
    bank.launch(0,manual.compile(launchRate),0,engine::LaunchBoundary::immediate,1);
    std::fill(outputPcm.begin(),outputPcm.end(),0);
    audioThread=true;bank.mix(outputPcm.data(),nullptr,static_cast<int>(outputPcm.size()),clock,{},trace);audioThread=false;
    check(at(4000,0)&&at(8000,.25)&&at(12000,.25)&&bank.routingDrops()==0,
        "A manually launched Secondary ignored shared Mute or a new PChannel destination");

    source.triggers[0].time=0;
    renderer.setPlan(source.compile(launchRate));renderer.start();output(renderer,1);
    renderer.queueLaunch(launchPlan(.125f),0,engine::LaunchBoundary::beat,1);
    trace.resize(4100);
    renderer.render(nullptr,nullptr,static_cast<int>(trace.size()),{},nullptr,nullptr,{{},{},nullptr,trace});
    renderer.collectRetired();
    check(trace.front().control&&trace.front().control->muteFrames.at(16,1,trace.front().controlFrame)==music::mutedChannel
        &&!trace.back().control,"A queued transition invalidated the Mute trace before Secondary mixing");
    check(renderer.routingDrops()==0&&audioAllocations.load()==0&&audioDeletions.load()==0,
        "Shared Mute dropped a route or allocated on the callback");
}
void sharedChord(){
    using engine::TriggerRole;
    const auto harmony=[](unsigned root,unsigned second){
        music::Harmony h;h.subChords={{0x91,music::majorScale,0,1,static_cast<std::uint8_t>(root),0},
                                     {0x91,music::majorScale,0,2,static_cast<std::uint8_t>(second),0}};
        return h;
    };
    auto controller=std::make_shared<engine::SegmentPlayback>();controller->length=2304;
    auto silent=harmony(11,11);silent.flags=music::silentChord;
    controller->chordTracks={{2,{{},{{768,harmony(7,5)},{1536,harmony(5,7)},{1920,silent}}}}};
    auto phrase=std::make_shared<engine::SegmentPlayback>();phrase->length=3072;
    const auto relative=[&](music::Tick time,music::Tick duration,std::uint32_t groups=2,std::int16_t offset=0,bool fallback=true){
        phrase->harmonicNotes.push_back({phrase->notes.size(),{60,2,1,fallback}});
        phrase->notes.push_back({time,duration,0,60,127,time-offset,offset,0,groups});
    };
    relative(0,192);relative(768,192);
    relative(1056,96,2,-96);
    relative(1152,192,2,0,false);relative(1152,192,1);
    phrase->harmonicNotes[3].pitch={0x5000,10,1,false};
    relative(1536,576);relative(1920,192);relative(2304,192);relative(2688,192);
    phrase->notes.push_back({2304,192,0,72,127});
    for(const auto [pitch,value]:std::array<std::pair<unsigned,float>,5>{{{60,.125f},{62,.25f},{65,.375f},{67,.5f},{72,.75f}}}){
        engine::Sample sample;sample.pchannel=0;sample.sampleRate=launchRate;sample.mono.assign(32,value);sample.loopLength=32;
        sample.unityNote=sample.keyLow=sample.keyHigh=pitch;sample.envelope={0,0,1,0};
        phrase->samples.push_back(std::move(sample));
    }
    engine::SegmentPlayback source=*phrase;
    source.chordTracks={{2,{{},{{0,harmony(0,0)}}}},{1,{{},{{0,harmony(2,2)}}}}};
    source.triggers={{768,384,controller,TriggerRole::control}};
    engine::Renderer r;NoteSink sink;r.setMidiSink(&sink);
    r.setPlan(source.compile(launchRate));r.start();
    std::vector<float> outputPcm(16001);
    std::vector<engine::PerformanceParameters> parameters(outputPcm.size());
    std::vector<double> tempo(outputPcm.size());
    engine::LaunchBoundaries clock;
    audioThread=true;
    r.render(outputPcm.data(),nullptr,static_cast<int>(outputPcm.size()),{},&clock,nullptr,{tempo,{},nullptr,parameters});
    audioThread=false;
    const auto at=[&](int frame,double raw){return std::abs(outputPcm[frame]-std::tanh(raw*.3*.70710678*.45))<1e-6;};
    check(at(0,.125)&&at(4000,.125)&&at(5499,0)&&at(5500,.375)&&at(6000,.625)
        &&at(9999,.375)&&at(10000,.875)&&at(11000,0)&&at(12000,.75)&&at(14000,.125),
        "Relative notes ignored group fallback, logical time, the current SubChord, or the silent chord");
    const auto has=[&](int frame,unsigned status,unsigned pitch){
        return std::any_of(sink.notes.begin(),sink.notes.begin()+sink.count,[&](const auto& note){
            return note.frame==frame&&note.message.status==status&&note.message.data1==pitch;
        });
    };
    check(sink.count==18&&has(5500,0x90,65)&&has(11000,0x80,65)&&has(11000,0x80,67)
        &&has(12000,0x90,72)&&has(14000,0x90,60),"MIDI did not retain the pitch picked at Note On");

    engine::SecondaryBank bank;bank.reset(launchRate);
    bank.launch(0,phrase->compile(launchRate),0,engine::LaunchBoundary::immediate,1);
    std::vector<float> audition(outputPcm.size());
    audioThread=true;bank.mix(audition.data(),nullptr,static_cast<int>(audition.size()),clock,tempo,parameters);audioThread=false;
    check(audition==outputPcm,"Manual Motif audition did not follow the same chord changes as the main renderer");
    source.notes.clear();source.harmonicNotes.clear();source.samples.clear();
    source.triggers.push_back({0,0,phrase});
    r.setPlan(source.compile(launchRate));r.start();
    check(output(r,static_cast<int>(outputPcm.size()))==outputPcm,"Authored Motif did not inherit performance harmony");
    source.settings.loopEnd=source.length;source.settings.repeats=1;
    r.setPlan(source.compile(launchRate));r.start();
    const auto loop=output(r,32000);
    check(std::equal(loop.begin(),loop.begin()+16000,loop.begin()+16000)&&r.completedLoops()==1,
        "Rewinding the Primary did not replay the authored chord interval");
    check(audioAllocations.load()==0&&audioDeletions.load()==0,"Shared chord resolution allocated on the callback");
}
void sharedCommand(){
    using Command=music::StyleCommand;
    constexpr auto beat=music::clocksPerQuarter;
    const auto pattern=[](music::Tick length,float value,music::PatternGroove groove){
        auto phrase=std::make_shared<engine::SegmentPlayback>();
        phrase->length=length;
        phrase->notes={{0,length,0,60,127}};
        engine::Sample sample;
        sample.sampleRate=launchRate;sample.mono.assign(32,value);sample.loopLength=32;sample.envelope={0,0,1,0};
        phrase->samples.push_back(std::move(sample));
        return engine::StylePatternPlayback{groove,std::move(phrase)};
    };
    engine::SegmentPlayback playing;
    playing.length=7*beat;playing.tempos={{0,120},{4*beat,60}};
    playing.commandTracks={{1,{{0,Command::groove,20,0,2}}}};
    playing.styleTracks={{1,{{0,beat,7,{pattern(2*beat,.2f,{0,1,49}),pattern(beat,.4f,{0,50,100}),
        pattern(beat,.6f,{1,50,100})}}}}};
    auto control=std::make_shared<engine::SegmentPlayback>();
    control->length=4*beat+384;
    control->commandTracks={{2,{{384,Command::groove,95,0,2}}},
        {1,{{beat+384,Command::fill,80,0,2}}}};
    playing.triggers={{beat,384,control,engine::TriggerRole::control}};
    engine::Renderer renderer;
    renderer.setPlan(playing.compile(launchRate));renderer.start();
    std::vector<float> pcm(40001);
    std::vector<double> tempo(pcm.size());
    std::vector<engine::PerformanceParameters> parameters(pcm.size());
    engine::LaunchBoundaries boundaries;
    audioThread=true;
    renderer.render(pcm.data(),nullptr,static_cast<int>(pcm.size()),{},&boundaries,nullptr,{tempo,{},nullptr,parameters});
    audioThread=false;
    const auto span=[&](std::size_t begin,std::size_t end,double raw){
        const auto expected=std::tanh(raw*.3*.70710678*.45);
        return std::all_of(pcm.begin()+begin,pcm.begin()+end,[&](auto sample){return std::abs(sample-expected)<1e-6;});
    };
    check(span(0,8000,.2)&&span(8000,12000,.6)&&span(12000,24000,.4)&&span(24000,40000,.2)&&span(40000,40001,0),
        "Style changed before the Pattern boundary, selected the wrong Group, repeated the Fill, or lost the Primary fallback");
    check(renderer.dlsFrames()==40000&&renderer.triggerDrops()==0&&renderer.routingDrops()==0,"Style dropped an activation or sample frame");
    auto style=std::make_shared<engine::SegmentPlayback>(playing);
    style->triggers.clear();style->commandTracks.clear();
    engine::SecondaryBank secondary;
    secondary.reset(launchRate);
    secondary.launch(0,style->compile(launchRate),0,engine::LaunchBoundary::immediate,1);
    std::vector<float> manual(pcm.size());
    audioThread=true;secondary.mix(manual.data(),nullptr,static_cast<int>(manual.size()),boundaries,tempo,parameters);audioThread=false;
    check(manual==pcm,"Secondary Style did not use the Primary and Control Command from the trace");
    auto host=playing;host.styleTracks.clear();host.triggers.push_back({0,0,style});
    renderer.setPlan(host.compile(launchRate));renderer.start();
    check(output(renderer,40001)==pcm,"SegmentRef Style playback disagreed with the Primary");
    playing.settings.repeats=1;
    renderer.setPlan(playing.compile(launchRate));renderer.start();
    const auto loop=output(renderer,80000);
    check(std::equal(loop.begin(),loop.begin()+40000,loop.begin()+40000)&&renderer.completedLoops()==1,
        "Loop did not restore Style selection and Control commands");
    renderer.stop(true);
    check(energy(output(renderer,256))==0,"Panic left a Style voice running");
    check(audioAllocations.load()==0&&audioDeletions.load()==0,"Style selection allocated on the callback");
}
void sharedMeter(){
    using engine::LaunchBoundary;
    using engine::TriggerRole;
    const music::MeterMap uneven({{0,4,4,5},{800,3,8,3}});
    check(uneven.boundaryAtOrAfter(612,music::Pulse::grid)==614&&
        uneven.boundaryAtOrAfter(765,music::Pulse::grid)==768&&
        uneven.boundaryAtOrAfter(780,music::Pulse::beat)==800,"Grid subdivision added an extra pulse or skipped a meter change");
    auto cue=std::make_shared<engine::SegmentPlayback>();cue->length=1728;
    cue->settings.meters={{384,3,8,3}};cue->meterTracks={{1,cue->settings.meters}};
    cue->commandTracks={{1,{{0,music::StyleCommand::groove,50,0,0}}}};
    engine::SegmentPlayback source;source.length=4608;
    source.settings.styleMeters={{0,5,4,4}};
    source.meterTracks={{1,source.settings.styleMeters}};
    source.triggers={{384,192,cue,TriggerRole::control}};
    const auto impulses=[&](const engine::SegmentPlayback& document,int frames){
        engine::Renderer renderer;renderer.setPlan(document.compile(launchRate));renderer.start();
        std::vector<int> grids,beats,bars;
        for(int i=0;i<frames;++i){
            engine::LaunchBoundaries clock;
            audioThread=true;renderer.render(nullptr,nullptr,1,{},&clock);audioThread=false;
            if(clock.grid==0)grids.push_back(i);
            if(clock.beat==0)beats.push_back(i);
            if(clock.measure==0)bars.push_back(i);
        }
        return std::tuple(std::move(grids),std::move(beats),std::move(bars));
    };
    const auto [grid,beats,bars]=impulses(source,22000);
    check(grid==std::vector<int>{0,1000,2000,3000,3667,4333,5000,5667,6333,7000,7667,8333,9000,9667,10000,
        11000,12000,13000,14000,15000,16000,17000,18000,19000,20000,21000}&&
        beats==std::vector<int>{0,3000,5000,7000,9000,12000,16000,20000}&&bars==std::vector<int>{0,3000,9000,20000},
        "Effective meter lost the controller Start, delayed first event, grid rounding, or Style fallback");
    auto explicitMeter=source;explicitMeter.settings.meters={{0,4,4,4}};
    const auto [explicitGrid,explicitBeats,explicitBars]=impulses(explicitMeter,17000);
    check(explicitGrid.size()==17&&explicitBeats==std::vector<int>{0,4000,8000,12000,16000}&&explicitBars==std::vector<int>{0,16000},
        "Control overrode the Primary's explicit Time Signature Track");
    auto meterOnly=std::make_shared<engine::SegmentPlayback>(*cue);meterOnly->commandTracks.clear();
    auto withoutControl=source;withoutControl.triggers.front().target=meterOnly;
    const auto [fallbackGrid,fallbackBeats,fallbackBars]=impulses(withoutControl,6000);
    check(fallbackGrid.size()==6&&fallbackBeats==std::vector<int>{0,4000}&&fallbackBars==std::vector<int>{0},
        "A Time Signature Track alone designated the Secondary as controller");

    auto hit=std::make_shared<engine::SegmentPlayback>();hit->length=48;
    hit->notes={{0,48,0,60,127}};
    engine::Sample sound;sound.sampleRate=launchRate;sound.mono.assign(16,.25f);sound.loopLength=16;sound.envelope={0,0,1,0};
    hit->samples.push_back(std::move(sound));
    auto arranged=source;
    arranged.triggers.insert(arranged.triggers.end(),{{672,0,hit,TriggerRole::secondary,LaunchBoundary::grid,1},
        {672,0,hit,TriggerRole::secondary,LaunchBoundary::grid,2},{700,0,hit,TriggerRole::secondary,LaunchBoundary::beat,1},
        {700,0,hit,TriggerRole::secondary,LaunchBoundary::measure,1},{1800,0,hit,TriggerRole::secondary,LaunchBoundary::measure,1}});
    engine::Renderer renderer;renderer.setPlan(arranged.compile(launchRate));renderer.start();
    std::vector<float> pcm(22000);
    audioThread=true;renderer.render(pcm.data(),nullptr,static_cast<int>(pcm.size()));audioThread=false;
    std::vector<int> onsets;
    for(int i=1;i<static_cast<int>(pcm.size());++i)if(pcm[i]>0&&pcm[i-1]==0)onsets.push_back(i);
    check(onsets==std::vector<int>{3667,4000,5000,9000,20000}&&renderer.triggerDrops()==0,
        "Native rhythmic references missed the active group, deferred boundary, or meter fallback");

    source.settings.metronome=true;
    renderer.setPlan(source.compile(launchRate));renderer.start();output(renderer,5200);
    const auto position=renderer.musicalPosition();
    check(position.measure==2&&position.beat==2&&position.tick==38,"Transport position did not use the controller's current measure and beat");
    renderer.stopAt(engine::StopMode::measure);
    const auto clicks=output(renderer,4500);
    check(renderer.position()==9000&&!renderer.playing()&&clicks[1801]!=0&&clicks[3801]==0,
        "Boundary Stop or metronome used a different meter than transport");
    source.settings.metronome=false;
    LaunchMixer mixer;mixer.primary.setPlan(source.compile(launchRate));mixer.primary.start();mixer.block(3200);
    mixer.secondary.launch(0,launchPlan(.5f,768),0,LaunchBoundary::grid,1);
    const auto launched=mixer.block(800);
    check(launched[466]==0&&launched[467]>0&&mixer.secondary.status(0).playing,"Manual Secondary missed the shared Grid");
    renderer.setPlan(source.compile(launchRate));renderer.start();output(renderer,3200);
    renderer.queueLaunch(launchPlan(.5f,768),0,LaunchBoundary::grid,2);
    const auto switched=output(renderer,800);
    check(switched[466]==0&&switched[467]>0&&renderer.launchStatus().phase==engine::LaunchPhase::started,
        "Direct Transition missed the shared Grid");
    check(audioAllocations.load()==0&&audioDeletions.load()==0,"Shared meter resolution allocated in the callback");
}
void sharedClock(){
    using engine::LaunchBoundary;
    using engine::LaunchPhase;
    using engine::StopMode;
    struct Capture final:engine::PerformanceMidiSink {
        struct Note {unsigned renderer;std::uint64_t frame;music::MidiMessage message;};
        std::array<Note,32> notes{};
        std::size_t count=0;
        void message(engine::PerformanceMidiSource source,std::uint64_t frame,music::MidiMessage m,bool init,std::size_t) noexcept override {
            if(!init&&(m.status==0x90||m.status==0x80)&&count<notes.size())notes[count++]={source.renderer,frame,m};
        }
        void reset(engine::PerformanceMidiSource,std::uint64_t) noexcept override {}
        void clock(unsigned,std::uint64_t,engine::PerformanceMidiClock) noexcept override {}
        void endBlock(std::uint64_t) noexcept override {}
        void outputStopped() noexcept override {}
        bool saw(unsigned renderer,std::uint64_t frame,unsigned status,unsigned pitch) const {
            return std::any_of(notes.begin(),notes.begin()+count,[=](const auto& note){
                return note.renderer==renderer&&note.frame==frame&&note.message.status==status&&note.message.data1==pitch;
            });
        }
    } capture;
    auto mixer=std::make_unique<LaunchMixer>(true);
    auto& primary=mixer->primary;
    auto& bank=mixer->secondary;
    const auto restart=[&](engine::RenderPlan plan){
        bank.stopAll(true);mixer->block(1);
        primary.setPlan(std::move(plan));primary.start();
        mixer->rendered=0;
    };

    auto control=std::make_shared<engine::SegmentPlayback>();
    control->length=768;
    control->tempos={{0,60}};control->tempoProvidesControl=true;
    control->settings.meters={{0,3,8,3}};
    engine::SegmentPlayback source;
    source.length=3840;
    source.tempos={{0,120},{1536,240}};
    source.triggers={{384,0,control,engine::TriggerRole::control}};
    engine::SegmentPlayback follower;
    follower.length=6144;follower.tempos={{0,60}};
    follower.notes={{384,384,0,61,127},{1152,384,0,62,127},{1920,192,0,63,127}};
    engine::Sample sample;
    sample.sampleRate=launchRate;sample.mono.assign(32,.5f);sample.loopLength=32;sample.envelope={0,0,1,0};
    follower.samples={sample};
    auto fixed=follower;
    fixed.settings.clockTime=true;
    fixed.notes={{96,48,0,65,127}};

    restart(source.compile(launchRate));
    mixer->midi=&capture;
    bank.launch(0,follower.compile(launchRate),0,LaunchBoundary::immediate,1);
    bank.launch(1,fixed.compile(launchRate),0,LaunchBoundary::immediate,2);
    const auto audio=mixer->block(13250);
    check(audio[1999]==0&&audio[2000]>0&&audio[5999]>0&&audio[6000]==0&&
        audio[9999]==0&&audio[10000]>0&&audio[11999]>0&&audio[12000]==0&&audio[12999]==0&&audio[13000]>0,
        "Manual Secondary PCM did not follow the active tempo across Control takeover, fallback and a Primary tempo event");
    check(capture.saw(1,2000,0x90,61)&&capture.saw(1,6000,0x80,61)&&capture.saw(1,10000,0x90,62)&&
        capture.saw(1,12000,0x80,62)&&capture.saw(1,13000,0x90,63)&&capture.saw(2,1000,0x90,65)&&capture.saw(2,1500,0x80,65),
        "Performance MIDI positions differed from the live shared clock or the fixed Clock Time source");
    mixer->midi=nullptr;

    restart(source.compile(launchRate));
    bank.launch(0,launchPlan(.25f),0,LaunchBoundary::immediate,3);
    const auto held=mixer->block(133).back();
    bank.stopAt(0,StopMode::measure);
    bank.launch(1,launchPlan(-.5f,192),0,LaunchBoundary::beat,4);
    const auto takeover=mixer->block(2867);
    check(takeover[1866]==held&&takeover[1867]<0&&!bank.status(0).active&&bank.status(1).active,
        "A Beat launch or Bar stop requested before Control ignored its new meter");

    restart(launchPlan(0,768));
    bank.launch(0,launchPlan(.125f),0,LaunchBoundary::immediate,5);
    const auto beforeQueue=mixer->block(133).back();
    engine::PlaybackSettings meter;
    meter.meters={{0,3,8,3}};
    primary.queuePrimary(launchPlan(0,3072,meter),1000,1);
    bank.stopAt(0,StopMode::measure);
    bank.launch(1,launchPlan(.25f),0,LaunchBoundary::measure,6);
    bank.launch(2,launchPlan(.5f,192),0,LaunchBoundary::end,7);
    bank.launch(3,launchPlan(-.5f),0,LaunchBoundary::immediate,8,engine::LaunchAlignment{LaunchBoundary::measure});
    const auto replaced=mixer->block(9000);
    check(replaced[3866]==beforeQueue&&replaced[3867]>beforeQueue&&replaced[5100]==beforeQueue&&
        replaced[8866]==beforeQueue&&replaced[8867]<0&&!bank.status(0).active&&
        bank.status(1).active&&bank.status(3).launch.phase==LaunchPhase::started,
        "A continuous Primary queue confused Segment End with Bar, or lost an aligned request across the successor");

    restart(launchPlan(0));
    follower.notes={{0,3000,0,60,127}};
    bank.launch(0,follower.compile(launchRate),0,LaunchBoundary::immediate,9);
    mixer->block(133);
    bank.stopAt(0,StopMode::beat);
    bank.launch(1,launchPlan(-.5f),0,LaunchBoundary::beat,10);
    primary.stopAt(StopMode::grid);
    const auto stopped=mixer->block(7100);
    check(stopped[866]>0&&stopped[867]>0&&stopped[6866]>0&&stopped[6867]==0&&!primary.clockRunning()&&
        !bank.status(0).active&&bank.status(0).position==768&&bank.status(1).launch.phase==LaunchPhase::cancelled,
        "Primary-only Stop did not cancel the launch and resume the pending stop against the Secondary's own phase");

    engine::SegmentPlayback denseTempos;
    denseTempos.length=48;
    denseTempos.tempos={{0,120},{1,480},{2,60}};
    denseTempos.notes={{2,3,0,66,100},{1,2,1,68,100}};
    denseTempos.notes.back().milliseconds=true;
    auto densePlan=denseTempos.compile(8000);
    check(densePlan.tempoPoints.size()==3&&densePlan.tempoPoints[1].frame==5&&densePlan.tempoPoints[2].frame==7,
        "Expected two tempo changes close enough to cross in one output sample");
    primary.setPlan(std::move(densePlan));
    primary.start();
    capture.count=0;
    const std::array<double,9> shared{1620,90,90,90,90,90,90,90,90};
    std::array<float,9> denseAudio{};
    constexpr std::array<std::int64_t,3> positions{8,9,11};
    for(std::size_t i=0;i<positions.size();++i){
        audioThread=true;
        primary.render(denseAudio.data()+i,nullptr,1,{},nullptr,nullptr,
            {.inputTempo=std::span(shared).subspan(i,1),.outputFrameBase=i,.performanceMidi=&capture});
        audioThread=false;
        check(primary.position()==positions[i],"Shared tempo lost the fractional frame across a tempo interval");
    }
    audioThread=true;
    primary.render(denseAudio.data()+3,nullptr,6,{},nullptr,nullptr,
        {.inputTempo=std::span(shared).subspan(3),.outputFrameBase=3,.performanceMidi=&capture});
    audioThread=false;
    check(capture.saw(0,1,0x90,66)&&capture.saw(0,8,0x90,68),
        "Crossing two local tempo points changed the score or physical note onset");
    check(!audioAllocations&&!audioDeletions,"Sharing the Primary clock allocated or freed data in the callback");
}
void manualControl(){
    using engine::LaunchBoundary;
    using engine::LaunchInvalidation;
    using engine::LaunchPhase;
    using engine::StopMode;
    auto mixer=std::make_unique<LaunchMixer>(true);
    auto& primary=mixer->primary;
    auto& bank=mixer->secondary;
    engine::SegmentPlayback conductor;
    conductor.length=6144;
    conductor.tempos={{0,60}};
    conductor.settings.meters={{0,3,8,3}};
    for(const auto mode:{LaunchInvalidation::preserve,LaunchInvalidation::cutPrimary,LaunchInvalidation::cutAll}){
        primary.setPlan(launchPlan(.25f,6144));primary.start();
        bank.reset(launchRate);
        mixer->rendered=0;
        bank.launch(0,launchPlan(-.125f),0,LaunchBoundary::immediate,1);
        const auto held=mixer->block(133).back();
        check(held>0,"Primary and ordinary Secondary were not both audible");
        primary.queueControl(1,conductor.compile(launchRate),0,LaunchBoundary::beat,2,{},mode,5500);
        const auto before=mixer->block(7867);
        check(before[3867]==held&&before.back()==held&&primary.controlStatus(1).launch.phase==LaunchPhase::waiting,
            "Controlling Secondary started before its prepared Beat");
        const auto after=mixer->block(37);
        const auto affected=mode==LaunchInvalidation::preserve?after.front()==held:
            mode==LaunchInvalidation::cutPrimary?after.front()<0:after.front()==0;
        check(affected&&primary.controlStatus(1).active&&bank.status(0).active&&primary.controlSecondary()&&
            primary.currentTempo()==60&&primary.musicalPosition().measure==1,
            "Manual Control failed to take over at the prepared Beat or applied the wrong Cut Off scope");
        primary.stopControl(1,StopMode::beat);
        mixer->block(3963);
        check(primary.controlStatus(1).active&&primary.currentTempo()==60,"Manual Control stopped before the shared Beat");
        mixer->block(1);
        check(!primary.controlStatus(1).active&&primary.currentTempo()==120&&bank.status(0).active,
            "Stopping the Control slot did not restore the Primary tempo while leaving the other slot active");
        primary.collectRetired();
    }
    primary.setPlan(launchPlan(.25f));primary.start();
    bank.reset(launchRate);
    mixer->rendered=0;
    mixer->block(10);
    auto audible=launchPlan(.125f);
    audible.controlParameters=true;audible.controlTempoStart=0;
    primary.queueControl(2,std::move(audible),0,LaunchBoundary::immediate,3,{},LaunchInvalidation::preserve);
    mixer->block(18);
    const auto at=primary.controlStatus(2).position;
    primary.stopAt(StopMode::immediate,false);
    check(mixer->block(100).back()>0&&primary.controlStatus(2).position>at&&!primary.clockRunning(),
        "Stopping only the Primary interrupted the controlling Secondary");
    engine::PlaybackSettings hostCountIn;hostCountIn.countInBars=1;
    primary.publishPlan(launchPlan(.25f,6144,hostCountIn),false);
    const auto beforeCountIn=primary.controlStatus(2).position;
    primary.start();mixer->block(100);
    check(primary.controlStatus(2).active&&primary.controlSecondary()&&primary.countingIn()&&
        primary.controlStatus(2).position>beforeCountIn,"Primary replacement or count-in interrupted the active Control slot");
    primary.queueControl(3,conductor.compile(launchRate),0,LaunchBoundary::beat,4,{},LaunchInvalidation::preserve);
    primary.stopAt(StopMode::immediate,true);mixer->block(1);
    check(!primary.controlStatus(2).active&&primary.controlStatus(3).launch.phase==LaunchPhase::cancelled,
        "Full Stop left an active or pending Control slot");
    primary.collectRetired();
    primary.setPlan(launchPlan(0));mixer->rendered=0;
    engine::PlaybackSettings solo;
    solo.meters={{0,3,8,3}};
    solo.countInBars=1;solo.metronome=true;
    auto prepared=launchPlan(.25f,6144,solo);
    prepared.controlParameters=true;prepared.controlTempoStart=0;
    const auto priorSamples=primary.controlSampleFrames();
    primary.queueControl(0,std::move(prepared),0,LaunchBoundary::immediate,5,{},LaunchInvalidation::preserve);
    const auto countIn=mixer->block(6000);
    check(primary.controlStatus(0).countingIn&&primary.controlStatus(0).position==0&&primary.controlSampleFrames()==priorSamples&&
        std::abs(countIn[20])>.001f&&std::abs(countIn[2020])>.001f&&std::abs(countIn[4020])>.001f&&countIn.back()==0,
        "Standalone Control did not give a three-beat count-in before the score");
    const auto score=mixer->block(1);
    check(!primary.controlStatus(0).countingIn&&primary.controlStatus(0).active&&score.front()>0,
        "Standalone Control missed the score start at the count-in boundary");
    check(!audioAllocations&&!audioDeletions,"Manual Control allocated or freed a plan on the audio thread");
}
void audioPath(){
    engine::SegmentPlayback segment;
    segment.length=48;
    segment.notes={{0,48,0,60,127},{0,48,8,60,127},{0,48,9,60,127}};
    for(const auto channel:{0u,8u,9u}){
        engine::Sample sample;
        sample.pchannel=channel;sample.mono.assign(16,channel==0?.25f:channel==8?.125f:.75f);
        sample.sampleRate=launchRate;sample.loopLength=16;sample.envelope={0,0,1,0};
        segment.samples.push_back(std::move(sample));
    }
    engine::AudioPath routing;
    routing.buffers={{2,.5f,0,{engine::AudioSend{2,.5f}}},{2,0,1,{}},{2,1,0,{}}};
    routing.routes={{8,1,{1}},{0,1,{0}}}; // Physical and route order differ.
    const auto assign=[](engine::SegmentPlayback& doc,const engine::AudioPath& path){
        doc.audioPath=std::make_shared<const engine::AudioPathPlan>(engine::AudioPathPlan::compile(path));
    };
    assign(segment,routing);
    engine::Renderer renderer;
    const auto play=[&](const auto& material,int frames){
        renderer.setPlan(material.compile(launchRate));renderer.start();
        std::vector<float> left(frames),right(frames);
        audioThread=true;renderer.render(left.data(),right.data(),frames);audioThread=false;
        return std::pair(std::move(left),std::move(right));
    };
    const auto [dryLeft,dryRight]=play(segment,500);
    const auto pcm=[](double v){return std::tanh(v*.3*.70710678*.45);};
    check(std::abs(dryLeft[0]-pcm(.25))<1e-7&&std::abs(dryRight[0]-pcm(.125))<1e-7&&
        dryLeft[250]==0&&dryRight[250]==0&&renderer.dlsFrames()==250,
        "PChannel fan-out, unmapped channel isolation, buffer level, pan, or Send gain changed");
    const engine::AudioReverb reverb{.1,1,1,1,.3f};
    routing.buffers[0].effects.push_back(reverb);
    assign(segment,routing);
    const auto [preLeft,preRight]=play(segment,500);
    check(preLeft[300]!=0&&preRight[300]==0&&!renderer.clockRunning()&&renderer.playing(),
        "Waves approximation did not produce an isolated natural tail");
    std::swap(routing.buffers[0].effects[0],routing.buffers[0].effects[1]);
    assign(segment,routing);
    const auto [postLeft,postRight]=play(segment,500);
    check(std::equal(preLeft.begin(),preLeft.begin()+230,postLeft.begin())&&
        std::abs(postLeft[300]-2*preLeft[300])<1e-5&&postRight==preRight,
        "Moving Send across Waves Reverb did not change the tap point");
    renderer.stop(false);
    check(energy(output(renderer,400))==0&&!renderer.playing(),"Stop leaked an AudioPath effect tail");
    renderer.start();
    check(output(renderer,500)==postLeft,"Restart did not clear and repeat the AudioPath state");
    check(energy(output(renderer,2500))>0&&!renderer.playing(),"The natural effect tail did not drain");
    renderer.start();output(renderer,170);renderer.stop(true);
    check(energy(output(renderer,500))==0,"Panic leaked an AudioPath buffer");

    auto scriptSegment=segment;
    scriptSegment.length=192;
    for(auto& note:scriptSegment.notes)note.duration=144;
    renderer.queueLaunch(scriptSegment.compile(launchRate),0,engine::LaunchBoundary::immediate,1,false);
    const auto scriptPrefix=output(renderer,250);
    check(std::equal(scriptPrefix.begin(),scriptPrefix.end(),postLeft.begin())&&renderer.clockRunning(),
        "The Script launch did not feed the same signal into its AudioPath");
    const auto scriptSampled=renderer.dlsFrames();
    renderer.stopLaunch(1);
    const auto scriptTail=output(renderer,250);
    check(std::equal(scriptTail.begin(),scriptTail.end(),postLeft.begin()+250)&&
        renderer.dlsFrames()==scriptSampled&&!renderer.clockRunning()&&renderer.playing(),
        "Script Stop must cut the score immediately and let the AudioPath decay");
    check(energy(output(renderer,2500))>0&&!renderer.playing(),"The Script Stop tail did not become silent");

    renderer.queueLaunch(scriptSegment.compile(launchRate),0,engine::LaunchBoundary::immediate,2,false);
    output(renderer,250);
    renderer.stopLaunch(2);
    check(energy(output(renderer,250))>0,"Script Stop did not leave a tail for Panic to clear");
    renderer.stop(true);
    check(energy(output(renderer,500))==0&&!renderer.playing(),"Panic left the Script Stop tail active");

    routing.buffers[0].effects.push_back(engine::AudioFileOutput{1});
    routing.buffers[1].effects.push_back(engine::AudioFileOutput{0});
    routing.buffers[2].effects.push_back(engine::AudioFileOutput{2});
    auto capturePath=engine::AudioPathPlan::compile(routing);
    capturePath.fileOutput={42,3,{}};
    segment.audioPath=std::make_shared<const engine::AudioPathPlan>(std::move(capturePath));
    std::vector<engine::detail::Stereo> captured(3*502);
    engine::FileOutputBlock tap{42,502,captured};
    std::vector<float> captureLeft(500),captureRight(500);
    renderer.setPlan(segment.compile(launchRate));renderer.start();
    engine::RenderTiming timing;
    timing.fileOutput=&tap;timing.fileOutputOffset=2;
    audioThread=true;
    renderer.render(captureLeft.data(),captureRight.data(),500,{},nullptr,nullptr,timing);
    audioThread=false;
    const auto expected=.125f*.3f*.70710678f;
    const auto direct=std::span(captured).subspan(502,502);
    const auto send=std::span(captured).subspan(2*502);
    check(captureLeft==postLeft&&captureRight==postRight&&captured[1].left==0&&
        std::abs(captured[2].left-expected)<1e-7&&captured[2].left==captured[2].right&&captured[302].left==0&&
        std::abs(direct[2].left-2*expected)<1e-7&&direct[302].left!=0&&
        send[302].left==direct[302].left*.5f,
        "FileOutput altered the mix, ignored effect order or buffer isolation, or applied final gain");
    std::fill(captured.begin(),captured.end(),engine::detail::Stereo{});
    tap.pathKey=43;
    renderer.setPlan(segment.compile(launchRate));renderer.start();
    renderer.render(captureLeft.data(),captureRight.data(),500,{},nullptr,nullptr,timing);
    check(captureLeft==postLeft&&std::all_of(captured.begin(),captured.end(),
        [](const auto& sample){return sample.left==0&&sample.right==0;}),"Another AudioPath leaked into the capture");

    engine::SegmentPlayback parent;
    parent.length=144;
    assign(parent,{{{2,1,1,{}}},{{0,1,{0}}}});
    auto child=std::make_shared<engine::SegmentPlayback>(segment);
    child->notes={{0,48,9,60,127}};
    assign(*child,{{{2,1,1,{}}},{{9,1,{0}}}});
    parent.triggers={{0,0,child},{48,0,child,engine::TriggerRole::secondary,engine::LaunchBoundary::immediate,1,true}};
    const auto [ownership,unused]=play(parent,750);
    check(energy(std::vector<float>(ownership.begin(),ownership.begin()+250))==0&&ownership[250]>0&&ownership[500]==0,
        "A SegmentRef ignored inherited routing or its Use AudioPath flag");

    engine::SegmentPlayback impulse;
    impulse.length=4;
    engine::WaveClip wave;
    wave.left=std::make_shared<const std::vector<float>>(1,.4f);
    wave.sampleRate=launchRate;wave.duration=1250;wave.pchannel=11;
    impulse.waves={wave};
    engine::AudioEcho echo{.30f,0,{.001,.003}};
    echo.automation[0].clockTime={{0,.008,0,{0,0,.25f,.25f}},
        {.0015,.002,.0015,{0,0,.50f,.75f}}};
    assign(impulse,{{{2,1,1,{echo}},{2,1,1,{}}},{{10,1,{0}},{11,1,{1}}}});
    const auto [referenceLeft,referenceRight]=play(impulse,32);
    impulse.waves.front().pchannel=10;
    const auto [echoLeft,echoRight]=play(impulse,32);
    const auto scaled=[](float dry,float gain){return std::tanh(std::atanh(dry)*gain);};
    check(referenceLeft[0]>0&&referenceRight[0]>0&&referenceLeft[8]==0&&referenceRight[24]==0&&
        std::abs(echoLeft[0]-scaled(referenceLeft[0],.75f))<1e-7f&&
        std::abs(echoLeft[8]-scaled(referenceLeft[0],.25f))<1e-7f&&echoRight[8]==0&&
        std::abs(echoRight[24]-scaled(referenceRight[0],.75f))<1e-7f&&echoLeft[24]==0&&
        echoRight[25]==0&&!renderer.clockRunning()&&!renderer.playing(),
        "Echo routes, independent delays, clock automation or natural tail changed");
    renderer.start();output(renderer,4);renderer.stop();
    check(energy(output(renderer,32))==0,"Stop leaked Echo delay memory");

    engine::AudioEcho current{.30f,0,{.100,.100}};
    current.automation[0].clockTime={{.004,.008,.004,{0,0,.8f,.9f,music::ParameterShape::linear,1}},
        {0,.01,0,{0,0,.15f,.55f,music::ParameterShape::linear,1}}};
    const auto currentPlan=engine::AudioPathPlan::compile({{{2,1,1,{current}}},{{10,1,{0}}}});
    engine::detail::AudioPathMixer automation(currentPlan,launchRate);
    const auto sample=[&](double seconds){
        automation.setPosition(0,seconds);
        automation.add(10,{1,1});
        return automation.process().left;
    };
    check(std::abs(sample(0)-.85f)<1e-6f&&std::abs(sample(.004)-.69f)<1e-6f&&
        std::abs(sample(.006)-.395f)<1e-6f&&std::abs(sample(.009)-.1f)<1e-6f,
        "Start From Current did not sample the active curve at the authored boundary and retain the final value");
    check(audioAllocations.load()==0&&audioDeletions.load()==0,"AudioPath mixer allocated on the callback");
}
void directTransitionMarkers(){
    using Boundary=engine::LaunchBoundary;
    using Phase=engine::LaunchPhase;
    constexpr double rate=8000;
    engine::SegmentPlayback source,target;
    source.length=24576;target.length=12288;
    source.tempos=target.tempos={{0,100}};
    source.waves=launchPlan(.25f,source.length).waves;
    target.waves=launchPlan(-.5f,target.length).waves;
    source.playMarkers={7104};
    source.launchMarkers={{1,{7104},{5184}}};
    target.launchMarkers={{1,{1920},{2496}}};
    const auto host=source.compile(rate),destination=target.compile(rate);
    auto renderer=std::make_unique<engine::Renderer>();
    const auto test=[&](const auto& from,const auto& to,music::Tick request,music::Tick due,music::Tick start,
            Boundary boundary,std::optional<engine::LaunchAlignment> alignment,bool preferMarker){
        renderer->setPlan(from);renderer->start();
        const auto frames=from.tempo.sample(request,rate);
        output(*renderer,static_cast<int>(frames));
        renderer->queueLaunch(to,0,boundary,1,false,{},alignment,{},0,false,{},false,preferMarker);
        std::vector<float> samples(static_cast<std::size_t>(from.tempo.sample(due,rate)-frames+1));
        audioThread=true;
        renderer->render(samples.data(),nullptr,static_cast<int>(samples.size()));
        audioThread=false;
        check(std::all_of(samples.begin(),std::prev(samples.end()),[](auto v){return v>0;})&&samples.back()<0,
            "Direct Transition missed the expected source boundary");
        const auto launch=renderer->launchStatus();
        const auto entry=to.tempo.sample(start,rate);
        if(launch.phase!=Phase::started||launch.sourceTick!=due||renderer->position()!=entry+1)
            throw std::runtime_error("Direct Transition at tick "+std::to_string(due)+
                " reported source tick "+std::to_string(launch.sourceTick.value_or(-1))+
                " and destination frame "+std::to_string(renderer->position())+
                " for entry "+std::to_string(entry));
    };
    test(host,destination,3440,3840,0,Boundary::beat,{},false);
    test(host,destination,3440,7104,0,Boundary::beat,{},true);
    test(host,destination,7280,7680,0,Boundary::beat,{},true);

    auto repeating=source;
    repeating.settings.repeats=1;
    repeating.settings.loopEnd=9216;
    // A marker already passed in the first iteration takes precedence
    // over a Beat while its next occurrence is reachable through a wrap.
    renderer->setPlan(repeating.compile(rate));renderer->start();
    output(*renderer,45500);
    renderer->queueLaunch(destination,0,Boundary::beat,2,false,{},{},{},0,false,{},false,true);
    const auto throughLoop=output(*renderer,56501);
    check(throughLoop[throughLoop.size()-2]>0&&throughLoop.back()<0&&renderer->launchStatus().sourceTick==7104,
        "Direct Transition fell back while a marker was still reachable across a repeat");

    repeating.playMarkers={9216};
    repeating.settings.loopStart=1536;
    for(const auto repeats:{1u,UINT32_MAX}){
        repeating.settings.repeats=repeats;
        auto atEnd=repeating.compile(rate);
        const auto beforeEnd=atEnd.loopEnd-1;
        const auto pass=atEnd.loopEnd-atEnd.loopStart;
        renderer->setPlan(std::move(atEnd));
        renderer->start();
        output(*renderer,static_cast<int>(beforeEnd));
        renderer->queueLaunch(destination,0,Boundary::immediate,3,false,{},{},{},0,false,{},false,true);
        const auto endMarker=output(*renderer,repeats==1?static_cast<int>(pass+2):1);
        check(std::all_of(endMarker.begin(),std::prev(endMarker.end()),[](float v){return v>0;})&&endMarker.back()<0&&
            renderer->launchStatus().phase==Phase::started,
            "A marker at the loop end was taken during a repeat or kept an infinite loop waiting");
    }

    const engine::LaunchAlignment beat{Boundary::measure,engine::ValidStart::beat,false,true};
    const engine::LaunchAlignment bar{Boundary::measure,engine::ValidStart::measure,false,true};
    test(host,destination,3440,5568,2496,Boundary::immediate,beat,false);
    test(host,destination,3440,5568,2496,Boundary::immediate,bar,false);
    target.launchMarkers={{1,{1920},{}}};
    const auto plain=target.compile(rate);
    test(host,plain,3440,3840,768,Boundary::immediate,beat,false);
    test(host,plain,3440,6144,0,Boundary::immediate,bar,false);
    test(host,plain,3440,3840,0,Boundary::immediate,
        engine::LaunchAlignment{Boundary::beat,engine::ValidStart::beat,false,true},false);
    test(host,plain,3440,3840,3840,Boundary::immediate,
        engine::LaunchAlignment{Boundary::end,engine::ValidStart::beat,false,true},false);
}
void alignedLaunches(){
    directTransitionMarkers();
    using Boundary=engine::LaunchBoundary;
    const engine::LaunchAlignment alignment{Boundary::measure,engine::ValidStart::beat};
    engine::SegmentPlayback source;
    source.length=4608;source.tempos={{0,120},{1152,60}};
    engine::SegmentPlayback target;
    target.length=2304;target.tempos={{0,60}};
    target.settings.meters={{0,3,8,5}};
    target.launchMarkers={{1,{}, {1280}}};
    engine::WaveClip wave;
    std::vector<float> pcm(24000,.25f);
    std::fill(pcm.begin(),pcm.begin()+13000,-.125f);
    wave.left=std::make_shared<const std::vector<float>>(std::move(pcm));
    wave.sampleRate=8000;wave.duration=30000000;
    target.waves={wave};
    const auto host=source.compile(8000),destination=target.compile(8000);
    const auto request=host.tempo.sample(1000,8000);
    const auto gap=host.tempo.sample(1088,8000)-request;
    const auto targetStart=destination.tempo.sample(192,8000);
    auto renderer=std::make_unique<engine::Renderer>();
    renderer->setPlan(host);renderer->start();
    output(*renderer,static_cast<int>(request));
    renderer->queueLaunch(destination,targetStart,Boundary::immediate,1,false,{},alignment);
    std::array<float,800> rendered{};
    audioThread=true;
    renderer->render(rendered.data(),nullptr,static_cast<int>(rendered.size()));
    audioThread=false;
    const auto onset=rendered.begin()+gap;
    check(std::all_of(rendered.begin(),onset,[](auto v){return v==0;})&&
        *onset>0&&renderer->launchStatus().phase==engine::LaunchPhase::started,
        "Aligned Direct Transition did not wait for the destination Enter marker or use its PCM phase");

    renderer->setPlan(host);renderer->start();
    output(*renderer,static_cast<int>(request));
    auto bank=std::make_unique<engine::SecondaryBank>();bank->reset(8000);
    bank->launch(0,destination,targetStart,Boundary::immediate,2,alignment);
    std::array<engine::PerformanceParameters,800> parameters;
    engine::LaunchBoundaries observed;
    audioThread=true;
    renderer->render(rendered.data(),nullptr,static_cast<int>(rendered.size()),{},&observed,nullptr,{{},{},nullptr,parameters});
    bank->mix(rendered.data(),nullptr,static_cast<int>(rendered.size()),observed,{},parameters);
    audioThread=false;
    const auto secondary=bank->status(0);
    check(std::all_of(rendered.begin(),onset,[](auto v){return v==0;})&&*onset>0&&secondary.playing&&
          secondary.position>=1344&&secondary.position<=1346,
          "Aligned Secondary lost the source sample position or tempo change");
    check(!audioAllocations&&!audioDeletions,"Align allocated or freed memory in the audio callback");

    renderer->setPlan(host);renderer->start();
    output(*renderer,static_cast<int>(request));
    renderer->queueLaunch(destination,targetStart,Boundary::immediate,3,false,{},alignment);
    check(energy(output(*renderer,128))==0&&renderer->launchStatus().phase==engine::LaunchPhase::waiting,
          "Alignment did not wait across callbacks");
    renderer->stopLaunch(3);
    check(energy(output(*renderer,800))==0&&renderer->launchStatus().phase==engine::LaunchPhase::cancelled,
          "Cancelling an aligned launch still sounded the target");

    auto control=std::make_shared<engine::SegmentPlayback>();
    control->length=2304;control->tempos={{0,120}};control->settings.meters={{0,3,8,5}};
    source.triggers={{768,0,control,engine::TriggerRole::control}};
    renderer->setPlan(source.compile(8000));renderer->start();
    output(*renderer,static_cast<int>(request));
    renderer->queueLaunch(destination,targetStart,Boundary::immediate,4,false,{},
        engine::LaunchAlignment{Boundary::measure,engine::ValidStart::tick});
    output(*renderer,1);
    check(renderer->launchStatus().phase==engine::LaunchPhase::started&&renderer->tick()==424,
          "Aligned Direct Transition ignored the current Control Secondary meter phase");
}
void endReferences(){
    using Boundary=engine::LaunchBoundary;
    using Role=engine::TriggerRole;
    auto hit=std::make_shared<engine::SegmentPlayback>();
    hit->name="End cue";
    hit->length=384;
    engine::WaveClip wave;
    wave.left=std::make_shared<const std::vector<float>>(std::vector<float>{.25f});
    wave.sampleRate=8000;wave.duration=2500000;wave.loopLength=1;
    hit->waves.push_back(wave);
    auto child=std::make_shared<engine::SegmentPlayback>();
    child->length=384;
    child->triggers.push_back({96,0,hit,Role::secondary,Boundary::end});
    engine::SegmentPlayback source;
    source.length=1536;
    source.settings.loopStart=384;source.settings.loopEnd=1152;source.settings.repeats=2;
    source.triggers.push_back({192,0,child});
    const auto plan=source.compile(8000);
    engine::Renderer renderer;
    renderer.setPlan(plan);
    renderer.start();
    constexpr int end=16000;
    std::vector<float> rendered(end+2300);
    engine::LaunchBoundaries boundaries;
    audioThread=true;
    renderer.render(rendered.data(),nullptr,static_cast<int>(rendered.size()),{},&boundaries);
    audioThread=false;
    check(boundaries.end==end&&energy(rendered,0)==energy(rendered,end)&&rendered[end]!=0&&rendered[end+2000]==0,
          "End cue did not wait for the Primary's final pass after its requesting child ended");
    check(renderer.waveFrames()==2000&&!renderer.triggerDrops(),"End cue duplicated or dropped");
    renderer.start();
    output(renderer,3000);
    renderer.stop(true);
    check(energy(output(renderer,end+2300))==0,"Panic launched a previously reserved end cue");

    source.triggers={{192,0,hit,Role::primary,Boundary::end}};
    renderer.setPlan(source.compile(8000));
    renderer.start(7000);
    std::vector<float> sought(1200);
    audioThread=true;
    renderer.render(sought.data(),nullptr,static_cast<int>(sought.size()));
    audioThread=false;
    const auto replacement=renderer.referencedPrimary();
    check(energy(sought)==energy(sought,1000)&&sought[1000]!=0&&replacement&&replacement->name=="End cue",
          "Seeking past the loop end lost the pending Primary replacement");
    check(!audioAllocations&&!audioDeletions,"End references allocated or freed data in the callback");
}
void waveStreaming(){
    std::vector<std::uint8_t> pcm(500000,150);
    std::fill(pcm.begin()+360000,pcm.end(),204);
    engine::WaveClip wave;
    wave.duration=100000000;
    wave.stream=std::make_shared<const engine::WaveStream>(pcm,1,8,24000,false);
    const auto plan=engine::RenderPlan::compile({},music::TempoMap{},15360,48000,{}, {},{}, {},{wave});
    engine::Renderer renderer;
    renderer.setPlan(plan);
    std::array<float,256> left{},right{};
    const auto play=[&](std::int64_t frame,std::uint8_t sample){
        renderer.start(frame);
        audioThread=true;
        renderer.render(left.data(),right.data(),static_cast<int>(left.size()));
        audioThread=false;
        const auto expected=std::tanh((int(sample)-128)/128.0f*.70710678f*.45f);
        check(std::all_of(left.begin(),left.end(),[=](float v){return std::abs(v-expected)<1e-7;})&&left==right,
              "Streamed mono PCM was incorrect at the prepared start or seek");
    };
    play(0,150);
    play(410000,204);
    check(!renderer.waveStreamMisses()&&renderer.waveFrames()==512,"Prepared streaming start or seek missed PCM");
    check(!audioAllocations&&!audioDeletions,"Wave stream allocated or freed storage during audio rendering");
}
void waveInvalidation(){
    constexpr double rate=8000;
    using engine::LaunchBoundary;
    engine::WaveClip ramp;
    ramp.sampleRate=rate;ramp.clockTime=false;ramp.duration=768;ramp.loopLength=64;
    std::vector<float> pcm(64);
    for(std::size_t i=0;i<pcm.size();++i)pcm[i]=static_cast<float>(i+1)/256;
    ramp.left=std::make_shared<const std::vector<float>>(pcm);
    engine::SegmentPlayback segment;
    segment.length=1536;segment.settings.loopStart=96;segment.settings.loopEnd=288;segment.settings.repeats=2;
    segment.waves={ramp};
    auto renderer=std::make_unique<engine::Renderer>();
    const auto render=[&](int frames,std::span<const double> tempo={}){
        std::vector<float> left(frames),right(frames);
        audioThread=true;renderer->render(left.data(),right.data(),frames,{},nullptr,nullptr,{{},tempo});audioThread=false;
        return std::pair(std::move(left),std::move(right));
    };
    const auto sample=[](double value){return std::tanh(value*std::sqrt(.5)*.45);};
    renderer->setPlan(segment.compile(rate));renderer->start();
    const auto unflagged=render(1600).first;
    check(std::abs(unflagged[1500]-sample(pcm[500%64]))<1e-7,"Ordinary Wave did not chase the Segment loop start");
    segment.waves.front().ignoreSegmentLoops=true;
    renderer->setPlan(segment.compile(rate));renderer->start();
    const auto continuous=render(4500).first;
    for(std::size_t i=0;i<continuous.size();++i)
        check(std::abs(continuous[i]-(i<4000?sample(pcm[i%64]):0))<1e-7,"Loop protection reset phase, retriggered or extended a Wave");
    check(renderer->completedLoops()==2,"Loop protection changed the Segment loop count");
    auto atSeam=segment;
    atSeam.waves.front().time=96;
    renderer->setPlan(atSeam.compile(rate));renderer->start();
    const auto seam=render(4600).first;
    for(std::size_t i=0;i<seam.size();++i)
        check(std::abs(seam[i]-(i>=500&&i<4500?sample(pcm[(i-500)%64]):0))<1e-7,"Wave restarted on its onset at a loop seam");
    renderer->setPlan(segment.compile(rate));
    renderer->start();
    const auto slower=render(8010,std::vector<double>(8010,60)).first;
    for(std::size_t i=0;i<slower.size();++i)
        check(std::abs(slower[i]-(i<8000?sample(pcm[i%64]):0))<1e-7,"Carried music-time Wave ignored shared tempo or changed PCM rate");

    auto child=std::make_shared<engine::SegmentPlayback>(segment);
    engine::SegmentPlayback parent;
    parent.length=3072;parent.triggers={{192,0,child}};
    renderer->setPlan(parent.compile(rate));renderer->start();
    const auto nested=render(5100).first;
    for(std::size_t i=0;i<nested.size();++i)
        check(std::abs(nested[i]-(i>=1000&&i<5000?sample(pcm[(i-1000)%64]):0))<1e-7,"A SegmentRef did not carry its own looping Wave");

    engine::WaveClip background=ramp;
    background.left=std::make_shared<const std::vector<float>>(64,.5f);
    background.clockTime=true;background.duration=5000000;background.noInvalidate=true;
    engine::SegmentPlayback old;
    old.length=1536;old.sourceKey="transition source";old.waves={background};
    old.audioPath=std::make_shared<const engine::AudioPathPlan>(engine::AudioPathPlan::compile({{{2,.5f,.25f,{}}},{{0,1,{0}}}}));
    engine::WaveClip shortClip=background;
    shortClip.left=std::make_shared<const std::vector<float>>(64,-.125f);
    shortClip.duration=2500000;shortClip.noInvalidate=false;
    engine::SegmentPlayback next;
    next.length=1536;next.waves={shortClip};
    engine::SegmentPlayback empty;
    empty.length=1536;
    renderer->setPlan(segment.compile(rate));renderer->start();render(1600);
    renderer->queueLaunch(empty.compile(rate),0,LaunchBoundary::immediate,1,false);
    check(energy(render(64).first)==0,"Loop-only protection survived a subsequent Primary switch");
    renderer->setPlan(empty.compile(rate));
    renderer->queueLaunch(old.compile(rate),0,LaunchBoundary::immediate,1,false);
    check(std::abs(render(1000).first.back()-sample(.25))<1e-7,"Initial AudioPath route is wrong");
    renderer->queueLaunch(next.compile(rate),0,LaunchBoundary::immediate,2,false);
    const auto transition=render(1);
    check(std::abs(transition.first.front()-sample(.125))<1e-7&&std::abs(transition.second.front())<1e-7,
        "No Invalidate did not keep the old AudioPath across a queued transition");
    renderer->collectRetired();
    const auto tail=render(3001).first;
    check(std::abs(tail[1998]-sample(.125))<1e-7&&std::abs(tail[1999]-sample(.25))<1e-7&&
        std::abs(tail[2998]-sample(.25))<1e-7&&tail[2999]==0,"Continued Wave missed the original wall-clock end or old route retired early");
    renderer->collectRetired();

    renderer->queueLaunch(old.compile(rate),0,LaunchBoundary::immediate,3,false);render(1000);
    renderer->queueLaunch(next.compile(rate),0,LaunchBoundary::immediate,4,false);render(1);
    renderer->stopLaunch(3);
    check(std::abs(render(1).first[0]-sample(-.125))<1e-7&&renderer->launchStatus().token==4,
        "Stopping the previous Script Primary also stopped the destination or left its Wave running");
    renderer->stop(true);
    check(energy(render(64).first)==0&&!renderer->playing(),"Panic left a carried Wave or AudioPath active");

    auto changed=old;
    changed.waves.front().noInvalidate=false;changed.waves.front().gain=.25;
    renderer->setPlan(old.compile(rate));renderer->start();render(900);
    renderer->publishPlan(changed.compile(rate),true);
    check(std::abs(render(1).first[0]-sample(.25))<1e-7,"Live edit restarted or doubled an already protected Wave");
    renderer->collectRetired();renderer->stop();
    check(energy(render(64).first)==0&&!renderer->playing(),"Immediate Stop left the previous playback plan audible");
    renderer->start();check(std::abs(render(1).first[0]-sample(.0625))<1e-7,"Explicit restart did not use the edited Wave");
    check(audioAllocations.load()==0&&audioDeletions.load()==0,"Wave continuation allocated or destroyed memory on the callback");
}
void segmentInvalidation(){
    using engine::LaunchBoundary;using engine::LaunchInvalidation;
    const auto tone=[](std::uint32_t channel,std::uint8_t pitch,float pcm){
        auto segment=std::make_shared<engine::SegmentPlayback>();
        segment->length=3072;
        segment->notes.push_back({0,2304,channel,pitch,100});
        engine::Sample sample;
        sample.mono.assign(64,pcm);sample.sampleRate=8000;sample.loopLength=64;
        sample.pchannel=channel;sample.envelope={0,0,1,0};segment->samples.push_back(std::move(sample));
        return segment;
    };
    auto secondary=tone(2,65,.25f);
    secondary->notes.push_back({1536,192,2,67,100});
    auto destination=std::make_shared<engine::SegmentPlayback>();destination->length=768;
    auto host=tone(1,60,.75f);
    auto expression=cc(384,11,127);expression.channel=1;expression.duration=1152;expression.shape=2;
    expression.end=32;expression.flags=1;expression.reset=67;expression.resetDuration=192;
    host->curves.push_back(expression);
    host->notes.push_back({1200,384,1,72,100});
    engine::WaveClip wave;wave.left=std::make_shared<const std::vector<float>>(32,.25f);
    wave.sampleRate=8000;wave.duration=11250000;wave.loopLength=32;wave.pchannel=3;
    host->waves.push_back(wave);
    struct Capture final:engine::MidiSink,engine::PerformanceMidiSink {
        struct Item {std::uint64_t frame;music::MidiMessage message;unsigned layer;};
        std::array<Item,1024> items{},wire{};
        std::size_t count=0,wired=0;
        void send(music::MidiMessage m,int at) noexcept override{if(wired<wire.size())wire[wired++]={static_cast<std::uint64_t>(at),m,0};}
        void reset(int) noexcept override{}
        void input(const engine::LiveMidi&,music::Tick,std::uint64_t,bool,int) noexcept override{}
        void boundary(engine::MidiBoundary,music::Tick,music::Tick,std::uint64_t,int) noexcept override{}
        void message(engine::PerformanceMidiSource source,std::uint64_t frame,music::MidiMessage m,bool init,std::size_t) noexcept override{
            if(!init&&count<items.size())items[count++]={frame,m,source.layer};
        }
        void reset(engine::PerformanceMidiSource,std::uint64_t) noexcept override{}
        void clock(unsigned,std::uint64_t,engine::PerformanceMidiClock) noexcept override{}
        void endBlock(std::uint64_t) noexcept override{}
        void outputStopped() noexcept override{}
    } capture;
    auto renderer=std::make_unique<engine::Renderer>();
    renderer->setMidiSink(&capture);
    std::vector<float> audio(16000);
    const auto render=[&](LaunchInvalidation mode){
        host->triggers={{0,0,secondary},{768,0,destination,engine::TriggerRole::primary,LaunchBoundary::immediate,
            1,false,{},false,mode}};
        renderer->setPlan(host->compile(8000));renderer->start();capture.count=capture.wired=0;
        audioThread=true;
        renderer->render(audio.data(),nullptr,static_cast<int>(audio.size()),{},nullptr,nullptr,
            {.outputFrameBase=0,.performanceMidi=&capture});
        audioThread=false;
    };
    const auto saw=[&](std::uint64_t frame,unsigned status,unsigned data1,unsigned data2){
        return std::any_of(capture.items.begin(),capture.items.begin()+capture.count,[&](const auto& item){
            return item.frame==frame&&item.layer==0&&item.message.status==status&&item.message.data1==data1&&item.message.data2==data2;
        });
    };
    render(LaunchInvalidation::preserve);
    const auto held=audio[4000];
    check(held>.01f&&audio[7500]<held&&audio[10000]>0&&audio[13000]==0&&saw(12000,0x80,60,0)&&
        saw(9000,0xb0,11,67),"No Invalidate lost the held note, in-flight curve, or Wave across the switch");
    check(std::none_of(capture.items.begin(),capture.items.begin()+capture.count,[](const auto& item){
        return item.message.status==0x90&&item.message.data1==72;
    }),"No Invalidate started an unscheduled note from the old score");
    check(std::any_of(capture.wire.begin(),capture.wire.begin()+capture.wired,[](const auto& item){
        return item.frame==12000&&item.message.status==0x80&&item.message.data1==60;
    }),"MIDI output lost the original held note release");
    render(LaunchInvalidation::cutPrimary);
    const auto secondaryOnly=audio[4000];
    check(secondaryOnly>0&&secondaryOnly<held,"Primary-only invalidation did not retain just the Secondary");
    check(saw(4000,0xb0,11,67),"Primary-only invalidation missed the old curve reset");
    render(LaunchInvalidation::cutAll);
    check(audio[4000]==0&&audio[7999]==0&&audio[8001]>0&&saw(4000,0xb0,11,67),
        "Full invalidation did not cut and regenerate the Secondary from its current position");

    host->triggers.clear();renderer->setPlan(host->compile(8000));renderer->start();output(*renderer,2000);
    renderer->queueLaunch(destination->compile(8000),0,LaunchBoundary::immediate,1,false,{},{},LaunchInvalidation::preserve);
    const auto preserved=output(*renderer,80);
    renderer->collectRetired();
    check(energy(preserved)>0&&energy(output(*renderer,80))>0,"A manual Transition lost the outgoing plan");
    renderer->stop(true);
    check(energy(output(*renderer,80))==0&&!renderer->playing(),"Panic left continued score audio playing");

    auto bank=std::make_unique<engine::SecondaryBank>();
    renderer->setMidiSink(nullptr);
    std::array<engine::PerformanceParameters,128> trace{};
    std::array<float,128> mixed{};
    const auto block=[&]{
        engine::LaunchBoundaries boundaries;
        audioThread=true;
        renderer->render(mixed.data(),nullptr,static_cast<int>(mixed.size()),{},&boundaries,nullptr,{.outputParameters=trace});
        bank->mix(mixed.data(),nullptr,static_cast<int>(mixed.size()),boundaries,{},trace);
        audioThread=false;
    };
    const auto switchWithSecondary=[&](LaunchInvalidation mode){
        bank->reset(8000);
        renderer->setPlan(host->compile(8000));renderer->start();
        bank->launch(0,secondary->compile(8000),0,LaunchBoundary::immediate,10);
        block();
        renderer->queueLaunch(destination->compile(8000),0,LaunchBoundary::immediate,2,false,{},{},mode);
        block();
        check(bank->status(0).active,"Invalidation stopped the independently launched Secondary timeline");
        return mixed.back();
    };
    check(switchWithSecondary(LaunchInvalidation::cutPrimary)>0&&switchWithSecondary(LaunchInvalidation::cutAll)==0,
        "The secondary bank did not distinguish Primary-only from full invalidation");
    check(!audioAllocations&&!audioDeletions,"Invalidation allocated or destroyed data in the callback");
}
void nestedInvalidation(){
    using engine::LaunchBoundary;
    using engine::LaunchInvalidation;
    const auto segment=[](std::uint8_t pitch,unsigned pchannel,music::Tick duration){
        auto plan=std::make_shared<engine::SegmentPlayback>();
        plan->length=3072;
        plan->notes={{0,duration,pchannel,pitch,127}};
        engine::Sample sample;
        sample.sampleRate=launchRate;sample.mono.assign(32,.4f);sample.loopLength=32;
        sample.envelope={0,0,1,0};sample.pchannel=pchannel;
        plan->samples.push_back(std::move(sample));
        return plan;
    };
    auto primaryStyle=segment(60,0,1152);
    primaryStyle->notes.push_back({1728,192,0,61,127});
    auto childStyle=segment(65,2,1536);
    childStyle->notes.push_back({1536,192,2,66,127});
    auto child=segment(70,1,1536);
    child->notes.push_back({1536,192,1,71,127});
    child->styleTracks={{1,{{0,3072,7,{{{0,0,100},childStyle}}}}}};
    auto grandchild=segment(80,3,96);
    grandchild->length=192;
    child->triggers={{700,0,grandchild,engine::TriggerRole::secondary,LaunchBoundary::beat}};
    child->scripts={{900,900,engine::ScriptCueTiming::atTime,1,{},"Retained", {}}};
    engine::AudioPath path;
    path.buffers={{2,0,1,{}}};path.routes={{1,3,{0}}};
    child->audioPath=std::make_shared<const engine::AudioPathPlan>(engine::AudioPathPlan::compile(path));
    engine::SegmentPlayback host;
    host.length=6144;
    host.settings.meters={{0,4,4,4}};
    host.meterTracks={{1,host.settings.meters}};
    host.styleTracks={{1,{{0,3072,7,{{{0,0,100},primaryStyle}}}}}};
    host.triggers={{0,0,child,engine::TriggerRole::secondary,LaunchBoundary::immediate,1,true}};
    engine::SegmentPlayback destination;
    destination.length=6144;
    destination.settings.meters={{0,3,8,3}};
    destination.meterTracks={{1,destination.settings.meters}};

    struct Capture final:engine::PerformanceMidiSink {
        struct Event {unsigned layer;std::uint64_t frame;music::MidiMessage message;};
        std::array<Event,64> notes{};
        std::array<std::pair<unsigned,std::uint64_t>,64> resets{};
        std::size_t count=0,resetCount=0;
        void message(engine::PerformanceMidiSource source,std::uint64_t frame,music::MidiMessage m,bool init,std::size_t) noexcept override {
            if(!init&&(m.status==0x90||m.status==0x80)&&count<notes.size())notes[count++]={source.layer,frame,m};
        }
        void reset(engine::PerformanceMidiSource source,std::uint64_t frame) noexcept override{
            if(resetCount<resets.size())resets[resetCount++]={source.layer,frame};
        }
        void clock(unsigned,std::uint64_t,engine::PerformanceMidiClock) noexcept override{}
        void endBlock(std::uint64_t) noexcept override{}
        void outputStopped() noexcept override{}
    } capture;
    auto renderer=std::make_unique<engine::Renderer>();
    renderer->enableScriptCalls(true);
    std::vector<float> left(17000),right(left.size());
    const auto render=[&](int at,int end){
        audioThread=true;
        renderer->render(left.data()+at,right.data()+at,end-at,{},nullptr,nullptr,
            {.outputFrameBase=static_cast<std::uint64_t>(at),.performanceMidi=&capture});
        audioThread=false;
        renderer->collectRetired();
    };
    const auto note=[&](unsigned pitch,unsigned status,std::uint64_t at){
        const auto end=capture.notes.begin()+capture.count;
        const auto found=std::find_if(capture.notes.begin(),end,[=](const auto& event){
            return event.message.data1==pitch&&event.message.status==status&&event.frame==at;
        });
        check(found!=end,"An expected performance MIDI event was absent");
        return found->layer;
    };
    for(const auto mode:{LaunchInvalidation::preserve,LaunchInvalidation::cutPrimary,LaunchInvalidation::cutAll}){
        renderer->setPlan(host.compile(launchRate));renderer->start();
        capture.count=capture.resetCount=0;
        render(0,4000);
        renderer->queueLaunch(destination.compile(launchRate),1000,LaunchBoundary::immediate,1,false,{},{},mode);
        render(4000,4400);
        check(renderer->triggeredSegments()==1&&left[3999]>.01f&&right[3999]>left[3999],
            "The switch lost the Secondary instance or the outgoing source did not sound");
        check((left[4000]>.01f)==(mode==LaunchInvalidation::preserve)&&
            (right[4000]>.01f)==(mode!=LaunchInvalidation::cutAll),
            "The manual switch did not apply the selected mode to the old Primary Style and routed Secondary");
        if(mode==LaunchInvalidation::preserve)renderer->publishPlan(destination.compile(launchRate),true);
        render(4400,17000);
        const auto rootLayer=note(60,0x90,0);
        const auto childLayer=note(70,0x90,0);
        const auto childStyleLayer=note(65,0x90,0);
        const auto resetEnd=capture.resets.begin()+capture.resetCount;
        const auto resetAtSwitch=[&](unsigned layer){
            return std::find(capture.resets.begin(),resetEnd,std::pair{layer,std::uint64_t(4000)})!=resetEnd;
        };
        check(resetAtSwitch(rootLayer)==(mode!=LaunchInvalidation::preserve)&&
            resetAtSwitch(childLayer)==(mode==LaunchInvalidation::cutAll)&&
            resetAtSwitch(childStyleLayer)==(mode==LaunchInvalidation::cutAll),
            "SMF note releases did not follow the invalidation mode by source layer");
        if(mode==LaunchInvalidation::preserve)check(note(60,0x80,6000)==rootLayer,"Retained Style released a different MIDI layer");
        check(note(66,0x90,8000)==childStyleLayer&&note(71,0x90,8000)==childLayer,
            "A retained Secondary or its Style failed to resume scheduled events");
        note(80,0x90,5000);
        check(left[5100]==(mode==LaunchInvalidation::preserve?left[4000]:0)&&right[5100]>right[4999]&&
            left[6500]==0&&right[8100]>.01f&&left[8100]==0,
            "A queued descendant or later Secondary event lost its AudioPath after the switch");
        check(std::none_of(capture.notes.begin(),capture.notes.begin()+capture.count,[](const auto& event){
            return event.message.status==0x90&&event.message.data1==61;
        }),"Outgoing Primary Style started an unscheduled note");
        engine::ScriptCalls calls;
        renderer->takeScriptCalls(calls);
        check(calls.calls.size()==1&&calls.calls[0].cue.routine=="Retained"&&calls.calls[0].outputFrame==4688,
            "The retired publication released a Secondary Script cue early");
    }
    renderer->setPlan(host.compile(launchRate));renderer->start();
    render(0,4000);
    renderer->queueLaunch(destination.compile(launchRate),1000,LaunchBoundary::immediate,2,false,
        launchPlan(0,192),{},LaunchInvalidation::preserve);
    render(4000,4400);render(4400,5200);
    check(renderer->launchStatus().phase==engine::LaunchPhase::started&&left[5199]>0&&right[5199]>left[5199],
        "An active Style or Secondary was lost at the end of the bridge");
    renderer->stop(true);render(5200,5400);
    check(left[5200]==0&&right[5200]==0&&
        !renderer->playing()&&renderer->triggeredSegments()==0,"Panic left a retained score or AudioPath active");
    primaryStyle->samples[0].loopLength=0;
    capture.count=capture.resetCount=0;
    renderer->setPlan(host.compile(launchRate));renderer->start();
    render(0,4000);
    renderer->queueLaunch(destination.compile(launchRate),0,LaunchBoundary::immediate,3,false,{},{},LaunchInvalidation::preserve);
    render(4000,6500);
    check(left[3999]==0&&note(60,0x90,0)==note(60,0x80,6000),
        "A short sample ended the preserved Style MIDI note before its written release");
    check(renderer->triggerDrops()==0&&renderer->routingDrops()==0&&!audioAllocations&&!audioDeletions,
        "Manual nested invalidation dropped events or allocated on the callback");
}
void scriptTrackTiming(){
    using engine::ScriptCueTiming;
    engine::SegmentPlayback segment;
    segment.length=6144;
    segment.settings.loopStart=1536;
    segment.settings.loopEnd=4608;
    segment.settings.repeats=1;
    segment.scripts={
        {2304,1536,ScriptCueTiming::prepare,1,{},"Prepare",{}},
        {3072,3000,ScriptCueTiming::queue,2,{},"Queue",{}},
        {3840,3800,ScriptCueTiming::atTime,4,{},"AtTime",{}},
        {5376,5376,ScriptCueTiming::prepare,1,{},"Outro",{}}
    };
    auto child=std::make_shared<engine::SegmentPlayback>();
    child->length=768;
    child->scripts={{384,256,ScriptCueTiming::atTime,1,{},"Child",{}}};
    segment.triggers={{768,0,child}};
    const auto compiled=segment.compile(8000);
    engine::Renderer renderer;
    renderer.setPlan(compiled);
    renderer.start();
    audioThread=true;
    renderer.render(nullptr,nullptr,48000);
    audioThread=false;
    engine::ScriptCalls pending;
    renderer.takeScriptCalls(pending);
    check(pending.calls.size()==8,"Script Track lost a loop event or scheduled the outro before the final pass");
    const std::array<std::uint64_t,8> frames{4000,6000,14400,20000,24000,30400,36000,36000};
    for(std::size_t i=0;i<frames.size();++i)
        check(pending.calls[i].outputFrame==frames[i],"Script Track dispatch used the wrong sample or lead time");
    check(pending.calls[0].cue.routine=="Prepare"&&pending.calls[1].cue.routine=="Child"&&
        pending.calls[7].cue.routine=="Outro"&&pending.calls[1].instance!=pending.calls[0].instance&&
        pending.calls[4].loop==1&&pending.calls[4].instance==pending.calls[0].instance&&
        pending.calls[2].cue.logical==3000&&pending.calls[2].cue.groups==2,
        "Script Track lost ordered events, separate instances or native metadata");
    check(audioAllocations.load()==0&&audioDeletions.load()==0&&renderer.scriptDrops()==0,
        "Script cue delivery allocated or dropped events in the callback");
    renderer.start(14000);
    renderer.render(nullptr,nullptr,4000);
    engine::ScriptCalls seek;
    renderer.takeScriptCalls(seek);
    check(seek.calls.size()==1&&seek.calls[0].cue.routine=="Queue"&&seek.calls[0].instance!=pending.calls[0].instance,
        "Seeking fired events before the requested position or reused a Script session");
    renderer.start();
    renderer.render(nullptr,nullptr,7000);
    renderer.publishPlan(compiled,true);
    renderer.render(nullptr,nullptr,200);
    renderer.collectRetired();
    engine::ScriptCalls edited;
    renderer.takeScriptCalls(edited);
    check(edited.calls.size()==2&&edited.calls[0].cue.routine=="Prepare"&&edited.calls[1].cue.routine=="Child",
        "Publishing a live edit lost pending Script events or delivered them twice");
    renderer.start();
    renderer.render(nullptr,nullptr,7000);
    renderer.stop();
    engine::ScriptCalls stopped;
    renderer.takeScriptCalls(stopped);
    check(stopped.calls.empty(),"Explicit Stop left Script calls queued");
    renderer.render(nullptr,nullptr,20000);
    engine::ScriptCalls afterStop;
    renderer.takeScriptCalls(afterStop);
    check(afterStop.calls.empty()&&afterStop.active.empty(),"A stopped Script Track delivered a later event");

    engine::Renderer concurrent;
    concurrent.setPlan(compiled);
    concurrent.start();
    std::atomic<bool> complete{false};
    std::thread callback([&]{
        for(int remaining=48000;remaining>0;){
            const auto block=std::min(256,remaining);
            concurrent.render(nullptr,nullptr,block);
            remaining-=block;
        }
        complete.store(true,std::memory_order_release);
    });
    engine::ScriptCalls observed;
    while(!complete.load(std::memory_order_acquire)){
        engine::ScriptCalls next;
        concurrent.takeScriptCalls(next);
        observed.calls.insert(observed.calls.end(),next.calls.begin(),next.calls.end());
        std::this_thread::yield();
    }
    callback.join();
    concurrent.takeScriptCalls(observed);
    check(observed.calls.size()==frames.size()&&concurrent.scriptDrops()==0,"Concurrent Script Track drain lost events");
    for(std::size_t i=0;i<frames.size();++i)
        check(observed.calls[i].outputFrame==frames[i],"Concurrent Script Track drain reordered events");

    engine::SegmentPlayback quick;
    quick.length=9216;
    quick.tempos={{0,100}};
    quick.scripts={{5376,6144,ScriptCueTiming::prepare,1,{},"Later",{}},
        {5440,5440,ScriptCueTiming::prepare,1,{},"Earlier",{}},
        {7680,7680,ScriptCueTiming::prepare,1,{},"Outro",{} }};
    auto quickPlan=quick.compile(8000);
    auto quickRenderer=std::make_unique<engine::Renderer>();
    quickRenderer->setPlan(quickPlan);
    quickRenderer->start();
    quickRenderer->render(nullptr,nullptr,32000);
    engine::ScriptCalls timed;
    quickRenderer->takeScriptCalls(timed);
    check(timed.calls.size()==2&&timed.calls[0].cue.routine=="Earlier"&&timed.calls[0].outputFrame==26000&&
        timed.calls[1].outputFrame==30400&&timed.calls[1].launchPosition&&
        timed.calls[1].launchPosition->tick==5376,"Quick delivery ignored a later owning beat or blocked an earlier deadline");
    quickRenderer->start(33700);
    quickRenderer->render(nullptr,nullptr,100);
    engine::ScriptCalls fromCursor;
    quickRenderer->takeScriptCalls(fromCursor);
    check(fromCursor.calls.size()==1&&fromCursor.calls[0].cue.routine=="Earlier",
        "Quick delivery after seeking used a Start Time before the cursor");
    quick.scripts={{5376,5376,ScriptCueTiming::queue,1,{},"Before Same",{}},
        {5376,6144,ScriptCueTiming::queue,1,{},"Before Later",{}}};
    quickRenderer=std::make_unique<engine::Renderer>();
    quickRenderer->setPlan(quick.compile(8000));
    quickRenderer->start();
    quickRenderer->render(nullptr,nullptr,34000);
    engine::ScriptCalls beforeStamp;
    quickRenderer->takeScriptCalls(beforeStamp);
    check(beforeStamp.calls.size()==2,"Before Time Stamp lost a simultaneous cue");
    for(const auto& cue:beforeStamp.calls){
        check(cue.outputFrame==32000&&cue.launchPosition&&cue.launchPosition->tick==5376&&
            cue.launchPosition->instance==cue.instance&&cue.launchPosition->loop==0,
            "Before Time Stamp used the owning beat for delivery or lost its authored launch position");
    }

    quick.scripts={{5376,5376,ScriptCueTiming::atTime,1,{},"At Same",{}},
        {5376,6144,ScriptCueTiming::atTime,1,{},"At Later",{}}};
    quickRenderer=std::make_unique<engine::Renderer>();
    quickRenderer->setPlan(quick.compile(8000));
    quickRenderer->start();
    constexpr auto stamp=33600;
    quickRenderer->render(nullptr,nullptr,stamp);
    engine::ScriptCalls atStamp;
    quickRenderer->takeScriptCalls(atStamp);
    check(atStamp.calls.empty(),"At Time Stamp dispatched ahead of Start Time");
    quickRenderer->render(nullptr,nullptr,1);
    quickRenderer->takeScriptCalls(atStamp);
    check(atStamp.calls.size()==2&&atStamp.calls[0].cue.logical==5376&&atStamp.calls[1].cue.logical==6144,
        "At Time Stamp lost a simultaneous cue or its owning beat");
    for(const auto& cue:atStamp.calls){
        check(cue.outputFrame==stamp&&!cue.launchPosition,
            "At Time Stamp used the owning beat for delivery or reserved an early launch");
    }
}
}
int main(int argc,char** argv){try{check(argc==2,"Expected test case");const std::string name=argv[1];if(name=="transport_seek")seek();else if(name=="transport_loop")loops();else if(name=="transport_boundary")boundary();else if(name=="transport_publication")publication();else if(name=="transport_metronome")metronome();else if(name=="transport_pickups")pickups();else if(name=="transport_secondary")secondary();else if(name=="transport_transition")transition();else if(name=="transport_primary_queue")primaryQueue();else if(name=="transport_launch_cancel")cancelLaunch();else if(name=="transport_cues")cues();else if(name=="transport_mutes")mutes();else if(name=="transport_parameters")parameters();else if(name=="transport_triggers")triggers();else if(name=="transport_primary_ref")primaryRef();else if(name=="transport_control_ref")controlRef();else if(name=="transport_shared_mute")sharedMute();else if(name=="transport_shared_chord")sharedChord();else if(name=="transport_shared_command")sharedCommand();else if(name=="transport_shared_meter")sharedMeter();else if(name=="transport_shared_clock")sharedClock();else if(name=="transport_manual_control")manualControl();else if(name=="transport_audio_path")audioPath();else if(name=="transport_aligned_launches")alignedLaunches();else if(name=="transport_end_references")endReferences();else if(name=="transport_wave_streaming")waveStreaming();else if(name=="transport_wave_invalidation")waveInvalidation();else if(name=="transport_segment_invalidation")segmentInvalidation();else if(name=="transport_nested_invalidation")nestedInvalidation();else if(name=="transport_script_track")scriptTrackTiming();else throw std::runtime_error("Unknown case");std::cout<<"PASS "<<name<<'\n';return 0;}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
