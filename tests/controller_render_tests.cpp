#include <producer/engine/renderer.h>
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace producer;
namespace {
void check(bool okay,const char* why){if(!okay)throw std::runtime_error(why);}
double energy(const std::vector<float>& samples,int begin,int end){double value=0;for(int i=begin;i<end;++i)value+=samples[static_cast<std::size_t>(i)]*samples[static_cast<std::size_t>(i)];return value;}
music::Curve instant(music::Tick time,int cc,int value,std::uint32_t channel=0){music::Curve c;c.time=time;c.duration=0;c.shape=1;c.controller={4,static_cast<std::uint8_t>(cc),0};c.start=c.end=c.reset=static_cast<std::int16_t>(value);c.channel=channel;return c;}
std::pair<std::vector<float>,std::vector<float>> render(std::vector<music::Note> notes,const std::vector<music::Curve>& curves) {
    engine::Renderer renderer;renderer.setPlan(engine::RenderPlan::compile(notes,music::TempoMap{},2304,48000,{},curves));renderer.start();
    std::vector<float> left(60000),right(60000);renderer.render(left.data(),right.data(),static_cast<int>(left.size()));return {std::move(left),std::move(right)};
}
void pchannelInstrumentRoutes(){
    class RackProbe final : public engine::InstrumentRack {
    public:
        struct Received {engine::PerformanceMidiSource source;std::uint64_t frame;music::MidiMessage message;std::size_t id;};
        std::array<Received,16> events{};
        unsigned count=0;
        bool assigned(std::uint32_t channel) const noexcept override {return channel==32;}
        void prepare(double,int) override {}
        void mix(float*,float*,int,std::uint64_t,engine::OutputStatus*,engine::InstrumentBusCapture*,int) noexcept override {}
        bool failed() const noexcept override {return false;}
        void message(engine::PerformanceMidiSource source,std::uint64_t frame,music::MidiMessage midi,bool,
            std::size_t id) noexcept override {
            if(assigned(midi.channel)&&(midi.status==0x90||midi.status==0x80)&&count<events.size())
                events[count++]={source,frame,midi,id};
        }
        void reset(engine::PerformanceMidiSource,std::uint64_t) noexcept override {}
        void clock(unsigned,std::uint64_t,engine::PerformanceMidiClock) noexcept override {}
        void endBlock(std::uint64_t) noexcept override {}
        void outputStopped() noexcept override {}
    } rack;
    engine::SegmentPlayback segment;
    segment.notes={{0,192,32,69,100},{384,192,0,69,100}};
    segment.length=768;
    engine::Renderer renderer;
    renderer.setPlan(segment.compile(48000));
    renderer.start();
    std::vector<float> pcm(22000);
    const std::array<engine::LiveMidi,2> input{{{{32,0x90,71,90},200,true},{{32,0x80,71,0},400,true}}};
    engine::RenderTiming timing{};
    timing.outputFrameBase=8000;timing.instruments=&rack;timing.performanceMidi=&rack;
    renderer.render(pcm.data(),nullptr,static_cast<int>(pcm.size()),input,nullptr,nullptr,timing);
    check(energy(pcm,0,10000)==0&&energy(pcm,12500,16000)>1,"Plug-in assignment suppressed the wrong PChannel");
    check(rack.count==4&&rack.events[0].frame==8000&&rack.events[3].frame==14000&&
        rack.events[0].id==rack.events[3].id,"Plug-in did not receive the timed score onset and release");
    check(rack.events[1].source.layer==engine::InstrumentRack::liveLayer&&rack.events[1].frame==8200&&
        rack.events[2].frame==8400&&rack.events[1].id==rack.events[2].id,"Live MIDI used the wrong plug-in note identity");
}
void musicTimeLoopControllers() {
    engine::PlaybackSettings loop;
    loop.loopStart=768;
    loop.loopEnd=2304;
    loop.repeats=2;
    const std::vector<music::Note> notes{{960,576,19,69,100},{2496,576,19,69,100}};
    auto bend=instant(1728,0,6144,19);
    bend.controller={3,0,0};
    auto neutral=bend;
    neutral.time=loop.loopEnd;
    neutral.start=neutral.end=0;
    const std::vector curves{bend,neutral,instant(1728,11,32,19),instant(loop.loopEnd,11,127,19)};
    engine::Renderer renderer;
    renderer.setPlan(engine::RenderPlan::compile(notes,music::TempoMap{},3072,48000,{},curves,loop));
    renderer.start();
    std::vector<float> output(192000);
    renderer.render(output.data(),nullptr,static_cast<int>(output.size()));
    const auto rises=[&](int begin){
        int count=0;
        for(int frame=begin+1;frame<begin+4800;++frame)
            if(output[frame-1]<=0&&output[frame]>0)++count;
        return count;
    };
    const auto neutralEnergy=energy(output,33600,38400);
    check(rises(33600)==44&&rises(81600)>=47&&rises(129600)>=47&&rises(177600)==44,
        "Music Time wrap changed Pitch Bend or played the end event early");
    check(energy(output,81600,86400)<neutralEnergy*.08&&energy(output,129600,134400)<neutralEnergy*.08&&
        energy(output,177600,182400)==neutralEnergy,"Music Time wrap lost Expression or skipped the end event on exit");
}

void clockTimeLoopControllers() {
    constexpr std::int64_t framesPerMillisecond=48;
    engine::PlaybackSettings loop;
    loop.clockTime=true;
    loop.referenceLength=20000000;
    loop.referenceLoopStart=5000000;
    loop.referenceLoopEnd=15000000;
    loop.repeats=2;
    std::vector<music::Note> notes{{625,375,19,69,100},{1625,250,19,69,100}};
    for(auto& note:notes)note.milliseconds=true;
    const auto first=625*framesPerMillisecond;
    const auto second=1625*framesPerMillisecond;
    const auto outro=3625*framesPerMillisecond;
    const auto window=[](const auto& pcm,int frame){return energy(pcm,frame+1200,frame+6000);};
    const auto take=[&](int at,bool extended){
        auto setup=loop;
        if(extended)setup.referenceLoopEnd+=10000;
        std::vector<music::Curve> curves{instant(1150,11,32,19),instant(at,11,127,19)};
        for(auto& curve:curves)curve.milliseconds=true;
        auto plan=engine::RenderPlan::compile(notes,music::TempoMap{},3072,48000,{},curves,setup);
        const auto neutral=std::find_if(plan.events.begin(),plan.events.end(),[](const auto& event){
            return event.control&&event.control->value==127;
        });
        check(neutral!=plan.events.end()&&neutral->frame==at*framesPerMillisecond,
            "Clock Time controller was rounded to a whole score tick");
        const auto tone=std::find_if(plan.events.begin(),plan.events.end(),[](const auto& event){
            return event.on;
        });
        check(tone!=plan.events.end()&&tone->frame==first,"Sequence note did not start at the authored millisecond");
        engine::Renderer renderer;
        renderer.setPlan(std::move(plan));
        renderer.start();
        std::vector<float> pcm(193000);
        renderer.render(pcm.data(),nullptr,static_cast<int>(pcm.size()));
        return pcm;
    };
    const auto before=take(1499,false);
    const auto exact=take(1500,false);
    const auto after=take(1501,false);
    const auto extended=take(1500,true);
    const auto reference=window(before,first);
    check(reference>1&&window(before,second)==reference&&
        window(extended,second+framesPerMillisecond)==reference,
        "A clock-time event just inside the loop did not neutralize Expression");
    check(window(exact,second)<reference*.08&&window(after,second)<reference*.08&&
        window(exact,outro)==reference&&window(after,outro)==reference,
        "A controller at or beyond the clock loop end played before the final pass");
}
}
int main() {
    try {
        const std::vector<music::Note> notes{{0,1536,0,69,100}};
        const auto mute=render(notes,{instant(384,7,0)});check(energy(mute.first,2000,10000)>1&&energy(mute.first,12000,30000)==0,"CC7 did not mute at its sample position");
        auto two=notes;two.push_back({0,1536,32,72,100});const auto isolated=render(two,{instant(384,7,0)});check(energy(isolated.first,13000,23000)>1,"PChannels 1 and 33 aliased");
        const auto pan=render(notes,{instant(0,10,0)});check(energy(pan.first,2000,10000)>1&&energy(pan.second,0,20000)==0,"CC10 did not pan fully left");
        const auto sustain=render({{0,192,0,69,100}},{instant(0,64,127),instant(768,64,0)});check(energy(sustain.first,10000,20000)>1&&energy(sustain.first,26000,30000)==0,"Sustain/Note Off left a stuck or missing voice");
        const auto allSoundOff=render(notes,{instant(0,64,127),instant(384,120,0)});check(energy(allSoundOff.first,2000,10000)>1&&energy(allSoundOff.first,12000,30000)==0,"All Sound Off did not silence sustained voices");
        const auto allNotesOff=render(notes,{instant(384,123,0)});check(energy(allNotesOff.first,2000,10000)>1&&energy(allNotesOff.first,13000,30000)==0,"All Notes Off did not release keys");
        const auto resetControls=render({{0,192,0,69,100}},{instant(0,64,127),instant(768,121,0)});check(energy(resetControls.first,10000,20000)>1&&energy(resetControls.first,26000,30000)==0,"Reset All Controllers left sustain hanging");
        music::Curve bend;bend.controller={3,0,0};bend.duration=0;bend.shape=1;bend.start=bend.end=8191;bend.reset=0;
        const auto pitched=render(notes,{bend});int rising=0;for(int i=2001;i<22000;++i)if(pitched.first[static_cast<std::size_t>(i-1)]<=0&&pitched.first[static_cast<std::size_t>(i)]>0)++rising;
        check(rising>=205&&rising<=207,"Pitch Bend did not reach the two-semitone range");
        music::Curve ramp;ramp.time=0;ramp.duration=768;ramp.start=127;ramp.end=0;
        const auto faded=render(notes,{ramp});check(energy(faded.first,2000,4000)>energy(faded.first,20000,22000)*20&&energy(faded.first,24000,40000)==0,"Controller ramp did not interpolate to zero");
        auto reset=instant(0,7,0);reset.duration=384;reset.resetDuration=384;reset.reset=127;reset.flags=1;
        const auto restored=render(notes,{reset});check(energy(restored.first,0,24000)==0&&energy(restored.first,26000,30000)>1,"Curve reset did not restore volume");
        auto expression=instant(0,11,32);
        expression.duration=384;expression.resetDuration=384;expression.reset=96;expression.resetOnCutOnly=true;
        const auto held=render(notes,{expression});
        expression.flags=1;
        check(render(notes,{expression})==held,"Cutoff-only Reset changed a continuously playing note when its window expired");
        pchannelInstrumentRoutes();
        musicTimeLoopControllers();
        clockTimeLoopControllers();
        const auto unsupported=engine::RenderPlan::compile(notes,music::TempoMap{},2304,48000,{}, {instant(0,21,42)});check(unsupported.unsupportedControllers==1,"Unsupported internal controller was not reported");
        std::cout<<"PASS controller_render\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
