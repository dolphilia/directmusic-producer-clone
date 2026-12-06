#pragma once

#include "NativeWavePropertyTabs.h"
#include "../appearance/AppKitPropertiesContent.h"
#include "../appearance/BeatDivisionPaint.h"

#include <array>
#include <functional>
#include <memory>
#include <string>

namespace desktop {

class NativePatternTrackPatternProperties final : public AppKitPropertiesContent {
public:
    struct Labels {
        NativeWavePropertyTabs tabs;
        std::array<std::string, 4> captions;
        std::string name, resetOrder;
        bool operator==(const Labels&) const = default;
    };
    struct State {
        std::string name, length, meter, lengthTitle, meterTitle;
        BeatDivision division{};
        bool resetOrder = false, available = false;
        std::string notice;
    };
    struct Actions {
        std::function<void(const std::string&)> rename;
        std::function<void(bool)> setResetOrder;
        std::function<void(bool length, void* ownerView)> openLayout;
        std::function<void(std::size_t, bool)> openTab;
    };

    NativePatternTrackPatternProperties(Labels, Actions);
    ~NativePatternTrackPatternProperties() override;
    void update(State, bool reset);
    void focusFirst();
    void focusLayout(bool length);
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
