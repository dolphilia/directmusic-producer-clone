#pragma once

#include "NativePropertyRows.h"

#include <array>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>

namespace desktop {

class NativeChordTrackKeyProperties final : public AppKitPropertiesContent {
public:
    struct Labels {
        NativePropertyRows::Labels page;
        std::array<std::string, 4> fields;
        std::array<std::string, 4> spins;
        std::array<std::string, 2> spelling;
        std::string keyboard, on, off;
        bool operator==(const Labels&) const = default;
    };
    struct State {
        std::array<std::string, 4> values;
        std::optional<std::uint32_t> pitches;
        unsigned root = 0;
        bool hasTrack = false, compactEditable = false, flats = false;
    };
    struct Actions {
        std::function<void(std::size_t,const std::string&,int delta)> edit;
        std::function<void(bool flats)> changeSpelling;
        std::function<void(unsigned)> toggleTone;
        std::function<void(std::size_t,bool keepTabFocus)> openTab;
    };

    NativeChordTrackKeyProperties(Labels, Actions);
    ~NativeChordTrackKeyProperties() override;
    void update(State, bool reset);
    void focusRoot();
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
