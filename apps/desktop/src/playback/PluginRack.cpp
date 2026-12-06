#include "PluginRack.h"
#include <producer/engine/output_status.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace desktop {
using namespace producer;
namespace {
constexpr std::size_t maximumEvents=8192,maximumHeldNotes=1024;
constexpr std::size_t maximumStateBytes=16*1024*1024;
using Vst3Format = juce::VST3PluginFormatHeadless;
void send(juce::MidiBuffer& midi,std::uint8_t status,std::uint8_t a,std::uint8_t b,int offset) noexcept{
    const std::uint8_t bytes[]{status,a,b};
    midi.addEvent(bytes,status==0xc0||status==0xd0?2:3,offset);
}
}
PluginFormats makePluginFormats() {
    auto factory = std::make_shared<juce::AudioPluginFormatManager>();
    factory->addFormat(std::make_unique<Vst3Format>());
    factory->addFormat(std::make_unique<juce::AudioUnitPluginFormatHeadless>());
    return factory;
}

void scanInstalledInstruments(const PluginFormats& factory, std::vector<juce::PluginDescription>& choices) {
    choices.clear();
    for(auto* format:factory->getFormats()){
        const auto candidates=format->searchPathsForPlugins(format->getDefaultLocationsToSearch(),true,true);
        for(const auto& candidate:candidates){
            if(format->getName()=="AudioUnit"){
                // Registered AU identifiers already carry their type.
                // Loading an AUv3 to scan its metadata would block the message thread.
                if(candidate.startsWith("AudioUnit:Synths/aumu,")){
                    juce::PluginDescription description;
                    description.fileOrIdentifier=candidate;
                    description.pluginFormatName=format->getName();
                    description.name=format->getNameOfPluginFromIdentifier(candidate);
                    description.isInstrument=true;
                    choices.push_back(std::move(description));
                }
                continue;
            }
            juce::OwnedArray<juce::PluginDescription> found;
            format->findAllTypesForFile(found,candidate);
            for(const auto* item:found)if(item->isInstrument)
                if(std::none_of(choices.begin(),choices.end(),[item](const auto& prior){return prior.isDuplicateOf(*item);}))
                    choices.push_back(*item);
        }
    }
    std::sort(choices.begin(),choices.end(),[](const auto& a,const auto& b){
        const auto name=a.name.compareIgnoreCase(b.name);
        return name?name<0:a.pluginFormatName<b.pluginFormatName;
    });
}

formats::Bytes encodePluginAssignments(const PluginAssignments& assignments){
    if(assignments.empty())return {};
    juce::XmlElement root("PluginInstruments");
    root.setAttribute("version",1);
    for(const auto& [channel,entry]:assignments){
        auto* element=root.createNewChildElement("Assignment");
        element->setAttribute("pchannel",juce::String(channel));
        element->addChildElement(entry.description.createXml().release());
        if(entry.state.getSize()){
            auto* state=element->createNewChildElement("State");
            state->addTextElement(entry.state.toBase64Encoding());
        }
    }
    const auto text=root.toString(juce::XmlElement::TextFormat{}.singleLine()).toStdString();
    if(text.size()>maximumStateBytes)throw std::runtime_error("Plug-in state exceeds the Project size limit");
    return {text.begin(),text.end()};
}
PluginAssignments decodePluginAssignments(formats::ByteView bytes){
    PluginAssignments result;
    if(bytes.empty())return result;
    if(bytes.size()>maximumStateBytes)throw std::runtime_error("Plug-in state exceeds the Project size limit");
    const auto root=juce::parseXML(juce::String::fromUTF8(reinterpret_cast<const char*>(bytes.data()),static_cast<int>(bytes.size())));
    if(!root||!root->hasTagName("PluginInstruments")||root->getIntAttribute("version")!=1)
        throw std::runtime_error("Invalid Project plug-in assignments");
    for(const auto* element:root->getChildWithTagNameIterator("Assignment")){
        const auto number=element->getStringAttribute("pchannel");
        const auto channel=number.containsOnly("0123456789")&&number.isNotEmpty()?number.getLargeIntValue():-1;
        const auto* description=element->getChildByName("PLUGIN");
        PluginAssignment entry{};
        if(channel<0||channel>=0xfffffffcu||!description||!entry.description.loadFromXml(*description)||
            !entry.description.isInstrument||result.size()>=maximumPluginAssignments)
            throw std::runtime_error("Invalid Project plug-in assignment");
        entry.pchannel=static_cast<std::uint32_t>(channel);
        if(const auto* state=element->getChildByName("State"))
            if(!entry.state.fromBase64Encoding(state->getAllSubText()))
                throw std::runtime_error("Invalid Project plug-in state");
        if(!result.emplace(entry.pchannel,std::move(entry)).second)
            throw std::runtime_error("Duplicate plug-in PChannel");
    }
    return result;
}

void loadPluginVoice(const PluginFormats& factory,PluginAssignment assignment,double rate,int frames,bool offline,
                     PluginLoaded done,bool synchronous){
    auto description=assignment.description;
    if(description.pluginFormatName=="VST3"){
        const auto path=description.fileOrIdentifier;
        if(!juce::File::isAbsolutePath(path)||
            !Vst3Format{}.getDefaultLocationsToSearch().isFileInPath(juce::File(path),true)){
            done({},"The VST3 is outside the installed plug-in folders");
            return;
        }
    }
    if(description.pluginFormatName=="AudioUnit"&&!description.fileOrIdentifier.startsWith("AudioUnit:Synths/aumu,")){
        done({},"The Audio Unit instrument is not registered with macOS");
        return;
    }
    auto complete = [factory,assignment=std::move(assignment),offline,done=std::move(done)](auto instance,const auto& error) mutable{
            if(!instance){done({},error.toStdString());return;}
            std::shared_ptr<HostedInstrument> voice;
            try{
                voice=std::make_shared<HostedInstrument>(std::move(instance),offline);
                if(assignment.state.getSize())voice->processor().setStateInformation(assignment.state.getData(),
                    static_cast<int>(assignment.state.getSize()));
            }catch(const std::exception& e){done({},e.what());return;}
            catch(...){done({},"The instrument failed to initialise");return;}
            done(std::move(voice),{});
    };
    if (synchronous) {
        juce::String error;
        auto instance = factory->createPluginInstance(description, rate, frames, error);
        complete(std::move(instance), error);
    } else {
        factory->createPluginInstanceAsync(description, rate, frames, std::move(complete));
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
