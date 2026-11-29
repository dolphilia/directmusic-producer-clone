#pragma once

#include <functional>
#include <memory>
#include <optional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace desktop {

bool appKitWindowsRequested();
void selectAppKitReskiaFrame(juce::Component& component, const char* surface);

struct AppKitWindowStatus {
    juce::Rectangle<int> frame;
    bool fullScreen;
    bool minimised;
    bool key;
};

std::optional<AppKitWindowStatus> appKitWindowStatus(const juce::Component& component);
std::optional<juce::Rectangle<int>> appKitMarkedTextBounds(const juce::Component& component);
bool toggleAppKitWindowFullScreen(const juce::Component& component);

// Owns the NSWindow and embeds the component peer for input and display invalidation.
class AppKitWindow final : private juce::ComponentListener {
public:
    AppKitWindow(juce::TopLevelWindow& content, juce::DesktopWindowOptions peerOptions, juce::Rectangle<int> bounds,
                 juce::Point<int> minimum, juce::Point<int> maximum,
                 std::function<void()> requestClose, juce::Component* owner = nullptr,
                 std::function<void()> geometryChanged = {}, bool reskiaFrame = false);
    ~AppKitWindow() override;

    void show(bool fullScreen);
    void setShown(bool shown);
    void activate();
    juce::Rectangle<int> contentBounds() const;
    void setContentBounds(juce::Rectangle<int> bounds);
    void setContentLimits(juce::Point<int> minimum, juce::Point<int> maximum);
    bool restoreContentBounds(const juce::String& state);
    juce::String windowState() const;

private:
    void componentNameChanged(juce::Component&) override;

    struct Impl;
    std::unique_ptr<Impl> impl;
};

}
