#pragma once

#include "../sequence/SequenceRaster.h"

#include <functional>
#include <memory>
#include <string>

namespace juce { class AudioProcessor; }

namespace desktop {

class PluginParameterEditor final {
public:
    using Place = std::function<sequence::Rect(sequence::Rect size)>;

    PluginParameterEditor(juce::AudioProcessor&, void* owner, Place, std::string title, std::function<void()> closed);
    ~PluginParameterEditor();

    bool isVisible() const;
    void raise();
    bool snapshot(const char* path) const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}
