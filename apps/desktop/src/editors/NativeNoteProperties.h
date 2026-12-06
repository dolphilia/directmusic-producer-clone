#pragma once

#include "NativePropertyRows.h"

namespace desktop {

class NativeNoteProperties final : public AppKitPropertiesContent {
public:
    enum Field : std::size_t {
        pitch, octave, velocity, start, end = start + 4, duration = end + 4,
        belongsBar = duration + 4, belongsBeat, fieldCount
    };
    static constexpr std::size_t extraCount = 4;
    struct Labels {
        NativePropertyRows::Labels page;
        std::array<std::string, 10> captions;
        std::array<std::string, fieldCount> fields;
        std::array<std::string, extraCount> extras;
        bool sequence = false;
        bool operator==(const Labels&) const = default;
    };
    struct State {
        std::array<std::string, fieldCount> values;
        std::array<std::string, extraCount> extras;
        bool editable = false;
    };
    struct Actions {
        std::function<void(std::size_t, const std::string&, int delta)> edit;
        std::function<void(std::size_t, const std::string&)> editExtra;
        std::function<void(std::size_t, bool keepTabFocus)> openTab;
    };

    NativeNoteProperties(Labels, Actions);
    ~NativeNoteProperties() override;
    void update(State, bool reset);
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
