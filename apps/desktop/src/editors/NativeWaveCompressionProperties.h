#pragma once

#include "NativeWavePropertyTabs.h"

#include "../appearance/AppKitPropertiesContent.h"

#include <array>
#include <functional>
#include <memory>
#include <string>

namespace desktop {

class NativeWaveCompressionProperties final : public AppKitPropertiesContent {
public:
    struct Labels {
        NativeWavePropertyTabs tabs;
        std::array<std::string, 3> checks;
        std::array<std::string, 8> captions;
        std::array<std::string, 2> combos;
        std::array<std::string, 3> readouts;
        std::string noCodecTooltip, noCompression, streamingTooltip, unavailableTooltip;
        bool operator==(const Labels&) const = default;
    };
    struct State {
        std::string size, codec, readAhead, sampleCount;
        bool available = false;
        bool standalone = false;
        bool canStream = false;
        bool streaming = false;
        bool noPreroll = false;
    };
    struct Actions {
        std::function<void(bool)> stream, noPreroll;
        std::function<void(const std::string&, int)> readAhead;
        std::function<void(std::size_t, bool)> openTab;
    };

    NativeWaveCompressionProperties(Labels, Actions);
    ~NativeWaveCompressionProperties() override;
    void update(State, bool reset);
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
