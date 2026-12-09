#include "../apps/desktop/src/playback/PluginRack.h"
#include "../apps/desktop/src/playback/ParameterTake.h"
#include "../apps/desktop/src/playback/Vst3MidiPorts.h"
#include <producer/engine/audio_player.h>
#include <producer/engine/output_status.h>
#include <producer/engine/renderer.h>

#include <algorithm>
#include <iostream>
#include <stdexcept>
#include <thread>

namespace {
using desktop::PluginAssignment;
using desktop::PluginAssignments;
using desktop::PluginRack;
using producer::engine::PerformanceMidiSource;

void require(bool condition,const char* diagnostic){
    if(!condition)throw std::runtime_error(diagnostic);
}

juce::PluginDescription sonicDescription(){
    juce::PluginDescription description;
    description.name="HALion Sonic";
    description.manufacturerName="Steinberg Media Technologies";
    description.pluginFormatName="VST3";
    description.isInstrument=true;
    return description;
}

class TestInstrument final : public juce::AudioPluginInstance {
public:
    struct Event {int channel,position;bool noteOn,noteOff,pedalDown,pedalUp;bool portB;int number;};
    struct MixParameter : juce::AudioParameterFloat {
        MixParameter():AudioParameterFloat(juce::ParameterID{"42",1},"Reverb.Mix",0.0f,1.0f,0.5f){}
        juce::String getName(int) const override {return title;}
        juce::String title="Reverb.Mix";
    };
    explicit TestInstrument(juce::PluginDescription description = sonicDescription())
        : AudioPluginInstance(BusesProperties{}.withOutput("Main",juce::AudioChannelSet::stereo(),true)
              .withOutput("Aux",juce::AudioChannelSet::stereo(),false)),
          description_(std::move(description)) {
        for(std::size_t channel=0;channel<programs.size();++channel){
            const auto number=juce::String(static_cast<int>(channel)+1);
            auto parameter=std::make_unique<juce::AudioParameterInt>(
                juce::ParameterID{"program"+number,1},"S"+number+" Program Change",0,127,0);
            programs[channel]=parameter.get();
            addHostedParameter(std::move(parameter));
        }
        auto parameter=std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"request",1},
            "Producer Preset Loader.Producer Program Request",0.0f,1.0f,0.0f);
        request=parameter.get();
        addHostedParameter(std::move(parameter));
        auto mix=std::make_unique<MixParameter>();
        effectMix=mix.get();
        addHostedParameter(std::move(mix));
    }

    const juce::String getName() const override {return "Test instrument";}
    void fillInPluginDescription(juce::PluginDescription& description) const override {description=description_;}
    void prepareToPlay(double,int) override {}
    void releaseResources() override {}
    double getTailLengthSeconds() const override {return 0;}
    bool acceptsMidi() const override {return true;}
    bool producesMidi() const override {return false;}
    bool hasEditor() const override {return false;}
    juce::AudioProcessorEditor* createEditor() override {return nullptr;}
    int getNumPrograms() override {return 0;}
    int getCurrentProgram() override {return 0;}
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override {return {};}
    void changeProgramName(int,const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override {}
    void setStateInformation(const void*,int) override {}
    juce::AudioPluginExtensions::VST3Client* getVST3Client() override {return testNativeNotes?&client_:nullptr;}

    void processBlock(juce::AudioBuffer<float>& audio,juce::MidiBuffer& midi) override {
        ++calls;
        if(trackMix)mixPoints.emplace_back(audio.getNumSamples(),effectMix->get());
        events.clear();
        auxSend.fill(-1);
        const auto receive=[&](const juce::MidiBuffer& input,bool portB){
            for(const auto metadata:input){
                const auto message=metadata.getMessage();
                const auto channel=message.getChannel();
                if(channel<1||channel>16)continue;
                const bool pedal=message.isController()&&message.getControllerNumber()==64;
                events.push_back({channel,metadata.samplePosition,message.isNoteOn(),message.isNoteOff(),
                    pedal&&message.getControllerValue()>=64,pedal&&message.getControllerValue()<64,portB,
                    message.isController()?message.getControllerNumber():message.isNoteOnOrOff()?message.getNoteNumber():-1});
                const auto slot=(portB?16:0)+channel-1;
                auto& key=held[slot];
                if(message.isController()&&message.getControllerNumber()==91)
                    auxSend[slot]=message.getControllerValue();
                if(message.isNoteOn())key=true;
                if(message.isNoteOff()||message.isAllSoundOff())key=false;
            }
        };
        receive(midi,false);
        const auto ports=desktop::vst3PortBInput;
        if(ports.portA==&midi&&ports.portB)receive(*ports.portB,true);
        if(ports.portA==&midi)noteEvents.assign(ports.notes.begin(),ports.notes.end());
        const auto automation=desktop::vst3ParameterInput;
        if(automation.buffer==&midi)nativePoints.assign(automation.points.begin(),automation.points.end());
        audio.clear();
        const auto active=static_cast<float>(std::ranges::count(held,true));
        for(int channel=0;channel<audio.getNumChannels();++channel){
            const auto sample=separateBuses?(channel==0&&held[0]?.25f:channel==1&&held[0]?.125f:
                channel==2&&held[1]?.5f:channel==3&&held[1]?.25f:0.f):active/32+tail;
            for(int i=0;i<audio.getNumSamples();++i)audio.setSample(channel,i,sample);
        }
    }

    int calls=0;
    std::vector<Event> events;
    std::array<bool,32> held{};
    std::array<int,32> auxSend{};
    std::array<juce::AudioParameterInt*,16> programs{};
    juce::AudioParameterFloat* request=nullptr;
    MixParameter* effectMix=nullptr;
    std::vector<std::pair<int,float>> mixPoints;
    std::vector<desktop::Vst3ParameterPoint> nativePoints;
    std::vector<desktop::Vst3NoteEvent> noteEvents;
    bool testNativeNotes=false;
    bool trackMix=false;
    bool separateBuses=false;
    float tail=0;

private:
    struct Client : juce::AudioPluginExtensions::VST3Client {
        Steinberg::Vst::IComponent* getIComponentPtr() const noexcept override {return nullptr;}
        juce::MemoryBlock getPreset() const override {return {};}
        bool setPreset(const juce::MemoryBlock&) override {return false;}
    } client_;
    juce::PluginDescription description_;
};

void run(){
    const auto description=sonicDescription();
    PluginAssignment legacy{0,description,juce::MemoryBlock("state",5),{},{}};
    const auto old=desktop::decodePluginAssignments(desktop::encodePluginAssignments({{0,legacy}}));
    require(old.size()==1&&!old.at(0).sharedChannels&&old.at(0).state==legacy.state,"Legacy assignment did not round-trip");

    PluginAssignment shared{32,description,juce::MemoryBlock("multi",5),desktop::PluginChannels{},"Two sounds"};
    for(std::uint32_t midi=0;midi<16;++midi)(*shared.sharedChannels)[midi]=32+2*midi;
    shared.programs={{126,"Verification Organ"}};
    const auto saved=desktop::encodePluginAssignments({{0,legacy},{32,shared}});
    auto specs=desktop::decodePluginAssignments(saved);
    require(desktop::encodePluginAssignments(specs)==saved&&specs.at(32).multiName==shared.multiName
        &&specs.at(32).programs==shared.programs,
        "Shared routing, name or state did not round-trip");

    auto halion = shared;
    halion.description.name = "HALion 7";
    halion.programs.clear();
    const auto halionState = desktop::encodePluginAssignments({{32, halion}});
    const auto restoredHalion = desktop::decodePluginAssignments(halionState).at(32);
    require(restoredHalion.description.name == halion.description.name &&
        restoredHalion.sharedChannels == halion.sharedChannels && restoredHalion.state == halion.state,
        "HALion 7 did not retain its shared routes");
    require(desktop::supportsSonicGmSounds(description) &&
        !desktop::supportsSonicGmSounds(halion.description), "Sonic GM Mode leaked into HALion 7");
    auto halionProcessor = std::make_unique<TestInstrument>(halion.description);
    require(!halionProcessor->getBus(false, 1)->isEnabled(), "Aux bus must start disabled");
    desktop::HostedInstrument halionVoice(std::move(halionProcessor), false, true);
    require(halionVoice.processor().getBus(false, 1)->isEnabled(), "HALion 7 must receive Aux output buffers");
    halion.programs = shared.programs;
    bool fullGmRejected = false;
    try { desktop::encodePluginAssignments({{32, halion}}); }
    catch (const std::runtime_error&) { fullGmRejected = true; }
    require(fullGmRejected, "HALion 7 accepted Sonic GM assignments");

    (*specs.at(32).sharedChannels)[1]=0;
    bool rejected=false;
    try{desktop::encodePluginAssignments(specs);}catch(const std::runtime_error&){rejected=true;}
    require(rejected,"Duplicate destination PChannel was accepted");
    specs.at(32)=shared;

    auto synth=std::make_unique<TestInstrument>();
    auto* instrument=synth.get();
    PluginRack rack({{32,std::make_shared<desktop::HostedInstrument>(std::move(synth),false,true)}},specs);
    rack.prepare(48000,64);
    require(rack.assigned(32)&&rack.assigned(62)&&!rack.assigned(33)&&!rack.assigned(0),"Unexpected PChannel routing");

    producer::engine::OutputStatus status;
    std::array<float,64> left{},right{};
    const PerformanceMidiSource primary{0,1},secondary{1,1};
    for(std::uint32_t midi=0;midi<16;++midi)
        rack.message(midi==15?secondary:primary,100+midi,{32+2*midi,0x90,60,90},false,midi);
    rack.mix(left.data(),right.data(),64,100,&status);
    require(instrument->calls==1&&left.front()==0.5f,"The shared instrument did not mix all 16 notes once");
    for(int midi=0;midi<16;++midi)
        require(std::ranges::any_of(instrument->events,[midi](auto event){
            return event.channel==midi+1&&event.position==midi&&event.noteOn;
        }),"A note reached the wrong channel or sample position");

    rack.message(primary,167,{32,0x80,60,0},false,0);
    rack.message(secondary,168,{62,0xb0,64,127},false,SIZE_MAX);
    rack.reset(secondary,171);
    status.toggleMute(34);
    rack.mix(nullptr,nullptr,64,164,&status);
    require(!instrument->held[0]&&!instrument->held[1]&&!instrument->held[15]&&instrument->held[2],
        "A Note Off, mute or layer reset affected the wrong MIDI channel");
    require(std::ranges::any_of(instrument->events,[](auto event){
        return event.channel==16&&event.position==7&&event.noteOff;
    }),"The layer reset did not send the channel 16 Note Off at the expected position");
    require(std::ranges::count_if(instrument->events,[](auto event){return event.pedalDown||event.pedalUp;})==3&&
        std::ranges::any_of(instrument->events,[](auto event){return event.channel==2&&event.position==0&&event.pedalUp;})&&
        std::ranges::any_of(instrument->events,[](auto event){return event.channel==16&&event.position==4&&event.pedalDown;})&&
        std::ranges::any_of(instrument->events,[](auto event){return event.channel==16&&event.position==7&&event.pedalUp;}),
        "CC64 or the layer's pedal release affected another MIDI channel");
    rack.outputStopped();
    rack.mix(nullptr,nullptr,64,228,&status);
    require(std::ranges::none_of(instrument->held,[](bool value){return value;}),"Stop left notes in the shared rack");

    const auto before=instrument->calls;
    rack.message(primary,292,{32,0xc0,125,0},false,SIZE_MAX);
    rack.message(primary,292,{50,0xc0,126,0},false,SIZE_MAX);
    rack.message(primary,292,{34,0xb0,0,8},false,SIZE_MAX);
    rack.message(primary,292,{34,0xc0,126,0},false,SIZE_MAX);
    rack.message(primary,314,{62,0xc0,126,0},false,SIZE_MAX);
    rack.mix(nullptr,nullptr,64,292,&status);
    require(instrument->programs[15]->get()==126&&instrument->programs[0]->get()==0
        &&instrument->programs[1]->get()==0&&instrument->programs[9]->get()==0,
        "A GM program did not reach only the intended melodic channel");
    require(instrument->calls==before+2,"A GM program change inside the block did not split at its start");
}

void defaultRoutes(){
    auto description=sonicDescription();
    description.name="HALion 7";
    const auto key=desktop::defaultPluginKey;
    const PluginAssignment fallback{key,description,juce::MemoryBlock("default",7),desktop::defaultPluginChannels({}),{}};
    const PluginAssignment explicitInstrument{9,sonicDescription(),{},{},{}};
    const auto bytes=desktop::encodePluginAssignments({{key,fallback},{9,explicitInstrument}});
    const auto specs=desktop::decodePluginAssignments(bytes);
    require(desktop::encodePluginAssignments(specs)==bytes,"Default synthesizer did not round-trip");
    const auto channels=desktop::defaultPluginChannels(specs);
    require(channels[0]==0&&!channels[9]&&channels[15]==15,"Explicit assignment did not reserve its default channel");

    auto halion=std::make_unique<TestInstrument>(description);
    auto explicitSynth=std::make_unique<TestInstrument>();
    auto* defaultProbe=halion.get();
    auto* explicitProbe=explicitSynth.get();
    PluginRack rack({
        {key,std::make_shared<desktop::HostedInstrument>(std::move(halion),false,true)},
        {9,std::make_shared<desktop::HostedInstrument>(std::move(explicitSynth),false,false)}
    },specs);
    rack.prepare(48000,64);
    require(rack.assigned(0)&&!rack.overridesAuthoredInstrument(0)&&rack.overridesAuthoredInstrument(9)
        &&!rack.assigned(16),"The default synth did not preserve authored routing or PChannel 17");
    const PerformanceMidiSource source{0,1};
    rack.sampledNote(source,0,{0,0x90,60,90},1);
    rack.sampledNote(source,0,{9,0x90,60,90},2);
    rack.message(source,0,{15,0x90,60,90},false,3);
    rack.mix(nullptr,nullptr,64,0,nullptr);
    require(!defaultProbe->held[0]&&!defaultProbe->held[9]&&defaultProbe->held[15]&&explicitProbe->held[0],
        "An authored sample hit the fallback instrument, or an explicit assignment was skipped");

    rack.outputStopped();
    rack.mix(nullptr,nullptr,64,64,nullptr);
    producer::engine::Sample sample;
    sample.pchannel=0;
    sample.mono.assign(64,.5f);
    sample.loopLength=64;
    sample.sampleRate=48000;
    sample.envelope={0,0,1,.01};
    producer::engine::Renderer renderer;
    renderer.setPlan(producer::engine::RenderPlan::compile({{0,768,0,60,100},{0,768,15,60,100}},
        producer::music::TempoMap{},1536,48000,{sample}));
    renderer.start();
    std::array<float,64> output{};
    producer::engine::PerformanceMidiRouter router(nullptr,&rack);
    renderer.render(output.data(),nullptr,64,{},nullptr,nullptr,
        {.outputFrameBase=128,.performanceMidi=router.sink(),.instruments=&rack});
    require(renderer.dlsFrames()==64&&output.back()>0,"The default synthesizer suppressed Band DLS audio");
    rack.mix(nullptr,nullptr,64,128,nullptr);
    require(!defaultProbe->held[0]&&defaultProbe->held[15],"The renderer sent the authored DLS note to HALion");
}

void isolatedHalionAudition(){
    using namespace producer;
    auto description=sonicDescription();
    description.name="HALion 7";
    const auto key=desktop::defaultPluginKey;
    auto primary=std::make_unique<TestInstrument>(description);
    auto audition=std::make_unique<TestInstrument>(description);
    auto* primaryProbe=primary.get();
    auto* auditionProbe=audition.get();
    auto previewVoice=std::make_shared<desktop::HostedInstrument>(std::move(audition),false,true);
    const PluginRack::Voices voices{{key,std::make_shared<desktop::HostedInstrument>(std::move(primary),false,true)}};
    const PluginAssignment entry{key,description,{},{desktop::defaultPluginChannels({})},{}};
    engine::AudioPlayer player(engine::AudioPlayer::OutputBackend::external);
    require(player.prepareExternalOutput(48000,64,"Test external output").empty(),"Could not open the test callback");
    player.setInstrumentRack(std::make_shared<PluginRack>(voices,PluginAssignments{{key,entry}}));
    engine::SegmentPlayback phrase;
    phrase.length=768;
    phrase.notes={{0,384,0,60,96}};
    std::array<float,64> left{},right{};
    float* output[]{left.data(),right.data()};
    const auto render=[&]{player.renderExternalOutput(output,2,64,0);};
    player.audition(phrase,std::make_shared<PluginRack>(previewVoice,31));
    render();
    require(auditionProbe->held[31]&&!primaryProbe->held[0]&&left.back()>0,
        "Audition did not reach only the reserved port B Slot");
    player.stopIsolatedAudition();
    render();
    require(!player.auditioning()&&std::ranges::all_of(left,[](float x){return x==0;}),
        "Cancelled audition still contributed PCM");
    player.audition(phrase,std::make_shared<PluginRack>(previewVoice,31));
    render();
    const auto auditionBlocks=auditionProbe->calls;
    player.setMusic(phrase,false);
    require(player.start(),"Could not start primary playback after audition");
    render();
    require(primaryProbe->held[0]&&auditionProbe->calls==auditionBlocks&&left.back()>0,
        "Play did not detach the preview rack and return to the primary instrument");
}

void alternateHalionRoutes(){
    auto description=sonicDescription();
    description.name="HALion 7";
    const auto key=desktop::defaultPluginKey;
    PluginAssignment assignment{key,description,{},{desktop::defaultPluginChannels({})},{}};
    assignment.preparedHalionPrograms[17]="vstsound://test.vstpreset";
    const auto encoded=desktop::encodePluginAssignments({{key,assignment}});
    const auto restored=desktop::decodePluginAssignments(encoded);
    require(restored.at(key).preparedHalionPrograms[17]==assignment.preparedHalionPrograms[17],
        "The Port B Program cache did not round-trip");
    const std::array alternates{PluginRack::HalionSlot{0,17,17}};
    auto synth=std::make_unique<TestInstrument>(description);
    auto* probe=synth.get();
    PluginRack rack({{key,std::make_shared<desktop::HostedInstrument>(std::move(synth),false,true)}},restored,alternates);
    rack.prepare(48000,64);
    using namespace producer;
    engine::Renderer renderer;
    engine::SegmentPlayback score;
    score.length=768;
    score.notes={{0,3,0,60,96},{2,4,0,60,96}};
    score.midi={{0,{0,0xc0,0,0,1},0},{0,{0,0xb0,91,43},1},{2,{0,0xc0,0,0,17},0}};
    renderer.setPlan(score.compile(48000));
    renderer.start();
    const auto render=[&](unsigned frame){
        renderer.render(nullptr,nullptr,64,{},nullptr,nullptr,
            {.outputFrameBase=frame,.performanceMidi=&rack,.instruments=&rack});
        rack.mix(nullptr,nullptr,64,frame,nullptr);
    };
    render(0);
    require(probe->held[0]&&probe->held[17]&&probe->calls==1,"Band boundary did not preserve both notes in one processBlock");
    require(std::ranges::any_of(probe->events,[](auto e){return e.portB&&e.channel==2&&e.noteOn&&e.position==63;}),
        "New note lost its VST3 port, channel or sample position");
    render(64);
    require(!probe->held[0]&&probe->held[17],"Old Note Off affected the new Program");
    rack.message({0,0},132,{0,0xb0,64,127},false,SIZE_MAX);
    rack.message({0,0},139,{0,0xb0,64,0},false,SIZE_MAX);
    rack.mix(nullptr,nullptr,64,128,nullptr);
    require(std::ranges::any_of(probe->events,[](auto e){return e.portB&&e.channel==2&&e.pedalUp&&e.position==11;}),
        "The pedal release did not reach the alternate slot");
    rack.outputStopped();
    rack.mix(nullptr,nullptr,64,192,nullptr);
    require(!probe->held[17],"Stop left the alternate slot sounding");

    renderer.start(64);
    render(256);
    require(probe->held[17]&&!probe->held[0]&&std::ranges::any_of(probe->events,[](auto e){
        return !e.portB&&e.channel==1&&e.noteOn;
    }),"The position chase did not restore the earlier held Program on its original port");
    require(probe->auxSend[0]==43&&probe->auxSend[17]==43&&probe->auxSend[1]==-1,
        "The position chase did not restore the authored send on both routes for the selected PChannel");

    rack.outputStopped();
    score.settings.loopStart=0;
    score.settings.loopEnd=4;
    score.settings.repeats=1;
    renderer.setPlan(score.compile(48000));
    renderer.start();
    render(320);
    render(384);
    require(probe->held[0]&&!probe->held[17],"Loop restart kept the later Program instead of restarting the first Band");
}

void alternateSonicRoutes(){
    using namespace producer;
    const auto key=desktop::defaultPluginKey;
    PluginAssignment assignment{key,sonicDescription(),{},desktop::defaultPluginChannels({}),{}};
    assignment.programs={{0,"Piano"},{16,"Organ"}};
    constexpr std::uint8_t alternate=14;
    const std::array alternates{PluginRack::HalionSlot{15,17,alternate}};
    auto synth=std::make_unique<TestInstrument>();
    auto* probe=synth.get();
    auto voice=std::make_shared<desktop::HostedInstrument>(std::move(synth),false,true);
    *probe->programs[alternate]=16;
    voice->restoreSelectedProgram(alternate,16);
    PluginRack rack({{key,voice}},{{key,assignment}},alternates);
    require(!rack.assigned(alternate)&&rack.assigned(15)&&rack.assigned(9),
        "A reserved Slot still served its former PChannel or displaced the drum kit");
    rack.prepare(48000,64);
    engine::SegmentPlayback score;
    score.length=8;
    score.notes={{0,3,15,60,96},{2,4,15,60,96},{2,4,9,36,96}};
    score.midi={{0,{15,0xc0,0,0,1},0},{0,{15,0xb0,91,43},1},{2,{15,0xc0,16,0,17},0}};
    engine::Renderer renderer;
    renderer.setPlan(score.compile(48000));
    renderer.start();
    const auto render=[&](std::uint64_t frame){
        renderer.render(nullptr,nullptr,64,{},nullptr,nullptr,
            {.outputFrameBase=frame,.performanceMidi=&rack,.instruments=&rack});
        rack.mix(nullptr,nullptr,64,frame,nullptr);
    };
    render(0);
    require(probe->held[15]&&probe->held[alternate]&&probe->held[9]&&probe->programs[15]->get()==0&&
        probe->programs[alternate]->get()==16&&probe->programs[9]->get()==0,
        "Sonic did not keep both Programs sounding or changed the drum Slot");
    render(64);
    require(!probe->held[15]&&probe->held[alternate],
        "Sonic sent the previous Program's Note Off to the new Slot");
    rack.message({0,0},131,{15,0xb0,64,127},false,SIZE_MAX);
    rack.message({0,0},140,{15,0xb0,64,0},false,SIZE_MAX);
    rack.mix(nullptr,nullptr,32,128,nullptr);
    for(const auto slot:{alternate,std::uint8_t{15}})require(std::ranges::any_of(probe->events,[&](auto event){
        return event.channel==slot+1&&event.pedalUp;
    }),"Sustain release did not reach both of the Sonic PChannel's Slots");
    rack.outputStopped();
    rack.mix(nullptr,nullptr,32,160,nullptr);
    require(!probe->held[alternate]&&!probe->held[9],"Stopping Sonic left held notes on the alternate or drum Slot");
    renderer.start(64);
    render(192);
    require(probe->held[alternate]&&probe->programs[15]->get()==0&&probe->programs[alternate]->get()==16&&
        probe->auxSend[15]==43&&probe->auxSend[alternate]==43,
        "Mid-score chase overwrote the previous Sonic Program or lost the Send on the alternate Slot");
    rack.muteChannel(256,15);
    rack.mix(nullptr,nullptr,16,256,nullptr);
    require(!probe->held[alternate]&&!probe->held[15],"Mute did not reach both Sonic Slots");
}

void articulationSlotRouting(){
    using namespace producer;
    using Mode=music::ArticulationMode;
    const auto key=desktop::defaultPluginKey;
    PluginAssignment assignment{key,sonicDescription(),{},desktop::defaultPluginChannels({}),{}};
    assignment.programs={{0,"Piano"},{16,"Organ"}};
    auto plugin=std::make_unique<TestInstrument>();
    auto* probe=plugin.get();
    auto voice=std::make_shared<desktop::HostedInstrument>(std::move(plugin),false,true);
    voice->restoreSelectedProgram(14,16);
    const std::array alternates{PluginRack::HalionSlot{15,17,14}};
    PluginRack rack({{key,voice}},{{key,assignment}},alternates);
    rack.prepare(48000,64);
    const engine::PerformanceMidiSource source{0,2};
    const auto send=[&](std::uint64_t frame,music::MidiMessage message,std::size_t note=SIZE_MAX){
        rack.message(source,frame,message,false,note);
    };
    send(0,{15,0xc0,16,0,17});
    send(0,{15,0x90,23,96,17,Mode::heldKey});
    send(0,{15,0x90,60,96,17},12);
    rack.mix(nullptr,nullptr,16,0,nullptr);
    const auto& events=probe->events;
    const auto held=std::ranges::find_if(events,[](const auto& event){return event.number==23&&event.noteOn;});
    const auto played=std::ranges::find_if(events,[](const auto& event){return event.number==60&&event.noteOn;});
    require(held<played&&played!=events.end()&&held->channel==15&&held->position==0&&played->channel==15,
        "The held articulation did not reach the alternate Slot before the simultaneous note");

    send(16,{15,0xc0,0,0,1});
    send(16,{15,0xb0,104,33,1,Mode::controller});
    send(16,{15,0x90,62,96,1},13);
    rack.mix(nullptr,nullptr,8,16,nullptr);
    const auto release=std::ranges::find_if(events,[](const auto& event){return event.number==23&&event.noteOff;});
    require(release!=events.end()&&release->channel==15&&release->position==0,
        "Changing Program did not release the held articulation on its original Slot");
    const auto controller=std::ranges::find_if(events,[](const auto& event){return event.number==104;});
    const auto newNote=std::ranges::find_if(events,[](const auto& event){return event.number==62&&event.noteOn;});
    require(controller<newNote&&newNote!=events.end()&&controller->channel==16&&controller->position==0,
        "The articulation CC reached the wrong Slot or followed the simultaneous note");

    send(24,{15,0x90,24,96,1,Mode::heldKey});
    rack.reset(source,32);
    rack.mix(nullptr,nullptr,16,24,nullptr);
    require(std::ranges::any_of(events,[](const auto& event){
        return event.number==24&&event.noteOff&&event.position==8&&event.channel==16;
    }),"Reset left an articulation key held");
}

void nativeNoteExpressionRouting(){
    namespace music=producer::music;
    using Kind=desktop::Vst3NoteEvent::Kind;
    const auto key=desktop::defaultPluginKey;
    auto description=sonicDescription();
    description.name="HALion 7";
    PluginAssignment assignment{key,description,{},desktop::defaultPluginChannels({}),{}};
    auto synth=std::make_unique<TestInstrument>(description);
    auto* probe=synth.get();
    probe->testNativeNotes=true;
    const std::array alternate{PluginRack::HalionSlot{0,20,16}};
    PluginRack rack({{key,std::make_shared<desktop::HostedInstrument>(std::move(synth),false,true)}},{{key,assignment}},alternate);
    rack.prepare(48000,64);
    const PerformanceMidiSource layerA{0,1},layerB{0,2};
    const auto send=[&](auto frame,auto source,unsigned program,std::size_t id,bool perNote){
        rack.message(source,frame,{0,0x90,60,90,program,music::ArticulationMode::none,perNote},false,id);
    };
    send(0,layerA,1,0,true);
    rack.expressNote(layerA,0,0,music::NoteExpressionType::pan,0.25);
    send(4,layerA,20,1,true);
    send(8,layerB,20,1,true);
    send(11,layerA,1,2,false);
    send(12,layerA,1,3,false);
    rack.expressNote(layerA,16,1,music::NoteExpressionType::volume,0.1);
    rack.expressNote(layerA,16,0,music::NoteExpressionType::volume,0.2);
    rack.expressNote(layerB,17,1,music::NoteExpressionType::pan,0.8);
    rack.expressNote(layerB,17,99,music::NoteExpressionType::pan,0.9);
    rack.mix(nullptr,nullptr,32,0,nullptr);
    const auto& events=probe->noteEvents;
    require(events.size()==8,"Note Expression interfered with grouped notes or emitted to a missing note");
    const auto firstId=events[0].id,secondId=events[2].id,layerId=events[3].id,groupId=events[4].id;
    require(firstId>0&&firstId!=secondId&&secondId!=layerId&&layerId!=groupId&&groupId!=firstId,
        "Overlapping notes received aliased native IDs");
    require(events[0].kind==Kind::on&&events[1].kind==Kind::pan&&events[1].id==firstId&&events[1].value==0.25&&
        events[2].kind==Kind::on&&events[2].slot==16&&events[5].id==secondId&&events[5].slot==16&&
        events[6].id==firstId&&events[6].slot==0&&events[7].id==layerId&&events[7].slot==16,
        "Note Expression did not follow the onset Slot, note or layer");

    rack.message(layerA,32,{0,0x80,60,0},false,1);
    rack.message(layerA,33,{0,0x80,60,0},false,2);
    rack.expressNote(layerA,34,1,music::NoteExpressionType::volume,0.4);
    rack.reset(layerB,35);
    rack.message(layerA,36,{0,0x80,60,0},false,3);
    rack.muteChannel(38,0);
    rack.mix(nullptr,nullptr,16,32,nullptr);
    require(events.size()==4&&std::ranges::all_of(events,[](const auto& event){return event.kind==Kind::off;})&&
        events[0].id==secondId&&events[0].slot==16&&events[1].id==layerId&&events[1].slot==16&&
        events[2].id==groupId&&events[3].id==firstId,"Note Off, reset or mute missed the original native voice");
    send(48,layerA,20,1,true);
    rack.expressNote(layerA,49,1,music::NoteExpressionType::pan,0.9);
    rack.mix(nullptr,nullptr,16,48,nullptr);
    require(events.size()==2&&events[0].id!=secondId&&events[1].id==events[0].id,
        "A repeated score note reused the earlier VST3 note ID");
}

void sonicBandRest(){
    const auto key=desktop::defaultPluginKey;
    PluginAssignment assignment{key,sonicDescription(),{},desktop::defaultPluginChannels({}),{}};
    assignment.programs={{0,"Piano"},{16,"Organ"}};
    auto synth=std::make_unique<TestInstrument>();
    auto* probe=synth.get();
    auto voice=std::make_shared<desktop::HostedInstrument>(std::move(synth),false,true);
    voice->restoreSelectedProgram(15,16);
    PluginRack rack({{key,voice}},{{key,assignment}},{},{},{},"Pause",{},false,{{15,0,1,2.,10.}});
    rack.prepare(48000,64);
    std::uint64_t frame=0;
    const auto emit=[&](producer::music::MidiMessage message){rack.message({0,0},frame,message,false,SIZE_MAX);};
    const auto process=[&]{rack.mix(nullptr,nullptr,64,frame,nullptr);frame+=64;};
    rack.scorePosition("Pause",2.01,true);
    emit({15,0x90,48,96,17});
    emit({15,0xb0,64,127});
    emit({15,0xc0,0,0,1});
    process();
    require(probe->held[15]&&voice->savableProgram(15)==16,"The Band change replaced a held Program");
    emit({15,0x80,48,0});
    process();
    require(!probe->held[15]&&voice->savableProgram(15)==16,"The Band change replaced a sustained Program");
    emit({15,0xb0,64,0});
    process();
    std::this_thread::sleep_for(std::chrono::milliseconds(60));
    rack.scorePosition("Pause",2.80,true);
    process();
    require(probe->programs[15]->get()==16&&!voice->savableProgram(15)&&probe->programs[9]->get()==0,
        "The quiet Slot did not re-arm independently of the drum Slot");
    process();
    std::this_thread::sleep_until(voice->programPreparationReadyAt()-desktop::sonicProgramLead);
    process();
    require(probe->programs[15]->get()==0&&voice->savableProgram(15)==0,
        "Passing the re-arm interval did not restore the requested Program");

    rack.outputStopped();
    process();
    voice->restoreSelectedProgram(15,16);
    rack.scorePosition("Pause",2.01,true,2.0);
    emit({15,0xc0,0,0,1});
    process();
    require(voice->selectedProgram(15)==0&&probe->programs[15]->get()==0,
        "The rack deferred a Band change without enough time at the current speed");
}

void reuseHalionSlot(){
    auto description=sonicDescription();
    description.name="HALion 7";
    const auto key=desktop::defaultPluginKey;
    PluginAssignment assignment{key,description,{},desktop::defaultPluginChannels({}),{}};
    auto synth=std::make_unique<TestInstrument>(description);
    auto* probe=synth.get();
    auto reload=std::make_shared<desktop::HalionSlotReload>();
    using State=desktop::HalionSlotReload::State;
    reload->slot=15;
    reload->program=17;
    reload->earliest=.5;
    reload->deadline=6;
    reload->value=.75f;
    const std::array reused{PluginRack::HalionSlot{15,1,15}};
    PluginRack rack({{key,std::make_shared<desktop::HostedInstrument>(std::move(synth),false,true)}},
        {{key,assignment}},{},reused,{reload},"Segment");
    rack.prepare(48000,256);
    std::uint64_t frame=0;
    const auto mix=[&](unsigned blocks){
        for(unsigned i=0;i<blocks;++i){rack.mix(nullptr,nullptr,256,frame,nullptr);frame+=256;}
    };
    rack.scorePosition("Unrelated Segment",1,true);
    mix(10);
    require(reload->state==State::scheduled,"An unrelated Segment started a HALion reload");
    rack.scorePosition("Segment",1,true);
    rack.message({0,0},frame,{15,0x90,60,96,1},false,1);
    mix(20);
    require(probe->held[15]&&reload->state==State::scheduled,"A held note allowed a HALion reload");
    rack.message({0,0},frame,{15,0xb0,64,127},false,SIZE_MAX);
    rack.message({0,0},frame,{15,0x80,60,0},false,1);
    mix(20);
    require(!probe->held[15]&&reload->state==State::scheduled,"A held pedal allowed a HALion reload");
    rack.message({0,0},frame,{15,0xb0,64,0},false,SIZE_MAX);
    probe->tail=.001f;
    mix(20);
    require(reload->state==State::scheduled,"An audible release allowed a HALion reload");
    probe->tail=.00005f;
    mix(9);
    require(reload->state==State::scheduled,"A short pause allowed a HALion reload");
    mix(1);
    require(reload->state==State::requested&&probe->request->get()==.75f&&rack.reloadedSlots().test(15),
        "The HALion request was not delivered during the quiet interval");
    rack.message({0,0},frame,{15,0x90,67,96,17},false,2);
    mix(1);
    require(!probe->held[15]&&rack.failed()&&!rack.failureReason().empty(),
        "An unavailable HALion Program played the previous sound or failed silently");
    reload->state=State::acknowledged;
    mix(127);
    require(reload->state==State::acknowledged,"The HALion Program became ready before the settling period");
    mix(1);
    rack.message({0,0},frame,{15,0x90,67,96,17},false,3);
    mix(1);
    require(probe->held[15]&&reload->state==State::ready,"The ready Program did not play on the reused A slot");
}

void halionNamedAutomation(const juce::PluginDescription& description){
    const auto key=desktop::defaultPluginKey;
    PluginAssignment assignment{key,description,{},desktop::defaultPluginChannels({}),{}};
    assignment.automation={{0,102,"42","Reverb.Mix"}};
    const auto config=desktop::decodePluginAssignments(desktop::encodePluginAssignments({{key,assignment}}));
    require(config.at(key).automation==assignment.automation,"The named automation route did not round-trip");
    auto synth=std::make_unique<TestInstrument>(description);
    auto* probe=synth.get();
    auto voice=std::make_shared<desktop::HostedInstrument>(std::move(synth),false,true);
    PluginRack rack({{key,voice}},config);
    rack.prepare(48000,64);
    probe->trackMix=true;
    rack.message({0,0},0,{0,0xb0,102,0},false,SIZE_MAX);
    rack.message({0,0},16,{1,0xb0,102,64},false,SIZE_MAX);
    rack.message({0,0},32,{0,0xb0,102,127},false,SIZE_MAX);
    rack.mix(nullptr,nullptr,64,0,nullptr);
    const std::vector<std::pair<int,float>> points{{32,0.0f},{32,1.0f}};
    require(probe->mixPoints==points,"Named automation lost its channel or audio frame");

    probe->effectMix->title="Filter.Cutoff";
    probe->updateHostDisplay(juce::AudioProcessorListener::ChangeDetails{}.withParameterInfoChanged(true));
    rack.message({0,0},64,{0,0xb0,102,0},false,SIZE_MAX);
    rack.mix(nullptr,nullptr,64,64,nullptr);
    require(probe->effectMix->get()==1.0f,"Pending parameter metadata still permitted a write through the old binding");
    rack.refreshAutomation();
    rack.message({0,0},128,{0,0xb0,102,0},false,SIZE_MAX);
    rack.mix(nullptr,nullptr,64,128,nullptr);
    require(probe->effectMix->get()==1.0f&&rack.failed()&&!rack.failureReason().empty(),
        "A saved automation route wrote to a different control after an ID was reused");
}

void nativeParameterAutomation(){
    const auto key=desktop::defaultPluginKey;
    const auto description=sonicDescription();
    const PluginAssignment assignment{key,description,{},desktop::defaultPluginChannels({}),{}};
    auto synth=std::make_unique<TestInstrument>();
    auto* probe=synth.get();
    auto voice=std::make_shared<desktop::HostedInstrument>(std::move(synth),false,true);
    PluginRack rack({{key,voice}},{{key,assignment}});
    rack.prepare(48000,64);

    namespace music=producer::music;
    namespace engine=producer::engine;
    engine::SegmentPlayback score;
    score.length=768;
    const auto component=desktop::halionAutomationComponent(desktop::HalionProduct::sonic);
    score.instrumentAutomation.push_back({{component,42,0,"Reverb.Mix"},
        {{0,0,.234567f,.234567f,music::ParameterShape::jump},
         {10,10,.876543f,.876543f,music::ParameterShape::jump},
         {20,44,.1f,.8f,music::ParameterShape::linear}}});
    const auto plan=score.compile(48000);
    require(plan.instrumentAutomation.size()==1&&plan.instrumentAutomation[0].points.size()>6,
        "Instrument automation lost its independent lane or ramp");

    engine::Renderer renderer;
    renderer.setPlan(plan);
    renderer.start();
    std::array<float,64> left{},right{};
    const auto render=[&](std::uint64_t frame){
        renderer.render(left.data(),right.data(),64,{},nullptr,nullptr,{
            .outputFrameBase=frame,.performanceMidi=&rack,.instruments=&rack});
        rack.mix(left.data(),right.data(),64,frame,nullptr);
    };
    render(0);
    require(std::ranges::any_of(probe->nativePoints,[](const auto& point){
        return point.id==42&&point.offset==0&&point.value==.234567f;
    }),"The curve's normalized value was quantized or lost at playback start");
    for(std::uint64_t frame=64;frame<=256;frame+=64)render(frame);
    require(std::ranges::any_of(probe->nativePoints,[](const auto& point){
        return point.id==42&&point.offset==57&&point.value==.876543f;
    }),"The authored jump missed its VST3 sample offset");
    require(probe->effectMix->get()==.5f&&!rack.failed(),
        "A dedicated parameter was sent through the edit controller");

    rack.automate(320,{component,42,0,"Stale name"},0);
    rack.mix(left.data(),right.data(),64,320,nullptr);
    require(rack.failed()&&probe->nativePoints.empty(),"A stale dedicated lane still sent a VST3 point");
}

void parameterTakeEdits(){
    using desktop::ParameterTake;
    using Shape=ParameterTake::Shape;
    ParameterTake take;
    take.beginGesture();
    require(take.add(100,0,.2f)&&take.add(200,0,.6f)&&take.add(200,0,.8f),
        "The take could not store editor gestures");
    require(take.add(50,1,.3f)&&take.add(80,1,.4f),"The take could not continue after a loop");
    take.endGesture();
    require(take.add(180,1,.9f),"The take could not store an isolated edit");
    const std::vector<ParameterTake::Curve> existing{{20,70,0,1},{350,380,1,0}};
    const auto edit=take.edit(existing,1,false);
    require(edit.replace==std::vector<std::size_t>{0}&&edit.curves.size()==4&&
        edit.curves[0]==ParameterTake::Curve{50,80,.3f,.4f,Shape::linear}&&
        edit.curves[1].start==100&&edit.curves[1].end==179&&
        edit.curves[2]==ParameterTake::Curve{180,180,.9f,.9f,Shape::jump}&&
        edit.curves[3].start==181&&edit.curves[3].end==200&&edit.curves[3].to==.8f,
        "The take joined points across a loop or an isolated edit damaged the remaining ramp");
    const auto discrete=take.edit({},.5f,true);
    require(discrete.curves.front()==ParameterTake::Curve{0,0,.5f,.5f,Shape::jump}&&
        std::ranges::all_of(discrete.curves,[](const auto& c){return c.start==c.end&&c.shape==Shape::jump;}),
        "Discrete edits were interpolated or lacked the initial value");
}

void instrumentBusOutputs(){
    auto description=sonicDescription();
    description.name="HALion 7";
    const auto key=desktop::defaultPluginKey;
    auto synth=std::make_unique<TestInstrument>(description);
    auto* probe=synth.get();
    probe->separateBuses=true;
    auto voice=std::make_shared<desktop::HostedInstrument>(std::move(synth),false,true);
    const auto actual=voice->stereoOutputs();
    require(actual.size()==2&&actual[0].name=="Main"&&actual[1].name=="Aux"&&actual[1].left==2,
        "The additional stereo bus did not receive its process-buffer channel range");
    PluginAssignment entry{key,description,{},desktop::defaultPluginChannels({}),{}};
    const auto legacy=desktop::decodePluginAssignments(desktop::encodePluginAssignments({{key,entry}}));
    require(!legacy.at(key).outputs,"An existing Project unexpectedly opted in to additional outputs");
    entry.outputs=std::vector<desktop::PluginOutputRoute>{{0,"Main","Piano",true,true},{1,"Aux","Drums",false,true}};
    const auto loaded=desktop::decodePluginAssignments(desktop::encodePluginAssignments({{key,entry}}));
    require(loaded.at(key).outputs==entry.outputs,"HALion output labels or switches did not survive Project reload");
    struct Capture final : producer::engine::InstrumentBusCapture {
        std::array<std::array<float,80>,2> left{},right{};
        void write(unsigned index,int offset,std::span<const float> l,std::span<const float> r) noexcept override {
            std::ranges::copy(l,left[index].begin()+offset);
            std::ranges::copy(r,right[index].begin()+offset);
        }
    } tap;
    PluginRack rack({{key,voice}},loaded);
    rack.prepare(48000,64);
    rack.message({0,0},0,{0,0x90,60,96},false,0);
    rack.message({0,0},0,{1,0x90,69,96},false,1);
    std::array<float,64> left{},right{};
    const auto calls=probe->calls;
    rack.mix(left.data(),right.data(),64,0,nullptr,&tap,7);
    require(probe->calls==calls+1&&left[0]==.25f&&right[0]==.125f&&tap.left[0][7]==.25f&&
        tap.left[1][6]==0&&tap.left[1][7]==.5f&&tap.right[1][70]==.25f,
        "The monitored and exported buses did not come from the same uncombined stereo block");
    auto stale=loaded;
    stale.at(key).outputs->at(1).name="Moved Bus";
    PluginRack changed({{key,voice}},stale);
    require(changed.missingOutputBuses()&&!changed.exportBusIssue().empty()&&changed.exportBuses().size()==1,
        "The rack accepted a bus whose name no longer matches its index");
}

void defaultSonicPrograms(){
    const auto key=desktop::defaultPluginKey;
    PluginAssignment assignment{key,sonicDescription(),{},desktop::defaultPluginChannels({}),{}};
    assignment.programs={{16,"Drawbar Organ"}};
    assignment.preparedHalionPrograms[15]="Sonic Organ.vstpreset";
    const auto config=desktop::decodePluginAssignments(desktop::encodePluginAssignments({{key,assignment}}));
    require(config.at(key).programs==assignment.programs&&
        config.at(key).preparedHalionPrograms==assignment.preparedHalionPrograms,
        "The default Sonic assignment lost its GM map or prepared Program");
    auto synth=std::make_unique<TestInstrument>();
    auto* probe=synth.get();
    PluginRack rack({{key,std::make_shared<desktop::HostedInstrument>(std::move(synth),false,true)}},config);
    rack.prepare(48000,64);
    for(std::uint32_t channel=0;channel<16;++channel){
        require(rack.assigned(channel)&&!rack.overridesAuthoredInstrument(channel),"The default Sonic routes were incomplete");
        rack.message({0,0},0,{channel,0xc0,16,0},false,SIZE_MAX);
        rack.message({0,0},0,{channel,0x90,60,96},false,channel);
    }
    rack.mix(nullptr,nullptr,64,0,nullptr);
    require(std::ranges::count(probe->held,true)==16,"The default Sonic did not reach all 16 MIDI channels");
    require(probe->programs[0]->get()==16&&probe->programs[9]->get()==0&&probe->programs[15]->get()==0,
        "A Sonic GM change overwrote a drum kit or a local Program");

    require(!config.at(key).preparedSonicGmSounds[0],"An older Project gained an unverified prepared GM sound");
    const std::array<std::uint8_t,3> state{1,2,3};
    assignment.state.append(state.data(),state.size());
    assignment.preparedSonicGmSounds[0]=desktop::PreparedSonicGmSound{0,16,"Drawbar Organ"};
    assignment.preparedSonicGmSounds[1]=desktop::PreparedSonicGmSound{1,16,"Renamed sound"};
    const auto saved=desktop::decodePluginAssignments(desktop::encodePluginAssignments({{key,assignment}}));
    const auto& hints=saved.at(key).preparedSonicGmSounds;
    require(hints[0]&&hints[0]->pchannel==0&&hints[0]->program==16&&hints[0]->name=="Drawbar Organ"&&!hints[1],
        "A prepared GM sound lost its routing or survived a changed registration");

    auto restored=std::make_unique<TestInstrument>();
    auto* restoredProbe=restored.get();
    desktop::HostedInstrument restoredVoice(std::move(restored),false,true);
    restoredVoice.restoreSelectedProgram(0,16);
    require(restoredProbe->programs[0]->get()==0&&restoredVoice.selectedProgram(0)==16&&
        !restoredVoice.selectProgram(0,16)&&restoredVoice.programChangedAt(0)==std::chrono::steady_clock::time_point{},
        "Restoring an already loaded sound emitted a new Program Change");
    require(restoredVoice.savableProgram(0)==16&&restoredVoice.selectProgram(0,0)&&!restoredVoice.savableProgram(0),
        "A conflicting write of the current parameter value was treated as proof for the saved Multi");
    restoredVoice.forgetSelectedProgram(0);
    require(restoredVoice.selectProgram(0,16)&&restoredProbe->programs[0]->get()==16&&restoredVoice.savableProgram(0)==16&&
        restoredVoice.programChangedAt(0)!=std::chrono::steady_clock::time_point{},
        "An invalidated prepared sound did not use normal Program Change");
    restoredVoice.prepare(48000,64);
    *restoredProbe->programs[0]=0;
    restoredVoice.restoreSelectedProgram(0,16);
    require(restoredVoice.prepareProgram(0,16)==std::chrono::steady_clock::time_point{}&&restoredProbe->programs[0]->get()==0,
        "An unchanged saved sound acquired a preparation wait");
    restoredVoice.prepareProgram(0,0);
    require(restoredProbe->programs[0]->get()==16&&!restoredVoice.savableProgram(0),
        "Sonic skipped the distinct Program Change or marked it ready for saving");
    restoredVoice.warmUpBlock();
    const auto readyAt=restoredVoice.prepareProgram(0,0);
    require(restoredProbe->programs[0]->get()==16,
        "Sonic sent both values before the intervening audio blocks");
    std::this_thread::sleep_until(readyAt-desktop::sonicProgramLead);
    restoredVoice.warmUpBlock();
    require(restoredProbe->programs[0]->get()==0&&restoredVoice.savableProgram(0)==0&&
        restoredVoice.programPreparationReadyAt()==restoredVoice.programChangedAt(0)+desktop::sonicProgramLead,
        "Sonic did not start the final preparation wait from the dispatched target value");
}
void heldSequenceAudition(){
    using namespace producer;
    const auto description=sonicDescription();
    const auto key=desktop::defaultPluginKey;
    auto synth=std::make_unique<TestInstrument>(description);
    auto* probe=synth.get();
    const PluginRack::Voices voices{{key,std::make_shared<desktop::HostedInstrument>(std::move(synth),false,true)}};
    const PluginAssignment entry{key,description,{},{desktop::defaultPluginChannels({})},{}};
    engine::AudioPlayer player(engine::AudioPlayer::OutputBackend::external);
    require(player.prepareExternalOutput(48000,64,"Test external output").empty(),"Could not open the test callback");
    player.setInstrumentRack(std::make_shared<PluginRack>(voices,PluginAssignments{{key,entry}}));
    engine::SegmentPlayback primary;
    primary.length=6144;
    primary.notes={{0,6144,0,52,96}};
    player.setMusic(std::move(primary),false);
    require(player.start(),"Could not start the primary for the audition test");

    std::array<float,64> left{},right{};
    float* output[]{left.data(),right.data()};
    const auto render=[&]{player.renderExternalOutput(output,2,64,0);};
    const auto noteOn=[&](int pitch){return std::ranges::any_of(probe->events,[pitch](const auto& e){return e.noteOn&&e.number==pitch;});};
    const auto noteOff=[&](int pitch){return std::ranges::any_of(probe->events,[pitch](const auto& e){return e.noteOff&&e.number==pitch;});};
    engine::SegmentPlayback preview;
    preview.length=768;
    preview.notes={{0,384,0,60,96}};
    const auto first=player.auditionHeld(preview);
    render();
    require(noteOn(52)&&noteOn(60),"Primary and held audition did not both receive a note-on");
    for(int i=0;i<480;++i){
        render();
        require(!noteOff(60),"A held audition sent a scheduled note-off");
    }
    require(player.auditioning(),"The held audition expired at its preview length");

    preview.notes.front().pitch=64;
    const auto second=player.auditionHeld(preview);
    player.releaseHeldAudition(first);
    render();
    require(noteOff(60)&&noteOn(64)&&!noteOff(52),"Changing audition pitch disturbed the primary or failed to release the old pitch");
    player.releaseHeldAudition(second);
    render();
    require(noteOff(64)&&!noteOff(52)&&player.playing(),"Mouse release did not send note-off only for the audition");
    for(int i=0;i<100&&player.auditioning();++i)render();
    require(!player.auditioning(),"The held audition did not finish after its release envelope");

    const auto cancelled=player.auditionHeld(preview);
    player.releaseHeldAudition(cancelled);
    render();
    require(!noteOn(64)&&!player.auditioning(),"An audition cancelled before its first callback still started");

    const auto replaced=player.auditionHeld(preview);
    render();
    require(noteOn(64),"The next audition did not start");
    player.audition({{0,384,0,67,96}},{},768);
    player.releaseHeldAudition(replaced);
    render();
    require(noteOff(64)&&!noteOff(52)&&player.auditioning(),"Replacing a held audition left a note on the plug-in rack or stopped the new preview");
}
}

int main(){
    try{
        run();defaultRoutes();isolatedHalionAudition();alternateHalionRoutes();alternateSonicRoutes();sonicBandRest();reuseHalionSlot();
        defaultSonicPrograms();articulationSlotRouting();nativeNoteExpressionRouting();nativeParameterAutomation();parameterTakeEdits();
        instrumentBusOutputs();heldSequenceAudition();
        auto description=sonicDescription();
        halionNamedAutomation(description);
        description.name="HALion 7";
        halionNamedAutomation(description);
    }
    catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
