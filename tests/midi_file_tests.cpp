#include <producer/formats/midi_segment.h>
#include <producer/project/document.h>
#include <producer/engine/renderer.h>
#include <producer/engine/secondary_bank.h>
#include "../apps/desktop/src/playback/MidiPerformanceCapture.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <iostream>
#include <optional>
#include <random>
#include <stdexcept>
#ifdef PRODUCER_TEST_JUCE_MIDI
#include <juce_audio_basics/juce_audio_basics.h>
#endif
using namespace producer;
namespace f=producer::formats;
namespace dm=f::directmusic;
namespace smf=f::smf;
namespace {
void check(bool yes,const char* why){if(!yes)throw std::runtime_error(why);}
template<class Action>void rejects(Action action,const char* why){bool rejected=false;try{action();}catch(const std::exception&){rejected=true;}check(rejected,why);}
f::Bytes golden(){return {'M','T','h','d',0,0,0,6,0,0,0,1,1,0xe0,'M','T','r','k',0,0,0,30,
    0,0xb0,0,1,0,32,2,0,0xc0,41,0,0x90,60,100,0x83,0x60,0x80,60,23,0,0xff,0x51,3,7,0xa1,0x20,0,0xff,0x2f,0};}
smf::File source(){smf::File file;file.division=480;file.tracks.resize(2);file.tracks[0].events={{0,0xff,0x51,{7,0xa1,0x20}},{0,0xff,0x58,{3,3,36,8}},{0,0xff,3,{'C','o','n','d','u','c','t','o','r'}}};file.tracks[0].end=960;
    file.tracks[1].events={{0,0xff,0x21,{2}},{0,0xff,3,{'P','i','a','n','o'}},{0,0xb4,0,{0,1}},{0,0xb4,0,{32,2}},{0,0xc4,0,{41}},{0,0xb4,0,{64,127}},{0,0x94,0,{60,100}},{120,0xe4,0,{0,96}},{240,0xa4,0,{60,80}},{240,0xd4,0,{50}},{480,0x84,0,{60,23}},{480,0xff,5,{0xe6,0xad,0x8c}},{480,0xf0,0,{0x7d,1,0xf7}},{600,0xf7,0,{0xf8}},{960,0xb4,0,{64,0}}};file.tracks[1].end=960;return file;}
std::vector<smf::Event> allChannel(const smf::File& file){std::vector<smf::Event> result;for(const auto& t:file.tracks)for(const auto& e:t.events)if(e.status<0xf0)result.push_back(e);return result;}
void codec(){
    const auto file=smf::decode(golden());check(file.format==0&&file.division==480&&file.tracks[0].events.size()==6,"Golden running-status file parsed incorrectly");
    check(file.tracks[0].events[1]==smf::Event{0,0xb0,0,{32,2}},"Running status lost CC32");check(file.tracks[0].events[4].time==480&&file.tracks[0].events[4].data[1]==23,"VLQ or release velocity wrong");
    auto model=source();model.headerExtension={0xaa,0xbb};model.extraChunks={{"TEST",{1,2,3},1},{"TAIL",{4},2}};const auto encoded=smf::encode(model);const auto decoded=smf::decode(encoded);
    check(decoded.headerExtension==model.headerExtension&&decoded.extraChunks.size()==2&&decoded.extraChunks[0].data==f::Bytes({1,2,3}),"MIDI extension chunks lost");
    for(std::size_t i=0;i<model.tracks.size();++i)check(decoded.tracks[i].events==model.tracks[i].events&&decoded.tracks[i].end==model.tracks[i].end,"MIDI event semantic roundtrip failed");
    model.format=2;check(smf::decode(smf::encode(model)).format==2,"Codec cannot preserve format 2");model.division=0xe728;check(smf::decode(smf::encode(model)).division==0xe728,"Codec cannot preserve SMPTE division");
    check(smf::rescale(480,480,768)==768&&smf::rescale(1,480,768)==2,"PPQ conversion wrong");rejects([]{smf::rescale(INT64_MAX,1,32767);},"Overflowing PPQ conversion accepted");
    check(smf::rescale(3,2,1)==2&&smf::rescale(INT64_MAX,32767,32767)==INT64_MAX,
        "PPQ half-up rounding or the maximum identity conversion changed");
    rejects([]{smf::rescale(INT64_MAX/3*2+1,2,3);},"Overflow from rounding the fractional PPQ tick was accepted");

    const std::pair<std::int64_t,f::Bytes> deltaBytes[]{
        {0x7f,{0x7f}}, {0x80,{0x81,0}}, {0x3fff,{0xff,0x7f}},
        {0x4000,{0x81,0x80,0}}, {0x1fffff,{0xff,0xff,0x7f}},
        {0x200000,{0x81,0x80,0x80,0}}, {0x0fffffff,{0xff,0xff,0xff,0x7f}},
    };
    smf::File singleTrack;
    singleTrack.tracks.resize(1);
    for(const auto& [delta,expected]:deltaBytes){
        singleTrack.tracks[0].end=delta;
        const auto bytes=smf::encode(singleTrack);
        check(bytes.size()==22+expected.size()+3 && std::equal(expected.begin(),expected.end(),bytes.begin()+22),
            "Delta did not use the canonical SMF variable-length bytes");
        check(smf::decode(bytes).tracks[0].end==delta,"SMF delta did not round-trip");
    }
    singleTrack.tracks[0].end=0x10000000;
    rejects([&]{smf::encode(singleTrack);},"A five-byte SMF delta was encoded");
}
void malformed(){
    const auto bytes=golden();for(std::size_t n=0;n<bytes.size();++n)rejects([&]{smf::decode(f::ByteView(bytes).first(n));},"Truncated MIDI accepted");
    std::uint32_t seed=0x5eed;for(unsigned iteration=0;iteration<5000;++iteration){auto changed=bytes;for(unsigned j=0;j<1+iteration%4;++j){seed=seed*1664525u+1013904223u;const auto at=seed%changed.size();seed=seed*1664525u+1013904223u;changed[at]^=static_cast<std::uint8_t>(1u<<(seed%8));}
        std::optional<smf::File> parsed;try{parsed=smf::decode(changed);}catch(const std::runtime_error&){continue;}const auto again=smf::decode(smf::encode(*parsed));check(parsed->tracks.size()==again.tracks.size(),"Mutation roundtrip changed track count"); }
    auto bad=bytes;bad[14]='X';rejects([&]{smf::decode(bad);},"Missing track accepted");bad=bytes;bad[24]=0xff;rejects([&]{smf::decode(bad);},"Status byte accepted as channel data");
    bad=bytes;bad[12]=bad[13]=0;rejects([&]{smf::decode(bad);},"Zero division accepted");bad=bytes;bad[23]=0x40;rejects([&]{smf::decode(bad);},"Uninitialised running status accepted");
    bad=bytes;std::fill_n(bad.begin()+22,4,0x80);
    rejects([&]{smf::decode(bad);},"An unterminated four-byte SMF delta was accepted");
    for(const std::uint8_t status:{0xff,0xf0,0xf7}){
        f::Bytes track{0,0xc0,42,0,status};
        if(status==0xff)track.push_back(1);
        track.insert(track.end(),{0,0,43,0,0xff,0x2f,0});
        bad.assign(bytes.begin(),bytes.begin()+22);
        bad[21]=static_cast<std::uint8_t>(track.size());
        bad.insert(bad.end(),track.begin(),track.end());
        rejects([&]{smf::decode(bad);},"Running status survived a meta or SysEx event");
    }
    smf::File file=source();file.tracks[1].events.push_back({0,0x90,0,{60,90}});rejects([&]{smf::encode(file);},"Unsorted events accepted");file=source();file.tracks[1].events[0].status=0xf1;rejects([&]{smf::encode(file);},"System common accepted as an SMF event");
    file=source();file.format=2;rejects([&]{f::importMidi(smf::encode(file),"Independent");},"Independent patterns flattened into a Segment");file=source();file.division=0xe728;rejects([&]{f::importMidi(smf::encode(file),"Timecode");},"SMPTE silently treated as PPQ");
    file=source();file.tracks[0].events[0].data={0,0,0};rejects([&]{f::importMidi(smf::encode(file),"Bad tempo");},"Zero tempo accepted");
}
void native(){
    const auto imported=f::importMidi(smf::encode(source()),"Import 曲");project::Document document(imported.segment,true);const auto view=document.segment();
    check(view.notes.size()==1&&view.notes[0].note.time==0&&view.notes[0].note.duration==768&&view.notes[0].note.channel==36,"Notes or MIDI ports mapped incorrectly");
    check(view.tempos[0].bpm==120&&view.meters[0].beats==3&&view.meters[0].denominator==8,"Tempo/meter mapping failed");check(view.curves.size()==6,"Channel controls not mapped to native curves");
    check(imported.retainedEvents==6&&!imported.notices.empty(),"Retained events or limitations missing");
    const auto before=document.bytes();const auto exported=f::exportMidi(document.root());check(document.bytes()==before&&document.dirty(),"MIDI export mutated native document");
    const auto midi=smf::decode(exported.bytes);bool release=false,sysex=false,lyrics=false,meter=false,program=false;
    for(const auto& t:midi.tracks)for(const auto& e:t.events){release|=e.status==0x84&&e.data==f::Bytes({60,23});sysex|=e.status==0xf0&&e.data==f::Bytes({0x7d,1,0xf7});lyrics|=e.status==0xff&&e.meta==5;meter|=e.status==0xff&&e.meta==0x58&&e.data==f::Bytes({3,3,36,8});program|=e.status==0xc4&&e.data==f::Bytes({41});}
    check(release,"SMF export lost release velocity");check(sysex,"SMF export lost SysEx");check(lyrics,"SMF export lost lyrics");check(meter,"SMF export lost meter notation");check(program,"SMF export lost program");
    auto note=view.notes[0];note.note.time=384;note.note.duration=384;document.apply("Move imported note",[&](auto& root){dm::changeNote(root,note.track,note.index,note.note);});
    auto edited=smf::decode(f::exportMidi(document.root()).bytes);release=false;for(const auto& e:allChannel(edited))release|=e.status==0x84&&e.time==768&&e.data[1]==23;check(release,"Editing discarded the release velocity extension");document.undo();check(document.bytes()==before,"Imported document Undo changed retained data");
    auto pasted=dm::newSegment("Pasted");const auto clip=dm::copySequenceSelection(document.root(),note.track,{{note.index},{}});dm::pasteSequence(pasted,2,clip,768);bool copiedRelease=false;for(const auto& e:allChannel(smf::decode(f::exportMidi(pasted).bytes)))copiedRelease|=(e.status&0xf0)==0x80&&e.data[1]==23;check(copiedRelease,"Clipboard stride upgrade lost release velocity");
    auto round=f::importMidi(exported.bytes,"Round");const auto length=dm::inspectSegment(round.segment).length;const auto tracks=dm::inspectSegment(round.segment).tracks.size();
    for(int i=0;i<3;++i)round=f::importMidi(f::exportMidi(round.segment).bytes,"Round");check(dm::inspectSegment(round.segment).length==length&&dm::inspectSegment(round.segment).tracks.size()==tracks,"Repeated MIDI roundtrips grew length or empty conductor tracks");
    auto dense=source();dense.division=32767;dense.tracks[0].events={{2,0x80,0,{60,0}}};dense.tracks[0].end=3;dense.tracks[1].events={{1,0x90,0,{60,100}}};dense.tracks[1].end=3;
    const auto shortNote=dm::inspectSegment(f::importMidi(smf::encode(dense),"Short").segment);check(shortNote.notes.size()==1&&shortNote.notes[0].note.duration==1,"Quantisation reordered cross-track note ownership");
}
void patchOrder(){
    for(const music::Tick nextBankTick:{0,1}){
        smf::File file;
        file.format=0;
        file.division=768;
        file.tracks.push_back({{
            {0,0xb0,0,{0,1}},
            {0,0xb0,0,{32,2}},
            {0,0xc0,0,{41}},
            {nextBankTick,0xb0,0,{0,3}},
            {nextBankTick,0xb0,0,{32,4}},
            {2,0x90,0,{60,100}},
            {386,0x80,0,{60,23}},
            {387,0xc0,0,{42}},
            {387,0x90,0,{62,100}},
            {771,0x80,0,{62,23}},
        },772});
        const auto imported=f::importMidi(smf::encode(file),"Pending Bank");
        auto saved=f::Chunk::parse(imported.segment.encode());
        const auto exported=smf::decode(f::exportMidi(saved).bytes);
        check(allChannel(exported)==allChannel(file),"Bank Select crossed a Program Change during SMF export");

        const auto view=dm::inspectSegment(saved);
        check(view.curves.size()==4,"Imported Bank Selects must remain editable CC events");
        const auto& nextBank=view.curves[2];
        auto edited=nextBank.curve;
        edited.start=edited.end=edited.reset=5;
        dm::changeCurve(saved,nextBank.track,nextBank.index,edited);
        file.tracks[0].events[3].data[1]=5;
        const auto editedExport=smf::decode(f::exportMidi(saved).bytes);
        check(allChannel(editedExport)==allChannel(file),"Editing Bank Select lost its order");
    }

    smf::File ports;
    ports.format=0;
    ports.division=768;
    ports.tracks.push_back({{
        {0,0xff,0x21,{2}},
        {0,0xb4,0,{0,1}},
        {0,0xc4,0,{41}},
        {0,0xff,0x21,{5}},
        {0,0xb4,0,{0,6}},
        {0,0xc4,0,{54}},
        {0,0xff,0x21,{2}},
        {0,0xb4,0,{0,3}},
        {0,0xc4,0,{42}},
        {0,0xb4,0,{0,9}},
    },1});
    const auto routed=[](const smf::Track& track){
        std::vector<std::pair<unsigned,smf::Event>> result;
        unsigned port=0;
        for(const auto& event:track.events){
            if(event.status==0xff&&event.meta==0x21)port=event.data.at(0);
            if(event.status<0xf0)result.emplace_back(port,event);
        }
        return result;
    };
    const auto imported=f::importMidi(smf::encode(ports),"Multi-port patch order");
    const auto exported=smf::decode(f::exportMidi(imported.segment).bytes);
    check(routed(exported.tracks.back())==routed(ports.tracks.front()),"Repeated patch changes lost their order or MIDI port");
}
void exportNative(){
    auto root=dm::newSegment("Export");auto& band=dm::bandAt(root,{3,0});auto instrument=dm::inspectBand(band).instruments[0];instrument.flags|=3;dm::changeBandInstrument(band,0,instrument);dm::setSegmentSettings(root,{3072,0,0,0,1});dm::insertNote(root,2,{0,768,32,60,100});dm::insertNote(root,2,{768,384,0,64,90});music::Curve ramp;ramp.duration=768;ramp.start=127;ramp.end=0;ramp.flags=1;ramp.resetDuration=768;ramp.reset=100;dm::insertCurve(root,2,ramp);
    music::Curve parameter;
    parameter.channel=32;
    parameter.controller={7,0,0x1234};
    parameter.time=192;
    parameter.duration=9;
    parameter.start=0x1234;
    parameter.end=0x1236;
    parameter.flags=1;
    parameter.resetDuration=3;
    parameter.reset=0;
    dm::insertCurve(root,2,parameter);
    parameter.controller={8,0,0x7f01};
    parameter.time=288;
    parameter.duration=0;
    parameter.shape=1;
    parameter.flags=0;
    dm::insertCurve(root,2,parameter);
    auto exported=f::exportMidi(root);const auto file=smf::decode(exported.bytes);check(file.tracks.size()==3&&exported.notes==2&&!exported.notices.empty(),"Native MIDI export missing Band, notes or notices");
    const auto events=allChannel(file);
    const auto hasParameter=[&](music::Tick time,std::uint8_t selector,std::uint8_t msb,std::uint8_t lsb,
                                std::uint8_t coarse,std::uint8_t fine){
        const std::array<smf::Event,4> sequence{{
            {time,0xb0,0,{selector,msb}},{time,0xb0,0,{static_cast<std::uint8_t>(selector-1),lsb}},
            {time,0xb0,0,{6,coarse}},{time,0xb0,0,{38,fine}}}};
        return std::search(events.begin(),events.end(),sequence.begin(),sequence.end())!=events.end();
    };
    check(hasParameter(192,101,0x12,0x34,0x24,0x34)&&hasParameter(196,101,0x12,0x34,0x24,0x35)&&
          hasParameter(201,101,0x12,0x34,0x24,0x36)&&hasParameter(204,101,0x12,0x34,0,0)&&
          hasParameter(288,99,0x7f,1,0x24,0x36),"Native MIDI export changed parameter message order, ramp samples or reset time");
    const auto reimport=f::importMidi(exported.bytes,"Again");const auto view=dm::inspectSegment(reimport.segment);check(view.notes.size()==2&&view.notes[0].note.channel==32&&view.notes[1].note.channel==0,"PChannels 1 and 33 aliased");
    bool initialProgram=false;for(const auto& e:file.tracks[1].events)initialProgram|=(e.status&0xf0)==0xc0;check(initialProgram,"Embedded Band program was not exported before Sequence");
    auto notes=view.notes;std::vector<music::Note> playing;for(const auto& n:notes)playing.push_back(n.note);std::vector<music::Curve> controls;for(const auto& c:view.curves)controls.push_back(c.curve);
    engine::Renderer renderer;renderer.setPlan(engine::RenderPlan::compile(playing,music::TempoMap(view.tempos),view.length,48000,{},controls));renderer.start();std::vector<float> samples(60000);renderer.render(samples.data(),nullptr,60000);double energy=0;for(auto v:samples)energy+=v*v;check(energy>1,"Imported MIDI notes/controllers could not render");
    const auto original=root.encode();auto invalid=dm::inspectSegment(root).notes[0];invalid.note.time=-1;dm::changeNote(root,invalid.track,invalid.index,invalid.note);const auto negative=root.encode();rejects([&]{f::exportMidi(root);},"Negative physical onset silently clipped");check(root.encode()==negative&&negative!=original,"Failed MIDI export changed source");
}

void performanceCapture(){
    using Capture=desktop::MidiPerformanceCapture;
    using Stage=Capture::Stage;
    struct Folder {
        std::filesystem::path path=std::filesystem::temp_directory_path()/
            ("producer-midi-capture-"+std::to_string(std::random_device{}()));
        Folder(){check(std::filesystem::create_directory(path),"Could not create MIDI capture fixture folder");}
        ~Folder(){std::error_code error;std::filesystem::remove_all(path,error);}
    } folder;
    const auto await=[](const Capture& take){
        const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(5);
        for(;;){
            const auto stage=take.stage();
            if(stage==Stage::succeeded||stage==Stage::cancelled||stage==Stage::failed)return stage;
            check(std::chrono::steady_clock::now()<deadline,"MIDI capture did not reach a terminal stage");
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    };
    const auto contains=[](const smf::Track& track,const smf::Event& event){
        return std::find(track.events.begin(),track.events.end(),event)!=track.events.end();
    };
    for(const bool changesTempo:{false,true}){
        const auto path=folder.path/(changesTempo?"Loop with tempo change.mid":"Loop at constant tempo.mid");
        Capture take(path,48000,false);
        engine::SegmentPlayback song;
        song.length=1536;
        song.tempos={{0,120}};
        if(changesTempo)song.tempos.push_back({384,60});
        song.settings.meters={{0,1,4,4}};
        song.settings.loopEnd=768;
        song.settings.repeats=2;
        song.notes={{192,192,12,84,96}};
        auto renderer=std::make_unique<engine::Renderer>();
        renderer->setPlan(song.compile(48000));
        renderer->start();
        take.clock(1,0,{120,1,4});
        for(std::uint64_t frame=0;frame<180000;frame+=512){
            renderer->render(nullptr,nullptr,512,{},nullptr,nullptr,{{},{},nullptr,{},{},frame,&take});
            if(frame==8192)take.loopBoundary(1,frame);
            if(frame==28672)take.clock(1,frame,{});
            take.endBlock(frame+512);
        }
        const auto result=await(take);
        take.rethrowFailure();
        check(result==Stage::succeeded,"Looping performance did not publish MIDI");
        const auto file=smf::decode(f::readFile(path));
        const auto& conductor=file.tracks.front();
        check(file.tracks.size()==2,"Loop capture added a track to the performance");
        std::vector<smf::Event> expectedTempos,tempos,expectedNotes,notes;
        for(music::Tick at:{0,768,1536}){
            expectedTempos.push_back({at,0xff,0x51,{7,0xa1,0x20}});
            if(changesTempo)expectedTempos.push_back({at+384,0xff,0x51,{15,0x42,0x40}});
            expectedNotes.push_back({at+192,0x9c,0,{84,96}});
            expectedNotes.push_back({at+384,0x8c,0,{84,0}});
        }
        for(const auto& event:conductor.events)if(event.status==0xff&&event.meta==0x51)tempos.push_back(event);
        for(const auto& event:file.tracks[1].events)if(event.status==0x9c||event.status==0x8c)notes.push_back(event);
        check(tempos==expectedTempos&&conductor.events.size()==expectedTempos.size()+1&&conductor.end==3072,
            "A loop failed to write exactly one effective tempo or wrote the wrong meter or end");
        check(notes==expectedNotes,"Loop tempo events shifted the notes in the recording");
    }
    for(const bool countIn:{false,true})for(const bool hasNotes:{false,true}){
        const auto path=folder.path/(std::to_string(countIn)+"-"+std::to_string(hasNotes)+".mid");
        Capture take(path,48000,false);
        engine::SegmentPlayback song;
        song.length=3072;
        song.tempos={{0,123.1}};
        song.settings.meters={{0,4,4,4}};
        song.settings.metronome=true;
        song.settings.countInBars=countIn?2:0;
        song.settings.captureCountIn=countIn;
        engine::WaveClip wave;
        wave.left=std::make_shared<const std::vector<float>>(480,0.2f);
        wave.sampleRate=48000;
        wave.duration=100000;
        song.waves.push_back(wave);
        if(hasNotes)song.notes={{384,384,1,60,92}};
        auto renderer=std::make_unique<engine::Renderer>();
        renderer->setPlan(song.compile(48000));
        renderer->start();
        for(std::uint64_t frame=0;frame<300000;frame+=512){
            renderer->render(nullptr,nullptr,512,{},nullptr,nullptr,{{},{},nullptr,{},{},frame,&take});
            take.endBlock(frame+512);
        }
        const auto result=await(take);
        take.rethrowFailure();
        check(result==Stage::succeeded,"Count-in comparison did not publish MIDI");
        const auto file=smf::decode(f::readFile(path));
        const auto& conductor=file.tracks.front();
        const music::Tick body=countIn?6144:0;
        std::vector<music::Tick> meters;
        for(const auto& event:conductor.events)if(event.status==0xff&&event.meta==0x58){
            check(event.data==f::Bytes{4,2,24,8},"Count-in changed the capture meter");
            meters.push_back(event.time);
        }
        check(meters==(countIn?std::vector<music::Tick>{0,body}:std::vector<music::Tick>{0}),
            "The meter at the count-in boundary was lost or rounded");
        check(file.format==1&&file.division==768&&file.tracks.size()==(hasNotes?2u:1u)&&
            conductor.end==body+(hasNotes?3072:0),"Wrong MIDI capture end or a Wave/click became a MIDI track");
        if(hasNotes){
            std::vector<smf::Event> notes;
            for(const auto& event:file.tracks[1].events)
                if((event.status&0xf0)==0x90||(event.status&0xf0)==0x80)notes.push_back(event);
            check(notes==std::vector<smf::Event>{{body+384,0x91,0,{60,92}},{body+768,0x81,0,{60,0}}},
                "The count-in added click notes or shifted the authored notes incorrectly");
        }
    }
    {
        const auto path=folder.path/"Interrupted count-in.mid";
        Capture take(path,48000,false);
        take.clock(0,0,{100,4,4,28800});
        take.endBlock(512);
        take.clock(0,1024,{});
        take.endBlock(1536);
        take.clock(0,1920,{100,4,4});
        take.clock(0,30720,{});
        take.endBlock(31232);
        const auto result=await(take);
        take.rethrowFailure();
        check(result==Stage::succeeded,"Stopping during count-in consumed the armed capture");
        const auto file=smf::decode(f::readFile(path));
        check(file.tracks.size()==1&&file.tracks[0].end==0&&file.tracks[0].events.size()==2,
            "The next take inherited the interrupted count-in");
    }
    for(const bool leadIn:{false,true}){
        const auto path=folder.path/(leadIn?"Lead.mid":"Bar 1.mid");
        Capture take(path,48000,leadIn);
        engine::SegmentPlayback song;
        song.length=2304;
        song.tempos={{0,120},{768,60}};
        song.settings.meters={{0,6,8,4},{1536,3,4,4}};
        song.settings.countInBars=1;
        song.notes={{0,384,32,60,93},{1152,1152,32,64,85}};
        song.notes.front().releaseVelocity=19;
        song.midi={{768,{32,0xb0,11,70}},{1152,{32,0xb0,64,127}}};
        engine::WaveClip clip;
        clip.pchannel=48;
        clip.left=std::make_shared<const std::vector<float>>(480,0.2f);
        clip.sampleRate=48000;
        clip.duration=100000;
        song.waves.push_back(clip);

        auto renderer=std::make_unique<engine::Renderer>();
        auto secondaries=std::make_unique<engine::SecondaryBank>();
        renderer->setPlan(song.compile(48000));
        secondaries->reset(48000);
        renderer->start();
        for(std::uint64_t frame=0;frame<200000;frame+=256){
            if(frame==96000){
                engine::SegmentPlayback cue;
                cue.length=768;
                cue.notes={{0,768,17,72,91}};
                secondaries->launch(0,cue.compile(48000),0,engine::LaunchBoundary::immediate,1);
            }
            engine::LaunchBoundaries boundaries;
            renderer->render(nullptr,nullptr,256,{},&boundaries,nullptr,{{},{},nullptr,{},{},frame,&take});
            secondaries->mix(nullptr,nullptr,256,boundaries,{},{},frame,&take);
            take.endBlock(frame+256);
        }
        const auto result=await(take);
        take.rethrowFailure();
        check(result==Stage::succeeded,"Natural Stop did not publish MIDI");
        const auto file=smf::decode(f::readFile(path));
        const music::Tick lead=leadIn?3072:0;
        check(file.format==1&&file.division==768&&file.tracks.size()==3,"MIDI capture exported Wave-only channel or lost a source");
        const auto& conductor=file.tracks[0];
        if(leadIn)check(conductor.events.front()==smf::Event{0,0xff,0x58,{4,2,24,8}}&&
            std::count_if(conductor.events.begin(),conductor.events.end(),
                [lead](const auto& event){return event.time<lead;})==1,
            "Lead-in must contain a single 4/4 meter event before the score");
        check(contains(conductor,{lead,0xff,0x58,{6,3,24,8}})&&contains(conductor,{lead,0xff,0x51,{7,0xa1,0x20}})&&
            contains(conductor,{lead+768,0xff,0x51,{15,0x42,0x40}})&&contains(conductor,{lead+1536,0xff,0x58,{3,2,24,8}})&&
            conductor.end==lead+2304,"Tempo, meter, count-in or lead-in timed incorrectly");
        const auto& primary=file.tracks[1];
        check(contains(primary,{0,0xff,0x21,{2}})&&contains(primary,{leadIn?lead-1:0,0xb0,0,{7,127}})&&
            contains(primary,{lead,0x90,0,{60,93}})&&
            contains(primary,{lead+384,0x80,0,{60,19}})&&contains(primary,{lead+768,0xb0,0,{11,70}})&&
            contains(primary,{lead+2304,0x80,0,{64,0}})&&contains(primary,{lead+2304,0xb0,0,{64,0}}),
            "Primary notes, expression or held-note cleanup timed incorrectly");
        const auto& cue=file.tracks[2];
        check(contains(cue,{0,0xff,0x21,{1}})&&contains(cue,{lead+768,0x91,0,{72,91}})&&
            contains(cue,{lead+1152,0x81,0,{72,0}}),"Secondary clock merge or PChannel mapping is wrong");
    }

    {
        const auto path=folder.path/"Lead-in program setup.mid";
        Capture take(path,48000,true);
        const engine::PerformanceMidiSource source{0,0};
        take.clock(0,0,{100,1,4});
        take.message(source,0,{10,0x90,72,86},false,0);
        take.message(source,0,{10,0xb0,0,2},true);
        take.message(source,0,{10,0xc0,79,0},true);
        take.endBlock(256);
        take.message(source,14400,{10,0x80,72,0},false,0);
        take.clock(0,28800,{});
        take.endBlock(28928);
        const auto result=await(take);
        take.rethrowFailure();
        check(result==Stage::succeeded,"Lead-in Program Change capture did not publish MIDI");
        const auto file=smf::decode(f::readFile(path));
        check(file.tracks.size()==2,"Lead-in Program Change capture lost its channel track");
        check(file.tracks[1].events==std::vector<smf::Event>{
            {3071,0xba,0,{0,2}},{3071,0xca,0,{79}},{3072,0x9a,0,{72,86}},{3456,0x8a,0,{72,0}}},
            "Lead-in must keep the bank and Program Change before a first-tick note");
    }

    {
        const auto path=folder.path/"PChannel mute.mid";
        Capture take(path,48000,false);
        const engine::PerformanceMidiSource root{0,0},child{1,2};
        take.clock(0,0,{120,4,4});
        take.message(root,0,{4,0xb0,64,127},false);
        take.message(root,0,{4,0x90,60,100},false,0);
        take.message(child,0,{4,0x90,67,101},false,0);
        take.message(child,0,{9,0x90,72,90},false,1);
        take.endBlock(256);
        take.muteChannel(12000,4);
        take.message(root,16000,{4,0x80,60,99},false,0);
        take.message(child,16000,{4,0x80,67,99},false,0);
        take.message(child,18000,{9,0x80,72,30},false,1);
        take.message(root,19000,{4,0x90,60,100},false,0);
        take.clock(0,24000,{});
        take.endBlock(24000);
        const auto result=await(take);
        take.rethrowFailure();
        check(result==Stage::succeeded,"Muted performance did not publish MIDI");
        const auto file=smf::decode(f::readFile(path));
        check(file.tracks.size()==3&&contains(file.tracks[1],{384,0x84,0,{60,0}})&&
            contains(file.tracks[2],{384,0x84,0,{67,0}})&&contains(file.tracks[2],{576,0x89,0,{72,30}})&&
            contains(file.tracks[1],{768,0x84,0,{60,0}})&&contains(file.tracks[1],{384,0xb4,0,{64,0}})&&
            contains(file.tracks[1],{384,0xb4,0,{64,127}}),"PChannel mute did not release exactly the intended layers or pedal");
        for(const auto& track:file.tracks)check(std::none_of(track.events.begin(),track.events.end(),[](const auto& event){
            return (event.status&0xf0)==0x80&&event.data.back()==99;
        }),"Mute left a stale note ID in the capture");
    }

    {
        const auto path=folder.path/"Internal tracks.mid";
        Capture take(path,48000,false);
        auto phrase=std::make_shared<engine::SegmentPlayback>();
        phrase->length=768;
        phrase->notes={{0,1152,32,60,87}};
        auto repeat=std::make_shared<engine::SegmentPlayback>();
        repeat->length=768;
        repeat->settings.loopEnd=768;
        repeat->settings.repeats=1;
        repeat->notes={{0,1152,32,60,96}};
        repeat->midi={{96,{35,0x90,67,85}},{480,{35,0x80,67,19}}};
        repeat->mutes={{0,35,34},{384,35,music::mutedChannel}};
        auto tail=std::make_shared<engine::SegmentPlayback>();
        tail->length=1536;
        tail->tempos={{0,60}};
        tail->settings.meters={{0,3,4,4}};
        tail->notes={{0,1920,49,74,91}};
        engine::SegmentPlayback parent;
        parent.length=3072;
        parent.notes={{0,3072,32,60,103}};
        parent.styleTracks={{1,{{0,768,0,{{{0,0,100},phrase}}}}}};
        parent.triggers={{384,0,repeat},{2304,0,tail}};

        auto renderer=std::make_unique<engine::Renderer>();
        renderer->setPlan(parent.compile(48000));
        renderer->start();
        for(std::uint64_t frame=0;frame<180000;frame+=512){
            renderer->render(nullptr,nullptr,512,{},nullptr,nullptr,{{},{},nullptr,{},{},frame,&take});
            take.endBlock(frame+512);
        }
        const auto result=await(take);
        take.rethrowFailure();
        check(result==Stage::succeeded,"Internal performance did not publish");
        const auto file=smf::decode(f::readFile(path));
        check(file.tracks.size()==5,"Primary, Style and internal references did not keep separate MIDI tracks");
        const auto& conductor=file.tracks[0];
        check(!contains(conductor,{3072,0xff,0x51,{15,0x42,0x40}})&&
            contains(conductor,{3072,0xff,0x58,{3,2,24,8}})&&conductor.end==3840,
            "A continuing Secondary changed the shared MIDI tempo or lost its meter at natural Primary end");
        const auto& primary=file.tracks[1];
        const auto& internal=file.tracks[2];
        const auto& continuation=file.tracks[3];
        const auto& style=file.tracks[4];
        const auto notes=[](const smf::Track& track){
            std::vector<smf::Event> result;
            for(const auto& event:track.events)if((event.status&0xf0)==0x80||(event.status&0xf0)==0x90)result.push_back(event);
            return result;
        };
        check(notes(primary)==std::vector<smf::Event>{{0,0x90,0,{60,103}},{3072,0x80,0,{60,0}}},
            "A child or Pattern reset interrupted the Primary note on the same PChannel and pitch");
        check(notes(internal)==std::vector<smf::Event>{{384,0x90,0,{60,96}},{480,0x92,0,{67,85}},
            {864,0x82,0,{67,19}},{1152,0x80,0,{60,0}},{1152,0x90,0,{60,96}},
            {1248,0x92,0,{67,85}},{1632,0x82,0,{67,19}},{1920,0x80,0,{60,0}}},
            "Internal Secondary loop or a muted Note Off lost its original routed PChannel");
        check(notes(continuation)==std::vector<smf::Event>{{2304,0x91,0,{74,91}},{3840,0x81,0,{74,0}}},
            "The internal Secondary that outlived the Primary was cut off in MIDI capture");
        std::vector<smf::Event> expected;
        for(music::Tick tick=0;tick<3072;tick+=768){
            expected.push_back({tick,0x90,0,{60,87}});
            expected.push_back({tick+768,0x80,0,{60,0}});
        }
        check(notes(style)==expected,"Pattern replacement did not close the outgoing note before the next phrase");
    }

    {
        const auto path=folder.path/"Cursor with count-in.mid";
        Capture take(path,48000,false);
        auto child=std::make_shared<engine::SegmentPlayback>();
        child->length=1536;
        child->notes={{0,768,32,65,89}};
        engine::SegmentPlayback parent;
        parent.length=1536;
        parent.settings.countInBars=1;
        parent.triggers={{0,0,child}};
        auto renderer=std::make_unique<engine::Renderer>();
        renderer->setPlan(parent.compile(48000));
        renderer->start(12000);
        for(std::uint64_t frame=0;frame<137000;frame+=512){
            renderer->render(nullptr,nullptr,512,{},nullptr,nullptr,{{},{},nullptr,{},{},frame,&take});
            take.endBlock(frame+512);
        }
        const auto result=await(take);
        take.rethrowFailure();
        check(result==Stage::succeeded,"Cursor capture with count-in did not publish");
        const auto file=smf::decode(f::readFile(path));
        check(file.tracks.size()==2&&contains(file.tracks[1],{0,0x90,0,{65,89}})&&
            contains(file.tracks[1],{384,0x80,0,{65,0}})&&file.tracks[0].end==1152,
            "A chased child note was lost or the count-in entered the captured timeline");
    }

    const auto file=folder.path/"Existing.mid";
    const f::Bytes previous{1,2,3};
    f::writeFileAtomic(file,previous);
    {
        Capture waiting(file,48000,false);
        waiting.endBlock(48000);
        check(waiting.cancel()&&await(waiting)==Stage::cancelled&&f::readFile(file)==previous,
            "Cancelled wait replaced an existing file");
    }
    const auto retry=folder.path/"Retry.mid";
    std::filesystem::create_directory(retry);
    const auto marker=retry/"marker";
    f::writeFileAtomic(marker,previous);
    const auto begin=[&](Capture& take){
        take.clock(1,96000,{120,6,8});
        take.message({1},96000,{0,0x90,67,82},false);
        take.endBlock(120000);
        take.finish();
    };
    {
        Capture take(retry,48000,false);
        begin(take);
        check(await(take)==Stage::failed&&f::readFile(marker)==previous,"Publication failure changed the destination");
        rejects([&]{take.rethrowFailure();},"MIDI write failure had no diagnostic");
    }
    std::filesystem::rename(retry,folder.path/"Preserved directory");
    {
        Capture take(retry,48000,false);
        begin(take);
        const auto result=await(take);
        take.rethrowFailure();
        check(result==Stage::succeeded,"Could not retry MIDI capture after a failure");
        const auto smfFile=smf::decode(f::readFile(retry));
        check(contains(smfFile.tracks[1],{768,0x80,0,{67,0}}),"Manual capture Stop left a standalone note on");
    }
    for(const auto& entry:std::filesystem::directory_iterator(folder.path))
        check(!entry.path().filename().string().starts_with(".producer-save-"),"MIDI capture left a temporary file");
}
#ifdef PRODUCER_TEST_JUCE_MIDI
void juceInterop(){
    const auto encoded=f::exportMidi(f::importMidi(smf::encode(source()),"Interchange").segment).bytes;juce::MemoryInputStream stream(encoded.data(),encoded.size(),false);juce::MidiFile midi;int type=-1;check(midi.readFrom(stream,false,&type)&&type==1&&midi.getTimeFormat()==768,"JUCE rejected generated SMF");
    unsigned on=0,off=0,lyrics=0,sysex=0;for(int t=0;t<midi.getNumTracks();++t)for(const auto* event:*midi.getTrack(t)){on+=event->message.isNoteOn();off+=event->message.isNoteOff();lyrics+=event->message.isMetaEvent()&&event->message.getMetaEventType()==5;sysex+=event->message.isSysEx();}check(on==1&&off==1&&lyrics==1&&sysex>=1,"Independent JUCE MIDI parse disagrees with export");
    juce::MemoryOutputStream output;check(midi.writeTo(output,1),"JUCE could not re-encode SMF");const auto decoded=smf::decode({static_cast<const std::uint8_t*>(output.getData()),output.getDataSize()});check(decoded.tracks.size()==static_cast<std::size_t>(midi.getNumTracks()),"Codec rejected JUCE-produced MIDI");
}
#endif
}
int main(int argc,char** argv){try{check(argc==2,"Expected test case");const std::string name=argv[1];if(name=="smf_codec")codec();else if(name=="smf_malformed")malformed();else if(name=="smf_native")native();else if(name=="smf_patch_order")patchOrder();else if(name=="smf_export")exportNative();else if(name=="midi_performance_capture")performanceCapture();
#ifdef PRODUCER_TEST_JUCE_MIDI
else if(name=="smf_juce")juceInterop();
#endif
else throw std::runtime_error("Unknown test");std::cout<<"PASS "<<name<<'\n';return 0;}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
