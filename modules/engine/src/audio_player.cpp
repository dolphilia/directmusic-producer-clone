#include <producer/engine/audio_player.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include <algorithm>
#include <mutex>

namespace producer::engine {
class AudioPlayer::Impl : public juce::AudioIODeviceCallback {
public:
    MidiDevices midiDevices;
    juce::AudioDeviceManager devices;
    const OutputBackend backend;
    juce::CriticalSection externalCallbackLock;
    std::atomic<std::uint64_t> externalCallbackDrops{0};
    Renderer renderer,preview,motifPreview;
    OutputStatus outputStatus;
    std::array<float,512> previewLeft{},previewRight{};
    std::vector<double> sharedTempo;
    std::vector<PerformanceParameters> sharedParameters;
    SecondaryBank secondaries;
    std::array<std::atomic<bool>,SecondaryBank::capacity> controlSlots{};
    SegmentPlayback music;
    std::optional<std::pair<SegmentPlayback,std::shared_ptr<const std::atomic_bool>>> loopMusic;
    struct Target {std::uint64_t token;SegmentPlayback music;std::shared_ptr<const PrimaryQueueStatus> cue;};
    std::vector<Target> queuedMusic;
    std::atomic<int> outputLatency{0};
    std::mutex musicMutex;
    std::atomic<std::uint64_t> callbacks{0}, frames{0}, nonzero{0};
    std::atomic<float> peak{0}, lastPeak{0};
    std::atomic<double> rate{48000};
    std::atomic<double> maximumCallback{0};
    std::atomic<unsigned> blockFrames{0},maximumVoices{0};
    std::atomic<bool> profileCallbacks{false};
    std::array<std::atomic<std::uint64_t>, callbackTimingBucketCount> callbackTiming{};
    std::uint64_t deviceFrameBase=0,synthCpuFrameBase=0;
    std::atomic<unsigned> synthVersion{0};
    std::atomic<double> synthCallbackPercent{0},synthPeakCallbackPercent{0},synthPeakCallbackAt{0};
    std::atomic<unsigned> synthVoices{0},synthPeakVoices{0};
    std::atomic<double> synthPeakVoicesAt{0};
    std::atomic<bool> resetSynth{false};
    std::atomic<std::uint64_t> deadlineMisses{0},outputGeneration{0};
    mutable std::mutex statusMutex;
    std::string error, device;
    bool attached = false;
    std::atomic<bool> outputReady{false};
    AudioOutputCapture* capture = nullptr; // Guarded by the JUCE device callback lock.
    PerformanceMidiSink* midiPerformance = nullptr;
    std::mutex instrumentRackMutex;
    std::shared_ptr<InstrumentRack> instruments;
    std::shared_ptr<InstrumentRack> auditionInstrument;
    std::uint64_t auditionOutputGeneration=0;
    // Guarded by the audio callback lock, like the preview rack.
    std::uint64_t heldAudition=0,heldAuditionSerial=0;
    static constexpr unsigned auditionSource=SecondaryBank::capacity+1;
    std::atomic<bool> isolatedAuditionStopped{false};
    std::atomic<bool> routePreviewInstruments{true},instrumentPanic{false},instrumentStop{false};

    Impl(OutputBackend outputBackend, MidiBackend midiBackend) : midiDevices(midiBackend), backend(outputBackend) {
        queuedMusic.reserve(Renderer::primaryQueueCapacity+2);
        renderer.setMidiSink(&midiDevices);
        if (backend == OutputBackend::external) return;
        const auto result = devices.initialiseWithDefaultDevices(0,2);
        if (result.isNotEmpty()) error = result.toStdString();
        else { devices.addAudioCallback(this); attached = true; }
    }
    ~Impl() override { if (attached) devices.removeAudioCallback(this); devices.closeAudioDevice(); }
    const juce::CriticalSection& callbackLock() noexcept {
        return backend == OutputBackend::external ? externalCallbackLock : devices.getAudioCallbackLock();
    }
    void resetPreviewBeforeRackChange() noexcept {
        // The renderer's reset will be delivered to the new rack on the next callback.
        heldAudition=0;
        if(!auditionInstrument&&routePreviewInstruments.load(std::memory_order_relaxed)&&instruments)
            instruments->reset({auditionSource,0},frames.load(std::memory_order_relaxed));
    }
    void adoptMusic(){
        if(loopMusic&&loopMusic->second->load(std::memory_order_acquire)){
            music=std::move(loopMusic->first);
            loopMusic.reset();
        }
        const auto transition=renderer.launchStatus();
        auto next=queuedMusic.begin();
        for(;next!=queuedMusic.end();++next){
            const auto status=next->cue?next->cue->status():transition;
            if(status.token!=next->token)break;
            if(status.phase==LaunchPhase::started){music=std::move(next->music);loopMusic.reset();}
            else if(status.phase!=LaunchPhase::cancelled)break;
        }
        queuedMusic.erase(queuedMusic.begin(),next);
    }
    std::uint64_t prepareDeadline(double sampleRate,std::int64_t pickupFrames=0) const noexcept {
        // DirectMusic's default prepare time is one second. Keep the full
        // lead-in available when the destination starts earlier than that.
        const auto lead=std::max<std::int64_t>(std::llround(sampleRate),pickupFrames);
        return frames.load(std::memory_order_relaxed)+static_cast<std::uint64_t>(lead);
    }
    std::shared_ptr<const PrimaryQueueStatus> schedulePrimary(SegmentPlayback target,std::optional<music::Tick> at,
            LaunchBoundary boundary,std::uint64_t token,std::optional<SegmentPlayback> bridge,
            std::optional<LaunchAlignment> alignment,std::optional<LaunchInvalidation> invalidation,bool append,
            bool transitionPickups=false,bool afterPrepareTime=false,bool retainMarkerAfterSourceStop=false,
            bool preferSourceMarker=false){
        std::lock_guard lock(musicMutex);
        adoptMusic();
        if(!append&&std::any_of(queuedMusic.begin(),queuedMusic.end(),[](const auto& entry){return !entry.cue;}))
            throw std::runtime_error("A Transition is already queued");
        const auto sampleRate=rate.load();
        target.settings.countInBars=0;
        auto plan=target.compile(sampleRate);
        const auto start=at?plan.tempo.sample(*at,sampleRate):plan.authoredStartFrame;
        std::optional<RenderPlan> through;
        if(bridge){
            bridge->settings.repeats=0;bridge->settings.countInBars=0;bridge->settings.metronome=false;
            through=bridge->compile(sampleRate);
        }
        std::shared_ptr<const PrimaryQueueStatus> cue;
        if(append)cue=renderer.queuePrimary(std::move(plan),start,token,std::move(through),invalidation);
        else {
            const auto lead=transitionPickups&&start==0?-plan.pickupStart:0;
            const auto earliest=afterPrepareTime?prepareDeadline(sampleRate,lead):0;
            renderer.queueLaunch(std::move(plan),start,boundary,token,false,std::move(through),alignment,invalidation,
                earliest,transitionPickups,{},retainMarkerAfterSourceStop,preferSourceMarker);
        }
        queuedMusic.push_back({token,std::move(target),cue});
        return cue;
    }
    std::shared_ptr<const std::atomic_bool> setMusic(SegmentPlayback material,bool preserve,std::optional<SegmentPlayback> loop) {
        std::lock_guard musicLock(musicMutex);
        const auto sampleRate=rate.load();
        auto plan=material.compile(sampleRate);
        std::optional<RenderPlan> loopPlan;
        if(loop){
            loop->audioPath=material.audioPath;
            loopPlan=loop->compile(sampleRate);
        }
        auto used=renderer.publishPlan(std::move(plan),preserve,std::move(loopPlan));
        music=std::move(material);
        if(loop)loopMusic.emplace(std::move(*loop),used);
        else loopMusic.reset();
        std::erase_if(queuedMusic,[preserve](const auto& target){return !preserve||!target.cue;});
        return used;
    }
    void endCapture() noexcept {
        outputReady.store(false, std::memory_order_relaxed);
        if(capture){capture->outputStopped();capture=nullptr;}
        if(midiPerformance){midiPerformance->outputStopped();midiPerformance=nullptr;}
        if(instruments)instruments->outputStopped();
    }
    // Core Audio serializes device changes with rendering. The UI can retry a read.
    void publishSynth(double percent,unsigned voices,double callbackAt,double voicesAt,bool reset) noexcept {
        const auto version=synthVersion.load(std::memory_order_relaxed);
        synthVersion.store(version+1);
        synthCallbackPercent.store(percent);
        synthVoices.store(voices);
        if(reset||percent>synthPeakCallbackPercent.load(std::memory_order_relaxed)){
            synthPeakCallbackPercent.store(percent);
            synthPeakCallbackAt.store(callbackAt);
        }
        if(reset||voices>synthPeakVoices.load(std::memory_order_relaxed)){
            synthPeakVoices.store(voices);
            synthPeakVoicesAt.store(voicesAt);
        }
        synthVersion.store(version+2);
    }
    SynthStatus synthStatus() const noexcept {
        for(;;){
            const auto version=synthVersion.load();
            if(version&1u)continue;
            SynthStatus status{synthCallbackPercent.load(),synthPeakCallbackPercent.load(),synthPeakCallbackAt.load(),
                synthVoices.load(),synthPeakVoices.load(),synthPeakVoicesAt.load()};
            if(synthVersion.load()!=version)continue;
            status.loadedPcmBytes=renderer.loadedPcmBytes()+preview.loadedPcmBytes()
                +motifPreview.loadedPcmBytes()+secondaries.loadedPcmBytes();
            status.outputLatencySamples=outputLatency.load(std::memory_order_relaxed);
            return status;
        }
    }
    void audioDeviceAboutToStart(juce::AudioIODevice* io) override {
        prepareOutput(io->getCurrentSampleRate(), io->getCurrentBufferSizeSamples(),
                      io->getOutputLatencyInSamples(),
                      io->getName().toStdString(), !io->getActiveOutputChannels().isZero());
    }
    void prepareOutput(double sampleRate, int framesPerBlock, int latencySamples,
                       const std::string& name, bool hasOutput) {
        endCapture();
        outputGeneration.fetch_add(1);
        deviceFrameBase=frames.load(std::memory_order_relaxed);
        synthCpuFrameBase=deviceFrameBase;
        publishSynth(0,0,0,0,true);
        try {
            std::lock_guard musicLock(musicMutex);
            rate.store(sampleRate);
            outputLatency.store(latencySamples);
            blockFrames.store(static_cast<unsigned>(framesPerBlock));
            sharedTempo.resize(static_cast<std::size_t>(std::max(8192,framesPerBlock)));
            sharedParameters.resize(sharedTempo.size());
            if(instruments)instruments->prepare(sampleRate,framesPerBlock);
            adoptMusic();queuedMusic.clear();
            renderer.setPlan(music.compile(sampleRate));secondaries.reset(sampleRate);
            for(auto& slot:controlSlots)slot.store(false,std::memory_order_relaxed);
            preview.setPlan(RenderPlan::compile({},music::TempoMap{},0,sampleRate));
            motifPreview.setPlan(RenderPlan::compile({},music::TempoMap{},0,sampleRate));
            std::lock_guard lock(statusMutex); device = name; error.clear();
            outputReady.store(hasOutput, std::memory_order_relaxed);
        } catch (const std::exception& failure) { std::lock_guard lock(statusMutex); error = failure.what(); }
    }
    void audioDeviceStopped() override {
        endCapture();
        outputGeneration.fetch_add(1);
        renderer.stop(true);preview.stop(true);motifPreview.stop(true);secondaries.stopAll(true);midiDevices.audioStopped();
        publishSynth(0,0,0,0,false);
        outputLatency.store(0,std::memory_order_relaxed);
    }
    void audioDeviceIOCallbackWithContext(const float* const*, int, float* const* output, int channels,
            int count, const juce::AudioIODeviceCallbackContext&) override {
        renderBlock(output, channels, count,
                    juce::Time::getMillisecondCounterHiRes() * .001 + outputLatency.load() / rate.load());
    }
    void renderBlock(float* const* output, int channels, int count, double outputHostSeconds) {
        const auto began=juce::Time::getHighResolutionTicks();
        const auto input=midiDevices.beginAudioBlock(outputHostSeconds,rate.load(),count,renderer.tick(),renderer.completedLoops());
        if(midiDevices.takeLivePanic())renderer.panicLive();
        if(midiDevices.takeOutputChase())renderer.chaseMidi();
        auto* left=channels>0?output[0]:nullptr;auto* right=channels>1?output[1]:nullptr;
        LaunchBoundaries boundaries;
        auto tempo=std::span(sharedTempo).first(std::min(sharedTempo.size(),static_cast<std::size_t>(count)));
        auto parameters=std::span(sharedParameters).first(tempo.size());
        const auto frameBase=frames.load(std::memory_order_relaxed);
        auto* fileOutput=capture?capture->fileOutputBlock(count):nullptr;
        const auto mutedChannels=outputStatus.beginBlock();
        if(instrumentPanic.exchange(false)&&instruments)instruments->outputStopped();
        if(instrumentStop.exchange(false)&&instruments)instruments->silenceIdle();
        PerformanceMidiRouter midiRouter(midiPerformance,instruments.get());
        renderer.render(left,right,count,input,&boundaries,nullptr,
            {tempo,{},nullptr,parameters,{},frameBase,midiRouter.sink(),0,fileOutput,0,&outputStatus,mutedChannels,instruments.get()});
        secondaries.mix(left,right,count,boundaries,tempo,parameters,frameBase,midiRouter.sink(),fileOutput,&outputStatus,mutedChannels,instruments.get());
        midiRouter.endBlock(frameBase+static_cast<std::uint64_t>(count));
        RenderTiming previewTiming{};
        const auto mixPreview=[&](Renderer& source,unsigned slot,InstrumentRack* rack,OutputStatus* status){
            PerformanceMidiRouter previewRouter(nullptr,rack);
            previewTiming.performanceMidi=previewRouter.sink();
            previewTiming.performanceSource=slot;
            previewTiming.instruments=rack;
            previewTiming.outputStatus=status;
            for(int at=0;at<count;at+=512){
                const int frames=std::min(512,count-at);
                previewTiming.outputFrameBase=frameBase+static_cast<std::uint64_t>(at);
                source.render(previewLeft.data(),previewRight.data(),frames,{},nullptr,nullptr,previewTiming);
                for(int i=0;i<frames;++i){
                    if(left)left[at+i]=std::clamp(left[at+i]+previewLeft[static_cast<std::size_t>(i)],-1.0f,1.0f);
                    if(right)right[at+i]=std::clamp(right[at+i]+previewRight[static_cast<std::size_t>(i)],-1.0f,1.0f);
                }
            }
        };
        auto* isolated=auditionOutputGeneration==outputGeneration.load(std::memory_order_relaxed)?auditionInstrument.get():nullptr;
        auto* previewRack=auditionInstrument?isolated:
            routePreviewInstruments.load(std::memory_order_relaxed)?instruments.get():nullptr;
        mixPreview(preview,auditionSource,previewRack,isolated?nullptr:&outputStatus);
        mixPreview(motifPreview,SecondaryBank::capacity+2,instruments.get(),&outputStatus);
        if(instruments)instruments->mix(left,right,count,frameBase,&outputStatus);
        for (int ch = 2; ch < channels; ++ch) if (output[ch]) std::fill_n(output[ch],count,0.0f);
        if(capture)capture->push(left,right,count,frameBase);
        if(isolated)isolated->mix(left,right,count,frameBase,nullptr);
        float maximum = 0; std::uint64_t sounding = 0;
        for (int i = 0; i < count; ++i) {
            float framePeak=0;
            for(int channel=0;channel<channels;++channel)if(output[channel])framePeak=std::max(framePeak,std::abs(output[channel][i]));
            maximum=std::max(maximum,framePeak);if(framePeak>0.000001f)++sounding;
        }
        callbacks.fetch_add(1,std::memory_order_relaxed); frames.fetch_add(static_cast<std::uint64_t>(count),std::memory_order_relaxed);
        nonzero.fetch_add(sounding,std::memory_order_relaxed); lastPeak.store(maximum,std::memory_order_relaxed);
        if (maximum > peak.load(std::memory_order_relaxed)) peak.store(maximum,std::memory_order_relaxed);
        const auto primaryVoices=renderer.activeVoices();
        const auto voices=primaryVoices+preview.activeVoices()+motifPreview.activeVoices()+secondaries.voices();if(voices>maximumVoices.load(std::memory_order_relaxed))maximumVoices.store(voices,std::memory_order_relaxed);
        const auto elapsed=juce::Time::highResolutionTicksToSeconds(juce::Time::getHighResolutionTicks()-began);
        if(elapsed>maximumCallback.load(std::memory_order_relaxed))maximumCallback.store(elapsed,std::memory_order_relaxed);
        if (profileCallbacks.load(std::memory_order_relaxed)) {
            const auto bucket = elapsed / callbackTimingBucketSeconds;
            const auto index = static_cast<std::size_t>(std::min(bucket, double(callbackTiming.size() - 1)));
            callbackTiming[index].fetch_add(1, std::memory_order_relaxed);
        }
        const auto sampleRate=rate.load(std::memory_order_relaxed);
        const auto period=count/sampleRate;
        if(elapsed>period)deadlineMisses.fetch_add(1,std::memory_order_relaxed);
        const auto reset=resetSynth.exchange(false,std::memory_order_relaxed);
        if(reset)synthCpuFrameBase=frameBase;
        const auto deviceTime=(frameBase-deviceFrameBase)/sampleRate;
        double voicesAt=0;
        if(voices&&(reset||voices>synthPeakVoices.load(std::memory_order_relaxed))){
            const auto position=renderer.transportPosition();
            // Use the Primary's elapsed time during playback and for its tails.
            // Standalone Secondary and audition voices use the device clock.
            voicesAt=position.active()||(primaryVoices&&position.phase!=TransportPhase::idle)
                ?position.elapsed:deviceTime;
        }
        publishSynth(count>0?100.0*elapsed/period:0,voices,(frameBase-synthCpuFrameBase)/sampleRate,voicesAt,reset);
    }
};
AudioPlayer::AudioPlayer() : AudioPlayer(OutputBackend::juce) {}
AudioPlayer::AudioPlayer(OutputBackend backend) : AudioPlayer(backend, MidiBackend::juce) {}
AudioPlayer::AudioPlayer(OutputBackend backend, MidiBackend midiBackend)
    : impl_(std::make_unique<Impl>(backend, midiBackend)) {}
AudioPlayer::~AudioPlayer() = default;
void AudioPlayer::setMusic(std::vector<music::Note> n, std::vector<music::Tempo> t, music::Tick length, std::vector<Sample> s,std::vector<music::Curve> c,PlaybackSettings options,bool preserve,std::vector<music::TimedMidi> events,std::vector<WaveClip> clips,std::vector<music::ChannelChange> changes,std::vector<SamplerRoute> routes) {
    SegmentPlayback material;
    material.notes=std::move(n);material.tempos=std::move(t);material.length=length;
    material.samples=std::move(s);material.curves=std::move(c);material.settings=std::move(options);
    material.midi=std::move(events);material.waves=std::move(clips);material.channels=std::move(changes);material.routes=std::move(routes);
    setMusic(std::move(material),preserve);
}
std::shared_ptr<const std::atomic_bool> AudioPlayer::setMusic(SegmentPlayback material,bool preserve,
        std::optional<SegmentPlayback> loop){
    return impl_->setMusic(std::move(material),preserve,std::move(loop));
}
void AudioPlayer::queueTransition(SegmentPlayback target,std::optional<music::Tick> at,LaunchBoundary boundary,std::uint64_t token,
                                  std::optional<SegmentPlayback> bridge,std::optional<LaunchAlignment> alignment,
                                  std::optional<LaunchInvalidation> invalidation,bool transitionPickups,bool afterPrepareTime,
                                  bool retainMarkerAfterSourceStop,bool preferSourceMarker){
    impl_->schedulePrimary(std::move(target),at,boundary,token,std::move(bridge),alignment,invalidation,false,transitionPickups,
        afterPrepareTime,retainMarkerAfterSourceStop,preferSourceMarker);
}
std::shared_ptr<const PrimaryQueueStatus> AudioPlayer::queuePrimary(SegmentPlayback target,std::uint64_t token,
        std::optional<SegmentPlayback> bridge,std::optional<LaunchInvalidation> invalidation){
    return impl_->schedulePrimary(std::move(target),{},LaunchBoundary::end,token,std::move(bridge),{},invalidation,true);
}
LaunchStatus AudioPlayer::transitionStatus() const{return impl_->renderer.launchStatus();}
void AudioPlayer::stopPrimaryLaunch(std::uint64_t token){impl_->renderer.stopLaunch(token);}
void AudioPlayer::launchSecondary(std::size_t slot,SegmentPlayback material,std::optional<music::Tick> at,LaunchBoundary boundary,std::uint64_t token,
                                  std::optional<LaunchAlignment> alignment,bool afterPrepareTime,
                                  std::optional<LaunchInvalidation> controlling,std::optional<ScriptLaunchPosition> scriptPosition){
    std::lock_guard lock(impl_->musicMutex);
    const auto rate=impl_->rate.load();
    if(midiPerformanceRunning()){
        material.settings.countInBars=0;
        material.settings.metronome=false;
    }
    auto plan=material.compile(rate);
    const auto start=at?plan.tempo.sample(*at,rate):plan.authoredStartFrame;
    const auto earliest=afterPrepareTime?impl_->prepareDeadline(rate):0;
    const bool control=controlling&&plan.controlParameters;
    if(control)impl_->renderer.queueControl(slot,std::move(plan),start,boundary,token,alignment,*controlling,earliest);
    else impl_->secondaries.launch(slot,std::move(plan),start,boundary,token,alignment,earliest,scriptPosition);
    impl_->controlSlots.at(slot).store(control,std::memory_order_release);
}
void AudioPlayer::stopSecondary(std::size_t slot){stopSecondaryAt(slot,StopMode::immediate);}
void AudioPlayer::stopSecondaryAt(std::size_t slot,StopMode mode){
    if(impl_->controlSlots.at(slot).load(std::memory_order_acquire))impl_->renderer.stopControl(slot,mode);
    else impl_->secondaries.stopAt(slot,mode);
}
SecondaryStatus AudioPlayer::secondaryStatus(std::size_t slot) const{
    return impl_->controlSlots.at(slot).load(std::memory_order_acquire)?impl_->renderer.controlStatus(slot):impl_->secondaries.status(slot);
}
std::optional<LyricCue> AudioPlayer::latestLyric(std::optional<std::size_t> slot) const{
    std::lock_guard lock(impl_->musicMutex);
    if(!slot)return impl_->renderer.latestLyric();
    return impl_->controlSlots.at(*slot).load(std::memory_order_acquire)
        ?impl_->renderer.controlLyric(*slot):impl_->secondaries.latestLyric(*slot);
}
std::optional<SegmentPlayback> AudioPlayer::activePrimaryMaterial(){
    std::lock_guard musicLock(impl_->musicMutex);
    impl_->adoptMusic();
    if(!impl_->renderer.clockRunning())return {};
    return impl_->music;
}
std::optional<ReferencedPrimary> AudioPlayer::referencedPrimary() const{
    std::lock_guard lock(impl_->musicMutex);
    return impl_->renderer.referencedPrimary();
}

void AudioPlayer::monitorAt(music::Tick tick){impl_->renderer.monitorAt(tick);}
bool AudioPlayer::start(std::optional<music::Tick> at,std::optional<std::uint64_t> recording,bool fromStart) {
    if(!impl_->outputReady.load(std::memory_order_relaxed))return false;
    stopAudition();
    std::lock_guard lock(impl_->musicMutex);
    impl_->adoptMusic();
    const auto frame=impl_->music.playbackStart(at,impl_->rate.load());
    // Arming before posting the start lets the first score block record.
    // Until then, the stopped renderer discards captured input.
    if(recording)impl_->midiDevices.beginTake(*recording);
    impl_->renderer.start(frame,fromStart);
    return true;
}
void AudioPlayer::stop(bool panic,bool stopFollowers) {
    impl_->renderer.stopAt(panic?StopMode::panic:StopMode::immediate,stopFollowers||panic);
    std::shared_ptr<InstrumentRack> retired;
    {
        const juce::ScopedLock lock(impl_->callbackLock());
        retired=std::move(impl_->auditionInstrument);
        if(retired)impl_->isolatedAuditionStopped.store(true,std::memory_order_relaxed);
        impl_->heldAudition=0;
        impl_->preview.stop(panic||bool(retired));
    }
    impl_->motifPreview.stop(panic);impl_->midiDevices.endTake();
    if(!panic)impl_->instrumentStop=true;
    if(panic){impl_->instrumentPanic=true;impl_->secondaries.stopAll(true);impl_->midiDevices.panic();}
}
void AudioPlayer::stopAt(StopMode mode,bool stopFollowers) {
    impl_->renderer.stopAt(mode,stopFollowers);
    if(mode==StopMode::panic)impl_->instrumentPanic=true;
    else if(mode==StopMode::immediate)impl_->instrumentStop=true;
}
void AudioPlayer::collectRetired(){std::lock_guard musicLock(impl_->musicMutex);impl_->adoptMusic();impl_->renderer.collectRetired();impl_->preview.collectRetired();impl_->motifPreview.collectRetired();impl_->secondaries.collectRetired();}
ScriptCalls AudioPlayer::takeScriptCalls(){
    std::lock_guard lock(impl_->musicMutex);
    ScriptCalls result;
    impl_->renderer.takeScriptCalls(result);
    impl_->secondaries.takeScriptCalls(result);
    std::stable_sort(result.calls.begin(),result.calls.end(),[](const auto& a,const auto& b){return a.outputFrame<b.outputFrame;});
    return result;
}
std::vector<MidiDevice> AudioPlayer::audioOutputs() const {
    std::vector<MidiDevice> result;
    if(const auto* type=impl_->devices.getCurrentDeviceTypeObject())for(const auto& device:type->getDeviceNames(false)){
        auto name=device.toStdString();
        result.push_back({name,std::move(name)});
    }
    return result;
}
std::string AudioPlayer::configureOutput(double rate,int frames,std::optional<std::string> deviceName) {
    if(impl_->backend != OutputBackend::juce) return "This player uses external audio output";
    if(!std::isfinite(rate)||(rate!=0&&(rate<8000||rate>384000))||(frames!=0&&(frames<16||frames>8192)))
        return "Invalid output sample rate or buffer size";
    auto setup=impl_->devices.getAudioDeviceSetup();setup.sampleRate=rate;setup.bufferSize=frames;
    if(deviceName){
        setup.outputDeviceName=juce::String(*deviceName);
        if(deviceName->empty()){
            const auto* type=impl_->devices.getCurrentDeviceTypeObject();
            if(!type)return "No Core Audio output device type";
            setup.outputDeviceName=type->getDeviceNames(false)[type->getDefaultDeviceIndex(false)];
            if(setup.outputDeviceName.isEmpty())return "No default Core Audio output device";
        }
    }
    const auto error=impl_->devices.setAudioDeviceSetup(setup,false);
    if(error.isEmpty()&&!impl_->attached){impl_->devices.addAudioCallback(impl_.get());impl_->attached=true;}
    return error.toStdString();
}
std::string AudioPlayer::prepareExternalOutput(double rate, int maximumFrames, const std::string& deviceName) {
    if (impl_->backend != OutputBackend::external) return "This player uses JUCE audio output";
    if (!std::isfinite(rate) || rate < 8000 || rate > 384000 || maximumFrames < 1 || maximumFrames > 8192)
        return "Invalid external audio format";

    const juce::ScopedLock lock(impl_->callbackLock());
    impl_->outputReady.store(false, std::memory_order_relaxed);
    impl_->prepareOutput(rate, maximumFrames, 0, deviceName, true);
    const auto status = stats();
    return status.outputReady ? std::string{} : status.error;
}
void AudioPlayer::stopExternalOutput() noexcept {
    if (impl_->backend != OutputBackend::external) return;
    const juce::ScopedLock lock(impl_->callbackLock());
    if (!impl_->outputReady.exchange(false, std::memory_order_relaxed)) return;
    impl_->audioDeviceStopped();
    impl_->lastPeak.store(0, std::memory_order_relaxed);
}
void AudioPlayer::renderExternalOutput(float* const* output, int channels, int frames,
                                      double playbackLeadSeconds, double outputHostSeconds) noexcept {
    if (!output || channels < 1 || frames < 1) return;
    const juce::CriticalSection::ScopedTryLockType lock(impl_->callbackLock());
    if (lock.isLocked() && impl_->backend == OutputBackend::external
        && impl_->outputReady.load(std::memory_order_relaxed)
        && static_cast<std::size_t>(frames) <= impl_->sharedTempo.size()) {
        const double lead = std::isfinite(playbackLeadSeconds) ? playbackLeadSeconds : 0;
        const auto latency = std::llround(std::clamp(lead, 0.0, 10.0) * impl_->rate.load(std::memory_order_relaxed));
        impl_->outputLatency.store(static_cast<int>(latency), std::memory_order_relaxed);
        impl_->blockFrames.store(static_cast<unsigned>(frames), std::memory_order_relaxed);
        try {
            // On macOS the JUCE clock and Core Audio host time both use mach_absolute_time.
            const double blockStart = std::isfinite(outputHostSeconds) && outputHostSeconds > 0
                ? outputHostSeconds : juce::Time::getMillisecondCounterHiRes() * .001 + lead;
            impl_->renderBlock(output, channels, frames, blockStart);
            return;
        } catch (...) {
            // Report the failed block to the control thread via the drop counter.
        }
    }
    for (int channel = 0; channel < channels; ++channel)
        if (output[channel]) std::fill_n(output[channel], frames, 0.0f);
    impl_->externalCallbackDrops.fetch_add(1, std::memory_order_relaxed);
}
bool AudioPlayer::setOutputCapture(AudioOutputCapture* sink,double sampleRate) {
    const juce::ScopedLock lock(impl_->callbackLock());
    if(sink&&(impl_->capture||!impl_->outputReady.load(std::memory_order_relaxed)||impl_->rate.load()!=sampleRate))return false;
    impl_->capture=sink;
    return true;
}
void AudioPlayer::setWaveAuditionVisibility(std::uint32_t mask) {
    const juce::ScopedLock lock(impl_->callbackLock());
    impl_->renderer.setWaveAuditionVisibility(mask);
}
std::optional<FileOutputLayout> AudioPlayer::playingFileOutput() const {
    const juce::ScopedLock lock(impl_->callbackLock());
    if(!impl_->renderer.playing())return {};
    return impl_->renderer.currentFileOutput();
}
void AudioPlayer::setInstrumentRack(std::shared_ptr<InstrumentRack> rack){
    const std::lock_guard update(impl_->instrumentRackMutex);
    std::shared_ptr<InstrumentRack> previous;
    std::uint64_t originalGeneration;
    {
        const juce::ScopedLock lock(impl_->callbackLock());
        previous = std::move(impl_->instruments);
        originalGeneration = impl_->outputGeneration.load();
    }

    struct OutputConfiguration {
        double sampleRate;
        unsigned blockFrames;
        std::uint64_t generation;
        bool operator==(const OutputConfiguration&) const = default;
    };
    const auto configuration = [&] {
        return OutputConfiguration{impl_->rate.load(), std::max(1u, impl_->blockFrames.load()),
                                   impl_->outputGeneration.load()};
    };
    const auto install = [&](std::shared_ptr<InstrumentRack> next) {
        auto generation = originalGeneration;
        while (next) {
            const auto output = [&] {
                const juce::ScopedLock lock(impl_->callbackLock());
                return configuration();
            }();
            if (output.generation != generation)
                next->outputStopped();
            generation = output.generation;

            // The previous rack may share instruments with its replacement. Keep both out of
            // the callback during preparation, which can query Core Audio's device workgroups.
            next->prepare(output.sampleRate, output.blockFrames);
            const juce::ScopedLock lock(impl_->callbackLock());
            if (output == configuration())
                impl_->instruments = std::move(next);
        }
    };
    try {
        install(std::move(rack));
    } catch (...) {
        try {
            install(std::move(previous));
        } catch (const std::exception& failure) {
            const std::lock_guard lock(impl_->statusMutex);
            impl_->error = failure.what();
        }
        throw;
    }
}
void AudioPlayer::withAudioPaused(const std::function<void()>& action){
    const juce::ScopedLock lock(impl_->callbackLock());
    action();
}
bool AudioPlayer::setMidiPerformanceCapture(PerformanceMidiSink* sink,double sampleRate) {
    const juce::ScopedLock lock(impl_->callbackLock());
    if(sink&&(impl_->midiPerformance||!impl_->outputReady.load(std::memory_order_relaxed)||
        impl_->rate.load()!=sampleRate||midiPerformanceRunning()))return false;
    impl_->midiPerformance=sink;
    return true;
}
bool AudioPlayer::midiPerformanceRunning() const noexcept {
    if(impl_->renderer.clockRunning()||impl_->renderer.triggeredSegments()||impl_->secondaries.midiPerformanceRunning())return true;
    for(std::size_t slot=0;slot<SecondaryBank::capacity;++slot)if(impl_->renderer.controlStatus(slot).active)return true;
    return false;
}
void AudioPlayer::audition(std::vector<music::Note> notes,std::vector<Sample> samples,music::Tick length,
                           std::vector<WaveClip> waves,unsigned voiceLimit){
    stopIsolatedAudition();
    const auto generation=outputGeneration();
    PlaybackSettings settings;settings.voiceLimit=voiceLimit;
    auto plan=RenderPlan::compile(notes,music::TempoMap{},length,impl_->rate.load(),std::move(samples),{},settings,{},std::move(waves));
    const juce::ScopedLock outputLock(impl_->callbackLock());
    if(generation!=outputGeneration())throw std::runtime_error("The audio output changed. Try auditioning again.");
    std::lock_guard musicLock(impl_->musicMutex);
    impl_->preview.publishPlan(std::move(plan),false);
    impl_->resetPreviewBeforeRackChange();
    impl_->routePreviewInstruments.store(false,std::memory_order_relaxed);
    impl_->isolatedAuditionStopped.store(false,std::memory_order_relaxed);
    impl_->preview.start();
}
void AudioPlayer::audition(SegmentPlayback music){
    startAudition(std::move(music),false);
}
std::uint64_t AudioPlayer::auditionHeld(SegmentPlayback music){
    return startAudition(std::move(music),true);
}
std::uint64_t AudioPlayer::startAudition(SegmentPlayback music,bool held){
    stopIsolatedAudition();
    const auto generation=outputGeneration();
    music.settings.holdAuditionNotes=held;
    auto plan=music.compile(impl_->rate.load());
    const juce::ScopedLock outputLock(impl_->callbackLock());
    if(generation!=outputGeneration())throw std::runtime_error("The audio output changed. Try auditioning again.");
    std::lock_guard musicLock(impl_->musicMutex);
    impl_->preview.publishPlan(std::move(plan),false);
    impl_->heldAudition=held?++impl_->heldAuditionSerial:0;
    impl_->routePreviewInstruments.store(true,std::memory_order_relaxed);
    impl_->isolatedAuditionStopped.store(false,std::memory_order_relaxed);
    impl_->preview.start();
    return impl_->heldAudition;
}
void AudioPlayer::releaseHeldAudition(std::uint64_t token){
    const juce::ScopedLock lock(impl_->callbackLock());
    if(!token||impl_->heldAudition!=token)return;
    impl_->heldAudition=0;
    impl_->preview.stop(false);
}
void AudioPlayer::audition(SegmentPlayback music,std::shared_ptr<InstrumentRack> rack){
    if(!rack)throw std::invalid_argument("Audition requires an instrument rack");
    const auto output=stats();
    if(!output.outputReady)throw std::runtime_error("No audio output device");
    auto plan=music.compile(output.sampleRate);
    rack->prepare(output.sampleRate,static_cast<int>(std::max(1u,output.bufferFrames)));
    std::shared_ptr<InstrumentRack> retired;
    const juce::ScopedLock lock(impl_->callbackLock());
    if(output.outputGeneration!=outputGeneration())throw std::runtime_error("The audio output changed. Try auditioning again.");
    std::lock_guard musicLock(impl_->musicMutex);
    impl_->resetPreviewBeforeRackChange();
    retired=std::move(impl_->auditionInstrument);
    impl_->auditionInstrument=std::move(rack);
    impl_->auditionOutputGeneration=output.outputGeneration;
    impl_->isolatedAuditionStopped.store(false,std::memory_order_relaxed);
    impl_->preview.publishPlan(std::move(plan),false);
    impl_->preview.start();
}
bool AudioPlayer::updateAudition(SegmentPlayback music,std::uint64_t run){
    const auto isCurrent=[this,run]{
        const auto position=impl_->preview.transportPosition();
        return (position.run==run&&position.active())||position.run==run-1;
    };
    const auto generation=outputGeneration();
    if(!run||!impl_->outputReady.load()||!isCurrent())return false;
    auto plan=music.compile(impl_->rate.load());
    const juce::ScopedLock outputLock(impl_->callbackLock());
    if(impl_->heldAudition||generation!=outputGeneration()||!isCurrent())return false;
    std::lock_guard musicLock(impl_->musicMutex);
    impl_->routePreviewInstruments.store(true,std::memory_order_relaxed);
    impl_->preview.publishPlan(std::move(plan),true);
    return true;
}
bool AudioPlayer::auditioning() const{
    return !impl_->isolatedAuditionStopped.load(std::memory_order_relaxed)&&impl_->preview.playing();
}
TransportPosition AudioPlayer::auditionPosition() const noexcept{return impl_->preview.transportPosition();}
void AudioPlayer::stopAudition(){
    std::shared_ptr<InstrumentRack> retired;
    const juce::ScopedLock lock(impl_->callbackLock());
    retired=std::move(impl_->auditionInstrument);
    if(retired)impl_->isolatedAuditionStopped.store(true,std::memory_order_relaxed);
    impl_->heldAudition=0;
    impl_->preview.stop(true);
}
void AudioPlayer::stopIsolatedAudition(){
    std::shared_ptr<InstrumentRack> retired;
    const juce::ScopedLock lock(impl_->callbackLock());
    retired=std::move(impl_->auditionInstrument);
    if(retired){impl_->isolatedAuditionStopped.store(true,std::memory_order_relaxed);impl_->preview.stop(true);}
}
void AudioPlayer::auditionMotif(SegmentPlayback music){
    std::lock_guard lock(impl_->musicMutex);
    auto plan=music.compile(impl_->rate.load());
    const auto start=plan.authoredStartFrame;
    impl_->motifPreview.publishPlan(std::move(plan),false);
    impl_->motifPreview.start(start);
}
TransportPosition AudioPlayer::motifAuditionPosition() const noexcept{return impl_->motifPreview.transportPosition();}
void AudioPlayer::stopMotifAudition(){impl_->motifPreview.stop(true);}
bool AudioPlayer::playing() const { return impl_->renderer.playing(); }
music::Tick AudioPlayer::position() const { return impl_->renderer.tick(); }
TransportPosition AudioPlayer::transportPosition() const noexcept {return impl_->renderer.transportPosition();}
music::MusicalPosition AudioPlayer::musicalPosition() const noexcept {return impl_->renderer.musicalPosition();}
double AudioPlayer::currentTempo() const noexcept{return impl_->renderer.currentTempo();}
double AudioPlayer::unmodifiedTempo() const noexcept{return impl_->renderer.unmodifiedTempo();}
double AudioPlayer::lastPrimaryTempo() const noexcept{return impl_->renderer.lastPrimaryTempo();}
bool AudioPlayer::controlSecondary() const noexcept{return impl_->renderer.controlSecondary();}
bool AudioPlayer::primaryClockRunning() const noexcept { return impl_->renderer.clockRunning(); }
std::uint64_t AudioPlayer::outputGeneration() const noexcept { return impl_->outputGeneration.load(); }
MidiDevices& AudioPlayer::midi(){return impl_->midiDevices;}
AudioStats AudioPlayer::stats() const {
    AudioStats result;
    result.callbacks = impl_->callbacks.load(); result.frames = impl_->frames.load(); result.nonzeroFrames = impl_->nonzero.load();
    result.peak = impl_->peak.load(); result.lastBlockPeak = impl_->lastPeak.load(); result.sampleRate = impl_->rate.load();
    result.outputReady=impl_->outputReady.load(std::memory_order_relaxed);
    result.outputGeneration=outputGeneration();
    const auto bankFrames=impl_->secondaries.sampleFrames();
    result.secondarySampleFrames=bankFrames+impl_->renderer.controlSampleFrames();
    result.sampleFrames=impl_->renderer.sampleFrames()+impl_->preview.sampleFrames()+impl_->motifPreview.sampleFrames()+bankFrames;
    result.dlsFrames=impl_->renderer.dlsFrames()+impl_->preview.dlsFrames()+impl_->motifPreview.dlsFrames()+impl_->secondaries.dlsFrames();
    result.waveFrames=impl_->renderer.waveFrames()+impl_->preview.waveFrames()+impl_->motifPreview.waveFrames()+impl_->secondaries.waveFrames();
    result.waveStreamMisses=impl_->renderer.waveStreamMisses()+impl_->preview.waveStreamMisses()
        +impl_->motifPreview.waveStreamMisses()+impl_->secondaries.waveStreamMisses();
    result.monitorDrops=impl_->renderer.monitorDrops();
    result.triggeredSegments=impl_->renderer.triggeredSegments();result.triggerDrops=impl_->renderer.triggerDrops();
    result.routingDrops=impl_->renderer.routingDrops()+impl_->secondaries.routingDrops();
    result.scriptDrops=impl_->renderer.scriptDrops()+impl_->secondaries.scriptDrops();
    for(std::size_t slot=0;slot<SecondaryBank::capacity;++slot){
        const auto state=secondaryStatus(slot);
        if(state.playing)++result.secondaryPlaying;
        if(state.launch.phase==LaunchPhase::waiting)++result.secondaryWaiting;
    }
    result.countingIn=impl_->renderer.countingIn();result.loops=impl_->renderer.completedLoops();result.generation=impl_->renderer.generation();
    result.renderDeadlineMisses=impl_->deadlineMisses.load();result.maximumCallbackSeconds=impl_->maximumCallback.load();result.bufferFrames=impl_->blockFrames.load();result.maximumVoices=impl_->maximumVoices.load();
    result.externalCallbackDrops=impl_->externalCallbackDrops.load(std::memory_order_relaxed);
    result.synth=impl_->synthStatus();
    std::lock_guard lock(impl_->statusMutex); result.device = impl_->device; result.error = impl_->error;
    return result;
}
void AudioPlayer::setCallbackProfiling(bool enabled) noexcept {
    impl_->profileCallbacks.store(enabled, std::memory_order_relaxed);
}
std::array<std::uint64_t, AudioPlayer::callbackTimingBucketCount> AudioPlayer::callbackTiming() const noexcept {
    std::array<std::uint64_t, callbackTimingBucketCount> result{};
    for (std::size_t index = 0; index < result.size(); ++index)
        result[index] = impl_->callbackTiming[index].load(std::memory_order_relaxed);
    return result;
}
void AudioPlayer::resetSynthPeaks() noexcept {impl_->resetSynth.store(true,std::memory_order_relaxed);}
std::size_t AudioPlayer::readOutputStatus(std::span<OutputChannelStatus> channels){
    const juce::ScopedLock lock(impl_->callbackLock());
    return impl_->outputStatus.read(channels);
}
void AudioPlayer::clearOutputStatus(){
    const juce::ScopedLock lock(impl_->callbackLock());
    impl_->outputStatus.clear();
}
void AudioPlayer::toggleOutputMute(std::uint32_t pchannel){
    const juce::ScopedLock lock(impl_->callbackLock());
    impl_->outputStatus.toggleMute(pchannel);
}
void AudioPlayer::toggleOutputSolo(std::uint32_t pchannel){
    const juce::ScopedLock lock(impl_->callbackLock());
    impl_->outputStatus.toggleSolo(pchannel);
}
}
