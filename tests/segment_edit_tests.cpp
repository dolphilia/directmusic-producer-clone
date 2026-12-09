#include <producer/project/document.h>
#include <producer/formats/audio_path.h>
#include <producer/formats/tool_graph.h>
#include <producer/formats/style.h>
#include <producer/music/timeline_meter.h>
#include <algorithm>
#include <array>
#include <bit>
#include <iostream>
#include <random>
#include <stdexcept>

using namespace producer;
using namespace producer::formats;
namespace dm=producer::formats::directmusic;
namespace {
void check(bool yes,const char* why){if(!yes)throw std::runtime_error(why);}
template<class F>void rejects(F f){try{f();}catch(const std::exception&){return;}throw std::runtime_error("Invalid edit accepted");}
Chunk& track(Chunk& root,std::size_t index=2){return root.find("LIST","trkl")->children.at(index);}
void signedBatch() {
    auto root=dm::newSegment("Offsets");
    music::Note first{-12,300,1,60,90};first.offset=-12;
    dm::insertNote(root,2,first);dm::insertNote(root,2,{384,192,1,64,100});
    auto parts=Chunk::parseChunks(track(root).find("seqt")->data);auto& events=parts[0].data;
    // Independently add 4 extension bytes per record, then edit across order.
    Bytes extended(4);put32(extended,0,24);
    for(std::size_t at=4;at<events.size();at+=20){extended.insert(extended.end(),events.begin()+at,events.begin()+at+20);extended.insert(extended.end(),{0xde,0xad,0xbe,static_cast<std::uint8_t>(at)});}
    parts[0].data=extended;Bytes payload;for(const auto& c:parts){auto b=c.encode();payload.insert(payload.end(),b.begin(),b.end());}track(root).find("seqt")->data=payload;
    auto view=dm::inspectSegment(root);check(view.notes[0].note.time==-12&&view.notes[0].note.logicalTime==0,"Negative physical time lost");
    auto a=view.notes[0].note,b=view.notes[1].note;a.time=900;a.pitch=61;b.time=100;b.duration=500;
    const auto selected=dm::changeNotes(root,2,{{0,a,{}},{1,b,{}}});view=dm::inspectSegment(root);
    check(selected==std::vector<std::size_t>({1,0})&&view.notes[1].note.offset==-12&&view.notes[1].note.logicalTime==912,"Batch index or offset lost");
    const auto changedParts=Chunk::parseChunks(track(root).find("seqt")->data);
    check(read32(changedParts[0].data,0)==24&&changedParts[0].data[4+20+3]==24&&changedParts[0].data[4+24+20+3]==4,"Extensions lost or attached to wrong note");
    auto owned=view.notes[1].note;dm::changeNotes(root,2,{{1,owned,768}});view=dm::inspectSegment(root);
    check(view.notes[1].note.time==900&&view.notes[1].note.logicalTime==768&&view.notes[1].note.offset==132,"Belongs to Beat moved onset");
    const auto before=root.encode();rejects([&]{dm::changeNotes(root,2,{{1,owned,100000}});});check(root.encode()==before,"Rejected ownership edit mutated data");
    rejects([&]{dm::changeNotes(root,2,{{0,b,{}},{0,b,{}}});});check(root.encode()==before,"Duplicate batch edit mutated data");
    dm::deleteSequenceSelection(root,2,{{0,1},{}});check(dm::inspectSegment(root).notes.empty(),"Batch deletion left notes");
}
void clipboard() {
    auto source=dm::newSegment("Source"),target=dm::newSegment("Destination");
    music::Note note{120,240,0,69,87};note.offset=-24;dm::insertNote(source,2,note);
    music::Curve curve;curve.time=100;curve.duration=480;curve.start=0;curve.end=127;curve.offset=-3;dm::insertCurve(source,2,curve);
    auto clip=dm::copySequenceRange(source,2,96,768);check(clip.anchor==96&&clip.span==672,"Range anchor lost");
    auto parts=Chunk::parseChunks(track(target).find("seqt")->data);parts.push_back(leaf("keep",{9,7,5}));parts.back().padding=0x81;
    Bytes payload;for(const auto& c:parts){const auto b=c.encode();payload.insert(payload.end(),b.begin(),b.end());}track(target).find("seqt")->data=payload;
    const auto pasted=dm::pasteSequence(target,2,clip,864);auto view=dm::inspectSegment(target);
    check(pasted.notes==std::vector<std::size_t>{0}&&pasted.curves==std::vector<std::size_t>{0},"Pasted selection incorrect");
    check(view.notes[0].note.time==888&&view.notes[0].note.offset==-24&&view.curves[0].curve.time==868&&view.curves[0].curve.offset==-3,"Clipboard timing or signed offsets changed");
    const auto after=Chunk::parseChunks(track(target).find("seqt")->data);check(after.back().encode()==parts.back().encode(),"Destination opaque data changed");
    dm::pasteSequence(target,2,clip,864,true);check(dm::inspectSegment(target).notes.size()==1&&dm::inspectSegment(target).curves.size()==1,"Overwrite duplicated range");
    auto only=dm::copySequenceSelection(target,2,{{0},{}});dm::pasteSequence(target,2,only,1536);
    view=dm::inspectSegment(target);check(view.notes.size()==2&&view.curves.size()==1,"Note clipboard copied unselected curves");
    project::Document document(target);const auto original=document.bytes();document.apply("Paste",[&](auto& r){dm::pasteSequence(r,2,clip,2304);});document.undo();check(document.bytes()==original,"Paste undo failed");

    auto mixed=dm::newSegment("Mixed PChannels");
    dm::insertNote(mixed,2,{192,192,0,60,90});
    dm::insertNote(mixed,2,{192,192,1,64,90});
    auto firstController=curve;firstController.time=288;firstController.channel=0;
    auto secondController=firstController;secondController.channel=1;
    dm::insertCurve(mixed,2,firstController);
    dm::insertCurve(mixed,2,secondController);
    const auto mixedParts=dm::inspectSequenceParts(mixed,dm::inspectSegment(mixed));
    check(mixedParts.size()==2&&mixedParts[0].track==2&&mixedParts[0].channel==0&&mixedParts[1].track==2&&mixedParts[1].channel==1,
        "Two channels in one sequence track did not appear as independent Parts");
    auto scoped=dm::copySequenceRange(mixed,2,0,768,1);
    const auto pastedPart=dm::pasteSequence(mixed,2,scoped,0,true,0);
    auto changed=dm::inspectSegment(mixed);
    check(pastedPart.notes.size()==1&&pastedPart.curves.size()==1&&changed.notes.size()==2&&changed.curves.size()==2,
        "Scoped paste did not replace exactly one channel's notes and curves");
    check(std::all_of(changed.notes.begin(),changed.notes.end(),[](const auto& item){return item.note.pitch==64;}),
        "Scoped paste lost the destination channel or deleted the source Part");
    dm::deleteSequenceRange(mixed,2,0,768,1);
    changed=dm::inspectSegment(mixed);
    check(changed.notes.size()==1&&changed.curves.size()==1&&changed.notes[0].note.channel==0&&changed.curves[0].curve.channel==0,
        "Scoped range delete touched another channel");
    const auto empty=dm::addSequencePart(mixed,1,9);
    const auto independent=dm::addSequencePart(mixed,2,0);
    const auto checkpoint=mixed.encode();
    rejects([&]{(void)dm::addSequencePart(mixed,1,9);});
    check(mixed.encode()==checkpoint,"Duplicate Part changed the Segment");
    auto restored=Chunk::parse(checkpoint);
    const auto restoredParts=dm::inspectSequenceParts(restored,dm::inspectSegment(restored));
    check(restoredParts.size()==4&&restoredParts[1].track==2&&restoredParts[1].channel==1&&
        restoredParts[2].track==empty&&restoredParts[2].channel==9&&
        restoredParts[3].track==independent&&restoredParts[3].groups==2,"Empty Parts did not restore their PChannels and groups");

    auto imported=dm::newSegment("Implicit PChannel");
    dm::insertNote(imported,2,{192,192,9,60,90});
    check(!track(imported).find("qPCh"),"Fixture already declares its PChannel");
    const auto cut=dm::copySequenceRange(imported,2,0,768);
    for(const bool range:{false,true}){
        auto emptied=imported;
        if(range)dm::deleteSequenceRange(emptied,2,0,768);
        else dm::deleteSequenceSelection(emptied,2,{{0},{}});
        auto reopened=Chunk::parse(emptied.encode());
        const auto emptyView=dm::inspectSegment(reopened);
        const auto remaining=dm::inspectSequenceParts(reopened,emptyView);
        check(emptyView.notes.empty()&&remaining.size()==1&&remaining.front().channel==9,
            "Deleting the last imported note lost the Part's PChannel");
        dm::pasteSequence(reopened,2,cut,768,false,remaining.front().channel);
        check(dm::inspectSegment(reopened).notes.front().note.channel==9,"Pasted note changed its PChannel after cutting the Part");
    }

    auto destination=dm::newSegment("Overwrite boundaries");
    dm::insertNote(destination,2,{225,200,0,55,90});
    dm::insertNote(destination,2,{256,192,0,57,90});
    dm::insertNote(destination,2,{512,192,0,59,90});
    dm::insertNote(destination,2,{256,192,1,61,90});
    auto volume=curve;volume.time=300;volume.offset=0;
    auto expression=volume;expression.controller={4,11,0};
    auto otherChannel=volume;otherChannel.channel=1;
    dm::insertCurve(destination,2,volume);
    dm::insertCurve(destination,2,expression);
    dm::insertCurve(destination,2,otherChannel);
    auto sequence=Chunk::parseChunks(track(destination).find("seqt")->data);
    auto& events=sequence.front().data;
    const auto event=events.size();events.resize(event+20);
    put32(events,event,300);events[event+14]=0xb0;events[event+15]=11;events[event+16]=23;
    auto& sequencePayload=track(destination).find("seqt")->data;
    sequencePayload.clear();
    for(const auto& sub:sequence){const auto encoded=sub.encode();sequencePayload.insert(sequencePayload.end(),encoded.begin(),encoded.end());}

    const auto curveOnly=dm::copySequenceSelection(source,2,{{},{0}});
    dm::pasteSequence(destination,2,curveOnly,256,true,0);
    changed=dm::inspectSegment(destination);
    check(changed.curves.size()==3&&changed.curves[0].curve.time==256&&
        std::any_of(changed.curves.begin(),changed.curves.end(),[&](const auto& ref){return ref.curve.controller==expression.controller;}),
        "Overwriting a selected curve changed another CC lane");
    const auto noteOnly=dm::copySequenceSelection(source,2,{{0},{}});
    dm::pasteSequence(destination,2,noteOnly,256,true,0);
    changed=dm::inspectSegment(destination);
    check(changed.notes.size()==4&&changed.curves.size()==3,"Note-only Overwrite changed a CC lane or another PChannel");

    auto rangeSource=dm::newSegment("Notes only");
    dm::insertNote(rangeSource,2,note);
    const auto rangeOnly=dm::copySequenceRange(rangeSource,2,96,352,0);
    dm::pasteSequence(destination,2,rangeOnly,256,true,0);
    changed=dm::inspectSegment(destination);
    check(changed.notes.size()==4&&changed.curves.size()==1&&changed.curves[0].curve.channel==1,
        "Range Overwrite failed to copy silence across the destination Part");
    check(std::any_of(changed.notes.begin(),changed.notes.end(),[](const auto& ref){return ref.note.time==225&&ref.note.duration==200;})&&
        std::any_of(changed.notes.begin(),changed.notes.end(),[](const auto& ref){return ref.note.time==512;}),
        "Range Overwrite trimmed a preceding overlap or included the right edge");
    check(std::any_of(changed.midi.begin(),changed.midi.end(),[](const auto& event){
        return event.time==300&&event.message.status==0xb0&&event.message.data1==11&&event.message.data2==23;
    }),"Range Overwrite removed an unrelated raw MIDI event");

    auto selectedTarget=dm::newSegment("Cross-meter overwrite");
    dm::setMeterEvent(selectedTarget,1,0,{0,6,8,4});
    constexpr music::Tick pasteAt=2304;
    const auto selectionEnd=pasteAt+only.span;
    dm::insertNote(selectedTarget,2,{pasteAt-1,768,2,55,90});
    dm::insertNote(selectedTarget,2,{pasteAt,1,2,56,90});
    dm::insertNote(selectedTarget,2,{selectionEnd,1,2,57,90});
    dm::insertNote(selectedTarget,2,{selectionEnd+1,1,2,58,90});
    dm::insertNote(selectedTarget,2,{selectionEnd,1,1,59,90});
    const auto inserted=dm::pasteSequence(selectedTarget,2,only,pasteAt,true,2);
    const auto notes=dm::inspectSegment(selectedTarget).notes;
    check(notes.size()==4&&inserted.notes.size()==1,"Selection Overwrite did not include both endpoints");
    const auto& pastedNote=notes.at(inserted.notes.front()).note;
    check(pastedNote.time==pasteAt&&pastedNote.logicalTime==pasteAt+24&&pastedNote.duration==240&&
        pastedNote.channel==2&&pastedNote.pitch==69,"Selection paste changed timing, length or destination PChannel");
    check(notes.front().note.pitch==55&&notes.front().note.duration==768&&notes[2].note.channel==1&&
        notes.back().note.time==selectionEnd+1,"Selection Overwrite changed an overlap, another Part or the next clock");
}
void emptySequenceParts() {
    auto root=dm::newSegment("Shared Sequence Track");
    dm::insertNote(root,2,{192,192,0,60,90});
    dm::insertNote(root,2,{384,192,1,64,90});
    const auto first=dm::insertNote(root,2,{576,192,9,36,90});
    const auto second=dm::insertNote(root,2,{768,192,9,38,90});
    dm::addSequenceControllerLane(root,2,1,{4,11,0});
    const auto clip=dm::copySequenceSelection(root,2,{{first,second},{}});
    const auto checkParts=[](const Chunk& segment) {
        const auto parts=dm::inspectSequenceParts(segment,dm::inspectSegment(segment));
        check(parts.size()==3&&parts[0].channel==0&&parts[1].channel==1&&parts[2].channel==9&&
            std::ranges::all_of(parts,[](const auto& part){return part.track==2&&part.groups==1;}),
            "Emptying an inferred Part changed the shared track's PChannels");
        check(parts[1].controllers==std::vector<music::Controller>{{4,11,0}},"Emptying a Part changed a declared CC lane");
    };
    for(const bool range:{false,true}) {
        project::Document document(root);
        const auto original=document.bytes();
        document.apply("Clear drums",[&](auto& segment){
            if(range)dm::deleteSequenceRange(segment,2,0,1536,9);
            else dm::deleteSequenceSelection(segment,2,{{first,second},{}});
        });
        const auto cleared=document.bytes();
        check(document.segment().notes.size()==2,"Clearing PChannel 10 touched another Part's notes");
        auto reopened=Chunk::parse(cleared);
        checkParts(reopened);
        check(document.undo()&&document.bytes()==original&&document.redo()&&document.bytes()==cleared,
            "Undo or Redo changed the Sequence Part history");
        rejects([&]{(void)dm::addSequencePart(reopened,1,9);});
        const auto pasted=dm::pasteSequence(reopened,2,clip,1536,false,9);
        const auto view=dm::inspectSegment(reopened);
        check(pasted.notes.size()==2&&view.notes.size()==4&&view.notes[2].note.channel==9&&view.notes[3].note.channel==9,
            "Pasting into the retained empty Part lost its PChannel");
    }

    auto emptied=root;
    dm::deleteSequenceRange(emptied,2,0,1536);
    checkParts(Chunk::parse(emptied.encode()));
    check(dm::inspectSegment(emptied).notes.empty(),"Deleting the whole track range left notes");

    auto overwritten=root;
    const auto replacement=dm::copySequenceRange(root,2,0,1536,0);
    dm::pasteSequence(overwritten,2,replacement,0,true);
    checkParts(Chunk::parse(overwritten.encode()));
    check(dm::inspectSegment(overwritten).notes.size()==1,"Overwriting a shared track range left old notes");
}
void curves() {
    auto root=dm::newSegment("Curves");music::Curve bend;bend.controller={3,0,0};bend.start=-8192;bend.end=8191;bend.reset=0;bend.shape=4;bend.offset=-7;bend.time=100;
    const auto index=dm::insertCurve(root,2,bend);check(index==0,"Curve insertion index wrong");
    auto parts=Chunk::parseChunks(track(root).find("seqt")->data);const auto& b=parts[1].data;
    check(readSigned32(b,4)==107&&readSigned16(b,20)==-7&&read16(b,22)==0&&read16(b,24)==16383,"Curve native layout/bend bias wrong");
    music::Curve rpn;rpn.time=50;rpn.controller={7,0,0x0102};rpn.start=1;rpn.end=16000;rpn.reset=0;
    dm::insertCurve(root,2,rpn);auto view=dm::inspectSegment(root);check(view.curves[0].curve.controller.parameter==0x0102&&view.curves[1].curve.start==-8192,"Curve ordering or parameter changed");
    auto changed=view.curves[1].curve;changed.time=20;changed.end=4096;const auto selected=dm::changeCurve(root,2,1,changed);
    check(selected==0&&dm::inspectSegment(root).curves[0].curve.offset==-7,"Curve move lost selection or offset");
    const auto singleMove=root.encode();
    auto batchRoot=Chunk::parse(singleMove);
    auto movedRpn=dm::inspectSegment(batchRoot).curves[1].curve;
    movedRpn.time=10;
    changed.time=200;
    check(dm::changeCurves(batchRoot,2,{{0,changed},{1,movedRpn}})==std::vector<std::size_t>{1,0},
        "Moving two curves did not remap both selections through storage order");
    const auto afterBatch=batchRoot.encode();
    rejects([&]{dm::changeCurves(batchRoot,2,{{0,movedRpn},{0,movedRpn}});});
    check(batchRoot.encode()==afterBatch,"Rejected batch edit partially overwrote the curves");
    check(std::abs(music::curveValue(bend,0.5)+0.5)<0.001,"Sine curve midpoint wrong");
    rejects([&]{auto bad=changed;bad.controller={7,0,0x8080};dm::insertCurve(root,2,bad);});

    music::Curve cc;
    cc.start=0;cc.end=64;
    const std::array expected{16.,64.,0.25,43.75,9.37258300203048};
    for(std::size_t shape=0;shape<expected.size();++shape){
        cc.shape=static_cast<std::uint8_t>(shape);
        check(std::abs(music::curveValue(cc,.25)-expected[shape])<1e-12&&
            music::curveValue(cc,-.1)==(shape==1?64:0)&&music::curveValue(cc,1.1)==64,
            "CC interpolation shape or clamped endpoint changed");
    }

    const music::Controller expression{4,11,0};
    const auto other=dm::addSequencePart(root,1,1);
    const auto originalSequence=track(root).find("seqt")->data;
    dm::addSequenceControllerLane(root,2,0,expression);
    dm::addSequenceControllerLane(root,other,1,bend.controller);
    const auto saved=root.encode();
    dm::addSequenceControllerLane(root,2,0,expression);
    check(root.encode()==saved&&track(root).find("seqt")->data==originalSequence,
        "Declaring an empty or existing lane changed the curve payload");
    const auto restored=Chunk::parse(saved);
    const auto lanes=dm::inspectSequenceParts(restored,dm::inspectSegment(restored));
    check(lanes.size()==2&&lanes[0].controllers==std::vector{expression,bend.controller,rpn.controller}&&
        lanes[1].channel==1&&lanes[1].controllers==std::vector{bend.controller},"CC lanes did not round-trip by Part");
    put32(track(root).find("qCCL")->data,16,99);
    const auto unknown=root.encode();
    const auto inferred=dm::inspectSequenceParts(root,dm::inspectSegment(root));
    check(inferred[0].controllers==std::vector{bend.controller,rpn.controller},"Existing curves depend on the design chunk");
    rejects([&]{dm::addSequenceControllerLane(root,2,0,expression);});
    check(root.encode()==unknown,"Adding a CC lane overwrote unknown design data");

    auto native=dm::newSegment("Native design");
    dm::insertNote(native,2,{0,192,0,60,80});
    Chunk options;options.id="LIST";options.type="psql";
    Chunk partDesign;partDesign.id="psqc";partDesign.data.resize(56);
    Chunk laneDesign;laneDesign.id="cvsu";laneDesign.data.resize(8);put32(laneDesign.data,4,128);
    put32(laneDesign.data,0,128);
    Chunk disclosure;disclosure.id="cvau";disclosure.data.resize(4);put32(disclosure.data,0,1);
    options.children={partDesign,laneDesign,disclosure};
    track(native).children.push_back(std::move(options));
    const auto nativeBefore=native.encode();
    const auto nativeLanes=dm::inspectSequenceParts(native,dm::inspectSegment(native));
    check(nativeLanes[0].controllers==std::vector{bend.controller}&&native.encode()==nativeBefore,
        "Observed original empty Pitch Bend lane was lost or rewritten");
    check(nativeLanes[0].controllerHeights==std::vector{std::pair{bend.controller,130}}&&
        nativeLanes[0].nativeControllerLanesExpanded==false,"Native CC height or folded state was lost");
    project::Document display(native);
    check(display.setSequenceControllerLanesExpanded(2,0,true)&&display.undo()&&display.bytes()==nativeBefore&&
        display.redo()&&dm::inspectSequenceParts(display.root(),display.segment())[0].nativeControllerLanesExpanded==true,
        "Native CC disclosure lost its document history");
    dm::insertNote(native,2,{192,192,1,64,80});
    const auto ambiguous=dm::inspectSequenceParts(native,dm::inspectSegment(native));
    check(ambiguous[0].controllers.empty()&&ambiguous[1].controllers.empty()&&
        !ambiguous[0].nativeControllerLanesExpanded,
        "Single-Part native lane layout was assigned to an ambiguous track");
}
void settings() {
    project::Document doc(dm::newSegment("Settings"));const auto old=doc.bytes(),oldHeader=doc.root().find("segh")->data;
    doc.apply("Settings",[](auto& r){dm::setSegmentSettings(r,{6144,192,768,3072,3});dm::setSegmentInfo(r,"UART","作曲者🎹");});
    check(doc.segment().length==6144&&doc.segment().start==192&&doc.segment().repeats==3&&dm::segmentInfo(doc.root(),"UART")=="作曲者🎹","Settings projection incorrect");
    const auto& newHeader=doc.root().find("segh")->data;check(std::equal(oldHeader.begin()+20,oldHeader.end(),newHeader.begin()+20),"Reserved Segment header changed");
    const auto state=doc.bytes();rejects([&]{doc.apply("Bad loop",[](auto& r){dm::setSegmentSettings(r,{6144,0,4000,3000,2});});});check(doc.bytes()==state,"Rejected loop changed document");
    doc.undo();check(doc.bytes()==old&&doc.segment().length==49152,"Undo cache stale");doc.redo();check(doc.segment().length==6144,"Redo cache stale");
    doc.apply("Tracks",[](auto& r){dm::addTrack(r,dm::TrackType::sequence,2);dm::addTrack(r,dm::TrackType::tempo,2);dm::addTrack(r,dm::TrackType::meter,2);dm::setTempoEvent(r,0,{}, {3072,90});dm::setMeterEvent(r,1,{}, {3072,3,8,3});});
    check(doc.segment().tracks.size()==7&&doc.segment().tempos.size()==2&&doc.segment().meters.size()==2,"Track or primary map enumeration wrong");
    check(doc.segment().tempoEvents.size()==3&&doc.segment().meterEvents.size()==3,"Secondary track events omitted");
    const auto* beforeChange=doc.segment().primaryTempoAt(3071);
    const auto* atChange=doc.segment().primaryTempoAt(3072);
    check(beforeChange&&beforeChange->track==0&&beforeChange->tempo.time==0&&beforeChange->tempo.bpm==120&&
          atChange&&atChange->track==0&&atChange->tempo.time==3072&&atChange->tempo.bpm==90,
          "Current Tempo did not select the effective marker of the primary track");

    auto nativeLoop=dm::newBlankSegment("Two loop clocks");
    dm::setSegmentSettings(nativeLoop,{48384,3072,3072,9984,1});
    auto* nativeHeader=nativeLoop.find("segh");
    nativeHeader->data.resize(65);nativeHeader->data[64]=0x5a;nativeHeader->padding=0x93;
    put32(nativeHeader->data,32,0x40000000);put32(nativeHeader->data,36,0x9876);
    put64(nativeHeader->data,56,127);
    project::Document loops(nativeLoop);
    const auto before=loops.bytes();
    loops.apply("Reverse Music Time",[](auto& r){dm::setSegmentLoop(r,{1727,1536,0,0,1,false});});
    const auto musicReversed=dm::inspectSegment(Chunk::parse(loops.bytes()));
    check(musicReversed.loopStart==1727&&musicReversed.loopEnd==1536&&musicReversed.start==3072&&
        musicReversed.repeats==1,"Reversed Music Time endpoints did not survive reload");
    const auto reversedMusicBytes=loops.bytes();
    rejects([&]{loops.apply("Past Segment End",[](auto& r){dm::setSegmentLoop(r,{1727,48385,0,0,1,false});});});
    check(loops.bytes()==reversedMusicBytes&&loops.undo()&&loops.bytes()==before,
        "Rejected loop or Undo did not preserve the preceding design state");
    loops.apply("Clock Time",[](auto& r){dm::setSegmentLoop(r,{3072,9984,30000001,50000000,1,true});});
    const auto active=loops.bytes();
    const auto clockView=dm::inspectSegment(Chunk::parse(active));
    check(clockView.clockLoop&&clockView.referenceStart==127&&clockView.referenceLoopStart==30000001&&
        clockView.playbackReferenceLength()==50000000&&clockView.start==3072&&clockView.loopStart==3072&&clockView.loopEnd==9984,
        "Clock Time activation lost a music-time value or native clock precision");
    const auto* stored=loops.root().find("segh");
    check(read32(stored->data,32)==0x40000002&&read32(stored->data,36)==0x9876&&stored->data[64]==0x5a&&stored->padding==0x93,
        "Clock Time edit rewrote an unknown flag, header extension or padding");
    loops.apply("Reverse Clock Time",[](auto& r){dm::setSegmentLoop(r,{3072,9984,50000000,30000000,1,true});});
    const auto reversed=dm::inspectSegment(Chunk::parse(loops.bytes()));
    check(reversed.reversedClockLoop()&&reversed.referenceLoopStart==50000000&&reversed.referenceLoopEnd==30000000&&
        !reversed.playbackReferenceLength(),"Reversed Clock Time endpoints should survive reload without setting the playback length");
    check(loops.undo()&&loops.bytes()==active,"Undo did not restore the ordered Clock Time endpoints");
    loops.apply("Music Time",[](auto& r){dm::setSegmentLoop(r,{3072,9984,30000001,50000000,UINT32_MAX,false});});
    const auto infinite=dm::inspectSegment(Chunk::parse(loops.bytes()));
    check(!infinite.clockLoop&&!infinite.playbackReferenceLength()&&infinite.repeats==UINT32_MAX&&
        infinite.referenceLoopStart==30000001&&infinite.referenceLoopEnd==50000000,"Music Time lost inactive clock bounds");
    check(loops.undo()&&loops.bytes()==active&&loops.undo()&&loops.bytes()==before,"Loop mode was not independently undoable");

    project::Document blank(dm::newBlankSegment("New Segment"),true);
    const auto baseline=blank.bytes();
    const auto& initial=blank.segment();
    check(initial.length==61440&&initial.tracks.size()==1&&initial.tracks.front().classId==dm::meterTrackClass
        &&initial.tracks.front().groups==1&&initial.meters.size()==1&&initial.meters[0].time==0
        &&initial.meters[0].beats==4&&initial.meters[0].denominator==4&&initial.meters[0].grids==4,
        "Blank Segment should have twenty measures and one 4/4 TimeSig Track");
    check(initial.notes.empty()&&initial.bands.empty()&&initial.tempos.empty(),"Blank Segment gained implicit authored material");
    check(!initial.primaryTempoAt(0),"The playback fallback must not appear as an editable Tempo marker");
    check(!blank.apply("Default length",[](auto& r){dm::setSegmentLength(r,{});}),
        "Confirming the default creation length should leave the document unchanged");
    blank.apply("Clocktime",[](auto& r){dm::setSegmentLength(r,{20,3751});});
    const auto reopened=Chunk::parse(blank.bytes());
    const auto& clockHeader=reopened.find("segh")->data;
    check(dm::inspectSegment(reopened).length==5762&&read64(clockHeader,24)==37510000&&read32(clockHeader,32)==1,
        "Clocktime creation lost its reference duration or nearest tick");
    const auto clockState=blank.bytes();
    const dm::SegmentLengthChoice zeroLength{20,0};
    const auto zeroPreview=dm::SegmentLengthModel(blank.segment()).preview(zeroLength);
    check(zeroPreview.ticks==0&&zeroPreview.milliseconds==0&&zeroPreview.measures==1,
        "Zero Clocktime should preview one reference measure");
    blank.apply("Zero Clocktime",[&](auto& r){dm::setSegmentLength(r,zeroLength);});
    project::Document zero(Chunk::parse(blank.bytes()));
    const auto& zeroSegment=zero.segment();
    check(zeroSegment.length==0&&zeroSegment.referenceLength==0&&zeroSegment.start==0&&
        zero.root().find("LIST","trkl")->encode()==reopened.find("LIST","trkl")->encode(),
        "Zero Clocktime should retain the TimeSig track and a zero reference length on reload");
    const dm::SegmentLengthModel zeroModel(zeroSegment);
    check(zeroModel.initial().milliseconds==0&&zeroModel.initial().measures==1&&
        !zero.apply("Keep zero Clocktime",[&](auto& r){dm::setSegmentLength(r,zeroModel.initial());}),
        "Confirming an existing zero Clocktime should leave the document unchanged");
    check(blank.undo()&&blank.bytes()==clockState,"Undo did not restore the positive Clocktime length");
    blank.apply("Set Start",[](auto& r){dm::setSegmentSettings(r,{5762,192});});
    check(read64(blank.root().find("segh")->data,24)==37510000,"Changing Start lost the Clocktime length");
    const auto withStart=blank.bytes();
    rejects([&]{blank.apply("Zero Clocktime with Start",[&](auto& r){dm::setSegmentLength(r,zeroLength);});});
    check(blank.bytes()==withStart,"Rejected zero Clocktime changed the Segment");
    blank.apply("Edit ticks",[](auto& r){dm::setSegmentSettings(r,{64512,192});});
    check(read64(blank.root().find("segh")->data,24)==0&&read32(blank.root().find("segh")->data,32)==0,
        "Editing the length in ticks retained a conflicting reference length");
    check(blank.undo()&&blank.undo()&&blank.bytes()==clockState,"Undo did not restore Clocktime length and start");
    blank.apply("Measures",[](auto& r){dm::setSegmentLength(r,{21,{}});});
    check(blank.segment().length==64512&&read64(blank.root().find("segh")->data,24)==0
        &&read32(blank.root().find("segh")->data,32)==0,"Measure-based length retained an active reference duration");
    check(blank.undo()&&blank.bytes()==clockState&&blank.undo()&&blank.bytes()==baseline,
        "Length changes did not undo to the original blank Segment");

    auto fixed=dm::newBlankSegment("6/8 Clocktime boundary");
    dm::setMeterEvent(fixed,0,0,{0,6,8,3});
    dm::setSegmentLength(fixed,{4,{}});
    const dm::SegmentLengthModel fixedLength(dm::inspectSegment(fixed));
    check(fixedLength.preview({4,{}}).milliseconds==6000,"6/8 four-bar duration was not six seconds");
    for(const auto [milliseconds,ticks,measures]:std::array{
        std::array{1499,2302,1},std::array{1500,2304,1},std::array{1501,2306,2}}){
        const dm::SegmentLengthChoice choice{4,static_cast<std::uint64_t>(milliseconds)};
        const auto preview=fixedLength.preview(choice);
        check(preview.ticks==ticks&&preview.measures==static_cast<std::uint32_t>(measures),
            "6/8 Clocktime preview did not round to the original tick or measure count");
        auto saved=fixed;
        dm::setSegmentLength(saved,choice);
        const auto view=dm::inspectSegment(Chunk::parse(saved.encode()));
        check(view.length==ticks&&view.referenceLength==static_cast<std::uint64_t>(milliseconds)*10000,
            "6/8 Clocktime save disagreed with the preview or lost its reference duration");
    }
    auto clockPartial=fixed;
    dm::setSegmentLength(clockPartial,{4,1501});
    const auto partialBytes=clockPartial.encode();
    dm::setSegmentStart(clockPartial,2305);
    check(dm::inspectSegment(clockPartial).playbackMusicStart()==2305,"An in-body Clocktime Start changed playback");
    dm::setSegmentStart(clockPartial,4607);
    const auto partialSaved=clockPartial.encode();
    auto expectedPartial=Chunk::parse(partialBytes);
    put32(expectedPartial.find("segh")->data,8,4607);
    check(partialSaved==expectedPartial.encode(),"Writing the last partial bar Start changed other Segment fields");
    const auto partialView=dm::inspectSegment(Chunk::parse(partialSaved));
    check(partialView.start==4607&&partialView.playbackMusicStart()==0,"Partial bar Start was lost or used outside playback");
    rejects([&]{dm::setSegmentStart(clockPartial,4608);});
    check(clockPartial.encode()==partialSaved,"Rejected Start changed the Clocktime Segment");

    auto exact=fixed;
    dm::setSegmentLength(exact,{4,1500});
    rejects([&]{dm::setSegmentStart(exact,2304);});
    auto musical=fixed;
    dm::setSegmentSettings(musical,{2306});
    rejects([&]{dm::setSegmentStart(musical,2306);});

    project::Document shortenedStart(dm::newBlankSegment("Retained Start"));
    shortenedStart.apply("Four bars",[](auto& r){dm::setSegmentLength(r,{4,{}});});
    shortenedStart.apply("Start in fourth bar",[](auto& r){dm::setSegmentStart(r,12287);});
    const auto fourBars=shortenedStart.bytes();
    shortenedStart.apply("Two bars",[](auto& r){dm::setSegmentLength(r,{2,{}});});
    const auto twoBars=shortenedStart.bytes();
    project::Document retainedStart(Chunk::parse(twoBars));
    check(retainedStart.segment().length==6144&&retainedStart.segment().start==12287&&
        retainedStart.segment().playbackMusicStart()==6144,"Shortening lost Start or left playback beyond the end");
    rejects([&]{retainedStart.apply("Increase retained Start",[](auto& r){dm::setSegmentStart(r,12288);});});
    check(retainedStart.bytes()==twoBars,"Rejected Start changed the shortened Segment");
    retainedStart.apply("Decrease retained Start",[](auto& r){dm::setSegmentStart(r,12286);});
    check(retainedStart.segment().start==12286&&retainedStart.undo()&&retainedStart.bytes()==twoBars,
        "Decreasing the retained Start should preserve its stored position and support Undo");
    check(shortenedStart.undo()&&shortenedStart.bytes()==fourBars,"Length Undo did not restore the four bars");

    auto song=dm::newSegment("Variable meter and tempo");
    const auto other=dm::addTrack(song,dm::TrackType::meter,2);
    put32(track(song,other).find("trkh")->data,16,0);
    dm::setMeterEvent(song,other,0,{0,7,4,4});
    dm::setMeterEvent(song,1,0,{0,3,8,5});
    dm::setMeterEvent(song,1,{}, {2304,5,8,4});
    dm::setTempoEvent(song,0,{}, {2304,60});
    dm::setSegmentSettings(song,{2500,153});
    project::Document existing(song);
    const dm::SegmentLengthModel length(existing.segment());
    check(existing.segment().meters.front().beats==7&&length.initial().measures==3,
        "Length ignored Group 1 or lost the partial bar");
    const auto measures=length.preview({4,{}});
    check(measures.ticks==6144&&measures.measures==4&&measures.milliseconds==6500,
        "Length preview ignored the selected meter or tempo changes");
    check(length.preview({4,2750}).ticks==3264&&length.preview({4,2751}).ticks==3265
        &&length.preview({4,2753}).ticks==3266,
        "Clocktime conversion did not round to the nearest tick through a tempo change");
    check(!existing.apply("Accept current", [&](auto& r){dm::setSegmentLength(r,length.initial());}),
        "Accepting the displayed length silently rounded a partial bar");
    const auto untouched=existing.bytes();
    existing.apply("Extend",[](auto& r){dm::setSegmentLength(r,{4,{}});});
    check(existing.segment().length==6144&&existing.segment().start==153,"Extending did not preserve Start");
    check(existing.undo()&&existing.bytes()==untouched,"Length Undo did not restore the partial measure");
    dm::setSegmentLength(song,{4,2751});
    auto& header=song.find("segh")->data;
    put64(header,24,27510007);
    put32(header,32,0x4001);
    header.push_back(0x87);
    const auto imported=song.encode();
    const dm::SegmentLengthModel importedLength(dm::inspectSegment(song));
    check(importedLength.initial().milliseconds==2752,"Imported reference duration was not projected in milliseconds");
    dm::setSegmentLength(song,importedLength.initial());
    check(song.encode()==imported,"Accepting the current Clocktime lost its sub-millisecond precision");
    dm::setSegmentStart(song,2417);
    auto expected=Chunk::parse(imported);
    put32(expected.find("segh")->data,8,2417);
    check(song.encode()==expected.encode(),"Start changed a field other than mtPlayStart");
    rejects([&]{dm::setSegmentLength(song,{2,{}});});
    rejects([&]{dm::setSegmentStart(song,4224);});
    check(song.encode()==expected.encode(),"An invalid Start or length changed the document");
    dm::setSegmentLength(song,{4,{}});
    check(read32(header,32)==0x4000&&read64(header,24)==0&&header.back()==0x87,"Changing length mode lost other flags or bytes");
    auto older=dm::newBlankSegment("Short header");
    older.find("segh")->data.resize(24);
    dm::setSegmentLength(older,{21,{}});
    check(older.find("segh")->data.size()==24,"A music-time edit expanded an older header unnecessarily");

    auto extra=dm::newBlankSegment("Extra bars");
    const auto emptyPart=dm::addTrack(extra,dm::TrackType::sequence);
    const auto runtime=track(extra,emptyPart).find("seqt")->data;
    dm::setSegmentLength(extra,{4,{}});
    const auto extraHeader=extra.find("segh")->data;
    const auto extraBase=extra.encode();
    dm::setSegmentLength(extra,{4,{},2});
    const auto extraSaved=Chunk::parse(extra.encode());
    const auto extraView=dm::inspectSegment(extraSaved);
    const auto extraParts=dm::inspectSequenceParts(extraSaved,extraView);
    check(extraParts.size()==1&&extraParts.front().extensionBars==2&&extraParts.front().pickupBars==0
        &&extraSaved.find("segh")->data==extraHeader&&track(extra,emptyPart).find("seqt")->data==runtime,
        "Extra bars changed playback data or failed to reload on an empty part");
    const auto extensionOnly=extra.encode();
    dm::setSegmentLength(extra,{4,{},std::nullopt,true});
    const auto pickupSaved=Chunk::parse(extra.encode());
    const auto pickupView=dm::inspectSegment(pickupSaved);
    const auto pickupParts=dm::inspectSequenceParts(pickupSaved,pickupView);
    check(pickupParts.size()==1&&pickupParts.front().extensionBars==2&&pickupParts.front().pickupBars==1
        &&pickupSaved.find("segh")->data==extraHeader&&track(extra,emptyPart).find("seqt")->data==runtime,
        "A pickup-only edit changed the extension or playback data");
    dm::setSequenceExtraBars(extra,emptyPart,0,{std::nullopt,false});
    check(extra.encode()==extensionOnly,"Turning off the pickup did not restore the earlier extension record");
    dm::setSegmentLength(extra,{4,{},0});
    check(extra.encode()==extraBase,"Removing Extra Bars left a design change behind");

    auto occupied=extra;
    const auto otherPart=dm::addSequencePart(occupied,1,1);
    dm::setSegmentLength(occupied,{4,{},2,true});
    music::Note pickup{-960,191,0,60,100};
    pickup.offset=-960;
    dm::insertNote(occupied,emptyPart,pickup);
    dm::insertNote(occupied,emptyPart,{0,191,0,59,100});
    dm::insertNote(occupied,emptyPart,{13056,191,0,59,100});
    const auto occupiedEvents=track(occupied,emptyPart).find("seqt")->data;
    dm::setSegmentLength(occupied,{4,{},0,false});
    auto reduced=Chunk::parse(occupied.encode());
    auto reducedView=dm::inspectSegment(reduced);
    auto reducedParts=dm::inspectSequenceParts(reduced,reducedView);
    check(reducedParts.size()==2&&reducedParts[0].track==emptyPart
        &&reducedParts[0].extensionBars==1&&reducedParts[0].pickupBars==1
        &&reducedParts[1].track==otherPart&&reducedParts[1].extensionBars==0&&reducedParts[1].pickupBars==0,
        "Reducing Extra Bars must keep occupied bars in the affected Part only");
    check(reduced.find("segh")->data==extraHeader&&track(reduced,emptyPart).find("seqt")->data==occupiedEvents,
        "Reducing Extra Bars changed Segment playback data");

    auto partial=extra;
    put32(partial.find("segh")->data,4,12288-192);
    dm::setSequenceExtraBars(partial,emptyPart,0,{3,{}});
    dm::insertNote(partial,emptyPart,{12288-192+3072-191,191,0,59,100});
    dm::setSequenceExtraBars(partial,emptyPart,0,{0,{}});
    check(dm::inspectSequenceParts(partial,dm::inspectSegment(partial)).front().extensionBars==1,
        "A note ending at the next extension boundary must fit in one bar even with a partial Segment end");

    Bytes originalPart(56,0);
    put32(originalPart,44,1);
    put32(originalPart,48,1);
    originalPart.back()=0xa7;
    track(extra,emptyPart).children.push_back(container("LIST","psql",{leaf("psqc",originalPart),leaf("keep",{0x43})}));
    dm::setSegmentLength(extra,{4,{},2});
    put32(originalPart,44,2);
    const auto* savedLayout=track(extra,emptyPart).find("LIST","psql");
    check(savedLayout->find("psqc")->data==originalPart&&savedLayout->find("keep")->data==Bytes{0x43}
        &&!track(extra,emptyPart).find("qExB"),"Original part extension changed opaque or pickup data");
    dm::setSequenceExtraBars(extra,emptyPart,0,{std::nullopt,false});
    put32(originalPart,48,0);
    check(track(extra,emptyPart).find("LIST","psql")->find("psqc")->data==originalPart,
        "Turning off the original pickup changed other part fields");
    const auto beforeInvalid=extra.encode();
    rejects([&]{dm::setSegmentLength(extra,{4,static_cast<std::uint64_t>(INT64_MAX),3});});
    check(extra.encode()==beforeInvalid,"Invalid length partly committed the extra bars");

    auto wholeLoop=dm::newBlankSegment("Reset loop");
    const auto oldLength=dm::inspectSegment(wholeLoop).length;
    dm::setSegmentLoop(wholeLoop,{0,oldLength,10000000,50000000,1,true});
    const auto beforeZero=wholeLoop.encode();
    rejects([&]{dm::setSegmentLength(wholeLoop,{20,0});});
    check(wholeLoop.encode()==beforeZero,"Zero Clocktime should not invalidate an active loop");
    dm::setSegmentLength(wholeLoop,{10,{}});
    auto shortened=dm::inspectSegment(wholeLoop);
    check(shortened.length==30720&&shortened.loopStart==0&&shortened.loopEnd==shortened.length&&
        shortened.referenceLoopStart==10000000&&shortened.referenceLoopEnd==50000000,
        "Shortening a full-length music loop did not move its end or preserved the wrong clock bounds");
    dm::setSegmentLength(wholeLoop,{21,{}});
    const auto extended=dm::inspectSegment(wholeLoop);
    check(extended.loopEnd==extended.length&&extended.length==64512,"Extending left a full-length loop at its old end");
    dm::setSegmentLoop(wholeLoop,{3072,6144,10000000,50000000,1,true});
    rejects([&]{dm::setSegmentLength(wholeLoop,{1,{}});});
}
void timelineMeterParity() {
    std::array<ProducerMeterRegion, 4> regions{{
        {0, 4, 4, 4, 0}, {3072, 6, 8, 3, 0}, {5376, 3, 8, 5, 0}, {6387, 5, 128, 64, 0}
    }};
    const music::MeterMap reference({{0, 4, 4, 4}, {3072, 6, 8, 3}, {5376, 3, 8, 5}, {6387, 5, 128, 64}});
    check(producer_meter_prepare(regions.data(), regions.size()), "C meter preparation failed");
    constexpr std::array pulses{
        std::pair{PRODUCER_METER_GRID, music::Pulse::grid},
        std::pair{PRODUCER_METER_BEAT, music::Pulse::beat},
        std::pair{PRODUCER_METER_MEASURE, music::Pulse::measure}
    };
    for (music::Tick tick = -4096; tick <= 9000; ++tick) {
        const auto position = producer_meter_position(regions.data(), regions.size(), tick);
        const auto oracle = reference.position(tick);
        check(position.measure == oracle.measure && position.beat == oracle.beat && position.tick_in_beat == oracle.tick,
              "C meter position differs from C++");
        check(position.beat_length == reference.beatLength(tick) &&
              position.measure_length == reference.measureLength(tick) && position.grid_length == reference.gridLength(tick),
              "C meter lengths differ from C++");
        for (const auto& [pulse, referencePulse] : pulses) {
            music::Tick boundary;
            check(producer_meter_boundary(regions.data(), regions.size(), tick, pulse, false, &boundary) &&
                  boundary == reference.boundaryAtOrBefore(tick, referencePulse), "C previous boundary differs from C++");
            check(producer_meter_boundary(regions.data(), regions.size(), tick, pulse, true, &boundary) &&
                  boundary == reference.boundaryAtOrAfter(tick, referencePulse), "C next boundary differs from C++");
        }
        for (const music::Tick grid : {0, 1, 3, 96, 192, 256, 384, 768}) {
            music::Tick snapped;
            check(producer_snap_fixed_grid(tick, grid, &snapped) && snapped == music::snapTime(tick, grid),
                  "C fixed snap differs from C++");
        }
    }
    music::Tick result;
    check(!producer_meter_boundary(regions.data(), regions.size(), INT64_MIN, PRODUCER_METER_MEASURE, false, &result),
          "C previous boundary accepted an overflowing tick");
    rejects([&]{reference.boundaryAtOrBefore(INT64_MIN, music::Pulse::measure);});
    check(!producer_snap_fixed_grid(INT64_MAX, 192, &result), "C fixed snap accepted an overflowing tick");
    rejects([]{music::snapTime(INT64_MAX, 192);});
    check(producer_snap_fixed_grid(INT64_MIN, 1, &result) && result == INT64_MIN, "C fixed snap lost the minimum tick");
}
void meters() {
    timelineMeterParity();
    const music::MeterMap map({{0,4,4,4},{3072,3,8,3},{5376,5,4,4}});
    check(map.position(3072).measure==2&&map.position(3456).beat==2&&map.beatLength(3072)==384&&map.gridLength(3072)==128,"3/8 map incorrect");
    check(map.position(5376).measure==4&&map.time({4,1,0})==5376,"Meter boundary incorrect");
    for(music::Tick t=-2000;t<15000;t+=13){const auto p=map.position(t);check(map.time(p)==t,"Musical position round-trip failed");}
    check(music::snapTime(-100,192)==-192&&music::snapTime(-95,192)==0&&music::snapTime(100,192)==192,"Signed snap wrong");
    check(music::snapTime(INT64_MIN,1)==INT64_MIN,"Minimum signed tick overflow");
    const music::MeterMap normal;
    const music::MeterMap uneven({{0,3,8,5},{1011,4,4,4}});
    check(uneven.boundaryAtOrBefore(229,music::Pulse::grid)==153&&
        uneven.boundaryAtOrBefore(230,music::Pulse::grid)==230&&
        uneven.boundaryAtOrBefore(1030,music::Pulse::beat)==1011,
        "Previous boundary lost nonuniform grid subdivisions or a meter change");
    check(uneven.gridPosition(229)==music::GridPosition{1,1,3,76}&&
        uneven.gridPosition(230)==music::GridPosition{1,1,4,0},"Grid position lost uneven subdivisions");
    for(music::Tick t=-1000;t<2700;++t)check(uneven.gridTime(uneven.gridPosition(t))==t,"Grid position round-trip failed");
    rejects([&]{(void)uneven.gridTime({1,1,2,77});});
    rejects([&]{(void)uneven.gridTime({1,3,5,0});});
    for(const auto tick:{INT64_MIN,INT64_MAX,INT64_MIN+1,INT64_MAX-1})check(normal.time(normal.position(tick))==tick,"64-bit position lost integer precision");
    for(const auto tick:{INT64_MIN,INT64_MAX})check(normal.gridTime(normal.gridPosition(tick))==tick,"64-bit grid position lost precision");
    rejects([&]{(void)normal.measureStart(INT64_MIN);});
    rejects([&]{(void)normal.time({INT64_MIN,1,0});});
    rejects([]{(void)music::TempoMap{}.ticks(1e308);});
    rejects([]{music::MeterMap bad({{0,3,3,4}});});

    auto root=dm::newBlankSegment("Timing cells");
    const auto sequence=dm::addTrack(root,dm::TrackType::sequence);
    const auto tempo=dm::addTrack(root,dm::TrackType::tempo,UINT32_MAX);
    const auto meter=dm::addTrack(root,dm::TrackType::meter);
    dm::setMeterEvent(root,meter,0,{0,5,8,5});
    dm::setMeterEvent(root,0,{}, {9216,6,8,3});
    dm::setTempoEvent(root,tempo,{}, {4608,96.5});
    dm::setTempoEvent(root,tempo,{}, {4908,120});
    const auto bytes=root.encode();
    auto colliding=root;
    check(dm::setTempoEvent(colliding,tempo,2,{4608,111.75})==2,"A moved Tempo lost its record identity");
    const auto collision=dm::inspectSegment(colliding);
    check(collision.tempoEvents.size()==3&&collision.tempoEvents[1].tempo.bpm==96.5&&collision.tempoEvents[2].tempo.bpm==111.75&&
        collision.primaryTempoAt(4608)->index==2&&music::TempoMap(collision.tempos).bpmAt(4608)==111.75,
        "Equal-tick Tempo records must retain their order and use the last record in playback");
    const auto restored=dm::inspectSegment(Chunk::parse(bytes));
    const auto axis=dm::trackMeter(restored,tempo);
    check(axis.position(4608).measure==2&&axis.position(4908).beat==3&&axis.position(4908).tick==300,
        "Two Tempo events lost their common beat or distinct ticks");
    const music::TempoMap clock(restored.tempos);
    check(clock.bpmAt(4907)==96.5&&clock.bpmAt(4908)==120&&clock.sample(4908,48000)==155658,
        "Playback used a beat cell instead of the exact Tempo tick");
    const auto roll=dm::trackMeter(restored,sequence);
    check(roll.measureStart(9216)==9216&&roll.measureLength(9216)==2304&&
        roll.boundaryAtOrAfter(9217,music::Pulse::grid)==9344,"Sequence did not follow the active 6/8 Grid");
    const auto own=dm::trackMeter(restored,meter);
    check(own.position(384).beat==2&&own.boundaryAtOrAfter(1,music::Pulse::grid)==76,
        "A later TimeSig Track was edited in another track's meter");

    dm::setSegmentSettings(root,{48384,4042});
    dm::setTrackGroups(root,meter,2);
    dm::setMeterEvent(root,meter,0,{0,3,4,3});
    dm::setMeterEvent(root,meter,{}, {9216,5,8,2});
    const auto unassigned=dm::addSequencePart(root,4,2);
    dm::setSegmentPropertyMeterGroup(root,2);
    dm::setExtendPrimaryTimeSignature(root,true);
    const auto groupTwo=dm::inspectSegment(Chunk::parse(root.encode()));
    check(groupTwo.propertyMeterGroup==2&&groupTwo.extendPrimaryTimeSignature&&groupTwo.start==4042&&
        groupTwo.meters.back().beats==6&&dm::segmentPropertyMeter(groupTwo).gridPosition(4042)==music::GridPosition{2,3,1,202}&&
        dm::SegmentLengthModel(groupTwo).initial().measures==25&&dm::trackMeter(groupTwo,unassigned).measureLength(9216)==3072,
        "Segment Properties and the Sequence/primary meters should be independent");
    dm::setSegmentPropertyMeterGroup(root,32);
    check(dm::inspectSegment(root).propertyMeterGroup==32,"Track Group 32 did not round trip");
    dm::setSegmentPropertyMeterGroup(root,1);
    dm::setExtendPrimaryTimeSignature(root,false);
    check(!root.find("LIST","sgdl")&&!dm::inspectSegment(root).extendPrimaryTimeSignature,
        "Default property meter settings should not leave an authored override");
    project::Document boundary(root);
    const auto untouched=boundary.bytes();
    check(boundary.apply("Insert a Time Signature",[](auto& edit){dm::changeMeterAtMeasure(edit,0,{}, {43776,4,4,4});})&&
        boundary.segment().length==49920&&boundary.segment().meters.back().time==43776,
        "A new primary TimeSig should preserve the Segment's twenty measures");
    check(boundary.undo()&&boundary.bytes()==untouched,"Undo should restore both meter and length");
    check(boundary.apply("Change the first Time Signature",[](auto& edit){dm::changeMeterAtMeasure(edit,0,0, {0,3,4,4});})&&
        boundary.segment().length==46080&&boundary.segment().meters.back().time==6912&&
        boundary.segment().meterEvents.back().meter.time==9216&&
        boundary.root().find("LIST","trkl")->children.at(sequence).encode()==track(root,sequence).encode(),
        "Changing the primary meter should preserve later measure numbers, Sequence records and independent TimeSig tracks");
    dm::setSegmentSettings(colliding,{48384});
    const auto band=dm::addTrack(colliding,dm::TrackType::bands);
    dm::setBandEvent(colliding,band,0,2304,2303,dm::bandAt(colliding,{band,0}));
    project::Document moved(colliding);
    const auto collisionBytes=moved.bytes();
    check(moved.apply("Move the second Time Signature",[](auto& edit){dm::changeMeterAtMeasure(edit,0,1,{0,6,8,3});})&&
        moved.segment().length==46080&&moved.segment().meters.size()==1&&moved.segment().meters.front().beats==6&&
        moved.segment().tempoEvents[1].tempo.time==3073&&moved.segment().tempoEvents[2].tempo.time==3074&&
        moved.segment().bands.front().logical==1152&&moved.segment().bands.front().physical==1151,
        "Replacing an occupied TimeSig should place Tempo and Bands on their new beats");
    check(moved.undo()&&moved.bytes()==collisionBytes,"TimeSig undo must restore the equal-tick records");
    auto raw=colliding;
    auto& meterBytes=track(raw,0).find("LIST","TIMS")->find("tims")->data;
    meterBytes.insert(meterBytes.begin()+12,{0,0,0,0,6,8,3,0});
    const project::Document normalized(raw);
    check(dm::inspectSegment(raw).meters.front().beats==6&&normalized.segment().meters.front().beats==6&&
        normalized.bytes().size()+8==raw.encode().size()&&normalized.segment().tempoEvents.size()==3,
        "Opening duplicate TimeSig records must keep the last signature and preserve all Tempo records");
}
void chords() {
    auto root=dm::newSegment("Grouped harmony");
    const auto meter=dm::addTrack(root,dm::TrackType::meter,2);
    dm::setMeterEvent(root,meter,0,{0,3,8,4});
    const auto first=dm::addTrack(root,dm::TrackType::chords);
    const auto second=dm::addTrack(root,dm::TrackType::chords,2);
    dm::setChordKey(root,second,{14,0x5ad});
    dm::ChordEvent event;
    event.time=450;
    dm::setChordEvent(root,first,{},event);
    dm::setChordEvent(root,second,{},event);
    auto view=dm::inspectSegment(root);
    check(view.chords.size()==2&&view.chords[0].events[0].time==0
        &&view.chords[1].events[0].time==384&&view.chords[1].events[0].beat==1,
        "Chord placement did not use its matching group meter");
    check(dm::segmentHarmony(view,385,2).key.root==14&&dm::segmentHarmony(view,385,2).changes.front().time==-1,
        "Group Chord key or timeline origin lost");

    auto& list=*track(root,second).find("LIST","cord");
    auto& bytes=list.find("crdb")->data;
    check(read32(bytes,0)==40&&read32(bytes,44)==1&&read32(bytes,48)==20
        &&read32(bytes,52)==0x91,"Native Chord and SubChord offsets wrong");
    bytes[8]=0x66; // Unused name bytes after the terminating NUL.
    bytes.insert(bytes.begin()+44,{0xaa,0xbb,0xcc,0xdd});
    put32(bytes,0,44);put32(bytes,52,24);
    bytes.insert(bytes.end(),{9,8,7,6,3,2,1}); // SubChord extension, then body trailer.
    list.find("crdb")->padding=0xe1;
    list.find("crdh")->data.push_back(0x76);list.find("crdh")->padding=0xc1;
    auto opaque=leaf("KEEP",{2,6,9});opaque.padding=0xf4;list.children.push_back(opaque);
    project::Document doc(Chunk::parse(root.encode()));
    const auto original=doc.bytes();
    const auto unchanged=doc.segment().chords[1].events[0];
    check(!doc.apply("No change",[&](auto& copy){dm::setChordEvent(copy,second,0,unchanged);}),
        "An unchanged Chord rewrote native padding or unused name bytes");
    auto hidden=unchanged;
    hidden.hiddenFromChordRhythm=true;
    check(doc.apply("Hide from Chord Rhythm",[&](auto& copy){dm::setChordEvent(copy,second,0,hidden);}),
        "Hiding a Chord did not create an undoable edit");
    auto hiddenRoot=Chunk::parse(doc.bytes());
    const auto hiddenView=dm::inspectSegment(hiddenRoot);
    check(!hiddenView.chords[0].events[0].hiddenFromChordRhythm
        &&hiddenView.chords[1].events[0].hiddenFromChordRhythm
        &&track(hiddenRoot,second).find("LIST","cord")->find("crdb")->encode()==list.find("crdb")->encode(),
        "The hidden state changed the other Track or the native Chord record");
    const auto chordClip=dm::copyChordRange(hiddenRoot,second,384,768);
    check(chordClip.events.size()==1&&chordClip.events.front().offset==0&&chordClip.events.front().hidden,
        "Chord clipboard lost the selected beat or its rhythm flag");
    auto paste=hiddenRoot;
    dm::pasteChordRange(paste,second,chordClip,1152,1536);
    const auto pastedChords=dm::inspectSegment(paste).chords[1].events;
    check(pastedChords.size()==2&&pastedChords.back().time==1152&&pastedChords.back().measure==1
        &&pastedChords.back().beat==0&&pastedChords.back().hiddenFromChordRhythm,
        "Pasted Chord lost the target group's beat or rhythm flag");
    auto expectedChord=chordClip.events.front().body;
    put32(expectedChord.data,36,1152);
    put16(expectedChord.data,40,1);
    expectedChord.data[42]=0;
    const auto& children=track(paste,second).find("LIST","cord")->children;
    const auto pastedBody=std::find_if(children.begin(),children.end(),[](const auto& child){
        return child.id=="crdb"&&read32(child.data,36)==1152;
    });
    check(pastedBody!=children.end()&&pastedBody->encode()==expectedChord.encode(),
        "Pasting a Chord discarded native record extensions");
    const auto pasteBytes=paste.encode();
    dm::pasteChordRange(paste,second,chordClip,384,768);
    dm::pasteChordRange(paste,second,chordClip,577,961);
    check(paste.encode()==pasteBytes,"Merge changed an occupied beat or a beat before the target range");
    check(doc.undo()&&doc.bytes()==original,"Undo did not remove the hidden state byte for byte");
    doc.apply("Level 2",[&](auto& copy){
        auto sub=unchanged.harmony.subChords[0];sub.root=7;sub.chord=0x89;
        dm::setChordLevel(copy,second,0,1,sub);
        dm::setChordKey(copy,second,{7,0xab5});
    });
    const auto& split=doc.segment().chords[1].events[0].harmony;
    check(split.subChords.size()==2&&split.subChords[0].levels==13&&split.subChords[1].levels==2
        &&split.subChords[0].root==0&&split.subChords[1].root==7,"Editing a shared Level changed its siblings");
    auto amended=Chunk::parse(doc.bytes());
    const auto& saved=*track(amended,second).find("LIST","cord");
    const auto& body=*saved.find("crdb");
    check(body.padding==0xe1&&body.data[8]==0x66&&body.data[44]==0xaa
        &&body.data[76]==9&&body.data[100]==9&&body.data[body.data.size()-3]==3,
        "Split lost source record extensions or body padding");
    check(saved.find("crdh")->data.back()==0x76&&saved.find("crdh")->padding==0xc1
        &&saved.find("KEEP")->encode()==opaque.encode(),"Chord edit changed other chunks");
    check(doc.undo()&&doc.bytes()==original&&doc.redo(),"Chord editing did not undo and redo");

    dm::ChordEvent later;later.time=900;
    dm::setChordEvent(amended,second,{},later);
    dm::setChordEvent(amended,second,0,hidden);
    auto moved=hidden;moved.time=1549;moved.name="123456789abcde🎹";
    check(dm::setChordEvent(amended,second,0,moved)==1,"Moving Chord lost its new selection index");
    view=dm::inspectSegment(Chunk::parse(amended.encode()));
    const auto& after=view.chords[1].events[1];
    check(after.name==moved.name&&after.time==1536&&after.measure==1&&after.beat==1,
        "Moved Chord timing or UTF-16 name did not round-trip");
    check(after.hiddenFromChordRhythm&&!view.chords[1].events[0].hiddenFromChordRhythm,
        "Moving a hidden Chord left the hidden state at its previous time");
    const auto before=amended.encode();
    rejects([&]{moved.time=800;dm::setChordEvent(amended,second,1,moved);});
    rejects([&]{moved.time=1536;moved.name+="X";dm::setChordEvent(amended,second,1,moved);});
    check(amended.encode()==before,"A rejected Chord edit changed the document");
    dm::deleteChordEvent(amended,second,1);dm::deleteChordEvent(amended,second,0);
    check(dm::inspectSegment(amended).chords[1].events.empty(),"Deleting the last Chord removed its Track");
    check(track(amended,second).find("LIST","cord")->find("KEEP")->encode()==opaque.encode()
        &&!track(amended,second).find("LIST","cord")->find("crrh"),
        "Deleting Chords changed a sibling chunk");

    auto linked=dm::newSegment("Pattern chord pitches");
    const auto harmonyTrack=dm::addTrack(linked,dm::TrackType::chords);
    const auto patternTrack=dm::addTrack(linked,dm::TrackType::patterns);
    dm::setChordEvent(linked,harmonyTrack,{},{});
    auto& embedded=dm::patternTrackAt(linked,patternTrack);
    dm::setStylePartPlayMode(embedded,0,dm::stylePlayChordScale);
    dm::insertStyleNote(embedded,0,{0,191,4,0,0x6000});
    const auto peer=dm::linkEmbeddedPatternPart(embedded,0,4);
    auto peerRef=dm::inspectStyle(embedded).patterns.front().parts.at(peer);
    peerRef.subChordLevel=1;
    dm::changeStylePartRef(embedded,0,peer,peerRef);
    const auto beforeRootChange=dm::inspectSegment(linked);
    auto changedSub=beforeRootChange.chords.front().events.front().harmony.subChords.front();
    changedSub.root=changedSub.scaleRoot=1;
    dm::setChordLevel(linked,harmonyTrack,0,0,changedSub);
    const auto changedHarmony=dm::segmentHarmony(dm::inspectSegment(linked),0);
    const auto functionality=dm::inspectStyle(dm::patternTrackAt(linked,patternTrack));
    check(dm::styleNotePitch(functionality.parts.front(),functionality.parts.front().notes.front(),0,changedHarmony)==73,
        "An embedded Pattern note did not follow the edited Chord");
    dm::preserveEmbeddedPatternPitches(linked,beforeRootChange,harmonyTrack);
    const auto preserved=dm::inspectStyle(dm::patternTrackAt(linked,patternTrack));
    const auto& refs=preserved.patterns.front().parts;
    check(refs.size()==2&&refs[0].part!=refs[1].part,"Incompatible Chord Levels retained a shared note value");
    for(const auto& ref:refs){
        const auto& part=preserved.parts.at(ref.part);
        check(part.notes.size()==1&&part.notes.front().variations==4&&part.notes.front().duration==191&&
            dm::styleNotePitch(part,part.notes.front(),ref.subChordLevel,changedHarmony)==72,
            "Keep MIDI Notes changed a linked Part's pitch, length or Variation");
    }
}
void commands(){
    auto root=dm::newSegment("Grouped Commands");
    const auto meter=dm::addTrack(root,dm::TrackType::meter,2);
    dm::setMeterEvent(root,meter,0,{0,3,8,4});
    const auto first=dm::addTrack(root,dm::TrackType::commands);
    const auto group=dm::addTrack(root,dm::TrackType::commands,2);
    dm::setCommandEvent(root,first,{}, {401,0,0,dm::StyleCommand::intro,90,0,2});
    dm::setCommandEvent(root,group,{}, {401,0,0,dm::StyleCommand::fill,72,4,2});
    dm::setCommandEvent(root,group,{}, {820,0,0,dm::StyleCommand::groove,32,0,4});
    check(dm::inspectCommands(root,1).front().time==0&&dm::inspectCommands(root,2).front().time==384,
        "Command placement ignored its track groups");
    auto& item=track(root,group);
    auto& raw=item.find("cmnd")->data;
    raw.insert(raw.begin()+16,{1,2,3,4});raw.insert(raw.end(),{5,6,7,8});
    put32(raw,0,16);put32(raw,4,static_cast<std::uint32_t>(-32));
    put16(raw,8,37);raw[10]=21;raw[14]=0xe4;
    item.find("trkh")->data.push_back(0x6a);item.find("trkh")->padding=0xa1;
    auto opaque=leaf("orig",{0x54,0x82,0xf1});opaque.padding=0xb7;item.children.push_back(opaque);
    project::Document doc(Chunk::parse(root.encode()));
    const auto before=doc.bytes();
    auto event=doc.segment().commands[1].events[0];
    check(event.time==-32&&event.measure==37&&event.beat==21&&event.repeat==0xe4,
        "Imported coordinates or repeat mode were normalized");
    event.groove=60;
    doc.apply("Edit Groove",[&](auto& copy){check(dm::setCommandEvent(copy,group,0,event)==0,"Field edit reordered Command");});
    auto expected=root;
    track(expected,group).find("cmnd")->data[12]=60;
    check(doc.bytes()==expected.encode(),"A Groove field edit altered extension data or imported coordinates");

    event.time=1200;
    doc.apply("Move Command",[&](auto& copy){check(dm::setCommandEvent(copy,group,0,event)==1,"Command selection did not follow move");});
    auto moved=Chunk::parse(doc.bytes());
    const auto& newRaw=track(moved,group).find("cmnd")->data;
    const auto events=dm::inspectCommands(moved,2);
    check(events[0].time==768&&events[1].time==1152&&events[1].measure==1&&events[1].beat==0&&events[1].repeat==0xe4
        &&newRaw[20+12]==1&&newRaw.back()==4,"Moving did not keep the opaque record bytes attached");
    const auto saved=doc.bytes();
    rejects([&]{doc.apply("Collision",[&](auto& copy){dm::setCommandEvent(copy,group,1,{819});});});
    event.repeat=0xe5;
    rejects([&]{doc.apply("Unknown repeat",[&](auto& copy){dm::setCommandEvent(copy,group,1,event);});});
    check(doc.bytes()==saved,"A rejected edit changed Command data");
    doc.apply("Delete Command",[&](auto& copy){dm::deleteCommandEvent(copy,group,1);});
    check(doc.segment().commands[1].events.size()==1&&doc.undo()&&doc.bytes()==saved
        &&doc.undo()&&doc.undo()&&doc.bytes()==before&&doc.redo()&&doc.redo()&&doc.bytes()==saved,
        "Command deletion or history did not preserve the native records");

    auto malformed=Chunk::parse(before);
    put32(track(malformed,group).find("cmnd")->data,0,UINT32_MAX);
    const project::Document preserved(malformed);
    check(!preserved.segment().commands[1].issue.empty()&&preserved.bytes()==malformed.encode()
        &&dm::inspectCommands(malformed,1).size()==1,"Malformed Command prevented other group data from loading");
    rejects([&]{dm::setCommandEvent(malformed,group,{}, {0});});
}
void cues(){
    auto root=dm::newSegment("Cue Tracks");
    const auto marker=dm::addTrack(root,dm::TrackType::markers);
    const auto lyric=dm::addTrack(root,dm::TrackType::lyrics,2);
    check(!track(root,lyric).find("LIST","lyrt"),"Empty Lyric track did not omit its payload");
    dm::setMarkerEvent(root,marker,{}, {768,dm::MarkerKind::play});
    dm::setMarkerEvent(root,marker,{}, {768,dm::MarkerKind::enter});
    dm::setLyricEvent(root,lyric,{}, {791,1536,8,"歌詞 Ω 🎹"});
    auto& owner=track(root,marker);
    auto& payload=*owner.find("LIST","MARK");
    auto& play=payload.find("play")->data;
    put32(play,0,8);play.insert(play.end(),{9,8,7,6});
    payload.children.push_back(leaf("keep",{0xaa}));payload.children.back().padding=0xa5;
    owner.children.push_back(payload);
    auto& entry=track(root,lyric).find("LIST","lyrt")->find("LIST","lyrl")->children.front();
    entry.find("lyrh")->data.push_back(0x67);entry.find("lyrh")->padding=0x92;
    entry.find("lyrn")->data.insert(entry.find("lyrn")->data.end(),{0,0,9,0});
    entry.children.push_back(leaf("meta",{3}));entry.children.back().padding=0x81;
    project::Document doc(Chunk::parse(root.encode()));
    const auto before=doc.bytes();
    check(doc.segment().markers[0].events.size()==2&&doc.segment().lyrics[0].events[0].text=="歌詞 Ω 🎹"
        &&dm::markerTimes(doc.segment(),dm::MarkerKind::play)==std::vector<music::Tick>{768}
        &&dm::markerTimes(doc.segment(),dm::MarkerKind::play,2).empty(),
        "Duplicate MARK, Unicode Lyric, or group filtering did not load");
    doc.apply("Move and edit",[&](auto& copy){
        check(dm::setMarkerEvent(copy,marker,0,{1199,dm::MarkerKind::play})==1,"Marker selection did not follow its move");
        dm::setLyricEvent(copy,lyric,0,{812,1536,8,"次の行 Ω"});
    });
    auto reloaded=Chunk::parse(doc.bytes());
    const auto& changed=track(reloaded,marker).children;
    check(changed[2].encode()==changed[3].encode()
        &&changed[2].find("play")->data[8]==9&&changed[2].find("keep")->padding==0xa5,
        "Marker edit did not preserve the duplicated payload or extended records");
    const auto& newEntry=track(reloaded,lyric).find("LIST","lyrt")->find("LIST","lyrl")->children.front();
    check(newEntry.find("lyrh")->data[16]==0x67&&newEntry.find("lyrh")->padding==0x92
        &&newEntry.find("lyrn")->data[newEntry.find("lyrn")->data.size()-2]==9&&newEntry.find("meta")->padding==0x81,
        "Lyric edit lost the header extension, text tail, or sibling");
    const auto view=dm::inspectSegment(reloaded);
    check(view.lyrics[0].events[0].time==812&&view.lyrics[0].events[0].logical==1536
        &&view.lyrics[0].events[0].timing==8&&view.lyrics[0].events[0].text=="次の行 Ω","Lyric clocks or text changed on reload");
    const auto after=doc.bytes();
    rejects([&]{doc.apply("Truncate",[&](auto& copy){dm::setMarkerEvent(copy,marker,1,{1200,dm::MarkerKind::enter});});});
    rejects([&]{doc.apply("Bad text",[&](auto& copy){dm::setLyricEvent(copy,lyric,0,{812,1536,16,std::string("a\0b",3)});});});
    check(doc.bytes()==after,"A rejected cue edit modified bytes");
    doc.apply("Delete cues",[&](auto& copy){dm::deleteMarkerEvent(copy,marker,0);dm::deleteLyricEvent(copy,lyric,0);});
    check(doc.segment().lyrics[0].events.empty()&&doc.segment().markers[0].events.size()==1
        &&doc.undo()&&doc.bytes()==after&&doc.undo()&&doc.bytes()==before&&doc.redo()&&doc.bytes()==after,
        "Cue deletion or history did not preserve the other events");
    track(reloaded,marker).children.back().find("play")->data[8]=0;
    const project::Document malformed(reloaded);
    check(!malformed.segment().markers[0].issue.empty()&&malformed.bytes()==reloaded.encode(),
        "Inconsistent duplicate MARK was silently interpreted or lost");

    project::Document bulk(Chunk::parse(before));
    const auto paintRange=[&](bool add){
        return bulk.apply(add?"Mark Range":"Unmark Range",[&](auto& copy){
            dm::setMarkerRange(copy,marker,dm::MarkerKind::play,768,1536,music::Pulse::grid,add);
        });
    };
    check(paintRange(true)&&!paintRange(true)
        &&dm::markerTimes(bulk.segment(),dm::MarkerKind::play)==std::vector<music::Tick>{768,960,1152,1344}
        &&dm::markerTimes(bulk.segment(),dm::MarkerKind::enter)==std::vector<music::Tick>{768},
        "Mark Range duplicated an existing tick, crossed its end, or changed the other lane");
    const auto marked=bulk.bytes();
    const auto markedRoot=Chunk::parse(marked);
    const auto& markedTrack=markedRoot.find("LIST","trkl")->children.at(marker);
    const auto& markedPlay=markedTrack.find("LIST","MARK")->find("play")->data;
    check(markedPlay[8]==9&&markedPlay[16]==0
        &&markedTrack.children[2].encode()==markedTrack.children[3].encode(),
        "Mark Range lost an imported extension or did not update the duplicate payload");
    check(paintRange(false)&&dm::markerTimes(bulk.segment(),dm::MarkerKind::play).empty()
        &&bulk.undo()&&bulk.bytes()==marked&&bulk.undo()&&bulk.bytes()==before,
        "Marker range edit was not an atomic document change");

    auto paste=Chunk::parse(before);
    constexpr auto playKind=dm::MarkerKind::play,enterKind=dm::MarkerKind::enter;
    const std::array<dm::MarkerEvent,3> clipboard{{{0,playKind},{0,enterKind},{0,playKind}}};
    check(dm::pasteMarkerRange(paste,marker,clipboard,768,192,96,false)==std::vector<std::size_t>{0,1}
        &&paste.encode()==before,"Marker Merge duplicated a kind or rewrote existing records");
    for(const auto kind:{playKind,enterKind})
        for(const music::Tick tick:{671,672,863,864})
            dm::setMarkerEvent(paste,marker,{}, {tick,kind});
    const auto populated=paste.encode();
    const std::array<dm::MarkerEvent,2> invalid{{{100,playKind},{192,enterKind}}};
    rejects([&]{dm::pasteMarkerRange(paste,marker,invalid,768,192,96,true);});
    check(paste.encode()==populated,"A rejected Marker paste modified data");
    check(dm::pasteMarkerRange(paste,marker,clipboard,768,192,96,true)==std::vector<std::size_t>{2,3},
        "Marker Overwrite selected the wrong events");
    const auto pasted=dm::inspectSegment(paste);
    for(const auto kind:{playKind,enterKind})
        check(dm::markerTimes(pasted,kind)==std::vector<music::Tick>{671,768,864},
            "Marker Overwrite did not shift both deletion endpoints by half a Grid");
}
void mutes() {
    auto root=dm::newSegment("Mute Tracks");
    dm::setSegmentSettings(root,{3072});
    const auto mute=dm::addTrack(root,dm::TrackType::mutes,2);
    const auto& header=*track(root,mute).find("trkh");
    check(read32(header.data,0)==dm::muteTrackClass&&read32(header.data,20)==2
        &&std::string(header.data.begin()+24,header.data.begin()+28)=="mute"
        &&read32(track(root,mute).find("trkx")->data,0)==8&&!track(root,mute).find("mute"),
        "Mute Track identity, Groups, flags, or empty representation changed");
    dm::setMuteInterval(root,mute,16,768,1536,music::mutedChannel);
    check(dm::inspectSegment(root).mutes[0].events==std::vector<dm::MuteEvent>{{768,16,music::mutedChannel},{1536,16,16}},
        "A beat did not write the mute and restore clocks");
    dm::setMuteInterval(root,mute,16,1536,2304,music::mutedChannel);
    dm::setMuteInterval(root,mute,16,768,1536,16);
    check(dm::inspectSegment(root).mutes[0].events==std::vector<dm::MuteEvent>{{1536,16,music::mutedChannel},{2304,16,16}},
        "Adjacent beats did not merge and split cleanly");
    dm::setMuteInterval(root,mute,20,0,3072,0);
    auto& owner=track(root,mute);
    const auto original=owner.find("mute")->data;
    Bytes extended(4);put32(extended,0,16);
    for(std::size_t at=4;at<original.size();at+=12){
        extended.insert(extended.end(),original.begin()+at,original.begin()+at+12);
        extended.insert(extended.end(),{0xde,0xad,0xbe,static_cast<std::uint8_t>(at)});
    }
    owner.find("mute")->data=extended;
    owner.children.push_back(leaf("keep",{7}));owner.children.back().padding=0x91;
    const std::array adjacent{std::pair<music::Tick,music::Tick>{768,1536},std::pair<music::Tick,music::Tick>{1536,2304}};
    project::Document adjacentEdit(root);
    const auto adjacentBefore=adjacentEdit.bytes();
    adjacentEdit.apply("Toggle Mute Beats",[&](auto& copy){dm::toggleMuteBeats(copy,mute,16,adjacent);});
    const auto& adjacentData=adjacentEdit.root().find("LIST","trkl")->children.at(mute).find("mute")->data;
    check(readSigned32(adjacentData,4)==768&&read32(adjacentData,12)==music::mutedChannel&&
          readSigned32(adjacentData,20)==1536&&read32(adjacentData,28)==16&&adjacentData[35]==4,
          "Adjacent beat toggles lost the shared boundary or its original extension");
    const auto adjacentAfter=adjacentEdit.bytes();
    check(adjacentEdit.undo()&&adjacentEdit.bytes()==adjacentBefore&&adjacentEdit.redo()&&adjacentEdit.bytes()==adjacentAfter,
          "Two beat toggles were not one reversible change");
    auto reversed=root;
    const std::array reverseOrder{adjacent.back(),adjacent.front()};
    dm::toggleMuteBeats(reversed,mute,16,reverseOrder);
    check(reversed.encode()==adjacentAfter,"Dragging across adjacent beats in reverse changed the result");
    auto rejected=root;
    const std::array invalidSecond{adjacent.front(),std::pair<music::Tick,music::Tick>{3072,3840}};
    rejects([&]{dm::toggleMuteBeats(rejected,mute,16,invalidSecond);});
    check(rejected.encode()==adjacentBefore,"An invalid second beat partially changed the first beat");
    project::Document document(root);
    const auto before=document.bytes();
    document.apply("Move remap",[&](auto& copy){dm::setMuteEvent(copy,mute,2,{384,20,2});});
    auto saved=Chunk::parse(document.bytes());
    const auto after=document.bytes();
    const auto& data=track(saved,mute).find("mute")->data;
    check(read32(data,0)==16&&readSigned32(data,36)==384&&read32(data,44)==2&&data[51]==28
        &&track(saved,mute).find("keep")->padding==0x91,"Mute edit changed its extension, sibling, or padding");
    const music::ChannelRouting routing(dm::muteRoutes(document.segment()));
    check(routing.at(20,1,384)==20&&routing.at(20,2,383)==20&&routing.at(20,2,384)==2
        &&routing.at(20,2,3072)==20&&routing.at(16,2,1536)==music::mutedChannel,
        "Mute timeline did not resolve by PChannel, group, and time");
    auto overlapping=music::ChannelRouting({{-1,16,20},{0,16,21,3},{0,16,24,3},
        {0,16,music::mutedChannel,1},{0,16,23,4},{0,16,music::mutedChannel,0},{0,17,33,4},{1,16,16}});
    const auto retained=overlapping;
    overlapping={};
    check(overlapping.empty()&&!retained.empty()&&retained.lookup(16,1,-1)==20u&&
        retained.lookup(16,1,0)==music::mutedChannel&&retained.lookup(16,2,0)==24u&&
        retained.lookup(16,3,0)==music::mutedChannel&&retained.lookup(16,5,0)==23u&&
        retained.lookup(16,1,1)==16u&&!retained.lookup(16,8,0)&&!retained.lookup(16,0,0)&&
        !retained.lookup(16,1,-2)&&retained.lookup(17,4,0)==33u,
        "Mute lookup lost authored order across overlapping groups or confused no change with a mute or self route");
    rejects([&]{document.apply("Duplicate",[&](auto& copy){dm::setMuteEvent(copy,mute,{}, {384,20,0});});});
    rejects([&]{document.apply("Reserved",[&](auto& copy){dm::setMuteEvent(copy,mute,{}, {10,0xfffffffc,0});});});
    rejects([&]{document.apply("Mixed beat",[&](auto& copy){dm::setMuteInterval(copy,mute,20,0,768,music::mutedChannel);});});
    check(document.bytes()==after,"Rejected Mute edit changed the document");
    document.apply("Delete Mute",[&](auto& copy){dm::deleteMuteEvent(copy,mute,2);});
    check(document.segment().mutes[0].events.size()==3&&document.undo()&&document.bytes()==after
        &&document.undo()&&document.bytes()==before&&document.redo()&&document.bytes()==after,"Mute delete or history failed");

    project::Document rows(Chunk::parse(after));
    const std::array<std::uint32_t,3> channels{0,1,16};
    check(rows.apply("Add/Remove Mute PChannels",[&](auto& copy){dm::setMuteChannels(copy,mute,channels);})
        &&rows.segment().mutes.front().channels==std::vector<std::uint32_t>{0,1,16}
        &&rows.root().find("LIST","trkl")->children.at(mute).find("mute")->data==data,
        "Changing the PChannel list changed the route records");
    const auto withChannels=rows.bytes();
    rows.apply("Mute PChannel",[&](auto& copy){dm::changeMuteChannel(copy,mute,16,dm::MuteChannelAction::mute);});
    check(rows.segment().mutes[0].events==std::vector<dm::MuteEvent>{{0,16,music::mutedChannel},{3072,16,16},
            {384,20,2},{3072,20,20}},"Whole-channel Mute left old beat changes or replaced another channel");
    rows.apply("Unmute PChannel",[&](auto& copy){dm::changeMuteChannel(copy,mute,16,dm::MuteChannelAction::unmute);});
    check(rows.segment().mutes[0].events.front()==dm::MuteEvent{3072,16,16},"Unmute did not release the row");
    rows.apply("Clear PChannel",[&](auto& copy){dm::changeMuteChannel(copy,mute,16,dm::MuteChannelAction::clear);});
    check(rows.segment().mutes[0].events==std::vector<dm::MuteEvent>{{384,20,2},{3072,20,20}}
        &&rows.undo()&&rows.undo()&&rows.undo()&&rows.bytes()==withChannels,"Whole-channel actions changed unrelated events or history");

    auto opaqueLayout=Chunk::parse(withChannels);
    track(opaqueLayout,mute).find("mutu")->data={7,9,0x82};
    project::Document opaqueMute(opaqueLayout);
    check(!opaqueMute.segment().mutes[0].channelIssue.empty()&&opaqueMute.segment().mutes[0].issue.empty()
        &&dm::muteRoutes(opaqueMute.segment()).size()==4,"Unknown PChannel layout suppressed valid audio routes");
    rejects([&]{opaqueMute.apply("Replace opaque list",[&](auto& copy){dm::setMuteChannels(copy,mute,channels);});});
    check(opaqueMute.bytes()==opaqueLayout.encode(),"Unknown Mute PChannel bytes were overwritten");
    put32(track(saved,mute).find("mute")->data,0,13);
    const project::Document malformed(saved);
    check(!malformed.segment().mutes[0].issue.empty()&&malformed.bytes()==saved.encode(),"Malformed Mute payload was discarded");
}
void parameters() {
    auto root=dm::newSegment("Parameter Control");
    dm::setSegmentSettings(root,{3072});
    const auto index=dm::addTrack(root,dm::TrackType::parameters,2);
    auto native=root;
    const music::InstrumentParameter reverb{{1,2,3},303169536,0,"Reverb.Mix"};
    const auto nativeAddress=dm::addInstrumentParameter(native,index,reverb);
    const music::ParameterCurve point{256,256,.312345f,.312345f,music::ParameterShape::jump};
    dm::setParamCurve(native,nativeAddress,{},point);
    const auto nativeBytes=native.encode();
    const auto nativeRestored=Chunk::parse(nativeBytes);
    const auto restoredPlayback=dm::parameterPlayback(nativeRestored,dm::inspectSegment(nativeRestored));
    check(restoredPlayback.instruments.size()==1&&restoredPlayback.instruments.front().parameter==reverb&&
        restoredPlayback.instruments.front().curves==std::vector<music::ParameterCurve>{point}&&restoredPlayback.notices.empty(),
        "A named VST3 parameter or normalized value did not survive Segment reload");
    auto otherName=reverb;
    otherName.name="Wrong target";
    rejects([&]{dm::addInstrumentParameter(native,index,otherName);});
    rejects([&]{dm::setParamCurve(native,nativeAddress,{}, {0,768,0,2});});
    check(native.encode()==nativeBytes,"Rejected instrument lane edits changed the Segment bytes");
    project::Document recorded(native);
    const std::array take{music::ParameterCurve{768,832,.71517f,.21987f,music::ParameterShape::linear}};
    const std::array<std::size_t,1> replaced{0};
    check(recorded.apply("Record HALion Knob",[&](auto& candidate){
        dm::applyInstrumentParameterTake(candidate,nativeAddress,take,replaced);
    }),"The automation take was not applied");
    const auto recordedPlayback=dm::parameterPlayback(recorded.root(),recorded.segment());
    check(recordedPlayback.instruments.front().curves==std::vector<music::ParameterCurve>(take.begin(),take.end())&&
        recorded.undo()&&recorded.bytes()==nativeBytes,"The automation take did not round-trip in one undo");
    const auto& header=*track(root,index).find("trkh");
    check(readGuid(header.data,0)==dm::paramTrackIdentity&&read32(header.data,20)==2
        &&std::string(header.data.begin()+28,header.data.begin()+32)=="prmt"
        &&read32(track(root,index).find("trkx")->data,0)==0x38,"Param Track header is not native");
    const auto address=dm::addVelocityTarget(root,index,16);
    const auto first=root.encode();
    check(dm::addVelocityTarget(root,index,16)==address&&root.encode()==first,"Adding the same target duplicated it");
    const auto& graph=*root.find("RIFF","DMAP")->find("RIFF","DMTG");
    const auto tools=dm::inspectToolGraph(graph);
    check(tools.size()==1&&tools[0].classId==dm::velocityToolClass&&tools[0].channels==std::vector<std::uint32_t>{16},
        "Param target has no matching embedded AudioPath Tool");
    auto withStages=root;
    auto segmentGraph=dm::newToolGraph();
    dm::appendVelocityTool(segmentGraph,{16});
    dm::appendVelocityTool(segmentGraph,{17});
    dm::appendVelocityTool(segmentGraph,{16});
    dm::setEmbeddedToolGraph(withStages,segmentGraph);
    const auto selected=dm::addVelocityParameter(withStages,index,dm::paramSegmentTool,2,16);
    const auto view=dm::inspectSegment(withStages);
    check(view.parameters.front().objects.at(selected.object).target.index==1,
        "Parameter Control did not bind to the selected matching instance");
    const auto staged=withStages.encode();
    rejects([&]{dm::addVelocityParameter(withStages,index,dm::paramSegmentTool,1,16);});
    check(dm::addVelocityParameter(withStages,index,dm::paramSegmentTool,2,16)==selected&&withStages.encode()==staged,
        "Invalid or repeated stage selection changed the Segment");
    dm::setParamCurve(withStages,selected,{}, {0,768,.25f,.25f});
    auto selectedPlayback=dm::parameterPlayback(withStages,dm::inspectSegment(withStages));
    check(selectedPlayback.tools.at(2).envelopes.size()==1&&selectedPlayback.tools.at(0).envelopes.empty(),
        "Parameter Control attached an envelope to the wrong tool");
    dm::setTrackFlag(withStages,index,dm::trackPlayEnabled,false);
    selectedPlayback=dm::parameterPlayback(withStages,dm::inspectSegment(withStages));
    check(selectedPlayback.tools.at(2).envelopes.empty(),"Disabled Parameter Control applied an envelope");
    auto nonlinear=root;
    const std::vector<music::ParameterCurve> shapes{
        {0,768,.25f,.75f,music::ParameterShape::square},
        {768,1536,.25f,.75f,music::ParameterShape::inverseSquare},
        {1536,2304,.25f,.75f,music::ParameterShape::sine}
    };
    for(const auto& shape:shapes)dm::setParamCurve(nonlinear,address,{},shape);
    const auto reopened=Chunk::parse(nonlinear.encode());
    const auto nonlinearView=dm::inspectSegment(reopened);
    const auto nonlinearPlayback=dm::parameterPlayback(reopened,nonlinearView);
    check(nonlinearView.parameters[0].objects[0].parameters[0].curves==shapes&&nonlinearPlayback.notices.empty()
        &&nonlinearPlayback.tools[0].envelopes.size()==shapes.size(),"Native nonlinear curves did not survive reload and playback preparation");
    for(std::size_t i=0;i<shapes.size();++i){
        check(nonlinearPlayback.tools[0].envelopes[i].curve==shapes[i],"Nonlinear playback curve differs from the saved shape");
    }
    dm::setParamCurve(root,address,{}, {0,768,1,.25f});
    dm::setParamCurve(root,address,{}, {1536,3072,.25f,.75f,music::ParameterShape::linear,1});
    auto& owner=*track(root,index).find("LIST","prmt");
    auto& object=owner.children.front();
    auto& lane=*object.find("LIST","prpl");
    auto& original=lane.find("prcc")->data;
    Bytes extended(4);put32(extended,0,28);
    for(std::size_t at=4;at<original.size();at+=24){
        extended.insert(extended.end(),original.begin()+at,original.begin()+at+24);
        extended.insert(extended.end(),{0xb0,0x8a,0x29,static_cast<std::uint8_t>(at)});
    }
    original=extended;
    object.find("proh")->data.push_back(0x77);object.find("proh")->padding=0xa2;
    lane.children.push_back(leaf("keep",{1}));lane.children.back().padding=0x98;
    auto unknown=object;
    auto& raw=unknown.find("proh")->data;raw[32]^=0x80;
    putGuid(raw,4,dm::paramTimeReference);
    owner.children.push_back(std::move(unknown));
    project::Document document(root);
    const auto before=document.bytes();
    document.apply("Move envelope",[&](auto& copy){
        check(dm::setParamCurve(copy,address,1,{192,768,.25f,.75f,music::ParameterShape::linear,1})==1,
            "Param edit did not return its curve selection");
    });
    const auto after=document.bytes();
    auto saved=Chunk::parse(after);
    const auto& objects=track(saved,index).find("LIST","prmt")->children;
    const auto& edited=*objects[0].find("LIST","prpl");
    check(objects[0].find("proh")->data[52]==0x77&&objects[0].find("proh")->padding==0xa2
        &&edited.find("prcc")->data[59]==28&&edited.find("keep")->padding==0x98
        &&objects[1].encode()==owner.children[1].encode(),"Param edit changed opaque data or another target");
    const auto playback=dm::parameterPlayback(saved,dm::inspectSegment(saved));
    check(playback.tools.size()==1&&playback.tools[0].envelopes.size()==2
        &&playback.tools[0].envelopes[1].groups==2&&playback.tools[0].envelopes[1].curve.flags==1
        &&playback.notices.size()==1,"Parameter playback did not resolve the native target or report unsupported targets");
    rejects([&]{document.apply("Bad value",[&](auto& copy){dm::setParamCurve(copy,address,0,{0,768,1,1.1f});});});
    rejects([&]{document.apply("Bad range",[&](auto& copy){dm::setParamCurve(copy,address,0,{0,3073,1,1});});});
    check(document.bytes()==after,"Rejected Param edit changed the document");
    document.apply("Delete envelope",[&](auto& copy){dm::deleteParamCurve(copy,address,0);});
    check(document.segment().parameters[0].objects[0].parameters[0].curves.size()==1
        &&document.undo()&&document.bytes()==after&&document.undo()&&document.bytes()==before&&document.redo()&&document.bytes()==after,
        "Param delete, undo or redo lost a record");
    auto& bad=track(saved,index).find("LIST","prmt")->children[0].find("LIST","prpl")->find("prcc")->data;
    put32(bad,0,25);
    const project::Document malformed(saved);
    check(!malformed.segment().parameters[0].issue.empty()&&malformed.bytes()==saved.encode(),"Malformed Param payload was discarded");

    auto echo=root;
    const auto echoObject=[&](Chunk& segment)->Chunk& {
        return track(segment,index).find("LIST","prmt")->children[0];
    };
    auto& target=echoObject(echo).find("proh")->data;
    put32(target,24,dm::paramBufferDmo);putGuid(target,32,dm::echoEffectClass);
    const auto curveBytes=[&](Chunk& segment)->Bytes& {
        return echoObject(segment).find("LIST","prpl")->find("prcc")->data;
    };
    auto& records=curveBytes(echo);
    // Imported curves can be out of time order and carry extensions.
    std::swap_ranges(records.begin()+4,records.begin()+32,records.begin()+32);
    auto unsupported=echo;
    put32(curveBytes(unsupported),4+20,2);
    const auto unsupportedBytes=unsupported.encode();
    rejects([&]{dm::flipEchoParamCurvesVertically(unsupported,address);});
    check(unsupported.encode()==unsupportedBytes,"Unsupported Echo curve changed a partial selection");
    put32(records,4+20,0);
    auto expected=echo;
    auto& flipped=curveBytes(expected);
    put32(flipped,12,std::bit_cast<std::uint32_t>(99.75f));
    put32(flipped,16,std::bit_cast<std::uint32_t>(99.25f));
    put32(flipped,40,std::bit_cast<std::uint32_t>(99.0f));
    put32(flipped,44,std::bit_cast<std::uint32_t>(99.75f));
    project::Document echoDocument(echo);
    echoDocument.apply("Flip Echo curves",[&](auto& copy){dm::flipEchoParamCurvesVertically(copy,address);});
    check(echoDocument.bytes()==expected.encode()&&echoDocument.undo()&&echoDocument.bytes()==echo.encode(),
        "Echo flip changed curve order or extensions, or created more than one edit");

    auto shifted=echo;
    auto& moved=curveBytes(shifted);
    put32(moved,4,1595);put32(moved,8,3131);
    put32(moved,12,std::bit_cast<std::uint32_t>(9.0f));put32(moved,16,std::bit_cast<std::uint32_t>(9.5f));
    put32(moved,32,59);put32(moved,36,827);
    put32(moved,40,std::bit_cast<std::uint32_t>(9.75f));put32(moved,44,std::bit_cast<std::uint32_t>(9.0f));
    echoDocument.apply("Move Echo curves",[&](auto& copy){dm::moveEchoParamCurves(copy,address,{59,8.75});});
    check(echoDocument.bytes()==shifted.encode()&&echoDocument.undo()&&echoDocument.bytes()==echo.encode()&&
        echoDocument.redo()&&echoDocument.bytes()==shifted.encode(),
        "Moving a curve group did not preserve its offsets, extension bytes and single undo entry");

    auto reference=echo;
    putGuid(echoObject(reference).find("proh")->data,4,dm::paramTimeReference);
    auto& referenceRecords=curveBytes(reference);
    Bytes third(referenceRecords.begin()+32,referenceRecords.end());
    put32(third,0,1200);put32(third,4,1300);third.back()=0xde;
    referenceRecords.insert(referenceRecords.end(),third.begin(),third.end());
    const auto originalReference=reference.encode();
    const std::array<std::size_t,2> selectedCurves{2,0};
    dm::moveEchoParamCurves(reference,address,{},selectedCurves,true);
    check(reference.encode()==originalReference,"A drag with no change duplicated Echo curves");
    const std::array<std::size_t,2> repeat{0,0};
    rejects([&]{dm::moveEchoParamCurves(reference,address,{17,2},repeat,true);});
    check(reference.encode()==originalReference,"An invalid Echo selection partially modified the track");
    auto expectedCopy=reference;
    auto& copyRecords=curveBytes(expectedCopy);
    const Bytes firstRecord(copyRecords.begin()+4,copyRecords.begin()+32);
    copyRecords.insert(copyRecords.end(),third.begin(),third.end());
    copyRecords.insert(copyRecords.end(),firstRecord.begin(),firstRecord.end());
    put32(copyRecords,4,1553);put32(copyRecords,8,3089);
    put32(copyRecords,12,std::bit_cast<std::uint32_t>(2.25f));put32(copyRecords,16,std::bit_cast<std::uint32_t>(2.75f));
    put32(copyRecords,60,1217);put32(copyRecords,64,1317);
    put32(copyRecords,68,std::bit_cast<std::uint32_t>(3.0f));put32(copyRecords,72,std::bit_cast<std::uint32_t>(2.25f));
    project::Document copies(reference);
    copies.apply("Duplicate selected Echo curves",[&](auto& copy){dm::moveEchoParamCurves(copy,address,{17,2},selectedCurves,true);});
    check(copies.bytes()==expectedCopy.encode()&&copies.undo()&&copies.bytes()==originalReference&&
        copies.redo()&&copies.bytes()==expectedCopy.encode(),
        "Duplicating a disjoint selection changed the unselected record, original bytes, copy order or undo");
    auto withCurrent=reference;
    put32(curveBytes(withCurrent),4+20,1);
    project::Document modes(withCurrent);
    modes.apply("Change curve start mode",[&](auto& copy){dm::setEchoParamStartFromCurrent(copy,address,selectedCurves,false);});
    check(modes.bytes()==originalReference,"Clearing a mixed Echo selection changed other records or bytes");
    modes.apply("Change curve start mode",[&](auto& copy){dm::setEchoParamStartFromCurrent(copy,address,selectedCurves,true);});
    put32(curveBytes(withCurrent),60+20,1);
    check(modes.bytes()==withCurrent.encode()&&modes.undo()&&modes.bytes()==originalReference&&
        modes.undo()&&modes.redo()&&modes.redo()&&modes.bytes()==withCurrent.encode(),
        "A grouped Echo start mode change did not produce one complete undo entry");
    dm::setTrackFlag(reference,index,dm::trackPlayEnabled,true);
    dm::setTrackFlag(reference,index,dm::trackClockTime,true);
    const auto nativePlayback=dm::parameterPlayback(reference,dm::inspectSegment(reference));
    check(nativePlayback.echo.size()==1&&nativePlayback.echo[0].clockTime&&
        nativePlayback.echo[0].target.timeFormat==dm::paramTimeReference&&nativePlayback.echo[0].lane.curves.size()==3,
        "Reference-format Echo lost its playback curves or Clocktime flag");

    auto clockEdit=reference;
    dm::setInitialTempo(clockEdit,30);
    const auto clockView=dm::inspectSegment(clockEdit);
    const auto endMs=music::TempoMap(clockView.tempos).sample(clockView.length,1000);
    check(endMs>clockView.length,"The Clocktime Echo test needs a duration in milliseconds beyond its tick length");
    dm::setParamCurve(clockEdit,address,{}, {endMs-1,endMs,.25f,.75f});
    const auto accepted=clockEdit.encode();
    rejects([&]{dm::setParamCurve(clockEdit,address,{}, {endMs,endMs+1,.25f,.75f});});
    check(clockEdit.encode()==accepted,"Rejected Clocktime Echo edit changed the saved curves");

    struct TemporaryDirectory {
        std::filesystem::path path=std::filesystem::temp_directory_path()/
            ("producer-parameter-"+std::to_string(std::random_device{}()));
        TemporaryDirectory(){std::filesystem::create_directory(path);}
        ~TemporaryDirectory(){std::error_code error;std::filesystem::remove_all(path,error);}
    } temporary;
    const auto filename=temporary.path/"Echo.sgp";
    auto nativeEcho=echo;
    auto& nativeTrack=track(nativeEcho,index);
    nativeTrack.find("LIST","prmt")->children.resize(1);
    auto& flags=nativeTrack.find("trkx")->data;
    put32(flags,0,0x40);
    const auto nativeOff=nativeEcho.encode();
    writeFileAtomic(filename,nativeOff);
    auto readback=project::Document::load(filename);
    put32(flags,0,0x50);
    check(readback.bytes()==nativeEcho.encode()&&!readback.dirty()&&readFile(filename)==nativeOff,
        "Opening a legacy Echo track did not initialize Enable Play in memory");
    readback.save(filename);
    check(readFile(filename)==nativeEcho.encode(),"Explicit save did not write the initialized flag");
    put32(flags,0,0x68);
    writeFileAtomic(filename,nativeEcho.encode());
    check(project::Document::load(filename).bytes()==nativeEcho.encode(),"Reopening changed a retained modern bypass");

    auto imported=reference;
    auto& importedTrack=track(imported,index);
    importedTrack.find("LIST","prmt")->children.resize(1);
    auto& importedRecords=curveBytes(imported);
    put32(importedRecords,60,0);put32(importedRecords,64,768);
    put32(importedTrack.find("trkx")->data,0,0x40);
    const auto importedBytes=imported.encode();
    writeFileAtomic(filename,importedBytes);
    auto ordered=imported;
    auto& orderedRecords=curveBytes(ordered);
    std::rotate(orderedRecords.begin()+4,orderedRecords.begin()+32,orderedRecords.end());
    dm::setTrackFlag(ordered,index,dm::trackPlayEnabled,true);
    auto reopenedEcho=project::Document::load(filename);
    check(reopenedEcho.bytes()==ordered.encode()&&readFile(filename)==importedBytes&&
        !reopenedEcho.dirty(),"Reading a Reference Echo track changed equal-time order, extensions or on-disk data");
    reopenedEcho.save(filename);
    check(readFile(filename)==ordered.encode(),"Saving the loaded Reference Echo omitted its ordering or play flag");
}
void segmentTriggers() {
    auto root=dm::newSegment("SegmentRef");
    const auto index=dm::addTrack(root,dm::TrackType::segmentRefs,2);
    const auto& header=track(root,index).find("trkh")->data;
    check(readGuid(header,0)==dm::segmentTriggerIdentity&&read32(header,20)==2
        &&std::string(header.begin()+28,header.begin()+32)=="segt","SegmentRef Track header changed");
    dm::SegmentTrigger trigger;trigger.logical=768;trigger.time=791;
    trigger.reference=dm::SegmentTriggerReference{dm::newGuid(),"Child.sgp","子 Segment Ω"};
    dm::setSegmentTrigger(root,index,{},trigger);
    auto& payload=*track(root,index).find("LIST","segt");
    auto& entry=payload.find("LIST","lsgl")->children[0];
    entry.find("sgih")->data.push_back(0x45);entry.find("sgih")->padding=0xa7;
    entry.find("LIST","DMRF")->find("refh")->data.push_back(0x91);
    entry.children.push_back(leaf("keep",{7}));entry.children.back().padding=0x9b;
    const auto reference=entry.find("LIST","DMRF")->encode();
    project::Document doc(root);const auto before=doc.bytes();
    trigger.time=812;
    doc.apply("Move reference",[&](auto& r){dm::setSegmentTrigger(r,index,0,trigger);});
    const auto after=doc.bytes();auto saved=Chunk::parse(after);
    auto& edited=track(saved,index).find("LIST","segt")->find("LIST","lsgl")->children[0];
    check(edited.find("LIST","DMRF")->encode()==reference&&edited.find("sgih")->data[16]==0x45
        &&edited.find("sgih")->padding==0xa7&&edited.find("keep")->padding==0x9b
        &&doc.segment().triggers[0].events[0].logical==768,"SegmentRef clock edit changed opaque reference data");
    rejects([&]{auto invalid=trigger;invalid.logical=-1;doc.apply("Invalid",[&](auto& r){dm::setSegmentTrigger(r,index,0,invalid);});});
    check(doc.bytes()==after,"Rejected SegmentRef edit changed the document");
    doc.apply("Delete",[&](auto& r){dm::deleteSegmentTrigger(r,index,0);});
    check(doc.segment().triggers[0].events.empty()&&doc.undo()&&doc.bytes()==after&&doc.undo()&&doc.bytes()==before&&doc.redo()&&doc.bytes()==after,
        "SegmentRef deletion or history lost data");
    auto motif=trigger;motif.itemFlags=dm::triggerMotif;motif.motif="Intro 🎹";motif.reference->filename="Style.stp";
    dm::setSegmentTrigger(saved,index,{},motif);
    check(dm::inspectSegment(saved).triggers[0].events[1].motif==motif.motif,"Motif reference text did not reload");
    auto& entries=track(saved,index).find("LIST","segt")->find("LIST","lsgl")->children;
    put32(entries[0].find("sgih")->data,0,UINT32_MAX);
    const auto pickup=dm::inspectSegment(saved).triggers[0].events[0];
    check(pickup.logical==-1&&pickup.issue.empty(),"Signed imported logical time was rejected");
    entries[0].find("sgih")->data.resize(15);
    const auto broken=dm::inspectSegment(saved);
    check(!broken.triggers[0].events[0].issue.empty()&&broken.triggers[0].events[1].issue.empty(),
        "One malformed SegmentRef prevented another from loading");

    auto drag=Chunk::parse(before);
    motif.logical=3840;motif.time=3863;
    dm::setSegmentTrigger(drag,index,{},motif);
    auto differentTick=drag;
    ++motif.time;
    dm::setSegmentTrigger(differentTick,index,1,motif);
    const std::array<std::size_t,1> bird{0};
    const std::array<std::size_t,2> both{0,1};
    for(bool copy:{false,true}){
        auto sameTick=drag;
        const auto placed=dm::moveSegmentTriggers(sameTick,index,bird,3072,copy);
        const auto view=dm::inspectSegment(sameTick);
        const auto& events=view.triggers.front().events;
        check(placed.size()==1&&events.size()==(copy?2u:1u)&&events.back().time==3863&&events.back().logical==3840&&
            events.back().reference==trigger.reference&&!(events.back().itemFlags&dm::triggerMotif),
            "Moving or copying a SegmentRef did not replace the exact destination time");
        const auto& children=track(sameTick,index).find("LIST","segt")->find("LIST","lsgl")->children;
        check(children.back().find("LIST","DMRF")->encode()==reference&&children.back().find("sgih")->padding==0xa7&&
            children.back().find("keep")->padding==0x9b,"Dragging a SegmentRef changed opaque fields or padding");

        auto sharedBeat=differentTick;
        dm::moveSegmentTriggers(sharedBeat,index,bird,3072,copy);
        const auto shared=dm::inspectSegment(sharedBeat);
        const auto& retained=shared.triggers.front().events;
        check(retained.size()==(copy?3u:2u)&&retained[retained.size()-2]==motif&&retained.back().time==3863,
            "Dragging a SegmentRef removed another item one tick away");

        project::Document transaction(drag);
        const auto input=transaction.bytes();
        transaction.apply("Drag Trigger group",[&](auto& r){dm::moveSegmentTriggers(r,index,both,3840,copy);});
        const auto result=transaction.bytes();
        const auto& grouped=transaction.segment().triggers.front().events;
        check(grouped.size()==(copy?4u:2u)&&grouped[grouped.size()-2].time==4631&&grouped.back().time==7703&&
            grouped.back().reference==motif.reference&&grouped.back().motif==motif.motif&&
            transaction.undo()&&transaction.bytes()==input&&transaction.redo()&&transaction.bytes()==result,
            "A Trigger group drag lost its spacing, reference, or single history step");
        rejects([&]{transaction.apply("Out of range",[&](auto& r){dm::moveSegmentTriggers(r,index,both,-10000,copy);});});
        check(transaction.bytes()==result,"An invalid Trigger group drag partially changed the Segment");
    }
}
}
int main(int argc,char** argv) {
    try {
        const std::string name=argc>1?argv[1]:"";
        if(name=="signed_batch")signedBatch();else if(name=="sequence_clipboard")clipboard();else if(name=="empty_sequence_parts")emptySequenceParts();else if(name=="controller_curves")curves();else if(name=="segment_settings")settings();else if(name=="meter_map")meters();else if(name=="chord_codec")chords();else if(name=="command_codec")commands();else if(name=="cue_codec")cues();else if(name=="mute_codec")mutes();else if(name=="param_codec")parameters();else if(name=="segment_trigger_codec")segmentTriggers();else throw std::runtime_error("Unknown test");
        std::cout<<"PASS "<<name<<'\n';return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
