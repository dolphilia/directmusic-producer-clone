#include <producer/formats/directmusic.h>
#include <producer/formats/style.h>
#include <algorithm>
#include <iterator>
#include <map>
#include <set>
#include <stdexcept>

namespace producer::formats::directmusic {
namespace {
constexpr std::size_t chordSize=40,subChordSize=20;
constexpr std::size_t maxEditedSubChords=8;

// Producer editor data for hidden chord changes, keyed by native clock time.
bool isChordRhythmChunk(const Chunk& chunk) {
    return chunk.id=="crrh"&&chunk.data.size()>=4&&chunk.data.size()%4==0&&read32(chunk.data,0)==1;
}
std::set<music::Tick> hiddenChordTimes(const Chunk& list) {
    std::set<music::Tick> result;
    const auto chunk=std::ranges::find_if(list.children,isChordRhythmChunk);
    if(chunk!=list.children.end())
        for(std::size_t at=4;at<chunk->data.size();at+=4)result.insert(readSigned32(chunk->data,at));
    return result;
}
void writeHiddenChordTimes(Chunk& list,const std::set<music::Tick>& times) {
    auto chunk=std::ranges::find_if(list.children,isChordRhythmChunk);
    if(times.empty()) {
        if(chunk!=list.children.end())list.children.erase(chunk);
        return;
    }
    Bytes bytes(4+times.size()*4);
    put32(bytes,0,1);
    std::size_t at=4;
    for(const auto time:times) {
        put32(bytes,at,static_cast<std::uint32_t>(time));
        at+=4;
    }
    if(chunk==list.children.end())list.children.push_back(leaf("crrh",std::move(bytes)));
    else chunk->data=std::move(bytes);
}
void updateHiddenChordTime(Chunk& list,std::optional<music::Tick> before,music::Tick after,bool hidden) {
    auto times=hiddenChordTimes(list);
    bool changed=false;
    if(before&&(!hidden||*before!=after))changed=times.erase(*before)!=0;
    if(hidden)changed=times.insert(after).second||changed;
    if(changed)writeHiddenChordTimes(list,times);
}

template<class C> auto& uniqueChunk(C& parent,const std::string& id,const std::string& type={}) {
    auto* found=parent.find(id,type);
    if(!found||std::count_if(parent.children.begin(),parent.children.end(),
        [&](const auto& c){return c.id==id&&(type.empty()||c.type==type);})!=1)
        throw std::runtime_error("Missing or ambiguous "+id+type);
    return *found;
}
template<class C> auto& chordList(C& root,std::size_t track) {
    auto& item=uniqueChunk(root,"LIST","trkl").children.at(track);
    if(item.id!="RIFF"||item.type!="DMTK"||read32(uniqueChunk(item,"trkh").data,0)!=chordTrackClass)
        throw std::runtime_error("Expected a Chord Track");
    return uniqueChunk(item,"LIST","cord");
}
auto bodyAt(Chunk& list,std::size_t event) {
    for(auto it=list.children.begin();it!=list.children.end();++it)
        if(it->id=="crdb"&&event--==0)return it;
    throw std::runtime_error("Chord event index out of range");
}
struct Layout {std::size_t header,count,stride,start,end;};
Layout layout(ByteView bytes) {
    const std::size_t header=read32(bytes,0);
    if(bytes.size()<12||header<chordSize||header>bytes.size()-12)
        throw std::runtime_error("Invalid Chord header size");
    const std::size_t count=read32(bytes,header+4),stride=read32(bytes,header+8),start=header+12;
    if(stride<subChordSize||count>32||count>(bytes.size()-start)/stride)
        throw std::runtime_error("Invalid SubChord records");
    return {header,count,stride,start,start+count*stride};
}
std::string chordName(ByteView bytes) {
    for(std::size_t end=4;end<36;end+=2)
        if(read16(bytes,end)==0)return decodeUtf16le(bytes.subspan(4,end-2));
    Bytes terminated(bytes.begin()+4,bytes.begin()+36);
    terminated.resize(34);
    return decodeUtf16le(terminated);
}
ChordEvent readEvent(ByteView bytes) {
    const auto sizes=layout(bytes);
    ChordEvent event;
    event.name=chordName(bytes);
    event.time=readSigned32(bytes,36);event.measure=read16(bytes,40);event.beat=bytes[42];
    event.harmony.flags=bytes[43];
    event.harmony.subChords.clear();
    for(std::size_t i=0;i<sizes.count;++i) {
        const auto at=sizes.start+i*sizes.stride;
        event.harmony.subChords.push_back({read32(bytes,at),read32(bytes,at+4),read32(bytes,at+8),
            read32(bytes,at+12),bytes[at+16],bytes[at+17]});
    }
    return event;
}
Chunk writeEvent(const ChordEvent& event,const Chunk* previous,std::optional<std::size_t> splitSource={}) {
    const auto sizes=previous?layout(previous->data):Layout{chordSize,0,subChordSize,52,52};
    const auto& subs=event.harmony.subChords;
    if(subs.size()>std::max(maxEditedSubChords,sizes.count))
        throw std::runtime_error("A Chord supports up to eight SubChords");
    const auto old=previous?readEvent(previous->data):ChordEvent{};
    Bytes bytes(sizes.start+subs.size()*sizes.stride);
    if(previous)std::copy_n(previous->data.begin(),sizes.start,bytes.begin());
    put32(bytes,0,static_cast<std::uint32_t>(sizes.header));
    if(!previous||event.name!=old.name) {
        const auto name=utf16le(event.name);
        if(name.size()>34)throw std::runtime_error("Chord Name fits at most 16 UTF-16 units");
        std::fill(bytes.begin()+4,bytes.begin()+36,0);
        std::copy_n(name.begin(),std::min<std::size_t>(name.size(),32),bytes.begin()+4);
    }
    put32(bytes,36,static_cast<std::uint32_t>(event.time));put16(bytes,40,event.measure);
    bytes[42]=event.beat;bytes[43]=event.harmony.flags;
    put32(bytes,sizes.header+4,static_cast<std::uint32_t>(subs.size()));
    put32(bytes,sizes.header+8,static_cast<std::uint32_t>(sizes.stride));
    for(std::size_t i=0;i<subs.size();++i) {
        const auto source=i==sizes.count?splitSource.value_or(i):i;
        const auto at=sizes.start+i*sizes.stride;
        const auto& sub=subs[i];
        const auto baseline=source<sizes.count?old.harmony.subChords[source]:music::SubChord{};
        if((sub.root>23&&sub.root!=baseline.root)||(sub.scaleRoot>23&&sub.scaleRoot!=baseline.scaleRoot)
            ||((sub.chord&0xff000000u)&&sub.chord!=baseline.chord)||((sub.scale&0xff000000u)&&sub.scale!=baseline.scale))
            throw std::runtime_error("Chord and scale need roots from 0 to 23 and 24-bit patterns");
        if(source<sizes.count)
            std::copy_n(previous->data.begin()+sizes.start+source*sizes.stride,sizes.stride,bytes.begin()+at);
        put32(bytes,at,sub.chord);put32(bytes,at+4,sub.scale);put32(bytes,at+8,sub.inversions);
        put32(bytes,at+12,sub.levels);bytes[at+16]=sub.root;bytes[at+17]=sub.scaleRoot;
    }
    if(previous)bytes.insert(bytes.end(),previous->data.begin()+sizes.end,previous->data.end());
    auto body=leaf("crdb",std::move(bytes));
    if(previous)body.padding=previous->padding;
    return body;
}
const TrackInfo* firstTrack(const SegmentView& segment,std::uint32_t type,std::uint32_t groups) {
    const TrackInfo* first=nullptr;
    for(const auto& track:segment.tracks)
        if(track.classId==type&&(track.groups&groups)&&(!first||track.position<first->position))first=&track;
    return first;
}
}

Chunk newChordList() {
    Bytes key(4);put32(key,0,music::majorScale);
    return container("LIST","cord",{leaf("crdh",std::move(key))});
}
ChordTrack inspectChordList(const Chunk& list,std::size_t index) {
    const auto key=read32(uniqueChunk(list,"crdh").data,0);
    ChordTrack result{index,{static_cast<std::uint8_t>(key>>24),key&music::harmonyPatternMask},{}};
    const auto hidden=hiddenChordTimes(list);
    for(const auto& child:list.children)if(child.id=="crdb") {
        auto event=readEvent(child.data);
        event.hiddenFromChordRhythm=hidden.contains(event.time);
        result.events.push_back(std::move(event));
    }
    return result;
}
namespace {
std::optional<music::MeterMap> meterForTrack(const SegmentView& segment,std::size_t track) {
    std::vector<music::Meter> events;
    for(const auto& ref:segment.meterEvents)if(ref.track==track)events.push_back(ref.meter);
    try{return music::MeterMap(std::move(events));}
    catch(const std::runtime_error&){return {};}
}
std::optional<music::MeterMap> meterForGroups(const SegmentView& segment,std::uint32_t groups) {
    if(const auto* meter=firstTrack(segment,meterTrackClass,groups))return meterForTrack(segment,meter->index);
    return {};
}
}
music::MeterMap trackMeter(const SegmentView& segment,std::size_t track) {
    const auto target=std::find_if(segment.tracks.begin(),segment.tracks.end(),[&](const auto& t){return t.index==track;});
    if(target!=segment.tracks.end()){
        auto meter=target->classId==meterTrackClass?meterForTrack(segment,track):meterForGroups(segment,target->groups);
        if(meter)return std::move(*meter);
        if(target->classId==sequenceTrackClass)return music::MeterMap{};
    }
    return music::MeterMap(segment.meters);
}
music::MeterMap segmentPropertyMeter(const SegmentView& segment) {
    if(auto meter=meterForGroups(segment,std::uint32_t{1}<<(segment.propertyMeterGroup-1)))return std::move(*meter);
    return music::MeterMap{};
}
namespace {
music::HarmonyTimeline harmonyTimeline(const ChordTrack& track,music::Tick length,music::Tick origin) {
    music::HarmonyTimeline result{track.key,{}};
    for(const auto& chord:track.events)
        if(chord.time<length)result.changes.push_back({chord.time-origin,chord.harmony});
    std::stable_sort(result.changes.begin(),result.changes.end(),[](const auto& a,const auto& b){return a.time<b.time;});
    return result;
}
}
music::HarmonyTimeline segmentHarmony(const SegmentView& segment,music::Tick origin,std::uint32_t groups) {
    const auto* selected=firstTrack(segment,chordTrackClass,groups);
    if(!selected)return {};
    const auto track=std::find_if(segment.chords.begin(),segment.chords.end(),[&](const auto& t){return t.index==selected->index;});
    if(track==segment.chords.end())return {};
    return harmonyTimeline(*track,segment.length,std::clamp<music::Tick>(origin,0,segment.length));
}
std::vector<music::GroupedHarmony> segmentHarmonyTracks(const SegmentView& segment) {
    std::vector<const TrackInfo*> ordered;
    for(const auto& info:segment.tracks)if(info.classId==chordTrackClass&&info.groups)ordered.push_back(&info);
    std::stable_sort(ordered.begin(),ordered.end(),[](const auto* a,const auto* b){return a->position<b->position;});
    std::vector<music::GroupedHarmony> result;
    for(const auto* info:ordered){
        const auto track=std::find_if(segment.chords.begin(),segment.chords.end(),[&](const auto& t){return t.index==info->index;});
        if(track!=segment.chords.end())result.push_back({info->groups,harmonyTimeline(*track,segment.length,0)});
    }
    return result;
}
void setChordKey(Chunk& root,std::size_t track,music::ChordKey key) {
    auto& bytes=uniqueChunk(chordList(root,track),"crdh").data;
    const auto old=read32(bytes,0);
    if((key.root>23&&key.root!=old>>24)||key.scale>music::harmonyPatternMask)
        throw std::runtime_error("Key needs a root from 0 to 23 and a 24-bit scale");
    put32(bytes,0,(std::uint32_t{key.root}<<24)|key.scale);
}
std::size_t setChordEvent(Chunk& root,std::size_t track,std::optional<std::size_t> index,ChordEvent event) {
    auto& list=chordList(root,track);
    const auto old=index?bodyAt(list,*index):list.children.end();
    const auto previous=old!=list.children.end()?&*old:nullptr;
    const auto oldTime=previous?std::optional<music::Tick>{readSigned32(previous->data,36)}:std::nullopt;
    if(previous&&event.time==readSigned32(previous->data,36)) {
        event.measure=read16(previous->data,40);event.beat=previous->data[42];
        *old=writeEvent(event,previous);
        updateHiddenChordTime(list,oldTime,event.time,event.hiddenFromChordRhythm);
        return *index;
    }
    const auto segment=inspectSegment(root);
    if(event.time<0||event.time>=segment.length)throw std::runtime_error("Place the Chord inside the Segment");
    const auto position=trackMeter(segment,track).position(event.time);
    if(position.measure<1||position.measure>65536)throw std::runtime_error("Chord measure exceeds the native range");
    event.time-=position.tick;
    event.measure=static_cast<std::uint16_t>(position.measure-1);
    event.beat=static_cast<std::uint8_t>(position.beat-1);
    for(auto it=list.children.begin();it!=list.children.end();++it) {
        if(it==old||it->id!="crdb")continue;
        if(readSigned32(it->data,36)==event.time)throw std::runtime_error("A Chord already occupies this beat");
    }
    auto body=writeEvent(event,previous);
    if(previous)list.children.erase(old);
    const auto after=std::find_if(list.children.begin(),list.children.end(),
        [&](const auto& c){return c.id=="crdb"&&readSigned32(c.data,36)>event.time;});
    const auto result=std::count_if(list.children.begin(),after,[](const auto& c){return c.id=="crdb";});
    list.children.insert(after,std::move(body));
    updateHiddenChordTime(list,oldTime,event.time,event.hiddenFromChordRhythm);
    return static_cast<std::size_t>(result);
}
void exchangeChordEvents(Chunk& root,std::size_t track,std::size_t first,std::size_t second) {
    if(first==second)return;
    auto& list=chordList(root,track);
    auto& a=*bodyAt(list,first);
    auto& b=*bodyAt(list,second);
    const auto aTime=readEvent(a.data).time,bTime=readEvent(b.data).time;
    auto hidden=hiddenChordTimes(list);
    const bool aHidden=hidden.contains(aTime),bHidden=hidden.contains(bTime);
    if(aHidden!=bHidden){
        hidden.erase(aHidden?aTime:bTime);
        hidden.insert(aHidden?bTime:aTime);
    }
    std::swap_ranges(a.data.begin()+36,a.data.begin()+43,b.data.begin()+36);
    std::swap(a,b);
    if(aHidden!=bHidden)writeHiddenChordTimes(list,hidden);
}
void setChordLevel(Chunk& root,std::size_t track,std::size_t index,unsigned level,music::SubChord value) {
    if(level>=32)throw std::runtime_error("SubChord Level is outside the native range");
    auto& body=*bodyAt(chordList(root,track),index);
    auto event=readEvent(body.data);
    auto& subs=event.harmony.subChords;
    const auto mask=std::uint32_t{1}<<level;
    const auto selected=music::subChordForLevel(event.harmony,level);
    std::optional<std::size_t> split;
    if(selected) {
        auto& original=subs[*selected];
        value.levels=original.levels;
        if(value==original)return;
        if(original.levels!=mask) {
            original.levels&=~mask;value.levels=mask;
            split=selected;subs.push_back(value);
        }else original=value;
    } else {
        if(std::any_of(subs.begin(),subs.end(),[&](const auto& sub){return (sub.levels&mask)!=0;}))
            throw std::runtime_error("Multiple SubChords claim this Level");
        value.levels=mask;subs.push_back(value);
    }
    body=writeEvent(event,&body,split);
}
void preserveEmbeddedPatternPitches(Chunk& root,const SegmentView& before,std::size_t chordTrack) {
    const auto after=inspectSegment(root);
    const auto chordInfo=std::ranges::find(before.tracks,chordTrack,&TrackInfo::index);
    if(chordInfo==before.tracks.end())return;
    for(const auto& track:before.tracks){
        if(track.classId!=patternTrackClass||!(track.groups&chordInfo->groups))continue;
        const auto oldHarmony=segmentHarmony(before,0,track.groups);
        const auto newHarmony=segmentHarmony(after,0,track.groups);
        auto& payload=patternTrackAt(root,track.index);
        const auto style=inspectStyle(payload);
        if(style.patterns.empty())continue;
        const auto& references=style.patterns.at(0).parts;
        using Values=std::vector<std::uint16_t>;
        std::vector<Values> replacements;
        std::map<std::size_t,std::size_t> firstReference;
        for(std::size_t i=0;i<references.size();++i){
            const auto& ref=references[i];
            const auto& part=style.parts.at(ref.part);
            auto& values=replacements.emplace_back();
            values.reserve(part.notes.size());
            for(const auto& note:part.notes){
                auto value=note.musicValue;
                const auto oldPitch=styleNotePitch(part,note,ref.subChordLevel,oldHarmony);
                const auto newPitch=styleNotePitch(part,note,ref.subChordLevel,newHarmony);
                if(oldPitch&&newPitch&&oldPitch!=newPitch){
                    const auto mode=note.playMode==stylePlayFromPart?part.playMode:note.playMode;
                    const auto at=styleGridTime(part.meter,note.grid);
                    const auto encoded=music::pitchMusicValue(*oldPitch,mode,ref.subChordLevel,
                        newHarmony.key,newHarmony.at(at),value);
                    if(!encoded)throw std::runtime_error("The new Chord cannot encode a Pattern note at its current pitch");
                    value=*encoded;
                }
                values.push_back(value);
            }
            const auto [first,inserted]=firstReference.emplace(ref.part,i);
            // Shared Parts can stay linked when their references need the same values.
            if(!inserted&&values!=replacements[first->second])unshareStylePart(payload,0,i);
        }
        const auto updated=inspectStyle(payload);
        const auto& updatedRefs=updated.patterns.at(0).parts;
        std::set<std::size_t> written;
        for(std::size_t i=0;i<updatedRefs.size();++i){
            const auto part=updatedRefs[i].part;
            if(!written.insert(part).second)continue;
            const auto& notes=updated.parts.at(part).notes;
            for(std::size_t j=0;j<notes.size();++j)if(notes[j].musicValue!=replacements[i][j]){
                auto note=notes[j];
                note.musicValue=replacements[i][j];
                changeStyleNote(payload,part,j,note);
            }
        }
    }
}
void deleteChordEvent(Chunk& root,std::size_t track,std::size_t index) {
    auto& list=chordList(root,track);
    const auto body=bodyAt(list,index);
    const auto time=readSigned32(body->data,36);
    list.children.erase(body);
    updateHiddenChordTime(list,time,time,false);
}
ChordRangeClipboard copyChordRange(const Chunk& root,std::size_t track,music::Tick begin,music::Tick end) {
    const auto& list=chordList(root,track);
    const auto hidden=hiddenChordTimes(list);
    ChordRangeClipboard copy;
    for(const auto& body:list.children)if(body.id=="crdb"){
        const auto time=readSigned32(body.data,36);
        if(time>=begin&&time<end)copy.events.push_back({time-begin,body,hidden.contains(time)});
    }
    return copy;
}
void pasteChordRange(Chunk& root,std::size_t track,const ChordRangeClipboard& copy,music::Tick begin,music::Tick end) {
    const auto segment=inspectSegment(root);
    if(begin<0||begin>=end||end>segment.length)throw std::runtime_error("Place the Chord range inside the Segment");
    const auto meter=trackMeter(segment,track);
    auto& list=chordList(root,track);
    auto hidden=hiddenChordTimes(list);
    bool hiddenChanged=false;
    for(const auto& event:copy.events){
        if(event.offset<0||event.offset>=end-begin)throw std::runtime_error("Invalid Chord clipboard offset");
        const auto at=begin+event.offset;
        const auto position=meter.position(at);
        const auto time=at-position.tick;
        // A beat beginning before a partial clipboard range still belongs to the preceding material.
        if(time<begin)continue;
        const auto insertion=std::ranges::find_if(list.children,[&](const auto& child){
            return child.id=="crdb"&&readSigned32(child.data,36)>=time;
        });
        if(insertion!=list.children.end()&&readSigned32(insertion->data,36)==time)continue;
        if(position.measure<1||position.measure>65536||time>INT32_MAX)
            throw std::runtime_error("Chord position exceeds the native range");
        auto body=event.body;
        put32(body.data,36,static_cast<std::uint32_t>(time));
        put16(body.data,40,static_cast<std::uint16_t>(position.measure-1));
        body.data[42]=static_cast<std::uint8_t>(position.beat-1);
        list.children.insert(insertion,std::move(body));
        if(event.hidden)hiddenChanged=hidden.insert(time).second||hiddenChanged;
    }
    if(hiddenChanged)writeHiddenChordTimes(list,hidden);
}
void replaceChordEvents(Chunk& root,std::size_t track,music::ChordKey key,std::span<const ChordEvent> events) {
    auto& list=chordList(root,track);
    const auto segment=inspectSegment(root);
    const auto meter=trackMeter(segment,track);
    std::vector<Chunk> replacement;
    std::set<music::Tick> hidden;
    replacement.reserve(events.size());
    music::Tick previous=-1;
    for(auto event:events) {
        if(event.time<=previous||event.time>=segment.length)throw std::runtime_error("Generated Chord times must increase within the Segment");
        const auto position=meter.position(event.time);
        if(position.tick||position.measure<1||position.measure>65536)throw std::runtime_error("Generated Chord time falls outside the target Track's beats");
        event.measure=static_cast<std::uint16_t>(position.measure-1);event.beat=static_cast<std::uint8_t>(position.beat-1);
        replacement.push_back(writeEvent(event,nullptr));
        if(event.hiddenFromChordRhythm)hidden.insert(event.time);
        previous=event.time;
    }
    setChordKey(root,track,key);
    std::erase_if(list.children,[](const auto& child){return child.id=="crdb";});
    list.children.insert(list.children.end(),std::make_move_iterator(replacement.begin()),std::make_move_iterator(replacement.end()));
    writeHiddenChordTimes(list,hidden);
}

std::optional<Chunk> normalizedChordBeatTimes(const Chunk& root) {
    const auto segment=inspectSegment(root);
    std::optional<Chunk> result;
    for(const auto& track:segment.chords){
        const auto meter=trackMeter(segment,track.index);
        std::map<music::Tick,unsigned> occupants;
        for(const auto& chord:track.events)
            if(chord.time>=0&&chord.time<segment.length)
                ++occupants[chord.time-meter.position(chord.time).tick];
        Chunk* list=nullptr;
        std::set<music::Tick> hidden;
        bool hiddenChanged=false;
        const auto& original=chordList(root,track.index);
        for(std::size_t index=0,event=0;index<original.children.size();++index){
            if(original.children[index].id!="crdb")continue;
            const auto& chord=track.events[event++];
            if(chord.time<0||chord.time>=segment.length)continue;
            const auto position=meter.position(chord.time);
            const auto start=chord.time-position.tick;
            if(!position.tick||position.measure!=chord.measure+1||position.beat!=chord.beat+1||
               occupants.at(start)!=1)continue;
            if(!list){
                if(!result)result=root;
                list=&chordList(*result,track.index);
                hidden=hiddenChordTimes(*list);
            }
            put32(list->children[index].data,36,static_cast<std::uint32_t>(start));
            if(hidden.erase(chord.time)){
                hidden.insert(start);
                hiddenChanged=true;
            }
        }
        if(hiddenChanged)writeHiddenChordTimes(*list,hidden);
    }
    return result;
}
}
