#pragma once

#include "NativeWavePropertyTabs.h"
#include "../appearance/AppKitPropertiesContent.h"

#include <array>
#include <functional>
#include <memory>
#include <string>

namespace desktop {

class NativeMotifProperties final : public AppKitPropertiesContent {
public:
    static constexpr std::size_t columns = 4, timeRows = 3;
    using Position = std::array<std::string, columns>;

    struct Labels {
        NativeWavePropertyTabs tabs;
        std::string name, nameField, length, lengthField, measures, resetOrder, startGroup;
        std::string repeats, repeatsField, infinite, loopGroup, resetLoop;
        std::array<std::string, columns> timeColumns;
        std::array<std::string, timeRows> rowCaptions, timeTitles;
        bool operator==(const Labels&) const = default;
    };
    struct State {
        std::string name, length, repeats;
        std::array<Position, timeRows> positions;
        bool resetOrder = false, infinite = false, looping = false;
    };
    struct Actions {
        std::function<void(const std::string&)> rename;
        std::function<void(void*)> openLength;
        std::function<void(bool)> setResetOrder, setInfinite;
        std::function<void()> resetLoop;
        std::function<void(const std::string&, int)> editRepeats;
        std::function<void(std::size_t, std::size_t, const Position&, int)> editTime;
        std::function<void(std::size_t, bool)> openTab;
    };

    NativeMotifProperties(Labels, Actions);
    ~NativeMotifProperties() override;
    void update(State, bool reset);
    void focusFirst();
    void focusLength();
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
