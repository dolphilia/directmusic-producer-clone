#include <producer/project/document.h>
#include <producer/formats/compose_chords.h>
#include <algorithm>
#include <iostream>
#include <stdexcept>

using namespace producer;
using namespace producer::formats;
namespace dm=producer::formats::directmusic;
namespace {
void check(bool yes,const char* message){if(!yes)throw std::runtime_error(message);}
template<class F>void rejects(F action){
    try{action();}catch(const std::exception&){return;}
    throw std::runtime_error("Invalid edit was accepted");
}
void harmonyKeyboard(){
    const auto inversions=music::chordInversions({0x99,0xab5,0xffffff,8,13,1});
    check(inversions.size()==4&&inversions[0].tones==((1ull<<13)|(1ull<<16)|(1ull<<17)|(1ull<<20))
        &&inversions[1].tones==((1ull<<16)|(1ull<<17)|(1ull<<20)|(1ull<<25)),
        "The first inversion did not raise only the lowest chord tone");
    const auto mask=inversions[1].withLegal(music::harmonyPatternMask,false);
    check(mask==0xff0ff0&&inversions[0].isLegal(0)&&!inversions[1].isLegal(mask)
        &&inversions[2].isLegal(mask)&&inversions[3].isLegal(mask)
        &&!inversions[1].isLegal(0),
        "Inversion points did not isolate the displayed candidate");
    const auto maskWithThirdOff=inversions[3].withLegal(mask,false);
    check(inversions[2].isLegal(maskWithThirdOff)&&!inversions[3].isLegal(maskWithThirdOff)
        &&!inversions[2].isLegal(inversions[3].withLegal(0,true)),
        "Adjacent bass notes shared the same Legal toggle");
    const auto majorSeventh=music::chordInversions({0x891,music::majorScale,0xffffff,4,23,23});
    const auto secondOff=majorSeventh[2].withLegal(music::harmonyPatternMask,false);
    const auto thirdOff=majorSeventh[3].withLegal(music::harmonyPatternMask,false);
    const auto rootOnly=majorSeventh[3].withLegal(majorSeventh[1].withLegal(secondOff,false),false);
    const auto restoredMask=majorSeventh[2].withLegal(majorSeventh[1].withLegal(rootOnly,true),true);
    check(secondOff==0xf0ff0f&&thirdOff==0x07f07f&&rootOnly==0&&restoredMask==thirdOff&&
        majorSeventh[0].isLegal(rootOnly)&&majorSeventh[1].isLegal(restoredMask)&&
        majorSeventh[2].isLegal(restoredMask)&&!majorSeventh[3].isLegal(restoredMask),
        "M7 candidates did not use the observed native inversion points");
    const auto withBounds=[&](std::uint16_t value,std::uint8_t root,std::uint32_t allowed,music::InversionRange bounds){
        const music::Harmony chord{0,{{0x891,music::majorScale,allowed,4,root,root}}};
        return music::musicValuePitch(value,14,2,{},chord,bounds,music::InversionPolicy::chordPermissions);
    };
    check(withBounds(0x4210,23,thirdOff,{55,79})==80&&withBounds(0x5210,23,thirdOff,{55,79})==68
        &&withBounds(0x5210,23,rootOnly,{55,79})==92,
        "A prohibited upper inversion ignored the authored octave or root position");
    check(withBounds(0x4000,5,0xffffff,{53,79})==53&&withBounds(0x4000,5,0xffffff,{55,79})==65
        &&withBounds(0x4100,5,secondOff,{60,79})==57&&withBounds(0x4010,5,secondOff,{60,79})==67,
        "Lower inversions ignored a boundary or the selected interval permissions");
    music::Harmony anchored;
    check(music::transposeHarmony(anchored,1,true)&&anchored.subChords[0].scaleRoot==0
        &&music::musicValuePitch(0x5000,6,0,{},anchored)==62,
        "The Scale note stopped following the retained scale after moving the chord root");

    const music::SubChord original{0x91,0xab5ab5,4,15,12,12};
    const auto absolute=music::chordTones(original);
    check(absolute==0x91000&&music::scalePitchClasses({12,original.scale})==0xab5,
        "The keyboards did not display the native chord octave and scale pitch classes");
    const auto rebased=music::toggleChordTone(original,12);
    check(rebased&&rebased->root==16&&rebased->chord==9&&rebased->inversions==4,
        "Removing the lowest chord tone did not preserve the absolute pitches");
    const auto restored=music::toggleChordTone(*rebased,12);
    check(restored==original,"Adding the lower tone did not restore the chord");
    check(!music::toggleChordTone(original,36)&&!music::toggleChordTone(original,48)
        &&!music::toggleChordTone(original,11,true)
        &&music::toggleChordTone(original,12,true)->root==12,
        "Keyboard allowed a tone outside the mask or changed a palette root");
    auto single=original;single.chord=1;
    check(!music::toggleChordTone(single,12),"Keyboard allowed an empty chord");
    const auto removed=music::toggleScaleTone({12,original.scale},11);
    check(removed&&removed->scale==0x2b52b5
        &&music::toggleScaleTone(*removed,11)->scale==0x2b5ab5,
        "A scale pitch class did not clear both octaves or re-add its lower tone");

    auto root=dm::newSegment("Keys");
    const auto track=dm::addTrack(root,dm::TrackType::chords);
    dm::ChordEvent chord;chord.harmony.subChords={original};
    dm::setChordEvent(root,track,{},chord);
    project::Document doc(std::move(root));
    const auto before=doc.bytes();
    doc.apply("Toggle Chord Tone",[&](auto& copy){dm::setChordLevel(copy,track,0,0,*rebased);});
    auto shifted=doc.segment().chords[0].events[0];
    check(shifted.harmony.subChords[0].levels==14&&shifted.harmony.subChords[1].levels==1,
        "Keyboard edit did not isolate the selected Level");
    check(music::transposeHarmony(shifted.harmony,1)&&shifted.harmony.subChords[0].root==13
        &&shifted.harmony.subChords[1].root==17&&shifted.harmony.subChords[1].scaleRoot==13,
        "Whole-chord transposition did not shift every root");
    const auto transposed=shifted.harmony.subChords;
    check(!music::transposeHarmony(shifted.harmony,7)&&shifted.harmony.subChords==transposed,
        "Out-of-range transposition partially changed the chord");
    doc.apply("Transpose",[&](auto& copy){dm::setChordEvent(copy,track,0,shifted);});
    const project::Document reloaded(Chunk::parse(doc.bytes()));
    const auto harmony=dm::segmentHarmony(reloaded.segment(),0,1);
    check(music::musicValuePitch(0x4000,10,0,harmony.key,harmony.at(0))==65
        &&music::musicValuePitch(0x4000,10,1,harmony.key,harmony.at(0))==61,
        "Transposed keyboard edit did not reach the two playback Levels");
    check(doc.undo()&&doc.undo()&&doc.bytes()==before&&doc.redo()&&doc.redo()&&doc.bytes()==reloaded.bytes(),
        "Keyboard and transposition did not restore through history");
}
void chordMapGraph() {
    auto root=dm::newChordMap("Élan 🎹");
    const auto fresh=dm::inspectChordMap(root);
    check(fresh.palette.size()==24&&fresh.palette.back().subChords.size()==4&&
        fresh.palette.back().subChords.back().harmony.root==23&&fresh.nodes.empty()&&fresh.signposts.empty(),
        "Default palette or empty graph is wrong");
    check(dm::documentName(root)=="Élan 🎹"&&fresh.key.root==12&&fresh.key.scale==0xab5ab5,
        "ChordMap header name or key changed");
    // Simulate imported records with nonzero extension bytes and a legacy design chunk.
    auto& database=root.find("chdt")->data;
    Bytes extended{24,0};
    for(std::size_t at=2;at<database.size();at+=20) {
        extended.insert(extended.end(),database.begin()+at,database.begin()+at+20);
        extended.insert(extended.end(),{0x3e,0xf4,0x5b,0xac});
    }
    database=std::move(extended);
    auto opaque=leaf("ceed",{4,6,2});opaque.padding=0xd1;root.children.push_back(opaque);
    auto& palette=*root.find("LIST","chpl");
    palette.children[7].find("INAM")->id="UNAM";
    project::Document doc(Chunk::parse(root.encode()));
    const auto original=doc.bytes();
    std::uint16_t source=0,target=0;
    doc.apply("Graph",[&](auto& copy) {
        source=dm::addChordMapNode(copy,0);target=dm::addChordMapNode(copy,7);
        dm::setChordMapNodePosition(copy,target,{185,100});
        dm::setChordMapConnection(copy,source,{}, {0,70,2,4,target});
        dm::setChordMapConnection(copy,target,{}, {0,30,1,2,source});
        const auto sign=dm::addChordMapSignpost(copy,target,0x101);
        dm::addChordMapCadence(copy,sign,source);
    });
    check(source==1&&target==2,"Graph node IDs are unstable");
    const auto initialGraph=doc.bytes();
    auto modeMap=Chunk::parse(initialGraph);
    check(dm::chordMapEditMode(root)==dm::ChordMapEditMode::fixed&&
        dm::chordMapEditMode(modeMap)==dm::ChordMapEditMode::variable,
        "Legacy edit mode did not follow the stored beat ranges");
    dm::setChordMapEditMode(modeMap,dm::ChordMapEditMode::fixed);
    auto fixed=dm::inspectChordMap(modeMap);
    check(fixed.nodes[0].connections[0].minBeats==4&&fixed.nodes[1].connections[0].minBeats==2,
        "Fixed mode did not use each connection's maximum");
    auto& edges=modeMap.find("LIST","cmap")->children.front().find("ncsq")->data;
    put16(edges,0,14);
    edges.insert(edges.end(),{0x9b,0xaf});
    dm::setChordMapEditMode(modeMap,dm::ChordMapEditMode::variable);
    auto variable=dm::inspectChordMap(modeMap);
    auto front=variable.nodes[0].connections[0];
    check(front.minBeats==1&&front.maxBeats==4&&front.weight==70&&front.destination==target&&
        variable.nodes[1].connections[0].minBeats==1&&variable.nodes[1].connections[0].maxBeats==2&&
        variable.nodes[1].position->x==185&&variable.nodes[1].position->y==100,
        "Variable mode changed the topology, weights, positions or maximum beats");
    front.minBeats=front.maxBeats=3;
    auto back=variable.nodes[1].connections[0];
    back.minBeats=back.maxBeats=1;
    dm::setChordMapConnection(modeMap,source,0,front);
    dm::setChordMapConnection(modeMap,target,0,back);
    const auto savedMode=modeMap.encode();
    auto reopenedMode=Chunk::parse(savedMode);
    dm::setChordMapEditMode(reopenedMode,dm::ChordMapEditMode::variable);
    check(dm::chordMapEditMode(reopenedMode)==dm::ChordMapEditMode::variable&&
        reopenedMode.encode()==savedMode&&edges[14]==0x9b&&edges[15]==0xaf&&
        reopenedMode.find("ceed")->encode()==opaque.encode()&&
        reopenedMode.find("perh")->encode()==root.find("perh")->encode(),
        "Variable mode was lost with equal bounds or modified unrelated data");
    auto groupMap=Chunk::parse(initialGraph);
    auto& groups=groupMap.find("LIST","spsq")->children.front().find("spsh")->data;
    put32(groups,0,0x181);
    put32(groups,4,0x12345678);
    const auto groupInput=groupMap.encode();
    put32(groups,0,0x1a1);
    const auto assignedGroup=groupMap.encode();
    put32(groups,0,0x181);
    dm::toggleChordMapSignpostGroup(groupMap,0,0x20);
    check(groupMap.encode()==assignedGroup,
        "Toggling F changed the other assignments, imported bits or SignPost data");
    rejects([&]{dm::toggleChordMapSignpostGroup(groupMap,0,0x60);});
    dm::toggleChordMapSignpostGroup(groupMap,0,0x20);
    check(groupMap.encode()==groupInput,"Clearing F did not restore the saved assignments");
    project::Document paired(groupMap);
    paired.apply("Insert Signpost Pair",[&](auto& copy){
        const auto [start,end]=dm::insertChordMapSignpostPair(copy,0);
        check(start==3&&end==4,"The Signpost pair reused an existing node ID");
        dm::setChordMapNodePosition(copy,start,{0,0});
        dm::setChordMapNodePosition(copy,end,{1824,0});
    });
    const auto pairBytes=paired.bytes();
    const auto pairMap=Chunk::parse(pairBytes);
    const auto pair=dm::inspectChordMap(pairMap);
    const auto& start=pair.nodes.at(2);
    const auto& end=pair.nodes.at(3);
    check(pair.nodes.size()==4&&start.flags==4&&end.flags==8&&
        start.position&&start.position->x==0&&start.position->y==0&&
        end.position&&end.position->x==1824&&end.position->y==0&&
        start.connections.empty()&&end.connections.empty(),
        "The unconnected start and end Signpost roles or their positions did not roundtrip");
    const auto& sourceList=*pairMap.find("LIST","spsq");
    const auto sourceChord=sourceList.children.front().find("LIST","chrd")->encode();
    const auto& entries=pairMap.find("LIST","cmap")->children;
    check(entries.at(2).find("LIST","chrd")->encode()==sourceChord&&
        entries.at(3).find("LIST","chrd")->encode()==sourceChord&&
        sourceList.encode()==groupMap.find("LIST","spsq")->encode()&&
        pairMap.find("chdt")->encode()==groupMap.find("chdt")->encode(),
        "The pair changed its source chord, group, cadence or shared database");
    check(paired.undo()&&paired.bytes()==groupInput&&paired.redo()&&paired.bytes()==pairBytes,
        "Inserting a Signpost pair was not one undo step");
    std::uint16_t inserted=0;
    paired.apply("Insert default Chord",[&](auto& copy){
        inserted=dm::addDefaultChordMapNode(copy);
        dm::setChordMapNodePosition(copy,inserted,{192,109});
    });
    const auto withoutRole=paired.bytes();
    const auto beforeEnd=dm::inspectChordMap(paired.root());
    const auto& plain=beforeEnd.nodes.back();
    check(plain.id==5&&plain.flags==0&&plain.chord.name=="M"&&plain.connections.empty()&&
        plain.position&&plain.position->x==192&&plain.position->y==109&&
        plain.chord.subChords.size()==4&&std::ranges::all_of(plain.chord.subChords,
            [](const auto& layer){return layer.harmony.root==12;}),
        "The blank Chord Path insertion did not create a fresh 2CM");
    paired.apply("Mark the end",[&](auto& copy){dm::setChordMapNode(copy,inserted,dm::chordMapEndSignpost);});
    const auto withRole=paired.bytes();
    const auto restored=dm::inspectChordMap(Chunk::parse(withRole));
    check(restored.nodes.back().flags==8&&
        dm::sameChordMapHarmony(restored.nodes.back().chord,plain.chord)&&
        !dm::sameChordMapHarmony(restored.nodes.back().chord,restored.signposts.front().chord)&&
        restored.nodes[2].flags==4&&restored.nodes[3].flags==8,
        "Marking an ending Signpost changed a chord or an existing role");
    check(paired.undo()&&paired.bytes()==withoutRole&&paired.undo()&&paired.bytes()==pairBytes&&
        paired.redo()&&paired.redo()&&paired.bytes()==withRole,
        "The new chord and its ending Signpost role need independent undo steps");
    rejects([&]{dm::insertChordMapSignpostPair(groupMap,1);});
    check(groupMap.encode()==groupInput,"An unavailable Signpost left a partial pair");

    const auto clipboard=dm::copyChordMapSignpostChord(groupMap,0);
    const auto pasteTarget=dm::addDefaultChordMapSignpost(groupMap);
    dm::toggleChordMapSignpostGroup(groupMap,pasteTarget,0x20);
    dm::addDefaultChordMapCadence(groupMap,pasteTarget);
    auto& targetSignpost=groupMap.find("LIST","spsq")->children.at(pasteTarget);
    const auto targetHeader=targetSignpost.find("spsh")->encode();
    const auto targetCadence=targetSignpost.find("LIST","cade")->encode();
    dm::pasteChordMapSignpostChord(groupMap,pasteTarget,clipboard);
    check(targetSignpost.find("LIST","chrd")->encode()==sourceChord&&
        targetSignpost.find("spsh")->encode()==targetHeader&&targetSignpost.find("LIST","cade")->encode()==targetCadence,
        "Signpost clipboard replaced the target's group or cadence");
    const auto originalDb=root.find("chdt")->data;
    doc.apply("Change shared SubChord",[&](auto& copy) {
        const dm::ChordMapChordAddress address{dm::ChordMapChordOwner::node,target};
        auto sub=fresh.palette[7].subChords[0];
        sub.harmony=*music::toggleChordTone(*music::toggleChordTone(sub.harmony,sub.harmony.root+4),sub.harmony.root+3);
        dm::setChordMapSubChord(copy,address,0,sub);
        dm::setChordMapChordName(copy,address,"m");
        dm::setChordMapName(copy,"Mappa 🎹");
        dm::setChordMapKey(copy,{7,0x5ad5ad});
    });
    const auto changed=dm::inspectChordMap(Chunk::parse(doc.bytes()));
    check(changed.name=="Mappa 🎹"&&changed.key.root==7&&changed.key.scale==0x5ad5ad&&
        changed.nodes[1].position&&changed.nodes[1].position->x==185&&changed.nodes[1].position->y==100&&
        changed.nodes[1].chord.name=="m"&&changed.nodes[1].chord.subChords[0].harmony.chord==0x89,
        "Map edits did not survive RIFF serialization");
    check(changed.palette[7].subChords[0].harmony.chord==0x91&&
        changed.signposts[0].groups==0x101&&changed.signposts[0].cadences.size()==1&&
        changed.signposts[0].chord.name=="M"&&changed.signposts[0].chord.subChords[0].harmony.chord==0x91,
        "Node edit changed the palette or the independent SignPost definition");
    const auto& written=doc.root().find("chdt")->data;
    check(written.size()==originalDb.size()+24&&std::equal(originalDb.begin(),originalDb.end(),written.begin())&&
        written[written.size()-4]==0x3e&&written.back()==0xac&&doc.root().find("ceed")->encode()==opaque.encode(),
        "Copy-on-write lost extended SubChord bytes or opaque design data");
    const auto before=doc.bytes();
    rejects([&]{doc.apply("Bad edge",[&](auto& copy){dm::setChordMapConnection(copy,source,{}, {0,50,1,2,87});});});
    check(doc.bytes()==before,"Invalid destination mutated the graph");
    doc.apply("Delete node",[&](auto& copy){dm::deleteChordMapNode(copy,target);});
    const auto after=dm::inspectChordMap(doc.root());
    check(after.nodes.size()==1&&after.nodes[0].connections.empty()&&after.signposts.size()==1,
        "Node deletion left a dangling connection or removed a copied SignPost");
    check(doc.undo()&&doc.bytes()==before&&doc.undo()&&doc.bytes()==initialGraph&&doc.undo()&&doc.bytes()==original&&
        doc.redo()&&doc.bytes()==initialGraph,"ChordMap history did not restore graph and layout together");

    auto cadenceMap=dm::newChordMap("Cadence cell");
    const auto signpost=dm::addDefaultChordMapSignpost(cadenceMap);
    dm::toggleChordMapSignpostGroup(cadenceMap,signpost,0x20);
    project::Document cadenceDocument(cadenceMap);
    const auto emptyCadence=cadenceDocument.bytes();
    cadenceDocument.apply("Add Cadence",[&](auto& copy){dm::addDefaultChordMapCadence(copy,signpost);});
    const auto createdCadence=cadenceDocument.bytes();
    const auto created=dm::inspectChordMap(cadenceDocument.root());
    const auto& initial=created.signposts.at(signpost).cadences.at(0);
    check(created.nodes.empty()&&initial.name=="M"&&initial.subChords.size()==4&&
        std::ranges::all_of(initial.subChords,[](const auto& sub){return sub.harmony.root==12;}),
        "A default Cadence needs four C roots and no Chord Path node");
    auto raised=initial.subChords.front();
    raised.harmony.root=13;
    cadenceDocument.apply("Edit Cadence",[&](auto& copy){
        const dm::ChordMapChordAddress address{dm::ChordMapChordOwner::signpost,signpost,0};
        dm::setChordMapSubChord(copy,address,0,raised);
        dm::setChordMapChordName(copy,address,"Cadence");
    });
    const auto edited=dm::inspectChordMap(Chunk::parse(cadenceDocument.bytes()));
    const auto& updated=edited.signposts.at(signpost);
    check(updated.groups==0x20&&updated.chord.name=="M"&&updated.chord.subChords[0].harmony.root==12&&
        updated.cadences.size()==1&&updated.cadences[0].name=="Cadence"&&updated.cadences[0].subChords[0].harmony.root==13,
        "Editing C1 must preserve its SignPost chord and group");
    check(cadenceDocument.undo()&&cadenceDocument.bytes()==createdCadence&&
        cadenceDocument.undo()&&cadenceDocument.bytes()==emptyCadence,
        "Cadence edits must restore the saved chords and list on Undo");
}
void signpostTrack() {
    auto root=dm::newSegment("Markers");
    const auto meter=dm::addTrack(root,dm::TrackType::meter,2);
    dm::setMeterEvent(root,meter,0,{0,3,8,4});
    const auto track=dm::addTrack(root,dm::TrackType::signposts,2);
    dm::setSignpost(root,track,{}, {1270,0x200|dm::signpostCadence});
    const auto& header=root.find("LIST","trkl")->children.at(track).find("trkh")->data;
    check(readGuid(header,0)==dm::signpostTrackIdentity&&read32(header,20)==2,"Native SignPost Track identity lost");
    auto& bytes=root.find("LIST","trkl")->children.at(track).find("sgnp")->data;
    check(readSigned32(bytes,4)==1152&&read16(bytes,12)==1,"SignPost did not snap to group 2's 3/8 measure");
    put32(bytes,0,16);bytes.insert(bytes.end(),{3,2,1,4});
    project::Document doc(root);
    const auto original=doc.bytes();
    doc.apply("More markers",[&](auto& copy){
        dm::setSignpost(copy,track,{}, {300,1});
        dm::setSignpost(copy,track,1, {2500,0x400|dm::signpostCadence});
    });
    const auto saved=Chunk::parse(doc.bytes());
    const auto events=dm::inspectSegment(saved).signposts.front().events;
    check(events.size()==2&&events[0].time==0&&events[1].time==2304&&events[1].measure==2&&
        events[1].chords==0x8400&&dm::signpostGroups(events[1].chords)=="3","SignPost move/group/cadence did not round-trip");
    const auto& after=saved.find("LIST","trkl")->children.at(track).find("sgnp")->data;
    check(after[32]==3&&after.back()==4,"SignPost move changed extended record bytes");
    const auto before=doc.bytes();
    rejects([&]{doc.apply("Duplicate",[&](auto& copy){dm::setSignpost(copy,track,1,{380,0x100});});});
    rejects([&]{doc.apply("Invalid groups",[&](auto& copy){dm::setSignpost(copy,track,{}, {5000,3});});});
    check(doc.bytes()==before&&doc.undo()&&doc.bytes()==original&&doc.redo()&&doc.bytes()==before,
        "Rejected SignPost or history altered the wrong records");
    doc.apply("Empty",[&](auto& copy){dm::deleteSignpost(copy,track,1);dm::deleteSignpost(copy,track,0);});
    check(doc.segment().signposts.size()==1&&doc.segment().signposts[0].events.empty(),
        "Deleting a SignPost removed its track or group");
    check(dm::signpostActivity(doc.root(),track)==dm::SignpostActivity::bypass&&
        !doc.apply("Default Activity",[&](auto& copy){dm::setSignpostActivity(copy,track,dm::SignpostActivity::bypass);}),
        "An implicit Bypass Activity changed the document");
    doc.apply("Set Activity",[&](auto& copy){dm::setSignpostActivity(copy,track,dm::SignpostActivity::mediumHigh);});
    auto withActivity=Chunk::parse(doc.bytes());
    auto* activity=withActivity.find("LIST","trkl")->children.at(track).find("pspd");
    check(activity&&activity->data==Bytes({1,0,0,0})&&
        dm::signpostActivity(withActivity,track)==dm::SignpostActivity::mediumHigh,
        "SignPost Activity did not round-trip as design data");
    activity->data.push_back(0x91);
    dm::setSignpostActivity(withActivity,track,dm::SignpostActivity::low);
    check(activity->data==Bytes({3,0,0,0,0x91}),"An Activity edit replaced trailing design data");
    activity->data={1,0};
    dm::setSignpostActivity(withActivity,track,dm::SignpostActivity::mediumLow);
    check(activity->data==Bytes({2,0})&&dm::signpostActivity(withActivity,track)==dm::SignpostActivity::mediumLow,
        "An Activity edit changed the width of an existing short record");
}
void composeProgression() {
    auto graph=dm::newChordMap("SignPost paths");
    const auto c=dm::addChordMapNode(graph,0),d=dm::addChordMapNode(graph,2),f=dm::addChordMapNode(graph,5);
    const auto g=dm::addChordMapNode(graph,7),deadEnd=dm::addChordMapNode(graph,9);
    dm::setChordMapConnection(graph,c,{}, {0,100,1,1,deadEnd});
    dm::setChordMapConnection(graph,c,{}, {0,20,1,3,d});
    dm::setChordMapConnection(graph,d,{}, {0,50,2,2,g});
    dm::addChordMapSignpost(graph,c,0x100);
    dm::addChordMapCadence(graph,dm::addChordMapSignpost(graph,g,0x200),f);
    const auto view=dm::inspectChordMap(Chunk::parse(graph.encode()));
    auto root=dm::newSegment("Compose Chords");
    dm::setSegmentSettings(root,{6144,0,0,0,0});
    const auto signposts=dm::addTrack(root,dm::TrackType::signposts);
    const auto target=dm::addTrack(root,dm::TrackType::chords);
    dm::setSignpost(root,signposts,{}, {0,0x100});
    dm::setSignpost(root,signposts,{}, {3072,0x200|dm::signpostCadence});
    project::Document doc(root);
    const auto original=doc.bytes();
    const auto progression=dm::composeChords(doc.segment(),view,signposts,52);
    check(progression.size()==4&&progression[1].time==1536&&progression[2].time==2304&&
        progression[3].time==3072&&progression[0].harmony.subChords.front().root==0&&
        progression[1].harmony.subChords.front().root==2&&progression[2].harmony.subChords.front().root==5&&
        progression[3].harmony.subChords.front().root==7,
        "Composition selected a dead end, ignored beat bounds, missed a SignPost, or lost its Cadence");
    doc.apply("Compose",[&](auto& copy){dm::replaceChordEvents(copy,target,view.key,progression);});
    const auto after=doc.bytes();
    project::Document reloaded(Chunk::parse(after));
    const auto harmony=dm::segmentHarmony(reloaded.segment(),0);
    check(music::musicValuePitch(0x5000,10,0,harmony.key,harmony.at(1536))==62&&
        music::musicValuePitch(0x5000,10,0,harmony.key,harmony.at(3072))==67,
        "Generated Chord Track did not feed native harmony playback after reload");
    check(!doc.apply("Recompose",[&](auto& copy){
        dm::replaceChordEvents(copy,target,view.key,dm::composeChords(doc.segment(),view,signposts,52));
    }),"Recomposing from the same seed changed native bytes");
    auto branching=graph;
    const auto e=dm::addChordMapNode(branching,4);
    dm::setChordMapConnection(branching,c,{}, {0,35,2,2,e});
    dm::setChordMapConnection(branching,e,{}, {0,50,2,2,g});
    const auto variants=dm::inspectChordMap(branching);
    bool followsD=false,followsE=false;
    for(std::uint32_t seed=0;seed<32;++seed) {
        const auto next=dm::composeChords(doc.segment(),variants,signposts,seed);
        const auto pitch=next[1].harmony.subChords[0].root;
        check(pitch==2||pitch==4,"Weighted choice took a path that misses the SignPost");
        followsD|=pitch==2;followsE|=pitch==4;
    }
    check(followsD&&followsE,"Seed never varies among multiple feasible routes");
    dm::deleteChordMapConnection(graph,c,1);
    rejects([&]{(void)dm::composeChords(doc.segment(),dm::inspectChordMap(graph),signposts,52);});
    check(doc.bytes()==after&&doc.undo()&&doc.bytes()==original&&doc.redo()&&doc.bytes()==after,
        "Failed composition or history changed unrelated Segment data");

    auto authoredMap=dm::newChordMap("Signpost Path");
    const auto opening=dm::addChordMapNode(authoredMap,11);
    const auto middle=dm::addChordMapNode(authoredMap,14);
    const auto ending=dm::addChordMapNode(authoredMap,12);
    dm::setChordMapNode(authoredMap,opening,dm::chordMapStartSignpost);
    dm::setChordMapNode(authoredMap,ending,dm::chordMapEndSignpost);
    dm::setChordMapConnection(authoredMap,opening,{}, {0,50,4,4,middle});
    dm::setChordMapConnection(authoredMap,middle,{}, {0,50,4,4,ending});
    dm::addChordMapSignpost(authoredMap,ending,0x20);
    dm::addChordMapSignpost(authoredMap,opening,0x120);
    auto authoredSegment=dm::newBlankSegment("Late Signposts");
    dm::setSegmentSettings(authoredSegment,{3072*6});
    const auto markers=dm::addTrack(authoredSegment,dm::TrackType::signposts);
    dm::setSignpost(authoredSegment,markers,{}, {3072,0x20});
    dm::setSignpost(authoredSegment,markers,{}, {6144,0x100});
    dm::setSignpost(authoredSegment,markers,{}, {12288,0x20});
    const auto composePath=[&](const auto& authored){
        return dm::composeChords(dm::inspectSegment(authoredSegment),authored,markers,0,{},dm::ChordMapRoute::betweenSignposts);
    };
    const auto path=dm::inspectChordMap(authoredMap);
    const auto between=composePath(path);
    check(dm::hasChordMapSignpostRoles(path)&&between.size()==4&&
        between[0].time==3072&&between[0].harmony.subChords[0].root==12&&
        between[1].time==6144&&between[1].harmony.subChords[0].root==11&&
        between[2].time==9216&&between[2].harmony.subChords[0].root==14&&
        between[3].time==12288&&between[3].harmony.subChords[0].root==12,
        "A disconnected early marker suppressed the eight-beat path between later Signposts");
    auto reversedRows=path;
    std::ranges::reverse(reversedRows.signposts);
    const auto alternate=composePath(reversedRows);
    check(alternate.size()==4&&alternate.front().harmony.subChords[0].root==11&&
        alternate.back().harmony.subChords[0].root==12,
        "The final marker did not use the reachable ending when another matching row came first");
    auto authoredBranches=authoredMap;
    const auto other=dm::addChordMapNode(authoredBranches,16);
    dm::setChordMapConnection(authoredBranches,opening,{}, {0,50,4,4,other});
    dm::setChordMapConnection(authoredBranches,other,{}, {0,50,4,4,ending});
    const auto authoredOrder=dm::inspectChordMap(authoredBranches);
    auto reversedOrder=authoredOrder;
    std::ranges::reverse(reversedOrder.nodes.front().connections);
    bool choseD=false,choseE=false;
    for(std::uint32_t seed=0;seed<32;++seed){
        const auto composeBranch=[&](const auto& map){
            return dm::composeChords(dm::inspectSegment(authoredSegment),map,markers,
                seed,{},dm::ChordMapRoute::betweenSignposts);
        };
        const auto forward=composeBranch(authoredOrder);
        const auto reversed=composeBranch(reversedOrder);
        check(forward.size()==4&&reversed.size()==4&&forward[2].time==9216&&reversed[2].time==9216,
            "An equal-weight branch did not fit the signpost interval");
        const auto root=forward[2].harmony.subChords.front().root;
        check(root==reversed[2].harmony.subChords.front().root,"Connector order changed the seeded branch");
        choseD|=root==14;
        choseE|=root==16;
    }
    check(choseD&&choseE,"Compose Chords did not draw both eligible branches");
    dm::setChordMapConnection(authoredMap,middle,0, {0,50,8,8,ending});
    const auto noFit=composePath(dm::inspectChordMap(authoredMap));
    check(noFit.size()==3&&noFit[0].time==3072&&noFit[1].time==6144&&noFit[2].time==12288,
        "A route with the wrong length replaced a Signpost or contributed an intermediate chord");

    auto signpostMap=dm::newChordMap("Signpost chords");
    const auto fRow=dm::addDefaultChordMapSignpost(signpostMap);
    dm::toggleChordMapSignpostGroup(signpostMap,fRow,0x20);
    const auto signpostOnly=dm::inspectChordMap(signpostMap);
    dm::deleteSignpost(root,signposts,0);
    dm::setSignpost(root,signposts,0,{3072,0x20|dm::signpostCadence});
    const auto anchored=dm::composeChords(dm::inspectSegment(root),signpostOnly,signposts,0);
    check(signpostOnly.nodes.empty()&&anchored.size()==1&&anchored.front().time==3072&&
        anchored.front().name=="M"&&anchored.front().harmony.subChords.size()==4&&
        std::ranges::all_of(anchored.front().harmony.subChords,[](const auto& sub){return sub.root==12;}),
        "An empty Chord Path must use the matching Signpost chord at the measure start");
    dm::setSignpost(root,signposts,0,{3072,1});
    rejects([&]{(void)dm::composeChords(dm::inspectSegment(root),signpostOnly,signposts,0);});

    dm::setSegmentSettings(root,{15360,0,0,0,0});
    const auto meter=doc.segment().meterEvents.front().track;
    dm::setMeterEvent(root,meter,{}, {9216,6,8,4});
    dm::addDefaultChordMapCadence(signpostMap,fRow);
    dm::setChordMapChordName(signpostMap,{dm::ChordMapChordOwner::signpost,fRow,0},"Cadence");
    const auto oneRow=dm::addDefaultChordMapSignpost(signpostMap);
    dm::toggleChordMapSignpostGroup(signpostMap,oneRow,0x100);
    const auto twoGroups=dm::inspectChordMap(signpostMap);
    dm::setSignpost(root,signposts,0,{3072,0x20|dm::signpostCadence});
    dm::setSignpost(root,signposts,{}, {6144,0x100});
    dm::setSignpost(root,signposts,{}, {11520,0x20});
    const auto cadenceOff=dm::composeChords(dm::inspectSegment(root),twoGroups,signposts,0);
    check(cadenceOff.size()==3&&cadenceOff[0].time==3072&&cadenceOff[1].time==6144&&
        cadenceOff[2].time==11520,"Signpost-only composition changed the opening or omitted a marker");
    dm::setSignpost(root,signposts,2,{11520,0x20|dm::signpostCadence});
    const auto cadenceOn=dm::composeChords(dm::inspectSegment(root),twoGroups,signposts,0);
    check(cadenceOn.size()==4&&cadenceOn[0].time==3072&&cadenceOn[1].time==6144&&
        cadenceOn[2].time==9216&&cadenceOn[2].name=="Cadence"&&cadenceOn[3].time==11520,
        "A later SignPost lost its cadence before a 6/8 marker");

    dm::toggleChordMapSignpostGroup(signpostMap,oneRow,0x20);
    dm::setChordMapChordName(signpostMap,{dm::ChordMapChordOwner::signpost,oneRow},"Second row");
    const auto twoCandidates=dm::inspectChordMap(signpostMap);
    const auto segment=dm::inspectSegment(root);
    const auto byRow=dm::composeChords(segment,twoCandidates,signposts,std::nullopt);
    check(byRow.size()==4&&byRow[0].name=="M"&&byRow[1].name=="Second row"&&
        byRow[2].time==9216&&byRow[2].name=="Cadence"&&byRow[3].name=="M",
        "Unseeded Signpost composition lost the first eligible row or its Cadence");
    const auto bySeed=dm::composeChords(segment,twoCandidates,signposts,0);
    check(bySeed.size()==3&&std::ranges::all_of(bySeed,[](const auto& event){return event.name=="Second row";}),
        "A Seed no longer selects among eligible Signpost rows");
}
}
int main(int argc,char** argv) {
    try {
        const std::string name=argc>1?argv[1]:"";
        if(name=="chord_map_graph")chordMapGraph();
        else if(name=="signpost_track")signpostTrack();
        else if(name=="chord_map_compose")composeProgression();
        else if(name=="harmony_keyboard")harmonyKeyboard();
        else throw std::runtime_error("Unknown harmony test");
        std::cout<<"PASS "<<name<<'\n';
        return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
