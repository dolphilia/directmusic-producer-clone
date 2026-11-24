#include <producer/formats/wave_edit.h>
#include <producer/formats/dls_edit.h>
#include <producer/project/document.h>
#include <algorithm>
#include <array>
#include <iostream>
#include <stdexcept>

using namespace producer;
namespace dm=formats::directmusic;
namespace {
void check(bool value,const char* message){if(!value)throw std::runtime_error(message);}
template<class F> void rejects(F edit){try{edit();}catch(const std::exception&){return;}throw std::runtime_error("Invalid PCM edit accepted");}
formats::Chunk stereo(){
    auto root=dm::newPcmWave("Stereo",48000,std::vector<float>(12));auto& fmt=root.find("fmt ")->data;
    formats::put16(fmt,2,2);formats::put32(fmt,8,192000);formats::put16(fmt,12,4);
    auto& data=root.find("data")->data;data.resize(48);for(std::size_t i=0;i<24;++i)formats::put16(data,i*2,static_cast<std::uint16_t>(static_cast<int>(i)*3000-32768));
    root.children.push_back(formats::leaf("xtra",{1,2,3}));root.children.back().padding=0xfe;return root;
}
void scale(){
    auto root=stereo();const auto fmt=root.find("fmt ")->encode(),extra=root.find("xtra")->encode(),identity=root.find("guid")->encode();
    const int values[]{-32768,32767,-16385,16385,-1,1,0,0,10000,-10000,30000,-30000};
    auto& source=root.find("data")->data;source.resize(24);for(std::size_t i=0;i<12;++i)formats::put16(source,i*2,static_cast<std::uint16_t>(values[i]));
    const auto info=dm::inspectPcm(root);check(info.frames==6&&info.channels==2&&info.bits==16,"PCM format lost interleaved channels");
    dm::scalePcmWave(root,50);for(std::size_t i=0;i<12;++i)check(formats::readSigned16(root.find("data")->data,i*2)==values[i]/2,"PCM scale rounded or downmixed a channel");
    check(root.find("fmt ")->encode()==fmt&&root.find("guid")->encode()==identity&&root.find("xtra")->encode()==extra,"PCM scale rewrote unrelated metadata");
    dm::scalePcmWave(root,400);check(formats::readSigned16(root.find("data")->data,0)==-32768&&formats::readSigned16(root.find("data")->data,2)==32767,"PCM scale did not saturate at signed limits");
    dm::scalePcmWave(root,0);for(const auto b:root.find("data")->data)check(b==0,"Signed PCM silence is nonzero");
    auto eight=dm::newPcmWave("Unsigned",22050,{});auto& f=eight.find("fmt ")->data;formats::put16(f,14,8);formats::put16(f,12,1);formats::put32(f,8,22050);eight.find("data")->data={0,255,127,129,128};
    dm::scalePcmWave(eight,400);check(eight.find("data")->data==formats::Bytes({0,255,124,132,128}),"Unsigned PCM offset or saturation incorrect");dm::scalePcmWave(eight,0);for(const auto b:eight.find("data")->data)check(b==128,"Unsigned PCM silence is not 128");
    rejects([&]{dm::scalePcmWave(root,401);});
    auto invalid=stereo();invalid.find("data")->data.pop_back();rejects([&]{dm::scalePcmWave(invalid,50);});
    invalid=stereo();formats::put16(invalid.find("fmt ")->data,14,24);rejects([&]{dm::scalePcmWave(invalid,50);});
}
formats::Chunk positioned(){
    auto root=stereo();auto& wsmp=root.find("wsmp")->data;wsmp.resize(47);formats::put32(wsmp,0,24);formats::put32(wsmp,16,1);formats::put32(wsmp,20,0xdeadbeef);formats::put32(wsmp,24,20);formats::put32(wsmp,32,2);formats::put32(wsmp,36,8);formats::put32(wsmp,40,0xaabbccdd);wsmp[44]=7;wsmp[45]=8;wsmp[46]=9;
    formats::Bytes cue(4+3*24+2);formats::put32(cue,0,3);const unsigned offsets[]{1,5,11};
    for(std::size_t i=0;i<3;++i){const auto p=4+i*24;formats::put32(cue,p,static_cast<std::uint32_t>(i+1));formats::put32(cue,p+4,offsets[i]);std::copy_n("data",4,cue.begin()+p+8);formats::put32(cue,p+20,offsets[i]);}cue[cue.size()-2]=0xaa;cue.back()=0xbb;
    root.children.push_back(formats::leaf("cue ",cue));formats::Bytes text(23);formats::put32(text,0,2);formats::put32(text,4,6);text.back()=0x7e;
    root.children.push_back(formats::container("LIST","adtl",{formats::leaf("ltxt",text),formats::leaf("labl",{1,0,0,0,'A',0})}));
    formats::Bytes smpl(36+48+3);formats::put32(smpl,28,2);formats::put32(smpl,32,3);formats::put32(smpl,44,1);formats::put32(smpl,48,3);formats::put32(smpl,68,5);formats::put32(smpl,72,10);smpl[84]=4;smpl[85]=5;smpl[86]=6;root.children.push_back(formats::leaf("smpl",smpl));
    root.children.push_back(formats::leaf("fact",{12,0,0,0,0xde,0xad}));return root;
}
void trim(){
    auto root=positioned();const auto source=root.find("data")->data,extra=root.find("xtra")->encode(),label=root.find("LIST","adtl")->find("labl")->encode(),identity=root.find("guid")->encode();
    project::Document document(root);const auto before=document.bytes();document.apply("Trim",[](auto& c){dm::trimPcmWave(c,4,10);});const auto& out=document.root();
    check(out.find("data")->data==formats::Bytes(source.begin()+16,source.begin()+40),"PCM trim did not retain complete interleaved frames");check(dm::inspectPcm(out).frames==6&&out.find("guid")->encode()==identity&&out.find("xtra")->encode()==extra,"PCM trim changed identity or opaque metadata");
    const auto& wsmp=out.find("wsmp")->data;check(formats::read32(wsmp,0)==24&&formats::read32(wsmp,20)==0xdeadbeef&&formats::read32(wsmp,24)==20&&formats::read32(wsmp,32)==0&&formats::read32(wsmp,36)==6&&formats::read32(wsmp,40)==0xaabbccdd&&wsmp[44]==7,"WSMP trim lost loop intersection or extension data");
    const auto& cue=out.find("cue ")->data;check(formats::read32(cue,24)==0&&formats::read32(cue,48)==1&&formats::read32(cue,72)==6&&cue.back()==0xbb,"Cue points did not clamp to retained frame boundaries");
    const auto& adtl=*out.find("LIST","adtl");check(formats::read32(adtl.find("ltxt")->data,4)==5&&adtl.find("ltxt")->data.back()==0x7e&&adtl.find("labl")->encode()==label,"Labelled range trim lost label or tail data");
    const auto& smpl=out.find("smpl")->data;check(formats::read32(smpl,28)==1&&formats::read32(smpl,44)==1&&formats::read32(smpl,48)==5&&smpl.size()==63&&smpl.back()==6,"SMPL inclusive loop bounds or sampler data incorrect");
    check(formats::read32(out.find("fact")->data,0)==6&&out.find("fact")->data.back()==0xad,"PCM frame count or fact extension changed");
    const auto after=document.bytes();check(document.undo()&&document.bytes()==before,"PCM trim Undo did not restore all metadata and channels");check(document.redo()&&document.bytes()==after,"PCM trim Redo changed bytes");
    auto reloaded=formats::Chunk::parse(after);check(dm::inspectWave(reloaded).mono.size()==6&&dm::waveParameters(reloaded).loopLength==6,"Trimmed Wave cannot be reloaded");
    dm::trimPcmWave(reloaded,0,6);check(reloaded.encode()==after,"Full-range trim changed bytes");
}
void invalid(){
    const auto test=[](formats::Chunk root){project::Document document(root);const auto bytes=document.bytes();rejects([&]{document.apply("Invalid trim",[](auto& c){dm::trimPcmWave(c,4,10);});});check(document.bytes()==bytes&&!document.canUndo()&&!document.dirty(),"Invalid trim leaked bytes, dirty state or history");};
    auto root=positioned();root.find("cue ")->data.resize(10);test(root);
    root=positioned();formats::put32(root.find("cue ")->data,4+24,1);test(root);
    root=positioned();formats::put32(root.find("cue ")->data,4+12,1);test(root);
    root=positioned();formats::put32(root.find("LIST","adtl")->find("ltxt")->data,0,42);test(root);
    root=positioned();formats::put32(root.find("wsmp")->data,24,100);test(root);
    root=positioned();formats::put32(root.find("smpl")->data,48,UINT32_MAX);test(root);
    for(const auto* id:{"plst","bext","PEAK","levl"}){root=positioned();root.children.push_back(formats::leaf(id,{0}));test(root);}
    root=positioned();const auto before=root.encode();rejects([&]{dm::trimPcmWave(root,10,4);});rejects([&]{dm::trimPcmWave(root,4,13);});rejects([&]{dm::trimPcmWave(root,4,4);});check(root.encode()==before,"Invalid range changed the input Wave");
}
void splice(){
    const auto root=positioned();
    const auto source=root.find("data")->data;
    const auto clip=dm::copyPcmFrames(root,4,7);
    check(clip.children.size()==2&&clip.find("fmt ")->encode()==root.find("fmt ")->encode()&&
        clip.find("data")->data==formats::Bytes(source.begin()+16,source.begin()+28),"Clipboard changed stereo bytes or copied document metadata");

    project::Document document(root);
    const auto before=document.bytes();
    document.apply("Cut PCM",[](auto& next){dm::erasePcmFrames(next,4,7);});
    auto expected=source;expected.erase(expected.begin()+16,expected.begin()+28);
    const auto cut=document.bytes();
    const auto& shortened=document.root();
    check(shortened.find("data")->data==expected&&dm::inspectPcm(shortened).frames==9,"Cut failed to close a frame-aligned gap");
    const auto& loop=shortened.find("wsmp")->data;
    check(formats::read32(loop,32)==2&&formats::read32(loop,36)==5&&formats::read32(loop,40)==0xaabbccdd&&loop.back()==9,"Cut did not shorten WSMP or keep the extended record");
    const auto& cue=shortened.find("cue ")->data;
    check(formats::read32(cue,24)==1&&formats::read32(cue,48)==4&&formats::read32(cue,72)==8&&cue.back()==0xbb,"Cut did not shift or clamp cue positions");
    const auto& label=shortened.find("LIST","adtl")->find("ltxt")->data;
    check(formats::read32(label,4)==4&&label.back()==0x7e,"Cut lost labelled length or extension");
    const auto& smpl=shortened.find("smpl")->data;
    check(formats::read32(smpl,68)==4&&formats::read32(smpl,72)==7&&smpl.back()==6,"Cut did not adjust inclusive SMPL endpoints");
    check(formats::read32(shortened.find("fact")->data,0)==9&&shortened.find("xtra")->encode()==root.find("xtra")->encode()&&shortened.find("guid")->encode()==root.find("guid")->encode(),"Cut overwrote the frame count, identity or opaque metadata");
    check(document.undo()&&document.bytes()==before&&document.redo()&&document.bytes()==cut,"Cut Undo/Redo did not restore RIFF bytes");

    document.apply("Paste at end",[&](auto& next){dm::insertPcmFrames(next,9,clip);});
    expected.insert(expected.end(),source.begin()+16,source.begin()+28);
    const auto pasted=document.bytes();
    check(formats::Chunk::parse(pasted).find("data")->data==expected&&document.undo()&&document.bytes()==cut&&document.redo()&&document.bytes()==pasted,"Paste at end or its history lost samples");

    for(const auto [at,start,length]:{std::array<std::size_t,3>{2,5,8},{5,2,11},{10,2,8}}){
        auto inserted=root;
        dm::insertPcmFrames(inserted,at,clip);
        const auto& wsmp=inserted.find("wsmp")->data;
        check(formats::read32(wsmp,32)==start&&formats::read32(wsmp,36)==length,"Paste misassigned a loop endpoint or failed to expand its interior");
    }
    auto full=root;
    dm::erasePcmFrames(full,0,12);
    check(dm::inspectPcm(full).frames==0&&formats::read32(full.find("wsmp")->data,16)==0&&formats::read32(full.find("smpl")->data,28)==0,"Cutting all frames left a nonempty loop");
    dm::insertPcmFrames(full,0,clip);
    check(full.find("data")->data==clip.find("data")->data&&dm::inspectPcm(full).frames==3,"Paste could not refill an empty Wave");

    auto unsignedPcm=dm::newPcmWave("Unsigned",22050,{});
    auto& fmt=unsignedPcm.find("fmt ")->data;
    formats::put16(fmt,14,8);formats::put16(fmt,12,1);formats::put32(fmt,8,22050);
    unsignedPcm.find("data")->data={0,128,255,1,129};
    const auto odd=dm::copyPcmFrames(unsignedPcm,2,5);
    dm::erasePcmFrames(unsignedPcm,2,5);
    dm::insertPcmFrames(unsignedPcm,0,formats::Chunk::parse(odd.encode()));
    check(unsignedPcm.find("data")->data==formats::Bytes({255,1,129,0,128}),"Unsigned PCM moved the pad byte into the samples");

    auto wrongRate=clip;
    formats::put32(wrongRate.find("fmt ")->data,4,44100);formats::put32(wrongRate.find("fmt ")->data,8,176400);
    check(document.undo()&&document.canRedo(),"Missing redo before rejected paste");
    rejects([&]{document.apply("Bad paste",[&](auto& next){dm::insertPcmFrames(next,0,wrongRate);});});
    check(document.bytes()==cut&&document.canRedo(),"Rejected paste changed document bytes or redo");
    auto malformed=root;malformed.find("cue ")->data.resize(4);
    const auto bad=malformed.encode();
    rejects([&]{dm::erasePcmFrames(malformed,4,7);});
    rejects([&]{dm::insertPcmFrames(malformed,4,clip);});
    check(malformed.encode()==bad,"Rejected splice leaked metadata edits");

    auto withLoop=positioned();
    const auto oldSmpl=withLoop.find("smpl")->encode();
    dm::setPcmWaveLoop(withLoop,4,8);
    const auto& newLoop=withLoop.find("wsmp")->data;
    check(formats::read32(newLoop,32)==4&&formats::read32(newLoop,36)==4&&formats::read32(newLoop,40)==0xaabbccdd&&
        withLoop.find("smpl")->encode()==oldSmpl&&withLoop.find("data")->data==source,"Loop selection changed PCM, extensions or SMPL");
    dm::setPcmWaveLoop(withLoop,0,0);
    check(formats::read32(withLoop.find("wsmp")->data,16)==0&&withLoop.find("wsmp")->data.back()==9&&withLoop.find("smpl")->encode()==oldSmpl,"Clear loop damaged unrelated metadata");
}
void loopMode(){
    auto root=positioned();
    formats::put32(root.find("smpl")->data,12,dm::waveParameters(root).unityNote);
    const auto before=root.find("smpl")->data;
    project::Document document(root);
    const auto changeMode=[](auto& wave,std::uint32_t mode){
        auto sample=dm::waveParameters(wave);
        sample.loopType=mode;
        dm::setPcmWaveSample(wave,sample);
    };
    document.apply("Loop and Release",[&](auto& wave){changeMode(wave,1);});
    const auto saved=document.bytes();
    auto reloaded=formats::Chunk::parse(saved);
    const auto& data=reloaded.find("smpl")->data;
    const auto loop=dm::waveParameters(reloaded);
    check(loop.loopType==1&&loop.loopStart==2&&loop.loopLength==8&&
        formats::read32(data,28)==3&&formats::read32(data,88)==1&&
        formats::read32(data,92)==2&&formats::read32(data,96)==9,
        "Switching mode did not save matching WSMP and inclusive SMPL loops");
    check(std::equal(before.begin()+32,before.begin()+84,data.begin()+32)&&
        std::equal(before.begin()+84,before.end(),data.begin()+108)&&
        reloaded.find("data")->data==root.find("data")->data,
        "Switching mode changed independent sampler data or PCM");
    check(document.undo()&&document.bytes()==root.encode()&&document.redo()&&document.bytes()==saved,
        "Loop mode history did not restore both sampler chunks");
    auto expectedSample=reloaded.find("wsmp")->data;
    const auto expectedSampler=data;
    const auto options=formats::read32(expectedSample,12)|dm::dlsNoCompression|0x10000u;
    formats::put32(expectedSample,12,options);
    dm::setPcmWaveSample(reloaded,loop,options);
    check(reloaded.find("wsmp")->data==expectedSample&&reloaded.find("smpl")->data==expectedSampler&&
        reloaded.find("data")->data==root.find("data")->data,
        "Wave sample options changed PCM or sampler metadata");
    dm::setPcmWaveSample(reloaded,loop);
    check(reloaded.find("wsmp")->data==expectedSample,"Sample edit dropped existing Wave options");

    changeMode(reloaded,0);
    dm::setPcmWaveLoop(reloaded,4,9);
    const auto& moved=reloaded.find("smpl")->data;
    check(formats::read32(moved,28)==3&&formats::read32(moved,88)==0&&
        formats::read32(moved,92)==4&&formats::read32(moved,96)==8,
        "Switching back and moving the loop did not update the same SMPL entry");
    dm::setPcmWaveLoop(reloaded,0,0);
    check(reloaded.find("smpl")->data==before,"Clearing the matching loop changed independent sampler data");

    auto bare=stereo();
    dm::setPcmWaveLoop(bare,2,10);
    changeMode(bare,1);
    const auto& created=bare.find("smpl")->data;
    check(created.size()==60&&formats::read32(created,8)==1'000'000'000u/48000&&
        formats::read32(created,12)==dm::waveParameters(bare).unityNote&&
        formats::read32(created,28)==1&&formats::read32(created,40)==1,
        "A Wave without SMPL did not receive a sampler header and selected loop");

    auto invalid=root;
    formats::put32(invalid.find("smpl")->data,28,20);
    const auto unchanged=invalid.encode();
    rejects([&]{changeMode(invalid,1);});
    check(invalid.encode()==unchanged,"Invalid SMPL leaked a loop mode change into WSMP");
}
void loopTools(){
    loopMode();
    auto stereoWave=stereo();
    auto& data=stereoWave.find("data")->data;
    const std::array crossings{
        std::array{10,20},std::array{11,21},std::array{-10,-20},std::array{-11,21},std::array{-12,22},
        std::array{-13,23},std::array{14,-24},std::array{15,-25},std::array{16,-26}};
    const auto samples=[&](const auto& frames){
        data.resize(frames.size()*4);
        for(std::size_t i=0;i<frames.size();++i)for(std::size_t ch=0;ch<2;++ch)
            formats::put16(data,i*4+ch*2,static_cast<std::uint16_t>(frames[i][ch]));
    };
    samples(crossings);
    const auto untouched=stereoWave.encode();
    check(dm::nearestPcmZeroFrame(stereoWave,4)==2&&dm::nearestPcmZeroFrame(stereoWave,5)==6,
        "Stereo snap ignored all-channel crossing or the earlier tie");
    check(dm::snapWaveSelectionFrame(stereoWave,4)==2,"Wave selection changed the stereo crossing rule");
    check(stereoWave.encode()==untouched,"Snapping changed the RIFF");
    rejects([&]{(void)dm::nearestPcmZeroFrame(stereoWave,10);});
    auto eight=dm::newPcmWave("Unsigned PCM",8000,{});
    auto& fmt=eight.find("fmt ")->data;
    formats::put16(fmt,14,8);formats::put16(fmt,12,1);formats::put32(fmt,8,8000);
    check(dm::nearestPcmZeroFrame(eight,0)==0,"Empty Wave snap moved");
    eight.find("data")->data={128,255,255,1,1};
    check(dm::nearestPcmZeroFrame(eight,2)==1,"Unsigned PCM snap did not find the zero sample");
    eight.find("data")->data={132,139,127,110,140,142,130,122,119};
    check(dm::snapWaveSelectionFrame(eight,3)==2&&dm::snapWaveSelectionFrame(eight,5)==7,
        "Mono Wave selection did not snap to the adjacent falling crossings");
    check(dm::snapWaveSelectionFrame(eight,0)==0&&dm::snapWaveSelectionFrame(eight,8)==8,
        "Mono Wave selection moved the first or last sample");
    eight.find("data")->data={129,140,150,152};
    check(dm::nearestPcmZeroFrame(eight,2)==2,"DC-only Wave should keep the input position");
    check(dm::snapWaveSelectionFrame(eight,2)==2,"Mono Wave selection moved without a falling crossing");

    const std::array repeated{
        std::array{150,300},std::array{10,20},std::array{40,50},std::array{90,70},
        std::array{10,20},std::array{40,-50},std::array{-30,-25},std::array{10,20},
        std::array{40,50},std::array{-123,100},std::array{10,20},std::array{40,50}};
    samples(repeated);
    dm::setPcmWaveLoop(stereoWave,2,5);
    check(dm::bestPcmLoopEnd(stereoWave,4,11)==8,"Seam search ignored the right channel or picked the later exact tie");
    check(dm::bestPcmLoopEnd(stereoWave,7,8)==8,"Seam search excluded the selection end");
    rejects([&]{(void)dm::bestPcmLoopEnd(stereoWave,0,2);});
    rejects([&]{(void)dm::bestPcmLoopEnd(stereoWave,8,8);});
    dm::setPcmWaveLoop(stereoWave,0,0);
    rejects([&]{(void)dm::bestPcmLoopEnd(stereoWave,4,11);});

    auto monoWave=dm::newPcmWave("Loop windows",44100,std::vector<float>(768));
    dm::setPcmWaveLoop(monoWave,96,256);
    auto& monoData=monoWave.find("data")->data;
    for(std::size_t i=0;i<128;++i){
        const auto sample=static_cast<std::uint16_t>(i*250);
        formats::put16(monoData,2*(32+i),sample);
        formats::put16(monoData,2*(256+i),sample);
        formats::put16(monoData,2*(512+i),sample);
    }
    check(dm::bestWaveLoopEnd(monoWave,300,578)==576,"Window matching did not prefer the later identical candidate");
    check(dm::bestWaveLoopEnd(monoWave,300,320)==320,"Window matching excluded the final candidate");
    check(dm::bestWaveLoopEnd(monoWave,20,48)==225,"Empty search did not preserve the first candidate offset");
    check(dm::bestWaveLoopEnd(monoWave,0,0)==576,"Cursor-only search did not extend to the end of the Wave");

    auto root=positioned();
    const auto source=root.find("data")->data;
    project::Document wave(root);
    const auto before=wave.bytes();
    const auto state=[&](std::size_t frames,std::size_t loop){
        check(dm::inspectPcm(wave.root()).frames==frames&&dm::waveParameters(wave.root()).loopLength==loop,
            "Clone did not add exactly the original loop interval");
    };
    wave.cloneWaveLoop();state(20,16);
    const auto first=wave.bytes();
    auto expected=source;
    expected.insert(expected.begin()+40,source.begin()+8,source.begin()+40);
    check(wave.root().find("data")->data==expected,"Clone did not insert complete stereo frames at the loop end");
    const auto& after=wave.root();
    check(formats::read32(after.find("fact")->data,0)==20&&formats::read32(after.find("cue ")->data,72)==19&&
        formats::read32(after.find("LIST","adtl")->find("ltxt")->data,4)==14&&
        formats::read32(after.find("smpl")->data,72)==18&&after.find("smpl")->data.back()==6,
        "Clone did not relocate PCM cues, labels and independent SMPL loops");
    check(formats::read32(after.find("wsmp")->data,40)==0xaabbccdd&&after.find("xtra")->encode()==root.find("xtra")->encode(),
        "Clone rewrote loop extensions or opaque padding");
    wave.cloneWaveLoop();state(28,24);
    expected.insert(expected.begin()+72,source.begin()+8,source.begin()+40);
    const auto second=wave.bytes();
    check(wave.root().find("data")->data==expected,"Consecutive Clone copied the enlarged loop instead of the original");
    check(wave.undo()&&wave.bytes()==first&&wave.redo()&&wave.bytes()==second,"Clone history lost PCM or loop state");
    rejects([&]{wave.cloneWaveLoop([](const auto&){throw std::runtime_error("Invalid Project placement");});});
    check(wave.bytes()==second,"Failed Clone changed document bytes");
    wave.cloneWaveLoop();state(36,32);
    check(wave.undo()&&wave.bytes()==second,"Clone following undo/redo did not restore its source interval");

    wave.apply("Rename",[](auto& r){dm::setDocumentName(r,"Another name");});
    wave.cloneWaveLoop();state(52,48);
    check(wave.undo()&&wave.undo()&&wave.bytes()==second,"Clone after edit did not have independent history");
    wave.cloneWaveLoop();state(36,32);
    project::Document reloaded(formats::Chunk::parse(second));
    reloaded.cloneWaveLoop();
    check(dm::inspectPcm(reloaded.root()).frames==52,"Reopened Wave retained an old Clone series");
    auto unsupported=root;unsupported.children.push_back(formats::leaf("bext",{}));
    const auto unmodified=unsupported.encode();
    rejects([&]{dm::clonePcmWaveLoop(unsupported,8);});
    check(unsupported.encode()==unmodified,"Rejected Clone changed Broadcast Wave bytes");
    check(before==root.encode(),"Clone changed the source fixture");
}
}
int main(int argc,char** argv){try{check(argc==2,"Expected case");const std::string name=argv[1];if(name=="wave_pcm_scale")scale();else if(name=="wave_pcm_trim")trim();else if(name=="wave_position_validation")invalid();else if(name=="wave_pcm_splice")splice();else if(name=="wave_loop_tools")loopTools();else throw std::runtime_error("Unknown case");std::cout<<"PASS "<<name<<'\n';return 0;}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
