#pragma once

#include "BandInstruments.h"
#include "../playback/HalionPresetCatalog.h"

namespace desktop {
class HalionProgramBrowser {
public:
    using Audition=std::function<void(const producer::formats::directmusic::HalionProgramReference&,int,
        std::function<void(bool,std::string)>)>;
    HalionProgramBrowser();
    ~HalionProgramBrowser();
    bool show(void* owner,std::uint32_t pchannel,HalionProduct,BandSoundNames sonicGmSounds,
        std::optional<producer::formats::directmusic::HalionProgramReference> current,
        std::vector<producer::formats::directmusic::HalionProgramReference> used,
        juce::PropertySet& settings,Audition,std::function<void(bool)>,
        std::function<bool(const producer::formats::directmusic::HalionProgramReference&,int)>);
    bool active() const;
    void stopAudition();

private:
    struct Impl;
    std::shared_ptr<Impl> impl_;
};
}
