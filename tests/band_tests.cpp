#include <producer/project/document.h>
#include <producer/engine/renderer.h>
#include <cmath>
#include <iostream>
#include <stdexcept>

using namespace producer;
namespace dm=formats::directmusic;
namespace {
void check(bool value,const char* message){if(!value)throw std::runtime_error(message);}
template<class F>void rejects(F f){try{f();}catch(const std::exception&){return;}throw std::runtime_error("Invalid Band edit was accepted");}
void edit(){
    auto root=dm::newBand("Band");auto view=dm::inspectBand(root);check(view.instruments.size()==16,"New Band lost the observed sixteen inactive PChannels");
    for(const auto& i:view.instruments)check(!(i.flags&0x63)&&i.pan==64&&i.volume==100,"Default Band activated a setting");
    auto& item=root.find("LIST","lbil")->children[0];auto& header=item.find("bins")->data;formats::put32(header,4,0xdeadbeef);header.insert(header.end(),{1,2,3,4});
    formats::put16(header,40,7);
    item.children.push_back(formats::leaf("odd!",{1,2,3}));item.children.back().padding=0x7d;
    auto instrument=dm::inspectBand(root).instruments[0];
    check(instrument.pitchBendRange==7,"Band pitch-bend range was not read");
    instrument.patch=0x010229;instrument.pan=10;instrument.volume=90;instrument.flags|=0x40002063;
    const auto opaque=item.children.back().encode();dm::changeBandInstrument(root,0,instrument);
    const auto& after=root.find("LIST","lbil")->children[0];check(after.children.back().encode()==opaque&&formats::read32(after.find("bins")->data,4)==0xdeadbeef&&after.find("bins")->data.size()==48,"Band edit changed opaque fields or padding");
    check(formats::read16(after.find("bins")->data,40)==7,"Band edit changed the pitch-bend range");
    project::Document document(root);const auto before=document.bytes();rejects([&]{document.apply("Duplicate",[](auto& r){auto i=dm::inspectBand(r).instruments[0];i.pchannel=1;dm::changeBandInstrument(r,0,i);});});check(document.bytes()==before&&!document.dirty(),"Rejected Band command changed the document");
    document.apply("Pan",[](auto& r){auto i=dm::inspectBand(r).instruments[0];i.pan=127;dm::changeBandInstrument(r,0,i);});check(document.undo()&&document.bytes()==before,"Band Undo lost native data");check(document.redo()&&dm::inspectBand(document.root()).instruments[0].pan==127,"Band Redo failed");
    const auto panEdit=document.bytes();
    const dm::HalionProgramReference program{dm::HalionProgramSource::factory,"クラシック Organ","Model C",
        "vstsound://test-library/Program/Classic Organ.vstpreset"};
    document.apply("Choose HALion Program",[&](auto& r){
        auto i=dm::inspectBand(r).instruments[0];
        i.halionProgram=program;
        dm::changeBandInstrument(r,0,i);
    });
    const auto selected=document.bytes();
    project::Document reopened(formats::Chunk::parse(selected));
    const auto loaded=dm::inspectBand(reopened.root()).instruments[0];
    check(loaded.halionProgram==program&&loaded.patch==instrument.patch&&loaded.pan==127,
        "HALion reference, legacy patch or pan did not survive serialization");
    check(document.undo()&&document.bytes()==panEdit&&document.redo()&&document.bytes()==selected,
        "HALion selection did not participate in Band Undo and Redo");
    reopened.apply("Choose local HALion Program",[](auto& r){
        auto i=dm::inspectBand(r).instruments[0];
        i.halionProgram=dm::HalionProgramReference{dm::HalionProgramSource::localFile,"Same Name","Local Presets",
            "/Test/Presets/Same Name.vstpreset"};
        dm::changeBandInstrument(r,0,i);
    });
    check(dm::inspectBand(reopened.root()).instruments[0].halionProgram->location=="/Test/Presets/Same Name.vstpreset",
        "HALion local file reference did not survive editing");
    auto bad=root;bad.find("LIST","lbil")->children[0].find("bins")->data.resize(33);rejects([&]{dm::inspectBand(bad);});
    bad=root;bad.find("LIST","lbil")->children[0].children.push_back(formats::leaf("bins",formats::Bytes(44)));rejects([&]{dm::inspectBand(bad);});

    auto grouped=dm::newBand("Band0",false);
    grouped.find("LIST","lbil")->children={after,formats::leaf("misc",{1,2,3})};
    const auto groupedBytes=grouped.encode();
    const std::uint32_t originalChannels[]{0},requested[]{0,1,9},duplicate[]{0,1,1};
    dm::setBandPChannels(grouped,originalChannels);
    check(grouped.encode()==groupedBytes,"Unchanged channel list rewrote native data");
    rejects([&]{dm::setBandPChannels(grouped,duplicate);});
    check(grouped.encode()==groupedBytes,"Rejected channel list modified native data");
    dm::setBandPChannels(grouped,requested);
    const auto channels=dm::inspectBand(grouped).instruments;
    check(channels.size()==3&&channels[1].pchannel==1&&channels[2].pchannel==9,"Batch channel edit lost the requested PChannels");
    check(!(channels[1].flags&1)&&channels[1].patch==0&&channels[1].volume==64&&
        !(channels[2].flags&1)&&channels[2].patch==0x80000000u,"New PChannel activated its default patch");
    dm::setBandPChannels(grouped,originalChannels);
    check(grouped.encode()==groupedBytes,"Removing the new PChannels changed existing records");
}
void ownership(){
    auto root=dm::newSegment("Owner");const auto original=root.encode();const auto events=dm::inspectBands(root);check(events.size()==1&&events[0].address==dm::BandAddress{3,0},"Default embedded Band owner is wrong");
    auto other=dm::newBand("Second");dm::setBandEvent(root,3,{},768,700,other);const auto& embedded=dm::bandAt(root,{3,1});check(dm::documentName(embedded)=="Second","Band insertion lost its owner");
    other.children.push_back(formats::leaf("meta",{9,8,7}));dm::setBandEvent(root,3,1,1536,1500,other);const auto moved=dm::inspectBands(root);check(moved[1].logical==1536&&moved[1].physical==1500&&dm::bandAt(root,{3,1}).find("meta"),"Band logical/physical times or unknown chunk lost");
    dm::deleteBandEvent(root,{3,1});check(root.encode()==original,"Deleting the added Band changed its neighbour");
    auto& entry=root.find("LIST","trkl")->children[3].find("RIFF","DMBT")->find("LIST","lbdl")->children[0];entry.find("bd2h")->id="bdih";entry.find("bdih")->data.resize(4);
    const auto oldBytes=root.encode();const auto unchangedBand=dm::bandAt(root,{3,0});dm::setBandEvent(root,3,0,0,0,unchangedBand);check(root.encode()==oldBytes,"No-op Band edit normalized an old time header");
    dm::setBandEvent(root,3,0,768,700,dm::newBand("Moved"));check(dm::inspectBands(root)[0].physical==700,"Old Band header did not upgrade for a physical offset");
    rejects([&]{dm::bandAt(root,{2,0});});rejects([&]{dm::setBandEvent(root,3,0,-1,0,other);});

    dm::BandInstrument assigned;
    assigned.flags|=1;
    const dm::BandEvent history[]{
        {{3,0},768,767,{"First",{assigned}},1},
        {{3,1},1536,1535,{"Unassigned",{dm::BandInstrument{}}},1},
        {{4,0},1536,1535,{"Other group",{assigned}},2}
    };
    check(!dm::activeBand(history,766,1,0)&&dm::activeBand(history,767,1,0)==&history[0],"Band label ignored physical time");
    check(dm::activeBand(history,1535,1,0)==&history[0]&&dm::activeBand(history,1535,1)==&history[1],"Inactive assignment masked the current patch");
    check(dm::activeBand(history,1535,2,0)==&history[2],"Band lookup ignored track groups");
}
void render(){
    auto root=dm::newSegment("Band playback");auto band=dm::newBand("Stereo",false);dm::BandInstrument i;i.flags=0x63;i.pan=0;i.volume=127;i.patch=41;dm::insertBandInstrument(band,i);i.pchannel=16;i.pan=127;i.volume=0;dm::insertBandInstrument(band,i);dm::setBandEvent(root,3,0,0,0,band);
    dm::insertNote(root,2,{0,768,0,69,96});dm::insertNote(root,2,{0,768,16,72,96});
    const auto run=[&](const formats::Chunk& r){const auto s=dm::inspectSegment(r);std::vector<music::Note> notes;std::vector<music::Curve> curves;for(const auto& n:s.notes)notes.push_back(n.note);for(const auto& c:s.curves)curves.push_back(c.curve);
        engine::Renderer renderer;renderer.setPlan(engine::RenderPlan::compile(notes,music::TempoMap(s.tempos),s.length,48000,{},curves,{},s.midi));renderer.start();std::vector<float> left(25000),right(25000);renderer.render(left.data(),right.data(),25000);double a=0,b=0;for(std::size_t n=0;n<left.size();++n){a+=left[n]*left[n];b+=right[n]*right[n];}return std::pair{a,b};};
    const auto audible=run(root);check(audible.first>1&&audible.second<1e-10,"Band pan/volume did not reach independent PChannels");
    music::Curve mute;mute.duration=0;mute.shape=1;mute.start=mute.end=0;dm::insertCurve(root,2,mute);const auto silent=run(root);check(silent.first==0&&silent.second==0,"Band initialization overrode a same-clock Sequence control");
}
}
int main(int argc,char** argv){try{check(argc==2,"Expected case");const std::string name=argv[1];if(name=="band_edit")edit();else if(name=="band_ownership")ownership();else if(name=="band_render")render();else throw std::runtime_error("Unknown case");std::cout<<"PASS "<<name<<'\n';return 0;}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
