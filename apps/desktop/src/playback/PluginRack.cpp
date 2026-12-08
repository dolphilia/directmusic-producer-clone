#include "PluginRack.h"
#include "Vst3MidiPorts.h"
#include <producer/engine/output_status.h>

#include <algorithm>
#include <charconv>
#include <cmath>
#include <set>
#include <stdexcept>
#include <thread>

namespace desktop {
using namespace producer;
namespace {
constexpr std::size_t maximumEvents=8192,maximumHeldNotes=1024;
constexpr std::size_t maximumStateBytes=16*1024*1024;
constexpr unsigned maximumOutputBusIndex=63;
constexpr std::string_view halionLoaderName="Producer Preset Loader.Producer Program Request";
// Restoring a HALion Multi can leave a small signal even during a long rest.
constexpr float halionQuietPeak=0.0001f;
constexpr auto sonicRestSilence=std::chrono::milliseconds(50);
constexpr auto sonicRestLoad=sonicProgramLead+sonicProgramReissueLead;
using Vst3Format = juce::VST3PluginFormatHeadless;

bool isHalion7(const juce::PluginDescription& description){
    return description.name=="HALion 7"&&supportsSharedPluginChannels(description);
}
std::uint32_t unsignedAttribute(const juce::XmlElement& element,const char* name,std::uint32_t limit){
    const auto text=element.getStringAttribute(name).toStdString();
    std::uint32_t value{};
    const auto [end,error]=std::from_chars(text.data(),text.data()+text.size(),value);
    if(error!=std::errc{}||end!=text.data()+text.size()||value>limit)
        throw std::runtime_error("Invalid Project plug-in channel");
    return value;
}

void validatePluginChannels(const PluginAssignments& assignments){
    std::set<std::uint32_t> seen;
    for(const auto& [key,entry]:assignments){
        const bool isDefault=key==defaultPluginKey;
        if(isDefault){
            if(entry.pchannel!=key||!supportsSharedPluginChannels(entry.description)||!entry.sharedChannels||
                *entry.sharedChannels!=defaultPluginChannels({}))
                throw std::runtime_error("Invalid Project default instrument");
            if(!isHalion7(entry.description)&&(!entry.preparedHalionPrograms[9].empty()||
                std::ranges::any_of(std::span(entry.preparedHalionPrograms).subspan(16),
                    [](const auto& program){return !program.empty();})))
                throw std::runtime_error("Invalid Project HALion 7 settings");
            std::set<std::pair<std::uint32_t,std::uint8_t>> controls;
            for(const auto& route:entry.automation){
                if(route.pchannel>=entry.sharedChannels->size()||route.controller<music::firstAssignableController||
                    route.controller>music::lastAssignableController||route.name.empty()||route.name.size()>512||
                    route.name==halionLoaderName||route.parameterId.empty()||route.parameterId.size()>32||
                    !controls.emplace(route.pchannel,route.controller).second)
                    throw std::runtime_error("Invalid or duplicate HALion automation route");
            }
            std::set<unsigned> buses;
            if(entry.outputs)for(const auto& bus:*entry.outputs)
                if(bus.index>maximumOutputBusIndex||bus.name.empty()||bus.name.size()>512||bus.label.size()>160||
                    (!bus.monitor&&!bus.exportWave&&bus.label.empty())||!buses.insert(bus.index).second)
                    throw std::runtime_error("Invalid or duplicate HALion audio output");
        }else if(entry.pchannel!=key||key>maximumPluginPChannel||!entry.description.isInstrument||!entry.automation.empty()||entry.outputs||
            (entry.sharedChannels&&(!supportsSharedPluginChannels(entry.description)||entry.sharedChannels->front()!=key)))
            throw std::runtime_error("Invalid Project plug-in assignment");
        if(!entry.programs.empty()&&(!entry.sharedChannels||!supportsSonicGmSounds(entry.description)))
            throw std::runtime_error("GM sound names require a shared HALion Sonic");
        std::set<juce::String> programNames;
        for(const auto& [program,name]:entry.programs){
            if(program>127||name!=name.trim()||name.isEmpty()||name.length()>160||
                !programNames.insert(name.toLowerCase()).second)
                throw std::runtime_error("GM sound names and numbers must be unique");
        }
        if(isDefault)continue;
        for(const auto channel:pluginChannels(entry))
            if(channel&&(*channel>maximumPluginPChannel||!seen.insert(*channel).second))
                throw std::runtime_error("A PChannel can be assigned to only one plug-in input");
    }
}

bool decodeState(const juce::XmlElement& element,juce::MemoryBlock& state){
    const auto text=element.getAllSubText().trim().toStdString();
    const auto separator=text.find('.');
    if(separator==std::string::npos)return false;
    std::size_t length{};
    const auto [end,error]=std::from_chars(text.data(),text.data()+separator,length);
    if(error!=std::errc{}||end!=text.data()+separator||length>maximumStateBytes)return false;
    const auto data=std::string_view(text).substr(separator+1);
    return data.size()==(length*8+5)/6&&
        data.find_first_not_of(".ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+")==std::string_view::npos&&
        state.fromBase64Encoding(juce::String(text));
}
}

bool supportsSharedPluginChannels(const juce::PluginDescription& description){
    return description.isInstrument&&description.pluginFormatName=="VST3"&&
        (description.name=="HALion Sonic"||description.name=="HALion 7")&&
        description.manufacturerName.startsWithIgnoreCase("Steinberg");
}

bool supportsSonicGmSounds(const juce::PluginDescription& description){
    return description.name=="HALion Sonic"&&supportsSharedPluginChannels(description);
}
std::array<std::uint8_t,16> halionAutomationComponent(HalionProduct product) noexcept{
    // The component FUIDs in Steinberg's VST3 preset headers, stored in their byte order.
    if(product==HalionProduct::sonic)
        return {0x80,0x70,0x62,0x8d,0x8a,0x89,0x47,0x13,0xa7,0xff,0x69,0xe8,0x95,0x07,0xda,0xea};
    return {0x3b,0x63,0xd7,0x41,0x30,0xb3,0x4a,0xe3,0x97,0xaf,0x92,0xa9,0x65,0x91,0x37,0xd5};
}

PluginChannels pluginChannels(const PluginAssignment& entry){
    return entry.sharedChannels.value_or(PluginChannels{entry.pchannel});
}

PluginChannels defaultPluginChannels(const PluginAssignments& assignments){
    PluginChannels result;
    for(std::size_t channel=0;channel<result.size();++channel)result[channel]=static_cast<std::uint32_t>(channel);
    for(const auto& [key,entry]:assignments){
        if(key==defaultPluginKey)continue;
        for(const auto channel:pluginChannels(entry))
            if(channel&&*channel<result.size())result[*channel].reset();
    }
    return result;
}

PluginFormats makePluginFormats() {
    auto factory = std::make_shared<juce::AudioPluginFormatManager>();
    factory->addFormat(std::make_unique<Vst3Format>());
    factory->addFormat(std::make_unique<juce::AudioUnitPluginFormatHeadless>());
    return factory;
}

const char* halionPluginName(HalionProduct product) noexcept {
    return product==HalionProduct::sonic?"HALion Sonic":"HALion 7";
}

juce::PluginDescription findHalionPlugin(const PluginFormats& factory,HalionProduct product){
    const juce::String name=halionPluginName(product);
    for(auto* format:factory->getFormats()){
        if(format->getName()!="VST3")continue;
        for(const auto& path:format->searchPathsForPlugins(format->getDefaultLocationsToSearch(),true,true)){
            if(!juce::File(path).getFileName().equalsIgnoreCase(name+".vst3"))continue;
            juce::OwnedArray<juce::PluginDescription> types;
            format->findAllTypesForFile(types,path);
            for(const auto* type:types)if(type->name==name&&supportsSharedPluginChannels(*type))return *type;
        }
    }
    throw std::runtime_error(name.toStdString()+" VST3 is unavailable. Install the plug-in or choose a different default synthesizer.");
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
    const auto hasDefault=assignments.contains(defaultPluginKey);
    if(assignments.size()-hasDefault>maximumPluginAssignments)throw std::runtime_error("Too many Project plug-in instruments");
    validatePluginChannels(assignments);
    juce::XmlElement root("PluginInstruments");
    root.setAttribute("version",hasDefault?(assignments.at(defaultPluginKey).outputs?4:3):std::ranges::any_of(assignments,[](const auto& item){
        return item.second.sharedChannels.has_value();
    })?2:1);
    for(const auto& [channel,entry]:assignments){
        auto* element=root.createNewChildElement("Assignment");
        element->setAttribute("pchannel",juce::String(channel));
        element->addChildElement(entry.description.createXml().release());
        if(entry.sharedChannels){
            auto* routes=element->createNewChildElement("Routes");
            if(entry.multiName.isNotEmpty())routes->setAttribute("multi",entry.multiName);
            for(std::size_t midiChannel=0;midiChannel<entry.sharedChannels->size();++midiChannel){
                if(const auto pchannel=(*entry.sharedChannels)[midiChannel]){
                    auto* route=routes->createNewChildElement("Route");
                    route->setAttribute("channel",static_cast<int>(midiChannel)+1);
                    route->setAttribute("pchannel",juce::String(*pchannel));
                }
            }
        }
        if(!entry.programs.empty()){
            auto* programs=element->createNewChildElement("GmSounds");
            for(const auto& [number,name]:entry.programs){
                auto* program=programs->createNewChildElement("Sound");
                program->setAttribute("number",static_cast<int>(number)+1);
                program->setAttribute("name",name);
            }
        }
        if(channel==defaultPluginKey){
            for(std::size_t midi=0;midi<entry.preparedHalionPrograms.size();++midi){
                const auto& location=entry.preparedHalionPrograms[midi];
                if(location.empty())continue;
                auto* prepared=element->createNewChildElement(midi<16?"PreparedProgram":"PreparedPortBProgram");
                prepared->setAttribute("channel",static_cast<int>(midi%16+1));
                prepared->setAttribute("location",juce::String::fromUTF8(location.c_str()));
            }
            if(supportsSonicGmSounds(entry.description)&&!entry.state.isEmpty())
                for(std::size_t midi=0;midi<entry.preparedSonicGmSounds.size();++midi){
                    const auto& sound=entry.preparedSonicGmSounds[midi];
                    if(!sound||midi==9)continue;
                    auto* prepared=element->createNewChildElement("PreparedSonicGmSound");
                    prepared->setAttribute("channel",static_cast<int>(midi)+1);
                    prepared->setAttribute("pchannel",juce::String(sound->pchannel));
                    prepared->setAttribute("number",static_cast<int>(sound->program)+1);
                    prepared->setAttribute("name",sound->name);
                }
            for(const auto& route:entry.automation){
                auto* automation=element->createNewChildElement("AutomationRoute");
                automation->setAttribute("pchannel",static_cast<int>(route.pchannel));
                automation->setAttribute("cc",static_cast<int>(route.controller));
                automation->setAttribute("id",juce::String(route.parameterId));
                automation->setAttribute("name",juce::String(route.name));
            }
        }
        if(entry.outputs){
            auto* outputs=element->createNewChildElement("Outputs");
            for(const auto& item:*entry.outputs){
                auto* bus=outputs->createNewChildElement("Bus");
                bus->setAttribute("index",static_cast<int>(item.index));
                bus->setAttribute("name",juce::String(item.name));
                bus->setAttribute("label",juce::String(item.label));
                bus->setAttribute("monitor",static_cast<int>(item.monitor));
                bus->setAttribute("export",static_cast<int>(item.exportWave));
            }
        }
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
    if(!root||!root->hasTagName("PluginInstruments"))
        throw std::runtime_error("Invalid Project plug-in assignments");
    const auto version=unsignedAttribute(*root,"version",4);
    if(version==0)throw std::runtime_error("Invalid Project plug-in assignments");
    for(const auto* element:root->getChildWithTagNameIterator("Assignment")){
        const auto* description=element->getChildByName("PLUGIN");
        PluginAssignment entry{};
        if(!description||!entry.description.loadFromXml(*description)||result.size()>maximumPluginAssignments)
            throw std::runtime_error("Invalid Project plug-in assignment");
        entry.pchannel=unsignedAttribute(*element,"pchannel",version>=3?defaultPluginKey:maximumPluginPChannel);
        if(const auto* routes=element->getChildByName("Routes")){
            if(version<2)throw std::runtime_error("Invalid Project plug-in routing version");
            entry.sharedChannels.emplace();
            entry.multiName=routes->getStringAttribute("multi");
            for(const auto* route:routes->getChildWithTagNameIterator("Route")){
                const auto midiChannel=unsignedAttribute(*route,"channel",16);
                if(midiChannel==0||(*entry.sharedChannels)[midiChannel-1])
                    throw std::runtime_error("Invalid or duplicate plug-in MIDI channel");
                (*entry.sharedChannels)[midiChannel-1]=unsignedAttribute(*route,"pchannel",maximumPluginPChannel);
            }
        }
        if(const auto* programs=element->getChildByName("GmSounds")){
            for(const auto* program:programs->getChildWithTagNameIterator("Sound")){
                const auto number=unsignedAttribute(*program,"number",128);
                if(number==0||!entry.programs.emplace(static_cast<std::uint8_t>(number-1),
                        program->getStringAttribute("name")).second)
                    throw std::runtime_error("Invalid or duplicate GM sound number");
            }
        }
        const auto readPrepared=[&](const char* tag,std::size_t port){
            for(const auto* prepared:element->getChildWithTagNameIterator(tag)){
                const auto midi=unsignedAttribute(*prepared,"channel",16);
                auto path=prepared->getStringAttribute("location").toStdString();
                if(entry.pchannel!=defaultPluginKey||midi==0||(port==1&&midi==1)||path.empty()||path.size()>=16384)
                    throw std::runtime_error("Invalid prepared HALion Program");
                auto& stored=entry.preparedHalionPrograms[port*16+midi-1];
                if(!stored.empty())throw std::runtime_error("Duplicate prepared HALion Program");
                stored=std::move(path);
            }
        };
        readPrepared("PreparedProgram",0);
        readPrepared("PreparedPortBProgram",1);
        for(const auto* automation:element->getChildWithTagNameIterator("AutomationRoute"))
            entry.automation.push_back({unsignedAttribute(*automation,"pchannel",15),
                static_cast<std::uint8_t>(unsignedAttribute(*automation,"cc",music::lastAssignableController)),
                automation->getStringAttribute("id").toStdString(),automation->getStringAttribute("name").toStdString()});
        for(const auto* outputs:element->getChildWithTagNameIterator("Outputs")){
            if(version<4||entry.outputs)
                throw std::runtime_error("Invalid Project plug-in output version");
            entry.outputs.emplace();
            for(const auto* bus:outputs->getChildWithTagNameIterator("Bus"))
                entry.outputs->push_back({unsignedAttribute(*bus,"index",maximumOutputBusIndex),
                    bus->getStringAttribute("name").toStdString(),bus->getStringAttribute("label").toStdString(),
                    unsignedAttribute(*bus,"monitor",1)!=0,unsignedAttribute(*bus,"export",1)!=0});
        }
        if(const auto* state=element->getChildByName("State"))
            if(!decodeState(*state,entry.state))
                throw std::runtime_error("Invalid Project plug-in state");
        // Optional preparation hints. An older Project, or a hint that no
        // longer matches its registration, still loads through normal MIDI.
        if(entry.pchannel==defaultPluginKey&&supportsSonicGmSounds(entry.description)&&!entry.state.isEmpty()){
            std::bitset<16> seen;
            for(const auto* hint:element->getChildWithTagNameIterator("PreparedSonicGmSound")){
                const auto slot=hint->getIntAttribute("channel");
                const auto channel=hint->getIntAttribute("pchannel",-1);
                const auto number=hint->getIntAttribute("number");
                if(slot<1||slot>16||slot==10||channel<0||channel>=16||number<1||number>128)continue;
                const auto midi=static_cast<std::size_t>(slot-1);
                auto& prepared=entry.preparedSonicGmSounds[midi];
                if(seen.test(midi)){prepared.reset();continue;}
                seen.set(midi);
                const auto program=static_cast<std::uint8_t>(number-1);
                const auto name=entry.programs.find(program);
                if(name!=entry.programs.end()&&name->second==hint->getStringAttribute("name"))
                    prepared=PreparedSonicGmSound{static_cast<std::uint32_t>(channel),program,name->second};
            }
        }
        if(!result.emplace(entry.pchannel,std::move(entry)).second)
            throw std::runtime_error("Duplicate plug-in PChannel");
    }
    if(result.size()-result.contains(defaultPluginKey)>maximumPluginAssignments)
        throw std::runtime_error("Too many Project plug-in instruments");
    validatePluginChannels(result);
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
                voice=std::make_shared<HostedInstrument>(std::move(instance),offline,assignment.sharedChannels.has_value());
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

HostedInstrument::HostedInstrument(std::unique_ptr<juce::AudioPluginInstance> processor,bool offline,bool shared)
    :processor_(std::move(processor)),midiChannels_(shared?16:1){
    processor_->setNonRealtime(offline);
    auto layout=processor_->getBusesLayout();
    if(layout.outputBuses.isEmpty())throw std::runtime_error("The instrument has no audio output");
    const auto description=processor_->getPluginDescription();
    const auto fullHalion=isHalion7(description);
    if(fullHalion&&shared)midiChannels_.resize(32);
    const auto main=processor_->getMainBusNumOutputChannels();
    if(fullHalion){
        // HALion 7 writes to auxiliary output buffers during processBlock.
        // Supply its full layout and mix only the main bus.
        layout.outputBuses.set(0,juce::AudioChannelSet::stereo());
        for(int bus=1;bus<layout.outputBuses.size();++bus)
            layout.outputBuses.set(bus,processor_->getBus(false,bus)->getLastEnabledLayout());
        if(!processor_->setBusesLayout(layout))
            throw std::runtime_error("HALion 7 did not accept its full output layout");
    }else if(main<1||main>2){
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
    const int channelLimit=fullHalion?32*2+6:32;
    if(mainChannels_<1||mainChannels_>2||channels_>channelLimit)
        throw std::runtime_error("The instrument's output layout exceeds the host's supported channel count");
    if(shared&&supportsSharedPluginChannels(description))
        for(int index=0;index<processor_->getBusCount(false);++index){
            const auto* bus=processor_->getBus(false,index);
            if(bus->getCurrentLayout()!=juce::AudioChannelSet::stereo())continue;
            stereoOutputs_.push_back({static_cast<unsigned>(index),bus->getName().toStdString(),
                bus->getChannelIndexInProcessBlockBuffer(0),bus->getChannelIndexInProcessBlockBuffer(1)});
        }
    if(shared){
        for(std::size_t channel=0;channel<programParameters_.size();++channel){
            const auto title="S"+juce::String(static_cast<int>(channel)+1)+" Program Change";
            for(auto* parameter:processor_->getParameters()){
                if(parameter->getName(160)==title){
                    programParameters_[channel]=parameter;
                    break;
                }
            }
        }
    }
    for(auto& channel:midiChannels_)channel.notes.reserve(maximumHeldNotes);
    midi_.ensureSize((maximumEvents+midiChannels_.size()*130)*16);
    if(midiChannels_.size()>16)midiPortB_.ensureSize((maximumEvents+16*130)*16);
    observesParameterInfo_=shared&&supportsSharedPluginChannels(description);
    nativeNoteEvents_=observesParameterInfo_&&processor_->getVST3Client()!=nullptr;
    if(nativeNoteEvents_)nativeNotes_.reserve(maximumEvents+midiChannels_.size()*(maximumHeldNotes+1));
    if(observesParameterInfo_){
        parameterPoints_.reserve(maximumEvents);
        processor_->addListener(this);
    }
}
HostedInstrument::~HostedInstrument(){
    if(observesParameterInfo_)processor_->removeListener(this);
    if(rate_)processor_->releaseResources();
}
void HostedInstrument::audioProcessorChanged(juce::AudioProcessor*,const ChangeDetails& details){
    if(details.parameterInfoChanged)parameterRevision_.fetch_add(1,std::memory_order_release);
    if(details.nonParameterStateChanged)nonParameterStateRevision_.fetch_add(1,std::memory_order_release);
}
void HostedInstrument::prepare(double rate,int frames){
    if(rate_==rate&&frames_==frames)return;
    if(rate_)processor_->releaseResources();
    rate_=0;
    audio_.setSize(channels_,frames);
    processor_->setRateAndBufferSizeDetails(rate,frames);
    const juce::ScopedValueSetter noteCapacity(vst3NoteEventCapacity,static_cast<int>(nativeNotes_.capacity()));
    processor_->prepareToPlay(rate,frames);
    rate_=rate;frames_=frames;
    discard_=true;silent_=true;failed_=false;
}
void HostedInstrument::warmUpBlock(){
    constexpr int frames=256;
    serviceProgramPreparation();
    audio_.setSize(channels_,std::min(frames_,frames),false,false,true);
    audio_.clear();midi_.clear();
    processor_->processBlock(audio_,midi_);
}

void HostedInstrument::send(std::uint8_t slot,std::uint8_t status,std::uint8_t a,std::uint8_t b,int offset) noexcept{
    if(nativeNoteEvents_&&(status==0x90||status==0x80)){
        auto& id=midiChannels_[slot].groupedNoteIds[a];
        const bool on=status==0x90&&b!=0;
        if(on&&!id)id=allocateNoteId();
        sendNative({offset,id?id:-1,slot,a,b,on?Vst3NoteEvent::Kind::on:Vst3NoteEvent::Kind::off});
        if(!on)id=0;
        return;
    }
    auto& midi=slot>=16?midiPortB_:midi_;
    const std::uint8_t bytes[]{static_cast<std::uint8_t>(status|(slot%16)),a,b};
    midi.addEvent(bytes,status==0xc0||status==0xd0?2:3,offset);
}
std::int32_t HostedInstrument::allocateNoteId() noexcept {
    if(nextNativeNoteId_==INT32_MAX)nextNativeNoteId_=0;
    return ++nextNativeNoteId_;
}
void HostedInstrument::sendNative(Vst3NoteEvent event) noexcept {
    if(nativeNotes_.size()==nativeNotes_.capacity()){
        failed_=true;
        return;
    }
    event.order=nativeNotes_.size();
    nativeNotes_.push_back(event);
}

void HostedInstrument::process(juce::AudioBuffer<float>& buffer){
    serviceProgramPreparation();
    if(!std::ranges::is_sorted(nativeNotes_,{},&Vst3NoteEvent::offset))
        std::ranges::sort(nativeNotes_,{},[](const auto& event){return std::pair{event.offset,event.order};});
    const juce::ScopedValueSetter port(vst3PortBInput,Vst3PortBInput{&midi_,midiPortB_.isEmpty()&&nativeNotes_.empty()?nullptr:&midiPortB_,nativeNotes_});
    const juce::ScopedValueSetter automation(vst3ParameterInput,Vst3ParameterInput{&midi_,parameterPoints_,&failed_});
    processor_->processBlock(buffer,midi_);
}

bool HostedInstrument::selectProgram(std::size_t midiChannel,std::uint8_t program) noexcept{
    if(midiChannel>=programParameters_.size()||midiChannel==9||
        !programParameters_[midiChannel]||selectedPrograms_[midiChannel]==program)return false;
    deferredPrograms_[midiChannel].reset();
    auto* parameter=programParameters_[midiChannel];
    const auto value=static_cast<float>(program)/127.0f;
    // Sonic can restore one sound while reporting the default parameter value.
    // A write of that same value may leave the restored sound unchanged.
    savablePrograms_.set(midiChannel,parameter->getValue()!=value);
    parameter->setValue(value);
    selectedPrograms_[midiChannel]=program;
    programChanges_[midiChannel]=std::chrono::steady_clock::now();
    return true;
}

std::chrono::steady_clock::time_point HostedInstrument::prepareProgram(std::size_t midiChannel,std::uint8_t program) noexcept{
    if(midiChannel>=programParameters_.size()||midiChannel==9||!programParameters_[midiChannel])return {};
    auto& deferred=deferredPrograms_[midiChannel];
    const auto now=std::chrono::steady_clock::now();
    if(deferred&&deferred->program==program)return programReadyAt(midiChannel,now);
    deferred.reset();
    if(savableProgram(midiChannel)!=program){
        auto* parameter=programParameters_[midiChannel];
        const auto previous=selectedProgram(midiChannel);
        forgetSelectedProgram(midiChannel);
        if(parameter->getValue()==static_cast<float>(program)/127.0f){
            // Sonic can restore a sound independently of its Program Change value.
            // Let it process a distinct value before requesting that value again.
            const auto alternate=previous&&*previous!=program?*previous:(program==0?1:0);
            parameter->setValue(static_cast<float>(alternate)/127.0f);
            deferred=DeferredProgram{program,{}};
        }else selectProgram(midiChannel,program);
    }
    return programReadyAt(midiChannel,now);
}

std::chrono::steady_clock::time_point HostedInstrument::programReadyAt(std::size_t midiChannel,
        std::chrono::steady_clock::time_point now) const noexcept{
    if(const auto& deferred=deferredPrograms_[midiChannel]){
        const auto sendAfter=deferred->sendAfter==std::chrono::steady_clock::time_point{}
            ?now+sonicProgramReissueLead:std::max(now,deferred->sendAfter);
        return sendAfter+sonicProgramLead;
    }
    const auto changed=programChanges_[midiChannel];
    return changed==std::chrono::steady_clock::time_point{}?changed:changed+sonicProgramLead;
}

std::chrono::steady_clock::time_point HostedInstrument::programPreparationReadyAt() const noexcept{
    const auto now=std::chrono::steady_clock::now();
    auto readyAt=std::chrono::steady_clock::time_point{};
    for(std::size_t midi=0;midi<deferredPrograms_.size();++midi)
        readyAt=std::max(readyAt,programReadyAt(midi,now));
    return readyAt;
}

void HostedInstrument::serviceProgramPreparation() noexcept{
    for(std::size_t midi=0;midi<deferredPrograms_.size();++midi){
        auto& deferred=deferredPrograms_[midi];
        if(!deferred)continue;
        const auto now=std::chrono::steady_clock::now();
        if(deferred->sendAfter==std::chrono::steady_clock::time_point{})
            deferred->sendAfter=now+sonicProgramReissueLead;
        else if(now>=deferred->sendAfter)
            selectProgram(midi,deferred->program);
    }
}

void HostedInstrument::restoreSelectedProgram(std::size_t midiChannel,std::uint8_t program) noexcept{
    if(midiChannel<programParameters_.size()&&midiChannel!=9&&programParameters_[midiChannel]){
        deferredPrograms_[midiChannel].reset();
        selectedPrograms_[midiChannel]=program;
        programChanges_[midiChannel]={};
        savablePrograms_.set(midiChannel);
    }
}

std::optional<std::uint8_t> HostedInstrument::selectedProgram(std::size_t midiChannel) const noexcept{
    return midiChannel<selectedPrograms_.size()?selectedPrograms_[midiChannel]:std::nullopt;
}

std::optional<std::uint8_t> HostedInstrument::savableProgram(std::size_t midiChannel) const noexcept{
    return midiChannel<selectedPrograms_.size()&&savablePrograms_[midiChannel]?selectedPrograms_[midiChannel]:std::nullopt;
}

void HostedInstrument::forgetSelectedProgram(std::size_t midiChannel) noexcept{
    if(midiChannel<selectedPrograms_.size()){
        selectedPrograms_[midiChannel].reset();
        programChanges_[midiChannel]={};
        savablePrograms_.reset(midiChannel);
        deferredPrograms_[midiChannel].reset();
    }
}

std::chrono::steady_clock::time_point HostedInstrument::programChangedAt(std::size_t midiChannel) const noexcept{
    return programChanges_[midiChannel];
}

HalionSlotReload::~HalionSlotReload(){
    if(directory.empty())return;
    std::error_code ignored;
    std::filesystem::remove_all(directory,ignored);
}

juce::AudioProcessorParameter* findHalionProgramLoader(juce::AudioPluginInstance& instrument){
    const juce::ScopedValueSetter titles(readCurrentVst3ParameterTitles,true);
    for(auto* parameter:instrument.getParameters())
        if(parameter->getName(160)==juce::String(halionLoaderName.data()))return parameter;
    return nullptr;
}

juce::HostedAudioProcessorParameter* findHalionAutomation(juce::AudioPluginInstance& instrument,
        std::string_view name,std::string_view id){
    if(name.empty()||name==halionLoaderName)return nullptr;
    const juce::String title=juce::String::fromUTF8(name.data(),static_cast<int>(name.size()));
    const auto parameterId=id.empty()?juce::String{}:juce::String::fromUTF8(id.data(),static_cast<int>(id.size()));
    const juce::ScopedValueSetter titles(readCurrentVst3ParameterTitles,true);
    juce::HostedAudioProcessorParameter* found=nullptr;
    for(auto* parameter:instrument.getParameters()){
        auto* hosted=dynamic_cast<juce::HostedAudioProcessorParameter*>(parameter);
        if(!hosted||(!id.empty()&&hosted->getParameterID()!=parameterId)||hosted->getName(160)!=title||
            !hosted->isAutomatable())continue;
        if(found)return nullptr;
        found=hosted;
    }
    return found;
}

PluginRack::PluginRack(const Voices& voices,const PluginAssignments& assignments,std::span<const HalionSlot> alternateSlots,
        std::span<const HalionSlot> reusedSlots,std::vector<std::shared_ptr<HalionSlotReload>> reloads,std::string scoreKey,
        std::vector<HalionSlot> unavailablePrograms,bool offlineExport,std::vector<SonicRest> sonicRests)
    :offlineExport_(offlineExport),reloads_(std::move(reloads)),unavailablePrograms_(std::move(unavailablePrograms)),
        scoreKey_(std::move(scoreKey)),sonicRests_(std::move(sonicRests)){
    std::ranges::sort(sonicRests_,{},[](const auto& window){return std::pair{window.slot,window.begin};});
    events_.reserve(maximumEvents);
    instruments_.reserve(voices.size());
    for(const auto& [key,voice]:voices){
        const auto& assignment=assignments.at(key);
        const bool isDefault=key==defaultPluginKey;
        const auto channels=isDefault?defaultPluginChannels(assignments):pluginChannels(assignment);
        for(std::uint8_t midiChannel=0;midiChannel<channels.size();++midiChannel)
            if(const auto pchannel=channels[midiChannel])
                routes_.emplace(*pchannel,Route{instruments_.size(),midiChannel});
        auto& instrument=instruments_.emplace_back(Instrument{voice,{}, {},assignment.sharedChannels.has_value(),isDefault,{}});
        std::copy(channels.begin(),channels.end(),instrument.channels.begin());
        if(!isDefault||!assignment.outputs)instrument.monitors.emplace_back(0,voice->mainChannels_-1);
        else {
            bool missingMonitor=false;
            for(const auto& route:*assignment.outputs){
                const auto bus=std::ranges::find_if(voice->stereoOutputs_,[&](const auto& current){
                    return current.index==route.index&&current.name==route.name;
                });
                if(bus==voice->stereoOutputs_.end()){
                    missingOutputBuses_=true;
                    missingMonitor|=route.monitor;
                    missingExportBuses_|=route.exportWave;
                    continue;
                }
                if(route.monitor)instrument.monitors.emplace_back(bus->left,bus->right);
                if(route.exportWave){
                    instrument.captures.push_back(&*bus);
                    exportBuses_.push_back({route.index,route.label.empty()?route.name:route.label});
                }
            }
            if(missingMonitor&&instrument.monitors.empty())instrument.monitors.emplace_back(0,voice->mainChannels_-1);
        }
        if(isDefault&&supportsSonicGmSounds(assignment.description))
            for(std::size_t midi=0;midi<channels.size();++midi)
                instrument.sonicLocalPrograms.set(midi,!assignment.preparedHalionPrograms[midi].empty());
        if(isDefault)for(const auto& route:alternateSlots){
            const bool sonic=supportsSonicGmSounds(assignment.description);
            if(route.slot>=voice->midiChannels_.size()||route.pchannel>=channels.size()||
                !channels[route.pchannel]||!route.program||instrument.programsBySlot[route.slot]||
                (sonic?(route.slot>=16||route.slot==9||route.pchannel==9||route.slot==route.pchannel||
                        instrument.sonicLocalPrograms[route.slot]||
                        std::ranges::any_of(alternateSlots,[&](const auto& other){return other.pchannel==route.slot;}))
                    :route.slot<16))
                throw std::runtime_error("Invalid alternate HALion slot");
            if(sonic){
                if(const auto displaced=channels[route.slot])routes_.erase(*displaced);
                instrument.sonicAlternateSlots.set(route.slot);
            }
            instrument.channels[route.slot]=route.pchannel;
            instrument.programsBySlot[route.slot]=route.program;
        }
        if(isDefault&&!reloads_.empty()){
            for(const auto& route:reusedSlots){
                if(route.slot>=16||instrument.channels[route.slot]!=route.pchannel||!route.program||reusedSlots_[route.slot])
                    throw std::runtime_error("Invalid reusable HALion slot");
                instrument.programsBySlot[route.slot]=route.program;
                reusedSlots_.set(route.slot);
            }
            reloadParameter_=findHalionProgramLoader(voice->processor());
            if(!reloadParameter_)throw std::runtime_error("The current HALion Multi lacks the Program loader");
        }
        if(isDefault){
            nativeAutomationComponent_=halionAutomationComponent(
                supportsSonicGmSounds(assignment.description)?HalionProduct::sonic:HalionProduct::full);
            nativeAutomationInstrument_=instruments_.size()-1;
            automationVoice_=voice;
            for(const auto& route:assignment.automation)
                automation_.try_emplace(std::pair{route.pchannel,route.controller},std::make_unique<AutomationTarget>(route));
        }
        for(const auto& [number,name]:assignment.programs){
            (void)name;
            instrument.programs.set(number);
        }
    }
    refreshAutomation();
}
PluginRack::PluginRack(std::shared_ptr<HostedInstrument> voice,std::uint8_t auditionSlot):offlineExport_(false){
    if(!voice||auditionSlot>=voice->midiChannels_.size())throw std::invalid_argument("Invalid audition Slot");
    events_.reserve(maximumEvents);
    auto& instrument=instruments_.emplace_back(Instrument{voice,{}, {},true,false,{}});
    instrument.channels[auditionSlot]=0;
    routes_.emplace(0,Route{0,auditionSlot});
    for(const auto& bus:voice->stereoOutputs_)instrument.monitors.emplace_back(bus.left,bus.right);
    if(instrument.monitors.empty())instrument.monitors.emplace_back(0,voice->mainChannels_-1);
}
bool PluginRack::assigned(std::uint32_t pchannel) const noexcept{return routes_.contains(pchannel);}
bool PluginRack::overridesAuthoredInstrument(std::uint32_t pchannel) const noexcept{
    const auto route=routes_.find(pchannel);
    return route!=routes_.end()&&!instruments_[route->second.instrument].defaultSynthesizer;
}
bool PluginRack::needsRealtimeExport() const noexcept{
    return !reloads_.empty()||std::ranges::any_of(instruments_,[](const auto& instrument){return instrument.programs.any();});
}
std::string_view PluginRack::exportBusIssue() const noexcept{
    if(missingExportBuses_)return "A saved HALion WAV output is unavailable. Check the bus assignments.";
    return {};
}
std::string_view PluginRack::failureReason() const noexcept{
    if(mismatchedAutomation_.load(std::memory_order_relaxed))
        return "A HALion automation target no longer matches the saved name and parameter ID. Check its assignment.";
    if(late_.load(std::memory_order_relaxed))
        return "A HALion Band Program was unavailable at its first note. Check the pause before the Band change.";
    return {};
}
void PluginRack::refreshAutomation(){
    if(!automationVoice_)return;
    if(parameterNameReaders_.load()==0)retiredParameterNames_.clear();
    const auto revision=automationVoice_->parameterRevision_.load(std::memory_order_acquire);
    if(verifiedAutomationRevision_.load(std::memory_order_relaxed)==revision)return;
    for(const auto& [input,binding]:automation_){
        (void)input;
        binding->parameter.store(findHalionAutomation(automationVoice_->processor(),binding->route.name,binding->route.parameterId),
            std::memory_order_release);
    }
    auto names=std::make_unique<NativeParameterNames>();
    names->revision=revision;
    const juce::ScopedValueSetter titles(readCurrentVst3ParameterTitles,true);
    for(const auto* parameter:automationVoice_->processor().getParameters()){
        const auto* hosted=dynamic_cast<const juce::HostedAudioProcessorParameter*>(parameter);
        if(!hosted||!hosted->isAutomatable())continue;
        const auto id=hosted->getParameterID().toStdString();
        std::uint32_t value=0;
        const auto [end,error]=std::from_chars(id.data(),id.data()+id.size(),value);
        if(error==std::errc{}&&end==id.data()+id.size())
            names->names.emplace_back(value,hosted->getName(512).toStdString());
    }
    std::ranges::sort(names->names,{},&std::pair<std::uint32_t,std::string>::first);
    if(nativeParameterNames_)retiredParameterNames_.push_back(std::move(nativeParameterNames_));
    nativeParameterNames_=std::move(names);
    publishedParameterNames_.store(nativeParameterNames_.get());
    verifiedAutomationRevision_.store(revision,std::memory_order_release);
}

const PluginRack::AutomationTarget* PluginRack::automationTarget(const Event& event) const noexcept{
    if(automation_.empty()||event.kind!=Kind::message||event.midi.status!=0xb0||
        event.midi.articulation!=music::ArticulationMode::none||
        event.midi.data1<music::firstAssignableController||event.midi.data1>music::lastAssignableController)return nullptr;
    const auto found=automation_.find({event.midi.channel,event.midi.data1});
    return found==automation_.end()?nullptr:found->second.get();
}
void PluginRack::scorePosition(std::string_view key,double seconds,bool playing,double speed) noexcept{
    if(reloads_.empty()&&sonicRests_.empty())return;
    scoreDiscontinuity_|=scorePlaying_&&(key!=scoreKey_||seconds<scoreSeconds_);
    scorePlaying_=playing&&key==scoreKey_;
    scoreSeconds_=seconds;
    scoreSpeed_=speed;
}
void PluginRack::pollReloads() noexcept{
    using State=HalionSlotReload::State;
    for(const auto& reload:reloads_){
        if(reload->state.load(std::memory_order_acquire)!=State::requested)continue;
        std::error_code error;
        if(std::filesystem::exists(reload->directory/"failed.vstpreset",error)||error)
            reload->state.store(State::failed,std::memory_order_release);
        else if(std::filesystem::exists(reload->directory/"assigned.vstpreset",error))
            reload->state.store(State::acknowledged,std::memory_order_release);
        else if(error)reload->state.store(State::failed,std::memory_order_release);
    }
}
std::bitset<16> PluginRack::reloadedSlots() const noexcept{
    std::bitset<16> slots;
    for(const auto& reload:reloads_)
        if(reload->state.load(std::memory_order_acquire)!=HalionSlotReload::State::scheduled)
            slots.set(reload->slot);
    return slots;
}
void PluginRack::cancelReloads() noexcept{
    for(const auto& reload:reloads_){
        std::error_code ignored;
        std::filesystem::remove(reload->directory/"load.txt",ignored);
    }
}
void PluginRack::finishReload(Instrument& instrument,int frames) noexcept{
    using State=HalionSlotReload::State;
    for(const auto& reload:reloads_){
        if(reload->state.load(std::memory_order_acquire)!=State::acknowledged)continue;
        reload->settledFrames+=frames;
        if(reload->settledFrames<32768)continue;
        instrument.programsBySlot[reload->slot]=reload->program;
        reload->state.store(State::ready,std::memory_order_release);
    }
}
void PluginRack::requestReload(Instrument& instrument) noexcept{
    using State=HalionSlotReload::State;
    const auto& voice=*instrument.voice;
    if(!scorePlaying_||quietFrames_<voice.rate_*.05)return;
    if(std::ranges::any_of(reloads_,[](const auto& reload){
        const auto state=reload->state.load(std::memory_order_acquire);
        return state==State::requested||state==State::acknowledged;
    }))return;
    for(const auto& reload:reloads_){
        if(reload->state.load(std::memory_order_relaxed)!=State::scheduled||
            scoreSeconds_<reload->earliest||scoreSeconds_>=reload->deadline)continue;
        const auto& channel=voice.midiChannels_[reload->slot];
        if(!channel.notes.empty()||channel.sustained)continue;
        reload->state.store(State::requested,std::memory_order_release);
        reloadParameter_->setValue(reload->value);
        return;
    }
}
void PluginRack::prepare(double rate,int frames){
    for(const auto& instrument:instruments_)instrument.voice->prepare(rate,frames);
}
void PluginRack::enqueue(Event event) noexcept{
    if(events_.size()==events_.capacity()){overflow_=true;return;}
    event.order=events_.size();
    events_.push_back(event);
}
void PluginRack::message(engine::PerformanceMidiSource source,std::uint64_t frame,music::MidiMessage midi,bool initialization,std::size_t id) noexcept{
    if(const auto found=routes_.find(midi.channel);found!=routes_.end())
        enqueue({frame,0,Kind::message,source,midi,id,found->second,0,0,0,initialization});
}
void PluginRack::expressNote(engine::PerformanceMidiSource source,std::uint64_t frame,std::size_t id,music::NoteExpressionType type,double value) noexcept {
    if(!nativeAutomationInstrument_||!instruments_[*nativeAutomationInstrument_].voice->nativeNoteEvents_)return;
    Event event{frame,0,Kind::noteExpression,source,{},id,{*nativeAutomationInstrument_,0}};
    event.expressionType=type;
    event.expressionValue=value;
    enqueue(event);
}
void PluginRack::automate(std::uint64_t frame,const music::InstrumentParameter& target,float value) noexcept{
    const auto route=routes_.find(target.channel);
    if(!nativeAutomationInstrument_||route==routes_.end()||route->second.instrument!=*nativeAutomationInstrument_||
        target.component!=nativeAutomationComponent_){
        mismatchedAutomation_.store(true,std::memory_order_relaxed);
        return;
    }
    parameterNameReaders_.fetch_add(1);
    const auto* metadata=publishedParameterNames_.load();
    if(metadata&&metadata->revision==automationVoice_->parameterRevision_.load(std::memory_order_acquire)){
        const auto name=std::ranges::lower_bound(metadata->names,target.id,{},&std::pair<std::uint32_t,std::string>::first);
        if(name!=metadata->names.end()&&name->first==target.id&&name->second==target.name){
            enqueue({frame,0,Kind::automation,{},{},SIZE_MAX,route->second,target.id,value,metadata->revision});
            parameterNameReaders_.fetch_sub(1);
            return;
        }
    }
    parameterNameReaders_.fetch_sub(1);
    mismatchedAutomation_.store(true,std::memory_order_relaxed);
}
void PluginRack::reset(engine::PerformanceMidiSource source,std::uint64_t frame) noexcept{
    enqueue({frame,0,Kind::reset,source,{},SIZE_MAX,{}});
}
void PluginRack::muteChannel(std::uint64_t frame,std::uint32_t channel) noexcept{
    if(const auto found=routes_.find(channel);found!=routes_.end())
        enqueue({frame,0,Kind::mute,{},{channel},SIZE_MAX,found->second});
}
void PluginRack::clear(HostedInstrument& voice,std::uint8_t midiChannel,int offset) noexcept{
    auto& channel=voice.midiChannels_[midiChannel];
    voice.send(midiChannel,0xb0,64,0,offset);
    for(unsigned key=0;key<channel.keys.size();++key)if(channel.keys[key])
        voice.send(midiChannel,0x80,static_cast<std::uint8_t>(key),0,offset);
    for(const auto& note:channel.notes)if(note.nativeId)
        voice.sendNative({offset,note.nativeId,midiChannel,note.pitch,0,Vst3NoteEvent::Kind::off});
    voice.send(midiChannel,0xb0,120,0,offset);
    channel.notes.clear();
    channel.heldArticulation.reset();
    channel.keys={};channel.groupedNoteIds={};channel.sustained=false;
}
void PluginRack::releaseArticulation(HostedInstrument& voice,std::uint8_t slot,int offset) noexcept{
    auto& channel=voice.midiChannels_[slot];
    const auto key=channel.heldArticulation->key;
    if(--channel.keys[key]==0)voice.send(slot,0x80,key,0,offset);
    channel.heldArticulation.reset();
}
void PluginRack::applyArticulation(Instrument& instrument,std::uint8_t slot,const Event& event,int offset) noexcept{
    using Mode=music::ArticulationMode;
    auto& voice=*instrument.voice;
    const auto& message=event.midi;
    const auto pchannel=instrument.channels[slot];
    for(std::uint8_t other=0;other<voice.midiChannels_.size();++other){
        if(instrument.channels[other]!=pchannel)continue;
        const auto& held=voice.midiChannels_[other].heldArticulation;
        if(held&&(message.articulation!=Mode::releaseKey||
            (held->program==message.instrumentProgram&&held->key==message.data1&&held->source==event.source)))
            releaseArticulation(voice,other,offset);
    }
    auto& channel=voice.midiChannels_[slot];
    if(channel.blocked||message.articulation==Mode::releaseKey)return;
    if(message.articulation==Mode::heldKey){
        if(!channel.keys[message.data1]++)voice.send(slot,0x90,message.data1,message.data2,offset);
        channel.heldArticulation=HostedInstrument::HeldArticulation{event.source,message.instrumentProgram,message.data1};
    }else{
        voice.send(slot,message.status,message.data1,message.data2,offset);
        if(message.articulation==Mode::keySwitch&&!channel.keys[message.data1])
            voice.send(slot,0x80,message.data1,0,offset);
    }
}
void PluginRack::apply(Instrument& instrument,std::uint8_t midiChannel,const Event& event,int offset) noexcept{
    auto& voice=*instrument.voice;
    auto& channel=voice.midiChannels_[midiChannel];
    const auto release=[&](auto note,std::uint8_t velocity){
        const auto pitch=note->pitch;
        if(note->nativeId)voice.sendNative({offset,note->nativeId,midiChannel,pitch,velocity,Vst3NoteEvent::Kind::off});
        else if(--channel.keys[pitch]==0)voice.send(midiChannel,0x80,pitch,velocity,offset);
        *note=channel.notes.back();
        channel.notes.pop_back();
    };
    if(event.kind==Kind::mute){clear(voice,midiChannel,offset);return;}
    if(event.kind==Kind::reset){
        if(channel.heldArticulation&&channel.heldArticulation->source==event.source)
            releaseArticulation(voice,midiChannel,offset);
        for(std::size_t i=0;i<channel.notes.size();){
            if(channel.notes[i].source==event.source)release(channel.notes.begin()+static_cast<std::ptrdiff_t>(i),0);
            else ++i;
        }
        if(channel.notes.empty()&&channel.sustained){voice.send(midiChannel,0xb0,64,0,offset);channel.sustained=false;}
        return;
    }
    const auto m=event.midi;
    if(m.status==0x90&&m.data2){
        if(channel.blocked)return;
        if(channel.notes.size()==channel.notes.capacity()){
            clear(voice,midiChannel,offset);failed_.store(true,std::memory_order_relaxed);return;
        }
        voice.silent_=false;
        std::int32_t nativeId=0;
        if(voice.nativeNoteEvents_&&instrument.defaultSynthesizer&&m.noteExpression&&event.id!=SIZE_MAX){
            nativeId=voice.allocateNoteId();
            voice.sendNative({offset,nativeId,midiChannel,m.data1,m.data2,Vst3NoteEvent::Kind::on});
        }else if(!channel.keys[m.data1]++)voice.send(midiChannel,0x90,m.data1,m.data2,offset);
        channel.notes.push_back({event.source,event.id,m.data1,nativeId});
    }else if(m.status==0x80||m.status==0x90){
        const auto found=std::find_if(channel.notes.begin(),channel.notes.end(),[&](const auto& note){
            return note.source==event.source&&(event.id==SIZE_MAX?note.pitch==m.data1:note.id==event.id);
        });
        if(found!=channel.notes.end())release(found,m.data2);
    }else if(m.status==0xb0&&(m.data1==120||m.data1==123)){
        clear(voice,midiChannel,offset);
    }else if(m.status==0xc0){
        if(m.data1<128&&instrument.programs[m.data1]&&!channel.bankMsb&&!channel.bankLsb&&
            (midiChannel>=instrument.sonicLocalPrograms.size()||!instrument.sonicLocalPrograms[midiChannel]))
            voice.selectProgram(midiChannel,m.data1);
    }else if(m.status==0xb0&&m.data1==0){
        channel.bankMsb=m.data2;
    }else if(m.status==0xb0&&m.data1==32){
        channel.bankLsb=m.data2;
    }else{
        if(m.status==0xb0&&m.data1==64)channel.sustained=m.data2>=64;
        if(m.status==0xb0&&m.data1==121)channel.sustained=false;
        voice.send(midiChannel,m.status,m.data1,m.data2,offset);
    }
}

void PluginRack::applyRouted(Instrument& instrument,const Event& event,int offset) noexcept{
    hasAppliedPerformance_|=event.kind==Kind::message||event.kind==Kind::automation||event.kind==Kind::noteExpression;
    const auto original=event.route.midiChannel;
    if(event.kind==Kind::automation){
        auto& voice=*instrument.voice;
        if(event.parameterRevision!=voice.parameterRevision())mismatchedAutomation_.store(true,std::memory_order_relaxed);
        else if(event.parameterId!=voice.touchedParameter_.load(std::memory_order_relaxed))
            voice.parameterPoints_.push_back({event.parameterId,offset,event.parameterValue});
        return;
    }
    if(event.kind==Kind::noteExpression){
        // A Band change can reuse the original PChannel or change its active Slot.
        auto& voice=*instrument.voice;
        for(std::uint8_t slot=0;slot<voice.midiChannels_.size();++slot){
            const auto& notes=voice.midiChannels_[slot].notes;
            const auto note=std::ranges::find_if(notes,[&](const auto& current){
                return current.nativeId&&current.source==event.source&&current.id==event.id;
            });
            if(note==notes.end())continue;
            const auto kind=event.expressionType==music::NoteExpressionType::volume?Vst3NoteEvent::Kind::volume:Vst3NoteEvent::Kind::pan;
            voice.sendNative({offset,note->nativeId,slot,note->pitch,0,kind,event.expressionValue});
            return;
        }
        return;
    }
    using Mode=music::ArticulationMode;
    const auto& message=event.midi;
    const bool articulation=message.articulation!=Mode::none;
    if(!instrument.defaultSynthesizer){
        if(!articulation)apply(instrument,original,event,offset);
        return;
    }
    if(const auto* target=automationTarget(event)){
        const auto verified=[&]{
            return verifiedAutomationRevision_.load(std::memory_order_acquire)==
                instrument.voice->parameterRevision_.load(std::memory_order_acquire);
        };
        // A restored Multi can announce new parameter metadata during the first
        // processed block. Only the file export worker can wait for the UI thread.
        if(offlineExport_&&!verified()){
            const auto deadline=std::chrono::steady_clock::now()+std::chrono::milliseconds(250);
            while(!verified()&&std::chrono::steady_clock::now()<deadline)
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        const auto revision=verifiedAutomationRevision_.load(std::memory_order_acquire);
        auto* parameter=target->parameter.load(std::memory_order_acquire);
        if(parameter&&revision==instrument.voice->parameterRevision_.load(std::memory_order_acquire)&&
            revision==verifiedAutomationRevision_.load(std::memory_order_acquire))
            parameter->setValue(event.midi.data2/127.0f);
        else mismatchedAutomation_.store(true,std::memory_order_relaxed);
        return;
    }
    const auto channel=instrument.channels[original];
    const auto alternateSlot=[&]() -> std::optional<std::uint8_t> {
        if(!message.instrumentProgram)return {};
        const std::uint8_t first=instrument.sonicAlternateSlots.any()?0:16;
        for(auto slot=first;slot<instrument.channels.size();++slot)
            if(slot!=original&&instrument.channels[slot]==channel&&instrument.programsBySlot[slot]==message.instrumentProgram)
                return slot;
        return {};
    };
    if(articulation&&message.articulation==Mode::releaseKey){
        applyArticulation(instrument,original,event,offset);
        return;
    }
    if(event.kind==Kind::message&&message.status==0xc0){
        for(std::uint8_t slot=0;slot<instrument.voice->midiChannels_.size();++slot){
            if(instrument.channels[slot]!=channel)continue;
            const auto& held=instrument.voice->midiChannels_[slot].heldArticulation;
            if(held&&held->program!=message.instrumentProgram)releaseArticulation(*instrument.voice,slot,offset);
        }
    }
    if(event.kind==Kind::message&&message.status==0xc0&&(instrument.sonicAlternateSlots.any()||!sonicRests_.empty())){
        // Program Change would overwrite the preloaded voice. The matching
        // note carries its Program identity; controllers still reach both slots.
        if(alternateSlot()||beginSonicRest(instrument,event))return;
        if(sonicRestStates_[original].preparing&&instrument.voice->deferredPrograms_[original])
            instrument.voice->forgetSelectedProgram(original);
        sonicRestStates_[original]={};
        apply(instrument,original,event,offset);
        return;
    }
    if(event.kind==Kind::message&&(articulation||(message.status==0x90&&message.data2))){
        if(std::ranges::any_of(unavailablePrograms_,[&](const auto& choice){
            return choice.pchannel==message.channel&&choice.program==message.instrumentProgram;
        })){
            late_.store(true,std::memory_order_relaxed);
            return;
        }
        if(const auto slot=alternateSlot()){
            if(articulation)applyArticulation(instrument,*slot,event,offset);
            else apply(instrument,*slot,event,offset);
            return;
        }
        if(auto& rest=sonicRestStates_[original];rest.window){
            auto& voice=*instrument.voice;
            const auto now=std::chrono::steady_clock::now();
            if(rest.preparing&&voice.programReadyAt(original,now)>now){
                late_.store(true,std::memory_order_relaxed);
                return;
            }
            if(message.instrumentProgram==rest.window->program){
                if(!rest.preparing)voice.selectProgram(original,rest.window->number);
                rest={};
            }
        }
        if(original<16&&reusedSlots_[original]){
            using State=HalionSlotReload::State;
            const bool loading=std::ranges::any_of(reloads_,[original](const auto& reload){
                if(reload->slot!=original)return false;
                const auto state=reload->state.load(std::memory_order_acquire);
                return state!=State::scheduled&&state!=State::ready;
            });
            const auto program=message.instrumentProgram?message.instrumentProgram:(original==9?0x80000001ull:1ull);
            if(loading||instrument.programsBySlot[original]!=program){
                late_.store(true,std::memory_order_relaxed);
                return;
            }
        }
        if(articulation)applyArticulation(instrument,original,event,offset);
        else apply(instrument,original,event,offset);
        return;
    }
    const bool release=event.kind==Kind::message&&(message.status==0x80||message.status==0x90);
    for(std::uint8_t slot=0;slot<instrument.channels.size();++slot){
        if(instrument.channels[slot]!=channel)continue;
        const auto before=instrument.voice->midiChannels_[slot].notes.size();
        apply(instrument,slot,event,offset);
        if(release&&instrument.voice->midiChannels_[slot].notes.size()<before)return;
    }
}

bool PluginRack::beginSonicRest(const Instrument& instrument,const Event& event) noexcept{
    if(!scorePlaying_||scoreDiscontinuity_||event.initialization||event.source!=engine::PerformanceMidiSource{})return false;
    const auto slot=event.route.midiChannel;
    const auto& channel=instrument.voice->midiChannels_[slot];
    if(channel.bankMsb||channel.bankLsb||event.midi.data1>=128||!instrument.programs[event.midi.data1]||
        instrument.sonicLocalPrograms[slot])return false;
    const auto after=std::ranges::upper_bound(sonicRests_,std::pair{slot,scoreSeconds_},{},[](const auto& window){
        return std::pair{window.slot,window.begin};
    });
    if(after==sonicRests_.begin())return false;
    const auto& window=*std::prev(after);
    if(window.slot!=slot||window.program!=event.midi.instrumentProgram||window.number!=event.midi.data1||
        window.end-scoreSeconds_<scoreSpeed_*std::chrono::duration<double>(sonicRestLoad+sonicRestSilence).count())return false;
    if(sonicRestStates_[slot].window!=&window)sonicRestStates_[slot]={&window};
    return true;
}

void PluginRack::serviceSonicRests(HostedInstrument& voice) noexcept{
    const auto now=std::chrono::steady_clock::now();
    for(std::size_t slot=0;slot<sonicRestStates_.size();++slot){
        auto& rest=sonicRestStates_[slot];
        if(!rest.window)continue;
        if(rest.preparing){
            if(voice.programReadyAt(slot,now)<=now)rest={};
            continue;
        }
        const auto& channel=voice.midiChannels_[slot];
        if(!channel.notes.empty()||channel.sustained){
            rest.quietSince={};
            continue;
        }
        if(rest.quietSince==std::chrono::steady_clock::time_point{})rest.quietSince=now;
        if(now-rest.quietSince<sonicRestSilence)continue;
        // Run after processBlock so the pedal release reaches Sonic before
        // either Program Change, even if the release was late in the block.
        if(rest.window->end-scoreSeconds_>=scoreSpeed_*std::chrono::duration<double>(sonicRestLoad).count()){
            voice.prepareProgram(slot,rest.window->number);
            rest.preparing=true;
        }else{
            voice.selectProgram(slot,rest.window->number);
            rest={};
        }
    }
}

void PluginRack::cancelSonicRests(HostedInstrument& voice) noexcept{
    for(std::size_t slot=0;slot<sonicRestStates_.size();++slot)
        if(sonicRestStates_[slot].preparing&&voice.deferredPrograms_[slot])voice.forgetSelectedProgram(slot);
    sonicRestStates_={};
}

void PluginRack::mix(float* left,float* right,int frames,std::uint64_t first,engine::OutputStatus* status,
        engine::InstrumentBusCapture* capture,int captureOffset) noexcept{
    std::sort(events_.begin(),events_.end(),[](const auto& a,const auto& b){
        return std::pair(a.frame,a.order)<std::pair(b.frame,b.order);
    });
    if(overflow_){failed_.store(true,std::memory_order_relaxed);events_.clear();}
    for(std::size_t index=0;index<instruments_.size();++index){
        auto& instrument=instruments_[index];
        const auto& voice=instrument.voice;
        const bool usesRests=instrument.defaultSynthesizer&&!sonicRests_.empty();
        if(usesRests&&(!scorePlaying_||scoreDiscontinuity_||stopIdle_))cancelSonicRests(*voice);
        if(!voice->frames_||voice->failed_)continue;
        auto next=events_.begin();
        for(int at=0;at<frames;){
            auto count=std::min(voice->frames_,frames-at);
            const auto start=first+static_cast<std::uint64_t>(at);
            if(instrument.programs.any()||(instrument.defaultSynthesizer&&!automation_.empty())){
                for(auto event=next;event!=events_.end()&&event->frame<start+static_cast<std::uint64_t>(count);++event){
                    if(event->frame>start&&event->kind==Kind::message&&event->route.instrument==index&&
                        ((event->midi.status==0xc0&&event->midi.data1<128&&instrument.programs[event->midi.data1])||
                            (instrument.defaultSynthesizer&&automationTarget(*event)))){
                        count=static_cast<int>(event->frame-start);
                        break;
                    }
                }
            }
            const auto end=start+static_cast<std::uint64_t>(count);
            voice->midi_.clear();
            voice->midiPortB_.clear();
            voice->parameterPoints_.clear();
            voice->nativeNotes_.clear();
            const auto clearAll=[&](bool force){
                for(std::uint8_t channel=0;channel<voice->midiChannels_.size();++channel){
                    const auto& state=voice->midiChannels_[channel];
                    if(!state.notes.empty()||state.heldArticulation||state.sustained||(force&&(channel<16||instrument.channels[channel])))
                        clear(*voice,channel,0);
                }
                voice->silent_=true;
            };
            if(voice->discard_||overflow_||(instrument.firstBlock&&instrument.shared)){
                // Sending All Sound Off for idle slots in the first block can cancel
                // the notes that start at frame zero in the same HALion instance.
                clearAll(overflow_||!instrument.defaultSynthesizer);voice->discard_=false;
            }
            instrument.firstBlock=false;
            bool audible=false;
            for(std::uint8_t channel=0;channel<voice->midiChannels_.size();++channel){
                if(const auto pchannel=instrument.channels[channel]){
                    const auto blocked=status&&status->blocked(*pchannel);
                    if(instrument.shared){
                        if(status)status->observe(*pchannel);
                        auto& state=voice->midiChannels_[channel];
                        if(blocked&&!state.blocked)clear(*voice,channel,0);
                        state.blocked=blocked;
                    }
                    audible|=!blocked;
                }
            }
            for(;next!=events_.end()&&(next->frame<end||at+count==frames);++next){
                const auto& event=*next;
                const auto offset=event.frame<=start?0:static_cast<int>(std::min<std::uint64_t>(event.frame-start,count-1));
                if(event.kind==Kind::reset){
                    if(usesRests&&event.source==engine::PerformanceMidiSource{})cancelSonicRests(*voice);
                    for(std::uint8_t channel=0;channel<voice->midiChannels_.size();++channel)
                        if(instrument.channels[channel])apply(instrument,channel,event,offset);
                }else if(event.route.instrument==index)applyRouted(instrument,event,offset);
            }
            if(stopIdle_&&std::ranges::all_of(voice->midiChannels_,[](const auto& channel){
                return channel.notes.empty()&&!channel.sustained;
            }))clearAll(true);
            try{
                auto& buffer=voice->audio_;
                buffer.setSize(voice->channels_,count,false,false,true);
                buffer.clear();
                voice->process(buffer);
                if(voice->failed_){failed_.store(true,std::memory_order_relaxed);break;}
                if(usesRests&&scorePlaying_&&!stopIdle_)serviceSonicRests(*voice);
                if(instrument.defaultSynthesizer&&!reloads_.empty()){
                    auto quiet=true;
                    for(int channel=0;quiet&&channel<voice->processor_->getTotalNumOutputChannels();++channel){
                        const auto* pcm=buffer.getReadPointer(channel);
                        quiet=std::none_of(pcm,pcm+count,[](float sample){return !(std::abs(sample)<=halionQuietPeak);});
                    }
                    quietFrames_=quiet?std::min(quietFrames_+count,65536):0;
                    finishReload(instrument,count);
                    requestReload(instrument);
                }
                if(audible&&!voice->silent_){
                    const auto size=static_cast<std::size_t>(count);
                    if(capture)for(const auto* bus:instrument.captures)
                        capture->write(bus->index,captureOffset+at,{buffer.getReadPointer(bus->left),size},
                            {buffer.getReadPointer(bus->right),size});
                    for(int i=0;i<count;++i){
                        float a=0,b=0;
                        for(const auto& [l,r]:instrument.monitors){
                            const auto ls=buffer.getSample(l,i),rs=buffer.getSample(r,i);
                            if(std::isfinite(ls))a+=ls;
                            if(std::isfinite(rs))b+=rs;
                        }
                        if(left)left[at+i]=std::clamp(left[at+i]+a,-1.0f,1.0f);
                        if(right)right[at+i]=std::clamp(right[at+i]+b,-1.0f,1.0f);
                        if(status&&!instrument.shared&&(a!=0||b!=0)){
                            status->add(*instrument.channels.front(),a,b);
                            status->endFrame();
                        }
                    }
                }
            }catch(...){failed_.store(true,std::memory_order_relaxed);voice->failed_=true;break;}
            at+=count;
        }
    }
    events_.clear();overflow_=false;stopIdle_=false;scoreDiscontinuity_=false;
}
void PluginRack::outputStopped() noexcept{
    for(const auto& instrument:instruments_){
        instrument.voice->discard_=true;
        if(instrument.defaultSynthesizer&&!sonicRests_.empty())cancelSonicRests(*instrument.voice);
    }
    events_.clear();overflow_=false;stopIdle_=false;
    scorePlaying_=false;quietFrames_=0;
}
}
