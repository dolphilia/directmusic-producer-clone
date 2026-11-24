#include <producer/engine/secondary_bank.h>

#include <algorithm>

namespace producer::engine {

void SecondaryBank::reset(double rate){
    for(auto& slot:slots_){
        slot.renderer.setPlan(RenderPlan::compile({},music::TempoMap{},0,rate));
        slot.wake.store(false);slot.awake=false;
        slot.stopRequest.store(0);slot.primaryStop=StopMode::immediate;
    }
}
void SecondaryBank::enableOfflineWaveReads() noexcept {
    for(auto& slot:slots_)slot.renderer.enableOfflineWaveReads();
}
void SecondaryBank::launch(std::size_t index,RenderPlan plan,std::int64_t start,LaunchBoundary boundary,std::uint64_t token,
                           std::optional<LaunchAlignment> alignment,std::uint64_t earliestOutputFrame,
                           std::optional<ScriptLaunchPosition> scriptPosition){
    auto& slot=slots_.at(index);
    slot.renderer.queueLaunch(std::move(plan),start,boundary,token,true,{},alignment,{},earliestOutputFrame,false,scriptPosition);
    slot.stopRequest.store(0,std::memory_order_release);
    slot.wake.store(true,std::memory_order_release);
}
void SecondaryBank::stop(std::size_t index,bool panic){stopAt(index,panic?StopMode::panic:StopMode::immediate);}
void SecondaryBank::stopAt(std::size_t index,StopMode mode){slots_.at(index).stopRequest.store(static_cast<unsigned>(mode),std::memory_order_release);}
void SecondaryBank::stopAll(bool panic) noexcept {
    for(auto& slot:slots_)slot.stopRequest.store(static_cast<unsigned>(panic?StopMode::panic:StopMode::immediate),std::memory_order_release);
}
SecondaryStatus SecondaryBank::status(std::size_t index) const{
    const auto& r=slots_.at(index).renderer;
    return {r.launchStatus(),r.playing(),r.tick(),r.clockRunning(),r.countingIn()};
}
bool SecondaryBank::midiPerformanceRunning() const noexcept {
    return std::any_of(slots_.begin(),slots_.end(),[](const auto& slot){
        return slot.renderer.clockRunning()||slot.renderer.triggeredSegments();
    });
}
std::optional<LyricCue> SecondaryBank::latestLyric(std::size_t index) const{
    return slots_.at(index).renderer.latestLyric();
}
void SecondaryBank::collectRetired(){for(auto& slot:slots_)slot.renderer.collectRetired();}
void SecondaryBank::takeScriptCalls(ScriptCalls& result){
    for(std::size_t i=0;i<slots_.size();++i)slots_[i].renderer.takeScriptCalls(result,i+1);
}
int SecondaryBank::scriptBlockSize(int maximum) const noexcept {
    for(const auto& slot:slots_)if(slot.awake||slot.wake.load(std::memory_order_relaxed))
        maximum=slot.renderer.scriptBlockSize(maximum,true);
    return maximum;
}
std::uint64_t SecondaryBank::scriptDrops() const noexcept {
    std::uint64_t drops=0;
    for(const auto& slot:slots_)drops+=slot.renderer.scriptDrops();
    return drops;
}

void SecondaryBank::mix(float* left,float* right,int count,const LaunchBoundaries& clock,std::span<const double> tempo,
                        std::span<const PerformanceParameters> parameters,std::uint64_t outputFrameBase,
                        PerformanceMidiSink* performanceMidi,FileOutputBlock* fileOutput,
                        OutputStatus* outputStatus,std::span<const std::uint32_t> mutedChannels,InstrumentRack* instruments) noexcept{
    if(count<=0)return;
    const bool tracedPrimary=parameters.size()>=static_cast<std::size_t>(count);
    for(std::size_t index=0;index<slots_.size();++index){
        auto& slot=slots_[index];
        const bool wake=slot.wake.exchange(false,std::memory_order_acq_rel);
        if(!slot.awake&&!wake)continue;
        if(wake)slot.primaryStop=StopMode::immediate;
        if(const auto request=slot.stopRequest.exchange(0,std::memory_order_acq_rel)){
            const auto mode=static_cast<StopMode>(request);
            if((tracedPrimary||clock.clock)&&(mode==StopMode::grid||mode==StopMode::beat||mode==StopMode::measure||mode==StopMode::end))
                slot.primaryStop=mode;
            else {slot.primaryStop=StopMode::immediate;slot.renderer.stopAt(mode);}
        }
        int stop=clock.stopFollowers;
        int localStop=-1;
        const auto stopMode=slot.primaryStop;
        if(slot.primaryStop!=StopMode::immediate){
            if(tracedPrimary){
                const auto limit=stop<0?count:std::min(stop,count);
                for(int frame=0;frame<limit;++frame){
                    const auto& edges=parameters[static_cast<std::size_t>(frame)].edges;
                    const bool due=(stopMode==StopMode::grid&&edges.grid)||(stopMode==StopMode::beat&&edges.beat)||
                        (stopMode==StopMode::measure&&edges.measure)||(stopMode==StopMode::end&&edges.end);
                    if(due||(!edges.clock&&edges.end)){stop=frame;break;}
                    if(!edges.clock){localStop=frame;break;}
                }
                if(stop>=0||localStop>=0)slot.primaryStop=StopMode::immediate;
            }else if(!clock.clock){
                slot.renderer.stopAt(slot.primaryStop);
                slot.primaryStop=StopMode::immediate;
            }else{
                int due=slot.primaryStop==StopMode::grid?clock.grid:slot.primaryStop==StopMode::beat?clock.beat:
                    slot.primaryStop==StopMode::measure?clock.measure:clock.end;
                if(due<0)due=clock.end;
                if(due>=0||stop>=0){
                    if(stop<0||(due>=0&&due<stop))stop=due;
                    slot.primaryStop=StopMode::immediate;
                }
            }
        }
        for(int at=0;at<count;){
            const auto frames=std::min(static_cast<int>(left_.size()),count-at);
            const auto shift=[&](int frame){return frame>=at&&frame<at+frames?frame-at:-1;};
            const LaunchBoundaries block{shift(clock.beat),shift(clock.measure),shift(clock.end),clock.clock,
                shift(clock.marker),shift(clock.grid),shift(stop),shift(localStop),stopMode,tracedPrimary};
            const auto offset=static_cast<std::size_t>(at);
            const auto localTempo=offset<tempo.size()?tempo.subspan(offset,std::min(tempo.size()-offset,static_cast<std::size_t>(frames))):std::span<const double>{};
            const auto localParameters=offset<parameters.size()?parameters.subspan(offset,std::min(parameters.size()-offset,static_cast<std::size_t>(frames))):std::span<const PerformanceParameters>{};
            const auto scriptBase=outputFrameBase==UINT64_MAX?UINT64_MAX:outputFrameBase+static_cast<std::uint64_t>(at);
            slot.renderer.render(left_.data(),right_.data(),frames,{},nullptr,&block,
                {{},localTempo,nullptr,{},localParameters,scriptBase,performanceMidi,static_cast<unsigned>(index+1),
                 fileOutput,offset,outputStatus,at==0?mutedChannels:std::span<const std::uint32_t>{},instruments});
            for(int i=0;i<frames;++i){
                if(left)left[at+i]+=left_[static_cast<std::size_t>(i)];
                if(right)right[at+i]+=right_[static_cast<std::size_t>(i)];
            }
            at+=frames;
        }
        slot.awake=slot.renderer.playing()||slot.renderer.launchStatus().phase==LaunchPhase::waiting;
    }
}
unsigned SecondaryBank::voices() const noexcept {unsigned n=0;for(const auto& s:slots_)n+=s.renderer.activeVoices();return n;}
std::size_t SecondaryBank::loadedPcmBytes() const noexcept {
    std::size_t bytes=0;
    for(const auto& slot:slots_)bytes+=slot.renderer.loadedPcmBytes();
    return bytes;
}
std::uint64_t SecondaryBank::waveFrames() const noexcept {std::uint64_t n=0;for(const auto& s:slots_)n+=s.renderer.waveFrames();return n;}
std::uint64_t SecondaryBank::waveStreamMisses() const noexcept {std::uint64_t n=0;for(const auto& s:slots_)n+=s.renderer.waveStreamMisses();return n;}
std::uint64_t SecondaryBank::dlsFrames() const noexcept {std::uint64_t n=0;for(const auto& s:slots_)n+=s.renderer.dlsFrames();return n;}
std::uint64_t SecondaryBank::sampleFrames() const noexcept {std::uint64_t n=0;for(const auto& s:slots_)n+=s.renderer.sampleFrames();return n;}
std::uint64_t SecondaryBank::routingDrops() const noexcept {std::uint64_t n=0;for(const auto& s:slots_)n+=s.renderer.routingDrops();return n;}

}
