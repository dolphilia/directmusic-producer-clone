#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace desktop {
class HelpWindow final : public juce::DocumentWindow {
public:
    explicit HelpWindow(juce::Component& owner);
    ~HelpWindow() override;
    void show();
    void closeButtonPressed() override;
    bool keyPressed(const juce::KeyPress&) override;
    std::function<void()> closed;

private:
    class Viewer;
    std::unique_ptr<Viewer> viewer_;
};
}
