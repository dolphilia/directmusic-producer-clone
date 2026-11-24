#include "MidiPerformanceCapture.h"
#include <producer/engine/secondary_bank.h>
#include <producer/formats/atomic_output.h>
#include <producer/formats/smf.h>

#include <algorithm>
#include <array>
#include <bit>
#include <chrono>
#include <cmath>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>

namespace desktop {
namespace {
using namespace producer;
namespace smf=formats::smf;
using engine::PerformanceMidiClock;
using engine::PerformanceMidiSource;
using music::Tick;

constexpr auto sourceCount=engine::SecondaryBank::capacity+1;

struct HeldChannel {
    std::array<unsigned,128> notes{};
    bool sustain=false;
};
struct HeldSource {
    std::map<unsigned,HeldChannel> channels;
    std::map<std::size_t,std::pair<unsigned,std::uint8_t>> noteRoutes;
};

long long tempoMicroseconds(double bpm) {
    const auto micros=std::llround(60000000.0/bpm);
    if(micros<1||micros>0xffffff)throw std::runtime_error("Performance tempo is outside the SMF range");
    return micros;
}

}

struct MidiPerformanceCapture::Take {
    std::array<PerformanceMidiClock,sourceCount> clocks{};
    PerformanceMidiClock effective{};
    std::optional<std::uint64_t> start,bodyStart,end;
    std::vector<Packet> events;

    void appendBlock(std::vector<Packet>& block) {
        std::stable_sort(block.begin(),block.end(),[](const auto& a,const auto& b){return a.frame<b.frame;});
        for(auto first=block.begin();first!=block.end()&&!end;){
            const auto frame=first->frame;
            const auto after=std::find_if(first,block.end(),[frame](const auto& entry){return entry.frame!=frame;});
            for(auto item=first;item!=after;++item)
                if(item->kind==Kind::clock)clocks.at(item->source.renderer)=item->clock;
            auto active=std::find_if(clocks.begin(),clocks.end(),
                [](const auto& value){return value.bpm>0&&!value.countInBeatFrames;});
            if(active==clocks.end())active=std::find_if(clocks.begin(),clocks.end(),
                [](const auto& value){return value.bpm>0;});
            if(active!=clocks.end()){
                if(!start)start=frame;
                if(!bodyStart&&!active->countInBeatFrames)bodyStart=frame;
                const auto renderer=static_cast<unsigned>(active-clocks.begin());
                const bool looped=std::any_of(first,after,[renderer](const auto& item){
                    return item.kind==Kind::loop&&item.source.renderer==renderer;
                });
                if(effective!=*active||looped){
                    effective=*active;
                    // Use the effective tempo at the restart, including any clock change in this frame.
                    events.push_back({frame,{},looped?Kind::loop:Kind::clock,{},effective});
                }
            }else if(bodyStart)end=frame;
            else if(start){
                start.reset();
                effective={};
                events.clear();
            }
            if(bodyStart)for(auto item=first;item!=after;++item)
                if(item->kind!=Kind::clock&&item->kind!=Kind::loop)events.push_back(*item);
            if(events.size()>1000000)throw std::runtime_error("MIDI performance exceeds the capture event limit");
            first=after;
        }
        block.clear();
    }

    smf::File file(double rate,bool leadIn) const {
        smf::File result;
        smf::Track conductor;
        std::map<std::pair<PerformanceMidiSource,unsigned>,smf::Track> tracks;
        std::map<PerformanceMidiSource,HeldSource> held;
        std::set<std::pair<PerformanceMidiSource,unsigned>> used;
        for(const auto& event:events)if(event.kind==Kind::message){
            const auto& message=event.message;
            const bool off=message.status==0x80||(message.status==0x90&&!message.data2);
            if(!off)used.emplace(event.source,message.channel);
        }

        const auto initial=events.front().clock;
        // Producer's captured lead-in uses a 4/4 bar before the score's first meter and tempo.
        const Tick lead=leadIn?4*music::clocksPerQuarter:0;
        if(leadIn)conductor.events.push_back({0,0xff,0x58,{4,2,24,8}});
        auto frame=*start;
        long double ticks=0;
        long long micros=tempoMicroseconds(initial.bpm);
        PerformanceMidiClock last{};
        const auto timeAt=[&](std::uint64_t target){
            const auto span=target-frame;
            if(last.countInBeatFrames)
                ticks+=span*4.0L*music::clocksPerQuarter/last.countInBeatFrames/last.denominator;
            else ticks+=span*1000000.0L*music::clocksPerQuarter/(rate*micros);
            frame=target;
            if(ticks>=static_cast<long double>(INT64_MAX-lead))throw std::runtime_error("MIDI capture time exceeds SMF capacity");
            return lead+static_cast<Tick>(std::llround(ticks));
        };
        const auto send=[&](PerformanceMidiSource source,Tick time,music::MidiMessage message){
            if(message.channel>4095)throw std::runtime_error("A performance PChannel exceeds the SMF port/channel range");
            const auto port=message.channel/16;
            auto [track,inserted]=tracks.try_emplace({source,port});
            if(inserted&&port)track->second.events.push_back({0,0xff,0x21,{static_cast<std::uint8_t>(port)}});
            smf::Event event{time,static_cast<std::uint8_t>(message.status|(message.channel%16)),0,{message.data1}};
            if(message.status!=0xc0&&message.status!=0xd0)event.data.push_back(message.data2);
            track->second.events.push_back(std::move(event));
        };
        const auto releaseNotes=[&](PerformanceMidiSource source,Tick time,unsigned channel,const HeldChannel& state){
            if(state.sustain)send(source,time,{channel,0xb0,64,0});
            for(unsigned pitch=0;pitch<state.notes.size();++pitch)
                for(unsigned count=state.notes[pitch];count;--count)
                    send(source,time,{channel,0x80,static_cast<std::uint8_t>(pitch),0});
        };
        const auto release=[&](PerformanceMidiSource source,Tick time){
            const auto found=held.find(source);
            if(found==held.end())return;
            for(const auto& [channel,state]:found->second.channels)releaseNotes(source,time,channel,state);
            held.erase(found);
        };

        for(const auto& event:events){
            const auto time=timeAt(event.frame);
            if(event.kind==Kind::clock||event.kind==Kind::loop){
                const auto at=time;
                const auto next=tempoMicroseconds(event.clock.bpm);
                if(last.bpm==0||micros!=next||event.kind==Kind::loop){
                    micros=next;
                    conductor.events.push_back({at,0xff,0x51,{static_cast<std::uint8_t>(micros>>16),
                        static_cast<std::uint8_t>(micros>>8),static_cast<std::uint8_t>(micros)}});
                }
                if(last.bpm==0||last.beats!=event.clock.beats||last.denominator!=event.clock.denominator||
                    (last.countInBeatFrames&&!event.clock.countInBeatFrames)){
                    const auto power=static_cast<std::uint8_t>(std::countr_zero(unsigned(event.clock.denominator)));
                    conductor.events.push_back({at,0xff,0x58,{event.clock.beats,power,24,8}});
                }
                last=event.clock;
                continue;
            }
            if(event.kind==Kind::reset){release(event.source,time);continue;}
            if(event.kind==Kind::channelMute){
                const auto channel=event.message.channel;
                for(auto& [layer,source]:held){
                    const auto at=source.channels.find(channel);
                    if(at==source.channels.end())continue;
                    releaseNotes(layer,time,channel,at->second);
                    at->second.notes.fill(0);
                    if(at->second.sustain)send(layer,time,{channel,0xb0,64,127});
                    std::erase_if(source.noteRoutes,[channel](const auto& entry){return entry.second.first==channel;});
                }
                continue;
            }
            auto value=event.message;
            if(event.kind==Kind::initialization&&!used.contains({event.source,value.channel}))continue;
            auto& source=held[event.source];
            const bool off=value.status==0x80||(value.status==0x90&&!value.data2);
            if(off&&event.noteId!=SIZE_MAX){
                const auto route=source.noteRoutes.find(event.noteId);
                if(route==source.noteRoutes.end())continue;
                value.channel=route->second.first;
                value.data1=route->second.second;
                source.noteRoutes.erase(route);
            }
            auto& state=source.channels[value.channel];
            if(value.status==0x90&&value.data2){
                ++state.notes[value.data1];
                if(event.noteId!=SIZE_MAX)source.noteRoutes.insert_or_assign(event.noteId,std::pair{value.channel,value.data1});
            }else if(off){
                auto& count=state.notes[value.data1];
                if(!count)continue;
                --count;
            }else if(value.status==0xb0){
                if(value.data1==64)state.sustain=value.data2>=64;
                if(value.data1==120||value.data1>=123){
                    state.notes.fill(0);
                    std::erase_if(source.noteRoutes,[&](const auto& entry){return entry.second.first==value.channel;});
                }
                if(value.data1==121)state.sustain=false;
            }
            // Initialize the instrument before the first score tick, including the bank for its Program Change.
            const auto at=leadIn&&event.frame==*bodyStart&&event.kind==Kind::initialization?time-1:time;
            send(event.source,at,value);
        }
        const auto finish=timeAt(*end);
        while(!held.empty())release(held.begin()->first,finish);
        // A conductor-only take ends at its last exported event, even while Wave playback continues.
        conductor.end=tracks.empty()?conductor.events.back().time:finish;
        result.tracks.push_back(std::move(conductor));
        for(auto& [key,track]:tracks){
            if(leadIn)std::stable_sort(track.events.begin(),track.events.end(),
                [](const auto& a,const auto& b){return a.time<b.time;});
            track.end=finish;
            result.tracks.push_back(std::move(track));
        }
        return result;
    }
};

MidiPerformanceCapture::MidiPerformanceCapture(std::filesystem::path destination,double sampleRate,bool leadIn)
    :queue_(32768),worker_([this,destination=std::move(destination),sampleRate,leadIn]{
        run(destination,sampleRate,leadIn);
    }) {}

MidiPerformanceCapture::~MidiPerformanceCapture(){
    cancel();
    worker_.join();
}

bool MidiPerformanceCapture::request(Stage desired) noexcept {
    auto state=stage();
    while(state==Stage::armed||state==Stage::recording||(state==Stage::finishing&&desired==Stage::cancelling))
        if(stage_.compare_exchange_weak(state,desired))return true;
    return false;
}

void MidiPerformanceCapture::enqueue(Packet packet) noexcept {
    const auto state=stage_.load(std::memory_order_relaxed);
    if(state!=Stage::armed&&state!=Stage::recording)return;
    const auto at=write_.load(std::memory_order_relaxed);
    const auto next=(at+1)%queue_.size();
    if(next==read_.load(std::memory_order_acquire)){request(Stage::overrun);return;}
    queue_[at]=packet;
    write_.store(next,std::memory_order_release);
    blockHasEvents_=packet.kind!=Kind::blockEnd;
}

bool MidiPerformanceCapture::pop(Packet& packet) noexcept {
    const auto at=read_.load(std::memory_order_relaxed);
    if(at==write_.load(std::memory_order_acquire))return false;
    packet=queue_[at];
    read_.store((at+1)%queue_.size(),std::memory_order_release);
    return true;
}

void MidiPerformanceCapture::message(PerformanceMidiSource source,std::uint64_t frame,music::MidiMessage value,
                                     bool initialization,std::size_t noteId) noexcept {
    enqueue({frame,source,initialization?Kind::initialization:Kind::message,value,{},noteId});
}
void MidiPerformanceCapture::reset(PerformanceMidiSource source,std::uint64_t frame) noexcept {enqueue({frame,source,Kind::reset});}
void MidiPerformanceCapture::muteChannel(std::uint64_t frame,std::uint32_t pchannel) noexcept {
    enqueue({frame,{},Kind::channelMute,{pchannel}});
}
void MidiPerformanceCapture::clock(unsigned source,std::uint64_t frame,PerformanceMidiClock value) noexcept {
    enqueue({frame,{source},Kind::clock,{},value});
}
void MidiPerformanceCapture::loopBoundary(unsigned source,std::uint64_t frame) noexcept {
    enqueue({frame,{source},Kind::loop});
}
void MidiPerformanceCapture::endBlock(std::uint64_t frame) noexcept {
    if(blockHasEvents_)enqueue({frame,{},Kind::blockEnd});
    lastFrame_.store(frame,std::memory_order_relaxed);
}
void MidiPerformanceCapture::outputStopped() noexcept {request(Stage::interrupted);}
void MidiPerformanceCapture::finish() noexcept {request(Stage::finishing);}
bool MidiPerformanceCapture::cancel() noexcept {return request(Stage::cancelling);}
void MidiPerformanceCapture::rethrowFailure() const {if(stage()==Stage::failed)std::rethrow_exception(failure_);}

void MidiPerformanceCapture::run(const std::filesystem::path& destination,double sampleRate,bool leadIn) noexcept {
    try{
        Take take;
        std::vector<Packet> block;
        for(;;){
            const auto state=stage();
            if(state==Stage::cancelling)break;
            if(state==Stage::interrupted)throw std::runtime_error("The audio output stopped or changed during MIDI capture");
            if(state==Stage::overrun)throw std::runtime_error("MIDI capture fell behind the audio output");
            Packet packet;
            if(pop(packet)){
                if(packet.kind!=Kind::blockEnd){
                    if(block.size()==queue_.size())throw std::runtime_error("One audio block exceeds the MIDI capture capacity");
                    block.push_back(packet);
                    continue;
                }
                take.appendBlock(block);
                if(take.bodyStart){
                    auto expected=Stage::armed;
                    stage_.compare_exchange_strong(expected,Stage::recording);
                }
                if(take.end){
                    finish();
                    if(stage()==Stage::finishing)break;
                }
            }else if(state==Stage::finishing){
                if(take.bodyStart)take.end=lastFrame_.load(std::memory_order_relaxed);
                break;
            }else std::this_thread::sleep_for(std::chrono::milliseconds(4));
        }
        if(take.end&&stage()==Stage::finishing){
            const auto bytes=smf::encode(take.file(sampleRate,leadIn));
            formats::AtomicOutput output(destination);
            output.append(bytes);
            output.seal();
            auto expected=Stage::finishing;
            if(stage_.compare_exchange_strong(expected,Stage::publishing)){
                output.publish();
                stage_.store(Stage::succeeded,std::memory_order_release);
                return;
            }
        }
    }catch(...){
        failure_=std::current_exception();
        auto expected=stage();
        while(expected!=Stage::cancelling)
            if(stage_.compare_exchange_weak(expected,Stage::failed))return;
    }
    stage_.store(Stage::cancelled,std::memory_order_release);
}

}
