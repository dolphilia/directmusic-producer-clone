#pragma once

#include <functional>
#include <cstdint>
#include <memory>
#include <span>
#include <string>

namespace juce { class AudioPluginInstance; class AudioProcessorParameter; }

namespace desktop {

bool vst3ParameterUsesList(const juce::AudioProcessorParameter&) noexcept;
bool loadVst3SlotProgram(juce::AudioPluginInstance&,unsigned midiChannel,std::span<const std::uint8_t>);

class Vst3Editor {
public:
    static std::unique_ptr<Vst3Editor> open(juce::AudioPluginInstance&, void* ownerView,
                                           const std::string& title, std::function<void()> closed);
    ~Vst3Editor();
    bool isVisible() const;
    bool raiseIfVisible() const;

private:
    Vst3Editor();
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
