#include <producer/formats/dls_edit.h>
#include <producer/formats/wave_edit.h>
#include <producer/project/document.h>
#include "../apps/desktop/src/playback/DlsPlayback.h"
#include <cmath>
#include <algorithm>
#include <iostream>
#include <stdexcept>
using namespace producer;
namespace dm=formats::directmusic;
namespace {
void check(bool value,const char* message){if(!value)throw std::runtime_error(message);}
template<class F>void rejects(F f){try{f();}catch(const std::exception&){return;}throw std::runtime_error("Invalid DLS edit accepted");}
formats::Chunk fixture(){auto root=dm::newDls("Collection");std::vector<float> pcm(1000);for(std::size_t i=0;i<pcm.size();++i)pcm[i]=static_cast<float>(std::sin(i*.1)*.5);dm::appendDlsWave(root,dm::newPcmWave("Wave",48000,pcm));dm::appendDlsInstrument(root,0,0,"Instrument",0);return root;}
void edit(){
    project::Document document(fixture());const auto original=document.bytes();auto region=dm::inspectDls(document.root()).regions.front();check(region.instrument==0&&region.index==0&&dm::inspectDls(document.root()).instruments[0].name=="Instrument","DLS ownership/name lost");
    region.keyLow=36;region.keyHigh=84;region.velocityLow=10;region.keyGroup=2;document.apply("Range",[&](auto& root){dm::changeDlsRegion(root,0,0,region);});check(!dm::dlsRegionAt(document.root(),0,0).find("wsmp"),"Range edit manufactured a sample override");
    check(document.undo()&&document.bytes()==original,"DLS range Undo lost original bytes");check(document.redo()&&dm::inspectDls(document.root()).regions[0].keyLow==36,"DLS range Redo failed");
    const auto before=document.bytes();region.loopStart=990;region.loopLength=20;rejects([&]{document.apply("Invalid loop",[&](auto& root){dm::changeDlsRegion(root,0,0,region);});});check(document.bytes()==before,"Invalid Region changed the document");
    document.apply("Unicode instrument",[](auto& root){dm::changeDlsInstrument(root,0,0x0102,41,"弦");});check(dm::inspectDls(document.root()).instruments[0].name=="弦","Unicode authoring name lost");
    auto legacy=fixture();auto& instrument=legacy.find("LIST","lins")->children[0];std::erase_if(instrument.children,[](const auto& c){return c.id=="LIST"&&c.type=="UNFO";});instrument.children.push_back(formats::container("LIST","UNFO",{formats::leaf("UXXX",{1,2,3})}));const auto info=instrument.find("LIST","INFO")->encode();check(dm::inspectDls(legacy).instruments[0].name=="Instrument","An unnamed UNFO hid the legacy INFO name");dm::changeDlsInstrument(legacy,0,0,1,"Instrument");check(!dm::dlsInstrumentAt(legacy,0).find("LIST","UNFO")->find("UNAM")&&dm::dlsInstrumentAt(legacy,0).find("LIST","INFO")->encode()==info,"Program edit rewrote unrelated name metadata");
    auto root=dm::newDls("Empty");check(dm::inspectDls(root).waves.empty()&&dm::inspectDls(root).instruments.empty(),"Empty collection is not a valid editor document");
    const auto emptyBytes=root.encode();
    rejects([&]{dm::appendDefaultDlsInstrument(root,0);});
    check(root.encode()==emptyBytes,"Instrument insertion without a Wave changed the collection");
    dm::appendDlsWave(root,dm::newPcmWave("Imported PCM",8000,std::vector<float>(800)));
    dm::appendDefaultDlsInstrument(root,0);
    dm::appendDefaultDlsInstrument(root,0);
    const auto catalog=dm::inspectDlsCatalog(root);
    const auto authored=dm::inspectDls(root);
    check(catalog.waves==std::vector<std::string>{"Imported PCM"}&&catalog.instruments.size()==2&&
        catalog.instruments[0].program==0&&catalog.instruments[1].program==1&&authored.regions.size()==2&&
        authored.regions[1].wave==0,"Tree and editor insertion lost a pool cue or default program");
    dm::Region initialSample;
    initialSample.unityNote=63;initialSample.fineTune=-7;
    initialSample.loopStart=16;initialSample.loopLength=34;
    dm::setDlsWaveSample(root,0,initialSample);
    dm::appendDefaultDlsInstrument(root,0,dm::DlsInstrumentDefaults::projectTree);
    dm::appendDefaultDlsInstrument(root,0,dm::DlsInstrumentDefaults::projectTree);
    const auto treeAuthored=dm::inspectDls(root);
    for(std::size_t i=2;i<4;++i){
        const auto& instrument=treeAuthored.instruments.at(i);
        const auto& region=treeAuthored.regions.at(i);
        check(instrument.bank==1&&instrument.program==i-2&&instrument.name.empty()&&
            region.wave==0&&region.keyLow==0&&region.keyHigh==127&&region.velocityLow==0&&region.velocityHigh==127&&region.options==1,
            "Tree Instrument default locale or Region differs from its requested bank and Wave");
        const auto& authoredRegion=dm::dlsRegionAt(root,i,0);
        check(dm::dlsWaveLink(authoredRegion).channel==1&&authoredRegion.find("rgnh")->data.size()==14&&
            authoredRegion.find("wsmp")->data==dm::dlsWaveAt(root,0).find("wsmp")->data&&
            dm::dlsPlaybackOverride(authoredRegion)==dm::DlsPlaybackOverride::inherited,
            "Tree Instrument mono linkage or copied Wave sample settings changed");
    }
    auto reloadedTree=formats::Chunk::parse(root.encode());
    auto individual=dm::inspectDls(reloadedTree).regions.at(3);
    individual.unityNote=70;
    dm::changeDlsRegion(reloadedTree,3,0,individual);
    dm::Region updatedWave;updatedWave.unityNote=65;updatedWave.fineTune=8;
    updatedWave.loopStart=100;updatedWave.loopLength=400;
    dm::setDlsWaveSample(reloadedTree,0,updatedWave);
    const auto retuned=dm::inspectDls(reloadedTree);
    check(retuned.regions.at(2).unityNote==63&&retuned.regions.at(2).fineTune==-7&&
        retuned.regions.at(2).loopLength==400&&retuned.regions.at(3).unityNote==70&&
        retuned.regions.at(3).fineTune==-7&&retuned.regions.at(3).loopLength==400,
        "A reloaded Tree Region lost Wave loop inheritance or replaced its Region tuning");
    auto malformed=document.root();formats::put32(malformed.find("colh")->data,0,4);rejects([&]{dm::inspectDls(malformed);});

    auto playbackRoot=fixture();
    auto waveSample=dm::waveParameters(dm::dlsWaveAt(playbackRoot,0));
    waveSample.loopStart=100;
    waveSample.loopLength=400;
    dm::setDlsWaveSample(playbackRoot,0,waveSample);
    const auto wavePlayback=dm::dlsSamplePlayback(dm::dlsWaveAt(playbackRoot,0),1000);
    dm::setDlsRegionPlaybackOverride(playbackRoot,0,0,false);
    dm::setDlsRegionPlaybackOverride(playbackRoot,0,0,true);
    check(dm::dlsPlaybackOverride(dm::dlsRegionAt(playbackRoot,0,0))==dm::DlsPlaybackOverride::region
        &&dm::dlsSamplePlayback(dm::dlsRegionAt(playbackRoot,0,0),1000)==wavePlayback,
        "Enabling a normal inherited Region did not copy Wave Playback values");

    auto releasePlayback=wavePlayback;
    releasePlayback.type=1;
    dm::setDlsRegionPlayback(playbackRoot,0,0,true,releasePlayback);
    auto& nativeRegion=playbackRoot.find("LIST","lins")->children[0].find("LIST","lrgn")->children[0];
    nativeRegion.find("prlp")->data.back()=0;
    project::Document playbackDocument(playbackRoot);
    const auto inherited=playbackDocument.bytes();
    const auto sampleBytes=nativeRegion.find("wsmp")->data;
    playbackDocument.apply("Enable Playback Override",[](auto& root){dm::setDlsRegionPlaybackOverride(root,0,0,true);});
    const auto enabled=playbackDocument.bytes();
    const auto reopened=formats::Chunk::parse(enabled);
    const auto& armedRegion=dm::dlsRegionAt(reopened,0,0);
    check(dm::dlsPlaybackOverride(armedRegion)==dm::DlsPlaybackOverride::armed
        &&armedRegion.find("wsmp")->data==sampleBytes
        &&desktop::auditionDls(reopened,0,0).front().loopType==1,
        "Enabling Playback controls changed the existing Region sample or sound");
    playbackDocument.apply("Disable Playback Override",[](auto& root){dm::setDlsRegionPlaybackOverride(root,0,0,false);});
    check(playbackDocument.bytes()==inherited&&playbackDocument.undo()
        &&playbackDocument.bytes()==enabled,"Cancelling the armed Playback override dropped the prior Region loop");
    playbackDocument.apply("Select Forward",[&](auto& root){dm::setDlsRegionPlayback(root,0,0,true,wavePlayback);});
    check(desktop::auditionDls(playbackDocument.root(),0,0).front().loopType==0
        &&dm::dlsPlaybackOverride(dm::dlsRegionAt(playbackDocument.root(),0,0))==dm::DlsPlaybackOverride::region,
        "Selecting Forward explicitly did not commit the Region loop");
    check(playbackDocument.undo()&&playbackDocument.bytes()==enabled
        &&playbackDocument.undo()&&playbackDocument.bytes()==inherited,
        "Playback Override Undo did not restore both authored states");
}
void pool(){
    auto root=fixture();auto& opaque=root.find("LIST","wvpl")->children[0].find("wsmp")->data;opaque.resize(26);formats::put32(opaque,0,24);formats::put32(opaque,20,0xdeadbeef);opaque[24]=7;opaque[25]=9;const std::vector<float> pcm(100,.25f);dm::appendDlsWave(root,dm::newPcmWave("Second",22050,pcm));dm::appendDlsInstrument(root,0,1,"Second",1);
    const auto before=root.encode();const auto old=dm::dlsCues(root);const auto oldSecond=formats::read32(root.find("ptbl")->data,12);const auto oldWave=dm::dlsWaveAt(root,1).encode();
    dm::Region value;value.loopStart=20;value.loopLength=80;dm::setDlsWaveSample(root,0,value);
    const auto result=dm::inspectDls(root);check(dm::dlsCues(root)==old&&formats::read32(root.find("ptbl")->data,12)==oldSecond+16,"Wave loop resize did not relocate pool offsets with stable cues");check(result.regions[0].loopStart==20&&result.regions[0].loopLength==80&&result.regions[1].wave==1,"Inherited loop or neighbouring link changed");check(dm::dlsWaveAt(root,1).encode()==oldWave,"Wave edit changed neighbouring PCM");
    value.loopLength=0;dm::setDlsWaveSample(root,0,value);check(root.encode()==before,"Removing the added loop changed unrelated bytes");
    auto region=dm::inspectDls(root).regions[0];region.unityNote=69;dm::changeDlsRegion(root,0,0,region);check(dm::dlsRegionAt(root,0,0).find("wsmp"),"Region tuning did not create an override");dm::inheritDlsRegionSample(root,0,0);check(dm::inspectDls(root).regions[0].unityNote==60&&!dm::dlsRegionAt(root,0,0).find("wsmp"),"Region sample inheritance did not restore Wave defaults");

    auto& first=root.find("LIST","wvpl")->children.front();
    auto author=formats::leaf("IENG",{'A',0});
    formats::put32(root.find("ptbl")->data,12,
        formats::read32(root.find("ptbl")->data,12)+static_cast<std::uint32_t>(author.encode().size()));
    first.find("LIST","INFO")->children.push_back(std::move(author));
    const auto field=dm::DlsWaveInfoField::author;
    check(dm::dlsWaveInfo(first,field)=="A","DLS Wave Info lost the authored INFO value");
    const auto sample=first.find("data")->encode();
    const auto collection=root.find("dlid")->encode();
    const auto other=dm::dlsWaveAt(root,1).encode();
    const auto identity=dm::newGuid();
    dm::setDlsWaveInfo(root,0,field,"作者");
    dm::setDlsWaveGuid(root,0,identity);
    auto roundTrip=formats::Chunk::parse(root.encode());
    const auto& updated=dm::dlsWaveAt(roundTrip,0);
    check(dm::dlsWaveInfo(updated,field)=="作者"&&updated.find("data")->encode()==sample
        &&formats::readGuid(updated.find("guid")->data,0)==identity
        &&updated.find("LIST","INFO")->find("IENG")->data==formats::Bytes({'A',0}),
        "DLS Wave Info or GUID edit modified PCM or discarded legacy metadata");
    check(dm::dlsCues(roundTrip)==old&&dm::dlsWaveAt(roundTrip,1).encode()==other
        &&roundTrip.find("dlid")->encode()==collection,
        "DLS Wave Info edit changed a neighbouring pool entry or collection GUID");
}
void regions(){
    auto root=fixture();auto& region=root.find("LIST","lins")->children[0].find("LIST","lrgn")->children[0];region.type="rgn2";region.children.push_back(formats::leaf("xtra",{1,2,3}));region.children.back().padding=0xef;
    dm::setDlsEnvelope(root,0,0,{.1,.2,.3,.4});const auto originalRegion=dm::dlsRegionAt(root,0,0).encode(),wave=dm::dlsWaveAt(root,0).encode(),table=root.find("ptbl")->encode();
    project::Document document(root);const auto before=document.bytes();document.apply("Duplicate",[](auto& c){check(dm::duplicateDlsRegion(c,0,0)==1,"Duplicate Region index incorrect");});
    check(dm::inspectDls(document.root()).regions.size()==2&&dm::dlsRegionAt(document.root(),0,1).encode()==originalRegion,"Region duplication lost type, articulation, padding or unknown data");
    check(document.undo()&&document.bytes()==before&&document.redo(),"Duplicate Region history failed");
    document.apply("Remove original",[](auto& c){dm::removeDlsRegion(c,0,0);});check(dm::dlsRegionAt(document.root(),0,0).encode()==originalRegion,"Deleting a Region changed its sibling");
    document.apply("Remove final",[](auto& c){dm::removeDlsRegion(c,0,0);});check(dm::inspectDls(document.root()).regions.empty()&&formats::read32(dm::dlsInstrumentAt(document.root(),0).find("insh")->data,0)==0,"Deleting the final Region left a stale header");
    document.apply("Add",[](auto& c){check(dm::appendDlsRegion(c,0,0)==0,"New Region index incorrect");});const auto value=dm::inspectDls(document.root()).regions[0];
    check(value.keyLow==0&&value.keyHigh==127&&value.velocityLow==0&&value.velocityHigh==127&&value.wave==0&&!dm::dlsRegionAt(document.root(),0,0).find("wsmp"),"New Region did not inherit Wave defaults");
    check(dm::dlsWaveAt(document.root(),0).encode()==wave&&document.root().find("ptbl")->encode()==table,"Region management changed pool or PCM");
    const auto bytes=document.bytes();rejects([&]{document.apply("Stale Region",[](auto& c){dm::removeDlsRegion(c,0,2);});});rejects([&]{document.apply("Missing Wave",[](auto& c){dm::appendDlsRegion(c,0,1);});});check(document.bytes()==bytes,"Invalid Region operation changed the document");
}
void pcmEdit(){
    auto root=fixture();dm::Region sample;sample.loopStart=10;sample.loopLength=200;dm::setDlsWaveSample(root,0,sample);
    dm::appendDlsWave(root,dm::newPcmWave("Neighbour",22050,std::vector<float>(100,.25f)));dm::appendDlsInstrument(root,0,1,"Shared Wave",0);dm::appendDlsInstrument(root,0,2,"Neighbour",1);
    const auto duplicate=dm::duplicateDlsRegion(root,0,0);auto value=dm::inspectDls(root).regions[0];value.unityNote=69;value.loopStart=50;value.loopLength=100;dm::changeDlsRegion(root,0,duplicate,value);
    const auto disjoint=dm::duplicateDlsRegion(root,0,duplicate);value.loopStart=800;value.loopLength=100;dm::changeDlsRegion(root,0,disjoint,value);
    auto& pool=root.find("LIST","wvpl")->children;pool.insert(pool.begin()+1,formats::leaf("xtra",{9,8,7}));pool[1].padding=0xfe;
    auto& table=root.find("ptbl")->data;table.insert(table.end(),4,0);formats::put32(table,4,3);formats::put32(table,12,static_cast<std::uint32_t>(pool[0].encode().size()+pool[1].encode().size()));formats::put32(root.find("LIST","lins")->children[1].find("LIST","lrgn")->children[0].find("wlnk")->data,8,2);
    const auto cues=dm::dlsCues(root);const auto wave=dm::dlsWaveAt(root,1).encode(),opaque=pool[1].encode(),identity=root.find("dlid")->encode();const auto nextOffset=formats::read32(table,12);
    project::Document document(root);const auto before=document.bytes();document.apply("Trim shared PCM",[](auto& c){dm::trimDlsWave(c,0,100,600);});const auto after=document.bytes();const auto view=dm::inspectDls(document.root());
    check(view.waves[0].mono.size()==500&&view.regions[0].loopStart==0&&view.regions[0].loopLength==110&&view.regions[1].loopStart==0&&view.regions[1].loopLength==50&&view.regions[1].unityNote==69&&view.regions[2].loopLength==0&&view.regions[3].loopLength==110,"Trim did not update inherited, explicit and disjoint Region loops together");
    check(!dm::dlsRegionAt(document.root(),0,0).find("wsmp")&&!dm::dlsRegionAt(document.root(),1,0).find("wsmp"),"Trim manufactured Region overrides");
    check(dm::dlsCues(document.root())==cues&&formats::read32(document.root().find("ptbl")->data,12)==nextOffset-1000,"Trim changed cue identity or failed to relocate the next Wave");
    check(dm::dlsWaveAt(document.root(),1).encode()==wave&&document.root().find("LIST","wvpl")->children[1].encode()==opaque&&document.root().find("dlid")->encode()==identity,"Trim changed adjacent PCM, opaque pool data or collection identity");
    check(document.undo()&&document.bytes()==before&&document.redo()&&document.bytes()==after,"DLS PCM trim was not one reversible command");
    const auto saved=formats::Chunk::parse(after);check(dm::inspectDls(saved).regions[3].loopLength==110,"DLS trim did not survive RIFF reload");
    const auto sampleBytes=dm::dlsWaveAt(document.root(),0).find("data")->data;document.apply("Scale",[](auto& c){dm::scaleDlsWave(c,0,50);});const auto& scaled=dm::dlsWaveAt(document.root(),0).find("data")->data;for(std::size_t i=0;i<scaled.size();i+=2)check(formats::readSigned16(scaled,i)==formats::readSigned16(sampleBytes,i)/2,"DLS PCM volume did not scale stored samples");
    check(document.undo()&&document.bytes()==after,"DLS PCM scale Undo lost data");const auto revision=document.revision();check(!document.apply("No change",[](auto& c){dm::scaleDlsWave(c,0,100);})&&document.revision()==revision,"Identity scale created spurious history");
    rejects([&]{document.apply("Empty",[](auto& c){dm::trimDlsWave(c,0,500,500);});});check(document.bytes()==after,"Invalid PCM trim changed the collection");
}
void pcmSplice(){
    auto root=fixture();
    dm::Region sample;sample.loopStart=100;sample.loopLength=200;
    dm::setDlsWaveSample(root,0,sample);
    auto override=dm::inspectDls(root).regions[0];override.loopStart=160;override.loopLength=40;
    dm::changeDlsRegion(root,0,0,override);
    dm::appendDlsInstrument(root,0,1,"Inherits",0);
    dm::appendDlsWave(root,dm::newPcmWave("Neighbour",22050,std::vector<float>(101,.25f)));
    const auto cues=dm::dlsCues(root);
    const auto neighbour=dm::dlsWaveAt(root,1).encode();
    const auto source=dm::dlsWaveAt(root,0).find("data")->data;
    const auto clip=dm::copyPcmFrames(dm::dlsWaveAt(root,0),120,180);
    auto dls=std::make_shared<project::Document>(root);
    const auto before=dls->bytes();
    dls->apply("Cut DLS Wave",[](auto& next){dm::eraseDlsWaveFrames(next,0,120,180);});
    auto view=dm::inspectDls(dls->root());
    auto expected=source;expected.erase(expected.begin()+240,expected.begin()+360);
    const auto cut=dls->bytes();
    check(dm::dlsWaveAt(dls->root(),0).find("data")->data==expected&&view.regions[0].loopStart==120&&view.regions[0].loopLength==20&&view.regions[1].loopStart==100&&view.regions[1].loopLength==140,"Cut lost PCM, shared loop or Region override");
    check(dm::dlsCues(dls->root())==cues&&dm::dlsWaveAt(dls->root(),1).encode()==neighbour&&
        !dm::dlsRegionAt(dls->root(),1,0).find("wsmp"),"Cut changed the next Wave or made an inherited loop explicit");
    dls->apply("Paste DLS Wave",[&](auto& next){dm::insertDlsWaveFrames(next,0,120,clip);});
    view=dm::inspectDls(dls->root());
    check(dm::dlsWaveAt(dls->root(),0).find("data")->data==source&&view.regions[0].loopStart==180&&view.regions[0].loopLength==20&&view.regions[1].loopLength==200,"Paste did not restore frames and move the explicit loop past the insertion");
    check(dls->undo()&&dls->bytes()==cut&&dls->undo()&&dls->bytes()==before&&dls->redo()&&dls->bytes()==cut&&dls->redo(),"PCM commands did not have independent history");

    dls->apply("Empty pool Wave",[](auto& next){dm::eraseDlsWaveFrames(next,0,0,1000);});
    const auto empty=dm::inspectDls(formats::Chunk::parse(dls->bytes()));
    check(empty.waves[0].mono.empty()&&empty.regions[0].loopLength==0&&empty.regions[1].loopLength==0,"Empty DLS Wave left an out-of-bounds loop");
    rejects([&]{desktop::auditionDlsWave(dls->root(),0);});
    auto song=dm::newSegment("Empty Wave silence");
    auto& band=dm::bandAt(song,{3,0});
    dm::BandInstrument voice;voice.pchannel=32;voice.flags=0x63;
    const auto row=dm::insertBandInstrument(band,voice);dm::assignBandCollection(band,row,dls->root(),1);
    project::Document segment(song);
    auto prepared=desktop::segmentDls(segment,{dls});
    check(prepared.samples.empty()&&prepared.routes.size()==1&&!prepared.notices.empty(),"Empty Region did not leave a silent DLS route");
    engine::Renderer renderer;
    const std::vector<music::Note> notes{{0,192,32,60,127}};
    renderer.setPlan(engine::RenderPlan::compile(notes,music::TempoMap{},768,48000,prepared.samples,{},{},{},{},{},prepared.routes));
    renderer.start();std::vector<float> output(512);
    renderer.render(output.data(),nullptr,512);
    check(std::all_of(output.begin(),output.end(),[](float v){return v==0;}),"Empty DLS Wave fell back to the default synth");
    dls->apply("Refill pool Wave",[&](auto& next){dm::insertDlsWaveFrames(next,0,0,clip);});
    check(desktop::auditionDlsWave(dls->root(),0).at(0).pcm().size()==60,"Pasting into an empty pool Wave did not make it playable");
}
void waveTransfer(){
    auto source=dm::newPcmWave("波形",48000,std::vector<float>(32));
    auto& format=source.find("fmt ")->data;
    formats::put16(format,2,2);formats::put16(format,12,4);formats::put32(format,8,192000);
    auto& pcm=source.find("data")->data;
    pcm.resize(128);
    for(std::size_t i=0;i<32;++i){
        formats::put16(pcm,i*4,static_cast<std::uint16_t>(1000+i));
        formats::put16(pcm,i*4+2,static_cast<std::uint16_t>(-2000-static_cast<int>(i)));
    }
    dm::Region sample;sample.unityNote=67;sample.fineTune=-13;sample.loopStart=3;sample.loopLength=17;sample.loopType=1;
    dm::setPcmWaveSample(source,sample);
    source.children.push_back(formats::leaf("JUNK",{1,5,9}));source.children.back().padding=0xbe;
    source.children.push_back(formats::leaf("dlid",formats::Bytes(18,0xa9)));
    formats::Bytes smpl(36);formats::put32(smpl,12,61);source.children.push_back(formats::leaf("smpl",smpl));
    const auto original=source.encode();

    auto root=fixture();
    auto& table=root.find("ptbl")->data;
    table.insert(table.begin()+8,4,0);formats::put32(table,4,2);table.push_back(0xab);
    auto& pool=root.find("LIST","wvpl")->children;
    pool.push_back(formats::leaf("JUNK",{2,3,4}));pool.back().padding=0xed;
    const auto prefix=pool[0].encode(),opaque=pool[1].encode();
    project::Document collection(root);
    const auto before=collection.bytes();
    std::size_t index=0;
    collection.apply("Add project Wave",[&](auto& next){index=dm::appendDlsWave(next,source);});
    check(index==1&&dm::dlsCues(collection.root())==std::vector<std::size_t>({0,0,1}),"Append changed an existing DLS cue alias");
    const auto& added=dm::dlsWaveAt(collection.root(),index);
    const auto& writtenTable=collection.root().find("ptbl")->data;
    check(formats::read32(writtenTable,16)==prefix.size()+opaque.size()&&writtenTable.back()==0xab,"Pool cue ignored opaque child, padding or table tail");
    check(source.encode()==original&&dm::dlsWaveAt(collection.root(),0).encode()==prefix&&dm::inspectDls(collection.root()).regions[0].wave==0,"Transfer modified the source or the existing Region");
    check(added.id=="LIST"&&added.type=="wave"&&added.find("guid")->data!=source.find("guid")->data&&
        added.find("dlid")->data!=source.find("dlid")->data&&added.find("dlid")->data[16]==0xa9,
        "Embedded Wave reused an identity or lost an ID extension");
    for(const auto* chunk:{"fmt ","data","wsmp","smpl","JUNK"})
        check(added.find(chunk)->encode()==source.find(chunk)->encode(),"Embedded Wave changed PCM or metadata");

    const auto saved=collection.bytes();
    auto exported=dm::extractDlsWave(collection.root(),index);
    check(dm::kind(exported)==dm::Kind::wave&&dm::documentName(exported)=="波形"&&
        exported.find("guid")->data!=added.find("guid")->data&&exported.find("guid")->data!=source.find("guid")->data&&
        exported.find("dlid")->data!=added.find("dlid")->data&&exported.find("dlid")->data.back()==0xa9,
        "Extracted Project Wave did not receive independent identities");
    for(const auto* chunk:{"fmt ","data","wsmp","smpl","JUNK"})
        check(exported.find(chunk)->encode()==source.find(chunk)->encode(),"Extracted Wave changed PCM or metadata");
    const auto decoded=dm::decodePcmAudio(formats::Chunk::parse(exported.encode()));
    check(decoded.left.size()==32&&decoded.right.size()==32&&decoded.left[0]>0&&decoded.right[0]<0,"Extracted stereo channels were lost");
    const auto loop=dm::waveParameters(exported);
    check(loop.unityNote==67&&loop.fineTune==-13&&loop.loopStart==3&&loop.loopLength==17&&loop.loopType==1,"Extracted sample settings changed");
    check(collection.bytes()==saved&&collection.undo()&&collection.bytes()==before&&collection.redo()&&collection.bytes()==saved,"Extraction mutated the collection or append was not reversible");

    auto bad=source;formats::put32(bad.find("wsmp")->data,32,33);
    auto untouched=formats::Chunk::parse(before);
    rejects([&]{dm::appendDlsWave(untouched,bad);});
    check(untouched.encode()==before,"Malformed source loop mutated collection on failure");
    auto legacy=source;
    std::erase_if(legacy.children,[](const auto& c){return c.id=="LIST"&&c.type=="UNFO";});
    legacy.children.push_back(formats::container("LIST","INFO",{formats::leaf("INAM",{0x8e,0})}));
    const auto legacyName=legacy.find("LIST","INFO")->encode();
    const auto imported=dm::appendDlsWave(untouched,legacy,"Imported PCM");
    const auto roundtrip=dm::extractDlsWave(untouched,imported);
    check(dm::documentName(roundtrip)=="Imported PCM"&&roundtrip.find("LIST","INFO")->encode()==legacyName,"Import guessed an ANSI encoding or discarded INFO");
}
void envelope(){
    auto root=fixture();auto& instrument=root.find("LIST","lins")->children[0];formats::Bytes data(12+12+3);formats::put32(data,0,12);formats::put32(data,4,1);formats::put32(data,8,0xdeadbeef);formats::put16(data,14,1);formats::put16(data,16,0x206);data[data.size()-3]=7;data[data.size()-2]=8;data.back()=9;instrument.children.push_back(formats::container("LIST","lart",{formats::leaf("art1",data)}));
    music::Envelope expected{.01,.2,.5,.3};dm::setDlsEnvelope(root,0,{},expected);const auto encoded=root.encode();dm::setDlsEnvelope(root,0,{},expected);check(root.encode()==encoded,"Repeated envelope save grew articulation blocks");
    const auto& saved=dm::dlsInstrumentAt(root,0).find("LIST","lart")->children[0].data;check(formats::read32(saved,8)==0xdeadbeef&&saved[saved.size()-3]==7&&formats::read16(saved,14)==1,"Envelope edit removed modulation, header extension or tail");
    auto value=dm::inspectDls(root).regions[0];check(std::abs(value.envelope.attack-.01)<1e-8&&std::abs(value.envelope.decay-.2)<1e-8&&value.envelope.sustain==.5&&std::abs(value.envelope.release-.3)<1e-8&&value.unsupportedArticulations==1,"Envelope units or inheritance incorrect");
    auto local=expected;local.attack=0;local.release=.1;dm::setDlsEnvelope(root,0,0,local);value=dm::inspectDls(root).regions[0];check(value.envelope.attack==0&&std::abs(value.envelope.release-.1)<1e-8,"Region EG1 override or instantaneous time incorrect");
    local.sustain=1.01;rejects([&]{dm::setDlsEnvelope(root,0,0,local);});
}
void playback(){
    const auto collection=[](float first,float second){auto root=dm::newDls("Playback");const std::vector<float> a(1000,first),b(1000,second);dm::appendDlsWave(root,dm::newPcmWave("A",48000,a));dm::appendDlsWave(root,dm::newPcmWave("B",48000,b));dm::appendDlsInstrument(root,0,0,"A",0);dm::appendDlsInstrument(root,0x0102,41,"B",1);dm::Region loop;loop.loopLength=1000;dm::setDlsWaveSample(root,0,loop);dm::setDlsWaveSample(root,1,loop);dm::setDlsEnvelope(root,0,{},music::Envelope{0,0,1,.01});dm::setDlsEnvelope(root,1,{},music::Envelope{0,0,1,.01});return std::make_shared<project::Document>(std::move(root));};
    auto first=collection(.5f,-.5f),second=collection(.25f,.25f);auto root=dm::newSegment("DLS Source");auto& band=dm::bandAt(root,{3,0});dm::BandInstrument i;i.pchannel=32;i.flags=0x63;const auto row=dm::insertBandInstrument(band,i);dm::assignBandCollection(band,row,first->root(),1);i.pchannel=48;const auto other=dm::insertBandInstrument(band,i);dm::assignBandCollection(band,other,first->root(),1);
    auto retained=dm::inspectBand(band).instruments[row];retained.collection->children.push_back(formats::leaf("xtra",{1,2,3}));retained.collection->children.back().padding=0xfe;retained.collection->find("refh")->data.insert(retained.collection->find("refh")->data.end(),{0xab,0xcd});retained.collection->children.push_back(formats::leaf("file",formats::utf16le("old.dls")));const auto opaque=retained.collection->find("xtra")->encode();dm::changeBandInstrument(band,row,retained);
    auto same=band;
    formats::put32(retained.collection->find("refh")->data,16,19);
    dm::changeBandInstrument(same,row,retained);
    dm::assignBandCollection(same,row,first->root(),0);
    const auto sameCollection=dm::inspectBand(same).instruments[row];
    check(sameCollection.patch==0&&dm::bandCollection(*sameCollection.collection).filename=="old.dls",
        "Changing the patch in an external collection dropped its active file reference");
    dm::assignBandCollection(same,row,second->root(),0);
    check(dm::bandCollection(*dm::inspectBand(same).instruments[row].collection).filename.empty(),
        "A different collection inherited the previous collection's active file reference");
    auto next=band;dm::assignBandCollection(next,row,second->root(),1);const auto reassigned=dm::inspectBand(next).instruments[row].collection;check(reassigned&&reassigned->find("xtra")->encode()==opaque&&reassigned->find("refh")->data.size()==22&&reassigned->find("refh")->data.back()==0xcd&&reassigned->find("file")&&dm::bandCollection(*reassigned).filename.empty(),"DLS reassignment discarded opaque reference metadata or reactivated an old filename");dm::setBandEvent(root,3,{},384,384,next);dm::insertNote(root,2,{0,192,32,60,127});dm::insertNote(root,2,{384,192,32,60,127});
    project::Document document(root);const auto prepared=desktop::segmentDls(document,{first,second});check(prepared.samples.size()==6,"Timed DLS assignments lost instruments or PChannels");const engine::Sample* a=nullptr;const engine::Sample* b=nullptr;for(const auto& s:prepared.samples)if(s.routeBegin==0&&s.program==0){if(s.pchannel==32)a=&s;if(s.pchannel==48)b=&s;}check(a&&b&&a->sharedPcm==b->sharedPcm,"DLS Regions copied shared PCM per PChannel");
    const auto& view=document.segment();std::vector<music::Note> notes;for(const auto& n:view.notes)notes.push_back(n.note);engine::Renderer renderer;renderer.setPlan(engine::RenderPlan::compile(notes,music::TempoMap{},1536,48000,prepared.samples,{}, {},view.midi));renderer.start();std::vector<float> output(22000);renderer.render(output.data(),nullptr,static_cast<int>(output.size()));check(output[1000]<-.01&&output[14000]>.01,"Bank/program or timed collection routing used the wrong PCM");
    auto raw=view.midi;raw.push_back({600,{32,0xc0,127,0}});notes.push_back({768,192,32,60,127});renderer.setPlan(engine::RenderPlan::compile(notes,music::TempoMap{},1536,48000,prepared.samples,{}, {},raw));renderer.start();output.resize(30000);renderer.render(output.data(),nullptr,static_cast<int>(output.size()));for(int frame=24000;frame<30000;++frame)check(output[static_cast<std::size_t>(frame)]==0,"Unmatched explicit DLS patch fell back to a sine voice");
    rejects([&]{desktop::segmentDls(document,{first});});
}
void sampler(){
    engine::Sample sample;sample.mono.assign(1000,.5f);sample.loopLength=1000;sample.envelope={.01,.01,.5,.01};engine::Renderer renderer;
    const auto plan=engine::RenderPlan::compile({{0,768,0,60,127}},music::TempoMap{},1536,48000,{sample,sample});renderer.setPlan(plan);renderer.start();std::vector<float> output(25000);renderer.render(output.data(),nullptr,1000);check(renderer.activeVoices()==2&&renderer.sampleFrames()==1000&&renderer.dlsFrames()==1000&&renderer.waveFrames()==0,"Overlapping DLS Regions were not layered");renderer.render(output.data()+1000,nullptr,24000);
    const auto level=[](double envelope){return std::tanh(.5*.3*.70710678*.45*envelope*2);};check(std::abs(output[239]-level(.5))<1e-6&&std::abs(output[479]-level(1))<1e-6&&std::abs(output[959]-level(.5))<1e-6,"ADSR sample times or linear sustain incorrect");for(int i=24480;i<25000;++i)check(output[static_cast<std::size_t>(i)]==0,"ADSR release left a sounding layer");
    sample.keyGroup=1;sample.envelope.release=1;renderer.setPlan(engine::RenderPlan::compile({{0,768,0,60,127},{384,768,0,61,127}},music::TempoMap{},1536,48000,{sample}));renderer.start();std::vector<float> grouped(14000);renderer.render(grouped.data(),nullptr,14000);check(renderer.activeVoices()==1,"DLS key group did not choke the previous key");
    renderer.setPlan(plan);renderer.start(700);std::vector<float> seek(500);renderer.render(seek.data(),nullptr,500);for(std::size_t i=0;i<seek.size();++i)check(std::abs(seek[i]-output[700+i])<1e-6,"Seek did not restore envelope age");

    sample.keyGroup=0;
    sample.envelope.release=.5;
    const auto releasePlan=engine::RenderPlan::compile({{0,768,0,60,127}},music::TempoMap{},1536,48000,{sample,sample});
    renderer.setPlan(releasePlan);
    renderer.start();
    std::vector<float> release(48000);
    renderer.render(release.data(),nullptr,static_cast<int>(release.size()));
    check(std::abs(release[35999]-level(.5*std::pow(10.,-48./20)))<1e-7,
        "DLS EG1 Release did not apply the specified dB slope");
    const auto firstSilent=24000+static_cast<int>(std::ceil(24000*(1+20*std::log10(.5)/96)))-1;
    check(release[static_cast<std::size_t>(firstSilent-1)]>0&&
        std::all_of(release.begin()+firstSilent,release.end(),[](float value){return value==0;}),
        "DLS EG1 Release did not stop at -96 dB from peak");
    renderer.start(35000);
    renderer.render(seek.data(),nullptr,static_cast<int>(seek.size()));
    check(std::equal(seek.begin(),seek.end(),release.begin()+35000),"Seek did not restore the DLS Release envelope");
}
void conditions(){
    using Condition=dm::DlsCondition;
    const dm::DlsQueries native{{dm::dlsSamplePlaybackRate,48000}};
    const dm::DlsQueries simulated{{dm::dlsSamplePlaybackRate,44100}};
    const auto query=[](std::uint8_t op,const formats::Guid& id){
        formats::Bytes bytes{op,0};
        bytes.insert(bytes.end(),id.begin(),id.end());
        return bytes;
    };
    const auto at48000=[&]{
        auto bytes=query(0x11,dm::dlsSamplePlaybackRate);
        bytes.insert(bytes.end(),{0x10,0,0x80,0xbb,0,0,0x0e,0});
        return bytes;
    };
    const formats::Guid unknown{0x11,0x22};
    const auto unknownQuery=query(0x11,unknown);
    auto guarded=query(0x12,unknown);
    guarded.insert(guarded.end(),unknownQuery.begin(),unknownQuery.end());
    guarded.insert(guarded.end(),{8,0});
    check(dm::evaluateDlsCondition(at48000(),native)==Condition::match&&
          dm::evaluateDlsCondition(at48000(),simulated)==Condition::mismatch,"Sample playback rate did not change the condition");
    check(dm::evaluateDlsCondition(unknownQuery,native)==Condition::unsupported&&
          dm::evaluateDlsCondition(guarded,native)==Condition::mismatch,"Unknown query did not respect its capability guard");
    check(dm::evaluateDlsCondition(query(0x12,dm::dlsGmHardware),{{dm::dlsGmHardware,0}})==Condition::match,
          "QUERYSUPPORTED confused a known zero with a missing value");
    const formats::Bytes ordered{0x10,0,3,0,0,0,0x10,0,7,0,0,0,5,0,0x10,0,4,0,0,0,0x0e,0};
    check(dm::evaluateDlsCondition(ordered,native)==Condition::match,"CDL subtraction reversed the pop order");
    const formats::Bytes zeroDivide{0x10,0,0,0,0,0,0x10,0,3,0,0,0,7,0};
    const formats::Bytes truncated{0x10,0,1};
    const formats::Bytes unrecognized{0xfa,0xff};
    check(dm::evaluateDlsCondition(zeroDivide,native)==Condition::invalid&&
          dm::evaluateDlsCondition(truncated,native)==Condition::invalid&&
          dm::evaluateDlsCondition(unrecognized,native)==Condition::unsupported,"Invalid and unsupported expressions were not distinguished");

    auto root=dm::newDls("Conditional Collection");
    dm::appendDlsWave(root,dm::newPcmWave("48 kHz target",48000,std::vector<float>(512,.5f)));
    dm::appendDlsWave(root,dm::newPcmWave("Alternate target",48000,std::vector<float>(512,-.5f)));
    dm::appendDlsInstrument(root,0,0,"Conditional Instrument",0);
    dm::appendDlsRegion(root,0,1);
    dm::appendDlsRegion(root,0,0);
    auto& regions=root.find("LIST","lins")->children[0].find("LIST","lrgn")->children;
    auto other=at48000();
    other.insert(other.end(),{0x0f,0});
    regions[0].children.push_back(formats::leaf("cdl ",at48000()));
    regions[1].children.push_back(formats::leaf("cdl ",other));
    regions[2].children.push_back(formats::leaf("cdl ",unknownQuery));
    regions[0].children.push_back(formats::container("LIST","lar2",{formats::leaf("cdl ",unknownQuery)}));
    const auto original=root.encode();
    auto opened=formats::Chunk::parse(original);
    const auto view=dm::inspectDls(opened,&native);
    check(view.regions.size()==3&&view.regions[0].unresolvedArticulationCondition&&
          view.regions[1].condition==Condition::mismatch&&view.regions[2].condition==Condition::unsupported,
          "Audition inspection lost authored Regions or their conditions");

    const auto rendered=[](engine::SegmentPlayback material){
        engine::Renderer renderer;
        renderer.setPlan(material.compile(48000));
        renderer.start();
        std::array<float,128> output{};
        renderer.render(output.data(),nullptr,static_cast<int>(output.size()));
        return output[64];
    };
    const auto preview=[&](const dm::DlsQueries& target,std::optional<std::size_t> region={}){
        engine::SegmentPlayback material;
        material.length=768;
        material.notes.push_back({0,192,0,60,96});
        material.routes.push_back({});
        material.samples=desktop::auditionDls(opened,0,region,&target);
        return rendered(std::move(material));
    };
    check(preview(native)>.01f&&preview(simulated)<-.01f&&preview(simulated,0)==0&&preview(native,2)==0,
          "Conditional audition used the wrong PCM or fell back to another voice");

    auto collection=std::make_shared<project::Document>(opened);
    auto segment=dm::newSegment("Conditional Sequence");
    auto& band=dm::bandAt(segment,{3,0});
    dm::BandInstrument voice;
    voice.pchannel=32;
    voice.flags=0x63;
    dm::assignBandCollection(band,dm::insertBandInstrument(band,voice),opened,0);
    project::Document source(segment);
    const auto catalog=desktop::snapshotCatalog({collection});
    std::vector<std::string> notices;
    check(rendered(desktop::sequenceKeyAudition(source,catalog,32,1,60,0,&simulated,&notices))<-.01f&&!notices.empty(),
          "Sequence keyboard did not use the same target and warn about unresolved Regions");
    check(opened.encode()==original,"Audition rewrote the collection, conditions or PCM");
    opened.children.push_back(formats::leaf("cdl ",at48000()));
    check(preview(simulated)==0,"Collection condition did not silence its Regions");
}
void pitch(){
    auto root=dm::newDls("Pitch");std::vector<float> pcm(4800);for(std::size_t i=0;i<pcm.size();++i)pcm[i]=static_cast<float>(.5*std::sin(i*440*2*std::acos(-1.0)/48000));dm::appendDlsWave(root,dm::newPcmWave("A4",48000,pcm));dm::Region settings;settings.unityNote=69;settings.loopLength=4800;
    const auto frequency=[&](){engine::Renderer renderer;renderer.setPlan(engine::RenderPlan::compile({{0,1536,0,60,100}},music::TempoMap{},3072,48000,desktop::auditionDlsWave(root,0)));renderer.start();std::vector<float> output(30000);renderer.render(output.data(),nullptr,30000);std::vector<int> crossings;for(int i=1;i<30000;++i)if(output[static_cast<std::size_t>(i-1)]<0&&output[static_cast<std::size_t>(i)]>=0)crossings.push_back(i);check(crossings.size()>100,"Pitch fixture did not sustain enough cycles");return (crossings.size()-1)*48000.0/(crossings.back()-crossings.front());};
    dm::setDlsWaveSample(root,0,settings);check(std::abs(frequency()-261.625565)<.05,"Root key resampling did not produce MIDI 60");settings.fineTune=100;dm::setDlsWaveSample(root,0,settings);check(std::abs(frequency()-277.182631)<.05,"DLS fine tuning was not applied in cents");
}
}
int main(int argc,char** argv){try{check(argc==2,"Expected case");const std::string name=argv[1];if(name=="dls_edit")edit();else if(name=="dls_pool")pool();else if(name=="dls_envelope")envelope();else if(name=="dls_playback")playback();else if(name=="dls_sampler")sampler();else if(name=="dls_pitch")pitch();else if(name=="dls_regions")regions();else if(name=="dls_pcm_edit")pcmEdit();else if(name=="dls_pcm_splice")pcmSplice();else if(name=="dls_wave_transfer")waveTransfer();else if(name=="dls_conditions")conditions();else throw std::runtime_error("Unknown case");std::cout<<"PASS "<<name<<'\n';return 0;}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
