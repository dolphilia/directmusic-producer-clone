#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace desktop {
inline const juce::Identifier helpFocusTransfer{"producerHelpFocusTransfer"};

class HelpWindow final : public juce::DocumentWindow {
public:
    HelpWindow(juce::Component& owner, bool japanese);
    ~HelpWindow() override;
    void show(const juce::String& topic = {});
    void closeButtonPressed() override;
    bool keyPressed(const juce::KeyPress&) override;
    std::function<void()> closed;

private:
    class Viewer;
    std::unique_ptr<Viewer> viewer_;
};
}
