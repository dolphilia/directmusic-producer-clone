#pragma once

#include <producer/formats/riff.h>
#include <producer/formats/band.h>

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace desktop {
enum class HalionProduct { full, sonic };
const char* halionPluginName(HalionProduct) noexcept;
enum class HalionPresetKind { program, layer, multi };
struct HalionFactoryPreset {
    std::string uri;
    std::string name;
    std::string library;
    std::string category;
    std::string subCategory;
    std::string style;
    std::string subStyle;
    int gmNumber=0;
    HalionPresetKind kind=HalionPresetKind::program;
};

constexpr std::optional<std::uint8_t> halionGmMidiProgram(int displayNumber) noexcept {
    if(displayNumber<1||displayNumber>128)return std::nullopt;
    return static_cast<std::uint8_t>(displayNumber-1);
}

// Return HALion factory content visible in the local Steinberg MediaBay index.
std::vector<HalionFactoryPreset> readHalionFactoryPresets(HalionProduct=HalionProduct::full,bool programsOnly=true);
std::vector<HalionFactoryPreset> readHalionFactoryPresets(const std::filesystem::path&,HalionProduct,bool programsOnly=true);
const HalionFactoryPreset* findHalionFactoryProgram(std::span<const HalionFactoryPreset>,
    const producer::formats::directmusic::HalionProgramReference&);
producer::formats::Bytes readHalionProgramFile(const std::filesystem::path& path,HalionProduct product=HalionProduct::full);
}
