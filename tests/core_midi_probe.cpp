#include <producer/engine/audio_player.h>
#include <producer/engine/midi_take.h>
#include <producer/project/document.h>
#include <producer/formats/midi_segment.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <iostream>
#include <mutex>

using namespace producer;
namespace {
double now(){return juce::Time::getMillisecondCounterHiRes()*0.001;}
struct Monitor final:juce::MidiInputCallback {
    struct Item {std::uint8_t status,a,b;double time;};std::mutex mutex;std::vector<Item> events;
    void handleIncomingMidiMessage(juce::MidiInput*,const juce::MidiMessage& m) override {const auto* b=m.getRawData();if(m.getRawDataSize()<2)return;std::lock_guard lock(mutex);events.push_back({b[0],b[1],static_cast<std::uint8_t>(m.getRawDataSize()>2?b[2]:0),now()});}
    std::vector<Item> snapshot(){std::lock_guard lock(mutex);return events;}
};
std::optional<std::string> checkMidiTeardown(const std::string& endpoint,auto monitorEvents){
    const auto waitFor=[](auto condition){
        const auto deadline=now()+1.0;
        do {
            if(condition())return true;
            juce::Thread::sleep(1);
        } while(now()<deadline);
        return false;
    };
    const auto sendHeldNote=[&](engine::MidiDevices& midi){
        const auto before=midi.status().sent;
        const auto received=monitorEvents().size();
        midi.beginAudioBlock(now(),48000,256,0,0);
        midi.send({0,0x90,69,100},0);
        midi.send({0,0xb0,64,127},1);
        if(!waitFor([&]{return midi.status().sent==before+2;}))return false;
        return waitFor([&]{
            const auto events=monitorEvents();
            return events.size()>received&&events.back().status==0xb0&&events.back().a==64&&events.back().b==127;
        });
    };

    enum class Stop { immediate, acknowledged, resumed };
    for(const auto mode:{Stop::immediate,Stop::acknowledged,Stop::resumed}){
        std::size_t before=0;
        {
            engine::MidiDevices midi;
            if(endpoint.empty()||!midi.selectOutput(endpoint))return "Cannot open the virtual MIDI teardown destination";
            if(!sendHeldNote(midi))return "MIDI teardown probe did not deliver the held note and pedal";
            before=monitorEvents().size();
            midi.audioStopped();
            if(mode!=Stop::immediate&&!waitFor([&]{return monitorEvents().size()>=before+48;}))
                return "Audio stop did not silence the virtual MIDI destination";
            if(mode==Stop::resumed){
                if(!sendHeldNote(midi))return "MIDI output did not resume after audio stop";
                before=monitorEvents().size();
            }
        }
        if(!waitFor([&]{return monitorEvents().size()>=before+48;}))
            return "MIDI teardown left a held note or pedal";
        juce::Thread::sleep(50); // Allow a second Core MIDI delivery to reach the monitor.
        const auto events=monitorEvents();
        if(events.size()!=before+48)return "MIDI teardown sent more than one reset";
        const std::array<std::uint8_t,3> resetControllers{64,123,120};
        for(std::size_t ch=0;ch<16;++ch)for(std::size_t i=0;i<resetControllers.size();++i){
            const auto& event=events[before+ch*resetControllers.size()+i];
            if(event.status!=(0xb0|ch)||event.a!=resetControllers[i]||event.b!=0)
                return "MIDI teardown reset did not clear every channel";
        }
    }
    return {};
}
class Peer final:private juce::Timer {
public:
    Monitor callback;std::unique_ptr<juce::MidiOutput> keyboard;std::unique_ptr<juce::MidiInput> monitor;
    juce::File folder;juce::String inputName,outputName;int handled=0;double first69=0;
    explicit Peer(juce::File dir):folder(std::move(dir)){
        folder.createDirectory();const auto config=juce::JSON::parse(folder.getChildFile("names.json"));
        const auto suffix=juce::String(juce::Time::getMillisecondCounter());inputName=config.getProperty("inputName","Producer Peer Keyboard "+suffix).toString();outputName=config.getProperty("outputName","Producer Peer Monitor "+suffix).toString();
        createInput();createOutput();write();startTimer(10);
    }
    void createInput(){keyboard=juce::MidiOutput::createNewDevice(inputName);}
    void createOutput(){monitor=juce::MidiInput::createNewDevice(outputName,&callback);if(monitor)monitor->start();}
    void timerCallback() override{
        const auto command=juce::JSON::parse(folder.getChildFile("commands.json"));if(const auto* array=command.getArray())while(handled<array->size()){
            const auto item=(*array)[handled++];const auto action=item["action"].toString();
            if(action=="dropInput")keyboard.reset();else if(action=="newInput")createInput();
            else if(action=="dropOutput"){if(monitor)monitor->stop();monitor.reset();}else if(action=="newOutput")createOutput();
            else if(action=="quit"){write();juce::JUCEApplicationBase::quit();return;}
            else if(action=="midi"&&keyboard){const auto status=int(item["status"]),a=int(item["a"]),b=int(item["b"]);const std::uint8_t bytes[]{static_cast<std::uint8_t>(status),static_cast<std::uint8_t>(a),static_cast<std::uint8_t>(b)};keyboard->sendMessageNow(juce::MidiMessage(bytes,(status&0xe0)==0xc0?2:3));if((status&0xf0)==0x90&&a==69&&b&&first69==0)first69=now();}
        }
        write();
    }
    void write(){auto* o=new juce::DynamicObject;juce::var value(o);o->setProperty("inputName",inputName);o->setProperty("outputName",outputName);o->setProperty("inputLive",bool(keyboard));o->setProperty("outputLive",bool(monitor));o->setProperty("firstOn69Sent",first69);o->setProperty("commandsExecuted",handled);juce::Array<juce::var> events;
        for(const auto& item:callback.snapshot()){auto* e=new juce::DynamicObject;e->setProperty("status",int(item.status));e->setProperty("a",int(item.a));e->setProperty("b",int(item.b));e->setProperty("time",item.time);events.add(juce::var(e));}o->setProperty("events",events);folder.getChildFile("status.json").replaceWithText(juce::JSON::toString(value,true));}
};
class Probe final:private juce::Timer {
public:
    Monitor callback;
    engine::AudioPlayer player;
    juce::ChildProcess peerProcess;juce::File peerFolder;juce::Array<juce::var> commands;
    engine::MidiTake take{1};
    juce::File destination;juce::String keyboardName,monitorName;
    std::optional<std::string> audioDevice;
    unsigned step=0;bool failed=false,done=false;double began=0,inputSent=0;
    music::Tick expectedOn=0;bool disconnectedInput=false,reconnectedInput=false,disconnectedOutput=false,reconnectedOutput=false;
    float unplugPeak=1,finalPeak=1;unsigned availableInputs=0,availableOutputs=0;
    std::vector<std::string> problems;
    explicit Probe(juce::File file,std::optional<std::string> device):destination(std::move(file)),audioDevice(std::move(device)){
        availableInputs=static_cast<unsigned>(player.midi().inputs().size());availableOutputs=static_cast<unsigned>(player.midi().outputs().size());
        const auto suffix=juce::String(juce::Time::getMillisecondCounter());keyboardName="Producer Probe Keyboard "+suffix;monitorName="Producer Probe Monitor "+suffix;
        peerFolder=destination.getParentDirectory().getChildFile("peer-"+suffix);peerFolder.createDirectory();auto* names=new juce::DynamicObject;names->setProperty("inputName",keyboardName);names->setProperty("outputName",monitorName);peerFolder.getChildFile("names.json").replaceWithText(juce::JSON::toString(juce::var(names),true));
        require(peerProcess.start(juce::StringArray{juce::File::getSpecialLocation(juce::File::currentExecutableFile).getFullPathName(),"--peer",peerFolder.getFullPathName()}),"Cannot start virtual MIDI peer process");if(failed){finish();return;}
        setupBegan=now();startTimer(10);
    }
    double setupBegan=0;bool ready=false;
    std::string idFor(bool input,const juce::String& name){const auto all=input?player.midi().inputs():player.midi().outputs();for(const auto& d:all)if(juce::String(d.name).contains(name))return d.id;return {};}
    void setup(){
        const auto input=idFor(true,keyboardName),output=idFor(false,monitorName);
        if(input.empty()||output.empty()){if(now()-setupBegan>2){require(false,"Virtual endpoints were not enumerated within 2 seconds");finish();}return;}
        require(player.midi().selectInput(input,2),"Cannot open virtual MIDI input");require(player.midi().selectOutput(output,2),"Cannot open virtual MIDI output");
        require(player.configureOutput(48000,256,audioDevice).empty(),"Cannot configure Core Audio at 48k/256");
        const auto audio=player.stats();
        require(audio.outputReady&&audio.sampleRate==48000&&audio.bufferFrames==256&&(!audioDevice||audio.device==*audioDevice),
                "Core Audio did not use the requested output configuration");
        if(failed){finish();return;}
        player.midi().setEcho(true);player.midi().setThru(true);
        music::Note note{0,96,34,72,70};note.releaseVelocity=23;player.setMusic({note},{{0,120}},6144,{}, {},{},false,{{0,{34,0xc0,41,0}}});
        began=now();player.midi().beginTake(1);require(player.start(),"Audio/MIDI playback did not start");ready=true;
    }
    void require(bool yes,const char* why){if(!yes){failed=true;problems.emplace_back(why);}}
    ~Probe() override {if(peerProcess.isRunning()){action("quit");if(!peerProcess.waitForProcessToFinish(2000))peerProcess.kill();}}
    juce::var peerState(){return juce::JSON::parse(peerFolder.getChildFile("status.json"));}
    void action(const char* name,const juce::MidiMessage* message=nullptr){auto* o=new juce::DynamicObject;o->setProperty("action",name);if(message){const auto* data=message->getRawData();o->setProperty("status",int(data[0]));o->setProperty("a",int(data[1]));o->setProperty("b",message->getRawDataSize()>2?int(data[2]):0);}commands.add(juce::var(o));peerFolder.getChildFile("commands.json").replaceWithText(juce::JSON::toString(juce::var(commands),true));}
    void send(const juce::MidiMessage& m){action("midi",&m);}
    std::vector<Monitor::Item> monitorEvents(){std::vector<Monitor::Item> value;const auto state=peerState();if(const auto* events=state["events"].getArray())for(const auto& e:*events)value.push_back({static_cast<std::uint8_t>(int(e["status"])),static_cast<std::uint8_t>(int(e["a"])),static_cast<std::uint8_t>(int(e["b"])),double(e["time"])});return value;}
    void timerCallback() override {
        if(!ready){setup();return;}
        for(const auto& item:player.midi().drainCapture())take.add(item);
        const auto time=now()-began;
        const double times[]{0.20,0.30,0.50,0.70,0.90,1.10,1.20,1.30,1.50,1.70,1.90,2.00,2.20,2.40,2.60,2.80,3.00,3.20,3.40,3.60,3.80,4.00};
        if(step>=std::size(times)||time<times[step])return;
        switch(step++){
            case 0:expectedOn=player.position();inputSent=now();send(juce::MidiMessage::noteOn(3,69,static_cast<juce::uint8>(100)));break;
            case 1:send(juce::MidiMessage::controllerEvent(3,64,127));break;
            case 2:send(juce::MidiMessage::noteOff(3,69,static_cast<juce::uint8>(23)));break;
            case 3:send(juce::MidiMessage::controllerEvent(3,64,0));break;
            case 4:player.stop(true);break;
            case 5:take.finish(player.position());break;
            case 6:send(juce::MidiMessage::noteOn(3,75,static_cast<juce::uint8>(90)));break;
            case 7:action("dropInput");break;
            case 8:{player.midi().poll();const auto state=peerState();disconnectedInput=!player.midi().status().inputConnected&&!bool(state["inputLive"]);if(!disconnectedInput){--step;if(time>3.5){require(false,"Input removal notification exceeded 2 seconds");finish();}return;}began+=std::max(0.0,time-1.5);break;}
            case 9:unplugPeak=player.stats().lastBlockPeak;action("newInput");break;
            case 10:{player.midi().poll();const auto id=idFor(true,keyboardName);if(id.empty()||!player.midi().selectInput(id,2)){--step;if(time>3.9){require(false,"Input re-enumeration/reconnect exceeded 2 seconds");finish();}return;}began+=std::max(0.0,time-1.9);reconnectedInput=player.midi().status().inputConnected;send(juce::MidiMessage::noteOn(3,77,static_cast<juce::uint8>(90)));break;}
            case 11:send(juce::MidiMessage::noteOff(3,77));break;
            case 12:player.stop(true);break;
            case 13:player.setMusic({{0,384,2,84,90}},{{0,120}},768);player.start();break;
            case 14:player.stop(true);break;
            case 15:send(juce::MidiMessage::noteOn(3,78,static_cast<juce::uint8>(90)));break;
            case 16:action("dropOutput");break;
            case 17:{player.midi().poll();const auto state=peerState();disconnectedOutput=!player.midi().status().outputConnected&&!bool(state["outputLive"]);if(!disconnectedOutput){--step;if(time>5.2){require(false,"Output removal notification exceeded 2 seconds");finish();}return;}began+=std::max(0.0,time-3.2);action("newOutput");break;}
            case 18:{unplugPeak=std::max(unplugPeak,player.stats().lastBlockPeak);player.midi().poll();const auto id=idFor(false,monitorName);if(id.empty()||!player.midi().selectOutput(id,2)){--step;if(time>5.4){require(false,"Output re-enumeration/reconnect exceeded 2 seconds");finish();}return;}began+=std::max(0.0,time-3.4);reconnectedOutput=player.midi().status().outputConnected;send(juce::MidiMessage::noteOn(3,80,static_cast<juce::uint8>(90)));break;}
            case 19:send(juce::MidiMessage::noteOff(3,80));break;
            case 20:player.stop(true);break;
            case 21:finalPeak=player.stats().lastBlockPeak;finish();break;
            default:break;
        }
    }
    void finish(){
        if(done)return;done=true;stopTimer();player.stop(true);
        const auto midi=player.midi().status();const auto audio=player.stats();const auto wire=monitorEvents();const auto actualInputSent=double(peerState()["firstOn69Sent"]);if(actualInputSent>0)expectedOn+=static_cast<music::Tick>(std::llround((actualInputSent-inputSent)*1536));
        bool scoreOn=false,scoreOff=false,inputOn=false,inputOff=false,restarted=false,newOutput=false,alias=false;double scoreTime=0,scoreDuration=0,echoLatency=0;
        std::array<std::array<unsigned,128>,16> keys{};
        for(const auto& m:wire){const auto type=m.status&0xf0,ch=m.status&15;
            if(type==0x90&&m.b){++keys[ch][m.a];if(m.a==72){scoreOn=true;scoreTime=m.time;}if(m.a==69){inputOn=true;echoLatency=m.time-actualInputSent;}if(m.a==77)restarted=true;if(m.a==80)newOutput=true;if(m.a==84)alias=true;}
            if(type==0x80||(type==0x90&&!m.b)){if(keys[ch][m.a])--keys[ch][m.a];if(m.a==72){scoreOff=m.b==23;scoreDuration=m.time-scoreTime;}if(m.a==69)inputOff=m.b==23;}
            if(type==0xb0&&m.a==120)keys[ch]={};
        }
        unsigned hanging=0;for(const auto& channel:keys)for(auto n:channel)hanging+=n;
        require(scoreOn&&scoreOff&&std::abs(scoreDuration-0.0625)<0.015,"Core MIDI score timing/release velocity outside 15ms tolerance");
        require(inputOn&&inputOff&&echoLatency>=0&&echoLatency<0.1,"MIDI Thru note/velocity or latency failed");require(!alias&&midi.unrouted>0,"Different PChannel ports aliased");
        require(disconnectedInput&&reconnectedInput&&disconnectedOutput&&reconnectedOutput&&restarted&&newOutput,"Device lifecycle did not recover");
        require(unplugPeak==0&&finalPeak==0&&hanging==0,"Disconnect or Panic left sounding keys");require(midi.inputDrops==0&&midi.outputDrops==0&&midi.captureDrops==0&&midi.error.empty(),"MIDI queue/device error");
        require(midi.maximumOutputLateness<0.015,"Output worker exceeded 15ms dispatch tolerance");
        player.midi().selectInput({},2);player.midi().selectOutput({},2);
        const auto teardownError=checkMidiTeardown(idFor(false,monitorName),[this]{return monitorEvents();});
        if(teardownError)require(false,teardownError->c_str());
        auto root=formats::directmusic::newSegment("Recorded virtual MIDI");for(const auto& pass:take.passes())formats::appendMidiTake(root,2,pass);const auto segment=formats::directmusic::inspectSegment(root);
        require(segment.notes.size()==1,"Recorded MIDI note count incorrect");if(!segment.notes.empty()){const auto& note=segment.notes.front().note;require(note.channel==34&&note.pitch==69&&note.velocity==100&&note.releaseVelocity==23,"Recorded MIDI fields incorrect");require(std::abs(note.time-expectedOn)<=32&&note.duration>400&&note.duration<520,"Recorded note time outside two-buffer tolerance");}
        destination.getParentDirectory().createDirectory();project::Document document(std::move(root),true);document.save(destination.getSiblingFile("RecordedTake.sgp").getFullPathName().toStdString());formats::writeFileAtomic(destination.getSiblingFile("RecordedTake.mid").getFullPathName().toStdString(),formats::exportMidi(document.root()).bytes);
        auto* object=new juce::DynamicObject;juce::var report(object);object->setProperty("passed",!failed);object->setProperty("steps",static_cast<int>(step));object->setProperty("peerDirectory",peerFolder.getFullPathName());object->setProperty("scope","Actual Core MIDI virtual endpoints and Core Audio live synth; no acoustic capture or physical MIDI hardware test. Timing limits fixed before execution: output 15ms, echo 100ms, record 32 clocks.");
        object->setProperty("audioDevice",juce::String(audio.device));
        object->setProperty("outputLatencySamples",static_cast<int>(audio.synth.outputLatencySamples));
        object->setProperty("sampleRate",audio.sampleRate);object->setProperty("bufferFrames",static_cast<int>(audio.bufferFrames));object->setProperty("inputReceived",static_cast<juce::int64>(midi.received));object->setProperty("outputSent",static_cast<juce::int64>(midi.sent));object->setProperty("unrouted",static_cast<juce::int64>(midi.unrouted));object->setProperty("disconnects",static_cast<juce::int64>(midi.disconnects));object->setProperty("reconnects",static_cast<juce::int64>(midi.reconnects));
        object->setProperty("inputDrops",static_cast<juce::int64>(midi.inputDrops));object->setProperty("outputDrops",static_cast<juce::int64>(midi.outputDrops));object->setProperty("captureDrops",static_cast<juce::int64>(midi.captureDrops));object->setProperty("maximumOutputLatenessSeconds",midi.maximumOutputLateness);object->setProperty("scoreNoteDurationSeconds",scoreDuration);object->setProperty("echoLatencySeconds",echoLatency);object->setProperty("unplugPeak",unplugPeak);object->setProperty("finalPeak",finalPeak);object->setProperty("hangingKeys",static_cast<int>(hanging));object->setProperty("expectedRecordOn",static_cast<juce::int64>(expectedOn));
        if(!segment.notes.empty()){object->setProperty("recordedOn",static_cast<juce::int64>(segment.notes[0].note.time));object->setProperty("recordedDuration",static_cast<juce::int64>(segment.notes[0].note.duration));}
        object->setProperty("inputDisconnected",disconnectedInput);object->setProperty("inputReconnected",reconnectedInput);object->setProperty("outputDisconnected",disconnectedOutput);object->setProperty("outputReconnected",reconnectedOutput);object->setProperty("key77AfterReconnect",restarted);object->setProperty("key80AfterReconnect",newOutput);
        juce::Array<juce::var> listed;for(const auto& d:player.midi().inputs())listed.add(juce::String(d.name));object->setProperty("inputNamesAtEnd",listed);
        object->setProperty("otherInputsBeforeProbe",static_cast<int>(availableInputs));object->setProperty("otherOutputsBeforeProbe",static_cast<int>(availableOutputs));juce::Array<juce::var> errors;for(const auto& text:problems)errors.add(juce::String(text));object->setProperty("errors",errors);
        object->setProperty("midiTeardownPassed",!teardownError);
        action("quit");
        if(!destination.replaceWithText(juce::JSON::toString(report,true)))failed=true;for(const auto& p:problems)std::cerr<<p<<'\n';std::cout<<(failed?"FAIL":"PASS")<<" core_midi_virtual\n";juce::JUCEApplicationBase::getInstance()->setApplicationReturnValue(failed?1:0);juce::JUCEApplicationBase::quit();
    }
};
}
class ProbeApplication final:public juce::JUCEApplicationBase {
public:
    const juce::String getApplicationName() override{return "Producer Core MIDI Probe";}
    const juce::String getApplicationVersion() override{return "0.1.0";}
    void initialise(const juce::String& commandLine) override {
        const auto args=juce::StringArray::fromTokens(commandLine,true);
        if(args.size()==2&&args[0]=="--peer"){
            peer=std::make_unique<Peer>(juce::File(args[1].unquoted()));return;
        }
        std::optional<std::string> device;
        if(args.size()==3&&args[1]=="--audio-device"&&!args[2].unquoted().isEmpty())device=args[2].unquoted().toStdString();
        else if(args.size()!=1){setApplicationReturnValue(1);quit();return;}
        probe=std::make_unique<Probe>(juce::File(args[0].unquoted()),std::move(device));
    }
    void shutdown() override {probe.reset();peer.reset();}
    bool moreThanOneInstanceAllowed() override{return true;}
    void anotherInstanceStarted(const juce::String&) override{}
    void systemRequestedQuit() override{quit();}
    void suspended() override{}
    void resumed() override{}
    void unhandledException(const std::exception* e,const juce::String&,int) override{if(e)std::cerr<<e->what()<<'\n';setApplicationReturnValue(1);quit();}
private:std::unique_ptr<Probe> probe;std::unique_ptr<Peer> peer;
};
START_JUCE_APPLICATION(ProbeApplication)
