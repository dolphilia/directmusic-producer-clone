#pragma once

#include "BandInstruments.h"
#include "../playback/HalionPresetCatalog.h"

namespace desktop {
class HalionProgramBrowser {
public:
    HalionProgramBrowser();
    ~HalionProgramBrowser();
    bool show(void* owner,std::uint32_t pchannel,HalionProduct,BandSoundNames sonicGmSounds,
        std::optional<producer::formats::directmusic::HalionProgramReference> current,
        std::vector<producer::formats::directmusic::HalionProgramReference> used,
        juce::PropertySet& settings,
        std::function<bool(const producer::formats::directmusic::HalionProgramReference&,int)>);
    bool active() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
