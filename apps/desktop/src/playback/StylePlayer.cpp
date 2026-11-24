#include "StylePlayer.h"
#include "StylePlayback.h"
#include <producer/formats/compose_chords.h>
#include <producer/project/references.h>
#include <algorithm>
#include <climits>
#include <map>
#include <random>
#include <set>
#include <stdexcept>

namespace desktop {
namespace dm=producer::formats::directmusic;
namespace music=producer::music;
using producer::formats::Chunk;
using producer::project::DocumentSnapshot;
namespace {
constexpr std::size_t noteLimit=1000000,passLimit=100000;
using Command=dm::StyleCommand;

std::uint32_t uniform(std::mt19937& random,std::uint32_t range) {
    const auto threshold=(0u-range)%range;
    std::uint32_t value;
    do{value=static_cast<std::uint32_t>(random());}while(value<threshold);
    return value%range;
}
unsigned shapeGroove(dm::StyleShape shape,unsigned bar,unsigned bars,std::mt19937& random) {
    using Shape=dm::StyleShape;
    const auto ramp=bars>1?60*bar/(bars-1):0;
    switch(shape) {
        case Shape::falling:return 80-ramp;
        case Shape::loud:return 80;
        case Shape::quiet:return 20;
        case Shape::peaking:return 20+2*std::min(ramp,60-ramp);
        case Shape::random:return uniform(random,101);
        case Shape::rising:return 20+ramp;
        case Shape::song:return bar%8<4?30:75;
        default:return 50;
    }
}
std::vector<dm::CommandEvent> buildCommands(const dm::StylePlayerSettings& settings,
    const music::MeterMap& meter,music::Tick length,const DocumentSnapshot* source,std::mt19937& random,
    std::vector<std::string>& notices) {
    std::map<music::Tick,dm::CommandEvent> events;
    for(unsigned i=0;i<settings.measures;++i) {
        const auto time=meter.time({i+1,1,0});
        const bool intro=i==0&&settings.intro,ending=i+1==settings.measures&&settings.ending;
        const auto type=intro&&ending?Command::endAndIntro:intro?Command::intro:ending?Command::end:
            settings.shape==dm::StyleShape::song&&i%4==3?Command::fill:Command::groove;
        events.emplace(time,dm::CommandEvent{time,static_cast<std::uint16_t>(i),0,type,
            static_cast<std::uint8_t>(shapeGroove(settings.shape,i,settings.measures,random)),0,4});
    }
    std::map<music::Tick,dm::CommandEvent> authored;
    bool unsupported=false;
    if(source)for(auto event:dm::inspectCommands(source->root())) {
        if(event.time<0||event.time>=length)continue;
        if(!dm::commandName(event.command)||event.groove>100||event.range>100||!dm::commandRepeatName(event.repeat)){
            unsupported=true;
            continue;
        }
        const auto p=meter.position(event.time);
        event.time-=p.tick;event.measure=static_cast<std::uint16_t>(p.measure-1);
        event.beat=static_cast<std::uint8_t>(p.beat-1);
        authored[event.time]=event;
    }
    if(unsupported)notices.emplace_back("Commands with unsupported values were skipped during generation.");
    for(const auto& [time,event]:authored)events[time]=event;
    std::vector<dm::CommandEvent> result;
    std::optional<dm::CommandEvent> previous;
    for(auto [time,event]:events) {
        if(authored.contains(time)) {
            if(event.command!=Command::groove&&!event.groove)event.groove=previous?previous->groove:
                result.empty()?50:result.back().groove;
            previous=event;
        } else if(previous) {
            event.groove=previous->groove;event.range=previous->range;event.repeat=previous->repeat;
        }
        result.push_back(event);
    }
    return result;
}
class PatternSelector {
public:
    explicit PatternSelector(std::mt19937& random):random_(random){}
    std::size_t select(const dm::StyleView& style,const dm::CommandEvent& command,unsigned groove,std::vector<std::string>& notices) {
        const auto requested=music::embellishmentFor(command.command);
        auto choices=candidates(style,requested,groove);
        if(choices.empty()&&requested){
            choices=candidates(style,0,groove);
            notices.emplace_back("An embellishment has no matching Pattern; using a regular Pattern.");
        }
        if(choices.empty())throw std::runtime_error("The Style has no usable Pattern for this Command");
        const auto& settings=style.patterns[choices.front()].settings;
        if(groove<settings.grooveLow||groove>settings.grooveHigh)
            notices.emplace_back("A Groove value has no matching Pattern; using the nearest authored range.");
        const auto mode=command.repeat;
        auto selected=choices.front();
        if(mode==1&&last_&&std::find(choices.begin(),choices.end(),*last_)!=choices.end())selected=*last_;
        else if(mode==2||(mode==3&&last_)) {
            if(last_) {
                const auto next=std::upper_bound(choices.begin(),choices.end(),*last_);
                if(next!=choices.end())selected=*next;
            }
        } else {
            if(mode==4&&last_&&choices.size()>1)std::erase(choices,*last_);
            if(mode==5) {
                auto unused=choices;
                std::erase_if(unused,[&](auto pattern){return used_.contains(pattern);});
                if(unused.empty())used_.clear();
                else choices=std::move(unused);
            }
            selected=choices[uniform(random_,static_cast<std::uint32_t>(choices.size()))];
        }
        last_=selected;used_.insert(selected);
        return selected;
    }
private:
    static std::vector<std::size_t> candidates(const dm::StyleView& style,std::uint16_t requested,unsigned groove) {
        std::vector<std::size_t> result;
        unsigned nearest=UINT_MAX;
        for(std::size_t i=0;i<style.patterns.size();++i) {
            const auto& pattern=style.patterns[i];
            const auto& s=pattern.settings;
            if(pattern.isMotif())continue;
            const auto distance=music::patternDistance({s.embellishment,s.grooveLow,s.grooveHigh},requested,groove);
            if(distance==UINT_MAX)continue;
            if(distance<nearest){nearest=distance;result.clear();}
            if(distance==nearest)result.push_back(i);
        }
        return result;
    }
    std::mt19937& random_;
    std::optional<std::size_t> last_;
    std::set<std::size_t> used_;
};

dm::StylePlayerSource reference(const DocumentSnapshot& snapshot) {
    return dm::stylePlayerSource(snapshot.root(),snapshot.path().filename().string());
}
music::MeterMap outputMeter(const dm::StyleView& style,const dm::SegmentView* source) {
    if(source&&!source->meters.empty())return music::MeterMap(source->meters);
    const auto& meter=style.settings.meter;
    if(meter.denominator>128)throw std::runtime_error("StylePlayer meter denominator exceeds the Segment format");
    return music::MeterMap({{0,static_cast<std::uint8_t>(meter.beats),static_cast<std::uint8_t>(meter.denominator),
        static_cast<std::uint16_t>(meter.grids)}});
}
struct Progression {music::ChordKey key;std::vector<dm::ChordEvent> events;};
Progression progressionFor(const DocumentSnapshot* map,const dm::SegmentView* source,
    const music::MeterMap& meter,music::Tick length,const dm::StylePlayerSettings& settings) {
    if(!map) {
        if(source) {
            const dm::ChordTrack* selected=nullptr;
            std::uint32_t position=UINT32_MAX;
            for(const auto& chord:source->chords) {
                const auto entry=std::find_if(source->tracks.begin(),source->tracks.end(),[&](const auto& t){return t.index==chord.index;});
                if(entry!=source->tracks.end()&&(entry->groups&1)&&(!selected||entry->position<position)) {
                    selected=&chord;position=entry->position;
                }
            }
            if(selected) {
                std::map<music::Tick,dm::ChordEvent> events;
                for(auto event:selected->events)if(event.time>=0&&event.time<length&&event.time<source->length) {
                    event.time-=meter.position(event.time).tick;
                    events.insert_or_assign(event.time,std::move(event));
                }
                Progression progression{selected->key,{}};
                for(auto& [tick,event]:events){(void)tick;progression.events.push_back(std::move(event));}
                if(!progression.events.empty())return progression;
            }
        }
        return {};
    }
    auto segment=source?*source:dm::SegmentView{};
    segment.length=length;segment.meters=meter.events();
    std::optional<std::size_t> signpostTrack;
    std::uint32_t position=UINT32_MAX;
    for(auto& signs:segment.signposts) {
        std::erase_if(signs.events,[&](const auto& e){return e.time<0||e.time>=length;});
        const auto entry=std::find_if(segment.tracks.begin(),segment.tracks.end(),[&](const auto& t){return t.index==signs.index;});
        if(!signs.events.empty()&&entry!=segment.tracks.end()&&(entry->groups&1)&&(!signpostTrack||entry->position<position)) {
            signpostTrack=signs.index;position=entry->position;
        }
    }
    const auto graph=dm::inspectChordMap(map->root());
    return {graph.key,dm::composeChords(segment,graph,signpostTrack,settings.seed,settings.activity)};
}
void appendNotes(std::vector<music::Note>& notes,const StylePreview& phrase,music::Tick begin,music::Tick end,
    music::Tick destination,bool keepPickup) {
    for(auto note:phrase.playback.notes) {
        if(note.time>=end||note.time+note.duration<=begin)continue;
        const auto onset=keepPickup?note.time:std::max(note.time,begin);
        const auto tail=std::min(note.time+note.duration,end);
        if(tail<=onset)continue;
        note.time=destination+onset-begin;note.duration=tail-onset;
        note.logicalTime=destination+note.logicalTime-begin;
        const auto offset=note.time-note.logicalTime;
        if(offset>=INT16_MIN&&offset<=INT16_MAX)note.offset=static_cast<std::int16_t>(offset);
        else {note.logicalTime=note.time;note.offset=0;}
        if(notes.size()==noteLimit)throw std::runtime_error("Generated arrangement exceeds the Sequence note limit");
        notes.push_back(note);
    }
}
std::vector<music::Note> addMotif(const dm::StyleView& view,std::size_t index,StylePreviewOptions& options,
    std::uint32_t seed,music::Tick origin,music::Tick length,std::vector<std::string>& notices) {
    const auto& pattern=view.patterns.at(index);
    if(!pattern.isMotif())throw std::runtime_error("Choose a Motif from this Style");
    const auto authored=pattern.motif.value_or(dm::StyleMotifSettings{});
    const auto sourceLength=dm::stylePatternLength(pattern.settings.meter,pattern.settings.measures);
    const auto loopEnd=authored.loopEnd?authored.loopEnd:sourceLength;
    std::vector<music::Note> notes;
    auto destination=origin;
    std::size_t passes=0;
    const auto appendPass=[&](music::Tick begin,music::Tick end) {
        if(++passes>passLimit)throw std::runtime_error("Too many Motif loops in this arrangement");
        const auto span=std::min(end-begin,length-destination);
        if(span<=0)return;
        options.harmonyOrigin=destination+authored.start-begin;
        options.variationOrigin=destination;
        StyleVariationState variation(seed);
        const auto phrase=stylePhrase(view,index,options,variation);
        appendNotes(notes,phrase,begin,begin+span,destination,false);
        notices.insert(notices.end(),phrase.notices.begin(),phrase.notices.end());
        destination+=span;
    };
    if(authored.repeats&&authored.start<loopEnd) {
        appendPass(authored.start,loopEnd);
        for(std::uint32_t i=0;i<authored.repeats&&destination<length;++i) {
            if(authored.loopStart>=loopEnd)throw std::runtime_error("Motif loop has no duration");
            appendPass(authored.loopStart,loopEnd);
        }
        if(destination<length)appendPass(loopEnd,sourceLength);
    }else appendPass(authored.start,sourceLength);
    return notes;
}
void bindOwnedCollections(Chunk& band,const DocumentSnapshot& style,PlaybackCatalog catalog) {
    const auto instruments=dm::inspectBand(band).instruments;
    for(std::size_t i=0;i<instruments.size();++i) {
        auto instrument=instruments[i];
        if(!instrument.collection)continue;
        const auto ref=dm::bandCollection(*instrument.collection);
        if(ref.filename.empty())continue;
        const auto collectionMatches=[&](const auto& item){
            const auto* id=item.root().find("dlid");
            return item.kind()==dm::Kind::dls&&id&&id->data.size()==16&&ref.identity&&producer::formats::readGuid(id->data,0)==*ref.identity;
        };
        if(std::any_of(catalog.begin(),catalog.end(),collectionMatches))continue;
        const auto resolved=producer::project::resolveReference(style.path(),ref.filename);
        const auto found=std::find_if(catalog.begin(),catalog.end(),[&](const auto& item){
            return item.kind()==dm::Kind::dls&&resolved.path&&item.path()==*resolved.path;
        });
        if(found==catalog.end())throw std::runtime_error("Open the Style's referenced DLS collection in this Project before composing: "+ref.filename);
        const auto* id=found->root().find("dlid");
        if(!id||id->data.size()!=16||(ref.identity&&producer::formats::readGuid(id->data,0)!=*ref.identity))
            throw std::runtime_error("The referenced DLS collection needs a matching identity");
        auto& descriptor=*instrument.collection;
        auto& header=descriptor.find("refh")->data;
        producer::formats::put32(header,16,(producer::formats::read32(header,16)&~16u)|1u);
        if(auto* old=descriptor.find("guid"))old->data=id->data;
        else descriptor.children.push_back(producer::formats::leaf("guid",id->data));
        dm::changeBandInstrument(band,i,instrument);
    }
}
void overlayBand(Chunk& band,const Chunk& motifBand,std::span<const music::Note> primary,std::vector<music::Note>& motif) {
    std::set<std::uint32_t> used;
    for(const auto& note:primary)used.insert(note.channel);
    for(const auto& instrument:dm::inspectBand(band).instruments)used.insert(instrument.pchannel);
    std::map<std::uint32_t,std::uint32_t> channels;
    std::uint32_t free=0;
    for(auto& note:motif) {
        auto [entry,fresh]=channels.try_emplace(note.channel);
        if(fresh) {
            while(used.contains(free))++free;
            entry->second=free;used.insert(free);
        }
        note.channel=entry->second;
    }
    if(used.size()>128)throw std::runtime_error("Arrangement exceeds 128 distinct PChannels");
    for(auto instrument:dm::inspectBand(motifBand).instruments)if(channels.contains(instrument.pchannel)) {
        instrument.pchannel=channels.at(instrument.pchannel);
        dm::insertBandInstrument(band,instrument);
    }
}
}

StyleArrangement composeStylePlayer(const std::string& name,const DocumentSnapshot& source,
    const DocumentSnapshot* chordMap,const DocumentSnapshot* harmonySegment,const dm::StylePlayerSettings& settings,
    PlaybackCatalog catalog,std::optional<producer::formats::Guid> outputIdentity) {
    dm::validateStylePlayerSettings(settings);
    const auto style=dm::inspectStyle(source.root());
    const auto templateView=harmonySegment?std::optional(dm::inspectSegment(harmonySegment->root())):std::nullopt;
    const auto meter=outputMeter(style,templateView?&*templateView:nullptr);
    const auto length=meter.time({settings.measures+1,1,0});
    if(length>INT32_MAX)throw std::runtime_error("Generated arrangement is too long");
    auto chords=progressionFor(chordMap,templateView?&*templateView:nullptr,meter,length,settings);
    StylePreviewOptions options;
    options.harmony.key=chords.key;options.variation=settings.variation;options.filterChordVariations=true;
    for(const auto& event:chords.events)options.harmony.changes.push_back({event.time,event.harmony});
    std::mt19937 random(settings.seed);
    StyleArrangement result;
    const auto commands=buildCommands(settings,meter,length,harmonySegment,random,result.notices);
    PatternSelector selector(random);
    std::map<std::size_t,StyleVariationState> histories;
    std::vector<music::Note> notes;
    std::vector<music::VariationSnapshot> variations;
    for(music::Tick at=0;at<length;) {
        if(result.phrases.size()==passLimit)throw std::runtime_error("Too many Pattern phrases in this arrangement");
        const auto current=std::prev(std::upper_bound(commands.begin(),commands.end(),at,
            [](auto tick,const auto& event){return tick<event.time;}));
        const auto range=static_cast<int>(current->range/2);
        const auto groove=range?std::clamp(int(current->groove)-range+static_cast<int>(uniform(random,range*2+1)),0,100):current->groove;
        const auto index=selector.select(style,*current,static_cast<unsigned>(groove),result.notices);
        const auto& pattern=style.patterns[index].settings;
        auto end=std::min(length,at+dm::stylePatternLength(pattern.meter,pattern.measures));
        for(auto next=std::next(current);next!=commands.end()&&next->time<end;++next)
            if(next->command!=Command::groove||next->range||next->groove<pattern.grooveLow||next->groove>pattern.grooveHigh) {
                end=next->time;break;
            }
        options.harmonyOrigin=at;options.durationLimit=end-at;
        auto& history=histories.try_emplace(index,settings.seed^static_cast<std::uint32_t>(index*0x9e3779b9u)).first->second;
        auto phrase=stylePhrase(style,index,options,history);
        appendNotes(notes,phrase,0,end-at,at,true);
        result.phrases.push_back({at,index,std::move(phrase.variations)});
        variations.push_back({at,std::move(phrase.channelVariations)});
        result.notices.insert(result.notices.end(),phrase.notices.begin(),phrase.notices.end());
        at=end;
    }
    auto output=dm::newSegment(name);
    if(outputIdentity)producer::formats::putGuid(output.find("guid")->data,0,*outputIdentity);
    dm::setSegmentSettings(output,{length,0,0,0,settings.shape==dm::StyleShape::loopable?UINT32_MAX:0});
    dm::setInitialTempo(output,style.settings.tempo);
    dm::setMeterEvent(output,1,0,meter.events().front());
    for(const auto& event:meter.events())if(event.time>0&&event.time<length)dm::setMeterEvent(output,1,{},event);
    const auto bands=dm::inspectStyleBands(source.root());
    const auto firstBand=std::find_if(bands.begin(),bands.end(),[](const auto& b){return b.address.scope==dm::BandScope::style;});
    std::optional<dm::BandAddress> address;
    if(settings.band)address=dm::BandAddress::styleBand(*settings.band);
    else if(firstBand!=bands.end())address=firstBand->address;
    auto band=address?dm::bandAt(source.root(),*address):dm::newBand("StylePlayer",false);
    auto bandIdentity=producer::formats::readGuid(output.find("guid")->data,0);
    bandIdentity.back()^=0x42;
    if(auto* identity=band.find("guid"))identity->data.assign(bandIdentity.begin(),bandIdentity.end());
    else band.children.push_back(producer::formats::leaf("guid",{bandIdentity.begin(),bandIdentity.end()}));
    bindOwnedCollections(band,source,catalog);
    if(settings.motif) {
        const auto index=*settings.motif;
        const auto at=meter.time({settings.motifMeasure,1,0});
        auto motif=addMotif(style,index,options,settings.seed^0x80764u,at,length,result.notices);
        if(!motif.empty()) {
            auto motifBand=style.patterns[index].hasBand?dm::bandAt(source.root(),dm::BandAddress::motifBand(index)):band;
            bindOwnedCollections(motifBand,source,catalog);
            overlayBand(band,motifBand,notes,motif);
            dm::fillSequenceTrack(output,dm::addTrack(output,dm::TrackType::sequence),std::move(motif));
        }
    }
    if(notes.empty()&&dm::inspectSegment(output).notes.empty())throw std::runtime_error("The selected Style settings generated no playable notes");
    dm::fillSequenceTrack(output,2,std::move(notes));
    dm::setBandEvent(output,3,0,0,0,band);
    const auto chordTrack=dm::addTrack(output,dm::TrackType::chords);
    dm::replaceChordEvents(output,chordTrack,chords.key,chords.events);
    dm::writeCommands(output,commands);
    const dm::StylePlayerRecipe recipe{dm::stylePlayerRuleVersion,settings,reference(source),
        chordMap?std::optional(reference(*chordMap)):std::nullopt,
        harmonySegment?std::optional(reference(*harmonySegment)):std::nullopt,std::move(variations)};
    dm::addStyleReference(output,dm::Kind::style,recipe.style);
    if(recipe.chordMap)dm::addStyleReference(output,dm::Kind::chordMap,*recipe.chordMap);
    dm::setStylePlayerRecipe(output,recipe);
    std::sort(result.notices.begin(),result.notices.end());
    result.notices.erase(std::unique(result.notices.begin(),result.notices.end()),result.notices.end());
    result.segment=std::move(output);
    return result;
}
}
