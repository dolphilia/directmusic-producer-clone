#pragma once

#include <juce_core/juce_core.h>
#include "../sequence/SequenceRaster.h"

namespace desktop {
inline const juce::Identifier helpFocusTransfer{"producerHelpFocusTransfer"};
class HelpWindow final
{
public:
    void show(const juce::String& topic = {});
    HelpWindow(void* owner, sequence::Rect placement, bool japanese);
    ~HelpWindow();
    void closeButtonPressed();
    bool isVisible() const;
    bool isActiveWindow() const;
    bool snapshot(const juce::File&) const;
    std::function<void()> closed;

private:
    class Viewer;
    std::unique_ptr<Viewer> viewer_;
};
}
