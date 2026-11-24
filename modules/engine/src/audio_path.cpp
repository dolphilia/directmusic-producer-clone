#include <producer/engine/audio_path.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace producer::engine {
namespace {
float echoCurveValue(const EchoParameterCurve& curve,double position) noexcept {
    const auto fraction=curve.end==curve.begin?1.0:(position-curve.begin)/(curve.end-curve.begin);
    return static_cast<float>(music::parameterValue(curve.value,fraction));
}

void resolveEchoStartValues(EchoParameter& lane) {
    auto score=lane.musicTime.begin();
    auto clock=lane.clockTime.begin();
    const EchoParameterCurve* latest=nullptr;
    const EchoParameterCurve* prior=nullptr;
    bool latestClock=false,priorClock=false;
    while(score!=lane.musicTime.end()||clock!=lane.clockTime.end()){
        // Score records precede clock records at a tie, matching the renderer's clock priority.
        const bool clockNext=score==lane.musicTime.end()||(clock!=lane.clockTime.end()&&
            clock->authoredStartSeconds<score->authoredStartSeconds);
        auto& curve=clockNext?*clock++:*score++;
        if(latest&&latest->authoredStartSeconds<curve.authoredStartSeconds){
            prior=latest;
            priorClock=latestClock;
        }
        // At a shared boundary, sample the prior curve rather than another record starting there.
        if(curve.value.flags==1&&prior)
            curve.value.from=echoCurveValue(*prior,priorClock?curve.authoredStartSeconds:curve.authoredStartTick);
        latest=&curve;
        latestClock=clockNext;
    }
}
}

AudioPathPlan AudioPathPlan::compile(AudioPath path) {
    std::vector<std::size_t> incoming(path.buffers.size());
    std::size_t reverbs=0;
    double echoDelaySeconds=0;
    for(auto& buffer:path.buffers){
        if((buffer.channels!=1&&buffer.channels!=2)||!(buffer.leftGain>=0&&buffer.leftGain<=1&&buffer.rightGain>=0&&buffer.rightGain<=1))
            throw std::runtime_error("Invalid AudioPath buffer configuration");
        for(auto& effect:buffer.effects){
            if(const auto* send=std::get_if<AudioSend>(&effect)){
                if(send->destination>=path.buffers.size()||!(send->gain>=0&&send->gain<=1))
                    throw std::runtime_error("Invalid AudioPath Send");
                ++incoming[send->destination];
            }else if(const auto* reverb=std::get_if<AudioReverb>(&effect)){
                if(!(reverb->seconds>=.001&&reverb->seconds<=3&&reverb->input>=0&&reverb->input<=1&&reverb->wet>=0&&reverb->wet<=1&&
                    reverb->dry>=0&&reverb->dry<=1&&reverb->damping>=0&&reverb->damping<1))
                    throw std::runtime_error("Invalid AudioPath reverb parameters");
                ++reverbs;
            }else if(auto* echo=std::get_if<AudioEcho>(&effect)){
                if(!(echo->wet>=0&&echo->wet<=1&&echo->feedback>=0&&echo->feedback<=1)||
                    !std::ranges::all_of(echo->delaySeconds,[](double delay){return delay>=.001&&delay<=2;}))
                    throw std::runtime_error("Invalid AudioPath Echo parameters");
                echoDelaySeconds+=echo->delaySeconds[0]+(buffer.channels==1?echo->delaySeconds[0]:echo->delaySeconds[1]);
                for(auto& lane:echo->automation){
                    for(auto* curves:{&lane.musicTime,&lane.clockTime}){
                        if(!std::ranges::all_of(*curves,[](const auto& curve){
                            return std::isfinite(curve.begin)&&std::isfinite(curve.end)&&std::isfinite(curve.authoredStartSeconds)&&
                                std::isfinite(curve.authoredStartTick)&&curve.begin<=curve.end&&curve.value.from>=0&&
                                curve.value.from<=1&&curve.value.to>=0&&curve.value.to<=1&&music::knownParameterShape(curve.value.shape);
                        }))throw std::runtime_error("Invalid AudioPath Echo automation");
                        std::stable_sort(curves->begin(),curves->end(),[](const auto& a,const auto& b){return a.begin<b.begin;});
                    }
                    resolveEchoStartValues(lane);
                }
            }
        }
    }
    if(path.buffers.size()>128||reverbs>64)throw std::runtime_error("AudioPath exceeds the renderer's buffer or reverb capacity");
    std::vector<std::size_t> order;
    for(std::size_t i=0;i<incoming.size();++i)if(incoming[i]==0)order.push_back(i);
    for(std::size_t at=0;at<order.size();++at)
        for(const auto& effect:path.buffers[order[at]].effects)
            if(const auto* send=std::get_if<AudioSend>(&effect);send&&--incoming[send->destination]==0)
                order.push_back(send->destination);
    if(order.size()!=path.buffers.size())throw std::runtime_error("AudioPath Send cycle");
    std::stable_sort(path.routes.begin(),path.routes.end(),[](const auto& a,const auto& b){return a.base<b.base;});
    std::uint64_t end=0;
    for(const auto& route:path.routes){
        if(!route.count||route.base<end||std::uint64_t(route.base)+route.count>0xfffffffcu)
            throw std::runtime_error("Invalid or overlapping AudioPath route");
        end=std::uint64_t(route.base)+route.count;
        for(std::size_t i=0;i<route.buffers.size();++i)
            if(route.buffers[i]>=path.buffers.size()||
                std::find(route.buffers.begin(),route.buffers.begin()+i,route.buffers[i])!=route.buffers.begin()+i)
                throw std::runtime_error("Invalid or repeated AudioPath route buffer");
    }
    if(echoDelaySeconds>32)throw std::runtime_error("AudioPath exceeds the renderer's Echo delay capacity");
    return {std::move(path),std::move(order),{},echoDelaySeconds};
}

namespace detail {
float AudioPathMixer::Delay::read() const noexcept {return filled<memory.size()?0:memory[position];}
void AudioPathMixer::Delay::write(float value) noexcept {
    memory[position]=value;
    if(++position==memory.size())position=0;
    if(filled<memory.size())++filled;
}
AudioPathMixer::Reverb::Reverb(AudioReverb value,double rate)
    :settings(value),tailFrames(static_cast<std::size_t>(std::ceil((value.seconds*1.5+.09)*rate))) {
    constexpr std::array combTimes{.0297,.0371,.0411,.0437};
    constexpr std::array allpassTimes{.0050,.0017};
    for(std::size_t ch=0;ch<channels.size();++ch){
        for(std::size_t i=0;i<combTimes.size();++i){
            auto& delay=channels[ch].combs[i];
            const auto seconds=combTimes[i]+ch*.0011;
            delay.memory.resize(std::max<std::size_t>(1,static_cast<std::size_t>(std::llround(seconds*rate))));
            delay.feedback=static_cast<float>(std::pow(.001,seconds/settings.seconds));
        }
        for(std::size_t i=0;i<allpassTimes.size();++i)
            channels[ch].allpasses[i].memory.resize(std::max<std::size_t>(1,static_cast<std::size_t>(std::llround((allpassTimes[i]+ch*.0004)*rate))));
    }
}
Stereo AudioPathMixer::Reverb::process(Stereo input) noexcept {
    input=input*settings.input;
    if(std::max(std::abs(input.left),std::abs(input.right))>1e-9f)remaining=tailFrames;
    else if(!remaining)return input*settings.dry;
    const auto channel=[&](Channel& state,float value){
        float wet=0;
        for(auto& delay:state.combs){
            const auto delayed=delay.read();
            delay.filter=delayed*(1-settings.damping)+delay.filter*settings.damping;
            delay.write(value+delay.filter*delay.feedback);
            wet+=delayed*.25f;
        }
        for(auto& delay:state.allpasses){
            const auto delayed=delay.read();
            const auto next=wet+.5f*delayed;
            delay.write(next);
            wet=delayed-.5f*next;
        }
        return wet*settings.wet;
    };
    const Stereo wet{channel(channels[0],input.left*.8f+input.right*.2f),channel(channels[1],input.right*.8f+input.left*.2f)};
    if(--remaining==0)reset();
    return {input.left*settings.dry+wet.left,input.right*settings.dry+wet.right};
}
void AudioPathMixer::Reverb::reset() noexcept {
    remaining=0;
    for(auto& ch:channels){
        for(auto& delay:ch.combs)delay.reset();
        for(auto& delay:ch.allpasses)delay.reset();
    }
}
namespace {
float echoParameter(const EchoParameter& lane,float fallback,double musicTick,double clockSeconds) noexcept {
    const auto latest=[](const auto& curves,double position)->const EchoParameterCurve*{
        const auto after=std::upper_bound(curves.begin(),curves.end(),position,
            [](double position,const EchoParameterCurve& curve){return position<curve.begin;});
        return after==curves.begin()?nullptr:&*std::prev(after);
    };
    const auto* score=latest(lane.musicTime,musicTick);
    const auto* clock=latest(lane.clockTime,clockSeconds);
    // Curves take effect at their start and retain their last value until the next curve.
    const bool useClock=clock&&(!score||clock->authoredStartSeconds>=score->authoredStartSeconds);
    const auto* curve=useClock?clock:score;
    if(!curve)return fallback;
    return echoCurveValue(*curve,useClock?clockSeconds:musicTick);
}
}
AudioPathMixer::Echo::Echo(const AudioEcho& value,double rate,unsigned channelCount):settings(&value) {
    for(std::size_t i=0;i<channels.size();++i){
        const auto delay=channelCount==1?value.delaySeconds.front():value.delaySeconds[i];
        channels[i].memory.resize(static_cast<std::size_t>(std::llround(delay*rate)));
        tailFrames=std::max(tailFrames,channels[i].memory.size());
    }
}
Stereo AudioPathMixer::Echo::process(Stereo input,double musicTick,double clockSeconds) noexcept {
    const auto wet=echoParameter(settings->automation[0],settings->wet,musicTick,clockSeconds);
    const auto feedback=echoParameter(settings->automation[1],settings->feedback,musicTick,clockSeconds);
    if(remaining)--remaining;
    const Stereo delayed{channels[0].read(),channels[1].read()};
    const Stereo next{input.left+delayed.left*feedback,input.right+delayed.right*feedback};
    if(std::max(std::abs(next.left),std::abs(next.right))>1e-9f)remaining=tailFrames;
    if(remaining){channels[0].write(next.left);channels[1].write(next.right);}
    else reset();
    return {std::lerp(input.left,delayed.left,wet),std::lerp(input.right,delayed.right,wet)};
}
void AudioPathMixer::Echo::reset() noexcept {
    remaining=0;
    for(auto& channel:channels)channel.reset();
}
AudioPathMixer::AudioPathMixer(const AudioPathPlan& plan,double rate):plan_(&plan),buses_(plan.path.buffers.size()) {
    for(std::size_t i=0;i<buses_.size();++i)
        for(const auto& effect:plan.path.buffers[i].effects){
            if(const auto* send=std::get_if<AudioSend>(&effect))buses_[i].effects.emplace_back(*send);
            else if(const auto* reverb=std::get_if<AudioReverb>(&effect))
                buses_[i].effects.emplace_back(std::in_place_type<Reverb>,*reverb,rate);
            else if(const auto* echo=std::get_if<AudioEcho>(&effect)){
                buses_[i].effects.emplace_back(std::in_place_type<Echo>,*echo,rate,plan.path.buffers[i].channels);
                automated_|=std::ranges::any_of(echo->automation,[](const auto& lane){
                    return !lane.musicTime.empty()||!lane.clockTime.empty();
                });
            }
            else buses_[i].effects.emplace_back(std::get<AudioFileOutput>(effect));
        }
}
bool AudioPathMixer::add(std::uint32_t pchannel,Stereo sample) noexcept {
    const auto& routes=plan_->path.routes;
    const auto after=std::upper_bound(routes.begin(),routes.end(),pchannel,[](auto ch,const auto& route){return ch<route.base;});
    if(after==routes.begin())return false;
    const auto& route=*std::prev(after);
    if(pchannel-route.base>=route.count||route.buffers.empty())return false;
    for(const auto buffer:route.buffers){
        const auto& settings=plan_->path.buffers[buffer];
        switch(settings.synthInput){
        case AudioBusInput::normal:buses_[buffer].input+=sample;break;
        case AudioBusInput::left:buses_[buffer].input+={sample.left,0};break;
        case AudioBusInput::right:buses_[buffer].input+={settings.channels==1?sample.right:0,sample.right};break;
        case AudioBusInput::swapped:buses_[buffer].input+={sample.right,sample.left};break;
        }
    }
    active_=true;
    return true;
}
Stereo AudioPathMixer::process(FileOutputBlock* capture,std::size_t frame) noexcept {
    if(!active_)return {};
    Stereo output;
    const auto tracks=capture&&frame<capture->frames&&capture->pathKey==plan_->fileOutput.pathKey
        ?capture->samples.size()/capture->frames:0;
    active_=false;
    for(const auto index:plan_->order){
        const auto& buffer=plan_->path.buffers[index];
        auto& bus=buses_[index];
        auto signal=bus.input;bus.input={};
        if(buffer.channels==1)signal.left=signal.right=(signal.left+signal.right)*.5f;
        for(auto& effect:bus.effects){
            if(const auto* send=std::get_if<AudioSend>(&effect))
                buses_[send->destination].input+=signal*send->gain;
            else if(auto* reverb=std::get_if<Reverb>(&effect)){
                signal=reverb->process(signal);
                active_|=reverb->remaining!=0;
            }else if(auto* echo=std::get_if<Echo>(&effect)){
                signal=echo->process(signal,musicTick_,clockSeconds_);
                active_|=echo->remaining!=0;
            }else if(const auto tap=std::get<AudioFileOutput>(effect).index;tap<tracks){
                capture->samples[tap*capture->frames+frame]+=signal;
            }
        }
        output+={signal.left*buffer.leftGain,signal.right*buffer.rightGain};
    }
    return output;
}
void AudioPathMixer::reset() noexcept {
    active_=false;
    setPosition(-std::numeric_limits<double>::infinity(),-std::numeric_limits<double>::infinity());
    for(auto& bus:buses_){
        bus.input={};
        for(auto& effect:bus.effects){
            if(auto* reverb=std::get_if<Reverb>(&effect))reverb->reset();
            else if(auto* echo=std::get_if<Echo>(&effect))echo->reset();
        }
    }
}
}
}
