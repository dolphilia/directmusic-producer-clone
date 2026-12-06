#pragma once

#include "NativeWavePropertyTabs.h"

#include "../appearance/AppKitPropertiesContent.h"

#include <array>
#include <functional>
#include <memory>
#include <string>

namespace desktop {

class NativeWaveInfoProperties final : public AppKitPropertiesContent {
public:
    struct Labels {
        NativeWavePropertyTabs tabs;
        std::array<std::string, 3> pcmFields;
        std::array<std::string, 3> pcmCaptions;
        std::string editGuid;
        bool operator==(const Labels&) const = default;
    };
    struct State {
        std::array<std::string, 4> text;
        std::array<std::string, 3> pcm;
        bool available = false;
        bool canEditGuid = false;
    };
    struct Actions {
        std::function<void(std::size_t, const std::string&)> edit;
        std::function<void()> editGuid;
        std::function<void(std::size_t, bool)> openTab;
    };

    NativeWaveInfoProperties(Labels, Actions);
    ~NativeWaveInfoProperties() override;
    void update(State, bool reset);
    void focusGuid();
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
