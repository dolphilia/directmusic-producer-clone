#include <producer/formats/smf.h>
#include <producer/formats/smf_container.h>
#include <producer/formats/smf_track.h>
#include <stdexcept>

namespace producer::formats::smf {
namespace {
constexpr std::size_t maxEvents=2000000;
[[noreturn]] void fail(const char* reason){throw std::runtime_error(std::string("MIDI file: ")+reason);}
void writeEventHeader(Bytes& track,std::uint64_t delta,std::uint8_t status,std::uint8_t meta,std::size_t payloadSize) {
    std::uint8_t bytes[PRODUCER_SMF_EVENT_HEADER_MAX_BYTES];
    const auto count=producer_smf_write_event_header(delta,status,meta,payloadSize,bytes);
    if (!count) fail("event gap or payload exceeds four-byte VLQ");
    track.insert(track.end(),bytes,bytes+count);
}
void append(Bytes& b,ByteView value){if(b.size()>maxRiffBytes||value.size()>maxRiffBytes-b.size())fail("file exceeds 64 MiB capacity");b.insert(b.end(),value.begin(),value.end());}
void chunk(Bytes& b,const std::string& id,ByteView data){
    if(id.size()!=4||data.size()>UINT32_MAX)fail("invalid chunk");
    std::uint8_t header[PRODUCER_SMF_CHUNK_HEADER_BYTES];
    if(b.size()>maxRiffBytes-sizeof(header))fail("file exceeds 64 MiB capacity");
    producer_smf_write_chunk_header(id.data(),static_cast<std::uint32_t>(data.size()),header);
    b.insert(b.end(),header,header+sizeof(header));
    append(b,data);
}
void checkContainer(ProducerSmfContainerStatus status){
    switch(status){
        case PRODUCER_SMF_CONTAINER_OK: return;
        case PRODUCER_SMF_CONTAINER_OUT_OF_BOUNDS: fail("length exceeds chunk boundary");
        case PRODUCER_SMF_CONTAINER_TRUNCATED_LENGTH: fail("truncated event or chunk");
        case PRODUCER_SMF_CONTAINER_MISSING_HEADER: fail("missing MThd");
        case PRODUCER_SMF_CONTAINER_SHORT_HEADER: fail("short MThd");
        case PRODUCER_SMF_CONTAINER_FORMAT_TRACKS: fail("invalid format or track count");
        case PRODUCER_SMF_CONTAINER_SMPTE: fail("invalid SMPTE division");
        case PRODUCER_SMF_CONTAINER_ZERO_PPQ: fail("zero PPQ division");
    }
}
void validateEvent(const Event& e){
    switch(producer_smf_validate_event(e.time,e.status,e.meta,e.data.data(),e.data.size())){
        case PRODUCER_SMF_WRITE_OK: return;
        case PRODUCER_SMF_WRITE_NEGATIVE_TICK: fail("negative event time");
        case PRODUCER_SMF_WRITE_CHANNEL_LENGTH: fail("invalid channel message length");
        case PRODUCER_SMF_WRITE_CHANNEL_DATA: fail("channel data must be seven-bit");
        case PRODUCER_SMF_WRITE_END_EVENT: fail("use Track::end for End of Track");
        case PRODUCER_SMF_WRITE_SYSTEM_STATUS: fail("system status is not valid in SMF");
    }
}
[[noreturn]] void failTrack(ProducerSmfTrackStatus status) {
    switch(status) {
        case PRODUCER_SMF_TRACK_END_MISSING: fail("End of Track missing");
        case PRODUCER_SMF_TRACK_TRUNCATED: fail("truncated event or chunk");
        case PRODUCER_SMF_TRACK_VLQ_TOO_LONG: fail("delta or length VLQ exceeds four bytes");
        case PRODUCER_SMF_TRACK_CLOCK_OVERFLOW: fail("event clock overflow");
        case PRODUCER_SMF_TRACK_NO_RUNNING_STATUS: fail("running status without channel status");
        case PRODUCER_SMF_TRACK_CHANNEL_DATA: fail("channel data must be seven-bit");
        case PRODUCER_SMF_TRACK_SYSTEM_STATUS: fail("unexpected system status");
        case PRODUCER_SMF_TRACK_LENGTH_OUT_OF_BOUNDS: fail("length exceeds chunk boundary");
        case PRODUCER_SMF_TRACK_INVALID_END: fail("invalid End of Track or trailing track bytes");
        default: fail("invalid track result");
    }
}
Track readTrack(ByteView data,std::size_t& events) {
    ProducerSmfTrackCursor cursor{};
    Track track;
    for(;;){
        ProducerSmfTrackEvent parsed;
        const auto status=producer_smf_read_track_event(data.data(),data.size(),&cursor,&parsed);
        if(status==PRODUCER_SMF_TRACK_END){
            track.end=parsed.tick;
            return track;
        }
        if(status!=PRODUCER_SMF_TRACK_EVENT)failTrack(status);
        if(++events>maxEvents)fail("event capacity exceeded");
        const auto payload=data.subspan(parsed.payload_offset,parsed.payload_size);
        track.events.push_back({parsed.tick,parsed.status,parsed.meta,Bytes(payload.begin(),payload.end())});
    }
}
}
std::int64_t rescale(std::int64_t tick,unsigned from,unsigned to){
    std::int64_t converted;
    const auto status=producer_smf_rescale_ppq(tick,from,to,&converted);
    if(status==PRODUCER_SMF_PPQ_INVALID)fail("invalid tick conversion");
    if(status==PRODUCER_SMF_PPQ_OVERFLOW)fail("tick conversion overflow");
    return converted;
}
File decode(ByteView bytes){
    if(bytes.size()>maxRiffBytes)fail("file exceeds 64 MiB capacity");
    ProducerSmfFileHeader header;
    checkContainer(producer_smf_read_file_header(bytes.data(),bytes.size(),&header));
    File result;
    result.format=header.format;
    result.division=header.division;
    const auto extension=bytes.subspan(header.extension_offset,header.extension_size);
    result.headerExtension.assign(extension.begin(),extension.end());
    result.tracks.reserve(header.tracks);
    auto at=header.extension_offset+header.extension_size;
    std::size_t events=0,chunks=0;
    while(at<bytes.size()){
        if(++chunks>100000)fail("chunk capacity exceeded");
        ProducerSmfChunkView view;
        checkContainer(producer_smf_read_chunk(bytes.data(),bytes.size(),at,&view));
        const std::string id(view.id,sizeof(view.id));
        const auto data=bytes.subspan(view.payload_offset,view.payload_size);
        at=view.payload_offset+view.payload_size;
        if(id=="MThd")fail("duplicate MThd");
        if(id!="MTrk"){result.extraChunks.push_back({id,Bytes(data.begin(),data.end()),result.tracks.size()});continue;}
        if(result.tracks.size()>=header.tracks)fail("undeclared MTrk");
        result.tracks.push_back(readTrack(data,events));
    }
    if(result.tracks.size()!=header.tracks)fail("declared track missing");return result;
}
Bytes encode(const File& f){
    checkContainer(producer_smf_validate_file_fields(f.format,f.tracks.size(),f.division));
    Bytes result,header(PRODUCER_SMF_FILE_FIELDS_BYTES);
    producer_smf_write_file_fields(f.format,static_cast<std::uint16_t>(f.tracks.size()),f.division,header.data());
    append(header,f.headerExtension);
    chunk(result,"MThd",header);
    std::size_t events=0;
    for(const auto& extra:f.extraChunks)if(extra.beforeTrack>f.tracks.size()||extra.id=="MTrk"||extra.id=="MThd")fail("invalid extra chunk placement");
    for(std::size_t index=0;index<=f.tracks.size();++index){
        for(const auto& extra:f.extraChunks)if(extra.beforeTrack==index)chunk(result,extra.id,extra.data);if(index==f.tracks.size())break;
        Bytes track;std::int64_t at=0;
        for(const auto& event:f.tracks[index].events){
            validateEvent(event);
            if(event.time<at)fail("events are not sorted");
            if(++events>maxEvents)fail("event capacity exceeded");
            writeEventHeader(track,static_cast<std::uint64_t>(event.time-at),event.status,event.meta,event.data.size());
            at=event.time;
            append(track,event.data);
        }
        if(f.tracks[index].end<at)fail("End of Track precedes events");
        writeEventHeader(track,static_cast<std::uint64_t>(f.tracks[index].end-at),0xff,0x2f,0);
        chunk(result,"MTrk",track);
    }
    return result;
}
}
