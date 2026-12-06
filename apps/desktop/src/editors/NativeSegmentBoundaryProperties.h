#pragma once

#include "../appearance/AppKitPropertiesContent.h"

#include <array>
#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace desktop {

class NativeSegmentBoundaryProperties final : public AppKitPropertiesContent {
public:
    struct Tab {
        std::string title;
        int width;
        bool operator==(const Tab&) const = default;
    };
    struct Labels {
        std::vector<Tab> tabs;
        std::size_t boundaryTab = 0;
        bool motif = false;
        std::string performance, modeTitle, marker, markerFallback, useDefault, align, timing, scrollbar;
        std::vector<std::string> modes;
        std::array<std::string, 4> alignOptions;
        std::array<std::string, 3> cutOffOptions;
        std::array<std::string, 2> timingOptions;
        bool operator==(const Labels&) const = default;
    };
    struct State {
        std::string name, modeCaption, alignmentExplanation, notice;
        int mode = -1, alignment = -1, cutOff = -1, timing = 0;
        bool modeEnabled = false, markerEnabled = false, alignmentEnabled = false;
        bool marker = false, useDefault = false;
    };
    enum class Field { marker, useDefault, mode, alignment, cutOff, timing };
    struct Actions {
        std::function<void(Field, int)> edit;
        std::function<void(std::size_t, bool keepTabFocus)> openTab;
    };

    NativeSegmentBoundaryProperties(Labels, Actions);
    ~NativeSegmentBoundaryProperties() override;
    void update(State, bool reset);
    void focusFirst();
    bool snapshotChoices(const char*) const;
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
