#include <producer/formats/directmusic.h>
#include "sequence_note_expression.h"
#include <producer/formats/style_player.h>
#include <producer/formats/style.h>
#include <producer/formats/dls_edit.h>
#include <producer/formats/wave_track.h>
#include <producer/formats/wave_edit.h>
#include "sequence_records.h"

#include <algorithm>
#include <bit>
#include <cmath>
#include <limits>
#include <map>
#include <random>
#include <stdexcept>

namespace producer::formats::directmusic {
namespace {
constexpr std::uint32_t tempoId = 0xd2ac2885, sequenceId = 0xd2ac2886, meterId = 0xd2ac2888;
constexpr std::uint32_t extendTimeSignatureFlag=0x02000000;
constexpr Guid propertyMeterDesign{0x5f,0x24,0x3d,0x7c,0x61,0xf2,0x46,0x52,0xaf,0xa5,0x29,0x39,0xb9,0x3e,0x62,0x0c};
template<class C> auto meterGroupField(C& layout) {
    auto* field=layout.find("qTsG");
    return field&&field->data.size()==24&&readGuid(field->data,0)==propertyMeterDesign&&read32(field->data,16)==1?field:nullptr;
}
template<class C> auto optional(C& parent, const std::string& id, const std::string& type = "") {
    auto* found = parent.find(id, type);
    if (std::count_if(parent.children.begin(), parent.children.end(), [&](const auto& c) {
            return c.id == id && (type.empty() || c.type == type);
        }) > 1) throw std::runtime_error("Ambiguous chunk: " + id + type);
    return found;
}
template<class C> auto& required(C& parent, const std::string& id, const std::string& type = "") {
    auto* found = optional(parent, id, type);
    if (!found) throw std::runtime_error("Missing chunk: " + id + type);
    return *found;
}
std::uint32_t classId(const Chunk& track) {
    const auto& b = required(track, "trkh").data;
    if (b.size() < 32) throw std::runtime_error("Truncated track header");
    const auto identity=readGuid(b,0);
    if(identity==waveTrackIdentity())return waveTrackClass;
    if(identity==signpostTrackIdentity)return signpostTrackClass;
    if(identity==markerTrackIdentity)return markerTrackClass;
    if(identity==lyricTrackIdentity)return lyricTrackClass;
    if(identity==paramTrackIdentity)return paramTrackClass;
    if(identity==segmentTriggerIdentity)return segmentTriggerClass;
    if(identity==scriptTrackIdentity)return scriptTrackClass;
    constexpr std::uint8_t tail[]{0x9b,0xb3,0xd1,0x11,0x87,4,0,0x60,8,0x93,0xb1,0xbd};
    return std::equal(std::begin(tail), std::end(tail), b.begin() + 4) ? read32(b, 0) : 0;
}
template<class C> auto& trackAt(C& root, std::size_t index) {
    auto& tracks = required(root, "LIST", "trkl").children;
    if (index >= tracks.size() || tracks[index].id != "RIFF" || tracks[index].type != "DMTK")
        throw std::runtime_error("Track index out of range");
    return tracks[index];
}
std::optional<std::size_t> findPrimaryTempoTrack(const Chunk& root) {
    const auto& tracks = required(root, "LIST", "trkl").children;
    std::optional<std::size_t> result;
    std::uint32_t position = 0;
    for (std::size_t index = 0; index < tracks.size(); ++index) {
        const auto& track = tracks[index];
        if (track.id != "RIFF" || track.type != "DMTK" || classId(track) != tempoId) continue;
        const auto& header = required(track, "trkh").data;
        if (read32(header, 20) == 0) throw std::runtime_error("Tempo has no groups");
        const auto next = read32(header, 16);
        if (!result || next < position) { result = index; position = next; }
    }
    return result;
}
Bytes join(const std::vector<Chunk>& children) {
    Bytes bytes;
    for (const auto& child : children) { const auto encoded = child.encode(); bytes.insert(bytes.end(), encoded.begin(), encoded.end()); }
    return bytes;
}
std::size_t sequenceStride(const Chunk& events) {
    std::size_t stride;
    const auto status = producer_sequence_stride(events.data.data(), events.data.size(),
                                                  PRODUCER_SEQUENCE_EVENT_BYTES, &stride);
    if (status == PRODUCER_SEQUENCE_TRUNCATED_FIELD)
        throw std::runtime_error("Truncated binary field");
    if (status != PRODUCER_SEQUENCE_OK)
        throw std::runtime_error("Unsupported Sequence record size");
    return stride;
}
std::size_t noteOffset(const Chunk& events, std::size_t index) {
    const auto stride = sequenceStride(events);
    for (std::size_t at = 4; at < events.data.size(); at += stride)
        if (producer_sequence_sounding(events.data.data() + at) && index-- == 0) return at;
    throw std::out_of_range("Sequence note index");
}
void validateNote(const music::Note& note) {
    if (note.time < music::Tick(INT32_MIN)-32768 || note.time > music::Tick(INT32_MAX)+32767 || note.duration <= 0 || note.duration > INT32_MAX ||
        note.pitch > 127 || note.velocity == 0 || note.velocity > 127 || note.channel >= 0xfffffffcu)
        throw std::runtime_error("Invalid Sequence note");
}
void writeNewNote(std::uint8_t* record, std::int32_t logical, const music::Note& note) {
    const ProducerSequenceEvent event{
        .logical_time = logical, .duration = static_cast<std::int32_t>(note.duration),
        .channel = note.channel, .offset = note.offset, .status = 0x90, .data1 = note.pitch, .data2 = note.velocity
    };
    producer_sequence_write_event(record, &event);
}
std::size_t insertRecord(Chunk& events, Bytes record) {
    const auto stride = sequenceStride(events);
    const auto time = readSigned32(record, 0);
    std::size_t insert = 4, selected = 0;
    for (; insert < events.data.size(); insert += stride) {
        if (readSigned32(events.data, insert) > time) break;
        if (producer_sequence_sounding(events.data.data() + insert)) ++selected;
    }
    events.data.insert(events.data.begin() + static_cast<std::ptrdiff_t>(insert), record.begin(), record.end());
    return selected;
}
PcmWave decodeWave(const Chunk& root) {
    const auto& f = required(root, "fmt ").data;
    if (f.size() < 16 || read16(f, 0) != 1 || read16(f, 2) < 1 || read16(f, 2) > 32 ||
        (read16(f, 14) != 8 && read16(f, 14) != 16) || read32(f, 4) == 0)
        throw std::runtime_error("Playback supports 8/16-bit integer PCM");
    const auto channels = read16(f, 2), bits = read16(f, 14);
    const auto align = channels * (bits / 8);
    if (read16(f, 12) != align || read32(f, 8) != std::uint64_t(read32(f, 4)) * align)
        throw std::runtime_error("Invalid PCM alignment or rate");
    const auto& data = required(root, "data").data;
    if (data.size() % align) throw std::runtime_error("Partial PCM frame");
    PcmWave result; result.sampleRate = read32(f, 4);
    result.name=sampleName(root);
    result.mono.resize(data.size() / align);
    for (std::size_t frame = 0; frame < result.mono.size(); ++frame) {
        float sum = 0;
        for (unsigned ch = 0; ch < channels; ++ch) {
            const auto at = frame * align + ch * (bits / 8);
            sum += bits == 8 ? (static_cast<int>(data[at]) - 128) / 128.0f : readSigned16(data, at) / 32768.0f;
        }
        result.mono[frame] = sum / channels;
    }
    return result;
}
void sampleParameters(const Chunk& owner, Region& region, std::size_t frames) {
    const auto* chunk = optional(owner, "wsmp");
    if (!chunk) return;
    const auto& b = chunk->data;
    const auto header = read32(b, 0);
    if (b.size() < 20 || header < 20 || header > b.size() || read16(b, 4) > 127)
        throw std::runtime_error("Invalid sample header");
    region.unityNote = read16(b, 4); region.fineTune = readSigned16(b, 6); region.attenuation = readSigned32(b, 8);
    const auto loops = read32(b, 16);
    if (loops > 1) throw std::runtime_error("Multiple DLS loops are not yet supported for playback");
    region.loopLength = 0;
    if (loops) {
        const auto stride = read32(b, header);
        if (stride < 16 || stride > b.size() - header) throw std::runtime_error("Invalid sample loop");
        region.loopType = read32(b, header + 4); region.loopStart = read32(b, header + 8); region.loopLength = read32(b, header + 12);
        if (region.loopType > 1 || region.loopLength == 0 || std::uint64_t(region.loopStart) + region.loopLength > frames)
            throw std::runtime_error("DLS loop outside PCM");
    }
}
}

Kind kind(const Chunk& root) {
    if (root.id != "RIFF") return Kind::unknown;
    const std::pair<const char*, Kind> kinds[]{ {"JAZP",Kind::project}, {"DMSG",Kind::segment}, {"DMST",Kind::style},
        {"DMBD",Kind::band}, {"DLS ",Kind::dls}, {"WAVE",Kind::wave}, {"DMPR",Kind::chordMap},
        {"DMAP",Kind::audioPath}, {"DMSC",Kind::script}, {"DMCN",Kind::container}, {"DMTG",Kind::toolGraph} };
    for (const auto& [form, value] : kinds) if (root.type == form) return value;
    return Kind::unknown;
}
std::string kindName(Kind value) {
    constexpr const char* names[]{"Project","Segment","Style","Band","DLS Collection","Wave","ChordMap","AudioPath","Script","Container","ToolGraph","Unknown"};
    return names[static_cast<unsigned>(value)];
}
std::string documentName(const Chunk& root) {
    if(kind(root)==Kind::chordMap)return chordMapName(root);
    if (const auto* info = optional(root, "LIST", "UNFO"))
        if (const auto* name = optional(*info, "UNAM")) return decodeUtf16le(name->data);
    return kindName(kind(root));
}
void setDocumentName(Chunk& root, const std::string& name) {
    if(kind(root)==Kind::chordMap){setChordMapName(root,name);return;}
    auto value = utf16le(name);
    auto* info = optional(root, "LIST", "UNFO");
    if (!info) { root.children.push_back(container("LIST", "UNFO")); info = &root.children.back(); }
    auto* label = optional(*info, "UNAM");
    if (!label) info->children.push_back(leaf("UNAM", std::move(value)));
    else label->data = std::move(value);
}
std::string documentInfo(const Chunk& root,const std::string& field) {
    const auto* info=optional(root,"LIST","UNFO");
    const auto* value=info?optional(*info,field):nullptr;
    return value?decodeUtf16le(value->data):std::string{};
}
void setDocumentInfo(Chunk& root,const std::string& field,const std::string& text) {
    if(field!="UNAM"&&field!="USBJ"&&field!="UART"&&field!="UCOP"&&field!="UCMT")
        throw std::runtime_error("Unknown document Info field");
    auto value=utf16le(text);
    if(value.size()>65536)throw std::runtime_error("Info text too long");
    auto* info=optional(root,"LIST","UNFO");
    if(!info){
        root.children.push_back(container("LIST","UNFO"));
        info=&root.children.back();
    }
    if(auto* original=optional(*info,field))original->data=std::move(value);
    else info->children.push_back(leaf(field,std::move(value)));
}
std::optional<DocumentVersion> documentVersion(const Chunk& root) {
    const auto* version=optional(root,"vers");
    if(!version)return std::nullopt;
    const auto ms=read32(version->data,0),ls=read32(version->data,4);
    return DocumentVersion{static_cast<std::uint16_t>(ms>>16),static_cast<std::uint16_t>(ms),
        static_cast<std::uint16_t>(ls>>16),static_cast<std::uint16_t>(ls)};
}
void setDocumentVersion(Chunk& root,const DocumentVersion& value) {
    if(documentVersion(root)==value)return;
    auto* version=root.find("vers");
    if(!version){
        root.children.push_back(leaf("vers",Bytes(8)));
        version=&root.children.back();
    }
    put32(version->data,0,(std::uint32_t(value[0])<<16)|value[1]);
    put32(version->data,4,(std::uint32_t(value[2])<<16)|value[3]);
}
Guid newGuid() {
    std::random_device random;
    Guid value{}; for (auto& byte : value) byte = static_cast<std::uint8_t>(random());
    value[7] = static_cast<std::uint8_t>((value[7] & 15) | 0x40); value[8] = static_cast<std::uint8_t>((value[8] & 63) | 0x80);
    return value;
}
const TempoRef* SegmentView::primaryTempoAt(music::Tick tick) const noexcept {
    if (!primaryTempoTrack) return nullptr;
    const TempoRef* result = nullptr;
    for (const auto& event : tempoEvents)
        if (event.track == *primaryTempoTrack && event.tempo.time <= tick &&
            (!result || event.tempo.time >= result->tempo.time)) result = &event;
    return result;
}
void setSegmentPropertyMeterGroup(Chunk& root,unsigned group) {
    if(kind(root)!=Kind::segment||group<1||group>32)
        throw std::runtime_error("Choose a Track Group from 1 to 32");
    auto* layout=optional(root,"LIST","sgdl");
    if(layout)if(auto* field=meterGroupField(*layout)){
        if(group==1){
            std::erase_if(layout->children,[&](const auto& child){return &child==field;});
            if(layout->children.empty())std::erase_if(root.children,[&](const auto& child){return &child==layout;});
        }else put32(field->data,20,std::uint32_t{1}<<(group-1));
        return;
    }
    if(group==1)return;
    if(layout&&layout->find("qTsG"))throw std::runtime_error("Unknown property time signature data");
    if(!layout){
        root.children.push_back(container("LIST","sgdl"));
        layout=&root.children.back();
    }
    Bytes data(24);
    putGuid(data,0,propertyMeterDesign);
    put32(data,16,1);
    put32(data,20,std::uint32_t{1}<<(group-1));
    layout->children.push_back(leaf("qTsG",std::move(data)));
}
void setExtendPrimaryTimeSignature(Chunk& root,bool enabled) {
    if(kind(root)!=Kind::segment)throw std::runtime_error("Expected a Segment");
    auto& header=required(root,"segh").data;
    if(header.size()<36){
        if(!enabled)return;
        header.resize(40);
    }
    const auto flags=read32(header,32);
    put32(header,32,enabled?flags|extendTimeSignatureFlag:flags&~extendTimeSignatureFlag);
}
namespace {
std::map<music::Tick,std::size_t> effectiveTimeSignatures(const Bytes& bytes) {
    const auto stride=read32(bytes,0);
    if(stride<8||(bytes.size()-4)%stride)throw std::runtime_error("Invalid Time Sig records");
    std::map<music::Tick,std::size_t> last;
    for(std::size_t at=4;at<bytes.size();at+=stride){
        const auto time=readSigned32(bytes,at);
        const auto beats=bytes[at+4],denominator=bytes[at+5];
        if(time<0||!beats||!denominator||(denominator&(denominator-1))||!read16(bytes,at+6))
            throw std::runtime_error("Invalid Time Sig event");
        last[time]=at;
    }
    return last;
}
}
void normalizeTimeSignatureRecords(Chunk& root) {
    if(kind(root)!=Kind::segment)return;
    for(auto& track:required(root,"LIST","trkl").children){
        if(track.id!="RIFF"||track.type!="DMTK"||classId(track)!=meterId)continue;
        auto& bytes=required(required(track,"LIST","TIMS"),"tims").data;
        const auto last=effectiveTimeSignatures(bytes);
        const auto stride=read32(bytes,0);
        if(last.size()==(bytes.size()-4)/stride)continue;
        Bytes normalized(bytes.begin(),bytes.begin()+4);
        for(std::size_t at=4;at<bytes.size();at+=stride)if(last.at(readSigned32(bytes,at))==at)
            normalized.insert(normalized.end(),bytes.begin()+at,bytes.begin()+at+stride);
        bytes=std::move(normalized);
    }
}
SegmentView inspectSegment(const Chunk& root) {
    if (kind(root) != Kind::segment) throw std::runtime_error("Expected DMSG Segment");
    const auto& header = required(root, "segh").data;
    if (header.size() < 24) throw std::runtime_error("Truncated Segment header");
    SegmentView result;
    result.repeats = read32(header, 0); result.length = readSigned32(header, 4); result.start = readSigned32(header, 8);
    result.loopStart = readSigned32(header, 12); result.loopEnd = readSigned32(header, 16);
    result.resolution = read32(header,20);
    if(const auto* layout=root.find("LIST","sgdl"))if(const auto* group=meterGroupField(*layout)){
        const auto bits=read32(group->data,20);
        if(std::has_single_bit(bits))result.propertyMeterGroup=1+std::countr_zero(bits);
    }
    if(header.size()>=36){
        const auto flags=read32(header,32);
        if(flags&1u)result.referenceLength=read64(header,24);
        result.clockLoop=(flags&2u)!=0;
        result.extendPrimaryTimeSignature=(flags&extendTimeSignatureFlag)!=0;
    }
    if(header.size()>=48)result.referenceLoopStart=read64(header,40);
    if(header.size()>=56)result.referenceLoopEnd=read64(header,48);
    if(header.size()>=64)result.referenceStart=read64(header,56);
    if (result.length < 0 || result.start < 0) throw std::runtime_error("Invalid Segment length or start");
    const auto& tracks = required(root, "LIST", "trkl").children;
    result.primaryTempoTrack=findPrimaryTempoTrack(root);
    for (std::size_t index = 0; index < tracks.size(); ++index) {
        const auto& track = tracks[index];
        if (track.id != "RIFF" || track.type != "DMTK") continue;
        const auto id = classId(track);
        const auto& th = required(track, "trkh").data;
        result.tracks.push_back({index, id, read32(th, 20), read32(th, 16),
            id == tempoId ? "Tempo" : id == meterId ? "Time Sig" : id == sequenceId ? "Sequence" : id == 0xd2ac2894 ? "Bands" : id==waveTrackClass?"Wave":id==chordTrackClass?"Chord":id==signpostTrackClass?"SignPost":
                id==commandTrackClass?"Groove":id==styleTrackClass?"Style":id==patternTrackClass?"Pattern":id==chordMapTrackClass?"ChordMap":
                id==markerTrackClass?"Marker":id==lyricTrackClass?"Lyric":id==muteTrackClass?"Mute":id==paramTrackClass?"Param":id==segmentTriggerClass?"SegmentRef":id==scriptTrackClass?"Script":"Track"});
        const auto groups=result.tracks.back().groups;
        if(id==chordTrackClass)result.chords.push_back(inspectChordList(required(track,"LIST","cord"),index));
        if(id==signpostTrackClass)result.signposts.push_back({index,inspectSignposts(required(track,"sgnp"))});
        if(id==commandTrackClass)result.commands.push_back(inspectCommandTrack(track,index));
        if(id==markerTrackClass)result.markers.push_back(inspectMarkerTrack(track,index));
        if(id==lyricTrackClass)result.lyrics.push_back(inspectLyricTrack(track,index));
        if(id==muteTrackClass)result.mutes.push_back(inspectMuteTrack(track,index));
        if(id==paramTrackClass)result.parameters.push_back(inspectParamTrack(track,index));
        if(id==segmentTriggerClass)result.triggers.push_back(inspectSegmentTriggerTrack(track,index));
        if(id==scriptTrackClass)result.scripts.push_back(inspectScriptTrack(track,index));
        if (id == sequenceId) {
            const bool milliseconds=(trackFlags(root,index)&trackClockTime)!=0;
            if(auto articulations=inspectSequenceArticulations(track);!articulations.definitions.empty())
                result.articulations.push_back({index,groups,milliseconds,std::move(articulations)});
            if(auto name=documentInfo(track,"UNAM");!name.empty())result.tracks.back().name=std::move(name);
            auto parts = Chunk::parseChunks(required(track, "seqt").data);
            Chunk list = container("LIST", "seqt", std::move(parts));
            const auto& events = required(list, "evtl"); const auto stride = sequenceStride(events);
            auto expressions=readSequenceExpressions(list,index);
            auto expression=expressions.begin();
            std::size_t noteIndex = 0;
            for (std::size_t at = 4; at < events.data.size(); at += stride) {
                ProducerSequenceEvent event;
                const auto status = producer_sequence_read_event(events.data.data() + at, stride, &event);
                if (status == PRODUCER_SEQUENCE_INVALID_NOTE)
                    throw std::runtime_error("Invalid Sequence event");
                if (status == PRODUCER_SEQUENCE_INVALID_RELEASE_VELOCITY)
                    throw std::runtime_error("Invalid release velocity");
                if (event.sounding) {
                    const music::Note note{event.time, event.duration, event.channel, event.data1, event.data2,
                                           event.logical_time, event.offset, event.release_velocity, groups, milliseconds};
                    if(expression!=expressions.end()&&expression->index==noteIndex){
                        checkSequenceExpressionPoints(expression->points,note.duration);
                        result.noteExpressions.push_back(std::move(*expression++));
                    }
                    result.notes.push_back({note, index, noteIndex++});
                } else {
                    const music::MidiMessage message{event.channel, event.status, event.data1, event.data2};
                    if (music::validMidi(message))
                        result.midi.push_back({event.time, message, 1, groups, milliseconds});
                }
            }
            if(expression!=expressions.end())throw std::runtime_error("Note Expression refers to a missing Sequence note");
            auto curves=inspectSequenceCurves(root,index);
            for(auto& ref:curves){
                ref.curve.groups=groups;
                ref.curve.milliseconds=milliseconds;
            }
            result.curves.insert(result.curves.end(),curves.begin(),curves.end());
        }
        if (id == meterId) {
            const auto& b = required(required(track, "LIST", "TIMS"), "tims").data;
            const auto stride = read32(b, 0);
            for (const auto& [time,at]:effectiveTimeSignatures(b)) {
                music::Meter meter{time,b[at+4],b[at+5],read16(b,at+6)};
                result.meterEvents.push_back({meter,index,(at-4)/stride});
            }
        }
        if(id==tempoId) {
            const auto& b=required(track,"tetr").data;const auto stride=read32(b,0);
            if(stride<16||(b.size()-4)%stride)throw std::runtime_error("Invalid Tempo records");
            std::map<music::Tick,music::Tempo> effective;
            for(std::size_t at=4;at<b.size();at+=stride){
                const music::Tempo value{readSigned32(b,at),readDouble(b,at+8)};
                if(value.time<0||!std::isfinite(value.bpm)||value.bpm<=0||value.bpm>10000)
                    throw std::runtime_error("Invalid tempo event");
                result.tempoEvents.push_back({value,index,(at-4)/stride});
                if(result.primaryTempoTrack==index)effective[value.time]=value;
            }
            for(const auto& [time,value]:effective)result.tempos.push_back(value);
        }
    }
    const TrackInfo* primaryMeter=nullptr;
    for(const auto& t:result.tracks)if(t.classId==meterId&&(!primaryMeter||t.position<primaryMeter->position))primaryMeter=&t;
    if(primaryMeter){
        result.primaryMeterTrack=primaryMeter->index;
        for(const auto& event:result.meterEvents)if(event.track==primaryMeter->index)result.meters.push_back(event.meter);
    }
    (void)music::MeterMap(result.meters);
    (void)music::TempoMap(result.tempos);
    result.bands=inspectBands(root);
    const auto initialization=bandMidi(result.bands);
    result.midi.insert(result.midi.begin(),initialization.begin(),initialization.end());
    return result;
}
namespace {
Chunk makeSegment(const std::string& name, music::Tick length) {
    Bytes segmentHeader(56);
    put32(segmentHeader, 4, static_cast<std::uint32_t>(length));
    put32(segmentHeader, 20, 0x20);
    const auto guid = newGuid();
    Bytes version(8);
    put32(version,0,1u<<16);
    auto result = container("RIFF", "DMSG", {leaf("segh", segmentHeader), leaf("guid", Bytes(guid.begin(), guid.end())), leaf("vers", std::move(version)),
        container("LIST", "trkl")});
    setDocumentName(result, name);
    return result;
}
}
Chunk newBlankSegment(const std::string& name,bool withMeter) {
    auto result = makeSegment(name, SegmentLengthChoice{}.measures*4*music::clocksPerQuarter);
    if(withMeter)addTrack(result, TrackType::meter);
    return result;
}
Chunk newSegment(const std::string& name, bool withDemoNotes) {
    auto result = makeSegment(name, 16 * 3072);
    addTrack(result, TrackType::tempo, 0xffffffffu);
    addTrack(result, TrackType::meter);
    const auto sequence = addTrack(result, TrackType::sequence);
    addTrack(result, TrackType::bands);
    if (withDemoNotes) {
        const std::uint8_t pitches[]{60,62,64,65,67,69,71,72};
        for (std::size_t i = 0; i < 8; ++i) insertNote(result, sequence, {static_cast<music::Tick>(i) * 768, 576, 0, pitches[i], 96});
        put32(required(result, "segh").data, 4, 6144);
    }
    return result;
}
std::size_t changeNote(Chunk& root, std::size_t trackIndex, std::size_t index, const music::Note& note) {
    return changeNotes(root,trackIndex,{{index,note,{}}}).front();
}
std::size_t insertNote(Chunk& root, std::size_t trackIndex, const music::Note& note) {
    validateNote(note);
    auto& payload = required(trackAt(root, trackIndex), "seqt").data;
    auto parts = container("LIST", "seqt", Chunk::parseChunks(payload)); auto& events = required(parts, "evtl");
    const auto logical=note.time-note.offset;
    if(logical<INT32_MIN||logical>INT32_MAX)throw std::runtime_error("Sequence logical time capacity");
    Bytes record(sequenceStride(events));
    writeNewNote(record.data(), static_cast<std::int32_t>(logical), note);
    const auto selected = insertRecord(events,std::move(record));
    auto expressions=readSequenceExpressions(parts);
    for(auto& expression:expressions)if(expression.index>=selected)++expression.index;
    if(!expressions.empty())writeSequenceExpressions(parts,expressions);
    payload=join(parts.children);
    return selected;
}
void fillSequenceTrack(Chunk& root,std::size_t track,std::vector<music::Note> notes) {
    auto& payload=required(trackAt(root,track),"seqt").data;
    auto parts=container("LIST","seqt",Chunk::parseChunks(payload));
    auto& events=required(parts,"evtl");
    const auto stride=sequenceStride(events);
    if(events.data.size()!=4)throw std::runtime_error("Expected an empty Sequence Track for generated notes");
    if(notes.size()>(maxRiffBytes-4)/stride)throw std::runtime_error("Too many generated Sequence notes");
    for(const auto& note:notes) {
        validateNote(note);
        const auto logical=note.time-note.offset;
        if(logical<INT32_MIN||logical>INT32_MAX)throw std::runtime_error("Sequence logical time capacity");
    }
    std::stable_sort(notes.begin(),notes.end(),[](const auto& a,const auto& b){return a.time-a.offset<b.time-b.offset;});
    events.data.resize(4+notes.size()*stride);
    for(std::size_t i=0;i<notes.size();++i){
        const auto& note=notes[i];
        writeNewNote(events.data.data() + 4 + i * stride, static_cast<std::int32_t>(note.time - note.offset), note);
    }
    payload=join(parts.children);
}
void deleteNote(Chunk& root, std::size_t trackIndex, std::size_t index) {
    auto& payload = required(trackAt(root, trackIndex), "seqt").data;
    auto parts = container("LIST", "seqt", Chunk::parseChunks(payload)); auto& events = required(parts, "evtl");
    const auto stride = sequenceStride(events), at = noteOffset(events, index);
    events.data.erase(events.data.begin() + static_cast<std::ptrdiff_t>(at), events.data.begin() + static_cast<std::ptrdiff_t>(at + stride));
    auto expressions=readSequenceExpressions(parts);
    if(!expressions.empty()){
        std::erase_if(expressions,[index](const auto& expression){return expression.index==index;});
        for(auto& expression:expressions)if(expression.index>index)--expression.index;
        writeSequenceExpressions(parts,expressions);
    }
    payload=join(parts.children);
}
void setSequenceNoteExpression(Chunk& root,std::size_t trackIndex,std::size_t index,
        std::span<const music::NoteExpressionPoint> points) {
    auto& payload=required(trackAt(root,trackIndex),"seqt").data;
    auto parts=container("LIST","seqt",Chunk::parseChunks(payload));
    const auto& events=required(parts,"evtl");
    const auto offset=noteOffset(events,index);
    std::vector<music::NoteExpressionPoint> sorted(points.begin(),points.end());
    std::ranges::sort(sorted,{},[](const auto& point){return std::pair{point.offset,point.type};});
    checkSequenceExpressionPoints(sorted,readSigned32(events.data,offset+4));
    auto expressions=readSequenceExpressions(parts,trackIndex);
    const auto position=std::ranges::lower_bound(expressions,index,{},&SequenceNoteExpression::index);
    if(position!=expressions.end()&&position->index==index){
        if(sorted.empty())expressions.erase(position);
        else position->points=std::move(sorted);
    }else{
        if(sorted.empty())return;
        const auto identity=expressions.empty()?0:std::ranges::max_element(expressions,{},&SequenceNoteExpression::identity)->identity;
        if(identity==UINT64_MAX)throw std::runtime_error("Sequence Note Expression identity capacity");
        expressions.insert(position,{trackIndex,index,identity+1,std::move(sorted)});
    }
    writeSequenceExpressions(parts,expressions);
    payload=join(parts.children);
}
void setInitialTempo(Chunk& root, double bpm) {
    if (!std::isfinite(bpm) || bpm < 1 || bpm > 1000) throw std::runtime_error("Tempo must be between 1 and 1000 BPM");
    const auto track = findPrimaryTempoTrack(root);
    if (!track) throw std::runtime_error("Segment has no initial Tempo event");
    auto& data = required(trackAt(root, *track), "tetr").data;
    const auto stride=read32(data,0);
    if(stride<16||(data.size()-4)%stride)throw std::runtime_error("Invalid Tempo records");
    std::size_t initial=0;
    for(std::size_t at=4;at<data.size();at+=stride)if(readSigned32(data,at)==0)initial=at;
    if(!initial)throw std::runtime_error("Segment has no initial Tempo event");
    putDouble(data,initial+8,bpm);
}
PcmWave inspectWave(const Chunk& root) { return decodeWave(root); }
Region waveParameters(const Chunk& root){Region result;sampleParameters(root,result,inspectPcm(root).frames);return result;}
namespace {
DlsInstrument readInstrument(const Chunk& instrument,std::size_t index) {
    const auto& header=required(instrument,"insh").data;
    if(header.size()<12)throw std::runtime_error("Truncated DLS Instrument header");
    const auto bank=read32(header,4),program=read32(header,8);
    if((bank&~0x80007f7fu)||program>127)throw std::runtime_error("Invalid DLS Instrument locale");
    return {index,bank,program,sampleName(instrument)};
}
}
DlsCatalog inspectDlsCatalog(const Chunk& root) {
    if(kind(root)!=Kind::dls)throw std::runtime_error("Expected DLS collection");
    DlsCatalog catalog;
    for(const auto& wave:required(root,"LIST","wvpl").children)
        if(wave.id=="LIST"&&wave.type=="wave")catalog.waves.push_back(sampleName(wave));
    for(const auto& instrument:required(root,"LIST","lins").children)
        if(instrument.id=="LIST"&&instrument.type=="ins ")
            catalog.instruments.push_back(readInstrument(instrument,catalog.instruments.size()));
    return catalog;
}
DlsView inspectDls(const Chunk& root,const DlsQueries* queries) {
    if (kind(root) != Kind::dls) throw std::runtime_error("Expected DLS collection");
    const auto collectionCondition=queries?dlsCondition(root,*queries):DlsCondition::unconditional;
    DlsView result; std::vector<std::size_t> poolOffsets;
    const auto& pool = required(root, "LIST", "wvpl"); std::size_t offset = 0;
    std::vector<const Chunk*> waveChunks;
    for (const auto& wave : pool.children) {
        if (wave.id == "LIST" && wave.type == "wave") { poolOffsets.push_back(offset); waveChunks.push_back(&wave); result.waves.push_back(decodeWave(wave)); }
        offset += wave.encode().size();
    }
    const auto& table = required(root, "ptbl").data;
    const auto tableHeader = read32(table, 0), cueCount = read32(table, 4);
    if (tableHeader < 8 || tableHeader > table.size() || cueCount > (table.size() - tableHeader) / 4) throw std::runtime_error("Invalid DLS pool table");
    std::vector<std::size_t> cues;
    for (std::size_t i = 0; i < cueCount; ++i) {
        const auto value = read32(table, tableHeader + i * 4);
        const auto found = std::find(poolOffsets.begin(), poolOffsets.end(), value);
        if (found == poolOffsets.end()) throw std::runtime_error("DLS cue does not point to a Wave");
        cues.push_back(static_cast<std::size_t>(found - poolOffsets.begin()));
    }
    std::size_t instrumentIndex=0;
    for (const auto& instrument : required(root, "LIST", "lins").children) if (instrument.id == "LIST" && instrument.type == "ins ") {
        auto info=readInstrument(instrument,instrumentIndex);
        const auto bank=info.bank,program=info.program;
        result.instruments.push_back(std::move(info));std::size_t regionIndex=0;
        for (const auto& region : required(instrument, "LIST", "lrgn").children) if (region.id == "LIST" && (region.type == "rgn " || region.type == "rgn2")) {
            Region value; value.bank = bank; value.program = program;value.instrument=instrumentIndex;value.index=regionIndex++;
            const auto& range = required(region, "rgnh").data;
            if(range.size()<12)throw std::runtime_error("Truncated DLS Region header");value.options=read16(range,8);value.keyGroup=read16(range,10);
            value.keyLow = read16(range, 0); value.keyHigh = read16(range, 2); value.velocityLow = read16(range, 4); value.velocityHigh = read16(range, 6);
            if (value.keyLow > value.keyHigh || value.keyHigh > 127 || value.velocityLow > value.velocityHigh || value.velocityHigh > 127)
                throw std::runtime_error("Invalid DLS Region range");
            value.wave = cues.at(read32(required(region, "wlnk").data, 8));
            // A Region wsmp with zero loops explicitly overrides Wave loops.
            const auto& sampleOwner = optional(region, "wsmp") ? region : *waveChunks.at(value.wave);
            sampleParameters(sampleOwner, value, result.waves.at(value.wave).mono.size());
            if(queries)value.condition=dlsConditionAllows(collectionCondition)?dlsCondition(region,*queries):collectionCondition;
            if(dlsConditionAllows(value.condition))
                value.envelope=dlsEnvelope(instrument,&region,value.unsupportedArticulations,queries,&value.unresolvedArticulationCondition);
            result.regions.push_back(value);
        }
        if(read32(required(instrument,"insh").data,0)!=regionIndex)throw std::runtime_error("DLS Region count mismatch");++instrumentIndex;
    }
    if(read32(required(root,"colh").data,0)!=instrumentIndex)throw std::runtime_error("DLS Instrument count mismatch");
    return result;
}
}
