#include <producer/formats/directmusic.h>
#include "sequence_note_expression.h"
#include "sequence_records.h"
#include <bit>
#include <producer/formats/style_player.h>
#include <producer/formats/style.h>
#include <algorithm>
#include <cmath>
#include <iterator>
#include <map>
#include <set>
#include <stdexcept>
#include <tuple>

namespace producer::formats::directmusic {
namespace {
template<class C> auto optional(C& parent,const std::string& id,const std::string& type="") {
    if(std::count_if(parent.children.begin(),parent.children.end(),[&](const auto& c){return c.id==id&&(type.empty()||c.type==type);})>1)
        throw std::runtime_error("Ambiguous chunk: "+id+type);
    return parent.find(id,type);
}
template<class C> auto& required(C& parent,const std::string& id,const std::string& type="") {
    auto* p=optional(parent,id,type);if(!p)throw std::runtime_error("Missing chunk: "+id+type);return *p;
}
template<class C> auto& trackAt(C& root,std::size_t index) {
    auto& tracks=required(root,"LIST","trkl").children;
    if(index>=tracks.size()||tracks[index].id!="RIFF"||tracks[index].type!="DMTK")throw std::runtime_error("Track index out of range");
    return tracks[index];
}
Bytes join(const std::vector<Chunk>& parts) {
    Bytes bytes;for(const auto& part:parts){const auto next=part.encode();bytes.insert(bytes.end(),next.begin(),next.end());}return bytes;
}
std::uint32_t stride(const Chunk& events,std::uint32_t minimum) {
    const auto s=read32(events.data,0);
    if(s<minimum||s>4096||s%4||(events.data.size()-4)%s)throw std::runtime_error("Unsupported event record size");return s;
}
bool noteRecord(ByteView b) {return producer_sequence_sounding(b.data());}
struct Record {
    Bytes bytes;
    std::size_t original=SIZE_MAX;
    bool pasted=false;
    std::optional<SequenceNoteExpression> expression={};
};
std::vector<Record> records(const Chunk& c,std::uint32_t minimum,bool notes=false) {
    const auto s=stride(c,minimum);std::vector<Record> result;std::size_t index=0;
    for(std::size_t at=4;at<c.data.size();at+=s) {
        Bytes b(c.data.begin()+static_cast<std::ptrdiff_t>(at),c.data.begin()+static_cast<std::ptrdiff_t>(at+s));
        const auto id=!notes||noteRecord(b)?index++:SIZE_MAX;result.push_back({std::move(b),id,false});
    }return result;
}
void writeRecords(Chunk& chunk,std::vector<Record>& list,std::uint32_t s,bool sort) {
    if(sort)std::stable_sort(list.begin(),list.end(),[](const auto& a,const auto& b){return readSigned32(a.bytes,0)<readSigned32(b.bytes,0);});
    Bytes b(4);put32(b,0,s);for(auto& r:list){r.bytes.resize(s);b.insert(b.end(),r.bytes.begin(),r.bytes.end());}chunk.data=std::move(b);
}
std::vector<Record> noteRecords(const Chunk& parts,const Chunk& events) {
    auto result=records(events,20,true);
    auto expressions=readSequenceExpressions(parts);
    auto expression=expressions.begin();
    for(auto& record:result){
        if(expression==expressions.end())break;
        if(expression->index!=record.original)continue;
        checkSequenceExpressionPoints(expression->points,readSigned32(record.bytes,4));
        record.expression=std::move(*expression++);
    }
    if(expression!=expressions.end())throw std::runtime_error("Note Expression refers to a missing Sequence note");
    return result;
}
void writeNoteRecords(Chunk& parts,Chunk& events,std::vector<Record>& list,std::uint32_t width,bool sort) {
    writeRecords(events,list,width,sort);
    SequenceExpressions expressions;
    std::size_t index=0;
    for(auto& record:list){
        if(record.original==SIZE_MAX)continue;
        if(record.expression&&!record.expression->points.empty()){
            record.expression->index=index;
            expressions.push_back(std::move(*record.expression));
        }
        ++index;
    }
    writeSequenceExpressions(parts,expressions);
}
Chunk sequence(const Chunk& root,std::size_t track) {return container("LIST","seqt",Chunk::parseChunks(required(trackAt(root,track),"seqt").data));}
void commitSequence(Chunk& root,std::size_t track,const Chunk& parts) {required(trackAt(root,track),"seqt").data=join(parts.children);}
constexpr Guid partDesign{0x1d,0xb4,0x1a,0x75,0xe4,0x5f,0x4d,0xc3,0xa4,0xe1,0x53,0x51,0x50,0x43,0x48,0x31};
constexpr std::uint32_t channelLimit=0xfffffffcu;
using PartChannels=std::set<std::uint32_t>;

std::optional<std::uint32_t> declaredPartChannel(const Chunk& track) {
    const auto* field=track.find("qPCh");
    if(!field||field->data.size()!=24||readGuid(field->data,0)!=partDesign||read32(field->data,16)!=1||
       std::count_if(track.children.begin(),track.children.end(),[](const auto& c){return c.id=="qPCh";})!=1)return {};
    const auto channel=read32(field->data,20);
    return channel<channelLimit?std::optional(channel):std::nullopt;
}
void declarePartChannel(Chunk& track,std::uint32_t channel) {
    Bytes design(24);
    putGuid(design,0,partDesign);
    put32(design,16,1);
    put32(design,20,channel);
    track.children.push_back(leaf("qPCh",std::move(design)));
}
// Keep the single-PChannel record readable by older editors. The companion
// record keeps additional Parts when several PChannels share one RIFF track.
std::optional<PartChannels> retainedPartChannels(const Chunk& track) {
    PartChannels result;
    const auto* field=track.find("qPCs");
    if(!field)return result;
    const auto& data=field->data;
    if(data.size()<24||(data.size()-24)%4||readGuid(data,0)!=partDesign||read32(data,16)!=1||
       read32(data,20)!=(data.size()-24)/4||
       std::count_if(track.children.begin(),track.children.end(),[](const auto& c){return c.id=="qPCs";})!=1)return {};
    for(std::size_t at=24;at<data.size();at+=4){
        const auto channel=read32(data,at);
        if(channel>=channelLimit||!result.insert(channel).second)return {};
    }
    return result;
}
void writeRetainedPartChannels(Chunk& track,const PartChannels& channels) {
    Bytes data(24+4*channels.size());
    putGuid(data,0,partDesign);
    put32(data,16,1);
    put32(data,20,static_cast<std::uint32_t>(channels.size()));
    std::size_t at=24;
    for(const auto channel:channels){
        put32(data,at,channel);
        at+=4;
    }
    if(auto* field=track.find("qPCs"))field->data=std::move(data);
    else track.children.push_back(leaf("qPCs",std::move(data)));
}
PartChannels sequenceChannels(const Chunk& parts) {
    PartChannels channels;
    for(const bool curve:{false,true})if(const auto* events=optional(parts,curve?"curl":"evtl")) {
        const auto size=stride(*events,curve?28:20);
        for(std::size_t at=4;at<events->data.size();at+=size){
            const auto event=ByteView(events->data).subspan(at,size);
            if(!curve&&!noteRecord(event))continue;
            const auto channel=read32(event,curve?12:8);
            if(channel<channelLimit)channels.insert(channel);
        }
    }
    return channels;
}
void retainEmptiedParts(Chunk& track,const PartChannels& before,PartChannels remaining) {
    if(std::ranges::includes(remaining,before))return;
    if(const auto channel=declaredPartChannel(track))remaining.insert(*channel);
    auto retained=retainedPartChannels(track);
    if(!retained)return;
    remaining.insert(retained->begin(),retained->end());
    PartChannels missing;
    std::ranges::set_difference(before,remaining,std::inserter(missing,missing.end()));
    if(missing.empty())return;

    if(!track.find("qPCh")){
        declarePartChannel(track,*missing.begin());
        missing.erase(missing.begin());
    }
    if(!missing.empty()){
        retained->merge(missing);
        writeRetainedPartChannels(track,*retained);
    }
}
void commitSequenceDeletion(Chunk& root,std::size_t track,const Chunk& parts,const PartChannels& before) {
    auto payload=join(parts.children);
    auto& owner=trackAt(root,track);
    if(!before.empty())retainEmptiedParts(owner,before,sequenceChannels(parts));
    required(owner,"seqt").data=std::move(payload);
}
Chunk& ensureCurve(Chunk& parts) {
    if(auto* p=optional(parts,"curl"))return *p;
    Bytes b(4);put32(b,0,32);parts.children.push_back(leaf("curl",b));return parts.children.back();
}
std::int32_t checkedSigned32(music::Tick value) {
    if (value < INT32_MIN || value > INT32_MAX) throw std::runtime_error("32-bit event time capacity");
    return static_cast<std::int32_t>(value);
}
void signed32(Bytes& b,std::size_t at,music::Tick v) {put32(b,at,static_cast<std::uint32_t>(checkedSigned32(v)));}
void validateNote(const music::Note& note) {
    if(note.time<music::Tick(INT32_MIN)-32768||note.time>music::Tick(INT32_MAX)+32767||note.duration<1||note.duration>INT32_MAX||
       note.channel>=0xfffffffcu||note.pitch>127||note.velocity<1||note.velocity>127)throw std::runtime_error("Invalid note");
}
void writeCurve(Bytes& b,const music::Curve& c,std::int16_t offset) {
    if(!music::supportedCurve(c))throw std::runtime_error("Unsupported or invalid controller curve");
    if(b.size()<32&&(c.controller.parameter||c.merge))throw std::runtime_error("Curve stride cannot hold extended fields");
    const ProducerSequenceCurve curve{
        .logical_time = checkedSigned32(c.time - offset), .duration = checkedSigned32(c.duration),
        .reset_duration = checkedSigned32(c.resetDuration), .channel = c.channel, .offset = offset,
        .start = c.start, .end = c.end, .reset = c.reset, .parameter = c.controller.parameter, .merge = c.merge,
        .type = c.controller.type, .shape = c.shape, .controller = c.controller.data, .flags = c.flags
    };
    producer_sequence_write_curve(b.data(), b.size(), &curve);
}
void checkSelection(const std::vector<std::size_t>& selection,std::size_t count) {
    std::set<std::size_t> seen;for(const auto i:selection)if(i>=count||!seen.insert(i).second)throw std::runtime_error("Invalid or duplicate selection");
}
music::Tick physical(const Bytes& record,bool curve) {return music::Tick(readSigned32(record,0))+readSigned16(record,curve?16:12);}
Chunk newTrack(std::uint32_t id,std::uint32_t groups,std::uint32_t position,Chunk payload) {
    Bytes b(32);put32(b,0,id);put16(b,4,0xb39b);put16(b,6,0x11d1);const std::uint8_t tail[]{0x87,4,0,0x60,8,0x93,0xb1,0xbd};
    std::copy(std::begin(tail),std::end(tail),b.begin()+8);put32(b,16,position);put32(b,20,groups);
    const auto& tag=payload.container()?payload.type:payload.id;std::copy(tag.begin(),tag.end(),b.begin()+(payload.container()?28:24));
    return container("RIFF","DMTK",{leaf("trkh",b),std::move(payload)});
}
template<class Value,class Validate,class Write>void editTimed(Chunk& events,std::uint32_t minimum,std::optional<std::size_t> index,Value value,Validate validate,Write write) {
    const auto s=stride(events,minimum);auto list=records(events,minimum);validate(value);
    Bytes b(s);if(index){if(*index>=list.size())throw std::runtime_error("Event index out of range");b=list[*index].bytes;list.erase(list.begin()+static_cast<std::ptrdiff_t>(*index));}
    write(b,value);list.push_back({std::move(b)});
    std::set<std::int32_t> positions;for(const auto& r:list)if(!positions.insert(readSigned32(r.bytes,0)).second)throw std::runtime_error("Event already exists at this time");
    writeRecords(events,list,s,true);
}
}
namespace {
constexpr std::uint32_t clockLength = 1;
constexpr std::uint32_t clockLoop = 2;
constexpr std::uint64_t referenceUnitsPerMillisecond=10000;
constexpr auto maxClockMilliseconds=std::uint64_t(INT64_MAX)/referenceUnitsPerMillisecond;
std::uint32_t measureCount(const music::MeterMap& meter,music::Tick ticks) {
    const auto position=meter.position(ticks);
    const auto partial=position.beat!=1||position.tick!=0;
    return static_cast<std::uint32_t>(std::max<music::Tick>(1,position.measure-(partial?0:1)));
}
void setReferenceLength(Bytes& header, std::optional<std::uint64_t> milliseconds) {
    put64(header, 24, milliseconds.value_or(0) * referenceUnitsPerMillisecond);
    const auto flags = read32(header, 32) & ~clockLength;
    put32(header, 32, flags | (milliseconds ? clockLength : 0));
}
}
SegmentLengthModel::SegmentLengthModel(const SegmentView& segment)
    : meter_(segmentPropertyMeter(segment)),tempo_(segment.tempos),length_(segment.length),
      start_(segment.start),loopStart_(segment.loopStart),loopEnd_(segment.loopEnd),
      canSetZeroLength_(start_==0&&segment.repeats==0&&loopStart_==0&&(loopEnd_==0||loopEnd_==length_)&&
          (!segment.clockLoop||(segment.referenceStart==0&&segment.referenceLoopStart==0&&segment.referenceLoopEnd==0))) {
    initial_.measures=measureCount(meter_,length_);
    if(segment.referenceLength){
        const auto reference=*segment.referenceLength;
        initial_.milliseconds=reference<=std::uint64_t(INT64_MAX)?
            (reference+referenceUnitsPerMillisecond-1)/referenceUnitsPerMillisecond:0;
    }
}
bool SegmentLengthModel::unchanged(const SegmentLengthChoice& choice) const noexcept {
    if(choice.milliseconds)
        return choice.milliseconds==initial_.milliseconds&&(*choice.milliseconds==0?length_==0:length_>0);
    return !initial_.milliseconds&&length_>0&&choice.measures==initial_.measures;
}
SegmentLengthPreview SegmentLengthModel::preview(const SegmentLengthChoice& choice) const {
    if(choice.milliseconds==0){
        if(!unchanged(choice)&&!canSetZeroLength_)
            throw std::runtime_error("The new length would exclude Start or Loop");
        return {0,1,0};
    }
    auto ticks=length_;
    if(!unchanged(choice)){
        if(choice.milliseconds){
            if(*choice.milliseconds>maxClockMilliseconds)
                throw std::runtime_error("Clocktime is outside the Segment length range");
            const auto seconds=static_cast<double>(*choice.milliseconds)/1000.0;
            ticks=std::max<music::Tick>(1,tempo_.ticks(seconds));
        } else {
            if(!choice.measures)throw std::runtime_error("Enter at least one measure");
            ticks=meter_.time({music::Tick(choice.measures)+1,1,0});
        }
        if(ticks<1||ticks>INT32_MAX)throw std::runtime_error("Length is outside the Segment range");
        const bool fullLoop=loopStart_==0&&loopEnd_==length_;
        // Shortening a measure-based Segment retains its authored Start.
        const bool excludesClockStart=(choice.milliseconds||initial_.milliseconds)&&start_>=ticks;
        if(ticks<length_&&(excludesClockStart||loopStart_>=ticks||(!fullLoop&&loopEnd_>ticks)))
            throw std::runtime_error("The new length would exclude Start or Loop");
    }
    auto milliseconds=choice.milliseconds;
    if(!milliseconds){
        const auto rounded=std::ceil(tempo_.seconds(ticks)*1000.0);
        if(rounded<=static_cast<double>(maxClockMilliseconds))milliseconds=static_cast<std::uint64_t>(rounded);
    }
    return {ticks,measureCount(meter_,ticks),milliseconds};
}
void setSegmentLength(Chunk& root,const SegmentLengthChoice& value) {
    if (value.extensionBars || value.displayPickupBar) {
        if (value.extensionBars.value_or(0) > maxSequenceExtensionBars)
            throw std::runtime_error("Extension bars is outside the Sequence Part range");
        auto edited=root;
        setSegmentLength(edited,{value.measures,value.milliseconds});
        for (const auto& part : inspectSequenceParts(edited,inspectSegment(edited)))
            setSequenceExtraBars(edited,part.track,part.channel,{value.extensionBars,value.displayPickupBar});
        for(const auto& track:inspectSegment(edited).tracks)if(track.classId==patternTrackClass){
            auto& pattern=patternTrackAt(edited,track.index);
            const auto parts=inspectStyle(pattern).parts;
            for(std::size_t i=0;i<parts.size();++i){
                auto bars=parts[i].extraBars;
                if(value.extensionBars)bars.extension=*value.extensionBars;
                if(value.displayPickupBar)bars.pickup=*value.displayPickupBar;
                if(bars!=parts[i].extraBars)setEmbeddedPatternPartLength(pattern,i,parts[i].measures,bars);
            }
        }
        root=std::move(edited);
        return;
    }
    const auto current=inspectSegment(root);
    const SegmentLengthModel model(current);
    if(model.unchanged(value))return;
    const auto result=model.preview(value);
    if(value.milliseconds.value_or(0)>0&&current.clockLoop){
        const auto reference=*value.milliseconds*referenceUnitsPerMillisecond;
        if(current.referenceStart>=reference||current.referenceLoopStart>=reference||current.referenceLoopEnd>reference)
            throw std::runtime_error("The new Clock Time length would exclude the start or loop");
    }
    if(!value.milliseconds&&!current.referenceLength)
        for(const auto& track:current.tracks)if(track.classId==patternTrackClass)
            resizeEmbeddedPatternWithSegment(patternTrackAt(root,track.index),current.length,result.ticks);
    auto& header=required(root,"segh").data;
    if(value.milliseconds||(header.size()>=36&&(read32(header,32)&clockLength))){
        if(header.size()<40)header.resize(40);
        setReferenceLength(header,value.milliseconds);
    }
    signed32(header,4,result.ticks);
    if(current.loopStart==0&&current.loopEnd==current.length&&current.loopEnd!=0)
        signed32(header,16,result.ticks);
}
music::Tick segmentStartLimit(const SegmentView& segment,const music::MeterMap& meter) {
    const auto last=segment.length-1;
    if(last<0||!segment.referenceLength.value_or(0))return last;
    return std::min<music::Tick>(INT32_MAX,meter.boundaryAtOrAfter(last+1,music::Pulse::measure)-1);
}
void setSegmentStart(Chunk& root,music::Tick start) {
    if(kind(root)!=Kind::segment)throw std::runtime_error("Expected a Segment");
    auto& header=required(root,"segh").data;
    if(header.size()<24)throw std::runtime_error("Truncated Segment header");
    if(start<0||start>INT32_MAX)throw std::runtime_error("Start is outside the Segment range");
    if(start>=readSigned32(header,4)){
        const auto view=inspectSegment(root);
        const bool reduceRetainedStart=!view.referenceLength&&view.length>0&&start<view.start;
        const bool insideClockBar=view.referenceLength.value_or(0)&&start<=segmentStartLimit(view,segmentPropertyMeter(view));
        if(!reduceRetainedStart&&!insideClockBar)
            throw std::runtime_error("Start is outside the Segment range");
    }
    signed32(header,8,start);
}
SegmentLoopSettings segmentLoop(const SegmentView& segment) noexcept {
    return {segment.loopStart,segment.loopEnd,segment.referenceLoopStart,segment.referenceLoopEnd,segment.repeats,segment.clockLoop};
}
void setSegmentLoop(Chunk& root,const SegmentLoopSettings& loop) {
    if(kind(root)!=Kind::segment)throw std::runtime_error("Expected a Segment");
    const auto current=inspectSegment(root);
    const bool editMusic=loop.start!=current.loopStart||loop.end!=current.loopEnd;
    const bool editClock=loop.clockStart!=current.referenceLoopStart||loop.clockEnd!=current.referenceLoopEnd;
    if(editMusic||(!loop.clock&&loop.repeats)){
        // Design files can store reversed endpoints. Playback validates or skips the loop separately.
        if(loop.start<0||loop.start>current.length||loop.end<0||loop.end>current.length||
            (loop.repeats&&loop.start==current.length))
            throw std::runtime_error("Music Time loop endpoints must fit within the Segment");
    }
    if(editClock||loop.clock){
        const auto length=current.referenceLength.value_or(loop.clockEnd);
        const auto end=loop.clockEnd?loop.clockEnd:length;
        if(loop.clockStart>std::uint64_t(INT64_MAX)||end>std::uint64_t(INT64_MAX)||end>length)
            throw std::runtime_error("Clock Time loop endpoints must fit within the reference length");
        const bool reversed=loop.clockEnd!=0&&loop.clockStart>=loop.clockEnd;
        if(loop.clock&&length&&(!reversed||current.referenceLength)&&current.referenceStart>=length)
            throw std::runtime_error("Clock Time playback start must precede the Segment end");
        if(!end){
            const auto duration=music::TempoMap(current.tempos).seconds(current.length)*10000000.0L;
            const auto start=std::max(loop.clockStart,loop.clock?current.referenceStart:0);
            if(start&&static_cast<long double>(start)>=duration)
                throw std::runtime_error("Clock Time start is outside the Segment");
        }
    }
    auto& header=required(root,"segh").data;
    if(editClock||loop.clock!=current.clockLoop){
        if(header.size()<64)header.resize(64);
        const auto flags=read32(header,32)&~clockLoop;
        put32(header,32,flags|(loop.clock?clockLoop:0));
        put64(header,40,loop.clockStart);put64(header,48,loop.clockEnd);
    }
    put32(header,0,loop.repeats);
    if(editMusic){signed32(header,12,loop.start);signed32(header,16,loop.end);}
}
void setSegmentSettings(Chunk& root,const SegmentSettings& s) {
    if(s.length<1||s.length>INT32_MAX||s.start<0||s.start>s.length||s.loopStart<0||s.loopEnd<0||s.loopStart>s.length||s.loopEnd>s.length||
        (s.repeats&&s.loopStart>=(s.loopEnd?s.loopEnd:s.length)))throw std::runtime_error("Invalid Segment length, start or loop");
    auto& b=required(root,"segh").data;if(b.size()<24)throw std::runtime_error("Truncated Segment header");
    if (s.length != readSigned32(b, 4) && b.size() >= 36 && (read32(b, 32) & clockLength))
        setReferenceLength(b, std::nullopt);
    put32(b,0,s.repeats);signed32(b,4,s.length);signed32(b,8,s.start);signed32(b,12,s.loopStart);signed32(b,16,s.loopEnd);
}
void setSegmentTiming(Chunk& root,std::uint32_t timing) {
    if(kind(root)!=Kind::segment)throw std::runtime_error("Expected DMSG Segment");
    auto& header=required(root,"segh").data;
    const auto current=read32(header,20);
    const auto changed=(current&segmentTimingMask)^timing;
    if(timing&~segmentTimingMask)throw std::runtime_error("Invalid Segment boundary settings");
    if(changed&~triggerAfterPrepare){
        const bool aligned=(timing&triggerAlign)!=0;
        if((current&unsupportedSegmentBoundaryMask)||!validQueueTiming(timing)||std::popcount(timing&segmentBoundaryMask)>1||
            std::popcount(timing&validStartMask)>1||(!aligned&&(timing&validStartMask))||
            (aligned&&(timing&triggerMarker)&&!(current&triggerMarker)))
            throw std::runtime_error("This Segment has unsupported or conflicting boundary settings");
    }
    put32(header,20,(current&~segmentTimingMask)|timing);
}
void setSegmentInvalidation(Chunk& root,SegmentInvalidation mode) {
    if(kind(root)!=Kind::segment)throw std::runtime_error("Expected DMSG Segment");
    auto& header=required(root,"segh").data;
    const auto flags=read32(header,20);
    if(!segmentInvalidation(flags))throw std::runtime_error("Imported Segment invalidation flags conflict");
    std::uint32_t bits=0;
    switch(mode){
        case SegmentInvalidation::cutAll:break;
        case SegmentInvalidation::cutPrimary:bits=triggerInvalidatePrimary;break;
        case SegmentInvalidation::preserve:bits=triggerNoInvalidate;break;
        default:throw std::runtime_error("Unknown Segment invalidation mode");
    }
    put32(header,20,(flags&~segmentInvalidationMask)|bits);
}
std::string segmentInfo(const Chunk& root,const std::string& field) {
    return documentInfo(root,field);
}
void setSegmentInfo(Chunk& root,const std::string& field,const std::string& text) {
    setDocumentInfo(root,field,text);
}
SegmentVersion segmentVersion(const Chunk& root) {
    if(kind(root)!=Kind::segment)throw std::runtime_error("Expected a Segment");
    return documentVersion(root).value_or(SegmentVersion{});
}
void setSegmentVersion(Chunk& root,const SegmentVersion& value) {
    if(segmentVersion(root)!=value)setDocumentVersion(root,value);
}
void setSegmentGuid(Chunk& root,const Guid& id) {
    if(kind(root)!=Kind::segment||id==Guid{})throw std::runtime_error("Expected a nonzero Segment GUID");
    if(auto* field=optional(root,"guid")){
        if(field->data.size()!=id.size())throw std::runtime_error("Invalid Segment GUID");
        putGuid(field->data,0,id);
    } else root.children.push_back(leaf("guid",Bytes(id.begin(),id.end())));
}
std::size_t addTrack(Chunk& root,TrackType type,std::uint32_t groups) {
    if(!groups)throw std::runtime_error("Track must belong to a group");
    auto& tracks=required(root,"LIST","trkl").children;std::uint32_t position=0;
    for(const auto& t:tracks)if(t.id=="RIFF"&&t.type=="DMTK") {
        const auto p=read32(required(t,"trkh").data,16);if(p==UINT32_MAX)throw std::runtime_error("Track position exhausted");position=std::max(position,p+1);
    }
    Chunk fresh;
    if(type==TrackType::sequence) {
        Bytes notes(4),curves(4);put32(notes,0,20);put32(curves,0,32);
        fresh=newTrack(0xd2ac2886,groups,position,leaf("seqt",join({leaf("evtl",notes),leaf("curl",curves)})));
    } else if(type==TrackType::tempo) {Bytes b(20);put32(b,0,16);putDouble(b,12,120);fresh=newTrack(0xd2ac2885,groups,position,leaf("tetr",b));}
    else if(type==TrackType::meter) {Bytes b(12);put32(b,0,8);b[8]=4;b[9]=4;put16(b,10,4);fresh=newTrack(0xd2ac2888,groups,position,container("LIST","TIMS",{leaf("tims",b)}));}
    else if(type==TrackType::chords)fresh=newTrack(chordTrackClass,groups,position,newChordList());
    else if(type==TrackType::signposts) {
        fresh=newTrack(signpostTrackClass,groups,position,leaf("sgnp",{12,0,0,0}));
        putGuid(required(fresh,"trkh").data,0,signpostTrackIdentity);
    }
    else if(type==TrackType::commands)fresh=newTrack(commandTrackClass,groups,position,leaf("cmnd",{12,0,0,0}));
    else if(type==TrackType::parameters) {
        fresh=newTrack(paramTrackClass,groups,position,container("LIST","prmt"));
        putGuid(required(fresh,"trkh").data,0,paramTrackIdentity);
        fresh.children.insert(fresh.children.begin()+1,leaf("trkx",{0x38,0,0,0,0,0,0,0}));
    }
    else if(type==TrackType::scripts) {
        fresh=newTrack(scriptTrackClass,groups,position,container("LIST","scrt",{container("LIST","scrl")}));
        putGuid(required(fresh,"trkh").data,0,scriptTrackIdentity);
        fresh.children.insert(fresh.children.begin()+1,leaf("trkx",{0x38,0,0,0,0,0,0,0}));
    }
    else if(type==TrackType::segmentRefs) {
        fresh=newTrack(segmentTriggerClass,groups,position,container("LIST","segt",{leaf("sgth",Bytes(4)),container("LIST","lsgl")}));
        putGuid(required(fresh,"trkh").data,0,segmentTriggerIdentity);
    }
    else if(type==TrackType::mutes) {
        fresh=newTrack(muteTrackClass,groups,position,leaf("mute",{}));
        fresh.children.back()=leaf("trkx",{8,0,0,0,0,0,0,0});
    }
    else if(type==TrackType::markers||type==TrackType::lyrics) {
        const bool marker=type==TrackType::markers;
        fresh=newTrack(marker?markerTrackClass:lyricTrackClass,groups,position,container("LIST",marker?"MARK":"lyrt"));
        putGuid(required(fresh,"trkh").data,0,marker?markerTrackIdentity:lyricTrackIdentity);
        fresh.children.insert(fresh.children.begin()+1,leaf("trkx",{static_cast<std::uint8_t>(marker?8:16),0,0,0,0,0,0,0}));
        if(!marker)fresh.children.pop_back();
    }
    else if(type==TrackType::styles||type==TrackType::chordMaps) {
        const auto style=type==TrackType::styles;
        fresh=newTrack(style?styleTrackClass:chordMapTrackClass,groups,position,container("LIST",style?"sttr":"pftr"));
        fresh.children.insert(fresh.children.begin()+1,leaf("trkx",{0x38,0,0,0,0,0,0,0}));
    }
    else if(type==TrackType::patterns) {
        const auto segment=inspectSegment(root);
        const auto meter=segmentPropertyMeter(segment).at(0);
        const StyleSettings settings{{meter.beats,meter.denominator,meter.grids},music::TempoMap(segment.tempos).bpmAt(0)};
        fresh=newTrack(patternTrackClass,groups,position,newPatternTrack(settings));
    }
    else {
        const auto band=newBand("Band1");
        Bytes autoDownload(4);put32(autoDownload,0,1);
        fresh=newTrack(0xd2ac2894,groups,position,container("RIFF","DMBT",{leaf("bdth",autoDownload),
            container("LIST","lbdl",{container("LIST","lbnd",{leaf("bd2h",Bytes(8)),band})})}));
    }
    tracks.push_back(std::move(fresh));return tracks.size()-1;
}
void setTrackGroups(Chunk& root,std::size_t track,std::uint32_t groups) {if(!groups)throw std::runtime_error("Empty track groups");put32(required(trackAt(root,track),"trkh").data,20,groups);}
std::uint32_t trackFlags(const Chunk& root,std::size_t index) {
    const auto& track=trackAt(root,index);
    if(const auto* extras=optional(track,"trkx"))return read32(extras->data,0);
    const auto* header=optional(track,"trkh");
    if(header&&header->data.size()>=4&&read32(header->data,0)==signpostTrackClass)
        return trackPlayEnabled|trackNotificationEnabled;
    return 0x38u;
}
void setTrackFlag(Chunk& root,std::size_t index,std::uint32_t flag,bool enabled) {
    auto& track=trackAt(root,index);
    const auto before=trackFlags(root,index);
    const auto after=enabled?before|flag:before&~flag;
    if(after==before)return;
    auto* extras=optional(track,"trkx");
    if(!extras){
        auto position=std::find_if(track.children.begin(),track.children.end(),[](const auto& chunk){return chunk.id=="trkh";});
        if(position==track.children.end())throw std::runtime_error("Missing track header");
        extras=&*track.children.insert(position+1,leaf("trkx",Bytes(8)));
    }
    put32(extras->data,0,after);
}
std::uint32_t trackProducerFlags(const Chunk& root,std::size_t index) {
    const auto* flags=optional(trackAt(root,index),"sgpo");
    return flags?read32(flags->data,0):0;
}
void setTrackDesignOnly(Chunk& root,std::size_t index,bool enabled) {
    const auto before=trackProducerFlags(root,index);
    const auto after=enabled?before|trackAuditionOnly:before&~trackAuditionOnly;
    if(before==after)return;
    auto& track=trackAt(root,index);
    auto* flags=optional(track,"sgpo");
    if(flags&&after==0&&flags->data.size()==4){
        std::erase_if(track.children,[](const auto& child){return child.id=="sgpo";});
        return;
    }
    if(!flags){
        auto position=std::find_if(track.children.begin(),track.children.end(),[](const auto& child){return child.id=="trkx";});
        if(position==track.children.end()){
            required(track,"trkh");
            position=std::find_if(track.children.begin(),track.children.end(),[](const auto& child){return child.id=="trkh";});
        }
        flags=&*track.children.insert(position+1,leaf("sgpo",Bytes(4)));
    }
    put32(flags->data,0,after);
}
Chunk runtimeSegment(const Chunk& source) {
    if(kind(source)!=Kind::segment)throw std::runtime_error("Choose a Segment for Runtime export");
    auto result=source;
    std::erase_if(result.children,[](const auto& chunk){return chunk.id=="LIST"&&chunk.type=="sgdl";});
    if(auto* tracks=optional(result,"LIST","trkl"))
        std::erase_if(tracks->children,[](auto& track){
            if(track.id!="RIFF"||track.type!="DMTK")return false;
            const auto* flags=optional(track,"sgpo");
            if(flags&&(read32(flags->data,0)&trackAuditionOnly)!=0)return true;
            if(auto* pattern=track.find("RIFF","DMPT"))stripEmbeddedPatternDesign(*pattern);
            std::erase_if(track.children,[](const auto& child){return child.id=="LIST"&&child.type=="psql";});
            return false;
        });
    return result;
}
std::size_t setTempoEvent(Chunk& root,std::size_t track,std::optional<std::size_t> index,music::Tempo value) {
    if(value.time<0||value.time>INT32_MAX||!std::isfinite(value.bpm)||value.bpm<1||value.bpm>1000)
        throw std::runtime_error("Invalid tempo event");
    auto& chunk=required(trackAt(root,track),"tetr");
    const auto size=stride(chunk,16);
    auto list=records(chunk,16);
    if(index&&*index>=list.size())throw std::runtime_error("Tempo index out of range");
    if(!index)list.push_back({Bytes(size)});
    auto& edited=list[index.value_or(list.size()-1)];
    const bool moved=!index||readSigned32(edited.bytes,0)!=value.time;
    edited.pasted=true;
    signed32(edited.bytes,0,value.time);
    putDouble(edited.bytes,8,value.bpm);
    writeRecords(chunk,list,size,moved);
    return static_cast<std::size_t>(std::ranges::find(list,true,&Record::pasted)-list.begin());
}
void deleteTempoEvent(Chunk& root,std::size_t track,std::size_t index) {
    auto& chunk=required(trackAt(root,track),"tetr");const auto s=stride(chunk,16);auto list=records(chunk,16);
    if(index>=list.size())throw std::runtime_error("Tempo index out of range");list.erase(list.begin()+static_cast<std::ptrdiff_t>(index));writeRecords(chunk,list,s,false);
}
void setMeterEvent(Chunk& root,std::size_t track,std::optional<std::size_t> index,music::Meter value) {
    auto& chunk=required(required(trackAt(root,track),"LIST","TIMS"),"tims");
    editTimed(chunk,8,index,value,[](auto v){if(v.time>INT32_MAX)throw std::runtime_error("Meter time overflow");(void)music::MeterMap({v});},
        [](auto& b,auto v){signed32(b,0,v.time);b[4]=v.beats;b[5]=v.denominator;put16(b,6,v.grids);});
}
namespace {
music::Tick correspondingBeat(const music::MeterMap& from,const music::MeterMap& to,music::Tick tick) {
    const auto position=from.position(tick);
    const auto bar=to.time({position.measure,1,0});
    return to.time({position.measure,std::min(position.beat,static_cast<int>(to.at(bar).beats)),0});
}
void reflowTempos(Chunk& root,const TrackInfo& track,const music::MeterMap& from,const music::MeterMap& to) {
    auto& events=required(trackAt(root,track.index),"tetr");
    const auto size=stride(events,16);
    auto list=records(events,16);
    struct Beat {
        std::vector<std::pair<std::size_t,music::Tick>> offsets;
        bool moved=false;
    };
    std::map<music::Tick,Beat> beats;
    for(std::size_t i=0;i<list.size();++i){
        const auto time=readSigned32(list[i].bytes,0);
        if(!time)continue;
        const auto oldBeat=from.boundaryAtOrBefore(time,music::Pulse::beat);
        const auto nextBeat=correspondingBeat(from,to,time);
        auto& beat=beats[nextBeat];
        beat.moved|=nextBeat!=oldBeat||from.beatLength(time)!=to.beatLength(nextBeat);
        beat.offsets.emplace_back(i,time-oldBeat);
    }
    bool edited=false;
    for(const auto& [start,beat]:beats)if(beat.moved){
        const auto end=to.boundaryAtOrAfter(start+1,music::Pulse::beat);
        const auto first=start+(start==0);
        const auto last=end-1;
        auto offset=beat.offsets.front().second;
        if(beat.offsets.size()>1){
            // Reflow the cell in record order after its farthest old tick.
            for(const auto& [index,tick]:beat.offsets)offset=std::max(offset,tick);
            offset=std::min(offset+1,std::max<music::Tick>(0,end-start-static_cast<music::Tick>(beat.offsets.size())));
        }
        auto at=start+offset;
        for(const auto& [index,tick]:beat.offsets){
            const auto time=std::clamp(at++,std::min(first,last),last);
            edited|=time!=readSigned32(list[index].bytes,0);
            signed32(list[index].bytes,0,time);
        }
    }
    if(edited)writeRecords(events,list,size,true);
}
void reflowMeterDependents(Chunk& root,const SegmentView& before,const SegmentView& after) {
    constexpr std::uint32_t tempoTrackClass=0xd2ac2885,bandTrackClass=0xd2ac2894;
    for(const auto& track:before.tracks)if(track.classId==tempoTrackClass||track.classId==bandTrackClass){
        const auto from=trackMeter(before,track.index),to=trackMeter(after,track.index);
        const auto geometry=[](const auto& event){return std::tuple(event.time,event.beats,event.denominator);};
        if(std::ranges::equal(from.events(),to.events(),{},geometry,geometry))continue;
        if(track.classId==tempoTrackClass){reflowTempos(root,track,from,to);continue;}
        for(const auto& event:before.bands)if(event.address.track==track.index&&event.logical>=0){
            const auto beat=correspondingBeat(from,to,event.logical);
            const auto room=to.boundaryAtOrAfter(beat+1,music::Pulse::beat)-beat;
            const auto logical=beat+std::min(from.position(event.logical).tick,room-1);
            if(logical!=event.logical)
                setBandEvent(root,track.index,event.address.event,logical,event.physical+logical-event.logical,bandAt(root,event.address));
        }
    }
}
void finishMeterEdit(Chunk& edited,const SegmentView& before,std::size_t track,music::Tick firstChange) {
    const auto after=inspectSegment(edited);
    const auto oldMap=trackMeter(before,track);
    if(before.primaryMeterTrack==track&&!before.referenceLength&&before.length>firstChange&&
        before.length==oldMap.measureStart(before.length)){
        const auto meter=trackMeter(after,track);
        const auto length=meter.time(oldMap.position(before.length));
        const bool fullLoop=!before.loopStart&&before.loopEnd==before.length;
        if(length>INT32_MAX||length<=before.loopStart||(!fullLoop&&length<before.loopEnd))
            throw std::runtime_error("The new Time Signature would put Length or Loop outside the Segment range");
        auto& header=required(edited,"segh").data;
        signed32(header,4,length);
        if(fullLoop)signed32(header,16,length);
    }
    reflowMeterDependents(edited,before,after);
}
}
void changeMeterAtMeasure(Chunk& root,std::size_t track,std::optional<std::size_t> index,music::Meter value) {
    const auto before=inspectSegment(root);
    const auto previous=std::ranges::find_if(before.meterEvents,[&](const auto& ref){
        return ref.track==track&&index==ref.index;
    });
    const auto oldMap=trackMeter(before,track);
    const auto& old=oldMap.at(value.time);
    const bool moved=previous!=before.meterEvents.end()&&previous->meter.time!=value.time;
    if((!moved&&old.beats==value.beats&&old.denominator==value.denominator)||
        oldMap.measureStart(value.time)!=value.time){
        setMeterEvent(root,track,index,value);
        return;
    }

    auto edited=root;
    if(moved){
        for(const auto& event:before.meterEvents)if(event.track==track&&event.meter.time==value.time){
            deleteMeterEvent(edited,track,event.index);
            if(event.index<*index)--*index;
            break;
        }
    }
    const music::MeterMap replacement({music::Meter{0,value.beats,value.denominator,value.grids}});
    auto& chunk=required(required(trackAt(edited,track),"LIST","TIMS"),"tims");
    const auto recordSize=stride(chunk,8);
    music::Tick next=INT64_MAX;
    for(const auto& ref:before.meterEvents)
        if(ref.track==track&&ref.meter.time>value.time)next=std::min(next,ref.meter.time);
    if(!moved&&next!=INT64_MAX){
        const auto bars=oldMap.position(next).measure-oldMap.position(value.time).measure;
        const auto shift=value.time+replacement.measureLength(0)*bars-next;
        for(std::size_t offset=4;offset<chunk.data.size();offset+=recordSize){
            const music::Tick start=readSigned32(chunk.data,offset);
            if(start>value.time){
                const auto moved=start+shift;
                if(moved>INT32_MAX)throw std::runtime_error("Time Signature is outside the Segment range");
                signed32(chunk.data,offset,moved);
            }
        }
    }
    setMeterEvent(edited,track,index,value);
    finishMeterEdit(edited,before,track,value.time);
    root=std::move(edited);
}
void exchangeTimingEvents(Chunk& root,std::size_t track,std::size_t first,std::size_t second) {
    if(first==second)return;
    const auto exchange=[&](Chunk& chunk,std::size_t minimum,std::size_t payloadBegin,std::size_t payloadEnd=SIZE_MAX){
        auto& bytes=chunk.data;
        const auto size=read32(bytes,0);
        if(size<minimum||(bytes.size()-4)%size||std::max(first,second)>=(bytes.size()-4)/size)
            throw std::runtime_error("Select two timing events");
        const auto a=4+first*size,b=4+second*size;
        const auto end=std::min<std::size_t>(size,payloadEnd);
        std::swap_ranges(bytes.begin()+a+payloadBegin,bytes.begin()+a+end,bytes.begin()+b+payloadBegin);
        return std::min(readSigned32(bytes,a),readSigned32(bytes,b));
    };
    auto& owner=trackAt(root,track);
    const auto identity=readGuid(required(owner,"trkh").data,0);
    const auto type=read32(required(owner,"trkh").data,0);
    if(type==tempoTrackClass)exchange(required(owner,"tetr"),16,4);
    else if(identity==commandTrackIdentity)exchange(required(owner,"cmnd"),11,7);
    else if(identity==signpostTrackIdentity){
        auto& chunk=required(owner,"sgnp");
        exchange(chunk,10,4,8);
        exchange(chunk,10,10);
    }else if(type==meterTrackClass){
        const auto before=inspectSegment(root);
        auto edited=root;
        const auto at=exchange(required(required(trackAt(edited,track),"LIST","TIMS"),"tims"),8,4);
        finishMeterEdit(edited,before,track,at);
        root=std::move(edited);
    }else throw std::runtime_error("Select a timing track");
}
std::vector<std::size_t> placeTimedTrackEvents(Chunk& root,std::size_t track,
    std::span<const TimedTrackPlacement> placements,bool copy) {
    auto& owner=trackAt(root,track);
    auto next=owner;
    const auto identity=readGuid(required(next,"trkh").data,0);
    const bool script=identity==scriptTrackIdentity;
    if(!script&&identity!=segmentTriggerIdentity)throw std::runtime_error("Select a Script or Segment Trigger Track");
    if(script)if(const auto* flags=optional(next,"trkx");flags&&(read32(flags->data,0)&0x40))
        throw std::runtime_error("Select a Music Time Script Track");
    auto& entries=required(required(next,"LIST",script?"scrt":"segt"),"LIST",script?"scrl":"lsgl").children;
    const auto isEvent=[&](const Chunk& entry){return entry.id=="LIST"&&entry.type==(script?"scre":"lseg");};
    std::vector<Chunk*> events;
    for(auto& entry:entries)if(isEvent(entry))events.push_back(&entry);
    const auto length=readSigned32(required(root,"segh").data,4);
    std::vector<Chunk> copies;
    std::vector<std::size_t> result;
    std::set<std::size_t> placed;
    for(const auto& [index,offset]:placements){
        if(index>=events.size()||!placed.insert(index).second||offset<=-music::Tick(length)||offset>=length)
            throw std::runtime_error("Select distinct events inside the Segment");
        auto& event=copy?copies.emplace_back(*events[index]):*events[index];
        auto& header=required(event,script?"scrh":"sgih").data;
        for(const std::size_t field:{script?4u:0u,script?8u:4u}){
            const auto at=readSigned32(header,field)+offset;
            if(at<0||at>=length)throw std::runtime_error("Place the event inside the Segment");
            signed32(header,field,at);
        }
        result.push_back(copy?events.size()+copies.size()-1:index);
    }
    for(auto& entry:copies)entries.push_back(std::move(entry));
    owner=std::move(next);
    return result;
}
void deleteMeterEvent(Chunk& root,std::size_t track,std::size_t index) {
    auto& chunk=required(required(trackAt(root,track),"LIST","TIMS"),"tims");const auto s=stride(chunk,8);auto list=records(chunk,8);
    if(index>=list.size())throw std::runtime_error("Meter index out of range");list.erase(list.begin()+static_cast<std::ptrdiff_t>(index));writeRecords(chunk,list,s,false);
}
std::vector<std::size_t> changeNotes(Chunk& root,std::size_t track,const std::vector<NoteChange>& changes) {
    auto parts=sequence(root,track);auto& events=required(parts,"evtl");const auto s=stride(events,20);auto list=noteRecords(parts,events);
    std::set<std::size_t> seen;bool moved=false;
    for(const auto& change:changes) {
        validateNote(change.note);if(!seen.insert(change.index).second)throw std::runtime_error("Duplicate note edit");
        auto found=std::find_if(list.begin(),list.end(),[&](const auto& r){return r.original==change.index;});
        if(found==list.end())throw std::runtime_error("Note edit index out of range");
        auto& b=found->bytes;auto offset=readSigned16(b,12);
        if(change.belongsTo) {
            if(*change.belongsTo<INT32_MIN||*change.belongsTo>INT32_MAX)
                throw std::runtime_error("Belongs to Beat offset exceeds signed SHORT");
            const auto difference=change.note.time-*change.belongsTo;
            if(difference<INT16_MIN||difference>INT16_MAX)throw std::runtime_error("Belongs to Beat offset exceeds signed SHORT");
            offset=static_cast<std::int16_t>(difference);
        }
        const auto logical=change.note.time-offset;moved|=logical!=readSigned32(b,0);
        const ProducerSequenceEvent event{
            .logical_time = checkedSigned32(logical), .duration = checkedSigned32(change.note.duration),
            .channel = change.note.channel, .offset = offset, .status = b[14],
            .data1 = change.note.pitch, .data2 = change.note.velocity
        };
        producer_sequence_write_event(b.data(), &event);
        if(found->expression)std::erase_if(found->expression->points,[&](const auto& point){return point.offset>=event.duration;});
    }
    writeNoteRecords(parts,events,list,s,moved);std::vector<std::size_t> result;std::vector<std::size_t> mapping;
    std::size_t n=0;for(const auto& r:list)if(r.original!=SIZE_MAX){if(mapping.size()<=r.original)mapping.resize(r.original+1);mapping[r.original]=n++;}
    for(const auto& change:changes)result.push_back(mapping.at(change.index));commitSequence(root,track,parts);return result;
}
std::vector<CurveRef> inspectSequenceCurves(const Chunk& root,std::size_t track) {
    const auto parts=sequence(root,track);const auto* curves=optional(parts,"curl");if(!curves)return {};
    std::size_t width;
    const auto status = producer_sequence_stride(curves->data.data(), curves->data.size(),
                                                   PRODUCER_SEQUENCE_CURVE_BYTES, &width);
    if (status == PRODUCER_SEQUENCE_TRUNCATED_FIELD)
        throw std::runtime_error("Truncated binary field");
    if (status != PRODUCER_SEQUENCE_OK)
        throw std::runtime_error("Unsupported event record size");

    std::vector<CurveRef> result;
    for (std::size_t at = 4; at < curves->data.size(); at += width) {
        const auto event = producer_sequence_read_curve(curves->data.data() + at, width);
        const music::Curve curve{
            .time = event.time, .duration = event.duration, .resetDuration = event.reset_duration,
            .channel = event.channel, .start = event.start, .end = event.end, .reset = event.reset,
            .offset = event.offset, .controller = {event.type, event.controller, event.parameter},
            .shape = event.shape, .flags = event.flags, .merge = event.merge
        };
        result.push_back({curve, track, result.size(), music::supportedCurve(curve)});
    }
    return result;
}
std::size_t insertCurve(Chunk& root,std::size_t track,const music::Curve& c) {
    auto parts=sequence(root,track);auto& chunk=ensureCurve(parts);const auto s=stride(chunk,28);auto list=records(chunk,28);
    Bytes b(s);writeCurve(b,c,c.offset);list.push_back({std::move(b),SIZE_MAX,true});writeRecords(chunk,list,s,true);
    const auto at=std::find_if(list.begin(),list.end(),[](const auto& r){return r.pasted;})-list.begin();commitSequence(root,track,parts);return static_cast<std::size_t>(at);
}
std::size_t changeCurve(Chunk& root,std::size_t track,std::size_t index,const music::Curve& c) {
    return changeCurves(root,track,{{index,c}}).front();
}
std::vector<std::size_t> changeCurves(Chunk& root,std::size_t track,const std::vector<CurveChange>& changes) {
    if(changes.empty())return {};
    auto parts=sequence(root,track);auto& chunk=required(parts,"curl");const auto s=stride(chunk,28);auto list=records(chunk,28);
    std::set<std::size_t> seen;
    for(const auto& change:changes){
        if(change.index>=list.size()||!seen.insert(change.index).second)
            throw std::runtime_error("Invalid or duplicate Curve edit index");
        auto& record = list[change.index].bytes;
        writeCurve(record,change.curve,readSigned16(record,16));
    }
    writeRecords(chunk,list,s,true);
    std::vector<std::size_t> positions(list.size()),result;
    for(std::size_t i=0;i<list.size();++i)positions[list[i].original]=i;
    for(const auto& change:changes)result.push_back(positions[change.index]);
    commitSequence(root,track,parts);
    return result;
}
void deleteSequenceSelection(Chunk& root,std::size_t track,const SequenceSelection& selection) {
    auto parts=sequence(root,track);const auto channels=sequenceChannels(parts);
    auto& events=required(parts,"evtl");auto notes=noteRecords(parts,events);
    const auto count=std::count_if(notes.begin(),notes.end(),[](const auto& r){return r.original!=SIZE_MAX;});checkSelection(selection.notes,static_cast<std::size_t>(count));
    const std::set<std::size_t> selected(selection.notes.begin(),selection.notes.end());std::erase_if(notes,[&](const auto& r){return selected.contains(r.original);});writeNoteRecords(parts,events,notes,stride(events,20),false);
    if(!selection.curves.empty()) {
        auto& curves=required(parts,"curl");auto list=records(curves,28);checkSelection(selection.curves,list.size());const std::set<std::size_t> ids(selection.curves.begin(),selection.curves.end());
        std::erase_if(list,[&](const auto& r){return ids.contains(r.original);});writeRecords(curves,list,stride(curves,28),false);
    }
    commitSequenceDeletion(root,track,parts,channels);
}
namespace {
std::size_t channelOffset(bool curve){return curve?12:8;}
std::uint32_t controllerKey(const Bytes& record){
    return (std::uint32_t(record[24])<<24)|(std::uint32_t(record[26])<<16)|(record.size()>=32?read16(record,28):0);
}
SequenceClipboard copy(const Chunk& root,std::size_t track,const SequenceSelection* selection,music::Tick begin,music::Tick end,
    std::optional<std::uint32_t> channel={}) {
    const auto parts=sequence(root,track);auto output=container("LIST","seqt");music::Tick anchor=INT64_MAX,last=INT64_MIN;
    for(const bool curve:{false,true}) {
        const auto* source=optional(parts,curve?"curl":"evtl");if(!source){if(curve&&selection&&!selection->curves.empty())throw std::runtime_error("Curve selection missing");continue;}
        const auto s=stride(*source,curve?28:20);const auto list=curve?records(*source,28):noteRecords(parts,*source);std::set<std::size_t> ids;
        if(selection){const auto& chosen=curve?selection->curves:selection->notes;std::size_t count=curve?list.size():static_cast<std::size_t>(std::count_if(list.begin(),list.end(),[](const auto& r){return r.original!=SIZE_MAX;}));checkSelection(chosen,count);ids.insert(chosen.begin(),chosen.end());}
        std::vector<Record> chosen;
        for(const auto& r:list) {
            if(r.original==SIZE_MAX)continue;
            const auto at=physical(r.bytes,curve);
            if(selection?!ids.contains(r.original):at<begin||at>=end)continue;
            if(channel&&read32(r.bytes,channelOffset(curve))!=*channel)continue;
            chosen.push_back(r);anchor=std::min(anchor,at);last=std::max(last,at+std::max<music::Tick>(1,readSigned32(r.bytes,4)));
        }
        auto& target=output.children.emplace_back(leaf(curve?"curl":"evtl",{}));
        if(curve)writeRecords(target,chosen,s,false);
        else writeNoteRecords(output,target,chosen,s,false);
    }
    if(anchor==INT64_MAX)throw std::runtime_error("No timed events to copy");
    return {join(output.children),selection?anchor:begin,selection?last-anchor:end-begin,!selection};
}
}
SequenceClipboard copySequenceSelection(const Chunk& root,std::size_t track,const SequenceSelection& selection){return copy(root,track,&selection,0,0);}
void deleteSequenceRange(Chunk& root,std::size_t track,music::Tick begin,music::Tick end,std::optional<std::uint32_t> channel) {
    if(begin>=end)throw std::runtime_error("Empty sequence range");
    auto parts=sequence(root,track);const auto channels=sequenceChannels(parts);
    for(const bool curve:{false,true})if(auto* chunk=optional(parts,curve?"curl":"evtl")) {
        const auto s=stride(*chunk,curve?28:20);auto list=curve?records(*chunk,28):noteRecords(parts,*chunk);
        std::erase_if(list,[&](const auto& r){
            const auto at=physical(r.bytes,curve);
            return r.original!=SIZE_MAX&&at>=begin&&at<end&&(!channel||read32(r.bytes,channelOffset(curve))==*channel);
        });
        if(curve)writeRecords(*chunk,list,s,false);
        else writeNoteRecords(parts,*chunk,list,s,false);
    }
    commitSequenceDeletion(root,track,parts,channels);
}
SequenceClipboard copySequenceRange(const Chunk& root,std::size_t track,music::Tick begin,music::Tick end,std::optional<std::uint32_t> channel) {
    if(begin>=end)throw std::runtime_error("Empty sequence range");return copy(root,track,nullptr,begin,end,channel);
}
SequenceSelection pasteSequence(Chunk& root,std::size_t track,const SequenceClipboard& clip,music::Tick at,bool overwrite,
    std::optional<std::uint32_t> channel) {
    if(at<INT32_MIN||at>INT32_MAX||clip.span<0||clip.span>UINT32_MAX||clip.anchor<INT32_MIN-32768LL||
        clip.anchor>INT32_MAX+32767LL||(channel&&*channel>=0xfffffffcu))throw std::runtime_error("Invalid clipboard position or PChannel");
    const auto source=container("LIST","seqt",Chunk::parseChunks(clip.payload));auto parts=sequence(root,track);SequenceSelection result;
    const auto channels=overwrite?sequenceChannels(parts):PartChannels{};
    const auto end=at+clip.span;
    for(const bool curve:{false,true}) {
        const auto id=curve?"curl":"evtl";
        const auto minimum=curve?28u:20u;
        const auto* from=optional(source,id);
        auto incoming=from?(curve?records(*from,minimum):noteRecords(source,*from)):std::vector<Record>{};
        auto* target=optional(parts,id);
        if(incoming.empty()&&(!overwrite||!clip.range||!target))continue;
        if(!target)target=curve?&ensureCurve(parts):&required(parts,"evtl");
        auto list=curve?records(*target,minimum):noteRecords(parts,*target);
        const auto s=incoming.empty()?stride(*target,minimum):std::max(stride(*target,minimum),stride(*from,minimum));
        std::uint64_t expressionIdentity=0;
        for(const auto* records:{&list,&incoming})for(const auto& record:*records)
            if(record.expression)expressionIdentity=std::max(expressionIdentity,record.expression->identity);
        std::set<std::uint32_t> controllers;
        if(curve&&overwrite&&!clip.range)for(const auto& record:incoming)controllers.insert(controllerKey(record.bytes));
        const auto removed=overwrite?std::erase_if(list,[&](const auto& r){
            const auto p=physical(r.bytes,curve);
            const bool inRange=p>=at&&(p<end||(!curve&&!clip.range&&p==end));
            return r.original!=SIZE_MAX&&inRange&&(!channel||read32(r.bytes,channelOffset(curve))==*channel)
                &&(!curve||clip.range||controllers.contains(controllerKey(r.bytes)));
        }):0;
        if(incoming.empty()&&!removed)continue;
        const bool sorting=!incoming.empty();
        for(auto& r:incoming){
            const auto logical = checkedSigned32(music::Tick(readSigned32(r.bytes,0)) + at - clip.anchor);
            producer_sequence_place_record(r.bytes.data(), curve, logical, channel ? &*channel : nullptr);
            if(r.expression){
                if(expressionIdentity==UINT64_MAX)throw std::runtime_error("Sequence Note Expression identity capacity");
                r.expression->identity=++expressionIdentity;
            }
            r.pasted=true;list.push_back(std::move(r));
        }
        if(curve)writeRecords(*target,list,s,sorting);
        else writeNoteRecords(parts,*target,list,s,sorting);
        std::size_t n=0;
        for(const auto& r:list)if(curve||noteRecord(r.bytes)){if(r.pasted)(curve?result.curves:result.notes).push_back(n);++n;}
    }
    if(overwrite)commitSequenceDeletion(root,track,parts,channels);
    else commitSequence(root,track,parts);
    return result;
}
namespace {
// Identified design record shared with the earlier Producer reconstruction.
constexpr Guid laneDesign{0x45,0xaa,0x3b,0xe1,0xe2,0x37,0x47,0x86,0xa5,0x17,0x43,0x43,0x4c,0x41,0x4e,0x31};
constexpr Guid extraBarsDesign{0x85,0x1e,0xc1,0x4a,0xac,0x27,0x48,0xad,0x8a,0x51,0x45,0x58,0x42,0x41,0x52,0x31};
using PartControllers=std::map<std::uint32_t,std::vector<music::Controller>>;

bool appendController(PartControllers& parts,std::uint32_t channel,music::Controller controller) {
    auto& lanes=parts[channel];
    if(std::find(lanes.begin(),lanes.end(),controller)!=lanes.end())return false;
    lanes.push_back(controller);
    return true;
}
std::optional<PartControllers> declaredControllerLanes(const Chunk& track) {
    PartControllers result;
    const auto* field=track.find("qCCL");
    if(!field)return result;
    const auto& data=field->data;
    if(data.size()<24||(data.size()-24)%8||readGuid(data,0)!=laneDesign||read32(data,16)!=1||
       read32(data,20)!=(data.size()-24)/8||
       std::count_if(track.children.begin(),track.children.end(),[](const auto& c){return c.id=="qCCL";})!=1)return {};
    for(std::size_t at=24;at<data.size();at+=8){
        const auto channel=read32(data,at);
        const music::Controller controller{data[at+4],data[at+5],read16(data,at+6)};
        if(channel>=channelLimit||!music::supportedController(controller)||!appendController(result,channel,controller))return {};
    }
    return result;
}
const Chunk* originalPartLayout(const Chunk& track) {
    if (std::count_if(track.children.begin(),track.children.end(),[](const auto& child){
            return child.id=="LIST" && child.type=="psql";
        }) != 1) return nullptr;
    const auto* layout = track.find("LIST","psql");
    if (std::count_if(layout->children.begin(),layout->children.end(),[](const auto& child){
            return child.id=="psqc";
        }) != 1) return nullptr;
    const auto* settings = layout->find("psqc");
    return settings->data.size() == 56 ? settings : nullptr;
}
std::optional<bool> originalControllerLanesExpanded(const Chunk& layout) {
    if (std::ranges::count(layout.children,std::string{"cvau"},&Chunk::id)!=1) return {};
    const auto& data=layout.find("cvau")->data;
    if(data.size()!=4||read32(data,0)>1)return {};
    return read32(data,0)==0;
}
struct SequenceExtraBars { std::uint32_t extension=0; std::optional<std::uint32_t> pickup; };
std::optional<std::map<std::uint32_t,SequenceExtraBars>> sequenceExtraBars(const Chunk& track) {
    std::map<std::uint32_t,SequenceExtraBars> result;
    const auto* field = track.find("qExB");
    if (!field) return result;
    const auto& data = field->data;
    if (data.size()<24 || readGuid(data,0)!=extraBarsDesign ||
        std::count_if(track.children.begin(),track.children.end(),[](const auto& child){return child.id=="qExB";})!=1)
        return {};
    const auto version=read32(data,16);
    if(version!=1&&version!=2)return {};
    const std::size_t stride=version==1?8:12;
    if((data.size()-24)%stride || read32(data,20)!=(data.size()-24)/stride)return {};
    for (std::size_t at=24;at<data.size();at+=stride) {
        const auto channel=read32(data,at);
        const SequenceExtraBars bars{read32(data,at+4),version==2?std::optional(read32(data,at+8)):std::nullopt};
        if (channel>=channelLimit || (!bars.extension&&!bars.pickup.value_or(0)) ||
            bars.extension>maxSequenceExtensionBars || bars.pickup.value_or(0)>maxSequenceExtensionBars ||
            !result.emplace(channel,bars).second) return {};
    }
    return result;
}
}
std::vector<SequencePart> inspectSequenceParts(const Chunk& root,const SegmentView& view) {
    const auto& tracks=required(root,"LIST","trkl");
    std::map<std::size_t,PartControllers> channels;
    std::set<std::size_t> hasChannelZeroNotes;
    for(const auto& track:view.tracks)if(track.classId==sequenceTrackClass){
        const auto& chunk=tracks.children.at(track.index);
        auto& used=channels[track.index];
        if(auto lanes=declaredControllerLanes(chunk))used=std::move(*lanes);
        if(const auto channel=declaredPartChannel(chunk))used.try_emplace(*channel);
        if(const auto retained=retainedPartChannels(chunk))
            for(const auto channel:*retained)used.try_emplace(channel);
    }
    for(const auto& ref:view.notes)if(ref.note.channel<channelLimit){
        channels[ref.track].try_emplace(ref.note.channel);
        if(ref.note.channel==0)hasChannelZeroNotes.insert(ref.track);
    }
    for(const auto& ref:view.curves)if(ref.curve.channel<channelLimit){
        auto& used=channels[ref.track];
        used.try_emplace(ref.curve.channel);
        if(music::supportedController(ref.curve.controller))appendController(used,ref.curve.channel,ref.curve.controller);
    }
    for(const auto& lane:view.articulations)
        for(const auto& item:lane.articulations.definitions)channels[lane.track].try_emplace(item.pchannel);
    std::vector<SequencePart> result;
    for(const auto& track:view.tracks)if(track.classId==sequenceTrackClass){
        auto& used=channels[track.index];
        const auto& chunk=tracks.children.at(track.index);
        if(used.empty())used.try_emplace(0);
        const auto* display=used.size()==1?originalPartLayout(chunk):nullptr;
        const auto* settings=used.contains(0)?display:nullptr;
        // The recorded original layout identifies these two lanes only for a single channel-zero part.
        std::vector<std::pair<music::Controller,int>> heights;
        std::optional<bool> expanded;
        if(settings&&hasChannelZeroNotes.contains(track.index)){
            const auto& layout=*chunk.find("LIST","psql");
            expanded=originalControllerLanesExpanded(layout);
            for(const auto& lane:layout.children)if(lane.id=="cvsu"&&lane.data.size()==8){
                const auto code=read32(lane.data,4);
                if(code!=128&&code!=11)continue;
                const music::Controller controller=code==128?music::Controller{3,0,0}:music::Controller{4,11,0};
                appendController(used,0,controller);
                const auto height=read32(lane.data,0);
                if(height>=12&&height<=4094)
                    heights.emplace_back(controller,static_cast<int>(height)+2);
            }
        }
        const auto extra=sequenceExtraBars(chunk);
        for(auto& [channel,controllers]:used){
            SequencePart part{.track=track.index,.channel=channel,.groups=track.groups,
                .controllers=std::move(controllers),.name=track.name,
                .controllerHeights=std::move(heights),.nativeControllerLanesExpanded=expanded};
            if(display){
                const auto collapsed=read32(display->data,0);
                if(collapsed<=1)part.initiallyExpanded=collapsed==0;
            }
            if(settings){
                const auto extension=read32(settings->data,44), pickup=read32(settings->data,48);
                if(extension<=maxSequenceExtensionBars)part.extensionBars=extension;
                if(pickup<=maxSequenceExtensionBars)part.pickupBars=pickup;
            }
            if(extra&&extra->contains(channel)){
                part.extensionBars=extra->at(channel).extension;
                part.pickupBars=extra->at(channel).pickup.value_or(part.pickupBars);
            }
            result.push_back(std::move(part));
        }
    }
    return result;
}
void setSequenceControllerLanesExpanded(Chunk& root,std::size_t track,std::uint32_t channel,bool expanded) {
    const auto parts=inspectSequenceParts(root,inspectSegment(root));
    const auto part=std::ranges::find_if(parts,[&](const auto& item){return item.track==track&&item.channel==channel;});
    if(part==parts.end()||!part->nativeControllerLanesExpanded.has_value())
        throw std::runtime_error("Original CC display state is unavailable");
    auto& layout=required(trackAt(root,track),"LIST","psql");
    put32(required(layout,"cvau").data,0,expanded?0:1);
}
void setSequenceExtraBars(Chunk& root,std::size_t track,std::uint32_t channel,const SequenceExtraBarsChange& change) {
    if(!change.extensionBars&&!change.displayPickupBar)return;
    if(change.extensionBars.value_or(0)>maxSequenceExtensionBars)
        throw std::runtime_error("Extension bars is outside the Sequence Part range");
    const auto view=inspectSegment(root);
    const auto parts=inspectSequenceParts(root,view);
    const auto part=std::find_if(parts.begin(),parts.end(),[&](const auto& value){
        return value.track==track && value.channel==channel;
    });
    if(part==parts.end())throw std::runtime_error("Sequence Part is no longer available");
    auto extension=change.extensionBars.value_or(part->extensionBars);
    auto pickup=change.displayPickupBar
        ? (*change.displayPickupBar?std::max(1u,part->pickupBars):0u) : part->pickupBars;
    const bool reducingExtension=extension<part->extensionBars;
    const bool reducingPickup=pickup<part->pickupBars;
    if(reducingExtension||reducingPickup){
        music::Tick first=0,last=view.length;
        const auto include=[&](const auto& ref,const auto& event){
            if(ref.track!=track||event.channel!=channel)return;
            first=std::min(first,event.time);
            last=std::max(last,event.time+event.duration);
        };
        for(const auto& ref:view.notes)include(ref,ref.note);
        for(const auto& ref:view.curves)include(ref,ref.curve);
        const auto meter=trackMeter(view,track);
        const auto fit=[](music::Tick bars){
            return static_cast<std::uint32_t>(std::min<music::Tick>(bars,maxSequenceExtensionBars));
        };
        if(reducingPickup&&first<0)
            pickup=std::max(pickup,fit(1-meter.position(first).measure));
        if(reducingExtension&&last>view.length){
            // Sequence extensions preserve the Segment end's displacement from the next barline.
            const auto boundary=meter.boundaryAtOrAfter(view.length,music::Pulse::measure);
            const auto finalMeasure=meter.position(last-1+(boundary-view.length)).measure;
            extension=std::max(extension,fit(finalMeasure-meter.position(boundary).measure+1));
        }
    }
    if(part->extensionBars==extension&&part->pickupBars==pickup)return;
    auto& chunk=trackAt(root,track);
    auto extra=sequenceExtraBars(chunk);
    if(!extra)throw std::runtime_error("Unsupported Sequence Extra Bars design data");
    if(channel==0&&std::count_if(parts.begin(),parts.end(),[&](const auto& value){return value.track==track;})==1&&originalPartLayout(chunk)){
        auto& data=chunk.find("LIST","psql")->find("psqc")->data;
        if(change.extensionBars||extra->contains(channel))put32(data,44,extension);
        if(change.displayPickupBar||extra->contains(channel))put32(data,48,pickup);
        extra->erase(channel);
    }else if(extension||pickup){
        (*extra)[channel]={extension,pickup};
    }else{
        extra->erase(channel);
    }
    auto* field=chunk.find("qExB");
    if(extra->empty()){
        if(field)std::erase_if(chunk.children,[](const auto& child){return child.id=="qExB";});
        return;
    }
    const bool hasPickup=std::any_of(extra->begin(),extra->end(),[](const auto& entry){return entry.second.pickup.value_or(0)!=0;});
    const std::size_t stride=hasPickup?12:8;
    Bytes data(24+stride*extra->size());
    putGuid(data,0,extraBarsDesign);
    put32(data,16,hasPickup?2:1);
    put32(data,20,static_cast<std::uint32_t>(extra->size()));
    std::size_t at=24;
    for(const auto& [key,value]:*extra){
        put32(data,at,key);
        put32(data,at+4,value.extension);
        if(hasPickup)put32(data,at+8,value.pickup.value_or(0));
        at+=stride;
    }
    if(field)field->data=std::move(data);
    else chunk.children.push_back(leaf("qExB",std::move(data)));
}
std::size_t addSequencePart(Chunk& root,std::uint32_t groups,std::uint32_t channel) {
    if(!groups||channel>=channelLimit)throw std::runtime_error("Choose a Track Group and a valid PChannel");
    const auto parts=inspectSequenceParts(root,inspectSegment(root));
    if(std::any_of(parts.begin(),parts.end(),[&](const auto& part){return part.channel==channel&&(part.groups&groups);}))
        throw std::runtime_error("PChannel is used in this Track Group");
    const auto index=addTrack(root,TrackType::sequence,groups);
    declarePartChannel(trackAt(root,index),channel);
    return index;
}
void addSequenceControllerLane(Chunk& root,std::size_t track,std::uint32_t channel,music::Controller controller) {
    if(channel>=channelLimit||!music::supportedController(controller))throw std::runtime_error("Invalid Sequence controller lane");
    auto& chunk=trackAt(root,track);
    if(!declaredControllerLanes(chunk))throw std::runtime_error("Unsupported Sequence CC lane design data");
    const auto parts=inspectSequenceParts(root,inspectSegment(root));
    const auto part=std::find_if(parts.begin(),parts.end(),[&](const auto& p){return p.track==track&&p.channel==channel;});
    if(part==parts.end())throw std::runtime_error("Sequence Part is no longer available");
    if(std::find(part->controllers.begin(),part->controllers.end(),controller)!=part->controllers.end())return;
    auto* field=chunk.find("qCCL");
    if(!field){
        Bytes data(24);putGuid(data,0,laneDesign);put32(data,16,1);
        chunk.children.push_back(leaf("qCCL",std::move(data)));
        field=&chunk.children.back();
    }
    auto& data=field->data;
    const auto at=data.size();
    data.resize(at+8);
    put32(data,20,static_cast<std::uint32_t>((data.size()-24)/8));
    put32(data,at,channel);data[at+4]=controller.type;data[at+5]=controller.data;put16(data,at+6,controller.parameter);
}
bool canDeleteEmptySequenceControllerLane(const Chunk& root,const SegmentView& view,std::size_t track,
    std::uint32_t channel,music::Controller controller) {
    const auto& chunk=required(root,"LIST","trkl").children.at(track);
    const auto lanes=declaredControllerLanes(chunk);
    if(!lanes||chunk.find("LIST","psql"))return false;
    const auto part=lanes->find(channel);
    return part!=lanes->end()&&std::find(part->second.begin(),part->second.end(),controller)!=part->second.end()&&
        std::none_of(view.curves.begin(),view.curves.end(),[&](const auto& ref){
            return ref.track==track&&ref.curve.channel==channel&&ref.curve.controller==controller;
        });
}
void deleteEmptySequenceControllerLane(Chunk& root,std::size_t track,std::uint32_t channel,music::Controller controller) {
    if(!canDeleteEmptySequenceControllerLane(root,inspectSegment(root),track,channel,controller))return;
    auto& chunk=trackAt(root,track);
    auto& data=chunk.find("qCCL")->data;
    for(std::size_t at=24;at<data.size();at+=8){
        if(read32(data,at)!=channel||music::Controller{data[at+4],data[at+5],read16(data,at+6)}!=controller)continue;
        data.erase(data.begin()+static_cast<std::ptrdiff_t>(at),data.begin()+static_cast<std::ptrdiff_t>(at+8));
        if(data.size()==24)std::erase_if(chunk.children,[](const auto& child){return child.id=="qCCL";});
        else put32(data,20,static_cast<std::uint32_t>((data.size()-24)/8));
        return;
    }
}
}
