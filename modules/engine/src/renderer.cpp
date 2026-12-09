#include <producer/engine/renderer.h>
#include <producer/engine/playback_event_order.h>
#include <producer/engine/playback_loop.h>
#include <producer/music/automation_curve.h>

#include <algorithm>
#include <bit>
#include <cmath>
#include <deque>
#include <tuple>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <unordered_set>

namespace producer::engine {
namespace {
constexpr std::uint32_t bridgeBit=1u<<31;
constexpr std::uint32_t loopPlanBit=1u<<30;
constexpr std::uint32_t playbackIndexMask=loopPlanBit-1;
constexpr unsigned stopFollowersFlag=0x100;
constexpr std::int64_t noStart=-1,preparedStart=-2;
// A 200 ms lead puts Before Time Stamp inside the observed Trace update
// intervals and leaves the host time to queue the authored audio onset.
constexpr std::array scriptLeadSeconds{1.,.2,0.};
// The Wave audition can cancel a prepared onset later than it can prepare a
// replacement. Use separate deadlines for the two decisions.
constexpr double waveAuditionPrepareSeconds=2.0,waveAuditionCommitSeconds=1.30;
constexpr auto styleRandomMultiplier=static_cast<std::uint32_t>(std::minstd_rand::multiplier);
constexpr auto styleRandomModulus=static_cast<std::uint32_t>(std::minstd_rand::modulus);
constexpr std::uint32_t advanceStyleRandom(std::uint32_t state,std::uint32_t factor=styleRandomMultiplier) noexcept {
    return static_cast<std::uint32_t>((std::uint64_t{state}*factor)%styleRandomModulus);
}
constexpr std::uint32_t skipStyleRandom(std::uint32_t state,unsigned draws) noexcept {
    auto factor=styleRandomMultiplier;
    for(;draws;draws>>=1){
        if(draws&1)state=advanceStyleRandom(state,factor);
        factor=advanceStyleRandom(factor,factor);
    }
    return state;
}
bool noteOn(music::MidiMessage m) noexcept {
    return m.articulation==music::ArticulationMode::none&&m.status==0x90&&m.data2!=0;
}
bool noteOff(music::MidiMessage m) noexcept {
    return m.articulation==music::ArticulationMode::none&&(m.status==0x80||(m.status==0x90&&m.data2==0));
}
bool matchesArticulationProgram(const detail::Channel& channel,music::MidiMessage message) noexcept {
    return channel.articulationProgramKnown&&channel.instrumentProgram==message.instrumentProgram;
}
std::int64_t referenceSample(std::uint64_t time,double rate,double speed){
    std::int64_t frame;
    if(!producer_playback_reference_frame(time,rate,speed,&frame))
        throw std::runtime_error("Clock Time exceeds the playback range");
    return frame;
}
double playbackSpeed(const PlaybackSettings& settings){
    constexpr auto defaultTempo=music::Tempo{}.bpm;
    const auto speed=settings.inheritedTempo?*settings.inheritedTempo/defaultTempo:settings.speed;
    if(!PlaybackSettings::validSpeed(settings.speed)||!std::isfinite(speed)||speed<=0)
        throw std::runtime_error("Invalid playback speed");
    return speed;
}
music::Pulse pulseFor(LaunchBoundary boundary) noexcept {
    return boundary==LaunchBoundary::grid?music::Pulse::grid:boundary==LaunchBoundary::beat?music::Pulse::beat:music::Pulse::measure;
}
bool rhythmic(LaunchBoundary boundary) noexcept {
    return boundary==LaunchBoundary::grid||boundary==LaunchBoundary::beat||boundary==LaunchBoundary::measure;
}
const music::MeterMap& launchMeter(const RenderPlan& plan,std::uint32_t groups) noexcept {
    const auto lane=std::find_if(plan.meterLanes.begin(),plan.meterLanes.end(),
        [groups](const auto& meter){return (meter.groups&groups)!=0;});
    return lane==plan.meterLanes.end()?plan.meter:lane->map;
}
struct AlignmentPosition {music::Tick due,start;};
std::optional<AlignmentPosition> alignedPosition(const RenderPlan& source,music::Tick request,const RenderPlan& target,
        music::Tick start,LaunchAlignment alignment,std::uint32_t groups,
        const music::MeterMap* performanceMeter=nullptr,music::Tick meterTick=0) noexcept {
    // Leave room for the largest meter interval used by either boundary lookup.
    constexpr auto maxTick=INT64_MAX-music::clocksPerQuarter*4*256;
    if(request>=source.musicalLength||request>maxTick||meterTick>maxTick||start>=target.musicalLength)return {};
    const auto& sourceMeter=performanceMeter?*performanceMeter:launchMeter(source,groups);
    const auto position=performanceMeter?meterTick:request;
    music::Tick delta=0;
    if(rhythmic(alignment.anchor))delta=position-sourceMeter.boundaryAtOrBefore(position,pulseFor(alignment.anchor));
    if(alignment.anchor==LaunchBoundary::end)delta=request-std::min(request,source.authoredStart);
    if(alignment.playMarker){
        std::optional<music::Tick> marker;
        for(const auto& lane:source.launchMarkers)if(lane.groups&groups){
            const auto next=std::upper_bound(lane.play.begin(),lane.play.end(),request);
            if(next!=lane.play.begin()&&*std::prev(next)>=source.authoredStart)
                marker=std::max(marker.value_or(0),*std::prev(next));
        }
        if(marker)delta=request-*marker;
    }
    auto due=request;
    // For a direct Align, a matching fallback pulse can start the
    // destination at its authored origin at the next source anchor.
    const bool matchingFallback=alignment.preferEnter&&
        ((alignment.anchor==LaunchBoundary::beat&&alignment.entry==ValidStart::beat)||
         (alignment.anchor==LaunchBoundary::measure&&alignment.entry==ValidStart::measure));
    if((alignment.entry==ValidStart::boundary||matchingFallback)&&rhythmic(alignment.anchor))
        due+=sourceMeter.boundaryAtOrAfter(position,pulseFor(alignment.anchor))-position;
    if(delta>=target.musicalLength-start||delta>maxTick-start)
        return due>request&&due<source.musicalLength?std::optional(AlignmentPosition{due,start}):std::nullopt;
    const auto minimum=start+delta;
    auto candidate=minimum;
    const bool restart=due>request;
    if(restart)candidate=minimum+std::min(due-request,INT64_MAX-minimum);
    if(alignment.entry!=ValidStart::boundary&&alignment.entry!=ValidStart::tick){
        const auto pulse=alignment.entry==ValidStart::grid?music::Pulse::grid:
            alignment.entry==ValidStart::beat?music::Pulse::beat:music::Pulse::measure;
        candidate=launchMeter(target,groups).boundaryAtOrAfter(minimum,pulse);
    }
    std::optional<music::Tick> enter;
    for(const auto& lane:target.launchMarkers)if(lane.groups&groups){
        const auto marker=std::lower_bound(lane.enter.begin(),lane.enter.end(),minimum);
        if(marker!=lane.enter.end()&&*marker<target.musicalLength&&(!enter||*marker<*enter))enter=*marker;
    }
    const bool useEnter=enter&&(alignment.preferEnter||*enter<candidate);
    const auto entry=useEnter?*enter:candidate;
    if(restart&&!useEnter)
        return due<source.musicalLength?std::optional(AlignmentPosition{due,start}):std::nullopt;
    const auto wait=entry-minimum;
    if(entry>=target.musicalLength||wait>=source.musicalLength-request)return {};
    return AlignmentPosition{request+wait,entry};
}
std::int64_t scriptLead(const RenderPlan& plan,std::size_t timing) noexcept {
    return static_cast<std::int64_t>(std::lround(plan.sampleRate*scriptLeadSeconds[timing]));
}
detail::ScriptCursor scriptAt(const RenderPlan& plan,std::int64_t frame,bool resume=false) noexcept {
    detail::ScriptCursor result{{},frame};
    for(std::size_t mode=0;resume&&mode<result.next.size();++mode){
        const auto& cues=plan.scripts[mode];
        result.next[mode]=static_cast<std::size_t>(std::lower_bound(cues.begin(),cues.end(),frame,
            [](const auto& cue,auto at){return cue.due<at;})-cues.begin());
    }
    return result;
}

std::size_t publicationPcmBytes(const std::array<const RenderPlan*,3>& roots){
    std::unordered_set<const RenderPlan*> plans;
    std::unordered_set<const std::vector<float>*> buffers;
    std::unordered_set<const WaveStream*> streams;
    std::size_t bytes=0;
    const auto addBuffer=[&](const std::vector<float>* buffer){
        if(buffer&&buffers.insert(buffer).second)bytes+=buffer->size()*sizeof(float);
    };
    const auto visit=[&](const auto& self,const RenderPlan* source)->void{
        if(!source||!plans.insert(source).second)return;
        for(const auto& sample:source->samples)
            addBuffer(sample.sharedPcm?sample.sharedPcm.get():&sample.mono);
        if(source->settings.soundFont)addBuffer(source->settings.soundFont->pcm.get());
        for(const auto& wave:source->waves){
            addBuffer(wave.left.get());addBuffer(wave.right.get());
            if(wave.stream&&streams.insert(wave.stream.get()).second)bytes+=wave.stream->cachePcmBytes();
        }
        for(const auto& target:source->referencePlans)self(self,target.get());
        for(const auto& track:source->styleTracks)for(const auto& binding:track.bindings){
            self(self,binding.bands.get());
            for(const auto& pattern:binding.patterns){
                self(self,pattern.phrase.get());self(self,pattern.bands.get());
            }
        }
    };
    for(const auto* root:roots)visit(visit,root);
    return bytes;
}
}
std::int64_t SegmentPlayback::playbackStart(std::optional<music::Tick> position,double rate) const {
    const auto speed=playbackSpeed(settings);
    if(!position&&settings.clockTime)return referenceSample(settings.referenceStart,rate,speed);
    return music::TempoMap(tempos).scaled(speed).sample(position.value_or(authoredStart),rate);
}
RenderPlan SegmentPlayback::compile(double rate) const{
    std::vector<const SegmentPlayback*> stack;
    TriggerPlans prepared;
    std::uint32_t lyricCount=0;
    auto result=compile(rate,stack,prepared,0,lyricCount);
    result.referencePlans.resize(prepared.size());
    for(const auto& [source,target]:prepared){
        (void)source;
        result.referencePlans[target->referenceIndex-1]=target;
    }
    return result;
}
RenderPlan SegmentPlayback::compile(double rate,std::vector<const SegmentPlayback*>& stack,TriggerPlans& prepared,std::uint32_t index,std::uint32_t& lyricCount) const{
    if(stack.size()>=8||std::find(stack.begin(),stack.end(),this)!=stack.end())throw std::runtime_error("SegmentRef dependency cycle or depth limit");
    stack.push_back(this);
    auto result=RenderPlan::compile(notes,music::TempoMap(tempos),length,rate,samples,curves,settings,midi,waves,channels,routes,mutes,
        velocityTools,true,harmonicNotes,pickupNotes,index?std::span<const std::size_t>{}:patternTailNotes,patternLoops,
        instrumentAutomation,noteExpressions);
    result.sourceKey=sourceKey;result.name=name;result.referenceIndex=index;
    result.authoredStartFrame=settings.clockTime?referenceSample(settings.referenceStart,rate,result.clockSpeed):
        result.tempo.sample(std::clamp(authoredStart,music::Tick(0),length),rate);
    if(settings.clockTime&&result.authoredStartFrame>result.length)
        throw std::runtime_error("Clock Time start is outside the Segment");
    result.authoredStart=settings.clockTime?result.tempo.ticks(result.authoredStartFrame/rate):std::clamp(authoredStart,music::Tick(0),length);
    result.launchMarkers=launchMarkers;
    for(auto& lane:result.launchMarkers)for(auto* markers:{&lane.play,&lane.enter}){
        std::erase_if(*markers,[limit=length](auto tick){return tick<0||tick>=limit;});
        std::sort(markers->begin(),markers->end());
    }
    result.audioPath=audioPath;result.hasAudioPath=bool(audioPath);
    if(tempoProvidesControl&&!tempos.empty()){
        const auto first=std::min_element(tempos.begin(),tempos.end(),[](auto a,auto b){return a.time<b.time;});
        if(first->time<length)result.controlTempoStart=result.tempo.sample(first->time,rate);
    }
    for(const auto& track:chordTracks){
        if(!track.groups)continue;
        detail::ChordLane lane{track,{}};
        auto& changes=lane.track.timeline.changes;
        std::stable_sort(changes.begin(),changes.end(),[](const auto& a,const auto& b){return a.time<b.time;});
        for(const auto& chord:changes)lane.frames.push_back(result.tempo.sample(chord.time,rate));
        result.chordLanes.push_back(std::move(lane));
    }
    for(const auto& track:commandTracks){
        if(!track.groups||track.events.empty())continue;
        auto& lane=result.commandLanes.emplace_back(detail::CommandLane{track.groups,{}});
        for(const auto& command:track.events){
            if(command.time<0||command.time>=length||command.level>100||command.range>100||command.repeat>5||
                command.type>music::StyleCommand::endAndIntro)continue;
            lane.events.push_back({result.tempo.sample(command.time,rate),command});
        }
        std::stable_sort(lane.events.begin(),lane.events.end(),[](const auto& a,const auto& b){return a.command.time<b.command.time;});
        unsigned level=50;
        for(auto& event:lane.events){
            if(event.command.type==music::StyleCommand::groove||event.command.level)level=event.command.level;
            else event.command.level=static_cast<std::uint8_t>(level);
        }
    }
    for(const auto& track:meterTracks){
        if(!track.groups||track.events.empty())continue;
        const auto first=std::min_element(track.events.begin(),track.events.end(),[](auto a,auto b){return a.time<b.time;});
        if(first->time<length)result.meterLanes.push_back({track.groups,music::MeterMap(track.events),result.tempo.sample(first->time,rate)});
    }
    result.controlParameters=(tempoProvidesControl&&!tempos.empty())||!mutes.empty()||!chordTracks.empty()||!result.commandLanes.empty()||otherControlTracks;
    std::map<const SegmentPlayback*,std::shared_ptr<const RenderPlan>> phrases;
    const auto compileBands=[&](const std::shared_ptr<const SegmentPlayback>& bands)->std::shared_ptr<const RenderPlan>{
        if(!bands)return {};
        PlaybackSettings bandTiming;bandTiming.speed=settings.speed;bandTiming.inheritedTempo=settings.inheritedTempo;
        bandTiming.soundFont=settings.soundFont;
        return std::make_shared<const RenderPlan>(RenderPlan::compile({},music::TempoMap(tempos),result.musicalLength,rate,
            bands->samples,{},bandTiming,bands->midi,{},bands->channels,bands->routes,{}, {},true));
    };
    for(const auto& track:styleTracks){
        if(!track.groups||track.bindings.empty())continue;
        if(result.styleTracks.size()==8)throw std::runtime_error("More than eight Style Tracks in one Segment");
        auto& lane=result.styleTracks.emplace_back(detail::StyleTrack{track.groups,{}});
        for(const auto& binding:track.bindings){
            if(binding.begin<0||binding.begin>=length||binding.bar<=0||binding.patterns.size()>stylePatternCapacity)
                throw std::runtime_error("Invalid Style Track position, meter, or Pattern count");
            auto& target=lane.bindings.emplace_back(detail::StyleBinding{binding.begin,binding.bar,result.tempo.sample(binding.begin,rate),
                result.length,binding.seed,{},compileBands(binding.bands)});
            for(const auto& pattern:binding.patterns){
                if(!pattern.phrase||pattern.phrase->length<=0||pattern.groove.low>pattern.groove.high||pattern.groove.high>100)
                    throw std::runtime_error("Invalid Style Pattern length or Groove range");
                const auto& phrase=*pattern.phrase;
                const auto& selection=pattern.selection;
                if(!selection.notes.empty()&&selection.notes.size()!=phrase.notes.size())
                    throw std::runtime_error("Style note Variation table does not match the phrase");
                std::bitset<styleVariationSlots> seen;
                for(const auto& group:selection.groups){
                    if(group.slot>=styleVariationSlots||seen.test(group.slot)||!group.mask||
                        group.mode>music::VariationMode::randomRow)throw std::runtime_error("Invalid Style Variation group");
                    seen.set(group.slot);
                    for(const auto& functions:group.functions)
                        if(functions.chordLevel>=32||std::ranges::any_of(functions.candidates,[&](auto mask){return mask&~group.mask;}))
                            throw std::runtime_error("Invalid Style Variation chord functions");
                }
                const auto invalid=[&](const auto& item){
                    return item.slot>=styleVariationSlots||!seen.test(item.slot)||!item.mask;
                };
                if(selection.channels.size()>styleVariationSlots||
                    std::any_of(selection.notes.begin(),selection.notes.end(),invalid)||
                    std::any_of(selection.channels.begin(),selection.channels.end(),[&](const auto& item){return invalid(item.member);})||
                    !std::is_sorted(selection.channels.begin(),selection.channels.end(),[](const auto& a,const auto& b){return a.pchannel<b.pchannel;}))
                    throw std::runtime_error("Invalid Style Variation membership");
                auto& compiled=phrases[&phrase];
                if(!compiled){
                    PlaybackSettings phraseSettings;phraseSettings.voiceLimit=result.settings.voiceLimit;
                    phraseSettings.soundFont=settings.soundFont;
                    auto plan=RenderPlan::compile(phrase.notes,music::TempoMap{},phrase.length,rate,
                        phrase.samples,phrase.curves,phraseSettings,phrase.midi,{},phrase.channels,phrase.routes,{}, {},true,phrase.harmonicNotes);
                    plan.styleNoteEnds.assign(plan.wireNoteCount,plan.length);
                    for(const auto& event:plan.events)if(event.id<plan.styleNoteEnds.size()&&
                        (event.midi?noteOff(*event.midi):!event.on&&!event.control&&!event.transpose))
                        plan.styleNoteEnds[event.id]=event.frame;
                    compiled=std::make_shared<const RenderPlan>(std::move(plan));
                }
                if(compiled->length>0)target.patterns.push_back({pattern.groove,compiled,pattern.variations,selection,compileBands(pattern.bands)});
            }
            if(binding.nativeSeed&&target.patterns.size()==1){
                const auto& selection=target.patterns.front().selection;
                // The Producer captures establish the draw order for one Pattern with one random Part.
                if(selection.groups.size()==1&&selection.groups.front().mode==music::VariationMode::random){
                    auto& advance=target.randomPartNoteAdvance.emplace();
                    advance.fill(1);
                    for(const auto& note:selection.notes)
                        for(auto mask=note.mask&selection.groups.front().mask;mask;mask&=mask-1){
                            auto& factor=advance[std::countr_zero(mask)];
                            factor=advanceStyleRandom(factor);
                        }
                }
            }
        }
        std::stable_sort(lane.bindings.begin(),lane.bindings.end(),[](const auto& a,const auto& b){return a.begin<b.begin;});
        for(std::size_t i=1;i<lane.bindings.size();++i)lane.bindings[i-1].end=lane.bindings[i].frame;
        lane.nativeRandomLoop=result.settings.repeats&&result.settings.repeats!=UINT32_MAX&&!result.settings.fixedClock()&&
            std::ranges::all_of(lane.bindings,[](const auto& binding){return binding.randomPartNoteAdvance.has_value();});
    }
    result.hasStyleTracks=!result.styleTracks.empty();
    for(const auto& snapshot:variationSnapshots)if(snapshot.time>=0&&snapshot.time<length)
        result.variationPoints.push_back({result.tempo.sample(snapshot.time,rate),snapshot.channels});
    std::stable_sort(result.variationPoints.begin(),result.variationPoints.end(),[](const auto& a,const auto& b){return a.frame<b.frame;});
    if(lyrics.size()>playbackIndexMask-lyricCount)throw std::runtime_error("Lyric cue capacity exceeded");
    for(const auto tick:playMarkers)if(tick>=0&&tick<length){
        const auto frame=result.tempo.sample(tick,rate);
        if(frame<result.length)result.playMarkers.push_back(frame);
    }
    std::sort(result.playMarkers.begin(),result.playMarkers.end());
    result.playMarkers.erase(std::unique(result.playMarkers.begin(),result.playMarkers.end()),result.playMarkers.end());
    for(const auto& cue:lyrics)if(cue.time>=0&&cue.time<length){
        const auto frame=result.tempo.sample(cue.time,rate);
        if(frame<result.length)result.lyrics.push_back({frame,cue});
    }
    std::stable_sort(result.lyrics.begin(),result.lyrics.end(),[](const auto& a,const auto& b){return a.frame<b.frame;});
    result.lyricOffset=lyricCount;
    lyricCount+=static_cast<std::uint32_t>(result.lyrics.size());
    if(scripts.size()>4096)throw std::runtime_error("Script Track event capacity exceeded");
    for(std::size_t i=0;i<scripts.size();++i){
        const auto& cue=scripts[i];
        const auto mode=static_cast<std::size_t>(cue.timing);
        if(cue.time<0||cue.time>=length||!cue.groups||mode>=result.scripts.size())continue;
        const auto frame=result.tempo.sample(cue.time,rate);
        if(frame<result.length){
            // A later owning beat defers Quick delivery, bounded by its Start Time.
            const auto deliveryBase=cue.timing==ScriptCueTiming::prepare&&cue.logical>cue.time
                ?result.tempo.sample(std::min(cue.logical,length),rate):frame;
            const auto due=std::clamp(deliveryBase-scriptLead(result,mode),std::int64_t(0),frame);
            result.scripts[mode].push_back({frame,due,i,cue});
            result.hasAudibleScripts|=cue.canAffectAudio;
        }
    }
    for(auto& cues:result.scripts){
        result.hasLocalScripts|=!cues.empty();
        std::stable_sort(cues.begin(),cues.end(),[](const auto& a,const auto& b){
            return std::pair(a.due,a.frame)<std::pair(b.due,b.frame);
        });
    }
    if(triggers.size()>4096)throw std::runtime_error("SegmentRef event capacity exceeded");
    result.triggerBySource.assign(triggers.size(),SIZE_MAX);
    for(std::size_t sourceIndex=0;sourceIndex<triggers.size();++sourceIndex){
        const auto& trigger=triggers[sourceIndex];
        if(!trigger.target||trigger.time<0||trigger.time>=length||(!trigger.useAuthoredStart&&(trigger.start<0||trigger.start>=trigger.target->length))||!trigger.groups||
            (trigger.alignment&&trigger.boundary!=LaunchBoundary::immediate)||
            (trigger.boundary!=LaunchBoundary::immediate&&trigger.boundary!=LaunchBoundary::grid&&
                trigger.boundary!=LaunchBoundary::beat&&trigger.boundary!=LaunchBoundary::measure&&trigger.boundary!=LaunchBoundary::end&&
                !(trigger.boundary==LaunchBoundary::queue&&trigger.role==TriggerRole::primary)))
            throw std::runtime_error("Invalid SegmentRef playback range");
        auto& target=prepared[trigger.target.get()];
        if(!target){
            if(prepared.size()>playbackIndexMask)throw std::runtime_error("SegmentRef plan capacity exceeded");
            target=std::make_shared<const RenderPlan>(trigger.target->compile(rate,stack,prepared,static_cast<std::uint32_t>(prepared.size()),lyricCount));
        }
        const auto entry=trigger.useAuthoredStart?target->authoredStart:trigger.start;
        const bool physicalAlignment=trigger.clockTime&&trigger.alignment&&trigger.role!=TriggerRole::primary;
        const auto placement=trigger.alignment&&!physicalAlignment?alignedPosition(result,trigger.time,*target,entry,*trigger.alignment,trigger.groups):
            std::optional(AlignmentPosition{trigger.time,entry});
        if(!placement)continue;
        // Clock tracks keep the authored tempo-map projection when the
        // performance's musical clock changes. Stored event ticks stay intact.
        const auto frame=trigger.clockTime?music::TempoMap(tempos).sample(placement->due,rate):
            result.tempo.sample(placement->due,rate);
        const auto start=trigger.useAuthoredStart&&placement->start==entry?target->authoredStartFrame:target->tempo.sample(placement->start,rate);
        if(frame<result.length&&start<target->length){
            result.triggers.push_back({frame,start,target,trigger.role,placement->due,placement->start,trigger.boundary,trigger.groups,
                trigger.useAudioPath,trigger.role==TriggerRole::secondary,trigger.invalidation,trigger.clockTime,sourceIndex,
                physicalAlignment?trigger.alignment:std::nullopt});
            if(physicalAlignment||(trigger.boundary!=LaunchBoundary::immediate&&trigger.boundary!=LaunchBoundary::end&&trigger.boundary!=LaunchBoundary::queue))
                ++result.rhythmicTriggers;
            result.hasPrimaryRefs|=trigger.role==TriggerRole::primary||target->hasPrimaryRefs;
            result.hasControlRefs|=(trigger.role==TriggerRole::control&&target->controlParameters)||target->hasControlRefs;
            result.hasAlignedRefs|=trigger.alignment.has_value()||target->hasAlignedRefs;
            result.hasStyleTracks|=target->hasStyleTracks;
            result.hasWaveChase|=target->hasWaveChase;
            result.hasAudioPath|=target->hasAudioPath;
            result.hasAudibleScripts|=target->hasAudibleScripts;
        }
    }
    std::stable_sort(result.triggers.begin(),result.triggers.end(),[](const auto& a,const auto& b){return a.frame<b.frame;});
    for(std::size_t i=0;i<result.triggers.size();++i)result.triggerBySource[result.triggers[i].sourceIndex]=i;
    if(std::any_of(result.triggers.begin(),result.triggers.end(),[](const auto& trigger){return trigger.clockTime;}))
        for(std::size_t i=0;i<result.triggers.size();++i)
            (result.triggers[i].clockTime?result.wallTriggers:result.scoreTriggers).push_back(i);
    stack.pop_back();
    return result;
}
namespace {
double velocityGain(const music::ParameterCurve& curve,music::Tick time) noexcept {
    if(time>=curve.end)return curve.to;
    const auto fraction=(double(time)-curve.start)/(double(curve.end)-curve.start);
    return music::parameterValue(curve,fraction);
}
std::vector<detail::VelocityLane> prepareVelocity(const std::vector<music::VelocityTool>& tools,const std::vector<music::Note>& notes) {
    std::vector<detail::VelocityLane> prepared;
    for(const auto& tool:tools){
        if(!std::isfinite(tool.neutral)||tool.neutral<0||tool.neutral>1)throw std::runtime_error("Invalid Velocity Tool gain");
        for(const auto& item:tool.envelopes){
            const auto& curve=item.curve;
            if(curve.start>curve.end||!music::knownParameterShape(curve.shape)||curve.flags>2||
                !std::isfinite(curve.from)||!std::isfinite(curve.to)||curve.from<0||curve.from>1||curve.to<0||curve.to>1)
                throw std::runtime_error("Invalid Velocity Tool envelope");
        }
        auto& lane=prepared.emplace_back(detail::VelocityLane{tool.channels,tool.neutral,{}});
        for(const auto& note:notes){
            auto [found,inserted]=lane.curves.try_emplace(note.groups);
            if(!inserted)continue;
            auto& curves=found->second;
            for(const auto& item:tool.envelopes)if(item.groups&note.groups)curves.push_back(item.curve);
            std::stable_sort(curves.begin(),curves.end(),[](const auto& a,const auto& b){return a.start<b.start;});
            const music::ParameterCurve* previous=nullptr;
            for(auto& curve:curves){
                if(curve.flags==1)curve.from=static_cast<float>(previous?velocityGain(*previous,curve.start):lane.neutral);
                if(curve.flags==2)curve.from=static_cast<float>(lane.neutral);
                previous=&curve;
            }
        }
    }
    return prepared;
}
std::uint8_t playbackVelocity(const std::vector<detail::VelocityLane>& lanes,const music::Note& note) noexcept {
    auto value=long(note.velocity);
    for(const auto& lane:lanes){
        if(!lane.channels.empty()&&std::find(lane.channels.begin(),lane.channels.end(),note.channel)==lane.channels.end())continue;
        auto gain=lane.neutral;
        if(const auto found=lane.curves.find(note.groups);found!=lane.curves.end()){
            const auto& curves=found->second;
            const auto after=std::upper_bound(curves.begin(),curves.end(),note.time,[](auto time,const auto& curve){return time<curve.start;});
            if(after!=curves.begin())gain=velocityGain(*std::prev(after),note.time);
        }
        value=std::lround(value*gain);
    }
    return static_cast<std::uint8_t>(value);
}
struct ChordAtPosition {const music::ChordKey* key;const music::Harmony* harmony;};
std::optional<ChordAtPosition> chordAt(const RenderPlan* plan,std::int64_t frame,std::uint32_t groups,int offset) noexcept {
    if(!plan)return {};
    const auto lane=std::find_if(plan->chordLanes.begin(),plan->chordLanes.end(),[&](const auto& l){return l.track.groups&groups;});
    if(lane==plan->chordLanes.end())return {};
    const auto& changes=lane->track.timeline.changes;
    std::size_t next=0;
    if(offset==0){
        next=static_cast<std::size_t>(std::upper_bound(lane->frames.begin(),lane->frames.end(),frame)-lane->frames.begin());
    }else{
        // Offset notes query the authored grid on the active Segment's clock.
        const auto after=std::upper_bound(plan->tempoPoints.begin(),plan->tempoPoints.end(),frame,
            [](auto at,const auto& tempo){return at<tempo.frame;});
        const auto& point=*std::prev(after);
        const auto tick=static_cast<long double>(point.tick)+offset+
            static_cast<long double>(frame-point.frame)*point.bpm*music::clocksPerQuarter/(60.0L*plan->sampleRate);
        next=static_cast<std::size_t>(std::upper_bound(changes.begin(),changes.end(),tick,
            [](auto at,const auto& chord){return at<chord.time;})-changes.begin());
    }
    if(!next)return {};
    return ChordAtPosition{&lane->track.timeline.key,&changes[next-1].harmony};
}
std::uint32_t channelId(const RenderPlan& plan,const detail::SynthState& state,std::size_t index) noexcept {
    return index<plan.channels.size()?plan.channels[index]:state.additionalChannels[index-plan.channels.size()];
}
const RenderedNoteExpressionLane* noteExpressionLane(const RenderPlan& plan,std::size_t note) noexcept {
    const auto lane=std::ranges::lower_bound(plan.noteExpressions,note,{},&RenderedNoteExpressionLane::index);
    return lane!=plan.noteExpressions.end()&&lane->index==note?&*lane:nullptr;
}
template<class Send>
void eventMidi(const Event& event,const RenderPlan& plan,std::uint32_t channel,const detail::SynthState& state,Send send) noexcept {
    const auto& playing=state.channels[event.channel];
    const auto program=playing.instrumentProgram;
    if(event.midi){
        auto message=*event.midi;
        if(message.articulation!=music::ArticulationMode::none&&!matchesArticulationProgram(playing,message))return;
        if(noteOn(message))message.instrumentProgram=program;
        send(message);
        return;
    }
    if(!event.control){
        send({channel,static_cast<std::uint8_t>(event.on?0x90:0x80),
            event.note.pitch,event.on?event.note.velocity:event.note.releaseVelocity,event.on?program:0,
            music::ArticulationMode::none,event.on&&noteExpressionLane(plan,event.id)!=nullptr});
        return;
    }
    const auto c=event.control->controller;
    if(event.control->instrumentLane!=UINT32_MAX||event.control->noteExpression!=UINT32_MAX)return;
    ProducerControllerMessage messages[PRODUCER_CONTROLLER_MAX_MESSAGES];
    const auto count=producer_controller_messages({c.type,c.data,c.parameter},event.control->value,messages);
    for(std::uint8_t i=0;i<count;++i){
        const auto m=messages[i];
        send({channel,m.status,m.data1,m.data2});
    }
}
template<class Send>
void chaseMidiState(const RenderPlan& plan,const detail::SynthState& state,Send send) noexcept {
    for(std::size_t i=0;i<plan.channels.size()+state.additionalCount;++i){
        const auto& c=state.channels[i];
        const auto channel=channelId(plan,state,i);
        const auto emit=[&](unsigned status,unsigned a,unsigned b=0,std::uint64_t program=0){
            send({channel,static_cast<std::uint8_t>(status),static_cast<std::uint8_t>(a),static_cast<std::uint8_t>(b),program},true,SIZE_MAX,false);
        };
        if(c.msb>=0)emit(0xb0,0,unsigned(c.msb));
        if(c.lsb>=0)emit(0xb0,32,unsigned(c.lsb));
        if(c.program>=0)emit(0xc0,unsigned(c.program),0,c.instrumentProgram);
        emit(0xb0,7,static_cast<unsigned>(std::lround(c.volume*127)));
        emit(0xb0,11,static_cast<unsigned>(std::lround(c.expression*127)));
        emit(0xb0,10,static_cast<unsigned>(std::lround(std::atan2(c.right,c.left)*127*2/std::numbers::pi)));
        emit(0xb0,64,c.sustain?127:0);
        for(unsigned send=0;send<c.effectSends.size();++send)
            if(const auto value=c.effectSends[send])emit(0xb0,detail::firstEffectSendController+send,*value);
        for(auto remaining=c.authoredAssignableControllers;remaining;remaining&=remaining-1){
            const auto control=static_cast<unsigned>(std::countr_zero(remaining));
            emit(0xb0,music::firstAssignableController+control,c.assignableControllers[control]);
        }
        const auto bend=std::clamp(static_cast<int>(std::lround(std::log2(c.bend)*12/2*8192))+8192,0,16383);
        emit(0xe0,unsigned(bend&127),unsigned(bend>>7));
        if(c.articulation!=music::ArticulationMode::none){
            const auto status=static_cast<std::uint8_t>(c.articulation==music::ArticulationMode::controller?0xb0:0x90);
            send({channel,status,c.articulationNumber,c.articulationValue,c.instrumentProgram,c.articulation},true,SIZE_MAX,false);
        }
    }
    for(std::size_t i=0;i<state.voices.size();++i){
        const auto& voice=state.voices[i];
        if(!voice.active||voice.release||voice.wave!=SIZE_MAX)continue;
        const auto duplicate=std::any_of(state.voices.begin(),state.voices.begin()+i,[&](const auto& other){
            return other.active&&!other.release&&other.wave==SIZE_MAX&&other.id==voice.id&&other.channel==voice.channel;
        });
        if(duplicate)continue;
        const auto channel=channelId(plan,state,voice.channel);
        send({channel,0x90,voice.pitch,voice.velocity,voice.instrumentProgram,music::ArticulationMode::none,
            noteExpressionLane(plan,voice.id)!=nullptr},false,voice.id,voice.sample!=SIZE_MAX&&!voice.soundFont);
        if(!voice.keyDown)send({channel,0x80,voice.pitch,0},false,voice.id,false);
    }
}
std::optional<std::uint16_t> synthChannel(const RenderPlan& plan,detail::SynthState& state,std::uint32_t pchannel) noexcept {
    const auto existing=std::find(plan.channels.begin(),plan.channels.end(),pchannel);
    if(existing!=plan.channels.end())return static_cast<std::uint16_t>(existing-plan.channels.begin());
    const auto end=state.additionalChannels.begin()+state.additionalCount;
    const auto added=std::find(state.additionalChannels.begin(),end,pchannel);
    if(added!=end)return static_cast<std::uint16_t>(plan.channels.size()+std::size_t(added-state.additionalChannels.begin()));
    const auto index=plan.channels.size()+state.additionalCount;
    if(index==state.channels.size())return {};
    state.additionalChannels[state.additionalCount++]=pchannel;
    return static_cast<std::uint16_t>(index);
}
std::int64_t relocate(const RenderPlan& from,const RenderPlan& to,std::int64_t frame) noexcept {
    if(from.settings.fixedClock()&&to.settings.fixedClock()){
        const auto position=static_cast<long double>(frame)*from.clockSpeed*to.sampleRate/(from.sampleRate*to.clockSpeed);
        return position>=to.length?to.length:static_cast<std::int64_t>(std::llround(position));
    }
    const auto& a=from.tempo.events();const auto& b=to.tempo.events();
    if(from.sampleRate==to.sampleRate&&a.size()==b.size()&&std::equal(a.begin(),a.end(),b.begin(),[](const auto& x,const auto& y){return x.time==y.time&&x.bpm==y.bpm;}))
        return std::min(frame,to.length);
    const auto seconds=frame/from.sampleRate;const auto tick=from.tempo.ticks(seconds);
    if(tick>to.musicalLength)return to.length;
    const auto remainder=seconds-from.tempo.seconds(tick);
    const auto side=remainder<0&&tick>0?tick-1:tick;
    const auto fraction=remainder*from.tempo.bpmAt(side)*music::clocksPerQuarter/60;
    const long double mapped=(to.tempo.seconds(tick)+fraction*60/(to.tempo.bpmAt(side)*music::clocksPerQuarter))*to.sampleRate;
    if(mapped>=static_cast<long double>(to.length))return to.length;
    return mapped<=0?0:static_cast<std::int64_t>(std::llround(mapped));
}
void releaseVoice(detail::Voice& v) noexcept {if(!v.release){v.release=true;v.releaseLevel=v.envelope;v.releaseFrames=0;}}
constexpr auto soundFontEnvelopeSlope=-96.0/20.0*std::numbers::ln10*std::numbers::log2e;
double soundFontSeconds(int timecents) noexcept {
    return timecents<=-12000?0:std::exp2(std::min(timecents,8000)/1200.0);
}
void envelope(detail::Voice& v,double rate,std::int64_t frames) noexcept {
    if(v.release){
        v.releaseFrames+=frames;
        if(v.shape.release<=0){
            v.envelope=0;
        }else{
            const auto progress=v.releaseFrames/(rate*v.shape.release);
            if(v.sample!=SIZE_MAX){
                // DLS EG1 Release specifies the time for a 96 dB drop from peak.
                // Apply the same dB slope from the current gain, stopping at -96 dB.
                constexpr auto releaseExponent=-96.0/20.0*std::numbers::ln10*std::numbers::log2e;
                const auto floorGain=std::exp2(releaseExponent);
                const auto gain=progress<1?v.releaseLevel*std::exp2(releaseExponent*progress):0;
                v.envelope=gain>floorGain?static_cast<float>(gain):0;
            }else v.envelope=static_cast<float>(v.releaseLevel*std::max(0.0,1-progress));
        }
        if(v.envelope<=0)v.active=false;
    }
    else {
        v.ageFrames+=frames;
        const auto time=v.ageFrames/rate-v.delay;
        const auto& e=v.shape;
        if(time<0)v.envelope=0;
        else if(time<e.attack)v.envelope=static_cast<float>(time/e.attack);
        else if(const auto decayTime=time-e.attack-v.hold;decayTime<0)v.envelope=1;
        else if(decayTime<e.decay){
            const auto progress=decayTime/e.decay;
            v.envelope=static_cast<float>(v.soundFont?std::max(e.sustain,std::exp2(soundFontEnvelopeSlope*progress)):
                1-(1-e.sustain)*progress);
        }else v.envelope=static_cast<float>(e.sustain);
    }
}
bool looping(const detail::Voice& v,const Sample& s) noexcept{return s.loopLength&&(s.loopType==0||!v.release);}
const Sample& voiceSample(const detail::Voice& v,const RenderPlan& plan) noexcept {
    return v.soundFont?plan.settings.soundFont->regions[v.sample].sample:plan.samples[v.sample];
}
void setSoundFontVoice(detail::Voice& v,const SoundFontRegion& region,double rate) noexcept {
    const auto& sample=region.sample;
    const int key=region.fixedKey<0?v.pitch:region.fixedKey;
    const int velocity=region.fixedVelocity<0?v.velocity:region.fixedVelocity;
    v.gain=static_cast<float>(0.42*sample.gain*velocity*velocity/(127.0*127.0));
    v.step=sample.sampleRate/rate*std::exp2(((key-sample.unityNote)*region.scaleTuning+sample.fineTune)/1200.0);
    v.delay=soundFontSeconds(region.delay);
    v.hold=soundFontSeconds(region.hold+(60-key)*region.keyToHold);
    v.shape.decay=soundFontSeconds(region.decay+(60-key)*region.keyToDecay);
    const auto pan=(region.pan+1)*std::numbers::pi/4;
    v.left=static_cast<float>(std::cos(pan)*std::numbers::sqrt2);
    v.right=static_cast<float>(std::sin(pan)*std::numbers::sqrt2);
    const auto cutoff=8.176*std::exp2(region.filterCutoff/1200.0);
    if(cutoff<rate*0.49){
        const auto radians=2*std::numbers::pi*cutoff/rate;
        const auto cosine=std::cos(radians);
        const auto q=std::pow(10.0,region.filterQ/200.0)/std::numbers::sqrt2;
        const auto alpha=std::sin(radians)/(2*q);
        auto& f=v.filter;
        f.b0=f.b2=static_cast<float>((1-cosine)/(2*(1+alpha)));
        f.b1=2*f.b0;
        f.a1=static_cast<float>(-2*cosine/(1+alpha));
        f.a2=static_cast<float>((1-alpha)/(1+alpha));
        f.enabled=true;
    }
}
double wavePhase(const WaveClip& wave,double phase) noexcept {
    if(wave.loopLength&&phase>=std::uint64_t(wave.loopStart)+wave.loopLength)
        return wave.loopStart+std::fmod(phase-wave.loopStart,wave.loopLength);
    return phase;
}
void primeWaveStart(const RenderPlan& plan,std::int64_t frame,bool future=false) noexcept {
    for(const auto& wave:plan.waves){
        if(!wave.stream||wave.endFrame<=frame||(!future&&wave.startFrame>frame))continue;
        const auto phase=wavePhase(wave,wave.startPhase+wave.step*std::max(std::int64_t{0},frame-wave.startFrame));
        if(phase<wave.frames())wave.stream->prime(static_cast<std::size_t>(phase));
        if(wave.loopLength)wave.stream->prime(wave.loopStart);
    }
}
std::optional<detail::Stereo> waveSample(const WaveClip& wave,double& phase,double step,float gain,float left,float right,
        std::size_t& page,bool offline,std::uint64_t& streamMisses) noexcept {
    phase=wavePhase(wave,phase);
    if(phase>=wave.frames())return {};
    const auto index=static_cast<std::size_t>(phase);
    auto next=index+1;
    const auto loopEnd=wave.loopLength?std::size_t(wave.loopStart)+wave.loopLength:0;
    if(loopEnd&&next>=loopEnd)next=wave.loopStart;
    else next=std::min(next,wave.frames()-1);
    const auto fraction=static_cast<float>(phase-index);
    phase+=step;
    const auto interpolate=[fraction](float a,float b){return a+(b-a)*fraction;};
    if(wave.stream){
        if(!offline)wave.stream->prefetch(index,wave.loopStart,loopEnd,page);
        WaveFrame a,b;
        const bool first=wave.stream->read(index,a,offline);
        const bool second=wave.stream->read(next,b,offline);
        if(!first||!second){++streamMisses;return detail::Stereo{};}
        return detail::Stereo{interpolate(a.left,b.left)*gain*left,interpolate(a.right,b.right)*gain*right};
    }
    const auto read=[&](const auto& pcm){return interpolate(pcm[index],pcm[next]);};
    return detail::Stereo{read(*wave.left)*gain*left,read(wave.right?*wave.right:*wave.left)*gain*right};
}
void advance(detail::SynthState& state,const RenderPlan& plan,std::int64_t frames,const RenderPlan* sampler=nullptr) noexcept {
    if(frames<=0)return;
    for(auto& v:state.voices)if(v.active) {
        const auto delayFrames=static_cast<std::int64_t>(std::ceil(v.delay*plan.sampleRate));
        const auto silentFrames=std::clamp(delayFrames-v.ageFrames-1,std::int64_t{0},frames);
        envelope(v,plan.sampleRate,frames);if(!v.active)continue;
        v.phase+=v.step*static_cast<double>(frames-silentFrames);
        if(v.wave!=SIZE_MAX){const auto& w=plan.waves[v.wave];v.phase=wavePhase(w,v.phase);if(v.phase>=w.frames())v.active=false;}
        else if(v.sample!=SIZE_MAX) {
            const auto& s=voiceSample(v,sampler?*sampler:plan);
            if(looping(v,s)&&v.phase>=s.loopStart+s.loopLength)v.phase=s.loopStart+std::fmod(v.phase-s.loopStart,s.loopLength);
            if(v.phase>=s.pcm().size())v.active=false;
        } else v.phase-=std::floor(v.phase);
    }
}
struct SamplerMoment {const RenderPlan* bands=nullptr;std::int64_t frame=0;};
// Report Note Ons claimed by the authored sampler, even outside a region's key range.
bool dispatch(detail::SynthState& state,const RenderPlan& plan,const Event& event,std::int64_t elapsed=0,SamplerMoment sampler={}) noexcept {
    if(event.silent)return false;auto& channel=state.channels[event.channel];
    if(event.transpose){channel.transpose=*event.transpose;return false;}
    if(event.wave){
        if(!event.on){for(auto& v:state.voices)if(v.active&&v.wave!=SIZE_MAX&&v.id==event.id)v.active=false;return false;}
        const auto& w=plan.waves[*event.wave];
        const auto phase=wavePhase(w,w.startPhase+w.step*elapsed);
        if(phase>=w.frames())return false;
        const auto end=state.voices.begin()+plan.settings.voiceLimit;
        auto found=std::find_if(state.voices.begin(),end,[](const auto& v){return !v.active;});
        if(found==end)found=std::min_element(state.voices.begin(),end,[](const auto& a,const auto& b){return a.envelope<b.envelope;});
        *found={};auto& v=*found;v.active=true;v.id=event.id;v.channel=event.channel;v.wave=*event.wave;v.phase=phase;v.step=v.baseStep=w.step;v.gain=static_cast<float>(w.gain);v.shape={0,0,1,.015};v.envelope=1;return false;
    }
    if(event.midi){const auto m=*event.midi;
        using Mode=music::ArticulationMode;
        if(m.articulation!=Mode::none){
            if(matchesArticulationProgram(channel,m)){
                if(m.articulation!=Mode::releaseKey){
                    channel.articulation=m.articulation;
                    channel.articulationNumber=m.data1;
                    channel.articulationValue=m.data2;
                }else if(channel.articulation==Mode::heldKey&&channel.articulationNumber==m.data1)
                    channel.articulation=Mode::none;
            }
            return false;
        }
        if(m.status==0xc0){
            channel.program=m.data1;
            if(!m.instrumentProgram||channel.instrumentProgram!=m.instrumentProgram)channel.articulation=Mode::none;
            channel.articulationProgramKnown=m.instrumentProgram!=0;
            if(event.source.bandPatch||m.instrumentProgram)channel.instrumentProgram=m.instrumentProgram;
            if(event.percussion)channel.percussion=event.percussion;
        }
        else if(m.status==0xb0||m.status==0xe0){Event translated=event;translated.midi.reset();translated.control=m.status==0xb0?ControlEvent{{4,m.data1,0},m.data2}:ControlEvent{{3,0,0},m.data1+(m.data2<<7)-8192};dispatch(state,plan,translated);}
        else if(m.status==0x80||(m.status==0x90&&!m.data2)){auto* oldest=static_cast<detail::Voice*>(nullptr);for(auto& v:state.voices)if(v.active&&v.wave==SIZE_MAX&&v.keyDown&&v.channel==event.channel&&v.pitch==m.data1&&(!oldest||v.id<oldest->id))oldest=&v;if(oldest){const auto id=oldest->id;for(auto& v:state.voices)if(v.active&&v.channel==event.channel&&v.id==id){v.keyDown=false;if(!channel.sustain)releaseVoice(v);}}}
        return false;
    }
    if(event.control) {
        if(event.control->instrumentLane!=UINT32_MAX||event.control->noteExpression!=UINT32_MAX)return false;
        const auto c=event.control->controller;const auto value=event.control->value;
        if(c.type==3) {channel.bend=std::exp2(value/8192.0*2.0/12.0);for(auto& v:state.voices)if(v.active&&v.wave==SIZE_MAX&&v.channel==event.channel)v.step=v.baseStep*channel.bend;}
        if(c.type==4) {
            if(c.data==0)channel.msb=value;if(c.data==32)channel.lsb=value;
            if(c.data==7)channel.volume=value/127.0f;
            if(c.data==11)channel.expression=value/127.0f;
            if(c.data==10){channel.left=static_cast<float>(std::cos(value/127.0*std::numbers::pi/2));channel.right=static_cast<float>(std::sin(value/127.0*std::numbers::pi/2));}
            if(c.data>=detail::firstEffectSendController&&c.data<detail::firstEffectSendController+channel.effectSends.size())
                channel.effectSends[c.data-detail::firstEffectSendController]=static_cast<std::uint8_t>(std::clamp(value,0,127));
            if(c.data>=music::firstAssignableController&&c.data<=music::lastAssignableController){
                const auto control=c.data-music::firstAssignableController;
                channel.assignableControllers[control]=static_cast<std::uint8_t>(std::clamp(value,0,127));
                channel.authoredAssignableControllers|=std::uint32_t{1}<<control;
            }
            if(c.data==64){channel.sustain=value>=64;if(!channel.sustain)for(auto& v:state.voices)if(v.active&&v.channel==event.channel&&!v.keyDown)releaseVoice(v);}
            if(c.data==120)for(auto& v:state.voices)if(v.channel==event.channel)v.active=false;
            if(c.data==123)for(auto& v:state.voices)if(v.active&&v.channel==event.channel){v.keyDown=false;if(!channel.sustain)releaseVoice(v);}
            if(c.data==121){channel.expression=1;channel.bend=1;channel.sustain=false;for(auto& v:state.voices)if(v.active&&v.channel==event.channel){v.step=v.baseStep;if(!v.keyDown)releaseVoice(v);}}
        }
        return false;
    }
    if(!event.on) {
        for(auto& v:state.voices)if(v.active&&v.wave==SIZE_MAX&&v.id==event.id){v.keyDown=false;if(!state.channels[v.channel].sustain)releaseVoice(v);}
        return false;
    }
    const auto& sounds=sampler.bands?*sampler.bands:plan;
    const auto at=sampler.bands?sampler.frame:event.frame;
    bool assigned=std::any_of(sounds.samplerRoutes.begin(),sounds.samplerRoutes.end(),[&](const auto& r){
        return r.pchannel==event.note.channel&&at>=r.beginFrame&&at<r.endFrame;
    }),played=false;
    const auto spawn=[&](std::size_t index,const Sample* sample,const SoundFontRegion* sf=nullptr,unsigned preset=0){
        if(sample)for(auto& old:state.voices){
            if(!old.active||old.wave!=SIZE_MAX||old.id==event.id||old.channel!=event.channel||
                old.soundFont!=bool(sf)||(sf&&old.soundFontPreset!=preset))continue;
            if((sample->keyGroup&&old.keyGroup==sample->keyGroup)||(!sample->selfNonExclusive&&old.pitch==event.note.pitch)){
                old.keyDown=false;old.shape.release=std::min(old.shape.release,0.015);releaseVoice(old);
            }
        }
        const auto end=state.voices.begin()+plan.settings.voiceLimit;
        auto found=std::find_if(state.voices.begin(),end,[](const auto& v){return !v.active;});
        if(found==end)found=std::min_element(state.voices.begin(),end,[&](const auto& a,const auto& b){return (a.id==event.id?2:a.envelope)<(b.id==event.id?2:b.envelope);});
        if(found->active&&found->id==event.id)return;
        *found={};auto& v=*found;v.active=true;v.id=event.id;v.channel=event.channel;v.pitch=event.note.pitch;v.velocity=event.note.velocity;v.gain=event.note.velocity/127.0f*0.3f;v.sample=index;v.instrumentProgram=channel.instrumentProgram;
        if(sample){
            const auto& s=*sample;
            v.shape=s.envelope;v.keyGroup=static_cast<std::uint16_t>(s.keyGroup);
            v.soundFont=bool(sf);v.soundFontPreset=preset;
            if(sf)setSoundFontVoice(v,*sf,plan.sampleRate);
            else {
                v.gain*=static_cast<float>(s.gain);
                v.step=s.sampleRate/plan.sampleRate*std::exp2((event.note.pitch-s.unityNote+s.fineTune/100.0)/12.0);
            }
        }
        else v.step=440.0*std::exp2((static_cast<int>(event.note.pitch)-69)/12.0)/plan.sampleRate;
        v.baseStep=v.step;v.step*=channel.bend;
    };
    const auto bank=static_cast<std::uint32_t>((std::max(0,channel.msb)<<8)|std::max(0,channel.lsb));
    const auto matches=[&](const Sample& sample){
        return event.note.pitch>=sample.keyLow&&event.note.pitch<=sample.keyHigh&&
            event.note.velocity>=sample.velocityLow&&event.note.velocity<=sample.velocityHigh;
    };
    for(std::size_t i=0;i<sounds.samples.size();++i){const auto& sample=sounds.samples[i];if((sample.pchannel&&*sample.pchannel!=event.note.channel)||at<sample.routeBeginFrame||at>=sample.routeEndFrame)continue;
        assigned|=sample.pchannel.has_value();
        if((sample.bank&&*sample.bank!=bank)||(sample.program&&*sample.program!=static_cast<std::uint32_t>(std::max(0,channel.program))))continue;
        if(matches(sample)){spawn(i,&sample);played=true;}
    }
    if(played||assigned)return true;
    if(const auto& sf=sounds.settings.soundFont){
        const auto program=static_cast<unsigned>(std::max(0,channel.program));
        const auto msb=static_cast<unsigned>(std::max(0,channel.msb));
        const auto lsb=static_cast<unsigned>(std::max(0,channel.lsb));
        const bool drums=channel.percussion.value_or(msb==120||((msb!=121)&&(event.note.channel%16==9)));
        const auto selectedBank=drums?128u:(msb==121||!msb)?lsb:msb;
        auto patch=sf->presets.find(selectedBank*128+program);
        if(patch==sf->presets.end())patch=sf->presets.find(drums?128u*128:program);
        if(patch!=sf->presets.end()){
            const auto [first,count]=patch->second;
            for(auto i=first;i<first+count;++i){
                const auto& region=sf->regions[i];
                if(matches(region.sample))spawn(i,&region.sample,&region,patch->first);
            }
            return false;
        }
    }
    spawn(SIZE_MAX,nullptr);
    return false;
}
bool waveNeedsChase(const WaveClip& wave) noexcept {
    return wave.patternVariations||wave.sequentialVariations.mask||wave.ignoreSegmentLoops||wave.noInvalidate;
}
bool includesLoopVariation(const RenderPlan& plan,LoopVariationMember member,std::uint64_t loop) noexcept {
    return !member.mask||(member.mask&plan.patternLoopVariations[member.group].at(loop));
}
void sortPlaybackEvents(std::vector<Event>& events) {
    if(events.size()<2)return;
    std::vector<ProducerPlaybackEventKey> keys;
    keys.reserve(events.size());
    for(std::size_t i=0;i<events.size();++i){
        const auto& event=events[i];
        keys.push_back({event.frame,event.id,i,event.priority,
            (event.control&&event.control->noteExpression==UINT32_MAX)||bool(event.midi)||bool(event.transpose),event.on});
    }
    producer_playback_sort_events(keys.data(),keys.size());

    // Apply the permutation in place; each move fills the preceding hole.
    for(std::size_t i=0;i<events.size();++i){
        if(keys[i].original_index==i)continue;
        auto first=std::move(events[i]);
        auto hole=i;
        while(keys[hole].original_index!=i){
            const auto source=keys[hole].original_index;
            events[hole]=std::move(events[source]);
            keys[hole].original_index=hole;
            hole=source;
        }
        events[hole]=std::move(first);
        keys[hole].original_index=hole;
    }
}
template<class Record>
struct PlaybackLane {
    std::span<const Record> records;
    std::span<const std::size_t> indices;
};
template<class Record>
std::int64_t frameOnLane(const void* context,std::size_t position) noexcept {
    const auto& lane=*static_cast<const PlaybackLane<Record>*>(context);
    return lane.records[lane.indices.empty()?position:lane.indices[position]].frame;
}
template<class Record>
std::size_t firstPlaybackRecord(const std::vector<Record>& records,std::int64_t frame,
        std::span<const std::size_t> indices={}) noexcept {
    const PlaybackLane<Record> lane{records,indices};
    return producer_playback_lower_bound(indices.empty()?records.size():indices.size(),frame,frameOnLane<Record>,&lane);
}
template<class Record>
const Record* nextPlaybackRecord(const std::vector<Record>& records,
        std::span<const std::size_t> score,std::int64_t scoreFrame,std::size_t& scoreCursor,
        std::span<const std::size_t> wall,std::int64_t wallFrame,std::size_t& wallCursor) noexcept {
    if(wall.empty())return scoreCursor<records.size()&&records[scoreCursor].frame<=scoreFrame?&records[scoreCursor++]:nullptr;
    const auto head=[&](std::span<const std::size_t> indices,std::size_t position)->ProducerPlaybackEventHead {
        if(position>=indices.size())return {SIZE_MAX,0};
        const auto index=indices[position];
        return {index,records[index].frame};
    };
    const auto index=producer_playback_take_event(head(score,scoreCursor),scoreFrame,&scoreCursor,
        head(wall,wallCursor),wallFrame,&wallCursor);
    return index==SIZE_MAX?nullptr:&records[index];
}
const detail::Checkpoint& checkpointAt(const RenderPlan& plan,std::int64_t frame,std::uint64_t patternLoop) noexcept {
    // The prefix has the launch configuration on every pass. If a new plan
    // crossed a fold while compiling, replay from that common state.
    if(!plan.patternLoopVariations.empty()&&patternLoop!=plan.patternCheckpointLoop)frame=std::min(frame,plan.loopStart);
    const auto next=std::lower_bound(plan.checkpoints.begin(),plan.checkpoints.end(),frame,[](const auto& p,auto f){return p.frame<f;});
    return next==plan.checkpoints.begin()?plan.checkpoints.front():*std::prev(next);
}
void chaseState(const RenderPlan& plan,std::int64_t frame,detail::SynthState& state,std::size_t& index,
        std::uint64_t patternLoop=0) noexcept {
    const auto& checkpoint=checkpointAt(plan,frame,patternLoop);
    state=checkpoint.state;index=checkpoint.event;
    auto at=checkpoint.frame;
    while(index<plan.events.size()&&plan.events[index].frame<frame){
        const auto& e=plan.events[index++];advance(state,plan,e.frame-at);at=e.frame;
        if((!e.wave||!waveNeedsChase(plan.waves[*e.wave]))&&includesLoopVariation(plan,e.loopVariation,patternLoop))
            dispatch(state,plan,e);
    }
    advance(state,plan,frame-at);
}
void chasePlayback(const RenderPlan& plan,std::int64_t frame,detail::SynthState& state,std::size_t& event,detail::PlaybackClock& clock,
        std::optional<std::int64_t> physicalFrame={},const RenderPlan* loopSource=nullptr,std::uint64_t patternLoop=0) noexcept {
    struct ChannelControllers {std::uint32_t pchannel;double bend;float expression;};
    std::array<ChannelControllers,128> carried;
    std::size_t carriedCount=0;
    if(loopSource){
        carriedCount=loopSource->channels.size()+state.additionalCount;
        for(std::size_t i=0;i<carriedCount;++i){
            const auto& channel=state.channels[i];
            carried[i]={channelId(*loopSource,state,i),channel.bend,channel.expression};
        }
    }
    chaseState(plan,frame,state,event,patternLoop);
    if(carriedCount){
        // Rewinding a loop retains these two channel controls until the
        // events at the new position replace them.
        for(std::size_t i=0;i<carriedCount;++i){
            const auto& previous=carried[i];
            if(const auto channel=synthChannel(plan,state,previous.pchannel)){
                state.channels[*channel].bend=previous.bend;
                state.channels[*channel].expression=previous.expression;
            }
        }
        for(auto& voice:state.voices)if(voice.active&&voice.wave==SIZE_MAX)
            voice.step=voice.baseStep*state.channels[voice.channel].bend;
    }
    clock={};clock.wallFrame=physicalFrame.value_or(frame);
    clock.chaseWaves=!plan.waveChaseStarts.empty();
    const auto tempo=std::upper_bound(plan.tempoPoints.begin(),plan.tempoPoints.end(),frame,
        [](auto f,const auto& point){return f<point.frame;});
    clock.tempo=static_cast<std::size_t>(tempo-plan.tempoPoints.begin()-1);
    if(!plan.wallEvents.empty()){
        const auto after=[&](const auto& indices){return static_cast<std::size_t>(std::lower_bound(indices.begin(),indices.end(),event)-indices.begin());};
        clock.wallEvent=firstPlaybackRecord(plan.events,clock.wallFrame,plan.wallEvents);
        event=after(plan.scoreEvents);
    }
    if(!plan.wallTriggers.empty())
        clock.wallTrigger=firstPlaybackRecord(plan.triggers,clock.wallFrame,plan.wallTriggers);
}
const Event* nextPlaybackEvent(const RenderPlan& plan,std::int64_t frame,std::size_t& event,detail::PlaybackClock& clock) noexcept {
    return nextPlaybackRecord(plan.events,plan.scoreEvents,frame,event,plan.wallEvents,clock.wallFrame,clock.wallEvent);
}
void advancePlayback(const RenderPlan& plan,std::int64_t& frame,detail::PlaybackClock& clock,double shared,std::int64_t limit=0) noexcept {
    producer_playback_advance(plan.tempoPoints.data(),plan.tempoPoints.size(),shared,plan.settings.fixedClock(),
        limit?limit:plan.length,&frame,&clock.wallFrame,&clock.fraction,&clock.tempo);
}
void positionAudioPath(detail::AudioPathMixer* mixer,const RenderPlan& plan,std::int64_t frame,
    const detail::PlaybackClock& clock) noexcept {
    if(!mixer||!mixer->automated())return;
    const auto& tempo=plan.tempoPoints[clock.tempo];
    const auto tick=tempo.tick+(frame-tempo.frame+clock.fraction)*tempo.bpm*music::clocksPerQuarter/(60*plan.sampleRate);
    mixer->setPosition(tick,clock.wallFrame*plan.clockSpeed/plan.sampleRate);
}
std::size_t triggerAt(const RenderPlan& plan,std::int64_t frame) noexcept {
    if(!plan.wallTriggers.empty()&&plan.scoreTriggers.empty())return 0;
    return firstPlaybackRecord(plan.triggers,frame,plan.scoreTriggers);
}
const detail::Trigger* nextPlaybackTrigger(const RenderPlan& plan,std::int64_t frame,std::size_t& next,detail::PlaybackClock& clock) noexcept {
    return nextPlaybackRecord(plan.triggers,plan.scoreTriggers,frame,next,plan.wallTriggers,clock.wallFrame,clock.wallTrigger);
}
const detail::CommandPoint* commandAt(const RenderPlan* plan,std::int64_t frame,std::uint32_t groups) noexcept {
    if(!plan)return nullptr;
    for(const auto& lane:plan->commandLanes)if(lane.groups&groups){
        const auto after=std::upper_bound(lane.events.begin(),lane.events.end(),frame,
            [](auto at,const auto& point){return at<point.frame;});
        if(after!=lane.events.begin())return &*std::prev(after);
    }
    return nullptr;
}
music::Tick firstTickAtFrame(const RenderPlan& plan,std::int64_t frame) noexcept {
    if(frame<=0)return 0;
    auto tick=std::clamp(plan.tempo.ticks((frame-.5)/plan.sampleRate),music::Tick(0),plan.musicalLength);
    while(tick>0&&plan.tempo.sample(tick-1,plan.sampleRate)>=frame)--tick;
    while(tick<plan.musicalLength&&plan.tempo.sample(tick,plan.sampleRate)<frame)++tick;
    return tick;
}
std::int64_t styleEventFrame(const RenderPlan& owner,const RenderPlan& phrase,music::Tick origin,std::int64_t at) noexcept {
    const auto tick=phrase.tempo.ticks(at/phrase.sampleRate);
    return tick>=owner.musicalLength-origin?owner.length:owner.tempo.sample(origin+tick,owner.sampleRate);
}
std::int64_t styleLocalFrame(const RenderPlan& owner,const RenderPlan& phrase,music::Tick origin,std::int64_t frame) noexcept {
    const auto tick=std::clamp<music::Tick>(owner.tempo.ticks(frame/owner.sampleRate)-origin,0,phrase.musicalLength);
    return phrase.tempo.sample(tick,phrase.sampleRate);
}
std::int64_t activeCurveEnd(const RenderPlan& plan,std::int64_t frame) noexcept {
    const auto after=std::lower_bound(plan.curveLifetimes.begin(),plan.curveLifetimes.end(),frame,
        [](const auto& curve,auto at){return curve.first<at;});
    return after==plan.curveLifetimes.begin()?-1:std::prev(after)->second;
}
const music::MeterMap* groupedMeter(const RenderPlan* plan,std::int64_t frame,std::uint32_t groups,bool beforeFirst=false) noexcept {
    if(!plan)return nullptr;
    for(const auto& lane:plan->meterLanes)if((lane.groups&groups)&&(beforeFirst||frame>=lane.firstFrame))return &lane.map;
    if(plan->meterLanes.empty()&&plan->controlMeterStart!=INT64_MAX&&(beforeFirst||frame>=plan->controlMeterStart))
        return &plan->meter;
    return nullptr;
}
const music::MeterMap defaultMeter;
}
RenderPlan RenderPlan::compile(const std::vector<music::Note>& notes, const music::TempoMap& tempo,
        music::Tick length, double rate, std::vector<Sample> samples,const std::vector<music::Curve>& curves,PlaybackSettings settings,const std::vector<music::TimedMidi>& midi,std::vector<WaveClip> waves,const std::vector<music::ChannelChange>& changes,std::vector<SamplerRoute> routes,const std::vector<music::ChannelRoute>& mutes,const std::vector<music::VelocityTool>& velocityTools,bool keepRouting,std::span<const HarmonicNote> harmonicNotes,std::span<const std::size_t> pickupNotes,std::span<const std::size_t> patternTailNotes,const PatternLoopPlayback& patternLoops,std::span<const music::InstrumentParameterLane> instrumentAutomation,std::span<const NoteExpressionLane> noteExpressions) {
    if (!std::isfinite(rate) || rate < 8000 || rate > 384000 || length < 0 || notes.size() > 1000000)
        throw std::runtime_error("Invalid render plan");
    for(std::size_t i=0;i<noteExpressions.size();++i){
        const auto& lane=noteExpressions[i];
        if(lane.index>=notes.size()||lane.points.empty()||(i&&noteExpressions[i-1].index>=lane.index))
            throw std::runtime_error("Invalid Note Expression note index");
        const auto& note=notes[lane.index];
        for(std::size_t p=0;p<lane.points.size();++p){
            const auto& point=lane.points[p];
            if(point.offset<0||point.offset>=note.duration||!std::isfinite(point.value)||point.value<0||point.value>1||
                (point.type!=music::NoteExpressionType::pan&&point.type!=music::NoteExpressionType::volume)||
                (p&&std::pair{lane.points[p-1].offset,lane.points[p-1].type}>=std::pair{point.offset,point.type}))
                throw std::runtime_error("Invalid playback Note Expression point");
        }
    }
    if(!harmonicNotes.empty()&&(!keepRouting||
        std::any_of(harmonicNotes.begin(),harmonicNotes.end(),[&](const auto& n){
            return n.index>=notes.size()||!n.pitch.mode||!music::supportsMusicValueMode(n.pitch.mode)||n.pitch.level>=32;
        })||std::adjacent_find(harmonicNotes.begin(),harmonicNotes.end(),[](const auto& a,const auto& b){return a.index>=b.index;})!=harmonicNotes.end()))
        throw std::runtime_error("Invalid chord-relative note indices or play mode");
    if(!pickupNotes.empty()&&(pickupNotes.back()>=notes.size()||
        std::adjacent_find(pickupNotes.begin(),pickupNotes.end(),std::greater_equal<>{})!=pickupNotes.end()))
        throw std::runtime_error("Invalid pickup note indices");
    if(!patternTailNotes.empty()&&(patternTailNotes.back()>=notes.size()||settings.fixedClock()||settings.repeats||
        std::adjacent_find(patternTailNotes.begin(),patternTailNotes.end(),std::greater_equal<>{})!=patternTailNotes.end()))
        throw std::runtime_error("Invalid Pattern tail note indices or playback settings");
    const auto invalidMembership=[&](const auto& members,std::size_t count){
        return std::adjacent_find(members.begin(),members.end(),[](const auto& a,const auto& b){return a.index>=b.index;})!=members.end()||
            std::ranges::any_of(members,[&](const auto& event){
                return event.index>=count||event.member.group>=patternLoops.groups.size()||!event.member.mask;
            });
    };
    if(std::ranges::any_of(patternLoops.groups,[](const auto& group){
            return !std::has_single_bit(group.first)||!(group.first&group.mask);
        })||invalidMembership(patternLoops.notes,notes.size())||invalidMembership(patternLoops.curves,curves.size()))
        throw std::runtime_error("Invalid Pattern loop Variation membership");
    const auto& click=settings.metronomeSound;
    const auto speed=playbackSpeed(settings);
    if(settings.countInBars>8||
        settings.voiceLimit<1||settings.voiceLimit>maximumSynthVoices||click.pchannel>=0xfffffffcu||
        click.downbeat.note>127||click.beat.note>127||click.downbeat.velocity>127||click.beat.velocity>127||
        (!settings.clockTime&&(settings.loopStart<0||settings.loopStart>length||settings.loopEnd<0||settings.loopEnd>length||
        (settings.repeats&&settings.loopStart>=(settings.loopEnd?settings.loopEnd:length)))))
        throw std::runtime_error("Invalid playback settings");
    const auto clock=tempo.scaled(speed);
    const auto sampleAt=[&](music::Tick time,bool milliseconds){
        if(!milliseconds)return clock.sample(time,rate);
        std::int64_t frame;
        if(!producer_playback_milliseconds_frame(time,rate,speed,&frame))
            throw std::runtime_error("Clock Time exceeds the playback range");
        return frame;
    };
    const auto usesMilliseconds=[](const auto& items){
        return std::ranges::any_of(items,[](const auto& item){return item.milliseconds;});
    };
    const bool timedTracks=usesMilliseconds(notes)||usesMilliseconds(curves)||usesMilliseconds(changes)||usesMilliseconds(midi);
    const music::ChannelRouting routing(mutes);
    music::ChannelRouting frameRouting;
    if(!mutes.empty()&&(keepRouting||timedTracks||std::any_of(waves.begin(),waves.end(),[](const auto& wave){return wave.clockTime;}))){
        auto frames=mutes;
        std::stable_sort(frames.begin(),frames.end(),[](const auto& a,const auto& b){return a.time<b.time;});
        for(auto& event:frames)event.time=clock.sample(event.time,rate);
        frameRouting=music::ChannelRouting(frames);
    }
    const auto routeAt=[&](auto channel,auto groups,music::Tick time,bool milliseconds,std::int64_t frame){
        return milliseconds?frameRouting.at(channel,groups,frame):routing.at(channel,groups,time);
    };
    for (auto& sample : samples) {
        if(sample.routeBegin)sample.routeBeginFrame=sampleAt(*sample.routeBegin,sample.routeBeginMilliseconds);
        if(sample.routeEnd)sample.routeEndFrame=sampleAt(*sample.routeEnd,sample.routeEndMilliseconds);
        if(sample.routeEndFrame<sample.routeBeginFrame)throw std::runtime_error("Invalid sampler route interval");
        const auto& e=sample.envelope;
        if(!std::isfinite(sample.gain)||sample.gain<0||sample.gain>1000000||sample.loopType>1||sample.keyGroup>15||(sample.pchannel&&*sample.pchannel>=0xfffffffcu)||(sample.bank&&(*sample.bank&~0x7f7fu))||(sample.program&&*sample.program>127)||
            !std::isfinite(e.attack)||e.attack<0||e.attack>200000000||!std::isfinite(e.decay)||e.decay<0||e.decay>200000000||!std::isfinite(e.release)||e.release<0||e.release>200000000||!std::isfinite(e.sustain)||e.sustain<0||e.sustain>1)throw std::runtime_error("Invalid sampler route or envelope");
        if (sample.pcm().empty() || !std::isfinite(sample.sampleRate) || sample.sampleRate <= 0 || sample.sampleRate > 384000 || sample.fineTune < -12000 || sample.fineTune > 12000 ||
            sample.keyLow > sample.keyHigh || sample.keyHigh > 127 || sample.velocityLow > sample.velocityHigh || sample.velocityHigh > 127 ||
            std::uint64_t(sample.loopStart) + sample.loopLength > sample.pcm().size() || sample.unityNote < 0 || sample.unityNote > 127)
            throw std::runtime_error("Invalid playback sample");
        for (const auto value : sample.pcm()) if (!std::isfinite(value)) throw std::runtime_error("Non-finite sample");
    }
    RenderPlan result; result.sampleRate=rate;result.samples=std::move(samples);
    result.clockSpeed=speed;
    result.length=settings.referenceLength?referenceSample(*settings.referenceLength,rate,speed):clock.sample(length,rate);
    result.tempo=clock;
    const auto& metersForTransport=settings.meters.empty()?settings.styleMeters:settings.meters;
    result.meter=music::MeterMap(metersForTransport);
    for(const auto& meter:result.meter.events())result.meterPoints.emplace_back(clock.sample(meter.time,rate),meter);
    if(!metersForTransport.empty()){
        const auto first=std::min_element(metersForTransport.begin(),metersForTransport.end(),[](auto a,auto b){return a.time<b.time;});
        if(first->time<length)result.controlMeterStart=clock.sample(first->time,rate);
    }
    result.musicalLength=settings.referenceLength?std::max(length,clock.ticks(result.length/rate)):length;
    result.settings=std::move(settings);
    for(const auto& point:clock.events()){
        if(point.time>length)break;
        const auto frame=clock.sample(point.time,rate);
        if(!result.tempoPoints.empty()&&result.tempoPoints.back().frame==frame)result.tempoPoints.back()={frame,point.bpm,point.time};
        else result.tempoPoints.push_back({frame,point.bpm,point.time});
    }
    if(result.settings.clockTime){
        result.loopStart=referenceSample(result.settings.referenceLoopStart,rate,speed);
        result.loopEnd=result.settings.referenceLoopEnd?referenceSample(result.settings.referenceLoopEnd,rate,speed):result.length;
        result.loopStartTick=clock.ticks(result.loopStart/rate);
        result.loopEndTick=clock.ticks(result.loopEnd/rate);
    }else{
        result.loopStart=clock.sample(result.settings.loopStart,rate);
        result.loopEnd=result.settings.loopEnd?std::min(result.length,clock.sample(result.settings.loopEnd,rate)):result.length;
        result.loopStartTick=result.settings.loopStart;
        result.loopEndTick=result.loopEnd==result.length&&result.settings.fixedClock()?clock.ticks(result.length/rate):
            (result.settings.loopEnd?result.settings.loopEnd:length);
    }
    if(result.settings.repeats&&(result.loopEnd>result.length||result.loopStart>=result.loopEnd))
        throw std::runtime_error("Loop endpoints do not fit the playback duration");
    result.patternLoopVariations=patternLoops.groups;
    result.patternCheckpointLoop=patternLoops.checkpointLoop;
    if(result.settings.countInBars) {
        double slowest=clock.events().front().bpm;unsigned beats=1,denominator=128;
        for(const auto& t:clock.events())slowest=std::min(slowest,t.bpm);
        for(const auto& m:result.meter.events()){beats=std::max(beats,unsigned(m.beats));denominator=std::min(denominator,unsigned(m.denominator));}
        const long double longest=static_cast<long double>(rate)*60/slowest*4/denominator*beats*result.settings.countInBars;
        if(longest>static_cast<long double>(INT64_MAX)/2)throw std::runtime_error("Count-in duration capacity exceeded");
    }
    const auto channel=[&](std::uint32_t id) {
        const auto found=std::find(result.channels.begin(),result.channels.end(),id);
        if(found!=result.channels.end())return static_cast<std::uint16_t>(found-result.channels.begin());
        if(result.channels.size()==128)throw std::runtime_error("Internal synth supports 128 distinct PChannels per plan");
        result.channels.push_back(id);return static_cast<std::uint16_t>(result.channels.size()-1);
    };
    const auto emit=[&](Event event,EventSource source,std::uint32_t destination,std::vector<Event>& events){
        source.muted=destination==music::mutedChannel;
        if(source.muted&&!keepRouting)return;
        if(keepRouting)event.source=source;
        event.silent|=source.muted;
        if(!source.muted){
            const auto target=source.bandPatch?source.pchannel:destination;
            event.channel=channel(target);
            if(event.midi)event.midi->channel=target;
        }
        events.push_back(event);
    };
    const auto emitScore=[&](Event event,EventSource source,std::uint32_t destination){
        emit(event,source,destination,result.events);
    };
    // Parameter lanes share the score cursor with notes, including clock/tempo changes,
    // while keeping their normalized values and identities out of the MIDI stream.
    std::vector<music::InstrumentParameterLane> automation;
    for(const auto& incoming:instrumentAutomation){
        auto found=std::ranges::find(automation,incoming.parameter,&music::InstrumentParameterLane::parameter);
        if(found==automation.end())automation.push_back(incoming);
        else found->curves.insert(found->curves.end(),incoming.curves.begin(),incoming.curves.end());
    }
    for(auto& lane:automation){
        auto& curves=lane.curves;
        if(curves.empty())continue;
        std::stable_sort(curves.begin(),curves.end(),[](const auto& a,const auto& b){return a.start<b.start;});
        const auto index=static_cast<std::uint32_t>(result.instrumentAutomation.size());
        auto& points=result.instrumentAutomation.emplace_back(InstrumentAutomationLane{std::move(lane.parameter),{}}).points;
        const auto pchannel=result.instrumentAutomation.back().parameter.channel;
        const auto add=[&](std::int64_t at,float value,std::int64_t begin){
            if(at>=result.length)return;
            if(result.events.size()>=2000000)throw std::runtime_error("Instrument automation event capacity exceeded");
            points.push_back({at,value});
            emitScore({at,SIZE_MAX,{},false,ControlEvent{{},0,begin,index,value}}, {pchannel,0},pchannel);
        };
        float held=curves.front().from;
        if(curves.front().start>0)add(0,held,0);
        for(std::size_t n=0;n<curves.size();++n){
            const auto& curve=curves[n];
            if(!music::knownParameterShape(curve.shape)||curve.flags||curve.start<0||curve.end<curve.start||
                !std::isfinite(curve.from)||!std::isfinite(curve.to)||curve.from<0||curve.from>1||curve.to<0||curve.to>1)
                throw std::runtime_error("Invalid instrument automation curve");
            const auto start=sampleAt(curve.start,false), finish=sampleAt(curve.end,false);
            if(start>=result.length)break;
            const auto next=n+1<curves.size()?sampleAt(curves[n+1].start,false):result.length;
            if(next<=start)continue;
            const auto last=std::min({finish,next-1,result.length-1});
            const bool jump=curve.shape==music::ParameterShape::jump||finish==start;
            const auto initial=jump?curve.to:curve.from;
            if(start>0&&held!=initial&&(points.empty()||points.back().frame<start-1))add(start-1,held,start);
            add(start,initial,start);
            held=initial;
            if(jump)continue;
            const auto atFrame=[&](std::int64_t frame){
                if(frame==finish)return curve.to;
                const auto nextTempo=std::upper_bound(result.tempoPoints.begin(),result.tempoPoints.end(),frame,
                    [](auto at,const auto& tempo){return at<tempo.frame;});
                const auto& tempo=nextTempo==result.tempoPoints.begin()?*nextTempo:*std::prev(nextTempo);
                const auto tick=tempo.tick+(frame-tempo.frame)*tempo.bpm*music::clocksPerQuarter/(rate*60.0);
                return static_cast<float>(music::parameterValue(curve,(tick-curve.start)/(curve.end-curve.start)));
            };
            // Include the endpoint and the tempo boundaries as well as samples of non-linear shapes.
            constexpr std::int64_t spacing=128;
            auto nextTempo=std::upper_bound(result.tempoPoints.begin(),result.tempoPoints.end(),start,
                [](auto at,const auto& tempo){return at<tempo.frame;});
            for(auto frame=start;frame<last;){
                frame=std::min(last,frame+spacing);
                if(nextTempo!=result.tempoPoints.end()&&nextTempo->frame<=frame)frame=(nextTempo++)->frame;
                held=atFrame(frame);
                add(frame,held,start);
            }
        }
    }
    if(routes.size()>1000000||changes.size()>2000000)throw std::runtime_error("Sampler route/channel setting capacity exceeded");
    for(auto& r:routes){if(r.pchannel>=0xfffffffcu)throw std::runtime_error("Invalid sampler PChannel");if(r.begin)r.beginFrame=sampleAt(*r.begin,r.beginMilliseconds);if(r.end)r.endFrame=sampleAt(*r.end,r.endMilliseconds);if(r.endFrame<r.beginFrame)throw std::runtime_error("Invalid sampler route");channel(r.pchannel);}result.samplerRoutes=std::move(routes);
    for(const auto& s:result.samples)if(s.pchannel)channel(*s.pchannel);
    if(waves.size()>100000)throw std::runtime_error("Wave clip capacity exceeded");
    for(std::size_t i=0;i<waves.size();++i){auto& w=waves[i];
        if(!w.frames()||(w.stream&&(w.left||w.right))||(w.right&&w.right->size()!=w.frames())||!std::isfinite(w.sampleRate)||w.sampleRate<8000||w.sampleRate>384000||!std::isfinite(w.gain)||w.gain<0||w.gain>1000000||w.pchannel>=0xfffffffcu||w.pitch< -12000||w.pitch>12000||w.time<0||w.duration<=0||w.time>INT64_MAX-w.duration||w.offset<0||std::uint64_t(w.loopStart)+w.loopLength>w.frames())throw std::runtime_error("Invalid Wave clip");
        if(w.left)for(const auto value:*w.left)if(!std::isfinite(value))throw std::runtime_error("Non-finite Wave PCM");if(w.right)for(const auto value:*w.right)if(!std::isfinite(value))throw std::runtime_error("Non-finite Wave PCM");
        const auto frame=[&](std::int64_t time){return referenceSample(static_cast<std::uint64_t>(time),rate,speed);};
        w.startFrame=w.clockTime?frame(w.time):clock.sample(w.time,rate);w.endFrame=w.clockTime?frame(w.time+w.duration):clock.sample(w.time+w.duration,rate);
        if(w.endFrame<=w.startFrame)w.endFrame=w.startFrame+1;
        w.startPhase=static_cast<double>(static_cast<long double>(w.offset)*w.sampleRate/10000000.0L);w.step=w.sampleRate/rate*std::exp2(w.pitch/1200.0);
        if(w.startPhase>=w.frames())throw std::runtime_error("Wave start offset is outside PCM");
        if(!w.placementKey)w.placementKey=i+1;
        const auto target=w.clockTime?frameRouting.at(w.pchannel,w.groups,w.startFrame):routing.at(w.pchannel,w.groups,w.time);
        if(w.clockTime||w.startFrame<result.length){
            const auto dest=target==music::mutedChannel?target:w.pchannel;
            const EventSource source{w.pchannel,w.groups};
            emitScore({w.startFrame,notes.size()+i,{},true,{},0,{},1,i},source,dest);
            emitScore({w.endFrame,notes.size()+i,{},false,{},0,{},1,i},source,dest);
        }
    }
    result.waves=std::move(waves);
    result.events.reserve(notes.size() * 2);
    auto velocity=prepareVelocity(velocityTools,notes);
    auto harmonic=harmonicNotes.begin();
    auto nextPickup=pickupNotes.begin();
    auto nextTail=patternTailNotes.begin();
    auto variationNote=patternLoops.notes.begin();
    auto expression=noteExpressions.begin();
    for (std::size_t i = 0; i < notes.size(); ++i) {
        const auto* lane=expression!=noteExpressions.end()&&expression->index==i?&*expression++:nullptr;
        auto note = notes[i];
        const auto authoredTime=note.time;
        MusicValue musicValue;
        if(harmonic!=harmonicNotes.end()&&harmonic->index==i){musicValue=harmonic->pitch;++harmonic;}
        if (note.duration <= 0 || note.time > std::numeric_limits<music::Tick>::max() - note.duration || note.pitch > 127 || note.velocity > 127 || note.releaseVelocity > 127 || !note.velocity)
            throw std::runtime_error("Invalid playback note");
        const bool selected=nextPickup!=pickupNotes.end()&&*nextPickup==i;
        if(selected)++nextPickup;
        const bool tail=nextTail!=patternTailNotes.end()&&*nextTail==i;
        if(tail)++nextTail;
        const auto start = sampleAt(note.time,note.milliseconds);
        auto membership=variationNote!=patternLoops.notes.end()&&variationNote->index==i?variationNote++->member:LoopVariationMember{};
        if(membership.mask&&start<result.loopStart){
            if(!includesLoopVariation(result,membership,0))continue;
            membership={};
        }
        const auto onset = std::max<std::int64_t>(0,start);
        auto end=sampleAt(note.time+note.duration,note.milliseconds);
        if(!tail&&!patternTailNotes.empty())end=std::min(end,result.length);
        const bool pickup=selected&&start<0;
        if ((!tail&&onset>=result.length)||(!pickup&&end<=0))continue;
        const EventSource source{note.channel,note.groups,note.pitch,note.velocity,false,false,musicValue};
        const auto target=routeAt(note.channel,note.groups,note.time,note.milliseconds,start);
        if(target!=music::mutedChannel){
            note.channel=target;
            if(note.milliseconds&&!velocity.empty())note.time=clock.ticks(start/rate);
            note.velocity=playbackVelocity(velocity,note);
        }
        if(!note.velocity&&!keepRouting)continue;
        Event on{onset,i,note,true,{}};on.milliseconds=note.milliseconds;on.silent=!note.velocity||!musicValue.hasFallback;
        on.loopVariation=membership;
        auto off=on;off.on=false;off.frame=std::max(onset+1,end);
        if(tail&&(!on.silent||musicValue.mode)&&target!=music::mutedChannel)
            result.patternTailEnd=std::max(result.patternTailEnd,off.frame+1);
        if(pickup){
            auto early=on;early.frame=start;
            if(!on.silent&&target!=music::mutedChannel){
                emit(early,source,target,result.pickupEvents);
                if(end<=0){
                    early.on=false;early.frame=std::max(start+1,end);
                    emit(early,source,target,result.pickupEvents);
                }else on.pickupAlreadyStarted=true;
            }
        }
        if(lane){
            const auto begin=static_cast<std::uint32_t>(result.noteExpressionPoints.size());
            const auto expressionEnd=pickup&&end<=0?std::max(start+1,end):off.frame;
            for(const auto& point:lane->points){
                if(result.noteExpressionPoints.size()>=UINT32_MAX)throw std::runtime_error("Playback Note Expression capacity exceeded");
                auto event=on;
                event.frame=std::clamp(sampleAt(authoredTime+point.offset,note.milliseconds),pickup?start:onset,expressionEnd-1);
                event.control=ControlEvent{.noteExpression=static_cast<std::uint32_t>(result.noteExpressionPoints.size())};
                event.priority=3;
                result.noteExpressionPoints.push_back({event.frame,point.type,point.value});
                if(pickup&&event.frame<0)emit(event,source,target,result.pickupEvents);
                else emitScore(event,source,target);
            }
            result.noteExpressions.push_back({i,begin,static_cast<std::uint32_t>(result.noteExpressionPoints.size()),note.milliseconds});
        }
        if(end<=0)continue;
        emitScore(on,source,target);
        if(!result.settings.holdAuditionNotes)emitScore(off,source,target);
    }
    for(const auto& event:result.pickupEvents)result.pickupStart=std::min(result.pickupStart,event.frame);
    auto variationCurve=patternLoops.curves.begin();
    for(std::size_t index=0;index<curves.size();++index) {
        const auto& curve=curves[index];
        if(!music::supportedCurve(curve))throw std::runtime_error("Invalid playback curve");
        auto membership=variationCurve!=patternLoops.curves.end()&&variationCurve->index==index?variationCurve++->member:LoopVariationMember{};
        const auto start=sampleAt(curve.time,curve.milliseconds);
        if(membership.mask&&start<result.loopStart){
            if(!includesLoopVariation(result,membership,0))continue;
            membership={};
        }
        const auto c=curve.controller;
        if((c.type!=3&&(c.type!=4||(c.data!=7&&c.data!=10&&c.data!=11&&c.data!=64&&c.data!=120&&c.data!=121&&c.data!=123)))||(curve.flags&~1))++result.unsupportedControllers;
        const auto steps=music::curveSteps(curve);
        const auto curveEvent=[&](std::int64_t frame,int value,std::int64_t begin){
            Event event{frame,0,{},false,ControlEvent{c,value,begin}};
            event.milliseconds=curve.milliseconds;
            event.loopVariation=membership;
            return event;
        };
        const auto begin=std::max<std::int64_t>(0,start);
        auto last=begin;
        int previous=INT32_MIN;std::uint32_t previousTarget=music::mutedChannel;
        for(std::uint32_t i=0;i<=steps;++i) {
            const auto [tick,value]=music::sampleCurve(curve,i,steps);
            const auto position=sampleAt(tick,curve.milliseconds);
            const auto target=routeAt(curve.channel,curve.groups,tick,curve.milliseconds,position);
            if(value==previous&&target==previousTarget)continue;
            previous=value;previousTarget=target;
            const auto frame=std::max<std::int64_t>(0,position);if(frame>=result.length)continue;
            emitScore(curveEvent(frame,value,begin),{curve.channel,curve.groups},target);
            last=frame;
            if(result.events.size()>2000000)throw std::runtime_error("Controller event capacity exceeded");
        }
        if(curve.flags&1){
            const auto tick=curve.time+curve.duration+curve.resetDuration;
            const auto frame=sampleAt(tick,curve.milliseconds);
            const auto target=routeAt(curve.channel,curve.groups,tick,curve.milliseconds,frame);
            if(begin<result.length&&frame>begin){
                auto reset=curveEvent(frame,curve.reset,begin);
                reset.source={curve.channel,curve.groups};
                if(target!=music::mutedChannel)reset.channel=channel(target);
                else reset.silent=true;
                result.curveResets.push_back({frame,reset});
            }
            if(!curve.resetOnCutOnly&&frame>=0&&frame<result.length){
                emitScore(curveEvent(frame,curve.reset,begin),{curve.channel,curve.groups},target);
                last=std::max(last,frame);
            }
        }
        if(last>begin)result.curveLifetimes.emplace_back(begin,last);
    }
    std::sort(result.curveLifetimes.begin(),result.curveLifetimes.end());
    std::int64_t lastCurve=0;
    for(auto& [begin,end]:result.curveLifetimes){lastCurve=std::max(lastCurve,end);end=lastCurve;}
    for(const auto& c:changes){
        if(c.channel>=0xfffffffcu||!c.transpose)throw std::runtime_error("Invalid PChannel transpose change");
        const auto position=sampleAt(c.time,c.milliseconds);
        const auto target=routeAt(c.channel,c.groups,c.time,c.milliseconds,position);
        const auto frame=std::max<std::int64_t>(0,position);
        if(frame<=result.length){
            Event event{frame,0,{},false,{},0,{},0,{},c.transpose};
            event.milliseconds=c.milliseconds;
            emitScore(event,{c.channel,c.groups},target);
            if(result.pickupStart<0&&c.time<=0){
                event.frame=result.pickupStart;
                emit(event,{c.channel,c.groups},target,result.pickupEvents);
            }
        }
    }
    for(const auto& value:midi){
        if(!music::validMidi(value.message)||value.priority>1)throw std::runtime_error("Invalid playback MIDI event");
        auto message=value.message;
        const bool articulation=message.articulation!=music::ArticulationMode::none;
        const auto position=sampleAt(value.time,value.milliseconds);
        const auto target=routeAt(message.channel,value.groups,value.time,value.milliseconds,position);
        const bool bandPatch=value.priority==0&&(message.status==0xc0||(message.status==0xb0&&(message.data1==0||message.data1==32)));
        const auto frame=std::max<std::int64_t>(0,position);
        if(frame<result.length){
            Event event{frame,0,{},false,{},0,message,articulation?std::uint8_t{2}:value.priority};
            event.milliseconds=value.milliseconds;
            event.percussion=value.percussion;
            const EventSource source{message.channel,value.groups,0,0,false,bandPatch};
            emitScore(event,source,target);
            // Band initialization is available for the first pickup as well
            // as the body. Other MIDI messages keep their score timing.
            if(!articulation&&result.pickupStart<0&&value.time<=0&&value.priority==0&&!noteOn(message)&&!noteOff(message)){
                event.frame=result.pickupStart;
                emit(event,source,target,result.pickupEvents);
            }
        }
    }
    if(result.events.size()+result.pickupEvents.size()>2000000)throw std::runtime_error("MIDI event capacity exceeded");
    sortPlaybackEvents(result.events);
    sortPlaybackEvents(result.pickupEvents);
    if(keepRouting){
        result.muteFrames=std::move(frameRouting);result.velocityLanes=std::move(velocity);
        result.wireNoteCount=notes.size();
        std::map<std::tuple<std::uint32_t,std::uint32_t,std::uint8_t>,std::deque<std::size_t>> rawNotes;
        for(auto& event:result.events)if(event.midi){
            event.id=SIZE_MAX;
            const auto m=*event.midi;
            const auto key=std::tuple(event.source.pchannel,event.source.groups,m.data1);
            if(noteOn(m)){
                event.id=result.wireNoteCount++;
                rawNotes[key].push_back(event.id);
            }else if(noteOff(m)){
                const auto found=rawNotes.find(key);
                if(found!=rawNotes.end()&&!found->second.empty()){
                    event.id=found->second.front();found->second.pop_front();
                }
            }
        }
    }
    if(timedTracks||std::any_of(result.waves.begin(),result.waves.end(),[](const auto& wave){return wave.clockTime;})){
        for(std::size_t i=0;i<result.events.size();++i){
            const auto& event=result.events[i];
            const bool wall=event.milliseconds||(event.wave&&result.waves[*event.wave].clockTime);
            (wall?result.wallEvents:result.scoreEvents).push_back(i);
        }
    }
    // Resolve each Note On at its own Band state; its Note Off keeps that
    // pitch even when a later Band changes transpose while the key is held.
    std::array<int,128> transposes{};std::vector<int> pitches(notes.size(),-1);
    for(auto& e:result.events){if(e.silent)continue;if(e.transpose)transposes[e.channel]=*e.transpose;else if(!e.control&&!e.midi&&!e.wave){if(e.on){const auto pitch=int(e.note.pitch)+transposes[e.channel];pitches[e.id]=pitch>=0&&pitch<128?pitch:-1;}const auto pitch=pitches[e.id];e.silent=pitch<0;if(!e.silent)e.note.pitch=static_cast<std::uint8_t>(pitch);}}
    // Checkpoints bound seek work to at most 255 preceding events. They are
    // built here, including sample phase, envelopes, sustain and pitch bend.
    detail::SynthState state;std::int64_t at=0;
    result.checkpoints.push_back({0,0,state});
    for(std::size_t i=0;i<result.events.size();++i) {
        const auto& e=result.events[i];advance(state,result,e.frame-at);at=e.frame;
        if(i&&i%256==0)result.checkpoints.push_back({at,i,state});
        if(e.wave&&waveNeedsChase(result.waves[*e.wave])){
            if(e.on){
                const auto end=result.waves[*e.wave].endFrame;
                const auto latest=result.waveChaseStarts.empty()?end:std::max(end,result.waveChaseStarts.back().latestEnd);
                result.waveChaseStarts.push_back({i,latest});
            }
            continue;
        }
        if(includesLoopVariation(result,e.loopVariation,result.patternCheckpointLoop))dispatch(state,result,e);
    }
    if(!result.pickupEvents.empty()){
        state={};
        at=result.pickupStart;
        result.pickupCheckpoints.push_back({at,0,state});
        std::array<int,128> transposes{};
        for(std::size_t i=0;i<result.pickupEvents.size();++i){
            auto& event=result.pickupEvents[i];
            advance(state,result,event.frame-at);
            at=event.frame;
            if(i&&i%256==0)result.pickupCheckpoints.push_back({at,i,state});
            if(!event.silent){
                if(event.transpose)transposes[event.channel]=*event.transpose;
                else if(event.on){
                    const auto pitch=int(event.note.pitch)+transposes[event.channel];
                    event.silent=pitch<0||pitch>127;
                    if(!event.silent)event.note.pitch=static_cast<std::uint8_t>(pitch);
                }
            }
            dispatch(state,result,event,0,{&result,0});
        }
    }
    result.hasWaveChase=!result.waveChaseStarts.empty();
    const auto& meters=result.meter.events();
    for(std::size_t i=0;i<meters.size()&&meters[i].time<length;++i) {
        const auto end=i+1<meters.size()?std::min(length,meters[i+1].time):length;
        const auto beat=music::clocksPerQuarter*4/meters[i].denominator;
        for(auto t=meters[i].time;t<end;) {
            result.beats.push_back({clock.sample(t,rate),(t-meters[i].time)%(beat*meters[i].beats)==0});
            if(result.beats.size()>2000000)throw std::runtime_error("Metronome capacity exceeded");
            if(t>INT64_MAX-beat)break;t+=beat;
        }
    }
    // Held audition has no scheduled note-off or transport end. Keep its
    // compiled timing tables bounded by the authored preview length.
    if(result.settings.holdAuditionNotes)result.length=INT64_MAX;
    return result;
}

void Renderer::setPlan(RenderPlan plan) {
    if(plan.checkpoints.empty())throw std::runtime_error("RenderPlan must be prepared with compile()");
    auto next=std::make_unique<Publication>(std::move(plan),1,false);
    preparePublication(*next);
    clearTriggers();
    clearStyles(SIZE_MAX);
    stopContinuations();
    scriptRead_.store(0);scriptWrite_.store(0);publishedScriptWrite_.store(0);scriptDiscardBefore_.store(0);
    scriptInstance_=0;scriptCursor_={};
    waveAuditionChanges_.clear();waveAuditionInstance_=0;
    performanceMidiClock_={};
    rootMidiLayer_=0;activeWireCount_=0;
    transitionPickup_={};
    scriptStateVersion_.store(0);lastScriptInstances_={};
    for(auto& instance:activeScriptInstances_)instance.store(0);
    primaryQueueVisible_=primaryQueueWrite_.load(std::memory_order_relaxed);
    discardPrimaryQueue();
    primaryQueueRead_.store(0,std::memory_order_relaxed);
    primaryQueueWrite_.store(0,std::memory_order_relaxed);
    primaryQueueVisible_=0;
    primaryQueueDiscardBefore_=0;
    if(bridgePlaying_&&current_->primaryCue)setLaunchPhase(*current_,LaunchPhase::cancelled);
    controlMask_=0;
    for(auto& slot:controls_){
        slot.pending.store(nullptr);
        slot.queued=nullptr;slot.alignment.reset();
        slot.stopRequest.store(0);slot.stopMode=StopMode::immediate;
        slot.previousFrame=-1;
        slot.click={};slot.countInEnd=0;slot.clickFrame=-1;
        slot.launch.store(0);slot.lyric.store(0);slot.position.store(0);slot.active.store(false);slot.countingIn.store(false);
    }
    blockTraceCount_=0;
    pending_.store(nullptr);owned_.clear();serial_=1;seen_=0;adopted_.store(0);
    owned_.push_back(std::move(next));
    current_=owned_.back().get();queued_=nullptr;bridgePlaying_=fromBridge_=fromLoopPlan_=false;launchResult(0,LaunchPhase::idle);
    plan_=audioPathOwner_=&current_->plan;state_={};clock_={};clearLive();chaseMonitor(0);chaseNeeded_=false;frame_=originFrame_=0;event_=marker_=lyric_=0;pulse_={};
    nextTrigger_=0;publishedChildren_.store(0);
    activeLyric_=0;publishedPrimary_.store(0);publishedLyric_.store(0);running_=false;loops_=0;
    boundary_=INT64_MAX;boundaryMode_=StopMode::immediate;stopFollowers_=false;countIn_=countElapsed_=0;click_.remaining=0;
    requestedStart_.store(noStart);stopRequest_.store(0);for(auto& request:stopLaunchRequests_)request.store(0);publishedFrame_.store(0);publishedTick_.store(0);
    pickupFrame_=0;pickupEvent_=SIZE_MAX;
    publishedRate_.store(plan_->sampleRate);publishedCountIn_.store(false);publishedLoops_.store(0);playing_.store(false);
    publishedTempo_.store(plan_->tempoPoints.front().bpm);
    publishedUnmodifiedTempo_.store(plan_->tempoPoints.front().bpm / plan_->clockSpeed);
    publishedControl_.store(false);
    publishedVoices_.store(0);clockRunning_.store(false);
    publishedPcmBytes_.store(current_->pcmBytes,std::memory_order_relaxed);
    elapsedFrames_=0;elapsedBase_=0;elapsedRate_=plan_->sampleRate;cancelledCountInRemaining_=0;
    transportStarted_=transportEnded_=false;
    publishTransport(TransportPhase::idle,0);
    seen_=serial_;acknowledge();adopted_.store(serial_,std::memory_order_release);
}

TransportPosition Renderer::transportPosition() const noexcept {
    // The reader can retry on the UI thread. Publication uses no locks or allocation.
    for(;;){
        const auto version=publishedTransport_.version.load();
        if(version&1u)continue;
        TransportPosition position{publishedTransport_.run.load(),publishedTransport_.tick.load(),
            publishedTransport_.elapsed.load(),publishedTransport_.offset.load(),publishedTransport_.phase.load(),
            publishedTransport_.cancelledCountInRemaining.load(),publishedTransport_.loops.load(),{}};
        if(const auto tick=publishedTransport_.replacedTick.load();tick>=0)
            position.replacedPrimary=ReplacedPrimaryPosition{tick,publishedTransport_.replacedElapsed.load(),
                publishedTransport_.replacedOffset.load()};
        if(publishedTransport_.version.load()==version)return position;
    }
}

void Renderer::beginTransport() noexcept {
    ++transportRun_;
    elapsedFrames_=0;elapsedBase_=0;elapsedRate_=plan_->sampleRate;
    cancelledCountInRemaining_=0;
    transportStarted_=true;transportEnded_=false;
}

void Renderer::transportRate(double rate) noexcept {
    if(rate==elapsedRate_)return;
    elapsedBase_+=static_cast<double>(elapsedFrames_)/elapsedRate_;
    elapsedFrames_=0;elapsedRate_=rate;
}

void Renderer::publishTransport(TransportPhase phase,music::Tick tick) noexcept {
    const auto version=publishedTransport_.version.load(std::memory_order_relaxed);
    publishedTransport_.version.store(version+1);
    publishedTransport_.run.store(transportRun_);
    publishedTransport_.tick.store(tick);
    publishedTransport_.elapsed.store(elapsedBase_+static_cast<double>(elapsedFrames_)/elapsedRate_);
    const auto position=plan_->patternTailEnd?std::min(frame_,plan_->length):frame_;
    publishedTransport_.offset.store(static_cast<double>(position)/plan_->sampleRate*plan_->clockSpeed);
    publishedTransport_.phase.store(phase);
    publishedTransport_.cancelledCountInRemaining.store(cancelledCountInRemaining_);
    publishedTransport_.loops.store(loops_);
    publishedTransport_.replacedTick.store(plan_->referenceIndex?replacedPrimaryPosition_.tick:-1);
    if(plan_->referenceIndex){
        publishedTransport_.replacedElapsed.store(replacedPrimaryPosition_.elapsed);
        publishedTransport_.replacedOffset.store(replacedPrimaryPosition_.offset);
    }
    publishedTransport_.version.store(version+2);
}
void Renderer::collectRetired() {
    const auto seen=receivedPublication_.load(std::memory_order_acquire);
    std::erase_if(owned_,[&](const auto& p){
        const auto generation=p->generation;
        if((!p->primaryCue&&p->controlSlot==SIZE_MAX&&generation>seen)||
            p->inPrimaryQueue.load(std::memory_order_acquire))return false;
        if(p->controlSlot!=SIZE_MAX&&p->continuations.load(std::memory_order_acquire))return false;
        // A cue becoming current publishes its retained generation before
        // releasing the queue pin. Read the slots after that pin.
        const auto held=retained_.load(std::memory_order_acquire);
        return generation!=(held>>32)&&generation!=static_cast<std::uint32_t>(held)
            &&!p->inBlockTrace.load(std::memory_order_acquire)
            &&p->pendingScripts.load(std::memory_order_acquire)==0
            &&p->continuations.load(std::memory_order_acquire)==0;
    });
}
void Renderer::takeScriptCalls(ScriptCalls& result,std::size_t renderer) {
    // The visible queue and the list of active instances describe the same
    // completed block. A newer block may end a session with calls still queued.
    decltype(lastScriptInstances_) active{};
    std::uint64_t write=0;
    bool stable=false;
    for(int attempt=0;attempt<3&&!stable;++attempt){
        const auto version=scriptStateVersion_.load(std::memory_order_acquire);
        if(version&1)continue;
        write=publishedScriptWrite_.load(std::memory_order_relaxed);
        for(std::size_t i=0;i<active.size();++i)active[i]=activeScriptInstances_[i].load(std::memory_order_relaxed);
        std::atomic_thread_fence(std::memory_order_acquire);
        stable=version==scriptStateVersion_.load(std::memory_order_relaxed);
    }
    if(!stable){result.stable=false;return;}
    auto read=scriptRead_.load(std::memory_order_relaxed);
    result.calls.reserve(result.calls.size()+static_cast<std::size_t>(write-read));
    for(;read!=write;++read){
        const auto& entry=scriptCalls_[read%scriptCalls_.size()];
        if(read>=scriptDiscardBefore_.load(std::memory_order_acquire)){
            const auto position=entry.primary&&renderer==0&&entry.cue->timing!=ScriptCueTiming::atTime
                ?std::optional(ScriptLaunchPosition{entry.cue->time,entry.instance,entry.loop}):std::nullopt;
            result.calls.push_back({*entry.cue,entry.instance,entry.loop,entry.outputFrame,renderer,position});
        }
        entry.owner->pendingScripts.fetch_sub(1,std::memory_order_release);
        scriptRead_.store(read+1,std::memory_order_release);
    }
    for(const auto instance:active)if(instance)result.active.emplace_back(renderer,instance);
}
int Renderer::scriptBlockSize(int maximum,bool followsTempo) const noexcept {
    if(maximum<=1)return maximum;
    if(pending_.load(std::memory_order_relaxed)||queued_||
        primaryQueueWrite_.load(std::memory_order_relaxed)!=primaryQueueRead_.load(std::memory_order_relaxed)||
        requestedStart_.load(std::memory_order_relaxed)!=noStart||
        stopRequest_.load(std::memory_order_relaxed)||std::any_of(stopLaunchRequests_.begin(),stopLaunchRequests_.end(),
            [](const auto& request){return request.load(std::memory_order_relaxed)!=0;}))return 1;
    if(childCount_||(current_&&current_->pendingReferenceCount))return 1;
    if(!running_||!plan_)return maximum;
    const bool divided=!plan_->wallTriggers.empty();
    const auto score=divided?(nextTrigger_<plan_->scoreTriggers.size()?plan_->scoreTriggers[nextTrigger_]:SIZE_MAX):
        (nextTrigger_<plan_->triggers.size()?nextTrigger_:SIZE_MAX);
    const auto wall=clock_.wallTrigger<plan_->wallTriggers.size()?plan_->wallTriggers[clock_.wallTrigger]:SIZE_MAX;
    const bool triggers=score!=SIZE_MAX||wall!=SIZE_MAX;
    if(!triggers&&!plan_->hasLocalScripts&&!primaryReferenceCount_)return maximum;
    if(followsTempo||countIn_>0)return 1;
    const bool repeat=producer_playback_can_repeat(loopEligible_,plan_->settings.repeats,loops_);
    const auto end=repeat?plan_->loopEnd:plan_->length;
    auto frames=std::min<std::int64_t>(maximum,end-frame_);
    if(score!=SIZE_MAX)frames=std::min(frames,plan_->triggers[score].frame-frame_);
    if(wall!=SIZE_MAX)frames=std::min(frames,plan_->triggers[wall].frame-clock_.wallFrame);
    for(std::size_t i=0;i<scriptCursor_.next.size();++i){
        const auto& cues=plan_->scripts[i];
        const auto next=std::find_if(cues.begin()+scriptCursor_.next[i],cues.end(),[&](const auto& cue){
            return cue.frame>=scriptCursor_.start&&cue.frame<end;
        });
        if(next!=cues.end())frames=std::min(frames,next->due-frame_+1);
    }
    return static_cast<int>(std::max<std::int64_t>(1,frames));
}
void Renderer::discardScriptCalls() noexcept {
    const auto write=scriptWrite_.load(std::memory_order_acquire);
    auto discard=scriptDiscardBefore_.load(std::memory_order_relaxed);
    while(discard<write&&!scriptDiscardBefore_.compare_exchange_weak(discard,write,
        std::memory_order_release,std::memory_order_relaxed)){}
}
void Renderer::dispatchScripts(const Publication& publication,const RenderPlan& plan,detail::ScriptCursor& cursor,std::int64_t frame,std::int64_t end,
        std::uint64_t instance,std::uint64_t loops,std::uint64_t outputFrame,bool primary) noexcept {
    for(;;){
        const detail::ScriptPoint* selected=nullptr;
        std::int64_t due=0;
        std::size_t mode=0;
        for(std::size_t i=0;i<cursor.next.size();++i){
            const auto& cues=plan.scripts[i];
            auto& next=cursor.next[i];
            while(next<cues.size()&&(cues[next].frame<cursor.start||cues[next].frame>=end))++next;
            if(next==cues.size())continue;
            const auto& cue=cues[next];
            const auto at=cue.due;
            if(at>frame)continue;
            if(!selected||std::pair(at,cue.order)<std::pair(due,selected->order)){
                selected=&cue;
                due=at;
                mode=i;
            }
        }
        if(!selected)break;
        ++cursor.next[mode];
        const auto write=scriptWrite_.load(std::memory_order_relaxed);
        if(write-scriptRead_.load(std::memory_order_acquire)>=scriptCalls_.size()){
            scriptDrops_.fetch_add(1,std::memory_order_relaxed);
            continue;
        }
        publication.pendingScripts.fetch_add(1,std::memory_order_relaxed);
        scriptCalls_[write%scriptCalls_.size()]={&publication,&selected->cue,instance,loops,outputFrame,primary};
        scriptWrite_.store(write+1,std::memory_order_release);
    }
}
void Renderer::publishScriptInstances() noexcept {
    const auto write=scriptWrite_.load(std::memory_order_relaxed);
    decltype(lastScriptInstances_) active{};
    active.front()=running_&&plan_->hasLocalScripts?scriptInstance_:0;
    for(std::size_t i=0;i<childCount_;++i){
        const auto slot=childOrder_[i];
        const auto& child=children_[slot];
        if(child.plan&&child.plan->hasLocalScripts)active[slot+1]=child.scriptInstance;
    }
    if(active==lastScriptInstances_&&write==publishedScriptWrite_.load(std::memory_order_relaxed))return;
    lastScriptInstances_=active;
    scriptStateVersion_.fetch_add(1,std::memory_order_acq_rel);
    for(std::size_t i=0;i<active.size();++i)activeScriptInstances_[i].store(active[i],std::memory_order_relaxed);
    publishedScriptWrite_.store(write,std::memory_order_relaxed);
    scriptStateVersion_.fetch_add(1,std::memory_order_release);
}
void Renderer::preparePublication(Publication& publication) {
    const std::array<const RenderPlan*,3> roots{&publication.plan,
        publication.bridge?&*publication.bridge:nullptr,publication.loopPlan?&*publication.loopPlan:nullptr};
    publication.pcmBytes=publicationPcmBytes(roots);
    const auto capacity=[](const RenderPlan& root){
        auto count=root.wireNoteCount;
        for(const auto& plan:root.referencePlans)count=std::max(count,plan->wireNoteCount);
        return count;
    };
    std::size_t count=0;
    for(const auto* root:roots)if(root)count=std::max(count,capacity(*root));
    publication.wireNotes.resize(count);
    publication.activeWireNotes.resize(count);
    const auto rhythmic=[](const RenderPlan& root){
        auto count=root.rhythmicTriggers;
        for(const auto& plan:root.referencePlans)count=std::max(count,plan->rhythmicTriggers);
        return count;
    };
    std::size_t pending=0;
    for(const auto* root:roots)if(root)pending=std::max(pending,rhythmic(*root));
    std::size_t endPending=0;
    const auto addReferenceSlots=[&](const RenderPlan& plan){
        for(const auto& trigger:plan.triggers){
            if(trigger.boundary==LaunchBoundary::end)++endPending;
            else if(trigger.boundary==LaunchBoundary::queue)publication.primaryReferenceSlots.push_back({&trigger});
        }
    };
    const auto prepareReferences=[&](const RenderPlan& root){
        addReferenceSlots(root);
        for(const auto& plan:root.referencePlans)addReferenceSlots(*plan);
    };
    for(const auto* root:roots)if(root)prepareReferences(*root);
    std::sort(publication.primaryReferenceSlots.begin(),publication.primaryReferenceSlots.end(),
        [](const auto& a,const auto& b){return std::less<>{}(a.trigger,b.trigger);});
    publication.pendingReferences.resize(pending*(children_.size()+1)+endPending);
    publication.primaryReferences.resize(publication.primaryReferenceSlots.size());
    std::vector<const AudioPathPlan*> audioPaths;
    std::size_t reverbCount=0;
    double echoDelaySeconds=0;
    const auto addPath=[&](const RenderPlan& plan){
        if(!plan.audioPath||std::find(audioPaths.begin(),audioPaths.end(),plan.audioPath.get())!=audioPaths.end())return;
        for(const auto& buffer:plan.audioPath->path.buffers)
            reverbCount+=static_cast<std::size_t>(std::count_if(buffer.effects.begin(),buffer.effects.end(),[](const auto& effect){
                return std::holds_alternative<AudioReverb>(effect);
            }));
        if(reverbCount>128)throw std::runtime_error("Segment and its AudioPaths exceed reverb capacity");
        echoDelaySeconds+=plan.audioPath->echoDelaySeconds;
        if(echoDelaySeconds>64)throw std::runtime_error("Segment and its AudioPaths exceed Echo delay capacity");
        audioPaths.push_back(plan.audioPath.get());
        publication.audioPaths.emplace_back(*plan.audioPath,plan.sampleRate);
    };
    const auto collect=[&](const RenderPlan& root){
        addPath(root);
        for(const auto& plan:root.referencePlans)addPath(*plan);
    };
    for(const auto* root:roots)if(root)collect(*root);
    if(!offlineWaveReads_){
        const auto prime=[&](const RenderPlan& root,std::int64_t start){
            const auto prepare=[](const RenderPlan& plan){
                primeWaveStart(plan,0,true);
                if(plan.settings.repeats)primeWaveStart(plan,plan.loopStart);
                for(const auto& trigger:plan.triggers)primeWaveStart(*trigger.target,trigger.start);
            };
            for(const auto& plan:root.referencePlans)prepare(*plan);
            prepare(root);
            if(start)primeWaveStart(root,start);
        };
        if(publication.bridge)prime(*publication.bridge,0);
        if(publication.loopPlan)prime(*publication.loopPlan,publication.loopPlan->loopStart);
        prime(publication.plan,publication.launch?publication.launch->start:0);
    }
}
detail::AudioPathMixer* Renderer::pathMixer(const Publication& publication,const AudioPathPlan* plan) noexcept {
    if(!plan)return nullptr;
    auto& paths=publication.audioPaths;
    const auto found=std::find_if(paths.begin(),paths.end(),[&](const auto& mixer){return mixer.plan()==plan;});
    return found==paths.end()?nullptr:&*found;
}
void Renderer::resetAudioPaths() noexcept {
    for(auto& path:current_->audioPaths)if(path.active()&&
        std::none_of(continuedPaths_.begin(),continuedPaths_.begin()+continuedPathCount_,[&](const auto& entry){return entry.mixer==&path;}))path.reset();
}
std::size_t Renderer::holdContinuedPath(const Publication& publication,detail::AudioPathMixer* mixer) noexcept {
    if(!mixer)return SIZE_MAX;
    for(std::size_t i=0;i<continuedPathCount_;++i)if(continuedPaths_[i].mixer==mixer){
        ++continuedPaths_[i].voices;
        return i;
    }
    auto index=std::find_if(continuedPaths_.begin(),continuedPaths_.end(),[](const auto& path){return !path.mixer;})-continuedPaths_.begin();
    if(index==static_cast<std::ptrdiff_t>(continuedPaths_.size())){
        // Continuing Waves, scores, styles and children together fit below
        // the path capacity. Any remaining entries hold reverb tails.
        index=std::find_if(continuedPaths_.begin(),continuedPaths_.end(),[](const auto& path){return !path.voices;})-continuedPaths_.begin();
        releaseContinuedPath(static_cast<std::size_t>(index),true);
    }
    const auto at=static_cast<std::size_t>(index);
    publication.continuations.fetch_add(1,std::memory_order_relaxed);
    continuedPaths_[at]={&publication,mixer,1};
    continuedPathCount_=std::max(continuedPathCount_,at+1);
    return at;
}
void Renderer::releaseContinuedPath(std::size_t index,bool reset) noexcept {
    auto& path=continuedPaths_[index];
    if(reset)path.mixer->reset();
    const auto* owner=path.publication;
    path={};
    while(continuedPathCount_&&!continuedPaths_[continuedPathCount_-1].mixer)--continuedPathCount_;
    owner->continuations.fetch_sub(1,std::memory_order_release);
}
void Renderer::dropContinuedPathVoice(std::size_t index,bool stop) noexcept {
    if(index!=SIZE_MAX&&!--continuedPaths_[index].voices&&stop)releaseContinuedPath(index,true);
}
void Renderer::releaseContinuedWave(std::size_t index,bool stop) noexcept {
    const auto removed=continuedWaves_[index];
    continuedWaves_[index]=continuedWaves_[--continuedWaveCount_];
    dropContinuedPathVoice(removed.path,stop);
    removed.publication->continuations.fetch_sub(1,std::memory_order_release);
}
void Renderer::stopContinuations(std::optional<std::uint64_t> token,bool keepControls) noexcept {
    const auto matches=[&](const Publication& owner){
        return (!keepControls||owner.controlSlot==SIZE_MAX)&&(!token||(owner.launch&&owner.launch->token==*token));
    };
    for(std::size_t i=0;i<styles_.size();++i)if(const auto* owner=styles_[i].retired;
        owner&&matches(*owner))releaseRetiredStyle(i,true);
    for(auto& score:continuedScores_)
        if(score.plan&&matches(*score.publication))releaseContinuedScore(score,true);
    for(auto i=continuedWaveCount_;i>0;--i)
        if(matches(*continuedWaves_[i-1].publication))releaseContinuedWave(i-1,true);
    for(auto i=continuedPathCount_;i>0;--i)
        if(const auto& path=continuedPaths_[i-1];path.mixer&&!path.voices&&matches(*path.publication))
            releaseContinuedPath(i-1,true);
}
void Renderer::invalidateContinuations() noexcept {
    for(std::size_t i=0;i<styles_.size();++i)if(styles_[i].retired)releaseRetiredStyle(i,true);
    for(auto& score:continuedScores_)if(score.plan)releaseContinuedScore(score,true);
    for(auto i=continuedWaveCount_;i>0;--i)
        if(!continuedWaves_[i-1].clip->noInvalidate)releaseContinuedWave(i-1,true);
}
bool Renderer::continuationHolds(std::uint32_t pchannel,std::optional<std::uint8_t> pitch) const noexcept {
    for(const auto& score:continuedScores_)if(score.plan){
        if(std::any_of(score.notes.begin(),score.notes.begin()+score.noteCount,[&](const auto& entry){
            return entry.second.pchannel==pchannel&&(!pitch||entry.second.pitch==*pitch);
        }))return true;
        if(std::any_of(score.synth.voices.begin(),score.synth.voices.end(),[&](const auto& voice){
            return voice.active&&!voice.keyDown&&score.synth.channels[voice.channel].sustain&&
                channelId(*score.plan,score.synth,voice.channel)==pchannel&&(!pitch||voice.pitch==*pitch);
        }))return true;
    }
    return false;
}
bool Renderer::rootHolds(std::uint32_t pchannel,std::optional<std::uint8_t> pitch) const noexcept {
    return std::any_of(current_->activeWireNotes.begin(),current_->activeWireNotes.begin()+activeWireCount_,[&](auto id){
        const auto& active=current_->wireNotes[id];return active.pchannel==pchannel&&(!pitch||active.pitch==*pitch);
    });
}
bool Renderer::continueScore() noexcept {
    if(!running_||countIn_||pickupEvent_!=SIZE_MAX)return false;
    const auto curveEnd=activeCurveEnd(*plan_,frame_);
    if(!activeWireCount_&&curveEnd<frame_&&std::none_of(state_.voices.begin(),state_.voices.end(),[](const auto& voice){
        return voice.active&&voice.wave==SIZE_MAX;
    }))return false;
    auto slot=std::find_if(continuedScores_.begin(),continuedScores_.end(),[](const auto& score){return !score.plan;});
    if(slot==continuedScores_.end()||activeWireCount_>slot->notes.size()){
        triggerDrops_.fetch_add(1,std::memory_order_relaxed);return false;
    }
    auto& score=*slot;
    current_->continuations.fetch_add(1,std::memory_order_relaxed);
    score.publication=current_;score.plan=plan_;score.synth=state_;score.clock=clock_;
    for(auto& voice:score.synth.voices)if(voice.wave!=SIZE_MAX)voice.active=false;
    score.frame=score.cut=frame_;score.event=event_;score.curveEnd=curveEnd;
    score.limit=plan_->events.empty()?plan_->length:std::max(plan_->length,plan_->events.back().frame);
    score.path=holdContinuedPath(*current_,pathMixer(*current_,audioPathOwner_->audioPath.get()));
    score.midiLayer=rootMidiLayer_;score.noteCount=activeWireCount_;
    for(std::size_t i=0;i<activeWireCount_;++i){
        const auto id=current_->activeWireNotes[i];
        score.notes[i]={id,current_->wireNotes[id]};
    }
    if(score.midiLayer==0)rootMidiLayer_=styleMidiLayer(styles_.size());
    else rootMidiLayer_=0;
    while(std::any_of(continuedScores_.begin(),continuedScores_.end(),[&](const auto& tail){
        return tail.plan&&tail.midiLayer==rootMidiLayer_;
    }))rootMidiLayer_=rootMidiLayer_?rootMidiLayer_+1:styleMidiLayer(styles_.size());
    return true;
}
void Renderer::releaseContinuedScore(ContinuedScore& score,bool stop) noexcept {
    const auto* owner=score.publication;
    const auto* plan=score.plan;
    const auto pathIndex=score.path;
    score.plan=nullptr;
    if(sink_){
        for(std::size_t i=0;i<plan->channels.size()+score.synth.additionalCount;++i)if(score.synth.channels[i].sustain){
            const auto channel=channelId(*plan,score.synth,i);
            if(!continuationHolds(channel)&&!rootHolds(channel))sink_->send({channel,0xb0,64,0},outputOffset_);
        }
        for(std::size_t i=0;i<score.noteCount;++i){
            const auto& note=score.notes[i].second;
            if(!continuationHolds(note.pchannel,note.pitch)&&!rootHolds(note.pchannel,note.pitch))
                sink_->send({note.pchannel,0x80,note.pitch,0},outputOffset_);
        }
    }
    resetNestedMidi(score.midiLayer);
    dropContinuedPathVoice(pathIndex,stop);
    owner->continuations.fetch_sub(1,std::memory_order_release);
}
void Renderer::advanceContinuedScore(ContinuedScore& score,double sharedTempo) noexcept {
    const auto& plan=*score.plan;
    const auto stamp=performanceMidiBase_+outputOffset_;
    const auto source=PerformanceMidiSource{performanceMidiSource_,score.midiLayer};
    while(const auto* e=nextPlaybackEvent(plan,score.frame,score.event,score.clock)){
        if(e->wave||e->transpose)continue;
        if(e->control&&e->control->noteExpression!=UINT32_MAX){
            emitInstrumentControl(score.midiLayer,*e,plan);
            continue;
        }
        if(e->control&&e->control->curveBegin<score.cut){
            if(const auto routed=routeEvent(*e,plan,score.synth,{},score.frame)){
                dispatch(score.synth,plan,*routed);
                if(emitInstrumentControl(score.midiLayer,*routed,plan))continue;
                eventMidi(*routed,plan,channelId(plan,score.synth,routed->channel),score.synth,[&](music::MidiMessage message){
                    if(sink_)sink_->send(message,outputOffset_);
                    if(performanceMidi_)performanceMidi_->message(source,stamp,message,false);
                });
            }
        }else if(e->midi?noteOff(*e->midi):!e->control&&!e->on){
            if(!e->midi){auto off=*e;off.silent=false;dispatch(score.synth,plan,off);}
            auto end=score.notes.begin()+score.noteCount;
            const auto found=std::find_if(score.notes.begin(),end,[&](const auto& note){return note.first==e->id;});
            if(found!=end){
                const auto note=found->second;
                *found=score.notes[--score.noteCount];
                const music::MidiMessage off{note.pchannel,0x80,note.pitch,e->midi?e->midi->data2:e->note.releaseVelocity};
                if(sink_&&!continuationHolds(off.channel,off.data1)&&!rootHolds(off.channel,off.data1))sink_->send(off,outputOffset_);
                if(performanceMidi_)performanceMidi_->message(source,stamp,off,false,e->id);
            }
        }
    }
    if(score.frame>=score.limit){
        if(score.noteCount){
            for(std::size_t i=0;i<score.noteCount;++i){
                const auto& note=score.notes[i].second;
                if(sink_&&!rootHolds(note.pchannel,note.pitch))sink_->send({note.pchannel,0x80,note.pitch,0},outputOffset_);
            }
            resetNestedMidi(score.midiLayer);score.noteCount=0;
        }
        for(auto& voice:score.synth.voices)if(voice.active)releaseVoice(voice);
    }else advancePlayback(plan,score.frame,score.clock,sharedTempo,score.limit);
}
void Renderer::continueWaves(const Publication& publication,const RenderPlan& plan,const detail::SynthState& state,const detail::PlaybackClock& clock,
        std::int64_t frame,const AudioPathPlan* path,std::uint64_t instance,bool loop,bool preserve) noexcept {
    if(!loop&&!preserve)for(auto i=continuedWaveCount_;i>0;--i)
        if(continuedWaves_[i-1].instance==instance&&!continuedWaves_[i-1].clip->noInvalidate)releaseContinuedWave(i-1,true);
    if(!preserve&&!plan.hasWaveChase)return;
    for(const auto& voice:state.voices){
        if(!voice.active||voice.wave==SIZE_MAX||voice.release)continue;
        const auto& clip=plan.waves[voice.wave];
        if(!(preserve||clip.noInvalidate||(loop&&clip.ignoreSegmentLoops))||
            clip.endFrame<=(clip.clockTime?clock.wallFrame:frame)||wavePhase(clip,voice.phase)>=clip.frames())continue;
        if(continuedWaveCount_==continuedWaves_.size())releaseContinuedWave(0);
        const auto& channel=state.channels[voice.channel];
        publication.continuations.fetch_add(1,std::memory_order_relaxed);
        continuedWaves_[continuedWaveCount_++]={&publication,&plan,&clip,instance,
            holdContinuedPath(publication,pathMixer(publication,path)),channelId(plan,state,voice.channel),clock,frame,voice.phase,voice.step,
            voice.gain*voice.envelope*channel.volume*channel.expression,channel.left,channel.right,voice.wavePage};
    }
}
void Renderer::continueChildWaves(const TriggerState& child,bool loop) noexcept {
    if(child.plan)continueWaves(*child.publication,*child.plan,child.synth,child.clock,child.frame,child.audioPath,child.scriptInstance,loop);
}
bool Renderer::waveContinues(const RenderPlan& plan,const WaveClip& clip,std::uint64_t instance) const noexcept {
    return std::any_of(continuedWaves_.begin(),continuedWaves_.begin()+continuedWaveCount_,[&](const auto& wave){
        return wave.instance==instance&&(wave.clip==&clip||
            (clip.placementKey&&wave.clip->placementKey==clip.placementKey&&!plan.sourceKey.empty()&&plan.sourceKey==wave.plan->sourceKey));
    });
}
bool Renderer::mixContinuedWaves(detail::Stereo& output,double sharedTempo,std::uint64_t& streamMisses,
                                 FileOutputBlock* capture,std::size_t outputFrame) noexcept {
    bool sounded=false;
    for(auto i=continuedWaveCount_;i>0;--i){
        auto& wave=continuedWaves_[i-1];
        const auto& clip=*wave.clip;
        const auto misses=streamMisses;
        const auto sample=waveSample(clip,wave.phase,wave.step,wave.gain,wave.left,wave.right,
                                     wave.page,offlineWaveReads_,streamMisses);
        if(sample){
            if(misses==streamMisses&&(!outputStatus_||!outputStatus_->blocked(wave.pchannel))){
                if(outputStatus_)outputStatus_->add(wave.pchannel,sample->left,sample->right);
                if(wave.path==SIZE_MAX){output+=*sample;sounded=true;}
                else sounded|=continuedPaths_[wave.path].mixer->add(wave.pchannel,*sample);
            }
            if(clip.clockTime)++wave.clock.wallFrame;
            else advancePlayback(*wave.plan,wave.frame,wave.clock,sharedTempo,clip.endFrame);
        }
        if(!sample||clip.endFrame<=(clip.clockTime?wave.clock.wallFrame:wave.frame)||
            (!clip.loopLength&&wave.phase>=clip.frames()))releaseContinuedWave(i-1);
    }
    for(std::size_t i=0;i<continuedPathCount_;++i){
        auto& path=continuedPaths_[i];
        if(!path.mixer)continue;
        if(path.publication!=current_&&path.mixer->active())output+=path.mixer->process(capture,outputFrame);
        if(!path.voices&&!path.mixer->active())releaseContinuedPath(i,false);
    }
    return sounded;
}
Renderer::Publication* Renderer::retainPublication(std::unique_ptr<Publication> next) {
    if(serial_==UINT32_MAX)throw std::runtime_error("Render plan generation capacity exhausted");
    collectRetired();
    preparePublication(*next);
    next->generation=++serial_;
    auto* address=next.get();
    owned_.push_back(std::move(next));
    return address;
}
void Renderer::publish(std::unique_ptr<Publication> next) {
    pending_.store(retainPublication(std::move(next)),std::memory_order_release);
}
std::shared_ptr<const std::atomic_bool> Renderer::publishPlan(RenderPlan plan,bool preserve,std::optional<RenderPlan> loopPlan) {
    if(plan.checkpoints.empty())throw std::runtime_error("RenderPlan must be prepared with compile()");
    if(loopPlan&&(loopPlan->checkpoints.empty()||loopPlan->sampleRate!=plan.sampleRate||
            loopPlan->length!=plan.length||loopPlan->loopStart!=plan.loopStart||loopPlan->loopEnd!=plan.loopEnd||
            loopPlan->settings.repeats!=plan.settings.repeats||loopPlan->audioPath!=plan.audioPath))
        throw std::runtime_error("Loop playback must share the primary clock, range, and AudioPath");
    auto next=std::make_unique<Publication>(std::move(plan),0,preserve);
    if(loopPlan)next->loopPlanUsed=std::make_shared<std::atomic_bool>(false);
    next->loopPlan=std::move(loopPlan);
    auto used=next->loopPlanUsed;
    publish(std::move(next));
    return used;
}
std::unique_ptr<Renderer::Publication> Renderer::prepareLaunch(RenderPlan plan,std::int64_t startFrame,
        LaunchBoundary boundary,std::uint64_t token,bool followPrimary,std::optional<RenderPlan> bridge,
        std::optional<LaunchAlignment> alignment,std::optional<LaunchInvalidation> invalidation,std::uint64_t earliestOutputFrame,
        bool transitionPickups,std::optional<ScriptLaunchPosition> scriptPosition,bool retainMarkerAfterSourceStop,
        bool preferSourceMarker){
    const bool preparedImmediate=boundary==LaunchBoundary::immediate&&earliestOutputFrame;
    if(plan.checkpoints.empty()||startFrame<0||startFrame>=plan.length||!token||token>(UINT64_MAX>>3)||boundary==LaunchBoundary::queue
        ||(alignment&&boundary!=LaunchBoundary::immediate)
        ||(scriptPosition&&(!followPrimary||boundary!=LaunchBoundary::immediate||alignment||earliestOutputFrame))
        ||(retainMarkerAfterSourceStop&&(followPrimary||bridge||boundary!=LaunchBoundary::playMarker))
        ||(preferSourceMarker&&(followPrimary||alignment||boundary==LaunchBoundary::playMarker))
        ||(earliestOutputFrame&&!followPrimary&&(alignment||(!rhythmic(boundary)&&!preparedImmediate)))
        ||(bridge&&(followPrimary||bridge->length<=0||bridge->checkpoints.empty()||bridge->sampleRate!=plan.sampleRate
                     ||bridge->settings.repeats||bridge->settings.countInBars)))
        throw std::runtime_error("Invalid queued Segment or transition");
    const bool usePickups=transitionPickups&&!followPrimary&&!bridge&&!alignment&&startFrame==0&&
        (rhythmic(boundary)||preparedImmediate);
    return std::make_unique<Publication>(std::move(plan),0,false,
        Launch{startFrame,boundary,token,followPrimary,alignment,invalidation,earliestOutputFrame,usePickups,scriptPosition,
            retainMarkerAfterSourceStop,preferSourceMarker},
        std::move(bridge));
}
void Renderer::queueLaunch(RenderPlan plan,std::int64_t startFrame,LaunchBoundary boundary,std::uint64_t token,
                           bool followPrimary,std::optional<RenderPlan> bridge,std::optional<LaunchAlignment> alignment,
                           std::optional<LaunchInvalidation> invalidation,std::uint64_t earliestOutputFrame,bool transitionPickups,
                           std::optional<ScriptLaunchPosition> scriptPosition,bool retainMarkerAfterSourceStop,bool preferSourceMarker){
    auto publication=prepareLaunch(std::move(plan),startFrame,boundary,token,followPrimary,std::move(bridge),alignment,invalidation,
        earliestOutputFrame,transitionPickups,scriptPosition,retainMarkerAfterSourceStop,preferSourceMarker);
    if(followPrimary)stopRequest_.store(0,std::memory_order_release);
    publish(std::move(publication));
}
void Renderer::queueControl(std::size_t index,RenderPlan plan,std::int64_t start,LaunchBoundary boundary,
        std::uint64_t token,std::optional<LaunchAlignment> alignment,LaunchInvalidation invalidation,
        std::uint64_t earliestOutputFrame){
    auto& slot=controls_.at(index);
    auto publication=prepareLaunch(std::move(plan),start,boundary,token,true,{},alignment,invalidation,earliestOutputFrame);
    publication->controlSlot=index;
    publication->continuations.store(1,std::memory_order_relaxed);
    const auto* next=retainPublication(std::move(publication));
    slot.stopRequest.store(0,std::memory_order_release);
    if(const auto* prior=slot.pending.exchange(next,std::memory_order_acq_rel))
        prior->continuations.fetch_sub(1,std::memory_order_release);
}
void Renderer::stopControl(std::size_t index,StopMode mode){
    controls_.at(index).stopRequest.store(static_cast<unsigned>(mode),std::memory_order_release);
}
SecondaryStatus Renderer::controlStatus(std::size_t index) const {
    const auto& slot=controls_.at(index);
    const auto launch=slot.launch.load(std::memory_order_acquire);
    const auto active=slot.active.load(std::memory_order_acquire);
    return {{launch>>3,static_cast<LaunchPhase>(launch&7)},active,slot.position.load(std::memory_order_relaxed),active,
        slot.countingIn.load(std::memory_order_relaxed)};
}
std::shared_ptr<const PrimaryQueueStatus> Renderer::queuePrimary(RenderPlan plan,std::int64_t startFrame,
        std::uint64_t token,std::optional<RenderPlan> bridge,std::optional<LaunchInvalidation> invalidation){
    const auto write=primaryQueueWrite_.load(std::memory_order_relaxed);
    if(write-primaryQueueRead_.load(std::memory_order_acquire)>=primaryQueueCapacity)
        throw std::runtime_error("The Primary Queue is full");
    auto publication=prepareLaunch(std::move(plan),startFrame,LaunchBoundary::end,token,false,std::move(bridge),{},invalidation);
    auto status=std::make_shared<PrimaryQueueStatus>(token);
    publication->primaryCue=status;
    publication->inPrimaryQueue.store(true,std::memory_order_relaxed);
    primaryQueue_[write%primaryQueueCapacity]=retainPublication(std::move(publication));
    primaryQueueWrite_.store(write+1,std::memory_order_release);
    return status;
}
void Renderer::acknowledge() noexcept {
    // Read both generations together so a launch cannot fall between reads
    // while moving from queued to current. Queue entries and the block trace
    // have their own pins.
    retained_.store((std::uint64_t(current_?current_->generation:0)<<32)|(queued_?queued_->generation:0),std::memory_order_release);
    receivedPublication_.store(seen_,std::memory_order_release);
}
void Renderer::launchResult(std::uint64_t token,LaunchPhase phase,std::optional<music::Tick> sourceTick) noexcept {
    const auto version=launchResultVersion_.load(std::memory_order_relaxed);
    launchResultVersion_.store(version+1);
    launchSourceTick_.store(sourceTick.value_or(-1));
    launchResult_.store((token<<3)|static_cast<unsigned>(phase));
    launchResultVersion_.store(version+2);
}
void Renderer::setLaunchPhase(const Publication& publication,LaunchPhase phase,std::optional<music::Tick> sourceTick) noexcept {
    if(publication.primaryCue)publication.primaryCue->phase_.store(phase,std::memory_order_release);
    else launchResult(publication.launch->token,phase,sourceTick);
}
LaunchStatus Renderer::launchStatus() const noexcept {
    for(;;){
        const auto version=launchResultVersion_.load();
        if(version&1u)continue;
        const auto value=launchResult_.load();
        const auto sourceTick=launchSourceTick_.load();
        if(launchResultVersion_.load()==version)
            return {value>>3,static_cast<LaunchPhase>(value&7),sourceTick<0?std::nullopt:std::optional(sourceTick)};
    }
}
const RenderPlan* Renderer::findPublishedRoot(std::uint64_t stamp) const {
    const auto generation=stamp>>32;
    const auto found=std::find_if(owned_.begin(),owned_.end(),[&](const auto& entry){return entry->generation==generation;});
    if(found==owned_.end())return nullptr;
    const auto& publication=**found;
    if((stamp&loopPlanBit)&&publication.loopPlan)return &*publication.loopPlan;
    return (stamp&bridgeBit)&&publication.bridge?&*publication.bridge:&publication.plan;
}
std::optional<LyricCue> Renderer::latestLyric() const {
    const auto stamp=publishedLyric_.load(std::memory_order_acquire);
    const auto id=stamp&playbackIndexMask;
    if(!id)return {};
    const auto* root=findPublishedRoot(stamp);
    if(!root)return {};
    if(id<=root->lyrics.size())return root->lyrics[id-1].cue;
    const auto after=std::lower_bound(root->referencePlans.begin(),root->referencePlans.end(),id,
        [](const auto& plan,auto cue){return plan->lyricOffset<cue;});
    if(after==root->referencePlans.begin())return {};
    const auto& plan=**std::prev(after);
    const auto local=id-plan.lyricOffset;
    return local<=plan.lyrics.size()?std::optional(plan.lyrics[local-1].cue):std::nullopt;
}
std::optional<LyricCue> Renderer::controlLyric(std::size_t index) const {
    const auto stamp=controls_.at(index).lyric.load(std::memory_order_acquire);
    const auto* root=stamp?findPublishedRoot(stamp):nullptr;
    const auto cue=static_cast<std::uint32_t>(stamp);
    return root&&cue&&cue<=root->lyrics.size()?std::optional(root->lyrics[cue-1].cue):std::nullopt;
}
std::optional<ReferencedPrimary> Renderer::referencedPrimary() const {
    const auto stamp=publishedPrimary_.load(std::memory_order_acquire);
    const auto index=stamp&playbackIndexMask;
    if(!index)return {};
    const auto* root=findPublishedRoot(stamp);
    if(!root||index>root->referencePlans.size())return {};
    const auto& plan=*root->referencePlans[index-1];
    return ReferencedPrimary{plan.sourceKey,plan.name,musicalPosition(),currentTempo()};
}
music::MusicalPosition Renderer::musicalPosition() const noexcept {
    const auto packed=publishedPosition_.load(std::memory_order_relaxed);
    return {static_cast<music::Tick>(packed>>20),static_cast<int>((packed>>12)&0xff),static_cast<music::Tick>(packed&0xfff)};
}
void Renderer::cancelLaunch() noexcept {
    clearTransitionPickup();
    if(bridgePlaying_){setLaunchPhase(*current_,LaunchPhase::cancelled);bridgePlaying_=false;}
    if(queued_){launchResult(queued_->launch->token,LaunchPhase::cancelled);queued_=nullptr;}
    acknowledge();
}
void Renderer::clearTransitionPickup() noexcept {
    if(transitionPickup_.event!=SIZE_MAX){
        if(sink_)for(std::size_t i=0;i<transitionPickup_.wireCount;++i){
            const auto id=queued_->activeWireNotes[i];
            const auto& note=queued_->wireNotes[id];
            if(!rootHolds(note.pchannel,note.pitch)&&!continuationHolds(note.pchannel,note.pitch))
                sink_->send({note.pchannel,0x80,note.pitch,0},outputOffset_);
        }
        resetNestedMidi(transitionPickup_.midiLayer);
        for(auto& path:queued_->audioPaths)if(path.active())path.reset();
    }
    transitionPickup_.source=nullptr;
    transitionPickup_.event=SIZE_MAX;
}
void Renderer::advanceTransitionPickup(const TriggerState* controller,double sharedTempo,std::uint64_t outputFrame) noexcept {
    const auto& launch=*queued_->launch;
    const auto& target=queued_->plan;
    if(target.sampleRate!=plan_->sampleRate){
        clearTransitionPickup();
        return;
    }
    auto& pickup=transitionPickup_;
    std::int64_t relative=0;
    if(launch.boundary==LaunchBoundary::immediate){
        // No pulse is required. Source loops, meter and tempo cannot move
        // a lead-in scheduled against the output clock.
        if(outputFrame>=queuedOutputDeadline_)return;
        const auto remaining=queuedOutputDeadline_-outputFrame;
        if(remaining>static_cast<std::uint64_t>(-target.pickupStart))return;
        relative=-static_cast<std::int64_t>(remaining);
    }else{
        // Source frame distances predict output time while the source owns
        // its tempo and meter. Re-evaluate after a loop or clock takeover.
        if(!running_||meterSource(controller).plan!=plan_||(sharedTempo>0&&!plan_->settings.fixedClock())){
            clearTransitionPickup();
            return;
        }
        if(pickup.source!=plan_||frame_<pickup.previous){
            clearTransitionPickup();
            pickup.source=plan_;
            const auto wait=queuedOutputDeadline_>outputFrame?queuedOutputDeadline_-outputFrame:0;
            const auto available=plan_->length-frame_;
            pickup.due=-1;
            if(available<0||wait>static_cast<std::uint64_t>(available))return;
            const auto searchFrom=frame_+static_cast<std::int64_t>(wait);
            const auto pulse=pulseFor(launch.boundary);
            const auto tick=plan_->meter.boundaryAtOrAfter(firstTickAtFrame(*plan_,searchFrom),pulse);
            pickup.due=tick<plan_->musicalLength?std::min(plan_->length,plan_->tempo.sample(tick,plan_->sampleRate)):plan_->length;
            if(loopEligible_&&loops_<plan_->settings.repeats&&pickup.due>=plan_->loopEnd)pickup.due=-1;
        }
        pickup.previous=frame_;
        if(pickup.due<=frame_)return;
        relative=frame_-pickup.due;
        if(relative<target.pickupStart)return;
    }
    if(pickup.event==SIZE_MAX){
        // The capture layer becomes the new primary layer at the boundary.
        // A continued score can still own a layer used by an earlier pickup.
        pickup.midiLayer=UINT_MAX;
        while(pickup.midiLayer==rootMidiLayer_||std::any_of(continuedScores_.begin(),continuedScores_.end(),[&](const auto& score){
            return score.plan&&score.midiLayer==pickup.midiLayer;
        }))--pickup.midiLayer;
        pickup.synth={};
        pickup.wireCount=0;
        const auto& events=target.pickupEvents;
        const auto start=firstPlaybackRecord(events,relative);
        // The compiler places initial Band events before the first pickup.
        for(std::size_t i=0;i<start&&(events[i].midi||events[i].transpose);++i){
            dispatchTransitionPickup(events[i]);
        }
        pickup.event=start;
    }
    while(pickup.event<target.pickupEvents.size()&&target.pickupEvents[pickup.event].frame<=relative){
        dispatchTransitionPickup(target.pickupEvents[pickup.event++]);
    }
}
void Renderer::dispatchTransitionPickup(const Event& event) noexcept {
    auto& pickup=transitionPickup_;
    const auto& target=queued_->plan;
    const auto sampled=dispatch(pickup.synth,target,event,0,{&target,0});
    captureNestedEvent(pickup.midiLayer,event,target,pickup.synth,sampled);
    if(!sink_||event.silent||event.transpose||(!event.midi&&event.id>=queued_->wireNotes.size()))return;
    eventMidi(event,target,channelId(target,pickup.synth,event.channel),pickup.synth,[&](music::MidiMessage message){
        if(event.midi){
            if(!rootHolds(message.channel)&&!continuationHolds(message.channel))sink_->send(message,outputOffset_);
            return;
        }
        auto& held=queued_->wireNotes[event.id];
        auto& notes=queued_->activeWireNotes;
        if(event.on){
            if(!permitOutputNote(message)||rootHolds(message.channel,message.data1)||
                continuationHolds(message.channel,message.data1))return;
            held.slot=pickup.wireCount;
            held.pchannel=message.channel;held.pitch=message.data1;
            notes[pickup.wireCount++]=event.id;
        }else{
            if(held.slot>=pickup.wireCount||notes[held.slot]!=event.id)return;
            const auto last=notes[--pickup.wireCount];
            notes[held.slot]=last;
            queued_->wireNotes[last].slot=held.slot;
            if(rootHolds(message.channel,message.data1)||continuationHolds(message.channel,message.data1))return;
        }
        sink_->send(message,outputOffset_);
    });
}
void Renderer::beginLaunch(bool fromQueue,std::optional<std::int64_t> alignedStart) noexcept {
    const auto* next=fromQueue?queued_:current_;
    activateLaunch(*next,fromQueue,alignedStart);
    if(fromQueue){queued_=nullptr;acknowledge();}
}
const Renderer::Publication* Renderer::nextPrimaryCue() const noexcept {
    const auto read=primaryQueueRead_.load(std::memory_order_relaxed);
    return read==primaryQueueVisible_?nullptr:primaryQueue_[read%primaryQueueCapacity];
}
void Renderer::consumePrimaryCue() noexcept {
    const auto read=primaryQueueRead_.load(std::memory_order_relaxed);
    const auto* next=primaryQueue_[read%primaryQueueCapacity];
    activateLaunch(*next,true,{});
    next->inPrimaryQueue.store(false,std::memory_order_release);
    primaryQueueRead_.store(read+1,std::memory_order_release);
}
void Renderer::discardPrimaryQueue(std::uint64_t beforeGeneration) noexcept {
    const auto first=primaryQueueRead_.load(std::memory_order_relaxed);
    auto read=first;
    while(read!=primaryQueueVisible_){
        const auto* entry=primaryQueue_[read%primaryQueueCapacity];
        if(entry->generation>=beforeGeneration)break;
        setLaunchPhase(*entry,LaunchPhase::cancelled);
        entry->inPrimaryQueue.store(false,std::memory_order_release);
        ++read;
    }
    if(read!=first)primaryQueueRead_.store(read,std::memory_order_release);
}
void Renderer::activateLaunch(const Publication& next,bool fresh,std::optional<std::int64_t> alignedStart) noexcept {
    const auto& launch=*next.launch;
    const bool continueTransport=running_;
    const bool preserve=launch.invalidation==LaunchInvalidation::preserve;
    const bool inheritControls=fresh&&continueTransport&&!countIn_&&!next.bridge&&next.plan.settings.inheritBendAndExpression;
    using BendAndExpression=std::pair<double,float>;
    std::array<BendAndExpression,128> inheritedControls;
    const bool transferPickup=fresh&&queued_==&next&&transitionPickup_.event!=SIZE_MAX&&
        (launch.boundary==LaunchBoundary::immediate||(transitionPickup_.source==plan_&&transitionPickup_.due==frame_));
    if(transferPickup){
        auto& pickup=transitionPickup_;
        while(pickup.event<next.plan.pickupEvents.size())dispatchTransitionPickup(next.plan.pickupEvents[pickup.event++]);
    }else clearTransitionPickup();
    bool keepChildren=false;
    if(launch.invalidation==LaunchInvalidation::cutAll){
        invalidateContinuations();
        invalidateSecondaries_|=running_&&!launch.followPrimary;
    }
    if(fresh&&bridgePlaying_)setLaunchPhase(*current_,LaunchPhase::cancelled);
    std::optional<music::Tick> sourceTick;
    if(!launch.followPrimary&&!next.primaryCue){
        if(fresh&&running_&&plan_)
            sourceTick=std::clamp(plan_->tempo.ticks(frame_/plan_->sampleRate),music::Tick(0),plan_->musicalLength);
        else if(!fresh&&(launchResult_.load(std::memory_order_relaxed)>>3)==launch.token){
            const auto tick=launchSourceTick_.load(std::memory_order_relaxed);
            if(tick>=0)sourceTick=tick;
        }
    }
    if(plan_){
        const bool sameRate=plan_->sampleRate==next.plan.sampleRate;
        keepChildren=sameRate&&!countIn_&&!launch.followPrimary&&launch.invalidation.has_value();
        if(!sameRate)stopContinuations();
        else if(!countIn_){
            continueWaves(*current_,*plan_,state_,clock_,frame_,audioPathOwner_->audioPath.get(),scriptInstance_,false,preserve);
            if(keepChildren){
                if(launch.invalidation==LaunchInvalidation::cutAll)invalidateFollowerScores();
                retainChildren();
            }else{
                for(std::size_t i=0;i<childCount_;++i)continueChildWaves(children_[childOrder_[i]],false);
            }
            if(preserve)retainPrimaryStyles();
        }
        const bool keepMidi=preserve&&sameRate&&continueScore();
        if(!preserve&&launch.invalidation&&running_&&!countIn_)resetCurves(*plan_,state_,frame_,curveCutBefore_);
        if(inheritControls){
            std::fill_n(inheritedControls.begin(),next.plan.channels.size(),BendAndExpression{1,1});
            for(std::size_t i=0;i<plan_->channels.size()+state_.additionalCount;++i){
                const auto pchannel=channelId(*plan_,state_,i);
                const auto found=std::ranges::find(next.plan.channels,pchannel);
                if(found!=next.plan.channels.end()){
                    const auto& channel=state_.channels[i];
                    inheritedControls[found-next.plan.channels.begin()]={channel.bend,channel.expression};
                }
            }
        }
        allOff(true,keepChildren,keepMidi);
        if(keepChildren){
            clearPrimaryReferences();
            resetAudioPaths();
        }
    }
    clearLive();
    current_=&next;
    if(fresh)launchStart_=alignedStart.value_or(launch.start);
    bridgePlaying_=fresh&&next.bridge.has_value();
    fromBridge_=bridgePlaying_;
    fromLoopPlan_=false;
    plan_=bridgePlaying_?&*next.bridge:&next.plan;
    if(continueTransport)transportRate(plan_->sampleRate);
    else beginTransport();
    audioPathOwner_=plan_;
    seek(bridgePlaying_?0:launchStart_,keepChildren,nullptr,transferPickup);
    if(inheritControls&&launchStart_==0&&!transferPickup){
        for(std::size_t i=0;i<plan_->channels.size();++i){
            state_.channels[i].bend=inheritedControls[i].first;
            state_.channels[i].expression=inheritedControls[i].second;
        }
    }
    if(keepChildren&&frame_<plan_->length)restoreTriggers(*plan_,0,frame_,SIZE_MAX);
    running_=true;chaseNeeded_=true;loops_=0;scriptInstance_=++scriptSerial_;
    if(transferPickup){
        state_=transitionPickup_.synth;
        rootMidiLayer_=transitionPickup_.midiLayer;
        transitionPickup_.event=SIZE_MAX;
        transitionPickup_.source=nullptr;
        pickupEvent_=plan_->pickupEvents.size();
        chaseWire(false);
    }
    if(!continueTransport&&!bridgePlaying_)startCountIn();
    loopEligible_=frame_<plan_->loopEnd;
    publishedRate_.store(plan_->sampleRate,std::memory_order_relaxed);
    acknowledge();adopted_.store(next.generation,std::memory_order_release);
    setLaunchPhase(next,bridgePlaying_?LaunchPhase::bridge:LaunchPhase::started,sourceTick);
}
std::optional<std::int64_t> Renderer::resolveAlignedLaunch(const Publication& publication,
        std::optional<AlignedLaunch>& aligned,TransportClock clock) noexcept {
    if(!clock.plan)return {};
    const auto& launch=*publication.launch;
    const bool changedInstance=aligned&&aligned->instance!=clock.instance;
    if(!aligned||changedInstance||aligned->generation!=clock.generation||aligned->previous>clock.frame||
        aligned->meterEpoch!=clock.meterEpoch||aligned->meterFrame>clock.meterFrame){
        const auto& target=publication.plan;
        const auto start=firstTickAtFrame(target,launch.start);
        const auto position=alignedPosition(*clock.plan,firstTickAtFrame(*clock.plan,clock.frame),target,start,*launch.alignment,1,
            clock.meterPlan?&clock.meterPlan->meter:nullptr,clock.meterPlan?firstTickAtFrame(*clock.meterPlan,clock.meterFrame):0);
        const auto frame=position?(position->start==start?launch.start:target.tempo.sample(position->start,target.sampleRate)):target.length;
        // A loop, meter change or successor Primary can provide an entry even
        // when there is none left in the current source.
        const auto due=position&&frame<target.length?clock.plan->tempo.sample(position->due,clock.plan->sampleRate):INT64_MAX;
        aligned=AlignedLaunch{clock.instance,clock.meterEpoch,clock.generation,clock.frame,clock.meterFrame,due,frame};
    }
    aligned->previous=clock.frame;
    aligned->meterFrame=clock.meterFrame;
    return clock.frame>=aligned->due?std::optional(aligned->start):std::nullopt;
}
bool Renderer::advanceAlignedLaunch(TransportClock clock) noexcept {
    if(!clock.plan)return false;
    const auto& launch=*queued_->launch;
    if(!launch.followPrimary&&alignedLaunch_&&alignedLaunch_->instance!=clock.instance){cancelLaunch();return false;}
    const auto start=resolveAlignedLaunch(*queued_,alignedLaunch_,clock);
    if(!launch.followPrimary&&alignedLaunch_->start>=queued_->plan.length){cancelLaunch();return false;}
    if(!start)return false;
    beginLaunch(true,*start);
    return true;
}
void Renderer::clearControl(std::size_t index) noexcept {
    auto& slot=controls_[index];
    if(const auto* queued=std::exchange(slot.queued,nullptr)){
        slot.launch.store((queued->launch->token<<3)|static_cast<unsigned>(LaunchPhase::cancelled),std::memory_order_release);
        queued->continuations.fetch_sub(1,std::memory_order_release);
    }
    auto& child=children_[authoredChildCapacity+index];
    if(child.plan){
        const auto tick=std::clamp(child.plan->tempo.ticks(child.frame/child.plan->sampleRate),music::Tick(0),child.plan->musicalLength);
        slot.position.store(tick,std::memory_order_relaxed);
        child.plan=nullptr;
        clearDescendants(authoredChildCapacity+index);
        const auto token=child.publication->launch->token;
        compactTriggers(true);
        stopContinuations(token);
    }
    slot.alignment.reset();slot.stopMode=StopMode::immediate;slot.previousFrame=-1;
    slot.click={};slot.countInEnd=0;slot.clickFrame=-1;
    controlMask_&=~(1u<<index);
}
void Renderer::adoptControls() noexcept {
    for(std::size_t i=0;i<controls_.size();++i){
        auto& slot=controls_[i];
        if(const auto* publication=slot.pending.exchange(nullptr,std::memory_order_acq_rel)){
            clearControl(i);
            slot.queued=publication;
            slot.position.store(firstTickAtFrame(publication->plan,publication->launch->start),std::memory_order_relaxed);
            slot.launch.store((publication->launch->token<<3)|static_cast<unsigned>(LaunchPhase::waiting),std::memory_order_release);
            controlMask_|=1u<<i;
        }
        if(const auto request=slot.stopRequest.exchange(0,std::memory_order_acq_rel)){
            const auto& child=children_[authoredChildCapacity+i];
            auto mode=static_cast<StopMode>(request);
            if(child.plan&&mode==StopMode::configured)mode=child.plan->settings.boundaryStop;
            if(!child.plan||mode==StopMode::immediate||mode==StopMode::panic)
                clearControl(i);
            else {
                slot.stopMode=mode;
                slot.previousFrame=child.frame-1;
            }
        }
    }
}
bool Renderer::updateControls(std::uint64_t outputFrame,TransportEdges edges,TransportClock clock) noexcept {
    bool changed=false;
    for(std::size_t i=0;i<controls_.size();++i){
        if(!(controlMask_&(1u<<i)))continue;
        auto& slot=controls_[i];
        if(auto& child=children_[authoredChildCapacity+i];child.plan&&slot.stopMode!=StopMode::immediate){
            const auto mode=slot.stopMode;
            const auto& plan=*child.plan;
            const auto boundary=mode==StopMode::grid?LaunchBoundary::grid:mode==StopMode::beat?LaunchBoundary::beat:
                mode==StopMode::measure?LaunchBoundary::measure:LaunchBoundary::end;
            bool stop=mode==StopMode::end?edges.end:mode==StopMode::grid?edges.grid:mode==StopMode::beat?edges.beat:edges.measure;
            if(!edges.clock&&mode!=StopMode::end){
                const auto at=slot.previousFrame<child.frame?slot.previousFrame+1:child.frame;
                const auto tick=plan.meter.boundaryAtOrAfter(firstTickAtFrame(plan,std::max<std::int64_t>(0,at)),pulseFor(boundary));
                stop=plan.tempo.sample(tick,plan.sampleRate)<=child.frame;
            }
            slot.previousFrame=child.frame;
            if(stop){clearControl(i);changed=true;}
        }
        const auto* publication=slot.queued;
        if(!publication)continue;
        const auto& launch=*publication->launch;
        const auto boundary=launch.boundary;
        const bool ready=outputFrame>=launch.earliestOutputFrame;
        std::optional<std::int64_t> start;
        if(launch.alignment){
            if(ready)start=resolveAlignedLaunch(*publication,slot.alignment,clock);
        }else if(ready){
            const bool due=boundary==LaunchBoundary::immediate||
                (boundary==LaunchBoundary::grid&&edges.grid)||(boundary==LaunchBoundary::beat&&edges.beat)||
                (boundary==LaunchBoundary::measure&&edges.measure)||(boundary==LaunchBoundary::playMarker&&edges.marker)||
                (boundary==LaunchBoundary::end&&edges.end)||(rhythmic(boundary)&&edges.end&&!edges.clock);
            if(due)start=launch.start;
        }
        if(start){
            const auto& plan=publication->plan;
            const auto tick=firstTickAtFrame(plan,*start);
            if(!edges.clock&&!slot.countInEnd&&plan.settings.countInBars){
                const auto& meter=plan.meter.at(tick);
                slot.countInBeats=meter.beats;
                slot.countInBeat=std::max<std::int64_t>(1,std::llround(plan.sampleRate*60/plan.tempo.bpmAt(tick)*4/meter.denominator));
                slot.countInStart=outputFrame;
                slot.countInEnd=outputFrame+slot.countInBeat*slot.countInBeats*plan.settings.countInBars;
                slot.position.store(tick,std::memory_order_relaxed);
            }
            if(slot.countInEnd>outputFrame){
                const auto elapsed=outputFrame-slot.countInStart;
                if(elapsed%slot.countInBeat==0)startClick(slot.click,plan,(elapsed/slot.countInBeat)%slot.countInBeats==0,true);
                continue;
            }
            const detail::Trigger trigger{0,*start,{},TriggerRole::control,0,tick,LaunchBoundary::immediate,1,true,true,launch.invalidation};
            startTrigger(trigger,0,SIZE_MAX,{},publication);
            slot.launch.store((launch.token<<3)|static_cast<unsigned>(LaunchPhase::started),std::memory_order_release);
            slot.queued=nullptr;
            slot.countInEnd=0;
            publication->continuations.fetch_sub(1,std::memory_order_release);
            changed=true;
        }else if(!edges.clock&&(launch.alignment||boundary!=LaunchBoundary::immediate))clearControl(i);
    }
    return changed;
}
void Renderer::publishControls() noexcept {
    for(std::size_t i=0;i<controls_.size();++i){
        auto& slot=controls_[i];
        const auto& child=children_[authoredChildCapacity+i];
        if(child.plan){
            const auto tick=std::clamp(child.plan->tempo.ticks(child.frame/child.plan->sampleRate),music::Tick(0),child.plan->musicalLength);
            slot.position.store(tick,std::memory_order_relaxed);
            slot.lyric.store((std::uint64_t(child.publication->generation)<<32)|child.lyric,std::memory_order_release);
        }else{
            slot.lyric.store(0,std::memory_order_release);
            if(!slot.queued)controlMask_&=~(1u<<i);
        }
        const bool counting=slot.countInEnd!=0;
        slot.countingIn.store(counting,std::memory_order_relaxed);
        slot.active.store(child.plan||counting,std::memory_order_release);
    }
}
void Renderer::replacePrimary(const detail::Trigger& trigger) noexcept {
    if(!plan_->referenceIndex){
        originFrame_=frame_;
        const auto seconds=static_cast<double>(frame_)/plan_->sampleRate;
        replacedPrimaryPosition_={std::clamp(plan_->tempo.ticks(seconds),music::Tick(0),plan_->musicalLength),
            elapsedBase_+static_cast<double>(elapsedFrames_)/elapsedRate_,seconds*plan_->clockSpeed};
    }
    if(bridgePlaying_){setLaunchPhase(*current_,LaunchPhase::cancelled);bridgePlaying_=false;}
    if(trigger.boundary!=LaunchBoundary::queue)clearPrimaryReferences();
    const auto stopMode=boundaryMode_;
    const bool stopFollowers=stopFollowers_;
    continueWaves(*current_,*plan_,state_,clock_,frame_,audioPathOwner_->audioPath.get(),scriptInstance_,false,
        trigger.invalidation==LaunchInvalidation::preserve);
    if(trigger.invalidation==LaunchInvalidation::preserve)retainPrimaryStyles();
    if(trigger.invalidation==LaunchInvalidation::cutAll){
        invalidateSecondaries_=true;
        invalidateContinuations();
        invalidateFollowerScores();
    }
    const bool keepMidi=trigger.invalidation==LaunchInvalidation::preserve&&continueScore();
    if(trigger.invalidation&&trigger.invalidation!=LaunchInvalidation::preserve)
        resetCurves(*plan_,state_,frame_,curveCutBefore_);
    allOff(true,true,keepMidi);
    for(std::size_t i=0;i<childCount_;++i)children_[childOrder_[i]].previousPrimary=true;
    plan_=trigger.target.get();
    transportRate(plan_->sampleRate);
    if(trigger.useAudioPath&&plan_->audioPath)audioPathOwner_=plan_;
    seek(trigger.start,true);
    running_=true;chaseNeeded_=true;loops_=0;loopEligible_=frame_<plan_->loopEnd;scriptInstance_=++scriptSerial_;
    if(stopMode!=StopMode::immediate){stopFollowers_=stopFollowers;scheduleBoundary(stopMode);}
}
void Renderer::invalidateFollowerScores() noexcept {
    for(std::size_t i=0;i<childCount_;++i){
        const auto slot=childOrder_[i];
        auto& child=children_[slot];
        resetNestedMidi(childMidiLayer(slot));
        for(std::size_t i=0;i<styles_.size();++i){
            auto& style=styles_[i];
            if(!style.phrase||style.owner!=slot)continue;
            const auto at=styleLocalFrame(*child.plan,*style.phrase,style.phraseOrigin,child.frame);
            resetNestedMidi(styleMidiLayer(i));
            style.midiEnd=-1;
            resetCurves(*style.phrase,style.synth,at,style.curveCutBefore,styleMidiLayer(i));
            style.curveCutBefore=at;
            for(auto& voice:style.synth.voices)
                if(voice.wave==SIZE_MAX||!style.phrase->waves[voice.wave].noInvalidate)voice.active=false;
        }
        resetCurves(*child.plan,child.synth,child.frame,child.curveCutBefore,childMidiLayer(slot));
        child.curveCutBefore=child.frame;
        for(auto& voice:child.synth.voices)
            if(voice.wave==SIZE_MAX||!child.plan->waves[voice.wave].noInvalidate)voice.active=false;
        child.midiChase=true;
    }
}
void Renderer::invalidateScore() noexcept {
    resetMidi();++wirePass_;chaseNeeded_=true;
    clearStyles(SIZE_MAX);
    resetCurves(*plan_,state_,frame_,curveCutBefore_);
    curveCutBefore_=frame_;
    for(auto& voice:state_.voices)
        if(voice.wave==SIZE_MAX||!plan_->waves[voice.wave].noInvalidate)voice.active=false;
}
void Renderer::resetCurves(const RenderPlan& plan,detail::SynthState& state,std::int64_t frame,
        std::int64_t previousCut,std::optional<unsigned> midiLayer) noexcept {
    for(const auto& reset:plan.curveResets){
        const auto& event=reset.event;
        if(event.control->curveBegin<previousCut||event.control->curveBegin>=frame||reset.due<frame)continue;
        auto at=event;at.frame=frame;
        if(const auto routed=routeEvent(at,plan,state,{},frame)){
            dispatch(state,plan,*routed);
            if(midiLayer)captureNestedEvent(*midiLayer,*routed,plan,state);
            else wire(*routed);
        }
    }
}
void Renderer::start(std::int64_t frame,bool withPickup) noexcept {
    frame=std::max<std::int64_t>(0,frame);
    if(!offlineWaveReads_){
        const auto owner=std::find_if(owned_.rbegin(),owned_.rend(),[](const auto& entry){return entry->controlSlot==SIZE_MAX;});
        if(owner!=owned_.rend())primeWaveStart((*owner)->plan,frame);
    }
    discardScriptCalls();
    stopRequest_.store(0,std::memory_order_release);
    requestedStart_.store(withPickup&&frame==0?preparedStart:frame,std::memory_order_release);
}
void Renderer::setWaveAuditionVisibility(std::uint32_t mask) {
    if(!running_||!plan_->settings.repeats)return;
    auto& changes=waveAuditionChanges_;
    if(waveAuditionInstance_!=scriptInstance_){
        changes.clear();
        waveAuditionInstance_=scriptInstance_;
    }
    if(mask==(changes.empty()?UINT32_MAX:changes.back().mask))return;
    const auto elapsed=elapsedBase_+static_cast<double>(elapsedFrames_)/elapsedRate_;
    if(!changes.empty()&&changes.back().elapsed==elapsed)changes.back().mask=mask;
    else changes.push_back({elapsed,mask});
}
void Renderer::stop(bool panic) noexcept {stopAt(panic?StopMode::panic:StopMode::immediate);}
void Renderer::stopAt(StopMode mode,bool stopFollowers) noexcept {
    if(mode==StopMode::immediate||mode==StopMode::panic)discardScriptCalls();
    requestedStart_.store(noStart,std::memory_order_release);
    stopRequest_.store(static_cast<unsigned>(mode)|(stopFollowers?stopFollowersFlag:0),std::memory_order_release);
}
void Renderer::stopLaunch(std::uint64_t token) noexcept {
    if(!token)return;
    for(auto& request:stopLaunchRequests_){
        std::uint64_t expected=0;
        if(request.compare_exchange_strong(expected,token,std::memory_order_release,std::memory_order_relaxed)||
            expected==token)return;
    }
}
void Renderer::allOff(bool panic,bool keepTriggers,bool keepMidi,bool drainAudioPaths) noexcept {
    if(sink_&&running_)sink_->boundary(MidiBoundary::stop,std::clamp(plan_->tempo.ticks(frame_/plan_->sampleRate),music::Tick(0),plan_->musicalLength),0,loops_,outputOffset_);
    if(!keepMidi)resetMidi();
    activeWireCount_=0;chaseNeeded_=false;++wirePass_;
    const bool stopPath=!keepTriggers&&bool(audioPathOwner_->audioPath);
    if(!keepTriggers&&!drainAudioPaths)resetAudioPaths();
    if(panic||stopPath)clearLive();else for(auto& v:live_.voices)releaseVoice(v);
    // Cancel the lead-in without leaking chased voices or pickup tails.
    if(countIn_>0||pickupEvent_!=SIZE_MAX)panic=true;
    pickupFrame_=0;pickupEvent_=SIZE_MAX;
    clearStyles(SIZE_MAX);
    clearReferences(SIZE_MAX);
    if(!keepTriggers)clearTriggers(true);
    running_=false;countIn_=0;boundary_=INT64_MAX;boundaryMode_=StopMode::immediate;stopFollowers_=false;click_.remaining=0;
    for(auto& v:state_.voices){if(panic||stopPath)v.active=false;else releaseVoice(v);}
}
void Renderer::seek(std::int64_t frame,bool keepTriggers,const RenderPlan* loopSource,bool keepPaths,
        std::optional<std::int64_t> physicalFrame,std::uint64_t patternLoop) noexcept {
    const bool loop=loopSource!=nullptr;
    clearStyles(SIZE_MAX,loop);
    activeWireCount_=0;++wirePass_;
    frame_=std::clamp(frame,std::int64_t(0),plan_->length);
    pickupFrame_=0;pickupEvent_=SIZE_MAX;
    curveCutBefore_=0;
    chasePlayback(*plan_,frame_,state_,event_,clock_,physicalFrame,loopSource,patternLoop);
    clock_.loopChase=loop;
    nextTrigger_=triggerAt(*plan_,frame_);
    scriptCursor_=scriptAt(*plan_,frame_);
    if(!keepTriggers){
        if(!keepPaths)resetAudioPaths();
        clearTriggers(true);
        if(frame_<plan_->length)restoreTriggers(*plan_,0,frame_,SIZE_MAX,!physicalFrame);
    }else clearReferences(SIZE_MAX,loop);
    pulse_={};
    marker_=static_cast<std::size_t>(std::lower_bound(plan_->playMarkers.begin(),plan_->playMarkers.end(),frame_)-plan_->playMarkers.begin());
    lyric_=static_cast<std::size_t>(std::lower_bound(plan_->lyrics.begin(),plan_->lyrics.end(),frame_,
        [](const auto& cue,auto f){return cue.frame<f;})-plan_->lyrics.begin());
    activeLyric_=0;
    chaseMonitor(frame_,patternLoop);
}
void Renderer::clearTriggers(bool keepControls) noexcept {
    for(std::size_t i=0;i<childCount_;++i){
        const auto slot=childOrder_[i];
        if(!keepControls||children_[slot].publication->controlSlot==SIZE_MAX)children_[slot].plan=nullptr;
    }
    compactTriggers(true);
    if(current_)current_->pendingReferenceCount=0;
    clearPrimaryReferences();
}
void Renderer::clearDescendants(std::size_t parent) noexcept {
    // Parents precede descendants in launch order. Mark the subtree before reuse.
    for(std::size_t i=0;i<childCount_;++i){
        const auto slot=childOrder_[i];
        auto& child=children_[slot];
        if(child.plan&&child.parent!=SIZE_MAX&&(child.parent==parent||!children_[child.parent].plan)){
            continueChildWaves(child,false);
            child.plan=nullptr;
        }
    }
}
void Renderer::compactTriggers(bool stop) noexcept {
    std::size_t kept=0;
    for(std::size_t i=0;i<childCount_;++i){
        const auto slot=childOrder_[i];
        if(children_[slot].plan)childOrder_[kept++]=slot;
        else {
            resetNestedMidi(childMidiLayer(slot));
            clearStyles(slot);clearReferences(slot);
            auto& child=children_[slot];
            dropContinuedPathVoice(child.retainedPath,stop);
            child.publication->continuations.fetch_sub(1,std::memory_order_release);
            child.publication=nullptr;child.retainedPath=SIZE_MAX;
        }
    }
    childCount_=kept;
}
void Renderer::retainChildren() noexcept {
    for(std::size_t i=0;i<childCount_;++i){
        auto& child=children_[childOrder_[i]];
        child.previousPrimary=true;
        if(child.retainedPath==SIZE_MAX)
            child.retainedPath=holdContinuedPath(*child.publication,pathMixer(*child.publication,child.audioPath));
    }
}
void Renderer::tracePublication(const Publication& publication) noexcept {
    if(publication.inBlockTrace.load(std::memory_order_relaxed))return;
    publication.inBlockTrace.store(true,std::memory_order_release);
    blockTrace_[blockTraceCount_++]=&publication;
}
void Renderer::restoreTriggers(const RenderPlan& plan,std::int64_t begin,std::int64_t frame,std::size_t parent,bool includeClock) noexcept {
    const auto first=static_cast<std::size_t>(std::lower_bound(plan.triggers.begin(),plan.triggers.end(),begin,
        [](const auto& event,auto at){return event.frame<at;})-plan.triggers.begin());
    for(auto i=first;i<plan.triggers.size()&&plan.triggers[i].frame<frame;++i){
        const auto& trigger=plan.triggers[i];
        if(trigger.clockTime&&!includeClock)continue;
        if(trigger.alignment){
            const auto request=plan.tempo.ticks(trigger.frame/plan.sampleRate);
            const auto position=alignedPosition(plan,request,*trigger.target,trigger.startTick,*trigger.alignment,trigger.groups);
            if(!position)continue;
            const auto due=plan.tempo.sample(position->due,plan.sampleRate);
            if(due>=frame){queueReference(trigger,parent,request);continue;}
            if((trigger.role==TriggerRole::control||trigger.followsTempo)&&!trigger.target->settings.fixedClock())
                startTrigger(trigger,0,parent,std::max<music::Tick>(0,plan.tempo.ticks(frame/plan.sampleRate)-position->due),nullptr,position->start);
            else startTrigger(trigger,frame-due,parent,{},nullptr,position->start);
            continue;
        }
        if(trigger.boundary==LaunchBoundary::end){queueReference(trigger,parent);continue;}
        if(trigger.boundary==LaunchBoundary::queue){
            if(parent==SIZE_MAX||children_[parent].publication==current_)queuePrimaryReference(trigger);
            continue;
        }
        auto launchFrame=trigger.frame;
        auto launchTick=trigger.clockTime?plan.tempo.ticks(trigger.frame/plan.sampleRate):trigger.time;
        if(trigger.boundary!=LaunchBoundary::immediate){
            const auto* map=groupedMeter(&plan,frame,trigger.groups,true);
            launchTick=(map?*map:defaultMeter).boundaryAtOrAfter(launchTick,pulseFor(trigger.boundary));
            if(launchTick>=plan.musicalLength)continue;
            launchFrame=plan.tempo.sample(launchTick,plan.sampleRate);
            if(launchFrame>=frame){queueReference(trigger,parent);continue;}
        }
        if((trigger.role==TriggerRole::control||trigger.followsTempo)&&!trigger.target->settings.fixedClock()){
            const auto time=plan.tempo.ticks(frame/plan.sampleRate);
            startTrigger(trigger,0,parent,std::max<music::Tick>(0,time-launchTick));
        }else if(trigger.role!=TriggerRole::primary)startTrigger(trigger,frame-launchFrame,parent);
    }
}
void Renderer::startTrigger(const detail::Trigger& trigger,std::int64_t elapsed,std::size_t parent,
        std::optional<music::Tick> scoreElapsed,const Publication* control,std::optional<music::Tick> entry) noexcept {
    const auto& plan=control?control->plan:*trigger.target;
    const auto startFrame=entry?plan.tempo.sample(*entry,plan.sampleRate):trigger.start;
    auto begin=scoreElapsed?entry.value_or(trigger.startTick):startFrame;
    auto delta=scoreElapsed.value_or(elapsed);
    const auto length=scoreElapsed?plan.musicalLength:plan.length;
    const auto loopStart=scoreElapsed?plan.loopStartTick:plan.loopStart;
    const auto loopEnd=scoreElapsed?plan.loopEndTick:plan.loopEnd;
    const auto loops=producer_playback_fold_loop({loopStart,loopEnd,plan.settings.repeats},&begin,&delta);
    if(delta>=length-begin)return;
    std::size_t slot=authoredChildCapacity;
    if(control)slot+=control->controlSlot;
    else{
        const auto free=std::find_if(children_.begin(),children_.begin()+authoredChildCapacity,
            [](const auto& child){return !child.publication;});
        if(free==children_.begin()+authoredChildCapacity){triggerDrops_.fetch_add(1,std::memory_order_relaxed);return;}
        slot=static_cast<std::size_t>(free-children_.begin());
    }
    if(running_&&!elapsed&&!scoreElapsed&&trigger.role==TriggerRole::control&&plan.controlParameters&&
        trigger.invalidation&&trigger.invalidation!=LaunchInvalidation::preserve){
        if(trigger.invalidation==LaunchInvalidation::cutAll)invalidateContinuations();
        invalidateScore();
        if(trigger.invalidation==LaunchInvalidation::cutAll){invalidateSecondaries_=true;invalidateFollowerScores();}
    }
    auto& state=children_[slot];
    state.plan=&plan;state.parent=parent;state.frame=scoreElapsed?plan.tempo.sample(begin+delta,plan.sampleRate):begin+delta;state.loops=loops;
    state.publication=control?control:parent==SIZE_MAX?current_:children_[parent].publication;
    state.publication->continuations.fetch_add(1,std::memory_order_relaxed);
    state.curveCutBefore=0;
    state.audioPath=trigger.useAudioPath&&plan.audioPath?plan.audioPath.get():
        control?nullptr:parent==SIZE_MAX?audioPathOwner_->audioPath.get():children_[parent].audioPath;
    state.retainedPath=state.publication!=current_?
        holdContinuedPath(*state.publication,pathMixer(*state.publication,state.audioPath)):SIZE_MAX;
    state.meterEpoch=++meterEpoch_;
    state.scriptInstance=++scriptSerial_;
    state.scriptCursor=scriptAt(plan,state.frame);
    state.previousPrimary=control||(parent!=SIZE_MAX&&children_[parent].previousPrimary);
    state.controls=trigger.role==TriggerRole::control&&plan.controlParameters;
    state.followsTempo=trigger.followsTempo;
    state.physicalOrigin=trigger.clockTime||(parent!=SIZE_MAX&&children_[parent].physicalOrigin);
    state.midiChase=true;
    state.loopEligible=plan.loopEnd>plan.loopStart&&startFrame<plan.loopEnd;
    chasePlayback(plan,state.frame,state.synth,state.event,state.clock);
    state.trigger=triggerAt(plan,state.frame);
    state.lyric=static_cast<std::size_t>(std::lower_bound(plan.lyrics.begin(),plan.lyrics.end(),state.frame,
        [](const auto& cue,auto frame){return cue.frame<frame;})-plan.lyrics.begin());
    childOrder_[childCount_++]=slot;
    restoreTriggers(plan,loops?0:startFrame,state.frame,slot);
}
void Renderer::dispatchTriggers(const RenderPlan& plan,std::int64_t frame,std::size_t& next,detail::PlaybackClock& clock,std::size_t parent,const detail::Trigger*& primary) noexcept {
    while(const auto* due=nextPlaybackTrigger(plan,frame,next,clock)){
        const auto& event=*due;
        if(parent!=SIZE_MAX&&children_[parent].publication!=current_&&
            (event.role==TriggerRole::primary||event.boundary==LaunchBoundary::end))continue;
        if(event.alignment)queueReference(event,parent);
        else if(event.boundary==LaunchBoundary::queue){
            if(running_||primary)queuePrimaryReference(event);
            else primary=&event;
        }else if(event.boundary!=LaunchBoundary::immediate&&(event.boundary!=LaunchBoundary::end||running_))queueReference(event,parent);
        else if(event.role==TriggerRole::primary){if(!primary)primary=&event;}
        else startTrigger(event,0,parent);
    }
}
void Renderer::queuePrimaryReference(const detail::Trigger& trigger) noexcept {
    if(boundaryMode_!=StopMode::immediate)return;
    auto& slots=current_->primaryReferenceSlots;
    const auto slot=std::lower_bound(slots.begin(),slots.end(),&trigger,
        [](const auto& entry,const auto* target){return std::less<>{}(entry.trigger,target);});
    if(slot==slots.end()||slot->trigger!=&trigger){triggerDrops_.fetch_add(1,std::memory_order_relaxed);return;}
    if(slot->epoch==primaryReferenceEpoch_)return;
    auto& queue=current_->primaryReferences;
    slot->epoch=primaryReferenceEpoch_;
    queue[(primaryReferenceHead_+primaryReferenceCount_++)%queue.size()]=&*slot;
}
const detail::Trigger* Renderer::takePrimaryReference() noexcept {
    if(!primaryReferenceCount_||boundaryMode_!=StopMode::immediate)return nullptr;
    const auto& queue=current_->primaryReferences;
    auto* next=queue[primaryReferenceHead_];
    next->epoch=0;
    primaryReferenceHead_=(primaryReferenceHead_+1)%queue.size();
    --primaryReferenceCount_;
    return next->trigger;
}
void Renderer::clearPrimaryReferences() noexcept {
    primaryReferenceHead_=primaryReferenceCount_=0;
    ++primaryReferenceEpoch_;
}
void Renderer::queueReference(const detail::Trigger& trigger,std::size_t parent,std::optional<music::Tick> request) noexcept {
    const auto& owner=parent==SIZE_MAX?*current_:*children_[parent].publication;
    auto& pending=owner.pendingReferences;
    auto& count=owner.pendingReferenceCount;
    if(trigger.boundary==LaunchBoundary::end){
        // End requests belong to the current Primary pass, even when a
        // Secondary that requested one ends or the Primary loops.
        if(&owner!=current_)return;
        parent=SIZE_MAX;
        for(std::size_t i=0;i<count;++i)if(pending[i].trigger==&trigger)return;
    }
    if(count==pending.size()){triggerDrops_.fetch_add(1,std::memory_order_relaxed);return;}
    auto& item=pending[count++];
    item={&trigger,parent};item.requestTick=request;
}
void Renderer::clearReferences(std::size_t owner,bool keepEnd) noexcept {
    const auto& publication=owner==SIZE_MAX?*current_:*children_[owner].publication;
    auto& count=publication.pendingReferenceCount;
    if(!count)return;
    auto& pending=publication.pendingReferences;
    const auto end=pending.begin()+count;
    count=static_cast<std::size_t>(std::remove_if(pending.begin(),end,[&](const auto& item){
        return item.parent==owner&&(!keepEnd||item.trigger->boundary!=LaunchBoundary::end);
    })-pending.begin());
}
const detail::Trigger* Renderer::dispatchEndReferences() noexcept {
    const detail::Trigger* primary=nullptr;
    auto& pending=current_->pendingReferences;
    std::size_t kept=0;
    auto& count=current_->pendingReferenceCount;
    for(std::size_t i=0;i<count;++i){
        const auto item=pending[i];
        const auto& trigger=*item.trigger;
        if(trigger.boundary!=LaunchBoundary::end){pending[kept++]=item;continue;}
        if(trigger.role==TriggerRole::primary){if(!primary)primary=&trigger;}
        else startTrigger(trigger,0,SIZE_MAX);
    }
    count=kept;
    return primary;
}
void Renderer::dispatchPendingReferences(const PerformanceParameters& parameters,const detail::Trigger*& primary,bool controlsOnly) noexcept {
    if(!controlsOnly)dispatchPendingReferences(*current_,parameters,primary);
    std::array<const Publication*,childCapacity> visited;
    std::size_t count=0;
    for(std::size_t i=0;i<childCount_;++i){
        const auto* owner=children_[childOrder_[i]].publication;
        if(owner==current_||(controlsOnly&&owner->controlSlot==SIZE_MAX)||!owner->pendingReferenceCount||
            std::find(visited.begin(),visited.begin()+count,owner)!=visited.begin()+count)continue;
        visited[count++]=owner;
        dispatchPendingReferences(*owner,parameters,primary);
    }
}
void Renderer::dispatchPendingReferences(const Publication& publication,const PerformanceParameters& parameters,
        const detail::Trigger*& primary) noexcept {
    auto& count=publication.pendingReferenceCount;
    if(!count)return;
    auto& pending=publication.pendingReferences;
    std::size_t kept=0;
    for(std::size_t i=0;i<count;++i){
        auto item=pending[i];
        const auto& trigger=*item.trigger;
        if(&publication!=current_&&trigger.role==TriggerRole::primary)continue;
        if(trigger.boundary==LaunchBoundary::end){pending[kept++]=item;continue;}
        const auto* child=item.parent!=SIZE_MAX?&children_[item.parent]:nullptr;
        const auto* owner=child?child->plan:plan_;
        const auto ownerFrame=child?child->frame:frame_;
        const auto* control=activeControl();
        MeterClock clock{parameters.control?parameters.control:control?control->plan:nullptr,
            parameters.control?parameters.controlFrame:control?control->frame:0,
            parameters.control?parameters.controlEpoch:control?control->meterEpoch:0};
        auto* map=groupedMeter(clock.plan,clock.frame,trigger.groups);
        if(!map&&parameters.primary){
            clock={parameters.primary,parameters.primaryFrame,0};
            map=groupedMeter(clock.plan,clock.frame,trigger.groups);
        }
        if(!map&&running_&&owner!=plan_){
            clock={plan_,frame_,0};map=groupedMeter(plan_,frame_,trigger.groups);
        }
        if(!map){
            clock={owner,ownerFrame,child?child->meterEpoch:0};
            map=groupedMeter(owner,ownerFrame,trigger.groups);
            if(!map)map=groupedMeter(owner,ownerFrame,trigger.groups,true);
            if(!map)map=&defaultMeter;
        }
        if(clock.plan!=item.source||clock.epoch!=item.epoch||map!=item.map||clock.frame<item.previous){
            item.source=clock.plan;item.epoch=clock.epoch;item.map=map;
            const auto clockTick=firstTickAtFrame(*clock.plan,clock.frame);
            if(trigger.alignment){
                const auto request=item.requestTick.value_or(firstTickAtFrame(*owner,ownerFrame));
                const auto at=item.requestTick&&clock.plan==owner?*item.requestTick:clockTick;
                const auto position=alignedPosition(*owner,request,*trigger.target,trigger.startTick,*trigger.alignment,
                    trigger.groups,map,at);
                if(!position)continue;
                item.startTick=position->start;
                item.due=clock.plan->tempo.sample(at+position->due-request,clock.plan->sampleRate);
            }else{
                const auto tick=map->boundaryAtOrAfter(clockTick,pulseFor(trigger.boundary));
                item.due=tick<clock.plan->musicalLength?clock.plan->tempo.sample(tick,clock.plan->sampleRate):INT64_MAX;
            }
        }
        item.previous=clock.frame;
        if(clock.frame<item.due){pending[kept++]=item;continue;}
        if(trigger.role==TriggerRole::primary){if(!primary)primary=&trigger;}
        else startTrigger(trigger,0,item.parent,{},nullptr,trigger.alignment?std::optional(item.startTick):std::nullopt);
    }
    count=kept;
}
bool Renderer::alignTrigger(std::size_t slot) noexcept {
    auto& child=children_[slot];
    if(!child.plan)return false;
    const auto& plan=*child.plan;
    if(child.frame>=plan.loopEnd&&producer_playback_can_repeat(child.loopEligible,plan.settings.repeats,child.loops)){
        continueChildWaves(child,true);
        resetNestedMidi(childMidiLayer(slot));
        ++child.loops;clearStyles(slot,true);clearReferences(slot);clearDescendants(slot);child.frame=plan.loopStart;
        child.curveCutBefore=0;
        chasePlayback(plan,child.frame,child.synth,child.event,child.clock,{},&plan,child.loops);
        child.midiChase=true;
        child.clock.loopChase=true;
        child.trigger=triggerAt(plan,child.frame);
        child.lyric=static_cast<std::size_t>(std::lower_bound(plan.lyrics.begin(),plan.lyrics.end(),child.frame,
            [](const auto& cue,auto frame){return cue.frame<frame;})-plan.lyrics.begin());
        child.scriptCursor=scriptAt(plan,child.frame);
        restoreTriggers(plan,0,child.frame,slot);
    }
    if(child.frame>=plan.length){
        if(slot>=authoredChildCapacity)controls_[slot-authoredChildCapacity].position.store(plan.musicalLength,std::memory_order_relaxed);
        child.plan=nullptr;clearDescendants(slot);return false;
    }
    return true;
}
const Renderer::TriggerState* Renderer::activeControl() const noexcept {
    for(auto i=childCount_;i>0;--i){
        const auto& child=children_[childOrder_[i-1]];
        if(child.controls)return &child;
    }
    return nullptr;
}
Renderer::MeterClock Renderer::meterSource(const TriggerState* controller) const noexcept {
    if(plan_->settings.meters.empty()&&controller&&controller->frame>=controller->plan->controlMeterStart&&
        controller->frame<controller->plan->length)
        return {controller->plan,controller->frame,controller->meterEpoch};
    return {plan_,frame_,0};
}
TransportClock Renderer::transportClock(const TriggerState* controller,double bpm) const noexcept {
    const auto meter=meterSource(controller);
    return {plan_,frame_,scriptInstance_,current_->generation,bpm,
        meter.plan!=plan_?meter.plan:nullptr,meter.frame,meter.epoch,loops_};
}
Renderer::Pulses Renderer::transportPulses(const TriggerState* controller,bool grids) noexcept {
    const auto [source,frame,epoch]=meterSource(controller);
    if(source!=pulse_.source||epoch!=pulse_.epoch||frame<pulse_.frame){
        const auto next=std::lower_bound(source->beats.begin(),source->beats.end(),frame,[](auto beat,auto at){return beat.frame<at;});
        pulse_={source,frame-1,-1,epoch,static_cast<std::size_t>(next-source->beats.begin()),0};
    }
    Pulses result;
    while(pulse_.beat<source->beats.size()&&source->beats[pulse_.beat].frame<=frame){
        result.beat=true;result.measure|=source->beats[pulse_.beat++].accent;
    }
    if(!grids)pulse_.gridFrame=-1;
    if(grids&&pulse_.gridFrame<0){
        pulse_.gridTick=source->meter.boundaryAtOrAfter(firstTickAtFrame(*source,frame),music::Pulse::grid);
        pulse_.gridFrame=pulse_.gridTick<source->musicalLength?source->tempo.sample(pulse_.gridTick,source->sampleRate):INT64_MAX;
    }
    if(grids&&pulse_.gridFrame<=frame){
        result.grid=true;
        pulse_.gridTick=source->meter.boundaryAtOrAfter(pulse_.gridTick+1,music::Pulse::grid);
        pulse_.gridFrame=pulse_.gridTick<source->musicalLength?source->tempo.sample(pulse_.gridTick,source->sampleRate):INT64_MAX;
        if(pulse_.gridFrame<=frame){
            pulse_.gridTick=source->meter.boundaryAtOrAfter(firstTickAtFrame(*source,frame+1),music::Pulse::grid);
            pulse_.gridFrame=pulse_.gridTick<source->musicalLength?source->tempo.sample(pulse_.gridTick,source->sampleRate):INT64_MAX;
        }
    }
    pulse_.frame=frame;
    return result;
}
bool Renderer::dispatchReferences(const PerformanceParameters& parameters,const detail::Trigger* primary,bool controlsOnly) noexcept {
    if(running_&&!controlsOnly)dispatchTriggers(*plan_,frame_,nextTrigger_,clock_,SIZE_MAX,primary);
    for(std::size_t i=0;i<childCount_;++i){
        const auto slot=childOrder_[i];auto& child=children_[slot];
        if(controlsOnly&&child.publication->controlSlot==SIZE_MAX)continue;
        dispatchTriggers(*child.plan,child.frame,child.trigger,child.clock,slot,primary);
    }
    dispatchPendingReferences(parameters,primary,controlsOnly);
    const bool replacing=primary!=nullptr;
    for(unsigned hops=0;primary&&hops<8;++hops){
        replacePrimary(*primary);primary=nullptr;
        const auto firstChild=childCount_;
        dispatchTriggers(*plan_,frame_,nextTrigger_,clock_,SIZE_MAX,primary);
        for(auto i=firstChild;i<childCount_;++i){
            const auto slot=childOrder_[i];auto& child=children_[slot];
            dispatchTriggers(*child.plan,child.frame,child.trigger,child.clock,slot,primary);
        }
        dispatchPendingReferences(parameters,primary);
    }
    if(primary)triggerDrops_.fetch_add(1,std::memory_order_relaxed);
    return replacing;
}
void Renderer::clearStyles(std::size_t owner,bool loop) noexcept {
    for(std::size_t slot=0;slot<styles_.size();++slot){
        auto& state=styles_[slot];
        if(!state.track||state.retired||state.owner!=owner)continue;
        if(state.phrase)resetNestedMidi(styleMidiLayer(slot));
        if(!loop)state.track=nullptr;
        state.binding=nullptr;state.phrase=nullptr;state.variations={};state.variationPlan=nullptr;
    }
}
void Renderer::retainPrimaryStyles() noexcept {
    if(!running_||countIn_)return;
    for(auto& style:styles_){
        if(!style.phrase||style.retired||style.owner!=SIZE_MAX||
            frame_>=std::min(style.binding->end,style.nextFrame))continue;
        const auto at=styleLocalFrame(*plan_,*style.phrase,style.phraseOrigin,frame_);
        const auto curveEnd=activeCurveEnd(*style.phrase,at);
        if(curveEnd<at&&style.midiEnd<frame_&&
            std::none_of(style.synth.voices.begin(),style.synth.voices.end(),[](const auto& voice){return voice.active;}))continue;
        current_->continuations.fetch_add(1,std::memory_order_relaxed);
        style.retired=current_;style.retiredOwner=plan_;
        style.retiredFrame=frame_;style.retiredClock=clock_;
        style.retiredCurveEnd=curveEnd<at?-1:styleEventFrame(*plan_,*style.phrase,style.phraseOrigin,curveEnd);
        style.curveCutBefore=at;
        style.retainedPath=holdContinuedPath(*current_,pathMixer(*current_,audioPathOwner_->audioPath.get()));
    }
}
void Renderer::releaseRetiredStyle(std::size_t slot,bool stop) noexcept {
    auto& style=styles_[slot];
    resetNestedMidi(styleMidiLayer(slot));
    dropContinuedPathVoice(style.retainedPath,stop);
    const auto* owner=style.retired;
    style.track=nullptr;style.phrase=nullptr;style.retired=nullptr;
    owner->continuations.fetch_sub(1,std::memory_order_release);
}
void Renderer::advanceRetiredStyle(std::size_t slot,double sharedTempo) noexcept {
    auto& style=styles_[slot];
    const auto& owner=*style.retiredOwner;
    const auto& phrase=*style.phrase;
    const auto at=style.retiredFrame;
    const auto limit=std::min({style.binding->end,style.nextFrame,owner.length});
    if(at>=limit||(at>std::max(style.retiredCurveEnd,style.midiEnd)&&
        std::none_of(style.synth.voices.begin(),style.synth.voices.end(),[](const auto& voice){return voice.active;}))){
        releaseRetiredStyle(slot,false);
        return;
    }
    while(style.nextEventFrame<=at){
        const auto& event=phrase.events[style.event++];
        const bool activeCurve=event.control&&event.control->curveBegin<style.curveCutBefore;
        const bool release=event.midi?noteOff(*event.midi):!event.on&&!event.wave&&!event.control&&!event.transpose;
        if((activeCurve||release)&&style.includes(event)){
            if(const auto routed=routeEvent(event,phrase,style.synth,{},event.frame,&owner,at)){
                const auto sampled=dispatch(style.synth,phrase,*routed);
                captureNestedEvent(styleMidiLayer(slot),*routed,phrase,style.synth,sampled);
            }else if(event.midi&&release)captureNestedEvent(styleMidiLayer(slot),event,phrase,style.synth);
        }
        style.nextEventFrame=style.event==phrase.events.size()?INT64_MAX:
            styleEventFrame(owner,phrase,style.phraseOrigin,phrase.events[style.event].frame);
    }
    advancePlayback(owner,style.retiredFrame,style.retiredClock,sharedTempo,limit);
}
std::size_t Renderer::StyleState::select(std::uint16_t embellishment,unsigned groove,unsigned repeat) noexcept {
    std::array<std::size_t,stylePatternCapacity> choices;
    std::size_t count=0;
    unsigned nearest=UINT_MAX;
    const auto gather=[&](auto requested){
        for(std::size_t i=0;i<binding->patterns.size();++i){
            const auto distance=music::patternDistance(binding->patterns[i].groove,requested,groove);
            if(distance==UINT_MAX||distance>nearest)continue;
            if(distance<nearest){nearest=distance;count=0;}
            choices[count++]=i;
        }
    };
    gather(embellishment);
    if(!count&&embellishment)gather(std::uint16_t(0));
    if(!count)return SIZE_MAX;
    const auto begin=choices.begin(),end=begin+count;
    auto selected=*begin;
    if(repeat==1&&std::find(begin,end,lastPattern)!=end)selected=lastPattern;
    else if(repeat==2||(repeat==3&&lastPattern!=SIZE_MAX)){
        if(lastPattern!=SIZE_MAX){const auto next=std::upper_bound(begin,end,lastPattern);if(next!=end)selected=*next;}
    }else{
        auto available=end;
        if(repeat==4&&count>1)available=std::remove(begin,end,lastPattern);
        if(repeat==5){
            // Keep the candidate order so a seeded run can be reproduced.
            const auto unused=std::count_if(begin,end,[&](auto index){return !used[index];});
            if(unused)available=std::remove_if(begin,end,[&](auto index){return used[index];});
            else used.reset();
        }
        random=random*1664525u+1013904223u;
        selected=choices[(std::uint64_t(random)*static_cast<std::size_t>(available-begin))>>32];
    }
    lastPattern=selected;used.set(selected);
    return selected;
}
namespace {
std::uint32_t styleVariationMask(const StyleVariationGroup& group,const music::ChordKey* key,
    const music::Harmony* chord) noexcept {
    auto matches=group.mask;
    if(chord)for(const auto& functions:group.functions){
        const auto function=music::variationChordFlags(*key,*chord,functions.chordLevel)&music::chordFunctionBits;
        if(function)matches&=functions.candidates[std::countr_zero(function)];
    }
    return matches?matches:group.mask;
}
}
void Renderer::StyleState::chooseVariations(const detail::StylePattern& pattern,const music::ChordKey* key,
    const music::Harmony* chord) noexcept {
    variationPlan=&pattern.selection;
    variationKey=key;
    variationChord=chord;
    followsVariationFunctions=false;
    ++variationGeneration;
    if(variationPlan->groups.empty()){
        variations=pattern.variations;
        return;
    }
    auto& choices=variationStorage->choices;
    for(const auto& group:variationPlan->groups){
        auto& choice=choices[group.slot];
        followsVariationFunctions|=!group.functions.empty();
        const auto eligible=styleVariationMask(group,key,chord);
        if(choice.generation+1!=variationGeneration||choice.mask!=group.mask||choice.mode!=group.mode)
            choice.history={};
        choice.generation=variationGeneration;
        choice.mask=group.mask;choice.mode=group.mode;
        if(const auto& advance=binding->randomPartNoteAdvance){
            // One draw for the Pattern, one for its Variation, then one per selected note.
            // Apply the note draws in one step so a long Part does not add work to the callback.
            randomPartState=advanceStyleRandom(advanceStyleRandom(randomPartState));
            auto remaining=eligible;
            for(auto index=randomPartState%std::popcount(remaining);index>0;--index)remaining&=remaining-1;
            const auto selected=std::countr_zero(remaining);
            choice.history.last=std::uint32_t{1}<<selected;
            randomPartState=advanceStyleRandom(randomPartState,(*advance)[selected]);
        }else music::chooseVariation(eligible,group.mode,choice.history,variationRandom);
    }
    publishChannelVariations();
}
void Renderer::StyleState::updateVariationFunctions(const music::ChordKey* key,const music::Harmony* chord) noexcept {
    if(variationKey==key&&variationChord==chord)return;
    variationKey=key;
    variationChord=chord;
    bool changed=false;
    for(const auto& group:variationPlan->groups){
        if(group.functions.empty())continue;
        const auto eligible=styleVariationMask(group,key,chord);
        auto& history=variationStorage->choices[group.slot].history;
        if(eligible&history.last)continue;
        music::chooseVariation(eligible,group.mode,history,variationRandom);
        changed=true;
    }
    if(changed)publishChannelVariations();
}
void Renderer::StyleState::publishChannelVariations() noexcept {
    auto& [choices,channelChoices]=*variationStorage;
    std::size_t count=0;
    for(const auto& channel:variationPlan->channels){
        const auto& member=channel.member;
        const auto mask=choices[member.slot].history.last&member.mask;
        if(count&&channelChoices[count-1].pchannel==channel.pchannel)channelChoices[count-1].mask|=mask;
        else channelChoices[count++]={channel.pchannel,mask};
    }
    variations={channelChoices.data(),count};
}
bool Renderer::StyleState::includes(const Event& event) const noexcept {
    if(!variationPlan||event.midi||event.control||event.transpose||event.wave||
        event.id>=variationPlan->notes.size())return true;
    // Release an already-started note by ID, even after its row stops matching the chord.
    if(!event.on&&followsVariationFunctions)return true;
    const auto& note=variationPlan->notes[event.id];
    return (variationStorage->choices[note.slot].history.last&note.mask)!=0;
}
void Renderer::applyStyleBands(StyleState& state,const RenderPlan& owner,const PerformanceParameters& parameters,
    std::int64_t frame,unsigned midiLayer,bool capture) noexcept {
    const auto* bands=state.bands;
    if(!bands)return;
    const auto& phrase=*state.phrase;
    while(state.bandEvent<bands->events.size()&&bands->events[state.bandEvent].frame<=frame){
        auto event=bands->events[state.bandEvent++];
        const auto channel=synthChannel(phrase,state.synth,event.source.pchannel);
        if(!channel)continue;
        event.channel=*channel;
        if(const auto routed=routeEvent(event,phrase,state.synth,parameters,event.frame,&owner,event.frame)){
            dispatch(state.synth,phrase,*routed);
            if(capture)captureNestedEvent(midiLayer,*routed,phrase,state.synth);
        }
    }
}
void Renderer::renderStyles(const RenderPlan& owner,std::int64_t frame,std::size_t slot,
        const PerformanceParameters& parameters) noexcept {
    for(const auto& track:owner.styleTracks){
        if(frame<track.bindings.front().frame)continue;
        auto found=std::find_if(styles_.begin(),styles_.end(),[&](const auto& state){
            return !state.retired&&state.track==&track&&state.owner==slot;
        });
        if(found==styles_.end()){
            found=std::find_if(styles_.begin(),styles_.end(),[](const auto& state){return !state.track;});
            if(found==styles_.end())continue;
            found->track=&track;found->owner=slot;found->binding=nullptr;
            found->variationGeneration+=2;
            found->variationSeeded=false;
            found->loopRandomStart.reset();
            found->loopRandomTail.reset();
        }
        auto& state=*found;
        if(state.loopRandomTail&&frame>=owner.loopEnd){
            state.randomPartState=*state.loopRandomTail;
            state.loopRandomTail.reset();
        }
        const auto midiLayer=styleMidiLayer(static_cast<std::size_t>(found-styles_.begin()));
        const auto variationChordAt=[&](std::int64_t at){
            const auto delta=at-frame;
            if(const auto chord=chordAt(parameters.control,parameters.controlFrame+delta,track.groups,0))return *chord;
            if(parameters.primary!=&owner)
                if(const auto chord=chordAt(parameters.primary,parameters.primaryFrame+delta,track.groups,0))return *chord;
            return chordAt(&owner,at,track.groups,0).value_or(ChordAtPosition{});
        };
        const auto followVariationChord=[&](const Event& event,std::int64_t at){
            if(state.followsVariationFunctions&&event.on&&!event.midi&&!event.control&&!event.transpose&&!event.wave){
                const auto chord=variationChordAt(at);
                state.updateVariationFunctions(chord.key,chord.harmony);
            }
        };
        if(state.phrase&&(frame>=state.binding->end||frame>=state.nextFrame))resetNestedMidi(midiLayer);
        const auto nextEventFrame=[&]{
            if(!state.phrase||state.event==state.phrase->events.size())return INT64_MAX;
            return styleEventFrame(owner,*state.phrase,state.phraseOrigin,state.phrase->events[state.event].frame);
        };
        if(!state.binding||frame>=state.binding->end){
            const auto after=std::upper_bound(track.bindings.begin(),track.bindings.end(),frame,
                [](auto at,const auto& binding){return at<binding.frame;});
            state.binding=&*std::prev(after);
            const auto& binding=*state.binding;
            const auto now=frame==binding.frame?binding.begin:owner.tempo.ticks(frame/owner.sampleRate);
            // At a seek, restore phase from the preceding bar of this binding.
            state.nextTick=binding.begin+std::max<music::Tick>(0,now-binding.begin)/binding.bar*binding.bar;
            state.nextFrame=frame;state.phrase=nullptr;state.lastPattern=SIZE_MAX;
            state.lastControl=nullptr;state.lastPrimary=nullptr;state.lastLocal=nullptr;
            state.random=binding.seed;state.used.reset();
            if(!state.variationSeeded){
                state.variationRandom.seed(binding.seed);
                // The native upper-bound Seed produces the first Variation on every draw.
                state.randomPartState=binding.seed==UINT32_MAX?0:std::max(1u,binding.seed%styleRandomModulus);
                state.variationSeeded=true;
            }
        }
        if(frame>=state.nextFrame){
            const auto control=commandAt(parameters.control,parameters.controlFrame,track.groups);
            const auto primary=commandAt(parameters.primary,parameters.primaryFrame,track.groups);
            const auto local=commandAt(&owner,frame,track.groups);
            const auto command=control?control:primary?primary:local;
            const auto previous=control?state.lastControl:primary?state.lastPrimary:state.lastLocal;
            state.lastControl=control;state.lastPrimary=primary;state.lastLocal=local;
            const auto settings=command?command->command:music::GrooveCommand{};
            auto level=unsigned(settings.level);
            if(const auto range=unsigned(settings.range/2)){
                state.random=state.random*1664525u+1013904223u;
                const auto offset=static_cast<int>((std::uint64_t(state.random)*(range*2+1))>>32)-static_cast<int>(range);
                level=static_cast<unsigned>(std::clamp(static_cast<int>(level)+offset,0,100));
            }
            const auto embellishment=command!=previous?music::embellishmentFor(settings.type):std::uint16_t(0);
            const auto selected=state.select(embellishment,level,settings.repeat);
            if(selected!=SIZE_MAX){
                const auto& pattern=state.binding->patterns[selected];
                state.phrase=pattern.phrase.get();
                state.bands=pattern.bands?pattern.bands.get():state.binding->bands.get();
                const auto chord=variationChordAt(owner.tempo.sample(state.nextTick,owner.sampleRate));
                if(slot==SIZE_MAX&&track.nativeRandomLoop&&loops_==0&&frame==owner.loopStart&&state.nextTick==owner.loopStartTick)
                    state.loopRandomStart=state.randomPartState;
                state.chooseVariations(pattern,chord.key,chord.harmony);
            }else{
                state.phrase=nullptr;state.bands=nullptr;state.variations={};state.variationPlan=nullptr;
            }
            const auto start=state.nextTick;
            state.phraseOrigin=start;
            state.curveCutBefore=0;
            state.midiEnd=-1;
            const auto duration=state.phrase?state.phrase->musicalLength:state.binding->bar;
            state.nextTick=start+std::min(duration,owner.musicalLength-start);
            state.nextFrame=std::max(frame+1,owner.tempo.sample(state.nextTick,owner.sampleRate));
            if(state.phrase){
                const auto localTick=frame==owner.tempo.sample(start,owner.sampleRate)?0:
                    std::clamp<music::Tick>(owner.tempo.ticks(frame/owner.sampleRate)-start,0,state.phrase->musicalLength-1);
                const auto localFrame=state.phrase->tempo.sample(localTick,owner.sampleRate);
                const auto* bands=state.bands;
                if(bands||(state.variationPlan&&!state.variationPlan->notes.empty())){
                    // Style checkpoints contain notes from all Variations. Chase the current selection.
                    state.synth={};state.event=0;
                    auto at=owner.tempo.sample(start,owner.sampleRate);
                    if(bands){
                        detail::SynthState initial;
                        chaseState(*bands,at,initial,state.bandEvent);
                        for(std::size_t i=0;i<bands->channels.size();++i)
                            if(const auto dest=synthChannel(*state.phrase,state.synth,bands->channels[i]))
                                state.synth.channels[*dest]=initial.channels[i];
                    }
                    while(state.event<state.phrase->events.size()){
                        const auto due=styleEventFrame(owner,*state.phrase,start,state.phrase->events[state.event].frame);
                        if(due>=frame)break;
                        const auto& event=state.phrase->events[state.event++];
                        followVariationChord(event,due);
                        if(!state.includes(event))continue;
                        advance(state.synth,*state.phrase,due-at,bands);at=due;
                        applyStyleBands(state,owner,parameters,due,midiLayer,false);
                        if(const auto routed=routeEvent(event,*state.phrase,state.synth,parameters,event.frame,&owner,due))
                            dispatch(state.synth,*state.phrase,*routed,0,{bands,due});
                    }
                    advance(state.synth,*state.phrase,frame-at,bands);
                    if(frame>0)applyStyleBands(state,owner,parameters,frame-1,midiLayer,false);
                }else chaseState(*state.phrase,localFrame,state.synth,state.event);
                chaseNestedMidi(midiLayer,*state.phrase,state.synth,localFrame,localFrame);
                if(performanceMidi_)for(const auto& voice:state.synth.voices)if(voice.active&&voice.keyDown&&
                    voice.id<state.phrase->styleNoteEnds.size()){
                    const auto end=styleEventFrame(owner,*state.phrase,start,state.phrase->styleNoteEnds[voice.id]);
                    state.midiEnd=std::max(state.midiEnd,end);
                }
                state.nextEventFrame=nextEventFrame();
            }
        }
        if(state.phrase){
            while(state.nextEventFrame<=frame){
                const auto due=state.nextEventFrame;
                applyStyleBands(state,owner,parameters,due,midiLayer,true);
                const auto& event=state.phrase->events[state.event++];
                state.nextEventFrame=nextEventFrame();
                followVariationChord(event,due);
                if(!state.includes(event)||(event.control&&event.control->curveBegin<state.curveCutBefore))continue;
                if(const auto routed=routeEvent(event,*state.phrase,state.synth,parameters,event.frame,&owner,frame)){
                    const auto sampled=dispatch(state.synth,*state.phrase,*routed,0,{state.bands,due});
                    captureNestedEvent(midiLayer,*routed,*state.phrase,state.synth,sampled);
                    if(performanceMidi_&&event.id<state.phrase->styleNoteEnds.size()&&
                        (event.midi?noteOn(*event.midi):event.on&&!event.control&&!event.transpose)){
                        const auto end=styleEventFrame(owner,*state.phrase,state.phraseOrigin,state.phrase->styleNoteEnds[event.id]);
                        state.midiEnd=std::max(state.midiEnd,end);
                    }
                }else if(event.midi&&noteOff(*event.midi)&&event.id<state.phrase->wireNoteCount)
                    captureNestedEvent(midiLayer,event,*state.phrase,state.synth);
            }
            applyStyleBands(state,owner,parameters,frame,midiLayer,true);
        }
    }
}
bool Renderer::matchesWaveVariation(const WaveClip& wave,const RenderPlan& plan,std::int64_t frame,std::size_t slot) const noexcept {
    const auto loop=slot==SIZE_MAX?loops_:children_[slot].loops;
    const auto& cycle=wave.sequentialVariations;
    const auto bit=cycle.at(loop);
    bool fallback=cycle.mask?(wave.variationMembership&bit)!=0:wave.fallbackVariation;
    if(cycle.mask&&!wave.clockTime&&slot==SIZE_MAX&& &plan==plan_
        &&waveAuditionInstance_==scriptInstance_&&!waveAuditionChanges_.empty()){
        const auto elapsed=elapsedBase_+static_cast<double>(elapsedFrames_)/elapsedRate_;
        const auto age=static_cast<double>(std::max<std::int64_t>(0,frame-wave.startFrame))/plan.sampleRate;
        const auto choiceAt=[&](double lead){
            const auto next=std::upper_bound(waveAuditionChanges_.begin(),waveAuditionChanges_.end(),elapsed-age-lead,
                [](auto time,const auto& change){return time<change.elapsed;});
            if(next==waveAuditionChanges_.begin())return bit;
            const auto visible=std::prev(next)->mask&cycle.mask;
            return bit&visible?bit:visible&(0u-visible);
        };
        fallback=(wave.variationMembership&choiceAt(waveAuditionPrepareSeconds))!=0
            &&(wave.variationMembership&choiceAt(waveAuditionCommitSeconds))!=0;
    }
    if(!wave.patternVariations)return !wave.sequentialVariations.mask||fallback;
    bool found=false;
    std::uint32_t mask=0;
    const auto add=[&](std::span<const music::ChannelVariation> channels){
        const auto channel=std::lower_bound(channels.begin(),channels.end(),wave.pchannel,
            [](const auto& choice,auto pchannel){return choice.pchannel<pchannel;});
        if(channel!=channels.end()&&channel->pchannel==wave.pchannel){found=true;mask|=channel->mask;}
    };
    for(const auto& style:styles_)if(style.track&&!style.retired&&style.owner==slot&&(style.track->groups&wave.groups))
        add(style.variations);
    if(!found&&(wave.groups&1)&&!plan.variationPoints.empty()){
        const auto next=std::upper_bound(plan.variationPoints.begin(),plan.variationPoints.end(),frame,
            [](auto at,const auto& point){return at<point.frame;});
        if(next!=plan.variationPoints.begin())add(std::prev(next)->channels);
    }
    return found?(wave.patternVariations&mask)!=0:fallback;
}

void Renderer::chaseWaves(const RenderPlan& plan,detail::SynthState& state,detail::PlaybackClock& clock,
        std::int64_t frame,const PerformanceParameters& parameters,std::size_t slot) noexcept {
    if(!clock.chaseWaves)return;
    clock.chaseWaves=false;
    // Pattern selection and continuations are known only after chasing the score.
    const auto first=std::upper_bound(plan.waveChaseStarts.begin(),plan.waveChaseStarts.end(),frame,
        [](auto at,const auto& point){return at<point.latestEnd;});
    for(auto point=first;point!=plan.waveChaseStarts.end();++point){
        const auto& event=plan.events[point->event];
        if(event.frame>=frame)break;
        const auto& wave=plan.waves[*event.wave];
        if(wave.endFrame<=frame||(clock.loopChase&&(wave.ignoreSegmentLoops||wave.noInvalidate)))continue;
        if(const auto routed=routeEvent(event,plan,state,parameters,frame,nullptr,0,slot))
            dispatch(state,plan,*routed,frame-event.frame);
    }
}
void Renderer::scheduleBoundary(StopMode mode) noexcept {
    boundaryMode_=mode;stopAfterFrame_=frame_;
    if(mode==StopMode::end){boundary_=INT64_MAX;return;}
    boundary_=plan_->length;
    if(frame_<plan_->loopEnd&&producer_playback_can_repeat(loopEligible_,plan_->settings.repeats,loops_))
        boundary_=std::min(boundary_,plan_->loopEnd);
}
void Renderer::startClick(Click& click,const RenderPlan& plan,bool accent,bool countIn) noexcept {
    const auto& sound=plan.settings.metronomeSound;
    const auto note=accent?sound.downbeat:sound.beat;
    click.phase=0;
    click.step=440.0*std::exp2((static_cast<int>(note.note)-69)/12.0)/plan.sampleRate;
    click.gain=0.28f*note.velocity/127.0f;
    click.remaining=static_cast<int>(plan.sampleRate*0.025);
    click.countIn=countIn;
}
void Renderer::mixClick(Click& click,const RenderPlan& plan,detail::AudioPathMixer* path,float& left,float& right) noexcept {
    if(click.remaining<=0)return;
    const auto pchannel=plan.settings.metronomeSound.pchannel;
    if(click.gain>0&&(!outputStatus_||!outputStatus_->blocked(pchannel))){
        const auto value=static_cast<float>(std::sin(click.phase*2*std::numbers::pi)*click.remaining/
            (plan.sampleRate*0.025)*click.gain);
        if(outputStatus_&&!click.countIn)outputStatus_->add(pchannel,value,value);
        if(!path||!path->add(pchannel,{value,value})){left+=value;right+=value;}
    }
    click.phase+=click.step;
    --click.remaining;
}
void Renderer::mixControlClicks(float& left,float& right) noexcept {
    for(std::size_t i=0;i<controls_.size();++i){
        if(!(controlMask_&(1u<<i)))continue;
        auto& slot=controls_[i];
        const auto& child=children_[authoredChildCapacity+i];
        if(slot.queued&&slot.countInEnd){
            mixClick(slot.click,slot.queued->plan,nullptr,left,right);
        }else if(child.plan){
            const auto& plan=*child.plan;
            if(!running_&&plan.settings.metronome){
                if(slot.clickFrame<0||child.frame<slot.clickFrame)
                    slot.beat=static_cast<std::size_t>(std::lower_bound(plan.beats.begin(),plan.beats.end(),child.frame,
                        [](auto beat,auto at){return beat.frame<at;})-plan.beats.begin());
                while(slot.beat<plan.beats.size()&&plan.beats[slot.beat].frame<=child.frame)
                    startClick(slot.click,plan,plan.beats[slot.beat++].accent);
                slot.clickFrame=child.frame;
            }else slot.clickFrame=-1;
            mixClick(slot.click,plan,pathMixer(*child.publication,child.audioPath),left,right);
        }
    }
}
void Renderer::prepareCountInBeat(music::Tick tick) noexcept {
    const auto& meter=plan_->meter.at(tick);
    const auto bpm=plan_->tempo.bpmAt(tick);
    countBeatsPerBar_=meter.beats;
    countBeat_=std::max<std::int64_t>(1,std::llround(plan_->sampleRate*60/bpm*4/meter.denominator));
    countInMidiClock_={bpm,meter.beats,meter.denominator,countBeat_};
}
void Renderer::startCountIn() noexcept {
    if(!running_||!plan_->settings.countInBars)return;
    prepareCountInBeat(firstTickAtFrame(*plan_,frame_));
    countElapsed_=0;
    countIn_=countBeat_*countBeatsPerBar_*plan_->settings.countInBars;
}
bool Renderer::willLoop() const noexcept {
    return frame_>=plan_->loopEnd&&frame_<=plan_->length
        &&producer_playback_can_repeat(loopEligible_,plan_->settings.repeats,loops_);
}
std::optional<std::uint64_t> Renderer::nextPlayMarkerDelay() const noexcept {
    if(!running_||countIn_||pickupFrame_<0)return {};
    const auto& markers=plan_->playMarkers;
    const ProducerPlaybackLoop loop{plan_->loopStart,plan_->loopEnd,plan_->settings.repeats};
    std::uint64_t delay;
    if(!producer_playback_marker_delay(markers.data(),markers.size(),marker_,frame_,loop,
        loopEligible_&&frame_<=plan_->length,loops_,&delay))return {};
    return delay;
}
void Renderer::stopTransport(LaunchBoundaries* observe,bool panic,bool keepTriggers) noexcept {
    if(observe&&stopFollowers_)observe->stopFollowers=outputOffset_;
    if(stopFollowers_)for(std::size_t i=0;i<controls_.size();++i)
        if(controlMask_&(1u<<i))clearControl(i);
    if(!keepTriggers){stopContinuations({},!stopFollowers_);discardPrimaryQueue();}
    allOff(panic,keepTriggers);
}
std::int64_t Renderer::primaryEndFrame() const noexcept {
    if(plan_->patternTailEnd>plan_->length&&boundaryMode_!=StopMode::end&&!queued_&&!plan_->hasPrimaryRefs&&!nextPrimaryCue())
        return plan_->patternTailEnd;
    return plan_->length;
}
void Renderer::alignTransport(LaunchBoundaries* observe) noexcept {
    if(!running_)return;
    if(frame_>=boundary_)stopTransport(observe);
    if(running_&&willLoop()) {
        ++loops_;if(sink_)sink_->boundary(MidiBoundary::loop,plan_->loopEndTick,plan_->loopStartTick,loops_,outputOffset_);
        if(performanceMidi_)performanceMidi_->loopBoundary(performanceMidiSource_,performanceMidiBase_+outputOffset_);
        resetMidi();
        continueWaves(*current_,*plan_,state_,clock_,frame_,audioPathOwner_->audioPath.get(),scriptInstance_,true);
        for(std::size_t i=0;i<childCount_;++i){auto& child=children_[childOrder_[i]];if(!child.previousPrimary){
            continueChildWaves(child,false);child.plan=nullptr;
        }}
        compactTriggers();
        const bool adoptLoopPlan=current_->loopPlan&&plan_==&current_->plan;
        const auto* loopSource=plan_;
        if(!adoptLoopPlan)for(auto& style:styles_){
            if(style.owner!=SIZE_MAX||style.retired||!style.track||!style.loopRandomStart||!style.binding)continue;
            // Each fold starts one draw later than the previous pass. The post-loop
            // tail resumes from the state at the end of the original pass.
            if(loops_==1){
                if(std::min(style.nextFrame,style.binding->end)!=plan_->loopEnd){
                    style.loopRandomStart.reset();
                    continue;
                }
                style.loopRandomTail=style.randomPartState;
            }
            style.randomPartState=skipStyleRandom(*style.loopRandomStart,loops_);
        }
        if(adoptLoopPlan){plan_=&*current_->loopPlan;fromLoopPlan_=true;}
        seek(plan_->loopStart,true,loopSource,false,{},loops_);
        restoreTriggers(*plan_,0,frame_,SIZE_MAX);chaseNeeded_=true;click_.remaining=0;
        if(adoptLoopPlan)current_->loopPlanUsed->store(true,std::memory_order_release);
    }
    if(running_&&frame_>=primaryEndFrame()){
        transportEnded_=boundaryMode_!=StopMode::end;
        stopTransport(observe,false,transportEnded_);
    }
}
std::optional<Event> Renderer::routeEvent(const Event& event,const RenderPlan& plan,detail::SynthState& synth,
        const PerformanceParameters& parameters,std::int64_t scoreFrame,const RenderPlan* styleOwner,std::int64_t ownerFrame,std::size_t slot) noexcept {
    if(event.loopVariation.mask&&!includesLoopVariation(plan,event.loopVariation,slot==SIZE_MAX?loops_:children_[slot].loops))return {};
    // The rack follows the active note through subsequent routing changes.
    if(event.control&&event.control->noteExpression!=UINT32_MAX)return event;
    if(event.wave&&event.on){
        const auto& wave=plan.waves[*event.wave];
        const auto instance=slot==SIZE_MAX?scriptInstance_:children_[slot].scriptInstance;
        if(waveContinues(plan,wave,instance)||!matchesWaveVariation(wave,plan,scoreFrame,slot))return {};
    }
    const auto& source=event.source;
    if(source.pchannel==music::mutedChannel)return event;
    auto result=event;
    const bool sequence=!event.wave&&!event.control&&!event.midi&&!event.transpose;
    if(!event.on&&(sequence||event.wave)){
        // The voice ID survives a route change while the note or Wave is on.
        result.silent=false;
        return result;
    }
    std::optional<std::uint32_t> destination;
    if(parameters.control)destination=parameters.control->muteFrames.lookup(source.pchannel,source.groups,parameters.controlFrame);
    if(!destination&&(parameters.control||styleOwner)&&parameters.primary&&parameters.primary!=&plan)
        destination=parameters.primary->muteFrames.lookup(source.pchannel,source.groups,parameters.primaryFrame);
    if(!destination&&styleOwner&&styleOwner!=parameters.primary)
        destination=styleOwner->muteFrames.lookup(source.pchannel,source.groups,ownerFrame);
    if(!destination&&event.wave&&plan.waves[*event.wave].clockTime&&event.frame!=scoreFrame){
        const auto own=plan.muteFrames.at(source.pchannel,source.groups,scoreFrame);
        destination=own==music::mutedChannel?own:source.pchannel;
    }
    if(destination){
        if(*destination==music::mutedChannel)return {};
        if(source.bandPatch)*destination=source.pchannel;
        const auto channel=synthChannel(plan,synth,*destination);
        if(!channel){routingDrops_.fetch_add(1,std::memory_order_relaxed);return {};}
        result.channel=*channel;
        if(result.midi)result.midi->channel=*destination;
        if(sequence){
            result.note.channel=*destination;result.note.velocity=source.velocity;
            result.note.velocity=playbackVelocity(plan.velocityLanes,result.note);
        }
    }else if(source.muted)return {};
    result.silent=false;
    if(sequence){
        auto base=std::optional(source.pitch);
        const auto& value=source.musicValue;
        if(value.mode){
            auto chord=chordAt(parameters.control,parameters.controlFrame,source.groups,-event.note.offset);
            if(!chord)chord=chordAt(parameters.primary,parameters.primaryFrame,source.groups,-event.note.offset);
            if(!chord&&styleOwner&&styleOwner!=parameters.primary)chord=chordAt(styleOwner,ownerFrame,source.groups,-event.note.offset);
            if(chord)base=music::musicValuePitch(value.value,value.mode,value.level,*chord->key,*chord->harmony,
                value.inversion,value.inversionPolicy);
            else if(!value.hasFallback)base.reset();
        }
        if(!base)return {};
        const auto pitch=int(*base)+synth.channels[result.channel].transpose;
        if(pitch<0||pitch>127||!result.note.velocity)return {};
        result.note.pitch=static_cast<std::uint8_t>(pitch);
    }
    return result;
}
void Renderer::sendPerformanceMidi(unsigned layer,music::MidiMessage message,bool initialization,std::size_t note,
        bool sampled) noexcept {
    const PerformanceMidiSource source{performanceMidiSource_,layer};
    const auto frame=performanceMidiBase_+outputOffset_;
    if(message.articulation!=music::ArticulationMode::none){
        if(instruments_)instruments_->message(source,frame,message,initialization,note);
        return;
    }
    if(!performanceMidi_)return;
    if(sampled)performanceMidi_->sampledNote(source,frame,message,note);
    else performanceMidi_->message(source,frame,message,initialization,note);
}
void Renderer::sendMidi(music::MidiMessage message,bool initialization,std::size_t note,bool capture,bool sampled) noexcept {
    if(message.articulation!=music::ArticulationMode::none){
        if(capture)sendPerformanceMidi(rootMidiLayer_,message,initialization,note,sampled);
        return;
    }
    if(sink_&&!(noteOff(message)&&continuationHolds(message.channel,message.data1))&&
        !(initialization&&continuationHolds(message.channel)))sink_->send(message,outputOffset_);
    if(capture)sendPerformanceMidi(rootMidiLayer_,message,initialization,note,sampled);
}
void Renderer::resetMidi() noexcept {
    if(sink_){
        if(std::none_of(continuedScores_.begin(),continuedScores_.end(),[](const auto& score){return score.plan;}))sink_->reset(outputOffset_);
        else for(std::size_t i=0;i<activeWireCount_;++i){
            const auto& note=current_->wireNotes[current_->activeWireNotes[i]];
            if(!continuationHolds(note.pchannel))sink_->send({note.pchannel,0xb0,64,0},outputOffset_);
            if(!continuationHolds(note.pchannel,note.pitch))sink_->send({note.pchannel,0x80,note.pitch,0},outputOffset_);
        }
    }
    resetNestedMidi(rootMidiLayer_);
    activeWireCount_=0;
}
void Renderer::resetNestedMidi(unsigned layer) noexcept {
    if(performanceMidi_)performanceMidi_->reset({performanceMidiSource_,layer},performanceMidiBase_+outputOffset_);
}
bool Renderer::emitInstrumentControl(unsigned layer,const Event& event,const RenderPlan& plan) noexcept {
    if(!event.control)return false;
    if(event.control->noteExpression!=UINT32_MAX){
        if(instruments_){
            const auto& point=plan.noteExpressionPoints[event.control->noteExpression];
            instruments_->expressNote({performanceMidiSource_,layer},performanceMidiBase_+outputOffset_,event.id,point.type,point.value);
        }
        return true;
    }
    if(event.control->instrumentLane==UINT32_MAX)return false;
    if(instruments_&&!event.silent)
        instruments_->automate(performanceMidiBase_+outputOffset_,
            plan.instrumentAutomation[event.control->instrumentLane].parameter,event.control->instrumentValue);
    return true;
}
void Renderer::chaseNoteExpression(unsigned layer,const RenderPlan& plan,std::size_t id,std::int64_t frame,std::int64_t wallFrame) noexcept {
    if(!instruments_)return;
    const auto* lane=noteExpressionLane(plan,id);
    if(!lane)return;
    const auto at=lane->milliseconds?wallFrame:frame;
    const auto points=std::span(plan.noteExpressionPoints).subspan(lane->begin,lane->end-lane->begin);
    const auto next=std::ranges::lower_bound(points,at,{},&RenderedNoteExpression::frame);
    std::array<const RenderedNoteExpression*,2> last{};
    for(auto point=next;point!=points.begin();){
        --point;
        auto& value=last[static_cast<unsigned>(point->type)];
        if(!value)value=&*point;
        if(last[0]&&last[1])break;
    }
    for(const auto* value:last)if(value)
        instruments_->expressNote({performanceMidiSource_,layer},performanceMidiBase_+outputOffset_,id,value->type,value->value);
}
void Renderer::chaseInstrumentAutomation(const RenderPlan& plan,std::int64_t frame) noexcept {
    if(!instruments_)return;
    for(const auto& lane:plan.instrumentAutomation){
        const auto& points=lane.points;
        if(points.empty())continue;
        const auto next=std::upper_bound(points.begin(),points.end(),frame,
            [](auto sample,const auto& point){return sample<point.frame;});
        if(next==points.begin())continue;
        const auto& last=*std::prev(next);
        const auto value=next==points.end()?last.value:
            std::lerp(last.value,next->value,static_cast<float>(frame-last.frame)/(next->frame-last.frame));
        instruments_->automate(performanceMidiBase_+outputOffset_,lane.parameter,value);
    }
}
void Renderer::chaseNestedMidi(unsigned layer,const RenderPlan& plan,const detail::SynthState& state,std::int64_t frame,std::int64_t wallFrame) noexcept {
    chaseInstrumentAutomation(plan,frame);
    if(!performanceMidi_&&!instruments_)return;
    chaseMidiState(plan,state,[&](music::MidiMessage message,bool initialization,std::size_t note,bool sampled){
        if(!permitOutputNote(message))return;
        sendPerformanceMidi(layer,message,initialization,note,sampled);
        if(message.noteExpression)chaseNoteExpression(layer,plan,note,frame,wallFrame);
    });
}
void Renderer::captureNestedEvent(unsigned layer,const Event& event,const RenderPlan& plan,const detail::SynthState& state,
        bool sampled) noexcept {
    if(emitInstrumentControl(layer,event,plan))return;
    if((!performanceMidi_&&!instruments_)||event.wave||event.transpose)return;
    const bool tracked=event.midi?event.id<plan.wireNoteCount&&(noteOn(*event.midi)||noteOff(*event.midi)):!event.control;
    if(event.silent&&!(tracked&&event.midi&&noteOff(*event.midi)))return;
    eventMidi(event,plan,channelId(plan,state,event.channel),state,[&](music::MidiMessage message){
        if(permitOutputNote(message))sendPerformanceMidi(layer,message,false,tracked?event.id:SIZE_MAX,sampled);
    });
}
void Renderer::observePerformanceMidi(bool counting,double bpm,double sharedTempo,const TriggerState* control) noexcept {
    PerformanceMidiClock clock;
    if((!counting&&(running_||childCount_))||(counting&&control)){
        auto meterClock=meterSource(control);
        if(!running_||counting){
            const auto& child=control?*control:children_[childOrder_.front()];
            meterClock={child.plan,child.frame,child.meterEpoch};
            bpm=sharedTempo>0&&!child.plan->settings.fixedClock()?sharedTempo:
                child.followsTempo&&!child.plan->settings.fixedClock()?bpm:
                child.plan->tempoPoints[child.clock.tempo].bpm;
        }
        const auto& meters=meterClock.plan->meterPoints;
        const auto frame=meterClock.frame;
        const auto after=std::upper_bound(meters.begin(),meters.end(),frame,
            [](auto at,const auto& point){return at<point.first;});
        const auto& meter=(after==meters.begin()?meters.front():*std::prev(after)).second;
        clock={bpm,meter.beats,meter.denominator};
    }else if(counting&&plan_->settings.captureCountIn){
        clock=countInMidiClock_;
    }else if(!counting){
        const auto tail=std::find_if(continuedScores_.begin(),continuedScores_.end(),[](const auto& score){return score.plan;});
        if(tail!=continuedScores_.end()){
            const auto& meter=tail->plan->meter.events().back();
            clock={tail->plan->tempoPoints[tail->clock.tempo].bpm,meter.beats,meter.denominator};
        }else if(const auto style=std::find_if(styles_.begin(),styles_.end(),[](const auto& state){return state.retired;});
                 style!=styles_.end()){
            const auto& owner=*style->retiredOwner;
            const auto& meter=owner.meter.at(owner.tempo.ticks(style->retiredFrame/owner.sampleRate));
            clock={owner.tempoPoints[style->retiredClock.tempo].bpm,meter.beats,meter.denominator};
        }
    }
    if(clock!=performanceMidiClock_){
        performanceMidiClock_=clock;
        performanceMidi_->clock(performanceMidiSource_,performanceMidiBase_+outputOffset_,clock);
    }
}
void Renderer::rememberWire(std::size_t id,music::MidiMessage message) noexcept {
    auto& held=current_->wireNotes[id];
    if(held.pass!=wirePass_){
        held.slot=activeWireCount_;
        current_->activeWireNotes[activeWireCount_++]=id;
    }
    held.pass=wirePass_;held.pchannel=message.channel;held.pitch=message.data1;
}
void Renderer::forgetWire(std::size_t id) noexcept {
    auto& held=current_->wireNotes[id];
    if(held.pass!=wirePass_)return;
    const auto last=current_->activeWireNotes[--activeWireCount_];
    current_->activeWireNotes[held.slot]=last;
    current_->wireNotes[last].slot=held.slot;
    held.pass=0;
}
void Renderer::wire(const Event& e,bool sampled) noexcept {
    if(emitInstrumentControl(rootMidiLayer_,e,*plan_))return;
    if((!sink_&&!performanceMidi_&&!instruments_)||e.wave||e.transpose)return;
    const bool tracked=e.source.pchannel!=music::mutedChannel&&e.id<current_->wireNotes.size()&&
        (e.midi?noteOn(*e.midi)||noteOff(*e.midi):!e.control);
    if(tracked){
        auto& held=current_->wireNotes[e.id];
        const bool releasing=e.midi?noteOff(*e.midi):!e.on;
        if(releasing){
            if(held.pass==wirePass_){
                const auto status=static_cast<std::uint8_t>(e.midi?e.midi->status:0x80);
                sendMidi({held.pchannel,status,held.pitch,e.midi?e.midi->data2:e.note.releaseVelocity},false,e.id);
                forgetWire(e.id);
            }
            return;
        }
    }
    if(e.silent)return;
    eventMidi(e,*plan_,channelId(*plan_,state_,e.channel),state_,[this,&e,tracked,sampled](music::MidiMessage message){
        if(!permitOutputNote(message))return;
        if(tracked&&noteOn(message))rememberWire(e.id,message);
        sendMidi(message,false,tracked?e.id:SIZE_MAX,true,sampled);
    });
}
void Renderer::chaseWire(bool capture) noexcept {
    chaseNeeded_=false;
    chaseInstrumentAutomation(*plan_,frame_);
    if(!sink_&&!performanceMidi_&&!instruments_)return;
    chaseMidiState(*plan_,state_,[this,capture](music::MidiMessage message,bool initialization,std::size_t note,bool sampled){
        if(!permitOutputNote(message))return;
        sendMidi(message,initialization,note,capture,sampled);
        if(capture&&message.noteExpression)chaseNoteExpression(rootMidiLayer_,*plan_,note,frame_,clock_.wallFrame);
        if(note>=current_->wireNotes.size())return;
        if(noteOn(message))rememberWire(note,message);
        else if(noteOff(message))forgetWire(note);
    });
}
bool Renderer::permitOutputNote(music::MidiMessage message) noexcept {
    if(!outputStatus_||!noteOn(message))return true;
    outputStatus_->observe(message.channel);
    return !outputStatus_->blocked(message.channel);
}
void Renderer::applyOutputMutes(std::span<const std::uint32_t> channels) noexcept {
    if(channels.empty())return;
    // Terminate the exact wire notes before clearing the channel's pedal and
    // residual sound. Capture releases all layers of the same PChannel.
    for(std::size_t i=0;i<activeWireCount_;){
        const auto id=current_->activeWireNotes[i];
        const auto& note=current_->wireNotes[id];
        if(!outputStatus_->blocked(note.pchannel)){++i;continue;}
        if(sink_)sink_->send({note.pchannel,0x80,note.pitch,0},0);
        forgetWire(id);
    }
    for(auto& score:continuedScores_)if(score.plan){
        for(std::size_t i=0;i<score.noteCount;){
            const auto& note=score.notes[i].second;
            if(!outputStatus_->blocked(note.pchannel)){++i;continue;}
            if(sink_)sink_->send({note.pchannel,0x80,note.pitch,0},0);
            score.notes[i]=score.notes[--score.noteCount];
        }
    }
    if(transitionPickup_.event!=SIZE_MAX){
        auto& pickup=transitionPickup_;
        for(std::size_t i=0;i<pickup.wireCount;){
            auto& notes=queued_->activeWireNotes;
            const auto& note=queued_->wireNotes[notes[i]];
            if(!outputStatus_->blocked(note.pchannel)){++i;continue;}
            notes[i]=notes[--pickup.wireCount];
            queued_->wireNotes[notes[i]].slot=i;
        }
    }
    for(auto& key:liveKeys_)if(key.active&&outputStatus_->blocked(key.channel))key.active=false;
    for(const auto channel:channels){
        if(sink_)sink_->muteChannel(channel,0);
        if(performanceMidi_&&performanceMidiSource_==0)performanceMidi_->muteChannel(performanceMidiBase_,channel);
    }
}
void Renderer::clearLive() noexcept {
    if(instruments_)instruments_->reset({performanceMidiSource_,InstrumentRack::liveLayer},performanceMidiBase_+outputOffset_);
    live_={};liveKeys_={};liveChannels_.fill(UINT32_MAX);monitorTick_=INT64_MIN;
}
void Renderer::syncLiveChannels() noexcept {
    for(std::size_t i=0;i<liveChannels_.size();++i)if(liveChannels_[i]!=UINT32_MAX){const auto at=std::find(plan_->channels.begin(),plan_->channels.end(),liveChannels_[i]);live_.channels[i]=at==plan_->channels.end()?detail::Channel{}:monitorDefaults_.channels[static_cast<std::size_t>(at-plan_->channels.begin())];const auto& c=live_.channels[i];for(auto& v:live_.voices)if(v.active&&v.channel==i){v.step=v.baseStep*c.bend;if(!c.sustain&&!v.keyDown)releaseVoice(v);}}
}
void Renderer::chaseMonitor(std::int64_t frame,std::uint64_t patternLoop) noexcept {
    if(!plan_)return;
    monitorFrame_=std::clamp(frame,std::int64_t(0),plan_->length);
    const auto& checkpoint=checkpointAt(*plan_,monitorFrame_,patternLoop);
    monitorDefaults_.voices={};monitorDefaults_.channels=checkpoint.state.channels;
    for(auto i=checkpoint.event;i<plan_->events.size()&&plan_->events[i].frame<=monitorFrame_;++i){
        const auto& e=plan_->events[i];
        if((e.control||e.transpose||(e.midi&&e.midi->status!=0x80&&e.midi->status!=0x90))&&
            includesLoopVariation(*plan_,e.loopVariation,patternLoop))dispatch(monitorDefaults_,*plan_,e);
    }
    syncLiveChannels();
}
void Renderer::mirrorLive(const Event& e) noexcept {
    if(e.silent||!(e.control||e.transpose||(e.midi&&e.midi->status!=0x80&&e.midi->status!=0x90)))return;monitorDefaults_.channels[e.channel]=state_.channels[e.channel];const auto pchannel=channelId(*plan_,state_,e.channel);const auto at=std::find(liveChannels_.begin(),liveChannels_.end(),pchannel);if(at==liveChannels_.end())return;auto copy=e;copy.channel=static_cast<std::uint16_t>(at-liveChannels_.begin());dispatch(live_,*plan_,copy);
}
void Renderer::liveMessage(music::MidiMessage m) noexcept {
    auto mapped=std::find(liveChannels_.begin(),liveChannels_.end(),m.channel);
    if(mapped==liveChannels_.end()){mapped=std::find(liveChannels_.begin(),liveChannels_.end(),UINT32_MAX);if(mapped==liveChannels_.end()){monitorDrops_.fetch_add(1,std::memory_order_relaxed);return;}*mapped=m.channel;const auto source=std::find(plan_->channels.begin(),plan_->channels.end(),m.channel);live_.channels[static_cast<std::size_t>(mapped-liveChannels_.begin())]=source==plan_->channels.end()?detail::Channel{}:monitorDefaults_.channels[static_cast<std::size_t>(source-plan_->channels.begin())];}
    Event event{};event.channel=static_cast<std::uint16_t>(mapped-liveChannels_.begin());event.frame=running_?frame_:monitorFrame_;event.note.channel=m.channel;
    if(m.status==0x90&&m.data2){auto key=std::find_if(liveKeys_.begin(),liveKeys_.end(),[](const auto& k){return !k.active;});if(key==liveKeys_.end()){monitorDrops_.fetch_add(1,std::memory_order_relaxed);clearLive();return;}*key={true,m.channel,m.data1,++liveId_};const auto pitch=int(m.data1)+live_.channels[event.channel].transpose;if(pitch<0||pitch>127)return;event.on=true;event.id=key->id;event.note.pitch=static_cast<std::uint8_t>(pitch);event.note.velocity=m.data2;}
    else if(m.status==0x80||(m.status==0x90&&!m.data2)){LiveKey* key=nullptr;for(auto& k:liveKeys_)if(k.active&&k.channel==m.channel&&k.pitch==m.data1&&(!key||k.id<key->id))key=&k;if(!key)return;event.id=key->id;key->active=false;}
    else event.midi=m;
    const auto sampled=dispatch(live_,*plan_,event);
    if(instruments_&&instruments_->assigned(m.channel)){
        if(event.on){
            m.data1=event.note.pitch;
            m.instrumentProgram=live_.channels[event.channel].instrumentProgram;
        }
        const PerformanceMidiSource source{performanceMidiSource_,InstrumentRack::liveLayer};
        const auto frame=performanceMidiBase_+outputOffset_;
        const auto id=event.midi?SIZE_MAX:event.id;
        if(sampled)instruments_->sampledNote(source,frame,m,id);
        else instruments_->message(source,frame,m,false,id);
    }
}

void Renderer::render(float* left,float* right,int count,std::span<const LiveMidi> input,LaunchBoundaries* observe,const LaunchBoundaries* follow,RenderTiming timing) noexcept {
    if(count<=0)return;outputOffset_=0;
    invalidateSecondaries_=false;
    const auto outputBase=timing.outputFrameBase==UINT64_MAX?scriptOutputFrames_:timing.outputFrameBase;
    performanceMidi_=timing.performanceMidi;
    instruments_=timing.instruments;
    outputStatus_=timing.outputStatus;
    performanceMidiBase_=outputBase;
    performanceMidiSource_=timing.performanceSource;
    if(outputStatus_)applyOutputMutes(timing.mutedOutputChannels);
    if(!performanceMidi_)performanceMidiClock_={};
    const bool wasRunning=running_;
    if(observe)*observe={};
    auto* range=timing.range;
    if(range)range->beginOffset=range->endOffset=-1;
    // The previous trace has been consumed by the SecondaryBank. A single
    // block may cross more than one short cue, so retain every traced owner.
    for(std::size_t i=0;i<blockTraceCount_;++i)blockTrace_[i]->inBlockTrace.store(false,std::memory_order_release);
    blockTraceCount_=0;
    primaryQueueVisible_=primaryQueueWrite_.load(std::memory_order_acquire);
    if(midiChase_.exchange(false,std::memory_order_acq_rel)){resetMidi();chaseNeeded_=true;++wirePass_;}
    if(livePanic_.exchange(false,std::memory_order_acq_rel))clearLive();
    std::array<std::uint64_t,2> stoppedLaunches;
    for(std::size_t i=0;i<stoppedLaunches.size();++i)
        stoppedLaunches[i]=stopLaunchRequests_[i].exchange(0,std::memory_order_acq_rel);
    if(const auto* publication=pending_.exchange(nullptr,std::memory_order_acq_rel)) {
        if(publication->launch?!publication->launch->followPrimary:!publication->preserve)
            primaryQueueDiscardBefore_=std::max<std::uint64_t>(primaryQueueDiscardBefore_,publication->generation);
        if(publication->launch){
            clearTransitionPickup();
            queued_=publication;
            queuedForMarker_=publication->launch->preferSourceMarker&&nextPlayMarkerDelay().has_value();
            queuedOutputDeadline_=publication->launch->earliestOutputFrame;
            if(queuedOutputDeadline_&&publication->launch->transitionPickups){
                const auto lead=static_cast<std::uint64_t>(-publication->plan.pickupStart);
                queuedOutputDeadline_=std::max(queuedOutputDeadline_,outputBase+lead);
            }
            alignedLaunch_.reset();
            if(!publication->launch->followPrimary){boundary_=INT64_MAX;boundaryMode_=StopMode::immediate;stopFollowers_=false;}
            seen_=std::max(seen_,publication->generation);
            acknowledge();
            launchResult(publication->launch->token,LaunchPhase::waiting);
        }else{
            if(plan_&&countIn_==0)alignTransport(observe);
            const auto tick=plan_?std::clamp(plan_->tempo.ticks(frame_/plan_->sampleRate),music::Tick(0),plan_->musicalLength):0;
            const auto remainingBeats=static_cast<double>(countIn_)/countBeat_,elapsedBeats=static_cast<double>(countElapsed_)/countBeat_;
            bool resume=publication->preserve&&running_;const auto oldBoundary=boundaryMode_;
            const bool resumingPickup=pickupEvent_!=SIZE_MAX;
            const auto pickupSeconds=plan_?static_cast<double>(pickupFrame_)/plan_->sampleRate:0;
            const bool hadLyric=activeLyric_!=0;
            const auto* nextPlan=&publication->plan;
            const auto* nextPathOwner=nextPlan;
            auto nextFrame=publication->preserve&&plan_?relocate(*plan_,*nextPlan,frame_):0;
            // Recompiling the musical tempo must not move a physical deadline.
            // Active physical children retain their actual played position;
            // reconstructing them from the new tempo map loses tempo history.
            const bool keepPhysical=resume&&plan_->sampleRate==nextPlan->sampleRate&&!countIn_&&
                (!plan_->wallTriggers.empty()||!nextPlan->wallTriggers.empty()||
                    std::any_of(childOrder_.begin(),childOrder_.begin()+childCount_,[&](auto slot){return children_[slot].physicalOrigin;}));
            const auto physicalFrame=keepPhysical?std::optional(clock_.wallFrame):std::nullopt;
            if(publication->preserve&&plan_&&plan_->referenceIndex){
                const auto& origin=fromBridge_?*current_->bridge:fromLoopPlan_?*current_->loopPlan:current_->plan;
                originFrame_=relocate(origin,*nextPlan,originFrame_);
                const auto& targets=nextPlan->referencePlans;
                const auto target=std::find_if(targets.begin(),targets.end(),[&](const auto& candidate){
                    return !plan_->sourceKey.empty()&&candidate->sourceKey==plan_->sourceKey;
                });
                if(resume&&target!=targets.end()){nextPlan=target->get();nextFrame=relocate(*plan_,*nextPlan,frame_);}
                else {resume=false;nextFrame=originFrame_;}
                if(resume&&audioPathOwner_->referenceIndex){
                    const auto owner=std::find_if(targets.begin(),targets.end(),[&](const auto& candidate){
                        return !audioPathOwner_->sourceKey.empty()&&candidate->sourceKey==audioPathOwner_->sourceKey;
                    });
                    if(owner!=targets.end())nextPathOwner=owner->get();
                }
            }
            if(!publication->preserve||bridgePlaying_)cancelLaunch();
            else clearTransitionPickup();
            bool keepRetainedChildren=false;
            if(resume&&plan_->sampleRate==nextPlan->sampleRate){
                if(!countIn_)continueWaves(*current_,*plan_,state_,clock_,frame_,audioPathOwner_->audioPath.get(),scriptInstance_,false);
                for(std::size_t i=0;i<childCount_;++i){
                    auto& child=children_[childOrder_[i]];
                    if(child.publication==current_){
                        if(keepPhysical&&child.physicalOrigin){
                            if(child.retainedPath==SIZE_MAX)
                                child.retainedPath=holdContinuedPath(*child.publication,pathMixer(*child.publication,child.audioPath));
                            keepRetainedChildren=true;
                        }else{
                            continueChildWaves(child,false);
                            child.plan=nullptr;
                        }
                    }else keepRetainedChildren=true;
                }
                compactTriggers();
            }else stopContinuations({},true);
            const auto* previous=current_;
            resetMidi();clearLive();current_=publication;fromBridge_=fromLoopPlan_=false;plan_=nextPlan;audioPathOwner_=nextPathOwner;
            seek(nextFrame,keepRetainedChildren,nullptr,false,physicalFrame,resume?loops_:0);
            if(physicalFrame&&previous){
                std::size_t kept=0;
                for(std::size_t i=0;i<previous->pendingReferenceCount;++i){
                    const auto& pending=previous->pendingReferences[i];
                    if(pending.parent!=SIZE_MAX){previous->pendingReferences[kept++]=pending;continue;}
                    const auto& trigger=*pending.trigger;
                    if(!trigger.clockTime||trigger.sourceIndex>=plan_->triggerBySource.size())continue;
                    const auto index=plan_->triggerBySource[trigger.sourceIndex];
                    if(index!=SIZE_MAX&&plan_->triggers[index].clockTime)queueReference(plan_->triggers[index],SIZE_MAX);
                }
                previous->pendingReferenceCount=kept;
            }
            if(resume&&resumingPickup&&nextFrame==0&&nextPlan->pickupStart<0){
                const auto frame=pickupSeconds*nextPlan->sampleRate;
                pickupFrame_=frame<=static_cast<double>(nextPlan->pickupStart)?nextPlan->pickupStart:std::llround(frame);
                const auto& checkpoints=nextPlan->pickupCheckpoints;
                const auto next=std::lower_bound(checkpoints.begin(),checkpoints.end(),pickupFrame_,
                    [](const auto& checkpoint,auto f){return checkpoint.frame<f;});
                const auto& checkpoint=next==checkpoints.begin()?checkpoints.front():*std::prev(next);
                state_=checkpoint.state;
                pickupEvent_=checkpoint.event;
                auto at=checkpoint.frame;
                const auto& events=nextPlan->pickupEvents;
                while(pickupEvent_<events.size()&&events[pickupEvent_].frame<pickupFrame_){
                    const auto& event=events[pickupEvent_++];
                    advance(state_,*nextPlan,event.frame-at);
                    at=event.frame;
                    dispatch(state_,*nextPlan,event,0,{nextPlan,0});
                }
                advance(state_,*nextPlan,pickupFrame_-at);
            }
            if(keepRetainedChildren&&frame_<plan_->length)restoreTriggers(*plan_,0,frame_,SIZE_MAX,!physicalFrame);
            chaseNeeded_=true;
            if(continuedWaveCount_)for(auto& voice:state_.voices)
                if(voice.active&&voice.wave!=SIZE_MAX&&waveContinues(*plan_,plan_->waves[voice.wave],scriptInstance_))voice.active=false;
            running_=resume&&frame_<plan_->length;countIn_=0;click_.remaining=0;
            if(running_)transportRate(plan_->sampleRate);
            if(running_)scriptCursor_=scriptAt(*plan_,frame_,true);
            else discardScriptCalls();
            if(running_&&hadLyric)activeLyric_=static_cast<std::uint32_t>(lyric_);
            if(running_&&remainingBeats>0&&plan_->settings.countInBars) {
                prepareCountInBeat(tick);
                const auto countFrames=[&](double beats){return static_cast<std::int64_t>(std::llround(std::min(beats*countBeat_,static_cast<double>(INT64_MAX/4))));};
                countIn_=countFrames(remainingBeats);countElapsed_=countFrames(elapsedBeats);
            }
            loopEligible_=frame_<plan_->loopEnd;
            if(!publication->preserve)loops_=0;
            if(!running_){state_={};clearTriggers(true);}
            boundary_=INT64_MAX;boundaryMode_=StopMode::immediate;
            if(running_&&oldBoundary!=StopMode::immediate)scheduleBoundary(oldBoundary);
            else stopFollowers_=false;
            publishedRate_.store(plan_->sampleRate,std::memory_order_relaxed);
            // The new plan must be retained before its generation becomes reclaimable.
            seen_=std::max(seen_,publication->generation);
            acknowledge();
            adopted_.store(publication->generation,std::memory_order_release);
        }
    }
    if(primaryQueueDiscardBefore_)discardPrimaryQueue(primaryQueueDiscardBefore_);
    if(!plan_){
        if(left)std::fill_n(left,count,0);if(right)std::fill_n(right,count,0);
        std::fill(timing.outputTempo.begin(),timing.outputTempo.end(),0);
        std::fill(timing.outputParameters.begin(),timing.outputParameters.end(),PerformanceParameters{});
        performanceMidi_=nullptr;instruments_=nullptr;
        return;
    }
    adoptControls();
    const auto start=requestedStart_.exchange(noStart,std::memory_order_acq_rel);
    if(start!=noStart) {
        discardScriptCalls();
        stopContinuations({},true);
        scriptInstance_=++scriptSerial_;
        cancelLaunch();
        primaryQueueVisible_=primaryQueueWrite_.load(std::memory_order_acquire);
        discardPrimaryQueue();
        if(plan_!=&current_->plan){clearLive();plan_=&current_->plan;fromBridge_=fromLoopPlan_=false;}
        audioPathOwner_=plan_;
        boundaryMode_=StopMode::immediate;
        resetMidi();rootMidiLayer_=0;seek(start==preparedStart?0:start);chaseNeeded_=true;running_=frame_<plan_->length;loops_=0;boundary_=INT64_MAX;click_.remaining=0;countIn_=0;countElapsed_=0;
        if(running_&&start==preparedStart&&plan_->pickupStart<0){
            pickupFrame_=plan_->pickupStart;
            pickupEvent_=0;
        }
        stopFollowers_=false;
        beginTransport();
        if(!running_){state_={};clearTriggers(true);}
        loopEligible_=frame_<plan_->loopEnd;
        startCountIn();
    }
    const auto stop=stopRequest_.exchange(0,std::memory_order_acq_rel);
    if(stop){
        cancelLaunch();
        primaryQueueVisible_=primaryQueueWrite_.load(std::memory_order_acquire);
        discardPrimaryQueue();
        clearPrimaryReferences();
        auto mode=static_cast<StopMode>(stop&~stopFollowersFlag);
        stopFollowers_=(stop&stopFollowersFlag)!=0;
        if(mode==StopMode::configured)mode=plan_->settings.boundaryStop;
        if(mode==StopMode::immediate||mode==StopMode::panic||countIn_||pickupEvent_!=SIZE_MAX){
            if(mode==StopMode::immediate&&running_&&countIn_>0)
                cancelledCountInRemaining_=static_cast<double>(countIn_)/plan_->sampleRate;
            discardScriptCalls();
            stopTransport(observe,mode==StopMode::panic);
        }else if(running_)scheduleBoundary(mode);
        else if(stopFollowers_||continuedWaveCount_||continuedPathCount_||
            std::any_of(continuedScores_.begin(),continuedScores_.end(),[](const auto& score){return score.plan;})||
            std::any_of(styles_.begin(),styles_.end(),[](const auto& style){return style.retired;}))stopTransport(observe);
    }
    for(const auto token:stoppedLaunches)if(token){
        stopContinuations(token);
        for(std::size_t i=0;i<childCount_;++i){
            auto& child=children_[childOrder_[i]];
            if(child.publication!=current_&&child.publication->launch&&child.publication->launch->token==token)child.plan=nullptr;
        }
        compactTriggers(true);
        if(queued_&&queued_->launch->token==token){
            clearTransitionPickup();
            launchResult(token,LaunchPhase::cancelled);
            queued_=nullptr;
            acknowledge();
        }
        if(current_->launch&&current_->launch->token==token&&!plan_->referenceIndex){
            discardScriptCalls();
            const bool cancellingBridge=bridgePlaying_;
            if(cancellingBridge)cancelLaunch();
            // An independently composed Ending keeps the source's authored
            // marker deadline even when Script Stop cuts the source score.
            const auto markerDelay=queued_&&queued_->launch->retainMarkerAfterSourceStop
                ?nextPlayMarkerDelay():std::nullopt;
            // A stopped Script Segment sends no more input to its AudioPath.
            // Let effects from its body decay after the score clock stops.
            allOff(false,false,false,!cancellingBridge);
            if(markerDelay&&*markerDelay<=UINT64_MAX-outputBase){
                queuedOutputDeadline_=outputBase+*markerDelay;
                if(!queuedOutputDeadline_)beginLaunch(true);
            }
        }
    }
    int externalOffset=-1;
    const bool tracedPrimary=follow&&follow->hasPrimaryTrace;
    if(queued_){
        const auto& launch=*queued_->launch;
        if(launch.scriptPosition){
            if(!tracedPrimary)cancelLaunch();
        }else if(launch.alignment){
            if((!launch.followPrimary&&!running_)||(launch.followPrimary&&follow&&!tracedPrimary&&!follow->clock))cancelLaunch();
        }
        else if(launch.boundary==LaunchBoundary::playMarker&&!launch.followPrimary&&!running_&&!queuedOutputDeadline_)cancelLaunch();
        else if(!queuedForMarker_&&(launch.boundary==LaunchBoundary::immediate||(!launch.followPrimary&&!running_))){
            if(outputBase>=queuedOutputDeadline_)beginLaunch(true);
        }
        else if(launch.followPrimary&&follow&&!tracedPrimary){
            if(!follow->clock)cancelLaunch();
            else if(launch.boundary==LaunchBoundary::playMarker){
                externalOffset=follow->marker;
                if(externalOffset<0&&follow->end>=0)cancelLaunch();
            }
            else{
                externalOffset=launch.boundary==LaunchBoundary::beat?follow->beat:launch.boundary==LaunchBoundary::measure?follow->measure:
                    launch.boundary==LaunchBoundary::grid?follow->grid:follow->end;
                if(externalOffset<0)externalOffset=follow->end;
            }
        }
    }
    if(!running_&&!queued_&&nextPrimaryCue()){
        if(transportEnded_)consumePrimaryCue();
        else discardPrimaryQueue();
    }
    if(observe)observe->clock=running_&&pickupFrame_>=0;
    const auto monitorTick=std::clamp(requestedMonitorTick_.load(std::memory_order_acquire),music::Tick(0),plan_->musicalLength);
    if(!running_&&monitorTick_!=monitorTick){chaseMonitor(plan_->tempo.sample(monitorTick,plan_->sampleRate));monitorTick_=monitorTick;}
    if(running_){monitorFrame_=frame_;if(!countIn_)monitorDefaults_.channels=state_.channels;}
    std::size_t incoming=0;std::uint64_t sampledFrames=0,dlsFrames=0,waveFrames=0,controlFrames=0,streamMisses=0;
    double effectiveTempo=plan_->tempoPoints[clock_.tempo].bpm;
    double tempoSpeed=plan_->clockSpeed;
    double lastPrimaryTempo=0;
    bool controlling=false;
    scriptOutputFrames_=outputBase+static_cast<std::uint64_t>(count);
    for(int outputFrame=0;outputFrame<count;++outputFrame) {
        outputOffset_=outputFrame;
        if(range){
            if(!plan_->referenceIndex&&!current_->launch&&running_)range->position=frame_;
            if(range->beginOffset<0&&range->position>=range->begin)range->beginOffset=outputFrame;
            if(range->position>=range->end){range->endOffset=outputFrame;break;}
        }
        if(follow&&follow->stopFollowers==outputFrame){
            cancelLaunch();
            discardScriptCalls();
            stopTransport(nullptr);
        }
        if(queued_){
            const auto& launch=*queued_->launch;
            if(!launch.scriptPosition&&outputBase+outputFrame>=queuedOutputDeadline_&&
                (externalOffset==outputFrame||(!queuedForMarker_&&!launch.alignment&&launch.boundary==LaunchBoundary::immediate)||
                 (!launch.followPrimary&&!running_&&queuedOutputDeadline_)))
                beginLaunch(true);
        }
        if(bridgePlaying_&&running_&&frame_>=plan_->length)beginLaunch(false);
        const auto index=static_cast<std::size_t>(outputFrame);
        const TriggerState* controller=nullptr;
        const detail::Trigger* endPrimary=nullptr;
        PerformanceParameters parameters=index<timing.inputParameters.size()?timing.inputParameters[index]:PerformanceParameters{};
        if(queued_&&queued_->launch->scriptPosition){
            const auto& position=*queued_->launch->scriptPosition;
            const auto& clock=parameters.transport;
            if(!clock.plan||clock.instance!=position.instance||clock.loop!=position.loop||
                position.tick>=clock.plan->musicalLength)cancelLaunch();
            else if(clock.frame>=clock.plan->tempo.sample(position.tick,clock.plan->sampleRate))beginLaunch(true);
        }
        TransportEdges edges;
        if(follow&&running_&&parameters.invalidateSecondaries){
            invalidateContinuations();
            invalidateScore();
            invalidateFollowerScores();
        }
        if(tracedPrimary){
            if(follow->localStop==outputFrame){
                cancelLaunch();
                if(running_)scheduleBoundary(follow->localStopMode);
            }
            if(queued_&&queued_->launch->followPrimary&&
                (queued_->launch->alignment||queued_->launch->boundary!=LaunchBoundary::immediate)){
                const auto& launch=*queued_->launch;
                const auto& host=parameters.edges;
                const bool ready=outputBase+outputFrame>=launch.earliestOutputFrame;
                if(launch.alignment){
                    if(host.clock){if(ready)advanceAlignedLaunch(parameters.transport);}
                    else cancelLaunch();
                }else{
                    const auto boundary=launch.boundary;
                    const bool due=(boundary==LaunchBoundary::grid&&host.grid)||(boundary==LaunchBoundary::beat&&host.beat)||
                        (boundary==LaunchBoundary::measure&&host.measure)||(boundary==LaunchBoundary::playMarker&&host.marker)||
                        (boundary==LaunchBoundary::end&&host.end);
                    if(ready&&(due||(rhythmic(boundary)&&host.end&&!host.clock)))beginLaunch(true);
                    else if(!host.clock)cancelLaunch();
                }
            }
        }else if(queued_&&queued_->launch->alignment&&queued_->launch->followPrimary){
            if(!parameters.transport.plan&&follow&&follow->end>=0&&outputFrame>=follow->end)cancelLaunch();
            else if(outputBase+outputFrame>=queued_->launch->earliestOutputFrame)advanceAlignedLaunch(parameters.transport);
        }
        const bool counting=running_&&countIn_>0;
        if(counting){
            if(countElapsed_%countBeat_==0)
                startClick(click_,*plan_,(countElapsed_/countBeat_)%countBeatsPerBar_==0,true);
            --countIn_;++countElapsed_;
        }
        const bool pickingUp=running_&&pickupFrame_<0;
        const bool waitingForScore=counting||pickingUp;
        if(running_&&!counting&&pickupEvent_!=SIZE_MAX){
            if(chaseNeeded_)chaseWire();
            const auto& pickups=plan_->pickupEvents;
            while(pickupEvent_<pickups.size()&&pickups[pickupEvent_].frame<=pickupFrame_){
                const auto& event=pickups[pickupEvent_++];
                // Resolve instruments against the Band at body start. The
                // same synth and MIDI note IDs carry held notes across zero.
                dispatch(state_,*plan_,event,0,{plan_,0});
                mirrorLive(event);wire(event);
            }
        }
        if(childCount_){
            for(std::size_t i=0;i<childCount_;++i){
                const auto slot=childOrder_[i];
                if(!waitingForScore||children_[slot].publication->controlSlot!=SIZE_MAX)alignTrigger(slot);
            }
            compactTriggers();
        }
        if(running_&&!waitingForScore) {
            if(observe)observe->clock=true;
            const bool atEnd=frame_>=primaryEndFrame()&&frame_<boundary_&&!willLoop();
            if(atEnd){
                edges.end=true;
                if(observe&&observe->end<0)observe->end=outputFrame;
                if(queued_&&!queued_->launch->followPrimary){
                    if(queued_->launch->alignment||queued_->launch->boundary==LaunchBoundary::playMarker)cancelLaunch();
                    else if(outputBase+outputFrame>=queuedOutputDeadline_)beginLaunch(true);
                }
                if(running_&&frame_>=plan_->length){
                    if(nextPrimaryCue()&&boundaryMode_!=StopMode::end)consumePrimaryCue();
                    else {
                        endPrimary=dispatchEndReferences();
                        if(!endPrimary)endPrimary=takePrimaryReference();
                    }
                }
            }
            if(!endPrimary)alignTransport(observe);
            if(running_&&!endPrimary) {
                if(marker_<plan_->playMarkers.size()&&plan_->playMarkers[marker_]<=frame_){
                    ++marker_;
                    edges.marker=true;
                    if(observe&&observe->marker<0)observe->marker=outputFrame;
                    if(queued_&&!queued_->launch->followPrimary){
                        if(queued_->launch->boundary==LaunchBoundary::playMarker)beginLaunch(true);
                        else if(queuedForMarker_){
                            if(outputBase+outputFrame>=queuedOutputDeadline_)beginLaunch(true);
                            else queuedForMarker_=nextPlayMarkerDelay().has_value();
                        }
                    }
                }
            }
        }
        if(!waitingForScore){
            bool replacing=dispatchReferences(parameters,endPrimary);
            controller=activeControl();
            if(running_&&queued_&&queued_->launch->alignment&&!queued_->launch->followPrimary&&
                advanceAlignedLaunch(transportClock(controller))){
                replacing=true;
                dispatchReferences(parameters);
                controller=activeControl();
            }
            if(running_){
                const auto boundary=queued_&&!queued_->launch->followPrimary
                    ?(queuedForMarker_?LaunchBoundary::playMarker:queued_->launch->boundary):LaunchBoundary::immediate;
                const bool trace=index<timing.outputParameters.size();
                auto pulses=transportPulses(controller,observe||trace||boundary==LaunchBoundary::grid||boundaryMode_==StopMode::grid);
                if(frame_>stopAfterFrame_&&((boundaryMode_==StopMode::beat&&pulses.beat)||
                    (boundaryMode_==StopMode::measure&&pulses.measure)||(boundaryMode_==StopMode::grid&&pulses.grid))){
                    stopTransport(observe);controller=nullptr;
                }else{
                    edges.grid=pulses.grid;edges.beat=pulses.beat;edges.measure=pulses.measure;
                    if(observe){
                        if(pulses.grid&&observe->grid<0)observe->grid=outputFrame;
                        if(pulses.beat&&observe->beat<0)observe->beat=outputFrame;
                        if(pulses.measure&&observe->measure<0)observe->measure=outputFrame;
                    }
                    const bool transitionDue=(boundary==LaunchBoundary::grid&&pulses.grid)||
                        (boundary==LaunchBoundary::beat&&pulses.beat)||(boundary==LaunchBoundary::measure&&pulses.measure);
                    if(transitionDue&&outputBase+outputFrame>=queuedOutputDeadline_){
                        beginLaunch(true);
                        replacing|=dispatchReferences(parameters);
                        controller=activeControl();
                        pulses=transportPulses(controller,trace);
                        edges.grid|=pulses.grid;edges.beat|=pulses.beat;edges.measure|=pulses.measure;
                    }
                }
            }
            if(controlMask_){
                edges.clock=running_;
                const auto clock=running_?transportClock(controller):TransportClock{};
                if(updateControls(outputBase+outputFrame,edges,clock)){
                    replacing|=dispatchReferences(parameters);
                    controller=activeControl();
                    if(running_){
                        const auto pulses=transportPulses(controller,index<timing.outputParameters.size());
                        edges.grid|=pulses.grid;edges.beat|=pulses.beat;edges.measure|=pulses.measure;
                    }
                }
            }
            if(running_&&frame_<plan_->length&&plan_->settings.metronome&&edges.beat)startClick(click_,*plan_,edges.measure);
            if(controller&&!parameters.control){
                parameters.control=controller->plan;
                parameters.controlFrame=controller->frame;
                parameters.controlEpoch=controller->meterEpoch;
            }
            if(!parameters.primary&&(controller||((running_||childCount_)&&(!plan_->chordLanes.empty()||!plan_->commandLanes.empty()||
                plan_->controlMeterStart!=INT64_MAX)))){
                parameters.primary=plan_;
                parameters.primaryFrame=frame_;
            }
            if(replacing){
                if(observe){
                    observe->clock=true;
                    if(observe->end==outputFrame)observe->end=-1;
                }
                if(marker_<plan_->playMarkers.size()&&plan_->playMarkers[marker_]<=frame_){
                    ++marker_;
                    edges.marker=true;
                    if(observe&&observe->marker<0)observe->marker=outputFrame;
                }
            }
            if(running_){
                if(scriptCallsEnabled_&&plan_->hasLocalScripts){
                    const bool repeats=producer_playback_can_repeat(loopEligible_,plan_->settings.repeats,loops_);
                    dispatchScripts(*current_,*plan_,scriptCursor_,frame_,repeats?plan_->loopEnd:plan_->length,
                        scriptInstance_,loops_,outputBase+outputFrame,true);
                }
                if(!plan_->styleTracks.empty())renderStyles(*plan_,frame_,SIZE_MAX,parameters);
                chaseWaves(*plan_,state_,clock_,frame_,parameters);
                if(chaseNeeded_)chaseWire();
                while(lyric_<plan_->lyrics.size()&&plan_->lyrics[lyric_].frame<=frame_)
                    activeLyric_=static_cast<std::uint32_t>(++lyric_);
                while(const auto* e=nextPlaybackEvent(*plan_,frame_,event_,clock_)){
                    if(e->pickupAlreadyStarted&&pickupEvent_!=SIZE_MAX)continue;
                    if(e->control&&e->control->curveBegin<curveCutBefore_)continue;
                    if(const auto routed=routeEvent(*e,*plan_,state_,parameters,frame_)){
                        const auto sampled=dispatch(state_,*plan_,*routed);
                        mirrorLive(*routed);wire(*routed,sampled);
                    }else if(e->midi&&noteOff(*e->midi)&&e->id<plan_->wireNoteCount)wire(*e);
                }
                pickupEvent_=SIZE_MAX;
            }
        }
        if(waitingForScore&&controlMask_){
            edges.clock=true;
            updateControls(outputBase+outputFrame,edges,{});
            dispatchReferences(parameters,nullptr,true);
            controller=activeControl();
            if(controller){
                parameters.control=controller->plan;
                parameters.controlFrame=controller->frame;
                parameters.controlEpoch=controller->meterEpoch;
            }
        }
        controlling=controller!=nullptr;
        const auto primaryTempo=plan_->tempoPoints[clock_.tempo].bpm;
        const auto external=!tracedPrimary&&index<timing.inputTempo.size()?timing.inputTempo[index]:0;
        const bool controlHasTempo=controller&&controller->frame>=controller->plan->controlTempoStart;
        const auto controlledTempo=controlHasTempo?
            controller->plan->tempoPoints[controller->clock.tempo].bpm:primaryTempo;
        const auto manualSecondary=current_->launch&&current_->launch->followPrimary;
        const auto hostTempo=manualSecondary?parameters.transport.bpm:0;
        const auto shared=external>0?external:hostTempo>0?hostTempo:controller?controlledTempo:0;
        const bool useShared=shared>0&&!plan_->settings.fixedClock();
        effectiveTempo=useShared?shared:primaryTempo;
        tempoSpeed=plan_->clockSpeed;
        if(useShared){
            // Tempo received from another renderer already incorporates its clock settings.
            if(external>0||hostTempo>0)tempoSpeed=1;
            else if(controlHasTempo)tempoSpeed=controller->plan->clockSpeed;
        }
        for(std::size_t i=0;i<styles_.size();++i)if(styles_[i].retired)advanceRetiredStyle(i,shared);
        if(performanceMidi_)observePerformanceMidi(counting,effectiveTempo,shared,controller);
        if(childCount_){
            for(std::size_t i=0;i<childCount_;++i){
                const auto slot=childOrder_[i];auto& child=children_[slot];const auto& plan=*child.plan;
                if(waitingForScore&&child.publication->controlSlot==SIZE_MAX)continue;
                if(slot>=authoredChildCapacity)while(child.lyric<plan.lyrics.size()&&plan.lyrics[child.lyric].frame<=child.frame)
                    ++child.lyric;
                if(child.midiChase){
                    chaseNestedMidi(childMidiLayer(slot),plan,child.synth,child.frame,child.clock.wallFrame);
                    child.midiChase=false;
                }
                if(scriptCallsEnabled_&&plan.hasLocalScripts){
                    const bool repeats=producer_playback_can_repeat(child.loopEligible,plan.settings.repeats,child.loops);
                    dispatchScripts(*child.publication,plan,child.scriptCursor,child.frame,repeats?plan.loopEnd:plan.length,
                        child.scriptInstance,child.loops,outputBase+outputFrame,false);
                }
                if(!plan.styleTracks.empty())renderStyles(plan,child.frame,slot,parameters);
                chaseWaves(plan,child.synth,child.clock,child.frame,parameters,slot);
            }
        }
        if(index<timing.outputTempo.size())timing.outputTempo[index]=shared;
        if(index<timing.outputParameters.size()){
            parameters.transport=running_&&!waitingForScore?transportClock(controller,effectiveTempo):TransportClock{};
            if((!running_||waitingForScore)&&controller)parameters.transport.bpm=shared;
            parameters.invalidateSecondaries=invalidateSecondaries_;
            edges.clock=running_&&!pickingUp;
            parameters.edges=edges;
            if(parameters.control||parameters.primary||parameters.transport.plan)tracePublication(*current_);
            if(controller)tracePublication(*controller->publication);
            timing.outputParameters[index]=parameters;
        }
        invalidateSecondaries_=false;
        while(incoming<input.size()&&input[incoming].offset<=outputFrame){auto in=input[incoming++];if(music::validMidi(in.message)&&(!sink_||sink_->acceptsInput(in.generation))){
            in.outputMuted=outputStatus_&&outputStatus_->blocked(in.message.channel);
            if((in.echo||in.thru)&&noteOn(in.message)&&outputStatus_)outputStatus_->observe(in.message.channel);
            if(in.echo&&(!in.outputMuted||!noteOn(in.message)))liveMessage(in.message);
            if(sink_)sink_->input(in,std::clamp(plan_->tempo.ticks(frame_/plan_->sampleRate),music::Tick(0),plan_->musicalLength),loops_,running_&&!waitingForScore,outputFrame);
        }}
        float leftValue=0,rightValue=0;bool sampled=false,dlsSampled=false,waveSampled=false,controlSampled=false;
        const auto mix=[&](detail::SynthState& synth,const RenderPlan& musicPlan,detail::AudioPathMixer* mixer,
                const RenderPlan* sampler=nullptr,bool manualControl=false){
            const auto add=[&](std::uint32_t pchannel,float leftSample,float rightSample){
                if(outputStatus_)outputStatus_->add(pchannel,leftSample,rightSample);
                if(mixer)return mixer->add(pchannel,{leftSample,rightSample});
                leftValue+=leftSample;rightValue+=rightSample;return true;
            };
            for(auto& v:synth.voices)if(v.active) {
            const auto pchannel=outputStatus_||mixer||instruments_
                ?(&synth==&live_?liveChannels_[v.channel]:channelId(musicPlan,synth,v.channel)):0u;
            const bool blocked=outputStatus_&&outputStatus_->blocked(pchannel);
            if(blocked&&v.wave==SIZE_MAX){
                outputStatus_->observe(pchannel);
                v.active=false;continue;
            }
            const bool instrument=v.wave==SIZE_MAX&&instruments_&&
                (v.sample!=SIZE_MAX&&!v.soundFont?instruments_->overridesAuthoredInstrument(pchannel):instruments_->assigned(pchannel));
            envelope(v,musicPlan.sampleRate,1);if(!v.active)continue;
            float sampleValue=0;
            if(v.wave!=SIZE_MAX){
                const auto& ch=synth.channels[v.channel];const auto gain=v.gain*v.envelope*ch.volume*ch.expression;
                const auto misses=streamMisses;
                const auto sample=waveSample(musicPlan.waves[v.wave],v.phase,v.step,gain,ch.left,ch.right,
                                             v.wavePage,offlineWaveReads_,streamMisses);
                if(!sample)v.active=false;
                else if(!blocked&&misses==streamMisses&&add(pchannel,sample->left,sample->right)){
                    sampled=waveSampled=true;controlSampled|=manualControl;
                }
                continue;
            }
            if(v.sample!=SIZE_MAX) {
                if(v.ageFrames/musicPlan.sampleRate<v.delay)continue;
                const auto& sample=voiceSample(v,sampler?*sampler:musicPlan);
                const auto pcm=sample.pcm();
                if(looping(v,sample)&&v.phase>=sample.loopStart+sample.loopLength)v.phase=sample.loopStart+std::fmod(v.phase-sample.loopStart,sample.loopLength);
                if(v.phase>=pcm.size()){v.active=false;continue;}
                const auto index=static_cast<std::size_t>(v.phase);auto next=index+1;
                if(looping(v,sample)&&next>=sample.loopStart+sample.loopLength)next=sample.loopStart;else next=std::min(next,pcm.size()-1);
                sampleValue=pcm[index]+(pcm[next]-pcm[index])*static_cast<float>(v.phase-index);
                if(v.filter.enabled)sampleValue=v.filter.process(sampleValue);
            }else sampleValue=static_cast<float>(std::sin(v.phase*2*std::numbers::pi));
            const auto& ch=synth.channels[v.channel];
            // Keep the MIDI value available for capture. The DLS synth uses
            // a squared amplitude response for Expression.
            const auto expression=v.sample==SIZE_MAX?ch.expression:ch.expression*ch.expression;
            const auto value=sampleValue*v.gain*v.envelope*ch.volume*expression;
            if(!instrument&&add(pchannel,value*ch.left*v.left,value*ch.right*v.right)&&v.sample!=SIZE_MAX){
                sampled=true;dlsSampled|=!v.soundFont;controlSampled|=manualControl;
            }
            v.phase+=v.step;if(v.sample==SIZE_MAX)v.phase-=std::floor(v.phase);
        }};
        auto* primaryPath=pathMixer(*current_,audioPathOwner_->audioPath.get());
        if(running_&&!waitingForScore&&audioPathOwner_==plan_)positionAudioPath(primaryPath,*plan_,frame_,clock_);
        if(!counting)mix(state_,*plan_,primaryPath);mix(live_,*plan_,primaryPath);
        const Publication* pickupOwner=nullptr;
        if(queued_&&!queuedForMarker_&&queued_->launch->transitionPickups&&queued_->plan.pickupStart<0&&
            (!waitingForScore||queued_->launch->boundary==LaunchBoundary::immediate)){
            advanceTransitionPickup(controller,shared,outputBase+outputFrame);
            if(transitionPickup_.event!=SIZE_MAX){
                pickupOwner=queued_;
                mix(transitionPickup_.synth,pickupOwner->plan,pathMixer(*pickupOwner,pickupOwner->plan.audioPath.get()));
            }
        }
        for(auto& style:styles_)if(style.phrase){
            if(style.retired){
                auto* path=style.retainedPath==SIZE_MAX?nullptr:continuedPaths_[style.retainedPath].mixer;
                mix(style.synth,*style.phrase,path,style.bands);
            }else if(!counting||(style.owner!=SIZE_MAX&&children_[style.owner].publication->controlSlot!=SIZE_MAX)){
                const auto* child=style.owner==SIZE_MAX?nullptr:&children_[style.owner];
                mix(style.synth,*style.phrase,child?pathMixer(*child->publication,child->audioPath):primaryPath,style.bands,
                    child&&child->publication->controlSlot!=SIZE_MAX);
            }
        }
        if(controlMask_)mixControlClicks(leftValue,rightValue);
        if(childCount_){
            for(std::size_t i=0;i<childCount_;++i){
                const auto slot=childOrder_[i];auto& child=children_[slot];const auto& plan=*child.plan;
                if(waitingForScore&&child.publication->controlSlot==SIZE_MAX)continue;
                const auto midiLayer=childMidiLayer(slot);
                while(const auto* e=nextPlaybackEvent(plan,child.frame,child.event,child.clock)){
                    if(e->control&&e->control->curveBegin<child.curveCutBefore)continue;
                    if(const auto routed=routeEvent(*e,plan,child.synth,parameters,child.frame,nullptr,0,slot)){
                        const auto sampled=dispatch(child.synth,plan,*routed);
                        captureNestedEvent(midiLayer,*routed,plan,child.synth,sampled);
                    }else if(e->midi&&noteOff(*e->midi)&&e->id<plan.wireNoteCount)
                        captureNestedEvent(midiLayer,*e,plan,child.synth);
                }
                const auto childTempo=shared>0?shared:child.followsTempo?primaryTempo:0;
                auto* childPath=pathMixer(*child.publication,child.audioPath);
                if(child.audioPath==plan.audioPath.get())positionAudioPath(childPath,plan,child.frame,child.clock);
                mix(child.synth,plan,childPath,nullptr,child.publication->controlSlot!=SIZE_MAX);
                advancePlayback(plan,child.frame,child.clock,childTempo);
            }
        }
        for(auto& score:continuedScores_)if(score.plan){
            const auto frame=score.frame;
            advanceContinuedScore(score,shared);
            auto* mixer=score.path==SIZE_MAX?nullptr:continuedPaths_[score.path].mixer;
            mix(score.synth,*score.plan,mixer);
            if(!score.noteCount&&frame>=score.curveEnd&&std::none_of(score.synth.voices.begin(),score.synth.voices.end(),
                [](const auto& voice){return voice.active;}))releaseContinuedScore(score,false);
        }
        const auto captureFrame=timing.fileOutputOffset+static_cast<std::size_t>(outputFrame);
        if(continuedWaveCount_||continuedPathCount_){
            detail::Stereo continued;
            if(mixContinuedWaves(continued,shared,streamMisses,timing.fileOutput,captureFrame))sampled=waveSampled=true;
            leftValue+=continued.left;rightValue+=continued.right;
        }
        mixClick(click_,*plan_,primaryPath,leftValue,rightValue);
        if(outputStatus_)outputStatus_->endFrame();
        for(auto& mixer:current_->audioPaths)if(mixer.active()){
            const auto output=mixer.process(timing.fileOutput,captureFrame);leftValue+=output.left;rightValue+=output.right;
        }
        if(pickupOwner)for(auto& mixer:pickupOwner->audioPaths)if(mixer.active()){
            const auto output=mixer.process(timing.fileOutput,captureFrame);leftValue+=output.left;rightValue+=output.right;
        }
        if(sampled)++sampledFrames;if(dlsSampled)++dlsFrames;if(waveSampled)++waveFrames;
        if(controlSampled)++controlFrames;
        if(left)left[outputFrame]=std::tanh(leftValue*0.45f);
        if(right)right[outputFrame]=std::tanh(rightValue*0.45f);
        if(pickingUp&&!counting)++pickupFrame_;
        if(running_&&!waitingForScore){
            if(frame_>=plan_->controlTempoStart)lastPrimaryTempo=primaryTempo;
            if(frame_<plan_->length)++elapsedFrames_;
            advancePlayback(*plan_,frame_,clock_,shared,primaryEndFrame());
        }
        if(range){if(plan_->referenceIndex||current_->launch||!running_)++range->position;else range->position=frame_;}
    }
    sampleFrames_.fetch_add(sampledFrames,std::memory_order_relaxed);dlsFrames_.fetch_add(dlsFrames,std::memory_order_relaxed);waveFrames_.fetch_add(waveFrames,std::memory_order_relaxed);
    if(controlFrames)controlSampleFrames_.fetch_add(controlFrames,std::memory_order_relaxed);
    if(streamMisses)waveStreamMisses_.fetch_add(streamMisses,std::memory_order_relaxed);
    publishedFrame_.store(frame_,std::memory_order_relaxed);
    const auto tick=std::clamp(plan_->tempo.ticks(frame_/plan_->sampleRate),music::Tick(0),plan_->musicalLength);
    publishedTick_.store(tick,std::memory_order_relaxed);
    if(lastPrimaryTempo>0)lastPrimaryTempo_.store(lastPrimaryTempo,std::memory_order_relaxed);
    if(wasRunning||running_||transportStarted_){
        const auto phase=running_?(countIn_>0?TransportPhase::countingIn:TransportPhase::playing)
            :(transportEnded_?TransportPhase::ended:TransportPhase::stopped);
        publishTransport(phase,tick);
        transportStarted_=false;
    }
    const auto [meterPlan,meterFrame,meterEpoch]=meterSource(running_?activeControl():nullptr);
    const auto meterTick=std::clamp(meterPlan->tempo.ticks(meterFrame/meterPlan->sampleRate),music::Tick(0),meterPlan->musicalLength);
    const auto position=meterPlan->meter.position(meterTick);
    publishedPosition_.store((std::uint64_t(position.measure)<<20)|(std::uint64_t(position.beat)<<12)|std::uint64_t(position.tick),std::memory_order_relaxed);
    publishedCountIn_.store(countIn_>0,std::memory_order_relaxed);publishedLoops_.store(loops_,std::memory_order_relaxed);
    publishedTempo_.store(effectiveTempo,std::memory_order_relaxed);
    publishedUnmodifiedTempo_.store(effectiveTempo / tempoSpeed,std::memory_order_relaxed);
    publishedControl_.store(controlling,std::memory_order_relaxed);
    const auto originStamp=(std::uint64_t(current_->generation)<<32)|(fromBridge_?bridgeBit:fromLoopPlan_?loopPlanBit:0u);
    publishedPrimary_.store(originStamp|plan_->referenceIndex,std::memory_order_release);
    publishedLyric_.store(running_&&activeLyric_?originStamp|(plan_->lyricOffset+activeLyric_):0,std::memory_order_release);
    const auto active=static_cast<unsigned>(std::count_if(state_.voices.begin(),state_.voices.end(),[](const auto& v){return v.active;}));
    auto voices=(countIn_>0?0u:active)+static_cast<unsigned>(continuedWaveCount_)+
        static_cast<unsigned>(std::count_if(live_.voices.begin(),live_.voices.end(),[](const auto& v){return v.active;}));
    if(transitionPickup_.event!=SIZE_MAX)
        voices+=static_cast<unsigned>(std::count_if(transitionPickup_.synth.voices.begin(),transitionPickup_.synth.voices.end(),
            [](const auto& voice){return voice.active;}));
    bool continuedScore=false;
    for(const auto& score:continuedScores_)if(score.plan){
        continuedScore=true;
        voices+=static_cast<unsigned>(std::count_if(score.synth.voices.begin(),score.synth.voices.end(),[](const auto& voice){return voice.active;}));
    }
    for(std::size_t i=0;i<childCount_;++i){const auto& child=children_[childOrder_[i]];voices+=static_cast<unsigned>(std::count_if(child.synth.voices.begin(),child.synth.voices.end(),[](const auto& v){return v.active;}));}
    bool continuedStyle=false;
    for(const auto& style:styles_)if(style.phrase){
        continuedStyle|=style.retired!=nullptr;
        voices+=static_cast<unsigned>(std::count_if(style.synth.voices.begin(),style.synth.voices.end(),[](const auto& v){return v.active;}));
    }
    publishScriptInstances();
    publishControls();
    const auto authored=std::count_if(childOrder_.begin(),childOrder_.begin()+childCount_,
        [](std::size_t slot){return slot<authoredChildCapacity;});
    publishedChildren_.store(static_cast<unsigned>(authored),std::memory_order_relaxed);
    publishedVoices_.store(voices,std::memory_order_relaxed);
    auto pcmBytes=current_->pcmBytes;
    for(std::size_t i=authoredChildCapacity;i<children_.size();++i)
        if(children_[i].plan)pcmBytes+=children_[i].publication->pcmBytes;
    publishedPcmBytes_.store(pcmBytes,std::memory_order_relaxed);
    clockRunning_.store(running_,std::memory_order_relaxed);
    const auto tail=std::any_of(current_->audioPaths.begin(),current_->audioPaths.end(),[](const auto& mixer){return mixer.active();});
    playing_.store(running_||active||childCount_||click_.remaining>0||tail||continuedWaveCount_||continuedPathCount_||continuedScore||continuedStyle,std::memory_order_relaxed);
    if(instruments_&&performanceMidiSource_==0)
        instruments_->scorePosition(plan_->sourceKey,frame_*plan_->clockSpeed/plan_->sampleRate,running_&&countIn_<=0,plan_->clockSpeed);
    performanceMidi_=nullptr;instruments_=nullptr;
    outputStatus_=nullptr;
}
}
