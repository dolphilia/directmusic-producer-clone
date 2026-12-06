#pragma once

#include "../sequence/SequenceRaster.h"

#include <algorithm>
#include <cstdint>
#include <string>
#include <string_view>

namespace desktop {

constexpr bool harmonyBlackKey(unsigned note) {
    constexpr bool black[]{false, true, false, true, false, false, true, false, true, false, true, false};
    return black[note % 12];
}

constexpr std::string_view harmonyPitchName(unsigned note, bool flats) {
    constexpr std::string_view sharps[]{"C","C♯","D","D♯","E","F","F♯","G","G♯","A","A♯","B"};
    constexpr std::string_view flatNames[]{"C","D♭","D","E♭","E","F","G♭","G","A♭","A","B♭","B"};
    return (flats ? flatNames : sharps)[note % 12];
}

inline sequence::Rect harmonyKeyBounds(unsigned note, int octaves, int width, int height) {
    constexpr int whiteIndex[]{0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6};
    const auto whites = octaves * 7;
    const auto index = static_cast<int>(note / 12) * 7 + whiteIndex[note % 12];
    const auto x = index * width / whites;
    if (harmonyBlackKey(note)) {
        const auto blackWidth = std::max(3, width * 2 / (3 * whites));
        return {static_cast<float>(x - blackWidth / 2), 0, static_cast<float>(blackWidth), static_cast<float>(height * 3 / 5)};
    }
    return {static_cast<float>(x), 0, static_cast<float>((index + 1) * width / whites - x), static_cast<float>(height)};
}

struct HarmonyKeyFace {
    unsigned note = 0;
    int octaves = 1;
    std::uint32_t selection = 0xffbd3535;
    bool enabled = true, selected = false, missing = false, root = false;
    bool hovered = false, pressed = false, caret = false;
};

void paintHarmonyKey(sequence::Painter&, sequence::Rect, const HarmonyKeyFace&);

template <typename PaintKey>
void visitInversionKeys(unsigned first, unsigned last, float width, float height, PaintKey paintKey) {
    unsigned whiteKeys = 0;
    for (auto note = first; note <= last; ++note)
        if (!harmonyBlackKey(note)) ++whiteKeys;
    if (whiteKeys == 0) return;
    const auto keyWidth = width / static_cast<float>(whiteKeys);
    float x = 0;
    for (auto note = first; note <= last; ++note)
        if (!harmonyBlackKey(note)) {
            paintKey(note, x, keyWidth, height);
            x += keyWidth;
        }
    x = 0;
    for (auto note = first - std::min(first, 1u); note <= last; ++note) {
        if (harmonyBlackKey(note)) paintKey(note, x - keyWidth * 0.29f, keyWidth * 0.58f, height * 0.57f);
        else if (note >= first) x += keyWidth;
    }
}

inline std::string inversionKeyboardTones(std::uint64_t tones, bool flats) {
    std::string names;
    for (unsigned note = 0; note < 64; ++note) {
        if (!(tones & (std::uint64_t{1} << note))) continue;
        if (!names.empty()) names += ", ";
        names += harmonyPitchName(note, flats);
        names += std::to_string(note / 12 + 1);
    }
    return names.empty() ? "—" : names;
}
void paintInversionKeyboard(sequence::Painter&, sequence::Rect, std::uint64_t tones, unsigned first, unsigned last);

}
