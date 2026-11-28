#include <producer/engine/midi_devices.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <bitset>
#include <mutex>
#ifdef PRODUCER_ENGINE_CORE_MIDI
#include "core_midi.h"
#endif

namespace producer::engine {
namespace {
template<class T,std::size_t Capacity> class Queue {
    std::array<T,Capacity> values{};std::atomic<std::size_t> read{0},write{0};
public:
    bool push(const T& value) noexcept {const auto at=write.load(std::memory_order_relaxed),next=(at+1)%Capacity;if(next==read.load(std::memory_order_acquire))return false;values[at]=value;write.store(next,std::memory_order_release);return true;}
    bool pop(T& value) noexcept {const auto at=read.load(std::memory_order_relaxed);if(at==write.load(std::memory_order_acquire))return false;value=values[at];read.store((at+1)%Capacity,std::memory_order_release);return true;}
};
double now(){return juce::Time::getMillisecondCounterHiRes()*0.001;}
std::vector<MidiDevice> devices(const juce::Array<juce::MidiDeviceInfo>& source){std::vector<MidiDevice> value;for(const auto& item:source)value.push_back({item.identifier.toStdString(),item.name.toStdString()});return value;}
}
class MidiDevices::Impl final : private juce::Thread {
public:
    struct Input {music::MidiMessage message;double time;std::uint64_t epoch;bool monitorOnly,monitor;};
    struct Output {music::MidiMessage message;double due;std::uint64_t epoch;bool reset=false;};
    struct Lost final:juce::ump::DisconnectionListener {
        Impl& owner;
        std::atomic<bool>& lost;
        bool output,monitorOnly;
        Lost(Impl& o,std::atomic<bool>& flag,bool out=false,bool monitor=false)
            :owner(o),lost(flag),output(out),monitorOnly(monitor){}
        void disconnected() override {
            lost.store(true);
            if(output)owner.outputReady.store(false);
            owner.panic(!monitorOnly);
        }
    };
    struct InputCallback final:juce::MidiInputCallback {
        Impl& owner;
        std::size_t source;
        InputCallback(Impl& o,std::size_t index):owner(o),source(index){}
        void handleIncomingMidiMessage(juce::MidiInput*,const juce::MidiMessage& m) override {owner.receive(m,source);}
    };
    struct InputDevice {
        std::unique_ptr<juce::MidiInput> juce;
#ifdef PRODUCER_ENGINE_CORE_MIDI
        std::unique_ptr<CoreMidiInput> core;
#endif
        void start(Lost& listener) {
            if (juce) {
                juce->addDisconnectionListener(listener);
                juce->start();
            }
#ifdef PRODUCER_ENGINE_CORE_MIDI
            if (core) core->start();
#endif
        }
        void stop(Lost& listener) {
            if (juce) {
                juce->removeDisconnectionListener(listener);
                juce->stop();
            }
        }
    };
    struct OutputDevice {
        std::unique_ptr<juce::MidiOutput> juce;
#ifdef PRODUCER_ENGINE_CORE_MIDI
        std::unique_ptr<CoreMidiOutput> core;
#endif
        void addListener(Lost& listener) { if (juce) juce->addDisconnectionListener(listener); }
        void removeListener(Lost& listener) { if (juce) juce->removeDisconnectionListener(listener); }
        bool send(std::uint8_t status, std::uint8_t d1, std::uint8_t d2) {
#ifdef PRODUCER_ENGINE_CORE_MIDI
            if (core) return core->send(status, d1, d2);
#endif
            const std::uint8_t bytes[]{status, d1, d2};
            const auto kind = status & 0xf0;
            return juce->sendMessageNow(juce::MidiMessage(bytes, kind == 0xc0 || kind == 0xd0 ? 2 : 3));
        }
    };
    static bool silence(OutputDevice* output) {
        if (!output) return false;
        bool sent = true;
        for (std::uint8_t channel = 0; channel < 16; ++channel) {
            const auto status = static_cast<std::uint8_t>(0xb0 | channel);
            sent = output->send(status, 64, 0) && sent;
            sent = output->send(status, 123, 0) && sent;
            sent = output->send(status, 120, 0) && sent;
        }
        return sent;
    }
    struct EchoInput {
        EchoInput(Impl& owner,std::size_t index):listener(owner,lost,false,true),callback(owner,index){}
        std::atomic<bool> lost{false};
        Lost listener;
        InputCallback callback;
        std::string id;
        std::unique_ptr<InputDevice> device;
    };
    using EchoPorts=std::array<std::vector<unsigned>,MidiEchoRoutes{}.size()+1>;
    Queue<Input,8192> inputQueue;Queue<Output,16384> outputQueue;Queue<MidiCapture,16384> captureQueue;
    std::array<LiveMidi,512> blockInput{};
    std::unique_ptr<InputDevice> inputDevice;
    std::array<std::unique_ptr<EchoInput>,MidiEchoRoutes{}.size()> echoInputs;
    EchoPorts echoPorts;
    MidiEchoRoutes wantedEcho;
    std::unique_ptr<OutputDevice> outputDevice;
    const MidiBackend backend;
    std::string wantedInput,wantedOutput,error;
    mutable std::mutex outputMutex,statusMutex;std::mutex inputProducerMutex;
    std::atomic<bool> echo{false},thru{false},livePanic{false},outputReady{false},outputChase{false},inputLost{false},outputLost{false};
    std::atomic<bool> enabled{true};
    Lost inputListener{*this,inputLost},outputListener{*this,outputLost,true};
    InputCallback inputCallback{*this,0};
    std::atomic<unsigned> inputPort{0},outputPort{0};
    std::atomic<int> latencyAdjustmentMs{0};
    std::atomic<std::uint64_t> epoch{1},panicRequest{0},requestedTake{0},ackTake{0};
    std::atomic<std::uint64_t> audioStopPanic{0};
    std::uint64_t outputSilencedForPanic=0; // Guarded by outputMutex.
    std::atomic<std::uint64_t> received{0},sent{0},ignored{0},inputDrops{0},outputDrops{0},captureDrops{0},unrouted{0},disconnects{0},reconnects{0};
    std::atomic<double> lateness{0};
    Input deferred{};bool haveDeferred=false;
    std::uint64_t activeTake=0;double blockStart=0,rate=48000;bool inputWasLost=false,outputWasLost=false;
    // Only the callback touches the queued note state of the selected port.
    std::array<std::bitset<128>,16> outputNotes{};
    std::array<std::uint8_t,16> outputPedal{};
    std::uint64_t trackedEpoch=0;
    unsigned trackedPort=0;
    explicit Impl(MidiBackend selected):juce::Thread("Producer MIDI output"),backend(selected){
        for(std::size_t i=0;i<echoInputs.size();++i)echoInputs[i]=std::make_unique<EchoInput>(*this,i+1);
        startThread();
    }
    ~Impl() override {
        closeInput(inputDevice,inputListener);
        for(auto& input:echoInputs)closeInput(input->device,input->listener);
        signalThreadShouldExit();notify();stopThread(3000);
        std::lock_guard lock(outputMutex);
        if(outputDevice){
            outputDevice->removeListener(outputListener);
            const auto stopped=audioStopPanic.load(std::memory_order_acquire);
            // If the worker missed the stop request, the destructor owns the final reset.
            if(outputReady.load()&&(!stopped||outputSilencedForPanic<stopped))silence(outputDevice.get());
            outputDevice.reset();
        }
    }
    void capture(MidiCapture value) noexcept {if(!captureQueue.push(value)){captureDrops.fetch_add(1,std::memory_order_relaxed);panic();}}
    void receive(const juce::MidiMessage& message,std::size_t source) {
        receive(message.getRawData(), message.getRawDataSize(), message.getTimeStamp(), source);
    }
    void receive(const std::uint8_t* bytes, int size, double stamp, std::size_t source) {
        if(size<2||size>3||bytes[0]<0x80||bytes[0]>=0xf0){ignored.fetch_add(1);return;}
        const auto status=static_cast<std::uint8_t>(bytes[0]&0xf0);
        const auto channel=bytes[0]&15u;
        const int length=status==0xc0||status==0xd0?2:3;
        music::MidiMessage value{channel,status,bytes[1],static_cast<std::uint8_t>(size>2?bytes[2]:0)};
        if(size!=length||!music::validMidi(value)){ignored.fetch_add(1);return;}
        const auto receipt=now();
        const auto time=std::isfinite(stamp)&&std::abs(stamp-receipt)<1?stamp:receipt;
        std::lock_guard lock(inputProducerMutex);
        if(!enabled.load(std::memory_order_relaxed))return;
        const auto generation=epoch.load(std::memory_order_acquire);
        const auto enqueue=[&](unsigned port,bool record,bool monitor){
            value.channel=port*16+channel;
            if(!inputQueue.push({value,time,generation,!record,monitor})){
                inputDrops.fetch_add(1);
                panic();
                return false;
            }
            return true;
        };
        const auto& routes=echoPorts[source];
        const auto recordPort=inputPort.load(std::memory_order_relaxed);
        if(source==0&&!enqueue(recordPort,true,std::find(routes.begin(),routes.end(),recordPort)!=routes.end()))return;
        for(const auto port:routes)
            if((source!=0||port!=recordPort)&&!enqueue(port,false,true))return;
        received.fetch_add(1,std::memory_order_relaxed);
    }
    std::vector<MidiDevice> available(bool output) const {
        if (backend == MidiBackend::juce)
            return devices(output ? juce::MidiOutput::getAvailableDevices() : juce::MidiInput::getAvailableDevices());
        std::vector<MidiDevice> result;
#ifdef PRODUCER_ENGINE_CORE_MIDI
        for (auto& endpoint : coreMidiEndpoints(output)) result.push_back(std::move(endpoint.device));
#endif
        return result;
    }
#ifdef PRODUCER_ENGINE_CORE_MIDI
    static MIDIEndpointRef coreEndpoint(const std::string& id, bool output) {
        for (const auto& endpoint : coreMidiEndpoints(output))
            if (endpoint.device.id == id) return endpoint.handle;
        return 0;
    }
#endif
    std::unique_ptr<InputDevice> openInput(const std::string& id, InputCallback& callback) {
        auto device = std::make_unique<InputDevice>();
        if (backend == MidiBackend::juce) {
            device->juce = juce::MidiInput::openDevice(juce::String(id), &callback);
            if (device->juce) return device;
        }
#ifdef PRODUCER_ENGINE_CORE_MIDI
        else {
            device->core = CoreMidiInput::open(coreEndpoint(id, false),
                [this, source = callback.source](const std::uint8_t* bytes, int length, double stamp) {
                    receive(bytes, length, stamp, source);
                });
            if (device->core) return device;
        }
#endif
        return {};
    }
    std::unique_ptr<OutputDevice> openOutput(const std::string& id) {
        auto device = std::make_unique<OutputDevice>();
        if (backend == MidiBackend::juce) {
            device->juce = juce::MidiOutput::openDevice(juce::String(id));
            if (device->juce) return device;
        }
#ifdef PRODUCER_ENGINE_CORE_MIDI
        else {
            device->core = CoreMidiOutput::open(coreEndpoint(id, true));
            if (device->core) return device;
        }
#endif
        return {};
    }
    void queue(music::MidiMessage message,int offset,bool reset=false,std::uint64_t generation=0) noexcept {
        const auto activeEpoch=epoch.load(std::memory_order_acquire);
        if(!enabled.load(std::memory_order_acquire)||!outputReady.load(std::memory_order_acquire))return;
        if(generation&&generation!=activeEpoch)return;
        const auto due=blockStart+offset/rate+latencyAdjustmentMs.load(std::memory_order_relaxed)*.001;
        if(!outputQueue.push({message,due,activeEpoch,reset})){outputDrops.fetch_add(1);panic();return;}
        const auto port=outputPort.load(std::memory_order_relaxed);
        if(reset||trackedEpoch!=activeEpoch||trackedPort!=port){
            outputNotes={};outputPedal={};trackedEpoch=activeEpoch;trackedPort=port;
        }
        if(reset||message.channel/16!=port)return;
        const auto ch=message.channel%16;
        if((message.status==0x90||message.status==0x80)&&message.data1<128)
            outputNotes[ch].set(message.data1,message.status==0x90&&message.data2!=0);
        else if(message.status==0xb0){
            if(message.data1==64)outputPedal[ch]=message.data2;
            if(message.data1==121)outputPedal[ch]=0;
            if(message.data1==120||message.data1>=123)outputNotes[ch].reset();
        }
    }
    void wake(){notify();}
    std::uint64_t panic(bool stopTake=true) noexcept {
        livePanic.store(true,std::memory_order_release);
        if(stopTake)requestedTake.store(0,std::memory_order_release);
        epoch.fetch_add(1,std::memory_order_acq_rel);
        return panicRequest.fetch_add(1,std::memory_order_release)+1;
    }
    static void closeInput(std::unique_ptr<InputDevice>& device,Lost& listener){
        if(!device)return;
        device->stop(listener);
        device.reset();
    }
    void installInput(std::unique_ptr<InputDevice> replacement,const std::string& id,unsigned port){
        closeInput(inputDevice,inputListener);
        panic();inputPort.store(port);
        if(outputReady.load())outputChase.store(true);
        wantedInput=id;
        inputDevice=std::move(replacement);inputLost.store(false);
        if(inputDevice){
            inputDevice->start(inputListener);
            if(inputWasLost){reconnects.fetch_add(1);inputWasLost=false;}
        }
    }
    void installEchoDevice(EchoInput& input,std::unique_ptr<InputDevice> replacement){
        closeInput(input.device,input.listener);
        input.lost.store(false);
        input.device=std::move(replacement);
        if(input.device)input.device->start(input.listener);
    }
    void updateEchoPorts(EchoPorts ports){
        std::lock_guard lock(inputProducerMutex);
        echoPorts=std::move(ports);
        panic(false);
        if(outputReady.load())outputChase.store(true);
    }
    void installOutput(std::unique_ptr<OutputDevice> replacement,const std::string& id,unsigned port){
        panic();std::lock_guard lock(outputMutex);
        if(outputDevice){outputDevice->removeListener(outputListener);if(outputReady.load())silence(outputDevice.get());}
        outputDevice=std::move(replacement);
        outputSilencedForPanic=0;
        if(outputDevice)outputDevice->addListener(outputListener);
        outputLost.store(false);outputReady.store(bool(outputDevice),std::memory_order_release);
        silence(outputDevice.get());outputPort.store(port);outputChase.store(bool(outputDevice));wantedOutput=id;
        if(outputDevice&&outputWasLost){reconnects.fetch_add(1);outputWasLost=false;}
        wake();
    }
    bool fail(std::string message){std::lock_guard lock(statusMutex);error=std::move(message);return false;}
    void clearError(){std::lock_guard lock(statusMutex);error.clear();}
    void run() override {
        Output packet;bool pending=false;std::uint64_t panics=0;
        while(!threadShouldExit()){
            const auto wanted=panicRequest.load(std::memory_order_acquire);
            if(wanted!=panics){
                std::lock_guard lock(outputMutex);
                outputSilencedForPanic=outputReady.load()&&silence(outputDevice.get())?wanted:0;
                panics=wanted;
            }
            if(!outputReady.load(std::memory_order_acquire)){wait(20);continue;}
            if(!pending)pending=outputQueue.pop(packet);if(!pending){wait(1);continue;}
            if(packet.epoch!=epoch.load(std::memory_order_acquire)){pending=false;continue;}
            const auto delay=packet.due-now();
            // Keep future native events in our cancellable queue until their output time.
            if(delay>(backend==MidiBackend::coreMidi?0.0:0.001)){wait(1);continue;}
            std::lock_guard lock(outputMutex);
            if(outputDevice&&enabled.load(std::memory_order_acquire)&&outputReady.load(std::memory_order_acquire)&&
                packet.epoch==epoch.load(std::memory_order_acquire)){
                if(packet.reset)silence(outputDevice.get());
                else if(packet.message.channel/16==outputPort.load(std::memory_order_relaxed)){
                    outputSilencedForPanic=0;
                    const auto m=packet.message;const auto status=static_cast<std::uint8_t>(m.status|(m.channel%16));
                    if(outputDevice->send(status,m.data1,m.data2)){sent.fetch_add(1);const auto late=std::max(0.0,now()-packet.due);if(late>lateness.load())lateness.store(late);}else {std::lock_guard statusLock(statusMutex);error="MIDI output rejected a message";}
                }else unrouted.fetch_add(1);
            }
            pending=false;
        }
    }
};
MidiDevices::MidiDevices(MidiBackend backend):impl_(std::make_unique<Impl>(backend)){}
MidiDevices::~MidiDevices()=default;
bool MidiDevices::backendAvailable(MidiBackend backend) noexcept {
#ifdef PRODUCER_ENGINE_CORE_MIDI
    (void)backend;
    return true;
#else
    return backend == MidiBackend::juce;
#endif
}
std::vector<MidiDevice> MidiDevices::inputs() const{return impl_->available(false);}
std::vector<MidiDevice> MidiDevices::outputs() const{return impl_->available(true);}
bool MidiDevices::selectInput(const std::string& id,unsigned port){
    if(port>255)return false;
    if(id!=impl_->wantedInput||port!=impl_->inputPort.load())
        return configure({id,impl_->wantedOutput,port,impl_->outputPort.load(),
            impl_->echo.load(),impl_->thru.load(),impl_->latencyAdjustmentMs.load(),impl_->wantedEcho});
    std::unique_ptr<Impl::InputDevice> replacement;
    if(!id.empty()){replacement=impl_->openInput(id,impl_->inputCallback);if(!replacement)return impl_->fail("Cannot open MIDI input");}
    impl_->installInput(std::move(replacement),id,port);impl_->clearError();return true;
}
bool MidiDevices::selectOutput(const std::string& id,unsigned port){
    if(port>255)return false;std::unique_ptr<Impl::OutputDevice> replacement;
    if(!id.empty()){replacement=impl_->openOutput(id);if(!replacement)return impl_->fail("Cannot open MIDI output");}
    impl_->installOutput(std::move(replacement),id,port);impl_->clearError();return true;
}
bool MidiDevices::configure(const MidiConfiguration& config,bool allowMissing){
    if(config.inputPort>255||config.outputPort>255||config.latencyAdjustmentMs < -1000||config.latencyAdjustmentMs > 1000||
        std::any_of(config.echoRoutes.begin(),config.echoRoutes.end(),[](const auto& route){return route.port.value_or(0)>255;}))
        return impl_->fail("Invalid MIDI port or latency adjustment");
    const auto state=status();
    const bool inputChanged=config.inputId!=state.inputId||config.inputPort!=state.inputPort;
    const bool outputChanged=config.outputId!=state.outputId||config.outputPort!=state.outputPort;
    const bool echoChanged=config.echoRoutes!=impl_->wantedEcho||inputChanged;
    std::unique_ptr<Impl::InputDevice> input;
    std::array<std::string,MidiEchoRoutes{}.size()> echoIds;
    std::array<std::unique_ptr<Impl::InputDevice>,MidiEchoRoutes{}.size()> echoReplacements;
    Impl::EchoPorts echoPorts;
    std::unique_ptr<Impl::OutputDevice> output;
    if(inputChanged&&!config.inputId.empty()){
        input=impl_->openInput(config.inputId,impl_->inputCallback);
        if(!input&&!allowMissing)return impl_->fail("Cannot open MIDI input");
    }
    if(echoChanged){
        for(std::size_t row=0;row<config.echoRoutes.size();++row){
            const auto& route=config.echoRoutes[row];
            const auto id=route.inputId.value_or(row==0?config.inputId:std::string{});
            if(id.empty())continue;
            std::size_t source=0;
            if(id!=config.inputId){
                auto slot=std::find(echoIds.begin(),echoIds.end(),id);
                if(slot==echoIds.end()){
                    slot=std::find(echoIds.begin(),echoIds.end(),std::string{});
                    *slot=id;
                }
                source=static_cast<std::size_t>(slot-echoIds.begin())+1;
            }
            auto& ports=echoPorts[source];
            const auto port=route.port.value_or(row==0?config.inputPort:0);
            if(std::find(ports.begin(),ports.end(),port)==ports.end())ports.push_back(port);
        }
        for(std::size_t i=0;i<echoIds.size();++i){
            auto& slot=*impl_->echoInputs[i];
            if(echoIds[i].empty()||echoIds[i]==slot.id)continue;
            echoReplacements[i]=impl_->openInput(echoIds[i],slot.callback);
            if(!echoReplacements[i]&&!allowMissing)return impl_->fail("Cannot open Echo MIDI input");
        }
    }
    if(outputChanged&&!config.outputId.empty()){
        output=impl_->openOutput(config.outputId);
        if(!output&&!allowMissing)return impl_->fail("Cannot open MIDI output");
    }
    if(inputChanged)Impl::closeInput(impl_->inputDevice,impl_->inputListener);
    if(echoChanged){
        for(std::size_t i=0;i<echoIds.size();++i){
            auto& slot=*impl_->echoInputs[i];
            if(echoIds[i]==slot.id)continue;
            Impl::closeInput(slot.device,slot.listener);
        }
        impl_->wantedEcho=config.echoRoutes;
        impl_->updateEchoPorts(std::move(echoPorts));
        for(std::size_t i=0;i<echoIds.size();++i){
            auto& slot=*impl_->echoInputs[i];
            if(echoIds[i]==slot.id)continue;
            slot.id=std::move(echoIds[i]);
            impl_->installEchoDevice(slot,std::move(echoReplacements[i]));
        }
    }
    if(inputChanged)impl_->installInput(std::move(input),config.inputId,config.inputPort);
    if(outputChanged)impl_->installOutput(std::move(output),config.outputId,config.outputPort);
    setOutputLatencyAdjustment(config.latencyAdjustmentMs);
    if(config.echo!=state.echo)setEcho(config.echo);
    if(config.thru!=state.thru)setThru(config.thru);
    impl_->clearError();return true;
}
void MidiDevices::poll(){
    const auto present=[](const auto& list,const auto& id){return std::any_of(list.begin(),list.end(),[&](const auto& d){return d.id==id;});};
    const bool watchInputs=!impl_->wantedInput.empty()||std::any_of(impl_->echoInputs.begin(),impl_->echoInputs.end(),
        [](const auto& input){return !input->id.empty();});
    const auto availableInputs=watchInputs?inputs():std::vector<MidiDevice>{};
    if(!impl_->wantedInput.empty()){
        const bool found=present(availableInputs,impl_->wantedInput);
        bool replaced = false;
#ifdef PRODUCER_ENGINE_CORE_MIDI
        if (found && impl_->inputDevice && impl_->inputDevice->core)
            replaced = impl_->inputDevice->core->endpoint() != Impl::coreEndpoint(impl_->wantedInput, false);
#endif
        if((!found||replaced||impl_->inputLost.exchange(false))&&impl_->inputDevice){Impl::closeInput(impl_->inputDevice,impl_->inputListener);impl_->inputWasLost=true;impl_->disconnects.fetch_add(1);impl_->panic();}
        else if(found&&!impl_->inputDevice){const auto id=impl_->wantedInput;if(selectInput(id,impl_->inputPort.load())&&impl_->inputWasLost){impl_->reconnects.fetch_add(1);impl_->inputWasLost=false;}}
    }
    for(const auto& input:impl_->echoInputs){
        if(input->id.empty())continue;
        const bool found=present(availableInputs,input->id);
        bool replaced = false;
#ifdef PRODUCER_ENGINE_CORE_MIDI
        if (found && input->device && input->device->core)
            replaced = input->device->core->endpoint() != Impl::coreEndpoint(input->id, false);
#endif
        if((!found||replaced||input->lost.exchange(false))&&input->device){
            impl_->installEchoDevice(*input,{});
            impl_->panic(false);
            if(impl_->outputReady.load())impl_->outputChase.store(true);
        }else if(found&&!input->device){
            if(auto device=impl_->openInput(input->id,input->callback))
                impl_->installEchoDevice(*input,std::move(device));
        }
    }
    if(!impl_->wantedOutput.empty()){
        const bool found=present(outputs(),impl_->wantedOutput);
        bool connected = false, replaced = false;
#ifdef PRODUCER_ENGINE_CORE_MIDI
        MIDIEndpointRef current = 0;
#endif
        {
            std::lock_guard lock(impl_->outputMutex);
            connected = bool(impl_->outputDevice);
#ifdef PRODUCER_ENGINE_CORE_MIDI
            if (connected && impl_->outputDevice->core) current = impl_->outputDevice->core->endpoint();
#endif
        }
#ifdef PRODUCER_ENGINE_CORE_MIDI
        replaced = found && current && current != Impl::coreEndpoint(impl_->wantedOutput, true);
#endif
        if((!found||replaced||impl_->outputLost.exchange(false))&&connected){impl_->panic();std::lock_guard lock(impl_->outputMutex);impl_->outputDevice->removeListener(impl_->outputListener);impl_->outputDevice.reset();impl_->outputReady.store(false,std::memory_order_release);impl_->outputWasLost=true;impl_->disconnects.fetch_add(1);}
        else if(found&&!connected){const auto id=impl_->wantedOutput;if(selectOutput(id,impl_->outputPort.load())&&impl_->outputWasLost){impl_->reconnects.fetch_add(1);impl_->outputWasLost=false;}}
    }
}
void MidiDevices::setEnabled(bool value){
    {
        std::lock_guard lock(impl_->inputProducerMutex);
        if(value==impl_->enabled.load(std::memory_order_relaxed))return;
        impl_->enabled.store(false,std::memory_order_release);
        impl_->panic();
        impl_->enabled.store(value,std::memory_order_release);
    }
    if(value&&impl_->outputReady.load())impl_->outputChase.store(true);
    impl_->wake();
}
void MidiDevices::setEcho(bool value){impl_->echo.store(value);if(!value)impl_->livePanic.store(true);}
void MidiDevices::setThru(bool value){impl_->thru.store(value);if(!value)impl_->panicRequest.fetch_add(1);}
void MidiDevices::setOutputLatencyAdjustment(int milliseconds){
    const auto offset=std::clamp(milliseconds,-1000,1000);
    if(impl_->latencyAdjustmentMs.exchange(offset)!=offset&&impl_->outputReady.load()){
        impl_->panic(false);
        impl_->outputChase.store(true);
        impl_->wake();
    }
}
void MidiDevices::panic() noexcept{impl_->panic();}
void MidiDevices::beginTake(std::uint64_t session) noexcept{impl_->requestedTake.store(session,std::memory_order_release);}
void MidiDevices::endTake() noexcept{impl_->requestedTake.store(0,std::memory_order_release);}
bool MidiDevices::takeLivePanic() noexcept{return impl_->livePanic.exchange(false,std::memory_order_acq_rel);}
bool MidiDevices::takeOutputChase() noexcept{return impl_->outputChase.exchange(false,std::memory_order_acq_rel);}
std::span<const LiveMidi> MidiDevices::beginAudioBlock(double time,double rate,int frames,music::Tick position,std::uint64_t pass) noexcept{
    impl_->blockStart=time;impl_->rate=rate;const auto take=impl_->requestedTake.load(std::memory_order_acquire);
    if(impl_->activeTake&&impl_->activeTake!=take)impl_->capture({MidiCapture::Kind::stop,impl_->activeTake,pass,position,0,{}});
    impl_->activeTake=take;impl_->ackTake.store(take,std::memory_order_release);std::size_t count=0;Impl::Input message;
    while(count<impl_->blockInput.size()){
        if(impl_->haveDeferred){message=impl_->deferred;impl_->haveDeferred=false;}else if(!impl_->inputQueue.pop(message))break;
        if(message.epoch!=impl_->epoch.load(std::memory_order_acquire))continue;
        if(message.time>=time+frames/rate){impl_->deferred=message;impl_->haveDeferred=true;break;}
        const auto calculated=static_cast<int>(std::lround(std::clamp((message.time-time)*rate,0.0,double(std::max(0,frames-1)))));
        const auto offset=count?std::max(calculated,impl_->blockInput[count-1].offset):calculated;
        const bool monitor=message.monitor;
        impl_->blockInput[count++]={message.message,offset,monitor&&impl_->echo.load(std::memory_order_relaxed),
            message.epoch,monitor&&impl_->thru.load(std::memory_order_relaxed),false,message.monitorOnly};
    }
    return {impl_->blockInput.data(),count};
}
void MidiDevices::audioStopped() noexcept{
    impl_->requestedTake.store(0);
    impl_->ackTake.store(0);
    impl_->audioStopPanic.store(impl_->panic(),std::memory_order_release);
}
void MidiDevices::send(music::MidiMessage value,int offset) noexcept{impl_->queue(value,offset);}
void MidiDevices::reset(int offset) noexcept{impl_->queue({},offset,true);}
void MidiDevices::muteChannel(std::uint32_t pchannel,int offset) noexcept {
    if(!impl_->outputReady.load(std::memory_order_acquire)||pchannel/16!=impl_->outputPort.load(std::memory_order_relaxed))return;
    const auto ch=pchannel%16;
    const bool current=impl_->trackedEpoch==impl_->epoch.load(std::memory_order_acquire)&&impl_->trackedPort==pchannel/16;
    const auto pedal=current?impl_->outputPedal[ch]:std::uint8_t(0);
    if(pedal>=64)send({pchannel,0xb0,64,0},offset);
    if(current)for(std::uint8_t key=0;key<128;++key)
        if(impl_->outputNotes[ch].test(key))send({pchannel,0x80,key,0},offset);
    send({pchannel,0xb0,120,0},offset);
    if(pedal>=64)send({pchannel,0xb0,64,pedal},offset);
}
bool MidiDevices::acceptsInput(std::uint64_t generation) const noexcept{
    return impl_->enabled.load(std::memory_order_acquire)&&generation==impl_->epoch.load(std::memory_order_acquire);
}
void MidiDevices::input(const LiveMidi& input,music::Tick tick,std::uint64_t pass,bool recordable,int offset) noexcept{
    if(!acceptsInput(input.generation))return;const auto value=input.message;
    const bool noteOn=value.status==0x90&&value.data2!=0;
    if(input.thru&&impl_->thru.load(std::memory_order_relaxed)&&(!input.outputMuted||!noteOn))
        impl_->queue(value,offset,false,input.generation);
    if(recordable&&!input.monitorOnly&&impl_->activeTake)
        impl_->capture({MidiCapture::Kind::message,impl_->activeTake,pass,tick,0,value});
}
void MidiDevices::boundary(MidiBoundary kind,music::Tick end,music::Tick restart,std::uint64_t pass,int) noexcept{
    if(impl_->activeTake)impl_->capture({kind==MidiBoundary::loop?MidiCapture::Kind::loop:MidiCapture::Kind::stop,impl_->activeTake,pass,end,restart,{}});
    if(kind==MidiBoundary::stop){impl_->activeTake=0;impl_->requestedTake.store(0,std::memory_order_release);}
}
std::vector<MidiCapture> MidiDevices::drainCapture(){std::vector<MidiCapture> value;MidiCapture item;while(impl_->captureQueue.pop(item))value.push_back(item);return value;}
MidiStatus MidiDevices::status() const{
    MidiStatus s;s.inputId=impl_->wantedInput;s.outputId=impl_->wantedOutput;s.inputConnected=bool(impl_->inputDevice)&&!impl_->inputLost.load();{std::lock_guard lock(impl_->outputMutex);s.outputConnected=bool(impl_->outputDevice)&&impl_->outputReady.load();}{std::lock_guard lock(impl_->statusMutex);s.error=impl_->error;}
    s.enabled=impl_->enabled.load();
    s.latencyAdjustmentMs=impl_->latencyAdjustmentMs.load();
    const auto primaryEcho=impl_->wantedEcho.front().inputId.value_or(impl_->wantedInput);
    s.echoInputConnected=!primaryEcho.empty()&&(primaryEcho==impl_->wantedInput?s.inputConnected:
        std::any_of(impl_->echoInputs.begin(),impl_->echoInputs.end(),[&](const auto& input){
            return input->id==primaryEcho&&input->device&&!input->lost.load();
        }));
    s.echo=impl_->echo.load();s.thru=impl_->thru.load();s.inputPort=impl_->inputPort.load();s.outputPort=impl_->outputPort.load();s.received=impl_->received.load();s.sent=impl_->sent.load();s.ignored=impl_->ignored.load();s.inputDrops=impl_->inputDrops.load();s.outputDrops=impl_->outputDrops.load();s.captureDrops=impl_->captureDrops.load();s.unrouted=impl_->unrouted.load();s.disconnects=impl_->disconnects.load();s.reconnects=impl_->reconnects.load();s.activeTake=impl_->ackTake.load(std::memory_order_acquire);s.requestedTake=impl_->requestedTake.load(std::memory_order_acquire);s.maximumOutputLateness=impl_->lateness.load();return s;
}
}
