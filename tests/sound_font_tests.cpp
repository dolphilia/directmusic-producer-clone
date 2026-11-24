#include "../apps/desktop/src/playback/SoundFontPlayback.h"
#include <producer/formats/band.h>
#include <producer/formats/sound_font.h>

#include <cmath>
#include <iostream>
#include <numeric>
#include <stdexcept>

using namespace producer;
namespace dm=formats::directmusic;
namespace {
void check(bool success,const char* message){
    if(!success)throw std::runtime_error(message);
}
double energy(const std::vector<float>& pcm){
    return std::inner_product(pcm.begin(),pcm.end(),pcm.begin(),0.0);
}
std::vector<float> render(engine::Renderer& renderer,std::span<const engine::LiveMidi> input={}){
    std::vector<float> left(4096),right(left.size());
    renderer.render(left.data(),right.data(),static_cast<int>(left.size()),input);
    return left;
}
std::vector<float> score(engine::Renderer& renderer,engine::PlaybackSettings options, bool drums,
        unsigned bank,unsigned program,std::uint32_t channel=0,bool explicitDls=false){
    dm::BandInstrument instrument;
    instrument.patch=(drums?0x80000000u:0u)|(bank<<16)|program;
    instrument.pchannel=channel;
    instrument.flags=3;
    dm::BandEvent band;
    band.band.instruments.push_back(instrument);
    std::vector<engine::SamplerRoute> routes;
    if(explicitDls)routes.push_back({channel,{},{}});
    auto plan=engine::RenderPlan::compile({{0,384,channel,60,104}},music::TempoMap{},768,48000,{}, {},
        options,dm::bandMidi({band}),{}, {},std::move(routes));
    const auto previous=renderer.sampleFrames();
    renderer.setPlan(std::move(plan));
    renderer.start();
    auto result=render(renderer);
    if(!explicitDls&&options.soundFont)check(renderer.sampleFrames()>previous,"SoundFont note fell back to the oscillator");
    check(renderer.dlsFrames()==0,"SoundFont PCM was counted as DLS");
    return result;
}
void generalUser(const std::filesystem::path& path){
    engine::PlaybackSettings options;
    options.soundFont=desktop::loadSoundFont(path);
    // 261 melodic entries, 13 kits in bank 128 and the same kits in bank 120.
    check(options.soundFont->presets.size()==287,"Unexpected GeneralUser GS preset count");
    engine::Renderer renderer;
    const auto piano=score(renderer,options,false,0,0);
    const auto violin=score(renderer,options,false,0,40);
    const auto gsSquare=score(renderer,options,false,1,80);
    const auto gmSquare=score(renderer,options,false,0,80);
    const auto drums=score(renderer,options,true,0,0,8);
    check(energy(piano)>.01&&energy(violin)>.01&&energy(drums)>.01,"GeneralUser GS is silent");
    check(piano!=violin&&gsSquare!=gmSquare&&piano!=drums,"Band program or bank selection failed");
    check(score(renderer,options,false,127,0)==piano,"Unavailable GS variation did not select the GM program");
    check(score(renderer,options,false,0,0,9)==piano,"An explicit melodic Band patch became a drum kit on PChannel 10");
    check(energy(score(renderer,options,false,0,0,0,true))==0,"SoundFont replaced a silent DLS route");

    renderer.setPlan(engine::RenderPlan::compile({},music::TempoMap{},768,48000,{}, {},options));
    const engine::LiveMidi on{{9,0x90,60,104},0,true};
    check(render(renderer,{&on,1})==drums,"Live MIDI on channel 10 did not select the GM drum kit");

    auto malformed=formats::readFile(path);
    malformed.resize(64);
    try{(void)formats::decodeSoundFont(malformed);}
    catch(const std::exception&){return;}
    throw std::runtime_error("Truncated SoundFont was accepted");
}
}
int main(int argc,char** argv){
    try{
        if(argc!=2)throw std::runtime_error("Expected GeneralUser GS path");
        generalUser(argv[1]);
        return 0;
    }catch(const std::exception& e){
        std::cerr<<e.what()<<'\n';
        return 1;
    }
}
