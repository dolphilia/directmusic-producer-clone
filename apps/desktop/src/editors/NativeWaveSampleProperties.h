#pragma once

#include "NativeWavePropertyTabs.h"

#include "../appearance/AppKitPropertiesContent.h"

#include <array>
#include <functional>
#include <memory>
#include <string>

namespace desktop {

class NativeWaveSampleProperties final : public AppKitPropertiesContent {
public:
    enum class Field : std::size_t {
        attenuation, tuning, root, loopStart, loopEnd, loopLength, selectionStart, selectionEnd, selectionLength, count
    };
    enum class Check : std::size_t { loop, lockLoop, lockSelection, truncation, compression, count };
    static constexpr auto fieldCount = static_cast<std::size_t>(Field::count);
    static constexpr auto checkCount = static_cast<std::size_t>(Check::count);

    struct Labels {
        NativeWavePropertyTabs tabs;
        std::array<std::string, 10> captions;
        std::array<std::string, checkCount> checks, checkTitles;
        std::array<std::string, 2> playback;
        bool operator==(const Labels&) const = default;
    };
    struct State {
        std::array<std::string, fieldCount> text;
        std::array<bool, fieldCount> enabled{};
        std::array<bool, checkCount> checked{}, checkEnabled{};
        std::array<double, 2> levels{};
        std::string sampleLength;
        bool available = false, standalone = false, hasEditor = false;
        unsigned playback = 0;
    };
    struct Actions {
        std::function<void(Field, const std::string&, int delta)> edit;
        std::function<void(Check, bool)> toggle;
        std::function<void(Field, double)> slide;
        std::function<void(unsigned)> selectPlayback;
        std::function<void(std::size_t, bool)> openTab;
    };

    NativeWaveSampleProperties(Labels, Actions);
    ~NativeWaveSampleProperties() override;
    void update(State, bool reset);
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
