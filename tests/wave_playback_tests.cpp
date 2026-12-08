#include <producer/formats/dls_edit.h>
#include <producer/formats/audio_path.h>
#include <producer/formats/container.h>
#include <producer/formats/pcm_wave_output.h>
#include <producer/formats/wave_edit.h>
#include <producer/formats/wave_track.h>
#include <producer/project/session.h>
#include "../apps/desktop/src/playback/WavePlayback.h"
#include "../apps/desktop/src/playback/AudioExport.h"
#include "../apps/desktop/src/playback/WaveCapture.h"
#include "../apps/desktop/src/playback/SegmentPlayback.h"
#include <algorithm>
#include <bit>
#include <chrono>
#include <cmath>
#include <iostream>
#include <limits>
#include <random>
#include <stdexcept>
#include <thread>
using namespace producer;namespace dm=formats::directmusic;
namespace {
void check(bool v,const char* message){if(!v)throw std::runtime_error(message);}
template<class F>void rejects(F f){try{f();}catch(const std::exception&){return;}throw std::runtime_error("Invalid Wave operation accepted");}
struct ExportFolder {
    std::filesystem::path path=std::filesystem::temp_directory_path()/("producer-export-"+std::to_string(std::random_device{}()));
    ExportFolder(){check(std::filesystem::create_directory(path),"Unable to create export test directory");}
    ~ExportFolder(){std::error_code error;std::filesystem::remove_all(path,error);}
    void clean()const{for(const auto& f:std::filesystem::directory_iterator(path))
        check(!f.path().filename().string().starts_with(".producer-save-"),"Export left a temporary sibling");}
};
formats::Chunk stereo(){auto root=dm::newPcmWave("Stereo",48000,std::vector<float>(48000));auto& f=root.find("fmt ")->data;formats::put16(f,2,2);formats::put16(f,12,4);formats::put32(f,8,192000);auto& d=root.find("data")->data;d.resize(48000*4);for(std::size_t i=0;i<48000;++i){formats::put16(d,i*4,static_cast<std::uint16_t>(static_cast<std::int16_t>(10000*std::sin(i*.05))));formats::put16(d,i*4+2,static_cast<std::uint16_t>(static_cast<std::int16_t>(8000*std::cos(i*.04))));}return root;}
template<class C> auto& event(C& root,std::size_t track){return root.find("LIST","trkl")->children.at(track).find("LIST","wavt")->find("LIST","wavp")->find("LIST","wavi")->children[0];}
template<class C> auto& wavePart(C& root,dm::WavePartAddress at){
    auto& track=root.find("LIST","trkl")->children.at(at.track).find("LIST","wavt")->children;
    for(auto& part:track)if(part.id=="LIST"&&part.type=="wavp"&&at.part--==0)return part;
    throw std::runtime_error("Test Wave Part missing");
}
void document(){
    auto source=stereo();source.children.push_back(formats::leaf("xtra",{1,2,3}));source.children.back().padding=0xef;formats::Bytes smpl(36);formats::put32(smpl,12,60);source.children.push_back(formats::leaf("smpl",smpl));const auto before=source.encode();auto first=dm::makeWaveDocument(source,"波形"),second=dm::makeWaveDocument(source,"波形");check(source.encode()==before&&first.find("guid")->data!=source.find("guid")->data&&first.find("guid")->data!=second.find("guid")->data,"Wave import changed source or reused identity");check(first.find("data")->data==source.find("data")->data&&first.find("xtra")->encode()==source.find("xtra")->encode()&&dm::documentName(first)=="波形","Wave import lost PCM or opaque metadata");
    project::Document d(first);const auto old=d.bytes();d.apply("Sample",[](auto& root){auto sample=dm::waveParameters(root);sample.unityNote=67;sample.loopStart=20;sample.loopLength=100;dm::setPcmWaveSample(root,sample);});check(dm::waveParameters(d.root()).unityNote==67&&formats::read32(d.root().find("smpl")->data,12)==67,"Wave root key did not update both existing sampler contracts");check(d.undo()&&d.bytes()==old&&d.redo(),"Wave property history failed");
    project::Document placed(first);dm::WaveItem item;item.placement.offset=500000;item.loopStart=1000;item.loopEnd=3000;const std::vector<dm::WaveItem> refs{item};const auto unchanged=placed.bytes();for(const auto end:{2000u,2500u})rejects([&]{placed.apply("Invalid source trim",[&](auto& root){dm::trimPcmWave(root,0,end);desktop::validateWavePlacements(root,refs);});});check(placed.bytes()==unchanged&&!placed.canUndo(),"Source trim invalidated a Segment offset/loop or changed history");placed.apply("Valid source trim",[&](auto& root){dm::trimPcmWave(root,0,10000);desktop::validateWavePlacements(root,refs);});check(dm::inspectPcm(placed.root()).frames==10000&&placed.undo()&&placed.bytes()==unchanged,"Valid source trim/history was rejected");
    project::Session session("Wave Project");auto wave=std::make_shared<project::Document>(d);session.add(wave);const auto folder=std::filesystem::temp_directory_path()/("producer-wave-"+formats::decodeUtf16le(formats::utf16le(std::to_string(std::random_device{}()))));std::filesystem::create_directories(folder);session.save(folder/"Wave.pro");auto restored=project::Session::load(folder/"Wave.pro");check(restored.entries().size()==1&&restored.entries()[0].document&&restored.entries()[0].document->bytes()==wave->bytes(),"Owned Wave did not survive Project save/reload");std::filesystem::remove_all(folder);
}
void track(){
    const auto wave=stereo();auto root=dm::newSegment("Wave");const auto clock=dm::addWaveTrack(root,true,32),music=dm::addWaveTrack(root,false,48);dm::WavePlacement p{1000000,2000000,3000000,-600,100};dm::insertWaveItem(root,clock,0,wave,p);dm::insertWaveItem(root,music,0,wave,{768,0,1536,0,0});auto& e=event(root,clock);e.children.push_back(formats::leaf("xtra",{8,9,7}));e.children.back().padding=0xfc;auto& h=e.find("waih")->data;h.resize(71);h[12]=0xaa;formats::put64(h,32,0x12345678);formats::put32(h,48,999);h[70]=0xcd;const auto ref=e.find("LIST","DMRF")->encode(),opaque=e.find("xtra")->encode();
    const auto view=dm::inspectWaveItems(root);check(view.size()==2&&view[0].clockTime&&!view[1].clockTime&&view[0].placement.offset==2000000&&view[1].placement.time==768&&view[0].pchannel==32&&view[1].pchannel==48,"Wave clock domains or PChannels lost");
    auto loopSource=wave;
    auto sample=dm::waveParameters(loopSource);
    sample.loopStart=10;sample.loopLength=11;
    dm::setPcmWaveSample(loopSource,sample);
    const auto range=dm::waveSourceLoop(loopSource);
    check(range==dm::WaveLoopRange{10,20}&&!dm::waveSourceLoop(wave),"Wave source loop did not use an inclusive end");
    auto inherited=root;
    const auto inserted=dm::insertWaveItem(inherited,music,0,loopSource,{192,0,2225},1,range);
    const auto newItem=dm::inspectWaveItems(formats::Chunk::parse(inherited.encode())).back();
    check(newItem.address==dm::WaveAddress{music,0,inserted}&&!newItem.clockTime&&newItem.placement.time==192&&
        newItem.variations==1&&newItem.loopStart==10&&newItem.loopEnd==20&&newItem.designLoop==range,
        "Inserted music-time Wave lost its source loop");
    const auto inheritedBytes=inherited.encode();
    rejects([&]{dm::insertWaveItem(inherited,music,0,loopSource,{192,0,2225},1,dm::WaveLoopRange{20,10});});
    check(inherited.encode()==inheritedBytes,"Invalid source loop changed the Segment");
    auto loopDesign=root;
    dm::setWaveItemDesignLoop(loopDesign,{clock,0,0},*range);
    const auto off=dm::inspectWaveItems(formats::Chunk::parse(loopDesign.encode())).front();
    check(off.designLoop==range&&!off.loopStart&&!off.loopEnd&&
        event(loopDesign,clock).find("waih")->data==h,"Disabled Wave loop altered runtime placement");
    const auto& design=event(loopDesign,clock).find("wvcu")->data;
    check(design.size()==28&&formats::read32(design,4)==10&&formats::read32(design,8)==20&&
        formats::read32(design,20)==1&&formats::read32(design,24)==1,"Wave design loop used the wrong RIFF layout");
    auto expectedDesign=design;
    expectedDesign.push_back(0xfe);
    event(loopDesign,clock).find("wvcu")->data=expectedDesign;
    dm::setWaveItemDesignLoop(loopDesign,{clock,0,0},{15,25});
    formats::put32(expectedDesign,4,15);formats::put32(expectedDesign,8,25);
    check(event(loopDesign,clock).find("wvcu")->data==expectedDesign,"Wave loop overwrote other design bytes");
    project::Document doc(root);const auto before=doc.bytes();doc.apply("Placement",[&](auto& c){auto changed=p;changed.time=2500000;dm::changeWaveItem(c,{clock,0,0},changed,10,20);});const auto& saved=event(doc.root(),clock);check(saved.find("waih")->data[12]==0xaa&&formats::read64(saved.find("waih")->data,32)==0x12345678&&formats::read32(saved.find("waih")->data,48)==999&&saved.find("waih")->data.back()==0xcd&&saved.find("LIST","DMRF")->encode()==ref&&saved.find("xtra")->encode()==opaque,"Wave placement overwrote reserved/logical/extension/reference bytes");check(doc.undo()&&doc.bytes()==before&&doc.redo(),"Wave placement history failed");
    doc.apply("Delete",[&](auto& c){dm::deleteWaveItem(c,{clock,0,0});});check(dm::inspectWaveItems(doc.root()).size()==1,"Wave deletion changed another track");
    rejects([&]{doc.apply("Bad loop",[&](auto& c){dm::changeWaveItem(c,{music,0,0},{0,0,768,0,0},20,10);});});
    const auto musicBefore=doc.bytes();
    const auto placement=dm::inspectWaveItems(doc.root()).front().placement;
    auto expected=event(doc.root(),music);
    formats::put32(expected.find("waih")->data,48,static_cast<std::uint32_t>(-24));
    doc.apply("Belongs To",[&](auto& c){dm::changeWaveItem(c,{music,0,0},placement,0,0,{},{},-24);});
    check(dm::inspectWaveItems(doc.root()).front().logicalTime==-24&&event(doc.root(),music).encode()==expected.encode(),
        "Wave ownership did not round-trip as a signed tick or changed unrelated fields");
    check(doc.undo()&&doc.bytes()==musicBefore&&doc.redo(),"Wave ownership edit did not share document history");
    auto bad=root;event(bad,clock).find("LIST","DMRF")->find("guid")->data.resize(15);rejects([&]{project::Document d(bad);});
    auto& descriptor=*event(root,clock).find("LIST","DMRF");
    auto& refHeader=descriptor.find("refh")->data;
    refHeader.resize(24,0xe5);
    formats::put32(refHeader,16,0x80000013);
    descriptor.children.push_back(formats::leaf("file",formats::utf16le("Old Wave.wvp")));
    descriptor.children.push_back(formats::leaf("xtra",{0x29}));descriptor.children.back().padding=0x42;
    const auto originalHeader=event(root,clock).find("waih")->encode();
    const auto originalOpaque=descriptor.find("xtra")->encode();
    const auto replacement=dm::newPcmWave("Replacement",16000,std::vector<float>(16000,0.2f));
    project::Document reassigned(root);
    const auto originalBytes=reassigned.bytes();
    reassigned.apply("Change Wave Source",[&](auto& r){dm::assignWaveItemSource(r,{clock,0,0},replacement);});
    const auto& result=event(reassigned.root(),clock);
    const auto& newDescriptor=*result.find("LIST","DMRF");
    const auto& newRefHeader=newDescriptor.find("refh")->data;
    const auto newRef=dm::inspectWaveItems(reassigned.root()).front().reference;
    check(newRef.identity==dm::objectIdentity(replacement)&&newRef.filename.empty()
        &&formats::read32(newRefHeader,16)==0x80000003&&newRefHeader.back()==0xe5
        &&newDescriptor.find("xtra")->encode()==originalOpaque&&result.find("waih")->encode()==originalHeader,
        "Source replacement changed placement, reused a stale file, or discarded opaque descriptor data");
    check(!reassigned.apply("Select same source",[&](auto& r){dm::assignWaveItemSource(r,{clock,0,0},replacement);})
        &&reassigned.undo()&&reassigned.bytes()==originalBytes&&reassigned.redo(),
        "Wave source replacement did not preserve exact Undo or no-op selection");
}
void timelineEdit(){
    const auto wave=stereo();
    auto root=dm::newSegment("Wave timeline");
    dm::setSegmentSettings(root,{1600,100,100,400,2});
    std::size_t tempoTrack=0;
    for(const auto& t:dm::inspectSegment(root).tracks)if(t.classId==0xd2ac2885)tempoTrack=t.index;
    dm::setTempoEvent(root,tempoTrack,{},{768,60});
    const auto clock=dm::addWaveTrack(root,true,32),musical=dm::addWaveTrack(root,false,48);
    dm::insertWaveItem(root,clock,0,wave,{2500123,1000000,5000000,-600,100});
    dm::insertWaveItem(root,musical,0,wave,{768,500000,384,0,0});
    auto& wav=event(root,clock);
    wav.children.push_back(formats::leaf("JUNK",{1,8,4}));wav.children.back().padding=0xb4;
    auto& header=wav.find("waih")->data;header.resize(72,0x65);
    formats::put64(header,32,321);formats::put32(header,48,123);formats::put32(header,52,40);formats::put32(header,56,640);
    project::Document doc(root);
    const auto before=doc.bytes();
    const auto tempo=music::TempoMap(doc.segment().tempos);
    const auto items=dm::inspectWaveItems(doc.root());
    check(dm::waveTimelineSpan(items[0],tempo)==std::pair<music::Tick,music::Tick>{384,960},"Clock placement did not span the tempo change");
    const auto move=dm::wavePlacementAt(items[0],tempo,1536,false,false);
    check(move.time==15000000&&move.duration==5000000&&move.offset==1000000,"Clock move converted duration or source offset to ticks");
    const auto freeMove=dm::wavePlacementAt(items[0],tempo,1536,false,true);
    check(freeMove.time==15000123,"Unsnapped clock move lost the native sub-tick offset");
    const auto moveMusic=dm::wavePlacementAt(items[1],tempo,1536,false,false);
    check(moveMusic.time==1536&&moveMusic.duration==384&&moveMusic.offset==500000,"Music-time move converted duration or source offset");
    doc.apply("Move Wave",[&](auto& r){dm::placeWaveOnTimeline(r,items[0].address,move.time,move.duration);});
    const auto moved=dm::inspectWaveItems(doc.root()).front();
    check(doc.segment().length==1920&&doc.segment().loopStart==100&&doc.segment().loopEnd==400&&doc.segment().repeats==2,"Wave move changed loop settings or failed to extend the Segment");
    const auto resize=dm::wavePlacementAt(moved,tempo,2304,true,false);
    check(resize.time==15000000&&resize.duration==10000000&&resize.offset==1000000,"Resize shifted onset or source offset");
    const auto minimum=dm::wavePlacementAt(moved,tempo,0,true,false);
    check(minimum.time==moved.placement.time&&minimum.duration==1,"Resizing before the start did not clamp to a positive duration");
    doc.apply("Resize Wave",[&](auto& r){dm::placeWaveOnTimeline(r,moved.address,resize.time,resize.duration+1);});
    check(doc.segment().length==2305,"Clock-time extension truncated the final sub-tick");
    auto restored=event(doc.root(),clock);
    formats::put64(restored.find("waih")->data,16,2500123);formats::put64(restored.find("waih")->data,40,5000000);
    check(restored.encode()==wav.encode(),"Timeline gesture changed opaque fields, padding, loop or source identity");
    check(event(doc.root(),musical).encode()==event(root,musical).encode(),"Timeline gesture changed another Wave item");
    const auto resized=doc.bytes();
    check(doc.undo()&&doc.undo()&&doc.bytes()==before&&doc.redo()&&doc.redo()&&doc.bytes()==resized,"Wave placement and Segment extension did not share history");
    rejects([&]{doc.apply("Bad placement",[&](auto& r){dm::placeWaveOnTimeline(r,moved.address,INT64_MAX,100);});});
    check(doc.bytes()==resized,"Invalid timeline placement changed the document");
    const auto clips=desktop::segmentWaves(doc,{std::make_shared<project::Document>(wave)}).clips;
    const auto plan=engine::RenderPlan::compile({},tempo,doc.segment().length,48000,{}, {},{}, {},clips);
    check(plan.waves[0].startFrame==72000&&plan.waves[0].endFrame==120000&&std::abs(plan.waves[0].startPhase-4800)<1e-9,"Timeline edits did not reach the render plan");
    auto clipped=root;dm::setSegmentSettings(clipped,{800,100,100,400,2});
    const auto unchanged=clipped.encode();
    dm::placeWaveOnTimeline(clipped,items[0].address,items[0].placement.time,items[0].placement.duration);
    check(clipped.encode()==unchanged,"An unchanged placement extended a pre-existing clipped event");
}
void waveParts(){
    auto root=dm::newSegment("Wave Parts");auto source=std::make_shared<project::Document>(stereo());
    const auto track=dm::addWaveTrack(root);
    const dm::WavePartAddress first{track,0};
    dm::insertWaveItem(root,track,0,source->root(),{0,0,10000000,0,0});
    const auto second=dm::addWavePart(root,track);
    const auto third=dm::addWavePart(root,track,{32,1,-300});
    auto values=dm::inspectWaveParts(root);
    check(values.size()==3&&values[0].eventCount==1&&!values[0].canDelete&&values[1].canDelete
        &&values[1].index==1&&values[2].index==0&&values[2].settings.pchannel==32,"Part lane order or native identity was lost");
    check(!values[0].view.expanded&&!values[0].view.visibleVariations&&!values[0].view.layerHeight,
        "Missing display data was mistaken for an explicit mask");
    auto withDisplay=root;
    auto& display=wavePart(withDisplay,first).children.emplace_back(
        formats::container("LIST","wplu",{formats::leaf("wpcu",formats::Bytes(56))})).children.front().data;
    formats::put32(display,0,3);
    formats::putDouble(display,8,0.41);
    auto view=dm::inspectWaveParts(withDisplay).front().view;
    check(view.expanded==true&&view.visibleVariations==3&&view.layerHeight==41,
        "Original Wave Part expanded state, layer zoom or display mask was lost");
    formats::put32(display,24,1);
    check(dm::inspectWaveParts(withDisplay).front().view.expanded==false,"Original minimized Wave Part was expanded");
    formats::put32(display,24,2);
    check(!dm::inspectWaveParts(withDisplay).front().view.expanded.has_value(),"Unknown Wave Part mode was treated as supported");
    formats::putDouble(display,8,0.0);
    check(!dm::inspectWaveParts(withDisplay).front().view.layerHeight,"Invalid layer zoom overrode the default");
    display.resize(4);
    view=dm::inspectWaveParts(withDisplay).front().view;
    check(!view.expanded&&view.visibleVariations==3&&!view.layerHeight,"Short Wave Part display data lost its valid mask");
    const auto displayBefore=display;
    const auto eventBefore=event(withDisplay,track).encode();
    dm::setWavePartName(withDisplay,first,"Cow 🎵");
    dm::setWaveTrackAttenuation(withDisplay,track,-250);
    const auto renamed=dm::inspectWaveParts(withDisplay).front();
    check(renamed.name=="Cow 🎵"&&dm::waveTrackAttenuation(withDisplay,track)==-250,
        "Wave Part name or track attenuation did not round trip");
    check(wavePart(withDisplay,first).find("LIST","wplu")->find("wpcu")->data==displayBefore
        &&event(withDisplay,track).encode()==eventBefore,"Wave Track Properties damaged the display or placement");
    auto& design=*wavePart(withDisplay,first).find("LIST","wplu");
    design.children.push_back(formats::leaf("test",{0xa5,0x5a}));
    auto& opaque=design.find("wpcu")->data;
    opaque.resize(60,0xca);
    const auto otherPart=wavePart(withDisplay,second).encode();
    auto expected=opaque;
    formats::put32(expected,0,0);
    dm::setWavePartVisibleVariations(withDisplay,{first,0,true});
    check(opaque==expected&&design.find("test")->data==formats::Bytes{0xa5,0x5a}&&
        wavePart(withDisplay,second).encode()==otherPart,"Changing the display mask damaged unrelated design data or Part");
    opaque.resize(3);
    dm::setWavePartVisibleVariations(withDisplay,{first,2,true});
    check(opaque.size()==4&&formats::read32(opaque,0)==2,"Short display data did not retain a complete mask");
    {
        project::Document authored(root);
        const auto bytes=authored.bytes();
        const auto initialRevision=authored.revision(), playbackRevision=authored.playbackRevision();
        const std::array displayUpdates{dm::WavePartVisibility{first,1,true}};
        check(authored.setWavePartVisibility(displayUpdates)&&authored.dirty()&&
            authored.revision()>initialRevision&&authored.playbackRevision()==playbackRevision,"Display edit affected playback or was not tracked");
        const auto& savedDisplay=wavePart(authored.root(),first).find("LIST","wplu")->find("wpcu")->data;
        check(savedDisplay.size()==56&&formats::read32(savedDisplay,0)==1&&
            formats::read32(savedDisplay,24)==0&&savedDisplay[40]==0,"New display data is incompatible with the original layout");
        check(authored.undo()&&!authored.dirty()&&authored.bytes()==bytes&&authored.redo()&&
            authored.playbackRevision()==playbackRevision,"Display history affected playback or failed to restore the input");
        check(authored.apply("Move Wave",[&](auto& r){dm::placeWaveOnTimeline(r,{track,0,0},1,10000000);})&&
            authored.playbackRevision()>playbackRevision,"Wave placement failed to invalidate playback");
    }
    auto& ph=wavePart(root,first).find("waph")->data;ph.resize(28,0xca);formats::put32(ph,12,23);formats::put32(ph,16,2);
    const auto waveBefore=event(root,track).encode();
    project::Document document(root);
    const auto before=document.bytes();
    document.apply("Change Part",[&](auto& r){dm::changeWavePart(r,first,{32,1,-600});});
    values=dm::inspectWaveParts(document.root());
    const auto& after=wavePart(document.root(),first).find("waph")->data;
    check(values[0].index==1&&values[0].settings.pchannel==32&&values[0].settings.volume==-600
        &&formats::read32(after,12)==23&&formats::read32(after,16)==2&&after.back()==0xca
        &&event(document.root(),track).encode()==waveBefore,"Part edit overwrote an event, collided with dwIndex, or lost native metadata");
    const auto waves=desktop::segmentWaves(document,{source});
    check(waves.clips.size()==1&&waves.clips[0].pchannel==32&&std::abs(waves.clips[0].gain-std::pow(10.,-.3))<1e-12,"Part routing and volume did not reach playback");
    document.apply("Delete Empty Part",[&](auto& r){dm::deleteEmptyWavePart(r,second);});
    values=dm::inspectWaveParts(document.root());
    check(values.size()==2&&values[1].settings.pchannel==32&&values[1].index==0,"Removing an empty Part changed another Part's native index");
    const auto afterDelete=document.bytes();
    rejects([&]{document.apply("Cannot delete populated Part",[&](auto& r){dm::deleteEmptyWavePart(r,first);});});
    check(document.bytes()==afterDelete,"Failed Part removal changed RIFF bytes");
    check(document.undo()&&document.undo()&&document.bytes()==before&&document.redo()&&document.redo()&&document.bytes()==afterDelete,"Wave Part history did not preserve bytes");
    document.apply("Mask out variation 1",[&](auto& r){dm::changeWavePart(r,first,{32,2,-600});});
    check(desktop::segmentWaves(document,{source}).clips.empty()&&event(document.root(),track).encode()==waveBefore,"Part variation changes did not preserve the event and mute the inactive variation");
    auto metadata=root;wavePart(metadata,second).find("LIST","wavi")->children.push_back(formats::leaf("xtra",{9}));
    rejects([&]{dm::deleteEmptyWavePart(metadata,second);});
    check(dm::inspectWaveParts(metadata)[1].eventCount==0&&!dm::inspectWaveParts(metadata)[1].canDelete,"Empty Part with opaque children was offered for deletion");

    auto layered=dm::newSegment("Wave Layers");
    const auto layerTrack=dm::addWaveTrack(layered);
    const dm::WavePartAddress layerPart{layerTrack,0};
    const dm::WaveAddress layerItem{layerTrack,0,0};
    dm::insertWaveItem(layered,layerTrack,0,source->root(),{0,0,10000000,0,0});
    auto& native=event(layered,layerTrack);
    auto& header=native.find("waih")->data;
    formats::put64(header,32,0x1234);
    native.children.push_back(formats::leaf("xtra",{1,2,3}));native.children.back().padding=0x7d;
    const auto originalEvent=native;
    project::Document layers(layered);
    const auto originalBytes=layers.bytes();
    layers.apply("Move to trailing layer",[&](auto& r){dm::setWaveItemLayer(r,layerItem,1);});
    check(dm::inspectWaveItems(layers.root())[0].layer==1&&dm::inspectWaveParts(layers.root())[0].layers==2,
        "Using the trailing row did not create a named layer");
    auto legacy=layers.root();
    auto& legacyItem=event(legacy,layerTrack);
    legacyItem.children.push_back(*wavePart(legacy,layerPart).find("qWLd"));
    formats::put32(legacyItem.find("qWLd")->data,20,1);
    formats::put32(legacyItem.find("wvcu")->data,0,0);
    check(dm::inspectWaveItems(legacy)[0].layer==1,"Legacy Mac item layer was not restored");
    dm::setWaveItemLayer(legacy,layerItem,0);
    check(formats::read32(event(legacy,layerTrack).find("qWLd")->data,20)==0
        &&formats::read32(event(legacy,layerTrack).find("wvcu")->data,0)==0,
        "Updating a legacy Mac item did not synchronize both layers");
    layers.apply("Insert above layer b",[&](auto& r){dm::insertWaveLayer(r,layerPart,1);});
    const auto shifted=dm::inspectWaveItems(layers.root());
    auto revised=event(layers.root(),layerTrack);
    check(!revised.find("qWLd")&&formats::read32(revised.find("wvcu")->data,0)==2,
        "New layer was not stored in Producer's native item field");
    std::erase_if(revised.children,[](const auto& c){return c.id=="wvcu";});
    check(shifted[0].layer==2&&dm::inspectWaveParts(layers.root())[0].layers==3&&revised.encode()==originalEvent.encode(),
        "Layer insertion did not renumber items or touched the runtime event");
    auto copy=dm::copyWaveItem(layers.root(),layerItem);
    layers.apply("Paste layers",[&](auto& r){dm::pasteWaveItem(r,layerPart,copy,1536);});
    check(dm::inspectWaveItems(layers.root())[1].layer==2,"Wave paste dropped the source layer");
    check(layers.undo()&&layers.undo()&&layers.undo()&&layers.bytes()==originalBytes,"Wave layer Undo changed the source document");
    auto unknown=layered;event(unknown,layerTrack).children.push_back(formats::leaf("qWLd",{1,2,3}));
    const auto unknownBytes=unknown.encode();
    rejects([&]{dm::insertWaveLayer(unknown,layerPart,0);});
    check(unknown.encode()==unknownBytes,"Inserting a layer changed unknown authoring data");
    (void)third;
}
void waveClipboard(){
    auto root=dm::newSegment("Wave clipboard");
    dm::setSegmentSettings(root,{3072,0,0,0,0});
    auto source=std::make_shared<project::Document>(stereo());
    const auto clock=dm::addWaveTrack(root),musicTrack=dm::addWaveTrack(root,false);
    dm::insertWaveItem(root,clock,0,source->root(),{1250000,500000,2500000,-100,100});
    dm::insertWaveItem(root,musicTrack,0,source->root(),{768,1500000,384,0,0});
    auto& original=event(root,clock);original.children.push_back(formats::leaf("xtra",{5,7,9}));original.children.back().padding=0x9e;
    auto& h=original.find("waih")->data;h.resize(71,0xfe);formats::put64(h,32,765);formats::put32(h,48,61);formats::put32(h,52,100);formats::put32(h,56,1500);
    const auto compatible=dm::addWavePart(root,clock);
    const auto incompatible=dm::addWavePart(root,clock,{48,UINT32_MAX,-200});
    project::Document doc(root);
    const auto clipboard=dm::copyWaveItem(doc.root(),{clock,0,0});
    const auto initial=doc.bytes();
    rejects([&]{doc.apply("Wrong clock",[&](auto& r){dm::pasteWaveItem(r,{musicTrack,0},clipboard,0);});});
    rejects([&]{doc.apply("Wrong Part",[&](auto& r){dm::pasteWaveItem(r,incompatible,clipboard,0);});});
    rejects([&]{doc.apply("Overflow",[&](auto& r){dm::pasteWaveItem(r,compatible,clipboard,INT32_MAX);});});
    check(doc.bytes()==initial&&!doc.canUndo(),"Failed Wave paste changed the document or history");
    doc.apply("Cut",[&](auto& r){dm::deleteWaveItem(r,{clock,0,0});});
    const auto cut=doc.bytes();
    doc.apply("Paste",[&](auto& r){check(dm::pasteWaveItem(r,compatible,clipboard,3072)==dm::WaveAddress{clock,compatible.part,0},"Pasted into the wrong Part");});
    auto expected=original;formats::put64(expected.find("waih")->data,16,20000000);
    const auto& pasted=wavePart(doc.root(),compatible).find("LIST","wavi")->children.front();
    check(pasted.encode()==expected.encode()&&doc.segment().length==3456,"Wave paste changed retained metadata or clipped the tail");
    const auto afterPaste=doc.bytes();
    check(doc.undo()&&doc.bytes()==cut&&doc.undo()&&doc.bytes()==initial&&doc.redo()&&doc.redo()&&doc.bytes()==afterPaste,"Cut and paste did not use separate single history entries");
    const auto musicCopy=dm::copyWaveItem(doc.root(),{musicTrack,0,0});
    doc.apply("Music-time paste",[&](auto& r){dm::pasteWaveItem(r,{musicTrack,0},musicCopy,1920);});
    auto waves=desktop::segmentWaves(doc,{source});
    auto plan=engine::RenderPlan::compile({},music::TempoMap(doc.segment().tempos),doc.segment().length,48000,{}, {},{}, {},std::move(waves.clips));
    check(plan.waves.size()==3&&plan.waves[0].startFrame==96000&&plan.waves[0].endFrame==108000&&plan.waves[0].loopLength==1401
        &&plan.waves[2].startFrame==60000&&plan.waves[2].endFrame==72000&&plan.waves[2].startPhase==7200,"Pasted Wave timing, source offset or loop did not reach playback");

    auto transferred=root;
    const dm::WavePartAddress target{musicTrack,0};
    const auto beforeTransfer=transferred.encode();
    rejects([&]{dm::moveWaveToPart(transferred,{clock,0,0},target,dm::waveLayerLimit,{1920,500000,384,-100,100});});
    check(transferred.encode()==beforeTransfer,"Invalid destination removed or changed the Wave source");
    project::Document moving(transferred);
    dm::WaveAddress address;
    moving.apply("Move Wave to another Part",[&](auto& r){
        address=dm::moveWaveToPart(r,{clock,0,0},target,1,{1920,500000,384,-100,100},1536);
    });
    const auto movedItems=dm::inspectWaveItems(moving.root());
    const auto& moved=movedItems.back();
    const auto& movedChunk=wavePart(moving.root(),target).find("LIST","wavi")->children.back();
    auto movedHeader=original.find("waih")->data;
    formats::put64(movedHeader,16,1920);
    formats::put64(movedHeader,40,384);
    formats::put32(movedHeader,48,1536);
    check(movedItems.size()==2&&moved.address==address&&address==dm::WaveAddress{musicTrack,0,1}&&
        !moved.clockTime&&moved.layer==1&&movedChunk.find("waih")->data==movedHeader&&
        movedChunk.find("xtra")->encode()==original.find("xtra")->encode()&&
        movedChunk.find("LIST","DMRF")->encode()==original.find("LIST","DMRF")->encode(),
        "Part move did not preserve source metadata and update placement atomically");
    const auto afterTransfer=moving.bytes();
    check(moving.undo()&&moving.bytes()==beforeTransfer&&moving.redo()&&moving.bytes()==afterTransfer,
        "Wave Part move did not restore exact Undo and Redo bytes");
}
void waveSelection(){
    const auto source=stereo();
    auto root=dm::newSegment("Wave selection");
    dm::setSegmentSettings(root,{3072,0,0,0,0});
    const auto clock=dm::addWaveTrack(root), musical=dm::addWaveTrack(root,false);
    dm::insertWaveItem(root,clock,0,source,{1250001,0,2500000,-100,100});
    dm::insertWaveItem(root,clock,0,source,{2500123,500000,2500000,0,0});
    dm::insertWaveItem(root,clock,0,source,{5000000,0,2500000,0,0});
    dm::insertWaveItem(root,musical,0,source,{768,0,384,0,0});
    const auto target=dm::addWavePart(root,clock);
    const dm::WaveAddress first{clock,0,0},second{clock,0,1},third{clock,0,2},other{musical,0,0};
    const auto original=root.encode();
    const dm::WavePosition invalid[]{{first,9000000,2500000},{other,1920,-1}};
    rejects([&]{dm::placeWavesOnTimeline(root,invalid);});
    const dm::WaveAddress stale[]{first,{musical,0,4}};
    rejects([&]{dm::deleteWaveItems(root,stale);});
    const dm::WaveClipboard incompatible[]{dm::copyWaveItem(root,first),dm::copyWaveItem(root,other)};
    rejects([&]{dm::pasteWaveItems(root,target,incompatible,3072);});
    check(root.encode()==original,"A failed batch changed RIFF bytes");

    project::Document document(root);
    const dm::WavePosition moved[]{{first,10250001,2500000},{other,4608,384}};
    document.apply("Move Selection",[&](auto& r){dm::placeWavesOnTimeline(r,moved);});
    auto items=dm::inspectWaveItems(document.root());
    check(items[0].placement.time==10250001&&items[3].placement.time==4608&&document.segment().length==4992,
          "Group move did not apply both time domains and extend the Segment");
    check(items[1].placement.time==2500123&&items[2].placement.time==5000000,"Group move changed unselected events");
    check(document.undo()&&document.bytes()==original,"Group move was not one Undo");

    const auto originalMusicItem=dm::inspectWaveItems(document.root()).back();
    const auto musicMeter=dm::trackMeter(document.segment(),musical);
    auto linkedStart=originalMusicItem;
    linkedStart.logicalTime=768;
    check(dm::waveLogicalTimeAfterMove(linkedStart,musicMeter,3072)==3072&&
          dm::waveLogicalTimeAfterMove(linkedStart,musicMeter,960)==768&&
          dm::waveLogicalTimeAfterMove(originalMusicItem,musicMeter,4032)==3072,
        "Music Time move did not preserve the logical beat offset");
    const dm::WavePosition musicMove{other,4032,384,dm::waveLogicalTimeAfterMove(linkedStart,musicMeter,4032)};
    document.apply("Move to a later grid in the beat",[&](auto& r){dm::placeWavesOnTimeline(r,{&musicMove,1});});
    const auto musicItem=dm::inspectWaveItems(document.root()).back();
    check(musicItem.placement.time==4032&&musicItem.logicalTime==3840&&musicItem.placement.duration==384,
        "A move with a separate logical beat did not preserve the Wave duration");
    auto restoredMusic=event(document.root(),musical);
    formats::put64(restoredMusic.find("waih")->data,16,768);
    formats::put32(restoredMusic.find("waih")->data,48,0);
    check(restoredMusic.encode()==event(root,musical).encode()&&document.undo()&&document.bytes()==original,
        "Music Wave move changed fields outside the two starts or did not undo both");

    const dm::WaveAddress selection[]{second,first};
    const auto copied=dm::copyWaveItems(root,selection);
    document.apply("Paste Selection",[&](auto& r){
        check(dm::pasteWaveItems(r,target,copied,3072)==std::vector<dm::WaveAddress>{{clock,target.part,0},{clock,target.part,1}},
              "Paste returned the wrong destination addresses");
    });
    items=dm::inspectWaveItems(document.root());
    check(items[3].placement.time==21250122&&items[3].placement.offset==500000&&items[4].placement.time==20000000,
          "Batch paste lost the native interval or source offset");
    const auto pasted=document.bytes();
    const dm::WaveAddress removed[]{first,third,other,first};
    document.apply("Cut Selection",[&](auto& r){dm::deleteWaveItems(r,removed);});
    items=dm::inspectWaveItems(document.root());
    check(items.size()==3&&items[0].placement.time==2500123&&items[1].placement.time==21250122,
          "Batch deletion shifted an unselected event or deleted a duplicate twice");
    check(document.undo()&&document.bytes()==pasted,"Batch cut was not one Undo");
}
void waveVariations(){
    const auto positive=std::make_shared<project::Document>(dm::newPcmWave("Positive",48000,std::vector<float>(480,.25f)));
    const auto negative=std::make_shared<project::Document>(dm::newPcmWave("Negative",48000,std::vector<float>(480,-.125f)));
    const auto missing=dm::newPcmWave("Missing",48000,std::vector<float>(480,.5f));
    auto root=dm::newSegment("Variations");
    const auto track=dm::addWaveTrack(root);
    constexpr std::uint32_t last=1u<<31;
    const dm::WavePlacement placement{0,0,100000,0,0};
    dm::insertWaveItem(root,track,0,positive->root(),placement,1);
    dm::insertWaveItem(root,track,0,negative->root(),placement,2);
    dm::insertWaveItem(root,track,0,missing,placement,4);
    auto& header=event(root,track).find("waih")->data;
    header.resize(72,0xa9);
    formats::put32(header,64,0);
    const auto retained=event(root,track).encode();
    dm::changeWaveItem(root,{track,0,1},placement,0,0,last);
    dm::changeWavePart(root,{track,0},{0,1|last,0});
    const auto initial=root.encode();
    rejects([&]{dm::changeWaveItem(root,{track,0,1},placement,0,0,2);});
    check(root.encode()==initial&&event(root,track).encode()==retained,"Variation editing rewrote an unrelated native event");
    project::Document segment(root);
    check(desktop::segmentWaves(segment,{positive,negative},2).clips.empty(),"Disabled Part variation still selected a Wave");
    check(desktop::segmentWaves(segment,{positive,negative},UINT32_MAX).clips.size()==2,"Enabled variations were not all available for validation");

    ExportFolder folder;
    desktop::AudioExportRequest request{segment.snapshot(),{positive->snapshot(),negative->snapshot()},0,15,48000,folder.path/"First.wav"};
    check(desktop::exportAudio(request),"Variation 1 export failed");
    const auto first=formats::Chunk::parse(formats::readFile(request.destination));
    request.waveVariations=last;request.destination=folder.path/"Last.wav";
    check(desktop::exportAudio(request),"Variation 32 export failed");
    const auto selected=formats::Chunk::parse(formats::readFile(request.destination));
    const auto& a=first.find("data")->data;const auto& b=selected.find("data")->data;
    check(a.size()==1876&&a.size()==b.size(),"Variation changed the export range");
    const auto output=[](double source){return std::lround(32768*std::tanh(source*std::sqrt(.5)*.45));};
    for(std::size_t i=0;i<a.size();i+=2) {
        check(std::abs(std::bit_cast<std::int16_t>(formats::read16(a,i))-output(.25))<=1
            &&std::abs(std::bit_cast<std::int16_t>(formats::read16(b,i))-output(-.125))<=1,
              "Export did not render the requested Variation's PCM");
    }
    check(segment.bytes()==initial,"Selecting an audible Variation changed Segment bytes");

    auto authored=root;
    auto& authoredHeader=event(authored,track).find("waih")->data;
    formats::put32(authoredHeader,8,1|2|last);
    const dm::WaveAddress target{track,0,0};
    const auto beforeEdit=authored.encode();
    rejects([&]{dm::setWaveItemVariations(authored,target,0);});
    rejects([&]{dm::setWaveItemVariations(authored,target,2);});
    check(authored.encode()==beforeEdit,"Invalid membership edit changed the Wave");
    dm::setWaveItemVariations(authored,target,last);
    auto expected=formats::Chunk::parse(beforeEdit);
    formats::put32(event(expected,track).find("waih")->data,8,2|last);
    check(authored.encode()==expected.encode(),"Membership edit changed unrelated bits or fields");
    const project::Document reloaded(formats::Chunk::parse(authored.encode()));
    check(desktop::segmentWaves(reloaded,{positive,negative},1).clips.empty()
        &&desktop::segmentWaves(reloaded,{positive,negative},last).clips.size()==2,
        "Saved membership edit did not exclude the removed Variation from playback");
    const dm::WavePartAddress part{track,0};
    const auto beforeMerge=authored.encode();
    for(const auto mask:{0u,1u,1u|2u})rejects([&]{dm::mergeWaveVariations(authored,part,mask);});
    check(authored.encode()==beforeMerge,"Unavailable merge changed Wave membership");
    project::Document merged(authored);
    check(merged.apply("Merge Wave Variations",[&](auto& root){dm::mergeWaveVariations(root,part,1|last);}),
        "Merging active Variations did not create an edit");
    const auto mergedItems=dm::inspectWaveItems(merged.root());
    check(mergedItems[0].variations==(1|2|last)&&mergedItems[1].variations==(1|last)
        &&mergedItems[2].variations==4&&desktop::segmentWaves(merged,{positive,negative},1).clips.size()==2,
        "Merging active Variations did not keep inactive Wave memberships");
    check(!merged.apply("Merge again",[&](auto& root){dm::mergeWaveVariations(root,part,1|last);})
        &&merged.undo()&&merged.bytes()==beforeMerge,"Merge was not idempotent or a single Undo");
}
void waveAutoVariations(){
    const auto positive=std::make_shared<project::Document>(dm::newPcmWave("Positive",48000,std::vector<float>(480,.25f)));
    const auto negative=std::make_shared<project::Document>(dm::newPcmWave("Negative",48000,std::vector<float>(480,-.125f)));
    auto root=dm::newSegment("Automatic Variations");
    const auto first=dm::addWaveTrack(root),second=dm::addWaveTrack(root),independent=dm::addWaveTrack(root);
    const dm::WavePartAddress a{first,0},b{second,0},c{independent,0};
    const auto configure=[&](dm::WavePartAddress part,std::uint32_t mask,std::uint32_t lock,dm::WaveVariationMode mode){
        dm::changeWavePart(root,part,{0,mask,0},dm::WaveVariationSettings{lock,static_cast<std::uint32_t>(mode)});
    };
    using Mode=dm::WaveVariationMode;
    auto& partHeader=wavePart(root,a).find("waph")->data;
    partHeader.resize(25,0xb4);formats::put32(partHeader,16,0x100);
    auto& trackHeader=root.find("LIST","trkl")->children[first].find("LIST","wavt")->find("wath")->data;
    trackHeader.resize(9,0xfe);formats::put32(trackHeader,4,0x100);
    configure(a,1|2|8,9,Mode::sequential);
    configure(b,2|8|16,9,Mode::randomRow);
    configure(c,1|4,0,Mode::sequential);
    dm::setWaveTrackPersistControl(root,first,true);
    const auto parts=dm::inspectWaveParts(root);
    check(parts[0].variation.lock==9&&parts[0].trackFlags==0x102&&partHeader.back()==0xb4&&trackHeader.back()==0xfe
        &&formats::read32(partHeader,16)==0x100,"Wave controls changed opaque header fields");
    const dm::WavePlacement atZero{0,0,100000,0,0},atNext{100000,0,100000,0,0};
    dm::insertWaveItem(root,first,0,positive->root(),atZero,2);
    dm::insertWaveItem(root,first,0,negative->root(),atZero,8);
    dm::insertWaveItem(root,second,0,positive->root(),atNext,2);
    dm::insertWaveItem(root,second,0,negative->root(),atNext,8);
    dm::insertWaveItem(root,independent,0,positive->root(),{200000,0,100000,0,0},1);
    const auto items=dm::inspectWaveItems(root);
    desktop::WaveVariationState state(317);
    auto preview=state;
    const auto heard=state.advance(root);
    check(heard.forItem(items[0])==2&&heard.forItem(items[2])==2&&heard.forItem(items[4])==1,
          "Lock did not select the first common Variation across tracks");
    check(preview.advance(root).forItem(items[0])==2,"Preview consumed a playback selection");
    const auto next=state.advance(root);
    check(next.forItem(items[0])==8&&next.forItem(items[2])==8&&next.forItem(items[4])==1,
          "Persistent selection did not advance, or nonpersistent Part did not reset");
    check(state.advance(root).forItem(items[0])==2,"Sequential mode failed to wrap");
    const auto clips=desktop::segmentWaves(project::Document(root),{positive,negative},next).clips;
    check(clips.size()==3&&clips[0].left->front()==-.125f&&clips[1].left==clips[0].left&&clips[2].left->front()==.25f,
          "Lock decisions did not reach independent Wave playback clips");

    desktop::WaveVariationState auditionState(317);
    const desktop::WavePartAudition audition{b,8};
    const auto auditioned=auditionState.advance(root,{},audition);
    check(auditioned.forItem(items[0])==8&&auditioned.forItem(items[2])==8&&auditioned.forItem(items[4])==1,
          "Wave Part audition did not restrict the locked Parts to the visible Variation");
    const auto allHidden=auditionState.advance(root,{},desktop::WavePartAudition{b,0});
    check(allHidden.forItem(items[0])==0&&allHidden.forItem(items[2])==0&&allHidden.forItem(items[4])==1,
          "Hiding every Variation did not silence the auditioned group");
    const auto manual=auditionState.advance(root,2,audition);
    check(manual.forItem(items[0])==2&&auditionState.advance(root).forItem(items[0])==2,
          "Wave Part audition changed manual or unrestricted selection");

    auto loopRoot=dm::newSegment("Sequential Wave Loop");
    dm::setSegmentSettings(loopRoot,{64,0,0,64,2});
    const auto loopTrack=dm::addWaveTrack(loopRoot,false);
    const dm::WavePartAddress loopPart{loopTrack,0};
    dm::insertWaveItem(loopRoot,loopTrack,0,positive->root(),{0,0,16},2);
    dm::insertWaveItem(loopRoot,loopTrack,0,negative->root(),{0,0,16},1u<<31);
    project::Document loopDocument(loopRoot);
    desktop::WaveVariationState loopState(317);
    const desktop::WavePartAudition loopAudition{loopPart,2|(1u<<31)};
    const auto cycle=loopState.advance(loopRoot,{},loopAudition);
    const auto part=dm::inspectWaveParts(loopRoot).front();
    const auto visible=loopAudition.visibleVariations;
    check(cycle.displayedForPart(part,visible,0)==2&&cycle.displayedForPart(part,visible,1)==1u<<31
          &&cycle.displayedForPart(part,visible,2)==2,
          "The displayed sequential Variation did not follow the loop count");
    check(cycle.displayedForPart(part,1u<<31,0)==1u<<31&&cycle.displayedForPart(part,1u<<31,1)==1u<<31
          &&cycle.displayedForPart(part,0,0)==0&&cycle.forItem(dm::inspectWaveItems(loopRoot).front())==2,
          "Hiding the current Variation did not update the indicator independently of the audio selection");
    auto playback=desktop::prepareSegment(loopDocument.snapshot(),desktop::snapshotCatalog({positive,negative}),{},cycle).playback;
    auto renderer=std::make_unique<engine::Renderer>();
    renderer->setPlan(playback.compile(48000));
    renderer->start();
    std::array<float,2000> loopPcm;
    renderer->render(loopPcm.data(),nullptr,2000);
    check(loopPcm.front()>0&&renderer->transportPosition().loops==0,"Initial Wave differed from the selected Variation");
    renderer->render(loopPcm.data(),nullptr,2000);
    check(loopPcm.front()<0&&renderer->transportPosition().loops==1,"Wave did not switch on the exact loop frame");
    renderer->render(loopPcm.data(),nullptr,1);
    check(loopPcm.front()>0&&renderer->transportPosition().loops==2,
          "Wave sequence did not wrap to the first visible Variation");
    renderer->start(250);
    renderer->render(loopPcm.data(),nullptr,1);
    check(loopPcm.front()>0&&renderer->transportPosition().loops==0,
          "Seeking into a Wave did not restore the first Variation");
    const auto manualLoop=loopState.advance(loopRoot,2,loopAudition);
    check(desktop::segmentWaves(loopDocument,{positive,negative},manualLoop).clips.size()==1,
          "Manual Wave selection began cycling at a loop boundary");

    auto liveRoot=dm::newSegment("Live Wave Variation");
    constexpr int liveRate=48000,firstOnset=4*liveRate,loopFrames=8*liveRate;
    constexpr auto incomingVariation=1u<<31;
    dm::setSegmentSettings(liveRoot,{12288,0,0,12288,1});
    dm::setInitialTempo(liveRoot,120);
    const auto liveTrack=dm::addWaveTrack(liveRoot,false);
    const dm::WavePartAddress livePart{liveTrack,0};
    const auto held=std::make_shared<project::Document>(
        dm::newPcmWave("Held",liveRate,std::vector<float>(liveRate,.25f)));
    dm::insertWaveItem(liveRoot,liveTrack,0,held->root(),{3840,0,1536},2);
    for(const auto tick:{6144,9216}){
        dm::insertWaveItem(liveRoot,liveTrack,0,positive->root(),{tick,0,15},2);
        dm::insertWaveItem(liveRoot,liveTrack,0,negative->root(),{tick,0,15},incomingVariation);
    }
    dm::insertWaveItem(liveRoot,liveTrack,0,positive->root(),{6336,0,15},2|incomingVariation);
    project::Document liveDocument(std::move(liveRoot));
    const auto liveCycle=loopState.advance(liveDocument.root(),{},desktop::WavePartAudition{livePart,2|incomingVariation});
    auto livePlan=desktop::prepareSegment(liveDocument.snapshot(),desktop::snapshotCatalog({positive,negative,held}),{},liveCycle)
        .playback.compile(liveRate);
    renderer->setPlan(std::move(livePlan));
    std::vector<float> switched(loopFrames+firstOnset+1);
    for(const auto [switchFrame,expected]:std::array{
            std::pair{2*liveRate-1,-1},std::pair{2*liveRate+1,0},
            std::pair{27*liveRate/10-1,0},std::pair{27*liveRate/10+1,1}}){
        renderer->start();
        renderer->render(switched.data(),nullptr,switchFrame);
        renderer->setWaveAuditionVisibility(incomingVariation);
        renderer->render(switched.data()+switchFrame,nullptr,static_cast<int>(switched.size())-switchFrame);
        const auto onset=switched[firstOnset];
        check((expected<0&&onset<0)||(expected==0&&onset==0)||(expected>0&&onset>0),
              "Live Wave selection crossed the wrong preparation or commitment deadline");
        if(switchFrame>5*liveRate/2)
            check(switched[switchFrame]==switched[switchFrame-1]&&switched[switchFrame]>0,
                  "Hiding a Variation stopped an already sounding Wave");
        check(switched[firstOnset+liveRate/8]>0,"A Wave shared by both Variations lost its prepared onset");
        check(switched[6*liveRate]<0&&switched[loopFrames+firstOnset]<0,
              "The new audition selection did not advance to later onsets and the next loop");
    }
    renderer->start();
    constexpr int restoredAt=26*liveRate/10,hiddenAt=25*liveRate/10;
    renderer->render(switched.data(),nullptr,hiddenAt);
    renderer->setWaveAuditionVisibility(0);
    renderer->render(switched.data()+hiddenAt,nullptr,restoredAt-hiddenAt);
    renderer->setWaveAuditionVisibility(2|incomingVariation);
    renderer->render(switched.data()+restoredAt,nullptr,firstOnset+1-restoredAt);
    check(switched[firstOnset]>0,"Restoring visibility before the deadline did not restore a prepared onset");

    ExportFolder folder;
    project::Document segment(root);
    desktop::AudioExportRequest request{segment.snapshot(),{positive->snapshot(),negative->snapshot()},0,45,48000,folder.path/"Locked.wav",next};
    check(desktop::exportAudio(request),"Locked Variation export failed");
    const auto exported=formats::Chunk::parse(formats::readFile(request.destination));
    const auto& pcm=exported.find("data")->data;
    const auto expected=std::lround(32768*std::tanh(-.125*std::sqrt(.5)*.45));
    for(std::size_t i=0;i<960*4;i+=2)
        check(std::abs(std::bit_cast<std::int16_t>(formats::read16(pcm,i))-expected)<=1,
              "Export changed a frozen automatic selection");

    configure(b,16,9,Mode::randomRow);
    const auto conflict=state.advance(root);
    check(conflict.forItem(items[0])==1&&conflict.forItem(items[2])==1&&!conflict.notices.empty(),
          "Conflicting lock masks were silently selected independently");
    dm::setWaveTrackPersistControl(root,first,false);
    check(formats::read32(trackHeader,4)==0x100,"Clearing Persist Selection overwrote other flags");

    auto randomRoot=dm::newSegment("Selection Modes");
    const auto t=dm::addWaveTrack(randomRoot);
    dm::setWaveTrackPersistControl(randomRoot,t,true);
    dm::insertWaveItem(randomRoot,t,0,positive->root(),atZero,1);
    const auto item=dm::inspectWaveItems(randomRoot).front();
    constexpr std::uint32_t choices=1u|4u|(1u<<31);
    const auto sequence=[&](Mode mode,std::size_t size){
        dm::changeWavePart(randomRoot,{t,0},{0,choices,0},dm::WaveVariationSettings{0,static_cast<std::uint32_t>(mode)});
        desktop::WaveVariationState seeded(53);
        std::vector<std::uint32_t> values;
        for(std::size_t i=0;i<size;++i){
            const auto bit=seeded.advance(randomRoot).forItem(item);
            check(std::has_single_bit(bit)&&(bit&choices),"Automatic mode chose a disabled bit");
            values.push_back(bit);
        }
        return values;
    };
    const auto random=sequence(Mode::random,32);
    check(random==sequence(Mode::random,32)&&std::adjacent_find(random.begin(),random.end())!=random.end(),
          "Seeded Random was not reproducible or disallowed repeats");
    const auto start=sequence(Mode::randomStart,9);
    for(std::size_t i=1;i<start.size();++i)
        check(start[i]==(start[i-1]==1?4u:start[i-1]==4?1u<<31:1u),"Random Start did not follow the sequence");
    const auto noRepeat=sequence(Mode::noRepeat,32);
    check(std::adjacent_find(noRepeat.begin(),noRepeat.end())==noRepeat.end(),"No Repeat chose the previous Variation");
    const auto rows=sequence(Mode::randomRow,12);
    for(std::size_t i=0;i<rows.size();i+=3)
        check((rows[i]|rows[i+1]|rows[i+2])==choices,"Random Row repeated a Variation before visiting all enabled bits");
}

void waveRandomization(){
    std::vector<float> pcm(64);
    for(std::size_t i=0;i<pcm.size();++i)pcm[i]=static_cast<float>(static_cast<int>(i)-32)/128;
    const project::Document wave(dm::newPcmWave("Range source",48000,pcm));
    auto root=dm::newSegment("Event ranges");
    dm::setSegmentSettings(root,{3072});
    const auto track=dm::addWaveTrack(root);
    const dm::WaveAddress address{track,0,0};
    const dm::WavePlacement placement{0,0,20000000,-1200,100};
    dm::insertWaveItem(root,track,0,wave.root(),placement);
    const auto shortHeader=event(root,track).find("waih")->data;
    dm::changeWaveItem(root,address,placement,0,0,{},dm::WaveRandomization{});
    check(event(root,track).find("waih")->data==shortHeader,"Zero ranges rewrote a 64-byte Wave header");
    dm::changeWaveItem(root,address,placement,0,63,{},dm::WaveRandomization{400,600});
    auto& header=event(root,track).find("waih")->data;
    check(header.size()==68&&formats::read16(header,64)==400&&formats::read16(header,66)==600,
          "Wave random ranges were not stored in the SDK fields");
    header.push_back(0x53);event(root,track).find("waih")->padding=0x9f;
    project::Document segment(root);
    const auto original=segment.bytes();
    segment.apply("Wave random ranges",[&](auto& edited){
        dm::changeWaveItem(edited,address,placement,0,63,{},dm::WaveRandomization{640,480});
    });
    formats::put16(header,64,640);formats::put16(header,66,480);
    check(segment.bytes()==root.encode()&&segment.undo()&&segment.bytes()==original&&segment.redo(),
          "Wave range history or unknown header bytes changed");
    ExportFolder folder;
    segment.save(folder.path/"Score.sgp");
    const auto reopened=project::Document::load(segment.path());
    const auto item=dm::inspectWaveItems(reopened.root()).front();
    check(item.volumeRange==640&&item.pitchRange==480&&item.placement.pitch==100&&item.placement.volume==-1200,
          "Wave random ranges or base values changed after reload");

    const std::vector catalog{wave.snapshot()};
    const auto resolve=[&](const desktop::WaveVariations& selection){
        auto result=desktop::segmentWaves(reopened.root(),reopened.path(),desktop::PlaybackCatalog(catalog),selection);
        check(result.clips.size()==1&&result.notices.empty(),"Supported Wave ranges were ignored or diagnosed");
        return result.clips.front();
    };
    desktop::WaveVariationState state(618);
    auto preview=state;
    const auto first=state.advance(reopened.root(),1);
    const auto planned=preview.advance(reopened.root(),1);
    const auto chosen=resolve(first);
    const auto copied=resolve(planned);
    check(first.randomizationSeed==planned.randomizationSeed&&chosen.pitch==copied.pitch&&chosen.gain==copied.gain,
          "Preview or rebuilding a playback snapshot changed its Wave randomization");
    bool pitchChanged=false,volumeChanged=false;
    for(int pass=0;pass<32;++pass){
        const auto clip=resolve(state.advance(reopened.root()));
        const auto volume=std::lround(std::log10(clip.gain)*2000);
        check(volume>=-1840&&volume<=-560&&clip.pitch>=-380&&clip.pitch<=580,"Wave values exceeded the authored random ranges");
        pitchChanged|=clip.pitch!=chosen.pitch;volumeChanged|=clip.gain!=chosen.gain;
    }
    check(pitchChanged&&volumeChanged,"New playbacks reused the same Wave pitch or volume");
    desktop::AudioExportRequest request{reopened.snapshot(),catalog,0,3072,48000,folder.path/"Range.wav",first};
    check(desktop::exportAudio(request),"Wave with randomization did not export");
    const auto output=formats::Chunk::parse(formats::readFile(request.destination));
    const auto& samples=output.find("data")->data;
    const auto rate=std::exp2(chosen.pitch/1200.0);
    for(std::size_t frame=0;frame<96000;++frame){
        const auto phase=std::fmod(frame*rate,64);
        const auto index=static_cast<std::size_t>(phase);
        const auto source=pcm[index]+(pcm[(index+1)%64]-pcm[index])*(phase-index);
        const auto expected=std::lround(std::tanh(source*chosen.gain*std::sqrt(.5)*.45)*32768);
        for(std::size_t channel:{0,2})check(std::abs(formats::readSigned16(samples,frame*4+channel)-expected)<=1,
            "Seeded gain or pitch did not reach the exported PCM");
    }
}
void waveInvalidation(){
    ExportFolder folder;
    std::vector<float> pcm(64);
    for(std::size_t i=0;i<pcm.size();++i)pcm[i]=static_cast<float>(i+1)/256;
    const project::Document wave(dm::newPcmWave("Phase proof",8000,pcm));
    const project::Document destination(dm::newSegment("Silent destination"));
    auto root=dm::newSegment("Wave invalidation flags");
    dm::setSegmentSettings(root,{1536});
    const auto track=dm::addWaveTrack(root,false);
    const dm::WaveAddress address{track,0,0};
    const dm::WavePlacement placement{0,0,768,0,0};
    dm::insertWaveItem(root,track,0,wave.root(),placement);
    dm::changeWaveItem(root,address,placement,0,63);
    dm::SegmentTrigger trigger;
    trigger.time=384;trigger.logical=384;trigger.playFlags=0;
    trigger.reference=dm::SegmentTriggerReference{dm::objectIdentity(destination.root()),{},dm::documentName(destination.root())};
    dm::setSegmentTrigger(root,dm::addTrack(root,dm::TrackType::segmentRefs),{},trigger);
    auto& header=*event(root,track).find("waih");
    formats::put32(header.data,60,0x100);
    header.data.resize(69);header.data.back()=0x68;header.padding=0x91;
    project::Document segment(root);
    const auto before=segment.bytes();
    segment.apply("Wave invalidation",[&](auto& edited){dm::setWaveItemInvalidation(edited,address,true,true);});
    const auto after=segment.bytes();
    formats::put32(header.data,60,0x100|dm::waveItemIgnoreLoops|dm::waveItemNoInvalidate);
    check(after==root.encode()&&segment.undo()&&segment.bytes()==before&&segment.redo(),"Wave flag edit changed opaque bytes or lost history");
    segment.save(folder.path/"Source.sgp");
    const auto restored=project::Document::load(segment.path());
    const std::vector catalog{wave.snapshot(),destination.snapshot()};
    desktop::AudioExportRequest request{restored.snapshot(),catalog,0,1536,8000,folder.path/"Preserved.wav"};
    const auto exported=[&]{check(desktop::exportAudio(request),"Wave flag render failed");return formats::Chunk::parse(formats::readFile(request.destination)).find("data")->data;};
    const auto continuous=exported();
    for(std::size_t i=0;i<8000;++i){
        const auto expected=i<4000?std::lround(std::tanh(pcm[i%64]*std::sqrt(.5)*.45)*32768):0;
        check(std::abs(formats::readSigned16(continuous,i*4)-expected)<=1,"SegmentRef replaced a protected Wave or reset its phase");
    }
    request.begin=480;request.end=960;request.destination=folder.path/"Range.wav";
    check(exported()==formats::Bytes(continuous.begin()+2500*4,continuous.begin()+5000*4),"Range export lost the old Wave across a Primary reference");
    segment.apply("Ignore Segment Loops only",[&](auto& edited){dm::setWaveItemInvalidation(edited,address,true,false);});
    request.source=segment.snapshot();request.begin=0;request.end=1536;request.destination=folder.path/"Cut.wav";
    const auto cut=exported();
    check(std::equal(cut.begin(),cut.begin()+2000*4,continuous.begin())&&
        std::all_of(cut.begin()+2000*4,cut.end(),[](auto byte){return byte==0;}),"Ignore Segment Loops also bypassed Primary replacement");
}
void waveStreaming(){
    ExportFolder folder;
    auto wave=stereo();
    constexpr std::size_t frames=360000;
    auto& pcm=wave.find("data")->data;
    const auto sourcePeriod=pcm;
    pcm.resize(frames*4);
    for(std::size_t at=sourcePeriod.size();at<pcm.size();at+=sourcePeriod.size())
        std::copy_n(sourcePeriod.begin(),std::min(sourcePeriod.size(),pcm.size()-at),pcm.begin()+at);
    auto plain=wave;
    std::erase_if(plain.children,[](const auto& child){return child.id=="guid";});
    check(dm::waveStreaming(plain).enabled&&dm::waveStreaming(dm::makeWaveDocument(plain,"Long WAV")).enabled,
          "Long plain WAV lost default streaming on import");
    check(!dm::waveStreaming(wave).enabled,"Producer Wave without a header should remain static");

    formats::Bytes header(13,0);
    formats::put64(header,0,1234567);
    formats::put32(header,8,0x100);
    header.back()=0x7b;
    wave.children.push_back(formats::leaf("wavh",header));
    wave.children.back().padding=0xa2;
    project::Document source(wave);
    const auto original=source.bytes();
    source.apply("Streaming properties",[](auto& root){dm::setWaveStreaming(root,{5000000,true,true});});
    formats::put64(header,0,5000000);
    formats::put32(header,8,0x10a);
    auto authored=wave;
    authored.find("wavh")->data=header;
    check(source.bytes()==authored.encode()&&source.undo()&&source.bytes()==original&&source.redo(),
          "Wave streaming edit lost unknown bits, padding or history");
    source.save(folder.path/"Stream.wvp");
    const auto saved=project::Document::load(source.path());
    const auto settings=dm::waveStreaming(saved.root());
    check(settings.enabled&&settings.noPreroll&&settings.readAhead==5000000,"Wave streaming header failed to reopen");

    auto segment=dm::newSegment("Streaming playback");
    constexpr auto duration=12288;
    dm::setSegmentSettings(segment,{duration});
    const auto track=dm::addWaveTrack(segment);
    const dm::WaveAddress address{track,0,0};
    const dm::WavePlacement placement{0,250000,80000000,0,37};
    dm::insertWaveItem(segment,track,0,wave,placement);
    dm::changeWaveItem(segment,address,placement,32003,237517);
    const project::Document staticSource(wave);
    const project::Document staticSegment(segment);
    const auto catalog=std::vector{saved.snapshot()};
    const auto resolve=[&](const auto& root,const auto& assets){
        const auto result=desktop::segmentWaves(root,{},desktop::PlaybackCatalog(assets),{});
        check(result.notices.empty()&&result.clips.size()==1,"Wave streaming was not resolved");
        return result.clips.front();
    };
    check(resolve(segment,catalog).stream!=nullptr,"Wave header did not select disk-backed playback");
    dm::setWaveItemStreaming(segment,address,true);
    auto streamed=resolve(segment,std::vector{staticSource.snapshot()});
    check(streamed.stream&&streamed.frames()==frames&&!streamed.left&&!streamed.right&&
          streamed.stream->cacheFrames()<frames/2,"Event streaming did not use a bounded cache");
    check((dm::inspectWaveItems(segment).front().flags&dm::waveItemStreaming)!=0,"Wave item lost its streaming bit");
    project::Document streamedSegment(segment);
    streamedSegment.save(folder.path/"Stream.sgp");
    const auto reopened=project::Document::load(streamedSegment.path());
    desktop::AudioExportRequest ref{staticSegment.snapshot(),{staticSource.snapshot()},7373,11907,48000,folder.path/"Static.wav"};
    desktop::AudioExportRequest actual{reopened.snapshot(),catalog,7373,11907,48000,folder.path/"Streaming.wav"};
    check(desktop::exportAudio(ref)&&desktop::exportAudio(actual),"Streamed range export did not publish");
    check(formats::readFile(ref.destination)==formats::readFile(actual.destination),
          "Streaming changed the pitched stereo PCM or source loop across a range export");

    const auto preview=desktop::auditionWave(saved.root(),234567,240000,false);
    check(preview.stream&&std::llround(preview.offset*preview.sampleRate/10000000)==234567,
          "Audition lost the streaming Wave selection");
    engine::WaveFrame sample;
    check(!preview.stream->read(234567,sample,false),"No Preroll performed an immediate disk read");
    const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(3);
    while(!preview.stream->read(234567,sample,false)&&std::chrono::steady_clock::now()<deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    const auto& savedPcm=saved.root().find("data")->data;
    check(sample.left==formats::readSigned16(savedPcm,234567*4)/32768.0f&&
          sample.right==formats::readSigned16(savedPcm,234567*4+2)/32768.0f,
          "Worker did not deliver the requested stereo frame");
    folder.clean();
}
void resolver(){
    auto emptyRoot=dm::newSegment("Empty placement");
    const auto emptyTrack=dm::addWaveTrack(emptyRoot,false);
    const dm::WavePartAddress emptyPart{emptyTrack,0};
    const dm::WaveAddress emptyAddress{emptyTrack,0,dm::insertEmptyWaveItem(emptyRoot,emptyPart,960,3)};
    const auto savedEmpty=emptyRoot.encode();
    project::Document empty(formats::Chunk::parse(savedEmpty));
    const auto unassigned=dm::inspectWaveItems(empty.root()).front();
    check(!unassigned.hasSource()&&unassigned.placement.time==960&&unassigned.logicalTime==768
        &&unassigned.placement.duration==0&&unassigned.variations==3&&desktop::segmentWaves(empty,{}).clips.empty(),
        "Unassigned Wave lost its position or containing beat on reload, or entered playback");
    auto pasted=emptyRoot;
    const auto copied=dm::copyWaveItem(empty.root(),emptyAddress);
    const auto pastedAddress=dm::pasteWaveItem(pasted,emptyPart,copied,1536);
    const auto restored=dm::inspectWaveItems(pasted).back();
    check(restored.address==pastedAddress&&!restored.hasSource()&&restored.placement.time==1536,
        "Wave clipboard lost an unassigned placement");
    auto invalid=pasted;
    event(invalid,emptyTrack).children.push_back(formats::container("LIST","DMRF"));
    rejects([&]{dm::inspectWaveItems(invalid);});
    auto assigned=std::make_shared<project::Document>(stereo());
    empty.apply("Assign Wave",[&](auto& root){
        dm::placeWaveOnTimeline(root,emptyAddress,960,768);
        dm::assignWaveItemSource(root,emptyAddress,assigned->root());
    });
    check(dm::inspectWaveItems(empty.root()).front().logicalTime==768
        &&desktop::segmentWaves(empty,{assigned}).clips.size()==1&&empty.undo()&&empty.bytes()==savedEmpty,
        "Assignment changed the containing beat, did not activate the placement, or could not be undone");
    auto wave=std::make_shared<project::Document>(stereo());auto root=dm::newSegment("Resolve");const auto t=dm::addWaveTrack(root);dm::insertWaveItem(root,t,0,wave->root(),{0,0,5000000,0,0});dm::insertWaveItem(root,t,0,wave->root(),{5000000,0,5000000,0,0});project::Document doc(root);const auto decoded=desktop::segmentWaves(doc,{wave});check(decoded.clips.size()==2&&decoded.clips[0].left==decoded.clips[1].left&&decoded.clips[0].right==decoded.clips[1].right&&decoded.clips[0].left!=decoded.clips[0].right,"Wave clips did not share immutable stereo PCM");rejects([&]{desktop::segmentWaves(doc,{});});auto alias=std::make_shared<project::Document>(*wave);rejects([&]{desktop::segmentWaves(doc,{wave,alias});});
    formats::put32(root.find("LIST","trkl")->children[t].find("LIST","wavt")->find("wath")->data,0,static_cast<std::uint32_t>(-200));formats::put32(root.find("LIST","trkl")->children[t].find("LIST","wavt")->find("LIST","wavp")->find("waph")->data,0,static_cast<std::uint32_t>(-400));auto gain=desktop::segmentWaves(project::Document(root),{wave});check(std::abs(gain.clips[0].gain-std::pow(10,-600/2000.0))<1e-12,"Wave track/part gains were not composed in dB");
    const ExportFolder temporary;
    const auto& folder=temporary.path;
    for(auto& entry:root.find("LIST","trkl")->children[t].find("LIST","wavt")->find("LIST","wavp")->find("LIST","wavi")->children){auto& ref=*entry.find("LIST","DMRF");formats::put32(ref.find("refh")->data,16,19);ref.children.push_back(formats::leaf("file",formats::utf16le("Source.wvp")));}
    project::Document external(root);
    external.save(folder/"Host.sgp");
    std::string missingReference;
    try{
        desktop::segmentWaves(external,{});
    }catch(const std::runtime_error& error){missingReference=error.what();}
    check(missingReference.find("Wave reference 'Source.wvp':")!=std::string::npos,
        "Missing Wave diagnostic did not identify the referenced file");
    wave->save(folder/"Source.wvp");
    const auto resolved=desktop::segmentWaves(external,{});
    check(resolved.clips.size()==2,"Relative Wave filename did not resolve independently of owned catalog");
    auto other=dm::makeWaveDocument(stereo(),"Other");
    formats::writeFileAtomic(folder/"Source.wvp",other.encode());
    rejects([&]{desktop::segmentWaves(external,{});});
}
engine::WaveClip simple(){engine::WaveClip w;w.left=std::make_shared<const std::vector<float>>(48000,.5f);w.right=std::make_shared<const std::vector<float>>(48000,-.25f);w.time=1000000;w.duration=2000000;return w;}
std::pair<std::vector<float>,std::vector<float>> render(engine::Renderer& r,int n){std::vector<float> l(static_cast<std::size_t>(n)),rr(static_cast<std::size_t>(n));r.render(l.data(),rr.data(),n);return {l,rr};}
void timing(){
    struct Sink final:engine::MidiSink{unsigned notes=0;void send(music::MidiMessage m,int) noexcept override{if(m.status==0x90||m.status==0x80)++notes;}void reset(int) noexcept override{}void input(const engine::LiveMidi&,music::Tick,std::uint64_t,bool,int) noexcept override{}void boundary(engine::MidiBoundary,music::Tick,music::Tick,std::uint64_t,int) noexcept override{}}sink;
    auto w=simple();engine::Renderer r;r.setMidiSink(&sink);auto plan=engine::RenderPlan::compile({},music::TempoMap{},3072,48000,{}, {},{}, {},{w});check(plan.waves[0].startFrame==4800&&plan.waves[0].endFrame==14400,"Wave clock positions quantized through MIDI ticks");r.setPlan(plan);r.start();auto [l,rr]=render(r,16000);const auto left=std::tanh(.5*.70710678*.45),right=std::tanh(-.25*.70710678*.45);for(int i=0;i<16000;++i){const bool on=i>=4800&&i<14400;check(std::abs(l[static_cast<std::size_t>(i)]-(on?left:0))<1e-7&&std::abs(rr[static_cast<std::size_t>(i)]-(on?right:0))<1e-7,"Wave stereo, onset or duration is not sample accurate");}check(r.sampleFrames()==9600&&r.waveFrames()==9600&&r.dlsFrames()==0,"Wave PCM read frames were not distinguished from DLS");r.start(7000);auto sought=render(r,1000);for(int i=0;i<1000;++i)check(sought.first[static_cast<std::size_t>(i)]==l[static_cast<std::size_t>(7000+i)],"Wave seek did not restore the source position");r.stop();auto stopped=render(r,1000);check(std::all_of(stopped.first.begin()+721,stopped.first.end(),[](auto v){return v==0;}),"Wave Stop left a tail");check(sink.notes==0,"Wave placement or seek emitted external MIDI notes");r.setMidiSink(nullptr);
    w=simple();w.time=0;w.duration=10000000;w.left=std::make_shared<const std::vector<float>>(std::vector<float>{0,.1f,.2f,.3f,.4f,.5f,.6f,.7f});w.right.reset();w.offset=static_cast<std::int64_t>(std::llround(4*10000000.0/48000));w.loopStart=2;w.loopLength=3;r.setPlan(engine::RenderPlan::compile({},music::TempoMap{},3072,48000,{}, {},{}, {},{w}));r.start();const auto looped=render(r,20);for(int i=2;i<20;++i)check(std::abs(looped.first[static_cast<std::size_t>(i)]-looped.first[static_cast<std::size_t>(i%3)])<1e-5,"Wave explicit sample loop did not wrap");

    auto root=stereo();
    dm::setPcmWaveLoop(root,512,1024);
    project::Document edited(root);
    edited.cloneWaveLoop();
    edited.cloneWaveLoop();
    const auto audition=[&](const formats::Chunk& wave){
        auto clip=desktop::auditionWave(wave,0,dm::inspectPcm(wave).frames,true);
        r.setPlan(engine::RenderPlan::compile({},music::TempoMap{},3072,48000,{},{},{},{},{std::move(clip)}));
        r.start();
        return render(r,8192);
    };
    check(audition(root)==audition(edited.root()),"A cloned stereo loop changed output across the new wrap points");
}
void musicTime(){
    // Two nearby endpoints can share one displayed tick while a one-sample
    // edit changes the exact PCM wrap point after a document round trip.
    const auto source=std::make_shared<project::Document>(dm::newPcmWave("Loop samples",48000,
        std::vector<float>{.1f,.2f,.3f,.4f,.5f,.6f,.7f,.8f}));
    auto segment=dm::newSegment("Music Time loop");
    const auto track=dm::addWaveTrack(segment,false);
    const dm::WavePlacement placement{768,0,1,0,0};
    const dm::WaveAddress item{track,0,dm::insertWaveItem(segment,track,0,source->root(),placement,1,dm::WaveLoopRange{0,7})};
    const auto renderLoop=[&](const formats::Chunk& root,std::uint32_t end){
        const project::Document restored(formats::Chunk::parse(root.encode()));
        const auto clips=desktop::segmentWaves(restored,{source}).clips;
        check(clips.size()==1&&clips.front().loopStart==0&&clips.front().loopLength==end+1,
            "Music Time reload did not retain the inclusive sample endpoint");
        auto plan=engine::RenderPlan::compile({},music::TempoMap{},3072,48000,{}, {},{}, {},clips);
        check(plan.waves.front().startFrame==24000&&plan.waves.front().endFrame==24031,
            "One-sample loop edit changed the placement time");
        engine::Renderer renderer;
        renderer.setPlan(std::move(plan));
        renderer.start();
        return render(renderer,24012).first;
    };
    const auto before=renderLoop(segment,7);
    dm::changeWaveItem(segment,item,placement,0,6);
    dm::setWaveItemDesignLoop(segment,item,{0,6});
    const auto after=renderLoop(segment,6);
    check(std::equal(before.begin(),before.begin()+24007,after.begin())
        &&before[24007]!=before[24000]&&after[24007]==after[24000],
        "Shortening the Music Time loop by one sample did not move the PCM wrap");
    auto clock=simple(),music=clock;clock.time=10000000;clock.duration=10000000;music.clockTime=false;music.time=768;music.duration=1536;const music::TempoMap tempo({{0,120},{768,60}});auto p=engine::RenderPlan::compile({},tempo,6144,48000,{}, {},{}, {},{clock,music});check(p.waves[0].startFrame==48000&&p.waves[0].endFrame==96000&&p.waves[1].startFrame==24000&&p.waves[1].endFrame==120000,"Wave music/clock domains ignored tempo change");engine::PlaybackSettings s;s.speed=2;p=engine::RenderPlan::compile({},tempo,6144,48000,{}, {},s, {},{clock,music});check(p.waves[0].startFrame==24000&&p.waves[1].startFrame==12000&&p.waves[1].step==1,"Wave master speed timing or PCM pitch policy wrong");
    auto bad=simple();bad.offset=10000000;rejects([&]{engine::RenderPlan::compile({},tempo,6144,48000,{}, {},{}, {},{bad});});bad=simple();bad.right=std::make_shared<const std::vector<float>>(10,0);rejects([&]{engine::RenderPlan::compile({},tempo,6144,48000,{}, {},{}, {},{bad});});
    auto pcm=std::make_shared<std::vector<float>>(48000);for(std::size_t i=0;i<pcm->size();++i)(*pcm)[i]=static_cast<float>(.5*std::sin(i*440*2*std::acos(-1.0)/48000));auto pitched=simple();pitched.time=0;pitched.duration=10000000;pitched.left=pcm;pitched.right.reset();pitched.loopLength=48000;pitched.pitch=1200;engine::Renderer r;r.setPlan(engine::RenderPlan::compile({},music::TempoMap{},3072,48000,{}, {},{}, {},{pitched}));r.start();const auto audio=render(r,48000);std::vector<int> crossings;for(int i=1;i<48000;++i)if(audio.first[static_cast<std::size_t>(i-1)]<0&&audio.first[static_cast<std::size_t>(i)]>=0)crossings.push_back(i);check(crossings.size()>800&&std::abs((crossings.size()-1)*48000.0/(crossings.back()-crossings.front())-880)<.1,"Wave pitch +1200 cents did not raise PCM by one octave");
}
void clockLoop(){
    auto root=dm::newSegment("Reference loop");
    dm::setSegmentSettings(root,{48384,3072,3072,9984,1});
    dm::setTempoEvent(root,0,{}, {4608,96.5});
    dm::setTempoEvent(root,0,{}, {4908,120});
    dm::insertNote(root,2,{768,192,0,64,100});
    dm::insertNote(root,2,{12288,192,0,67,100});
    auto wave=std::make_shared<project::Document>(stereo());
    const auto track=dm::addWaveTrack(root);
    dm::insertWaveItem(root,track,0,wave->root(),{32500000,0,1000000,0,0});
    dm::setSegmentLoop(root,{3072,9984,30000000,50000000,1,true});
    project::Document restored(formats::Chunk::parse(root.encode()));
    const std::array catalog{wave->snapshot()};
    auto prepared=desktop::prepareSegment(restored.snapshot(),catalog);
    const auto plan=prepared.playback.compile(8000);
    check(plan.authoredStartFrame==0&&prepared.playback.playbackStart({},8000)==0&&
        plan.loopStart==24000&&plan.loopEnd==40000&&plan.length==40000,
        "Mixed Clock Time Segment used the music-time start, loop or end");
    engine::Renderer renderer;renderer.setPlan(plan);renderer.start(plan.authoredStartFrame);
    const auto audio=render(renderer,56001);
    const auto playback=renderer.transportPosition();
    check(playback.phase==engine::TransportPhase::ended&&playback.offset==5&&playback.elapsed==7&&
        renderer.completedLoops()==1,"Clock Time loop was not sample exact through natural end");
    check(audio.first[4010]!=0&&audio.second[26010]!=0&&
        std::equal(audio.second.begin()+26000,audio.second.begin()+26800,audio.second.begin()+42000)&&
        audio.first[55999]==0,"Mixed score and Wave did not rewind and cut at Clock Time boundaries");
    prepared.playback.settings.speed=2;
    const auto faster=prepared.playback.compile(8000);
    check(faster.length==20000&&faster.loopStart==12000&&faster.loopEnd==20000,
        "Clock Time samples did not scale with Transport speed");

    engine::SegmentPlayback mixed;
    mixed.length=3072;
    mixed.tempos={{0,120},{768,60}};
    mixed.settings.speed=1.25;
    mixed.settings.clockTime=true;
    mixed.settings.referenceLength=9000000;
    mixed.settings.referenceStart=5000000;
    mixed.settings.referenceLoopStart=2500000;
    mixed.settings.referenceLoopEnd=7500000;
    mixed.settings.repeats=1;
    mixed.notes={{768,192,0,60,100},{500,125,1,67,100}};
    mixed.notes.back().milliseconds=true;
    const auto scaled=mixed.compile(48000);
    check(scaled.length==34560 && scaled.authoredStartFrame==19200 &&
        scaled.loopStart==9600 && scaled.loopEnd==28800,"Scaled Clock Time boundaries changed");
    check(scaled.events.size()==4 && scaled.events[0].frame==19200 && scaled.events[1].frame==19200 &&
        scaled.events[0].on && scaled.events[1].on && scaled.events[0].id==0 && scaled.events[1].id==1 &&
        scaled.events[2].frame==24000 && !scaled.events[2].on && scaled.events[2].id==1 &&
        scaled.events[3].frame==28800 && !scaled.events[3].on && scaled.events[3].id==0,
        "Music Time and millisecond notes did not keep their onset and end across the tempo change");

    mixed.notes.push_back({480,288,0,59,88});
    mixed.midi={{768,{0,0xb0,11,85}}, {500,{0,0xb0,11,80},1,1,true}, {768,{0,0xb0,7,100},0}};
    struct BoundaryMidi final:engine::MidiSink {
        std::array<std::array<music::MidiMessage,6>,2> messages{};
        std::array<std::size_t,2> counts{};
        void send(music::MidiMessage message,int offset) noexcept override {
            if(offset!=19200&&offset!=38400)return;
            const auto pass=offset==19200?0u:1u;
            if(counts[pass]<messages[pass].size())messages[pass][counts[pass]]=message;
            ++counts[pass];
        }
        void reset(int) noexcept override {}
        void input(const engine::LiveMidi&,music::Tick,std::uint64_t,bool,int) noexcept override {}
        void boundary(engine::MidiBoundary,music::Tick,music::Tick,std::uint64_t,int) noexcept override {}
    } capture;
    renderer.setMidiSink(&capture);
    renderer.setPlan(mixed.compile(48000));
    renderer.start(0);
    render(renderer,53761);
    const std::array<music::MidiMessage,6> expected{{{0,0xb0,7,100},{0,0xb0,11,85},{0,0xb0,11,80},
        {0,0x80,59,0},{0,0x90,60,100},{1,0x90,67,100}}};
    check(capture.counts==std::array<std::size_t,2>{expected.size(),expected.size()}&&
        capture.messages[0]==expected&&capture.messages[1]==expected,
        "Same-frame controls, Note Off and Note On did not keep their order across the loop");
    renderer.setMidiSink(nullptr);

    ExportFolder folder;
    const auto destination=folder.path/"Clock.wav";
    check(desktop::exportAudio({restored.snapshot(),{wave->snapshot()},0,48384,8000,destination}),"Clock Time range export failed");
    check(dm::inspectPcm(formats::Chunk::parse(formats::readFile(destination))).frames==40000,
        "Single-pass export used the music duration or added repeats");

    auto fixed=dm::newBlankSegment("Explicit length");
    dm::setSegmentLength(fixed,{20,3751});
    project::Document exact(fixed);
    const auto fixedPlan=desktop::prepareSegment(exact.snapshot(),{}).playback.compile(48000);
    check(fixedPlan.length==180048,"Explicit Clock Time length was rounded to a music tick");

    auto bounds=dm::newBlankSegment("Clock Time endpoints");
    dm::setSegmentLength(bounds,{2,{}});
    dm::setSegmentLoop(bounds,{0,6144,10000000,5000000,1,true});
    project::Document reversed(formats::Chunk::parse(bounds.encode()));
    const auto single=desktop::prepareSegment(reversed.snapshot(),{});
    const auto singlePlan=single.playback.compile(48000);
    check(!single.notices.empty()&&singlePlan.length==192000&&singlePlan.settings.repeats==0&&
        reversed.segment().referenceLoopEnd==5000000&&reversed.segment().repeats==1,
        "A reversed loop must be kept in the document and skipped during playback");
    dm::setSegmentLoop(bounds,{0,6144,10000000,50000000,1,true});
    project::Document extended(formats::Chunk::parse(bounds.encode()));
    const auto extendedPlan=desktop::prepareSegment(extended.snapshot(),{}).playback.compile(48000);
    check(extendedPlan.length==240000&&extendedPlan.loopStart==48000&&extendedPlan.loopEnd==240000&&
        extendedPlan.settings.repeats==1,"The explicit Clock Time End should extend the two-bar Segment");

    auto savedMusic=dm::newBlankSegment("Reversed Music Time endpoints");
    dm::setSegmentLength(savedMusic,{2,{}});
    dm::setSegmentSettings(savedMusic,{6144,768,1535,1536,1});
    formats::put32(savedMusic.find("segh")->data,12,1727);
    const auto savedBytes=savedMusic.encode();
    const project::Document imported(formats::Chunk::parse(savedBytes));
    const auto compatible=desktop::prepareSegment(imported.snapshot(),{});
    const auto compatiblePlan=compatible.playback.compile(48000);
    check(compatible.notices.size()==1&&compatible.notices.front().starts_with("Music Time Looping is skipped")&&
        compatiblePlan.settings.repeats==0&&compatiblePlan.authoredStartFrame==24000&&
        imported.bytes()==savedBytes&&imported.segment().loopStart==1727&&imported.segment().loopEnd==1536,
        "A reversed Music Time loop must keep its saved bounds and allow single-pass playback from Start");
}
void exportAudio(){
    ExportFolder folder;const auto destination=folder.path/"Range.wav";
    auto root=dm::newSegment("Export");auto wave=std::make_shared<project::Document>(stereo());const auto t=dm::addWaveTrack(root);dm::insertWaveItem(root,t,0,wave->root(),{1000000,0,7000000,-600,100});auto waves=desktop::segmentWaves(project::Document(root),{wave});const std::vector<music::Note> notes{{0,1536,1,69,32}};auto plan=engine::RenderPlan::compile(notes,music::TempoMap{},3072,48000,{}, {},{}, {},waves.clips);engine::Renderer renderer;renderer.setPlan(plan);renderer.start();const auto full=render(renderer,60000);
    check(desktop::writeAudioWave(plan,12000,48000,destination),"Audio export did not publish");
    const auto out=formats::Chunk::parse(formats::readFile(destination));const auto info=dm::inspectPcm(out);check(info.channels==2&&info.bits==16&&info.frames==36000&&info.sampleRate==48000&&!out.find("guid"),"Audio export format/range or authoring identity incorrect");const auto& data=out.find("data")->data;
    for(std::size_t i=0;i<36000;++i)for(int ch=0;ch<2;++ch){const auto expected=std::lround((ch?full.second[i+12000]:full.first[i+12000])*32768);const auto value=formats::readSigned16(data,i*4+static_cast<std::size_t>(ch)*2);check(std::abs(expected-value)<=1,"Exported sample differs from the same continuous MIDI/Wave render");}
    rejects([&]{desktop::writeAudioWave(plan,40000,20000,destination);});auto invalid=plan;invalid.settings.repeats=1;rejects([&]{desktop::writeAudioWave(invalid,0,100,destination);});
    invalid=plan;invalid.length=std::int64_t(1)<<30;rejects([&]{desktop::writeAudioWave(invalid,0,invalid.length,destination);});
    folder.clean();
}
void splitExportCancellation(){
    class Rack final : public engine::InstrumentRack {
    public:
        bool assigned(std::uint32_t) const noexcept override{return false;}
        bool failed() const noexcept override{return false;}
        void prepare(double,int) override {}
        void message(engine::PerformanceMidiSource,std::uint64_t,music::MidiMessage,bool,std::size_t) noexcept override {}
        void reset(engine::PerformanceMidiSource,std::uint64_t) noexcept override {}
        void muteChannel(std::uint64_t,std::uint32_t) noexcept override {}
        void clock(unsigned,std::uint64_t,engine::PerformanceMidiClock) noexcept override {}
        void endBlock(std::uint64_t) noexcept override {}
        void outputStopped() noexcept override {}
        std::span<const engine::InstrumentBus> exportBuses() const noexcept override {return buses;}
        void mix(float* left,float* right,int frames,std::uint64_t,engine::OutputStatus*,
                engine::InstrumentBusCapture* capture,int offset) noexcept override {
            if(!capture)return;
            const auto size=static_cast<std::size_t>(frames);
            std::fill_n(left,size,.375f);
            std::fill_n(right,size,.375f);
            capture->write(0,offset,std::span(main).first(size),std::span(main).first(size));
            capture->write(1,offset,std::span(extra).first(size),std::span(extra).first(size));
        }
        std::array<engine::InstrumentBus,2> buses{{{0,"Main"},{1,"Percussion"}}};
        std::array<float,formats::PcmWaveOutput::blockFrames> main,extra;
        Rack(){main.fill(.125f);extra.fill(.25f);}
    };
    ExportFolder folder;
    project::Document source(dm::newSegment("Split Export"));
    desktop::AudioExportRequest request{source.snapshot(),{},384,1536,48000,folder.path/"Mix.wav"};
    request.instruments=std::make_shared<Rack>();
    request.splitInstrumentOutputs=true;
    const auto paths=desktop::audioExportDestinations(request);
    check(paths.size()==3&&paths[1].filename()=="Mix - 1 Main.wav"&&paths[2].filename()=="Mix - 2 Percussion.wav",
        "Split WAV destinations lost the saved bus IDs or labels");
    check(!desktop::exportAudio(request,{},[]{return false;})&&
        std::ranges::none_of(paths,[](const auto& path){return std::filesystem::exists(path);}),
        "Cancelling during finalization published some split WAVs");
    folder.clean();
    const formats::Bytes sentinel{42};
    rejects([&]{desktop::exportAudio(request,{},[&]{
        formats::writeFileAtomic(paths[2],sentinel);
        return true;
    });});
    check(!std::filesystem::exists(paths[0])&&!std::filesystem::exists(paths[1])&&formats::readFile(paths[2])==sentinel,
        "A late stem conflict left part of the export or replaced the conflicting file");
    folder.clean();
    std::filesystem::remove(paths[2]);
    check(desktop::exportAudio(request),"A split WAV export could not be retried");
    auto pcm=[&](const auto& path){
        return dm::decodePcmAudio(formats::Chunk::parse(formats::readFile(path)));
    };
    const auto mix=pcm(paths[0]),main=pcm(paths[1]),extra=pcm(paths[2]);
    check(mix.left.size()==36000&&main.left.size()==mix.left.size()&&extra.left.size()==mix.left.size()&&
        std::abs(mix.left.front()-main.left.front()-extra.left.front())<.0001f,
        "The split WAVs did not share the requested range or process output");
    folder.clean();
}

void cancelExport(){
    splitExportCancellation();
    ExportFolder folder;const auto old=folder.path/"Old.wav",absent=folder.path/"Absent.wav";
    const formats::Bytes original{22,14,19,83};
    formats::writeFileAtomic(old,original);
    auto plan=engine::RenderPlan::compile({{0,3072,0,69,96}},music::TempoMap{},3072,48000);
    std::int64_t previous=-1;
    const auto interrupt=[&](auto completed,auto total){
        check(total==96000&&completed>previous,"Progress went backwards or has the wrong total");
        previous=completed;
        return completed<8192;
    };
    check(!desktop::writeAudioWave(plan,0,96000,old,interrupt)&&previous==8192,"Render cancellation was not honored");
    check(formats::readFile(old)==original,"Cancellation changed the existing destination");
    check(!desktop::writeAudioWave(plan,0,100,absent,{},[]{return false;}),"Cancellation after flush published output");
    check(!std::filesystem::exists(absent),"Cancelled render created a destination");
    check(!desktop::writeAudioWave(plan,0,100,old,{},[]{return false;})&&formats::readFile(old)==original,"Cancellation at the commit gate replaced the destination");
    const auto directory=folder.path/"directory.wav";std::filesystem::create_directory(directory);
    const auto kept=directory/"marker";formats::writeFileAtomic(kept,original);
    rejects([&]{desktop::writeAudioWave(plan,0,100,directory);});
    check(formats::readFile(kept)==original,"Failed publish altered an existing destination directory");
    folder.clean();
    check(desktop::writeAudioWave(plan,0,100,old)&&formats::readFile(old).size()==444,"Export after a cancellation did not replace the output");
    folder.clean();
}
void snapshotExport(){
    ExportFolder folder;
    project::Document source(stereo());
    source.save(folder.path/"Stereo.wvp");
    auto root=dm::newSegment("Snapshot");
    const auto trackIndex=dm::addWaveTrack(root);
    dm::insertWaveItem(root,trackIndex,0,source.root(),{0,0,10000000,0,0});
    project::Document segment(root);
    desktop::AudioExportRequest frozen{segment.snapshot(),{source.snapshot()},0,1536,48000,folder.path/"Frozen.wav"};
    source.apply("Mute PCM",[](auto& r){dm::scalePcmWave(r,0);});
    segment.apply("Remove clip",[&](auto& r){dm::deleteWaveItem(r,{trackIndex,0,0});});
    const auto frozenBytes=frozen.catalog[0].root().find("data")->data;
    check(frozen.catalog[0].path()==source.path()&&frozenBytes!=source.root().find("data")->data,"Snapshot changed with the source revision");
    desktop::AudioExportJob job(frozen);
    using Stage=desktop::AudioExportJob::Stage;
    const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(5);
    while(job.stage()!=Stage::succeeded&&job.stage()!=Stage::failed&&std::chrono::steady_clock::now()<deadline)
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
    job.rethrowFailure();
    check(job.stage()==Stage::succeeded,"Background export did not complete");
    const auto rendered=formats::Chunk::parse(formats::readFile(frozen.destination));
    const auto& pcm=rendered.find("data")->data;
    check(std::any_of(pcm.begin(),pcm.end(),[](auto v){return v!=0;}),"Export read the edited Segment or Wave instead of the retained revision");
    frozen.destination=folder.path/"Alias.wav";std::filesystem::create_hard_link(source.path(),frozen.destination);
    const auto disk=formats::readFile(source.path());
    rejects([&]{desktop::exportAudio(frozen);});
    check(formats::readFile(source.path())==disk&&std::filesystem::equivalent(source.path(),frozen.destination),"Export overwrote a source alias");
    folder.clean();
}

void captureWave(){
    using desktop::WaveCapture;
    using Stage=WaveCapture::Stage;
    const auto wait=[](auto predicate){
        const auto deadline=std::chrono::steady_clock::now()+std::chrono::seconds(5);
        while(!predicate()){
            check(std::chrono::steady_clock::now()<deadline,"WAV capture worker timed out");
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    };
    const auto terminal=[&](const WaveCapture& take){wait([&]{
        const auto stage=take.stage();
        return stage==Stage::succeeded||stage==Stage::cancelled||stage==Stage::failed;
    });};

    ExportFolder folder;
    {
        const auto boundary = folder.path/"PCM limits.wav";
        const auto infinity = std::numeric_limits<float>::infinity();
        const std::array<float,7> left{-2,2,1.0f/65536,-1.0f/65536,
            std::numeric_limits<float>::quiet_NaN(),infinity,-infinity};
        const std::array<float,7> right{1,-1,-1.0f/65536,1.0f/65536,0.25f,-0.25f,-0.0f};
        formats::PcmWaveOutput writer(boundary,44100);
        writer.append(left,right);
        writer.seal();
        writer.publish();
        const auto wave = formats::Chunk::parse(formats::readFile(boundary));
        const auto* format = wave.find("fmt ");
        const auto* data = wave.find("data");
        check(format && formats::read32(format->data,4)==44100 && formats::read32(format->data,8)==176400,
            "Stereo PCM header lost the sample or byte rate");
        check(data && data->data==formats::Bytes({
            0,0x80,0xff,0x7f, 0xff,0x7f,0,0x80, 1,0,0xff,0xff, 0xff,0xff,1,0,
            0,0,0,0x20, 0,0,0,0xe0, 0,0,0,0}),
            "Stereo PCM clipping, rounding, or non-finite samples changed");
    }
    const auto destination=folder.path/"Performance.wav";
    const formats::Bytes original{1,2,3,4};
    const std::array<float,4> left{0,0.25f,0.5f,0};
    const std::array<float,4> right{0,-0.25f,-0.5f,0};
    formats::writeFileAtomic(destination,original);
    {
        WaveCapture take(destination,48000);
        std::vector<float> quiet(260000);
        take.push(quiet.data(),quiet.data(),static_cast<int>(quiet.size()),100);
        wait([&]{
            for(const auto& file:std::filesystem::directory_iterator(folder.path))
                if(file.path()!=destination&&file.file_size()>=44+quiet.size()*4)return true;
            return false;
        });
        std::vector<float> mono(2150,-0.5f);
        take.push(mono.data(),nullptr,static_cast<int>(mono.size()),260100);
        take.push(left.data(),right.data(),static_cast<int>(left.size()),262250);
        check(take.startFrame()==100&&take.frames()==262154,"Capture lost a buffer at the ring wrap");
        check(formats::readFile(destination)==original,"Capture replaced the target while recording");
        take.finish();
        terminal(take);
        take.rethrowFailure();
        check(take.stage()==Stage::succeeded,"Capture did not publish after Stop");
        const auto wave=formats::Chunk::parse(formats::readFile(destination));
        const auto pcm=dm::decodePcmAudio(wave);
        check(pcm.sampleRate==48000&&pcm.left.size()==262154&&pcm.right.size()==262154,"Capture WAV header is wrong");
        for(std::size_t i=0;i<quiet.size()+mono.size();++i){
            const auto expected=i<quiet.size()?0.0f:-0.5f;
            check(pcm.left[i]==expected&&pcm.right[i]==expected,"Capture silence or mono output is wrong");
        }
        check(std::equal(left.begin(),left.end(),pcm.left.end()-4)&&
            std::equal(right.begin(),right.end(),pcm.right.end()-4),"Capture changed stereo output frames");
    }
    folder.clean();
    const auto saved=formats::readFile(destination);
    for(const auto operation:{Stage::cancelling,Stage::interrupted,Stage::overrun}){
        WaveCapture take(destination,48000);
        take.push(left.data(),right.data(),static_cast<int>(left.size()),200);
        if(operation==Stage::cancelling)check(take.cancel(),"Recording could not be cancelled");
        if(operation==Stage::interrupted)take.outputStopped();
        if(operation==Stage::overrun)take.push(left.data(),right.data(),300000,204);
        terminal(take);
        check(take.stage()==(operation==Stage::cancelling?Stage::cancelled:Stage::failed),"Invalid capture was published");
        check(formats::readFile(destination)==saved,"Aborted capture altered the old file");
        folder.clean();
    }
    const auto failure=folder.path/"Failure.wav";
    std::filesystem::create_directory(failure);
    const auto marker=failure/"marker";
    formats::writeFileAtomic(marker,original);
    {
        WaveCapture take(failure,48000);
        take.push(left.data(),right.data(),static_cast<int>(left.size()),100);
        take.finish();
        terminal(take);
        check(take.stage()==Stage::failed&&formats::readFile(marker)==original,"Failed publication damaged the destination");
        rejects([&]{take.rethrowFailure();});
    }
    folder.clean();
    std::filesystem::remove_all(failure);
    {
        WaveCapture retry(failure,48000);
        retry.push(left.data(),right.data(),static_cast<int>(left.size()),100);
        retry.finish();
        terminal(retry);
        retry.rethrowFailure();
        check(retry.stage()==Stage::succeeded&&formats::readFile(failure).size()==60,"Retry after failed capture did not publish");
    }
    folder.clean();

    const auto stem=folder.path/"Stem.wav",next=folder.path/"Stem1.wav";
    const auto unavailable=folder.path/"Missing"/"Stem1.wav";
    try {
        WaveCapture take({stem,unavailable},48000,42);
        check(false,"FileOutput started with an unavailable destination");
    }catch(const WaveCapture::FileOutputStartError& e){
        check(e.destination==unavailable,"FileOutput did not identify the failing destination");
    }
    check(!std::filesystem::exists(stem)&&!std::filesystem::exists(unavailable),
        "Failed FileOutput startup published a partial take");
    folder.clean();

    const auto pushStems=[&](WaveCapture& take){
        auto* block=take.fileOutputBlock(4);
        check(block&&block->pathKey==42&&block->frames==4&&block->samples.size()==8,"Invalid FileOutput block");
        for(std::size_t i=0;i<left.size();++i){
            block->samples[i]={left[i],0};
            block->samples[4+i]={0,right[i]};
        }
        take.push(right.data(),left.data(),4,100);
    };
    {
        WaveCapture take({stem,next},48000,42);
        pushStems(take);
        // Simulate another process claiming the numbered output during a take.
        formats::writeFileAtomic(next,original);
        take.finish();terminal(take);
        check(take.stage()==Stage::failed&&!std::filesystem::exists(stem)&&formats::readFile(next)==original,
            "A numbered collision overwrote the existing file or left a partial take");
    }
    folder.clean();
    std::filesystem::remove(next);
    {
        WaveCapture take({stem,next},48000,42);
        pushStems(take);
        take.finish();terminal(take);take.rethrowFailure();
        const auto pcm=[&](const auto& path){return dm::decodePcmAudio(formats::Chunk::parse(formats::readFile(path)));};
        const auto first=pcm(stem),second=pcm(next);
        check(take.stage()==Stage::succeeded&&first.left==std::vector<float>(left.begin(),left.end())&&
            first.right==std::vector<float>(4)&&second.left==std::vector<float>(4)&&
            second.right==std::vector<float>(right.begin(),right.end()),"FileOutput did not write the isolated buffers");
    }
    folder.clean();

    auto audioPath=dm::newAudioPath("Capture Routing");
    const auto secondBuffer=dm::addAudioPathBuffer(audioPath,2,false);
    const auto mixIn=dm::addAudioPathBuffer(audioPath,2,true);
    dm::setAudioPathRoute(audioPath,0,0,{8,8,0,{secondBuffer}});
    dm::setAudioPathRoute(audioPath,0,{}, {0,8,0,{0,secondBuffer}});
    dm::addAudioPathSend(audioPath,secondBuffer,mixIn,-600);
    for(const auto buffer:{std::size_t(0),secondBuffer,mixIn})
        dm::insertAudioPathEffect(audioPath,buffer,dm::inspectAudioPath(audioPath).buffers[buffer].effects.size(),
            dm::fileOutputClass,"Take");
    std::vector<std::string> notices;
    const auto plan=desktop::prepareAudioPath(audioPath,notices);
    check(plan&&plan->fileOutput.buffers==3&&plan->fileOutput.issue.empty()&&
        std::get<engine::AudioFileOutput>(plan->path.buffers[secondBuffer].effects.back()).index==0&&
        std::get<engine::AudioFileOutput>(plan->path.buffers[0].effects.back()).index==1&&
        std::get<engine::AudioFileOutput>(plan->path.buffers[mixIn].effects.back()).index==2,
        "Capture numbering ignored authored route order, repeated a shared buffer, or skipped a Send");
    const auto reread=desktop::prepareAudioPath(formats::Chunk::parse(audioPath.encode()),notices);
    check(reread->fileOutput.pathKey==plan->fileOutput.pathKey,"Reload changed the FileOutput capture identity");
    dm::deleteAudioPathEffect(audioPath,secondBuffer,0);
    const auto disconnected=desktop::prepareAudioPath(audioPath,notices);
    check(disconnected->fileOutput.configured()&&!disconnected->fileOutput.buffers&&!disconnected->fileOutput.issue.empty(),
        "A disconnected FileOutput silently fell back to mix capture");
}
}
int main(int argc,char** argv){try{check(argc==2,"Expected case");const std::string name=argv[1];if(name=="wave_document")document();else if(name=="wave_track")track();else if(name=="wave_timeline_edit")timelineEdit();else if(name=="wave_parts")waveParts();else if(name=="wave_clipboard")waveClipboard();else if(name=="wave_selection")waveSelection();else if(name=="wave_variations")waveVariations();else if(name=="wave_auto_variations")waveAutoVariations();else if(name=="wave_randomization")waveRandomization();else if(name=="wave_invalidation")waveInvalidation();else if(name=="wave_streaming")waveStreaming();else if(name=="wave_resolver")resolver();else if(name=="wave_render")timing();else if(name=="wave_music_time")musicTime();else if(name=="segment_clock_loop")clockLoop();else if(name=="wave_export")exportAudio();else if(name=="wave_export_cancel")cancelExport();else if(name=="wave_export_snapshot")snapshotExport();else if(name=="wave_capture")captureWave();else throw std::runtime_error("Unknown case");std::cout<<"PASS "<<name<<'\n';return 0;}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
