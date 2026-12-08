#pragma once

#include "HalionPresetCatalog.h"
#include <functional>
#include <memory>

namespace desktop {
inline constexpr auto halionStartupCheckOption="--internal-check-halion-startup";

int runHalionStartupCheck(HalionProduct);

// HALion's VST3 initialization may wait for MediaBay on the UI thread.
// Run the same initialization in a short-lived process before loading the instrument.
class HalionStartupCheck {
public:
    HalionStartupCheck(HalionProduct,std::function<void(std::string)>);
    ~HalionStartupCheck();

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
