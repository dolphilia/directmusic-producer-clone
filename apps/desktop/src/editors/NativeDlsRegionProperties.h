#pragma once

#include "NativeWavePropertyTabs.h"

#include "../appearance/AppKitPropertiesContent.h"

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>

namespace desktop {

class NativeDlsRegionProperties final : public AppKitPropertiesContent {
public:
    enum class Field : std::size_t { phase, root, attenuation, tuning, count };
    enum class Check : std::size_t { phase, master, multichannel, attenuation, tuning, root, count };
    static constexpr auto fieldCount = static_cast<std::size_t>(Field::count);
    static constexpr auto checkCount = static_cast<std::size_t>(Check::count);

    struct Labels {
        NativeWavePropertyTabs tabs;
        std::array<std::string, checkCount> checks;
        std::array<std::string, 2> channels;
        std::string channel, overrideTitle;
        bool operator==(const Labels&) const = default;
    };
    struct State {
        std::array<std::string, fieldCount> text;
        std::array<bool, checkCount> checked{};
        std::array<double, 2> levels{};
        std::uint32_t channel = 1;
        std::string channelCaption;
        bool available = false;
    };
    struct Actions {
        std::function<void(Check, bool)> toggle;
        std::function<void(Field, const std::string&, int)> edit;
        std::function<void(Field, double)> slide;
        std::function<void(unsigned)> chooseChannel;
        std::function<void(std::size_t, bool)> openTab;
    };

    NativeDlsRegionProperties(Labels, Actions);
    ~NativeDlsRegionProperties() override;
    void update(State, bool reset);
    bool snapshotChoices(const char* path) const;
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
