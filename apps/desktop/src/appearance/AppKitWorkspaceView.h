#pragma once

#include <functional>
#include <juce_gui_basics/juce_gui_basics.h>

namespace desktop {

bool appKitWorkspaceOverlaps(const juce::Component&, juce::Rectangle<int> screenBounds);

class AppKitWorkspaceView final {
public:
    AppKitWorkspaceView(juce::Component& workspace, std::function<void(void*)> activateDocument);
    ~AppKitWorkspaceView();

    void updateFrame();
    void setDragOverlay(juce::Rectangle<int> bounds, std::function<void(juce::Graphics&)> paint);
    void* nativeView() const { return view; }
    int stackingIndex(const juce::Component& child) const;

private:
    juce::Component& workspace;
    void* view;
    void* dragOverlay = nullptr;
    void* mouseMonitor;
};

}
