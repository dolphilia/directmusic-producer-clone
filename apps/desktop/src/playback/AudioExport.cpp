#include "AudioExport.h"
#include "SegmentPlayback.h"
#include "ScriptTrackPlayback.h"
#include <producer/engine/secondary_bank.h>
#include <producer/formats/pcm_wave_output.h>
#include <producer/project/container_resolver.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <map>
#include <stdexcept>

namespace desktop {
using namespace producer;
namespace dm=formats::directmusic;
namespace {
constexpr int waveBlockFrames = formats::PcmWaveOutput::blockFrames;

void checkSize(std::int64_t begin, std::int64_t end, std::int64_t length, double rate) {
    if (begin < 0 || begin >= end || end > length)
        throw std::runtime_error("Audio export needs a nonempty range within the Segment");
    if (!std::isfinite(rate) || rate < 8000 || rate > 384000 || std::floor(rate) != rate)
        throw std::runtime_error("Audio export requires an integer sample rate from 8000 to 384000 Hz");
}

void protectInput(const std::filesystem::path& destination, const std::filesystem::path& source) {
    if (source.empty()) return;
    std::error_code error;
    if (std::filesystem::equivalent(source, destination, error)
        || std::filesystem::weakly_canonical(source) == destination)
        throw std::runtime_error("Choose a different destination. Audio export cannot replace a source document.");
}

struct BusWaveDestination {
    unsigned index;
    std::filesystem::path path;
};

std::filesystem::path busWavePath(const std::filesystem::path& base,const engine::InstrumentBus& bus) {
    auto label=bus.label;
    // Leave space for the base name and numeric bus identifier.
    if(label.size()>96){
        auto end=std::size_t{96};
        while(end&&(static_cast<unsigned char>(label[end])&0xc0)==0x80)--end;
        label.resize(end);
    }
    for(auto& c:label)if(static_cast<unsigned char>(c)<32||c=='/'||c=='\\'||c==':')c='_';
    return base.parent_path()/(base.stem().string()+" - "+std::to_string(bus.index+1)+" "+label+".wav");
}

class ExportWaves final : public engine::InstrumentBusCapture {
public:
    ExportWaves(const std::filesystem::path& mix,double rate,std::span<const BusWaveDestination> buses)
        : stems_(buses.size()) {
        files_.reserve(buses.size()+1);
        files_.push_back(std::make_unique<formats::PcmWaveOutput>(mix,rate));
        for(std::size_t i=0;i<buses.size();++i){
            slots_.emplace(buses[i].index,i);
            files_.push_back(std::make_unique<formats::PcmWaveOutput>(buses[i].path,rate));
        }
    }
    engine::InstrumentBusCapture* beginBlock(int frames) noexcept {
        for(auto& buffer:stems_){
            std::fill_n(buffer.left.begin(),frames,0.f);
            std::fill_n(buffer.right.begin(),frames,0.f);
        }
        return stems_.empty()?nullptr:this;
    }
    void write(unsigned bus,int offset,std::span<const float> left,std::span<const float> right) noexcept override {
        const auto slot=slots_.find(bus);
        if(slot==slots_.end()||offset<0||left.size()!=right.size()||
            static_cast<std::size_t>(offset)+left.size()>waveBlockFrames)return;
        auto& stem=stems_[slot->second];
        const auto finite=[](float value){return std::isfinite(value)?value:0.f;};
        std::ranges::transform(left,stem.left.begin()+offset,finite);
        std::ranges::transform(right,stem.right.begin()+offset,finite);
    }
    void append(const float* left,const float* right,int first,int count) {
        const auto size=static_cast<std::size_t>(count);
        files_.front()->append({left+first,size},{right+first,size});
        for(std::size_t i=0;i<stems_.size();++i){
            const auto& stem=stems_[i];
            files_[i+1]->append({stem.left.data()+first,size},{stem.right.data()+first,size});
        }
    }
    bool finish(const std::function<bool()>& beforePublish) {
        for(const auto& file:files_)file->seal();
        if(beforePublish&&!beforePublish())return false;
        if(stems_.empty())files_.front()->publish();
        else formats::PcmWaveOutput::publishNewGroup(files_);
        return true;
    }
private:
    struct Stem {std::array<float,waveBlockFrames> left,right;};
    std::map<unsigned,std::size_t> slots_;
    std::vector<Stem> stems_;
    std::vector<std::unique_ptr<formats::PcmWaveOutput>> files_;
};

class ScriptedWaveRenderer {
public:
    ScriptedWaveRenderer(engine::Renderer& primary,const engine::SegmentPlayback* initialMaterial,double rate,
                         const formats::Chunk* defaultPath,std::uint32_t seed,const std::filesystem::path& destination,engine::InstrumentRack* instruments)
        :primary_(primary),initialMaterial_(initialMaterial),rate_(rate),defaultPath_(defaultPath),randomizationSeed_(seed),
         destination_(std::filesystem::weakly_canonical(std::filesystem::absolute(destination))),instruments_(instruments) {
        secondaries_.enableOfflineWaveReads();
        secondaries_.reset(rate);
    }

    void render(float* left,float* right,int count,engine::RenderRange& range,engine::InstrumentBusCapture* capture){
        int first=-1;
        for(int at=0;at<count;){
            const auto frames=secondaries_.scriptBlockSize(primary_.scriptBlockSize(count-at));
            engine::LaunchBoundaries boundaries;
            const auto tempo=std::span(tempo_).first(frames);
            const auto parameters=std::span(parameters_).first(frames);
            engine::RenderTiming timing{tempo,{},&range,parameters,{},frame_,instruments_};
            timing.instruments=instruments_;
            primary_.render(left+at,right+at,frames,{},&boundaries,nullptr,timing);
            if(first<0&&range.beginOffset>=0)first=at+range.beginOffset;
            const auto produced=range.endOffset<0?frames:range.endOffset;
            if(produced){
                secondaries_.mix(left+at,right+at,produced,boundaries,tempo,parameters,frame_,instruments_,nullptr,nullptr,{},instruments_);
                if(instruments_)instruments_->mix(left+at,right+at,produced,frame_,nullptr,capture,at);
            }
            if(secondaries_.waveStreamMisses())throw std::runtime_error("Cannot read streaming PCM during audio export");
            frame_+=static_cast<std::uint64_t>(produced);
            dispatch();
            if(range.endOffset>=0){range.endOffset=at+produced;break;}
            at+=produced;
        }
        range.beginOffset=first;
    }

private:
    static constexpr auto primarySlot=engine::SecondaryBank::capacity;
    struct Instance {
        std::uint64_t token,context;
        project::PlayingSegment handle;
        bool stopped=false;
        std::shared_ptr<const engine::SegmentPlayback> material={};
    };
    struct Work {
        std::size_t slot;
        std::uint64_t token;
        std::optional<engine::RenderPlan> plan={};
        std::int64_t start=0;
        engine::LaunchBoundary boundary=engine::LaunchBoundary::immediate;
        std::optional<engine::ScriptLaunchPosition> position={};
        std::optional<engine::RenderPlan> intro={};
        std::optional<engine::LaunchInvalidation> invalidation={};
        bool retainMarkerAfterSourceStop=false;
    };

    void refreshInstances(){
        const auto primaryState=primary_.launchStatus();
        if(pendingPrimary_&&pendingPrimary_->token==primaryState.token){
            if(primaryState.phase==engine::LaunchPhase::started)instances_[primarySlot]=pendingPrimary_;
            if(primaryState.phase==engine::LaunchPhase::started||primaryState.phase==engine::LaunchPhase::cancelled)
                pendingPrimary_.reset();
        }
        if(!primary_.playing())instances_[primarySlot].reset();
        for(std::size_t slot=0;slot<primarySlot;++slot)if(auto& instance=instances_[slot]){
            const auto state=secondaries_.status(slot);
            if(state.launch.token==instance->token&&(state.launch.phase==engine::LaunchPhase::cancelled||
                (state.launch.phase==engine::LaunchPhase::started&&!state.playing)))instance.reset();
        }
    }

    bool isPlaying(std::uint64_t context,const project::PlayingSegment& handle) const {
        if(!handle.id)return false;
        for(std::size_t slot=0;slot<instances_.size();++slot){
            const auto& instance=instances_[slot];
            if(!instance||instance->stopped||instance->context!=context||instance->handle!=handle)continue;
            if(slot==primarySlot)return primary_.clockRunning()&&!primary_.referencedPrimary();
            const auto state=secondaries_.status(slot);
            return state.launch.token==instance->token&&state.playing;
        }
        return false;
    }

    void apply(const ScriptTrackTarget& script,std::uint64_t context,const std::vector<project::ScriptAction>& actions,
               std::optional<engine::ScriptLaunchPosition> scriptPosition){
        project::ContainerResolver resolver(*script.catalog);
        auto instances=instances_;
        auto pending=pendingPrimary_;
        std::vector<Work> work;
        for(auto remaining=std::span(actions);!remaining.empty();remaining=remaining.subspan(1))try{
            const auto& action=remaining.front();
            switch(action.kind){
                case project::ScriptActionKind::trace:break;
                case project::ScriptActionKind::load:(void)resolver.alias(script.source,action.text);break;
                case project::ScriptActionKind::play:{
                    auto slot=primarySlot;
                    if(action.secondary){
                        const auto end=instances.begin()+primarySlot;
                        const auto free=std::find(instances.begin(),end,std::nullopt);
                        if(free==end)throw std::runtime_error("No free Secondary slot for Script playback");
                        slot=static_cast<std::size_t>(free-instances.begin());
                    }else if(pending)throw std::runtime_error("A pending Primary launch must finish before another Script Primary can start");
                    const auto* material=action.ending&&primary_.clockRunning()?
                        (instances[primarySlot]?instances[primarySlot]->material.get():initialMaterial_):nullptr;
                    const auto position=material?primary_.transportPosition():engine::TransportPosition{};
                    const auto reference=material?primary_.referencedPrimary():std::nullopt;
                    const auto source=material?std::optional(ScriptTransitionSource{*material,position.tick,position.loops,
                        reference?std::string_view(reference->key):std::string_view{}}):std::nullopt;
                    engine::PlaybackSettings settings;
                    if(initialMaterial_)settings.soundFont=initialMaterial_->settings.soundFont;
                    auto prepared=prepareScriptSegment(script.source,action,*script.catalog,settings,defaultPath_,
                        {1,randomizationSeed_^static_cast<std::uint32_t>(nextToken_)},rate_,source,remaining.subspan(1));
                    for(const auto& path:prepared.target.externalFiles)protectInput(destination_,path);
                    if(prepared.content==ScriptLaunchContent::cancelled)break;
                    auto plan=prepared.target.playback.compile(rate_);
                    auto transition=prepared.transition?std::optional(prepared.transition->compile(rate_)):std::nullopt;
                    const auto start=plan.authoredStartFrame;
                    const auto boundary=primary_.clockRunning()||pending?scriptLaunchBoundary(action.boundary):engine::LaunchBoundary::immediate;
                    Instance instance{nextToken_++,context,
                        prepared.content==ScriptLaunchContent::endingOnly?project::PlayingSegment{}:action.instance};
                    if(action.secondary)instances[slot]=instance;
                    else {
                        instance.material=std::make_shared<const engine::SegmentPlayback>(std::move(prepared.target.playback));
                        pending=instance;
                    }
                    const auto launchPosition=action.secondary&&action.boundary==project::ScriptBoundary::immediate
                        ?scriptPosition:std::nullopt;
                    const bool retainMarker=boundary==engine::LaunchBoundary::playMarker&&prepared.content==ScriptLaunchContent::endingOnly;
                    work.push_back({slot,instance.token,std::move(plan),start,boundary,launchPosition,std::move(transition),
                        prepared.invalidation,retainMarker});
                    break;
                }
                case project::ScriptActionKind::stop:{
                    if(!action.instance.id&&resolver.alias(script.source,action.text).kind()!=dm::Kind::segment)
                        throw std::runtime_error("Stop requires a Segment alias");
                    const auto stop=[&](auto& instance,std::size_t slot){
                        if(!instance||instance->stopped||instance->context!=context)return;
                        const bool match=action.instance.id?action.instance==instance->handle:
                            dm::sameContainerAlias(instance->handle.alias,action.text);
                        if(match){work.push_back({slot,instance->token});instance->stopped=true;}
                    };
                    for(std::size_t slot=0;slot<instances.size();++slot)stop(instances[slot],slot);
                    stop(pending,primarySlot);
                    break;
                }
            }
        }catch(const std::exception& e){throw project::ScriptError(remaining.front().line,e.what());}
        resolvedFiles_.insert(resolvedFiles_.end(),resolver.externalFiles().begin(),resolver.externalFiles().end());
        for(auto& item:work){
            if(item.slot==primarySlot){
                if(item.plan)primary_.queueLaunch(std::move(*item.plan),item.start,item.boundary,item.token,false,
                    std::move(item.intro),{},item.invalidation,0,false,{},item.retainMarkerAfterSourceStop);
                else primary_.stopLaunch(item.token);
            }else if(item.plan)secondaries_.launch(item.slot,std::move(*item.plan),item.start,item.boundary,item.token,
                {},0,item.position);
            else secondaries_.stop(item.slot);
        }
        instances_=std::move(instances);
        pendingPrimary_=std::move(pending);
    }

    void dispatch(){
        if(primary_.scriptDrops()||secondaries_.scriptDrops())throw std::runtime_error("Script Track delivery capacity exceeded during audio export");
        pending_.calls.clear();pending_.active.clear();pending_.stable=true;
        primary_.takeScriptCalls(pending_);
        secondaries_.takeScriptCalls(pending_);
        if(pending_.calls.empty()&&pending_.active==active_)return;
        active_=pending_.active;
        refreshInstances();
        const auto reports=scripts_.dispatch(pending_,[this](const auto& script,auto context,const auto& actions,auto position){
            apply(script,context,actions,position);
            return std::vector<std::string>{};
        },[this](auto context,const auto& handle){return isPlaying(context,handle);});
        for(const auto& path:resolvedFiles_)protectInput(destination_,path);
        resolvedFiles_.clear();
        for(std::size_t i=0;i<reports.size();++i){
            const auto& report=reports[i];
            if(!report.error.empty()&&pending_.calls[i].cue.canAffectAudio)
                throw std::runtime_error("Script Track: "+report.routine+" at tick "+std::to_string(report.time)+" · "+report.error);
        }
        primary_.collectRetired();
        secondaries_.collectRetired();
    }

    engine::Renderer& primary_;
    const engine::SegmentPlayback* initialMaterial_;
    double rate_;
    const formats::Chunk* defaultPath_;
    std::uint32_t randomizationSeed_;
    std::filesystem::path destination_;
    engine::SecondaryBank secondaries_;
    std::array<std::optional<Instance>,primarySlot+1> instances_{};
    std::optional<Instance> pendingPrimary_;
    ScriptTrackPlayback scripts_;
    engine::ScriptCalls pending_;
    decltype(pending_.active) active_;
    std::vector<std::filesystem::path> resolvedFiles_;
    engine::InstrumentRack* instruments_;
    std::uint64_t frame_=0,nextToken_=1;
    std::array<double,waveBlockFrames> tempo_{};
    std::array<engine::PerformanceParameters,waveBlockFrames> parameters_{};
};

bool writeAudioWaveImpl(engine::RenderPlan plan, std::int64_t begin, std::int64_t end,
                    const std::filesystem::path& destination, const ExportProgress& progress,
                    const std::function<bool()>& beforePublish,const formats::Chunk* defaultAudioPath,std::uint32_t seed,
                    const engine::SegmentPlayback* initialMaterial=nullptr,engine::InstrumentRack* instruments=nullptr,
                    std::span<const BusWaveDestination> buses={}) {
    checkSize(begin, end, plan.length, plan.sampleRate);
    if (plan.settings.repeats || plan.settings.countInBars)
        throw std::runtime_error("Audio export requires a single pass without count-in");
    const auto total = end - begin;
    const bool scripted=plan.hasAudibleScripts;
    const bool variableTempo=plan.hasControlRefs;
    const bool trackRange=variableTempo||scripted;
    if(!variableTempo&&static_cast<std::uint64_t>(total)>formats::PcmWaveOutput::maximumFrames)
        throw std::runtime_error("The selected range exceeds the RIFF WAV size limit. Export a shorter range or use a lower sample rate.");
    if (progress && !progress(0, total)) return false;
    const bool preRoll=((instruments||plan.hasStyleTracks||plan.hasAudioPath||plan.hasWaveChase||plan.hasAlignedRefs)&&begin>0)||(plan.hasPrimaryRefs&&std::any_of(plan.triggers.begin(),plan.triggers.end(),[&](const auto& trigger){
        return trigger.frame<begin&&(trigger.role==engine::TriggerRole::primary||trigger.target->hasPrimaryRefs);
    }));
    const auto rate=plan.sampleRate;
    const bool pace=instruments&&instruments->needsRealtimeExport();
    const auto clockStart=std::chrono::steady_clock::now();
    std::int64_t pacedFrames=0;
    const auto waitForAudio=[&](int frames){
        if(!pace)return;
        pacedFrames+=frames;
        std::this_thread::sleep_until(clockStart+std::chrono::duration<double>(static_cast<double>(pacedFrames)/rate));
    };
    const auto checkInstruments=[&]{
        if(!instruments||!instruments->failed())return;
        const auto reason=instruments->failureReason();
        throw std::runtime_error(reason.empty()?"A plug-in failed during audio export":std::string(reason));
    };
    ExportWaves files(destination,rate,buses);
    auto renderer=std::make_unique<engine::Renderer>();
    renderer->enableScriptCalls(scripted);
    renderer->enableOfflineWaveReads();
    renderer->setPlan(std::move(plan));
    const auto scriptRenderer=scripted?std::make_unique<ScriptedWaveRenderer>(*renderer,initialMaterial,rate,defaultAudioPath,seed,destination,instruments):nullptr;
    std::uint64_t pluginFrame=0;
    renderer->start(preRoll||trackRange?0:begin);
    if(preRoll&&!trackRange)for(std::int64_t remaining=begin;remaining>0;){
        const auto frames=static_cast<int>(std::min<std::int64_t>(waveBlockFrames,remaining));
        engine::RenderTiming timing{};
        timing.outputFrameBase=pluginFrame;timing.performanceMidi=instruments;timing.instruments=instruments;
        renderer->render(nullptr,nullptr,frames,{},nullptr,nullptr,timing);
        if(instruments)instruments->mix(nullptr,nullptr,frames,pluginFrame,nullptr);
        checkInstruments();
        waitForAudio(frames);
        pluginFrame+=static_cast<std::uint64_t>(frames);
        if(renderer->waveStreamMisses())throw std::runtime_error("Cannot read streaming PCM during audio export");
        if(progress&&!progress(0,total))return false;
        if(!renderer->playing())break;
        remaining-=frames;
    }
    std::array<float, waveBlockFrames> left{}, right{};
    std::int64_t done=0;
    engine::RenderRange range{begin,end};
    for (;;) {
        const auto frames=trackRange?waveBlockFrames:static_cast<int>(std::min<std::int64_t>(waveBlockFrames,total-done));
        auto* capture=files.beginBlock(frames);
        if(scriptRenderer)scriptRenderer->render(left.data(),right.data(),frames,range,capture);
        else {
            engine::RenderTiming timing{};
            timing.range=trackRange?&range:nullptr;
            timing.outputFrameBase=pluginFrame;timing.performanceMidi=instruments;timing.instruments=instruments;
            renderer->render(left.data(),right.data(),frames,{},nullptr,nullptr,timing);
            const auto rendered=range.endOffset<0?frames:range.endOffset;
            if(instruments&&rendered)instruments->mix(left.data(),right.data(),rendered,pluginFrame,nullptr,capture);
            pluginFrame+=static_cast<std::uint64_t>(rendered);
        }
        checkInstruments();
        if(renderer->waveStreamMisses())throw std::runtime_error("Cannot read streaming PCM during audio export");
        const auto first=trackRange?(range.beginOffset<0?frames:range.beginOffset):0;
        const auto last=range.endOffset<0?frames:range.endOffset;
        const auto produced=std::max(0,last-first);
        waitForAudio(last);
        if(produced)files.append(left.data(),right.data(),first,produced);
        done+=produced;
        const auto completed=trackRange?std::clamp(range.position-begin,std::int64_t(0),total):done;
        if(progress&&!progress(completed,total))return false;
        if(trackRange?range.endOffset>=0:done>=total)break;
    }
    if(!variableTempo&&done!=total)throw std::runtime_error("Audio export did not reach the selected range");
    if(variableTempo&&!done)throw std::runtime_error("The selected range has no output frames at the shared tempo");
    return files.finish(beforePublish);
}
}

bool writeAudioWave(engine::RenderPlan plan,std::int64_t begin,std::int64_t end,
                    const std::filesystem::path& destination,const ExportProgress& progress,
                    const std::function<bool()>& beforePublish) {
    return writeAudioWaveImpl(std::move(plan),begin,end,destination,progress,beforePublish,nullptr,WaveVariations{}.randomizationSeed);
}

bool exportAudio(const AudioExportRequest& request, const ExportProgress& progress,
                 const std::function<bool()>& beforePublish) {
    const auto stopped = [&]{ return progress && !progress(0, 0); };
    if (stopped()) return false;
    const auto destinations=audioExportDestinations(request);
    for(const auto& destination:destinations){
        if(request.splitInstrumentOutputs&&std::filesystem::exists(std::filesystem::symlink_status(destination)))
            throw std::runtime_error("Choose a new output name for split WAV export: "+destination.filename().string());
        protectInput(destination,request.source.path());
        for(const auto& source:request.catalog)protectInput(destination,source.path());
        for(const auto& group:request.referenceProjects)
            for(const auto& source:group)protectInput(destination,source.path());
    }
    const auto view = formats::directmusic::inspectSegment(request.source.root());
    if (request.begin < 0 || request.begin >= request.end || request.end > view.length)
        throw std::runtime_error("Export range must be inside the Segment");
    const auto rate = request.sampleRate;
    if (stopped()) return false;
    engine::PlaybackSettings settings;
    settings.soundFont=request.soundFont;
    auto prepared=prepareSegment(request.source,request.catalog,settings,request.waveVariations,
        request.defaultAudioPath?&*request.defaultAudioPath:nullptr,rate,false,false,{},false,request.referenceProjects);
    for(const auto& destination:destinations)
        for(const auto& path:prepared.externalFiles)protectInput(destination,path);
    std::vector<BusWaveDestination> buses;
    if(request.splitInstrumentOutputs){
        std::size_t i=1;
        for(const auto& bus:request.instruments->exportBuses())buses.push_back({bus.index,destinations[i++]});
    }
    if(stopped())return false;
    prepared.playback.settings.repeats=0;
    auto plan=prepared.playback.compile(rate);
    const auto begin=plan.tempo.sample(request.begin,rate);
    const auto end=request.end==view.length?plan.length:plan.tempo.sample(request.end,rate);
    return writeAudioWaveImpl(std::move(plan),begin,end,destinations.front(),progress,beforePublish,
        request.defaultAudioPath?&*request.defaultAudioPath:nullptr,request.waveVariations.randomizationSeed,&prepared.playback,
        request.instruments.get(),buses);
}

std::vector<std::filesystem::path> audioExportDestinations(const AudioExportRequest& request) {
    std::vector<std::filesystem::path> paths{std::filesystem::weakly_canonical(std::filesystem::absolute(request.destination))};
    if(!request.splitInstrumentOutputs)return paths;
    if(!request.instruments)throw std::runtime_error("Choose HALion outputs for WAV export in the HALion Mixer.");
    if(const auto issue=request.instruments->exportBusIssue();!issue.empty())throw std::runtime_error(std::string(issue));
    const auto buses=request.instruments->exportBuses();
    if(buses.empty())throw std::runtime_error("Choose at least one WAV output in the HALion Mixer.");
    for(const auto& bus:buses)paths.push_back(busWavePath(paths.front(),bus));
    return paths;
}

AudioExportJob::AudioExportJob(AudioExportRequest request)
    : instruments_(request.instruments),worker_([this, request = std::move(request)]() mutable {
        try {
            const auto progress = [this](auto completed, auto total) {
                if (total > 0) {
                    total_.store(total, std::memory_order_relaxed);
                    completed_.store(completed, std::memory_order_relaxed);
                    auto expected = Stage::preparing;
                    stage_.compare_exchange_strong(expected, Stage::rendering);
                }
                return stage() != Stage::cancelling;
            };
            const auto beforePublish = [this] {
                auto expected = Stage::rendering;
                return stage_.compare_exchange_strong(expected, Stage::publishing);
            };
            const auto run = [&](AudioExportRequest input) { return exportAudio(input, progress, beforePublish); };
            const bool success = run(std::move(request));
            stage_.store(success ? Stage::succeeded : Stage::cancelled, std::memory_order_release);
        } catch (...) {
            failure_ = std::current_exception();
            auto observed = stage();
            while (observed != Stage::cancelling) {
                if (stage_.compare_exchange_weak(observed, Stage::failed)) return;
            }
            stage_.store(Stage::cancelled, std::memory_order_release);
        }
    }) {}

AudioExportJob::~AudioExportJob() {
    cancel();
    worker_.join();
}

bool AudioExportJob::cancel() noexcept {
    auto expected = stage();
    while (expected == Stage::preparing || expected == Stage::rendering) {
        if (stage_.compare_exchange_weak(expected, Stage::cancelling)) return true;
    }
    return false;
}

double AudioExportJob::fraction() const noexcept {
    const auto done = completed_.load(std::memory_order_relaxed);
    const auto total = total_.load(std::memory_order_relaxed);
    return total > 0 ? static_cast<double>(done) / total : -1.0;
}

void AudioExportJob::rethrowFailure() const {
    if (stage() == Stage::failed) std::rethrow_exception(failure_);
}

}
