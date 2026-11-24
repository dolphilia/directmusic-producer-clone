#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>

namespace desktop {

class FloatingStatusWindow : public juce::DocumentWindow, private juce::KeyListener {
public:
    static juce::Point<int> contentOrigin() noexcept;

    FloatingStatusWindow(juce::Component& owner, const juce::String& title, juce::Component& toolbar,
                         juce::Point<int> dropPoint, int toolbarWidth,
                         std::function<int(int)> heightForWidth, juce::Point<int> dropGrip);
    ~FloatingStatusWindow() override;

    void fitToolbar(int toolbarWidth);
    void constrainToDisplay();
    void preserveFocusOnTitleDrag();
    bool dragFrame = false;
    std::function<void()> dock, hide;
    std::function<void(juce::Point<int> screen, int gripX, int barCentreOffset)> titleDrop;
    std::function<void(juce::Point<int> screen, int gripX, int barCentreOffset)> titleDragged;
    std::function<void()> titleDragEnded;
    bool isTitleDragging() const noexcept { return titleDrag_.has_value(); }

private:
    juce::Rectangle<int> captionArea() const;
    bool canDragAt(juce::Point<int>) const;
    juce::MouseCursor getMouseCursor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    void activeWindowStatusChanged() override;
    void visibilityChanged() override;
    void closeButtonPressed() override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
    void mouseDoubleClick(const juce::MouseEvent&) override;
    bool keyPressed(const juce::KeyPress&) override;
    bool keyPressed(const juce::KeyPress&, juce::Component*) override;

    struct TitleDrag {
        juce::Point<int> mouseDown;
        juce::Rectangle<int> startBounds;
        juce::Component::SafePointer<juce::Component> focusBeforeDrag;
    };
    std::optional<TitleDrag> finishTitleDrag();
    bool cancelTitleDrag();
    std::optional<TitleDrag> titleDrag_;
    bool preserveFocusOnTitleDrag_ = false;
    juce::Component& toolbar_;
    std::function<int(int)> heightForWidth_;
    std::unique_ptr<juce::Button> close_;
};

}
