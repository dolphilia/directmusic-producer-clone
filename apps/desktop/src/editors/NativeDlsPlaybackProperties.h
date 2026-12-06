#pragma once

#include "NativeWavePropertyTabs.h"

#include "../appearance/AppKitPropertiesContent.h"

#include <array>
#include <functional>
#include <memory>
#include <string>

namespace desktop {

class NativeDlsPlaybackProperties final : public AppKitPropertiesContent {
public:
    enum class Check : std::size_t { overrideWave, truncation, compression, loop, count };
    static constexpr auto checkCount = static_cast<std::size_t>(Check::count);
    struct Labels {
        NativeWavePropertyTabs tabs;
        std::array<std::string, checkCount> checks;
        std::array<std::string, 2> playback;
        std::array<std::string, 4> captions;
        std::string length;
        bool operator==(const Labels&) const = default;
    };
    struct State {
        std::array<std::string, 2> text;
        std::string sampleLength;
        bool available = false, overridden = false, hasFrames = false;
        bool truncation = false, compression = false, looping = false;
        unsigned playback = 0;
    };
    struct Actions {
        std::function<void(Check, bool)> toggle;
        std::function<void(unsigned)> selectPlayback;
        std::function<void(std::size_t, const std::string&, int delta)> edit;
        std::function<void(std::size_t, bool)> openTab;
    };

    NativeDlsPlaybackProperties(Labels, Actions);
    ~NativeDlsPlaybackProperties() override;
    void update(State, bool reset);
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
