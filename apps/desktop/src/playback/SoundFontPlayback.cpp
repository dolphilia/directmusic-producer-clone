#include "SoundFontPlayback.h"
#include <producer/formats/sound_font.h>
#include <cmath>

namespace desktop {
std::shared_ptr<const producer::engine::SoundFontBank> loadSoundFont(const std::filesystem::path& path){
    using namespace producer;
    auto decoded=formats::readSoundFont(path);
    auto bank=std::make_shared<engine::SoundFontBank>();
    bank->name=std::move(decoded.name);
    bank->pcm=std::make_shared<const std::vector<float>>(std::move(decoded.pcm));
    for(const auto& preset:decoded.presets){
        bank->presets.emplace(preset.bank*128+preset.program,
            std::pair(bank->regions.size(),preset.regions.size()));
        for(const auto& r:preset.regions){
            auto& region=bank->regions.emplace_back();
            auto& sample=region.sample;
            sample.sharedPcm=bank->pcm;
            sample.pcmStart=r.start;sample.pcmLength=r.length;sample.sampleRate=r.rate;
            sample.unityNote=r.rootKey;sample.fineTune=r.tune;
            sample.keyLow=r.keyLow;sample.keyHigh=r.keyHigh;
            sample.velocityLow=r.velocityLow;sample.velocityHigh=r.velocityHigh;
            sample.loopStart=r.loopStart;sample.loopLength=r.loopLength;sample.loopType=r.releaseLoop?1u:0u;
            // Match the EMU hardware attenuation used by GeneralUser GS and FluidSynth.
            sample.gain=std::pow(r.gain,0.4);
            sample.keyGroup=r.exclusiveClass;sample.envelope=r.envelope;
            region.pan=r.pan;region.scaleTuning=r.scaleTuning;
            region.fixedKey=r.fixedKey;region.fixedVelocity=r.fixedVelocity;
            region.delay=r.delay;region.hold=r.hold;region.decay=r.decay;
            region.keyToHold=r.keyToHold;region.keyToDecay=r.keyToDecay;
            region.filterCutoff=r.filterCutoff;region.filterQ=r.filterQ;
        }
    }
    return bank;
}
}
