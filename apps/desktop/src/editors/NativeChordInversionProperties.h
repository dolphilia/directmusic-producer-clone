#pragma once

#include "NativePropertyRows.h"

#include <cstdint>
#include <utility>

namespace desktop {

class NativeChordInversionProperties final : public AppKitPropertiesContent {
public:
    struct Labels {
        NativePropertyRows::Labels page;
        std::string root, name;
        bool operator==(const Labels&) const = default;
    };
    struct Candidate {
        std::uint64_t tones = 0;
        std::uint32_t points = 0, enablePoints = 0, disablePoints = 0;
    };
    struct Level {
        std::vector<Candidate> candidates;
        std::uint32_t allowed = 0;
    };
    struct Location {
        std::size_t index;
        std::int64_t time;
        int mapOwner = -1;
        std::optional<std::size_t> cadence;
        bool operator==(const Location&) const = default;
    };
    struct State {
        std::optional<Location> location;
        std::string root, name;
        std::array<Level, 4> levels;
        bool flats = false, canAudition = false;
    };
    struct Actions {
        std::function<void(unsigned level, std::uint32_t allowed)> changeLegal;
        std::function<void(std::uint64_t tones)> audition;
        std::function<void(std::size_t, bool keepTabFocus)> openTab;
    };

    NativeChordInversionProperties(Labels, Actions);
    ~NativeChordInversionProperties() override;
    void update(State, bool reset);
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
