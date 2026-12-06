#pragma once

#include <producer/music/curve.h>

#include <algorithm>
#include <array>
#include <charconv>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace desktop {

inline constexpr std::array<std::uint8_t, 5> sequenceControllerTypes{3, 5, 6, 7, 8};
inline constexpr int sequenceControllerMaximumParameter = 16383;

inline std::vector<std::string> sequenceControllerChoices(std::span<const producer::music::Controller> existing) {
    std::vector<std::string> labels;
    labels.reserve(sequenceControllerTypes.size() + 128);
    const auto append = [&](producer::music::Controller controller, std::string label) {
        if (std::ranges::find(existing, controller) == existing.end()) label += " - create";
        labels.push_back(std::move(label));
    };
    constexpr std::array specialNames{"PBend", "Mono AT", "Poly AT", "RPN", "NRPN"};
    for (std::size_t i = 0; i < specialNames.size(); ++i)
        append({sequenceControllerTypes[i], 0, 0}, specialNames[i]);
    constexpr std::array firstNames{"", " Mod Wheel", " Breath Controller", "", " Foot Controller",
        " PortamentoTime", "", " Volume", " Balance", "", " Pan", " Expression Controller"};
    for (int number = 0; number < 128; ++number) {
        const auto suffix = number < static_cast<int>(firstNames.size()) ? firstNames[number]
            : number == 64 ? " Sustain" : "";
        append({4, static_cast<std::uint8_t>(number), 0}, std::to_string(number) + suffix);
    }
    return labels;
}

inline bool sequenceControllerHasParameter(int id) { return id == 4 || id == 5; }

inline std::optional<producer::music::Controller> sequenceControllerValue(int id, std::string_view parameter) {
    if (id >= 6 && id <= 133) return producer::music::Controller{4, static_cast<std::uint8_t>(id - 6), 0};
    if (id < 1 || id > 5) return {};
    const auto type = sequenceControllerTypes[static_cast<std::size_t>(id - 1)];
    if (!sequenceControllerHasParameter(id)) return producer::music::Controller{type, 0, 0};
    if (parameter.empty() || parameter.size() > 5) return {};
    const auto* end = parameter.data() + parameter.size();
    int value = 0;
    const auto result = std::from_chars(parameter.data(), end, value);
    if (result.ec != std::errc{} || result.ptr != end || value > sequenceControllerMaximumParameter
        || parameter.front() == '-') return {};
    return producer::music::Controller{type, 0, static_cast<std::uint16_t>((value / 128) * 256 + value % 128)};
}

}
