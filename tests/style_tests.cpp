#include <producer/formats/style.h>
#include <producer/project/session.h>
#include <algorithm>
#include <iostream>
#include <random>
#include <stdexcept>

using namespace producer;
namespace dm=formats::directmusic;
namespace {
void check(bool value,const char* message){if(!value)throw std::runtime_error(message);}
template<class F>void rejects(F operation){try{operation();}catch(const std::exception&){return;}throw std::runtime_error("Invalid Style edit accepted");}
void layout(){
    auto starter=dm::newAuthoringStyle("Style1");
    const auto authored=dm::inspectStyle(starter);
    const auto initialBands=dm::inspectStyleBands(starter);
    check(authored.settings.meter==dm::StyleMeter{}&&authored.settings.tempo==120
        &&authored.patterns.size()==1&&authored.patterns[0].name=="Pattern1"&&!authored.patterns[0].isMotif()
        &&authored.patterns[0].settings.grooveLow==1&&authored.patterns[0].destinationGroove==std::pair{1u,100u}
        &&formats::read32(dm::stylePatternAt(starter,0).find("rhtm")->data,0)==1
        &&initialBands.size()==1&&initialBands[0].name=="Band1","Authoring Style did not have the original starter contents");
    starter.children.push_back(formats::leaf("meta",{4,6,8}));
    const auto opaque=starter.children.back().encode();
    const auto next=dm::addStyleBand(starter,"Second");
    const auto bandIdentity=dm::bandAt(starter,next).find("guid")->data;
    project::Document defaults(starter);
    const auto initial=defaults.bytes();
    defaults.apply("Default Band",[&](auto& r){dm::setDefaultStyleBand(r,next);});
    check(dm::bandAt(defaults.root(),dm::BandAddress::styleBand(0)).find("guid")->data==bandIdentity
        &&defaults.root().find("meta")->encode()==opaque&&defaults.undo()&&defaults.bytes()==initial&&defaults.redo(),
        "Default Band changed unrelated chunks, identity, or exact Undo");
    auto root=dm::newStyle("作曲");
    auto& header=root.find("styh")->data;header.resize(19,0x8d);std::fill_n(header.begin()+4,4,0x8d);formats::putDouble(header,8,96);
    root.children.push_back(formats::leaf("meta",{4,6,8}));root.children.back().padding=0x83;
    check(dm::inspectStyle(root).settings.tempo==96,"Alternative Style header layout lost the tempo");
    auto unnamed=root;
    std::erase_if(unnamed.children,[](const auto& chunk){return chunk.id=="LIST"&&chunk.type=="UNFO";});
    auto expectedTiming=unnamed;
    formats::putDouble(expectedTiming.find("styh")->data,8,137);
    dm::changeStyleTiming(unnamed,{{4,4,4},137});
    check(unnamed.encode()==expectedTiming.encode(),"A Style tempo edit wrote a name or changed other chunks");
    const auto pattern=dm::addStylePattern(root,"Verse",2);
    const auto motif=dm::addStylePattern(root,"Tag",3,true);
    project::Document document(root);
    const auto original=document.bytes();
    check(dm::documentName(document.root())=="作曲"&&dm::inspectStyle(document.root()).patterns[motif].isMotif(),"Style or Motif factory failed");
    document.apply("Settings",[](auto& r){dm::changeStyleSettings(r,"楽曲",{{3,8,2},132.5});});
    const auto settings=dm::inspectStyle(document.root());
    check(settings.settings.meter==dm::StyleMeter{3,8,2}&&settings.settings.tempo==132.5&&settings.patterns[pattern].settings.meter==dm::StyleMeter{},"Style defaults changed an authored Pattern meter");
    const auto& newHeader=document.root().find("styh")->data;
    check(newHeader.size()==19&&newHeader[4]==0x8d&&newHeader[7]==0x8d&&newHeader[18]==0x8d
        &&document.root().find("meta")->encode()==root.find("meta")->encode(),"Style settings rewrote opaque fields");
    check(document.undo()&&document.bytes()==original&&document.redo(),"Style Settings Undo / Redo lost bytes");
    document.apply("Pattern Layout",[&](auto& r){dm::changeStylePattern(r,pattern,"Verse 2",{{5,8,3},3,5,45,1});});
    auto parsed=dm::inspectStyle(document.root());
    const auto& layout=parsed.patterns[pattern];
    check(layout.name=="Verse 2"&&dm::stylePatternLength(layout.settings.meter,layout.settings.measures)==5760&&layout.settings.grooveHigh==45
        &&dm::stylePatternAt(document.root(),pattern).find("rhtm")->data.size()==12&&parsed.parts[0].measures==1,"Pattern layout changed its Part or lost its rhythm");
    document.apply("Motif Loop",[&](auto& r){dm::changeStyleMotifSettings(r,motif,{2,0,384,1536,2});});
    const auto previous=document.bytes();
    rejects([&]{document.apply("Invalid Motif",[&](auto& r){dm::changeStylePattern(r,motif,"Tag",{{1,8,2},1,0,100,dm::styleMotif});});});
    check(previous==document.bytes()&&dm::inspectStyle(document.root()).patterns[motif].motif->loopEnd==1536,"Invalid layout changed a Motif or its loop");
    auto flags=std::find_if(root.children.rbegin(),root.children.rend(),[](const auto& child){return child.type=="pttn";});
    auto& motifHeader=flags->find("ptnh")->data;
    motifHeader.resize(18,0xab);
    formats::put32(motifHeader,12,0x4000u);
    dm::setStyleVariationReset(root,motif,false);
    const auto persisted=dm::inspectStyle(formats::Chunk::parse(root.encode()));
    check(!persisted.patterns[motif].resetVariationOnPlay&&formats::read32(motifHeader,12)==0x4001u&&
        motifHeader[16]==0xab&&motifHeader[17]==0xab,"Motif variation persistence changed opaque flags or tail");
    dm::setStyleVariationReset(root,motif,true);
    check(formats::read32(motifHeader,12)==0x4000u,"Motif reset changed other Pattern flags");
    motifHeader.resize(10);
    const auto legacy=root.encode();
    dm::setStyleVariationReset(root,motif,true);
    check(root.encode()==legacy,"Default reset rewrote a legacy Pattern header");
    dm::setStyleVariationReset(root,motif,false);
    check(!dm::inspectStyle(root).patterns[motif].resetVariationOnPlay&&motifHeader.size()==16&&
        motifHeader[10]==0&&motifHeader[11]==100,"Motif persistence was lost when upgrading a legacy header");
    constexpr auto opaqueFlag=0x2u;
    check(dm::motifPlaybackResolution(dm::triggerBeat|opaqueFlag,dm::triggerBar)==(dm::triggerBeat|opaqueFlag)&&
        dm::motifPlaybackResolution(dm::triggerDefault|dm::triggerBeat|dm::triggerAfterPrepare|opaqueFlag,dm::triggerBar|dm::triggerMarker)==
        (dm::triggerBar|dm::triggerMarker|dm::triggerAfterPrepare|opaqueFlag),"Motif Default did not inherit only the host boundary and marker");
    auto invalid=document.root();
    invalid.children.erase(std::find_if(invalid.children.begin(),invalid.children.end(),[](const auto& c){return c.type=="part";}));
    rejects([&]{project::Document bad(invalid);});
    auto largeStride=document.root();
    formats::put32(largeStride.find("LIST","part")->find("note")->data,0,UINT32_MAX);
    const auto retained=largeStride.encode();
    rejects([&]{dm::insertStyleNote(largeStride,0,{});});
    check(largeStride.encode()==retained,"An excessive note stride changed the document");
}
void ownership(){
    auto root=dm::newStyle("Shared");
    dm::addStylePattern(root,"Pattern",4);
    dm::insertStyleNote(root,0,{4,700,1,static_cast<std::int16_t>(-9),64,91,0});
    auto& part=*root.find("LIST","part");
    part.children.push_back(formats::leaf("tail",{1,2,3}));part.children.back().padding=0xfa;
    auto& data=part.find("note")->data;data.resize(32,0xcc);formats::put32(data,0,28);
    auto& ref=root.find("LIST","pttn")->find("LIST","pref")->find("prfc")->data;ref.resize(22);
    formats::put16(ref,16,4);ref[20]=0x71;
    const auto original=part.encode();
    project::Document document(root);
    document.apply("Duplicate",[](auto& r){dm::duplicateStylePattern(r,0,"Copy");});
    auto view=dm::inspectStyle(document.root());
    check(view.parts.size()==1&&view.patterns[0].parts[0].part==view.patterns[1].parts[0].part
        &&!view.patterns[1].parts[0].pchannel&&view.patterns[1].parts[0].logicalPart==4,"Duplicate did not share a legacy PartRef");
    const auto shared=document.bytes();
    document.apply("Unique",[](auto& r){check(dm::unshareStylePart(r,1,0),"Unique did not detect the shared Part");});
    view=dm::inspectStyle(document.root());
    check(view.parts.size()==2&&view.patterns[0].parts[0].part!=view.patterns[1].parts[0].part,"Make Unique changed both bindings");
    const auto unique=document.bytes();
    check(document.undo()&&document.bytes()==shared&&document.redo()&&document.bytes()==unique,"Part GUID changed across Undo / Redo");
    const auto firstId=view.parts[0].identity;
    auto isolated=view.patterns[1].parts[0];
    document.apply("Edit unique",[&](auto& r){
        isolated.pchannel=32;isolated.variationLock=12;isolated.variationMode=4;
        dm::changeStylePartRef(r,1,0,isolated);
        dm::setStylePartVariation(r,isolated.part,31,0x88776655);
        auto note=view.parts[isolated.part].notes[0];note.musicValue=76;
        dm::insertStyleNote(r,isolated.part,note,0);
    });
    view=dm::inspectStyle(document.root());
    const auto& copy=dm::stylePatternAt(document.root(),1).find("LIST","pref")->find("prfc")->data;
    check(view.parts[0].identity==firstId&&view.parts[0].notes.size()==1&&view.parts[0].notes[0].musicValue==64&&document.root().find("LIST","part")->encode()==original,
        "Editing an isolated Part changed the source Part or its opaque data");
    check(copy.size()==28&&copy[20]==0x71&&view.patterns[1].parts[0].pchannel==32
        &&view.parts[isolated.part].variationChoices[31]==0x88776655&&view.parts[isolated.part].notes[1].musicValue==76,"PartRef edit, Variation or cloned note lost native fields");
    document.apply("Remove",[](auto& r){dm::deleteStylePattern(r,1);});
    check(dm::inspectStyle(document.root()).parts.size()==1&&document.root().find("LIST","part")->encode()==original,
          "Deleting a Pattern pruned another Pattern's Part");
}
void embeddedPartProperties(){
    auto root=dm::newPatternTrack({{1,4,4},100});
    dm::addEmbeddedPatternDisplay(root,0,1);
    const auto linked=dm::linkEmbeddedPatternPart(root,0,11);
    const auto original=dm::inspectStyle(root);
    dm::setStylePartNoteColour(root,0,0,dm::StyleNoteColour::unselected,0x1cac40,1);
    dm::setStylePartNoteColour(root,0,linked,dm::StyleNoteColour::selected,0x00ffff);
    const auto coloured=dm::inspectStyle(formats::Chunk::parse(root.encode()));
    const auto& refs=coloured.patterns.front().parts;
    check(refs[0].displays[0].noteColours.unselected==0x0a0aff&&
        refs[0].displays[1].noteColours.unselected==0x1cac40&&
        refs[linked].displays[0].noteColours.selected==0x00ffff&&refs[0].editLinked&&refs[linked].editLinked&&
        coloured.parts[0].identity==original.parts[0].identity,"Note colour changed the wrong display or broke its link");
    rejects([&]{dm::setStylePartNoteColour(root,0,0,dm::StyleNoteColour::unselected,0,2);});

    dm::setStylePartPlayMode(root,0,6);
    music::HarmonyTimeline harmony{{},{{768,{0,{{0x91,music::majorScale,0,15,7,7}}}}}};
    dm::insertStyleNote(root,0,{4,191,1,0,0x4030,100,dm::stylePlayFromPart});
    dm::insertStyleNote(root,0,{2,191,1,0,72,88,0});
    dm::setStylePartInversion(root,0,{{},true},&harmony);
    check(dm::inspectStyle(root).parts[0].inversion.range==music::InversionRange{59,73},
        "Automatic range ignored the note's authored chord");
    const auto scale=root.encode();
    dm::changeEmbeddedPatternPartPlayMode(root,0,2,harmony);
    const auto fixed=dm::inspectStyle(root);
    check(fixed.parts[0].playMode==2&&fixed.parts[0].notes[0].musicValue==53&&
        fixed.parts[0].notes[0].playMode==dm::stylePlayFromPart&&fixed.parts[0].notes[1].musicValue==72&&
        fixed.parts[0].inversion.range==music::InversionRange{59,73},"Default Play Mode changed the notes' pitches");
    dm::changeEmbeddedPatternPartPlayMode(root,0,6,harmony);
    check(root.encode()==scale,"Changing the Default Play Mode and back changed the saved notes");

    auto levels=dm::newPatternTrack({{1,4,4},100});
    dm::setStylePartPlayMode(levels,0,dm::stylePlayChordScale);
    dm::insertStyleNote(levels,0,{0,191,1,0,0x5100,100,dm::stylePlayFromPart});
    const auto sibling=dm::linkEmbeddedPatternPart(levels,0,11);
    const music::HarmonyTimeline chord{{},{{0,{0,{
        {0x91,music::majorScale,0xffffff,1,0,0},{0x89,music::majorScale,0xffffff,4,0,0}
    }}}}};
    dm::changeEmbeddedPatternPartChordLevel(levels,0,2,chord);
    const auto revoiced=dm::inspectStyle(formats::Chunk::parse(levels.encode()));
    const auto& selected=revoiced.patterns.front().parts[0];
    const auto& untouched=revoiced.patterns.front().parts[sibling];
    check(selected.subChordLevel==2&&untouched.subChordLevel==0&&selected.part!=untouched.part&&
        revoiced.parts[selected.part].notes[0].musicValue==0x5101&&revoiced.parts[untouched.part].notes[0].musicValue==0x5100,
        "Changing a linked reference's Chord Level changed its displayed pitch or the sibling's notes");
}
void embeddedVariationChoices(){
    auto root=dm::newPatternTrack({{1,4,4},100});
    const auto partChunk=[](auto& source){
        return source.find("LIST","pttn")->find("LIST","part");
    };
    constexpr auto first=0x7ffffffeu,disabled=0x20000000u,second=0x7fbfffffu;
    for(std::size_t row=0;row<32;++row)
        dm::setStylePartVariation(root,0,row,row==0?first:row==1?second:0x7fffffffu);
    dm::setEmbeddedPatternVariationsEnabled(root,0,0x3,false);
    const auto oldDesign=partChunk(root)->find("pptd")->data;
    auto words=dm::inspectStyle(root).parts[0].variationChoices;
    words[0]=second;
    words[2]=disabled;
    words[31]=0xa0000000u;
    dm::setEmbeddedPatternVariationChoices(root,0,0x80000005u,words);
    auto restored=formats::Chunk::parse(root.encode());
    const auto part=dm::inspectStyle(restored).parts.at(0);
    const auto& design=partChunk(restored)->find("pptd")->data;
    check(part.variationChoices==words&&part.disabledVariations==0x80000006u&&
        formats::read32(design,0)==0x80000006u&&formats::read32(design,4)==0&&
        formats::read32(design,8)==second&&formats::read32(design,12)==disabled&&
        formats::read32(design,128)==0xa0000000u&&
        std::equal(design.begin()+132,design.end(),oldDesign.begin()+132,oldDesign.end()),
        "Replacing Variation Choices changed unrelated rows or kept stale disabled choices");
    dm::setEmbeddedPatternVariationsEnabled(restored,0,0x6,true);
    const auto strip=dm::inspectStyle(restored).parts[0].variationChoices;
    check(strip[1]==second&&strip[2]==0x7fffffffu,"Timeline Enable lost its recorded choices");
}
void embeddedPatternExtraBars(){
    auto root=dm::newBlankSegment("Pattern bars");
    dm::setSegmentSettings(root,{4608});
    dm::setMeterEvent(root,0,0,{0,1,4,4});
    const auto track=dm::addTrack(root,dm::TrackType::patterns);
    auto& pattern=dm::patternTrackAt(root,track);
    auto settings=dm::inspectStyle(pattern).patterns[0].settings;
    settings.measures=6;
    dm::changeStylePattern(pattern,0,"Pattern",settings);
    dm::setEmbeddedPatternPartLength(pattern,0,6,{1,true});
    dm::setEmbeddedPatternDisplayVariations(pattern,0,1);
    dm::insertStyleNote(pattern,0,{0,191,1,-576,79,100,0});
    dm::insertStyleNote(pattern,0,{23,191,1,384,68,100,0});
    const auto notes=[](const auto& payload){
        return payload.find("LIST","pttn")->find("LIST","part")->find("note")->data;
    };
    const auto authoredNotes=notes(pattern);
    const auto authored=dm::inspectStyle(formats::Chunk::parse(pattern.encode()));
    check(authored.parts[0].extraBars==dm::PatternExtraBars{1,true},"Pattern Part bars did not survive reopening");
    const auto runtime=dm::runtimeSegment(root);
    const auto& strip=dm::patternTrackAt(runtime,track);
    check(runtime.find("segh")->data==root.find("segh")->data&&notes(strip)==authoredNotes&&
        dm::inspectStyle(strip).parts[0].extraBars==dm::PatternExtraBars{1,true}&&
        !strip.find("LIST","pttn")->find("LIST","part")->find("pbar"),
        "Pattern Runtime export lost the authored offsets or retained extra-bar design");
    dm::setSegmentLength(root,{7,{}});
    const auto view=dm::inspectStyle(dm::patternTrackAt(root,track));
    check(view.patterns[0].settings.measures==7&&view.parts[0].measures==7&&
        notes(dm::patternTrackAt(root,track))==authoredNotes,"Resizing the Segment changed the Pattern notes or lost the Part length");
}
void embeddedPitchBend(){
    auto native=dm::newPatternTrack({{1,4,4},100});
    music::Curve bend;
    bend.time=1920;bend.duration=1920;bend.start=0;bend.end=6144;bend.reset=0;bend.controller={3,0};
    dm::insertStyleCurve(native,0,{bend,0xa});
    const auto records=[](auto& root)->auto&{
        return root.find("LIST","pttn")->find("LIST","part")->find("crve")->data;
    };
    const auto first=records(native);
    check(formats::read16(first,22)==8192&&formats::read16(first,24)==14336&&formats::read16(first,26)==8192,
        "Pattern Pitch Bend was not written as a native MIDI value");
    const auto restored=dm::inspectStyle(formats::Chunk::parse(native.encode())).parts[0].curves[0];
    check(restored.curve.start==0&&restored.curve.end==6144&&restored.curve.reset==0&&music::supportedCurve(restored.curve),
        "Native Pattern Pitch Bend did not decode to editor values");
    dm::changeStyleCurve(native,0,0,{restored.curve,0xe});
    auto expected=first;
    formats::put32(expected,8,0xe);
    check(records(native)==expected,"Changing Pitch Bend Variations rewrote the curve values");

    auto legacy=native;
    formats::put16(records(legacy),22,0);
    formats::put16(records(legacy),24,6144);
    formats::put16(records(legacy),26,0);
    check(dm::inspectStyle(legacy).parts[0].curves[0].curve.end==6144,
        "A legacy Mac Pitch Bend changed pitch");
    bend.start=-2048;bend.end=-4096;bend.reset=-1024;
    dm::changeStyleCurve(legacy,0,0,{bend,0xe});
    check(formats::readSigned16(records(legacy),24)==-4096,"Editing a legacy bend changed its storage");

    dm::changeStyleCurve(native,0,0,{bend,0xe});
    const auto belowCentre=dm::inspectStyle(formats::Chunk::parse(native.encode())).parts[0].curves[0].curve;
    check(belowCentre.start==-2048&&belowCentre.end==-4096&&belowCentre.reset==-1024
        &&formats::read16(records(native),24)==4096,"An authored downward bend lost its encoding after reopening");
}
void bands(){
    auto document=std::make_shared<project::Document>(dm::newStyle("Owners"));
    dm::BandAddress style;
    document->apply("Create Band",[&](auto& root){style=dm::addStyleBand(root,"Style Mix");dm::BandInstrument i;i.flags=0x1163;i.pchannel=5;dm::insertBandInstrument(dm::bandAt(root,style),i);});
    const auto original=dm::bandAt(document->root(),style).encode();
    dm::BandAddress motif;
    document->apply("Add Motif",[&](auto& r){const auto i=dm::addStylePattern(r,"Tag",5,true);motif=dm::setStyleMotifBand(r,i,dm::bandAt(r,style));});
    const auto& copied=dm::bandAt(document->root(),motif);
    check(dm::inspectStyleBands(document->root()).size()==2&&copied.find("guid")->data!=dm::bandAt(document->root(),style).find("guid")->data,"Motif Band was not copied with its own identity");
    const auto before=document->bytes();
    document->apply("Motif Pan",[&](auto& root){auto& band=dm::bandAt(root,motif);auto i=dm::inspectBand(band).instruments.at(0);i.pan=11;dm::changeBandInstrument(band,0,i);});
    check(dm::bandAt(document->root(),style).encode()==original&&dm::inspectBand(dm::bandAt(document->root(),motif)).instruments[0].pan==11,"Motif Band edit changed Style Band");
    check(document->undo()&&document->bytes()==before&&document->redo(),"Motif Band undo did not restore its owner");

    const auto folder=std::filesystem::temp_directory_path()/("producer-style-"+std::to_string(std::random_device{}()));
    check(std::filesystem::create_directory(folder),"Unable to create Style save test folder");
    struct Cleanup{std::filesystem::path path;~Cleanup(){std::error_code ignored;std::filesystem::remove_all(path,ignored);}} cleanup{folder};
    project::Session project("Style Project");project.add(document);project.save(folder/"Style.pro");
    const auto restored=project::Session::load(folder/"Style.pro");
    check(restored.entries().size()==1&&restored.entries()[0].document&&restored.entries()[0].document->bytes()==document->bytes(),"Project did not preserve the Style owner and nested Bands");
    check(dm::inspectStyleBands(restored.entries()[0].document->root()).size()==2,"Reopened project lost the Style and Motif Band distinction");

    document->apply("Edit source",[](auto& root){
        dm::insertStyleNote(root,0,{3,480,1,0,67,90,0});
        dm::addStylePattern(root,"Unrelated",1);
    });
    const auto source=dm::copyStyleMotif(document->root(),0);
    check(dm::inspectStyle(source).parts.size()==1,"Motif clipboard included an unrelated Part");
    document->apply("Cut source",[](auto& root){dm::deleteStylePattern(root,0);});

    project::Document destination(dm::newAuthoringStyle("Destination"));
    const auto initial=destination.bytes();
    destination.apply("Paste Motif",[&](auto& root){dm::pasteStyleMotif(root,source,"Pasted");});
    const auto pasted=destination.bytes();
    const auto view=dm::inspectStyle(destination.root());
    const auto sourceView=dm::inspectStyle(source);
    const auto& inserted=view.patterns.at(1);
    const auto& insertedPart=view.parts.at(inserted.parts.at(0).part);
    const auto& insertedBand=dm::bandAt(destination.root(),dm::BandAddress::motifBand(1));
    check(inserted.isMotif()&&inserted.name=="Pasted"&&inserted.parts[0].pchannel==5
          &&insertedPart.identity!=sourceView.parts[0].identity&&insertedPart.notes[0].musicValue==67,
          "Pasted Motif lost its Note or PChannel, or reused a Part identity");
    check(insertedBand.find("guid")->data!=dm::bandAt(source,motif).find("guid")->data
          &&dm::inspectBand(insertedBand).instruments[0].pan==11,
          "Pasted Motif lost its owned Band data or reused its identity");
    check(destination.undo()&&destination.bytes()==initial&&destination.redo()&&destination.bytes()==pasted,
          "Motif clipboard Undo / Redo changed the destination bytes");
}
}
int main(int argc,char** argv){try{
    check(argc==2,"Expected a Style test case");const std::string name=argv[1];
    if(name=="style_layout")layout();else if(name=="style_ownership"){ownership();embeddedPartProperties();embeddedVariationChoices();embeddedPitchBend();embeddedPatternExtraBars();}
    else if(name=="style_bands")bands();else throw std::runtime_error("Unknown Style case");
    std::cout<<"PASS "<<name<<'\n';return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
