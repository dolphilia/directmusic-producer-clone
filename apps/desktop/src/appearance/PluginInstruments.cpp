#include "PluginInstruments.h"
#include "../playback/HalionPresetCatalog.h"
#include "../playback/HalionStartupCheck.h"
#include "../playback/PluginRack.h"
#include "../playback/Vst3MidiPorts.h"
#include "AppKitFilePanel.h"
#include "AudioUnitEditor.h"
#include "HalionAutomationWindow.h"
#include "NativeAppKitWindow.h"
#include "NativePluginAssignmentsWindow.h"
#include "PluginParameterEditor.h"
#include "TextEntryContent.h"
#include "Vst3Editor.h"

#include <atomicwrite/atomicwrite.h>
#include <producer/formats/directmusic.h>
#include <producer/formats/style.h>
#include <producer/formats/style_player.h>
#include <producer/project/references.h>

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstring>
#include <fstream>
#include <limits>
#include <set>
#include <stdexcept>
#include <utility>

namespace desktop {
namespace {
using namespace producer;
constexpr unsigned maximumBlock=8192;
constexpr std::int64_t maximumPresetBytes=16*1024*1024;
using Specs=PluginAssignments;
using Formats=PluginFormats;
using Loaded=PluginLoaded;
using SonicBandPrograms=std::array<std::optional<std::uint8_t>,16>;
namespace dm=formats::directmusic;

std::chrono::steady_clock::time_point selectBandSounds(HostedInstrument& voice,const PluginAssignment& entry,
    const PluginChannels& routes,std::span<const dm::BandEvent> bands,const music::TempoMap& tempo,double startSeconds,
    std::set<juce::String>* pending=nullptr,const SonicBandPrograms& bandPrograms={}){
    std::chrono::steady_clock::time_point readyAt;
    if(entry.programs.empty()||!entry.sharedChannels)return readyAt;
    const auto now=std::chrono::steady_clock::now();
    for(std::size_t midi=0;midi<routes.size();++midi){
        if(midi==9||!entry.preparedHalionPrograms[midi].empty())continue;
        const auto pchannel=routes[midi];
        auto program=bandPrograms[midi];
        const dm::BandInstrument* part=nullptr;
        auto latest=-std::numeric_limits<double>::infinity();
        if(!program&&pchannel)for(const auto& band:bands){
            if(!band.groups)continue;
            const auto seconds=band.milliseconds?band.physical/1000.0:tempo.seconds(band.physical);
            if(seconds>startSeconds||seconds<latest)continue;
            const auto found=std::ranges::find_if(band.band.instruments,[&](const auto& value){
                return value.pchannel==*pchannel&&(value.flags&1u);
            });
            if(found==band.band.instruments.end())continue;
            part=&*found;
            latest=seconds;
        }
        if(!program&&part&&part->patch<128&&!part->collection)program=static_cast<std::uint8_t>(part->patch);
        if(!program)continue;
        const auto name=entry.programs.find(*program);
        if(name==entry.programs.end())continue;
        const auto settled=voice.prepareProgram(midi,*program);
        if(pending&&settled>now)pending->insert(name->second);
        readyAt=std::max(readyAt,settled);
    }
    return readyAt;
}

bool sameHalionVersion(HostedInstrument& voice,const PluginAssignment& saved){
    juce::PluginDescription actual;
    voice.processor().fillInPluginDescription(actual);
    return actual.version.isNotEmpty()&&actual.version==saved.description.version&&
        actual.uniqueId==saved.description.uniqueId;
}

void restorePreparedSonic(HostedInstrument& voice,const PluginAssignment& saved,const PluginChannels& routes){
    if(saved.state.isEmpty()||!supportsSonicGmSounds(saved.description)||!sameHalionVersion(voice,saved))return;
    for(std::size_t midi=0;midi<routes.size();++midi){
        const auto& hint=saved.preparedSonicGmSounds[midi];
        if(!hint||routes[midi]!=hint->pchannel||!saved.preparedHalionPrograms[midi].empty())continue;
        const auto name=saved.programs.find(hint->program);
        if(name!=saved.programs.end()&&name->second==hint->name)
            voice.restoreSelectedProgram(midi,hint->program);
    }
}

void writeMulti(const std::filesystem::path& path,const juce::MemoryBlock& preset,bool replace){
    if(preset.isEmpty())throw std::runtime_error("HALion returned an empty Multi");
    atomicwrite_handle* output=nullptr;
    const auto begin=atomicwrite_begin(path.c_str(),replace?ATOMICWRITE_REPLACE:ATOMICWRITE_CREATE_NEW,&output);
    const std::unique_ptr<atomicwrite_handle,decltype(&atomicwrite_free)> file(output,atomicwrite_free);
    if(begin.status!=ATOMICWRITE_OK||atomicwrite_append(file.get(),preset.getData(),preset.getSize()).status!=ATOMICWRITE_OK)
        throw std::runtime_error("Could not write the HALion Multi");
    const auto result=atomicwrite_commit(file.get());
    if(result.status==ATOMICWRITE_PUBLISHED_CLEANUP_FAILED){
        const auto saved=formats::readFile(path,maximumPresetBytes);
        if(saved.size()==preset.getSize()&&std::memcmp(saved.data(),preset.getData(),saved.size())==0)return;
    }
    if(result.status!=ATOMICWRITE_OK)throw std::runtime_error("Could not publish the HALion Multi");
}

struct AssignmentRow {std::uint32_t pchannel;juce::String text;bool shared,sonicGmSounds,defaultSynthesizer,namedAutomation;};

PluginAssignment halionDefaultAssignment(HalionProduct product){
    juce::PluginDescription description;
    description.name=halionPluginName(product);
    description.manufacturerName="Steinberg";
    description.pluginFormatName="VST3";
    description.isInstrument=true;
    return {defaultPluginKey,std::move(description),{},defaultPluginChannels({}),{}};
}

// HALion services sample loading while its processor and the host run loop progress.
struct HalionWarmup : std::enable_shared_from_this<HalionWarmup> {
    std::shared_ptr<HostedInstrument> voice;
    Loaded done;
    engine::AudioPlayer* liveAudio=nullptr;
    std::function<bool()> current;
    int remaining=128;
    std::chrono::steady_clock::time_point readyAt;

    void step(){
        if(current&&!current())return;
        auto finishAt=readyAt;
        try{
            const auto process=[&]{
                for(int block=0;block<4;++block)voice->warmUpBlock();
                finishAt=std::max(finishAt,voice->programPreparationReadyAt());
            };
            if(liveAudio)liveAudio->withAudioPaused(process);
            else process();
        }catch(const std::exception& e){done({},e.what());return;}
        catch(...){done({},"HALion failed during audio preparation");return;}
        remaining-=4;
        if(remaining<=0&&std::chrono::steady_clock::now()>=finishAt){done(std::move(voice),{});return;}
        juce::Timer::callAfterDelay(10,[self=shared_from_this()]{self->step();});
    }
};

void prepareHalion(std::shared_ptr<HostedInstrument> voice,double rate,int frames,Loaded done,
    std::chrono::steady_clock::time_point readyAt={}){
    try{voice->prepare(rate,frames);}
    catch(const std::exception& e){done({},e.what());return;}
    catch(...){done({},"HALion could not prepare audio");return;}
    auto warmup=std::make_shared<HalionWarmup>();
    warmup->voice=std::move(voice);
    warmup->done=std::move(done);
    warmup->readyAt=readyAt;
    warmup->step();
}

juce::MemoryBlock bundledHalionPreset(const char* name){
    const auto executable=juce::File::getSpecialLocation(juce::File::currentExecutableFile);
    const auto file=executable.getParentDirectory().getParentDirectory()
        .getChildFile("Resources/Instruments").getChildFile(name);
    juce::MemoryBlock preset;
    if(!file.loadFileAsData(preset)||preset.isEmpty())throw std::runtime_error("The HALion loader preset is missing");
    return preset;
}

std::array<std::string,2> halionStartingSounds(){
    const auto presets=readHalionFactoryPresets();
    const auto sound=[&](int number,const char* name){
        const auto matches=[&](const auto& preset){
            return preset.gmNumber==number&&preset.library=="Sonic Selection"&&preset.name==name;
        };
        const auto first=std::ranges::find_if(presets,matches);
        if(first==presets.end())throw std::runtime_error(std::string("HALion content is missing: ")+name);
        if(std::find_if(std::next(first),presets.end(),matches)!=presets.end())
            throw std::runtime_error(std::string("MediaBay could not resolve a unique HALion Program: ")+name);
        return first->uri;
    };
    return {sound(1,"[GM 001] Acoustic Grand Piano"),sound(129,"[GM 129] Stereo GM Kit")};
}

struct HalionLoadCommand {
    std::string slots;
    dm::HalionProgramReference program;
    bool initial=false;
    std::size_t bandSlot=16;
    std::string cacheKey{};
    std::optional<std::uint32_t> inheritOutputFrom{};
};

constexpr std::string_view unverifiedHalionOutput="\nmanual-output";

struct HalionBandPlan {
    struct Reload {
        PluginRack::HalionSlot target;
        double earliest,deadline;
        HalionLoadCommand command;
        bool operator==(const Reload& other) const {
            return target==other.target&&earliest==other.earliest&&deadline==other.deadline&&
                command.cacheKey==other.command.cacheKey;
        }
    };
    std::vector<HalionLoadCommand> commands;
    std::vector<PluginRack::HalionSlot> alternates;
    std::vector<PluginRack::HalionSlot> reused;
    std::vector<PluginRack::HalionSlot> unavailable;
    std::vector<Reload> reloads;
    SonicBandPrograms sonicPrograms;
    std::vector<PluginRack::SonicRest> sonicRests;
    std::string scoreKey;
    std::string notice;
};

std::string halionBandStatus(const HalionBandPlan& plan,const Specs& specs){
    auto notice=plan.notice;
    const auto entry=specs.find(defaultPluginKey);
    if(entry==specs.end())return notice;
    for(const auto& route:plan.alternates){
        if(!entry->second.preparedHalionPrograms[route.slot].ends_with(unverifiedHalionOutput))continue;
        if(!notice.empty())notice+='\n';
        notice+="Check HALion Slot B"+std::to_string(route.slot-15)+" against Slot A"+
            std::to_string(route.pchannel+1)+" in the HALion editor. This Multi does not confirm the output route.";
    }
    return notice;
}

struct SonicProgramPlan {
    struct Program {unsigned midiChannel;std::string name;formats::Bytes preset;};
    std::array<std::string,32> prepared;
    std::vector<Program> loads;
    std::vector<dm::HalionProgramReference> uncached;
};

using SonicFactoryPrograms=std::map<std::string,formats::Bytes>;

bool registeredSonicProgram(const PluginAssignment& entry,const dm::HalionProgramReference& ref,
        std::uint32_t midiChannel,std::uint32_t patch){
    if(midiChannel==9)return (patch&0x80000000u)&&ref.name=="[GM 129] Stereo GM Kit";
    if(patch>=128||(!ref.location.empty()&&ref.library!="Sonic Selection"))return false;
    const auto mapped=entry.programs.find(static_cast<std::uint8_t>(patch));
    return mapped!=entry.programs.end()&&mapped->second.toStdString()==ref.name;
}

HalionBandPlan sonicBandPlan(const Specs& specs,const PluginAssignment& entry,const dm::SegmentView& segment,
        const music::TempoMap& tempo,std::bitset<16> occupied){
    struct Program {double seconds;std::uint64_t key;std::uint8_t number;};
    std::array<std::vector<Program>,16> choices;
    std::bitset<16> incompatible;
    const auto routes=defaultPluginChannels(specs);
    occupied.set(9); // Keep the GM kit on its own MIDI channel.
    for(const auto& route:entry.automation)if(route.pchannel<16){
        occupied.set(route.pchannel);
        incompatible.set(route.pchannel);
    }
    for(const auto& track:segment.parameters)for(const auto& object:track.objects)
        if(object.target.stage==dm::paramVst3Instrument&&object.target.channel<16)
            incompatible.set(object.target.channel);
    // Sonic's public parameters do not expose per-Slot output bus selection.
    // Preserve an explicitly configured separate output by keeping its Slot.
    if(entry.outputs&&std::ranges::any_of(*entry.outputs,[](const auto& output){return output.index!=0;}))
        occupied.set();
    for(const auto& event:segment.midi){
        const auto& message=event.message;
        if(event.priority!=0&&message.channel<16&&(message.status==0xc0||
            (message.status==0xb0&&(message.data1==0||message.data1==32)&&message.data2)))
            incompatible.set(message.channel);
    }
    for(const auto& band:segment.bands){
        if(!band.groups)continue;
        const auto seconds=band.milliseconds?band.physical/1000.0:tempo.seconds(band.physical);
        for(const auto& instrument:band.band.instruments){
            const auto pchannel=instrument.pchannel;
            if(pchannel>=16||!routes[pchannel])continue;
            occupied.set(pchannel);
            if(!(instrument.flags&1u)||pchannel==9)continue;
            if(instrument.collection||instrument.patch>=128||
                !entry.programs.contains(static_cast<std::uint8_t>(instrument.patch))||
                (instrument.halionProgram&&(instrument.halionProgram->source==dm::HalionProgramSource::localFile||
                    !registeredSonicProgram(entry,*instrument.halionProgram,pchannel,instrument.patch)))){
                incompatible.set(pchannel);
                continue;
            }
            choices[pchannel].push_back({seconds,dm::bandProgramKey(instrument),static_cast<std::uint8_t>(instrument.patch)});
        }
    }
    std::vector<std::uint8_t> freeSlots;
    for(std::uint8_t slot=16;slot-- > 0;)
        if(!occupied[slot]&&entry.preparedHalionPrograms[slot].empty())freeSlots.push_back(slot);
    const bool predictableNotes=segment.triggers.empty()&&segment.scripts.empty()&&segment.mutes.empty()&&
        std::ranges::none_of(segment.tracks,[](const auto& track){
            return track.classId==dm::styleTrackClass||track.classId==dm::patternTrackClass;
        });
    std::array<std::vector<double>,16> onsets;
    if(predictableNotes){
        const auto addOnset=[&](std::uint32_t pchannel,music::Tick time,bool milliseconds){
            if(pchannel<onsets.size()&&routes[pchannel])
                onsets[pchannel].push_back(milliseconds?time/1000.0:tempo.seconds(time));
        };
        for(const auto& [note,track,index]:segment.notes)
            if(note.velocity&&note.groups)addOnset(note.channel,note.time,note.milliseconds);
        for(const auto& event:segment.midi)
            if(event.priority!=0&&event.groups&&event.message.status==0x90&&event.message.data2)
                addOnset(event.message.channel,event.time,event.milliseconds);
        for(auto& part:onsets)std::ranges::sort(part);
    }
    const auto loopEnd=segment.repeats?(segment.clockLoop?segment.referenceLoopEnd/10000000.0:
        tempo.seconds(segment.loopEnd?segment.loopEnd:segment.length)):0.0;
    HalionBandPlan plan;
    for(std::uint32_t pchannel=0;pchannel<choices.size();++pchannel){
        auto& programs=choices[pchannel];
        if(programs.size()<2)continue;
        std::ranges::stable_sort(programs,{},&Program::seconds);
        const auto afterZero=std::ranges::upper_bound(programs,0.0,{},&Program::seconds);
        const auto base=afterZero==programs.begin()?programs.end():std::prev(afterZero);
        std::map<std::uint64_t,std::uint8_t> later;
        for(auto next=afterZero;next!=programs.end();++next)
            if(base==programs.end()||next->key!=base->key)later.try_emplace(next->key,next->number);
        if(later.empty())continue;
        if(incompatible[pchannel]||later.size()>freeSlots.size()){
            plan.notice="Some HALion Sonic Band changes use the same Slot. Leave about six seconds after releasing notes and sustain.";
            if(incompatible[pchannel]||segment.tempos.empty())continue;
            const auto& notes=onsets[pchannel];
            for(auto choice=afterZero;choice!=programs.end();++choice){
                const auto next=std::next(choice);
                if(next!=programs.end()&&next->seconds==choice->seconds)continue;
                if(choice!=programs.begin()&&std::prev(choice)->key==choice->key)continue;
                const auto note=std::ranges::lower_bound(notes,choice->seconds);
                if(note==notes.end()||*note<=choice->seconds||(next!=programs.end()&&next->seconds<=*note)||
                    (choice->seconds<loopEnd&&loopEnd<=*note))continue;
                plan.sonicRests.push_back({static_cast<std::uint8_t>(pchannel),choice->number,choice->key,choice->seconds,*note});
            }
            continue;
        }
        if(base!=programs.end())plan.sonicPrograms[pchannel]=base->number;
        for(const auto& [key,number]:later){
            const auto slot=freeSlots.back();
            freeSlots.pop_back();
            plan.alternates.push_back({pchannel,key,slot});
            plan.sonicPrograms[slot]=number;
        }
    }
    return plan;
}

void copySonicSlotMix(HostedInstrument& voice,std::span<const PluginRack::HalionSlot> alternates){
    constexpr std::array controls{"Mute","Solo","Volume","Pan","Send Gain 1","Send Gain 2","Send Gain 3","Send Gain 4"};
    for(const auto& route:alternates){
        const auto source="S"+std::to_string(route.pchannel+1)+" ";
        const auto destination="S"+std::to_string(route.slot+1)+" ";
        for(const auto* control:controls){
            auto* from=findHalionAutomation(voice.processor(),source+control);
            auto* to=findHalionAutomation(voice.processor(),destination+control);
            if(from&&to&&from->getValue()!=to->getValue())to->setValue(from->getValue());
        }
    }
}

SonicProgramPlan sonicProgramPlan(const Specs& specs,const PluginAssignment& entry,const dm::SegmentView& segment,
        const std::filesystem::path& projectFile,const SonicFactoryPrograms& factoryPrograms){
    std::array<const dm::HalionProgramReference*,16> programs{};
    std::array<std::filesystem::path,16> paths;
    std::bitset<16> other;
    const auto routes=defaultPluginChannels(specs);
    for(const auto& band:segment.bands){
        if(!band.groups)continue;
        for(const auto& part:band.band.instruments){
            const auto channel=part.pchannel;
            if(channel>=routes.size()||!routes[channel]||!(part.flags&1u))continue;
            const auto& ref=part.halionProgram;
            const bool local=ref&&ref->source==dm::HalionProgramSource::localFile;
            const bool factory=ref&&!part.collection&&ref->source==dm::HalionProgramSource::factory&&
                ref->location.starts_with("vstsound://")&&!registeredSonicProgram(entry,*ref,channel,part.patch);
            if(local||factory){
                if(channel==9)throw std::runtime_error("HALion Sonic keeps MIDI channel 10 for its GM drum kit");
                auto path=local?producer::project::resolveHalionProgramPath(projectFile,ref->location):std::filesystem::path{};
                if(local&&path.empty())throw std::runtime_error("Save the Project to resolve HALion Sonic Program "+ref->name);
                if(const auto* previous=programs[channel]){
                    std::error_code comparison;
                    const bool same=previous->source==ref->source&&
                        (local?(paths[channel]==path||std::filesystem::equivalent(paths[channel],path,comparison)):
                            previous->location==ref->location);
                    if(!same)throw std::runtime_error("HALion Sonic needs the same file or factory Program in each Band for this part");
                }
                programs[channel]=&*ref;
                paths[channel]=std::move(path);
            }else{
                other.set(channel);
                if(ref&&!part.collection&&!registeredSonicProgram(entry,*ref,channel,part.patch))
                    throw std::runtime_error("Register this Program in HALion Sonic GM Sound Names: "+ref->name);
            }
        }
    }
    SonicProgramPlan plan;
    for(unsigned midi=0;midi<programs.size();++midi){
        const auto* ref=programs[midi];
        if(!ref)continue;
        if(other[midi])throw std::runtime_error("HALion Sonic needs the same file or factory Program in each Band for this part");
        auto& key=plan.prepared[midi];
        if(ref->source==dm::HalionProgramSource::factory){
            key=ref->location;
            if(entry.preparedHalionPrograms[midi]==key)continue;
            if(const auto found=factoryPrograms.find(ref->location);found!=factoryPrograms.end())
                plan.loads.push_back({midi,ref->name,found->second});
            else if(std::ranges::find(plan.uncached,ref->location,&dm::HalionProgramReference::location)==plan.uncached.end())
                plan.uncached.push_back(*ref);
            continue;
        }
        const auto& path=paths[midi];
        std::error_code error;
        const auto modified=std::filesystem::last_write_time(path,error);
        if(error)throw std::runtime_error("HALion Sonic preset file is unavailable: "+path.string());
        const auto size=std::filesystem::file_size(path,error);
        if(error)throw std::runtime_error("HALion Sonic preset file is unavailable: "+path.string());
        key=path.string()+'\n'+std::to_string(std::chrono::duration_cast<std::chrono::microseconds>(modified.time_since_epoch()).count())+
            '\n'+std::to_string(size);
        if(entry.preparedHalionPrograms[midi]!=key)
            plan.loads.push_back({midi,ref->name,readHalionProgramFile(path,HalionProduct::sonic)});
    }
    return plan;
}

void loadSonicPrograms(HostedInstrument& voice,const SonicProgramPlan& plan){
    if(plan.loads.empty())return;
    auto& processor=voice.processor();
    juce::MemoryBlock previous;
    processor.getStateInformation(previous);
    try{
        for(const auto& item:plan.loads){
            if(!loadVst3SlotProgram(processor,item.midiChannel,item.preset))
                throw std::runtime_error("HALion Sonic could not load "+item.name+" in slot "+std::to_string(item.midiChannel+1));
            voice.forgetSelectedProgram(item.midiChannel);
        }
    }catch(...){
        processor.setStateInformation(previous.getData(),static_cast<int>(previous.getSize()));
        throw;
    }
}

HalionBandPlan bandProgramPlan(const Specs& specs,const PluginAssignment& entry,
    const dm::SegmentView& segment,const music::TempoMap& tempo,double startSeconds,std::string scoreKey,
    const std::filesystem::path& projectFile){
    struct Choice {
        double seconds;
        const dm::BandInstrument* instrument;
    };
    const auto routes=defaultPluginChannels(specs);
    std::array<std::vector<Choice>,16> choices;
    for(const auto& band:segment.bands){
        if(!band.groups)continue;
        const auto seconds=band.milliseconds?band.physical/1000.0:tempo.seconds(band.physical);
        for(const auto& instrument:band.band.instruments){
            const auto channel=instrument.pchannel;
            if(channel<routes.size()&&routes[channel]&&(instrument.flags&1u)&&!instrument.collection)
                choices[channel].push_back({seconds,&instrument});
        }
    }

    std::optional<std::vector<HalionFactoryPreset>> catalog;
    const auto presets=[&]() -> const std::vector<HalionFactoryPreset>& {
        if(!catalog)catalog=readHalionFactoryPresets();
        return *catalog;
    };
    HalionBandPlan plan;
    plan.scoreKey=std::move(scoreKey);
    const auto add=[&](std::vector<HalionLoadCommand>& commands,std::size_t slot,
            const dm::BandInstrument* instrument,bool drumDefault,bool force=false,
            std::optional<std::uint32_t> inheritOutputFrom={}){
        auto ref=instrument?instrument->halionProgram:std::optional<dm::HalionProgramReference>{};
        const auto gm=(instrument?instrument->patch&0x80000000u:drumDefault)
            ?129:instrument?static_cast<int>(instrument->patch&127u)+1:1;
        const auto& previous=entry.preparedHalionPrograms[slot];
        if(!force&&!ref&&slot<16&&previous.empty()&&gm==(drumDefault?129:1))return;
        if(!ref){
            const auto& known=presets();
            const auto match=std::ranges::find_if(known,[&](const auto& sound){
                return sound.gmNumber==gm&&sound.library=="Sonic Selection";
            });
            if(match==known.end())throw std::runtime_error("HALion GM Program "+std::to_string(gm)+" is unavailable");
            ref=dm::HalionProgramReference{dm::HalionProgramSource::factory,match->name,match->library,match->uri};
        }
        auto key=ref->location;
        if(ref->source==dm::HalionProgramSource::localFile){
            const auto path=producer::project::resolveHalionProgramPath(projectFile,ref->location);
            if(path.empty())throw std::runtime_error("Save the Project to resolve HALion Program "+ref->name);
            // Keep the authored reference for Band routing keys. Only the
            // load command and its cache entry need the physical file path.
            ref->location=path.string();
            key=ref->location;
            std::error_code error;
            const auto modified=std::filesystem::last_write_time(ref->location,error);
            if(error)throw std::runtime_error("HALion preset file is unavailable: "+path.string());
            key+='\n';
            key+=std::to_string(std::chrono::duration_cast<std::chrono::microseconds>(modified.time_since_epoch()).count());
        }
        if(inheritOutputFrom)key+="\noutput-from="+std::to_string(*inheritOutputFrom+1);
        if(!force&&(previous==key||(inheritOutputFrom&&previous==key+std::string(unverifiedHalionOutput))))return;
        if(ref->source==dm::HalionProgramSource::factory){
            const auto* match=findHalionFactoryProgram(presets(),*ref);
            if(!match)throw std::runtime_error("HALion Program is unavailable: "+ref->name+" ("+ref->library+")");
            ref->location=match->uri;
        }
        commands.push_back({std::to_string(slot+1),std::move(*ref),false,slot,std::move(key),inheritOutputFrom});
    };

    struct Alternate {
        std::uint32_t channel;
        std::uint64_t key;
        const dm::BandInstrument* instrument;
        bool requiredAtStart;
    };
    std::vector<Alternate> alternates;
    std::array<std::uint64_t,16> initialPrograms{};
    for(std::uint32_t channel=0;channel<routes.size();++channel){
        if(!routes[channel])continue;
        auto& list=choices[channel];
        std::ranges::stable_sort(list,{},&Choice::seconds);
        const auto at=[&](double seconds){
            const auto after=std::ranges::upper_bound(list,seconds,{},&Choice::seconds);
            return after==list.begin()?nullptr:std::prev(after)->instrument;
        };
        const auto* initial=at(0);
        const auto* starting=at(startSeconds);
        const auto fallback=channel==9?0x80000000u:0u;
        const auto primaryKey=initial?dm::bandProgramKey(*initial):std::uint64_t(fallback)+1;
        initialPrograms[channel]=primaryKey;
        add(plan.commands,channel,initial,channel==9);
        std::set<std::uint64_t> added{primaryKey};
        for(const auto& choice:list){
            const auto key=dm::bandProgramKey(*choice.instrument);
            if(added.insert(key).second)
                alternates.push_back({channel,key,choice.instrument,starting&&key==dm::bandProgramKey(*starting)});
        }
    }
    constexpr std::uint8_t firstAlternate=17; // B1 contains the loader Program.
    constexpr std::size_t capacity=32-firstAlternate;
    // Keep the physical slot layout stable across restarts when all sounds fit.
    if(alternates.size()>capacity)
        std::ranges::stable_sort(alternates,std::greater{},&Alternate::requiredAtStart);
    for(std::size_t i=0;i<std::min(alternates.size(),capacity);++i){
        const auto& alternate=alternates[i];
        const auto slot=static_cast<std::uint8_t>(firstAlternate+i);
        plan.alternates.push_back({alternate.channel,alternate.key,slot});
        add(plan.commands,slot,alternate.instrument,alternate.channel==9,false,alternate.channel);
    }
    if(alternates.size()<=capacity)return plan;

    // The A slot can be replaced only after the score's final use of its starting
    // Program. The rack separately tests held keys, sustain and the actual PCM.
    const bool linear=!segment.repeats&&segment.triggers.empty()&&segment.scripts.empty()&&segment.mutes.empty()&&
        std::ranges::none_of(segment.tracks,[](const auto& track){
            return track.classId==dm::styleTrackClass||track.classId==dm::patternTrackClass;
        })&&std::ranges::none_of(segment.midi,[](const auto& event){
            return event.priority!=0&&(event.message.status==0x90||event.message.status==0xc0);
        });
    std::array<std::map<std::uint64_t,std::pair<double,double>>,16> uses;
    if(linear)for(const auto& item:segment.notes){
        const auto& note=item.note;
        if(note.channel>=choices.size()||!routes[note.channel]||!note.velocity)continue;
        const auto seconds=[&](music::Tick t){return note.milliseconds?t/1000.0:tempo.seconds(t);};
        const auto begin=seconds(note.time),end=seconds(note.time+note.duration);
        const auto& list=choices[note.channel];
        const auto after=std::ranges::upper_bound(list,begin,{},&Choice::seconds);
        const auto key=after==list.begin()?initialPrograms[note.channel]:dm::bandProgramKey(*std::prev(after)->instrument);
        auto [position,inserted]=uses[note.channel].try_emplace(key,begin,end);
        if(!inserted){
            auto& [first,last]=position->second;
            first=std::min(first,begin);
            last=std::max(last,end);
        }
    }
    constexpr double minimumPause=1.0;
    for(std::size_t i=capacity;i<alternates.size();++i){
        const auto& alternate=alternates[i];
        const auto slot=static_cast<std::uint8_t>(alternate.channel);
        const auto& notes=uses[slot];
        const auto needed=notes.find(alternate.key);
        const auto prior=notes.find(initialPrograms[slot]);
        const auto earliest=std::max({0.0,startSeconds,prior==notes.end()?0.0:prior->second.second});
        if(needed==notes.end()||needed->second.first<earliest+minimumPause||
            std::ranges::any_of(plan.reused,[slot](const auto& reused){return reused.slot==slot;})){
            plan.notice="Some Band changes exceed the 15 HALion alternate slots and have no usable pause.";
            plan.unavailable.push_back({slot,alternate.key,slot});
            continue;
        }
        std::vector<HalionLoadCommand> commands;
        add(commands,slot,alternate.instrument,slot==9,true);
        plan.reused.push_back({slot,initialPrograms[slot],slot});
        plan.reloads.push_back({{slot,alternate.key,slot},earliest,needed->second.first,std::move(commands.front())});
    }
    std::ranges::stable_sort(plan.reloads,{},&HalionBandPlan::Reload::deadline);
    return plan;
}

void stageLocalHalionProgram(const std::filesystem::path& source,const std::filesystem::path& target){
    const auto data=readHalionProgramFile(source);
    std::ofstream file(target,std::ios::binary);
    file.write(reinterpret_cast<const char*>(data.data()),static_cast<std::streamsize>(data.size()));
    file.close();
    if(!file)throw std::runtime_error("Could not stage the local HALion Program");
}

float stageHalionRequest(const HalionLoadCommand& command,std::filesystem::path& directory){
    constexpr int maximumRequest=1048575; // matches HalionLoader.lua
    const bool local=command.program.source==dm::HalionProgramSource::localFile;
    if(!local&&(!command.program.location.starts_with("vstsound://")||
        command.program.location.find_first_of("\r\n\0",0,3)!=std::string::npos))
        throw std::runtime_error("Invalid factory Program location for "+command.program.name);
    const auto root=juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
        .getChildFile("Steinberg/DirectMusic Producer/Requests");
    if(root.createDirectory().failed())throw std::runtime_error("Could not create the HALion requests folder in Documents");
    for(int attempt=0;attempt<16;++attempt){
        const auto number=juce::Random::getSystemRandom().nextInt(maximumRequest)+1;
        auto candidate=std::filesystem::path(root.getChildFile(juce::String(number)).getFullPathName().toStdString());
        if(!std::filesystem::create_directory(candidate))continue;
        directory=std::move(candidate);
        if(local)stageLocalHalionProgram(command.program.location,directory/"program.vstpreset");
        std::ofstream data(directory/"load.txt",std::ios::binary);
        data << command.slots << '\n' << (local?"local":command.program.location) << '\n'
             << (command.initial?"initial":"program") << '\n';
        if(command.inheritOutputFrom)data << *command.inheritOutputFrom+1 << '\n';
        data.close();
        if(!data)throw std::runtime_error("Could not write the HALion preset request");
        return static_cast<float>(number)/maximumRequest;
    }
    throw std::runtime_error("Could not allocate a HALion preset request");
}

void pollHalionRack(std::weak_ptr<PluginRack> rack){
    juce::Timer::callAfterDelay(10,[rack]{
        if(const auto active=rack.lock()){
            active->pollReloads();
            active->refreshAutomation();
            pollHalionRack(rack);
        }
    });
}

std::shared_ptr<PluginRack> makeRack(const PluginRack::Voices& voices,const Specs& specs,const HalionBandPlan& plan,
        bool offlineExport=false){
    std::vector<std::shared_ptr<HalionSlotReload>> reloads;
    for(const auto& request:plan.reloads){
        auto reload=std::make_shared<HalionSlotReload>();
        reload->slot=request.target.slot;
        reload->program=request.target.program;
        reload->earliest=request.earliest;
        reload->deadline=request.deadline;
        reload->value=stageHalionRequest(request.command,reload->directory);
        reloads.push_back(std::move(reload));
    }
    auto rack=std::make_shared<PluginRack>(voices,specs,plan.alternates,plan.reused,std::move(reloads),plan.scoreKey,
        plan.unavailable,offlineExport,plan.sonicRests);
    const auto defaultAssignment=specs.find(defaultPluginKey);
    if(!plan.reloads.empty()||defaultAssignment!=specs.end())
        pollHalionRack(rack);
    return rack;
}

std::vector<HalionAutomationParameter> halionAutomationParameters(const juce::AudioPluginInstance& processor){
    const juce::ScopedValueSetter titles(readCurrentVst3ParameterTitles,true);
    std::vector<HalionAutomationParameter> result;
    const auto append=[&](auto&& visit,const juce::AudioProcessorParameterGroup& group,const juce::String& unit)->void {
        for(const auto* item:group){
            if(const auto* child=item->getGroup()){
                visit(visit,*child,unit.isEmpty()?child->getName():unit+" / "+child->getName());
                continue;
            }
            const auto* parameter=dynamic_cast<juce::HostedAudioProcessorParameter*>(item->getParameter());
            if(!parameter||!parameter->isAutomatable())continue;
            const auto name=parameter->getName(512);
            if(name.isEmpty()||name.endsWith("Producer Program Request")||name.endsWith("Program Change")||
                name.endsWith("not in use"))continue;
            if(name.startsWith("Automation ")&&name.substring(11).containsOnly("0123456789"))continue;
            auto value=parameter->getCurrentValueAsText();
            if(const auto label=parameter->getLabel();label.isNotEmpty()&&!value.endsWith(label))value+=" "+label;
            result.push_back({name.toStdString(),parameter->getParameterID().toStdString(),unit.toStdString(),value.toStdString()});
        }
    };
    append(append,processor.getParameterTree(),{});
    std::ranges::sort(result,{},&HalionAutomationParameter::name);
    return result;
}

struct HalionProgramLoad : std::enable_shared_from_this<HalionProgramLoad>{
    std::vector<HalionLoadCommand> commands;
    std::shared_ptr<HostedInstrument> voice;
    Loaded done;
    std::function<bool()> currentProject;
    std::function<void(const HalionLoadCommand&,bool)> assigned;
    std::function<void(const HalionLoadCommand&,const std::filesystem::path&)> consume;
    engine::AudioPlayer* liveAudio=nullptr;
    std::filesystem::path directory;
    std::size_t nextSound=0;
    int settledBlocks=0;
    std::chrono::steady_clock::time_point deadline;
    std::chrono::steady_clock::time_point nextLoaderLookup;

    ~HalionProgramLoad(){clearRequest();}
    void clearRequest() noexcept {
        if(directory.empty())return;
        std::error_code ignored;
        std::filesystem::remove_all(directory,ignored);
        directory.clear();
    }
    void withProcessor(const std::function<void()>& action){
        if(liveAudio)liveAudio->withAudioPaused(action);
        else action();
    }
    bool request(){
        const auto& command=commands[nextSound];
        auto* parameter=findHalionProgramLoader(voice->processor());
        if(!parameter)return false;
        const auto value=stageHalionRequest(command,directory);
        withProcessor([&]{parameter->setValue(value);});
        deadline=std::chrono::steady_clock::now()+std::chrono::seconds(10);
        settledBlocks=0;
        return true;
    }
    void step(){
        if(!currentProject())return;
        bool finished=false;
        try{
            if(directory.empty()){
                const auto now=std::chrono::steady_clock::now();
                if(deadline==std::chrono::steady_clock::time_point{})
                    deadline=now+std::chrono::seconds(5);
                if(now>=nextLoaderLookup){
                    nextLoaderLookup=now+std::chrono::milliseconds(100);
                    if(!request()&&now>=deadline)
                        throw std::runtime_error("The current HALion Multi lacks the Program loader. Reinitialize the default HALion rack to select Band Programs.");
                }
            }
            withProcessor([&]{for(int block=0;block<4;++block)voice->warmUpBlock();});
            if(!directory.empty()&&std::filesystem::exists(directory/"failed.vstpreset"))
                throw std::runtime_error("HALion could not load "+commands[nextSound].program.name);
            if(!directory.empty()&&std::filesystem::exists(directory/"unrouted.vstpreset")){
                const auto& command=commands[nextSound];
                throw std::runtime_error("HALion could not copy the Slot output for "+command.program.name+
                    ". Check the A and B Slot outputs in the HALion editor.");
            }
            const bool routed=!directory.empty()&&std::filesystem::exists(directory/"routed.vstpreset");
            if(routed||(!directory.empty()&&std::filesystem::exists(directory/"assigned.vstpreset")))settledBlocks+=4;
            if(settledBlocks>=128){
                if(consume)consume(commands[nextSound],directory);
                clearRequest();
                settledBlocks=0;
                deadline={};nextLoaderLookup={};
                if(assigned)assigned(commands[nextSound],routed);
                finished=++nextSound==commands.size();
            }else if(!directory.empty()&&std::chrono::steady_clock::now()>=deadline)
                throw std::runtime_error("HALion did not acknowledge "+commands[nextSound].program.name);
        }catch(const std::exception& e){
            clearRequest();
            done({},e.what());
            return;
        }
        if(finished){done(std::move(voice),{});return;}
        juce::Timer::callAfterDelay(10,[self=shared_from_this()]{self->step();});
    }
};

class AssignmentWindow final {
public:
    explicit AssignmentWindow(void* owner)
        : native_(owner, NativeAppKitWindow::centredContentBounds(owner, {
              NativePluginAssignmentsWindow::width, NativePluginAssignmentsWindow::height}), {
            [this] { scan(); },
            [this](std::int64_t channel, int plugin, bool shared) { assign(channel, plugin, shared); },
            [this](std::uint32_t channel) { remove(channel); },
            [this](std::uint32_t channel) { edit(channel); },
            [this](std::uint32_t channel) { routes(channel); },
            [this](std::uint32_t channel) { loadMulti(channel); },
            [this](std::uint32_t channel) { saveMulti(channel); },
            [this](std::uint32_t channel) { editGmSounds(channel); },
            [this](std::uint32_t channel) { editAutomation(channel); }
        }) {}

    bool isVisible() const { return native_.isVisible(); }
    void showAssignment() { native_.show(); }
    void focusEditorButton() { native_.focusEditorButton(); }
    void* nativeView() const { return native_.nativeView(); }

    bool snapshot(const juce::File& file) const {
        return isVisible() && file.getParentDirectory().createDirectory()
            && native_.snapshot(file.getFullPathName().toRawUTF8());
    }

    void setPlugins(const std::vector<juce::PluginDescription>& choices) {
        std::vector<NativePluginAssignmentsWindow::Choice> captions;
        captions.reserve(choices.size());
        for (const auto& plugin : choices)
            captions.push_back({(plugin.name + " (" + plugin.pluginFormatName + ")").toStdString(),
                supportsSharedPluginChannels(plugin)});
        native_.setPlugins(std::move(captions));
    }

    void update(std::vector<AssignmentRow> values, bool busy, bool editable, const juce::String& status) {
        std::vector<NativePluginAssignmentsWindow::Row> rows;
        rows.reserve(values.size());
        for (const auto& entry : values)
            rows.push_back({entry.pchannel,entry.text.toStdString(),entry.shared,entry.sonicGmSounds,entry.defaultSynthesizer,entry.namedAutomation});
        native_.update(std::move(rows), busy, editable, status.toStdString());
    }

    std::function<void()> scan;
    std::function<void(juce::int64, int,bool)> assign;
    std::function<void(std::uint32_t)> remove, edit, routes, loadMulti, saveMulti, editGmSounds, editAutomation;

private:
    NativePluginAssignmentsWindow native_;
};

class EditorWindow final {
public:
    EditorWindow(void* owner, juce::AudioProcessor& processor, const juce::String& name,
                 std::function<void()> closed)
        : editor_(processor, owner, [owner](sequence::Rect size) {
              return NativeAppKitWindow::centredContentBounds(owner, {size.width, size.height});
          }, name.toStdString(), std::move(closed)) {}

    bool isVisible() const { return editor_.isVisible(); }
    void raiseEditor() { editor_.raise(); }
    bool snapshotParameters(const juce::File& file) const {
        return isVisible() && file.getParentDirectory().createDirectory()
            && editor_.snapshot(file.getFullPathName().toRawUTF8());
    }

private:
    PluginParameterEditor editor_;
};
}

struct PluginInstruments::Impl : std::enable_shared_from_this<Impl> {
    void* owner;
    engine::AudioPlayer& audio;
    std::function<bool()> canEdit;
    std::function<void(formats::Bytes)> save;
    std::function<void(std::string)> report;
    std::function<void()> defaultEditorChanged;
    std::function<AutomationContext()> automationContext;
    std::function<std::bitset<16>()> sonicOccupiedChannels;
    Formats factory=makePluginFormats();
    Specs assignments;
    PluginRack::Voices voices;
    std::shared_ptr<PluginRack> rack;
    HalionBandPlan routing;
    std::optional<PluginAssignment> sonicMultiBeforePreload;
    bool sonicStartSnapshotPending=false;
    std::uint64_t preparedSonicEditorState=0;
    std::string halionBandNotice;
    SonicFactoryPrograms sonicFactoryPrograms;
    struct Audition {
        struct Request {
            dm::HalionProgramReference program;
            int gmNumber;
            bool percussion;
            AuditionResult result;
        };
        std::shared_ptr<HostedInstrument> original,voice;
        std::unique_ptr<HalionStartupCheck> check;
        std::optional<Request> pending;
        std::uint64_t generation=0;
        std::uint8_t slot=0;
        bool loading=false;
    };
    std::shared_ptr<Audition> audition;
    std::vector<juce::PluginDescription> choices;
    std::unique_ptr<AssignmentWindow> dialog;
    std::unique_ptr<AppKitFilePanel> multiPanel;
    std::unique_ptr<AppKitTextEntrySheet> routeSheet;
    std::unique_ptr<AppKitTextEntrySheet> gmSoundSheet;
    std::unique_ptr<AppKitTextEntrySheet> automationSheet;
    std::unique_ptr<HalionAutomationWindow> automationWindow;
    std::filesystem::path multiFolder;
    std::map<std::uint32_t,std::unique_ptr<EditorWindow>> editors;
    std::map<std::uint32_t,std::unique_ptr<AudioUnitCocoaEditor>> audioUnitEditors;
    std::map<std::uint32_t,std::unique_ptr<Vst3Editor>> vst3Editors;
    std::map<std::uint32_t,std::string> unavailable;
    std::unique_ptr<HalionStartupCheck> halionStartupCheck;
    std::array<std::optional<std::string>,2> halionStartupResults;
    std::vector<std::function<void()>> whenReady;
    std::uint64_t project=0;
    std::uint64_t rackRevision=0;
    bool loading=false,editing=false,waitingToAttach=false,invalid=false;
    bool refreshNeeded=true,lastCanEdit=false,reportedFailure=false;
    juce::String status;

    Impl(void* parent,engine::AudioPlayer& player,std::function<bool()> editable,
        std::function<void(formats::Bytes)> store,std::function<void(std::string)> notice,std::function<void()> editorChanged,
        std::function<AutomationContext()> context,std::function<std::bitset<16>()> occupiedChannels)
        :owner(parent),audio(player),canEdit(std::move(editable)),save(std::move(store)),report(std::move(notice)),
         defaultEditorChanged(std::move(editorChanged)),automationContext(std::move(context)),
         sonicOccupiedChannels(std::move(occupiedChannels)){}
    ~Impl(){
        stopHalionAudition(true);
        audioUnitEditors.clear();
        vst3Editors.clear();
        editors.clear();
        audio.setInstrumentRack(nullptr);
    }
    void refresh(){
        if(!dialog||!dialog->isVisible())return;
        const auto editable=canEdit();
        if(!refreshNeeded&&editable==lastCanEdit)return;
        refreshNeeded=false;lastCanEdit=editable;
        std::vector<AssignmentRow> rows;
        for(const auto& [channel,spec]:assignments){
            const bool isDefault=channel==defaultPluginKey;
            auto text=(isDefault?juce::String("Default"):juce::String(std::uint64_t(channel)+1))+
                "   "+spec.description.name+" ("+spec.description.pluginFormatName+")";
            if(spec.sharedChannels){
                const auto routes=isDefault?defaultPluginChannels(assignments):*spec.sharedChannels;
                const auto count=std::ranges::count_if(routes,[](const auto& route){return route.has_value();});
                text+="  |  "+juce::String(static_cast<int>(count))+" MIDI channels";
                if(spec.multiName.isNotEmpty())text+="  |  "+spec.multiName;
                if(!spec.programs.empty())text+="  |  "+juce::String(static_cast<int>(spec.programs.size()))+" GM sounds";
            }
            if(const auto entry=unavailable.find(channel);entry!=unavailable.end())text+="  |  Unavailable";
            rows.push_back({channel,text,spec.sharedChannels.has_value(),
                spec.sharedChannels.has_value()&&supportsSonicGmSounds(spec.description),isDefault,isDefault});
        }
        auto message=status;
        if(loading)message="Loading Project instruments…";
        else if(editing)message="Opening instrument…";
        else if(!editable)message="Stop playback or capture to change assignments.";
        else if(message.isEmpty()&&choices.empty())message="Scan for installed VST3 and Audio Unit instruments.";
        dialog->update(std::move(rows),loading||editing,editable,message);
    }
    void notice(const std::string& text){
        status=juce::String(text);refreshNeeded=true;refresh();
        report(text);
    }
    void show(){
        if(!dialog){
            dialog=std::make_unique<AssignmentWindow>(owner);
            dialog->scan=[this]{scan();};
            dialog->assign=[this](auto channel,auto index,bool shared){assign(channel,index,shared);};
            dialog->remove=[this](auto channel){remove(channel);};
            dialog->edit=[this](auto channel){edit(channel);};
            dialog->routes=[this](auto channel){editRoutes(channel);};
            dialog->loadMulti=[this](auto channel){chooseMulti(channel,AppKitFilePanel::Mode::open);};
            dialog->saveMulti=[this](auto channel){chooseMulti(channel,AppKitFilePanel::Mode::save);};
            dialog->editGmSounds=[this](auto channel){editGmSounds(channel);};
            dialog->editAutomation=[this](auto channel){editAutomation(channel);};
        }
        dialog->showAssignment();
        refreshNeeded=true;refresh();
    }
    void scan(){
        if(!canEdit()||loading||editing)return;
        try{
            scanInstalledInstruments(factory, choices);
            dialog->setPlugins(choices);
            status=juce::String(choices.size())+" instruments found";
            refreshNeeded=true;refresh();
        }catch(const std::exception& e){notice(e.what());}
    }
    void attach(const PluginRack::Voices& next,const Specs& specs,HalionBandPlan plan={}){
        if(sonicMultiBeforePreload&&(plan.alternates!=routing.alternates||plan.sonicRests!=routing.sonicRests||
            plan.scoreKey!=routing.scoreKey)){
            const auto replacement=next.find(defaultPluginKey);
            const auto current=voices.find(defaultPluginKey);
            if(current!=voices.end()&&replacement!=next.end()&&current->second==replacement->second)
                restoreSonicMulti();
            else sonicMultiBeforePreload.reset();
        }
        auto nextRack=next.empty()?nullptr:makeRack(next,specs,plan);
        audio.setInstrumentRack(nextRack);
        if(nextRack)nextRack->refreshAutomation();
        rack=std::move(nextRack);reportedFailure=false;
        sonicStartSnapshotPending=false;
        halionBandNotice=halionBandStatus(plan,specs);
        routing=std::move(plan);
        ++rackRevision;
        if(rack&&rack->missingOutputBuses())notice("A saved HALion audio output is unavailable. Check Audio Outputs in the HALion Mixer.");
    }
    bool canSetHalionOutputs() const {
        return canEdit()&&!loading&&!editing&&voices.contains(defaultPluginKey)&&
            !voices.at(defaultPluginKey)->stereoOutputs().empty();
    }
    std::vector<PluginOutputRow> halionOutputs() const {
        std::vector<PluginOutputRow> rows;
        const auto voice=voices.find(defaultPluginKey);
        if(voice==voices.end())return rows;
        const auto& outputs=assignments.at(defaultPluginKey).outputs;
        for(const auto& bus:voice->second->stereoOutputs())
            rows.push_back({{bus.index,bus.name,{},!outputs&&bus.index==0,false},true});
        if(outputs)for(const auto& route:*outputs){
            const auto match=std::ranges::find_if(rows,[&](const auto& row){
                return row.route.index==route.index&&row.route.name==route.name;
            });
            if(match==rows.end())rows.push_back({route,false});
            else match->route=route;
        }
        return rows;
    }
    std::string setHalionOutputs(std::uint64_t revision,std::vector<PluginOutputRoute> routes) {
        try{
            if(!canSetHalionOutputs()||revision!=rackRevision)
                throw std::runtime_error("The HALion output setup changed. Open Audio Outputs again.");
            auto next=assignments;
            next.at(defaultPluginKey).outputs=std::move(routes);
            capture(next);
            const auto data=encodePluginAssignments(next);
            auto prepared=makeRack(voices,next,routing);
            audio.setInstrumentRack(prepared);
            try{save(data);}
            catch(...){audio.setInstrumentRack(rack);throw;}
            rack=std::move(prepared);
            assignments=std::move(next);
            reportedFailure=false;
            ++rackRevision;
            status="HALion audio outputs saved.";
            refreshNeeded=true;refresh();
            return {};
        }catch(const std::exception& e){return e.what();}
    }
    void load(PluginAssignment assignment,Loaded done,juce::MemoryBlock preset={}){
        if(supportsSharedPluginChannels(assignment.description)){
            const auto product=supportsSonicGmSounds(assignment.description)?HalionProduct::sonic:HalionProduct::full;
            const auto index=static_cast<std::size_t>(product);
            if(!halionStartupResults[index]){
                halionStartupCheck=std::make_unique<HalionStartupCheck>(product,
                    [weak=weak_from_this(),revision=project,index,assignment=std::move(assignment),
                     done=std::move(done),preset=std::move(preset)](std::string reason) mutable {
                        const auto self=weak.lock();
                        if(!self||self->project!=revision)return;
                        self->halionStartupCheck.reset();
                        self->halionStartupResults[index]=std::move(reason);
                        self->load(std::move(assignment),std::move(done),std::move(preset));
                    });
                return;
            }
            if(!halionStartupResults[index]->empty()){
                done({},*halionStartupResults[index]);
                return;
            }
        }
        const auto stats=audio.stats();
        const auto sampleRate=stats.sampleRate>0?stats.sampleRate:48000;
        const auto block=static_cast<int>(stats.bufferFrames?stats.bufferFrames:512);
        const auto shared=assignment.sharedChannels.has_value();
        auto initialSounds=std::optional<std::array<std::string,2>>{};
        auto currentProject=[weak=weak_from_this(),revision=project]{
            const auto self=weak.lock();
            return self&&self->project==revision;
        };
        if(assignment.pchannel==defaultPluginKey){
            try{
                const auto product=supportsSonicGmSounds(assignment.description)?HalionProduct::sonic:HalionProduct::full;
                const auto discovered=findHalionPlugin(factory,product);
                if(assignment.description.fileOrIdentifier.isNotEmpty()&&assignment.description.uniqueId!=discovered.uniqueId)
                    throw std::runtime_error("The installed "+discovered.name.toStdString()+" plug-in has a different class ID");
                assignment.description=discovered;
                if(product==HalionProduct::full&&assignment.state.isEmpty()&&preset.isEmpty()){
                    preset=bundledHalionPreset("HalionLoader.vstpreset");
                    initialSounds=halionStartingSounds();
                }
            }catch(const std::exception& e){done({},e.what());return;}
        }
        loadPluginVoice(factory,std::move(assignment),sampleRate,block,false,
            [shared,sampleRate,block,done=std::move(done),preset=std::move(preset),currentProject,
                initialSounds=std::move(initialSounds)](auto voice,auto error) mutable {
                if(!currentProject())return;
                if(!voice||!shared){done(std::move(voice),std::move(error));return;}
                if(preset.getSize()){
                    try{
                        voice->prepare(sampleRate,block);
                        auto* client=voice->processor().getVST3Client();
                        if(!client||!client->setPreset(preset)){
                            done({},"Choose a full VST3 preset saved by the host for this instrument");return;
                        }
                    }catch(const std::exception& e){done({},e.what());return;}
                    catch(...){done({},"HALion could not load the Multi");return;}
                }
                if(!initialSounds){prepareHalion(std::move(voice),sampleRate,block,std::move(done));return;}
                prepareHalion(std::move(voice),sampleRate,block,
                    [done=std::move(done),sounds=std::move(*initialSounds),currentProject](auto ready,auto problem) mutable{
                        if(!currentProject())return;
                        if(!ready){done({},std::move(problem));return;}
                        auto task=std::make_shared<HalionProgramLoad>();
                        task->commands={{"1,2,3,4,5,6,7,8,9,11,12,13,14,15,16",
                            {dm::HalionProgramSource::factory,"[GM 001] Acoustic Grand Piano","Sonic Selection",std::move(sounds[0])},true},
                            {"10",{dm::HalionProgramSource::factory,"[GM 129] Stereo GM Kit","Sonic Selection",std::move(sounds[1])},true}};
                        task->voice=std::move(ready);
                        task->done=std::move(done);
                        task->currentProject=currentProject;
                        task->step();
                    });
            });
    }
    void restore(formats::ByteView bytes,std::optional<HalionProduct> defaultProduct){
        stopHalionAudition(true);
        ++project;
        sonicFactoryPrograms.clear();
        halionStartupCheck.reset();
        halionStartupResults={};
        whenReady.clear();
        multiPanel.reset();
        routeSheet.reset();
        gmSoundSheet.reset();
        automationSheet.reset();
        automationWindow.reset();
        audioUnitEditors.clear();
        vst3Editors.clear();
        editors.clear();
        sonicMultiBeforePreload.reset();
        attach({},{});
        voices.clear();assignments.clear();unavailable.clear();status.clear();
        loading=editing=waitingToAttach=invalid=false;
        refreshNeeded=true;
        try{assignments=decodePluginAssignments(bytes);}
        catch(const std::exception& e){invalid=true;notice(e.what());return;}
        if(defaultProduct&&!assignments.contains(defaultPluginKey))
            assignments.emplace(defaultPluginKey,halionDefaultAssignment(*defaultProduct));
        if(!assignments.empty()){
            loading=true;
            restoreNext(assignments.begin()->first,project);
        }
        refresh();
    }
    void restoreNext(std::uint32_t channel,std::uint64_t revision){
        load(assignments.at(channel),[weak=weak_from_this(),channel,revision](auto voice,auto error){
            auto self=weak.lock();
            if(!self||self->project!=revision)return;
            if(voice){
                if(channel==defaultPluginKey){
                    auto& entry=self->assignments.at(channel);
                    if(supportsSonicGmSounds(entry.description)){
                        if(sameHalionVersion(*voice,entry))
                            restorePreparedSonic(*voice,entry,defaultPluginChannels(self->assignments));
                        else{
                            entry.preparedHalionPrograms={};
                            entry.preparedSonicGmSounds={};
                        }
                    }
                    voice->processor().fillInPluginDescription(entry.description);
                }
                self->voices.emplace(channel,std::move(voice));
            }
            else self->unavailable.emplace(channel,error.empty()?"Instrument could not be opened":std::move(error));
            const auto next=self->assignments.upper_bound(channel);
            if(next!=self->assignments.end())self->restoreNext(next->first,revision);
            else {
                self->waitingToAttach=true;
                self->poll();
            }
        });
    }
    void poll(){
        if(waitingToAttach&&canEdit()){
            waitingToAttach=false;loading=false;
            try{attach(voices,assignments);}
            catch(const std::exception& e){
                for(const auto& [channel,voice]:voices){(void)voice;unavailable[channel]=e.what();}
                voices.clear();notice(e.what());
            }
            if(!unavailable.empty()){
                const auto& [channel,reason]=*unavailable.begin();
                notice(assignments.at(channel).description.name.toStdString()+": "+reason);
            }
            refreshNeeded=true;
            auto pending=std::move(whenReady);
            whenReady.clear();
            for(auto& run:pending)run();
        }
        if(rack&&rack->failed()&&!reportedFailure){
            reportedFailure=true;
            const auto reason=rack->failureReason();
            notice(reason.empty()?"A plug-in failed during processing.":std::string(reason));
        }
        refresh();
    }
    void invalidateReloadedSlots(Specs& snapshot) const {
        const auto found=snapshot.find(defaultPluginKey);
        if(!rack||found==snapshot.end())return;
        const auto changed=rack->reloadedSlots();
        for(std::size_t slot=0;slot<changed.size();++slot)
            if(changed[slot])found->second.preparedHalionPrograms[slot]="reload";
    }
    void captureSonicVoice(PluginAssignment& spec,HostedInstrument& voice,const PluginChannels& routes,bool manualEditor){
        voice.processor().getStateInformation(spec.state);
        spec.preparedSonicGmSounds={};
        if(manualEditor||editing||spec.state.isEmpty()){
            spec.preparedHalionPrograms={};
            return;
        }
        const auto now=std::chrono::steady_clock::now();
        for(std::size_t midi=0;midi<routes.size();++midi){
            if(!routes[midi]||midi==9||!spec.preparedHalionPrograms[midi].empty())continue;
            const auto program=voice.savableProgram(midi);
            if(!program)continue;
            const auto changed=voice.programChangedAt(midi);
            if(changed!=std::chrono::steady_clock::time_point{}&&now<changed+sonicProgramLead)continue;
            const auto name=spec.programs.find(*program);
            if(name!=spec.programs.end())
                spec.preparedSonicGmSounds[midi]=PreparedSonicGmSound{*routes[midi],*program,name->second};
        }
    }
    void preservePreparedSonicStart(HostedInstrument& voice,const PluginChannels& routes){
        if(!sonicStartSnapshotPending||!sonicMultiBeforePreload||!rack||rack->hasAppliedPerformance()||editing||
            audio.midiPerformanceRunning()||audio.auditioning()||
            voice.programPreparationReadyAt()>std::chrono::steady_clock::now())return;
        // In the rest-only plan there are no temporary spare slots. Save the
        // starting sounds before playback can change the sound or mixer state.
        auto prepared=*sonicMultiBeforePreload;
        captureSonicVoice(prepared,voice,routes,false);
        if(!prepared.state.isEmpty())sonicMultiBeforePreload=std::move(prepared);
        sonicStartSnapshotPending=false;
    }
    void capture(Specs& snapshot){
        const auto routes=defaultPluginChannels(snapshot);
        const bool manualEditor=defaultEditorVisible();
        audio.withAudioPaused([&]{
            invalidateReloadedSlots(snapshot);
            for(auto& [channel,spec]:snapshot){
                const auto found=voices.find(channel);
                if(found==voices.end())continue;
                if(channel==defaultPluginKey&&sonicMultiBeforePreload){
                    if(!manualEditor)preservePreparedSonicStart(*found->second,routes);
                    const auto& original=*sonicMultiBeforePreload;
                    spec.state=original.state;
                    spec.preparedHalionPrograms=original.preparedHalionPrograms;
                    spec.preparedSonicGmSounds=original.preparedSonicGmSounds;
                    continue;
                }
                if(channel==defaultPluginKey&&supportsSonicGmSounds(spec.description))
                    captureSonicVoice(spec,*found->second,routes,manualEditor);
                else found->second->processor().getStateInformation(spec.state);
            }
        });
    }
    void store(){
        if(invalid||loading||editing||assignments.empty())return;
        auto snapshot=assignments;
        capture(snapshot);
        save(encodePluginAssignments(snapshot));
        assignments=std::move(snapshot);
    }
    void restoreSonicMulti(){
        if(!sonicMultiBeforePreload)return;
        auto& entry=assignments.at(defaultPluginKey);
        auto& voice=*voices.at(defaultPluginKey);
        const auto& original=*sonicMultiBeforePreload;
        audio.withAudioPaused([&]{
            voice.processor().setStateInformation(original.state.getData(),static_cast<int>(original.state.getSize()));
            for(std::size_t slot=0;slot<16;++slot)voice.forgetSelectedProgram(slot);
            restorePreparedSonic(voice,original,defaultPluginChannels(assignments));
        });
        entry.preparedHalionPrograms=original.preparedHalionPrograms;
        entry.preparedSonicGmSounds=original.preparedSonicGmSounds;
        sonicMultiBeforePreload.reset();
    }
    std::string defaultError() const{
        const auto found=unavailable.find(defaultPluginKey);
        if(found==unavailable.end()||std::ranges::none_of(defaultPluginChannels(assignments),
            [](const auto& channel){return channel.has_value();}))return {};
        return found->second;
    }
    void selectDefault(std::optional<HalionProduct> product,bool pin,std::function<bool()> commit){
        if(!canEdit()||loading||editing)throw std::runtime_error("Wait for the instruments to finish loading and stop playback");
        if(invalid)throw std::runtime_error("The Project plug-in settings could not be read");
        const auto revision=project;
        auto complete=[weak=weak_from_this(),revision,product,pin,commit=std::move(commit)]
            (std::shared_ptr<HostedInstrument> voice,std::string error) mutable{
            const auto self=weak.lock();
            if(!self||self->project!=revision)return;
            self->editing=false;self->refreshNeeded=true;
            if(!error.empty()){self->notice(error);return;}
            if(!self->canEdit()){self->notice("Stop playback or capture before changing the default synthesizer.");return;}
            try{
                if(!pin){commit();return;}
                auto next=self->assignments;
                self->capture(next);
                auto nextVoices=self->voices;
                if(product){
                    auto entry=halionDefaultAssignment(*product);
                    voice->processor().fillInPluginDescription(entry.description);
                    voice->processor().getStateInformation(entry.state);
                    next.insert_or_assign(defaultPluginKey,std::move(entry));
                    nextVoices.insert_or_assign(defaultPluginKey,std::move(voice));
                }else{
                    next.erase(defaultPluginKey);
                    nextVoices.erase(defaultPluginKey);
                }
                const auto data=encodePluginAssignments(next);
                self->attach(nextVoices,next);
                try{
                    if(!commit()){self->attach(self->voices,self->assignments);return;}
                    self->save(data);
                }catch(...){self->attach(self->voices,self->assignments);throw;}
                self->vst3Editors.erase(defaultPluginKey);
                self->editors.erase(defaultPluginKey);
                self->unavailable.erase(defaultPluginKey);
                self->assignments=std::move(next);
                self->voices=std::move(nextVoices);
                self->status=product==HalionProduct::sonic
                    ?"Open the Sonic editor to enable GM Mode, or load a saved Multi.":juce::String{};
                self->refresh();
            }catch(const std::exception& e){self->notice(e.what());}
        };
        if(!product){complete({},{});return;}
        editing=true;refreshNeeded=true;refresh();
        load(halionDefaultAssignment(*product),[product=*product,complete=std::move(complete)](auto voice,auto error) mutable{
            if(!voice&&error.empty())error=std::string(halionPluginName(product))+" could not be initialized";
            complete(std::move(voice),std::move(error));
        });
    }
    void apply(Specs next,PluginRack::Voices nextVoices,std::optional<std::uint32_t> replaced){
        const auto data=encodePluginAssignments(next);
        attach(nextVoices,next);
        try{save(data);}
        catch(...){attach(voices,assignments);throw;}
        if(replaced){
            audioUnitEditors.erase(*replaced);
            vst3Editors.erase(*replaced);
            editors.erase(*replaced);
            unavailable.erase(*replaced);
        }
        voices=std::move(nextVoices);assignments=std::move(next);
        invalid=false;status.clear();
        refreshNeeded=true;refresh();
    }
    void assign(juce::int64 number,int index,bool shared){
        if(!canEdit()||loading||editing)return;
        if(number<1||number>juce::int64(maximumPluginPChannel)+1){notice("Enter a valid PChannel number");return;}
        if(!juce::isPositiveAndBelow(index,static_cast<int>(choices.size()))){notice("Choose an instrument");return;}
        const auto channel=static_cast<std::uint32_t>(number-1);
        if(assignments.size()-assignments.contains(defaultPluginKey)==maximumPluginAssignments&&!assignments.contains(channel)){
            notice("This Project already has 64 plug-in instruments");return;
        }
        PluginAssignment entry{channel,choices[index],{},{},{}};
        if(shared){
            if(!supportsSharedPluginChannels(entry.description)){notice("Choose HALion 7 or HALion Sonic VST3");return;}
            if(channel>maximumPluginPChannel-15){notice("Enter a starting PChannel with room for 16 channels");return;}
            entry.sharedChannels.emplace();
            for(std::uint32_t midiChannel=0;midiChannel<16;++midiChannel)
                (*entry.sharedChannels)[midiChannel]=channel+midiChannel;
        }
        const auto requested=pluginChannels(entry);
        for(const auto& [key,existing]:assignments){
            if(key==channel||key==defaultPluginKey)continue;
            for(const auto route:pluginChannels(existing)){
                if(route&&std::ranges::find(requested,route)!=requested.end()){
                    notice("PChannel "+std::to_string(std::uint64_t(*route)+1)+" is already assigned");return;
                }
            }
        }
        replaceInstrument(std::move(entry));
    }
    void replaceInstrument(PluginAssignment entry,juce::MemoryBlock preset={}){
        const auto channel=entry.pchannel;
        const auto revision=project;
        editing=true;refreshNeeded=true;refresh();
        load(entry,[weak=weak_from_this(),revision,entry,channel](auto voice,auto error) mutable{
            auto self=weak.lock();
            if(!self||self->project!=revision)return;
            self->editing=false;self->refreshNeeded=true;
            if(!voice){self->notice(error.empty()?"The instrument could not be opened":error);return;}
            if(!self->canEdit()){self->notice("Stop playback or capture before changing instruments.");return;}
            try{
                auto next=self->assignments;
                self->capture(next);
                voice->processor().fillInPluginDescription(entry.description);
                voice->processor().getStateInformation(entry.state);
                next.insert_or_assign(channel,std::move(entry));
                auto nextVoices=self->voices;
                nextVoices.insert_or_assign(channel,std::move(voice));
                self->apply(std::move(next),std::move(nextVoices),channel);
            }catch(const std::exception& e){self->notice(e.what());}
        },std::move(preset));
    }
    void remove(std::uint32_t channel){
        if(!canEdit()||loading||editing)return;
        if(channel==defaultPluginKey){notice("Change the default synthesizer in MIDI/Performance Options.");return;}
        try{
            auto next=assignments;next.erase(channel);capture(next);
            auto nextVoices=voices;nextVoices.erase(channel);
            apply(std::move(next),std::move(nextVoices),channel);
        }catch(const std::exception& e){notice(e.what());}
    }
    void editRoutes(std::uint32_t channel){
        if(!canEdit()||loading||editing)return;
        if(channel==defaultPluginKey){notice("The default synthesizer routes PChannels 1–16 automatically.");return;}
        const auto found=assignments.find(channel);
        if(found==assignments.end()||!found->second.sharedChannels)return;
        juce::StringArray values;
        for(const auto route:*found->second.sharedChannels)
            values.add(route?juce::String(std::uint64_t(*route)+1):"-");
        if(!routeSheet)routeSheet=std::make_unique<AppKitTextEntrySheet>();
        const auto revision=project;
        routeSheet->show(dialog->nativeView(),{"Edit MIDI Routes",
            "Enter 16 PChannels in MIDI channel order, separated by commas. Keep the first PChannel. Use a dash for an unused input.",
            "PChannels", "Apply", 90, "MIDI routes unavailable", nullptr, true, "PChannels"},
            values.joinIntoString(", ").toStdString(),[weak=weak_from_this(),revision,channel](auto text){
                auto self=weak.lock();
                if(!self||self->project!=revision||!text||!self->canEdit()||self->loading||self->editing)return;
                try{
                    auto next=self->assignments;
                    auto& routes=*next.at(channel).sharedChannels;
                    const auto tokens=juce::StringArray::fromTokens(juce::String(*text),",","");
                    if(tokens.size()!=static_cast<int>(routes.size()))throw std::runtime_error("Enter exactly 16 PChannels or dashes");
                    for(int i=0;i<tokens.size();++i){
                        const auto token=tokens[i].trim().toStdString();
                        if(token=="-"){routes[i].reset();continue;}
                        std::uint64_t value=0;
                        const auto [end,error]=std::from_chars(token.data(),token.data()+token.size(),value);
                        if(error!=std::errc{}||end!=token.data()+token.size()||value==0||value>std::uint64_t(maximumPluginPChannel)+1)
                            throw std::runtime_error("Enter a valid PChannel number or a dash");
                        routes[i]=static_cast<std::uint32_t>(value-1);
                    }
                    if(routes.front()!=channel)throw std::runtime_error("Keep the first PChannel of the shared instrument");
                    if(routes==*self->assignments.at(channel).sharedChannels)return;
                    self->capture(next);
                    self->apply(std::move(next),self->voices,std::nullopt);
                }catch(const std::exception& e){self->notice(e.what());}
            });
    }
    PluginPrograms gmSounds(std::uint32_t pchannel) const {
        for(const auto& [key,entry]:assignments){
            if(!entry.sharedChannels||entry.programs.empty())continue;
            const auto routes=key==defaultPluginKey?defaultPluginChannels(assignments):*entry.sharedChannels;
            const auto route=std::ranges::find(routes,std::optional(pchannel));
            if(route!=routes.end()&&route-routes.begin()!=9)return entry.programs;
        }
        return {};
    }
    GmSoundWait primeGmSounds(std::span<const dm::BandEvent> bands,const music::TempoMap& tempo,double startSeconds){
        if(!audio.stats().outputReady||audio.midiPerformanceRunning()||audio.auditioning())return {};
        if(std::ranges::none_of(assignments,[](const auto& item){return !item.second.programs.empty();}))return {};
        std::chrono::steady_clock::time_point readyAt;
        std::set<juce::String> pending;
        audio.withAudioPaused([&]{
            for(const auto& [key,entry]:assignments){
                const auto found=voices.find(key);
                if(found!=voices.end()){
                    const auto routes=key==defaultPluginKey?defaultPluginChannels(assignments):pluginChannels(entry);
                    const auto& programs=key==defaultPluginKey?routing.sonicPrograms:SonicBandPrograms{};
                    const auto deadline=selectBandSounds(*found->second,entry,routes,bands,tempo,startSeconds,&pending,programs);
                    if(key==defaultPluginKey&&supportsSonicGmSounds(entry.description)){
                        const bool editorVisible=defaultEditorVisible();
                        if(deadline<=std::chrono::steady_clock::now()){
                            if(!editorVisible)preservePreparedSonicStart(*found->second,routes);
                            copySonicSlotMix(*found->second,routing.alternates);
                            // Sonic also reports state changes when it completes a Program Change sent by Producer.
                            if(editorVisible)preparedSonicEditorState=found->second->nonParameterStateRevision();
                        }else if(!editorVisible&&sonicMultiBeforePreload&&routing.alternates.empty()&&rack&&
                            !rack->hasAppliedPerformance()){
                            sonicStartSnapshotPending=true;
                        }
                    }
                    readyAt=std::max(readyAt,deadline);
                }
            }
        });
        const auto now=std::chrono::steady_clock::now();
        if(readyAt<=now)return {};
        juce::StringArray names;
        for(const auto& name:pending)names.add(name);
        return {static_cast<int>(std::chrono::ceil<std::chrono::milliseconds>(readyAt-now).count()),
            names.joinIntoString(", ").toStdString()};
    }
    void stopHalionAudition(bool close){
        if(!audition)return;
        ++audition->generation;
        audition->pending.reset();
        audio.stopIsolatedAudition();
        if(close)audition.reset();
    }
    std::optional<std::uint8_t> auditionSlot(bool sonic,std::uint32_t pchannel,std::bitset<16> used,
            const PluginAssignment& entry,const dm::SegmentView* primary,const std::filesystem::path& primaryProject) const {
        if(sonic){
            // Reserve only unused slots. MIDI channel 10 is fixed to the GM kit.
            if(pchannel==9)return used.test(9)?std::nullopt:std::optional<std::uint8_t>{9};
            used.set(9);
            for(const auto& alternate:routing.alternates)if(alternate.slot<used.size())used.set(alternate.slot);
            for(std::size_t slot=16;slot-- > 0;)
                if(!used[slot]&&entry.preparedHalionPrograms[slot].empty())return static_cast<std::uint8_t>(slot);
            return {};
        }
        std::bitset<32> reserved;
        for(const auto& alternate:routing.alternates)reserved.set(alternate.slot);
        if(primary){
            const auto plan=bandProgramPlan(assignments,entry,*primary,music::TempoMap(primary->tempos),0,{},primaryProject);
            for(const auto& alternate:plan.alternates)reserved.set(alternate.slot);
        }
        // B1 contains the loader. Band switches allocate the lower B slots first.
        for(std::size_t slot=32;slot-- > 17;)
            if(!reserved[slot])return static_cast<std::uint8_t>(slot);
        return {};
    }
    void finishAudition(const std::shared_ptr<Audition>& state,std::uint64_t generation,std::string error){
        if(audition!=state||state->generation!=generation||!state->pending)return;
        const auto percussion=state->pending->percussion;
        auto result=std::move(state->pending->result);
        state->pending.reset();
        if(error.empty())try{
            if(!canEdit()||loading||editing||!voices.contains(defaultPluginKey)||voices.at(defaultPluginKey)!=state->original)
                throw std::runtime_error("Stop playback before auditioning a HALion Program.");
            engine::SegmentPlayback phrase;
            constexpr auto quarter=music::clocksPerQuarter;
            phrase.length=quarter*2;
            phrase.notes={{0,quarter/2,0,percussion?std::uint8_t{36}:std::uint8_t{60},85},
                          {quarter/2,quarter,0,percussion?std::uint8_t{38}:std::uint8_t{67},85}};
            audio.audition(std::move(phrase),std::make_shared<PluginRack>(state->voice,state->slot));
        }catch(const std::exception& e){error=e.what();}
        if(!error.empty()){result(false,std::move(error));return;}
        result(true,{});
        juce::Timer::callAfterDelay(1350,[weak=weak_from_this(),audition=std::weak_ptr(state),generation,result=std::move(result)]{
            const auto self=weak.lock();
            const auto state=audition.lock();
            if(!self||!state||self->audition!=state||state->generation!=generation)return;
            self->stopHalionAudition(false);
            result(false,{});
        });
    }
    void prepareSonicFactoryPrograms(std::vector<dm::HalionProgramReference> programs,std::function<bool()> current,
            std::function<void(std::string)> complete){
        const auto self=weak_from_this();
        juce::MessageManager::callAsync([self,programs=std::move(programs),current=std::move(current),complete=std::move(complete)]{
            if(!current())return;
            const auto owner=self.lock();
            if(!owner)return;
            try{
                const auto catalog=readHalionFactoryPresets(HalionProduct::sonic);
                auto task=std::make_shared<HalionProgramLoad>();
                for(auto program:programs){
                    if(owner->sonicFactoryPrograms.contains(program.location))continue;
                    const auto* preset=findHalionFactoryProgram(catalog,program);
                    if(!preset)throw std::runtime_error("HALion Sonic Program or library is unavailable: "+program.name);
                    auto key=std::exchange(program.location,preset->uri);
                    task->commands.push_back({"1",std::move(program),false,16,std::move(key)});
                }
                if(task->commands.empty()){complete({});return;}
                task->currentProject=current;
                task->done=[complete](auto,std::string problem){complete(std::move(problem));};
                task->consume=[self](const auto& command,const auto& directory){
                    const auto owner=self.lock();
                    if(!owner)return;
                    try{
                        owner->sonicFactoryPrograms.insert_or_assign(command.cacheKey,
                            readHalionProgramFile(directory/"export.vstpreset",HalionProduct::sonic));
                    }catch(const std::exception& e){
                        throw std::runtime_error("HALion 7 could not prepare "+command.program.name+" for Sonic: "+e.what());
                    }
                };
                const auto check=std::make_shared<std::unique_ptr<HalionStartupCheck>>();
                *check=std::make_unique<HalionStartupCheck>(HalionProduct::full,[self,task,check](std::string problem){
                    check->reset();
                    const auto owner=self.lock();
                    if(!owner||!task->currentProject())return;
                    if(!problem.empty()){
                        task->done({},"HALion 7 is required to prepare the Sonic factory Programs. "+problem);
                        return;
                    }
                    try{
                        auto assignment=halionDefaultAssignment(HalionProduct::full);
                        assignment.description=findHalionPlugin(owner->factory,HalionProduct::full);
                        auto preset=bundledHalionPreset("HalionSonicExporter.vstpreset");
                        const auto output=owner->audio.stats();
                        const auto rate=output.sampleRate>0?output.sampleRate:48000;
                        const auto block=static_cast<int>(output.bufferFrames?output.bufferFrames:512);
                        loadPluginVoice(owner->factory,std::move(assignment),rate,block,false,
                            [task,preset=std::move(preset),rate,block](auto voice,std::string error){
                                if(!task->currentProject())return;
                                if(!voice){task->done({},std::move(error));return;}
                                try{
                                    voice->prepare(rate,block);
                                    auto* client=voice->processor().getVST3Client();
                                    if(!client||!client->setPreset(preset))
                                        throw std::runtime_error("HALion 7 could not open the Sonic Program exporter");
                                    task->voice=std::move(voice);
                                    task->step();
                                }catch(const std::exception& e){task->done({},e.what());}
                            });
                    }catch(const std::exception& e){task->done({},e.what());}
                });
            }catch(const std::exception& e){complete(e.what());}
        });
    }
    void loadAuditionProgram(const std::shared_ptr<Audition>& state){
        if(audition!=state||!state->pending)return;
        const auto generation=state->generation;
        const auto current=[weak=weak_from_this(),audition=std::weak_ptr(state),generation]{
            const auto self=weak.lock();
            const auto state=audition.lock();
            return self&&state&&self->audition==state&&state->generation==generation;
        };
        const Loaded complete=[weak=weak_from_this(),audition=std::weak_ptr(state),generation](auto,std::string error){
            if(const auto self=weak.lock())if(const auto state=audition.lock())self->finishAudition(state,generation,std::move(error));
        };
        try{
            const auto& entry=assignments.at(defaultPluginKey);
            const auto& request=*state->pending;
            if(!supportsSonicGmSounds(entry.description)){
                auto load=std::make_shared<HalionProgramLoad>();
                load->voice=state->voice;
                load->commands={{std::to_string(state->slot+1),request.program}};
                load->currentProject=current;
                load->done=complete;
                load->step();
                return;
            }
            auto readyAt=std::chrono::steady_clock::now();
            const auto number=halionGmMidiProgram(request.gmNumber);
            const bool registered=registeredSonicProgram(entry,request.program,state->slot,
                request.gmNumber==129?0x80000000u:number.value_or(128));
            const bool local=request.program.source==dm::HalionProgramSource::localFile;
            if(local||(!registered&&request.program.location.starts_with("vstsound://"))){
                formats::Bytes file;
                const formats::Bytes* bytes=nullptr;
                if(local){
                    file=readHalionProgramFile(request.program.location,HalionProduct::sonic);
                    bytes=&file;
                }else if(const auto cached=sonicFactoryPrograms.find(request.program.location);cached!=sonicFactoryPrograms.end()){
                    bytes=&cached->second;
                }else{
                    prepareSonicFactoryPrograms({request.program},current,[weak=weak_from_this(),state,complete](std::string error){
                        if(!error.empty()){complete({},std::move(error));return;}
                        if(const auto self=weak.lock())self->loadAuditionProgram(state);
                    });
                    return;
                }
                if(!loadVst3SlotProgram(state->voice->processor(),state->slot,*bytes))
                    throw std::runtime_error("HALion Sonic could not load "+request.program.name+" in the audition Slot.");
                state->voice->forgetSelectedProgram(state->slot);
                readyAt+=sonicProgramLead;
            }else if(state->slot!=9){
                if(!registered||!number)
                    throw std::runtime_error("Register this Program in HALion Sonic GM Sound Names before auditioning it.");
                const auto settled=state->voice->prepareProgram(state->slot,*number);
                if(settled==std::chrono::steady_clock::time_point{})
                    throw std::runtime_error("HALion Sonic does not expose Program Change for the audition Slot.");
                readyAt=std::max(readyAt,settled);
            }
            auto load=std::make_shared<HalionWarmup>();
            load->voice=state->voice;
            load->readyAt=readyAt;
            load->current=current;
            load->done=complete;
            load->step();
        }catch(const std::exception& e){complete({},e.what());}
    }
    void auditionHalionProgram(std::uint32_t channel,std::bitset<16> used,const dm::SegmentView* primary,
            const std::filesystem::path& primaryProject,
            const dm::HalionProgramReference& program,int gmNumber,AuditionResult result){
        stopHalionAudition(false);
        try{
            if(!canEdit()||loading||editing||!audio.stats().outputReady)
                throw std::runtime_error("Audition is available when playback is stopped and the instruments are ready.");
            const auto live=voices.find(defaultPluginKey);
            if(live==voices.end()||channel>=16||!defaultPluginChannels(assignments)[channel])
                throw std::runtime_error("This PChannel does not use the default HALion.");
            const auto& entry=assignments.at(defaultPluginKey);
            const auto sonic=supportsSonicGmSounds(entry.description);
            const auto slot=auditionSlot(sonic,channel,used,entry,primary,primaryProject);
            if(!slot)throw std::runtime_error("No HALion Slot is free for auditioning. You can still choose the Program.");
            if(!audition||audition->original!=live->second||audition->slot!=*slot){
                audition=std::make_shared<Audition>();
                audition->original=live->second;
                audition->slot=*slot;
            }
            const auto state=audition;
            state->pending=Audition::Request{program,gmNumber,channel==9||gmNumber>=129,result};
            if(state->voice){loadAuditionProgram(state);return;}
            if(state->loading)return;

            auto snapshot=entry;
            audio.withAudioPaused([&]{live->second->processor().getStateInformation(snapshot.state);});
            if(snapshot.state.isEmpty())throw std::runtime_error("HALion could not copy the Multi for auditioning.");
            const auto output=audio.stats();
            const auto block=static_cast<int>(std::max(1u,output.bufferFrames));
            state->check=std::make_unique<HalionStartupCheck>(sonic?HalionProduct::sonic:HalionProduct::full,
                [weak=weak_from_this(),audition=std::weak_ptr(state),snapshot=std::move(snapshot),rate=output.sampleRate,block](std::string error) mutable {
                    const auto self=weak.lock();
                    const auto state=audition.lock();
                    if(!self||!state||self->audition!=state)return;
                    state->check.reset();
                    const Loaded ready=[weak,audition](auto voice,std::string error){
                        const auto self=weak.lock();
                        const auto state=audition.lock();
                        if(!self||!state||self->audition!=state)return;
                        state->loading=false;
                        state->voice=std::move(voice);
                        if(state->voice)self->loadAuditionProgram(state);
                        else self->finishAudition(state,state->generation,error.empty()?"HALion could not start the audition instance.":std::move(error));
                    };
                    if(!error.empty()||!state->pending){ready({},std::move(error));return;}
                    loadPluginVoice(self->factory,std::move(snapshot),rate,block,false,
                        [ready,rate,block](auto voice,std::string error){
                            if(!voice){ready({},std::move(error));return;}
                            prepareHalion(std::move(voice),rate,block,ready);
                        });
                });
            state->loading=true;
        }catch(const std::exception& e){
            if(audition)audition->pending.reset();
            result(false,e.what());
        }
    }
    bool applySonicBandPrograms(SonicProgramPlan plan,HalionBandPlan bands,std::function<void(std::string)> complete){
        if(!plan.uncached.empty())throw std::runtime_error("HALion Sonic factory Programs are still loading");
        const auto& voice=voices.at(defaultPluginKey);
        audio.withAudioPaused([&]{loadSonicPrograms(*voice,plan);});
        assignments.at(defaultPluginKey).preparedHalionPrograms=std::move(plan.prepared);
        std::optional<PluginAssignment> originalMulti;
        if(!bands.alternates.empty()||(!bands.sonicRests.empty()&&!defaultEditorVisible())){
            auto snapshot=assignments;
            capture(snapshot);
            originalMulti=std::move(snapshot.at(defaultPluginKey));
            if(originalMulti->state.isEmpty())
                throw std::runtime_error("HALion Sonic could not preserve the Multi before Band preparation");
        }
        attach(voices,assignments,std::move(bands));
        sonicMultiBeforePreload=std::move(originalMulti);
        if(plan.loads.empty())return false;
        auto warmup=std::make_shared<HalionWarmup>();
        warmup->voice=voice;
        warmup->liveAudio=&audio;
        warmup->readyAt=std::chrono::steady_clock::now()+sonicProgramLead;
        const auto self=weak_from_this();
        const auto revision=project;
        warmup->current=[self,revision]{const auto locked=self.lock();return locked&&locked->project==revision;};
        warmup->done=[self,revision,complete=std::move(complete)](auto,std::string error) mutable {
            if(const auto locked=self.lock();locked&&locked->project==revision){
                locked->editing=false;locked->refreshNeeded=true;locked->refresh();
                complete(std::move(error));
            }
        };
        editing=true;refreshNeeded=true;refresh();
        warmup->step();
        return true;
    }
    bool prepareBandPrograms(const dm::SegmentView& segment,const music::TempoMap& tempo,double startSeconds,std::string scoreKey,
            const std::filesystem::path& projectFile,std::function<void(std::string)> complete){
        const auto entry=assignments.find(defaultPluginKey);
        const auto voice=voices.find(defaultPluginKey);
        if(entry==assignments.end()||voice==voices.end())return false;
        if(supportsSonicGmSounds(entry->second.description)){
            if(defaultEditorVisible()&&preparedSonicEditorState!=voice->second->nonParameterStateRevision())
                invalidateSonicPrograms(defaultPluginKey,true);
            auto bands=segment.bands.size()>1?sonicBandPlan(assignments,entry->second,segment,tempo,
                defaultEditorVisible()?std::bitset<16>{}.set():sonicOccupiedChannels()):HalionBandPlan{};
            if(!bands.sonicRests.empty())bands.scoreKey=std::move(scoreKey);
            auto plan=sonicProgramPlan(assignments,entry->second,segment,projectFile,sonicFactoryPrograms);
            const bool sameRoutes=routing.alternates==bands.alternates&&routing.sonicPrograms==bands.sonicPrograms&&
                routing.sonicRests==bands.sonicRests&&routing.scoreKey==bands.scoreKey;
            if(sameRoutes&&entry->second.preparedHalionPrograms==plan.prepared){
                halionBandNotice=std::move(bands.notice);
                return false;
            }
            if(!canEdit()||loading||editing)throw std::runtime_error("Stop playback or capture before loading HALion Sonic Programs");
            if(sonicMultiBeforePreload){
                restoreSonicMulti();
                attach(voices,assignments);
                plan=sonicProgramPlan(assignments,entry->second,segment,projectFile,sonicFactoryPrograms);
            }
            if(!plan.uncached.empty()){
                editing=true;refreshNeeded=true;refresh();
                const auto self=weak_from_this();
                const auto revision=project;
                prepareSonicFactoryPrograms(std::move(plan.uncached),
                    [self,revision]{const auto owner=self.lock();return owner&&owner->project==revision;},
                    [self,revision,segment,bands=std::move(bands),projectFile,
                        complete=std::move(complete)](std::string problem) mutable {
                        const auto owner=self.lock();
                        if(!owner||owner->project!=revision)return;
                        owner->editing=false;owner->refreshNeeded=true;owner->refresh();
                        if(problem.empty())try{
                            if(owner->audio.midiPerformanceRunning()||owner->audio.auditioning())
                                throw std::runtime_error("Stop playback or capture before loading HALion Sonic Programs");
                            const auto& entry=owner->assignments.at(defaultPluginKey);
                            auto prepared=sonicProgramPlan(owner->assignments,entry,segment,projectFile,owner->sonicFactoryPrograms);
                            if(owner->applySonicBandPrograms(std::move(prepared),std::move(bands),complete))return;
                        }catch(const std::exception& e){problem=e.what();}
                        complete(std::move(problem));
                    });
                return true;
            }
            return applySonicBandPrograms(std::move(plan),std::move(bands),std::move(complete));
        }
        const bool reloadIssued=rack&&rack->reloadedSlots().any();
        if(reloadIssued&&canEdit()&&!loading&&!editing){
            rack->cancelReloads();
            invalidateReloadedSlots(assignments);
        }
        auto plan=bandProgramPlan(assignments,entry->second,segment,tempo,startSeconds,std::move(scoreKey),projectFile);
        const bool changesRoutes=reloadIssued||routing.alternates!=plan.alternates||routing.reused!=plan.reused||
            routing.reloads!=plan.reloads||routing.unavailable!=plan.unavailable||
            (!plan.reloads.empty()&&routing.scoreKey!=plan.scoreKey);
        if((changesRoutes||!plan.commands.empty())&&(!canEdit()||loading||editing))
            throw std::runtime_error("Stop playback or capture before loading the starting HALion Programs.");
        if(plan.commands.empty()){
            if(changesRoutes)attach(voices,assignments,std::move(plan));
            else halionBandNotice=halionBandStatus(plan,assignments);
            return false;
        }
        auto task=std::make_shared<HalionProgramLoad>();
        task->voice=voice->second;
        task->liveAudio=&audio;
        task->commands=std::move(plan.commands);
        const auto self=weak_from_this();
        const auto revision=project;
        task->currentProject=[self,revision]{const auto locked=self.lock();return locked&&locked->project==revision;};
        task->assigned=[self,revision](const HalionLoadCommand& command,bool routed){
            if(const auto locked=self.lock();locked&&locked->project==revision){
                auto& previous=locked->assignments.at(defaultPluginKey).preparedHalionPrograms[command.bandSlot];
                previous=command.cacheKey;
                if(command.inheritOutputFrom&&!routed)previous+=unverifiedHalionOutput;
            }
        };
        task->done=[self,revision,changesRoutes,complete=std::move(complete),plan=std::move(plan)](auto,std::string error) mutable {
            if(const auto locked=self.lock();locked&&locked->project==revision){
                if(error.empty())try{
                    if(changesRoutes)locked->attach(locked->voices,locked->assignments,std::move(plan));
                    else locked->halionBandNotice=halionBandStatus(plan,locked->assignments);
                }catch(const std::exception& e){error=e.what();}
                locked->editing=false;locked->refreshNeeded=true;locked->refresh();
                complete(std::move(error));
            }
        };
        editing=true;refreshNeeded=true;refresh();
        juce::Timer::callAfterDelay(1,[task]{task->step();});
        return true;
    }
    void editGmSounds(std::uint32_t channel){
        if(!canEdit()||loading||editing)return;
        const auto found=assignments.find(channel);
        if(found==assignments.end()||!found->second.sharedChannels||!supportsSonicGmSounds(found->second.description))return;
        juce::StringArray names;
        for(const auto& [number,name]:found->second.programs)
            names.add(juce::String(static_cast<int>(number)+1)+"="+name);
        if(!gmSoundSheet)gmSoundSheet=std::make_unique<AppKitTextEntrySheet>();
        const auto revision=project;
        gmSoundSheet->show(dialog->nativeView(),{"HALion Sonic GM Sound Names",
            "Enable GM Mode in HALion Sonic. Enter Factory GM for the factory names or enter your assigned names as 127=My Organ | 1=My Piano. Clear the field to disable switching.",
            "GM Sounds", "Apply", 90, "GM Sound names unavailable", nullptr, true, "GM Sound names"},
            names.joinIntoString(" | ").toStdString(),[weak=weak_from_this(),revision,channel](auto text){
                const auto self=weak.lock();
                if(!self||self->project!=revision||!text||!self->canEdit()||self->loading||self->editing)return;
                try{
                    PluginPrograms names;
                    const auto input=juce::String(*text).trim();
                    if(input.equalsIgnoreCase("Factory GM")){
                        for(const auto& preset:readHalionFactoryPresets())
                            if(const auto number=halionGmMidiProgram(preset.gmNumber);number&&preset.library=="Sonic Selection")
                                names.try_emplace(*number,juce::String(preset.name));
                        if(names.size()!=128)throw std::runtime_error("HALion Sonic factory GM names are unavailable");
                    }else if(input.isNotEmpty()){
                        for(const auto& field:juce::StringArray::fromTokens(input,"|","")){
                            const auto part=field.indexOfChar('=');
                            if(part<1)throw std::runtime_error("Enter GM Sound names as number=name");
                            const auto number=field.substring(0,part).trim().toStdString();
                            unsigned value{};
                            const auto [end,result]=std::from_chars(number.data(),number.data()+number.size(),value);
                            if(result!=std::errc{}||end!=number.data()+number.size()||value<1||value>128||
                                !names.emplace(static_cast<std::uint8_t>(value-1),field.substring(part+1).trim()).second)
                                throw std::runtime_error("Use a unique GM Sound number from 1 to 128");
                        }
                    }
                    auto next=self->assignments;
                    auto& entry=next.at(channel);
                    if(entry.programs==names)return;
                    entry.programs=std::move(names);
                    self->invalidateSonicPrograms(channel,false);
                    self->capture(next);
                    self->apply(std::move(next),self->voices,std::nullopt);
                }catch(const std::exception& e){self->notice(e.what());}
            });
    }
    bool canEditAutomation(std::uint32_t channel) const {
        return channel==defaultPluginKey&&canEdit()&&!loading&&!editing&&voices.contains(channel)&&
            !(automationWindow&&automationWindow->active());
    }
    void editAutomation(std::uint32_t channel,void* parent=nullptr){
        if(!canEditAutomation(channel))return;
        auto* presenter=parent?parent:dialog->nativeView();
        try{
            auto context=automationContext();
            auto parameters=halionAutomationParameters(voices.at(channel)->processor());
            std::vector<std::uint32_t> channels;
            for(const auto& available:defaultPluginChannels(assignments))
                if(available)channels.push_back(*available);
            if(channels.empty())throw std::runtime_error("No PChannel is assigned to the default HALion.");
            std::vector<HalionAutomationInput> inputs;
            for(const auto& route:assignments.at(channel).automation){
                const auto key=std::pair{route.pchannel,route.controller};
                inputs.push_back({route.pchannel,route.controller,route.name,context.usedControllers.erase(key)!=0});
            }
            for(const auto& [pchannel,controller]:context.usedControllers)
                inputs.push_back({pchannel,controller,{},true});
            std::optional<HalionAutomationWindow::SequencePart> part;
            if(context.part&&std::ranges::find(channels,context.part->channel)!=channels.end())
                part=HalionAutomationWindow::SequencePart{context.part->channel,context.part->name};
            if(!automationWindow)automationWindow=std::make_unique<HalionAutomationWindow>();
            const auto revision=project;
            const std::weak_ptr<HostedInstrument> voice=voices.at(channel);
            auto weak=weak_from_this();
            HalionAutomationWindow::AddParameterLane createLane;
            if(context.addParameterLane)createLane=[weak,revision,voice,create=std::move(context.addParameterLane)](
                    const HalionAutomationParameter& parameter,std::uint32_t pchannel)->std::string{
                const auto self=weak.lock();
                const auto selected=voice.lock();
                if(!self||self->project!=revision||!self->canEdit()||self->loading||self->editing||
                    !selected||!self->voices.contains(defaultPluginKey)||self->voices.at(defaultPluginKey)!=selected)
                    return "The default instrument changed. Open HALion Automation again.";
                const auto routes=defaultPluginChannels(self->assignments);
                const auto& number=parameter.id;
                std::uint32_t id=0;
                const auto [end,error]=std::from_chars(number.data(),number.data()+number.size(),id);
                if(error!=std::errc{}||end!=number.data()+number.size()||pchannel>=routes.size()||!routes[pchannel]||
                    !findHalionAutomation(selected->processor(),parameter.name,number))
                    return "This parameter or PChannel changed. Open HALion Automation again.";
                try{
                    const auto& description=self->assignments.at(defaultPluginKey).description;
                    const auto product=supportsSonicGmSounds(description)?HalionProduct::sonic:HalionProduct::full;
                    create({halionAutomationComponent(product),id,pchannel,parameter.name});
                    return {};
                }catch(const std::exception& e){return e.what();}
            };
            if(!automationWindow->show(presenter,std::move(parameters),std::move(channels),std::move(inputs),
                std::move(part),[weak,revision,channel,voice,part=std::move(context.part)](const auto& parameter,
                    std::uint32_t pchannel,std::uint8_t controller,bool addLane)->std::string{
                    const auto self=weak.lock();
                    const auto selected=voice.lock();
                    if(!self||self->project!=revision||!self->canEdit()||self->loading||self->editing||
                        !selected||!self->voices.contains(channel)||self->voices.at(channel)!=selected)
                        return "The default instrument changed. Open HALion Automation again.";
                    try{
                        self->assignAutomation(channel,parameter,pchannel,controller,addLane?&part.value():nullptr);
                        return {};
                    }catch(const std::exception& e){return e.what();}
                },std::move(createLane),[weak,revision,channel,presenter]{
                    if(const auto self=weak.lock();self&&self->project==revision)self->editAutomationText(channel,presenter);
                }))notice("Could not open HALion Automation.");
        }catch(const std::exception& e){notice(e.what());}
    }
    void assignAutomation(std::uint32_t channel,const HalionAutomationParameter& parameter,
        std::uint32_t pchannel,std::uint8_t controller,const AutomationSequencePart* part){
        const auto available=defaultPluginChannels(assignments);
        if(pchannel>=available.size()||!available[pchannel]||(part&&part->channel!=pchannel))
            throw std::runtime_error("Select a PChannel using the default HALion.");
        if(!findHalionAutomation(voices.at(channel)->processor(),parameter.name,parameter.id))
            throw std::runtime_error("This parameter changed. Open HALion Automation again.");
        auto next=assignments;
        auto& routes=next.at(channel).automation;
        const PluginAutomationRoute route{pchannel,controller,parameter.id,parameter.name};
        const auto previous=std::ranges::find_if(routes,[&](const auto& existing){
            return existing.pchannel==pchannel&&existing.controller==controller;
        });
        if(previous==routes.end())routes.push_back(route);
        else *previous=route;
        capture(next);
        const auto data=encodePluginAssignments(next);
        auto nextRack=makeRack(voices,next,routing);
        audio.setInstrumentRack(nextRack);
        try{
            if(part)part->saveWithLane(data,controller);
            else save(data);
        }catch(...){audio.setInstrumentRack(rack);throw;}
        rack=std::move(nextRack);
        assignments=std::move(next);
        reportedFailure=false;
        ++rackRevision;
        status="Assigned "+juce::String::fromUTF8(parameter.name.c_str())+" to PChannel "+
            juce::String(std::uint64_t(pchannel)+1)+", CC "+juce::String(static_cast<int>(controller))+".";
        refreshNeeded=true;refresh();
    }
    void editAutomationText(std::uint32_t channel,void* presenter){
        if(channel!=defaultPluginKey||!canEdit()||loading||editing||!voices.contains(channel))return;
        juce::StringArray entries;
        for(const auto& route:assignments.at(channel).automation)
            entries.add(juce::String(route.pchannel+1)+"/"+juce::String(route.controller)+"="+juce::String(route.name));
        if(!automationSheet)automationSheet=std::make_unique<AppKitTextEntrySheet>();
        const auto revision=project;
        automationSheet->show(presenter,{"HALion Automation",
            "In HALion, assign the control to Automation. Enter PChannel/CC=parameter name, for example 1/102=Reverb.Mix. Use CC 102–119 and separate routes with |. Clear the field to remove all routes.",
            "Routes", "Apply", 75, "HALion automation unavailable", nullptr, true, "HALion automation"},
            entries.joinIntoString(" | ").toStdString(),[weak=weak_from_this(),revision,channel](auto input){
                const auto self=weak.lock();
                if(!input||!self||self->project!=revision||!self->canEdit()||self->loading||self->editing||
                    !self->voices.contains(channel))return;
                try{
                    const auto number=[](juce::String field){
                        const auto text=field.trim().toStdString();
                        unsigned value=0;
                        const auto [end,error]=std::from_chars(text.data(),text.data()+text.size(),value);
                        if(error!=std::errc{}||end!=text.data()+text.size())
                            throw std::runtime_error("Enter PChannel/CC=parameter name.");
                        return value;
                    };
                    auto next=self->assignments;
                    auto& entry=next.at(channel);
                    std::vector<PluginAutomationRoute> routes;
                    const auto available=defaultPluginChannels(next);
                    for(const auto& field:juce::StringArray::fromTokens(juce::String(*input).trim(),"|","")){
                        const auto slash=field.indexOfChar('/'), equals=field.indexOfChar('=');
                        if(slash<1||equals<=slash+1)throw std::runtime_error("Enter PChannel/CC=parameter name.");
                        const auto pchannel=number(field.substring(0,slash));
                        const auto cc=number(field.substring(slash+1,equals));
                        if(pchannel<1||pchannel>available.size()||!available[pchannel-1]||
                            cc<music::firstAssignableController||cc>music::lastAssignableController)
                            throw std::runtime_error("Choose a PChannel using the default HALion and CC 102–119.");
                        const auto name=field.substring(equals+1).trim().toStdString();
                        const auto existing=std::ranges::find_if(entry.automation,[&](const auto& route){
                            return route.pchannel==pchannel-1&&route.controller==cc&&route.name==name;
                        });
                        if(existing!=entry.automation.end()){routes.push_back(*existing);continue;}
                        auto* parameter=findHalionAutomation(self->voices.at(channel)->processor(),name);
                        if(!parameter)throw std::runtime_error("Choose a unique published HALion parameter named "+name+".");
                        routes.push_back({pchannel-1,static_cast<std::uint8_t>(cc),parameter->getParameterID().toStdString(),name});
                    }
                    if(routes==entry.automation)return;
                    entry.automation=std::move(routes);
                    self->capture(next);
                    self->apply(std::move(next),self->voices,std::nullopt);
                }catch(const std::exception& e){self->notice(e.what());}
            });
    }
    void chooseMulti(std::uint32_t channel,AppKitFilePanel::Mode mode){
        if(!canEdit()||loading||editing||multiPanel)return;
        const auto found=assignments.find(channel);
        if(found==assignments.end()||!found->second.sharedChannels)return;
        const auto saving=mode==AppKitFilePanel::Mode::save;
        if(saving&&!voices.contains(channel)){notice("Open HALion before saving a Multi");return;}
        const auto revision=project;
        const auto name=found->second.multiName.isEmpty()?found->second.description.name+" Multi":found->second.multiName;
        AppKitFilePanel::Options options{.title=saving?"Save HALion Multi As":"Load HALion Multi",
            .initialPath=multiFolder,
            .extensions={"vstpreset"},.invalidExtensionMessage="Choose a VST3 preset file."};
        if(saving){
            if(options.initialPath.empty())options.initialPath=juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                .getFullPathName().toStdString();
            options.initialPath/=(juce::File::createLegalFileName(name)+".vstpreset").toStdString();
        }
        multiPanel=std::make_unique<AppKitFilePanel>(mode,options,[weak=weak_from_this(),revision,channel,saving](auto selection){
            const auto self=weak.lock();
            if(!self||self->project!=revision)return;
            self->multiPanel.reset();
            if(selection.paths.empty()||!self->canEdit()||self->loading||self->editing)return;
            try{
                const juce::File file(selection.paths.front().string());
                juce::MemoryBlock preset;
                if(saving){
                    if(channel==defaultPluginKey&&self->sonicMultiBeforePreload){
                        self->restoreSonicMulti();
                        self->attach(self->voices,self->assignments);
                    }
                    self->audio.withAudioPaused([&]{
                        if(const auto* client=self->voices.at(channel)->processor().getVST3Client())preset=client->getPreset();
                    });
                    writeMulti(selection.paths.front(),preset,selection.replacesExistingFile);
                    self->multiFolder=selection.paths.front().parent_path();
                    self->status="Saved "+file.getFileName();self->refreshNeeded=true;self->refresh();
                }else{
                    if(file.getSize()<=0||file.getSize()>maximumPresetBytes||!file.loadFileAsData(preset))
                        throw std::runtime_error("Could not read the HALion Multi");
                    self->multiFolder=selection.paths.front().parent_path();
                    auto entry=self->assignments.at(channel);
                    entry.state.reset();
                    entry.preparedHalionPrograms={};
                    entry.preparedSonicGmSounds={};
                    entry.multiName=file.getFileNameWithoutExtension();
                    self->replaceInstrument(std::move(entry),std::move(preset));
                }
            }catch(const std::exception& e){self->notice(e.what());}
        });
    }
    bool defaultEditorVisible() const {
        if(const auto editor=vst3Editors.find(defaultPluginKey);editor!=vst3Editors.end())
            return editor->second->isVisible();
        const auto editor=editors.find(defaultPluginKey);
        return editor!=editors.end()&&editor->second->isVisible();
    }
    bool canToggleDefaultEditor() const {
        return defaultEditorVisible()||(!loading&&!editing&&voices.contains(defaultPluginKey)&&
            (!sonicMultiBeforePreload||canEdit()));
    }
    void invalidateSonicPrograms(std::uint32_t channel,bool clearLocal){
        const auto entry=assignments.find(channel);
        const auto voice=voices.find(channel);
        if(entry==assignments.end()||voice==voices.end()||!supportsSonicGmSounds(entry->second.description))return;
        entry->second.preparedSonicGmSounds={};
        if(clearLocal)entry->second.preparedHalionPrograms={};
        audio.withAudioPaused([&]{
            for(std::size_t midi=0;midi<16;++midi)voice->second->forgetSelectedProgram(midi);
        });
        if(channel==defaultPluginKey)preparedSonicEditorState=voice->second->nonParameterStateRevision();
        ++rackRevision;
    }
    void editorClosed(std::uint32_t channel){
        invalidateSonicPrograms(channel,true);
        if(channel==defaultPluginKey)
            if(const auto entry=assignments.find(channel);
               entry!=assignments.end()&&!supportsSonicGmSounds(entry->second.description))
                std::ranges::fill(std::span(entry->second.preparedHalionPrograms).subspan(17),std::string{});
        try{store();}catch(const std::exception& e){notice(e.what());}
        if(dialog)dialog->focusEditorButton();
        if(channel==defaultPluginKey)defaultEditorChanged();
    }
    bool toggleDefaultEditor(){
        if(defaultEditorVisible()){
            vst3Editors.erase(defaultPluginKey);
            editors.erase(defaultPluginKey);
            editorClosed(defaultPluginKey);
            return true;
        }
        if(!canToggleDefaultEditor())return false;
        edit(defaultPluginKey);
        return defaultEditorVisible();
    }
    void edit(std::uint32_t channel){
        if (const auto current = audioUnitEditors.find(channel); current != audioUnitEditors.end()) {
            if (current->second->raiseIfVisible()) return;
            audioUnitEditors.erase(current);
        }
        if (const auto current = vst3Editors.find(channel); current != vst3Editors.end()) {
            if (current->second->raiseIfVisible()) return;
            vst3Editors.erase(current);
        }
        if(const auto current=editors.find(channel);current!=editors.end()&&current->second->isVisible()){
            current->second->raiseEditor();return;
        }
        const auto found=voices.find(channel);
        if(found==voices.end()){
            if(const auto entry=unavailable.find(channel);entry!=unavailable.end())notice(entry->second);
            return;
        }
        try {
            if(channel==defaultPluginKey&&sonicMultiBeforePreload){
                if(!canEdit()){
                    notice("Stop playback before editing the HALion Sonic Multi while Band Programs are prepared.");
                    return;
                }
                restoreSonicMulti();
                attach(voices,assignments);
            }
            invalidateSonicPrograms(channel,true);
            auto& processor=found->second->processor();
            const auto& description=assignments.at(channel).description;
            const auto& name=description.name;
            auto closed=[this,channel]{editorClosed(channel);};
            if (description.pluginFormatName == "AudioUnit") {
                auto fallback = [weak = weak_from_this(), channel, revision = project, closed] {
                    const auto self = weak.lock();
                    if (!self || self->project != revision) return;
                    const auto voice = self->voices.find(channel);
                    if (voice == self->voices.end()) return;
                    self->audioUnitEditors.erase(channel);
                    try {
                        self->editors[channel] = std::make_unique<EditorWindow>(self->owner,
                            voice->second->processor(), self->assignments.at(channel).description.name, closed);
                    } catch (const std::exception& e) {
                        self->notice(e.what());
                    }
                };
                if (auto native = AudioUnitCocoaEditor::open(processor, owner,
                                                           name.toStdString(), closed, fallback)) {
                    audioUnitEditors[channel] = std::move(native);
                    return;
                }
                fallback();
                return;
            }
            if (auto native = Vst3Editor::open(processor, owner, name.toStdString(), closed))
                vst3Editors[channel] = std::move(native);
            else editors[channel] = std::make_unique<EditorWindow>(owner, processor, name, std::move(closed));
            if(channel==defaultPluginKey)defaultEditorChanged();
        }catch(const std::exception& e){notice(e.what());}
    }
    struct OfflineLoad : std::enable_shared_from_this<OfflineLoad>{
        Formats formats;
        double rate;
        Specs specs;
        dm::SegmentView segment;
        music::TempoMap tempo;
        HalionBandPlan bandPlan;
        SonicProgramPlan sonicPlan;
        std::vector<std::uint32_t> queue;
        PluginRack::Voices voices;
        ExportReady done;
        void next(){
            if(queue.empty()){
                try{
                    auto rack=makeRack(voices,specs,bandPlan,true);
                    rack->prepare(rate,maximumBlock);
                    rack->refreshAutomation();
                    done(std::move(rack),{});
                }catch(const std::exception& e){done({},e.what());}
                return;
            }
            const auto channel=queue.back();queue.pop_back();
            auto spec=specs.at(channel);
            const auto name=spec.description.name.toStdString();
            const auto shared=spec.sharedChannels.has_value();
            const auto usesGm=!spec.programs.empty();
            const Loaded complete=[self=shared_from_this(),channel,name](auto voice,auto error){
                if(!voice){self->done({},name+": "+error);return;}
                self->voices.emplace(channel,std::move(voice));
                self->next();
            };
            const bool realtime=usesGm||(channel==defaultPluginKey&&(!bandPlan.reloads.empty()||!sonicPlan.loads.empty()));
            loadPluginVoice(formats,std::move(spec),rate,maximumBlock,!realtime,
                [shared,channel,self=shared_from_this(),complete](auto voice,auto error){
                if(!shared||!voice){complete(std::move(voice),std::move(error));return;}
                prepareHalion(std::move(voice),self->rate,maximumBlock,
                    [self,channel,complete](auto prepared,auto problem){
                        if(!prepared){complete({},std::move(problem));return;}
                        auto& entry=self->specs.at(channel);
                        if(channel==defaultPluginKey&&!supportsSonicGmSounds(entry.description)){
                            try{
                                if(self->bandPlan.commands.empty()){complete(std::move(prepared),{});return;}
                                auto task=std::make_shared<HalionProgramLoad>();
                                task->voice=std::move(prepared);
                                task->commands=std::move(self->bandPlan.commands);
                                task->currentProject=[] {return true;};
                                task->done=complete;
                                task->step();
                            }catch(const std::exception& e){complete({},e.what());}
                            return;
                        }
                        const auto routes=channel==defaultPluginKey?defaultPluginChannels(self->specs):pluginChannels(entry);
                        std::chrono::steady_clock::time_point readyAt;
                        try{
                            if(channel==defaultPluginKey){
                                restorePreparedSonic(*prepared,entry,routes);
                                loadSonicPrograms(*prepared,self->sonicPlan);
                                entry.preparedHalionPrograms=std::move(self->sonicPlan.prepared);
                                if(!self->sonicPlan.loads.empty())readyAt=std::chrono::steady_clock::now()+sonicProgramLead;
                            }
                            // The exporter prerolls from frame zero, including a range export.
                            readyAt=std::max(readyAt,selectBandSounds(*prepared,entry,routes,self->segment.bands,self->tempo,0,
                                nullptr,self->bandPlan.sonicPrograms));
                        }catch(const std::exception& e){
                            complete({},e.what());
                            return;
                        }
                        const Loaded ready=[self,channel,complete](auto voice,auto error){
                            if(voice&&channel==defaultPluginKey)try{copySonicSlotMix(*voice,self->bandPlan.alternates);}
                            catch(const std::exception& e){complete({},e.what());return;}
                            complete(std::move(voice),std::move(error));
                        };
                        if(readyAt<=std::chrono::steady_clock::now()){ready(std::move(prepared),{});return;}
                        prepareHalion(std::move(prepared),self->rate,maximumBlock,ready,readyAt);
                    });
            });
        }
    };
    void prepareExport(double rate,ExportReady done,dm::SegmentView segment,music::TempoMap tempo,
            std::string scoreKey,std::filesystem::path projectFile){
        if(!std::isfinite(rate)||rate<8000||rate>384000||rate!=std::floor(rate)){
            done({},"Audio export requires an integer sample rate from 8000 to 384000 Hz");
            return;
        }
        if(loading){
            whenReady.push_back([weak=weak_from_this(),rate,done=std::move(done),segment=std::move(segment),
                                 tempo=std::move(tempo),scoreKey=std::move(scoreKey),projectFile=std::move(projectFile)]() mutable{
                if(auto self=weak.lock())self->prepareExport(rate,std::move(done),std::move(segment),std::move(tempo),
                    std::move(scoreKey),std::move(projectFile));
            });
            return;
        }
        if(auto why=defaultError();!why.empty()){done({},std::move(why));return;}
        if(voices.empty()){done({},{});return;}
        std::shared_ptr<OfflineLoad> offline;
        try{
            auto snapshot=assignments;
            capture(snapshot);
            offline=std::make_shared<OfflineLoad>();
            offline->formats=factory;offline->rate=rate;
            offline->specs=std::move(snapshot);
            if(const auto entry=offline->specs.find(defaultPluginKey);entry!=offline->specs.end()&&voices.contains(defaultPluginKey)){
                if(supportsSonicGmSounds(entry->second.description)){
                    offline->sonicPlan=sonicProgramPlan(offline->specs,entry->second,segment,projectFile,sonicFactoryPrograms);
                    if(!offline->sonicPlan.uncached.empty()){
                        const auto self=weak_from_this();
                        const auto revision=project;
                        prepareSonicFactoryPrograms(std::move(offline->sonicPlan.uncached),
                            [self,revision]{const auto owner=self.lock();return owner&&owner->project==revision;},
                            [self,rate,done=std::move(done),segment=std::move(segment),tempo=std::move(tempo),
                                scoreKey=std::move(scoreKey),projectFile=std::move(projectFile)](std::string problem) mutable {
                                if(!problem.empty()){done({},std::move(problem));return;}
                                if(const auto owner=self.lock())
                                    owner->prepareExport(rate,std::move(done),std::move(segment),std::move(tempo),
                                        std::move(scoreKey),std::move(projectFile));
                            });
                        return;
                    }
                    if(segment.bands.size()>1)
                        offline->bandPlan=sonicBandPlan(offline->specs,entry->second,segment,tempo,sonicOccupiedChannels());
                    if(!offline->bandPlan.sonicRests.empty())offline->bandPlan.scoreKey=std::move(scoreKey);
                }else{
                    offline->bandPlan=bandProgramPlan(offline->specs,entry->second,segment,tempo,0,std::move(scoreKey),projectFile);
                    if(!offline->bandPlan.notice.empty())throw std::runtime_error(offline->bandPlan.notice);
                }
            }
            offline->segment=std::move(segment);
            offline->tempo=std::move(tempo);
            for(const auto& [channel,voice]:voices){(void)voice;offline->queue.push_back(channel);}
        }catch(const std::exception& e){done({},e.what());return;}
        offline->done=std::move(done);
        offline->next();
    }
};

PluginInstruments::PluginInstruments(void* owner,engine::AudioPlayer& audio,std::function<bool()> canEdit,
    std::function<void(formats::Bytes)> save,std::function<void(std::string)> report,std::function<void()> defaultEditorChanged,
    std::function<AutomationContext()> automationContext,std::function<std::bitset<16>()> sonicOccupiedChannels)
    :impl_(std::make_shared<Impl>(owner,audio,std::move(canEdit),std::move(save),std::move(report),
                                std::move(defaultEditorChanged),std::move(automationContext),std::move(sonicOccupiedChannels))){}
PluginInstruments::~PluginInstruments()=default;
void PluginInstruments::show(){impl_->show();}
void PluginInstruments::restore(formats::ByteView bytes,std::optional<HalionProduct> product){impl_->restore(bytes,product);}
void PluginInstruments::selectDefault(std::optional<HalionProduct> product,bool projectOpen,std::function<bool()> commit){
    impl_->selectDefault(product,projectOpen,std::move(commit));
}
std::optional<HalionProduct> PluginInstruments::defaultHalion() const noexcept {
    const auto entry=impl_->assignments.find(defaultPluginKey);
    if(entry==impl_->assignments.end())return {};
    return supportsSonicGmSounds(entry->second.description)?HalionProduct::sonic:HalionProduct::full;
}
std::shared_ptr<HostedInstrument> PluginInstruments::defaultHalionVoice() const {
    const auto found=impl_->voices.find(defaultPluginKey);
    return found==impl_->voices.end()?nullptr:found->second;
}
bool PluginInstruments::defaultEditorVisible() const{return impl_->defaultEditorVisible();}
bool PluginInstruments::canToggleDefaultEditor() const{return impl_->canToggleDefaultEditor();}
bool PluginInstruments::toggleDefaultEditor(){return impl_->toggleDefaultEditor();}
bool PluginInstruments::canShowHalionAutomation() const{return impl_->canEditAutomation(defaultPluginKey);}
void PluginInstruments::showHalionAutomation(void* owner){if(owner)impl_->editAutomation(defaultPluginKey,owner);}
bool PluginInstruments::canSetHalionOutputs() const{return impl_->canSetHalionOutputs();}
bool PluginInstruments::hasHalionExportOutputs() const {
    const auto found=impl_->assignments.find(defaultPluginKey);
    return found!=impl_->assignments.end()&&found->second.outputs&&
        std::ranges::any_of(*found->second.outputs,&PluginOutputRoute::exportWave);
}
std::vector<PluginOutputRow> PluginInstruments::halionOutputs() const{return impl_->halionOutputs();}
std::string PluginInstruments::setHalionOutputs(std::uint64_t revision,std::vector<PluginOutputRoute> routes){
    return impl_->setHalionOutputs(revision,std::move(routes));
}
std::uint64_t PluginInstruments::rackRevision() const noexcept{return impl_->rackRevision;}
bool PluginInstruments::canChooseHalionProgram(std::uint32_t pchannel) const {
    return pchannel<16&&defaultHalion()&&defaultPluginChannels(impl_->assignments)[pchannel].has_value();
}
void PluginInstruments::auditionHalionProgram(std::uint32_t channel,std::bitset<16> used,const dm::SegmentView* primary,
        const std::filesystem::path& primaryProject,
        const dm::HalionProgramReference& program,int gmNumber,AuditionResult result){
    impl_->auditionHalionProgram(channel,used,primary,primaryProject,program,gmNumber,std::move(result));
}
void PluginInstruments::stopHalionAudition(bool close){impl_->stopHalionAudition(close);}
bool PluginInstruments::prepareBandPrograms(const dm::SegmentView& segment,const music::TempoMap& tempo,double startSeconds,std::string scoreKey,
        const std::filesystem::path& projectFile,std::function<void(std::string)> complete){
    return impl_->prepareBandPrograms(segment,tempo,startSeconds,std::move(scoreKey),projectFile,std::move(complete));
}
std::string PluginInstruments::defaultError() const{return impl_->defaultError();}
const std::string& PluginInstruments::bandNotice() const noexcept{return impl_->halionBandNotice;}
void PluginInstruments::store(){impl_->store();}
void PluginInstruments::poll(){impl_->poll();}
void PluginInstruments::prepareExport(double rate,ExportReady done,dm::SegmentView segment,music::TempoMap tempo,
        std::string scoreKey,std::filesystem::path projectFile){
    impl_->prepareExport(rate,std::move(done),std::move(segment),std::move(tempo),std::move(scoreKey),std::move(projectFile));
}
std::map<std::uint8_t,juce::String> PluginInstruments::gmSounds(std::uint32_t pchannel) const{return impl_->gmSounds(pchannel);}
std::map<std::uint8_t,std::string> PluginInstruments::defaultHalionGmNames() const{
    std::map<std::uint8_t,std::string> names;
    if(const auto entry=impl_->assignments.find(defaultPluginKey);entry!=impl_->assignments.end())
        for(const auto& [number,name]:entry->second.programs)names.emplace(number,name.toStdString());
    return names;
}
PluginInstruments::GmSoundWait PluginInstruments::primeGmSounds(std::span<const formats::directmusic::BandEvent> bands,
        const music::TempoMap& tempo,double startSeconds){
    return impl_->primeGmSounds(bands,tempo,startSeconds);
}
bool PluginInstruments::ready() const noexcept{return !impl_->loading&&!impl_->editing;}
bool PluginInstruments::snapshotAssignment(const juce::File& file) const {
    return impl_->dialog && impl_->dialog->snapshot(file);
}

bool PluginInstruments::snapshotParameters(const juce::File& file) const {
    return std::any_of(impl_->editors.begin(), impl_->editors.end(), [&](const auto& entry) {
        return entry.second->snapshotParameters(file);
    });
}
}
