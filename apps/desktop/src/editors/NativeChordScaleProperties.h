#pragma once

#include "NativeHarmonyKeyboard.h"
#include "NativePropertyRows.h"

namespace desktop {

class NativeChordScaleProperties final : public AppKitPropertiesContent {
public:
    struct Labels {
        NativePropertyRows::Labels page;
        std::string root, name, lower, raise, sharps, flats, play, on, off;
        bool operator==(const Labels&) const = default;
    };
    struct Level {
        NativeHarmonyKeyboard::State chord, scale;
    };
    struct State {
        std::string root, name;
        std::array<Level, 4> levels;
        std::size_t activeLevel = 0;
        bool flats = false, canLower = false, canRaise = false;
        bool signpost = false, showPlay = false, canPlay = false;
        NativePropertyRows::State rows;
    };
    struct Actions {
        std::function<void(int)> transpose;
        std::function<void(bool)> spellWithFlats;
        std::function<void(unsigned level, unsigned note, bool scale)> toggle;
        std::function<void()> play;
        NativePropertyRows::Actions rows;
    };

    NativeChordScaleProperties(Labels, Actions);
    ~NativeChordScaleProperties() override;
    void update(State, bool reset);
    void focusSignpostRoot();
    bool snapshotChoices(const char* path) const;
    void* attach(void*) override;
    void detach() override;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
