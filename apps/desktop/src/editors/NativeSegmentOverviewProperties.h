#pragma once

#include "../appearance/AppKitPropertiesContent.h"

#include <array>
#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace desktop {

class NativeSegmentOverviewProperties final : public AppKitPropertiesContent {
public:
    static constexpr std::size_t startFields = 4, numberFields = 5;
    struct Tab {
        std::string title;
        int width;
        bool operator==(const Tab&) const = default;
    };
    struct Labels {
        std::vector<Tab> tabs;
        std::size_t segmentTab = 0;
        bool arrowNavigation = false;
        std::string name, length, start, startAt, meterGroup, extend, embeddedAudioPath, tempo, scrollbar;
        std::array<std::string, startFields> positions;
        std::array<std::string, numberFields> inputs, increase, decrease;
        bool operator==(const Labels&) const = default;
    };
    struct State {
        std::string name, length, tempo, error;
        std::array<std::string, numberFields> numbers;
        bool timingEditable = false, extend = false, hasEmbeddedAudioPath = false, useEmbeddedAudioPath = false;
    };
    struct Actions {
        std::function<void(const std::string&)> rename, changeTempo;
        std::function<void(std::size_t, const std::string&, int)> changeNumber;
        std::function<void()> cancel;
        std::function<void(bool)> setExtend, setEmbeddedAudioPath;
        std::function<void(void* owner)> openLength;
        std::function<void(std::size_t, bool keepTabFocus)> openTab;
    };

    NativeSegmentOverviewProperties(Labels, Actions);
    ~NativeSegmentOverviewProperties() override;
    void update(State, bool reset);
    void focusLength();
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
