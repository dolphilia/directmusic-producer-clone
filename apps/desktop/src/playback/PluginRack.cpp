#include "PluginRack.h"
#include <producer/engine/output_status.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace desktop {
using namespace producer;
namespace {
constexpr std::size_t maximumEvents=8192,maximumHeldNotes=1024;
void send(juce::MidiBuffer& midi,std::uint8_t status,std::uint8_t a,std::uint8_t b,int offset) noexcept{
    const std::uint8_t bytes[]{status,a,b};
    midi.addEvent(bytes,status==0xc0||status==0xd0?2:3,offset);
}
}
HostedInstrument::HostedInstrument(std::unique_ptr<juce::AudioPluginInstance> processor,bool offline)
    :processor_(std::move(processor)){
    processor_->setNonRealtime(offline);
    auto layout=processor_->getBusesLayout();
    if(layout.outputBuses.isEmpty())throw std::runtime_error("The instrument has no audio output");
    const auto main=processor_->getMainBusNumOutputChannels();
    if(main<1||main>2){
        // Some Audio Units accept only their registered layout. Keep it when
        // its main bus is already usable, and request stereo/mono otherwise.
        layout.outputBuses.getReference(0)=juce::AudioChannelSet::stereo();
        if(!processor_->setBusesLayout(layout)){
            layout.outputBuses.getReference(0)=juce::AudioChannelSet::mono();
            processor_->setBusesLayout(layout);
        }
    }
    mainChannels_=processor_->getMainBusNumOutputChannels();
    channels_=std::max(processor_->getTotalNumOutputChannels(),processor_->getTotalNumInputChannels());
    if(mainChannels_<1||mainChannels_>2||channels_>32)
        throw std::runtime_error("The instrument needs a mono or stereo main output and at most 32 processing channels");
    notes_.reserve(maximumHeldNotes);
    midi_.ensureSize((maximumEvents+128)*16);
}
HostedInstrument::~HostedInstrument(){if(rate_)processor_->releaseResources();}
void HostedInstrument::prepare(double rate,int frames){
    if(rate_==rate&&frames_==frames)return;
    if(rate_)processor_->releaseResources();
    rate_=0;
    audio_.setSize(channels_,frames);
    processor_->setRateAndBufferSizeDetails(rate,frames);
    processor_->prepareToPlay(rate,frames);
    rate_=rate;frames_=frames;
    discard_=true;silent_=true;failed_=false;
}
PluginRack::PluginRack(Voices voices):voices_(std::move(voices)){events_.reserve(maximumEvents);}
bool PluginRack::assigned(std::uint32_t pchannel) const noexcept{return voices_.contains(pchannel);}
void PluginRack::prepare(double rate,int frames){
    for(const auto& [channel,voice]:voices_){(void)channel;voice->prepare(rate,frames);}
}
void PluginRack::enqueue(Event event) noexcept{
    if(events_.size()==events_.capacity()){overflow_=true;return;}
    event.order=events_.size();
    events_.push_back(event);
}
void PluginRack::message(engine::PerformanceMidiSource source,std::uint64_t frame,music::MidiMessage midi,bool,std::size_t id) noexcept{
    if(assigned(midi.channel))enqueue({frame,0,Kind::message,source,midi,id});
}
void PluginRack::reset(engine::PerformanceMidiSource source,std::uint64_t frame) noexcept{
    enqueue({frame,0,Kind::reset,source,{},SIZE_MAX});
}
void PluginRack::muteChannel(std::uint64_t frame,std::uint32_t channel) noexcept{
    if(assigned(channel))enqueue({frame,0,Kind::mute,{},{channel},SIZE_MAX});
}
void PluginRack::clear(HostedInstrument& voice,int offset) noexcept{
    send(voice.midi_,0xb0,64,0,offset);
    for(unsigned key=0;key<voice.keys_.size();++key)if(voice.keys_[key])
        send(voice.midi_,0x80,static_cast<std::uint8_t>(key),0,offset);
    send(voice.midi_,0xb0,120,0,offset);
    voice.notes_.clear();
    voice.keys_={};voice.sustained_=false;
}
void PluginRack::apply(HostedInstrument& voice,const Event& event,int offset) noexcept{
    const auto release=[&](auto note,std::uint8_t velocity){
        const auto pitch=note->pitch;
        if(--voice.keys_[pitch]==0)send(voice.midi_,0x80,pitch,velocity,offset);
        *note=voice.notes_.back();
        voice.notes_.pop_back();
    };
    if(event.kind==Kind::mute){clear(voice,offset);return;}
    if(event.kind==Kind::reset){
        for(std::size_t i=0;i<voice.notes_.size();){
            if(voice.notes_[i].source==event.source)release(voice.notes_.begin()+static_cast<std::ptrdiff_t>(i),0);
            else ++i;
        }
        if(voice.notes_.empty()&&voice.sustained_){send(voice.midi_,0xb0,64,0,offset);voice.sustained_=false;}
        return;
    }
    const auto m=event.midi;
    if(m.status==0x90&&m.data2){
        if(voice.notes_.size()==voice.notes_.capacity()){
            clear(voice,offset);failed_.store(true,std::memory_order_relaxed);return;
        }
        voice.silent_=false;
        if(!voice.keys_[m.data1]++)send(voice.midi_,0x90,m.data1,m.data2,offset);
        voice.notes_.push_back({event.source,event.id,m.data1});
    }else if(m.status==0x80||m.status==0x90){
        const auto found=std::find_if(voice.notes_.begin(),voice.notes_.end(),[&](const auto& note){
            return note.source==event.source&&(event.id==SIZE_MAX?note.pitch==m.data1:note.id==event.id);
        });
        if(found!=voice.notes_.end())release(found,m.data2);
    }else if(m.status==0xb0&&(m.data1==120||m.data1==123)){
        clear(voice,offset);
    }else if(m.status!=0xc0&&!(m.status==0xb0&&(m.data1==0||m.data1==32))){
        // A plugin's own saved preset defines its patch. DirectMusic bank and
        // program numbers still go to the hardware MIDI sink and SMF capture.
        if(m.status==0xb0&&m.data1==64)voice.sustained_=m.data2>=64;
        if(m.status==0xb0&&m.data1==121)voice.sustained_=false;
        send(voice.midi_,m.status,m.data1,m.data2,offset);
    }
}
void PluginRack::mix(float* left,float* right,int frames,std::uint64_t first,engine::OutputStatus* status) noexcept{
    std::sort(events_.begin(),events_.end(),[](const auto& a,const auto& b){
        return std::pair(a.frame,a.order)<std::pair(b.frame,b.order);
    });
    if(overflow_){failed_.store(true,std::memory_order_relaxed);events_.clear();}
    for(const auto& [channel,voice]:voices_){
        if(!voice->frames_||voice->failed_)continue;
        auto next=events_.begin();
        const auto blocked=status&&status->blocked(channel);
        for(int at=0;at<frames;){
            const auto count=std::min(voice->frames_,frames-at);
            const auto start=first+static_cast<std::uint64_t>(at);
            const auto end=start+static_cast<std::uint64_t>(count);
            voice->midi_.clear();
            if(voice->discard_||overflow_){clear(*voice,0);voice->discard_=false;voice->silent_=true;}
            for(;next!=events_.end()&&(next->frame<end||at+count==frames);++next){
                const auto& event=*next;
                if(event.kind==Kind::reset||event.midi.channel==channel){
                    const auto offset=event.frame<=start?0:static_cast<int>(std::min<std::uint64_t>(event.frame-start,count-1));
                    apply(*voice,event,offset);
                }
            }
            if(stopIdle_&&voice->notes_.empty()&&!voice->sustained_){
                clear(*voice,0);
                voice->silent_=true;
            }
            try{
                auto& buffer=voice->audio_;
                buffer.setSize(voice->channels_,count,false,false,true);
                buffer.clear();
                voice->processor_->processBlock(buffer,voice->midi_);
                if(!blocked&&!voice->silent_){
                    const auto* l=buffer.getReadPointer(0);
                    const auto* r=buffer.getReadPointer(voice->mainChannels_-1);
                    for(int i=0;i<count;++i){
                        const float a=std::isfinite(l[i])?l[i]:0,b=std::isfinite(r[i])?r[i]:0;
                        if(left)left[at+i]=std::clamp(left[at+i]+a,-1.0f,1.0f);
                        if(right)right[at+i]=std::clamp(right[at+i]+b,-1.0f,1.0f);
                        if(status&&(a!=0||b!=0)){status->add(channel,a,b);status->endFrame();}
                    }
                }
            }catch(...){failed_.store(true,std::memory_order_relaxed);voice->failed_=true;break;}
            at+=count;
        }
    }
    events_.clear();overflow_=false;stopIdle_=false;
}
void PluginRack::outputStopped() noexcept{
    for(const auto& [channel,voice]:voices_){(void)channel;voice->discard_=true;}
    events_.clear();overflow_=false;stopIdle_=false;
}
}
