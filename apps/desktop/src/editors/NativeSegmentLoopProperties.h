#pragma once

#include "../appearance/AppKitPropertiesContent.h"
#include "../sequence/SequenceRaster.h"

#include <array>
#include <cstddef>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace desktop {

class NativeSegmentLoopProperties final : public AppKitPropertiesContent {
public:
    static constexpr std::size_t clockStart = 1, musicStart = 3, fieldCount = 11;

    struct Labels {
        std::vector<std::string> tabs;
        std::size_t loopTab;
        bool arrowNavigation;
        std::array<std::string, 3> groups;
        std::array<std::string, 4> timeColumns;
        std::array<std::string, 2> clockRows, musicRows;
        std::array<std::string, fieldCount> fields;
        std::string infinite, clock, reset, increase, decrease, scrollbar;
        bool operator==(const Labels&) const = default;
    };
    struct State {
        std::array<std::string, fieldCount> text;
        std::string error;
        bool clock = false, infinite = false, repeating = false;
    };
    struct Actions {
        std::function<void(std::size_t, const std::string&, int)> edit;
        std::function<void()> cancel;
        std::function<void(bool)> setInfinite, setClock;
        std::function<void()> resetLoop;
        std::function<void(std::size_t, bool keepTabFocus)> openTab;
        std::function<sequence::Rect()> warningPlacement;
    };

    NativeSegmentLoopProperties(Labels, Actions);
    ~NativeSegmentLoopProperties() override;
    void update(State, bool reset);
    void focusFirst();
    bool snapshotClockWarning(const char*) const;
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
