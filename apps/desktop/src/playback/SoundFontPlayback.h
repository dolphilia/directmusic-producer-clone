#pragma once

#include <producer/engine/renderer.h>
#include <filesystem>

namespace desktop {
std::shared_ptr<const producer::engine::SoundFontBank> loadSoundFont(const std::filesystem::path&);
}
