#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <optional>
#include <vector>

namespace desktop {
class Workspace final : public juce::MultiDocumentPanel, public juce::DragAndDropTarget {
public:
    enum class Arrangement { cascade, horizontal, vertical };

    explicit Workspace(bool maximiseOnOpen=false);
    ~Workspace() override;
    std::function<void()> activeChanged, layoutChanged;
    std::function<void(juce::Component*,std::function<void(bool)>)> confirmCloseDocument;
    std::function<juce::Component*(juce::Component*)> returnTargetForClose;
    juce::KeyListener* documentKeyMappings=nullptr;

    bool addDocument(juce::Component*, juce::Colour, bool deleteWhenRemoved);
    int getNumDocuments() const noexcept;
    juce::Component* getDocument(int index) const noexcept;
    juce::Component* getActiveDocument() const noexcept;
    bool containsFocus(const juce::Component*) const;
    void paintNativeDocuments(juce::Graphics&);
    bool usesNativeDocumentViews() const noexcept;
    void setNativeDragOverlay(juce::Rectangle<int> bounds, std::function<void(juce::Graphics&)> paint);
    std::vector<juce::Component*> documentsFrontToBack() const;
    void setActiveDocument(juce::Component*);
    std::optional<juce::Rectangle<int>> floatingDocumentBounds(juce::Component*) const;
    void setFloatingDocumentBounds(juce::Component*, juce::Rectangle<int>);
    void closeDocumentAsync(juce::Component*, bool, std::function<void(bool)>);
    void closeAllDocumentsAsync(bool, std::function<void(bool)>);
    void closeProjectDocuments(const std::function<bool(const juce::Component&)>& keep={});

    bool isMaximised() const noexcept;
    bool maximisesOnOpen() const noexcept;
    bool isMinimised(juce::Component*) const;
    void minimiseActive();
    void toggleActiveSize();
    void arrange(Arrangement);
    void fitWindows();

    juce::Viewport& minimisedBar() { return strip; }
    int minimisedBarHeight(int width) const;
    void layoutMinimisedBar(juce::Rectangle<int> bounds);

private:
    class Window;
    class MinimisedItem;
    struct ConstrainedWindow {
        juce::Component::SafePointer<Window> window;
        juce::Rectangle<int> preferred, applied;
    };

    juce::Component stripContent;
    juce::Viewport strip;
    std::vector<std::unique_ptr<MinimisedItem>> minimised;
    std::vector<ConstrainedWindow> constrained;
    juce::Component::SafePointer<Window> maximised;
    bool maximiseNextDocument=false;

    juce::MultiDocumentPanelWindow* createNewDocumentWindow() override;
    void paint(juce::Graphics&) override;
    void activeDocumentChanged() override;
    void tryToCloseDocumentAsync(juce::Component*, std::function<void(bool)>) override;
    void componentNameChanged(juce::Component&) override;
    void resized() override;
    void moved() override;
    bool isInterestedInDragSource(const SourceDetails&) override;
    void itemDragMove(const SourceDetails&) override;
    void itemDragExit(const SourceDetails&) override;
    void itemDropped(const SourceDetails&) override;
    bool shouldDrawDragImageWhenOver() override;

    static Window* windowFor(juce::Component*);
    juce::Component* selectedDocument() const noexcept;
    void selectDocument(juce::Component*);
    int stackingIndex(Window&) const;
    void minimise(Window&);
    void maximise(Window&);
    void restoreActiveSize();
    void leaveMaximised();
    void updateWindowVisibility();
    void showRestored(Window&);
    void activateFrontWindow();
    void afterClose();
#if JUCE_MAC
    struct NativeDocuments;
    std::unique_ptr<NativeDocuments> native;
    void nativeWindowActivated(Window&);
    void closeNativeDocument(juce::Component*, bool, std::function<void(bool)>);
    void closeNativeDocuments(bool, std::function<void(bool)>);
    juce::Component* nativeDropTarget(const SourceDetails&) const;
    SourceDetails nativeDropDetails(const SourceDetails&, juce::Component&) const;
#endif
};
}
