#include <producer/engine/secondary_bank.h>
#include <producer/formats/dls_edit.h>
#include "../apps/desktop/src/playback/StylePlayback.h"
#include "../apps/desktop/src/playback/StylePlayer.h"
#include "../apps/desktop/src/playback/DlsPlayback.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace producer;
namespace dm=formats::directmusic;
namespace {
void check(bool value,const char* message){if(!value)throw std::runtime_error(message);}
void stylePianoRoll(){
    const dm::StyleMeter meter{3,8,5};
    check(dm::styleGridTime(meter,-1)==-77&&dm::styleGridTime(meter,1)==76
        &&dm::styleGridTime(meter,2)==153&&dm::nearestStyleGrid(meter,-77)==-1
        &&dm::nearestStyleGrid(meter,76)==1&&dm::nearestStyleGrid(meter,115)==2
        &&dm::nearestStyleGrid(meter,INT64_MIN)==INT32_MIN&&dm::nearestStyleGrid(meter,INT64_MAX)==INT32_MAX,
        "The piano roll and playback disagree on signed, nonintegral grids");
    const music::HarmonyTimeline reference;
    const auto& tonic=reference.at(0);
    for(const std::uint8_t mode:{0,1,2,5,6,9,10,13,14}){
        for(const std::uint8_t pitch:{0,59,60,61,67,83,127}){
            const auto encoded=music::pitchMusicValue(pitch,mode,0,reference.key,tonic);
            check(encoded&&music::musicValuePitch(*encoded,mode,0,reference.key,tonic)==pitch,
                "The roll cannot encode a MIDI pitch in a supported Play Mode");
        }
    }
    check(music::pitchMusicValue(64,10,0,reference.key,tonic,0x5100)==0x5100
        &&music::pitchMusicValue(76,10,0,reference.key,tonic,0x5100)==0x6100
        &&!music::pitchMusicValue(60,dm::stylePlayFromPart,0,reference.key,tonic),
        "Pitch edits did not preserve the packed chord degree or reject an unresolved Play Mode");

    auto root=dm::newStyle("Roll test");
    const auto original=dm::addStylePattern(root,"Original",0);
    dm::changeStylePart(root,0,{"Shared",{},1,10});
    dm::insertStyleNote(root,0,{1,192,3,-8,0x5000,112,dm::stylePlayFromPart});
    const auto copy=dm::duplicateStylePattern(root,original,"Copy");
    project::Document document(std::move(root));
    document.apply("Move shared note",[&](auto& style){
        auto note=dm::inspectStyle(style).parts.at(0).notes.at(0);
        note.grid=3;dm::changeStyleNote(style,0,0,note);
    });
    auto view=dm::inspectStyle(document.root());
    check(view.patterns[copy].parts[0].part==0&&view.parts[0].notes[0].grid==3,
        "The shared Pattern reference did not see the time edit");
    document.apply("Make Part Unique",[&](auto& style){dm::unshareStylePart(style,copy,0);});
    view=dm::inspectStyle(document.root());
    const auto unique=view.patterns[copy].parts[0].part;
    check(view.parts[unique].identity!=view.parts[0].identity,"Pattern copy kept the original Part GUID");
    const auto before=document.bytes();
    document.apply("Edit note",[&](auto& style){
        auto note=view.parts[unique].notes[0];note.duration=384;note.variations=2;
        note.musicValue=*music::pitchMusicValue(64,10,0,reference.key,tonic,note.musicValue);
        dm::changeStyleNote(style,unique,0,note);
    });
    check(document.undo()&&document.bytes()==before&&document.redo(),"Pattern edit did not round-trip through history");
    document.apply("Compatibility",[&](auto& style){dm::setStylePartVariation(style,unique,1,0x7fffffffu);});
    const project::Document restored(formats::Chunk::parse(document.bytes()));
    const auto saved=dm::inspectStyle(restored.root());
    check(saved.parts[0].notes[0].variations==3&&saved.parts[0].notes[0].duration==192
        &&saved.parts[0].variationChoices[1]==UINT32_MAX&&saved.parts[unique].variationChoices[1]==0x7fffffffu,
        "Editing the independent Part affected the source or overwrote note membership");
    desktop::StylePreviewOptions options;options.variation=2;
    auto shifted=tonic;shifted.subChords[0].root=7;shifted.subChords[0].scaleRoot=7;
    options.harmony.changes.push_back({0,shifted});
    desktop::StyleVariationState state(1);
    const auto preview=desktop::previewStylePattern(restored,copy,{},options,state);
    check(preview.playback.notes.size()==1,"The reloaded Variation 2 did not produce one note");
    const auto& note=preview.playback.notes[0];
    check(note.time==568&&note.logicalTime==576&&note.offset==-8&&note.duration==384&&note.pitch==71,
        "The reloaded piano roll edit did not follow G harmony with the authored offset");
}
void variationTiming(){
    auto root=dm::newStyle("Grid timing");
    dm::changeStyleSettings(root,"Grid timing",{{3,8,5},90});
    const auto pattern=dm::addStylePattern(root,"Two Measures",32);
    dm::changeStylePattern(root,pattern,"Two Measures",{{3,8,5},2,0,100,0});
    dm::insertStyleNote(root,0,{2,150,1,-7,65,91,dm::stylePlayFromPart});
    dm::insertStyleNote(root,0,{5,192,0x80000000u,3,76,100,dm::stylePlayFixed});
    dm::insertStyleNote(root,0,{6,100,1,0,0x4500,100,10});
    dm::insertStyleNote(root,0,{15,100,1,0,60,100,0});
    auto oldReference=dm::stylePatternAt(root,0).find("LIST","pref")->find("prfc")->data;
    oldReference.resize(22);formats::put16(oldReference,16,36);
    root.find("LIST","pttn")->find("LIST","pref")->find("prfc")->data=oldReference;
    const auto other=dm::addStylePattern(root,"Extra Part",47);
    dm::insertStyleNote(root,1,{0,64,0x80000002u,0,69,95,0});
    auto* firstPattern=root.find("LIST","pttn");
    firstPattern->children.push_back(*dm::stylePatternAt(root,other).find("LIST","pref"));
    auto parts=dm::inspectStyle(root).patterns[pattern].parts;
    parts[0].variationLock=parts[1].variationLock=18;
    dm::changeStylePartRef(root,pattern,0,parts[0]);dm::changeStylePartRef(root,pattern,1,parts[1]);
    project::Document document(root);
    const auto original=document.bytes();
    desktop::StyleVariationState state(5);
    desktop::StylePreviewOptions manual;manual.variation=1;manual.loopPattern=true;
    const auto first=desktop::previewStylePattern(document,pattern,{},manual,state);
    check(first.variations==std::vector<std::uint32_t>{1,0}&&first.playback.notes.size()==2
        &&first.playback.settings.repeats==UINT32_MAX&&first.playback.tempos.front().bpm==90,"Manual variation or Pattern loop did not reach playback");
    const auto& note=first.playback.notes.front();
    check(note.time==146&&note.logicalTime==153&&note.offset==-7&&note.duration==150&&note.channel==36&&note.pitch==65
        &&first.playback.notes.back().time==1298,"Style grid offset, repeated Part or legacy logical PChannel was lost");
    check(std::any_of(first.notices.begin(),first.notices.end(),[](const auto& notice){return notice.find("chord/scale")!=std::string::npos;}),
          "Unsupported harmonic note was silently treated as a MIDI value");
    const auto automatic=desktop::previewStylePattern(document,pattern,{}, {},state);
    check(automatic.variations==std::vector<std::uint32_t>{0x80000000u,0x80000000u}&&automatic.playback.notes.size()==4
        &&automatic.playback.notes[0].time==387&&automatic.playback.notes[2].channel==47,"Locked Parts did not select their common Variation 32");
    const auto events=first.playback.compile(48000).events;
    check(events.front().frame==6083&&events.front().note.pitch==65,"Preview did not preserve sample timing at the Style tempo");
    document.apply("Disable Variation",[](auto& r){dm::setStylePartVariation(r,1,31,0);});
    const auto conflicted=desktop::previewStylePattern(document,pattern,{}, {},state);
    check(conflicted.variations==std::vector<std::uint32_t>{1,0}&&std::any_of(conflicted.notices.begin(),conflicted.notices.end(),[](const auto& notice){return notice.find("Lock 18")!=std::string::npos;}),
          "Disabled variation did not constrain the lock group");
    check(document.undo()&&document.bytes()==original,"Preview changed native Style data or history");

    auto sequence=dm::newStyle("History");dm::addStylePattern(sequence,"History",0);
    dm::insertStyleNote(sequence,0,{0,192,3,0,60,100,0});
    project::Document two(sequence);
    check(desktop::previewStylePattern(two,0,{}, {},state).variations.front()==1
        &&desktop::previewStylePattern(two,0,{},manual,state).variations.front()==1
        &&desktop::previewStylePattern(two,0,{}, {},state).variations.front()==2,"Manual preview advanced the automatic sequence");

    auto cue=dm::newStyle("Motif History");
    dm::addStylePattern(cue,"Motif",0,true);
    dm::insertStyleNote(cue,0,{0,192,3,0,60,100,0});
    desktop::StyleVariationState motifOrder(5);
    auto play=[&]{return desktop::stylePhrase(dm::inspectStyle(cue),0,{},motifOrder).variations.front();};
    check(play()==1&&play()==1,"Reset Variation Order did not restart the Motif sequence");
    dm::setStyleVariationReset(cue,0,false);
    check(play()==2&&play()==1,"Motif persistence did not continue its sequence across plays");
}

std::shared_ptr<project::Document> testCollection(){
    auto root=dm::newDls("Preview programs");
    for(const float value:{.5f,-.25f}){
        const auto wave=dm::appendDlsWave(root,dm::newPcmWave("Constant PCM",48000,std::vector<float>(512,value)));
        dm::Region region;region.loopLength=512;dm::setDlsWaveSample(root,wave,region);
        const auto instrument=dm::appendDlsInstrument(root,0,static_cast<std::uint32_t>(wave),"Preview",wave);
        dm::setDlsEnvelope(root,instrument,{}, {0,0,1,0});
    }
    return std::make_shared<project::Document>(std::move(root));
}
void bandAndMotif(){
    auto dls=testCollection();
    auto root=dm::newStyle("Band routing");
    const auto styleBand=dm::addStyleBand(root,"Left");
    auto& left=dm::bandAt(root,styleBand);
    dm::BandInstrument instrument;instrument.pchannel=32;instrument.flags=0x63;instrument.pan=0;instrument.volume=127;
    dm::insertBandInstrument(left,instrument);dm::assignBandCollection(left,0,dls->root(),0);
    const auto pattern=dm::addStylePattern(root,"Host Pattern",32);
    dm::insertStyleNote(root,0,{0,3072,1,0,60,127,0});
    const auto motif=dm::addStylePattern(root,"Right Motif",32,true);
    const auto address=dm::setStyleMotifBand(root,motif,dm::bandAt(root,styleBand));
    auto& right=dm::bandAt(root,address);
    instrument=dm::inspectBand(right).instruments.front();instrument.pan=127;instrument.flags|=0x80;instrument.transpose=12;
    dm::changeBandInstrument(right,0,instrument);dm::assignBandCollection(right,0,dls->root(),1);
    dm::insertStyleNote(root,1,{2,96,1,0,60,127,0});
    dm::changeStyleMotifSettings(root,motif,{2,192,384,1152,1});
    project::Document source(root);
    desktop::StyleVariationState history;
    const auto catalog=desktop::snapshotCatalog({dls});
    desktop::StylePreviewOptions options;options.loopPattern=true;
    const auto host=desktop::previewStylePattern(source,pattern,catalog,options,history);
    const auto phrase=desktop::previewStylePattern(source,motif,catalog,{},history);
    check(phrase.motif&&phrase.start==192&&phrase.playback.settings.repeats==2&&phrase.playback.settings.loopEnd==1152
        &&host.playback.routes.size()==1&&phrase.playback.routes.size()==1,"Motif start, repeats or DLS route lost in preview");
    auto plan=phrase.playback.compile(48000);
    check(std::any_of(plan.events.begin(),plan.events.end(),[](const auto& event){return event.on&&event.note.pitch==72&&event.frame==12000;}),
          "Motif's own Band transpose did not reach the render plan");
    engine::Renderer renderer;renderer.setPlan(plan);renderer.start(plan.tempo.sample(phrase.start,48000));
    std::vector<float> l(139000),r(l.size());renderer.render(l.data(),r.data(),static_cast<int>(l.size()));
    check(std::abs(l[7000])<1e-6f&&r[7000]<-.02f&&r[31000]<-.02f&&r[55000]<-.02f
        &&r[5999]==0&&r[13500]==0&&r[137999]==0&&!renderer.playing(),"Motif used the wrong Program, pan, loop repeats or start offset");
    desktop::StylePreviewOptions explicitBand;explicitBand.band=styleBand;
    const auto override=desktop::previewStylePattern(source,motif,catalog,explicitBand,history);
    auto other=override.playback.compile(48000);
    check(std::any_of(other.events.begin(),other.events.end(),[](const auto& event){return event.on&&event.note.pitch==60;}),"Explicit Style Band did not override the Motif Band");

    engine::SecondaryBank bank;bank.reset(48000);
    bank.launch(0,host.playback.compile(48000),0,engine::LaunchBoundary::immediate,1);
    bank.launch(1,std::move(plan),6000,engine::LaunchBoundary::beat,2);
    std::vector<float> mixedLeft(10000),mixedRight(10000);
    bank.mix(mixedLeft.data(),mixedRight.data(),10000,{128,-1,-1,true});
    check(bank.status(0).playing&&bank.status(1).playing&&mixedLeft[1000]>.05f
        &&mixedRight[6127]==0&&mixedRight[6130]<-.02f,"Beat launch did not layer the Motif at its exact boundary");
    bank.stop(1,true);std::fill(mixedLeft.begin(),mixedLeft.end(),0);std::fill(mixedRight.begin(),mixedRight.end(),0);
    bank.mix(mixedLeft.data(),mixedRight.data(),512,{});
    check(bank.status(0).playing&&!bank.status(1).playing&&mixedLeft[511]>.05f&&mixedRight[511]==0,"Motif Stop interrupted the other Pattern");
}
void harmonyPreview(){
    auto authored=dm::newAuthoringStyle("Composition pitch");
    dm::setStylePartPlayMode(authored,0,dm::stylePlayChordScale);
    const auto& composition=dm::stylePatternCompositionHarmony();
    const auto encodedC=music::pitchMusicValue(60,dm::stylePlayChordScale,0,composition.key,composition.at(0));
    check(encodedC==0x4000,"Standalone Pattern did not encode C5 against 2CM7");
    dm::insertStyleNote(authored,0,{0,191,UINT32_MAX,0,*encodedC,96,dm::stylePlayFromPart});
    dm::setStylePartInversion(authored,0,{{},true});
    check(dm::inspectStyle(authored).parts.front().inversion.range==music::InversionRange{59,71},
        "Automatic Pattern inversion ignored the composition chord");

    auto segment=dm::newSegment("Chord changes");
    const auto track=dm::addTrack(segment,dm::TrackType::chords);
    dm::setChordKey(segment,track,{2,0xab5});
    dm::ChordEvent event;
    dm::setChordEvent(segment,track,{},event);
    event.time=768;
    dm::setChordEvent(segment,track,{},event);
    music::SubChord minor;minor.root=5;minor.chord=0x89;minor.scale=0x5ad;minor.scaleRoot=5;
    dm::setChordLevel(segment,track,1,1,minor);
    event.time=1536;event.harmony.flags=music::silentChord;
    dm::setChordEvent(segment,track,{},event);
    auto segmentView=dm::inspectSegment(formats::Chunk::parse(segment.encode()));
    desktop::StylePreviewOptions options;
    options.harmony=dm::segmentHarmony(segmentView,0);

    auto style=dm::newStyle("Harmonic Pattern");
    const auto pattern=dm::addStylePattern(style,"Keys",0);
    dm::changeStylePart(style,0,{"Harmony",{},1,10});
    auto ref=dm::inspectStyle(style).patterns[pattern].parts.front();
    ref.subChordLevel=1;dm::changeStylePartRef(style,pattern,0,ref);
    dm::insertStyleNote(style,0,{0,160,1,0,0x5100,100,dm::stylePlayFromPart});
    dm::insertStyleNote(style,0,{4,160,1,-16,0x5100,100,dm::stylePlayFromPart});
    dm::insertStyleNote(style,0,{8,160,1,0,0x5100,100,dm::stylePlayFromPart});
    dm::insertStyleNote(style,0,{9,160,1,0,68,100,0});

    auto dls=dm::newDls("Different pitches");
    const auto first=dm::appendDlsWave(dls,dm::newPcmWave("Positive",48000,std::vector<float>(512,.4f)));
    const auto second=dm::appendDlsWave(dls,dm::newPcmWave("Negative",48000,std::vector<float>(512,-.3f)));
    const auto instrument=dm::appendDlsInstrument(dls,0,0,"Two keys",first);
    dm::appendDlsRegion(dls,instrument,second);
    auto regions=dm::inspectDls(dls).regions;
    for(std::size_t i=0;i<regions.size();++i) {
        auto region=regions[i];
        region.keyLow=region.keyHigh=i==0?64:68;region.loopLength=512;
        dm::changeDlsRegion(dls,instrument,i,region);
    }
    const auto address=dm::addStyleBand(style,"Harmony Band");
    auto& band=dm::bandAt(style,address);
    dm::insertBandInstrument(band,{});dm::assignBandCollection(band,0,dls,0);
    const auto catalog=desktop::snapshotCatalog({std::make_shared<project::Document>(dls)});
    project::Document source(style);
    desktop::StyleVariationState history;
    const auto preview=desktop::previewStylePattern(source,pattern,catalog,options,history);
    const auto& notes=preview.playback.notes;
    check(notes.size()==3&&notes[0].pitch==64&&notes[1].pitch==68&&notes[1].time==752
        &&notes[1].logicalTime==768&&notes[2].pitch==68,"Style ignored Chord changes, Levels, logical grid ownership, or Silent");
    engine::Renderer renderer;renderer.setPlan(preview.playback.compile(48000));renderer.start(0);
    std::vector<float> left(55000),right(left.size());renderer.render(left.data(),right.data(),static_cast<int>(left.size()));
    check(left[1024]>.02f&&left[24576]<-.02f&&left[49000]==0&&left[54800]<-.02f,
        "Chord pitches did not select the corresponding DLS Regions");

    using Boundary=engine::LaunchBoundary;
    check(desktop::styleHarmonyOrigin(segmentView,300,Boundary::beat,0)==768
        &&desktop::styleHarmonyOrigin(segmentView,300,Boundary::measure,0)==3072,"Harmony launch origin ignored the beat or measure");
    segmentView.repeats=1;segmentView.loopEnd=1536;
    check(desktop::styleHarmonyOrigin(segmentView,1200,Boundary::beat,0)==0
        &&desktop::styleHarmonyOrigin(segmentView,1200,Boundary::beat,1)==1536,"Harmony launch origin ignored the available loop");
    options.harmony=dm::segmentHarmony(segmentView,768);
    const auto shifted=desktop::previewStylePattern(source,pattern,catalog,options,history);
    check(shifted.playback.notes.front().pitch==68,"Starting audition at the second Chord ignored its context");

    const auto& harmony=options.harmony.at(0);
    const auto& key=options.harmony.key;
    check(music::musicValuePitch(60,1,1,key,harmony)==62&&music::musicValuePitch(60,2,1,key,harmony)==65
        &&music::musicValuePitch(0x501f,6,1,key,harmony)==66&&music::musicValuePitch(0x5100,5,1,key,harmony)==62
        &&music::musicValuePitch(0x5100,9,1,key,harmony)==65&&music::musicValuePitch(0x5100,13,1,key,harmony)==65
        &&!music::musicValuePitch(0x5500,10,1,key,harmony)&&music::musicValuePitch(0x5500,14,1,key,harmony)==73
        &&music::musicValuePitch(127,2,1,key,harmony)==120,"Fixed, chord/scale fallback, accidental, or octave fold changed");

    const music::InversionRange range{60,72};
    check(music::musicValuePitch(0x6000,10,1,key,harmony,range)==65
        &&music::musicValuePitch(0x4000,10,1,key,harmony,range)==65
        &&music::musicValuePitch(77,0,1,key,harmony,range)==77,
        "Part inversion did not fold both sides by whole octaves or changed a Fixed note");
    dm::setStylePartInversion(style,0,{{48,60},false});
    options.harmony=dm::segmentHarmony(segmentView,0);
    options.followPerformanceHarmony=true;
    const auto bounded=desktop::previewStylePattern(project::Document(style),pattern,catalog,options,history);
    check(bounded.playback.notes[0].pitch==52&&bounded.playback.notes[1].pitch==56&&
        bounded.playback.notes.back().pitch==68&&bounded.playback.harmonicNotes[0].pitch.inversion==music::InversionRange{48,60},
        "Preview and performance harmony did not use the same saved Part boundaries");
}

void stylePlayerArrangement() {
    auto dls=testCollection();
    auto style=dm::newStyle("Rising Source");
    const auto band=dm::addStyleBand(style,"Main Left");
    dm::BandInstrument left;left.flags=0x63;left.pan=0;left.volume=127;
    dm::insertBandInstrument(dm::bandAt(style,band),left);
    dm::assignBandCollection(dm::bandAt(style,band),0,dls->root(),0);
    const auto low=dm::addStylePattern(style,"Quiet",0);
    const auto high=dm::addStylePattern(style,"Loud",0);
    dm::changeStylePattern(style,low,"Quiet",{{},1,0,49,0});
    dm::changeStylePattern(style,high,"Loud",{{},1,50,100,0});
    for(const auto index:{low,high}) {
        dm::changeStylePart(style,index,{"Relative",{},1,10});
        dm::insertStyleNote(style,index,{0,1536,1,0,0x5000,90,dm::stylePlayFromPart});
        dm::insertStyleNote(style,index,{4,768,2,-8,0x5000,100,dm::stylePlayFromPart});
    }
    const auto motif=dm::addStylePattern(style,"Right Accent",0,true);
    const auto owned=dm::setStyleMotifBand(style,motif,dm::bandAt(style,band));
    auto right=left;right.pan=127;
    dm::changeBandInstrument(dm::bandAt(style,owned),0,right);
    dm::assignBandCollection(dm::bandAt(style,owned),0,dls->root(),1);
    dm::insertStyleNote(style,motif,{0,192,1,0,76,120,0});
    dm::insertStyleNote(style,motif,{2,192,1,0,76,120,0});
    dm::changeStyleMotifSettings(style,motif,{1,0,384,768,1});

    auto map=dm::newChordMap("C to G");
    const auto c=dm::addChordMapNode(map,0),g=dm::addChordMapNode(map,7);
    dm::setChordMapConnection(map,c,{}, {0,75,8,8,g});
    dm::addChordMapSignpost(map,c,0x100);dm::addChordMapSignpost(map,g,0x200);
    auto harmony=dm::newSegment("Template");
    const auto signposts=dm::addTrack(harmony,dm::TrackType::signposts);
    dm::setSignpost(harmony,signposts,{}, {0,0x100});
    dm::setSignpost(harmony,signposts,{}, {6144,0x200});
    auto styleDoc=project::Document(style);
    auto mapDoc=project::Document(map);
    auto templateDoc=project::Document(harmony);
    const auto s=styleDoc.snapshot(),m=mapDoc.snapshot(),t=templateDoc.snapshot();
    auto catalog=desktop::snapshotCatalog({dls});
    dm::StylePlayerSettings settings;settings.seed=71;settings.motif=motif;settings.motifMeasure=3;
    const auto generated=desktop::composeStylePlayer("Four Bars",s,&m,&t,settings,catalog);
    check(generated.phrases.size()==4&&generated.phrases[0].pattern==low&&generated.phrases[1].pattern==low&&
        generated.phrases[2].pattern==high&&generated.phrases[3].pattern==high,
        "Rising did not use two Groove-compatible Patterns");
    for(std::size_t i=0;i<4;++i)check(generated.phrases[i].variations.front()==(i%2?2u:1u),
        "StylePlayer lost Variation history between phrases");
    const auto saved=generated.segment.encode();
    const project::Document restored(formats::Chunk::parse(saved));
    const auto recipe=dm::stylePlayerRecipe(restored.root());
    check(recipe&&recipe->settings==settings&&recipe->rule==dm::stylePlayerRuleVersion&&recipe->chordMap&&recipe->segment,
        "Saved StylePlayer recipe lost seed, rule version, or references");
    check(recipe->variations.size()==generated.phrases.size(),"StylePlayer lost its Pattern Variation snapshots");
    for(std::size_t i=0;i<recipe->variations.size();++i)
        check(recipe->variations[i].time==generated.phrases[i].time&&
            recipe->variations[i].channels==std::vector<music::ChannelVariation>{{0,i%2?2u:1u}},
            "StylePlayer did not save the actual PChannel Variation for the generated phrase");
    const auto refs=dm::inspectStyleReferences(restored.root());
    check(refs.size()==2&&refs[0].kind==dm::Kind::style&&refs[1].kind==dm::Kind::chordMap&&
        refs[0].source==recipe->style&&refs[1].source==*recipe->chordMap&&refs[0].time==0,
        "Generated Segment lacks native Style/ChordMap references");
    const auto commands=dm::inspectCommands(restored.root());
    check(commands.size()==4&&commands[0].groove==20&&commands[3].groove==80,
        "Shape did not write native Groove commands");
    const auto& view=restored.segment();
    check(view.notes.size()==7&&view.notes[0].note.pitch==60&&view.notes[1].note.time==3832&&
        view.notes[1].note.offset==-8&&view.notes[2].note.pitch==67&&view.notes[3].note.pitch==67,
        "Generated Sequence did not preserve pitch, timing, or signed offsets");
    check(view.notes[4].note.channel!=view.notes[2].note.channel&&view.notes[4].note.pitch==76&&
        view.notes[4].note.time==6144&&view.notes[6].note.time==6912,
        "Scheduled Motif lost its independent PChannel or repeat pass");
    const auto regenerated=desktop::composeStylePlayer("Four Bars",s,&m,&t,recipe->settings,catalog,
        formats::readGuid(restored.root().find("guid")->data,0));
    check(regenerated.segment.encode()==saved,"Regeneration after round-trip did not reproduce the Segment byte for byte");
    const auto autoMap=desktop::composeStylePlayer("No Template",s,&m,nullptr,settings,catalog);
    check(dm::inspectSegment(autoMap.segment).chords.front().events.size()==2,"StylePlayer could not traverse a map without a template");
    const auto material=desktop::segmentDls(view,{},catalog);
    engine::SegmentPlayback playback;
    playback.tempos=view.tempos;playback.length=view.length;playback.samples=material.samples;playback.routes=material.routes;
    playback.midi=view.midi;playback.channels=dm::bandChannels(view.bands);
    for(const auto& ref:view.notes)playback.notes.push_back(ref.note);
    engine::Renderer renderer;renderer.setPlan(playback.compile(48000));renderer.start(0);
    std::vector<float> l(214000),r(l.size());
    renderer.render(l.data(),r.data(),static_cast<int>(l.size()));
    check(l[500]>.01f&&std::abs(r[500])<1e-6f&&l[192500]>.01f&&r[192500]<-.01f&&
        r[205000]<-.01f&&std::abs(r[212000])<1e-6f,
        "Reloaded Segment did not render Primary and Motif independently through DLS");
}

void stylePlayerCommands() {
    auto style=dm::newStyle("Harmony compatibility");
    const auto normal=dm::addStylePattern(style,"Normal",0);
    const auto fill=dm::addStylePattern(style,"Fill",0);
    dm::changeStylePattern(style,fill,"Fill",{{},1,0,100,1});
    dm::insertStyleNote(style,normal,{0,192,1,0,60,96,0});
    dm::insertStyleNote(style,normal,{0,192,2,0,61,96,0});
    dm::setStylePartVariation(style,normal,0,0x20000000u|0x01200000u|1u|0x40000000u);
    dm::setStylePartVariation(style,normal,1,0x20000000u|0x01200000u|(1u<<8));
    dm::insertStyleNote(style,fill,{0,384,1,0,72,96,0});
    auto source=dm::newSegment("Authored commands");
    const auto chord=dm::addTrack(source,dm::TrackType::chords);
    dm::setChordEvent(source,chord,{}, {});
    dm::ChordEvent minor;minor.time=3072;minor.harmony.subChords[0].root=2;minor.harmony.subChords[0].chord=0x89;
    dm::setChordEvent(source,chord,{},minor);
    const auto command=dm::addTrack(source,dm::TrackType::commands);
    dm::setCommandEvent(source,command,{}, {6300,0,0,dm::StyleCommand::fill,65,0,2});
    const project::Document s(style),h(source);
    const auto harmony=h.snapshot();
    dm::StylePlayerSettings settings;settings.measures=3;
    const auto generated=desktop::composeStylePlayer("Command Song",s.snapshot(),nullptr,&harmony,settings,{});
    check(generated.phrases[0].variations[0]==1&&generated.phrases[1].variations[0]==2&&
        generated.phrases[2].pattern==fill,"Harmony compatibility or authored Fill did not select the intended Variation/Pattern");
    const auto output=dm::inspectSegment(generated.segment);
    check(output.notes.size()==3&&output.notes[0].note.pitch==60&&output.notes[1].note.pitch==61&&output.notes[2].note.pitch==72,
        "Chord-based Variation or Fill notes did not reach the Sequence");
    const auto commands=dm::inspectCommands(generated.segment);
    check(commands[2].command==dm::StyleCommand::fill&&commands[2].groove==65&&commands[2].repeat==2,
        "Authored Command did not survive generation");
}
}

int main(int argc,char** argv){try{
    check(argc==2,"Expected a Style playback test case");const std::string name=argv[1];
    if(name=="style_preview_timing")variationTiming();else if(name=="style_preview_motif")bandAndMotif();
    else if(name=="style_preview_harmony")harmonyPreview();
    else if(name=="style_player_arrangement")stylePlayerArrangement();
    else if(name=="style_player_commands")stylePlayerCommands();
    else if(name=="style_piano_roll")stylePianoRoll();
    else throw std::runtime_error("Unknown Style playback case");
    std::cout<<"PASS "<<name<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
