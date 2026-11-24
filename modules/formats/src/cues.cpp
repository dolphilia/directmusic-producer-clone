#include <producer/formats/directmusic.h>
#include <algorithm>
#include <set>
#include <stdexcept>

namespace producer::formats::directmusic {
namespace {
template<class C> auto optional(C& root,const char* id,const char* type="") {
    auto* match=root.find(id,type);
    if(match&&std::count_if(root.children.begin(),root.children.end(),[&](const auto& c){
        return c.id==id&&(!*type||c.type==type);})>1)throw std::runtime_error(std::string("Ambiguous ")+id+type+" chunk");
    return match;
}
template<class C> auto& required(C& root,const char* id,const char* type="") {
    auto* match=optional(root,id,type);
    if(!match)throw std::runtime_error(std::string("Missing ")+id+type+" chunk");
    return *match;
}
Chunk& trackAt(Chunk& root,std::size_t index,const Guid& identity) {
    auto& tracks=required(root,"LIST","trkl").children;
    if(index>=tracks.size()||tracks[index].id!="RIFF"||tracks[index].type!="DMTK"||
        readGuid(required(tracks[index],"trkh").data,0)!=identity)
        throw std::runtime_error("Select a matching track");
    return tracks[index];
}
void requireTime(const Chunk& segment,music::Tick time) {
    const auto length=readSigned32(required(segment,"segh").data,4);
    if(time<0||time>=length)throw std::runtime_error("Place the event inside the Segment");
}
constexpr const char* markerChunk(MarkerKind kind){return kind==MarkerKind::play?"play":"vals";}
constexpr MarkerKind markerKinds[]{MarkerKind::play,MarkerKind::enter};
bool isMark(const Chunk& c){return c.id=="LIST"&&c.type=="MARK";}
const Chunk& marks(const Chunk& track) {
    const Chunk* first=nullptr;
    for(const auto& chunk:track.children)if(isMark(chunk)){
        if(!first)first=&chunk;
        else if(chunk.encode()!=first->encode())throw std::runtime_error("Marker containers disagree");
    }
    if(!first)throw std::runtime_error("Missing Marker container");
    return *first;
}
std::size_t markerStride(const Chunk& chunk) {
    const auto size=read32(chunk.data,0);
    if(size<4||size>maxRiffBytes-4||(chunk.data.size()-4)%size)
        throw std::runtime_error("Invalid Marker record size");
    return size;
}
struct Mark {MarkerEvent value;Bytes raw;bool selected=false;};
std::vector<Mark> readMarks(const Chunk& payload) {
    std::vector<Mark> result;
    for(const auto kind:markerKinds)if(const auto* chunk=optional(payload,markerChunk(kind))){
        const auto size=markerStride(*chunk);
        const auto& bytes=chunk->data;
        for(std::size_t at=4;at<bytes.size();at+=size)
            result.push_back({{readSigned32(bytes,at),kind},Bytes(bytes.begin()+at,bytes.begin()+at+size)});
    }
    std::stable_sort(result.begin(),result.end(),[](const auto& a,const auto& b){return a.value.time<b.value.time;});
    return result;
}
std::size_t writeMarks(Chunk& track,Chunk payload,std::vector<Mark>& records) {
    std::stable_sort(records.begin(),records.end(),[](const auto& a,const auto& b){
        return std::pair(a.value.time,a.value.kind)<std::pair(b.value.time,b.value.kind);
    });
    for(const auto kind:markerKinds){
        auto* chunk=optional(payload,markerChunk(kind));
        const auto first=std::find_if(records.begin(),records.end(),[&](const auto& r){return r.value.kind==kind;});
        if(!chunk&&first==records.end())continue;
        const auto size=chunk?markerStride(*chunk):first->raw.size();
        Bytes data(4);put32(data,0,static_cast<std::uint32_t>(size));
        for(const auto& record:records)if(record.value.kind==kind)
            data.insert(data.end(),record.raw.begin(),record.raw.end());
        if(chunk)chunk->data=std::move(data);
        else payload.children.push_back(leaf(markerChunk(kind),std::move(data)));
    }
    auto next=track;
    for(auto& c:next.children)if(isMark(c))c=payload;
    track=std::move(next);
    return static_cast<std::size_t>(std::find_if(records.begin(),records.end(),[](const auto& r){return r.selected;})-records.begin());
}
bool isLyric(const Chunk& c){return c.id=="LIST"&&c.type=="lyre";}
template<class C> auto* lyrics(C& track){
    auto* payload=optional(track,"LIST","lyrt");
    return payload?&required(*payload,"LIST","lyrl"):nullptr;
}
std::size_t textEnd(ByteView bytes) {
    for(std::size_t at=0;at+2<=bytes.size();at+=2)if(!read16(bytes,at))return at+2;
    throw std::runtime_error("Unterminated Lyric text");
}
LyricEvent readLyric(const Chunk& entry){
    const auto& header=required(entry,"lyrh").data;
    const auto& text=required(entry,"lyrn").data;
    return {readSigned32(header,12),readSigned32(header,8),read32(header,4),
        decodeUtf16le(ByteView(text).first(textEnd(text)))};
}
auto lyricAt(Chunk& list,std::size_t index){
    for(auto at=list.children.begin();at!=list.children.end();++at)if(isLyric(*at)&&index--==0)return at;
    throw std::runtime_error("Select an existing Lyric");
}
}

MarkerTrack inspectMarkerTrack(const Chunk& track,std::size_t index){
    try{
        MarkerTrack result{index,{},{}};
        for(const auto& marker:readMarks(marks(track)))result.events.push_back(marker.value);
        return result;
    }catch(const std::runtime_error& e){return {index,{},e.what()};}
}
LyricTrack inspectLyricTrack(const Chunk& track,std::size_t index){
    try{
        LyricTrack result{index,{},{}};
        if(const auto* list=lyrics(track))for(const auto& entry:list->children)if(isLyric(entry))
            result.events.push_back(readLyric(entry));
        return result;
    }catch(const std::runtime_error& e){return {index,{},e.what()};}
}
std::size_t setMarkerEvent(Chunk& root,std::size_t track,std::optional<std::size_t> index,MarkerEvent value) {
    auto& owner=trackAt(root,track,markerTrackIdentity);
    const auto& payload=marks(owner);
    auto records=readMarks(payload);
    if(index&&*index>=records.size())throw std::runtime_error("Select an existing Marker");
    if(value.kind!=MarkerKind::play&&value.kind!=MarkerKind::enter)throw std::runtime_error("Unknown Marker kind");
    const auto* old=index?&records[*index]:nullptr;
    if(old&&old->value.time==value.time&&old->value.kind==value.kind)return *index;
    if(!old||old->value.time!=value.time)requireTime(root,value.time);
    const auto* array=optional(payload,markerChunk(value.kind));
    const auto size=array?markerStride(*array):old?old->raw.size():4;
    Bytes raw=old?old->raw:Bytes{};
    if(raw.size()>size)throw std::runtime_error("Destination Marker record cannot hold the original extension");
    raw.resize(size);put32(raw,0,static_cast<std::uint32_t>(value.time));
    Mark record{value,std::move(raw),true};
    if(index)records[*index]=std::move(record);else records.push_back(std::move(record));
    return writeMarks(owner,payload,records);
}
std::size_t exchangeMarkerEvents(Chunk& root,std::size_t track,std::size_t first,std::size_t second) {
    auto& owner=trackAt(root,track,markerTrackIdentity);
    const auto& payload=marks(owner);
    auto records=readMarks(payload);
    auto& a=records.at(first);
    auto& b=records.at(second);
    if(a.value.kind!=b.value.kind)throw std::runtime_error("Select markers on the same row");
    std::swap(a.value.time,b.value.time);
    put32(a.raw,0,static_cast<std::uint32_t>(a.value.time));
    put32(b.raw,0,static_cast<std::uint32_t>(b.value.time));
    a.selected=true;
    return writeMarks(owner,payload,records);
}
std::vector<std::size_t> pasteMarkerRange(Chunk& root,std::size_t track,std::span<const MarkerEvent> incoming,
    music::Tick at,music::Tick length,music::Tick halfGrid,bool overwrite) {
    const auto segmentLength=readSigned32(required(root,"segh").data,4);
    if(at<0||at>=segmentLength||length<=0||length>segmentLength-at||halfGrid<0||halfGrid>INT32_MAX)
        throw std::runtime_error("Place the Marker range inside the Segment");
    auto& owner=trackAt(root,track,markerTrackIdentity);
    const auto& payload=marks(owner);
    auto records=readMarks(payload);
    const auto begin=at-halfGrid,end=at+length-halfGrid;
    const bool removed=overwrite&&std::erase_if(records,[&](const auto& record){
        return begin<=record.value.time&&record.value.time<end;
    })>0;
    using Key=std::pair<music::Tick,MarkerKind>;
    std::set<Key> occupied,pasted;
    for(const auto& record:records)occupied.emplace(record.value.time,record.value.kind);
    bool added=false;
    for(auto event:incoming){
        if(event.time<0||event.time>=length||(event.kind!=MarkerKind::play&&event.kind!=MarkerKind::enter))
            throw std::runtime_error("Invalid Marker in clipboard range");
        event.time+=at;
        pasted.emplace(event.time,event.kind);
        if(!occupied.emplace(event.time,event.kind).second)continue;
        const auto* array=optional(payload,markerChunk(event.kind));
        Bytes raw(array?markerStride(*array):4);
        put32(raw,0,static_cast<std::uint32_t>(event.time));
        records.push_back({event,std::move(raw)});
        added=true;
    }
    if(removed||added)writeMarks(owner,payload,records);
    std::vector<std::size_t> selected;
    for(std::size_t i=0;i<records.size();++i)
        if(pasted.erase({records[i].value.time,records[i].value.kind}))selected.push_back(i);
    return selected;
}
void deleteMarkerEvent(Chunk& root,std::size_t track,std::size_t index) {
    auto& owner=trackAt(root,track,markerTrackIdentity);
    const auto& payload=marks(owner);
    auto records=readMarks(payload);
    if(index>=records.size())throw std::runtime_error("Select an existing Marker");
    records.erase(records.begin()+index);writeMarks(owner,payload,records);
}
void setMarkerRange(Chunk& root,std::size_t track,MarkerKind kind,music::Tick begin,music::Tick end,music::Pulse pulse,bool mark) {
    const auto view=inspectSegment(root);
    if(begin<0||end<=begin||end>view.length)throw std::runtime_error("Select a Marker range inside the Segment");
    if(kind!=MarkerKind::play&&kind!=MarkerKind::enter)throw std::runtime_error("Unknown Marker kind");
    auto& owner=trackAt(root,track,markerTrackIdentity);
    const auto& payload=marks(owner);
    auto records=readMarks(payload);
    const auto meter=trackMeter(view,track);
    const auto count=records.size();
    if(mark){
        const auto* array=optional(payload,markerChunk(kind));
        const auto size=array?markerStride(*array):4;
        std::set<music::Tick> occupied;
        std::size_t existing=0;
        for(const auto& record:records)if(record.value.kind==kind){
            occupied.insert(record.value.time);
            ++existing;
        }
        for(auto at=meter.boundaryAtOrAfter(begin,pulse);at<end;at=meter.boundaryAtOrAfter(at+1,pulse)){
            if(occupied.contains(at))continue;
            if(existing>=(maxRiffBytes-4)/size)throw std::runtime_error("Marker range exceeds RIFF capacity");
            ++existing;
            Bytes raw(size);put32(raw,0,static_cast<std::uint32_t>(at));
            records.push_back({{at,kind},std::move(raw)});
        }
    }else{
        std::erase_if(records,[&](const auto& record){
            const auto time=record.value.time;
            return record.value.kind==kind&&time>=begin&&time<end&&meter.boundaryAtOrAfter(time,pulse)==time;
        });
    }
    if(records.size()!=count)writeMarks(owner,payload,records);
}
std::size_t setLyricEvent(Chunk& root,std::size_t track,std::optional<std::size_t> index,LyricEvent value) {
    auto& owner=trackAt(root,track,lyricTrackIdentity);
    auto next=owner;
    auto* list=lyrics(next);
    if(!list){
        if(index)throw std::runtime_error("Select an existing Lyric");
        next.children.push_back(container("LIST","lyrt",{container("LIST","lyrl")}));
        list=&next.children.back().children.front();
    }
    const auto at=index?lyricAt(*list,*index):list->children.end();
    const auto old=index?std::optional(readLyric(*at)):std::nullopt;
    if(!old||old->time!=value.time)requireTime(root,value.time);
    if(!old||old->logical!=value.logical)requireTime(root,value.logical);
    if((!value.timing||(value.timing&~28u))&&(!old||old->timing!=value.timing))
        throw std::runtime_error("Choose a Lyric delivery mode");
    auto entry=index?*at:container("LIST","lyre",{leaf("lyrh",Bytes(16)),leaf("lyrn",{})});
    auto& header=required(entry,"lyrh").data;
    put32(header,4,value.timing);put32(header,8,static_cast<std::uint32_t>(value.logical));put32(header,12,static_cast<std::uint32_t>(value.time));
    if(!old||old->text!=value.text){
        auto& text=required(entry,"lyrn").data;
        auto encoded=utf16le(value.text);
        if(old)encoded.insert(encoded.end(),text.begin()+textEnd(text),text.end());
        text=std::move(encoded);
    }
    if(old&&old->time==value.time){
        *at=std::move(entry);owner=std::move(next);return *index;
    }
    if(index)list->children.erase(at);
    const auto after=std::find_if(list->children.begin(),list->children.end(),[&](const auto& c){
        return isLyric(c)&&readSigned32(required(c,"lyrh").data,12)>value.time;});
    const auto result=std::count_if(list->children.begin(),after,isLyric);
    list->children.insert(after,std::move(entry));
    owner=std::move(next);
    return static_cast<std::size_t>(result);
}
void exchangeLyricEvents(Chunk& root,std::size_t track,std::size_t first,std::size_t second) {
    auto* list=lyrics(trackAt(root,track,lyricTrackIdentity));
    if(!list)throw std::runtime_error("Select two Lyrics");
    auto& a=*lyricAt(*list,first);
    auto& b=*lyricAt(*list,second);
    const auto aEvent=readLyric(a),bEvent=readLyric(b);
    const auto delta=bEvent.time-aEvent.time;
    requireTime(root,aEvent.logical+delta);
    requireTime(root,bEvent.logical-delta);
    auto& aHeader=required(a,"lyrh").data;
    auto& bHeader=required(b,"lyrh").data;
    put32(aHeader,8,static_cast<std::uint32_t>(aEvent.logical+delta));
    put32(aHeader,12,static_cast<std::uint32_t>(bEvent.time));
    put32(bHeader,8,static_cast<std::uint32_t>(bEvent.logical-delta));
    put32(bHeader,12,static_cast<std::uint32_t>(aEvent.time));
    std::swap(a,b);
}
void deleteLyricEvent(Chunk& root,std::size_t track,std::size_t index) {
    auto* list=lyrics(trackAt(root,track,lyricTrackIdentity));
    if(!list)throw std::runtime_error("Select an existing Lyric");
    list->children.erase(lyricAt(*list,index));
}
std::vector<music::Tick> markerTimes(const SegmentView& segment,MarkerKind kind,std::uint32_t groups) {
    std::vector<music::Tick> result;
    for(const auto& info:segment.tracks)if(info.classId==markerTrackClass&&(info.groups&groups)){
        const auto track=std::find_if(segment.markers.begin(),segment.markers.end(),[&](const auto& t){return t.index==info.index;});
        if(track!=segment.markers.end())for(const auto& marker:track->events)
            if(marker.kind==kind&&marker.time>=0&&marker.time<segment.length)result.push_back(marker.time);
    }
    std::sort(result.begin(),result.end());result.erase(std::unique(result.begin(),result.end()),result.end());
    return result;
}
}
