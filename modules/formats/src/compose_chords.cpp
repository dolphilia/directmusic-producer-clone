#include <producer/formats/compose_chords.h>
#include <producer/formats/directmusic.h>
#include <algorithm>
#include <map>
#include <random>
#include <stdexcept>

namespace producer::formats::directmusic {
namespace {
constexpr std::size_t maxBeatCount=65536,maxStates=2000000,maxChecks=20000000;
struct Edge {std::size_t target,minimum,maximum;unsigned weight;};
struct Anchor {
    bool cadence;
    std::vector<const ChordMapSignpost*> choices;
};
struct SignpostAnchor {
    music::Tick time,cadenceStart,cadenceThirdBeat;
    bool cadence;
    std::vector<const ChordMapSignpost*> candidates;
};
struct Choice {const Edge* edge;std::vector<std::size_t> times;};
struct RouteStep {std::size_t target,beat;};

std::vector<music::Tick> beatPositions(const music::MeterMap& meter,music::Tick length) {
    std::vector<music::Tick> result;
    const auto& changes=meter.events();
    for(std::size_t i=0;i<changes.size()&&changes[i].time<length;++i) {
        const auto end=i+1<changes.size()?std::min(length,changes[i+1].time):length;
        const auto beat=meter.beatLength(changes[i].time);
        for(auto at=changes[i].time;at<end;at+=beat) {
            if(result.size()==maxBeatCount)throw std::runtime_error("Segment exceeds the Chord composition beat limit");
            result.push_back(at);
        }
    }
    return result;
}
ChordEvent makeChord(const ChordMapChord& value,music::Tick time) {
    ChordEvent result;
    result.time=time;result.name=value.name;
    result.harmony.subChords.clear();
    for(const auto& sub:value.subChords)result.harmony.subChords.push_back(sub.harmony);
    return result;
}
std::uint64_t draw(std::mt19937& random,std::uint64_t range) {
    std::uint64_t value;
    const auto threshold=(std::uint64_t{0}-range)%range;
    do {value=(std::uint64_t{random()}<<32)|random();}while(value<threshold);
    return value%range;
}
SignpostAnchor signpostAnchor(const SignpostEvent& marker,const ChordMapView& map,
    const music::MeterMap& meter,music::Tick length,music::Tick previous,std::size_t& checks) {
    if(marker.time<0||marker.time>=length)throw std::runtime_error("A SignPost is outside the Segment");
    const auto at=meter.measureStart(marker.time);
    if(at==previous)throw std::runtime_error("Two SignPosts occupy the same measure");
    const auto cadenceStart=at>0?meter.measureStart(at-1):at;
    const auto cadenceThirdBeat=cadenceStart+2*meter.beatLength(cadenceStart);
    // A Signpost-only progression beginning at bar 2 leaves the opening measure empty.
    const bool openingPickup=previous<0&&at>0&&cadenceStart==0;
    const bool cadence=(marker.chords&signpostCadence)!=0&&!openingPickup;
    SignpostAnchor result{at,cadenceStart,cadenceThirdBeat,cadence,{}};
    bool cadenceOverlap=false;
    for(const auto& sign:map.signposts) {
        if(++checks>maxChecks)throw std::runtime_error("ChordMap SignPost search capacity exceeded");
        if(!(sign.groups&marker.chords&signpostGroupMask))continue;
        if(cadence&&!sign.cadences.empty()&&
            (cadenceStart>=at||cadenceStart<=previous||(sign.cadences.size()>1&&cadenceThirdBeat>=at))) {
            cadenceOverlap=true;
            continue;
        }
        result.candidates.push_back(&sign);
    }
    if(result.candidates.empty()) {
        if(cadenceOverlap)throw std::runtime_error("A SignPost cadence overlaps the preceding SignPost or Segment start");
        throw std::runtime_error("No ChordMap chord matches SignPost "+signpostGroups(marker.chords)+
            " at measure "+std::to_string(meter.position(at).measure));
    }
    return result;
}
template<class Emit>
void emitSignpost(const SignpostAnchor& anchor,const ChordMapSignpost& sign,Emit emit) {
    if(anchor.cadence&&!sign.cadences.empty()) {
        emit(makeChord(sign.cadences.front(),anchor.cadenceStart));
        if(sign.cadences.size()>1)emit(makeChord(sign.cadences[1],anchor.cadenceThirdBeat));
    }
    emit(makeChord(sign.chord,anchor.time));
}
std::vector<ChordEvent> composeSignposts(const std::vector<SignpostEvent>& markers,
    const ChordMapView& map,const music::MeterMap& meter,music::Tick length,std::optional<std::uint32_t> seed) {
    std::size_t checks=0;
    music::Tick previous=-1;
    std::vector<ChordEvent> result;
    std::mt19937 random(seed.value_or(0));
    for(const auto& marker:markers) {
        const auto anchor=signpostAnchor(marker,map,meter,length,previous,checks);
        const auto& choices=anchor.candidates;
        const auto& sign=*choices[seed?draw(random,choices.size()):0];
        emitSignpost(anchor,sign,[&](auto event){result.push_back(std::move(event));});
        previous=anchor.time;
    }
    return result;
}
const Choice& choose(std::mt19937& random,const std::vector<Choice>& candidates) {
    std::uint64_t total=0;
    for(const auto& item:candidates)total+=item.edge->weight;
    auto sample=draw(random,total);
    for(const auto& item:candidates) {
        if(sample<item.edge->weight)return item;
        sample-=item.edge->weight;
    }
    throw std::logic_error("Invalid ChordMap weight total");
}
void countRouteCheck(std::size_t& checks) {
    if(++checks>maxChecks)throw std::runtime_error("ChordMap route search capacity exceeded");
}
bool reaches(const std::vector<Edge>& edges,std::size_t at,std::size_t limit,std::size_t nodes,
    const std::vector<bool>& reachable,std::size_t& checks) {
    for(const auto& edge:edges) {
        countRouteCheck(checks);
        if(edge.target==SIZE_MAX)continue;
        for(auto duration=edge.minimum;duration<=std::min(edge.maximum,limit-at);++duration) {
            countRouteCheck(checks);
            if(reachable[(at+duration)*nodes+edge.target])return true;
        }
    }
    return false;
}
std::optional<RouteStep> chooseStep(const std::vector<Edge>& edges,std::size_t at,std::size_t limit,
    std::size_t nodes,const std::vector<bool>* reachable,std::mt19937& random,
    std::optional<unsigned> activity,std::size_t& checks) {
    std::vector<Choice> candidates;
    for(const auto& edge:edges) {
        countRouteCheck(checks);
        if(edge.target==SIZE_MAX) {
            if(!reachable)candidates.push_back({&edge,{at}});
            continue;
        }
        Choice option{&edge,{}};
        for(auto duration=edge.minimum;duration<=std::min(edge.maximum,limit-at);++duration) {
            countRouteCheck(checks);
            if(!reachable||(*reachable)[(at+duration)*nodes+edge.target])option.times.push_back(at+duration);
        }
        if(!option.times.empty())candidates.push_back(std::move(option));
    }
    if(candidates.empty())return {};
    const auto& chosen=choose(random,candidates);
    if(chosen.edge->target==SIZE_MAX)return {};
    if(!activity)return RouteStep{chosen.edge->target,chosen.times[draw(random,chosen.times.size())]};
    const auto preferred=at+(std::size_t{1}<<*activity);
    const auto distance=[&](auto time){return preferred>time?preferred-time:time-preferred;};
    const auto beat=*std::min_element(chosen.times.begin(),chosen.times.end(),
        [&](auto a,auto b){return distance(a)<distance(b);});
    return RouteStep{chosen.edge->target,beat};
}

std::vector<ChordEvent> composeBetweenSignposts(const std::vector<SignpostEvent>& markers,
    const ChordMapView& map,const music::MeterMap& meter,music::Tick length,
    const std::vector<std::vector<Edge>>& edges,const std::vector<music::Tick>& beats,
    std::optional<std::uint32_t> seed,std::optional<unsigned> activity,std::size_t& checks) {
    const auto nodes=map.nodes.size();
    const auto anchorBeat=[&](music::Tick time){
        const auto beat=std::lower_bound(beats.begin(),beats.end(),time);
        if(beat==beats.end()||*beat!=time)throw std::runtime_error("A SignPost has no matching measure");
        return static_cast<std::size_t>(beat-beats.begin());
    };
    std::map<music::Tick,ChordEvent> authored;
    const auto write=[&](auto event){authored.insert_or_assign(event.time,std::move(event));};
    std::mt19937 random(seed.value_or(0));
    const auto first=signpostAnchor(markers.front(),map,meter,length,-1,checks);
    auto current=first.candidates.front();
    auto start=anchorBeat(first.time);
    emitSignpost(first,*current,write);
    for(std::size_t i=1;i<markers.size();++i) {
        const auto next=signpostAnchor(markers[i],map,meter,length,beats[start],checks);
        const auto end=anchorBeat(next.time);
        const auto duration=end-start;
        if(duration+1>maxStates/nodes)throw std::runtime_error("ChordMap progression exceeds composition search capacity");

        std::vector<const ChordMapSignpost*> endings(nodes);
        std::vector<bool> reachable((duration+1)*nodes);
        for(std::size_t j=0;j<nodes;++j) {
            const auto& node=map.nodes[j];
            if(!(node.flags&chordMapEndSignpost))continue;
            const auto match=std::ranges::find_if(next.candidates,[&](const auto* sign){
                countRouteCheck(checks);
                return sameChordMapHarmony(node.chord,sign->chord);
            });
            if(match!=next.candidates.end()){
                endings[j]=*match;
                reachable[duration*nodes+j]=true;
            }
        }
        for(std::size_t at=duration;at>0;) {
            --at;
            for(std::size_t j=0;j<nodes;++j){
                countRouteCheck(checks);
                reachable[at*nodes+j]=reaches(edges[j],at,duration,nodes,reachable,checks);
            }
        }
        std::vector<std::size_t> starts;
        for(std::size_t j=0;j<nodes;++j)
            if(reachable[j]&&(map.nodes[j].flags&chordMapStartSignpost)&&
                sameChordMapHarmony(map.nodes[j].chord,current->chord))starts.push_back(j);

        // Use the first eligible row at an isolated Signpost. A connected interval supplies its own ending.
        current=next.candidates.front();
        if(!starts.empty()){
            auto node=starts[draw(random,starts.size())];
            for(std::size_t at=0;at<duration;){
                const auto step=chooseStep(edges[node],at,duration,nodes,&reachable,random,activity,checks);
                if(!step)throw std::logic_error("ChordMap reachability disagrees with the selected route");
                at=step->beat;
                node=step->target;
                if(at<duration)write(makeChord(map.nodes[node].chord,beats[start+at]));
            }
            current=endings[node];
        }
        emitSignpost(next,*current,write);
        start=end;
    }
    std::vector<ChordEvent> result;
    result.reserve(authored.size());
    for(auto& [time,event]:authored){(void)time;result.push_back(std::move(event));}
    return result;
}
}

bool hasChordMapSignpostRoles(const ChordMapView& map) {
    return std::ranges::any_of(map.nodes,[](const auto& node){
        return (node.flags&(chordMapStartSignpost|chordMapEndSignpost))!=0;
    });
}
std::vector<ChordEvent> composeChords(const SegmentView& segment,const ChordMapView& map,
    std::optional<std::size_t> track,std::optional<std::uint32_t> seed,std::optional<unsigned> activity,ChordMapRoute route) {
    const auto markerTrack=std::find_if(segment.signposts.begin(),segment.signposts.end(),[&](const auto& item){return item.index==track;});
    if(track&&(markerTrack==segment.signposts.end()||markerTrack->events.empty()))
        throw std::runtime_error("Place at least one SignPost on the selected Track");
    if(activity&&*activity>3)throw std::runtime_error("Choose harmonic Activity from 0 to 3");
    const auto meter=trackMeter(segment,track.value_or(SIZE_MAX));
    auto markers=track?markerTrack->events:std::vector<SignpostEvent>{};
    std::stable_sort(markers.begin(),markers.end(),[](const auto& a,const auto& b){return a.time<b.time;});
    if(map.nodes.empty()) {
        if(!track)throw std::runtime_error("Add ChordMap nodes before composing");
        return composeSignposts(markers,map,meter,segment.length,seed);
    }
    const auto beats=beatPositions(meter,segment.length);
    if(beats.empty())throw std::runtime_error("Chord composition needs a non-empty Segment");
    const auto nodes=map.nodes.size();
    std::map<std::uint16_t,std::size_t> ids;
    for(std::size_t i=0;i<nodes;++i)ids.emplace(map.nodes[i].id,i);
    std::vector<std::vector<Edge>> edges(nodes);
    for(std::size_t i=0;i<nodes;++i)for(const auto& edge:map.nodes[i].connections) {
        if(!edge.weight)continue;
        const auto minimum=std::max<std::size_t>(1,edge.minBeats);
        if(edge.maxBeats<minimum)continue;
        if(!edge.destination){edges[i].push_back({SIZE_MAX,minimum,edge.maxBeats,edge.weight});continue;}
        const auto found=ids.find(edge.destination);
        if(found!=ids.end())edges[i].push_back({found->second,minimum,edge.maxBeats,edge.weight});
    }
    std::size_t checks=0;
    if(route==ChordMapRoute::betweenSignposts&&!markers.empty()){
        // The saved connector order is for the designer. Keep weighted choices
        // reproducible when the same routes are authored in a different order.
        for(auto& outgoing:edges)
            std::ranges::stable_sort(outgoing,{},&Edge::target);
        return composeBetweenSignposts(markers,map,meter,segment.length,edges,beats,seed,activity,checks);
    }
    std::map<std::size_t,Anchor> anchors;
    for(const auto& marker:markers) {
        if(marker.time<0||marker.time>=segment.length)throw std::runtime_error("A SignPost is outside the Segment");
        const auto at=std::lower_bound(beats.begin(),beats.end(),meter.measureStart(marker.time));
        if(at==beats.end())throw std::runtime_error("A SignPost has no matching measure");
        const auto beat=static_cast<std::size_t>(at-beats.begin());
        Anchor anchor{(marker.chords&signpostCadence)!=0,std::vector<const ChordMapSignpost*>(nodes)};
        if(anchors.contains(beat))throw std::runtime_error("Two SignPosts occupy the same measure");
        if(anchors.size()+1>maxStates/nodes)throw std::runtime_error("ChordMap and SignPost set exceeds composition capacity");
        const auto earliest=anchors.empty()?0:anchors.rbegin()->first+1;
        bool cadenceOverlap=false;
        for(const auto& sign:map.signposts)if(sign.groups&marker.chords&signpostGroupMask) {
            const auto cadence=anchor.cadence?std::min<std::size_t>(2,sign.cadences.size()):0;
            for(std::size_t i=0;i<nodes;++i) {
                if(++checks>maxChecks)throw std::runtime_error("ChordMap SignPost search capacity exceeded");
                if(anchor.choices[i]||!sameChordMapHarmony(sign.chord,map.nodes[i].chord))continue;
                if(cadence>beat-earliest)cadenceOverlap=true;
                else anchor.choices[i]=&sign;
            }
        }
        if(std::none_of(anchor.choices.begin(),anchor.choices.end(),[](auto* value){return value!=nullptr;})) {
            if(cadenceOverlap)throw std::runtime_error("A SignPost cadence overlaps the preceding SignPost or Segment start");
            throw std::runtime_error("No ChordMap node matches SignPost "+signpostGroups(marker.chords)+" at measure "+std::to_string(meter.position(*at).measure));
        }
        anchors.emplace(beat,std::move(anchor));
    }
    const auto last=anchors.empty()?0:anchors.rbegin()->first;
    if(last+1>maxStates/nodes)throw std::runtime_error("ChordMap progression exceeds composition search capacity");
    std::vector<bool> reachable((last+1)*nodes);
    std::vector<std::size_t> nextAnchor(last+1,last);
    auto next=last;
    for(std::size_t offset=last+1;offset>0;--offset) {
        const auto at=offset-1;
        nextAnchor[at]=next;
        const auto anchor=anchors.find(at);
        if(anchor!=anchors.end())next=at;
        for(std::size_t i=0;i<nodes;++i) {
            if(anchor!=anchors.end()&&!anchor->second.choices[i])continue;
            if(at==last){reachable[at*nodes+i]=true;continue;}
            reachable[at*nodes+i]=reaches(edges[i],at,nextAnchor[at],nodes,reachable,checks);
        }
    }
    std::vector<std::size_t> starts;
    for(std::size_t i=0;i<nodes;++i)if(reachable[i])starts.push_back(i);
    if(starts.empty())throw std::runtime_error("No ChordMap route reaches every SignPost at its specified measure");
    if(anchors.empty()) {
        auto moving=starts;
        std::erase_if(moving,[&](auto i){return std::none_of(edges[i].begin(),edges[i].end(),
            [&](const auto& edge){return edge.target!=SIZE_MAX&&edge.minimum<beats.size();});});
        if(!moving.empty())starts=std::move(moving);
        if(!map.signposts.empty()) {
            auto signedStarts=starts;
            std::erase_if(signedStarts,[&](auto i){return !sameChordMapHarmony(map.signposts.front().chord,map.nodes[i].chord);});
            if(!signedStarts.empty())starts=std::move(signedStarts);
        }
    }
    std::mt19937 random(seed.value_or(0));
    auto node=starts[draw(random,starts.size())];
    std::map<std::size_t,ChordEvent> authored;
    for(std::size_t at=0;at<beats.size();) {
        authored[at]=makeChord(map.nodes[node].chord,beats[at]);
        if(const auto anchor=anchors.find(at);anchor!=anchors.end()) {
            const auto* sign=anchor->second.choices[node];
            if(anchor->second.cadence) {
                const auto count=std::min<std::size_t>(2,sign->cadences.size());
                for(std::size_t i=0;i<count;++i)authored[at-count+i]=makeChord(sign->cadences[i],beats[at-count+i]);
            }
        }
        const bool required=at<last;
        const auto end=required?nextAnchor[at]:beats.size()-1;
        const auto step=chooseStep(edges[node],at,end,nodes,required?&reachable:nullptr,random,activity,checks);
        if(!step)break;
        at=step->beat;
        node=step->target;
    }
    std::vector<ChordEvent> result;
    result.reserve(authored.size());
    for(auto& [beat,event]:authored){(void)beat;result.push_back(std::move(event));}
    return result;
}
}
