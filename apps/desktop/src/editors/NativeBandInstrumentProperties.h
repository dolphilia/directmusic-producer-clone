#pragma once

#include "NativePropertyRows.h"

namespace desktop {

class NativeBandInstrumentProperties final : public AppKitPropertiesContent {
public:
    static constexpr std::size_t numberCount = 5, toggleCount = 7, readoutCount = 8;
    struct Labels {
        NativePropertyRows::Labels page;
        std::array<std::string, numberCount> fields;
        std::array<std::string, toggleCount> captions, checks;
        std::array<std::string, readoutCount> readouts;
        std::array<std::string, 6> units;
        std::string instrumentPrefix, instrumentTooltip;
        bool operator==(const Labels&) const = default;
    };
    struct State {
        std::array<std::string, numberCount> values;
        std::array<std::string, readoutCount> readouts;
        std::array<bool, numberCount> editable{};
        std::array<bool, toggleCount> active{};
        std::string instrument;
        bool hasInstrument = false;
    };
    struct Actions {
        std::function<void(std::size_t, const std::string&, int)> editField;
        std::function<void(std::size_t, bool)> toggle;
        std::function<void(void*, sequence::Rect)> chooseInstrument;
        std::function<bool()> instrumentMenuVisible;
        std::function<void()> dismissInstrumentMenu;
        std::function<void(std::size_t, bool keepTabFocus)> openTab;
    };

    NativeBandInstrumentProperties(Labels, Actions);
    ~NativeBandInstrumentProperties() override;
    void update(State, bool reset);
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
