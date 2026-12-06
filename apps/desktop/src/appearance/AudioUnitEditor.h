#pragma once

#include <functional>
#include <memory>
#include <string>

namespace juce {
class AudioPluginInstance;
}

namespace desktop {

class AudioUnitCocoaEditor {
public:
    static std::unique_ptr<AudioUnitCocoaEditor> open(juce::AudioPluginInstance&, void* ownerView,
                                                     const std::string& title, std::function<void()> close,
                                                     std::function<void()> unavailable);
    ~AudioUnitCocoaEditor();
    bool raiseIfVisible() const;

private:
    AudioUnitCocoaEditor();
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
