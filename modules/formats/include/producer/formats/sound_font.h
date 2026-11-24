#pragma once

#include <producer/formats/riff.h>
#include <producer/music/envelope.h>

namespace producer::formats {
struct SoundFontRegion {
    std::uint32_t start=0,length=0,rate=0,loopStart=0,loopLength=0;
    unsigned keyLow=0,keyHigh=127,velocityLow=0,velocityHigh=127,exclusiveClass=0;
    int rootKey=60,tune=0,scaleTuning=100,fixedKey=-1,fixedVelocity=-1;
    bool releaseLoop=false;
    double gain=1,pan=0;
    int delay=-12000,hold=-12000,decay=-12000,keyToHold=0,keyToDecay=0;
    int filterCutoff=13500,filterQ=0;
    music::Envelope envelope;
};
struct SoundFontPreset {
    unsigned bank,program;
    std::vector<SoundFontRegion> regions;
};
struct SoundFontFile {
    std::string name;
    std::vector<float> pcm;
    std::vector<SoundFontPreset> presets;
};
SoundFontFile readSoundFont(const std::filesystem::path&);
SoundFontFile decodeSoundFont(ByteView);
}
