#include "StylePlayback.h"
#include "DlsPlayback.h"
#include <algorithm>
#include <bit>
#include <stdexcept>

namespace desktop {
namespace dm=producer::formats::directmusic;
namespace music=producer::music;
namespace engine=producer::engine;

bool usesPatternAuditionOrder(std::uint8_t mode){
    return mode>=static_cast<unsigned>(music::VariationMode::randomStart)&&
        mode<=static_cast<unsigned>(music::VariationMode::randomRow);
}

bool hasChordVariationCriteria(const dm::StylePart& part){
    return std::ranges::any_of(part.variationChoices,[](auto word){
        return (word&0xa0000000u)==0x20000000u&&(word&0x5fffffffu)!=0x5fffffffu;
    });
}

std::uint32_t patternVariationAt(std::uint32_t initial,std::span<const PartVariationChange> changes,music::Tick at){
    const auto next=std::ranges::upper_bound(changes,at,{},&PartVariationChange::time);
    return next==changes.begin()?initial:std::prev(next)->mask;
}

namespace {
constexpr auto functionBits=music::chordFunctionBits;
constexpr std::uint32_t destinationBits=0x58000000u;
std::uint32_t variationRequirements(const music::HarmonyTimeline& timeline,music::Tick at,unsigned level) {
    const auto flags=music::variationChordFlags(timeline.key,timeline.at(at),level);
    if(!flags)return 0;
    const auto next=std::upper_bound(timeline.changes.begin(),timeline.changes.end(),at,
        [](auto tick,const auto& change){return tick<change.time;});
    std::uint32_t destination=0;
    if(next!=timeline.changes.end())if(const auto target=music::subChordForLevel(next->harmony,level)){
        const auto root=(next->harmony.subChords[*target].root+24-timeline.key.root%12)%12;
        destination=root==0?0x08000000u:root==7?0x10000000u:0x40000000u;
    }
    return flags|destination;
}
std::uint32_t populatedVariations(const dm::StylePart& part,std::uint32_t requirements){
    std::uint32_t populated=0,enabled=0;
    for(const auto& note:part.notes)populated|=note.variations;
    for(const auto& curve:part.curves)
        if(music::supportedCurve(curve.curve))populated|=curve.variations;
    for(std::size_t i=0;i<part.variationChoices.size();++i) {
        const auto word=part.variationChoices[i];
        const bool directMusic=(word&0xa0000000u)==0x20000000u;
        if(word&&(!directMusic||(word&requirements)==requirements))enabled|=std::uint32_t{1}<<i;
    }
    return populated&enabled&~part.disabledVariations;
}
bool followsChordFunctions(const dm::StylePart& part,const dm::StylePartRef& ref,const StylePreviewOptions& options,
    music::Tick length){
    if(!options.embeddedPattern||!options.filterChordVariations||!hasChordVariationCriteria(part))return false;
    if(std::ranges::none_of(part.variationChoices,[](auto word){
        return (word&0xa0000000u)==0x20000000u&&(word&functionBits)!=functionBits;
    }))return false;
    const auto origin=options.harmonyOrigin;
    const auto initial=variationRequirements(options.harmony,origin,ref.subChordLevel)&functionBits;
    auto next=std::ranges::upper_bound(options.harmony.changes,origin,{},&music::HarmonyChange::time);
    for(;next!=options.harmony.changes.end()&&next->time-origin<length;++next)
        if((variationRequirements(options.harmony,next->time,ref.subChordLevel)&functionBits)!=initial)return true;
    return false;
}
void appendNotes(StylePreview& result,const dm::StylePart& part,const dm::StylePartRef& reference,
    std::uint32_t choice,const StylePreviewOptions& options,std::vector<engine::StyleVariationNote>* selection=nullptr,
    std::uint16_t slot=0,std::span<const PartVariationChange> changes={},engine::LoopVariationMember loop={}){
    auto& output=result.playback;
    const auto& harmony=options.harmony;
    const auto channel=reference.pchannel.value_or(reference.logicalPart);
    if(channel>=0xfffffffcu){result.notices.emplace_back("A Style Part uses a broadcast PChannel; its notes were omitted.");return;}
    const auto partLength=dm::stylePatternLength(part.meter,part.measures);
    const auto bar=dm::stylePatternLength(part.meter,1);
    auto eligible=loop.mask?loop.mask:choice;
    for(const auto& change:changes)eligible|=change.mask;
    bool unresolved=false,invalid=false;
    for(const auto& source:part.notes){
        if(!(source.variations&eligible))continue;
        const auto mode=source.playMode==dm::stylePlayFromPart?part.playMode:source.playMode;
        if(!music::supportsMusicValueMode(mode)||(mode<=2&&source.musicValue>127)||!source.velocity||source.velocity>127||source.duration<=0){invalid=true;continue;}
        const bool follow=options.followPerformanceHarmony&&mode&&reference.subChordLevel<32;
        // Embedded notes inheriting Chord/Scale or Scale can exceed manual Part bounds.
        const bool usesPartBounds=!source.inversionGroup&&!(options.embeddedPattern&&!part.inversion.automatic&&
            source.playMode==dm::stylePlayFromPart&&(mode==dm::stylePlayChordScale||mode==dm::stylePlayScale));
        const auto inversion=usesPartBounds?part.inversion.range:music::InversionRange{};
        const auto policy=options.respectChordInversions?music::InversionPolicy::chordPermissions:music::InversionPolicy::rangeOnly;
        const auto grid=dm::styleGridTime(part.meter,source.grid);
        const auto start=grid+source.offset;
        const bool tail=options.includePartTail&&partLength==output.length&&start>=partLength&&
            start<partLength+bar*part.extraBars.extension;
        if(grid< -partLength||(grid>=partLength&&!tail))continue;
        for(music::Tick base=0;base<output.length&&(tail||(base+grid<output.length&&base+start<output.length));base+=partLength){
            const auto onset=base+start;
            const bool pickup=options.includePartPickups&&base==0&&start<0;
            const auto active=loop.mask?loop.mask:patternVariationAt(choice,changes,onset);
            if((onset+source.duration<=0&&!pickup)||!(source.variations&active))continue;
            const auto logical=base+grid;
            const auto pitch=music::musicValuePitch(source.musicValue,mode,reference.subChordLevel,
                harmony.key,harmony.at(logical-result.start+options.harmonyOrigin),inversion,policy);
            if(!pitch&&!follow){unresolved=true;continue;}
            if(output.notes.size()==1000000)throw std::runtime_error("Style preview note capacity exceeded");
            if(follow)output.harmonicNotes.push_back({output.notes.size(),
                {source.musicValue,mode,reference.subChordLevel,pitch.has_value(),inversion,policy}});
            if(pickup)output.pickupNotes.push_back(output.notes.size());
            if(tail)output.patternTailNotes.push_back(output.notes.size());
            if(loop.mask&&(source.variations&loop.mask)!=loop.mask)
                result.loopNotes.push_back({output.notes.size(),{loop.group,source.variations&loop.mask}});
            output.notes.push_back({onset,source.duration,channel,pitch.value_or(0),source.velocity,logical,source.offset,0,options.groups});
            if(selection)selection->push_back({slot,source.variations&choice});
            if(tail)break;
        }
    }
    if(unresolved)result.notices.emplace_back("Some Style notes could not be resolved with the current chord/scale and play mode.");
    if(invalid)result.notices.emplace_back("Invalid Style note values or Play Modes were omitted from this preview.");
}
}

std::uint32_t patternLoopMask(const dm::StylePart& part,const dm::StylePartRef& reference){
    if(reference.displays.empty()||reference.variationLock||!usesPatternAuditionOrder(reference.variationMode)||
       hasChordVariationCriteria(part)||!part.switchPoints.empty())return 0;
    auto mask=populatedVariations(part,0);
    if(const auto displayed=reference.displays.front().variations)mask&=displayed;
    return std::popcount(mask)>1?mask:0;
}

namespace {
music::Tick styleBoundaryOrigin(music::Tick length,music::Tick loopStart,music::Tick loopEnd,bool repeats,
    const std::vector<music::Meter>& meters,std::span<const music::Tick> markers,music::Tick cursor,
    engine::LaunchBoundary boundary) {
    using Boundary=producer::engine::LaunchBoundary;
    cursor=std::clamp<music::Tick>(cursor,0,length);
    if(boundary==Boundary::immediate)return cursor;
    if(boundary==Boundary::end)return length;
    if(!loopEnd)loopEnd=length;
    if(boundary==Boundary::playMarker){
        const auto next=std::upper_bound(markers.begin(),markers.end(),cursor);
        if(repeats&&cursor<loopEnd&&(next==markers.end()||*next>=loopEnd)){
            const auto wrapped=std::lower_bound(markers.begin(),markers.end(),loopStart);
            if(wrapped!=markers.end()&&*wrapped<loopEnd)return *wrapped;
        }
        return next==markers.end()?length:*next;
    }
    const music::MeterMap map(meters);
    const auto pulse=boundary==Boundary::grid?music::Pulse::grid:boundary==Boundary::beat?music::Pulse::beat:music::Pulse::measure;
    const auto nextPulse=[&](music::Tick at,bool includeCurrent) {
        return at>=length?length:map.boundaryAtOrAfter(at+(includeCurrent?0:1),pulse);
    };
    const auto next=nextPulse(cursor,false);
    if(repeats&&cursor<loopEnd&&next>=loopEnd) {
        const auto wrapped=nextPulse(loopStart,true);
        if(wrapped<loopEnd)return wrapped;
    }
    return std::min(next,length);
}
}

music::Tick styleHarmonyOrigin(const dm::SegmentView& segment,music::Tick cursor,
    engine::LaunchBoundary boundary,std::uint64_t loops) {
    const auto markers=boundary==engine::LaunchBoundary::playMarker?dm::markerTimes(segment,dm::MarkerKind::play):std::vector<music::Tick>{};
    return styleBoundaryOrigin(segment.length,segment.loopStart,segment.loopEnd,
        segment.repeats==UINT32_MAX||segment.repeats>loops,segment.meters,markers,cursor,boundary);
}

music::Tick styleHarmonyOrigin(const engine::SegmentPlayback& source,music::Tick cursor,
    engine::LaunchBoundary boundary,std::uint64_t loops) {
    const auto& settings=source.settings;
    const auto& meters=settings.meters.empty()?settings.styleMeters:settings.meters;
    return styleBoundaryOrigin(source.length,settings.loopStart,settings.loopEnd,
        settings.repeats==UINT32_MAX||settings.repeats>loops,meters,source.playMarkers,cursor,boundary);
}

namespace {
std::vector<std::uint32_t> variationMasks(const dm::StyleView& view,const dm::StylePattern& pattern,
    const StylePreviewOptions& options){
    std::vector<std::uint32_t> masks;
    masks.reserve(pattern.parts.size());
    for(const auto& reference:pattern.parts){
        const auto compatibility=options.filterChordVariations?
            variationRequirements(options.harmony,options.variationOrigin.value_or(options.harmonyOrigin),reference.subChordLevel):0;
        const auto& part=view.parts.at(reference.part);
        auto matches=populatedVariations(part,compatibility);
        if(!matches&&options.embeddedPattern)matches=populatedVariations(part,0);
        masks.push_back(matches);
    }
    return masks;
}
using VariationKey=std::pair<unsigned,std::size_t>;
struct VariationGroup {
    std::vector<std::size_t> members;
    std::uint32_t mask=0;
    music::VariationMode mode=music::VariationMode::sequential;
};
std::map<VariationKey,VariationGroup> variationGroups(const dm::StylePattern& pattern,
    std::span<const std::uint32_t> masks,std::vector<std::string>& notices){
    std::map<VariationKey,VariationGroup> groups;
    for(std::size_t i=0;i<masks.size();++i){
        if(!masks[i])continue;
        const unsigned lock=pattern.parts[i].variationLock;
        auto& group=groups[{lock,lock?0:i}];
        group.mask=group.members.empty()?masks[i]:group.mask&masks[i];
        group.members.push_back(i);
    }
    for(auto& [key,group]:groups){
        const auto leader=group.members.front();
        const auto mode=pattern.parts[leader].variationMode;
        if(mode<=static_cast<unsigned>(music::VariationMode::randomRow))group.mode=static_cast<music::VariationMode>(mode);
        else notices.emplace_back("Unknown Style Variation mode; using Sequential.");
        if(!group.mask){
            group.mask=masks[leader];
            notices.push_back("Style Variation Lock "+std::to_string(key.first)+" has no shared populated Variation.");
        }
    }
    return groups;
}
}
std::vector<std::uint32_t> StyleVariationState::advance(const dm::StyleView& view,
    const dm::StylePattern& pattern,const StylePreviewOptions& options,std::vector<std::string>& notices,
    std::span<music::VariationHistory> patternAuditionOrder){
    const auto variation=options.variation;
    if(variation>32)throw std::runtime_error("Choose Auto or Variation 1 to 32");
    std::vector<std::uint32_t> choices(pattern.parts.size());
    auto masks=variationMasks(view,pattern,options);
    if(variation){
        const auto bit=std::uint32_t{1}<<(variation-1);
        for(std::size_t i=0;i<masks.size();++i)choices[i]=masks[i]&bit;
        return choices;
    }
    if(options.auditionPatternDisplays)for(std::size_t i=0;i<masks.size();++i){
        const auto& reference=pattern.parts[i];
        const auto& displays=reference.displays;
        if(displays.empty())continue;
        // The first roll holds the PartRef's display selection. A single
        // active Variation can be auditioned even if it is empty or disabled.
        const auto active=displays.front().variations;
        if(std::has_single_bit(active)){
            choices[i]=active;
            masks[i]=0;
            continue;
        }
        const auto& part=view.parts.at(reference.part);
        const auto length=std::min(options.durationLimit.value_or(INT64_MAX),
            dm::stylePatternLength(pattern.settings.meter,pattern.settings.measures));
        const bool conditioned=options.embeddedPattern&&hasChordVariationCriteria(part)&&
            !followsChordFunctions(part,reference,options,length);
        const auto displayed=populatedVariations(part,0)&active;
        if(active&&active!=UINT32_MAX){
            masks[i]&=active;
            if(!masks[i])masks[i]=conditioned?displayed:active;
        }
        // The foreground audition can choose any displayed row with notes.
        // A moving Functions condition still uses the Segment's Chord changes.
        if(conditioned&&displayed&&options.auditionPartFocused&&
            reference.variationMode!=static_cast<unsigned>(music::VariationMode::sequential))
            masks[i]=displayed;
        if(i<patternAuditionOrder.size()&&masks[i]&&!reference.variationLock&&usesPatternAuditionOrder(reference.variationMode)){
            auto& history=patternAuditionOrder[i];
            const auto mode=static_cast<music::VariationMode>(reference.variationMode);
            // Repeated Pattern bars inside a Segment keep the audition's active row.
            choices[i]=options.holdPatternAudition&&(history.last&masks[i])?
                history.last:music::chooseVariation(masks[i],mode,history,random_);
            masks[i]=0;
            continue;
        }
        if(i<options.orderedPatternChoices.size()&&masks[i]&&!reference.variationLock&&
            reference.variationMode==static_cast<unsigned>(music::VariationMode::sequential)){
            if(conditioned&&displayed){
                const auto retained=options.orderedPatternChoices[i]&displayed;
                const auto following=displayed&(displayed-1);
                if(!options.auditionPartFocused){
                    choices[i]=masks[i]&(0u-masks[i]);
                }else if(retained){
                    music::VariationHistory history{retained,0};
                    choices[i]=music::chooseVariation(masks[i],music::VariationMode::sequential,history,random_);
                }else{
                    const auto candidates=following?following:displayed;
                    choices[i]=candidates&(0u-candidates);
                }
                masks[i]=0;
                continue;
            }
            const auto retained=options.orderedPatternChoices[i]&masks[i];
            // An embedded Pattern audition starts at the next enabled choice
            // in the ordered cycle when there is no retained selection.
            const auto following=masks[i]&(masks[i]-1);
            const auto candidates=retained?retained:(following?following:masks[i]);
            choices[i]=candidates&(0u-candidates);
            masks[i]=0;
        }
    }
    decltype(history_) next;
    for(const auto& [key,group]:variationGroups(pattern,masks,notices)){
        History history{group.mask,group.mode,{}};
        const auto saved=history_.find(key);
        if(saved!=history_.end()&&saved->second.mask==group.mask&&saved->second.mode==group.mode)history=saved->second;
        const auto bit=music::chooseVariation(group.mask,group.mode,history.selection,random_);
        next.emplace(key,history);
        for(const auto i:group.members)choices[i]=bit&masks[i];
    }
    history_=std::move(next);
    return choices;
}

std::uint32_t StyleVariationState::chooseAtSwitch(unsigned mode,std::uint32_t candidates,music::VariationHistory& history){
    if(std::has_single_bit(candidates)){
        history.used|=candidates;
        return history.last=candidates;
    }
    const auto order=mode<=static_cast<unsigned>(music::VariationMode::randomRow)?
        static_cast<music::VariationMode>(mode):music::VariationMode::sequential;
    return music::chooseVariation(candidates,order,history,random_);
}

namespace {
bool chordChangedAt(const music::HarmonyTimeline& harmony,music::Tick time,unsigned level){
    if(time<=0)return false;
    const auto& before=harmony.at(time-1);
    const auto& after=harmony.at(time);
    if(&before==&after)return false;
    if(before.flags!=after.flags)return true;
    const auto oldLayer=music::subChordForLevel(before,level);
    const auto newLayer=music::subChordForLevel(after,level);
    if(!oldLayer||!newLayer)return oldLayer.has_value()!=newLayer.has_value();
    const auto& oldChord=before.subChords[*oldLayer];
    const auto& newChord=after.subChords[*newLayer];
    return oldChord.root!=newChord.root||oldChord.chord!=newChord.chord;
}

void preparePartVariationChanges(const dm::StylePart& part,const dm::StylePartRef& ref,
    const StylePreviewOptions& options,music::Tick length,StyleVariationState& state,
    std::uint32_t& initial,std::uint32_t& carried,std::vector<PartVariationChange>& changes,std::size_t& remaining){
    const bool followFunctions=followsChordFunctions(part,ref,options,length);
    if((part.switchPoints.empty()&&!followFunctions)||!initial||ref.variationLock)return;
    const auto shown=options.auditionPatternDisplays&&!ref.displays.empty()?ref.displays.front().variations:0;
    if(std::has_single_bit(shown))return;
    const auto compatibility=options.filterChordVariations?
        variationRequirements(options.harmony,options.variationOrigin.value_or(options.harmonyOrigin),ref.subChordLevel):0;
    auto eligible=populatedVariations(part,compatibility);
    auto allowed=populatedVariations(part,0);
    if(shown)allowed&=shown;
    eligible&=allowed;
    if(!eligible)eligible=allowed;
    if(carried&eligible)initial=carried;
    if(!std::has_single_bit(initial)||(!options.enterTime&&!followFunctions&&!(eligible&~initial)))return;

    const auto period=dm::stylePatternLength(part.meter,part.measures);
    music::VariationHistory history{initial,initial};
    const auto origin=options.harmonyOrigin;
    auto nextChord=std::ranges::upper_bound(options.harmony.changes,origin,{},&music::HarmonyChange::time);
    const auto select=[&](music::Tick at,std::uint32_t candidates){
        if(!remaining)throw std::runtime_error("Pattern Track Variation capacity exceeded");
        --remaining;
        carried=state.chooseAtSwitch(ref.variationMode,candidates,history);
        changes.push_back({at,carried});
    };
    const auto applyChordsThrough=[&](music::Tick limit){
        if(!followFunctions)return;
        while(nextChord!=options.harmony.changes.end()){
            const auto at=nextChord->time-origin;
            if(at>limit||at>=length)break;
            const auto before=variationRequirements(options.harmony,nextChord->time-1,ref.subChordLevel)&functionBits;
            const auto after=variationRequirements(options.harmony,nextChord->time,ref.subChordLevel);
            ++nextChord;
            if(before==(after&functionBits))continue;
            const auto matches=populatedVariations(part,after&~destinationBits)&allowed;
            eligible=matches?matches:allowed;
            if(matches&&!(matches&history.last))select(at,matches);
        }
    };
    for(music::Tick base=0;!part.switchPoints.empty()&&base<length;base+=period){
        for(const auto& point:part.switchPoints){
            const auto local=dm::styleGridTime(part.meter,point.grid);
            if(local<0)continue;
            const auto at=base+local;
            if(local>=period||at>=length)break;
            if(options.enterTime&&at<=*options.enterTime){
                if(at==*options.enterTime){
                    const auto candidates=point.enter&eligible&(options.sharedEntryChord?UINT32_MAX:~point.enterChord);
                    if(candidates&&!(candidates&history.last))select(at,candidates);
                }
                continue;
            }
            applyChordsThrough(at);
            if(!changes.empty()&&changes.back().time==at)continue;
            if(!(point.exit&history.last))continue;
            auto candidates=point.enter&eligible&~history.last;
            if(!candidates)continue;
            if(((point.exitChord&history.last)||(point.enterChord&candidates))&&
                !chordChangedAt(options.harmony,options.harmonyOrigin+at,ref.subChordLevel)){
                if(point.exitChord&history.last)continue;
                candidates&=~point.enterChord;
                if(!candidates)continue;
            }
            select(at,candidates);
        }
    }
    applyChordsThrough(length);
}

StylePreview baseStylePhrase(const dm::StyleView& view,std::size_t index,const StylePreviewOptions& options){
    const auto& pattern=view.patterns.at(index);
    StylePreview result;
    result.name=pattern.name;result.motif=pattern.isMotif();
    auto& playback=result.playback;
    const auto& meter=pattern.settings.meter;
    playback.length=dm::stylePatternLength(meter,pattern.settings.measures);
    if(playback.length>INT32_MAX)throw std::runtime_error("Pattern exceeds the playback length limit");
    playback.tempos={{0,options.tempo.value_or(view.settings.tempo)}};
    if(meter.denominator<=128)playback.settings.styleMeters={{0,static_cast<std::uint8_t>(meter.beats),static_cast<std::uint8_t>(meter.denominator),static_cast<std::uint16_t>(meter.grids)}};
    if(pattern.isMotif()){
        const auto motif=pattern.motif.value_or(dm::StyleMotifSettings{});
        const auto end=motif.loopEnd?motif.loopEnd:playback.length;
        if(motif.start<0||motif.start>=playback.length||motif.loopStart<0||motif.loopStart>playback.length||end<0||end>playback.length
            ||(motif.repeats&&motif.loopStart>=end))throw std::runtime_error("Motif playback settings are outside the Pattern");
        result.start=motif.start;playback.authoredStart=motif.start;
        playback.settings.loopStart=motif.loopStart;playback.settings.loopEnd=motif.loopEnd;playback.settings.repeats=motif.repeats;
    }else{
        if(options.durationLimit)playback.length=std::min(playback.length,*options.durationLimit);
        if(options.loopPattern)playback.settings.repeats=UINT32_MAX;
    }
    return result;
}
}
StylePreview stylePhrase(const dm::StyleView& view,std::size_t index,
    const StylePreviewOptions& options,StyleVariationState& state,std::span<std::uint32_t> patternChoices,
    std::span<music::VariationHistory> patternAuditionOrder){
    const auto& pattern=view.patterns.at(index);
    auto result=baseStylePhrase(view,index,options);
    auto& playback=result.playback;
    auto next=state;
    if(result.motif&&pattern.resetVariationOnPlay)next.resetOrder();
    result.variations=next.advance(view,pattern,options,result.notices,patternAuditionOrder);
    if(!patternChoices.empty())result.partVariationChanges.resize(pattern.parts.size());
    std::size_t remaining=1000000;
    std::map<std::uint32_t,std::uint32_t> channelVariations;
    for(std::size_t i=0;i<pattern.parts.size();++i){
        const auto& ref=pattern.parts[i];
        const auto& part=view.parts.at(ref.part);
        auto& choice=result.variations[i];
        std::span<const PartVariationChange> changes;
        if(!patternChoices.empty()){
            auto& points=result.partVariationChanges[i];
            preparePartVariationChanges(part,ref,options,playback.length,next,choice,patternChoices[i],points,remaining);
            changes=points;
        }
        const auto channel=ref.pchannel.value_or(ref.logicalPart);
        if(channel<0xfffffffcu)channelVariations[channel]|=choice;
        const auto loopMask=i<options.patternLoopMasks.size()?options.patternLoopMasks[i]:0;
        if(choice)appendNotes(result,part,ref,choice,options,nullptr,0,changes,{static_cast<std::uint32_t>(i),loopMask});
    }
    for(const auto& [channel,mask]:channelVariations)result.channelVariations.push_back({channel,mask});
    if(playback.notes.empty())result.notices.emplace_back("The selected Variation has no playable notes.");
    state=std::move(next);
    return result;
}

PreparedStylePhrase prepareStylePhrase(const dm::StyleView& view,std::size_t index,const StylePreviewOptions& options){
    const auto& pattern=view.patterns.at(index);
    if(pattern.parts.size()>engine::styleVariationSlots-255)throw std::runtime_error("Too many Style Part references");
    PreparedStylePhrase result{baseStylePhrase(view,index,options),{}};
    auto& preview=result.preview;
    const auto masks=variationMasks(view,pattern,options);
    std::map<std::uint32_t,std::uint32_t> possible;
    std::vector<engine::StyleVariationNote> members(masks.size());
    for(const auto& [key,group]:variationGroups(pattern,masks,preview.notices)){
        const auto slot=static_cast<std::uint16_t>(key.first?key.first-1:255+key.second);
        auto& selection=result.selection.groups.emplace_back(engine::StyleVariationGroup{slot,group.mode,group.mask});
        for(const auto i:group.members){
            members[i]={slot,group.mask&masks[i]};
            const auto& ref=pattern.parts[i];
            if(ref.subChordLevel>=32)continue;
            const auto& part=view.parts.at(ref.part);
            engine::StyleVariationFunctions functions{ref.subChordLevel};
            functions.candidates.fill(group.mask&~masks[i]);
            for(auto rows=members[i].mask;rows;rows&=rows-1){
                const auto row=std::countr_zero(rows);
                const auto word=part.variationChoices[row];
                const auto allowed=(word&0xa0000000u)==0x20000000u?word&functionBits:functionBits;
                for(auto bits=allowed;bits;bits&=bits-1)
                    functions.candidates[std::countr_zero(bits)]|=std::uint32_t{1}<<row;
            }
            if(std::ranges::any_of(functions.candidates,[&](auto mask){return mask!=group.mask;}))
                selection.functions.push_back(functions);
        }
    }
    for(std::size_t i=0;i<masks.size();++i)if(masks[i]){
        const auto& ref=pattern.parts[i];
        const auto channel=ref.pchannel.value_or(ref.logicalPart);
        const auto [slot,mask]=members[i];
        if(channel<0xfffffffcu){
            possible[channel]|=mask;
            // Keep members whose choices may be silent in this lock group.
            result.selection.channels.push_back({channel,{slot,masks[i]}});
        }
        if(mask)appendNotes(preview,view.parts.at(ref.part),ref,mask,options,&result.selection.notes,slot);
    }
    std::stable_sort(result.selection.channels.begin(),result.selection.channels.end(),[](const auto& a,const auto& b){return a.pchannel<b.pchannel;});
    for(const auto& [channel,mask]:possible)preview.channelVariations.push_back({channel,mask});
    return result;
}
std::optional<dm::BandEvent> defaultStyleBand(const producer::formats::Chunk& root,std::uint32_t groups){
    for(const auto& band:dm::inspectStyleBands(root))if(band.address.scope==dm::BandScope::style)
        return dm::BandEvent{band.address,0,0,dm::inspectBand(dm::bandAt(root,band.address)),groups};
    return {};
}

StylePreview previewStylePattern(const producer::project::Document& source,std::size_t index,PlaybackCatalog catalog,
    const StylePreviewOptions& options,StyleVariationState& state,const dm::DlsQueries* queries) {
    return previewStylePattern(source.snapshot(),index,catalog,options,state,{},queries);
}
StylePreview previewStylePattern(const producer::project::DocumentSnapshot& source,std::size_t index,PlaybackCatalog catalog,
    const StylePreviewOptions& options,StyleVariationState& state,const ScopedLookup& scoped,const dm::DlsQueries* queries) {
    return previewStylePattern(source,dm::inspectStyle(source.root()),index,catalog,options,state,scoped,queries);
}
void applyStyleBand(StylePreview& preview,dm::BandEvent event,const std::filesystem::path& owner,
    PlaybackCatalog catalog,const ScopedLookup& scoped,const dm::DlsQueries* queries) {
    event.logical=0;event.physical=0;
    dm::SegmentView band;
    band.bands.push_back(std::move(event));
    auto sounds=segmentDls(band,owner,catalog,scoped,queries);
    auto& playback=preview.playback;
    playback.samples=std::move(sounds.samples);playback.routes=std::move(sounds.routes);
    preview.externalFiles=std::move(sounds.externalFiles);
    playback.midi=dm::bandMidi(band.bands);playback.channels=dm::bandChannels(band.bands);
    preview.notices.insert(preview.notices.end(),sounds.notices.begin(),sounds.notices.end());
}
StylePreview previewStylePattern(const producer::project::DocumentSnapshot& source,const dm::StyleView& view,
    std::size_t index,PlaybackCatalog catalog,const StylePreviewOptions& options,StyleVariationState& state,const ScopedLookup& scoped,
    const dm::DlsQueries* queries) {
    const auto& pattern=view.patterns.at(index);
    auto next=state;
    auto result=stylePhrase(view,index,options,next);
    auto& playback=result.playback;
    auto selected=options.band;
    if(!selected&&pattern.hasBand)selected=dm::BandAddress::motifBand(index);
    if(!selected){
        const auto bands=dm::inspectStyleBands(source.root());
        const auto first=std::find_if(bands.begin(),bands.end(),[](const auto& b){return b.address.scope==dm::BandScope::style;});
        if(first!=bands.end())selected=first->address;
    }
    if(selected){
        if(selected->scope!=dm::BandScope::style&&*selected!=dm::BandAddress::motifBand(index))
            throw std::runtime_error("Select a Band owned by the Style or this Motif");
        applyStyleBand(result,{*selected,0,0,dm::inspectBand(dm::bandAt(source.root(),*selected)),options.groups},
            source.path(),catalog,scoped,queries);
    }
    if(!playback.notes.empty()&&playback.routes.empty())result.notices.emplace_back("The selected Band has no DLS assignment; preview uses the internal synth.");
    std::sort(result.notices.begin(),result.notices.end());
    result.notices.erase(std::unique(result.notices.begin(),result.notices.end()),result.notices.end());
    state=std::move(next);
    return result;
}
}
